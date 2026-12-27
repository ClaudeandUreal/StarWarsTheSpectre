// Star Wars: The Spectre - builds content assets from their sources.

#include "SpectreContentPipeline.h"
#include "Armoury/SpectreArmouryRules.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Combat/SpectreCombatAssets.h"
#include "Combat/SpectreCombatValidation.h"
#include "Dialogue/SpectreDialogueDefinition.h"
#include "Dom/JsonObject.h"
#include "EnhancedActionKeyMapping.h"
#include "HAL/FileManager.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Narrative/SpectreNarrativeValidation.h"
#include "Player/SpectreInputConfig.h"
#include "Quests/SpectreQuestDefinition.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Story/SpectreCast.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

DEFINE_LOG_CATEGORY(LogSpectreContent);

int32 USpectreContentCommandlet::Main(const FString& Params)
{
	const bool bNarrative = FParse::Param(*Params, TEXT("Narrative"));
	const bool bCombat = FParse::Param(*Params, TEXT("Combat"));
	const bool bArt = FParse::Param(*Params, TEXT("Art"));
	const bool bInput = FParse::Param(*Params, TEXT("Input"));
	const bool bGreybox = FParse::Param(*Params, TEXT("Greybox"));
	const bool bAll = !bNarrative && !bCombat && !bArt && !bInput && !bGreybox;
	const bool bRebuild = FParse::Param(*Params, TEXT("Rebuild"));

	bool bSucceeded = true;
	if (bAll || bNarrative) { bSucceeded &= SpectreContentPipeline::ImportNarrative(); }
	if (bAll || bCombat) { bSucceeded &= SpectreContentPipeline::ImportCombat(); }
	if (bAll || bArt) { bSucceeded &= SpectreContentPipeline::BuildCombatArt(bRebuild); }
	if (bAll || bInput) { bSucceeded &= SpectreContentPipeline::BuildInput(bRebuild); }
	if (bAll || bGreybox)
	{
		FString Names;
		TArray<FString> Only;
		FParse::Value(*Params, TEXT("Only="), Names, false);
		Names.ParseIntoArray(Only, TEXT(","));
		bSucceeded &= SpectreContentPipeline::BuildGreybox(bRebuild, Only);
	}
	return bSucceeded ? 0 : 1;
}

bool SpectreContentPipeline::SaveAsset(UObject& Asset)
{
	UPackage* Package = Asset.GetPackage();
	const bool bMap = Asset.IsA<UWorld>();
	const FString File = FPackageName::LongPackageNameToFilename(Package->GetName(), bMap ? FPackageName::GetMapPackageExtension() : FPackageName::GetAssetPackageExtension());
	Package->MarkPackageDirty();

	FSavePackageArgs Args;
	Args.TopLevelFlags = RF_Public | RF_Standalone;
	const bool bSaved = UPackage::SavePackage(Package, &Asset, *File, Args);
	UE_CLOG(bSaved, LogSpectreContent, Display, TEXT("Saved %s"), *Package->GetName());
	UE_CLOG(!bSaved, LogSpectreContent, Error, TEXT("Could not save %s"), *Package->GetName());
	return bSaved;
}

// --- Narrative ---

namespace
{
	template <typename AssetClass>
	AssetClass* FindOrCreateAsset(const FString& PackageName, bool& bOutCreated)
	{
		const FString Name = FPackageName::GetShortName(PackageName);
		AssetClass* Asset = FPackageName::DoesPackageExist(PackageName) ? LoadObject<AssetClass>(nullptr, *(PackageName + TEXT(".") + Name)) : nullptr;
		bOutCreated = Asset == nullptr;
		if (!Asset)
		{
			Asset = NewObject<AssetClass>(CreatePackage(*PackageName), *Name, RF_Public | RF_Standalone);
			FAssetRegistryModule::AssetCreated(Asset);
		}
		return Asset;
	}

	/** Lets data write a vector as [x, y, z]. A move has dozens of them, one per line would be unreadable. */
	void ExpandVectors(FJsonObject& Object, const UStruct& Struct)
	{
		for (TFieldIterator<FProperty> It(&Struct); It; ++It)
		{
			const TSharedPtr<FJsonValue> Value = Object.TryGetField(It->GetName());
			if (!Value)
			{
				continue;
			}
			if (const FStructProperty* Inner = CastField<FStructProperty>(*It))
			{
				if (Value->Type == EJson::Object)
				{
					ExpandVectors(*Value->AsObject(), *Inner->Struct);
				}
				else if (Value->Type == EJson::Array && Inner->Struct == TBaseStructure<FVector>::Get() && Value->AsArray().Num() == 3)
				{
					const TSharedRef<FJsonObject> Vector = MakeShared<FJsonObject>();
					Vector->SetNumberField(TEXT("X"), Value->AsArray()[0]->AsNumber());
					Vector->SetNumberField(TEXT("Y"), Value->AsArray()[1]->AsNumber());
					Vector->SetNumberField(TEXT("Z"), Value->AsArray()[2]->AsNumber());
					Object.SetObjectField(It->GetName(), Vector);
				}
			}
			else if (const FArrayProperty* Array = CastField<FArrayProperty>(*It); Array && Value->Type == EJson::Array)
			{
				if (const FStructProperty* Element = CastField<FStructProperty>(Array->Inner))
				{
					for (const TSharedPtr<FJsonValue>& Entry : Value->AsArray())
					{
						if (Entry->Type == EJson::Object) { ExpandVectors(*Entry->AsObject(), *Element->Struct); }
					}
				}
			}
		}
	}

	/** JsonObjectConverter ignores fields it does not know, which would hide typos in hand-written data. */
	void FindUnknownFields(const FJsonObject& Object, const UStruct& Struct, const FString& Where, TArray<FString>& Problems)
	{
		for (const auto& Entry : Object.Values)
		{
			const FString Key(Entry.Key);
			const FProperty* Property = FindFProperty<FProperty>(&Struct, *Key);
			if (!Property)
			{
				Problems.Add(FString::Printf(TEXT("%s: unknown field \"%s\" in %s."), *Where, *Key, *Struct.GetName()));
				continue;
			}
			if (const FStructProperty* Inner = CastField<FStructProperty>(Property); Inner && Entry.Value->Type == EJson::Object)
			{
				FindUnknownFields(*Entry.Value->AsObject(), *Inner->Struct, Where, Problems);
			}
			else if (const FArrayProperty* Array = CastField<FArrayProperty>(Property); Array && Entry.Value->Type == EJson::Array)
			{
				if (const FStructProperty* Element = CastField<FStructProperty>(Array->Inner))
				{
					for (const TSharedPtr<FJsonValue>& Value : Entry.Value->AsArray())
					{
						if (Value->Type == EJson::Object) { FindUnknownFields(*Value->AsObject(), *Element->Struct, Where, Problems); }
					}
				}
			}
		}
	}

	/** The element's own id if it has one, so that reordering lines does not invalidate their translations. */
	FString GetElementKey(const UScriptStruct& Struct, const void* Data, int32 Index)
	{
		static const FName IdFields[] = { TEXT("StageId"), TEXT("ObjectiveId"), TEXT("NodeId"), TEXT("ChoiceId"), TEXT("CharacterId"), TEXT("CompanionId"), TEXT("ItemId"), TEXT("ShopId"), TEXT("ConfigurationId"), TEXT("PartId"), TEXT("ColourId") };
		for (const FName Field : IdFields)
		{
			if (const FNameProperty* Property = FindFProperty<FNameProperty>(&Struct, Field))
			{
				const FName Id = Property->GetPropertyValue_InContainer(Data);
				if (!Id.IsNone()) { return Id.ToString(); }
			}
		}
		return FString::FromInt(Index);
	}

	/** Gives every text a stable localisation key (GDD 16.5). */
	void AssignTextKeys(const UStruct& Struct, void* Data, const FString& Namespace, const FString& Path)
	{
		for (TFieldIterator<FProperty> It(&Struct); It; ++It)
		{
			void* Value = It->ContainerPtrToValuePtr<void>(Data);
			const FString Key = Path.IsEmpty() ? It->GetName() : Path + TEXT(".") + It->GetName();
			if (const FTextProperty* Text = CastField<FTextProperty>(*It))
			{
				const FText Current = Text->GetPropertyValue(Value);
				if (!Current.IsEmpty())
				{
					Text->SetPropertyValue(Value, FText::AsLocalizable_Advanced(Namespace, Key, Current.ToString()));
				}
			}
			else if (const FStructProperty* Inner = CastField<FStructProperty>(*It))
			{
				AssignTextKeys(*Inner->Struct, Value, Namespace, Key);
			}
			else if (const FArrayProperty* Array = CastField<FArrayProperty>(*It))
			{
				if (const FStructProperty* Element = CastField<FStructProperty>(Array->Inner))
				{
					FScriptArrayHelper Helper(Array, Value);
					for (int32 Index = 0; Index < Helper.Num(); ++Index)
					{
						AssignTextKeys(*Element->Struct, Helper.GetRawPtr(Index), Namespace, Key + TEXT(".") + GetElementKey(*Element->Struct, Helper.GetRawPtr(Index), Index));
					}
				}
			}
		}
	}

	template <typename DataType>
	bool ReadJson(const FString& File, const FString& Namespace, DataType& Out, TArray<FString>& Problems)
	{
		const FString Name = FPaths::GetCleanFilename(File);
		FString Source;
		TSharedPtr<FJsonObject> Object;
		if (!FFileHelper::LoadFileToString(Source, *File))
		{
			Problems.Add(Name + TEXT(": could not be read."));
			return false;
		}
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Source);
		if (!FJsonSerializer::Deserialize(Reader, Object) || !Object)
		{
			Problems.Add(FString::Printf(TEXT("%s: %s"), *Name, *Reader->GetErrorMessage()));
			return false;
		}
		ExpandVectors(*Object, *DataType::StaticStruct());
		FindUnknownFields(*Object, *DataType::StaticStruct(), Name, Problems);
		FText Failure;
		if (!FJsonObjectConverter::JsonObjectToUStruct(Object.ToSharedRef(), &Out, 0, 0, false, &Failure))
		{
			Problems.Add(FString::Printf(TEXT("%s: %s"), *Name, *Failure.ToString()));
			return false;
		}
		AssignTextKeys(*DataType::StaticStruct(), &Out, Namespace, FString());
		return true;
	}

	TArray<FString> FindJson(const FString& Folder)
	{
		TArray<FString> Files;
		IFileManager::Get().FindFiles(Files, *(Folder / TEXT("*.json")), true, false);
		Files.Sort();
		return Files;
	}

	template <typename AssetClass, typename DataType>
	bool WriteAsset(const FString& PackageName, const DataType& Data)
	{
		bool bCreated = false;
		AssetClass* Asset = FindOrCreateAsset<AssetClass>(PackageName, bCreated);
		if (!bCreated && DataType::StaticStruct()->CompareScriptStruct(&Asset->Data, &Data, PPF_None))
		{
			return true;
		}
		Asset->Data = Data;
		return SpectreContentPipeline::SaveAsset(*Asset);
	}

	/** Reads every file of a folder into a map by id. The id must match the file name. */
	template <typename DataType>
	void ReadFolder(const FString& Folder, const FString& Namespace, FName DataType::* Id, TMap<FName, DataType>& Out, TArray<FString>& Problems)
	{
		for (const FString& File : FindJson(Folder))
		{
			const FString Name = FPaths::GetBaseFilename(File);
			DataType Data;
			if (ReadJson(Folder / File, Namespace + TEXT(".") + Name, Data, Problems))
			{
				if (Data.*Id != FName(Name)) { Problems.Add(File + TEXT(": the id must match the file name.")); }
				Out.Add(Data.*Id, MoveTemp(Data));
			}
		}
	}

	bool ReportProblems(const TCHAR* Step, const TArray<FString>& Problems)
	{
		for (const FString& Problem : Problems)
		{
			UE_LOG(LogSpectreContent, Error, TEXT("%s"), *Problem);
		}
		UE_CLOG(!Problems.IsEmpty(), LogSpectreContent, Error, TEXT("%s import stopped: %d problem(s), nothing was written."), Step, Problems.Num());
		return Problems.IsEmpty();
	}
}

bool SpectreContentPipeline::ImportNarrative()
{
	const FString Root = FPaths::ProjectDir() / TEXT("Narrative");
	TArray<FString> Problems;

	FSpectreCastData Cast;
	ReadJson(Root / TEXT("Cast.json"), TEXT("Spectre.Cast"), Cast, Problems);

	TArray<FSpectreQuestData> Quests;
	for (const FString& File : FindJson(Root / TEXT("Quests")))
	{
		const FString Id = FPaths::GetBaseFilename(File);
		FSpectreQuestData& Quest = Quests.AddDefaulted_GetRef();
		if (ReadJson(Root / TEXT("Quests") / File, TEXT("Spectre.Quest.") + Id, Quest, Problems))
		{
			if (Quest.QuestId != FName(Id)) { Problems.Add(File + TEXT(": QuestId must match the file name.")); }
			Problems.Append(SpectreNarrativeValidation::ValidateQuest(Quest));
		}
	}

	TArray<FSpectreDialogueData> Dialogues;
	for (const FString& File : FindJson(Root / TEXT("Dialogue")))
	{
		const FString Id = FPaths::GetBaseFilename(File);
		FSpectreDialogueData& Dialogue = Dialogues.AddDefaulted_GetRef();
		if (ReadJson(Root / TEXT("Dialogue") / File, TEXT("Spectre.Dialogue.") + Id, Dialogue, Problems))
		{
			if (Dialogue.DialogueId != FName(Id)) { Problems.Add(File + TEXT(": DialogueId must match the file name.")); }
			Problems.Append(SpectreNarrativeValidation::ValidateDialogue(Dialogue, &Cast));
		}
	}
	FSpectreEconomyData Economy;
	if (ReadJson(Root / TEXT("Economy.json"), TEXT("Spectre.Economy"), Economy, Problems)) { Problems.Append(FSpectreArmouryRules::Validate(Economy)); }
	FSpectreSaberCatalogue Catalogue;
	if (ReadJson(Root / TEXT("Lightsaber.json"), TEXT("Spectre.Lightsaber"), Catalogue, Problems)) { Problems.Append(FSpectreArmouryRules::Validate(Catalogue)); }
	Problems.Append(SpectreNarrativeValidation::ValidateReferences(Quests, Dialogues, Cast, Economy));

	if (!ReportProblems(TEXT("Narrative"), Problems))
	{
		return false;
	}

	bool bSaved = WriteAsset<USpectreCastAsset>(TEXT("/Game/Data/DA_Cast"), Cast);
	bSaved &= WriteAsset<USpectreEconomyAsset>(TEXT("/Game/Data/DA_Economy"), Economy);
	bSaved &= WriteAsset<USpectreSaberAsset>(TEXT("/Game/Data/DA_Lightsaber"), Catalogue);
	for (const FSpectreQuestData& Quest : Quests)
	{
		bSaved &= WriteAsset<USpectreQuestAsset>(TEXT("/Game/Quests/Q_") + Quest.QuestId.ToString(), Quest);
	}
	for (const FSpectreDialogueData& Dialogue : Dialogues)
	{
		bSaved &= WriteAsset<USpectreDialogueAsset>(TEXT("/Game/Dialogue/D_") + Dialogue.DialogueId.ToString(), Dialogue);
	}
	UE_LOG(LogSpectreContent, Display, TEXT("Narrative: %d cast members, %d quests, %d dialogues."), Cast.Members.Num(), Quests.Num(), Dialogues.Num());
	return bSaved;
}

// --- Combat ---

bool SpectreContentPipeline::ImportCombat()
{
	const FString Root = FPaths::ProjectDir() / TEXT("Combat");
	TArray<FString> Problems;
	FSpectreCombatDatabase Database;
	ReadJson(Root / TEXT("Tuning.json"), TEXT("Spectre.Combat"), Database.Tuning, Problems);
	ReadFolder(Root / TEXT("Movesets"), TEXT("Spectre.Moveset"), &FSpectreMoveset::MovesetId, Database.Movesets, Problems);
	ReadFolder(Root / TEXT("Combatants"), TEXT("Spectre.Combatant"), &FSpectreCombatantData::CombatantId, Database.Combatants, Problems);
	ReadFolder(Root / TEXT("Abilities"), TEXT("Spectre.Ability"), &FSpectreAbilityData::AbilityId, Database.Abilities, Problems);
	{
		// The assets keep what the files say; borrowed moves are filled in when the game loads them.
		FSpectreCombatDatabase Linked = Database;
		Linked.Link();
		Problems.Append(SpectreCombatValidation::Validate(Linked));
	}
	if (!ReportProblems(TEXT("Combat"), Problems))
	{
		return false;
	}

	bool bSaved = WriteAsset<USpectreCombatTuningAsset>(TEXT("/Game/Combat/DA_CombatTuning"), Database.Tuning);
	for (const auto& Entry : Database.Movesets) { bSaved &= WriteAsset<USpectreMovesetAsset>(TEXT("/Game/Combat/Movesets/MS_") + Entry.Key.ToString(), Entry.Value); }
	for (const auto& Entry : Database.Combatants) { bSaved &= WriteAsset<USpectreCombatantAsset>(TEXT("/Game/Combat/Combatants/CB_") + Entry.Key.ToString(), Entry.Value); }
	for (const auto& Entry : Database.Abilities) { bSaved &= WriteAsset<USpectreAbilityAsset>(TEXT("/Game/Combat/Abilities/FA_") + Entry.Key.ToString(), Entry.Value); }
	UE_LOG(LogSpectreContent, Display, TEXT("Combat: %d movesets, %d combatants, %d abilities."), Database.Movesets.Num(), Database.Combatants.Num(), Database.Abilities.Num());
	return bSaved;
}

// --- Input ---

namespace
{
	struct FInputBuilder
	{
		bool bSaved = true;

		UInputAction* Action(const TCHAR* Name, EInputActionValueType Type, bool bWhenPaused = false)
		{
			bool bCreated = false;
			UInputAction* Result = FindOrCreateAsset<UInputAction>(FString(TEXT("/Game/Input/Actions/")) + Name, bCreated);
			Result->ValueType = Type;
			Result->bTriggerWhenPaused = bWhenPaused;
			bSaved &= SpectreContentPipeline::SaveAsset(*Result);
			return Result;
		}

		UInputMappingContext* Context(const TCHAR* Name)
		{
			bool bCreated = false;
			UInputMappingContext* Result = FindOrCreateAsset<UInputMappingContext>(FString(TEXT("/Game/Input/")) + Name, bCreated);
			Result->UnmapAll();
			return Result;
		}

		template <typename ModifierClass>
		static ModifierClass* Modifier(UInputMappingContext& Context, FEnhancedActionKeyMapping& Mapping)
		{
			ModifierClass* Result = NewObject<ModifierClass>(&Context);
			Mapping.Modifiers.Add(Result);
			return Result;
		}
	};
}

bool SpectreContentPipeline::BuildInput(bool bRebuild)
{
	const FString ConfigPackage = TEXT("/Game/Input/DA_SpectreInput");
	if (!bRebuild && FPackageName::DoesPackageExist(ConfigPackage))
	{
		UE_LOG(LogSpectreContent, Display, TEXT("Input: kept the existing assets."));
		return true;
	}

	FInputBuilder Build;
	bool bCreated = false;
	USpectreInputConfig* Config = FindOrCreateAsset<USpectreInputConfig>(ConfigPackage, bCreated);

	Config->Move = Build.Action(TEXT("IA_Move"), EInputActionValueType::Axis2D);
	Config->Look = Build.Action(TEXT("IA_Look"), EInputActionValueType::Axis2D);
	Config->Jump = Build.Action(TEXT("IA_Jump"), EInputActionValueType::Boolean);
	Config->Sprint = Build.Action(TEXT("IA_Sprint"), EInputActionValueType::Boolean);
	Config->Walk = Build.Action(TEXT("IA_Walk"), EInputActionValueType::Boolean);
	Config->Crouch = Build.Action(TEXT("IA_Crouch"), EInputActionValueType::Boolean);
	Config->Interact = Build.Action(TEXT("IA_Interact"), EInputActionValueType::Boolean);
	Config->OpenMenu = Build.Action(TEXT("IA_OpenMenu"), EInputActionValueType::Boolean);
	Config->OpenJournal = Build.Action(TEXT("IA_OpenJournal"), EInputActionValueType::Boolean);
	Config->DrawWeapon = Build.Action(TEXT("IA_DrawWeapon"), EInputActionValueType::Boolean);
	Config->Attack = Build.Action(TEXT("IA_Attack"), EInputActionValueType::Boolean);
	Config->HeavyAttack = Build.Action(TEXT("IA_HeavyAttack"), EInputActionValueType::Boolean);
	Config->Guard = Build.Action(TEXT("IA_Guard"), EInputActionValueType::Boolean);
	Config->Dodge = Build.Action(TEXT("IA_Dodge"), EInputActionValueType::Boolean);
	Config->ForcePush = Build.Action(TEXT("IA_ForcePush"), EInputActionValueType::Boolean);
	Config->ForcePull = Build.Action(TEXT("IA_ForcePull"), EInputActionValueType::Boolean);
	Config->LockOn = Build.Action(TEXT("IA_LockOn"), EInputActionValueType::Boolean);
	Config->SwitchTarget = Build.Action(TEXT("IA_SwitchTarget"), EInputActionValueType::Axis1D);
	Config->SwapWeapon = Build.Action(TEXT("IA_SwapWeapon"), EInputActionValueType::Boolean);
	Config->UseItem = Build.Action(TEXT("IA_UseItem"), EInputActionValueType::Boolean);
	Config->NextItem = Build.Action(TEXT("IA_NextItem"), EInputActionValueType::Boolean);
	Config->OpenLoadout = Build.Action(TEXT("IA_OpenLoadout"), EInputActionValueType::Boolean);
	Config->DialogueAdvance = Build.Action(TEXT("IA_DialogueAdvance"), EInputActionValueType::Boolean);
	Config->DialogueNavigate = Build.Action(TEXT("IA_DialogueNavigate"), EInputActionValueType::Axis1D);
	Config->DialogueSelect = Build.Action(TEXT("IA_DialogueSelect"), EInputActionValueType::Axis1D);

	UInputMappingContext* Explore = Build.Context(TEXT("IMC_Exploration"));
	Config->ExplorationContext = Explore;
	{
		// Keys are one-dimensional: swizzling turns "right" into "forward", negating reverses it.
		auto MapMove = [&](FKey Key, bool bForwardAxis, bool bReverse)
		{
			FEnhancedActionKeyMapping& Mapping = Explore->MapKey(Config->Move, Key);
			if (bReverse) { FInputBuilder::Modifier<UInputModifierNegate>(*Explore, Mapping); }
			if (bForwardAxis) { FInputBuilder::Modifier<UInputModifierSwizzleAxis>(*Explore, Mapping); }
		};
		MapMove(EKeys::W, true, false);
		MapMove(EKeys::S, true, true);
		MapMove(EKeys::A, false, true);
		MapMove(EKeys::D, false, false);
		FInputBuilder::Modifier<UInputModifierDeadZone>(*Explore, Explore->MapKey(Config->Move, EKeys::Gamepad_Left2D));

		UInputModifierNegate* MouseUp = FInputBuilder::Modifier<UInputModifierNegate>(*Explore, Explore->MapKey(Config->Look, EKeys::Mouse2D));
		MouseUp->bX = false;
		MouseUp->bZ = false;

		FEnhancedActionKeyMapping& Stick = Explore->MapKey(Config->Look, EKeys::Gamepad_Right2D);
		FInputBuilder::Modifier<UInputModifierDeadZone>(*Explore, Stick);
		FInputBuilder::Modifier<UInputModifierScaleByDeltaTime>(*Explore, Stick);
		// Degrees per second, before the engine's 2.5x look scale.
		FInputBuilder::Modifier<UInputModifierScalar>(*Explore, Stick)->Scalar = FVector(72.f, -48.f, 1.f);

		for (const TPair<UInputAction*, FKey>& Key : TArray<TPair<UInputAction*, FKey>>{
			{ Config->Jump, EKeys::SpaceBar }, { Config->Jump, EKeys::Gamepad_FaceButton_Bottom },
			{ Config->Sprint, EKeys::LeftShift }, { Config->Sprint, EKeys::Gamepad_LeftThumbstick },
			{ Config->Walk, EKeys::CapsLock },
			{ Config->Crouch, EKeys::LeftControl }, { Config->Crouch, EKeys::C }, { Config->Crouch, EKeys::Gamepad_FaceButton_Right },
			{ Config->Interact, EKeys::E }, { Config->Interact, EKeys::Gamepad_FaceButton_Left },
			// Escape stops Play In Editor, so P opens the menu there.
			{ Config->OpenMenu, EKeys::Escape }, { Config->OpenMenu, EKeys::P }, { Config->OpenMenu, EKeys::Gamepad_Special_Right },
			{ Config->OpenJournal, EKeys::J }, { Config->OpenJournal, EKeys::Gamepad_Special_Left },
			{ Config->OpenLoadout, EKeys::I },
			{ Config->SwapWeapon, EKeys::X }, { Config->SwapWeapon, EKeys::Gamepad_DPad_Down },
			{ Config->UseItem, EKeys::G }, { Config->UseItem, EKeys::Gamepad_DPad_Right },
			{ Config->NextItem, EKeys::B }, { Config->NextItem, EKeys::Gamepad_DPad_Left } })
		{
			Explore->MapKey(Key.Key, Key.Value);
		}
	}

	// Combat lies on top of Exploration: what it does not mention - moving, looking, jumping, using things - stays as it is.
	UInputMappingContext* Fight = Build.Context(TEXT("IMC_Combat"));
	Config->CombatContext = Fight;
	{
		for (const FKey& Key : { EKeys::T, EKeys::LeftMouseButton, EKeys::Gamepad_DPad_Up }) { Explore->MapKey(Config->DrawWeapon, Key); }
		for (const TPair<UInputAction*, FKey>& Key : TArray<TPair<UInputAction*, FKey>>{
			{ Config->DrawWeapon, EKeys::T }, { Config->DrawWeapon, EKeys::Gamepad_DPad_Up },
			{ Config->Attack, EKeys::LeftMouseButton }, { Config->Attack, EKeys::Gamepad_RightShoulder },
			{ Config->HeavyAttack, EKeys::F }, { Config->HeavyAttack, EKeys::ThumbMouseButton2 }, { Config->HeavyAttack, EKeys::Gamepad_RightTrigger },
			{ Config->Guard, EKeys::RightMouseButton }, { Config->Guard, EKeys::Gamepad_LeftShoulder },
			// Not Alt: Alt+S would end up in the editor's own shortcuts while playing there.
			{ Config->Dodge, EKeys::C }, { Config->Dodge, EKeys::ThumbMouseButton }, { Config->Dodge, EKeys::Gamepad_FaceButton_Right },
			{ Config->ForcePush, EKeys::Q }, { Config->ForcePush, EKeys::Gamepad_LeftTrigger },
			{ Config->ForcePull, EKeys::R }, { Config->ForcePull, EKeys::Gamepad_FaceButton_Top },
			{ Config->LockOn, EKeys::Tab }, { Config->LockOn, EKeys::MiddleMouseButton }, { Config->LockOn, EKeys::Gamepad_RightThumbstick },
			{ Config->SwitchTarget, EKeys::MouseWheelAxis } })
		{
			Fight->MapKey(Key.Key, Key.Value);
		}
		// On a gamepad a flick of the right stick changes the target: see USpectreTargetingComponent::HandleLook.
	}

	UInputMappingContext* Talk = Build.Context(TEXT("IMC_Dialogue"));
	Config->DialogueContext = Talk;
	{
		for (const FKey& Key : { EKeys::E, EKeys::SpaceBar, EKeys::Enter, EKeys::Gamepad_FaceButton_Bottom })
		{
			Talk->MapKey(Config->DialogueAdvance, Key);
		}
		for (const FKey& Key : { EKeys::Down, EKeys::S, EKeys::Gamepad_DPad_Down })
		{
			Talk->MapKey(Config->DialogueNavigate, Key);
		}
		for (const FKey& Key : { EKeys::Up, EKeys::W, EKeys::Gamepad_DPad_Up })
		{
			FInputBuilder::Modifier<UInputModifierNegate>(*Talk, Talk->MapKey(Config->DialogueNavigate, Key));
		}
		const FKey Numbers[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine };
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Numbers); ++Index)
		{
			FInputBuilder::Modifier<UInputModifierScalar>(*Talk, Talk->MapKey(Config->DialogueSelect, Numbers[Index]))->Scalar = FVector(Index + 1);
		}
	}

	Build.bSaved &= SaveAsset(*Explore);
	Build.bSaved &= SaveAsset(*Fight);
	Build.bSaved &= SaveAsset(*Talk);
	Build.bSaved &= SaveAsset(*Config);
	return Build.bSaved;
}
