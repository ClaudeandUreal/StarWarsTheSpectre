// Star Wars: The Spectre - levels for the end of the story: the ghost ship, Dathomir, and the white city (GDD 11).

#include "SpectreGreyboxRooms.h"

#define LOCTEXT_NAMESPACE "SpectreGreyboxFinale"

namespace
{
	const FName FinaleGhost(TEXT("M11_1_TheSpectre"));
	const FName FinaleSource(TEXT("M11_2_TheSource"));
	const FName FinaleCircle(TEXT("M11_3_EmptyCircle"));
	const FName FinaleMaker(TEXT("B2_ShipsMaker"));
	const FName FinaleCrew(TEXT("B3_LastCrew"));
	const FName FinaleGrates(TEXT("S17_BrokenChain"));
	const FName FinaleHeart(TEXT("S18_FoundrysHeart"));
	const FName FinaleNames(TEXT("S19_NamesOfTheTaken"));

	const FLinearColor FinaleRed(1.f, 0.14f, 0.08f);
	const FLinearColor FinaleCold(0.55f, 0.7f, 1.f);
	const FLinearColor FinaleEmber(1.f, 0.4f, 0.12f);
	const FLinearColor FinaleSoft(1.f, 0.9f, 0.76f);
	const FLinearColor FinaleSacking(0.24f, 0.2f, 0.17f);
	const FLinearColor FinaleSenyaColour(0.16f, 0.07f, 0.06f);
	const FLinearColor FinaleVeyrColour(0.3f, 0.28f, 0.26f);
	const FLinearColor FinaleAxiomColour(0.03f, 0.03f, 0.035f);
}

/**
 * The ghost ship from inside: dock, engines, weapons, a crawl under the pipes and the bridge, and a way out that only opens at
 * the end (GDD 11.1). In the other story she belongs to the player, and the helm is what it is for (GDD 12.1).
 */
bool SpectreGreybox::BuildSpectre(const FPalette& Base)
{
	FPalette P = Base;
	P.Stone = Base.Black;
	P.DarkStone = Base.Metal;
	const FSpectreCondition Escaping = AtStage(FinaleGhost, TEXT("Escape"));
	// Everything stands open to whoever owns the place.
	const FSpectreCondition Mine = StageDone(FinaleCrew, TEXT("Ramp"));
	FRoomMap Map(TEXT("/Game/Levels/Spectre/L_Spectre"), P);
	Map.Space(FRotator(-22.f, 200.f, 0.f), 2.5f, -1.2f);
	Map.Start(FVector2D(-740.f, 0.f), 0.f);
	Map.Navigation(FVector(-1000.f, -1600.f, -50.f), FVector(3500.f, 3600.f, 300.f));
	Map.Party();

	// --- The dock, where the droids stand when they are not needed ---
	Map.Room(TEXT("Dock"), FVector2D(-900.f, -400.f), FVector2D(0.f, 400.f), 360.f, {}, { ESide::East });
	Map.Lamps({ FVector2D(-600.f, 0.f), FVector2D(-150.f, 0.f) }, 320.f, FinaleCold, 7.f, 700.f);
	for (int32 Bay = 0; Bay < 3; ++Bay)
	{
		for (const float Side : { -1.f, 1.f })
		{
			const FVector2D Place(-700.f + 260.f * Bay, Side * 365.f);
			Map.Box(TEXT("Bay_Frame"), FVector(Place.X - 62.f, Place.Y - 32.f, 0.f), FVector(Place.X - 50.f, Place.Y + 32.f, 230.f), P.Metal);
			Map.Box(TEXT("Bay_Frame"), FVector(Place.X + 50.f, Place.Y - 32.f, 0.f), FVector(Place.X + 62.f, Place.Y + 32.f, 230.f), P.Metal);
			Map.Decor(TEXT("Bay_Light"), FVector(Place.X - 50.f, Side * 392.f - 3.f, 214.f), FVector(Place.X + 50.f, Side * 392.f + 3.f, 220.f), P.GlowRed);
		}
	}
	// Two that nobody has woken.
	Map.Crowd(TEXT("PirateDroid"), { FVector(-440.f, 360.f, -90.f), FVector(-180.f, -360.f, 90.f) }, FLinearColor(0.16f, 0.17f, 0.19f));
	Map.Prop(TEXT("Prop_Hatch"), FVector(-898.f, -90.f, 0.f), FVector(-880.f, 90.f, 230.f), P.Metal, LOCTEXT("Hatch", "Go back through the hatch"), TEXT("TravelTerminal"), { AtStage(FinaleGhost, TEXT("Escape"), true), Flagged(TEXT("Spectre_PlayerOwned"), true) });
	Map.Scene(TEXT("SpectreArrival"), { AtStage(FinaleGhost, TEXT("Board")) });
	Map.Scene(TEXT("SpectreHold"), { AtStage(FinaleCrew, TEXT("Hold")), Condition(ESpectreConditionType::ObjectiveCompleted, FinaleCrew, TEXT("Aboard"), true) });

	// --- The engines ---
	Map.Room(TEXT("Engines"), FVector2D(50.f, -700.f), FVector2D(1450.f, 700.f), 520.f, { { ESide::West, 0.f, 260.f, 300.f }, { ESide::East, 0.f, 260.f, 300.f } });
	for (const float Side : { -1.f, 1.f })
	{
		Map.Column(TEXT("Engine_Core"), FVector2D(480.f, Side * 470.f), 210.f, 0.f, 520.f, P.Black);
		Map.Column(TEXT("Engine_Heat"), FVector2D(480.f, Side * 470.f), 226.f, 120.f, 380.f, P.Glow);
		Map.Lamp(FVector(480.f, Side * 290.f, 250.f), FLinearColor(0.35f, 0.65f, 1.f), 24.f, 900.f);
		Map.Box(TEXT("Engine_Block"), FVector(860.f, Side * 430.f - 90.f, 0.f), FVector(1060.f, Side * 430.f + 90.f, 130.f), P.Hull);
	}
	Map.Box(TEXT("Engine_Rail"), FVector(700.f, -60.f, 0.f), FVector(760.f, 60.f, 105.f), P.Metal);
	Map.Lamp(FVector(1250.f, 0.f, 470.f), FinaleRed, 12.f, 900.f);
	const FBox InEngines(FVector(80.f, -700.f, 0.f), FVector(1450.f, 700.f, 300.f));
	ASpectreEncounter* First = Map.Fight(TEXT("Encounter.Spectre.Engines"), AtStage(FinaleGhost, TEXT("Engines")),
		{ Map.At(TEXT("PirateBlade"), 900.f, -260.f, 180.f), Map.At(TEXT("PirateBlade"), 980.f, 250.f, 180.f), Map.At(TEXT("PirateBlaster"), 1300.f, 60.f, 180.f) },
		{ Map.At(TEXT("PirateBlade"), 1350.f, 120.f, 180.f), Map.At(TEXT("PirateBlaster"), 1360.f, -260.f, 180.f), Map.At(TEXT("PirateBlade"), 1300.f, -80.f, 180.f) });
	First->StartsIn = InEngines;
	// What still walks about in her when the crew is gone.
	ASpectreEncounter* Sweepers = Map.Fight(TEXT("Encounter.Spectre.Stowaways"), AtStage(FinaleCrew, TEXT("Hold")),
		{ Map.At(TEXT("PirateBlade"), 950.f, 200.f, 180.f), Map.At(TEXT("PirateBlaster"), 1250.f, -200.f, 180.f) }, { Map.Overhead(TEXT("SpiderDroid"), 700.f, 150.f, 520.f), Map.Overhead(TEXT("SpiderDroid"), 760.f, -200.f, 520.f) });
	Sweepers->StartsIn = InEngines;

	// --- The weapons, and the gun that has a room to itself ---
	Map.Room(TEXT("Weapons"), FVector2D(1500.f, -600.f), FVector2D(2800.f, 600.f), 440.f, { { ESide::North, 2150.f, 240.f, 220.f } }, { ESide::West });
	Map.DoorForAny(TEXT("Door_Weapons"), FVector(1460.f, -130.f, 0.f), FVector(1490.f, 130.f, 300.f), FVector(0.f, 0.f, -296.f), { StageDone(FinaleGhost, TEXT("Engines")) }, { Mine });
	Map.Box(TEXT("Gun_Cradle"), FVector(2380.f, -430.f, 0.f), FVector(2560.f, 60.f, 90.f), P.Hull);
	Map.Assembly(TEXT("Gun_Barrel"), FVector(2470.f, -180.f, 160.f), FRotator(0.f, -90.f, 0.f), {
		{ FVector(-260.f, -70.f, -70.f), FVector(60.f, 70.f, 70.f), P.Black }, { FVector(60.f, -30.f, -30.f), FVector(420.f, 30.f, 30.f), P.Metal }, { FVector(-150.f, -76.f, -14.f), FVector(20.f, 76.f, 14.f), P.GlowRed } }, true);
	Map.Lamp(FVector(2380.f, -120.f, 380.f), FinaleRed, 22.f, 1100.f);
	Map.Lamp(FVector(1750.f, 0.f, 400.f), FinaleCold, 8.f, 900.f);
	for (const FVector2D& Rack : { FVector2D(1800.f, -480.f), FVector2D(1800.f, 420.f), FVector2D(2680.f, 420.f) }) { Map.Box(TEXT("Shell_Crate"), FVector(Rack - FVector2D(95.f, 60.f), 0.f), FVector(Rack + FVector2D(95.f, 60.f), 118.f), P.Hazard); }
	Map.Prop(TEXT("Prop_GunCable"), FVector(2300.f, 100.f, 0.f), FVector(2370.f, 170.f, 110.f), P.Hazard, LOCTEXT("Cable", "Look at the cable of the long gun"), TEXT("SpectreGuns"), { AtStage(FinaleGhost, TEXT("Weapons")), Condition(ESpectreConditionType::ObjectiveCompleted, FinaleGhost, TEXT("Weapons")), Condition(ESpectreConditionType::ObjectiveCompleted, FinaleGhost, TEXT("Guns"), true) });
	Map.Fight(TEXT("Encounter.Spectre.Weapons"), AtStage(FinaleGhost, TEXT("Weapons")),
		{ Map.At(TEXT("PirateBlaster"), 2650.f, 200.f, 180.f), Map.At(TEXT("Saboteur"), 2100.f, 200.f, 180.f), Map.At(TEXT("PirateBlade"), 2050.f, -200.f, 180.f) },
		{ Map.At(TEXT("Bodyguard"), 2200.f, 380.f, 180.f), Map.At(TEXT("PirateBlaster"), 2680.f, 250.f, 180.f) })
		->StartsIn = FBox(FVector(1510.f, -600.f, 0.f), FVector(2800.f, 600.f, 300.f));

	// --- Under the pipes ---
	Map.Room(TEXT("Crawl"), FVector2D(1750.f, 650.f), FVector2D(2550.f, 2050.f), 232.f, {}, { ESide::South, ESide::North });
	Map.DoorForAny(TEXT("Door_Crawl"), FVector(2030.f, 610.f, 0.f), FVector(2270.f, 640.f, 220.f), FVector(0.f, 0.f, -217.f), { StageDone(FinaleGhost, TEXT("Weapons")) }, { Mine });
	for (int32 Pipe = 0; Pipe < 5; ++Pipe) { Map.Box(TEXT("Crawl_Pipe"), FVector(1790.f + 165.f * Pipe, 660.f, 196.f), FVector(1820.f + 165.f * Pipe, 2040.f, 226.f), Pipe % 2 ? P.Bronze : P.Rust); }
	for (const FVector2D& Tank : { FVector2D(1880.f, 960.f), FVector2D(2420.f, 1240.f), FVector2D(1900.f, 1560.f), FVector2D(2350.f, 1800.f) }) { Map.Box(TEXT("Crawl_Tank"), FVector(Tank - FVector2D(90.f, 60.f), 0.f), FVector(Tank + FVector2D(90.f, 60.f), 150.f), P.Hull); }
	Map.Lamps({ FVector2D(2150.f, 850.f), FVector2D(2150.f, 1750.f) }, 180.f, FinaleRed, 3.f, 520.f);
	Map.Fight(TEXT("Encounter.Spectre.Maintenance"), AtStage(FinaleGhost, TEXT("Maintenance")),
		{ Map.Overhead(TEXT("SpiderDroid"), 2100.f, 1150.f, 232.f), Map.Overhead(TEXT("SpiderDroid"), 2200.f, 1450.f, 232.f) },
		{ Map.Overhead(TEXT("SpiderDroid"), 2050.f, 1700.f, 232.f), Map.Overhead(TEXT("SpiderDroid"), 2250.f, 1650.f, 232.f), Map.At(TEXT("Saboteur"), 2150.f, 1950.f, -90.f) })
		->StartsIn = FBox(FVector(1750.f, 670.f, 0.f), FVector(2550.f, 2050.f, 230.f));

	// --- The bridge ---
	Map.Room(TEXT("Bridge"), FVector2D(1400.f, 2100.f), FVector2D(2900.f, 3500.f), 600.f, { { ESide::South, 2150.f, 240.f, 220.f }, { ESide::East, 2800.f, 260.f, 290.f } }, { ESide::North });
	Map.WindowWallY(TEXT("Bridge_Window"), 3500.f, 1400.f, 2900.f, 600.f, 380.f);
	Map.DoorForAny(TEXT("Door_Bridge"), FVector(2030.f, 2060.f, 0.f), FVector(2270.f, 2090.f, 220.f), FVector(0.f, 0.f, -217.f), { StageDone(FinaleGhost, TEXT("Maintenance")) }, { Mine });
	Map.Lamps({ FVector2D(1750.f, 2800.f), FVector2D(2550.f, 2800.f) }, 540.f, FinaleRed, 20.f, 1300.f);
	Map.Lamp(FVector(2150.f, 3380.f, 330.f), FinaleCold, 12.f, 800.f);
	for (const float X : { 1560.f, 2740.f })
	{
		Map.Box(TEXT("Bridge_Console"), FVector(X - 90.f, 3340.f, 0.f), FVector(X + 90.f, 3440.f, 105.f), P.Black);
		Map.Decor(TEXT("Bridge_Screen"), FVector(X - 80.f, 3350.f, 105.f), FVector(X + 80.f, 3420.f, 109.f), P.GlowRed);
	}
	for (const float X : { 1640.f, 2660.f }) { Map.Column(TEXT("Bridge_Pillar"), FVector2D(X, 2480.f), 110.f, 0.f, 600.f, P.Metal); }
	Map.Prop(TEXT("Prop_Helm"), FVector(2050.f, 3330.f, 0.f), FVector(2250.f, 3430.f, 108.f), P.Black, LOCTEXT("Helm", "Go to the helm"), TEXT("SpectreHelm"), { AtStage(FinaleCrew, TEXT("Helm")) })->UsableWhen->Alternatives = { Flagged(TEXT("Spectre_PlayerOwned")) };
	Map.Decor(TEXT("Helm_Screen"), FVector(2065.f, 3345.f, 108.f), FVector(2235.f, 3415.f, 112.f), P.Glow);
	Map.Scenery(TEXT("Helm_Crate"), FVector(2115.f, 3230.f, 0.f), FVector(2185.f, 3300.f, 46.f), P.Rust, { Mine });
	const FSpectreCondition Ready = Flagged(TEXT("Spectre_AxiomReady"));
	const FSpectreCondition NotReady = Flagged(TEXT("Spectre_AxiomReady"), true);
	Map.Npc(TEXT("AXIOM-0"), FVector2D(2150.f, 3050.f), -90.f, FinaleAxiomColour, { AtStage(FinaleGhost, TEXT("Axiom")), NotReady }, {});
	Map.Scene(TEXT("AxiomLast"), { AtStage(FinaleGhost, TEXT("Axiom")), NotReady }, FBox(FVector(1450.f, 2200.f, 0.f), FVector(2850.f, 3450.f, 300.f)));
	ASpectreEncounter* Last = Map.FightWhile(TEXT("Encounter.Spectre.Axiom"), { AtStage(FinaleGhost, TEXT("Axiom")), Ready }, { Map.At(TEXT("AxiomLast"), 2150.f, 3050.f, -90.f) });
	Last->Banter = TEXT("AxiomLastBanter");

	// --- The way that the crew never needed ---
	Map.Scene(TEXT("SpectreDestruct"), { Escaping });
	Map.Door(TEXT("Door_Escape"), FVector(2910.f, 2670.f, 0.f), FVector(2940.f, 2930.f, 290.f), FVector(0.f, 0.f, -286.f), { Escaping });
	Map.Room(TEXT("Passage"), FVector2D(2950.f, 2100.f), FVector2D(3350.f, 3500.f), 320.f, {}, { ESide::West, ESide::South });
	Map.Room(TEXT("Flank"), FVector2D(2950.f, -1350.f), FVector2D(3350.f, 2050.f), 320.f, { { ESide::North, 3150.f, 300.f, 290.f }, { ESide::West, -1150.f, 300.f, 290.f } });
	Map.Room(TEXT("Keel"), FVector2D(-300.f, -1350.f), FVector2D(2900.f, -950.f), 320.f, {}, { ESide::East, ESide::West });
	Map.Room(TEXT("Bay"), FVector2D(-900.f, -1500.f), FVector2D(-350.f, -800.f), 360.f, { { ESide::East, -1150.f, 300.f, 290.f } });
	const TArray<FSpectreCondition> Lit = { Escaping };
	for (float Y = 1800.f; Y > -1000.f; Y -= 700.f) { Map.LampWhen(FVector(3300.f, Y, 230.f), FLinearColor(0.2f, 1.f, 0.4f), 14.f, 620.f, Lit); Map.Scenery(TEXT("Way_Light"), FVector(3343.f, Y - 60.f, 120.f), FVector(3349.f, Y + 60.f, 132.f), P.GlowGreen, Lit); }
	for (float X = 2500.f; X > -300.f; X -= 700.f) { Map.LampWhen(FVector(X, -1300.f, 230.f), FLinearColor(0.2f, 1.f, 0.4f), 14.f, 620.f, Lit); Map.Scenery(TEXT("Way_Light"), FVector(X - 60.f, -1349.f, 120.f), FVector(X + 60.f, -1343.f, 132.f), P.GlowGreen, Lit); }
	Map.LampWhen(FVector(3150.f, 2800.f, 290.f), FLinearColor(0.2f, 1.f, 0.4f), 20.f, 800.f, Lit);
	Map.LampWhen(FVector(-620.f, -1150.f, 320.f), FLinearColor(0.2f, 1.f, 0.4f), 26.f, 900.f, Lit);
	Map.Lamps({ FVector2D(3150.f, 500.f), FVector2D(1400.f, -1150.f) }, 300.f, FinaleRed, 5.f, 900.f);
	// She burns from the inside.
	int32 Turn = 0;
	for (const float Y : { 1450.f, 750.f, 50.f }) { Map.Hazard(FVector2D(2960.f, Y - 80.f), FVector2D(3340.f, Y + 80.f), Lit, 1.2f * Turn++, 14.f); }
	for (const float X : { 2200.f, 1400.f, 600.f }) { Map.Hazard(FVector2D(X - 80.f, -1340.f), FVector2D(X + 80.f, -960.f), Lit, 1.2f * Turn++, 14.f); }
	for (const FVector2D& Fallen : { FVector2D(3060.f, 1050.f), FVector2D(3240.f, 380.f), FVector2D(3050.f, -420.f) }) { Map.Box(TEXT("Rubble"), FVector(Fallen - FVector2D(85.f, 60.f), 0.f), FVector(Fallen + FVector2D(85.f, 60.f), 120.f), P.Hull); }
	for (const FVector2D& Fallen : { FVector2D(1800.f, -1260.f), FVector2D(1000.f, -1040.f), FVector2D(200.f, -1260.f) }) { Map.Box(TEXT("Rubble"), FVector(Fallen - FVector2D(60.f, 80.f), 0.f), FVector(Fallen + FVector2D(60.f, 80.f), 120.f), P.Hull); }
	ASpectreCountdown* Clock = Map.Spawn<ASpectreCountdown>(TEXT("Countdown_Spectre"), FVector(2150.f, 2800.f, 300.f));
	Clock->Seconds = 100.f;
	Clock->WarningSeconds = 40.f;
	Clock->Warning = LOCTEXT("SpectreWarning", "\"Forty seconds. Thank you for your service.\"");
	Clock->bFatal = true;
	Clock->RunsWhile->Conditions = Lit;
	Clock->SetFolderPath(TEXT("Encounters"));
	Map.Ship(TEXT("Tender"), FVector2D(-690.f, -1150.f), 260.f, P.Hull, 180.f);
	Map.Prop(TEXT("Prop_Tender"), FVector(-545.f, -1210.f, 40.f), FVector(-530.f, -1090.f, 210.f), P.GlowGreen, LOCTEXT("Tender", "Get into the tender"), TEXT("SpectreShuttle"), Lit);
	return Map.Save();
}

/** The works: a red wood, a yard, a foundry with a way round it, and the gate that nobody who works here has ever been through (GDD 11.2). */
bool SpectreGreybox::BuildDathomir(const FPalette& P)
{
	const FSpectreCondition Freed = Flagged(TEXT("Dathomir_Slaves_Freed"));
	const FSpectreCondition Captive = Flagged(TEXT("Dathomir_Slaves_Freed"), true);
	const FSpectreCondition Beating = Flagged(TEXT("Foundry_HeartStopped"), true);
	const FSpectreCondition Chained = Flagged(TEXT("Dathomir_ChainBroken"), true);
	FRoomMap Map(TEXT("/Game/Levels/Dathomir/L_Dathomir"), P);
	Map.Daylight(FRotator(-13.f, 38.f, 0.f));
	Map.Start(FVector2D(-6750.f, 0.f), 0.f);
	Map.Navigation(FVector(-7100.f, -2100.f, -50.f), FVector(3150.f, 2750.f, 300.f));
	Map.Party();

	// --- The wood ---
	Map.Room(TEXT("Wood"), FVector2D(-7000.f, -1500.f), FVector2D(-4300.f, 1500.f), 230.f, { { ESide::East, 0.f, 460.f, 230.f } }, {}, false);
	FRandomStream Random(23);
	const FVector2D Inside[] = { { -6300.f, -900.f }, { -5900.f, 620.f }, { -5500.f, -480.f }, { -5250.f, 1080.f }, { -4950.f, -1080.f }, { -4850.f, 520.f }, { -6650.f, 720.f }, { -5650.f, -1250.f } };
	for (const FVector2D& Place : Inside) { Map.Column(TEXT("Wood_Tree"), Place, 90.f, 0.f, Random.FRandRange(900.f, 1300.f), P.Rust); }
	for (int32 Index = 0; Index < 64; ++Index)
	{
		const float Side = Index % 2 ? 1.f : -1.f;
		const FVector2D Place = Index < 44 ? FVector2D(-9200.f + 135.f * Index + Random.FRandRange(-60.f, 60.f), Side * Random.FRandRange(1750.f, 3700.f)) : FVector2D(Random.FRandRange(-9600.f, -7350.f), Random.FRandRange(-1600.f, 1600.f));
		Map.Column(TEXT("Wood_Tree"), Place, 90.f, -40.f, Random.FRandRange(950.f, 1700.f), P.Rust);
	}
	Map.Box(TEXT("Wood_Floor"), FVector(-10500.f, -5200.f, -110.f), FVector(-4300.f, 5200.f, -60.f), P.DarkStone);
	for (const FVector2D& Stone : { FVector2D(-6050.f, -250.f), FVector2D(-5350.f, 250.f), FVector2D(-4700.f, -500.f) }) { Map.Box(TEXT("Wood_Rock"), FVector(Stone - FVector2D(95.f, 70.f), 0.f), FVector(Stone + FVector2D(95.f, 70.f), 125.f), P.Stone); }
	Map.Lamp(FVector(-4500.f, 380.f, 300.f), FinaleEmber, 22.f, 1100.f);
	Map.Berth(FVector2D(-6900.f, -330.f), FVector2D(-7420.f, -330.f), 0.f, LOCTEXT("Ship", "Go back to the ship"), TEXT("TravelTerminal"), {});
	Map.Scene(TEXT("DathomirLanding"), { AtStage(FinaleSource, TEXT("Landing")), Condition(ESpectreConditionType::ObjectiveCompleted, FinaleSource, TEXT("Arrive"), true) });
	Map.Scene(TEXT("DathomirEarly"), { AtStage(FinaleMaker, TEXT("Travel")) });
	Map.Fight(TEXT("Encounter.Dathomir.Landing"), AtStage(FinaleSource, TEXT("Landing")),
		{ Map.At(TEXT("RefinedBlade"), -5450.f, -200.f, 180.f), Map.At(TEXT("RefinedBlade"), -5300.f, 650.f, 180.f), Map.At(TEXT("RefinedGunner"), -4750.f, 100.f, 180.f) },
		{ Map.At(TEXT("RefinedBlade"), -4500.f, -80.f, 180.f), Map.At(TEXT("RefinedGunner"), -4450.f, 150.f, 180.f) });
	// Vesha Noll keeps a fire.
	Map.Box(TEXT("Hut_Wall"), FVector(-6450.f, 1440.f, 0.f), FVector(-6050.f, 1480.f, 225.f), P.Rust);
	Map.Box(TEXT("Hut_Roof"), FVector(-6470.f, 1080.f, 225.f), FVector(-6030.f, 1500.f, 245.f), P.Rust);
	for (const float X : { -6440.f, -6060.f }) { Map.Column(TEXT("Hut_Post"), FVector2D(X, 1110.f), 22.f, 0.f, 225.f, P.Rust); }
	Map.Column(TEXT("Hut_Hearth"), FVector2D(-6130.f, 1260.f), 90.f, 0.f, 32.f, P.Stone);
	Map.Decor(TEXT("Hut_Fire"), FVector(-6152.f, 1238.f, 32.f), FVector(-6108.f, 1282.f, 44.f), P.GlowOrange);
	Map.Lamp(FVector(-6130.f, 1240.f, 130.f), FinaleEmber, 16.f, 700.f);
	Map.Talker(TEXT("Vesha"), FVector2D(-6270.f, 1290.f), -80.f, FLinearColor(0.2f, 0.05f, 0.07f), TEXT("VeshaNames"));
	Map.Npc(TEXT("Senya"), FVector2D(-4560.f, -1220.f), 120.f, FinaleSenyaColour, { Captive }, { { {}, TEXT("SenyaMeet") } });

	// --- The yard ---
	Map.Room(TEXT("Yard"), FVector2D(-4250.f, -1400.f), FVector2D(-1700.f, 1400.f), 380.f, { { ESide::North, -3800.f, 200.f, 260.f }, { ESide::North, -2300.f, 260.f, 300.f } }, { ESide::West, ESide::East }, false);
	for (const float Side : { -1.f, 1.f }) { Map.Box(TEXT("Yard_Fill"), FVector(-1700.f, Side > 0.f ? 1050.f : -1450.f, 0.f), FVector(-1650.f, Side > 0.f ? 1450.f : -1050.f, 380.f), P.Stone); Map.Box(TEXT("Wood_Gatepost"), FVector(-4300.f, Side > 0.f ? 230.f : -330.f, 230.f), FVector(-4250.f, Side > 0.f ? 330.f : -230.f, 420.f), P.Metal); }
	Map.DoorForAny(TEXT("Door_Yard"), FVector(-4290.f, -230.f, 0.f), FVector(-4260.f, 230.f, 228.f), FVector(0.f, 0.f, -225.f), { StageDone(FinaleSource, TEXT("Landing")) }, { StageDone(FinaleMaker, TEXT("Travel")) });
	Map.Column(TEXT("Yard_WaterTower"), FVector2D(-3950.f, -1150.f), 260.f, 0.f, 520.f, P.Rust);
	Map.Column(TEXT("Yard_LampPost"), FVector2D(-2650.f, 980.f), 26.f, 0.f, 430.f, P.Metal);
	Map.Lamp(FVector(-2650.f, 940.f, 420.f), FinaleEmber, 30.f, 1300.f);
	Map.Lamp(FVector(-3500.f, -700.f, 350.f), FinaleEmber, 16.f, 1100.f);
	for (int32 Row = 0; Row < 3; ++Row)
	{
		for (int32 Place = 0; Place < 3; ++Place)
		{
			const FVector2D At(-3450.f + 420.f * Place, -950.f + 330.f * Row);
			Map.Box(TEXT("Anvil"), FVector(At - FVector2D(34.f, 22.f), 0.f), FVector(At + FVector2D(34.f, 22.f), 72.f), P.Metal);
			Map.Npc(TEXT("DathomirWorker"), At - FVector2D(75.f, 0.f), 0.f, FinaleSacking * (0.8f + 0.1f * ((Row + Place) % 4)), { Captive }, {});
		}
	}
	for (const FVector2D& Pile : { FVector2D(-2150.f, -1150.f), FVector2D(-3150.f, 850.f), FVector2D(-2050.f, 700.f) }) { Map.Box(TEXT("Yard_Crates"), FVector(Pile - FVector2D(110.f, 80.f), 0.f), FVector(Pile + FVector2D(110.f, 80.f), 130.f), P.Hazard); }
	Map.Talker(TEXT("Yara"), FVector2D(-3550.f, 260.f), 180.f, FLinearColor(0.3f, 0.2f, 0.12f), TEXT("YaraCompound"));
	// Those who watch them. They have been told not to mind visitors in good clothes.
	for (const FVector& Post : { FVector(-1850.f, 330.f, 180.f), FVector(-1850.f, -330.f, 180.f), FVector(-2700.f, -1250.f, 90.f) }) { Map.Npc(TEXT("PirateDroid"), FVector2D(Post), Post.Z, FLinearColor(0.5f, 0.42f, 0.28f), { Captive }, {}); }
	const TArray<FSpectreCondition> Loosening = { AtStage(FinaleGrates, TEXT("Grates")) };
	const FText Grate = LOCTEXT("Grate", "Loosen the grate");
	Map.Clue(TEXT("Grate_Tower"), FVector(-3780.f, -1330.f, 0.f), FVector(-3660.f, -1210.f, 14.f), P.Rust, Grate, TEXT("Chain.GrateLoose"), Loosening);
	Map.Clue(TEXT("Grate_Lamp"), FVector(-2560.f, 1080.f, 0.f), FVector(-2440.f, 1200.f, 14.f), P.Rust, Grate, TEXT("Chain.GrateLoose"), Loosening);
	Map.Clue(TEXT("Grate_Gate"), FVector(-1900.f, -760.f, 0.f), FVector(-1780.f, -640.f, 14.f), P.Rust, Grate, TEXT("Chain.GrateLoose"), Loosening);
	Map.Fight(TEXT("Encounter.Dathomir.Overseers"), AtStage(FinaleSource, TEXT("Rising")),
		{ Map.At(TEXT("FreedAlly"), -3250.f, 350.f, 0.f), Map.At(TEXT("FreedAlly"), -3250.f, -350.f, 0.f), Map.At(TEXT("RefinedGuard"), -2150.f, 0.f, 180.f), Map.At(TEXT("RefinedBlade"), -2400.f, 450.f, 180.f), Map.If(Chained, Map.At(TEXT("RefinedGunner"), -1950.f, -500.f, 180.f)) },
		{ Map.At(TEXT("RefinedBlade"), -1900.f, 200.f, 180.f), Map.If(Chained, Map.At(TEXT("RefinedBlade"), -1900.f, -200.f, 180.f)) });

	// --- The registry: three drawers and a book, and a duct with a loose cover ---
	Map.Room(TEXT("Registry"), FVector2D(-4200.f, 1450.f), FVector2D(-3350.f, 2200.f), 310.f, {}, { ESide::South });
	Map.Lamp(FVector(-3780.f, 1820.f, 270.f), FinaleSoft, 12.f, 800.f);
	Map.Box(TEXT("Registry_Desk"), FVector(-3900.f, 1950.f, 0.f), FVector(-3660.f, 2060.f, 80.f), P.Bronze);
	Map.Box(TEXT("Registry_Shelf"), FVector(-4195.f, 1600.f, 0.f), FVector(-4150.f, 2190.f, 225.f), P.Bronze);
	const TArray<FSpectreCondition> Emptying = { AtStage(FinaleNames, TEXT("Registry")) };
	const FText Drawer = LOCTEXT("Drawer", "Empty the drawer");
	for (int32 Index = 0; Index < 3; ++Index) { Map.Clue(FString::Printf(TEXT("Registry_Drawer%d"), Index), FVector(-4149.f, 1660.f + 170.f * Index, 70.f), FVector(-4120.f, 1770.f + 170.f * Index, 130.f), P.Metal, Drawer, TEXT("Names.Drawer"), Emptying); }
	Map.Clue(TEXT("Registry_Book"), FVector(-3820.f, 1970.f, 80.f), FVector(-3740.f, 2030.f, 98.f), P.Cloth, LOCTEXT("Book", "Take the registry"), TEXT("Names.Book"), Emptying);
	Map.Prop(TEXT("Prop_Duct"), FVector(-3364.f, 1860.f, 20.f), FVector(-3352.f, 1990.f, 130.f), P.Black, LOCTEXT("Duct", "Look at the loose cover"), TEXT("DathomirDuct"), { AtStage(FinaleSource, TEXT("Quiet")) })->UsableWhen->Alternatives = { AtStage(FinaleMaker, TEXT("Quiet")) };

	// --- The north shed ---
	Map.Room(TEXT("Shed"), FVector2D(-2750.f, 1450.f), FVector2D(-1750.f, 2700.f), 470.f, {}, { ESide::South });
	Map.Column(TEXT("Shed_Press"), FVector2D(-2250.f, 2430.f), 300.f, 0.f, 90.f, P.Black);
	Map.Column(TEXT("Shed_Ram"), FVector2D(-2250.f, 2430.f), 210.f, 190.f, 470.f, P.Metal);
	Map.LampWhen(FVector(-2250.f, 2260.f, 200.f), FinaleEmber, 40.f, 1200.f, { Beating });
	Map.LampWhen(FVector(-2250.f, 2000.f, 420.f), FinaleCold, 12.f, 1200.f, { Flagged(TEXT("Foundry_HeartStopped")) });
	Map.Scenery(TEXT("Shed_Mind"), FVector(-2320.f, 2360.f, 90.f), FVector(-2180.f, 2500.f, 104.f), P.GlowOrange, { Beating });
	for (int32 Mind = 0; Mind < 4; ++Mind) { Map.Box(TEXT("Shed_Belt"), FVector(-2740.f, 1600.f + 190.f * Mind, 0.f), FVector(-2560.f, 1740.f + 190.f * Mind, 80.f), P.Hazard); }
	Map.Fight(TEXT("Encounter.Dathomir.Heart"), AtStage(FinaleHeart, TEXT("Shed")), { Map.At(TEXT("RefinedBlade"), -2150.f, 2050.f, -90.f), Map.At(TEXT("RefinedGunner"), -1900.f, 2400.f, -90.f) }, { Map.At(TEXT("RefinedBlade"), -2450.f, 2150.f, -90.f), Map.At(TEXT("RefinedBlade"), -2000.f, 2250.f, -90.f) })
		->StartsIn = FBox(FVector(-2750.f, 1500.f, 0.f), FVector(-1750.f, 2700.f, 300.f));
	Map.Prop(TEXT("Prop_Plate"), FVector(-2310.f, 2262.f, 60.f), FVector(-2190.f, 2290.f, 130.f), P.Bronze, LOCTEXT("Plate", "Look at the master plate"), TEXT("FoundryPlate"), { AtStage(FinaleHeart, TEXT("Plate")) });
	Map.Prop(TEXT("Prop_Drawings"), FVector(-1800.f, 1900.f, 0.f), FVector(-1752.f, 2080.f, 170.f), P.Bronze, LOCTEXT("Drawings", "Open the cabinet"), TEXT("FoundryDrawings"), { AtStage(FinaleHeart, TEXT("Plate")), Condition(ESpectreConditionType::ObjectiveCompleted, FinaleHeart, TEXT("Drawings"), true) });

	// --- The foundry ---
	Map.Room(TEXT("Foundry"), FVector2D(-1650.f, -1000.f), FVector2D(1250.f, 1000.f), 640.f, { { ESide::West, 0.f, 420.f, 340.f }, { ESide::East, 0.f, 420.f, 340.f } });
	Map.DoorForAny(TEXT("Door_Foundry"), FVector(-1690.f, -210.f, 0.f), FVector(-1660.f, 210.f, 340.f), FVector(0.f, 0.f, -336.f), { StageDone(FinaleSource, TEXT("Rising")) }, { AtStage(FinaleMaker, TEXT("Through")), StageDone(FinaleMaker, TEXT("Through")), StageDone(FinaleSource, TEXT("Gate")) });
	Map.Lamps({ FVector2D(-1100.f, 0.f), FVector2D(700.f, 0.f) }, 590.f, FinaleEmber, 60.f, 1900.f);
	for (const float X : { -950.f, -150.f, 650.f })
	{
		for (const float Side : { -1.f, 1.f })
		{
			Map.Column(TEXT("Foundry_Crucible"), FVector2D(X, Side * 760.f), 270.f, 0.f, 170.f, P.Black);
			Map.Column(TEXT("Foundry_Melt"), FVector2D(X, Side * 760.f), 224.f, 165.f, 176.f, P.GlowOrange);
			Map.Lamp(FVector(X, Side * 700.f, 330.f), FinaleEmber, 34.f, 900.f);
			Map.Box(TEXT("Foundry_Hood"), FVector(X - 120.f, Side * 760.f - 120.f, 430.f), FVector(X + 120.f, Side * 760.f + 120.f, 640.f), P.Rust);
		}
	}
	for (const float Side : { -1.f, 1.f })
	{
		Map.Box(TEXT("Foundry_Belt"), FVector(-700.f, Side * 380.f - 55.f, 0.f), FVector(350.f, Side * 380.f + 55.f, 88.f), P.Hazard);
		for (int32 Part = 0; Part < 4; ++Part) { Map.Fallen(FVector2D(-560.f + 260.f * Part, Side * 380.f), 90.f * Part, P.Metal); }
	}
	for (const float X : { -1350.f, 950.f }) { Map.Box(TEXT("Foundry_Gantry"), FVector(X - 60.f, -990.f, 470.f), FVector(X + 60.f, 990.f, 500.f), P.Metal); }
	Map.Npc(TEXT("Senya"), FVector2D(-1350.f, 500.f), 0.f, FinaleSenyaColour, { AtStage(FinaleSource, TEXT("Foundry")) }, { { {}, TEXT("SenyaRising") } });
	ASpectreEncounter* Works = Map.Fight(TEXT("Encounter.Dathomir.Foundry"), AtStage(FinaleSource, TEXT("Foundry")),
		{ Map.At(TEXT("SenyaAlly"), -1350.f, 300.f, 0.f), Map.At(TEXT("FreedAlly"), -1400.f, -300.f, 0.f), Map.At(TEXT("FreedAlly"), -1450.f, 100.f, 0.f), Map.At(TEXT("RefinedBlade"), -300.f, 100.f, 180.f), Map.At(TEXT("RefinedBlade"), -250.f, -150.f, 180.f), Map.At(TEXT("RefinedGunner"), 600.f, 100.f, 180.f) },
		{ Map.At(TEXT("RefinedGuard"), 900.f, 0.f, 180.f), Map.At(TEXT("RefinedGunner"), 1000.f, -400.f, 180.f), Map.If(Beating, Map.At(TEXT("RefinedBlade"), 900.f, 300.f, 180.f)) });
	Works->Waves.Add(FSpectreWave{ { Map.If(Beating, Map.At(TEXT("RefinedBlade"), 1000.f, 150.f, 180.f)), Map.If(Beating, Map.At(TEXT("RefinedBlade"), 1000.f, -150.f, 180.f)) } });
	Works->TendedWhen = { Freed };
	Map.Fight(TEXT("Encounter.Dathomir.EarlyFoundry"), AtStage(FinaleMaker, TEXT("Through")),
		{ Map.At(TEXT("FreedAlly"), -1400.f, -300.f, 0.f), Map.At(TEXT("FreedAlly"), -1400.f, 300.f, 0.f), Map.At(TEXT("RefinedBlade"), -300.f, 100.f, 180.f), Map.At(TEXT("RefinedGunner"), 600.f, 100.f, 180.f) },
		{ Map.At(TEXT("RefinedBlade"), 900.f, 200.f, 180.f), Map.If(Beating, Map.At(TEXT("RefinedBlade"), 900.f, -200.f, 180.f)) })->TendedWhen = { Freed };

	// --- The ducts ---
	Map.Room(TEXT("Duct"), FVector2D(-1650.f, -2000.f), FVector2D(1900.f, -1100.f), 245.f, { { ESide::North, 1600.f, 220.f, 230.f } });
	Map.Marker(TEXT("Dathomir.Duct"), FVector2D(-1520.f, -1550.f), 0.f);
	Map.Box(TEXT("Duct_WallA"), FVector(-720.f, -2000.f, 0.f), FVector(-680.f, -1420.f, 245.f), P.Metal);
	Map.Box(TEXT("Duct_WallB"), FVector(180.f, -1680.f, 0.f), FVector(220.f, -1100.f, 245.f), P.Metal);
	Map.Box(TEXT("Duct_WallC"), FVector(900.f, -2000.f, 0.f), FVector(940.f, -1420.f, 245.f), P.Metal);
	for (const FVector2D& Vat : { FVector2D(-1100.f, -1300.f), FVector2D(-250.f, -1700.f), FVector2D(560.f, -1500.f) }) { Map.Column(TEXT("Duct_Vat"), Vat, 190.f, 0.f, 200.f, P.Rust); }
	Map.Lamps({ FVector2D(-1250.f, -1750.f), FVector2D(-300.f, -1250.f), FVector2D(550.f, -1850.f), FVector2D(1400.f, -1550.f) }, 215.f, FinaleEmber, 5.f, 620.f);
	Map.Trigger(TEXT("Dathomir.ThroughDucts"), FVector(1250.f, -2000.f, 0.f), FVector(1900.f, -1100.f, 240.f));
	const TArray<FSpectreCondition> Creeping = { AtStage(FinaleSource, TEXT("Quiet")) };
	const TArray<FSpectreCondition> CreepingEarly = { AtStage(FinaleMaker, TEXT("Quiet")) };
	const FVector2D Back(-1520.f, -1550.f);
	for (ASpectreWatcher* Guard : { Map.Watcher(FVector(-560.f, -1880.f, 0.f), 90.f, FVector2D(0.f, 640.f), Back, 0.f, Creeping), Map.Watcher(FVector(380.f, -1200.f, 0.f), -90.f, FVector2D(0.f, -620.f), Back, 0.f, Creeping) })
	{
		Guard->ActiveWhen->Alternatives = CreepingEarly;
		Guard->Range = 620.f;
	}

	// --- The gate, with flowers on it ---
	Map.Room(TEXT("Gate"), FVector2D(1300.f, -1000.f), FVector2D(3100.f, 1000.f), 560.f, { { ESide::South, 1600.f, 220.f, 230.f }, { ESide::East, 0.f, 420.f, 420.f } }, { ESide::West });
	Map.DoorForAny(TEXT("Door_Works"), FVector(1260.f, -210.f, 0.f), FVector(1290.f, 210.f, 340.f), FVector(0.f, 0.f, -336.f), { StageDone(FinaleSource, TEXT("Foundry")) }, { StageDone(FinaleMaker, TEXT("Through")), StageDone(FinaleSource, TEXT("Gate")) });
	Map.Lamps({ FVector2D(1750.f, 0.f), FVector2D(2700.f, 0.f) }, 510.f, FinaleSoft, 40.f, 1500.f);
	for (const float X : { 1850.f, 2550.f }) { for (const float Side : { -1.f, 1.f }) { Map.Column(TEXT("Gate_Pillar"), FVector2D(X, Side * 560.f), 120.f, 0.f, 560.f, P.Stone); } }
	Map.Box(TEXT("Gate_Leaf"), FVector(3112.f, -210.f, 0.f), FVector(3138.f, 210.f, 420.f), P.Bronze);
	for (const float Side : { -1.f, 1.f }) { for (int32 Flower = 0; Flower < 4; ++Flower) { Map.Decor(TEXT("Gate_Flower"), FVector(3104.f, Side * 105.f - 14.f, 90.f + 80.f * Flower), FVector(3111.f, Side * 105.f + 14.f, 118.f + 80.f * Flower), P.GlowWhite); } }
	Map.Fight(TEXT("Encounter.Dathomir.Gate"), AtStage(FinaleSource, TEXT("Gate")),
		{ Map.At(TEXT("RefinedGuard"), 2500.f, 0.f, 180.f), Map.At(TEXT("RefinedBlade"), 2300.f, -350.f, 180.f) },
		{ Map.At(TEXT("RefinedGunner"), 2850.f, 300.f, 180.f), Map.At(TEXT("RefinedBlade"), 2800.f, -200.f, 180.f), Map.If(Beating, Map.At(TEXT("RefinedBlade"), 2800.f, 100.f, 180.f)) });
	Map.Prop(TEXT("Prop_Gate"), FVector(3060.f, -300.f, 60.f), FVector(3098.f, -230.f, 160.f), P.GlowGreen, LOCTEXT("Gate", "Look at the gate"), TEXT("DathomirGate"), { AtStage(FinaleSource, TEXT("Road")) })->UsableWhen->Alternatives = { Active(FinaleMaker) };

	// Long before anybody else thinks of it: two people talking, one of whom has a hood (GDD 12.1).
	const TArray<FSpectreCondition> Listening = { AtStage(FinaleMaker, TEXT("Listen")) };
	const FSpectreCondition Ready = Flagged(TEXT("Dathomir_AxiomReady"));
	const FSpectreCondition NotReady = Flagged(TEXT("Dathomir_AxiomReady"), true);
	Map.Npc(TEXT("HoodedFigure"), FVector2D(2560.f, 60.f), 0.f, FLinearColor(0.07f, 0.07f, 0.08f), Listening, {});
	Map.Npc(TEXT("AXIOM-0"), FVector2D(2700.f, 60.f), 180.f, FinaleAxiomColour, Listening, {});
	Map.Scene(TEXT("FactoryHood"), Listening, FBox(FVector(1180.f, -1950.f, 0.f), FVector(3100.f, 1000.f, 300.f)));
	Map.Npc(TEXT("AXIOM-0"), FVector2D(2500.f, 0.f), 180.f, FinaleAxiomColour, { AtStage(FinaleMaker, TEXT("Axiom")), NotReady }, {});
	Map.Scene(TEXT("AxiomEarly"), { AtStage(FinaleMaker, TEXT("Axiom")), NotReady }, FBox(FVector(1320.f, -980.f, 0.f), FVector(3080.f, 980.f, 300.f)));
	Map.FightWhile(TEXT("Encounter.Dathomir.Axiom"), { AtStage(FinaleMaker, TEXT("Axiom")), Ready }, { Map.At(TEXT("AxiomLast"), 2500.f, 0.f, 180.f) })->Banter = TEXT("AxiomLastBanter");
	Map.Scene(TEXT("AxiomEarlyEnd"), { AtStage(FinaleMaker, TEXT("Leave")) });
	// What lies beyond it.
	for (int32 House = 0; House < 10; ++House) { Map.Box(TEXT("City_House"), FVector(6200.f + 500.f * (House % 3), -4600.f + 960.f * House, -200.f), FVector(7000.f + 500.f * (House % 3), -3900.f + 960.f * House, 700.f + 260.f * ((House * 7) % 4)), P.GlowWhite); }
	return Map.Save();
}

/** A city to show to visitors, the house at the end of it, and what is kept behind the house (GDD 11.3). */
bool SpectreGreybox::BuildDathomirCity(const FPalette& P)
{
	const FSpectreCondition Beating = Flagged(TEXT("Foundry_HeartStopped"), true);
	const FSpectreCondition Freed = Flagged(TEXT("Dathomir_Slaves_Freed"));
	const FSpectreCondition Later = AtStage(FinaleCircle, TEXT("After"));
	const FSpectreCondition Over = Finished(FinaleCircle);
	FRoomMap Map(TEXT("/Game/Levels/Dathomir/L_DathomirCity"), P);
	Map.Daylight(FRotator(-19.f, 155.f, 0.f));
	Map.Start(FVector2D(-7150.f, 0.f), 0.f);
	Map.Navigation(FVector(-7450.f, -1650.f, -50.f), FVector(2150.f, 1650.f, 300.f));
	Map.Party();

	// --- The avenue. Everything on it has been measured ---
	Map.Room(TEXT("Avenue"), FVector2D(-7400.f, -700.f), FVector2D(-2600.f, 700.f), 95.f, {}, { ESide::East }, false);
	Map.Box(TEXT("Avenue_Carpet"), FVector(-7400.f, -130.f, 0.f), FVector(-5230.f, 130.f, 2.f), P.Cloth);
	Map.Box(TEXT("Avenue_Carpet"), FVector(-4770.f, -130.f, 0.f), FVector(-2600.f, 130.f, 2.f), P.Cloth);
	for (int32 House = 0; House < 7; ++House)
	{
		for (const float Side : { -1.f, 1.f })
		{
			const float X = -7350.f + 690.f * House;
			const float Front = Side * 860.f;
			const float High = 430.f + 90.f * ((House + (Side > 0.f ? 1 : 0)) % 3);
			Map.Box(TEXT("Town_House"), FVector(X, FMath::Min(Front, Side * 1650.f), -40.f), FVector(X + 600.f, FMath::Max(Front, Side * 1650.f), High), P.Stone);
			Map.Box(TEXT("Town_Roof"), FVector(X - 16.f, FMath::Min(Side * 842.f, Side * 1666.f), High), FVector(X + 616.f, FMath::Max(Side * 842.f, Side * 1666.f), High + 26.f), P.Bronze);
			const float Skin = Side * 856.f;
			Map.Decor(TEXT("Town_Door"), FVector(X + 250.f, Skin - 5.f, -40.f), FVector(X + 350.f, Skin + 5.f, 190.f), P.Cloth);
			Map.Decor(TEXT("Town_Plate"), FVector(X + 372.f, Skin - 6.f, 110.f), FVector(X + 402.f, Skin + 6.f, 130.f), P.Bronze);
			for (const float Window : { 90.f, 440.f }) { for (const float Sill : { 100.f, 290.f })
				{
					Map.Decor(TEXT("Town_Window"), FVector(X + Window, Skin - 6.f, Sill), FVector(X + Window + 84.f, Skin + 6.f, Sill + 110.f), P.Black);
					Map.Decor(TEXT("Town_Sill"), FVector(X + Window - 8.f, Skin - 14.f, Sill - 10.f), FVector(X + Window + 92.f, Skin + 14.f, Sill), P.Bronze);
					Map.Decor(TEXT("Town_Mullion"), FVector(X + Window + 40.f, Skin - 8.f, Sill), FVector(X + Window + 44.f, Skin + 8.f, Sill + 110.f), P.Bronze);
				} }
		}
	}
	for (int32 Pair = 0; Pair < 6; ++Pair)
	{
		for (const float Side : { -1.f, 1.f })
		{
			const FVector2D Post(-6900.f + 780.f * Pair, Side * 560.f);
			Map.Column(TEXT("Avenue_Post"), Post, 18.f, 0.f, 300.f, P.Metal);
			Map.Lamp(FVector(Post, 315.f), FinaleSoft, 12.f, 650.f);
			const FVector2D Tub = Post + FVector2D(390.f, 0.f);
			Map.Column(TEXT("Avenue_Tub"), Tub, 90.f, 0.f, 48.f, P.Stone);
			Map.Column(TEXT("Avenue_Tree"), Tub, 40.f, 40.f, 330.f, P.Rust);
		}
	}
	Map.Column(TEXT("Fountain_Basin"), FVector2D(-5000.f, 0.f), 420.f, 0.f, 48.f, P.Stone);
	Map.Column(TEXT("Fountain_Water"), FVector2D(-5000.f, 0.f), 380.f, 40.f, 52.f, P.Glass);
	Map.Column(TEXT("Fountain_Middle"), FVector2D(-5000.f, 0.f), 60.f, 0.f, 190.f, P.Bronze);
	Map.Box(TEXT("Avenue_Bench"), FVector(-5120.f, 420.f, 0.f), FVector(-4880.f, 470.f, 46.f), P.Bronze);
	Map.Scene(TEXT("CityArrival"), { AtStage(FinaleCircle, TEXT("Avenue")), Condition(ESpectreConditionType::ObjectiveCompleted, FinaleCircle, TEXT("Arrive"), true) });
	Map.Fight(TEXT("Encounter.City.Avenue"), AtStage(FinaleCircle, TEXT("Avenue")),
		{ Map.At(TEXT("RefinedBlade"), -5600.f, 220.f, 180.f), Map.At(TEXT("RefinedBlade"), -5550.f, -260.f, 180.f), Map.At(TEXT("RefinedGunner"), -4300.f, 0.f, 180.f) },
		{ Map.At(TEXT("RefinedGuard"), -3600.f, 0.f, 180.f), Map.If(Beating, Map.At(TEXT("RefinedGunner"), -3300.f, 300.f, 180.f)), Map.At(TEXT("RefinedBlade"), -3400.f, -300.f, 180.f) });
	Map.Prop(TEXT("Prop_Road"), FVector(-7398.f, -90.f, 0.f), FVector(-7370.f, 90.f, 210.f), P.Bronze, LOCTEXT("Road", "Take the road out of the city"), TEXT("CityExit"), {});

	// --- The house at the end ---
	Map.Room(TEXT("House"), FVector2D(-2550.f, -600.f), FVector2D(-1150.f, 600.f), 540.f, { { ESide::West, 0.f, 300.f, 340.f }, { ESide::East, 0.f, 340.f, 360.f } });
	for (const float Side : { -1.f, 1.f }) { Map.Box(TEXT("House_Wing"), FVector(-2600.f, Side > 0.f ? 650.f : -1650.f, 0.f), FVector(-2550.f, Side > 0.f ? 1650.f : -650.f, 540.f), P.Stone); }
	Map.Door(TEXT("Door_House"), FVector(-2590.f, -150.f, 0.f), FVector(-2560.f, 150.f, 340.f), FVector(0.f, 0.f, -336.f), { StageDone(FinaleCircle, TEXT("Avenue")) });
	Map.Lamps({ FVector2D(-2200.f, 0.f), FVector2D(-1500.f, 0.f) }, 490.f, FinaleSoft, 30.f, 1200.f);
	for (const float X : { -2250.f, -1500.f }) { for (const float Side : { -1.f, 1.f }) { Map.Column(TEXT("House_Pillar"), FVector2D(X, Side * 430.f), 78.f, 0.f, 540.f, P.Stone); } }
	Map.Box(TEXT("House_Mat"), FVector(-2530.f, -90.f, 0.f), FVector(-2430.f, 90.f, 2.f), P.Cloth);
	Map.Box(TEXT("House_Desk"), FVector(-1500.f, -430.f, 0.f), FVector(-1260.f, -310.f, 80.f), P.Bronze);
	Map.Box(TEXT("House_Model"), FVector(-2000.f, 240.f, 0.f), FVector(-1700.f, 420.f, 86.f), P.Bronze);
	for (int32 Block = 0; Block < 14; ++Block) { const FVector At(-1985.f + 40.f * (Block % 7), 262.f + 80.f * (Block / 7), 86.f); Map.Decor(TEXT("House_ModelTown"), At, At + FVector(24.f, 40.f, 12.f + 5.f * (Block % 4)), P.GlowWhite); }
	// Nineteen years of shaking hands.
	for (int32 Picture = 0; Picture < 5; ++Picture) { Map.Decor(TEXT("House_Portrait"), FVector(-2440.f + 230.f * Picture, 590.f, 150.f), FVector(-2320.f + 230.f * Picture, 598.f, 310.f), Picture % 2 ? P.Cloth : P.Rust); }
	Map.Npc(TEXT("Veyr"), FVector2D(-1500.f, 60.f), 180.f, FinaleVeyrColour, { AtStage(FinaleCircle, TEXT("Hall")) }, { { {}, TEXT("VeyrHall") } });
	Map.Door(TEXT("Door_Arena"), FVector(-1140.f, -170.f, 0.f), FVector(-1110.f, 170.f, 360.f), FVector(0.f, 0.f, -356.f), { StageDone(FinaleCircle, TEXT("Hall")) });

	// --- The sand behind it ---
	Map.Room(TEXT("Arena"), FVector2D(-1100.f, -1600.f), FVector2D(2100.f, 1600.f), 470.f, {}, { ESide::West }, false);
	for (const float Side : { -1.f, 1.f }) { Map.Box(TEXT("Arena_West"), FVector(-1150.f, Side > 0.f ? 650.f : -1650.f, 0.f), FVector(-1100.f, Side > 0.f ? 1650.f : -650.f, 470.f), P.Stone); }
	Map.Column(TEXT("Arena_Sand"), FVector2D(500.f, 0.f), 2900.f, 0.f, 3.f, P.Cloth);
	for (int32 Row = 0; Row < 3; ++Row)
	{
		const float Out = 90.f * Row;
		Map.Box(TEXT("Arena_Tier"), FVector(-1100.f, 1650.f + Out, 300.f + 90.f * Row), FVector(2100.f, 1740.f + Out, 560.f + 90.f * Row), P.Stone);
		Map.Box(TEXT("Arena_Tier"), FVector(-1100.f, -1740.f - Out, 300.f + 90.f * Row), FVector(2100.f, -1650.f - Out, 560.f + 90.f * Row), P.Stone);
	}
	// The mark on the plate, on the coin, and on the cufflinks.
	for (const float Y : { -900.f, 0.f, 900.f })
	{
		Map.Decor(TEXT("Banner"), FVector(2090.f, Y - 150.f, 40.f), FVector(2098.f, Y + 150.f, 450.f), P.Cloth);
		Map.Assembly(TEXT("Emblem"), FVector(2088.f, Y, 270.f), FRotator::ZeroRotator, {
			{ FVector(-4.f, -52.f, -10.f), FVector(0.f, 52.f, 62.f), P.Bronze }, { FVector(-4.f, -80.f, 20.f), FVector(0.f, -52.f, 90.f), P.Bronze }, { FVector(-4.f, 52.f, 20.f), FVector(0.f, 80.f, 90.f), P.Bronze },
			{ FVector(-6.f, -34.f, 18.f), FVector(-2.f, -14.f, 32.f), P.GlowRed }, { FVector(-6.f, 14.f, 18.f), FVector(-2.f, 34.f, 32.f), P.GlowRed },
			{ FVector(-4.f, -46.f, -66.f), FVector(0.f, -30.f, -10.f), P.Bronze }, { FVector(-4.f, -8.f, -52.f), FVector(0.f, 8.f, -10.f), P.Bronze }, { FVector(-4.f, 30.f, -66.f), FVector(0.f, 46.f, -10.f), P.Bronze } });
	}
	for (const FVector2D& Block : { FVector2D(-300.f, 700.f), FVector2D(-300.f, -700.f), FVector2D(1350.f, 720.f), FVector2D(1350.f, -720.f) }) { Map.Column(TEXT("Arena_Pillar"), Block, 150.f, 0.f, 330.f, P.Stone); }
	Map.Lamps({ FVector2D(-600.f, -1300.f), FVector2D(-600.f, 1300.f), FVector2D(1700.f, -1300.f), FVector2D(1700.f, 1300.f) }, 420.f, FinaleEmber, 34.f, 1500.f);
	const FSpectreCondition Plated = AtStage(FinaleCircle, TEXT("Harness"));
	const FSpectreCondition Calling = Condition(ESpectreConditionType::ObjectiveCompleted, FinaleCircle, TEXT("Masts"), true);
	int32 Number = 0;
	for (const FVector2D& Mast : { FVector2D(-100.f, 1380.f), FVector2D(1100.f, -1380.f) })
	{
		const float Side = Mast.Y > 0.f ? 1.f : -1.f;
		Map.Column(TEXT("Mast"), Mast, 44.f, 0.f, 520.f, P.Metal);
		Map.Box(TEXT("Mast_Dish"), FVector(Mast.X - 70.f, Mast.Y - 20.f, 460.f), FVector(Mast.X + 70.f, Mast.Y + 20.f, 580.f), P.Hull);
		Map.LampWhen(FVector(Mast, 600.f), FinaleRed, 30.f, 1000.f, { Plated, Calling });
		ASpectreInteractableProp* Handle = Map.Prop(FString::Printf(TEXT("Prop_Mast%d"), ++Number), FVector(Mast.X - 30.f, Mast.Y - Side * 56.f - 14.f, 60.f), FVector(Mast.X + 30.f, Mast.Y - Side * 56.f + 14.f, 150.f), P.Hazard, LOCTEXT("Mast", "Look at the mast"), TEXT("ArenaMast"), { Plated });
		Handle->bOnce = true;
	}
	ASpectreEncounter* Mounted = Map.Fight(TEXT("Encounter.City.Gorvath"), AtStage(FinaleCircle, TEXT("Gorvath")), { Map.At(TEXT("Gorvath"), 1300.f, 0.f, 180.f), Map.At(TEXT("ArenaGunner"), 1700.f, 900.f, 200.f) });
	Mounted->Banter = TEXT("GorvathBanter");
	Mounted->StartsIn = FBox(FVector(-1080.f, -1600.f, 0.f), FVector(2100.f, 1600.f, 300.f));
	Map.Beast(FVector2D(900.f, 0.f), 180.f, TEXT("Veyr"), { AtStage(FinaleCircle, TEXT("Plates")) });
	Map.Scene(TEXT("VeyrHarness"), { AtStage(FinaleCircle, TEXT("Plates")) });
	ASpectreEncounter* Harness = Map.Fight(TEXT("Encounter.City.Harness"), Plated, { Map.Rises(Map.At(TEXT("GorvathPlated"), 900.f, 0.f, 180.f)) });
	Harness->Banter = TEXT("HarnessBanter");
	ASpectreEncounter* Called = Map.Fight(TEXT("Encounter.City.Called"), Plated, { Map.If(Calling, Map.At(TEXT("RefinedBlade"), 1900.f, 0.f, 180.f)) }, { Map.If(Calling, Map.At(TEXT("RefinedBlade"), 1900.f, 300.f, 180.f)) });
	Called->bRestorePlayer = false;
	Called->Waves.Add(FSpectreWave{ { Map.If(Calling, Map.If(Beating, Map.At(TEXT("RefinedBlade"), 1900.f, -300.f, 180.f))) } });
	// He does not get up again. Somebody stays with him.
	Map.Beast(FVector2D(700.f, 0.f), 180.f, NAME_None, { AtStage(FinaleCircle, TEXT("Falls")) })->PresentWhen->Alternatives = { AtStage(FinaleCircle, TEXT("Veyr")), AtStage(FinaleCircle, TEXT("Fate")), Later, Over };
	ASpectreNPC* Sitting = Map.Npc(TEXT("Veyr"), FVector2D(300.f, 0.f), 0.f, FinaleVeyrColour, { AtStage(FinaleCircle, TEXT("Falls")) }, { { {}, TEXT("VeyrFalls") } });
	Sitting->Beside = TEXT("Gorvath");
	const FSpectreCondition Burning = AtStage(FinaleCircle, TEXT("Veyr"));
	int32 Beat = 0;
	for (const FVector2D& Patch : { FVector2D(-400.f, 250.f), FVector2D(150.f, -500.f), FVector2D(500.f, 550.f), FVector2D(950.f, -350.f), FVector2D(1250.f, 250.f) }) { Map.Hazard(Patch - FVector2D(150.f, 150.f), Patch + FVector2D(150.f, 150.f), { Burning }, 0.9f * Beat++, 10.f); }
	Map.Fight(TEXT("Encounter.City.Veyr"), Burning, { Map.Rises(Map.At(TEXT("VeyrOnFoot"), 400.f, 0.f, 180.f)), Map.At(TEXT("RefinedGuard"), 1700.f, 300.f, 180.f), Map.At(TEXT("RefinedBlade"), 1700.f, -300.f, 180.f) })->Banter = TEXT("VeyrBanter");
	Map.Npc(TEXT("Veyr"), FVector2D(400.f, 0.f), 180.f, FinaleVeyrColour, { AtStage(FinaleCircle, TEXT("Fate")), Condition(ESpectreConditionType::CharacterAlive, TEXT("Veyr")) }, { { {}, TEXT("VeyrFate") } });

	// --- Afterwards ---
	Map.Talker(TEXT("Senya"), FVector2D(-2850.f, 330.f), -120.f, FinaleSenyaColour, TEXT("AfterSenya"), { Later });
	Map.Talker(TEXT("Yara"), FVector2D(-3350.f, -330.f), 100.f, FLinearColor(0.3f, 0.2f, 0.12f), TEXT("AfterYara"), { Later });
	Map.Talker(TEXT("Elira"), FVector2D(-2150.f, -180.f), 170.f, FLinearColor(0.12f, 0.2f, 0.36f), TEXT("AfterElira"), { Later, Flagged(TEXT("Senate_CivilRule")) });
	struct FFriend { const TCHAR* Who; const TCHAR* Dialogue; FVector2D At; float Yaw; FLinearColor Colour; };
	const FFriend Friends[] = {
		{ TEXT("Tovan"), TEXT("AfterTovan"), { -5900.f, 330.f }, -100.f, { 0.45f, 0.36f, 0.24f } }, { TEXT("Mira"), TEXT("AfterMira"), { -3700.f, 380.f }, -110.f, { 0.42f, 0.46f, 0.4f } },
		{ TEXT("Nira"), TEXT("AfterNira"), { -1450.f, 320.f }, -140.f, { 0.12f, 0.03f, 0.05f } }, { TEXT("Aren"), TEXT("AfterAren"), { -4150.f, -360.f }, 90.f, { 0.2f, 0.24f, 0.36f } },
		{ TEXT("Sella"), TEXT("AfterSella"), { -4400.f, 400.f }, -90.f, { 0.16f, 0.3f, 0.34f } }, { TEXT("Raxen"), TEXT("AfterRaxen"), { -1850.f, 150.f }, 90.f, { 0.44f, 0.3f, 0.1f } },
		{ TEXT("Juno"), TEXT("AfterJuno"), { -6600.f, -330.f }, 60.f, { 0.36f, 0.2f, 0.1f } }, { TEXT("Brakk"), TEXT("AfterBrakk"), { -5000.f, 340.f }, -90.f, { 0.3f, 0.24f, 0.2f } },
		{ TEXT("Kadr"), TEXT("AfterKadr"), { -900.f, 420.f }, -130.f, { 0.16f, 0.2f, 0.24f } }, { TEXT("Elo"), TEXT("AfterElo"), { -5450.f, -340.f }, 80.f, { 0.32f, 0.28f, 0.4f } } };
	for (const FFriend& One : Friends) { Map.Talker(One.Who, One.At, One.Yaw, One.Colour, One.Dialogue, { Later, Joined(One.Who) }); }
	for (const FVector& Place : { FVector(-6300.f, 420.f, -60.f), FVector(-6200.f, 380.f, 160.f), FVector(-5600.f, 200.f, 30.f), FVector(-4700.f, -230.f, 100.f), FVector(-4620.f, -170.f, -140.f), FVector(-3950.f, 150.f, 20.f), FVector(-3100.f, 60.f, 180.f), FVector(-2950.f, -420.f, 90.f) })
	{
		Map.Npc(TEXT("DathomirWorker"), FVector2D(Place), Place.Z, FinaleSacking * (0.8f + 0.12f * (FMath::Abs(static_cast<int32>(Place.X)) / 100 % 4)), { Later, Freed }, {});
	}
	return Map.Save();
}

#undef LOCTEXT_NAMESPACE
