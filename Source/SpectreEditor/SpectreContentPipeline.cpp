// Star Wars: The Spectre - builds content assets from their sources.

#include "SpectreContentPipeline.h"
#include "Armoury/SpectreArmouryRules.h"
#include "AssetRegistry/AssetRegistryModule.h"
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
	const bool bInput = FParse::Param(*Params, TEXT("Input"));
	const bool bGreybox = FParse::Param(*Params, TEXT("Greybox"));
	const bool bAll = !bNarrative && !bInput && !bGreybox;
	const bool bRebuild = FParse::Param(*Params, TEXT("Rebuild"));

	bool bSucceeded = true;
	if (bAll || bNarrative) { bSucceeded &= SpectreContentPipeline::ImportNarrative(); }
	if (bAll || bInput) { bSucceeded &= SpectreContentPipeline::BuildInput(bRebuild); }
	if (bAll || bGreybox) { bSucceeded &= SpectreContentPipeline::BuildGreybox(bRebuild); }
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

	if (!Problems.IsEmpty())
	{
		for (const FString& Problem : Problems)
		{
			UE_LOG(LogSpectreContent, Error, TEXT("%s"), *Problem);
		}
		UE_LOG(LogSpectreContent, Error, TEXT("Narrative import stopped: %d problem(s), nothing was written."), Problems.Num());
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
			{ Config->OpenJournal, EKeys::J }, { Config->OpenJournal, EKeys::Gamepad_Special_Left } })
		{
			Explore->MapKey(Key.Key, Key.Value);
		}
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
	Build.bSaved &= SaveAsset(*Talk);
	Build.bSaved &= SaveAsset(*Config);
	return Build.bSaved;
}
