// Star Wars: The Spectre - greybox level for Mandalore: a field, two posts, a clan house and a ring (GDD 7.6, chapter 9).

#include "SpectreGreyboxRooms.h"

#define LOCTEXT_NAMESPACE "SpectreGreyboxMandalore"

bool SpectreGreybox::BuildMandalore(const FPalette& Base)
{
	FPalette P = Base;
	P.DarkStone = Base.Metal;
	const FName Road(TEXT("M9_1_MandalorianConnection"));
	const FName Second(TEXT("M9_2_KadrVhett"));
	const FName Hand(TEXT("M9_3_PuppetMaster"));
	const FLinearColor Forge(1.f, 0.45f, 0.15f);
	const FLinearColor Dusk(0.55f, 0.65f, 1.f);
	const FLinearColor Plate(0.22f, 0.27f, 0.3f);
	FRoomMap Map(TEXT("/Game/Levels/Mandalore/L_Mandalore"), P);
	Map.Daylight(FRotator(-17.f, -35.f, 0.f));
	Map.Start(FVector2D(-6200.f, 0.f), 0.f);
	Map.Navigation(FVector(-6450.f, -1750.f, -50.f), FVector(2650.f, 1250.f, 300.f));
	Map.Party();

	// --- The landing field ---
	Map.Room(TEXT("Field"), FVector2D(-6400.f, -1200.f), FVector2D(-3900.f, 1200.f), 420.f, { { ESide::East, 0.f, 520.f, 420.f } }, {}, false);
	for (int32 Dune = 0; Dune < 9; ++Dune) { Map.Column(TEXT("Dome"), FVector2D(-7600.f + 1500.f * Dune, (Dune % 2 ? -1.f : 1.f) * (3300.f + 240.f * (Dune % 3))), 1900.f, -600.f, 420.f + 190.f * (Dune % 4), Dune % 3 ? P.Stone : P.Glass); }
	Map.Ship(TEXT("Lander"), FVector2D(-6150.f, -860.f), 360.f, P.Hull, 15.f);
	const FVector2D Cover[] = { { -5500.f, 380.f }, { -5350.f, -420.f }, { -4950.f, 60.f }, { -4650.f, 640.f }, { -4600.f, -600.f }, { -4250.f, 240.f } };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Cover); ++Index) { Map.Box(TEXT("Field_Crates"), FVector(Cover[Index] - FVector2D(60.f, 130.f - 25.f * (Index % 2)), 0.f), FVector(Cover[Index] + FVector2D(60.f, 130.f), 105.f + 25.f * (Index % 3)), Index % 2 ? P.Rust : P.Metal); }
	Map.Lamps({ FVector2D(-5200.f, 1000.f), FVector2D(-4300.f, -1000.f) }, 330.f, Dusk, 20.f, 1100.f);
	Map.Scene(TEXT("MandoLanding"), { Condition(ESpectreConditionType::QuestActive, Road), Flagged(TEXT("Mando_Landed"), true) });
	Map.Npc(TEXT("MandoSentry"), FVector2D(-5150.f, -120.f), 180.f, Plate, { Condition(ESpectreConditionType::QuestActive, Road), Flagged(TEXT("Mando_Landed"), true) }, {});
	Map.Fight(TEXT("Encounter.Mando.Field"), AtStage(Road, TEXT("Landing")),
		{ Map.At(TEXT("MandoGunner"), -5050.f, -260.f, 180.f), Map.At(TEXT("MandoGunner"), -4900.f, 420.f, 180.f), Map.At(TEXT("MandoBlade"), -4800.f, 100.f, 180.f) },
		{ Map.At(TEXT("MandoBlade"), -4100.f, -200.f, 180.f), Map.At(TEXT("MandoLancer"), -4000.f, 0.f, 180.f) });

	// --- The post on the road, and the way round it ---
	const TArray<FSpectreCondition> Passing = { AtStage(Road, TEXT("Checkpoints")) };
	Map.Room(TEXT("Post"), FVector2D(-3850.f, -900.f), FVector2D(-3050.f, 900.f), 380.f, { { ESide::West, 0.f, 520.f, 380.f }, { ESide::East, 0.f, 300.f, 300.f }, { ESide::South, -3600.f, 220.f, 260.f } }, {}, false);
	Map.Door(TEXT("Door_Post"), FVector(-3040.f, -150.f, 0.f), FVector(-3010.f, 150.f, 300.f), FVector(0.f, 0.f, -295.f), { Flagged(TEXT("Mando_RoadAlarm")) });
	Map.Box(TEXT("Post_Barrier"), FVector(-3260.f, -420.f, 0.f), FVector(-3200.f, -190.f, 100.f), P.Hazard);
	Map.Box(TEXT("Post_Barrier"), FVector(-3260.f, 190.f, 0.f), FVector(-3200.f, 420.f, 100.f), P.Hazard);
	Map.Lamp(FVector(-3300.f, 0.f, 330.f), Forge, 18.f, 800.f);
	Map.Talker(TEXT("MandoSentry"), FVector2D(-3150.f, 40.f), 180.f, Plate, TEXT("MandoRoadPost"), { AtStage(Road, TEXT("Checkpoints")), Flagged(TEXT("Mando_RoadAlarm"), true), Flagged(TEXT("Mando_RoadOpen"), true) });
	Map.FightWhile(TEXT("Encounter.Mando.Road"), { AtStage(Road, TEXT("Checkpoints")), Flagged(TEXT("Mando_RoadAlarm")) },
		{ Map.At(TEXT("MandoBlade"), -2850.f, 80.f, 180.f), Map.At(TEXT("MandoGunner"), -2700.f, -160.f, 180.f) },
		{ Map.At(TEXT("MandoLancer"), -2500.f, 0.f, 180.f) });

	Map.Room(TEXT("Generators"), FVector2D(-3850.f, -1650.f), FVector2D(-2450.f, -950.f), 300.f, { { ESide::North, -3600.f, 220.f, 260.f }, { ESide::North, -2700.f, 220.f, 260.f } }, {}, false);
	for (const float X : { -3350.f, -3000.f }) { Map.Box(TEXT("Generator"), FVector(X - 95.f, -1340.f, 0.f), FVector(X + 95.f, -1180.f, 170.f), P.Black); Map.Decor(TEXT("Generator_Light"), FVector(X - 60.f, -1345.f, 110.f), FVector(X + 60.f, -1341.f, 140.f), P.GlowOrange); }
	Map.Lamp(FVector(-3150.f, -1500.f, 260.f), Forge, 9.f, 700.f);
	Map.Watcher(FVector(-3180.f, -1060.f, 0.f), 0.f, FVector2D(560.f, 0.f), FVector2D(-3600.f, -720.f), 0.f, { AtStage(Road, TEXT("Checkpoints")), Flagged(TEXT("Mando_RoadAlarm"), true), Flagged(TEXT("Mando_RoadOpen"), true) });

	Map.Room(TEXT("Behind"), FVector2D(-3000.f, -900.f), FVector2D(-2150.f, 900.f), 380.f, { { ESide::East, 0.f, 300.f, 300.f }, { ESide::South, -2700.f, 220.f, 260.f } }, { ESide::West }, false);
	Map.Box(TEXT("Hut_Wall"), FVector(-2620.f, 420.f, 0.f), FVector(-2590.f, 900.f, 240.f), P.Rust);
	Map.Box(TEXT("Hut_Roof"), FVector(-2640.f, 400.f, 240.f), FVector(-2150.f, 900.f, 262.f), P.Rust);
	Map.Lamp(FVector(-2380.f, 640.f, 215.f), Forge, 6.f, 460.f);
	Map.Prop(TEXT("Prop_Word"), FVector(-2440.f, 884.f, 110.f), FVector(-2300.f, 896.f, 200.f), P.Black, LOCTEXT("Word", "Read the chalk on the wall"), TEXT("MandoRoadHut"), Passing);
	Map.Prop(TEXT("Prop_Lever"), FVector(-2180.f, 560.f, 70.f), FVector(-2160.f, 640.f, 170.f), P.GlowOrange, LOCTEXT("Lever", "Look at the levers"), TEXT("MandoRoadLever"), { AtStage(Road, TEXT("Checkpoints")), Flagged(TEXT("Mando_RoadOpen"), true) });
	Map.DoorForAny(TEXT("Door_Road"), FVector(-2140.f, -150.f, 0.f), FVector(-2110.f, 150.f, 300.f), FVector(0.f, 0.f, -295.f), { Flagged(TEXT("Mando_RoadOpen")) }, { Finished(Road) });

	// --- The bridge ---
	Map.Room(TEXT("Bank"), FVector2D(-2100.f, -600.f), FVector2D(-1500.f, 600.f), 380.f, { { ESide::West, 0.f, 300.f, 300.f } }, { ESide::East }, false);
	Map.Box(TEXT("Bank_Edge"), FVector(-1530.f, -600.f, 0.f), FVector(-1500.f, -170.f, 110.f), P.Metal);
	Map.Box(TEXT("Bank_Edge"), FVector(-1530.f, 170.f, 0.f), FVector(-1500.f, 600.f, 110.f), P.Metal);
	Map.Box(TEXT("Bridge"), FVector(-1500.f, -170.f, -50.f), FVector(-900.f, 170.f, 0.f), P.Rust);
	for (const float Side : { -1.f, 1.f }) { Map.Box(TEXT("Bridge_Rail"), FVector(-1500.f, Side * 160.f - 10.f, 0.f), FVector(-900.f, Side * 160.f + 10.f, 110.f), P.Metal); }
	Map.Box(TEXT("Ravine"), FVector(-1500.f, -2200.f, -1100.f), FVector(-900.f, 2200.f, -1050.f), P.Black);
	for (int32 Pipe = 0; Pipe < 3; ++Pipe) { Map.Box(TEXT("Pipes"), FVector(-1550.f, 230.f + 55.f * Pipe, -140.f), FVector(-850.f, 270.f + 55.f * Pipe, -100.f), P.Bronze); }
	Map.Lamp(FVector(-1750.f, 0.f, 330.f), Dusk, 16.f, 800.f);
	Map.Talker(TEXT("MandoSentry"), FVector2D(-1640.f, 90.f), 180.f, Plate, TEXT("MandoBridgePost"), { AtStage(Road, TEXT("Checkpoints")), Flagged(TEXT("Mando_BridgeAlarm"), true) });
	Map.Prop(TEXT("Prop_Pipes"), FVector(-1590.f, 330.f, 0.f), FVector(-1534.f, 450.f, 60.f), P.Bronze, LOCTEXT("Pipes", "Look over the edge"), TEXT("MandoPipes"), { AtStage(Road, TEXT("Checkpoints")), Flagged(TEXT("Mando_BridgeAlarm"), true), Flagged(TEXT("Mando_BridgeOpen"), true) });
	Map.Marker(TEXT("Mando.UnderBridge"), FVector2D(-700.f, 380.f), -60.f);
	Map.FightWhile(TEXT("Encounter.Mando.Bridge"), { AtStage(Road, TEXT("Checkpoints")), Flagged(TEXT("Mando_BridgeAlarm")) },
		{ Map.At(TEXT("MandoBlade"), -1650.f, 160.f, 180.f), Map.At(TEXT("MandoLancer"), -1350.f, 0.f, 180.f), Map.At(TEXT("MandoGunner"), -1050.f, 0.f, 180.f) },
		{ Map.At(TEXT("MandoBlade"), -1150.f, 50.f, 180.f), Map.At(TEXT("MandoBlade"), -1000.f, -50.f, 180.f) });
	Map.DoorForAny(TEXT("Door_House"), FVector(-890.f, -150.f, 0.f), FVector(-860.f, 150.f, 300.f), FVector(0.f, 0.f, -295.f), { Flagged(TEXT("Mando_BridgeOpen")) }, { Condition(ESpectreConditionType::ObjectiveCompleted, Road, TEXT("BridgeGuards")), Finished(Road) });

	// --- The yard with the beasts. Everything that ever killed one of them stands here, and nothing is said about any of it. ---
	Map.Room(TEXT("Yard"), FVector2D(-850.f, -650.f), FVector2D(0.f, 650.f), 380.f, { { ESide::West, 0.f, 300.f, 300.f }, { ESide::East, 0.f, 260.f, 280.f } }, {}, false);
	Map.Trigger(TEXT("Mando.BridgePassed"), FVector(-800.f, -300.f, 0.f), FVector(-560.f, 600.f, 250.f));
	auto Plinth = [&Map, &P](const FVector2D& At, const TArray<FPart>& Parts, float Yaw)
	{
		Map.Box(TEXT("Beast_Plinth"), FVector(At - FVector2D(75.f, 75.f), 0.f), FVector(At + FVector2D(75.f, 75.f), 60.f), P.Stone);
		Map.Assembly(TEXT("Beast"), FVector(At, 60.f), FRotator(0.f, Yaw, 0.f), Parts, true);
	};
	Plinth(FVector2D(-650.f, -500.f), { { FVector(-20.f, -20.f, 0.f), FVector(20.f, 20.f, 150.f), P.Bronze }, { FVector(-20.f, -20.f, 150.f), FVector(90.f, 20.f, 185.f), P.Bronze }, { FVector(-60.f, -14.f, 0.f), FVector(-20.f, 14.f, 60.f), P.Bronze } }, 60.f);
	Plinth(FVector2D(-400.f, -540.f), { { FVector(-60.f, -22.f, 40.f), FVector(60.f, 22.f, 95.f), P.Bronze }, { FVector(-55.f, -20.f, 0.f), FVector(-35.f, 20.f, 40.f), P.Bronze }, { FVector(35.f, -20.f, 0.f), FVector(55.f, 20.f, 40.f), P.Bronze }, { FVector(60.f, -12.f, 90.f), FVector(105.f, 12.f, 130.f), P.Bronze } }, 90.f);
	// Broad, bent, and with arms that reach the ground.
	auto Heavy = [&P](float Scale) -> TArray<FPart>
	{
		return { { FVector(-45.f, -55.f, 45.f) * Scale, FVector(40.f, 55.f, 130.f) * Scale, P.Bronze }, { FVector(15.f, -34.f, 105.f) * Scale, FVector(75.f, 34.f, 150.f) * Scale, P.Bronze }, { FVector(-10.f, -88.f, 0.f) * Scale, FVector(24.f, -55.f, 115.f) * Scale, P.Bronze },
			{ FVector(-10.f, 55.f, 0.f) * Scale, FVector(24.f, 88.f, 115.f) * Scale, P.Bronze }, { FVector(-45.f, -42.f, 0.f) * Scale, FVector(-10.f, -8.f, 45.f) * Scale, P.Bronze }, { FVector(-45.f, 8.f, 0.f) * Scale, FVector(-10.f, 42.f, 45.f) * Scale, P.Bronze } };
	};
	Plinth(FVector2D(-140.f, -520.f), Heavy(1.05f), 115.f);
	Plinth(FVector2D(-150.f, 520.f), { { FVector(-50.f, -50.f, 0.f), FVector(50.f, 50.f, 26.f), P.Bronze }, { FVector(-34.f, -34.f, 26.f), FVector(34.f, 34.f, 52.f), P.Bronze }, { FVector(20.f, -12.f, 52.f), FVector(60.f, 12.f, 110.f), P.Bronze } }, -120.f);
	Map.Lamps({ FVector2D(-425.f, 0.f) }, 330.f, Dusk, 16.f, 900.f);
	// The forge.
	Map.Box(TEXT("Forge"), FVector(-600.f, 560.f, 0.f), FVector(-440.f, 648.f, 95.f), P.Black);
	Map.Decor(TEXT("Forge_Fire"), FVector(-580.f, 566.f, 95.f), FVector(-460.f, 640.f, 104.f), P.GlowOrange);
	Map.Lamp(FVector(-520.f, 560.f, 190.f), Forge, 12.f, 480.f);
	Map.Talker(TEXT("MandoArmourer"), FVector2D(-420.f, 470.f), -120.f, FLinearColor(0.35f, 0.22f, 0.14f), TEXT("MandoArmourer"));
	for (int32 Pair = 0; Pair < 6; ++Pair) { const float Size = Pair % 3 == 2 ? 0.55f : 1.f; for (const float Foot : { 0.f, 12.f }) { Map.Decor(TEXT("Boots"), FVector(-40.f, 175.f + 42.f * Pair + Foot, 0.f), FVector(-40.f + 28.f * Size, 175.f + 42.f * Pair + Foot + 9.f, 26.f * Size), P.Rust); } }

	// --- The clan house ---
	Map.Room(TEXT("House"), FVector2D(50.f, -500.f), FVector2D(1250.f, 500.f), 360.f, { { ESide::West, 0.f, 260.f, 280.f }, { ESide::East, 0.f, 260.f, 280.f }, { ESide::South, 950.f, 180.f, 240.f } });
	Map.Lamps({ FVector2D(350.f, 0.f), FVector2D(950.f, 0.f) }, 310.f, Forge, 16.f, 800.f);
	const TArray<FSpectreCondition> Searching = { AtStage(Road, TEXT("Compound")) };
	Map.Box(TEXT("House_Table"), FVector(520.f, -110.f, 0.f), FVector(780.f, 110.f, 78.f), P.Black);
	Map.Prop(TEXT("Prop_Orders"), FVector(540.f, -90.f, 78.f), FVector(645.f, 90.f, 86.f), P.Glow, LOCTEXT("Orders", "Look at the map table"), TEXT("MandoOrders"), { AtStage(Road, TEXT("Compound")), Flagged(TEXT("Mando_OrdersRead"), true) });
	Map.Prop(TEXT("Prop_Network"), FVector(655.f, -90.f, 78.f), FVector(760.f, 90.f, 86.f), P.GlowWhite, LOCTEXT("Network", "Lay it all out on the table"), TEXT("MandoNetwork"), { AtStage(Hand, TEXT("Table")) });
	Map.Box(TEXT("House_Desk"), FVector(300.f, 420.f, 0.f), FVector(480.f, 498.f, 78.f), P.Rust);
	Map.Prop(TEXT("Prop_Book"), FVector(350.f, 430.f, 78.f), FVector(410.f, 480.f, 86.f), P.Cloth, LOCTEXT("Book", "Open the account book"), TEXT("MandoPay"), { AtStage(Road, TEXT("Compound")), Flagged(TEXT("Mando_PayRead"), true) });
	for (int32 Seat = 0; Seat < 5; ++Seat) { Map.Box(TEXT("House_Bench"), FVector(120.f + 210.f * Seat, -495.f, 0.f), FVector(270.f + 210.f * Seat, -455.f, 45.f), P.Cloth); if (Seat == 2) { break; } }
	Map.Room(TEXT("Signals"), FVector2D(750.f, -950.f), FVector2D(1150.f, -550.f), 260.f, { { ESide::North, 950.f, 180.f, 240.f } });
	Map.Lamp(FVector(950.f, -750.f, 225.f), Dusk, 5.f, 420.f);
	Map.Box(TEXT("Signals_Shelf"), FVector(800.f, -945.f, 0.f), FVector(1100.f, -890.f, 95.f), P.Metal);
	Map.Prop(TEXT("Prop_Tapes"), FVector(880.f, -935.f, 95.f), FVector(1020.f, -900.f, 130.f), P.Glow, LOCTEXT("Tapes", "Play the newest recording"), TEXT("MandoTapes"), { AtStage(Road, TEXT("Compound")), Flagged(TEXT("Mando_TapesRead"), true) });
	Map.Door(TEXT("Door_Ring"), FVector(1260.f, -130.f, 0.f), FVector(1290.f, 130.f, 280.f), FVector(0.f, 0.f, -275.f), { Condition(ESpectreConditionType::QuestCompleted, Road) });

	// --- The ring ---
	Map.Room(TEXT("Ring"), FVector2D(1300.f, -650.f), FVector2D(2600.f, 650.f), 380.f, { { ESide::West, 0.f, 260.f, 280.f } }, {}, false);
	Map.Column(TEXT("Ring_Sand"), FVector2D(1950.f, 0.f), 1080.f, 0.f, 3.f, P.Cloth);
	Map.Lamps({ FVector2D(1650.f, -450.f), FVector2D(2250.f, 450.f) }, 330.f, Forge, 20.f, 1000.f);
	Map.Crowd(TEXT("MandoSentry"), { FVector(1420.f, 590.f, -90.f), FVector(1620.f, 605.f, -85.f), FVector(2280.f, 600.f, -100.f), FVector(1500.f, -600.f, 80.f), FVector(2400.f, -590.f, 110.f) }, Plate);
	Map.Npc(TEXT("Kadr"), FVector2D(2150.f, 0.f), 180.f, FLinearColor(0.16f, 0.2f, 0.24f), { AtStage(Second, TEXT("Ring")), Flagged(TEXT("Kadr_Met"), true) }, {});
	Map.Scene(TEXT("KadrRing"), { AtStage(Second, TEXT("Ring")), Flagged(TEXT("Kadr_Met"), true) }, FBox(FVector(1500.f, -500.f, 0.f), FVector(2500.f, 500.f, 300.f)));
	Map.FightWhile(TEXT("Encounter.Mando.Kadr"), { AtStage(Second, TEXT("Ring")), Flagged(TEXT("Kadr_Met")) }, { Map.At(TEXT("KadrRival"), 2250.f, 0.f, 180.f) });
	Map.Talker(TEXT("Kadr"), FVector2D(2000.f, 60.f), 180.f, FLinearColor(0.16f, 0.2f, 0.24f), TEXT("KadrFate"), { AtStage(Second, TEXT("Fate")) });

	const FSpectreCondition KadrLives = Condition(ESpectreConditionType::CharacterAlive, TEXT("Kadr"));
	Map.Npc(TEXT("Kadr"), FVector2D(2150.f, 0.f), 180.f, FLinearColor(0.16f, 0.2f, 0.24f), { AtStage(TEXT("B4_NoLooseEnds"), TEXT("Targets")), KadrLives }, {
		{ { Flagged(TEXT("Loose_KadrMet"), true) }, TEXT("LooseKadr") }, { { Flagged(TEXT("Loose_KadrBeaten")) }, TEXT("LooseKadrEnd") } });
	Map.LooseEnd(TEXT("Kadr"), { Map.At(TEXT("KadrRival"), 2150.f, 0.f, 180.f), Map.If(Flagged(TEXT("Loose_KadrQuiet"), true), Map.At(TEXT("MandoBlade"), 2450.f, 350.f, 180.f)) });
	// Whoever comes back this way does not want to walk to the landing field again.
	Map.Prop(TEXT("Prop_Terminal"), FVector(2530.f, -130.f, 0.f), FVector(2590.f, -70.f, 130.f), P.Black, LOCTEXT("Leave", "Call the ship"), TEXT("TravelTerminal"), { Finished(Hand) });

	Map.Prop(TEXT("Prop_Leave"), FVector(-60.f, -330.f, 60.f), FVector(-10.f, -190.f, 160.f), P.GlowGreen, LOCTEXT("Leave", "Call the ship"), TEXT("MandoExit"), { AtStage(Hand, TEXT("Leave")) });
	return Map.Save();
}

#undef LOCTEXT_NAMESPACE
