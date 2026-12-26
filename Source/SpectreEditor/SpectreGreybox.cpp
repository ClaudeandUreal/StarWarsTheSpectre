// Star Wars: The Spectre - greybox maps for the technical foundation (GDD 19, phase 1).

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Editor.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PointLight.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Misc/PackageName.h"
#include "Player/SpectreGameMode.h"
#include "SpectreContentPipeline.h"
#include "Story/SpectreGameplayTags.h"
#include "World/SpectreConditionComponent.h"
#include "World/SpectreWorldActors.h"

#define LOCTEXT_NAMESPACE "SpectreGreybox"

namespace
{
	/** Heights that the player's movement settings depend on. Jump height is about 130, standing height 184, crouched 112. */
	constexpr float WallHeight = 500.f;
	constexpr float Thick = 50.f;
	constexpr float PitDepth = 100.f;
	constexpr float CrouchClearance = 145.f;
	constexpr float NpcHeight = 94.f;

	struct FPalette
	{
		UMaterialInterface* Stone = nullptr;
		UMaterialInterface* DarkStone = nullptr;
		UMaterialInterface* Bronze = nullptr;
		UMaterialInterface* Metal = nullptr;
		UMaterialInterface* Cloth = nullptr;
		UMaterialInterface* Glow = nullptr;
	};

	template <typename AssetClass>
	AssetClass* NewAsset(const FString& PackageName)
	{
		return NewObject<AssetClass>(CreatePackage(*PackageName), *FPackageName::GetShortName(PackageName), RF_Public | RF_Standalone);
	}

	FPalette BuildPalette()
	{
		const FString Folder = TEXT("/Game/Greybox/");
		auto Existing = [](const FString& PackageName) -> UMaterialInterface*
		{
			return FPackageName::DoesPackageExist(PackageName) ? LoadObject<UMaterialInterface>(nullptr, *(PackageName + TEXT(".") + FPackageName::GetShortName(PackageName))) : nullptr;
		};
		auto Tint = [&](const TCHAR* Name, FLinearColor Colour) -> UMaterialInterface*
		{
			if (UMaterialInterface* Found = Existing(Folder + Name)) { return Found; }
			UMaterialInstanceConstant* Instance = NewAsset<UMaterialInstanceConstant>(Folder + Name);
			Instance->SetParentEditorOnly(LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")));
			UMaterialEditingLibrary::SetMaterialInstanceVectorParameterValue(Instance, TEXT("Color"), Colour);
			SpectreContentPipeline::SaveAsset(*Instance);
			return Instance;
		};

		FPalette Palette;
		Palette.Stone = Tint(TEXT("MI_Stone"), FLinearColor(0.60f, 0.55f, 0.46f));
		Palette.DarkStone = Tint(TEXT("MI_DarkStone"), FLinearColor(0.26f, 0.235f, 0.2f));
		Palette.Bronze = Tint(TEXT("MI_Bronze"), FLinearColor(0.32f, 0.17f, 0.06f));
		Palette.Metal = Tint(TEXT("MI_Metal"), FLinearColor(0.2f, 0.23f, 0.27f));
		Palette.Cloth = Tint(TEXT("MI_Cloth"), FLinearColor(0.07f, 0.13f, 0.28f));

		Palette.Glow = Existing(Folder + TEXT("M_Glow"));
		if (!Palette.Glow)
		{
			UMaterial* Glow = NewAsset<UMaterial>(Folder + TEXT("M_Glow"));
			Glow->SetShadingModel(MSM_Unlit);
			UMaterialExpressionVectorParameter* Colour = CastChecked<UMaterialExpressionVectorParameter>(UMaterialEditingLibrary::CreateMaterialExpression(Glow, UMaterialExpressionVectorParameter::StaticClass(), -300, 0));
			Colour->ParameterName = TEXT("Color");
			Colour->DefaultValue = FLinearColor(0.6f, 2.4f, 6.f);
			UMaterialEditingLibrary::ConnectMaterialProperty(Colour, FString(), MP_EmissiveColor);
			UMaterialEditingLibrary::RecompileMaterial(Glow);
			SpectreContentPipeline::SaveAsset(*Glow);
			Palette.Glow = Glow;
		}
		return Palette;
	}

	FSpectreCondition Condition(ESpectreConditionType Type, FName Id = NAME_None, FName SubId = NAME_None, bool bNot = false)
	{
		FSpectreCondition Result;
		Result.Type = Type;
		Result.Id = Id;
		Result.SubId = SubId;
		Result.bNot = bNot;
		return Result;
	}

	FSpectreCondition FlagCondition(const FGameplayTag& Flag, bool bNot = false)
	{
		FSpectreCondition Result = Condition(ESpectreConditionType::HasFlag, NAME_None, NAME_None, bNot);
		Result.Flag = Flag;
		return Result;
	}

	/** Builds one map out of boxes given by their corners, in centimetres. */
	class FGreyboxMap
	{
	public:
		FGreyboxMap(const FString& PackageName, const FPalette& InPalette)
			: Palette(InPalette)
		{
			UPackage* Package = CreatePackage(*PackageName);
			// The map replaces whatever file has this name; without this, saving refuses because that file was never loaded.
			Package->MarkAsFullyLoaded();
			World = UWorld::CreateWorld(EWorldType::Inactive, false, *FPackageName::GetShortName(PackageName), Package, true);
			World->SetFlags(RF_Public | RF_Standalone);
			World->GetWorldSettings()->DefaultGameMode = ASpectreGameMode::StaticClass();
			Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
			Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		}

		bool Save()
		{
			const bool bSaved = SpectreContentPipeline::SaveAsset(*World);
			World->DestroyWorld(false);
			World->RemoveFromRoot();
			return bSaved;
		}

		template <typename ActorClass>
		ActorClass* Spawn(const FString& Label, const FVector& Location, const FRotator& Rotation = FRotator::ZeroRotator)
		{
			FActorSpawnParameters Parameters;
			Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			ActorClass* Actor = World->SpawnActor<ActorClass>(Location, Rotation, Parameters);
			Actor->SetActorLabel(Label);
			return Actor;
		}

		void Shape(const FString& Label, UStaticMesh* Mesh, const FVector& Min, const FVector& Max, UMaterialInterface* Material)
		{
			AStaticMeshActor* Actor = Spawn<AStaticMeshActor>(Label, (Min + Max) * 0.5);
			Actor->GetStaticMeshComponent()->SetStaticMesh(Mesh);
			Actor->GetStaticMeshComponent()->SetMaterial(0, Material);
			Actor->SetActorScale3D((Max - Min) / 100.0);
			Actor->SetFolderPath(TEXT("Greybox"));
		}

		void Box(const FString& Label, const FVector& Min, const FVector& Max, UMaterialInterface* Material) { Shape(Label, Cube, Min, Max, Material); }

		void Column(const FString& Label, FVector2D Centre, float Width, float Bottom, float Top, UMaterialInterface* Material)
		{
			Shape(Label, Cylinder, FVector(Centre - FVector2D(Width / 2.f), Bottom), FVector(Centre + FVector2D(Width / 2.f), Top), Material);
		}

		/** A wall facing along X, spanning Y, with an optional doorway. */
		void WallX(const FString& Label, float X, float Y0, float Y1, float Height, float DoorY = 0.f, float DoorWidth = 0.f, float DoorHeight = 0.f)
		{
			if (DoorWidth <= 0.f)
			{
				Box(Label, FVector(X, Y0, 0.f), FVector(X + Thick, Y1, Height), Palette.Stone);
				return;
			}
			Box(Label + TEXT("_A"), FVector(X, Y0, 0.f), FVector(X + Thick, DoorY - DoorWidth / 2.f, Height), Palette.Stone);
			Box(Label + TEXT("_B"), FVector(X, DoorY + DoorWidth / 2.f, 0.f), FVector(X + Thick, Y1, Height), Palette.Stone);
			Box(Label + TEXT("_Lintel"), FVector(X, DoorY - DoorWidth / 2.f, DoorHeight), FVector(X + Thick, DoorY + DoorWidth / 2.f, Height), Palette.Stone);
		}

		/** A wall facing along Y, spanning X, with any number of doorways of one size. Doors must be sorted. */
		void WallY(const FString& Label, float Y, float X0, float X1, float Height, const TArray<float>& Doors = {}, float DoorWidth = 300.f, float DoorHeight = 350.f)
		{
			float From = X0;
			for (int32 Index = 0; Index <= Doors.Num(); ++Index)
			{
				const float To = Doors.IsValidIndex(Index) ? Doors[Index] - DoorWidth / 2.f : X1;
				Box(FString::Printf(TEXT("%s_%d"), *Label, Index), FVector(From, Y, 0.f), FVector(To, Y + Thick, Height), Palette.Stone);
				if (Doors.IsValidIndex(Index))
				{
					Box(FString::Printf(TEXT("%s_Lintel%d"), *Label, Index), FVector(To, Y, DoorHeight), FVector(To + DoorWidth, Y + Thick, Height), Palette.Stone);
					From = To + DoorWidth;
				}
			}
		}

		/** A wall along X with tall openings. The sill is higher than the player can jump. */
		void WindowWallY(const FString& Label, float Y, float X0, float X1, float Height, float Spacing)
		{
			constexpr float Sill = 190.f;
			const float Head = Height - 60.f;
			Box(Label + TEXT("_Sill"), FVector(X0, Y, 0.f), FVector(X1, Y + Thick, Sill), Palette.Stone);
			Box(Label + TEXT("_Head"), FVector(X0, Y, Head), FVector(X1, Y + Thick, Height), Palette.Stone);
			const int32 Piers = FMath::Max(1, FMath::RoundToInt32((X1 - X0) / Spacing));
			for (int32 Index = 0; Index <= Piers; ++Index)
			{
				const float X = FMath::Lerp(X0 + 30.f, X1 - 30.f, static_cast<float>(Index) / Piers);
				Box(FString::Printf(TEXT("%s_Pier%d"), *Label, Index), FVector(X - 30.f, Y, Sill), FVector(X + 30.f, Y + Thick, Head), Palette.Stone);
			}
		}

		void Lamp(const FVector& Location, FLinearColor Colour, float Intensity, float Radius)
		{
			UPointLightComponent* Light = Spawn<APointLight>(TEXT("Lamp"), Location)->PointLightComponent;
			Light->SetMobility(EComponentMobility::Movable);
			Light->SetIntensityUnits(ELightUnits::Candelas);
			Light->SetIntensity(Intensity);
			Light->SetAttenuationRadius(Radius);
			Light->SetLightColor(Colour);
			Light->SetSourceRadius(20.f);
		}

		void Daylight(const FRotator& SunAngle)
		{
			UDirectionalLightComponent* Sun = CastChecked<UDirectionalLightComponent>(Spawn<ADirectionalLight>(TEXT("Sun"), FVector(0.f, 0.f, 2000.f), SunAngle)->GetLightComponent());
			Sun->SetMobility(EComponentMobility::Movable);
			Sun->SetIntensity(7.f);
			Sun->SetLightColor(FLinearColor(1.f, 0.9f, 0.76f));
			Sun->SetAtmosphereSunLight(true);

			Spawn<ASkyAtmosphere>(TEXT("SkyAtmosphere"), FVector::ZeroVector);
			USkyLightComponent* Sky = Spawn<ASkyLight>(TEXT("SkyLight"), FVector(0.f, 0.f, 1500.f))->GetLightComponent();
			Sky->SetMobility(EComponentMobility::Movable);
			Sky->SetRealTimeCapture(true);
			Spawn<AExponentialHeightFog>(TEXT("HeightFog"), FVector(0.f, 0.f, -1500.f))->GetComponent()->SetFogDensity(0.008f);

			// A narrow exposure range keeps blade colours recognisable from room to room (GDD 5.4).
			APostProcessVolume* Post = Spawn<APostProcessVolume>(TEXT("PostProcess"), FVector::ZeroVector);
			Post->bUnbound = true;
			Post->Settings.bOverride_AutoExposureMinBrightness = true;
			Post->Settings.AutoExposureMinBrightness = -0.5f;
			Post->Settings.bOverride_AutoExposureMaxBrightness = true;
			Post->Settings.AutoExposureMaxBrightness = 2.5f;
			Post->Settings.bOverride_AutoExposureBias = true;
			Post->Settings.AutoExposureBias = 0.4f;
			Post->Settings.bOverride_BloomIntensity = true;
			Post->Settings.BloomIntensity = 0.5f;
		}

		ASpectreNPC* Npc(FName CharacterId, const FVector2D& Location, float Yaw, FLinearColor Colour, TArray<FSpectreCondition> PresentWhen, TArray<FSpectreConditionalDialogue> Dialogues)
		{
			ASpectreNPC* Actor = Spawn<ASpectreNPC>(TEXT("NPC_") + CharacterId.ToString(), FVector(Location, NpcHeight), FRotator(0.f, Yaw, 0.f));
			Actor->CharacterId = CharacterId;
			Actor->PlaceholderColour = Colour;
			Actor->PresentWhen->Conditions = MoveTemp(PresentWhen);
			Actor->Dialogues = MoveTemp(Dialogues);
			Actor->SetFolderPath(TEXT("Characters"));
			Actor->RerunConstructionScripts();
			return Actor;
		}

		ASpectreInteractableProp* Prop(const FString& Label, const FVector& Min, const FVector& Max, UMaterialInterface* Material, const FText& Prompt, FName DialogueId, TArray<FSpectreCondition> UsableWhen)
		{
			ASpectreInteractableProp* Actor = Spawn<ASpectreInteractableProp>(Label, (Min + Max) * 0.5);
			Actor->SetActorScale3D((Max - Min) / 100.0);
			Actor->Mesh->SetMaterial(0, Material);
			Actor->Prompt = Prompt;
			Actor->DialogueId = DialogueId;
			Actor->UsableWhen->Conditions = MoveTemp(UsableWhen);
			Actor->SetFolderPath(TEXT("Interactive"));
			return Actor;
		}

		void Trigger(FName EventId, const FVector& Min, const FVector& Max, float MinimumSpeed = 0.f)
		{
			ASpectreQuestTrigger* Actor = Spawn<ASpectreQuestTrigger>(TEXT("Trigger_") + EventId.ToString(), (Min + Max) * 0.5);
			Actor->Box->SetBoxExtent((Max - Min) * 0.5);
			Actor->EventId = EventId;
			Actor->MinimumSpeed = MinimumSpeed;
			Actor->SetFolderPath(TEXT("Interactive"));
		}

		/** Slides sideways into the wall it stands in. */
		void Door(const FString& Label, const FVector& Min, const FVector& Max, const FVector& OpenOffset, TArray<FSpectreCondition> OpenWhen)
		{
			ASpectreDoor* Actor = Spawn<ASpectreDoor>(Label, (Min + Max) * 0.5);
			Actor->Panel->SetRelativeScale3D((Max - Min) / 100.0);
			Actor->Panel->SetMaterial(0, Palette.Bronze);
			Actor->OpenOffset = OpenOffset;
			Actor->OpenWhen->Conditions = MoveTemp(OpenWhen);
			Actor->SetFolderPath(TEXT("Interactive"));
		}

		const FPalette& Palette;

	private:
		UWorld* World = nullptr;
		UStaticMesh* Cube = nullptr;
		UStaticMesh* Cylinder = nullptr;
	};

	const FName MissionPromise(TEXT("M1_1_NameAndPromise"));
	const FName MissionDoubt(TEXT("M1_2_DisillusionedJedi"));
	const FName MissionBriefing(TEXT("M1_3_WarBriefing"));

	/**
	 * Training hall -> movement gallery -> atrium, with the briefing room to the north and the healers' wing and archives
	 * to the south. X runs east, Y runs north.
	 */
	bool BuildJediTemple(const FPalette& P)
	{
		using EType = ESpectreConditionType;
		FGreyboxMap Map(TEXT("/Game/Levels/Coruscant/L_JediTemple"), P);
		Map.Daylight(FRotator(-48.f, -62.f, 0.f));
		Map.Box(TEXT("Plateau"), FVector(-20000.f, -20000.f, -1600.f), FVector(27000.f, 20000.f, -1500.f), P.DarkStone);

		// Training hall, open to the sky between the colonnades.
		Map.Box(TEXT("Hall_Floor"), FVector(-1250.f, -1050.f, -50.f), FVector(1250.f, 1050.f, 0.f), P.DarkStone);
		Map.Box(TEXT("Hall_Mat"), FVector(-420.f, -420.f, 0.f), FVector(420.f, 420.f, 4.f), P.Cloth);
		Map.WallX(TEXT("Hall_West"), -1250.f, -1050.f, 1050.f, WallHeight);
		Map.WallX(TEXT("Hall_East"), 1200.f, -1050.f, 1050.f, WallHeight, 0.f, 300.f, 350.f);
		Map.WindowWallY(TEXT("Hall_North"), 1000.f, -1200.f, 1200.f, WallHeight, 400.f);
		Map.WindowWallY(TEXT("Hall_South"), -1050.f, -1200.f, 1200.f, WallHeight, 400.f);
		Map.Box(TEXT("Hall_RoofNorth"), FVector(-1250.f, 600.f, WallHeight), FVector(1250.f, 1050.f, WallHeight + 40.f), P.Stone);
		Map.Box(TEXT("Hall_RoofSouth"), FVector(-1250.f, -1050.f, WallHeight), FVector(1250.f, -600.f, WallHeight + 40.f), P.Stone);
		for (int32 Index = -2; Index <= 2; ++Index)
		{
			Map.Column(FString::Printf(TEXT("Hall_ColumnN%d"), Index + 2), FVector2D(Index * 450.f, 650.f), 80.f, 0.f, WallHeight, P.Stone);
			Map.Column(FString::Printf(TEXT("Hall_ColumnS%d"), Index + 2), FVector2D(Index * 450.f, -650.f), 80.f, 0.f, WallHeight, P.Stone);
		}
		for (int32 Index = 0; Index < 3; ++Index)
		{
			const FVector2D Post(700.f, -500.f + Index * 160.f);
			Map.Column(FString::Printf(TEXT("Hall_TrainingPost%d"), Index), Post, 34.f, 0.f, 175.f, P.Bronze);
		}
		Map.Spawn<APlayerStart>(TEXT("PlayerStart"), FVector(-900.f, 0.f, 100.f));

		// Movement gallery: walk, jump the channel, duck the beam, sprint the last stretch.
		Map.Box(TEXT("Gallery_FloorA"), FVector(1250.f, -300.f, -150.f), FVector(2200.f, 300.f, 0.f), P.DarkStone);
		Map.Box(TEXT("Gallery_Channel"), FVector(2200.f, -300.f, -150.f), FVector(2500.f, 300.f, -PitDepth), P.Cloth);
		Map.Box(TEXT("Gallery_FloorB"), FVector(2500.f, -300.f, -150.f), FVector(4800.f, 300.f, 0.f), P.DarkStone);
		Map.WindowWallY(TEXT("Gallery_South"), -300.f, 1250.f, 4800.f, WallHeight, 450.f);
		Map.WallY(TEXT("Gallery_North"), 250.f, 1250.f, 4800.f, WallHeight);
		Map.Box(TEXT("Gallery_Roof"), FVector(1250.f, -300.f, WallHeight), FVector(4800.f, 300.f, WallHeight + 40.f), P.Stone);
		Map.Box(TEXT("Gallery_Beam"), FVector(3000.f, -250.f, CrouchClearance), FVector(3200.f, 250.f, WallHeight), P.Bronze);
		Map.Trigger(TEXT("Temple.Course.Walk"), FVector(1500.f, -250.f, 0.f), FVector(1700.f, 250.f, 300.f));
		Map.Trigger(TEXT("Temple.Course.Jump"), FVector(2560.f, -250.f, 0.f), FVector(2700.f, 250.f, 300.f));
		Map.Trigger(TEXT("Temple.Course.Crouch"), FVector(3240.f, -250.f, 0.f), FVector(3380.f, 250.f, 300.f));
		Map.Trigger(TEXT("Temple.Course.Sprint"), FVector(4450.f, -250.f, 0.f), FVector(4600.f, 250.f, 300.f), 600.f);

		// Atrium.
		constexpr float AtriumHeight = 700.f;
		Map.Box(TEXT("Atrium_Floor"), FVector(4800.f, -1250.f, -50.f), FVector(7250.f, 1250.f, 0.f), P.DarkStone);
		Map.WallX(TEXT("Atrium_West"), 4800.f, -1250.f, 1250.f, AtriumHeight, 0.f, 400.f, 400.f);
		Map.WallX(TEXT("Atrium_East"), 7200.f, -1250.f, 1250.f, AtriumHeight);
		Map.WallY(TEXT("Atrium_North"), 1200.f, 4850.f, 7200.f, AtriumHeight, { 6000.f });
		Map.WallY(TEXT("Atrium_South"), -1250.f, 4850.f, 7200.f, AtriumHeight, { 5400.f, 6600.f });
		Map.Box(TEXT("Atrium_RoofNorth"), FVector(4800.f, 750.f, AtriumHeight), FVector(7250.f, 1250.f, AtriumHeight + 40.f), P.Stone);
		Map.Box(TEXT("Atrium_RoofSouth"), FVector(4800.f, -1250.f, AtriumHeight), FVector(7250.f, -750.f, AtriumHeight + 40.f), P.Stone);
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const float X = 5250.f + Index * 500.f;
			Map.Column(FString::Printf(TEXT("Atrium_ColumnN%d"), Index), FVector2D(X, 780.f), 100.f, 0.f, AtriumHeight, P.Stone);
			Map.Column(FString::Printf(TEXT("Atrium_ColumnS%d"), Index), FVector2D(X, -780.f), 100.f, 0.f, AtriumHeight, P.Stone);
		}
		Map.Column(TEXT("Atrium_PoolRim"), FVector2D(6000.f, 0.f), 620.f, 0.f, 45.f, P.Stone);
		Map.Column(TEXT("Atrium_Pool"), FVector2D(6000.f, 0.f), 560.f, 40.f, 48.f, P.Cloth);
		Map.Column(TEXT("Atrium_Monument"), FVector2D(6000.f, 0.f), 130.f, 45.f, 420.f, P.Bronze);

		// Briefing room.
		Map.Box(TEXT("Briefing_Floor"), FVector(5350.f, 1250.f, -50.f), FVector(6650.f, 2500.f, 0.f), P.Metal);
		Map.WallX(TEXT("Briefing_West"), 5350.f, 1250.f, 2500.f, WallHeight);
		Map.WallX(TEXT("Briefing_East"), 6600.f, 1250.f, 2500.f, WallHeight);
		Map.WallY(TEXT("Briefing_North"), 2450.f, 5400.f, 6600.f, WallHeight);
		Map.Box(TEXT("Briefing_Roof"), FVector(5350.f, 1250.f, WallHeight), FVector(6650.f, 2500.f, WallHeight + 40.f), P.Stone);
		Map.Lamp(FVector(6000.f, 1850.f, 420.f), FLinearColor(0.55f, 0.75f, 1.f), 90.f, 1400.f);
		Map.Lamp(FVector(6000.f, 2350.f, 300.f), FLinearColor(1.f, 0.82f, 0.6f), 30.f, 900.f);
		// The RNS Resolute, as a hologram.
		Map.Box(TEXT("Holo_Hull"), FVector(5860.f, 1830.f, 175.f), FVector(6140.f, 1870.f, 200.f), P.Glow);
		Map.Box(TEXT("Holo_Bridge"), FVector(6060.f, 1838.f, 200.f), FVector(6110.f, 1862.f, 228.f), P.Glow);
		Map.Box(TEXT("Holo_Wings"), FVector(5980.f, 1780.f, 182.f), FVector(6120.f, 1920.f, 190.f), P.Glow);
		Map.Prop(TEXT("Prop_Holotable"), FVector(5840.f, 1740.f, 0.f), FVector(6160.f, 1960.f, 95.f), P.Metal, LOCTEXT("Holotable", "Study the fleet projection"), TEXT("ResolutePlans"),
			{ Condition(EType::QuestAtStage, MissionBriefing, TEXT("Plans")) });
		Map.Door(TEXT("Door_Briefing"), FVector(5850.f, 1205.f, 0.f), FVector(6150.f, 1245.f, 350.f), FVector(305.f, 0.f, 0.f),
			{ Condition(EType::QuestCompleted, MissionDoubt) });

		// Healers' wing and archives.
		Map.Box(TEXT("South_Floor"), FVector(4800.f, -2500.f, -50.f), FVector(7250.f, -1250.f, 0.f), P.DarkStone);
		Map.WallX(TEXT("Healers_West"), 4800.f, -2500.f, -1250.f, WallHeight);
		Map.WallX(TEXT("South_Divider"), 5975.f, -2500.f, -1250.f, WallHeight);
		Map.WallX(TEXT("Archives_East"), 7200.f, -2500.f, -1250.f, WallHeight);
		Map.WindowWallY(TEXT("South_Windows"), -2500.f, 4850.f, 7200.f, WallHeight, 390.f);
		Map.Box(TEXT("South_Roof"), FVector(4800.f, -2500.f, WallHeight), FVector(7250.f, -1250.f, WallHeight + 40.f), P.Stone);
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const float X = 4960.f + Index * 260.f;
			Map.Box(FString::Printf(TEXT("Healers_Cot%d"), Index), FVector(X, -2420.f, 0.f), FVector(X + 95.f, -2210.f, 55.f), P.Cloth);
		}
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const float Y = -2350.f + Index * 220.f;
			Map.Box(FString::Printf(TEXT("Archives_ShelfW%d"), Index), FVector(6090.f, Y, 0.f), FVector(6400.f, Y + 45.f, 260.f), P.Bronze);
			Map.Box(FString::Printf(TEXT("Archives_ShelfE%d"), Index), FVector(6840.f, Y, 0.f), FVector(7150.f, Y + 45.f, 260.f), P.Bronze);
		}
		Map.Lamp(FVector(5400.f, -1850.f, 420.f), FLinearColor(1.f, 0.9f, 0.76f), 45.f, 1300.f);
		Map.Lamp(FVector(6600.f, -1850.f, 420.f), FLinearColor(1.f, 0.84f, 0.62f), 45.f, 1300.f);

		// The course opens once Talia has explained it, and stays open.
		Map.Door(TEXT("Door_Course"), FVector(1205.f, -150.f, 0.f), FVector(1245.f, 150.f, 350.f), FVector(0.f, 305.f, 0.f),
			{ Condition(EType::QuestStageCompleted, MissionPromise, TEXT("MeetTalia")) });

		const FLinearColor Robe(0.42f, 0.3f, 0.18f);
		const FLinearColor PaleRobe(0.7f, 0.64f, 0.52f);
		Map.Npc(TEXT("Talia"), FVector2D(0.f, 0.f), 180.f, PaleRobe,
			{ Condition(EType::QuestCompleted, MissionDoubt, NAME_None, true) },
			{ { { Condition(EType::QuestAtStage, MissionPromise, TEXT("MeetTalia")) }, TEXT("TaliaWelcome") }, { {}, TEXT("TaliaReminder") } });
		Map.Npc(TEXT("Talia"), FVector2D(6000.f, 2200.f), -90.f, PaleRobe,
			{ Condition(EType::QuestCompleted, MissionDoubt) },
			{ { { Condition(EType::QuestAtStage, MissionBriefing, TEXT("Assemble")) }, TEXT("BriefingArrival") },
			  { { Condition(EType::QuestAtStage, MissionBriefing, TEXT("Debrief")) }, TEXT("BriefingEnd") } });

		const FSpectreCondition DoubtUnderway = Condition(EType::QuestAtStage, MissionDoubt, TEXT("Question"));
		Map.Npc(TEXT("Jorad"), FVector2D(5350.f, 450.f), -140.f, FLinearColor(0.16f, 0.2f, 0.26f),
			{ FlagCondition(SpectreTags::Jorad_In_Temple), Condition(EType::QuestCompleted, MissionPromise) },
			{ { { DoubtUnderway }, TEXT("JoradAtrium") } });
		Map.Npc(TEXT("DoubtingPadawan"), FVector2D(5350.f, 450.f), -140.f, Robe,
			{ FlagCondition(SpectreTags::Jorad_In_Temple, true), Condition(EType::QuestCompleted, MissionPromise) },
			{ { { DoubtUnderway }, TEXT("DoubtingPadawan") } });

		Map.Npc(TEXT("JuniorPadawan"), FVector2D(6700.f, 480.f), -160.f, Robe, {},
			{ { { Condition(EType::QuestAtStage, MissionDoubt, TEXT("Droid")) }, TEXT("DamagedDroid") } });
		Map.Column(TEXT("DamagedDroid_Body"), FVector2D(6800.f, 400.f), 60.f, 0.f, 70.f, P.Metal);
		Map.Box(TEXT("DamagedDroid_Head"), FVector(6845.f, 330.f, 0.f), FVector(6885.f, 370.f, 34.f), P.Metal);

		const FSpectreCondition TourOpen = Condition(EType::QuestAtStage, MissionBriefing, TEXT("Assemble"));
		Map.Npc(TEXT("Mira"), FVector2D(5400.f, -1950.f), 90.f, FLinearColor(0.62f, 0.66f, 0.6f), {}, { { { TourOpen }, TEXT("HealersWing") } });
		Map.Npc(TEXT("Meral"), FVector2D(6620.f, -1950.f), 90.f, FLinearColor(0.35f, 0.28f, 0.4f), {}, { { { TourOpen }, TEXT("ArchiveVisit") } });
		Map.Npc(TEXT("Selan"), FVector2D(6550.f, -520.f), -20.f, FLinearColor(0.3f, 0.2f, 0.12f), {}, { { { TourOpen }, TEXT("CommandDebate") } });
		Map.Npc(TEXT("JediKnight"), FVector2D(6700.f, -580.f), 160.f, Robe, {}, {});
		Map.Prop(TEXT("Prop_Manifest"), FVector(7040.f, 860.f, 0.f), FVector(7180.f, 1040.f, 110.f), P.Metal, LOCTEXT("Manifest", "Read the shipping manifest"), TEXT("SupplyManifest"), { TourOpen });

		return Map.Save();
	}

	/** An empty fighting space with cover, height and room to flank, ready for the combat slice (GDD phase 2). */
	bool BuildCombatArena(const FPalette& P)
	{
		FGreyboxMap Map(TEXT("/Game/Levels/Testing/L_CombatArena"), P);
		Map.Daylight(FRotator(-40.f, 35.f, 0.f));
		constexpr float Half = 1800.f;
		Map.Box(TEXT("Floor"), FVector(-Half - Thick, -Half - Thick, -50.f), FVector(Half + Thick, Half + Thick, 0.f), P.DarkStone);
		Map.WallX(TEXT("West"), -Half - Thick, -Half, Half, WallHeight);
		Map.WallX(TEXT("East"), Half, -Half, Half, WallHeight);
		Map.WallY(TEXT("South"), -Half - Thick, -Half - Thick, Half + Thick, WallHeight);
		Map.WallY(TEXT("North"), Half, -Half - Thick, Half + Thick, WallHeight);
		for (const FVector2D Corner : { FVector2D(-700.f, -700.f), FVector2D(-700.f, 700.f), FVector2D(700.f, -700.f), FVector2D(700.f, 700.f) })
		{
			Map.Column(TEXT("Pillar"), Corner, 160.f, 0.f, WallHeight, P.Stone);
		}
		Map.Box(TEXT("Cover_A"), FVector(-250.f, -420.f, 0.f), FVector(250.f, -370.f, 110.f), P.Metal);
		Map.Box(TEXT("Cover_B"), FVector(-250.f, 370.f, 0.f), FVector(250.f, 420.f, 110.f), P.Metal);
		// A gallery for ranged enemies, reached by steps the player can also jump.
		Map.Box(TEXT("Ledge"), FVector(1200.f, -900.f, 0.f), FVector(Half, 900.f, 200.f), P.Stone);
		Map.Box(TEXT("Ledge_StepLow"), FVector(1000.f, -300.f, 0.f), FVector(1200.f, 300.f, 100.f), P.Bronze);
		Map.Spawn<APlayerStart>(TEXT("PlayerStart"), FVector(-1400.f, 0.f, 100.f));
		return Map.Save();
	}
}

bool SpectreContentPipeline::BuildGreybox(bool bRebuild)
{
	auto Wanted = [bRebuild](const TCHAR* PackageName)
	{
		const bool bBuild = bRebuild || !FPackageName::DoesPackageExist(PackageName);
		UE_CLOG(!bBuild, LogSpectreContent, Display, TEXT("Greybox: kept the existing %s."), PackageName);
		return bBuild;
	};

	const FPalette Palette = BuildPalette();
	bool bSaved = true;
	if (Wanted(TEXT("/Game/Levels/Coruscant/L_JediTemple"))) { bSaved &= BuildJediTemple(Palette); }
	if (Wanted(TEXT("/Game/Levels/Testing/L_CombatArena"))) { bSaved &= BuildCombatArena(Palette); }
	return bSaved;
}

#undef LOCTEXT_NAMESPACE
