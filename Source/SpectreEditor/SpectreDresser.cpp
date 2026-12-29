// Star Wars: The Spectre - turns a level of plain boxes into a place: architecture, furniture, lamps, haze and grading.

#include "SpectreDresser.h"
#include "AI/SpectreEncounter.h"
#include "Components/BoxComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TextRenderActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Player/SpectreCharacterBase.h"
#include "SpectreContentPipeline.h"
#include "World/SpectreStageActors.h"
#include "World/SpectreWorldActors.h"

namespace SpectreDresser
{
	using SpectreMeshKit::EShape;
	SpectreSurfaces::ETheme FindTheme(const FString& LevelName)
	{
		static const TMap<FString, ETheme> Known = {
			{ TEXT("L_JediTemple"), ETheme::Temple }, { TEXT("L_CouncilChamber"), ETheme::Temple }, { TEXT("L_TempleWorkshop"), ETheme::Temple }, { TEXT("L_TempleArchive"), ETheme::Temple }, { TEXT("L_TempleHalls"), ETheme::Temple },
			{ TEXT("L_SenateOffices"), ETheme::Senate }, { TEXT("L_DelegationHall"), ETheme::Senate }, { TEXT("L_HolocronVault"), ETheme::Luxury }, { TEXT("L_FangHouse"), ETheme::Luxury },
			{ TEXT("L_StrategicCommand"), ETheme::Republic }, { TEXT("L_Meridian"), ETheme::Republic }, { TEXT("L_VanguardStation"), ETheme::Republic }, { TEXT("L_CombatArena"), ETheme::Republic }, { TEXT("L_SecondPage"), ETheme::Republic }, { TEXT("L_OrvalDam"), ETheme::Republic },
			{ TEXT("L_Harrower"), ETheme::Derelict }, { TEXT("L_HarrowerWreck"), ETheme::Derelict }, { TEXT("L_SalvageShip"), ETheme::Derelict }, { TEXT("L_DeadDrop"), ETheme::Derelict }, { TEXT("L_Scrapyard"), ETheme::Derelict },
			{ TEXT("L_KeizarVolvec"), ETheme::Prison }, { TEXT("L_ServiceLevels"), ETheme::Prison },
			{ TEXT("L_Crossroads"), ETheme::Undercity }, { TEXT("L_LowerLevels"), ETheme::Undercity }, { TEXT("L_TransportYard"), ETheme::Undercity }, { TEXT("L_OldQuarter"), ETheme::Undercity }, { TEXT("L_AntiquitiesMarket"), ETheme::Undercity },
			{ TEXT("L_SithHouse"), ETheme::Sith }, { TEXT("L_DarkCourt"), ETheme::Sith }, { TEXT("L_Korriban"), ETheme::Korriban }, { TEXT("L_KorribanWar"), ETheme::Korriban }, { TEXT("L_KorribanDefence"), ETheme::Korriban },
			{ TEXT("L_Mandalore"), ETheme::Mandalore }, { TEXT("L_TempleBothawui"), ETheme::Rustic }, { TEXT("L_TempleRyloth"), ETheme::RedRustic }, { TEXT("L_TempleOrdMantell"), ETheme::GreyRustic },
			{ TEXT("L_ListeningPost"), ETheme::Frost }, { TEXT("L_Cinderworks"), ETheme::Foundry },
			{ TEXT("L_Spectre"), ETheme::Spectre }, { TEXT("L_Dathomir"), ETheme::Dathomir }, { TEXT("L_DathomirCity"), ETheme::Newtown }, { TEXT("L_NalHutta"), ETheme::Swamp }, { TEXT("L_SaltFlats"), ETheme::Salt } };
		const ETheme* Found = Known.Find(LevelName);
		return Found ? *Found : ETheme::Republic;
	}

	void Attach(AActor& Owner, USceneComponent& Parent, const TArray<FPart>& Parts, bool bMovable)
	{
		const FTransform Base = Parent.GetComponentTransform();
		int32 Number = 0;
		for (const FPart& Part : Parts)
		{
			UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(&Owner, MakeUniqueObjectName(&Owner, UStaticMeshComponent::StaticClass(), FName(*FString::Printf(TEXT("Dressing%d"), Number++))));
			Mesh->SetMobility(bMovable ? EComponentMobility::Movable : Parent.Mobility.GetValue());
			Mesh->SetStaticMesh(Part.Mesh);
			Mesh->SetMaterial(0, bMovable ? SpectreSurfaces::Moving(Part.Material) : Part.Material);
			Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Mesh->SetCanEverAffectNavigation(false);
			Mesh->SetCastShadow(Part.bShadow);
			Mesh->SetupAttachment(&Parent);
			// Whatever it hangs on may be a stretched cube, and the parts must not be stretched with it.
			Mesh->SetUsingAbsoluteScale(true);
			Mesh->SetRelativeLocation(Base.InverseTransformPosition(Part.Place.GetLocation()));
			Mesh->SetRelativeRotation(Base.InverseTransformRotation(Part.Place.GetRotation()));
			Mesh->SetRelativeScale3D(Part.Place.GetScale3D());
			Owner.AddInstanceComponent(Mesh);
			Mesh->RegisterComponent();
		}
	}

	void Grade(FPostProcessSettings& Settings, const FTheme& Theme, float Darkest, float Brightest, float Bias)
	{
#define SPECTRE_SET(Name, Value) Settings.bOverride_##Name = true; Settings.Name = Value
		SPECTRE_SET(AutoExposureMinBrightness, Darkest);
		SPECTRE_SET(AutoExposureMaxBrightness, Brightest);
		SPECTRE_SET(AutoExposureBias, Bias);
		SPECTRE_SET(AutoExposureSpeedUp, 2.2f);
		SPECTRE_SET(AutoExposureSpeedDown, 1.4f);
		SPECTRE_SET(BloomIntensity, 0.55f);
		SPECTRE_SET(BloomThreshold, -1.f);
		SPECTRE_SET(LensFlareIntensity, 0.12f);
		SPECTRE_SET(VignetteIntensity, 0.42f);
		SPECTRE_SET(FilmGrainIntensity, 0.12f);
		SPECTRE_SET(SceneFringeIntensity, 0.12f);
		SPECTRE_SET(MotionBlurAmount, 0.22f);
		SPECTRE_SET(MotionBlurMax, 2.5f);
		SPECTRE_SET(AmbientOcclusionIntensity, 0.6f);
		SPECTRE_SET(AmbientOcclusionRadius, 90.f);
		SPECTRE_SET(LumenSceneLightingQuality, 1.f);
		SPECTRE_SET(LumenFinalGatherQuality, 1.5f);
		SPECTRE_SET(LumenReflectionQuality, 1.f);
		SPECTRE_SET(LumenMaxReflectionBounces, 2);
		SPECTRE_SET(IndirectLightingIntensity, 1.15f);
		auto Four = [](const FLinearColor& Colour) { return FVector4(Colour.R, Colour.G, Colour.B, 1.0); };
		SPECTRE_SET(ColorSaturation, FVector4(1.0, 1.0, 1.0, Theme.Saturation));
		SPECTRE_SET(ColorContrast, FVector4(1.0, 1.0, 1.0, Theme.Contrast));
		SPECTRE_SET(ColorGainShadows, Four(Theme.Shadows));
		SPECTRE_SET(ColorGainHighlights, Four(Theme.Highlights));
		SPECTRE_SET(LocalExposureHighlightContrastScale, 0.75f);
		SPECTRE_SET(LocalExposureShadowContrastScale, 0.85f);
#undef SPECTRE_SET
	}

	namespace
	{
		enum class EFamily : uint8 { Stone, Fine, Tech, Rough };

		EFamily FamilyOf(ETheme Theme)
		{
			switch (Theme)
			{
			case ETheme::Temple: case ETheme::Korriban: case ETheme::Rustic: case ETheme::Sith: return EFamily::Stone;
			case ETheme::Senate: case ETheme::Luxury: return EFamily::Fine;
			case ETheme::Undercity: return EFamily::Rough;
			default: return EFamily::Tech;
			}
		}

		class FDecorator
		{
		public:
			FDecorator(UWorld& InWorld, const FTheme& InTheme, FNotes& InNotes)
				: World(InWorld), Theme(InTheme), Notes(InNotes), Bench(InTheme), Family(FamilyOf(InTheme.Kind)), Random(FCrc::StrCrc32(*InWorld.GetName()))
			{
			}

			void Run()
			{
				Survey();
				for (int32 Index = 0; Index < Notes.Pieces.Num(); ++Index) { Sort(Index); }
				for (const FOpening& Opening : Openings) { DoorFrame(Opening); }
				for (const int32 Index : Walls) { DressWall(Index); }
				for (const int32 Index : Ceilings) { DressCeiling(Index); }
				for (const FLampSpot& Lamp : Notes.Lamps) { DressLamp(Lamp); }
				DressProps();
				DressMachines();
				Clutter();
				if (Notes.bOutdoors)
				{
					Scatter();
					Beyond();
				}
				Write();
				// Nanite cannot draw what one looks through.
				for (TActorIterator<AActor> It(&World); It; ++It)
				{
					It->ForEachComponent<UStaticMeshComponent>(false, [](UStaticMeshComponent* Mesh)
					{
						const UMaterialInterface* Material = Mesh->GetMaterial(0);
						if (Material && IsTranslucentBlendMode(*Material)) { Mesh->SetForceDisableNanite(true); }
					});
				}
				Atmosphere();
				UE_LOG(LogSpectreContent, Display, TEXT("Dressed %s: %d parts, %d walls, %d openings, %d ceilings, %d lamps, %d pieces along the walls."), *World.GetName(), Bench.Parts.Num(), Walls.Num(), Openings.Num(), Ceilings.Num(), Notes.Lamps.Num(), Clutters);
			}

		private:
			struct FOpening { FBox Lintel; bool bAlongX = true; float Floor = 0.f; };
			struct FSide { FFrame Frame; float Length = 0.f; float Height = 0.f; FVector Out; int32 Wall = 0; };

			// --- What is where ---

			void Survey()
			{
				for (const FPiece& Piece : Notes.Pieces) { Solids.Add(Piece.Bounds); }
				Fixed = Solids.Num();
				for (TActorIterator<AActor> It(&World); It; ++It)
				{
					AActor* Actor = *It;
					if (Actor->IsA<AStaticMeshActor>()) { continue; }
					const bool bPerson = Actor->IsA<ASpectreCharacterBase>() || Actor->IsA<APlayerStart>() || Actor->IsA<ASpectreMarker>();
					FBox Bounds(ForceInit);
					if (bPerson) { Bounds = FBox::BuildAABB(Actor->GetActorLocation(), FVector(45.0, 45.0, 95.0)); }
					else
					{
						// Only what can be seen. Triggers and the like may reach through walls.
						TInlineComponentArray<UPrimitiveComponent*> Parts(Actor);
						for (const UPrimitiveComponent* Part : Parts) { if (Part->IsA<UMeshComponent>() || Part->IsA<UTextRenderComponent>()) { Bounds += Part->Bounds.GetBox(); } }
					}
					if (!Bounds.IsValid || Bounds.GetSize().GetMax() > 2600.0) { continue; }
					if (const ASpectreDoor* Door = Cast<ASpectreDoor>(Actor)) { Openers.Add(Bounds); Bounds += Bounds.ShiftBy(Door->OpenOffset); }
					Solids.Add(Bounds);
					if (bPerson || Actor->IsA<ASpectreInteractableProp>()) { Used.Add(Bounds.GetCenter()); }
				}
				// Whoever appears later needs room as well.
				for (TActorIterator<ASpectreEncounter> It(&World); It; ++It)
				{
					for (const FSpectreWave& Wave : It->Waves) { for (const FSpectreSpawn& Spawn : Wave.Spawns) { Used.Add(It->GetActorTransform().TransformPosition(Spawn.Location)); } }
				}
			}

			bool IsFree(const FBox& Space, int32 Except = INDEX_NONE) const
			{
				for (int32 Index = 0; Index < Solids.Num(); ++Index)
				{
					if (Index != Except && Solids[Index].Intersect(Space)) { return false; }
				}
				return true;
			}

			static FBox ToWorld(const FFrame& Frame, const FVector& Min, const FVector& Max) { return FBox(Min, Max).TransformBy(Frame.Place); }

			/** The height of whatever somebody would stand on here, or a very low number. */
			float FindFloor(const FVector& At, float Reach = 140.f) const
			{
				float Best = -1.e6f;
				for (int32 Index = 0; Index < Fixed; ++Index)
				{
					const FBox& Solid = Solids[Index];
					if (At.X > Solid.Min.X && At.X < Solid.Max.X && At.Y > Solid.Min.Y && At.Y < Solid.Max.Y && Solid.Max.Z <= At.Z && Solid.Max.Z > At.Z - Reach) { Best = FMath::Max(Best, static_cast<float>(Solid.Max.Z)); }
				}
				return Best;
			}

			float FindCeiling(const FVector& At) const
			{
				float Best = 1.e6f;
				for (int32 Index = 0; Index < Fixed; ++Index)
				{
					const FBox& Solid = Solids[Index];
					if (At.X > Solid.Min.X && At.X < Solid.Max.X && At.Y > Solid.Min.Y && At.Y < Solid.Max.Y && Solid.Min.Z >= At.Z) { Best = FMath::Min(Best, static_cast<float>(Solid.Min.Z)); }
				}
				return Best;
			}

			static bool Named(const FString& Label, std::initializer_list<const TCHAR*> Words)
			{
				for (const TCHAR* Word : Words) { if (Label.Contains(Word, ESearchCase::CaseSensitive)) { return true; } }
				return false;
			}

			/** Decides what a box is, from its shape and its name. */
			void Sort(int32 Index)
			{
				const FPiece& Piece = Notes.Pieces[Index];
				const FVector Size = Piece.Bounds.GetSize();
				UStaticMeshComponent* Mesh = Piece.Actor->GetStaticMeshComponent();
				const float Thin = FMath::Min(Size.X, Size.Y), Long = FMath::Max(Size.X, Size.Y);
				if (Named(Piece.Label, { TEXT("Skyline"), TEXT("City"), TEXT("Houses"), TEXT("Yards"), TEXT("Tower"), TEXT("Chimney") }) && Size.Z > 500.0) { Building(Piece, *Mesh); return; }
				if (Named(Piece.Label, { TEXT("Cliff"), TEXT("Rock"), TEXT("Hill"), TEXT("Mesa"), TEXT("Ridge"), TEXT("Stone"), TEXT("Rubble"), TEXT("Heap"), TEXT("Ravine") }) && !Named(Piece.Label, { TEXT("Floor"), TEXT("Wall") }) && Size.GetMin() > 30.0)
				{
					Boulders(Piece, *Mesh);
					return;
				}
				if (Named(Piece.Label, { TEXT("Plateau"), TEXT("Ground"), TEXT("Field"), TEXT("Sand"), TEXT("Yard"), TEXT("Shore") }) && Long > 900.f && Size.Z < Thin)
				{
					Mesh->SetMaterial(0, Theme.Ground);
					return;
				}
				if (Piece.bRound)
				{
					if (Long > 900.f) { return; }
					Mesh->SetVisibility(false);
					Bench.FurnishRound(Piece.Label, Piece.Bounds.GetCenter(), Size.X / 2.f, Size.Z, Piece.Material);
					return;
				}
				const bool bGlows = Piece.Material && Piece.Material->GetName().Contains(TEXT("Glow"));
				if (bGlows) { return; }
				if (Size.Z >= 20.0 && Thin <= 95.f && Long >= 60.f && Piece.Bounds.Min.Z >= 175.0 && FMath::IsNearlyEqual(Thin, 50.f, 12.f) && Piece.Label.Contains(TEXT("Lintel")))
				{
					FOpening& Opening = Openings.AddDefaulted_GetRef();
					Opening.Lintel = Piece.Bounds;
					// A doorway can be wider than its wall is thick, or narrower: ask which side has neighbours.
					Opening.bAlongX = Size.X >= Size.Y;
					Opening.Floor = FMath::Max(FindFloor(FVector(FVector2D(Piece.Bounds.GetCenter()), Piece.Bounds.Min.Z - 1.0), 700.f), -1000.f);
					Walls.Add(Index);
					return;
				}
				if (Size.Z >= 150.0 && Thin <= 95.f && Long >= 55.f && !Named(Piece.Label, { TEXT("Shelf"), TEXT("Rack"), TEXT("Cabinet"), TEXT("Robe"), TEXT("Post"), TEXT("Awning"), TEXT("Screen"), TEXT("Drawers") }))
				{
					Walls.Add(Index);
					return;
				}
				if (Size.Z <= 95.0 && Thin >= 150.f && Named(Piece.Label, { TEXT("Ceiling"), TEXT("Roof") }))
				{
					Mesh->SetMaterial(0, Theme.Ceiling);
					Ceilings.Add(Index);
					return;
				}
				const bool bPlanter = Piece.Label.Contains(TEXT("Planter"));
				if ((!bPlanter && Named(Piece.Label, { TEXT("Floor"), TEXT("Sill"), TEXT("Deck"), TEXT("Bridge"), TEXT("Walk"), TEXT("Platform"), TEXT("Step"), TEXT("Pier"), TEXT("Channel"), TEXT("Pit") })) || Size.GetMax() > 1400.0) { return; }
				if (Size.Z <= 6.0)
				{
					// Carpets and mats: cloth with a border.
					if (Thin > 60.f && Named(Piece.Label, { TEXT("Carpet"), TEXT("Mat"), TEXT("Rug") }))
					{
						const FFrame Frame{ FTransform(Piece.Bounds.Min) };
						Bench.Box(Frame, FVector(9.f, 9.f, 0.2f), FVector(Size.X - 9.f, Size.Y - 9.f, Size.Z + 0.25f), Theme.Carpet ? Theme.Carpet : Theme.Fabric, 0.f, false);
						Mesh->SetMaterial(0, Theme.Trim);
					}
					return;
				}
				FVector Laid;
				const FFrame Frame = FFrame::Inside(Piece.Bounds, Laid);
				if (Bench.Furnish(Piece.Label, Frame, Laid, Piece.Material, Random)) { Mesh->SetVisibility(false); }
			}

			void Building(const FPiece& Piece, UStaticMeshComponent& Mesh)
			{
				Mesh.SetMaterial(0, Theme.Facade);
				const FVector Size = Piece.Bounds.GetSize();
				const FFrame Frame{ FTransform(Piece.Bounds.Min) };
				// Storeys that step back, a mast with a warning light, and ledges that catch the light.
				float Low = Size.Z, In = 0.f;
				for (int32 Storey = 0; Storey < 2 + Random.RandHelper(2); ++Storey)
				{
					In += FMath::Min(Size.X, Size.Y) * Random.FRandRange(0.09f, 0.17f);
					const float High = Low + Size.Z * Random.FRandRange(0.06f, 0.2f);
					if (In * 2.4f > FMath::Min(Size.X, Size.Y)) { break; }
					Bench.Box(Frame, FVector(In, In, Low), FVector(Size.X - In, Size.Y - In, High), Theme.Facade);
					Bench.Box(Frame, FVector(In - 20.f, In - 20.f, High - 25.f), FVector(Size.X - In + 20.f, Size.Y - In + 20.f, High), Theme.Dark);
					Low = High;
				}
				Bench.Drum(Frame, FVector(Size.X / 2.f, Size.Y / 2.f, Low), 9.f, Size.Z * 0.16f + 150.f, Theme.Dark);
				Bench.Shape(Frame, EShape::Ball, FVector(Size.X / 2.f, Size.Y / 2.f, Low + Size.Z * 0.16f + 150.f), FVector(0.55f), Theme.Accent, 0.f, false);
				for (float Z = Size.Z * 0.3f; Z < Size.Z; Z += Size.Z * 0.35f) { Bench.Box(Frame, FVector(-25.f, -25.f, Z), FVector(Size.X + 25.f, Size.Y + 25.f, Z + 30.f), Theme.Dark); }
			}

			void Boulders(const FPiece& Piece, UStaticMeshComponent& Mesh)
			{
				Mesh.SetMaterial(0, Theme.Rock);
				const FVector Size = Piece.Bounds.GetSize();
				// One stone covers its box. Where many are piled up, the box fills the gaps between them.
				if (Size.GetMax() < 700.0) { Mesh.SetVisibility(false); }
				const FFrame Frame{ FTransform(Piece.Bounds.Min) };
				const EShape Shapes[] = { EShape::RockA, EShape::RockB, EShape::RockC };
				const float Grain = FMath::Clamp(static_cast<float>(Size.GetMin()) * 1.15f, 90.f, 1400.f);
				const int32 AcrossX = FMath::Clamp(FMath::CeilToInt32(Size.X / Grain), 1, 9), AcrossY = FMath::Clamp(FMath::CeilToInt32(Size.Y / Grain), 1, 9), Up = FMath::Clamp(FMath::CeilToInt32(Size.Z / Grain), 1, 4);
				for (int32 X = 0; X < AcrossX; ++X)
				{
					for (int32 Y = 0; Y < AcrossY; ++Y)
					{
						for (int32 Z = 0; Z < Up; ++Z)
						{
							const FVector Each(Size.X / AcrossX, Size.Y / AcrossY, Size.Z / Up);
							const FVector At = (FVector(X, Y, Z) + 0.5) * Each;
							// A little larger than their share, so that they grow into one another, but hardly beyond the box itself.
							Bench.Shape(Frame, Shapes[Random.RandHelper(3)], At, Each * Random.FRandRange(1.08f, 1.2f) / 100.0, Theme.Rock, Random.RandHelper(4) * 90.f * (FMath::IsNearlyEqual(Each.X, Each.Y, Each.X * 0.2) ? 1.f : 0.f) + (Random.RandHelper(2) ? 180.f : 0.f));
						}
					}
				}
			}

			// --- Walls ---

			bool FindSide(int32 Index, bool bAlongX, float Sign, FSide& Out) const
			{
				const FBox& Bounds = Notes.Pieces[Index].Bounds;
				Out.Out = bAlongX ? FVector(0.0, Sign, 0.0) : FVector(Sign, 0.0, 0.0);
				// The corner from which the frame's X runs along the wall.
				const FVector Along = FVector::CrossProduct(Out.Out, FVector::UpVector);
				FVector Corner = Bounds.Min;
				Corner.X = bAlongX ? (Along.X > 0.0 ? Bounds.Min.X : Bounds.Max.X) : (Sign > 0.f ? Bounds.Max.X : Bounds.Min.X);
				Corner.Y = bAlongX ? (Sign > 0.f ? Bounds.Max.Y : Bounds.Min.Y) : (Along.Y > 0.0 ? Bounds.Min.Y : Bounds.Max.Y);
				Out.Length = bAlongX ? Bounds.GetSize().X : Bounds.GetSize().Y;
				Out.Wall = Index;
				const FVector Middle = Corner + Along * (Out.Length / 2.0) + Out.Out * 45.0;
				const float Floor = FindFloor(FVector(Middle.X, Middle.Y, FMath::Max(Bounds.Min.Z + 25.0, Bounds.Min.Z)), 420.f);
				if (Floor < -1.e5f) { return false; }
				// Doors have a wall above them that begins higher up.
				Corner.Z = FMath::Max(static_cast<double>(Floor), Bounds.Min.Z);
				Out.Height = FMath::Min(static_cast<float>(Bounds.Max.Z), FindCeiling(FVector(Middle.X, Middle.Y, Corner.Z + 5.0))) - Corner.Z;
				Out.Frame = FFrame::Facing(Corner, Out.Out);
				return Out.Height > 12.f;
			}

			/** The stretches of a line along a wall on which nothing stands in the way of a moulding. */
			TArray<FVector2f> FindRuns(const FSide& Side, float Low, float High, float Deep) const
			{
				TArray<FVector2f> Runs;
				constexpr float Pace = 10.f;
				const int32 Count = FMath::Max(1, FMath::RoundToInt32(Side.Length / Pace));
				const float Each = Side.Length / Count;
				for (int32 Index = 0; Index < Count; ++Index)
				{
					const bool bFree = IsFree(ToWorld(Side.Frame, FVector(Index * Each + 1.f, 0.6f, Low + 0.6f), FVector((Index + 1) * Each - 1.f, Deep, High - 0.6f)), Side.Wall);
					if (!bFree) { continue; }
					if (!Runs.IsEmpty() && FMath::IsNearlyEqual(Runs.Last().Y, Index * Each, 0.1f)) { Runs.Last().Y += Each; }
					else { Runs.Add(FVector2f(Index * Each, (Index + 1) * Each)); }
				}
				return Runs;
			}

			void Moulding(const FSide& Side, EShape Shape, float Z, float High, float Deep, float NaturalHigh, float NaturalDeep, UMaterialInterface* Material)
			{
				for (const FVector2f& Run : FindRuns(Side, Z, Z + High, Deep)) { Bench.Shape(Side.Frame, Shape, FVector(Run.X, 0.f, Z), FVector((Run.Y - Run.X) / 100.f, Deep / NaturalDeep, High / NaturalHigh), Material); }
			}

			void Strip(const FSide& Side, float Z, float High, float Deep, UMaterialInterface* Material, bool bShadow = true)
			{
				for (const FVector2f& Run : FindRuns(Side, Z, Z + High, Deep)) { Bench.Box(Side.Frame, FVector(Run.X, -0.5f, Z), FVector(Run.Y, Deep, Z + High), Material, 0.f, bShadow); }
			}

			void DressWall(int32 Index)
			{
				const FPiece& Piece = Notes.Pieces[Index];
				const FVector Size = Piece.Bounds.GetSize();
				const bool bLintel = Piece.Label.Contains(TEXT("Lintel"));
				// A lintel can be shorter than it is thick. Its opening knows the direction.
				bool bAlongX = Size.X >= Size.Y;
				if (bLintel) { for (const FOpening& Opening : Openings) { if (Opening.Lintel == Piece.Bounds) { bAlongX = Opening.bAlongX; } } }
				Piece.Actor->GetStaticMeshComponent()->SetMaterial(0, Piece.Material);
				for (const float Sign : { 1.f, -1.f })
				{
					FSide Side;
					if (!FindSide(Index, bAlongX, Sign, Side)) { continue; }
					const FVector Probe = Side.Frame.Place.TransformPosition(FVector(Side.Length / 2.f, 45.f, 20.f));
					const bool bRoofed = FindCeiling(Probe) < 1.e5f;
					if (!bLintel && Side.Length > 24.f) { DressSide(Side, bRoofed); }
					else if (bLintel) { DressAbove(Side, bRoofed); }
				}
			}

			void DressAbove(const FSide& Side, bool bRoofed)
			{
				if (Side.Height > 34.f && bRoofed)
				{
					if (Family == EFamily::Stone || Family == EFamily::Fine) { Moulding(Side, EShape::Cornice, Side.Height - 24.f, 24.f, 18.f, 24.f, 20.f, Family == EFamily::Fine ? Theme.Trim : Side.Height > 0.f ? Theme.Wall : nullptr); }
					else { Strip(Side, Side.Height - 16.f, 16.f, 9.f, Theme.Dark); }
				}
			}

			void DressSide(const FSide& Side, bool bRoofed)
			{
				const float H = FMath::Min(Side.Height, 1400.f);
				if (H < 120.f) { Strip(Side, 0.f, FMath::Min(12.f, H * 0.2f), 5.f, Theme.Dark); return; }
				const float Pitch = Family == EFamily::Stone ? 300.f : Family == EFamily::Fine ? 260.f : Family == EFamily::Rough ? 230.f : 200.f;
				const int32 Cells = FMath::Max(1, FMath::RoundToInt32(Side.Length / Pitch));
				const float W = Side.Length / Cells;
				switch (Family)
				{
				case EFamily::Stone:
					Moulding(Side, EShape::Skirting, 0.f, 34.f, 13.f, 30.f, 12.f, Theme.Wall);
					if (bRoofed) { Moulding(Side, EShape::Cornice, H - 32.f, 32.f, 24.f, 24.f, 20.f, Theme.Wall); }
					if (H > 230.f) { Strip(Side, H - 62.f, 7.f, 3.f, Theme.Trim); }
					break;
				case EFamily::Fine:
					Moulding(Side, EShape::Skirting, 0.f, 22.f, 6.f, 30.f, 12.f, Theme.Panel);
					Strip(Side, 104.f, 5.f, 5.f, Theme.Trim);
					if (bRoofed)
					{
						Moulding(Side, EShape::Cornice, H - 26.f, 26.f, 20.f, 24.f, 20.f, Theme.Ceiling);
						// Light from behind the moulding.
						Strip(Side, H - 33.f, 2.4f, 5.f, Theme.Lamp, false);
					}
					break;
				case EFamily::Rough:
					Strip(Side, 0.f, 26.f, 6.f, Theme.Dark);
					if (H > 240.f) { Strip(Side, H - 14.f, 14.f, 14.f, Theme.Dark); }
					break;
				default:
					Strip(Side, 0.f, 16.f, 9.f, Theme.Dark);
					Strip(Side, 16.f, 3.f, 7.f, Theme.Steel);
					if (bRoofed) { Strip(Side, H - 15.f, 15.f, 13.f, Theme.Dark); }
					break;
				}
				for (int32 Cell = 0; Cell < Cells; ++Cell) { DressCell(Side, Cell * W, W, H, bRoofed, Cell == Cells - 1); }
			}

			bool IsOpen(const FSide& Side, float A, float B, float Low, float High, float Deep) const
			{
				return IsFree(ToWorld(Side.Frame, FVector(A + 1.f, 0.7f, Low + 1.f), FVector(B - 1.f, Deep, High - 1.f)), Side.Wall);
			}

			void Pilaster(const FSide& Side, float X, float Wide, float H, bool bRoofed)
			{
				const float A = FMath::Clamp(X - Wide / 2.f, 0.f, Side.Length - Wide), B = A + Wide;
				if (Side.Length < Wide * 1.6f) { return; }
				const bool bSith = Theme.Kind == ETheme::Sith;
				const float Deep = bSith ? 24.f : 15.f;
				const float Top = bRoofed ? H - 30.f : H - 3.f;
				if (!IsOpen(Side, A - 3.f, B + 3.f, 0.f, H, Deep + 6.f)) { return; }
				Bench.Box(Side.Frame, FVector(A - 5.f, -1.f, 0.f), FVector(B + 5.f, Deep + 6.f, 40.f), Theme.Wall);
				Bench.Box(Side.Frame, FVector(A - 2.f, -1.f, 40.f), FVector(B + 2.f, Deep + 3.f, 50.f), Theme.Trim);
				Bench.Box(Side.Frame, FVector(A, -1.f, 50.f), FVector(B, Deep, Top - 26.f), bSith ? Theme.Panel : Theme.Wall);
				Bench.Box(Side.Frame, FVector(A - 3.f, -1.f, Top - 26.f), FVector(B + 3.f, Deep + 3.f, Top - 14.f), Theme.Trim);
				Bench.Box(Side.Frame, FVector(A - 7.f, -1.f, Top - 14.f), FVector(B + 7.f, Deep + 7.f, Top), Theme.Wall);
				// An inlay down the front: metal in a temple, a slit of light among the Sith.
				const float Middle = (A + B) / 2.f;
				if (Top > 210.f)
				{
					if (bSith) { Bench.Box(Side.Frame, FVector(Middle - 1.6f, Deep - 1.f, 74.f), FVector(Middle + 1.6f, Deep + 0.8f, Top - 48.f), Theme.Accent, 0.f, false); }
					else
					{
						Bench.Box(Side.Frame, FVector(Middle - 4.f, Deep - 1.f, 74.f), FVector(Middle + 4.f, Deep + 1.1f, Top - 48.f), Theme.Trim);
						Bench.Box(Side.Frame, FVector(Middle - 9.f, Deep - 1.f, Top * 0.56f), FVector(Middle + 9.f, Deep + 2.f, Top * 0.56f + 18.f), Theme.Trim);
					}
				}
			}

			/** Four slim bars and the field between them. */
			void Field(const FSide& Side, float A, float B, float Low, float High, float Bar, float Deep, UMaterialInterface* Frame, UMaterialInterface* Inside)
			{
				if (B - A < Bar * 3.f || High - Low < Bar * 3.f) { return; }
				Bench.Box(Side.Frame, FVector(A, -0.5f, Low), FVector(B, Deep, Low + Bar), Frame);
				Bench.Box(Side.Frame, FVector(A, -0.5f, High - Bar), FVector(B, Deep, High), Frame);
				Bench.Box(Side.Frame, FVector(A, -0.5f, Low + Bar), FVector(A + Bar, Deep, High - Bar), Frame);
				Bench.Box(Side.Frame, FVector(B - Bar, -0.5f, Low + Bar), FVector(B, Deep, High - Bar), Frame);
				if (Inside) { Bench.Box(Side.Frame, FVector(A + Bar, -0.5f, Low + Bar), FVector(B - Bar, Deep * 0.35f, High - Bar), Inside); }
			}

			void DressCell(const FSide& Side, float X, float W, float H, bool bRoofed, bool bLast)
			{
				const float Roll = Random.FRand();
				switch (Family)
				{
				case EFamily::Stone:
				{
					const float Wide = Theme.Kind == ETheme::Sith ? 26.f : 36.f;
					Pilaster(Side, X, Wide, H, bRoofed);
					if (bLast) { Pilaster(Side, Side.Length, Wide, H, bRoofed); }
					const float A = X + Wide + 16.f, B = X + W - Wide - 16.f, Top = H - 82.f;
					if (B - A < 50.f || Top < 130.f || !IsOpen(Side, A, B, 48.f, Top, 9.f)) { return; }
					Field(Side, A, B, 58.f, Top, 7.f, 4.5f, Theme.Wall, Theme.Panel);
					const float Middle = (A + B) / 2.f;
					if (H > 300.f && Roll < 0.3f && B - A > 120.f && Theme.Fabric)
					{
						const float Scale = FMath::Min((Top - 100.f) / 200.f, 1.5f);
						Bench.Bar(Side.Frame, FVector(Middle - 58.f, 10.f, Top - 20.f), 116.f, 2.2f, Theme.Trim);
						Bench.Shape(Side.Frame, EShape::Banner, FVector(Middle, 6.f, Top - 21.f), FVector(0.95f, 1.f, Scale), Theme.Fabric);
					}
					else if (B - A > 100.f && Top > 200.f)
					{
						// A carved band, and a disc in the middle of the field.
						Field(Side, A + 18.f, B - 18.f, 78.f, Top - 20.f, 2.6f, 3.4f, Theme.Trim, nullptr);
						if (Roll > 0.7f)
						{
							const FFrame Out{ FTransform(FRotator(0.f, 0.f, -90.f), FVector(Middle, 1.f, (58.f + Top) / 2.f)) * Side.Frame.Place };
							Bench.Drum(Out, FVector(0.0, 0.0, 0.0), 26.f, 3.4f, Theme.Trim);
							Bench.Drum(Out, FVector(0.0, 0.0, 1.f), 19.f, 4.f, Theme.Wall);
							Bench.Drum(Out, FVector(0.0, 0.0, 2.f), 7.f, 5.f, Theme.Kind == ETheme::Sith ? Theme.Accent : Theme.Trim);
						}
					}
					break;
				}
				case EFamily::Fine:
				{
					const float A = X + 14.f, B = X + W - 14.f;
					if (B - A < 40.f) { return; }
					if (IsOpen(Side, A, B, 24.f, 102.f, 6.f))
					{
						Bench.Box(Side.Frame, FVector(X + 1.f, -0.5f, 22.f), FVector(X + W - 1.f, 1.6f, 104.f), Theme.Panel);
						Field(Side, A, B, 32.f, 96.f, 4.f, 3.6f, Theme.Panel, nullptr);
						Bench.Box(Side.Frame, FVector(A + 9.f, 0.5f, 41.f), FVector(B - 9.f, 2.9f, 87.f), Theme.Panel);
					}
					if (H > 210.f && IsOpen(Side, A, B, 112.f, H - 40.f, 6.f))
					{
						Field(Side, A, B, 122.f, H - 50.f, 2.2f, 2.4f, Theme.Trim, nullptr);
						if (Roll < 0.34f && H > 260.f)
						{
							// A picture, in colours that somebody paid for.
							const float Middle = (A + B) / 2.f, Half = FMath::Min(52.f, (B - A) * 0.32f);
							Field(Side, Middle - Half, Middle + Half, 148.f, 148.f + Half * 1.5f, 5.f, 6.f, Theme.Trim, Theme.Fabric);
						}
					}
					break;
				}
				case EFamily::Rough:
				{
					const float A = X + 12.f, B = X + W - 12.f;
					if (B - A < 60.f || H < 180.f) { return; }
					if (Roll < 0.3f && IsOpen(Side, A, B, 34.f, 190.f, 8.f))
					{
						// Sheets of metal that somebody screwed over a hole, not quite straight.
						Bench.Box(Side.Frame, FVector(A, -0.5f, 36.f), FVector((A + B) / 2.f + 8.f, 2.4f, 168.f), Theme.Panel);
						Bench.Box(Side.Frame, FVector((A + B) / 2.f - 6.f, 0.5f, 48.f), FVector(B, 3.6f, 184.f), Random.RandHelper(2) ? Theme.Rust : Theme.Panel);
					}
					else if (Roll < 0.55f && IsOpen(Side, A, A + 46.f, 0.f, H, 16.f))
					{
						// Pipes up the wall.
						for (int32 Pipe = 0; Pipe < 2; ++Pipe) { Bench.Drum(Side.Frame, FVector(A + 11.f + Pipe * 19.f, 9.f, 0.f), Pipe ? 4.2f : 6.6f, H, Pipe ? Theme.Steel : Theme.Rust); }
						for (float Z = 60.f; Z < H - 20.f; Z += 110.f) { Bench.Box(Side.Frame, FVector(A, -0.5f, Z), FVector(A + 40.f, 4.f, Z + 5.f), Theme.Dark); }
						if (IsOpen(Side, A + 44.f, A + 86.f, 118.f, 178.f, 14.f))
						{
							Bench.Box(Side.Frame, FVector(A + 46.f, -0.5f, 120.f), FVector(A + 82.f, 13.f, 174.f), Theme.Panel);
							Bench.Box(Side.Frame, FVector(A + 50.f, 12.f, 126.f), FVector(A + 78.f, 14.f, 168.f), Theme.Dark);
							Bench.Box(Side.Frame, FVector(A + 54.f, 13.f, 160.f), FVector(A + 58.f, 14.8f, 164.f), Theme.Accent, 0.f, false);
						}
					}
					else if (Roll < 0.75f && H > 270.f && IsOpen(Side, A, B, 215.f, H - 20.f, 36.f))
					{
						// A cooler that drips on people.
						const float Middle = (A + B) / 2.f;
						Bench.Box(Side.Frame, FVector(Middle - 42.f, 2.f, 222.f), FVector(Middle + 42.f, 34.f, 272.f), Theme.Steel);
						for (int32 Slat = 0; Slat < 7; ++Slat) { Bench.Box(Side.Frame, FVector(Middle - 36.f, 33.f, 228.f + Slat * 5.6f), FVector(Middle + 12.f, 35.6f, 231.f + Slat * 5.6f), Theme.Dark, 0.f, false); }
						Bench.Box(Side.Frame, FVector(Middle - 34.f, 0.f, 214.f), FVector(Middle - 28.f, 30.f, 222.f), Theme.Dark);
						Bench.Box(Side.Frame, FVector(Middle + 28.f, 0.f, 214.f), FVector(Middle + 34.f, 30.f, 222.f), Theme.Dark);
					}
					else if (Roll < 0.88f && H > 230.f && IsOpen(Side, A, B, 196.f, 226.f, 9.f))
					{
						// A tube of light, in one of the two colours this quarter can afford.
						Bench.Box(Side.Frame, FVector(A + 6.f, -0.5f, 206.f), FVector(B - 6.f, 4.f, 214.f), Theme.Dark);
						Bench.Bar(Side.Frame, FVector(A + 10.f, 6.f, 210.f), B - A - 20.f, 1.8f, Random.RandHelper(3) ? Theme.Accent : Theme.Lamp);
					}
					if (H > 260.f && IsOpen(Side, X, X + W, H - 42.f, H - 16.f, 12.f))
					{
						Bench.Bar(Side.Frame, FVector(X, 7.f, H - 24.f), W, 4.4f, Theme.Rust);
						Bench.Bar(Side.Frame, FVector(X, 6.f, H - 35.f), W, 2.4f, Theme.Dark);
					}
					break;
				}
				default:
				{
					// Ribs, plates with a purpose, and a tray of pipes along the top.
					const float Rib = Theme.Kind == ETheme::Mandalore ? 24.f : 16.f;
					if (IsOpen(Side, X, X + Rib, 0.f, H, 19.f))
					{
						Bench.Box(Side.Frame, FVector(X, -1.f, 0.f), FVector(X + Rib, 13.f, H), Theme.Steel);
						Bench.Box(Side.Frame, FVector(X - 2.f, -1.f, 0.f), FVector(X + Rib + 2.f, 18.f, 30.f), Theme.Dark);
						if (bRoofed) { Bench.Box(Side.Frame, FVector(X - 2.f, -1.f, H - 34.f), FVector(X + Rib + 2.f, 19.f, H), Theme.Dark); }
					}
					const float A = X + Rib + 5.f, B = X + W - 5.f, Waist = FMath::Min(118.f, H * 0.5f);
					if (B - A < 40.f) { return; }
					if (IsOpen(Side, A, B, 22.f, Waist, 7.f))
					{
						Bench.Box(Side.Frame, FVector(A, -0.5f, 24.f), FVector(B, 4.5f, Waist - 3.f), Theme.Panel);
						if (Roll < 0.28f)
						{
							for (int32 Slat = 0; Slat < 8; ++Slat) { Bench.Box(Side.Frame, FVector(A + 14.f, 3.5f, 38.f + Slat * 7.f), FVector(B - 14.f, 6.f, 41.6f + Slat * 7.f), Theme.Dark, 0.f, false); }
						}
						else if (Roll < 0.5f) { Field(Side, A + 10.f, B - 10.f, 34.f, Waist - 13.f, 4.f, 6.4f, Theme.Steel, nullptr); }
					}
					if (H > 170.f && IsOpen(Side, A, B, Waist, FMath::Min(H - 50.f, 250.f), 9.f))
					{
						const float Top = FMath::Min(H - 52.f, 250.f);
						Bench.Box(Side.Frame, FVector(A, -0.5f, Waist + 3.f), FVector(B, 2.6f, Top), Theme.Panel);
						if (Roll > 0.78f && Top - Waist > 60.f)
						{
							// A small display that nobody is watching.
							const float Middle = (A + B) / 2.f;
							Bench.Box(Side.Frame, FVector(Middle - 34.f, 1.f, Waist + 14.f), FVector(Middle + 34.f, 7.f, Waist + 58.f), Theme.Dark);
							Bench.Box(Side.Frame, FVector(Middle - 29.f, 6.f, Waist + 19.f), FVector(Middle + 8.f, 7.6f, Waist + 53.f), Theme.Accent, 0.f, false);
							for (int32 Row = 0; Row < 4; ++Row) { Bench.Box(Side.Frame, FVector(Middle + 13.f, 6.f, Waist + 21.f + Row * 8.f), FVector(Middle + 28.f, 7.8f, Waist + 25.f + Row * 8.f), Row == 2 ? Theme.Lamp : Theme.Steel, 0.f, false); }
						}
						else if (Roll > 0.6f)
						{
							Bench.Box(Side.Frame, FVector(A + 12.f, 1.f, Waist + 12.f), FVector(A + 44.f, 11.f, Waist + 62.f), Theme.Steel);
							Bench.Box(Side.Frame, FVector(A + 16.f, 10.f, Waist + 48.f), FVector(A + 22.f, 12.2f, Waist + 54.f), Theme.Accent, 0.f, false);
							Bench.Drum(Side.Frame, FVector(A + 36.f, 6.f, Waist + 62.f), 1.8f, FMath::Max(4.f, H - Waist - 90.f), Theme.Dark);
						}
						Bench.Box(Side.Frame, FVector(A, 0.f, Waist - 2.2f), FVector(B, 5.6f, Waist + 2.2f), Theme.Steel);
					}
					if (H > 215.f && IsOpen(Side, X, X + W, H - 48.f, H - 16.f, 16.f))
					{
						Bench.Bar(Side.Frame, FVector(X, 8.f, H - 24.f), W, 5.f, Theme.Steel);
						Bench.Bar(Side.Frame, FVector(X, 7.f, H - 36.f), W, 3.f, Theme.Dark);
						Bench.Bar(Side.Frame, FVector(X, 13.f, H - 33.f), W, 2.f, Theme.Rust);
					}
					break;
				}
				}
			}

			void DoorFrame(const FOpening& Opening)
			{
				const FBox& Lintel = Opening.Lintel;
				const float High = Lintel.Min.Z - Opening.Floor;
				if (Opening.Floor < -900.f || High < 150.f || High > 900.f) { return; }
				for (const float Sign : { 1.f, -1.f })
				{
					const FVector Out = Opening.bAlongX ? FVector(0.0, Sign, 0.0) : FVector(Sign, 0.0, 0.0);
					const FVector Along = FVector::CrossProduct(Out, FVector::UpVector);
					FVector Corner(0.0, 0.0, Opening.Floor);
					Corner.X = Opening.bAlongX ? (Along.X > 0.0 ? Lintel.Min.X : Lintel.Max.X) : (Sign > 0.f ? Lintel.Max.X : Lintel.Min.X);
					Corner.Y = Opening.bAlongX ? (Sign > 0.f ? Lintel.Max.Y : Lintel.Min.Y) : (Along.Y > 0.0 ? Lintel.Min.Y : Lintel.Max.Y);
					const FFrame Frame = FFrame::Facing(Corner, Out);
					const float W = Opening.bAlongX ? Lintel.GetSize().X : Lintel.GetSize().Y;
					auto Clear = [&](float A, float B, float Low, float Top)
					{
						// Walls beside the opening are where they should be; anything in front of them is not.
						const FBox Space = ToWorld(Frame, FVector(A + 1.f, 1.f, Low + 1.f), FVector(B - 1.f, 12.f, Top - 1.f));
						return IsFree(Space);
					};
					const float Jamb = Family == EFamily::Tech ? 20.f : 26.f, Deep = Family == EFamily::Stone ? 12.f : 9.f;
					UMaterialInterface* Main = Family == EFamily::Tech ? Theme.Dark : Family == EFamily::Rough ? Theme.Steel : Family == EFamily::Fine ? Theme.Panel : Theme.Wall;
					for (const float X : { -Jamb, W })
					{
						if (!Clear(X, X + Jamb, 0.f, High)) { continue; }
						Bench.Box(Frame, FVector(X, -1.f, 0.f), FVector(X + Jamb, Deep, High), Main);
						Bench.Box(Frame, FVector(X - 2.f, -1.f, 0.f), FVector(X + Jamb + 2.f, Deep + 3.f, 26.f), Main);
						// The inner edge is the one that catches the light.
						const float Inner = X < 0.f ? -4.f : W;
						Bench.Box(Frame, FVector(Inner, -1.f, 26.f), FVector(Inner + 4.f, Deep + 1.4f, High), Family == EFamily::Tech ? Theme.Steel : Theme.Trim);
					}
					if (Clear(-Jamb, W + Jamb, High, FMath::Min(High + 24.f, static_cast<float>(Lintel.Max.Z) - Opening.Floor)))
					{
						const float Rise = FMath::Min(24.f, static_cast<float>(Lintel.GetSize().Z) - 1.f);
						Bench.Box(Frame, FVector(-Jamb - 3.f, -1.f, High), FVector(W + Jamb + 3.f, Deep + 3.f, High + Rise), Main);
						if (Family == EFamily::Tech)
						{
							Bench.Box(Frame, FVector(W * 0.2f, Deep + 2.f, High + Rise * 0.35f), FVector(W * 0.8f, Deep + 4.f, High + Rise * 0.6f), Theme.Lamp, 0.f, false);
							for (const float X : { 2.f - Jamb, W + 2.f }) { Bench.Box(Frame, FVector(X + 4.f, Deep - 1.f, 128.f), FVector(X + 12.f, Deep + 1.5f, 146.f), Theme.Accent, 0.f, false); }
						}
						else if (Family != EFamily::Rough)
						{
							Bench.Box(Frame, FVector(W / 2.f - 14.f, -1.f, High - 5.f), FVector(W / 2.f + 14.f, Deep + 6.f, High + Rise + 6.f), Theme.Trim);
							Bench.Box(Frame, FVector(-Jamb - 7.f, -1.f, High + Rise - 6.f), FVector(W + Jamb + 7.f, Deep + 7.f, High + Rise), Main);
						}
					}
				}
			}

			// --- Above ---

			void DressCeiling(int32 Index)
			{
				const FBox& Bounds = Notes.Pieces[Index].Bounds;
				const FVector Size = Bounds.GetSize();
				if (Size.X > 9000.0 || Size.Y > 9000.0) { return; }
				const FVector Middle = Bounds.GetCenter();
				const float Floor = FindFloor(FVector(Middle.X, Middle.Y, Bounds.Min.Z - 1.0), 2500.f);
				const float High = Bounds.Min.Z - Floor;
				if (Floor < -1.e5f || High < 225.f) { return; }
				const bool bBeamsAlongX = Size.X < Size.Y;
				const float Span = bBeamsAlongX ? Size.X : Size.Y, Length = bBeamsAlongX ? Size.Y : Size.X;
				const float Deep = FMath::Clamp((High - 215.f) * 0.2f, 7.f, 34.f);
				const float Pitch = Family == EFamily::Tech ? 240.f : 320.f;
				auto Beam = [&](bool bAlongX, float Offset, float From, float To, float Wide, float Drop, UMaterialInterface* Material, bool bGirder)
				{
					// In pieces, so that it ends where walls and lamps are.
					constexpr float Pace = 40.f;
					const int32 Count = FMath::Max(1, FMath::FloorToInt32((To - From) / Pace));
					float Begin = -1.f;
					for (int32 At = 0; At <= Count; ++At)
					{
						const float A = From + (To - From) * At / Count, B = From + (To - From) * (At + 1) / Count;
						bool bFree = At < Count;
						if (bFree)
						{
							const FVector Low = bAlongX ? FVector(Bounds.Min.X + A, Bounds.Min.Y + Offset - Wide / 2.f, Bounds.Min.Z - Drop) : FVector(Bounds.Min.X + Offset - Wide / 2.f, Bounds.Min.Y + A, Bounds.Min.Z - Drop);
							const FVector Top = bAlongX ? FVector(Bounds.Min.X + B, Bounds.Min.Y + Offset + Wide / 2.f, Bounds.Min.Z - 0.7f) : FVector(Bounds.Min.X + Offset + Wide / 2.f, Bounds.Min.Y + B, Bounds.Min.Z - 0.7f);
							const FBox Space(Low, Top);
							bFree = IsFree(Space, Index);
							for (const FLampSpot& Lamp : Notes.Lamps) { bFree &= !Space.ExpandBy(34.0).IsInsideXY(Lamp.Location) || Lamp.Location.Z < Bounds.Min.Z - 200.0 || Lamp.Location.Z > Bounds.Min.Z; }
						}
						if (bFree && Begin < 0.f) { Begin = A; }
						if (!bFree && Begin >= 0.f)
						{
							const float End = A;
							if (End - Begin > 60.f)
							{
								const FFrame Frame{ bAlongX ? FTransform(FVector(Bounds.Min.X + Begin, Bounds.Min.Y + Offset, Bounds.Min.Z)) : FTransform(FRotator(0.f, 90.f, 0.f), FVector(Bounds.Min.X + Offset, Bounds.Min.Y + Begin, Bounds.Min.Z)) };
								if (bGirder) { Bench.Shape(Frame, EShape::Girder, FVector(0.f, 0.f, -Drop), FVector((End - Begin) / 100.f, Wide / 20.f, Drop / 24.f), Material); }
								else
								{
									Bench.Box(Frame, FVector(0.f, -Wide / 2.f, -Drop), FVector(End - Begin, Wide / 2.f, 1.f), Material);
									if (Drop > 14.f && Family != EFamily::Rough) { Bench.Box(Frame, FVector(0.f, -Wide / 2.f - 4.f, -Drop * 0.4f), FVector(End - Begin, Wide / 2.f + 4.f, 1.f), Material); }
								}
							}
							Begin = -1.f;
						}
					}
				};
				UMaterialInterface* Material = Family == EFamily::Stone ? (Theme.Kind == ETheme::Rustic ? Theme.Wood : Theme.Wall) : Family == EFamily::Fine ? Theme.Panel : Theme.Dark;
				const int32 Beams = FMath::Clamp(FMath::RoundToInt32(Length / Pitch), 1, 40);
				for (int32 Number = 0; Number < Beams; ++Number) { Beam(bBeamsAlongX, (Number + 0.5f) * Length / Beams, 46.f, Span - 46.f, Family == EFamily::Tech ? 20.f : 30.f, Deep, Material, Family == EFamily::Tech || Family == EFamily::Rough); }
				if (Span > 520.f && Family != EFamily::Rough)
				{
					// Coffers, or a tray of ducts between the girders.
					const int32 Lines = Family == EFamily::Tech ? 2 : FMath::Clamp(FMath::RoundToInt32(Span / 420.f), 1, 8);
					for (int32 Number = 0; Number < Lines; ++Number)
					{
						const float Offset = Family == EFamily::Tech ? (Number == 0 ? 110.f : Span - 110.f) : (Number + 1.f) * Span / (Lines + 1.f);
						Beam(!bBeamsAlongX, Offset, 46.f, Length - 46.f, Family == EFamily::Tech ? 46.f : 22.f, Deep * 0.62f, Family == EFamily::Tech ? Theme.Panel : Material, false);
					}
				}
			}

			// --- Light ---

			void DressLamp(const FLampSpot& Lamp)
			{
				UPointLightComponent* Light = Lamp.Light;
				const FVector At = Lamp.Location;
				const float Ceiling = FindCeiling(At), Floor = FindFloor(At, 900.f);
				const FLinearColor Colour = Light->GetLightColor();
				const bool bAbove = Ceiling - At.Z < 190.f;
				Light->SetSourceRadius(9.f);
				Light->SetSoftSourceRadius(30.f);
				Light->SetVolumetricScatteringIntensity(0.7f);
				if (bAbove)
				{
					const FFrame Frame{ FTransform(FVector(At.X, At.Y, Ceiling)) };
					const float Drop = Ceiling - At.Z;
					float Face = 6.f;
					switch (Family)
					{
					case EFamily::Tech:
						Face = 9.f;
						Bench.Box(Frame, FVector(-64.f, -17.f, -8.f), FVector(64.f, 17.f, 0.5f), Theme.Dark, 0.f, false);
						Bench.Box(Frame, FVector(-57.f, -11.f, -9.2f), FVector(57.f, 11.f, -7.4f), Theme.Lamp, 0.f, false);
						for (const float X : { -30.f, 0.f, 30.f }) { Bench.Box(Frame, FVector(X - 1.f, -14.f, -11.f), FVector(X + 1.f, 14.f, -8.5f), Theme.Steel, 0.f, false); }
						break;
					case EFamily::Rough:
						Face = FMath::Min(Drop, 46.f);
						Bench.Drum(Frame, FVector(0.f, 0.f, -Face + 12.f), 0.8f, Face - 12.f, Theme.Dark, false);
						Bench.Drum(Frame, FVector(0.f, 0.f, -Face + 6.f), 8.f, 8.f, Theme.Dark, false);
						Bench.Drum(Frame, FVector(0.f, 0.f, -Face - 6.f), 5.f, 13.f, Theme.Lamp, false);
						Bench.Drum(Frame, FVector(0.f, 0.f, -Face + 5.f), 19.f, 2.2f, Theme.Rust, false);
						break;
					case EFamily::Fine:
						Face = FMath::Clamp(Drop * 0.8f, 26.f, 90.f);
						Bench.Drum(Frame, FVector(0.f, 0.f, -4.f), 13.f, 4.f, Theme.Trim, false);
						Bench.Drum(Frame, FVector(0.f, 0.f, -Face), 1.4f, Face, Theme.Trim, false);
						Bench.Drum(Frame, FVector(0.f, 0.f, -Face - 5.f), 46.f, 6.f, Theme.Trim, false);
						Bench.Drum(Frame, FVector(0.f, 0.f, -Face - 6.4f), 41.f, 2.f, Theme.Lamp, false);
						Bench.Drum(Frame, FVector(0.f, 0.f, -Face - 9.f), 14.f, 5.f, Theme.Trim, false);
						break;
					default:
						Face = FMath::Clamp(Drop, 34.f, 130.f);
						for (int32 Chain = 0; Chain < 3; ++Chain)
						{
							const float Angle = Chain * UE_TWO_PI / 3.f;
							Bench.Drum(Frame, FVector(FMath::Cos(Angle) * 21.f, FMath::Sin(Angle) * 21.f, -Face + 4.f), 0.7f, Face - 4.f, Theme.Dark, false);
						}
						Bench.Shape(Frame, EShape::Bowl, FVector(0.f, 0.f, -Face - 12.f), FVector(0.5f, 0.5f, 0.36f), Theme.Trim, 0.f, false);
						Bench.Drum(Frame, FVector(0.f, 0.f, -Face - 1.f), 20.f, 3.f, Theme.Lamp, false);
						break;
					}
					if (!Lamp.bSwitched) { Downlight(Light, FVector(At.X, At.Y, Ceiling - Face - 6.f), Colour); }
					return;
				}
				// Against a wall, or standing on the floor.
				for (const FVector& Way : { FVector(1.0, 0.0, 0.0), FVector(-1.0, 0.0, 0.0), FVector(0.0, 1.0, 0.0), FVector(0.0, -1.0, 0.0) })
				{
					for (float Reach = 12.f; Reach < 100.f; Reach += 8.f)
					{
						const FVector There = At + Way * Reach;
						if (!Solids.FilterByPredicate([&There](const FBox& Solid) { return Solid.IsInside(There) && Solid.GetSize().Z > 140.0; }).IsEmpty())
						{
							const FFrame Frame = FFrame::Facing(At + Way * (Reach - 4.f) - FVector(0.0, 0.0, 20.0), -Way);
							Bench.Box(Frame, FVector(-9.f, -4.f, -14.f), FVector(9.f, 5.f, 30.f), Theme.Trim, 0.f, false);
							Bench.Box(Frame, FVector(-6.f, 5.f, -8.f), FVector(6.f, 10.f, 24.f), Theme.Lamp, 0.f, false);
							Bench.Box(Frame, FVector(-8.f, 4.f, -12.f), FVector(8.f, 12.f, -8.f), Theme.Dark, 0.f, false);
							Bench.Box(Frame, FVector(-8.f, 4.f, 24.f), FVector(8.f, 12.f, 28.f), Theme.Dark, 0.f, false);
							return;
						}
					}
				}
				if (Floor > -1.e5f && At.Z - Floor > 90.f && At.Z - Floor < 520.f)
				{
					const FFrame Frame{ FTransform(FVector(At.X, At.Y, Floor)) };
					const float High = At.Z - Floor;
					if (!IsFree(FBox(FVector(At.X - 12.f, At.Y - 12.f, Floor + 3.f), FVector(At.X + 12.f, At.Y + 12.f, At.Z)))) { return; }
					if (Used.ContainsByPredicate([&](const FVector& Person) { return FVector::Dist2D(Person, At) < 120.0; })) { return; }
					Bench.Drum(Frame, FVector::ZeroVector, 17.f, 7.f, Theme.Dark, false);
					Bench.Drum(Frame, FVector(0.f, 0.f, 7.f), 3.4f, High - 14.f, Theme.Steel, false);
					Bench.Drum(Frame, FVector(0.f, 0.f, High - 11.f), 12.f, 4.f, Theme.Dark, false);
					Bench.Drum(Frame, FVector(0.f, 0.f, High - 7.f), 9.f, 19.f, Theme.Lamp, false);
					Bench.Drum(Frame, FVector(0.f, 0.f, High + 12.f), 14.f, 4.f, Theme.Dark, false);
				}
			}

			/** What a fixture really does: a pool of light below it, and only a little on the ceiling. */
			void Downlight(UPointLightComponent* Light, const FVector& Where, const FLinearColor& Colour)
			{
				AActor* Owner = Light->GetOwner();
				USpotLightComponent* Pool = NewObject<USpotLightComponent>(Owner, TEXT("Pool"));
				Pool->SetMobility(EComponentMobility::Movable);
				Pool->SetupAttachment(Light);
				Owner->AddInstanceComponent(Pool);
				Pool->RegisterComponent();
				Pool->SetWorldLocationAndRotation(Where, FRotator(-90.f, 0.f, 0.f));
				Pool->SetIntensityUnits(ELightUnits::Candelas);
				Pool->SetIntensity(Light->Intensity * 2.6f);
				Pool->SetAttenuationRadius(Light->AttenuationRadius * 1.5f);
				Pool->SetLightColor(Colour);
				Pool->SetInnerConeAngle(24.f);
				Pool->SetOuterConeAngle(66.f);
				Pool->SetSourceRadius(10.f);
				Pool->SetSoftSourceRadius(24.f);
				Pool->SetVolumetricScatteringIntensity(1.6f);
				Pool->SetCastShadows(true);
				Light->SetIntensity(Light->Intensity * 0.42f);
				Light->SetCastShadows(false);
				Light->SetWorldLocation(FVector(Where.X, Where.Y, FMath::Min(Where.Z - 26.0, Light->GetComponentLocation().Z)));
				Light->SetSourceRadius(24.f);
			}

			// --- Things that move, and things to use ---

			void DressProps()
			{
				TArray<ASpectreDoor*> Doors;
				TArray<ASpectreInteractableProp*> Props;
				for (TActorIterator<ASpectreDoor> It(&World); It; ++It) { Doors.Add(*It); }
				for (TActorIterator<ASpectreInteractableProp> It(&World); It; ++It) { Props.Add(*It); }
				for (ASpectreDoor* Door : Doors)
				{
					const FBox Bounds = Door->Panel->Bounds.GetBox();
					const FVector Size = Bounds.GetSize();
					if (Size.Z < 90.0 || Size.GetMax() > 1500.0) { continue; }
					FVector Laid;
					const FFrame Frame = FFrame::Inside(Bounds, Laid);
					FBench Parts(Theme);
					Parts.DoorLeaf(Frame, Laid);
					Attach(*Door, *Door->Panel, Parts.Parts, true);
					Door->Panel->SetVisibility(false, false);
				}
				for (ASpectreInteractableProp* Prop : Props)
				{
					const FBox Bounds = Prop->Mesh->Bounds.GetBox();
					const FVector Size = Bounds.GetSize();
					UMaterialInterface* Material = Prop->Mesh->GetMaterial(0);
					if (Size.GetMax() > 900.0 || !Material) { continue; }
					FVector Laid;
					const FFrame Frame = FFrame::Inside(Bounds, Laid);
					FBench Parts(Theme);
					const FString Label = Prop->GetActorLabel();
					if (Material->GetName().Contains(TEXT("Glow")))
					{
						Panel(Parts, Frame, Laid);
						Attach(*Prop, *Prop->Mesh, Parts.Parts, true);
						continue;
					}
					if (Named(Label, { TEXT("Door"), TEXT("Hatch"), TEXT("WayOut"), TEXT("Guard") }) && Laid.Z > 150.0 && Laid.Y < 60.0) { Parts.DoorLeaf(Frame, Laid); }
					else if (Named(Label, { TEXT("Terminal"), TEXT("Jammer"), TEXT("Comm"), TEXT("Recorder"), TEXT("DroidConsole") }) && Laid.Z > 60.0) { Parts.Console(Frame, Laid); }
					else { Parts.Furnish(Label, Frame, Laid, Material, Random); }
					if (Parts.Parts.IsEmpty()) { continue; }
					Attach(*Prop, *Prop->Mesh, Parts.Parts, true);
					Prop->Mesh->SetVisibility(false, false);
				}
			}

			/** Ships and other things made of several boxes that move as one. */
			void DressMachines()
			{
				UStaticMesh* const Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
				UStaticMesh* const Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
				for (TActorIterator<AActor> It(&World); It; ++It)
				{
					if (It->GetClass() != AActor::StaticClass()) { continue; }
					TInlineComponentArray<UStaticMeshComponent*> Meshes(*It);
					for (UStaticMeshComponent* Mesh : Meshes)
					{
						const bool bRound = Mesh->GetStaticMesh() == Cylinder;
						if (Mesh->IsA<UInstancedStaticMeshComponent>() || (Mesh->GetStaticMesh() != Cube && !bRound) || !Mesh->GetMaterial(0)) { continue; }
						const FVector Size = Mesh->GetRelativeScale3D() * 100.0;
						if (Size.GetMin() < 0.4 || Size.GetMax() > 60000.0) { continue; }
						UMaterialInterface* Material = SpectreSurfaces::Moving(Mesh->GetMaterial(0));
						Mesh->SetMaterial(0, Material);
						// What can be walked into keeps the shape it is walked into with.
						if (Mesh->GetCollisionEnabled() != ECollisionEnabled::NoCollision || (bRound && !FMath::IsNearlyEqual(Size.X, Size.Y, 0.1))) { continue; }
						FTransform Fit;
						UStaticMesh* Shape = bRound ? SpectreMeshKit::Drum(Size.X / 2.f, Size.Z, Fit) : SpectreMeshKit::Box(Size, Fit);
						const FTransform Before(Mesh->GetRelativeRotation(), Mesh->GetRelativeLocation());
						Mesh->SetStaticMesh(Shape);
						Mesh->SetRelativeTransform(Fit * Before);
					}
				}
			}

			/** A screen or a plate that glows gets an edge to sit in. */

			void Panel(FBench& Parts, const FFrame& Frame, const FVector& Size) const
			{
				if (Size.X < 14.0) { return; }
				if (Size.Z < 16.0 && Size.Y > 14.0)
				{
					for (const float Y : { -3.f, static_cast<float>(Size.Y) }) { Parts.Box(Frame, FVector(-3.f, Y, -2.f), FVector(Size.X + 3.f, Y + 3.f, Size.Z + 1.2f), Theme.Dark); }
					for (const float X : { -3.f, static_cast<float>(Size.X) }) { Parts.Box(Frame, FVector(X, 0.f, -2.f), FVector(X + 3.f, Size.Y, Size.Z + 1.2f), Theme.Dark); }
				}
				else if (Size.Y < 40.0)
				{
					for (const float Z : { -4.f, static_cast<float>(Size.Z) }) { Parts.Box(Frame, FVector(-4.f, -1.5f, Z), FVector(Size.X + 4.f, Size.Y + 1.5f, Z + 4.f), Theme.Dark); }
					for (const float X : { -4.f, static_cast<float>(Size.X) }) { Parts.Box(Frame, FVector(X, -1.5f, 0.f), FVector(X + 4.f, Size.Y + 1.5f, Size.Z), Theme.Dark); }
				}
			}

			// --- What people leave along the walls ---

			void Clutter()
			{
				for (const int32 Index : Walls)
				{
					const FPiece& Piece = Notes.Pieces[Index];
					if (Piece.Label.Contains(TEXT("Lintel"))) { continue; }
					const FVector Size = Piece.Bounds.GetSize();
					for (const float Sign : { 1.f, -1.f })
					{
						FSide Side;
						if (!FindSide(Index, Size.X >= Size.Y, Sign, Side) || Side.Length < 240.f || Side.Height < 190.f) { continue; }
						for (float X = 60.f; X + 170.f < Side.Length; X += 210.f)
						{
							if (Random.FRand() > 0.42f) { continue; }
							const float Wide = Random.FRandRange(90.f, 150.f), Deep = Random.FRandRange(38.f, 54.f);
							// The thing itself, and enough floor in front of it to walk past with company.
							if (!IsFree(ToWorld(Side.Frame, FVector(X, 1.f, 3.f), FVector(X + Wide, Deep + 6.f, 185.f)), Side.Wall)) { continue; }
							if (!IsFree(ToWorld(Side.Frame, FVector(X - 40.f, 1.f, 12.f), FVector(X + Wide + 40.f, Deep + 235.f, 120.f)), Side.Wall)) { continue; }
							const FVector Middle = Side.Frame.Place.TransformPosition(FVector(X + Wide / 2.f, Deep / 2.f, 0.f));
							if (Used.ContainsByPredicate([&](const FVector& Person) { return FVector::Dist2D(Person, Middle) < 250.0; })) { continue; }
							if (Openings.ContainsByPredicate([&](const FOpening& Opening) { return Opening.Lintel.ExpandBy(FVector(170.0, 170.0, 900.0)).IsInside(Middle); })) { continue; }
							if (Openers.ContainsByPredicate([&](const FBox& Door) { return Door.ExpandBy(FVector(230.0, 230.0, 400.0)).IsInside(Middle); })) { continue; }
							// It has to stand on one floor, all of it.
							const FVector Far = Side.Frame.Place.TransformPosition(FVector(X + Wide, Deep, 10.f)), Near = Side.Frame.Place.TransformPosition(FVector(X, Deep, 10.f));
							const float Level = Side.Frame.Place.GetLocation().Z;
							if (!FMath::IsNearlyEqual(FindFloor(Far, 30.f), Level, 1.f) || !FMath::IsNearlyEqual(FindFloor(Near, 30.f), Level, 1.f)) { continue; }
							const FFrame Spot{ FTransform(FVector(X, 4.f, 0.f)) * Side.Frame.Place };
							const FVector Room(Wide, Deep, 0.f);
							const float High = Leave(Spot, Room);
							Block(Spot, FVector(Wide, Deep, High));
							++Clutters;
						}
					}
				}
			}

			float Leave(const FFrame& Spot, const FVector& Room)
			{
				const float Roll = Random.FRand();
				auto Fill = [&](float High) { return FVector(Room.X, Room.Y, High); };
				if (Family == EFamily::Stone || Family == EFamily::Fine)
				{
					if (Roll < 0.28f)
					{
						// A plant in a trough, or two urns on plinths.
						Bench.Plain(Spot, Fill(44.f), Theme.Wall);
						for (float X = 24.f; X < Room.X - 12.f; X += 40.f) { Bench.Shape(Spot, EShape::Fern, FVector(X, Room.Y / 2.f, 40.f), FVector(0.62f, 0.62f, Random.FRandRange(0.6f, 0.9f)), Leaves(), Random.FRandRange(0.f, 360.f)); }
						return 44.f;
					}
					if (Roll < 0.5f)
					{
						for (const float X : { 22.f, static_cast<float>(Room.X) - 22.f })
						{
							Bench.Plain(FFrame{ FTransform(FVector(X - 18.f, Room.Y / 2.f - 18.f, 0.f)) * Spot.Place }, FVector(36.f, 36.f, 78.f), Theme.Wall);
							Bench.Shape(Spot, EShape::Urn, FVector(X, Room.Y / 2.f, 78.f), FVector(0.55f, 0.55f, 0.62f), Theme.Trim);
						}
						return 78.f;
					}
					if (Roll < 0.74f) { Bench.Seat(Spot, Fill(46.f), Theme.Wood, false); return 46.f; }
					if (Roll < 0.9f) { Bench.Shelf(Spot, Fill(176.f), Theme.Wood, Random); return 176.f; }
					Bench.Cabinet(Spot, Fill(96.f), Theme.Wood);
					Bench.Shape(Spot, EShape::Bowl, FVector(Room.X / 2.f, Room.Y / 2.f, 96.f), FVector(0.36f, 0.36f, 0.3f), Theme.Trim);
					return 96.f;
				}
				if (Roll < 0.26f) { Bench.Crates(Spot, Fill(Random.RandHelper(2) ? 68.f : 134.f), Theme.Kind == ETheme::Undercity ? Theme.Rust : Theme.Panel, Random); return Bench.Parts.IsEmpty() ? 0.f : 68.f; }
				if (Roll < 0.46f)
				{
					for (float X = 22.f; X < Room.X - 14.f; X += 44.f) { Bench.Shape(Spot, EShape::Barrel, FVector(X, Room.Y / 2.f + Random.FRandRange(-4.f, 4.f), 0.f), FVector(0.6f, 0.6f, Random.FRandRange(0.86f, 0.98f)), Random.FRand() < 0.4f ? Theme.Warning : Random.FRand() < 0.6f ? Theme.Rust : Theme.Panel, Random.FRandRange(0.f, 360.f)); }
					return 90.f;
				}
				if (Roll < 0.62f) { Bench.Cabinet(Spot, Fill(182.f), Theme.Panel); return 182.f; }
				if (Roll < 0.76f) { Bench.Console(Spot, Fill(98.f)); return 98.f; }
				if (Roll < 0.88f)
				{
					// A generator: a drum on feet, with its pipes and a dial.
					Bench.Box(Spot, FVector(0.f, 4.f, 0.f), FVector(Room.X, Room.Y - 4.f, 14.f), Theme.Dark);
					Bench.Bar(Spot, FVector(6.f, Room.Y / 2.f, 46.f), Room.X - 12.f, 27.f, Theme.Panel);
					for (float X = 14.f; X < Room.X - 10.f; X += 34.f) { Bench.Bar(Spot, FVector(X, Room.Y / 2.f, 46.f), 6.f, 29.f, Theme.Steel); }
					Bench.Box(Spot, FVector(Room.X * 0.3f, Room.Y * 0.3f, 70.f), FVector(Room.X * 0.7f, Room.Y * 0.8f, 94.f), Theme.Dark);
					Bench.Box(Spot, FVector(Room.X * 0.36f, Room.Y * 0.8f - 0.6f, 76.f), FVector(Room.X * 0.5f, Room.Y * 0.8f + 1.f, 88.f), Theme.Accent, 0.f, false);
					return 94.f;
				}
				Bench.Seat(Spot, Fill(46.f), Theme.Steel, false);
				return 46.f;
			}

			UMaterialInterface* Leaves() const
			{
				static UMaterialInterface* Green = nullptr;
				if (!Green) { Green = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Surfaces/MI_Leaves.MI_Leaves")); }
				return Green ? Green : Theme.Fabric;
			}

			void Block(const FFrame& Spot, const FVector& Size)
			{
				if (Size.Z < 5.0) { return; }
				if (!Blocks)
				{
					Blocks = World.SpawnActor<AActor>();
					Blocks->SetActorLabel(TEXT("DressingBlocks"));
					USceneComponent* Root = NewObject<USceneComponent>(Blocks, TEXT("Root"));
					Blocks->SetRootComponent(Root);
					Blocks->AddInstanceComponent(Root);
					Root->RegisterComponent();
				}
				UBoxComponent* Box = NewObject<UBoxComponent>(Blocks);
				Box->SetBoxExtent(Size * 0.5);
				Box->SetCollisionProfileName(TEXT("BlockAll"));
				Box->SetupAttachment(Blocks->GetRootComponent());
				Box->SetWorldTransform(FTransform(Size * 0.5) * Spot.Place);
				Blocks->AddInstanceComponent(Box);
				Box->RegisterComponent();
				Solids.Add(ToWorld(Spot, FVector::ZeroVector, Size));
			}

			// --- Under the open sky ---

			bool IsWild() const
			{
				switch (Theme.Kind)
				{
				case ETheme::Temple: case ETheme::Senate: case ETheme::Luxury: case ETheme::Undercity: return false;
				default: return true;
				}
			}

			FBox Extent() const
			{
				FBox Whole(ForceInit);
				for (const FPiece& Piece : Notes.Pieces) { if (Piece.Bounds.GetSize().GetMax() < 9000.0 && Piece.Bounds.Max.Z > -200.0) { Whole += Piece.Bounds; } }
				return Whole;
			}

			EShape AnyRock() { return static_cast<EShape>(static_cast<int32>(EShape::RockA) + Random.RandHelper(3)); }

			/** Stones and tufts, thick in some places and thin in others, as wind and feet leave them. Nothing here is higher than a boot. */
			void Scatter()
			{
				if (!IsWild()) { return; }
				int32 Left = 1500;
				for (const FPiece& Piece : TArray<FPiece>(Notes.Pieces))
				{
					const FVector Size = Piece.Bounds.GetSize();
					const UMaterialInterface* Material = Piece.Actor->GetStaticMeshComponent()->GetMaterial(0);
					if (Size.GetMax() > 15000.0 || Size.X < 500.0 || Size.Y < 500.0 || (Material != Theme.Ground && !Piece.Label.Contains(TEXT("Floor")))) { continue; }
					const FVector Middle(Piece.Bounds.GetCenter().X, Piece.Bounds.GetCenter().Y, Piece.Bounds.Max.Z + 8.0);
					if (FindCeiling(Middle) < 1.e5f) { continue; }
					// Snow and dust do not stop at a threshold.
					const bool bCovered = Theme.Kind == ETheme::Frost || Theme.Kind == ETheme::Derelict || Theme.Kind == ETheme::RedRustic || Theme.Kind == ETheme::Dathomir || Theme.Kind == ETheme::Swamp || Theme.Kind == ETheme::Salt;
					if (bCovered) { Piece.Actor->GetStaticMeshComponent()->SetMaterial(0, Theme.Ground); }
					const bool bSoil = bCovered || Material == Theme.Ground;
					const int32 Count = FMath::Min(Left, FMath::RoundToInt32(Size.X * Size.Y / (bSoil ? 22000.0 : 60000.0)));
					Left -= Count;
					for (int32 Index = 0; Index < Count; ++Index)
					{
						const FVector At(Random.FRandRange(Piece.Bounds.Min.X + 20.0, Piece.Bounds.Max.X - 20.0), Random.FRandRange(Piece.Bounds.Min.Y + 20.0, Piece.Bounds.Max.Y - 20.0), Piece.Bounds.Max.Z);
						const double Thick = FMath::PerlinNoise2D(FVector2D(At) / 420.0) + 0.55 * FMath::PerlinNoise2D(FVector2D(At) / 130.0);
						if (Thick < Random.FRandRange(-0.25f, 0.45f)) { continue; }
						if (!FMath::IsNearlyEqual(FindFloor(At + FVector(0.0, 0.0, 4.0), 20.f), At.Z, 0.5) || FindCeiling(At + FVector(0.0, 0.0, 6.0)) < 1.e5f) { continue; }
						if (!IsFree(FBox::BuildAABB(At + FVector(0.0, 0.0, 14.0), FVector(16.0, 16.0, 10.0)))) { continue; }
						const FFrame Frame{ FTransform(At) };
						const float Yaw = Random.FRandRange(0.f, 360.f);
						if (bSoil && Theme.Grass && Random.FRand() < 0.62f)
						{
							const float Tall = Random.FRandRange(0.16f, 0.44f);
							Bench.Shape(Frame, EShape::Grass, FVector::ZeroVector, FVector(Tall * 1.15f, Tall * 1.15f, Tall), Theme.Grass, Yaw, false);
							continue;
						}
						const float Large = FMath::Pow(Random.FRand(), 3.f) * 0.2f + 0.05f;
						Bench.Shape(Frame, AnyRock(), FVector(0.f, 0.f, Large * 22.f), FVector(Large * 1.3f, Large, Large * 0.7f), Theme.Rock, Yaw, Large > 0.1f);
					}
				}
				// Whatever rolls or blows about stops at the foot of a wall.
				for (const int32 Index : Walls)
				{
					const FVector Size = Notes.Pieces[Index].Bounds.GetSize();
					for (const float Sign : { 1.f, -1.f })
					{
						FSide Side;
						if (Size.GetMax() < 500.0 || !FindSide(Index, Size.X >= Size.Y, Sign, Side) || Side.Height < 150.f) { continue; }
						for (float X = 40.f; X < Side.Length - 40.f; X += Random.FRandRange(60.f, 260.f))
						{
							const FVector Foot = Side.Frame.Place.TransformPosition(FVector(X, 24.f, 6.f));
							if (FindCeiling(Foot) < 1.e5f || !IsFree(FBox::BuildAABB(Foot + FVector(0.0, 0.0, 30.0), FVector(30.0, 30.0, 20.0)), Side.Wall)) { continue; }
							if (Openings.ContainsByPredicate([&](const FOpening& Opening) { return Opening.Lintel.ExpandBy(FVector(70.0, 70.0, 900.0)).IsInside(Foot); })) { continue; }
							const float Large = Random.FRandRange(0.14f, 0.5f);
							if (Theme.Grass && Random.FRand() < 0.5f) { Bench.Shape(Side.Frame, EShape::Grass, FVector(X, 16.f, 0.f), FVector(Large, Large, Large * 1.1f), Theme.Grass, Random.FRandRange(0.f, 360.f), false); }
							else { Bench.Shape(Side.Frame, AnyRock(), FVector(X, 4.f, Large * 20.f), FVector(Large * 1.4f, Large * 0.8f, Large), Theme.Rock, Random.FRandRange(-20.f, 20.f)); }
						}
					}
				}
			}

			/** The land outside: ground to the horizon, and heights that grow with the distance. Cities build their own skyline. */
			void Beyond()
			{
				const FBox Whole = Extent();
				if (!IsWild() || !Whole.IsValid) { return; }
				const FVector Centre = Whole.GetCenter();
				const FVector2D Half(Whole.GetExtent().X + 60.0, Whole.GetExtent().Y + 60.0);
				const bool bGround = Notes.Pieces.ContainsByPredicate([](const FPiece& Piece) { return Piece.Bounds.GetSize().X > 20000.0 && Piece.Bounds.GetSize().Y > 20000.0; });
				constexpr double Far = 90000.0;
				const double Top = -25.0;
				if (!bGround)
				{
					const FFrame Frame{ FTransform(FVector(Centre.X, Centre.Y, Top)) };
					Bench.Box(Frame, FVector(-Far, Half.Y, -60.0), FVector(Far, Far, 0.0), Theme.Ground, 0.f, false);
					Bench.Box(Frame, FVector(-Far, -Far, -60.0), FVector(Far, -Half.Y, 0.0), Theme.Ground, 0.f, false);
					Bench.Box(Frame, FVector(Half.X, -Half.Y, -60.0), FVector(Far, Half.Y, 0.0), Theme.Ground, 0.f, false);
					Bench.Box(Frame, FVector(-Far, -Half.Y, -60.0), FVector(-Half.X, Half.Y, 0.0), Theme.Ground, 0.f, false);
				}
				FVector ToSun = FVector::UpVector;
				for (TActorIterator<ADirectionalLight> It(&World); It; ++It) { ToSun = -It->GetActorForwardVector(); }
				const double Edge = Half.Size();
				for (int32 Ring = 0; Ring < 4; ++Ring)
				{
					const int32 Count = 13 + Ring * 5;
					const double Distance = Edge + 2600.0 * FMath::Pow(2.35, Ring);
					for (int32 Index = 0; Index < Count; ++Index)
					{
						const double Angle = UE_TWO_PI * (Index + Random.FRandRange(-0.38f, 0.38f)) / Count;
						const FVector Out(FMath::Cos(Angle), FMath::Sin(Angle), 0.0);
						const double Away = Distance * Random.FRandRange(0.82f, 1.22f);
						double High = (500.0 + Away * 0.17) * Random.FRandRange(0.45f, 1.25f);
						// The sun has to come in, and it sits low in some places.
						if (FVector::DotProduct(Out, ToSun.GetSafeNormal2D()) > 0.86) { High = FMath::Min(High, FMath::Max(120.0, (Away - Edge) * ToSun.Z / FMath::Max(0.1, ToSun.Size2D()) * 0.4)); }
						const FVector At = FVector(Centre.X, Centre.Y, Top) + Out * Away;
						const double Wide = FMath::Max(High * Random.FRandRange(1.5f, 3.2f), 500.0);
						if (!IsFree(FBox::BuildAABB(At + FVector(0.0, 0.0, 300.0), FVector(Wide * 0.6, Wide * 0.6, 600.0)))) { continue; }
						// Sunk, so that it rises from the ground instead of lying on it.
						Bench.Shape(FFrame{ FTransform(At) }, AnyRock(), FVector(0.0, 0.0, High * 0.3), FVector(Wide, Wide * Random.FRandRange(0.6f, 1.f), High * 1.4) / 100.0, Theme.Rock, Random.FRandRange(0.f, 360.f), Ring < 2);
					}
				}
			}

			// --- The end ---


			void Write()
			{
				if (Bench.Parts.IsEmpty()) { return; }
				AActor* Actor = World.SpawnActor<AActor>();
				Actor->SetActorLabel(TEXT("Dressing"));
				USceneComponent* Root = NewObject<USceneComponent>(Actor, TEXT("Root"));
				Root->SetMobility(EComponentMobility::Static);
				Actor->SetRootComponent(Root);
				Actor->AddInstanceComponent(Root);
				Root->RegisterComponent();
				TMap<TTuple<UStaticMesh*, UMaterialInterface*, bool>, TArray<FTransform>> Groups;
				for (const FPart& Part : Bench.Parts) { Groups.FindOrAdd(MakeTuple(Part.Mesh, Part.Material, Part.bShadow)).Add(Part.Place); }
				for (const auto& Group : Groups)
				{
					UInstancedStaticMeshComponent* Mesh = NewObject<UInstancedStaticMeshComponent>(Actor);
					Mesh->SetMobility(EComponentMobility::Static);
					Mesh->SetStaticMesh(Group.Key.Get<0>());
					Mesh->SetMaterial(0, Group.Key.Get<1>());
					Mesh->SetCastShadow(Group.Key.Get<2>());
					Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					Mesh->SetCanEverAffectNavigation(false);
					Mesh->SetupAttachment(Root);
					Actor->AddInstanceComponent(Mesh);
					Mesh->RegisterComponent();
					Mesh->AddInstances(Group.Value, false, true);
				}
			}

			void Atmosphere()
			{
				AExponentialHeightFog* Fog = nullptr;
				for (TActorIterator<AExponentialHeightFog> It(&World); It; ++It) { Fog = *It; }
				if (!Fog)
				{
					Fog = World.SpawnActor<AExponentialHeightFog>(FVector(0.0, 0.0, -200.0), FRotator::ZeroRotator);
					Fog->SetActorLabel(TEXT("Haze"));
				}
				UExponentialHeightFogComponent* Haze = Fog->GetComponent();
				Haze->SetVolumetricFog(true);
				Haze->SetVolumetricFogScatteringDistribution(0.35f);
				Haze->SetVolumetricFogAlbedo(FLinearColor(0.88f, 0.9f, 0.94f).ToFColor(true));
				if (Notes.bOutdoors)
				{
					Weather(World, Theme);
				}
				else
				{
					// Only the air in the rooms: stars and the void outside stay clear.
					Haze->SetFogDensity(Theme.Haze);
					Haze->SetFogHeightFalloff(0.02f);
					Haze->SetFogInscatteringColor(Theme.HazeColour * 0.02f);
					Haze->SetFogMaxOpacity(0.75f);
					Haze->SetFogCutoffDistance(30000.f);
					Haze->SetVolumetricFogDistance(5000.f);
					Haze->SetVolumetricFogExtinctionScale(1.6f);
				}
			}

			UWorld& World;
			const FTheme& Theme;
			FNotes& Notes;
			FBench Bench;
			EFamily Family;
			FRandomStream Random;
			TArray<FBox> Solids;
			int32 Fixed = 0;
			TArray<FBox> Openers;
			TArray<FVector> Used;
			TArray<int32> Walls;
			TArray<int32> Ceilings;
			TArray<FOpening> Openings;
			AActor* Blocks = nullptr;
			int32 Clutters = 0;
		};
	}

	void Dress(UWorld& World, const FTheme& Theme, FNotes& Notes) { FDecorator(World, Theme, Notes).Run(); }
}
