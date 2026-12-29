// Star Wars: The Spectre - greybox tools for staged missions: ships in space, encounters, stealth and Sequencer cinematics.

#pragma once

#include "AI/SpectreParty.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Channels/MovieSceneBoolChannel.h"
#include "Channels/MovieSceneChannelProxy.h"
#include "Channels/MovieSceneDoubleChannel.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "LevelSequence.h"
#include "MovieScene.h"
#include "Sections/MovieScene3DTransformSection.h"
#include "Sections/MovieSceneBoolSection.h"
#include "Sections/MovieSceneCameraCutSection.h"
#include "SpectreCreature.h"
#include "SpectreGreyboxMap.h"
#include "Tracks/MovieScene3DTransformTrack.h"
#include "Tracks/MovieSceneCameraCutTrack.h"
#include "Tracks/MovieSceneVisibilityTrack.h"
#include "World/SpectreCinematic.h"
#include "World/SpectreMissionActors.h"
#include "World/SpectreStageActors.h"
#include "World/SpectreWarActors.h"

namespace SpectreGreybox
{
	inline const FLinearColor SoldierColour(0.42f, 0.42f, 0.36f);

	inline FSpectreCondition AtStage(FName QuestId, FName StageId, bool bNot = false) { return Condition(ESpectreConditionType::QuestAtStage, QuestId, StageId, bNot); }
	inline FSpectreCondition StageDone(FName QuestId, FName StageId, bool bNot = false) { return Condition(ESpectreConditionType::QuestStageCompleted, QuestId, StageId, bNot); }
	inline FSpectreCondition Flagged(const TCHAR* Name, bool bNot = false) { return FlagCondition(FGameplayTag::RequestGameplayTag(FName(FString(TEXT("Story.")) + Name)), bNot); }

	struct FPart
	{
		FVector Min;
		FVector Max;
		UMaterialInterface* Material = nullptr;
		bool bRound = false;
	};

	/** Where the mannequin's right hand hangs, measured from the middle of the body. */
	inline const FVector RightHand(-1.f, 23.f, -6.f);

	class FStageMap : public FGreyboxMap
	{
	public:
		using FGreyboxMap::FGreyboxMap;

		UWorld& GetWorld() const { return *World; }

		void Start(const FVector2D& Location, float Yaw)
		{
			Spawn<APlayerStart>(TEXT("PlayerStart"), FVector(Location, 100.f), FRotator(0.f, Yaw, 0.f));
		}

		/** Black sky, stars and one distant sun. */
		void Space(const FRotator& SunAngle, float SunLux, float DarkestExposure = -0.5f)
		{
			UDirectionalLightComponent* Sun = CastChecked<UDirectionalLightComponent>(Spawn<ADirectionalLight>(TEXT("DistantSun"), FVector::ZeroVector, SunAngle)->GetLightComponent());
			Sun->SetMobility(EComponentMobility::Movable);
			Sun->SetIntensity(SunLux);

			AActor* Sky = Empty(TEXT("DeepSpace"), FVector::ZeroVector);
			UStaticMeshComponent* Shell = NewObject<UStaticMeshComponent>(Sky, TEXT("Shell"));
			Shell->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")));
			Shell->SetMaterial(0, SpectreSurfaces::GetDeepSpace());
			Shell->SetWorldScale3D(FVector(9000.0));
			Shell->SetCastShadow(false);
			Shell->bVisibleInRayTracing = false;
			Shell->bAffectDynamicIndirectLighting = false;
			Shell->bAffectDistanceFieldLighting = false;
			Shell->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Attach(*Sky, *Shell);

			AActor* Stars = Empty(TEXT("Stars"), FVector::ZeroVector);
			UInstancedStaticMeshComponent* Field = NewObject<UInstancedStaticMeshComponent>(Stars, TEXT("Field"));
			Field->SetStaticMesh(Cube);
			Field->SetMaterial(0, Palette.GlowWhite);
			Field->SetCastShadow(false);
			Field->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Attach(*Stars, *Field);
			FRandomStream Random(7);
			for (int32 Index = 0; Index < 900; ++Index)
			{
				const FVector Direction = Random.GetUnitVector();
				Field->AddInstance(FTransform(Direction.Rotation(), Direction * 400000.0, FVector(Random.FRandRange(2.f, 7.f))));
			}

			Lens(DarkestExposure, 1.f, 0.6f);
		}

		/** Floor and ceiling of a room. A low corridor that runs into the wall of a higher room needs an inset, or its ceiling flickers through that wall. */
		void Deck(const FString& Label, const FVector2D& Min, const FVector2D& Max, float Height, const FVector2D& Inset = FVector2D::ZeroVector)
		{
			Box(Label + TEXT("_Floor"), FVector(Min, -Thick), FVector(Max, 0.f), Palette.DarkStone);
			Box(Label + TEXT("_Ceiling"), FVector(Min, Height), FVector(Max - Inset, Height + Thick), Palette.DarkStone);
		}

		/** A wall facing along X with a barred opening at eye height. */
		void GrilleX(const FString& Label, float X, float Y0, float Y1, float Height, float CentreY)
		{
			constexpr float Half = 90.f;
			Box(Label + TEXT("_Left"), FVector(X, Y0, 0.f), FVector(X + Thick, CentreY - Half, Height), Palette.Stone);
			Box(Label + TEXT("_Right"), FVector(X, CentreY + Half, 0.f), FVector(X + Thick, Y1, Height), Palette.Stone);
			Box(Label + TEXT("_Sill"), FVector(X, CentreY - Half, 0.f), FVector(X + Thick, CentreY + Half, 105.f), Palette.Stone);
			Box(Label + TEXT("_Head"), FVector(X, CentreY - Half, 200.f), FVector(X + Thick, CentreY + Half, Height), Palette.Stone);
			for (int32 Bar = 0; Bar < 5; ++Bar)
			{
				Column(FString::Printf(TEXT("%s_Bar%d"), *Label, Bar), FVector2D(X + Thick / 2.f, CentreY - 72.f + 36.f * Bar), 6.f, 105.f, 200.f, Palette.Metal);
			}
		}

		void LampWhen(const FVector& Location, FLinearColor Colour, float Intensity, float Radius, TArray<FSpectreCondition> LitWhen)
		{
			ASpectreLamp* Lamp = Spawn<ASpectreLamp>(TEXT("Lamp"), Location);
			Lamp->Light->SetIntensityUnits(ELightUnits::Candelas);
			Lamp->Light->SetIntensity(Intensity);
			Lamp->Light->SetAttenuationRadius(Radius);
			Lamp->Light->SetLightColor(Colour);
			Lamp->LitWhen->Conditions = MoveTemp(LitWhen);
			Notes.Lamps.Add({ Lamp->Light, Location, true });
		}

		ASpectreExtra* Extra(FName CharacterId, const FVector& Feet, float Yaw, FLinearColor Colour)
		{
			ASpectreExtra* Actor = Spawn<ASpectreExtra>(TEXT("Extra_") + CharacterId.ToString(), Feet + FVector(0.f, 0.f, NpcHeight), FRotator(0.f, Yaw, 0.f));
			Actor->CharacterId = CharacterId;
			Actor->PlaceholderColour = Colour;
			if (CharacterId == TEXT("AXIOM-0") || CharacterId == TEXT("JINX-7") || CharacterId == TEXT("PirateDroid")) { Broaden(*Actor); }
			Actor->SetFolderPath(TEXT("Characters"));
			Actor->RerunConstructionScripts();
			return Actor;
		}

		static FSpectreSpawn At(FName CombatantId, float X, float Y, float Yaw)
		{
			FSpectreSpawn Fighter;
			Fighter.CombatantId = CombatantId;
			Fighter.Location = FVector(X, Y, 0.f);
			Fighter.Yaw = Yaw;
			return Fighter;
		}

		/** Under the ceiling, until the player comes by. */
		static FSpectreSpawn Overhead(FName CombatantId, float X, float Y, float Ceiling)
		{
			FSpectreSpawn Fighter = At(CombatantId, X, Y, 180.f);
			Fighter.Overhead = Ceiling;
			return Fighter;
		}

		/** The same, but only if something is true when the wave comes. */
		static FSpectreSpawn If(FSpectreCondition When, FSpectreSpawn Fighter)
		{
			Fighter.When.Add(MoveTemp(When));
			return Fighter;
		}

		/** Something the enemies are after, for this long if one of them gets to it. */
		void Protect(ASpectreEncounter& Fight, const FString& Label, const FVector& Where, const FText& Name, float Seconds)
		{
			Fight.Protects = Empty(Label, Where);
			Fight.ProtectsName = Name;
			Fight.ProtectsFor = Seconds;
		}

		/** Somebody who has to be carried to a place. */
		void Wounded(const FVector2D& Location, float Yaw, UMaterialInterface* Material, const FBox& Safety, FName EventId, TArray<FSpectreCondition> When)
		{
			ASpectreWounded* Actor = Spawn<ASpectreWounded>(TEXT("Wounded"), FVector(Location, 2.f), FRotator(0.f, Yaw, 0.f));
			Actor->Safety = Safety;
			Actor->EventId = EventId;
			Actor->ActiveWhen->Conditions = MoveTemp(When);
			for (UStaticMeshComponent* Part : Actor->Body) { Part->SetMaterial(0, Material); }
			Actor->SetFolderPath(TEXT("Interactive"));
		}

		/** A conversation that begins by itself, anywhere in the level or in one place. */
		void Scene(FName DialogueId, TArray<FSpectreCondition> When, const FBox& Place = FBox(ForceInit))
		{
			ASpectreScene* Actor = Spawn<ASpectreScene>(TEXT("Scene_") + DialogueId.ToString(), FVector::ZeroVector);
			Actor->DialogueId = DialogueId;
			Actor->StartsWhen->Conditions = MoveTemp(When);
			Actor->Place = Place;
			Actor->SetFolderPath(TEXT("Encounters"));
		}

		/** A fight, with allies or without, that lasts as long as its stage of a mission. The quests hear once that it is won. */
		ASpectreEncounter* Fight(FName CompletedEvent, const FSpectreCondition& Stage, TArray<FSpectreSpawn> Fighters, TArray<FSpectreSpawn> Reinforcements = {})
		{
			return FightWhile(CompletedEvent, { Stage }, MoveTemp(Fighters), MoveTemp(Reinforcements));
		}

		/** The same for a fight that takes more than one thing to begin. */
		ASpectreEncounter* FightWhile(FName CompletedEvent, TArray<FSpectreCondition> When, TArray<FSpectreSpawn> Fighters, TArray<FSpectreSpawn> Reinforcements = {})
		{
			ASpectreEncounter* Actor = Spawn<ASpectreEncounter>(TEXT("Encounter_") + CompletedEvent.ToString(), FVector::ZeroVector);
			Actor->CompletedEvent = CompletedEvent;
			Actor->ActiveWhen->Conditions = MoveTemp(When);
			Actor->Waves = { FSpectreWave{ MoveTemp(Fighters) } };
			if (!Reinforcements.IsEmpty()) { Actor->Waves.Add(FSpectreWave{ MoveTemp(Reinforcements) }); }
			Actor->bRestorePlayer = true;
			Actor->SetFolderPath(TEXT("Encounters"));
			return Actor;
		}

		/** Companions come along to this level. */
		void Party(TArray<FSpectreCondition> AlongWhen = {})
		{
			ASpectreParty* Actor = Spawn<ASpectreParty>(TEXT("Party"), FVector::ZeroVector);
			Actor->AlongWhen->Conditions = MoveTemp(AlongWhen);
			Actor->SetFolderPath(TEXT("Encounters"));
		}

		/** A patch of floor that bites. */
		ASpectreHazard* Hazard(const FVector2D& Min, const FVector2D& Max, TArray<FSpectreCondition> ActiveWhen, float Offset = 0.f, float Damage = 12.f, float Floor = 0.f)
		{
			constexpr float Height = 60.f;
			ASpectreHazard* Actor = Spawn<ASpectreHazard>(TEXT("Hazard"), FVector((Min + Max) * 0.5, Floor + Height));
			Actor->SetExtent(FVector((Max - Min) * 0.5, Height));
			Actor->Glow->SetMaterial(0, Palette.GlowRed);
			Actor->ActiveWhen->Conditions = MoveTemp(ActiveWhen);
			Actor->Offset = Offset;
			Actor->Damage = Damage;
			Actor->SetFolderPath(TEXT("Encounters"));
			return Actor;
		}

		void Marker(FName EventId, const FVector2D& Location, float Yaw)
		{
			Spawn<ASpectreMarker>(TEXT("Marker_") + EventId.ToString(), FVector(Location, 100.f), FRotator(0.f, Yaw, 0.f))->EventId = EventId;
		}

		/** A guard, or a camera when it is placed off the floor. */
		ASpectreWatcher* Watcher(const FVector& Location, float Yaw, const FVector2D& Patrol, const FVector2D& ReturnTo, float ReturnYaw, TArray<FSpectreCondition> ActiveWhen)
		{
			ASpectreWatcher* Actor = Spawn<ASpectreWatcher>(Location.Z > 1.f ? TEXT("Camera") : TEXT("Guard"), Location, FRotator(0.f, Yaw, 0.f));
			Actor->bCamera = Location.Z > 1.f;
			Actor->PatrolOffset = FVector(Patrol, 0.f);
			Actor->ReturnTo = FVector(ReturnTo, 100.f);
			Actor->ReturnYaw = ReturnYaw;
			Actor->ActiveWhen->Conditions = MoveTemp(ActiveWhen);
			Actor->Body->SetMaterial(0, Palette.Black);
			Actor->SetFolderPath(TEXT("Encounters"));
			Actor->RerunConstructionScripts();
			return Actor;
		}

		/** Something to use that moves the mission on by itself. */
		void Switch(const FString& Label, const FVector& Min, const FVector& Max, UMaterialInterface* Material, const FText& Prompt, FName EventId, TArray<FSpectreCondition> UsableWhen)
		{
			FSpectreAction Action;
			Action.Type = ESpectreActionType::QuestEvent;
			Action.Id = EventId;
			Prop(Label, Min, Max, Material, Prompt, NAME_None, MoveTemp(UsableWhen))->Actions = { Action };
		}

		AActor* Empty(const FString& Label, const FVector& Location, const FRotator& Rotation = FRotator::ZeroRotator)
		{
			AActor* Actor = Spawn<AActor>(Label, Location);
			USceneComponent* Root = NewObject<USceneComponent>(Actor, TEXT("Root"));
			Root->SetMobility(EComponentMobility::Movable);
			Actor->SetRootComponent(Root);
			Actor->AddInstanceComponent(Root);
			Root->RegisterComponent();
			Actor->SetActorLocationAndRotation(Location, Rotation);
			return Actor;
		}

		/** Several shapes that move as one thing. */
		AActor* Assembly(const FString& Label, const FVector& Location, const FRotator& Rotation, const TArray<FPart>& Parts, bool bSolid = false)
		{
			AActor* Actor = Empty(Label, Location, Rotation);
			for (int32 Index = 0; Index < Parts.Num(); ++Index)
			{
				const FPart& Part = Parts[Index];
				UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(Actor, FName(*FString::Printf(TEXT("Part%d"), Index)));
				Mesh->SetMobility(EComponentMobility::Movable);
				Mesh->SetStaticMesh(Part.bRound ? Cylinder : Cube);
				Mesh->SetMaterial(0, Part.Material);
				Mesh->SetRelativeLocation((Part.Min + Part.Max) * 0.5);
				Mesh->SetRelativeScale3D((Part.Max - Part.Min) / 100.0);
				Mesh->SetCollisionEnabled(bSolid ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
				Attach(*Actor, *Mesh);
			}
			return Actor;
		}

		/** A ball of fire with smaller ones breaking out of it, and the light that it throws on whatever is near. */
		AActor* Burst(const FVector& Location, float Radius, int32 Seed)
		{
			AActor* Actor = Assembly(TEXT("Explosion"), Location, FRotator::ZeroRotator, {});
			UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
			FRandomStream Random(Seed);
			for (int32 Index = 0; Index < 11; ++Index)
			{
				UStaticMeshComponent* Fire = NewObject<UStaticMeshComponent>(Actor, FName(*FString::Printf(TEXT("Fire%d"), Index)));
				Fire->SetMobility(EComponentMobility::Movable);
				Fire->SetStaticMesh(Sphere);
				Fire->SetMaterial(0, Palette.GlowOrange);
				const float Size = Index ? Radius * Random.FRandRange(0.2f, 0.55f) : Radius * 0.75f;
				Fire->SetRelativeLocation(Index ? Random.VRand() * Radius * Random.FRandRange(0.5f, 1.1f) : FVector::ZeroVector);
				Fire->SetRelativeScale3D(FVector(Size / 50.f));
				Fire->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Fire->SetCastShadow(false);
				Attach(*Actor, *Fire);
			}
			return Actor;
		}

		/** Puts a lit blade in someone's right hand. */
		AActor* Blade(AActor& Owner, UMaterialInterface* Colour, float Length = 95.f, float Lean = 58.f)
		{
			const FTransform Hand(FRotator(-Lean, 0.f, 0.f), RightHand);
			const FTransform Placed = Hand * Owner.GetActorTransform();
			AActor* Weapon = Assembly(TEXT("Blade"), Placed.GetLocation(), Placed.Rotator(), {
				{ FVector(-2.f, -2.f, -14.f), FVector(2.f, 2.f, 12.f), Palette.Metal, true },
				{ FVector(-1.8f, -1.8f, 12.f), FVector(1.8f, 1.8f, 12.f + Length), Colour, true } });
			Weapon->AttachToActor(&Owner, FAttachmentTransformRules::KeepWorldTransform);
			return Weapon;
		}

		/** The same, but it gets up from where the one of that name is lying. */
		static FSpectreSpawn Rises(FSpectreSpawn Fighter)
		{
			Fighter.bWhereTheyAre = true;
			return Fighter;
		}

		/** A model as it was made, standing on its own origin. */
		AStaticMeshActor* Model(const FString& Label, UStaticMesh* Mesh, UMaterialInterface* Material, const FVector& Location, float Yaw, float Scale = 1.f)
		{
			AStaticMeshActor* Actor = Spawn<AStaticMeshActor>(Label, Location, FRotator(0.f, Yaw, 0.f));
			Actor->GetStaticMeshComponent()->SetStaticMesh(Mesh);
			Actor->GetStaticMeshComponent()->SetMaterial(0, Material);
			Actor->SetActorScale3D(FVector(Scale));
			Actor->SetFolderPath(TEXT("Greybox"));
			return Actor;
		}

		/** A warship that can move. At scale 1 it is 450 long, with its nose along X. */
		AActor* Cruiser(const FVector& Location, const FRotator& Rotation, float Scale, UMaterialInterface* Material, UMaterialInterface* Glow)
		{
			TArray<FPart> Lights;
			for (const float Y : { -70.f, -38.f, 0.f, 38.f, 70.f }) { Lights.Add({ FVector(-227.f, Y - 6.f, -8.5f), FVector(-225.5f, Y + 6.f, 3.5f), Glow }); }
			AActor* Actor = Assembly(TEXT("Cruiser"), Location, Rotation, Lights);
			UStaticMeshComponent* Body = NewObject<UStaticMeshComponent>(Actor, TEXT("Hull"));
			Body->SetMobility(EComponentMobility::Movable);
			Body->SetStaticMesh(SpectreCreature::GetCruiser());
			Body->SetMaterial(0, Material);
			Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Attach(*Actor, *Body);
			Actor->SetActorScale3D(FVector(Scale));
			return Actor;
		}

		/** The lit windows in the trench of a cruiser at scale 20, from one place along it to another. */
		TArray<FPart> CruiserWindows(float From, int32 Count) const
		{
			TArray<FPart> Result;
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const float X = From + 200.f * Index;
				const float Edge = FMath::Lerp(2300.f, 100.f, FMath::Clamp((X + 80.f + 4500.f) / 9000.f, 0.f, 1.f));
				for (const float Side : { -1.f, 1.f })
				{
					for (const TPair<float, float>& Row : { TPair<float, float>(-16.f, 110.f), TPair<float, float>(6.f, 70.f) })
					{
						Result.Add({ FVector(X, FMath::Min(Side * (Edge - 70.f), Side * (Edge - 10.f)), Row.Key), FVector(X + Row.Value, FMath::Max(Side * (Edge - 70.f), Side * (Edge - 10.f)), Row.Key + 10.f), Palette.GlowWhite });
					}
				}
			}
			return Result;
		}

		/** The Spectre from outside: small, dark and narrow, with swept wings and one forward cannon (GDD 4.1). 450 long, with its nose along X. */
		AActor* GhostShip(const FVector& Location, const FRotator& Rotation, float Scale = 1.f)
		{
			AActor* Actor = Assembly(TEXT("TheSpectre"), Location, Rotation, { { FVector(-176.f, -12.f, -5.f), FVector(-170.f, 12.f, 5.f), Palette.GlowRed } });
			UStaticMeshComponent* Hull = NewObject<UStaticMeshComponent>(Actor, TEXT("Hull"));
			Hull->SetMobility(EComponentMobility::Movable);
			Hull->SetStaticMesh(SpectreCreature::GetGhostShip());
			Hull->SetMaterial(0, Palette.Black);
			Hull->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Attach(*Actor, *Hull);
			Actor->SetActorScale3D(FVector(Scale));
			return Actor;
		}

	private:
		/** The larger of the two mannequins, for droids and guards. */
		static void Broaden(ASpectreCharacterBase& Character)
		{
			Character.SkeletalBody = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple")));
		}

		static void Attach(AActor& Actor, USceneComponent& Component)
		{
			Component.SetupAttachment(Actor.GetRootComponent());
			Actor.AddInstanceComponent(&Component);
			Component.RegisterComponent();
		}
	};

	/** Writes a Level Sequence that moves the cameras and actors of one map. Times are in seconds. */
	class FCinematicBuilder
	{
	public:
		FCinematicBuilder(FStageMap& InMap, const FString& PackageName, float Length)
			: Map(InMap)
		{
			UPackage* Package = CreatePackage(*PackageName);
			Package->MarkAsFullyLoaded();
			Sequence = NewObject<ULevelSequence>(Package, *FPackageName::GetShortName(PackageName), RF_Public | RF_Standalone);
			Sequence->Initialize();
			Scene = Sequence->GetMovieScene();
			Scene->SetDisplayRate(FFrameRate(30, 1));
			Scene->SetPlaybackRange(TRange<FFrameNumber>(0, At(Length)));
			CameraCuts = CastChecked<UMovieSceneCameraCutTrack>(Scene->AddCameraCutTrack(UMovieSceneCameraCutTrack::StaticClass()));
		}

		/** A camera of its own for every shot, moving from one place to another while it keeps looking where it should. */
		void Shot(const FString& Label, float From, float To, float FieldOfView, const FVector& StartAt, const FVector& StartLook, const FVector& EndAt, const FVector& EndLook)
		{
			ACameraActor* Camera = Map.Spawn<ACameraActor>(TEXT("Camera_") + Label, StartAt, (StartLook - StartAt).Rotation());
			Camera->GetCameraComponent()->SetFieldOfView(FieldOfView);
			Camera->GetCameraComponent()->bConstrainAspectRatio = false;
			Camera->SetFolderPath(TEXT("Cinematic"));
			Move(*Camera, From, StartAt, (StartLook - StartAt).Rotation());
			Move(*Camera, To, EndAt, (EndLook - EndAt).Rotation());

			Cut(*Camera, From, To);
		}

		void Cut(ACameraActor& Camera, float From, float To)
		{
			UMovieSceneCameraCutSection* Section = CameraCuts->AddNewCameraCut(UE::MovieScene::FRelativeObjectBindingID(Bind(Camera)), At(From));
			Section->SetRange(TRange<FFrameNumber>(At(From), At(To)));
		}

		/** Where something is at a moment. In between it moves in a straight line. */
		void Move(AActor& Actor, float Time, const FVector& Location, const FRotator& Rotation)
		{
			UMovieSceneSection* Section = FindOrAddSection<UMovieScene3DTransformTrack>(Actor);
			TArrayView<FMovieSceneDoubleChannel*> Channels = Section->GetChannelProxy().GetChannels<FMovieSceneDoubleChannel>();
			const FVector Scale = Actor.GetActorScale3D();
			FRotator& Last = LastRotation.FindOrAdd(&Actor, Rotation);
			// Turn the short way round.
			const FRotator Turned = Last + (Rotation - Last).GetNormalized();
			Last = Turned;
			const double Values[] = { Location.X, Location.Y, Location.Z, Turned.Roll, Turned.Pitch, Turned.Yaw };
			for (int32 Index = 0; Index < 6; ++Index) { Channels[Index]->AddLinearKey(At(Time), Values[Index]); }
			for (int32 Axis = 0; Axis < 3; ++Axis) { Channels[6 + Axis]->SetDefault(Scale[Axis]); }
		}

		void Show(AActor& Actor, float Time, bool bVisible)
		{
			UMovieSceneSection* Section = FindOrAddSection<UMovieSceneVisibilityTrack>(Actor);
			FMovieSceneBoolChannel* Channel = Section->GetChannelProxy().GetChannels<FMovieSceneBoolChannel>()[0];
			Channel->GetData().UpdateOrAddKey(At(Time), bVisible);
		}

		/** Visible only between two moments. */
		void ShowBetween(AActor& Actor, float From, float To)
		{
			Show(Actor, 0.f, false);
			Show(Actor, From, true);
			Show(Actor, To, false);
		}

		ULevelSequence* Save()
		{
			return SpectreContentPipeline::SaveAsset(*Sequence) ? Sequence : nullptr;
		}

	private:
		FFrameNumber At(float Seconds) const { return Scene->GetTickResolution().AsFrameNumber(Seconds); }

		FGuid Bind(AActor& Actor)
		{
			if (const FGuid* Known = Bindings.Find(&Actor))
			{
				return *Known;
			}
			const FGuid Id = Scene->AddPossessable(Actor.GetActorLabel(), Actor.GetClass());
			Sequence->BindPossessableObject(Id, Actor, &Map.GetWorld());
			return Bindings.Add(&Actor, Id);
		}

		template <typename TrackClass>
		UMovieSceneSection* FindOrAddSection(AActor& Actor)
		{
			const FGuid Id = Bind(Actor);
			TrackClass* Track = Scene->FindTrack<TrackClass>(Id);
			if (!Track)
			{
				Track = Scene->AddTrack<TrackClass>(Id);
				if constexpr (std::is_same_v<TrackClass, UMovieSceneVisibilityTrack>)
				{
					Track->SetPropertyNameAndPath(TEXT("bHidden"), TEXT("bHidden"));
				}
				UMovieSceneSection* Section = Track->CreateNewSection();
				Section->SetRange(TRange<FFrameNumber>::All());
				Track->AddSection(*Section);
			}
			return Track->GetAllSections()[0];
		}

		FStageMap& Map;
		ULevelSequence* Sequence = nullptr;
		UMovieScene* Scene = nullptr;
		UMovieSceneCameraCutTrack* CameraCuts = nullptr;
		TMap<AActor*, FGuid> Bindings;
		TMap<AActor*, FRotator> LastRotation;
	};
}
