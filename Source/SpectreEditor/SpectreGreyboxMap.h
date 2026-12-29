// Star Wars: The Spectre - builds greybox maps out of boxes, characters, props and triggers.

#pragma once

#include "AI/SpectreEncounter.h"
#include "ActorFactories/ActorFactory.h"
#include "Builders/CubeBuilder.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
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
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Misc/PackageName.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "Player/SpectreGameMode.h"
#include "SpectreContentPipeline.h"
#include "SpectreDresser.h"
#include "World/SpectreConditionComponent.h"
#include "World/SpectreWorldActors.h"

namespace SpectreGreybox
{
	/** Heights that the player's movement settings depend on. Jump height is about 130, standing height 184, crouched 112. */
	inline constexpr float WallHeight = 500.f;
	inline constexpr float Thick = 50.f;
	inline constexpr float PitDepth = 100.f;
	inline constexpr float CrouchClearance = 145.f;
	inline constexpr float NpcHeight = 94.f;

	struct FPalette
	{
		UMaterialInterface* Stone = nullptr;
		UMaterialInterface* DarkStone = nullptr;
		UMaterialInterface* Bronze = nullptr;
		UMaterialInterface* Metal = nullptr;
		UMaterialInterface* Cloth = nullptr;
		UMaterialInterface* Glow = nullptr;

		UMaterialInterface* Hull = nullptr;
		UMaterialInterface* Black = nullptr;
		UMaterialInterface* Rust = nullptr;
		UMaterialInterface* Hazard = nullptr;
		UMaterialInterface* GlowRed = nullptr;
		UMaterialInterface* GlowGreen = nullptr;
		UMaterialInterface* GlowOrange = nullptr;
		UMaterialInterface* GlowWhite = nullptr;
		UMaterialInterface* Glass = nullptr;
	};

	inline FSpectreCondition Condition(ESpectreConditionType Type, FName Id = NAME_None, FName SubId = NAME_None, bool bNot = false)
	{
		FSpectreCondition Result;
		Result.Type = Type;
		Result.Id = Id;
		Result.SubId = SubId;
		Result.bNot = bNot;
		return Result;
	}

	inline FSpectreCondition FlagCondition(const FGameplayTag& Flag, bool bNot = false)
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
			: Palette(InPalette), Theme(SpectreSurfaces::Get(SpectreDresser::FindTheme(FPackageName::GetShortName(PackageName))))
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
			PutOnMaterials();
			SpectreDresser::Dress(*World, Theme, Notes);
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
			Notes.Pieces.Add({ Actor, Label, FBox(Min, Max), Material, Mesh == Cylinder });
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
				// A doorway at the very end leaves no wall beside it.
				if (To - From > 1.f) { Box(FString::Printf(TEXT("%s_%d"), *Label, Index), FVector(From, Y, 0.f), FVector(To, Y + Thick, Height), Palette.Stone); }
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
			Notes.Lamps.Add({ Light, Location });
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
			// Softer than a point, and seen in the haze as shafts between columns.
			Sun->SetLightSourceAngle(0.9f);
			Sun->SetVolumetricScatteringIntensity(1.2f);
			Sun->SetEnableLightShaftBloom(true);
			Sun->SetBloomScale(0.06f);
			Notes.bOutdoors = true;

			Spawn<ASkyAtmosphere>(TEXT("SkyAtmosphere"), FVector::ZeroVector);
			AVolumetricCloud* Clouds = Spawn<AVolumetricCloud>(TEXT("Clouds"), FVector::ZeroVector);
			if (UMaterialInterface* Look = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst")))
			{
				Clouds->FindComponentByClass<UVolumetricCloudComponent>()->SetMaterial(Look);
			}
			USkyLightComponent* Sky = Spawn<ASkyLight>(TEXT("SkyLight"), FVector(0.f, 0.f, 1500.f))->GetLightComponent();
			Sky->SetMobility(EComponentMobility::Movable);
			Sky->SetRealTimeCapture(true);
			Spawn<AExponentialHeightFog>(TEXT("HeightFog"), FVector(0.f, 0.f, -1500.f));

			// A narrow exposure range keeps blade colours recognisable from room to room (GDD 5.4).
			Lens(-0.5f, 2.5f, 0.4f);
		}

		/** The camera: how far the eye adapts here, and the grade of the place. */
		void Lens(float Darkest, float Brightest, float Bias)
		{
			APostProcessVolume* Post = Spawn<APostProcessVolume>(TEXT("PostProcess"), FVector::ZeroVector);
			Post->bUnbound = true;
			SpectreDresser::Grade(Post->Settings, Theme, Darkest, Brightest, Bias);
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

		/** Where enemies can find their way. The mesh itself is built when the level starts, so no stale one can be saved. */
		void Navigation(const FVector& Min, const FVector& Max)
		{
			ANavMeshBoundsVolume* Volume = Spawn<ANavMeshBoundsVolume>(TEXT("Navigation"), (Min + Max) * 0.5);
			UCubeBuilder* Builder = NewObject<UCubeBuilder>();
			Builder->X = Max.X - Min.X;
			Builder->Y = Max.Y - Min.Y;
			Builder->Z = Max.Z - Min.Z;
			UActorFactory::CreateBrushForVolumeActor(Volume, Builder);
		}

		/** A fight that begins with a world event. */
		ASpectreEncounter* Encounter(FName StartEvent, TArray<FSpectreWave> Waves)
		{
			ASpectreEncounter* Actor = Spawn<ASpectreEncounter>(TEXT("Encounter_") + StartEvent.ToString(), FVector::ZeroVector);
			Actor->StartEvent = StartEvent;
			Actor->Waves = MoveTemp(Waves);
			Actor->SetFolderPath(TEXT("Encounters"));
			return Actor;
		}

		void SetGameMode(TSubclassOf<AGameModeBase> GameMode) { World->GetWorldSettings()->DefaultGameMode = GameMode; }

		const FPalette& Palette;

	protected:
		/** The palette names what something is made of. The place decides what that looks like. */
		void PutOnMaterials()
		{
			TMap<UMaterialInterface*, UMaterialInterface*> Local = { { Palette.Bronze, Theme.Trim }, { Palette.Metal, Theme.Steel }, { Palette.Cloth, Theme.Fabric }, { Palette.Hull, Theme.Panel }, { Palette.Black, Theme.Dark }, { Palette.Rust, Theme.Rust }, { Palette.Hazard, Theme.Warning } };
			// Some levels are built out of metal instead of stone. Walls and floors go before everything else then.
			Local.Add(Palette.DarkStone, Theme.Floor);
			Local.Add(Palette.Stone, Theme.Wall);
			for (SpectreDresser::FPiece& Piece : Notes.Pieces)
			{
				if (Piece.Material == Palette.DarkStone && (Piece.Label.Contains(TEXT("Floor")) || Piece.Label.Contains(TEXT("Sill")))) { Piece.Actor->GetStaticMeshComponent()->SetMaterial(0, Theme.Floor); }
			}
			for (TActorIterator<AActor> It(World); It; ++It)
			{
				TInlineComponentArray<UMeshComponent*> Meshes(*It);
				for (UMeshComponent* Mesh : Meshes)
				{
					for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
					{
						if (UMaterialInterface* const* Found = Local.Find(Mesh->GetMaterial(Slot))) { Mesh->SetMaterial(Slot, *Found); }
					}
				}
			}
			for (SpectreDresser::FPiece& Piece : Notes.Pieces) { if (UMaterialInterface* const* Found = Local.Find(Piece.Material)) { Piece.Material = *Found; } }
		}

		const SpectreSurfaces::FTheme& Theme;
		SpectreDresser::FNotes Notes;
		UWorld* World = nullptr;
		UStaticMesh* Cube = nullptr;
		UStaticMesh* Cylinder = nullptr;
	};

	bool BuildJediTemple(const FPalette& Palette);
	bool BuildCombatArena(const FPalette& Palette);

	bool BuildHarrower(const FPalette& Palette);
	bool BuildMeridian(const FPalette& Palette);
	bool BuildSalvageShip(const FPalette& Palette);
	bool BuildKeizarVolvec(const FPalette& Palette);
	bool BuildCouncilChamber(const FPalette& Palette);

	bool BuildTempleWorkshop(const FPalette& Palette);
	bool BuildCrossroads(const FPalette& Palette);
	bool BuildSithHouse(const FPalette& Palette);
	bool BuildSenateOffices(const FPalette& Palette);
	bool BuildStrategicCommand(const FPalette& Palette);
	bool BuildLowerLevels(const FPalette& Palette);
	bool BuildTransportYard(const FPalette& Palette);

	bool BuildDelegationHall(const FPalette& Palette);
	bool BuildHarrowerWreck(const FPalette& Palette);
	bool BuildCinderworks(const FPalette& Palette);
	bool BuildVanguardStation(const FPalette& Palette);
	bool BuildDeadDrop(const FPalette& Palette);
	bool BuildTempleArchive(const FPalette& Palette);
	bool BuildKorriban(const FPalette& Palette);

	/** The same valley from both sides: attacked by the Republic, or defended by the Sith. */
	bool BuildKorribanValley(const FPalette& Palette, bool bDefended);
	/** The New Order's Temple stands on the world with which it was founded. */
	bool BuildNewOrderTemple(const FPalette& Palette, ESpectreBaseWorld Place);
	bool BuildHolocronVault(const FPalette& Palette);
	bool BuildMandalore(const FPalette& Palette);
	bool BuildOldQuarter(const FPalette& Palette);
	bool BuildOrvalDam(const FPalette& Palette);
	bool BuildTempleHalls(const FPalette& Palette);
	bool BuildDarkCourt(const FPalette& Palette);
	bool BuildSecondPage(const FPalette& Palette);
	bool BuildFangHouse(const FPalette& Palette);
	bool BuildListeningPost(const FPalette& Palette);
	bool BuildScrapyard(const FPalette& Palette);
	bool BuildServiceLevels(const FPalette& Palette);
	bool BuildAntiquitiesMarket(const FPalette& Palette);

	/** The ghost ship from inside. The player boards it, or owns it. */
	bool BuildSpectre(const FPalette& Palette);
	bool BuildDathomir(const FPalette& Palette);
	bool BuildDathomirCity(const FPalette& Palette);
	bool BuildNalHutta(const FPalette& Palette);
	bool BuildSaltFlats(const FPalette& Palette);
}
