// Star Wars: The Spectre - greybox levels for the opening, the RNS Meridian and the salvage ship (GDD prologue to 3.1).

#include "SpectreGreyboxStage.h"

#define LOCTEXT_NAMESPACE "SpectreGreyboxPrologue"

namespace
{
	using namespace SpectreGreybox;

	const FName GhostShip(TEXT("M0_1_GhostShip"));
	const FName SupplyRun(TEXT("M2_1_SupplyRun"));
	const FName NoSignal(TEXT("M2_2_NoSignal"));
	const FName Rescued(TEXT("M3_1_RescuedByScavengers"));

	const FLinearColor WarriorColour(0.10f, 0.03f, 0.03f);
	const FLinearColor OfficerColour(0.12f, 0.12f, 0.15f);
	const FLinearColor TrooperColour(0.30f, 0.06f, 0.05f);
	const FLinearColor DroidColour(0.16f, 0.17f, 0.19f);
	const FLinearColor AxiomColour(0.03f, 0.03f, 0.035f);
	const FLinearColor TaliaColour(0.36f, 0.27f, 0.17f);
	const FLinearColor SoldierColour(0.42f, 0.42f, 0.36f);

	/** Models of ships are built around this point, far above the rooms the player walks through. */
	const FVector Outside(0.f, 0.f, 60000.f);

	/** Small, dark and narrow, with swept wings and one forward cannon (GDD 4.1). */
	AActor* AddSpectre(FStageMap& Map, const FVector& Location, const FRotator& Rotation)
	{
		const FPalette& P = Map.Palette;
		return Map.Assembly(TEXT("TheSpectre"), Location, Rotation, {
			{ FVector(-170.f, -26.f, -14.f), FVector(150.f, 26.f, 16.f), P.Black },
			{ FVector(150.f, -14.f, -10.f), FVector(205.f, 14.f, 8.f), P.Black },
			{ FVector(205.f, -5.f, -6.f), FVector(250.f, 5.f, 4.f), P.Metal },
			{ FVector(-160.f, -110.f, -4.f), FVector(10.f, -26.f, 4.f), P.Black },
			{ FVector(-160.f, 26.f, -4.f), FVector(10.f, 110.f, 4.f), P.Black },
			{ FVector(-200.f, -165.f, -3.f), FVector(-70.f, -110.f, 3.f), P.Black },
			{ FVector(-200.f, 110.f, -3.f), FVector(-70.f, 165.f, 3.f), P.Black },
			{ FVector(-176.f, -12.f, -5.f), FVector(-170.f, 12.f, 5.f), P.GlowRed } });
	}

	/** What sets the Head Pirate apart from its crew: one red eye, heavy shoulders and a vibroblade. Returns the blade. */
	AActor* DressAxiom(FStageMap& Map, AActor& Axiom, TArray<TObjectPtr<AActor>>& Stage)
	{
		const FPalette& P = Map.Palette;
		AActor* Armour = Map.Assembly(TEXT("AxiomArmour"), Axiom.GetActorLocation(), Axiom.GetActorRotation(), {
			{ FVector(14.f, -5.f, 72.f), FVector(19.f, 5.f, 77.f), P.GlowRed },
			{ FVector(-14.f, -31.f, 42.f), FVector(10.f, -16.f, 57.f), P.Metal },
			{ FVector(-14.f, 16.f, 42.f), FVector(10.f, 31.f, 57.f), P.Metal } });
		Armour->AttachToActor(&Axiom, FAttachmentTransformRules::KeepWorldTransform);
		const FTransform Hand = FTransform(FRotator(-118.f, 0.f, 0.f), RightHand + FVector(0.f, 5.f, 0.f)) * Axiom.GetActorTransform();
		AActor* Vibroblade = Map.Assembly(TEXT("Vibroblade"), Hand.GetLocation(), Hand.Rotator(), {
			{ FVector(-2.f, -2.f, -14.f), FVector(2.f, 2.f, 10.f), P.Black, true },
			{ FVector(-4.f, -0.8f, 10.f), FVector(4.f, 0.8f, 82.f), P.Hull } });
		Vibroblade->AttachToActor(&Axiom, FAttachmentTransformRules::KeepWorldTransform);
		Stage.Append({ &Axiom, Armour, Vibroblade });
		return Vibroblade;
	}

	FVector Standing(float X, float Y, float Z = 0.f) { return FVector(X, Y, Z + NpcHeight); }

	APointLight* AddStageLamp(FStageMap& Map, const FVector& Location, FLinearColor Colour, float Intensity, float Radius, TArray<TObjectPtr<AActor>>& Stage)
	{
		APointLight* Lamp = Map.Spawn<APointLight>(TEXT("StageLamp"), Location);
		Lamp->PointLightComponent->SetMobility(EComponentMobility::Movable);
		Lamp->PointLightComponent->SetIntensityUnits(ELightUnits::Candelas);
		Lamp->PointLightComponent->SetIntensity(Intensity);
		Lamp->PointLightComponent->SetAttenuationRadius(Radius);
		Lamp->PointLightComponent->SetLightColor(Colour);
		Stage.Add(Lamp);
		return Lamp;
	}
}

/** The bridge and one corridor of a Harrower-class dreadnought, its hull from outside, and the opening cinematic (GDD, prologue). */
bool SpectreGreybox::BuildHarrower(const FPalette& Base)
{
	FPalette P = Base;
	P.Stone = Base.Black;
	P.DarkStone = Base.Metal;
	FStageMap Map(TEXT("/Game/Levels/Prologue/L_Harrower"), P);
	Map.Space(FRotator(-28.f, 118.f, 0.f), 3.f, 1.f);

	// The player's body waits out of sight.
	Map.Box(TEXT("Waiting_Floor"), FVector(-200.f, -200.f, -3050.f), FVector(200.f, 200.f, -3000.f), P.Black);
	Map.Spawn<APlayerStart>(TEXT("PlayerStart"), FVector(0.f, 0.f, -2900.f));

	// --- Bridge: wide, dark and red, with one great window towards the bow ---
	Map.Deck(TEXT("Bridge"), FVector2D(-900.f, -700.f), FVector2D(950.f, 700.f), 600.f);
	Map.WallY(TEXT("Bridge_South"), -750.f, -900.f, 950.f, 600.f);
	Map.WallY(TEXT("Bridge_North"), 700.f, -900.f, 950.f, 600.f);
	Map.WallX(TEXT("Bridge_Aft"), -950.f, -700.f, 700.f, 600.f, 0.f, 360.f, 380.f);
	Map.Box(TEXT("Window_Sill"), FVector(900.f, -700.f, 0.f), FVector(950.f, 700.f, 130.f), P.Black);
	Map.Box(TEXT("Window_Head"), FVector(900.f, -700.f, 520.f), FVector(950.f, 700.f, 600.f), P.Black);
	Map.Box(TEXT("Window_Left"), FVector(900.f, -700.f, 130.f), FVector(950.f, -520.f, 520.f), P.Black);
	Map.Box(TEXT("Window_Right"), FVector(900.f, 520.f, 130.f), FVector(950.f, 700.f, 520.f), P.Black);
	for (const float Y : { -430.f, -250.f, 250.f, 430.f })
	{
		Map.Box(TEXT("Console"), FVector(540.f, Y - 70.f, 0.f), FVector(620.f, Y + 70.f, 105.f), P.Black);
		Map.Box(TEXT("Console_Screen"), FVector(545.f, Y - 60.f, 105.f), FVector(600.f, Y + 60.f, 109.f), P.GlowRed);
	}
	for (const float Y : { -690.f, 684.f })
	{
		Map.Box(TEXT("Bridge_Trim"), FVector(-880.f, Y, 300.f), FVector(880.f, Y + 6.f, 306.f), P.GlowRed);
	}
	Map.Box(TEXT("Command_Dais"), FVector(-200.f, -120.f, 0.f), FVector(60.f, 120.f, 18.f), P.Black);
	Map.Deck(TEXT("Lobby"), FVector2D(-1700.f, -250.f), FVector2D(-950.f, 250.f), 450.f);
	Map.WallY(TEXT("Lobby_South"), -300.f, -1700.f, -950.f, 450.f);
	Map.WallY(TEXT("Lobby_North"), 250.f, -1700.f, -950.f, 450.f);
	Map.WallX(TEXT("Lobby_Aft"), -1750.f, -250.f, 250.f, 450.f);

	// --- Corridor ---
	Map.Deck(TEXT("Corridor"), FVector2D(-4400.f, -200.f), FVector2D(-2000.f, 200.f), 350.f);
	Map.WallY(TEXT("Corridor_North"), 200.f, -4400.f, -2000.f, 350.f);
	Map.WallY(TEXT("Corridor_South"), -250.f, -4400.f, -2000.f, 350.f, { -3700.f }, 320.f, 300.f);
	Map.WallX(TEXT("Corridor_Aft"), -4450.f, -200.f, 200.f, 350.f);
	for (float X = -4200.f; X < -2000.f; X += 400.f)
	{
		Map.Box(TEXT("Corridor_Rib"), FVector(X, 160.f, 0.f), FVector(X + 40.f, 200.f, 350.f), P.DarkStone);
		Map.Box(TEXT("Corridor_Rib"), FVector(X, -200.f, 0.f), FVector(X + 40.f, -160.f, 350.f), P.DarkStone);
	}
	Map.Box(TEXT("Breach_Glow"), FVector(-3860.f, -252.f, 0.f), FVector(-3540.f, -246.f, 300.f), P.GlowOrange);

	// --- Hull: a long wedge, more than twenty times the length of The Spectre ---
	for (int32 Step = 0; Step < 12; ++Step)
	{
		const float X = -4500.f + 750.f * Step;
		const float Half = FMath::Lerp(2300.f, 160.f, Step / 11.f);
		const float Height = FMath::Lerp(330.f, 90.f, Step / 11.f);
		Map.Box(TEXT("Hull"), Outside + FVector(X, -Half, -Height), Outside + FVector(X + 750.f, Half, Height * 0.7f), P.Black);
		Map.Box(TEXT("Hull_Spine"), Outside + FVector(X, -Half * 0.22f, Height * 0.7f), Outside + FVector(X + 750.f, Half * 0.22f, Height * 1.5f), P.Metal);
	}
	Map.Box(TEXT("Hull_Tower"), Outside + FVector(-3900.f, -420.f, 300.f), Outside + FVector(-3000.f, 420.f, 1050.f), P.Black);
	Map.Box(TEXT("Hull_TowerHead"), Outside + FVector(-3800.f, -900.f, 1050.f), Outside + FVector(-3200.f, 900.f, 1300.f), P.Black);

	// --- The cast ---
	FCinematicBuilder Film(Map, TEXT("/Game/Cinematics/LS_GhostShip"), 87.f);
	TArray<TObjectPtr<AActor>> Stage;
	auto Cast = [&](FName Id, const FVector& Feet, float Yaw, FLinearColor Colour)
	{
		AActor* Actor = Map.Extra(Id, Feet, Yaw, Colour);
		Stage.Add(Actor);
		return Actor;
	};
	auto Thing = [&](const TCHAR* Label, const FVector& Location, const FRotator& Rotation, const TArray<FPart>& Parts)
	{
		AActor* Actor = Map.Assembly(Label, Location, Rotation, Parts);
		Stage.Add(Actor);
		return Actor;
	};

	// Shot 1 (0-8): the ship under fire from nothing.
	Film.Shot(TEXT("01_Establishing"), 0.f, 8.f, 55.f, Outside + FVector(7600.f, -5200.f, 1700.f), Outside + FVector(600.f, 0.f, 0.f), Outside + FVector(6200.f, -5600.f, 1400.f), Outside + FVector(0.f, 0.f, 0.f));
	const TPair<float, FVector> Hits[] = { { 2.4f, FVector(1200.f, -900.f, 180.f) }, { 3.9f, FVector(-1500.f, -1450.f, 250.f) }, { 5.3f, FVector(2600.f, -520.f, 120.f) }, { 6.4f, FVector(-3300.f, -430.f, 800.f) }, { 7.1f, FVector(-300.f, -1100.f, 240.f) } };
	for (const TPair<float, FVector>& Hit : Hits)
	{
		AActor* Flash = Thing(TEXT("Explosion"), Outside + Hit.Value, FRotator(20.f, 35.f, 10.f), { { FVector(-130.f), FVector(130.f), P.GlowOrange }, { FVector(-60.f, -60.f, -260.f), FVector(60.f, 60.f, 260.f), P.GlowOrange } });
		Film.ShowBetween(*Flash, Hit.Key, Hit.Key + 0.35f);
	}
	// The lights along the hull, in three sections that fail one after the other.
	for (int32 Section = 0; Section < 3; ++Section)
	{
		TArray<FPart> Windows;
		for (int32 Index = 0; Index < 14; ++Index)
		{
			const float X = -4300.f + 2900.f * Section + 200.f * Index;
			const float Edge = -FMath::Lerp(2300.f, 160.f, FMath::FloorToFloat((X + 4500.f) / 750.f) / 11.f);
			Windows.Add({ FVector(X, Edge - 6.f, -20.f), FVector(X + 110.f, Edge, 0.f), P.GlowWhite });
			Windows.Add({ FVector(X, Edge - 6.f, 40.f), FVector(X + 70.f, Edge, 52.f), P.GlowWhite });
		}
		AActor* Lights = Thing(TEXT("HullLights"), Outside, FRotator::ZeroRotator, Windows);
		Film.Show(*Lights, 0.f, true);
		Film.Show(*Lights, 25.6f + 0.8f * Section, false);
	}
	AActor* Engines = Thing(TEXT("HullEngines"), Outside, FRotator::ZeroRotator, { { FVector(-4540.f, -1700.f, -160.f), FVector(-4500.f, -500.f, 60.f), P.GlowRed }, { FVector(-4540.f, 500.f, -160.f), FVector(-4500.f, 1700.f, 60.f), P.GlowRed } });
	Film.Show(*Engines, 0.f, true);
	Film.Show(*Engines, 27.f, false);

	// The bridge loses its lights with the ship.
	for (const float X : { -500.f, 100.f, 650.f })
	{
		APointLight* White = AddStageLamp(Map, FVector(X, 0.f, 540.f), FLinearColor(0.8f, 0.88f, 1.f), 30.f, 1500.f, Stage);
		Film.Show(*White, 0.f, true);
		for (const float Blink : { 9.6f, 11.8f, 13.1f, 18.2f, 22.4f, 24.1f })
		{
			Film.Show(*White, Blink, false);
			Film.Show(*White, Blink + 0.18f, true);
		}
		Film.Show(*White, 25.f, false);
		APointLight* Red = AddStageLamp(Map, FVector(X, 0.f, 520.f), FLinearColor(1.f, 0.16f, 0.1f), 24.f, 1500.f, Stage);
		Film.Show(*Red, 0.f, false);
		Film.Show(*Red, 28.f, true);
	}
	for (const float X : { -3900.f, -3000.f, -2300.f })
	{
		AddStageLamp(Map, FVector(X, 0.f, 320.f), FLinearColor(1.f, 0.16f, 0.1f), 20.f, 1000.f, Stage);
	}
	AddStageLamp(Map, FVector(-1450.f, 0.f, 380.f), FLinearColor(0.75f, 0.85f, 1.f), 120.f, 2200.f, Stage);

	// Shots 2 to 5 (8-31): contradictory reports, empty scanners, a call that never completes, and the dark.
	AActor* Officer = Cast(TEXT("SithOfficer"), FVector(470.f, -250.f, 0.f), 0.f, OfficerColour);
	AActor* Comms = Cast(TEXT("SithComms"), FVector(470.f, 250.f, 0.f), 0.f, OfficerColour);
	AActor* Trooper = Cast(TEXT("SithTrooper"), FVector(200.f, -430.f, 0.f), 20.f, TrooperColour);
	Film.Move(*Trooper, 8.f, Standing(-100.f, -430.f), FRotator(0.f, 0.f, 0.f));
	Film.Move(*Trooper, 11.f, Standing(330.f, -400.f), FRotator(0.f, 40.f, 0.f));
	Film.Shot(TEXT("02_Bridge"), 8.f, 14.f, 75.f, FVector(-650.f, -560.f, 330.f), FVector(500.f, 0.f, 120.f), FVector(-520.f, -500.f, 290.f), FVector(520.f, -40.f, 130.f));
	Film.Shot(TEXT("03_Scanners"), 14.f, 19.f, 50.f, FVector(780.f, -470.f, 190.f), FVector(470.f, -250.f, 150.f), FVector(730.f, -420.f, 185.f), FVector(470.f, -250.f, 155.f));
	Film.Shot(TEXT("04_Distress"), 19.f, 25.f, 50.f, FVector(790.f, 480.f, 190.f), FVector(470.f, 250.f, 150.f), FVector(720.f, 410.f, 180.f), FVector(470.f, 250.f, 155.f));
	Film.Shot(TEXT("05_PowerFails"), 25.f, 28.f, 55.f, Outside + FVector(5200.f, -7200.f, 2200.f), Outside + FVector(-600.f, 0.f, 0.f), Outside + FVector(5000.f, -7300.f, 2200.f), Outside + FVector(-600.f, 0.f, 0.f));
	Film.Shot(TEXT("05_Emergency"), 28.f, 31.f, 75.f, FVector(-650.f, 540.f, 340.f), FVector(400.f, -80.f, 110.f), FVector(-600.f, 520.f, 320.f), FVector(400.f, -80.f, 110.f));

	// Shot 6 (31-39): the boarding. The droids do not hurry.
	Film.Shot(TEXT("06_Corridor"), 31.f, 39.f, 70.f, FVector(-2150.f, 60.f, 190.f), FVector(-3600.f, -20.f, 110.f), FVector(-2060.f, 40.f, 180.f), FVector(-3600.f, 0.f, 120.f));
	const float Falls[] = { 34.2f, 35.6f, 37.f };
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const FVector Post(-2760.f + 170.f * Index, Index % 2 ? 90.f : -90.f, 0.f);
		AActor* Guard = Cast(TEXT("SithTrooper"), Post, 180.f, TrooperColour);
		Film.Move(*Guard, 31.f, Post + FVector(0.f, 0.f, NpcHeight), FRotator(0.f, 180.f, 0.f));
		Film.Move(*Guard, Falls[Index], Post + FVector(0.f, 0.f, NpcHeight), FRotator(0.f, 180.f, 0.f));
		Film.Move(*Guard, Falls[Index] + 0.5f, Post + FVector(90.f, 0.f, 28.f), FRotator(86.f, 180.f, 0.f));

		const float Lane = Index == 1 ? 80.f : -70.f + 30.f * Index;
		AActor* Droid = Cast(TEXT("PirateDroid"), FVector(-3700.f, -600.f, 0.f), 90.f, DroidColour);
		Film.Move(*Droid, 31.f + 0.8f * Index, Standing(-3700.f, -420.f), FRotator(0.f, 90.f, 0.f));
		Film.Move(*Droid, 32.6f + 0.8f * Index, Standing(-3700.f, Lane), FRotator(0.f, 90.f, 0.f));
		Film.Move(*Droid, 32.9f + 0.8f * Index, Standing(-3660.f, Lane), FRotator(0.f, 0.f, 0.f));
		Film.Move(*Droid, 39.f, Standing(-2900.f + 130.f * Index, Lane), FRotator(0.f, 0.f, 0.f));

		AActor* Bolt = Thing(TEXT("Bolt"), FVector(-3100.f, Post.Y * 0.8f, 130.f), FRotator::ZeroRotator, { { FVector(-330.f, -1.5f, -1.5f), FVector(330.f, 1.5f, 1.5f), P.GlowRed } });
		Film.ShowBetween(*Bolt, Falls[Index] - 0.08f, Falls[Index] + 0.1f);
	}

	// Shots 7 to 11 (39-65): the last stand.
	const FVector2D Posts[] = { { -150.f, -290.f }, { -50.f, -80.f }, { -50.f, 120.f }, { -150.f, 310.f } };
	TArray<AActor*> Warriors;
	Film.Shot(TEXT("07_Stand"), 39.f, 45.f, 70.f, FVector(-620.f, -520.f, 150.f), FVector(-60.f, 40.f, 130.f), FVector(-560.f, -420.f, 150.f), FVector(-60.f, 40.f, 135.f));
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const FVector2D Post = Posts[Index];
		AActor* Warrior = Cast(TEXT("SithWarrior"), FVector(Post, 0.f), 180.f, WarriorColour);
		Film.Move(*Warrior, 39.f, Standing(Post.X + 420.f, Post.Y * 0.6f), FRotator(0.f, 180.f, 0.f));
		Film.Move(*Warrior, 41.5f + 0.2f * Index, Standing(Post.X, Post.Y), FRotator(0.f, 180.f, 0.f));
		AActor* Saber = Map.Blade(*Warrior, P.GlowRed);
		Stage.Add(Saber);
		Film.Show(*Saber, 0.f, false);
		Film.Show(*Saber, 42.2f + 0.35f * Index, true);
		Warriors.Add(Warrior);
	}

	AActor* Axiom = Map.Extra(TEXT("AXIOM-0"), FVector(-1500.f, 0.f, 0.f), 0.f, AxiomColour);
	DressAxiom(Map, *Axiom, Stage);
	Film.Move(*Axiom, 39.f, Standing(-1500.f, 0.f), FRotator::ZeroRotator);
	Film.Move(*Axiom, 47.2f, Standing(-1500.f, 0.f), FRotator::ZeroRotator);
	Film.Move(*Axiom, 51.f, Standing(-660.f, 0.f), FRotator::ZeroRotator);
	Film.Move(*Axiom, 55.3f, Standing(-660.f, 0.f), FRotator(0.f, 14.f, 0.f));
	Film.Move(*Axiom, 56.f, Standing(-660.f, 0.f), FRotator(0.f, -8.f, 0.f));
	for (const float Side : { -1.f, 1.f })
	{
		const FVector Closed(-925.f, 90.f * Side, 0.f);
		AActor* Leaf = Thing(TEXT("BlastDoor"), Closed, FRotator::ZeroRotator, { { FVector(-18.f, -90.f, 0.f), FVector(18.f, 90.f, 380.f), P.Metal } });
		Film.Move(*Leaf, 45.8f, Closed, FRotator::ZeroRotator);
		Film.Move(*Leaf, 46.1f, Closed + FVector(0.f, 22.f * Side, 0.f), FRotator::ZeroRotator);
		Film.Move(*Leaf, 46.7f, Closed + FVector(0.f, 26.f * Side, 0.f), FRotator::ZeroRotator);
		Film.Move(*Leaf, 47.4f, Closed + FVector(0.f, 180.f * Side, 0.f), FRotator::ZeroRotator);
	}
	Film.Shot(TEXT("08_Door"), 45.f, 51.f, 60.f, FVector(240.f, 210.f, 210.f), FVector(-900.f, 0.f, 150.f), FVector(150.f, 190.f, 200.f), FVector(-900.f, 0.f, 150.f));

	Film.Move(*Warriors[1], 51.f, Standing(-50.f, -80.f), FRotator(0.f, 180.f, 0.f));
	Film.Move(*Warriors[1], 52.f, Standing(-230.f, -60.f), FRotator(0.f, 172.f, 0.f));
	Film.Shot(TEXT("09_DarkSide"), 51.f, 55.f, 50.f, FVector(-500.f, -240.f, 165.f), FVector(-200.f, -60.f, 160.f), FVector(-470.f, -210.f, 165.f), FVector(-225.f, -60.f, 162.f));
	Film.Shot(TEXT("10_Differ"), 55.f, 59.f, 45.f, FVector(-400.f, -110.f, 165.f), FVector(-660.f, 0.f, 158.f), FVector(-450.f, -90.f, 165.f), FVector(-660.f, 0.f, 162.f));

	// AXIOM-0 shoots out the window, and the bridge empties.
	Film.Shot(TEXT("11_Window"), 59.f, 65.f, 80.f, FVector(-840.f, 420.f, 290.f), FVector(600.f, -60.f, 240.f), FVector(-840.f, 400.f, 280.f), FVector(800.f, -40.f, 280.f));
	const FVector Muzzle(-600.f, 25.f, 145.f);
	const FVector Struck(910.f, -60.f, 330.f);
	const float Reach = FVector::Dist(Muzzle, Struck);
	AActor* Beam = Thing(TEXT("WindowShot"), Muzzle, (Struck - Muzzle).Rotation(), { { FVector(0.f, -2.5f, -2.5f), FVector(Reach, 2.5f, 2.5f), P.GlowRed } });
	Film.ShowBetween(*Beam, 60.f, 60.25f);
	FRandomStream Random(11);
	for (int32 Column = 0; Column < 6; ++Column)
	{
		for (int32 Row = 0; Row < 3; ++Row)
		{
			const FVector Pane(925.f, -433.f + 173.3f * Column, 195.f + 130.f * Row);
			AActor* Shard = Thing(TEXT("Glass"), Pane, FRotator::ZeroRotator, { { FVector(-1.f, -86.f, -64.f), FVector(1.f, 86.f, 64.f), P.Glass } });
			Film.Move(*Shard, 60.3f, Pane, FRotator::ZeroRotator);
			Film.Move(*Shard, 63.5f, Pane + FVector(Random.FRandRange(2600.f, 4200.f), Random.FRandRange(-900.f, 900.f), Random.FRandRange(-500.f, 700.f)), FRotator(Random.FRandRange(-170.f, 170.f), Random.FRandRange(-170.f, 170.f), Random.FRandRange(-170.f, 170.f)));
		}
	}
	auto Lost = [&](AActor& Actor, const FVector2D& From, float Yaw, float Delay)
	{
		Film.Move(Actor, 60.5f + Delay, Standing(From.X, From.Y), FRotator(0.f, Yaw, 0.f));
		Film.Move(Actor, 61.3f + Delay, Standing(FMath::Lerp(From.X, 900.f, 0.55f), From.Y * 0.7f, 130.f), FRotator(50.f, Yaw, 25.f));
		Film.Move(Actor, 62.f + Delay, Standing(1000.f, From.Y * 0.45f, 230.f), FRotator(100.f, Yaw, 70.f));
		Film.Move(Actor, 64.8f + Delay, Standing(5200.f, From.Y * 1.6f, 420.f), FRotator(160.f, Yaw, 160.f));
	};
	Lost(*Warriors[0], Posts[0], 180.f, 0.15f);
	Lost(*Warriors[1], FVector2D(-230.f, -60.f), 172.f, 0.5f);
	Lost(*Warriors[2], Posts[2], 180.f, 0.3f);
	Lost(*Warriors[3], Posts[3], 180.f, 0.f);
	Lost(*Officer, FVector2D(470.f, -250.f), 0.f, -0.1f);
	Lost(*Comms, FVector2D(470.f, 250.f), 0.f, 0.f);
	Lost(*Trooper, FVector2D(330.f, -400.f), 40.f, 0.1f);

	// Shots 12 and 13 (65-81): one of them, alone, while The Spectre leaves.
	const FVector Adrift = Outside + FVector(7000.f, 700.f, 300.f);
	AActor* Dying = Cast(TEXT("SithWarrior"), Adrift, 0.f, WarriorColour);
	Film.ShowBetween(*Dying, 65.f, 87.f);
	Film.Move(*Dying, 65.f, Adrift + FVector(-260.f, -120.f, -40.f), FRotator(-140.f, 20.f, 90.f));
	Film.Move(*Dying, 69.f, Adrift + FVector(-120.f, -50.f, -20.f), FRotator(-60.f, 10.f, 40.f));
	Film.Move(*Dying, 73.f, Adrift, FRotator(-8.f, 0.f, 8.f));
	Film.Move(*Dying, 81.f, Adrift + FVector(20.f, 0.f, 4.f), FRotator(6.f, -4.f, -6.f));
	AddStageLamp(Map, Adrift + FVector(260.f, -160.f, 160.f), FLinearColor(0.7f, 0.8f, 1.f), 22.f, 700.f, Stage);
	AActor* Spectre = AddSpectre(Map, Outside + FVector(3600.f, -700.f, 900.f), FRotator(8.f, -100.f, 0.f));
	Stage.Add(Spectre);
	Film.ShowBetween(*Spectre, 65.f, 78.5f);
	Film.Move(*Spectre, 65.f, Outside + FVector(2200.f, 1700.f, 500.f), FRotator(4.f, -43.f, 0.f));
	Film.Move(*Spectre, 69.f, Outside + FVector(3600.f, 400.f, 640.f), FRotator(4.f, -50.f, 14.f));
	Film.Move(*Spectre, 73.f, Outside + FVector(4300.f, -900.f, 760.f), FRotator(5.f, -80.f, 24.f));
	Film.Move(*Spectre, 77.2f, Outside + FVector(3700.f, -2000.f, 1000.f), FRotator(9.f, -146.f, 0.f));
	Film.Move(*Spectre, 78.1f, Outside + FVector(3500.f, -2130.f, 1040.f), FRotator(9.f, -146.f, 0.f));
	Film.Move(*Spectre, 78.5f, Outside + FVector(-26000.f, -22000.f, 7000.f), FRotator(9.f, -146.f, 0.f));
	// The head is 76 above the middle of the body.
	Film.Shot(TEXT("12_Adrift"), 65.f, 73.f, 62.f, Adrift + FVector(560.f, 200.f, 120.f), Adrift + FVector(-300.f, -160.f, 60.f), Adrift + FVector(430.f, 110.f, 100.f), Adrift + FVector(0.f, -30.f, 62.f));
	Film.Shot(TEXT("13_Face"), 73.f, 87.f, 50.f, Adrift + FVector(430.f, 110.f, 100.f), Adrift + FVector(0.f, -30.f, 62.f), Adrift + FVector(108.f, 30.f, 82.f), Adrift + FVector(20.f, -8.f, 80.f));

	ASpectreCinematic* Cinematic = Map.Spawn<ASpectreCinematic>(TEXT("Cinematic_GhostShip"), FVector::ZeroVector);
	Cinematic->PlayWhen->Conditions = { AtStage(GhostShip, TEXT("Attack")) };
	Cinematic->ScriptId = TEXT("GhostShip");
	Cinematic->Cues = {
		{ 8.3f, 2.7f, TEXT("Shields") }, { 11.1f, 2.8f, TEXT("NoTarget") }, { 14.3f, 4.5f, TEXT("Scanners") }, { 19.3f, 5.4f, TEXT("Distress") },
		{ 28.2f, 2.8f, TEXT("Power") }, { 31.8f, 3.2f, TEXT("Boarded") }, { 39.4f, 2.4f, TEXT("Stand") }, { 52.1f, 2.8f, TEXT("DarkSide") }, { 56.3f, 2.5f, TEXT("Differ") } };
	Cinematic->TitleTime = 80.5f;
	Cinematic->FinishedEvent = TEXT("Cinematic.GhostShip");
	Cinematic->StageActors = Stage;
	Cinematic->Sequence = Film.Save();
	return Cinematic->Sequence && Map.Save();
}

/** The supply ship: crew deck, cargo hold and engineering, then the corridors to the escape pods (GDD 2.1 and 2.2). */
bool SpectreGreybox::BuildMeridian(const FPalette& Base)
{
	FPalette P = Base;
	P.Stone = Base.Hull;
	P.DarkStone = Base.Metal;
	P.Bronze = Base.Cloth;
	FStageMap Map(TEXT("/Game/Levels/Meridian/L_Meridian"), P);
	Map.Space(FRotator(-32.f, 70.f, 0.f), 3.f, 0.5f);
	Map.Start(FVector2D(150.f, 0.f), 0.f);

	const FSpectreCondition Quiet = Flagged(TEXT("Meridian_Attacked"), true);
	const FSpectreCondition Dark = Flagged(TEXT("Meridian_Attacked"));
	auto Lamp = [&](float X, float Y, float Z, float Intensity = 45.f, float Radius = 1100.f)
	{
		Map.LampWhen(FVector(X, Y, Z), FLinearColor(1.f, 0.93f, 0.82f), Intensity, Radius, { Quiet });
		Map.LampWhen(FVector(X, Y, Z - 20.f), FLinearColor(1.f, 0.2f, 0.12f), Intensity * 0.3f, Radius, { Dark });
	};

	// --- Crew deck ---
	Map.Deck(TEXT("Crew"), FVector2D(0.f, -500.f), FVector2D(1450.f, 500.f), 350.f);
	Map.WallX(TEXT("Crew_Aft"), -50.f, -550.f, 550.f, 350.f);
	Map.WallY(TEXT("Crew_South"), -550.f, 0.f, 930.f, 350.f, { 450.f }, 220.f, 260.f);
	Map.WindowWallY(TEXT("Crew_Window"), -550.f, 930.f, 1450.f, 350.f, 170.f);
	Map.WallY(TEXT("Crew_North"), 500.f, 0.f, 1450.f, 350.f, { 500.f }, 220.f, 260.f);
	Map.WallX(TEXT("Crew_Fore"), 1400.f, -500.f, 500.f, 350.f, 0.f, 260.f, 260.f);
	Map.Door(TEXT("Bulkhead_Fore"), FVector(1410.f, -130.f, 0.f), FVector(1440.f, 130.f, 260.f), FVector(0.f, 250.f, 0.f), { StageDone(NoSignal, TEXT("Blackout")) });
	for (const float X : { 260.f, 620.f })
	{
		Map.Box(TEXT("Table"), FVector(X, 180.f, 68.f), FVector(X + 180.f, 290.f, 76.f), P.Metal);
		Map.Box(TEXT("Table_Leg"), FVector(X + 80.f, 225.f, 0.f), FVector(X + 100.f, 245.f, 68.f), P.Metal);
		Map.Box(TEXT("Bench"), FVector(X, 320.f, 0.f), FVector(X + 180.f, 360.f, 42.f), P.Cloth);
	}
	Lamp(350.f, 0.f, 320.f);
	Lamp(1050.f, 0.f, 320.f);

	// --- Cargo hold ---
	Map.Deck(TEXT("Hold"), FVector2D(0.f, 550.f), FVector2D(1100.f, 1600.f), 420.f);
	// The hold is higher than the crew deck: without this step the sun shines in over the wall.
	Map.Box(TEXT("Hold_Header"), FVector(-50.f, 500.f, 350.f), FVector(1150.f, 550.f, 470.f), P.Stone);
	Map.WallX(TEXT("Hold_Aft"), -50.f, 550.f, 1650.f, 420.f);
	Map.WallX(TEXT("Hold_Fore"), 1100.f, 550.f, 1650.f, 420.f);
	Map.WallY(TEXT("Hold_North"), 1600.f, -50.f, 1150.f, 420.f);
	for (const FVector2D& Crate : { FVector2D(60.f, 1300.f), FVector2D(60.f, 1080.f), FVector2D(280.f, 1380.f), FVector2D(900.f, 650.f) })
	{
		Map.Box(TEXT("Crate"), FVector(Crate, 0.f), FVector(Crate + FVector2D(180.f, 180.f), 170.f), P.Hazard);
	}
	Map.Prop(TEXT("Prop_ResoluteCargo"), FVector(820.f, 1330.f, 0.f), FVector(1040.f, 1530.f, 230.f), P.Metal, LOCTEXT("Cargo", "Examine the cargo"), TEXT("ResoluteCargo"), { Quiet });
	Lamp(350.f, 1050.f, 390.f);
	Lamp(850.f, 1050.f, 390.f);
	Map.Npc(TEXT("RepublicSergeant"), FVector2D(520.f, 1130.f), -90.f, SoldierColour, { Quiet }, { { { AtStage(SupplyRun, TEXT("Aboard")) }, TEXT("MeridianSoldiers") } });
	for (const FVector& Seat : { FVector(380.f, 1230.f, -60.f), FVector(660.f, 1240.f, -120.f), FVector(300.f, 1000.f, 0.f) })
	{
		Map.Npc(TEXT("RepublicSoldier"), FVector2D(Seat), Seat.Z, SoldierColour, { Quiet }, {});
	}

	// --- Engineering ---
	Map.Deck(TEXT("Engine"), FVector2D(0.f, -1500.f), FVector2D(900.f, -550.f), 420.f);
	Map.WallX(TEXT("Engine_Aft"), -50.f, -1550.f, -550.f, 420.f);
	Map.WallX(TEXT("Engine_Fore"), 900.f, -1550.f, -550.f, 420.f);
	Map.WallY(TEXT("Engine_South"), -1550.f, -50.f, 950.f, 420.f);
	Map.Column(TEXT("Reactor"), FVector2D(200.f, -1250.f), 260.f, 0.f, 420.f, P.Metal);
	Map.Column(TEXT("Reactor_Core"), FVector2D(200.f, -1250.f), 266.f, 150.f, 190.f, P.Glow);
	Map.Npc(TEXT("Torra"), FVector2D(520.f, -1130.f), 90.f, FLinearColor(0.5f, 0.3f, 0.08f), { Quiet }, { { { AtStage(SupplyRun, TEXT("Aboard")) }, TEXT("TorraCoupler") } });
	Map.Prop(TEXT("Prop_Coupler"), FVector(690.f, -1490.f, 60.f), FVector(810.f, -1430.f, 200.f), P.Hazard, LOCTEXT("Coupler", "Work on the power coupler"), TEXT("PowerCoupler"), { AtStage(SupplyRun, TEXT("Aboard")), Flagged(TEXT("Meridian_CouplerRepaired"), true) });
	Lamp(600.f, -1000.f, 390.f);

	// --- First corridor ---
	Map.Deck(TEXT("CorridorA"), FVector2D(1450.f, -200.f), FVector2D(2750.f, 200.f), 300.f, FVector2D(5.f, 0.f));
	Map.WallY(TEXT("CorridorA_South"), -250.f, 1450.f, 2700.f, 300.f);
	Map.WallY(TEXT("CorridorA_North"), 200.f, 1450.f, 2700.f, 300.f);
	Map.WallX(TEXT("CorridorA_Fore"), 2700.f, -650.f, 650.f, 400.f, 0.f, 260.f, 260.f);
	Map.Door(TEXT("Bulkhead_Junction"), FVector(2710.f, -130.f, 0.f), FVector(2740.f, 130.f, 260.f), FVector(0.f, 250.f, 0.f), { Condition(ESpectreConditionType::ObjectiveCompleted, NoSignal, TEXT("OpenBulkhead")) });
	Map.Switch(TEXT("Prop_ManualRelease"), FVector(2560.f, 176.f, 90.f), FVector(2630.f, 200.f, 170.f), P.Hazard, LOCTEXT("Release", "Pull the manual release"), TEXT("Meridian.BulkheadReleased"), { AtStage(NoSignal, TEXT("Bulkhead")) });
	Lamp(1800.f, 0.f, 280.f, 32.f, 800.f);
	Lamp(2400.f, 0.f, 280.f, 32.f, 800.f);
	Map.Box(TEXT("Breach_A"), FVector(2050.f, 194.f, 10.f), FVector(2260.f, 200.f, 240.f), P.Black);
	for (const FVector2D& Post : { FVector2D(1950.f, 60.f), FVector2D(2200.f, -70.f), FVector2D(2420.f, 40.f) })
	{
		Map.Foe(TEXT("PirateDroid"), Post, 180.f, DroidColour, TEXT("Encounter.Meridian.Boarding"), { AtStage(NoSignal, TEXT("Boarders")) });
	}

	// --- Junction, where the deck comes down ---
	Map.Deck(TEXT("Junction"), FVector2D(2750.f, -600.f), FVector2D(3750.f, 600.f), 400.f);
	Map.WallY(TEXT("Junction_South"), -650.f, 2750.f, 3750.f, 400.f);
	Map.WallY(TEXT("Junction_North"), 600.f, 2750.f, 3750.f, 400.f);
	Map.WallX(TEXT("Junction_Fore"), 3700.f, -600.f, 600.f, 400.f, 0.f, 260.f, 260.f);
	Map.Box(TEXT("Junction_Block"), FVector(3130.f, -420.f, 0.f), FVector(3330.f, -240.f, 130.f), P.Hazard);
	Map.Trigger(TEXT("Meridian.Junction"), FVector(3480.f, -600.f, 0.f), FVector(3690.f, 600.f, 300.f));
	for (int32 Slab = 0; Slab < 4; ++Slab)
	{
		const float Y = -600.f + 300.f * Slab;
		Map.Door(FString::Printf(TEXT("Collapse_%d"), Slab), FVector(2900.f + 40.f * (Slab % 2), Y, 0.f), FVector(3080.f + 40.f * (Slab % 2), Y + 300.f, 395.f), FVector(0.f, 0.f, 470.f), { Flagged(TEXT("Meridian_RouteCollapsed"), true) });
	}
	Lamp(3250.f, 0.f, 370.f);

	// --- Second corridor and pod bay ---
	Map.Deck(TEXT("CorridorB"), FVector2D(3750.f, -200.f), FVector2D(4550.f, 200.f), 300.f, FVector2D(5.f, 0.f));
	Map.WallY(TEXT("CorridorB_South"), -250.f, 3750.f, 4500.f, 300.f);
	Map.WallY(TEXT("CorridorB_North"), 200.f, 3750.f, 4500.f, 300.f);
	Lamp(4150.f, 0.f, 280.f, 32.f, 800.f);
	Map.Foe(TEXT("PirateDroid"), FVector2D(4020.f, -60.f), 180.f, DroidColour, TEXT("Encounter.Meridian.PodDeck"), { AtStage(NoSignal, TEXT("PodDeck")) });
	Map.Foe(TEXT("PirateDroid"), FVector2D(4280.f, 60.f), 180.f, DroidColour, TEXT("Encounter.Meridian.PodDeck"), { AtStage(NoSignal, TEXT("PodDeck")) });
	Map.Deck(TEXT("Pods"), FVector2D(4550.f, -600.f), FVector2D(5950.f, 600.f), 420.f);
	Map.WallX(TEXT("Pods_Aft"), 4500.f, -650.f, 650.f, 420.f, 0.f, 260.f, 260.f);
	Map.WallY(TEXT("Pods_South"), -650.f, 4550.f, 5950.f, 420.f);
	Map.WallY(TEXT("Pods_North"), 600.f, 4550.f, 5950.f, 420.f);
	Map.WallX(TEXT("Pods_Fore"), 5900.f, -600.f, 600.f, 420.f, 0.f, 240.f, 260.f);
	Map.LampWhen(FVector(4800.f, 0.f, 390.f), FLinearColor(1.f, 0.2f, 0.12f), 22.f, 1200.f, { Dark });
	Map.LampWhen(FVector(5650.f, 0.f, 380.f), FLinearColor(0.75f, 0.85f, 1.f), 45.f, 1000.f, {});
	Map.Switch(TEXT("Prop_Pod"), FVector(5870.f, 150.f, 80.f), FVector(5900.f, 230.f, 180.f), P.GlowGreen, LOCTEXT("EnterPod", "Get into the escape pod"), TEXT("Meridian.EnteredPod"), { AtStage(NoSignal, TEXT("Pod")) });

	// The pod: a room of its own that leaves with the camera inside it. Its window looks back into the bay.
	AActor* Pod = Map.Assembly(TEXT("EscapePod"), FVector(6150.f, 0.f, 0.f), FRotator::ZeroRotator, {
		{ FVector(-200.f, -170.f, -20.f), FVector(200.f, 170.f, 0.f), P.Metal },
		{ FVector(-200.f, -170.f, 250.f), FVector(200.f, 170.f, 270.f), P.Metal },
		{ FVector(-200.f, -190.f, 0.f), FVector(200.f, -170.f, 250.f), P.Stone },
		{ FVector(-200.f, 170.f, 0.f), FVector(200.f, 190.f, 250.f), P.Stone },
		{ FVector(180.f, -170.f, 0.f), FVector(200.f, 170.f, 250.f), P.Stone },
		{ FVector(-200.f, -170.f, 0.f), FVector(-180.f, 170.f, 78.f), P.Stone },
		{ FVector(-200.f, -170.f, 215.f), FVector(-180.f, 170.f, 250.f), P.Stone },
		{ FVector(-200.f, -170.f, 78.f), FVector(-180.f, -118.f, 215.f), P.Stone },
		{ FVector(-200.f, 118.f, 78.f), FVector(-180.f, 170.f, 215.f), P.Stone },
		{ FVector(-192.f, -118.f, 78.f), FVector(-190.f, 118.f, 215.f), P.Glass } }, true);
	Map.Marker(TEXT("Meridian.InsidePod"), FVector2D(6230.f, 0.f), 180.f);

	// --- Talia, wherever the mission needs her ---
	Map.Npc(TEXT("Talia"), FVector2D(1180.f, -400.f), -90.f, TaliaColour, { AtStage(SupplyRun, TEXT("Aboard")) }, { { {}, TEXT("TaliaFuture") } });
	Map.Npc(TEXT("Talia"), FVector2D(1230.f, 90.f), 180.f, TaliaColour, { AtStage(NoSignal, TEXT("Blackout")) }, { { {}, TEXT("TaliaBlackout") } });
	Map.Npc(TEXT("Talia"), FVector2D(1620.f, -120.f), 0.f, TaliaColour, { AtStage(NoSignal, TEXT("Boarders")) }, {});
	Map.Npc(TEXT("Talia"), FVector2D(2520.f, -130.f), 20.f, TaliaColour, { AtStage(NoSignal, TEXT("Bulkhead")) }, {});
	Map.Npc(TEXT("Talia"), FVector2D(3600.f, -330.f), 0.f, TaliaColour, { StageDone(NoSignal, TEXT("Bulkhead")), StageDone(NoSignal, TEXT("PodDeck"), true) }, {});
	Map.Npc(TEXT("Talia"), FVector2D(5450.f, 120.f), 180.f, TaliaColour, { StageDone(NoSignal, TEXT("PodDeck")), StageDone(NoSignal, TEXT("Pod"), true) }, { { { AtStage(NoSignal, TEXT("Farewell")) }, TEXT("TaliaFarewell") } });

	// The attack does not wait for ever.
	ASpectreCountdown* Clock = Map.Spawn<ASpectreCountdown>(TEXT("Countdown_Attack"), FVector(700.f, 0.f, 300.f));
	Clock->RunsWhile->Conditions = { AtStage(SupplyRun, TEXT("Aboard")) };
	Clock->Seconds = 300.f;
	Clock->WarningSeconds = 60.f;
	Clock->Warning = LOCTEXT("Shudder", "The deck shudders, once. Master Renn has not taken her eyes off the forward window.");
	Clock->EventId = TEXT("Meridian.Attack");

	// --- The Meridian from outside ---
	Map.Box(TEXT("Ship_Hull"), Outside + FVector(-2600.f, -420.f, -300.f), Outside + FVector(1700.f, 420.f, 260.f), P.Stone);
	Map.Box(TEXT("Ship_Bow"), Outside + FVector(1700.f, -260.f, -180.f), Outside + FVector(2500.f, 260.f, 140.f), P.Stone);
	Map.Box(TEXT("Ship_PodsPort"), Outside + FVector(-1900.f, -760.f, -200.f), Outside + FVector(900.f, -420.f, 120.f), P.DarkStone);
	Map.Box(TEXT("Ship_PodsStarboard"), Outside + FVector(-1900.f, 420.f, -200.f), Outside + FVector(900.f, 760.f, 120.f), P.DarkStone);
	for (int32 Wound = 0; Wound < 5; ++Wound)
	{
		Map.Box(TEXT("Ship_Fire"), Outside + FVector(-1500.f + 720.f * Wound, -430.f, -80.f + 60.f * (Wound % 3)), Outside + FVector(-1360.f + 720.f * Wound, -420.f, 10.f + 60.f * (Wound % 3)), P.GlowOrange);
	}

	// --- Talia's last stand, seen from the pod without a cut until it is over ---
	FCinematicBuilder Film(Map, TEXT("/Game/Cinematics/LS_TaliaDeath"), 37.f);
	TArray<TObjectPtr<AActor>> Stage;
	AActor* Talia = Map.Extra(TEXT("Talia"), FVector(5480.f, 0.f, 0.f), 180.f, TaliaColour);
	Stage.Add(Talia);
	AActor* Saber = Map.Blade(*Talia, P.GlowGreen);
	Stage.Add(Saber);
	Film.Show(*Saber, 0.f, false);
	Film.Show(*Saber, 0.9f, true);
	Film.Show(*Saber, 21.2f, false);
	AActor* Axiom = Map.Extra(TEXT("AXIOM-0"), FVector(4400.f, 0.f, 0.f), 0.f, AxiomColour);
	AActor* Vibroblade = DressAxiom(Map, *Axiom, Stage);

	struct FBeat { float Time; FVector2D Talia; float TaliaYaw; FVector2D Axiom; float AxiomYaw; };
	const FBeat Beats[] = {
		{ 0.f, { 5480.f, 0.f }, 180.f, { 4400.f, 0.f }, 0.f }, { 4.5f, { 5480.f, 0.f }, 180.f, { 5200.f, 0.f }, 0.f }, { 8.f, { 5480.f, 0.f }, 180.f, { 5200.f, 0.f }, 0.f },
		{ 8.6f, { 5340.f, 20.f }, 180.f, { 5210.f, 0.f }, 0.f }, { 9.1f, { 5350.f, 50.f }, 215.f, { 5230.f, -10.f }, 35.f }, { 9.7f, { 5440.f, 70.f }, 200.f, { 5310.f, 10.f }, 20.f },
		{ 10.6f, { 5420.f, 120.f }, 215.f, { 5300.f, 40.f }, 35.f }, { 11.2f, { 5330.f, 130.f }, 230.f, { 5240.f, 30.f }, 45.f }, { 12.f, { 5300.f, 60.f }, 190.f, { 5180.f, 20.f }, 15.f },
		{ 13.4f, { 5320.f, -60.f }, 160.f, { 5200.f, -10.f }, -20.f }, { 14.f, { 5410.f, -110.f }, 145.f, { 5310.f, -40.f }, -35.f }, { 15.2f, { 5450.f, -90.f }, 150.f, { 5340.f, -30.f }, -30.f },
		{ 16.f, { 5360.f, -40.f }, 170.f, { 5250.f, -20.f }, -10.f }, { 17.f, { 5440.f, 30.f }, 215.f, { 5330.f, -30.f }, 30.f }, { 18.2f, { 5480.f, 62.f }, 262.f, { 5450.f, -62.f }, 78.f },
		{ 19.4f, { 5480.f, 62.f }, 266.f, { 5470.f, -62.f }, 86.f }, { 19.7f, { 5480.f, 58.f }, 266.f, { 5472.f, -22.f }, 88.f } };
	for (const FBeat& Beat : Beats)
	{
		Film.Move(*Talia, Beat.Time, Standing(Beat.Talia.X, Beat.Talia.Y), FRotator(0.f, Beat.TaliaYaw, 0.f));
		Film.Move(*Axiom, Beat.Time, Standing(Beat.Axiom.X, Beat.Axiom.Y), FRotator(0.f, Beat.AxiomYaw, 0.f));
	}
	// The blade goes in, side on to the window. It holds her there, and then it lets her go.
	Film.Move(*Talia, 21.f, Standing(5480.f, 60.f, 7.f), FRotator(-5.f, 266.f, 0.f));
	Film.Move(*Axiom, 21.f, Standing(5472.f, -22.f), FRotator(0.f, 88.f, 0.f));
	Film.Move(*Axiom, 21.8f, Standing(5468.f, -78.f), FRotator(0.f, 88.f, 0.f));
	Film.Move(*Talia, 21.8f, Standing(5480.f, 66.f, -30.f), FRotator(-14.f, 262.f, 0.f));
	Film.Move(*Talia, 22.8f, FVector(5520.f, 60.f, 30.f), FRotator(-4.f, 200.f, 84.f));
	Film.Move(*Axiom, 23.4f, Standing(5468.f, -78.f), FRotator(0.f, 80.f, 0.f));
	Film.Move(*Axiom, 26.8f, Standing(5440.f, -70.f), FRotator(0.f, 30.f, 0.f));

	// Attached weapons move in the space of the one who holds them: raised, struck, and back to guard.
	auto Swing = [&Film](AActor& Weapon, const TArray<float>& Strikes, float Guard, float Raised)
	{
		const FVector Grip = Weapon.GetRootComponent()->GetRelativeLocation();
		Film.Move(Weapon, 0.f, Grip, FRotator(Guard, 0.f, 0.f));
		for (int32 Index = 0; Index < Strikes.Num(); ++Index)
		{
			const float Side = Index % 2 ? 34.f : -34.f;
			Film.Move(Weapon, Strikes[Index] - 0.6f, Grip, FRotator(Guard, 0.f, 0.f));
			Film.Move(Weapon, Strikes[Index] - 0.2f, Grip + FVector(10.f, 0.f, 22.f), FRotator(Raised, 0.f, -Side));
			Film.Move(Weapon, Strikes[Index], Grip + FVector(22.f, -8.f, 26.f), FRotator(-72.f, 0.f, Side));
			Film.Move(Weapon, Strikes[Index] + 0.7f, Grip, FRotator(Guard, 0.f, 0.f));
		}
	};
	Swing(*Saber, { 9.1f, 11.2f, 14.f, 16.f }, -58.f, -8.f);
	Swing(*Vibroblade, { 9.1f, 11.2f, 14.f, 16.f }, -118.f, -20.f);
	const FVector Grip = Vibroblade->GetRootComponent()->GetRelativeLocation();
	Film.Move(*Vibroblade, 19.4f, Grip, FRotator(-118.f, 0.f, 0.f));
	Film.Move(*Vibroblade, 19.65f, Grip + FVector(20.f, -14.f, 26.f), FRotator(-92.f, 0.f, 0.f));
	Film.Move(*Vibroblade, 21.f, Grip + FVector(20.f, -14.f, 26.f), FRotator(-92.f, 0.f, 0.f));
	Film.Move(*Vibroblade, 21.8f, Grip, FRotator(-118.f, 0.f, 0.f));

	const FVector Eye(6260.f, 0.f, 158.f);
	const FVector Launch(5200.f, 0.f, 0.f);
	Film.Move(*Pod, 0.f, Pod->GetActorLocation(), FRotator::ZeroRotator);
	Film.Move(*Pod, 27.4f, Pod->GetActorLocation(), FRotator::ZeroRotator);
	Film.Move(*Pod, 30.5f, Pod->GetActorLocation() + Launch, FRotator::ZeroRotator);
	ACameraActor* Window = Map.Spawn<ACameraActor>(TEXT("Camera_Window"), Eye, FRotator(-3.f, 180.f, 0.f));
	Window->GetCameraComponent()->SetFieldOfView(62.f);
	Window->GetCameraComponent()->bConstrainAspectRatio = false;
	Film.Move(*Window, 0.f, Eye, FRotator(-3.f, 180.f, 0.f));
	Film.Move(*Window, 19.f, Eye - FVector(70.f, 0.f, 0.f), FRotator(-3.f, 180.f, 0.f));
	Film.Move(*Window, 27.4f, Eye - FVector(90.f, 0.f, 0.f), FRotator(-4.f, 180.f, 0.f));
	Film.Move(*Window, 30.5f, Eye - FVector(90.f, 0.f, 0.f) + Launch, FRotator(-2.f, 180.f, 0.f));
	Film.Cut(*Window, 0.f, 30.5f);

	// Outside: the pod tumbles clear, and The Spectre leaves the wreck.
	AActor* Drifting = Map.Assembly(TEXT("PodOutside"), Outside, FRotator::ZeroRotator, { { FVector(-34.f, -24.f, -24.f), FVector(34.f, 24.f, 24.f), P.Stone }, { FVector(-36.f, -8.f, -8.f), FVector(-34.f, 8.f, 8.f), P.GlowWhite } });
	Stage.Add(Drifting);
	Film.Move(*Drifting, 30.5f, Outside + FVector(2100.f, -900.f, 60.f), FRotator(0.f, -70.f, 0.f));
	Film.Move(*Drifting, 37.f, Outside + FVector(3100.f, -2700.f, 260.f), FRotator(70.f, -10.f, 90.f));
	AActor* Spectre = AddSpectre(Map, Outside + FVector(0.f, 0.f, 600.f), FRotator::ZeroRotator);
	Stage.Add(Spectre);
	Film.ShowBetween(*Spectre, 30.5f, 36.2f);
	Film.Move(*Spectre, 30.5f, Outside + FVector(-500.f, -250.f, 520.f), FRotator(12.f, 150.f, 0.f));
	Film.Move(*Spectre, 32.6f, Outside + FVector(-1700.f, 500.f, 900.f), FRotator(12.f, 150.f, -12.f));
	Film.Move(*Spectre, 36.2f, Outside + FVector(-34000.f, 21000.f, 9500.f), FRotator(12.f, 146.f, 0.f));
	Film.Shot(TEXT("Leaving"), 30.5f, 37.f, 60.f, Outside + FVector(3900.f, -3900.f, 900.f), Outside + FVector(200.f, 0.f, 200.f), Outside + FVector(4100.f, -4100.f, 950.f), Outside + FVector(-200.f, 0.f, 350.f));

	ASpectreCinematic* Cinematic = Map.Spawn<ASpectreCinematic>(TEXT("Cinematic_TaliaDeath"), FVector::ZeroVector);
	Cinematic->PlayWhen->Conditions = { AtStage(NoSignal, TEXT("Window")) };
	Cinematic->ScriptId = TEXT("TaliaDeath");
	Cinematic->Cues = { { 1.2f, 2.6f, TEXT("Hold") }, { 4.7f, 3.3f, TEXT("Assess") }, { 23.6f, 3.4f, TEXT("Verdict") } };
	// GDD 2.2: do not cut away before the player has seen what happens.
	Cinematic->SkippableFrom = 27.4f;
	Cinematic->FinishedEvent = TEXT("Cinematic.TaliaDeath");
	Cinematic->StageActors = Stage;
	Cinematic->Sequence = Film.Save();
	return Cinematic->Sequence && Map.Save();
}

/** One cluttered cabin, with the Keizar-Volvec growing in its window (GDD 3.1). */
bool SpectreGreybox::BuildSalvageShip(const FPalette& Base)
{
	FPalette P = Base;
	P.Stone = Base.Rust;
	P.DarkStone = Base.Metal;
	FStageMap Map(TEXT("/Game/Levels/Keizar/L_SalvageShip"), P);
	Map.Space(FRotator(-30.f, 60.f, 0.f), 4.f);
	Map.Start(FVector2D(190.f, -190.f), 25.f);

	Map.Deck(TEXT("Cabin"), FVector2D(0.f, -450.f), FVector2D(1500.f, 450.f), 290.f);
	Map.WallX(TEXT("Cabin_Aft"), -50.f, -500.f, 500.f, 290.f);
	Map.WallX(TEXT("Cabin_Fore"), 1500.f, -500.f, 500.f, 290.f);
	Map.WallY(TEXT("Cabin_South"), -500.f, 0.f, 1500.f, 290.f);
	Map.WallY(TEXT("Cabin_NorthA"), 450.f, 0.f, 900.f, 290.f);
	Map.Box(TEXT("Window_Sill"), FVector(900.f, 450.f, 0.f), FVector(1500.f, 500.f, 95.f), P.Stone);
	Map.Box(TEXT("Window_Head"), FVector(900.f, 450.f, 240.f), FVector(1500.f, 500.f, 290.f), P.Stone);
	Map.Box(TEXT("Window_Pane"), FVector(900.f, 474.f, 95.f), FVector(1500.f, 476.f, 240.f), P.Glass);

	Map.Box(TEXT("Bunk"), FVector(20.f, -440.f, 0.f), FVector(240.f, -330.f, 55.f), P.Cloth);
	Map.Box(TEXT("Bench"), FVector(1000.f, -440.f, 0.f), FVector(1330.f, -350.f, 90.f), P.Metal);
	for (const FVector& Crate : { FVector(330.f, 300.f, 120.f), FVector(480.f, 320.f, 90.f), FVector(560.f, -430.f, 140.f), FVector(700.f, -400.f, 80.f), FVector(1370.f, -430.f, 170.f) })
	{
		Map.Box(TEXT("Junk"), FVector(Crate.X, Crate.Y, 0.f), FVector(Crate.X + 120.f, Crate.Y + 110.f, Crate.Z), P.Metal);
	}
	Map.Prop(TEXT("Prop_Sigil"), FVector(720.f, 310.f, 0.f), FVector(870.f, 440.f, 120.f), P.Hazard, LOCTEXT("Sigil", "Look at the scraped-off markings"), TEXT("ScavengerSigil"), { AtStage(Rescued, TEXT("Examined")), Flagged(TEXT("Clue_ScavengerSigil"), true) });
	Map.Box(TEXT("Hilt"), FVector(1120.f, -400.f, 92.f), FVector(1148.f, -396.f, 96.f), P.Glow);

	Map.Lamp(FVector(330.f, 0.f, 260.f), FLinearColor(1.f, 0.75f, 0.45f), 22.f, 800.f);
	Map.Lamp(FVector(1150.f, -200.f, 260.f), FLinearColor(1.f, 0.85f, 0.62f), 30.f, 900.f);
	Map.Npc(TEXT("SalvageCaptain"), FVector2D(620.f, 60.f), 200.f, FLinearColor(0.34f, 0.2f, 0.12f), {}, { { { AtStage(Rescued, TEXT("Found")) }, TEXT("ScavengerWelcome") } });
	Map.Npc(TEXT("SalvageMedic"), FVector2D(1130.f, -270.f), 90.f, FLinearColor(0.2f, 0.28f, 0.24f), {}, { { { AtStage(Rescued, TEXT("Examined")) }, TEXT("ScavengerMedic") } });

	// A freighter that grew: stacked holds, cranes and yellow light. Nothing like the black wedge of the opening.
	const FVector Ship(1500.f, 9000.f, 250.f);
	for (int32 Column = 0; Column < 7; ++Column)
	{
		for (int32 Row = 0; Row < 3; ++Row)
		{
			const FVector Corner = Ship + FVector(-4200.f + 1150.f * Column, 300.f * (Row % 2), -900.f + 560.f * Row);
			Map.Box(TEXT("Keizar_Hold"), Corner, Corner + FVector(1080.f, 1500.f, 500.f), (Column + Row) % 3 == 0 ? P.Hazard : P.Stone);
			Map.Box(TEXT("Keizar_Light"), Corner + FVector(120.f, -8.f, 220.f), Corner + FVector(420.f, 0.f, 250.f), P.GlowOrange);
		}
	}
	Map.Box(TEXT("Keizar_Keel"), Ship + FVector(-4600.f, 400.f, -1150.f), Ship + FVector(4200.f, 1300.f, -900.f), P.DarkStone);
	Map.Box(TEXT("Keizar_Bridge"), Ship + FVector(2600.f, 500.f, 780.f), Ship + FVector(3500.f, 1200.f, 1250.f), P.DarkStone);
	return Map.Save();
}

#undef LOCTEXT_NAMESPACE
