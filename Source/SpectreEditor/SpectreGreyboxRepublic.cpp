// Star Wars: The Spectre - greybox levels for the Jedi's last chapter: the dam at Orval, and the Temple's front door (GDD 10.1).

#include "SpectreGreyboxRooms.h"

#define LOCTEXT_NAMESPACE "SpectreGreyboxRepublic"

/** A shore, a control room with two levers, and a gallery below the water. */
bool SpectreGreybox::BuildOrvalDam(const FPalette& P)
{
	const FName Chair(TEXT("M10_1_EmptyChair"));
	const FLinearColor Cold(0.55f, 0.7f, 1.f);
	const FLinearColor Warm(1.f, 0.7f, 0.4f);
	const FLinearColor Soldier(0.42f, 0.42f, 0.36f);
	FRoomMap Map(TEXT("/Game/Levels/Republic/L_OrvalDam"), P);
	Map.Daylight(FRotator(-26.f, 40.f, 0.f));
	Map.Start(FVector2D(-3300.f, 0.f), 0.f);
	Map.Navigation(FVector(-3500.f, -1300.f, -50.f), FVector(1100.f, 4300.f, 300.f));
	Map.Party();

	// --- The shore ---
	Map.Room(TEXT("Shore"), FVector2D(-3450.f, -1200.f), FVector2D(-650.f, 1200.f), 520.f, { { ESide::East, 0.f, 320.f, 320.f } }, {}, false);
	Map.Box(TEXT("Dam_Face"), FVector(-600.f, -5200.f, -300.f), FVector(-250.f, -900.f, 1500.f), P.Stone);
	Map.Box(TEXT("Dam_Face"), FVector(-600.f, 1300.f, -300.f), FVector(-250.f, 2200.f, 1500.f), P.Stone);
	Map.Box(TEXT("Dam_Crown"), FVector(-590.f, -900.f, 560.f), FVector(-250.f, 1300.f, 1500.f), P.Stone);
	for (int32 Rib = 0; Rib < 6; ++Rib) { Map.Decor(TEXT("Dam_Rib"), FVector(-660.f, -1050.f + 400.f * Rib, 560.f), FVector(-590.f, -970.f + 400.f * Rib, 1500.f), P.DarkStone); }
	const FVector2D Rocks[] = { { -2750.f, 420.f }, { -2500.f, -380.f }, { -2050.f, 120.f }, { -1750.f, 700.f }, { -1650.f, -640.f }, { -1250.f, 300.f }, { -1150.f, -260.f } };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Rocks); ++Index) { Map.Box(TEXT("Shore_Rock"), FVector(Rocks[Index] - FVector2D(70.f, 110.f), 0.f), FVector(Rocks[Index] + FVector2D(70.f, 110.f), 105.f + 20.f * (Index % 3)), P.DarkStone); }
	Map.Ship(TEXT("Transport"), FVector2D(-3150.f, 850.f), 360.f, P.Metal, 160.f);
	Map.Lamps({ FVector2D(-2400.f, 900.f), FVector2D(-1100.f, -900.f) }, 420.f, Warm, 22.f, 1200.f);
	Map.Talker(TEXT("RepublicCaptain"), FVector2D(-3050.f, 180.f), 180.f, Soldier, TEXT("DamCaptain"), { AtStage(Chair, TEXT("Shore")) });
	Map.Fight(TEXT("Encounter.Dam.Shore"), AtStage(Chair, TEXT("Shore")),
		{ Map.At(TEXT("RepublicTrooperAlly"), -2900.f, 260.f, 0.f), Map.At(TEXT("RepublicTrooperAlly"), -2900.f, -260.f, 0.f),
			Map.At(TEXT("SithTrooper"), -1500.f, 260.f, 180.f), Map.At(TEXT("SithTrooper"), -1450.f, -300.f, 180.f), Map.At(TEXT("SithWarrior"), -1300.f, 0.f, 180.f) },
		{ Map.At(TEXT("SithTrooper"), -850.f, 160.f, 180.f), Map.At(TEXT("SithWarrior"), -800.f, 60.f, 180.f), Map.At(TEXT("SithInitiate"), -800.f, -60.f, 180.f) });
	Map.Fight(TEXT("Encounter.Dam.Commander"), AtStage(Chair, TEXT("Commander")), { Map.At(TEXT("DamCommander"), -1500.f, 0.f, 0.f), Map.At(TEXT("SithTrooper"), -1900.f, 420.f, 0.f), Map.At(TEXT("SithTrooper"), -1900.f, -420.f, 0.f) });
	Map.Prop(TEXT("Prop_Leave"), FVector(-3440.f, 380.f, 0.f), FVector(-3400.f, 520.f, 220.f), P.GlowGreen, LOCTEXT("Leave", "Board the transport"), TEXT("DamExit"), { StageDone(Chair, TEXT("Decision")), AtStage(Chair, TEXT("Gallery"), true), AtStage(Chair, TEXT("Commander"), true) });

	// --- The control room ---
	Map.Room(TEXT("Control"), FVector2D(-600.f, -600.f), FVector2D(500.f, 600.f), 360.f, { { ESide::West, 0.f, 320.f, 320.f } });
	Map.Door(TEXT("Door_Control"), FVector(-640.f, -160.f, 0.f), FVector(-610.f, 160.f, 320.f), FVector(0.f, 0.f, -315.f), { StageDone(Chair, TEXT("Shore")) });
	Map.Lamps({ FVector2D(-300.f, 0.f), FVector2D(250.f, 0.f) }, 320.f, Cold, 13.f, 760.f);
	Map.Box(TEXT("Control_Desk"), FVector(300.f, -320.f, 0.f), FVector(420.f, 320.f, 90.f), P.Black);
	Map.Prop(TEXT("Prop_Levers"), FVector(320.f, -70.f, 90.f), FVector(380.f, 70.f, 165.f), P.GlowRed, LOCTEXT("Levers", "Look at the two levers"), TEXT("DamLevers"), { StageDone(Chair, TEXT("Shore")) });
	Map.Decor(TEXT("Control_Window"), FVector(494.f, -420.f, 130.f), FVector(500.f, 420.f, 300.f), P.Glass);
	for (int32 Dial = 0; Dial < 5; ++Dial) { Map.Decor(TEXT("Control_Dial"), FVector(330.f, -300.f + 45.f * Dial, 90.f), FVector(350.f, -270.f + 45.f * Dial, 118.f), Dial % 2 ? P.Glow : P.GlowOrange); }

	// --- The lowest floor ---
	const TArray<FSpectreCondition> Below = { AtStage(Chair, TEXT("Gallery")) };
	Map.Lift(TEXT("Prop_LiftDown"), FVector(-100.f, 560.f, 0.f), FVector(60.f, 598.f, 230.f), P.Bronze, LOCTEXT("Down", "Take the stairs down"), TEXT("Dam.ToGallery"), Below);
	Map.Marker(TEXT("Dam.ToGallery"), FVector2D(-450.f, 3300.f), 0.f);
	Map.Room(TEXT("Gallery"), FVector2D(-600.f, 2900.f), FVector2D(1000.f, 3700.f), 300.f, { { ESide::North, 700.f, 260.f, 260.f } });
	Map.Lamps({ FVector2D(-250.f, 3300.f), FVector2D(300.f, 3300.f), FVector2D(800.f, 3300.f) }, 265.f, Cold, 9.f, 640.f);
	for (const float X : { -120.f, 260.f, 620.f }) { Map.Column(TEXT("Gallery_Pillar"), FVector2D(X, 3300.f + (X > 200.f && X < 300.f ? 170.f : -120.f)), 90.f, 0.f, 300.f, P.Stone); }
	Map.Box(TEXT("Gallery_Pipe"), FVector(-600.f, 3620.f, 190.f), FVector(540.f, 3680.f, 250.f), P.Bronze);
	Map.Fight(TEXT("Encounter.Dam.Gallery"), AtStage(Chair, TEXT("Gallery")),
		{ Map.At(TEXT("SithTrooper"), 350.f, 3050.f, 180.f), Map.At(TEXT("SithInitiate"), 250.f, 3500.f, 180.f), Map.At(TEXT("SithWarrior"), 500.f, 3300.f, 180.f) },
		{ Map.At(TEXT("SithInitiate"), 900.f, 3100.f, 180.f), Map.At(TEXT("SithTrooper"), 900.f, 3450.f, 180.f) });
	Map.Lift(TEXT("Prop_LiftUp"), FVector(-590.f, 3230.f, 0.f), FVector(-560.f, 3370.f, 230.f), P.Bronze, LOCTEXT("Up", "Go back up"), TEXT("Dam.ToControl"), { AtStage(Chair, TEXT("Gallery"), true) });
	Map.Marker(TEXT("Dam.ToControl"), FVector2D(-20.f, 380.f), -90.f);
	// The cells, and those who were in them.
	const TArray<FSpectreCondition> Freed = { StageDone(Chair, TEXT("Gallery")) };
	Map.Room(TEXT("Cells"), FVector2D(400.f, 3750.f), FVector2D(1000.f, 4200.f), 260.f, { { ESide::South, 700.f, 260.f, 260.f } });
	Map.Door(TEXT("Door_Cells"), FVector(570.f, 3710.f, 0.f), FVector(830.f, 3740.f, 260.f), FVector(0.f, 0.f, -255.f), Freed);
	Map.Lamp(FVector(700.f, 3980.f, 225.f), Warm, 6.f, 460.f);
	Map.Crowd(TEXT("Prisoner"), { FVector(480.f, 4050.f, -60.f), FVector(600.f, 4120.f, -90.f), FVector(760.f, 4080.f, -100.f), FVector(900.f, 4120.f, -120.f) }, FLinearColor(0.35f, 0.33f, 0.3f));
	Map.Talker(TEXT("RepublicCaptain"), FVector2D(300.f, 3420.f), 200.f, Soldier, TEXT("DamGallery"), Freed);
	return Map.Save();
}

/** The front of the Temple: steps, a hall, a court for practice and a round room at the top. */
bool SpectreGreybox::BuildTempleHalls(const FPalette& P)
{
	const FName Chair(TEXT("M10_1_EmptyChair"));
	const FName Siege(TEXT("M10_1s_RepublicRestored"));
	const FLinearColor Sun(1.f, 0.86f, 0.66f);
	const FLinearColor Robe(0.4f, 0.33f, 0.24f);
	const FLinearColor Officer(0.18f, 0.24f, 0.36f);
	const FLinearColor RhyneColour(0.55f, 0.5f, 0.42f);
	FRoomMap Map(TEXT("/Game/Levels/Coruscant/L_TempleHalls"), P);
	Map.Daylight(FRotator(-24.f, 152.f, 0.f));
	Map.Start(FVector2D(-2650.f, 0.f), 0.f);
	Map.Navigation(FVector(-2900.f, -1300.f, -50.f), FVector(4000.f, 950.f, 300.f));
	Map.Party();

	// --- The steps ---
	Map.Room(TEXT("Steps"), FVector2D(-2850.f, -800.f), FVector2D(-1100.f, 800.f), 90.f, {}, { ESide::East }, false);
	Map.Box(TEXT("Front"), FVector(-1100.f, -1700.f, 0.f), FVector(-1050.f, -170.f, 1100.f), P.Stone);
	Map.Box(TEXT("Front"), FVector(-1100.f, 170.f, 0.f), FVector(-1050.f, 1700.f, 1100.f), P.Stone);
	Map.Box(TEXT("Front"), FVector(-1100.f, -170.f, 420.f), FVector(-1050.f, 170.f, 1100.f), P.Stone);
	for (const float Side : { -1.f, 1.f }) { Map.Column(TEXT("Front_Column"), FVector2D(-1260.f, Side * 420.f), 170.f, 0.f, 1100.f, P.Stone); Map.Column(TEXT("Front_Column"), FVector2D(-1260.f, Side * 720.f), 170.f, 0.f, 1100.f, P.Stone); }
	for (const FVector2D& Block : { FVector2D(-2150.f, 360.f), FVector2D(-1950.f, -340.f), FVector2D(-1650.f, 120.f) }) { Map.Box(TEXT("Steps_Planter"), FVector(Block - FVector2D(70.f, 120.f), 0.f), FVector(Block + FVector2D(70.f, 120.f), 100.f), P.DarkStone); }
	for (int32 Tower = 0; Tower < 9; ++Tower) { Map.Box(TEXT("City"), FVector(-6200.f - 500.f * (Tower % 3), -5200.f + 1200.f * Tower, -3000.f), FVector(-5500.f - 500.f * (Tower % 3), -4500.f + 1200.f * Tower, 400.f + 420.f * ((Tower * 4) % 5)), P.Metal); }
	Map.Terminal(FVector2D(-2790.f, -700.f), 0.f, TEXT("TravelTerminal"));
	const FSpectreCondition HasWarrant = Condition(ESpectreConditionType::QuestActive, Siege);
	Map.Npc(TEXT("SenateOfficer"), FVector2D(-2350.f, 60.f), 180.f, Officer, { AtStage(Siege, TEXT("Steps")) }, { { { Flagged(TEXT("Siege_WarrantRead"), true) }, TEXT("SiegeOfficer") } });
	Map.FightWhile(TEXT("Encounter.Siege.Steps"), { AtStage(Siege, TEXT("Steps")), Flagged(TEXT("Siege_WarrantRead")) },
		{ Map.At(TEXT("SenateOfficerAlly"), -2300.f, 260.f, 0.f), Map.At(TEXT("SenateOfficerAlly"), -2300.f, -260.f, 0.f), Map.At(TEXT("TempleGuard"), -1450.f, 130.f, 180.f), Map.At(TEXT("TempleGuard"), -1450.f, -160.f, 180.f), Map.At(TEXT("JediKnight"), -1300.f, 0.f, 180.f) },
		{ Map.At(TEXT("JediKnight"), -1200.f, 90.f, 180.f), Map.At(TEXT("TempleGuard"), -1200.f, -90.f, 180.f) });
	Map.DoorForAny(TEXT("Door_Front"), FVector(-1090.f, -170.f, 0.f), FVector(-1060.f, 170.f, 420.f), FVector(0.f, 0.f, -415.f), { StageDone(Siege, TEXT("Steps")) }, { StageDone(Chair, TEXT("Decision")) });

	// --- The great hall ---
	Map.Room(TEXT("Hall"), FVector2D(-1050.f, -750.f), FVector2D(950.f, 750.f), 620.f, { { ESide::East, 0.f, 300.f, 340.f }, { ESide::South, 600.f, 240.f, 280.f } }, { ESide::West });
	for (const float X : { -650.f, -150.f, 350.f }) { for (const float Side : { -1.f, 1.f }) { Map.Column(TEXT("Hall_Pillar"), FVector2D(X, Side * 430.f), 130.f, 0.f, 620.f, P.Stone); } }
	Map.Lamps({ FVector2D(-650.f, 0.f), FVector2D(-50.f, 0.f), FVector2D(550.f, 0.f) }, 540.f, Sun, 34.f, 1200.f);
	Map.Box(TEXT("Hall_Carpet"), FVector(-1050.f, -90.f, 0.f), FVector(950.f, 90.f, 2.f), P.Cloth);
	Map.Talker(TEXT("Selan"), FVector2D(150.f, 60.f), 180.f, FLinearColor(0.3f, 0.3f, 0.36f), TEXT("HallSelan"), { AtStage(Chair, TEXT("Officer")) });
	Map.Fight(TEXT("Encounter.Chair.Selan"), AtStage(Chair, TEXT("Duel")), { Map.At(TEXT("SelanDuel"), 250.f, 0.f, 180.f) });
	Map.Talker(TEXT("Selan"), FVector2D(280.f, -330.f), 120.f, FLinearColor(0.3f, 0.3f, 0.36f), TEXT("HallSelanJudged"), { AtStage(Chair, TEXT("Judge")) });
	for (const float X : { -820.f, -700.f }) { Map.Npc(TEXT("JuniorPadawan"), FVector2D(X, 620.f), -70.f, Robe, { StageDone(Chair, TEXT("Decision")) }, {}); }
	Map.Fight(TEXT("Encounter.Siege.Hall"), AtStage(Siege, TEXT("Hall")),
		{ Map.At(TEXT("SenateOfficerAlly"), -900.f, 220.f, 0.f), Map.At(TEXT("SenateOfficerAlly"), -900.f, -220.f, 0.f), Map.At(TEXT("JediKnight"), 100.f, 160.f, 180.f), Map.At(TEXT("TempleGuard"), 200.f, -160.f, 180.f), Map.At(TEXT("TempleGuard"), 300.f, 60.f, 180.f) },
		{ Map.At(TEXT("JediKnight"), 820.f, 200.f, 180.f), Map.At(TEXT("JediKnight"), 820.f, -200.f, 180.f) });

	// --- The dormitory stairs, and the wall that was built there ---
	Map.Room(TEXT("Stairs"), FVector2D(250.f, -1250.f), FVector2D(950.f, -800.f), 300.f, { { ESide::North, 600.f, 240.f, 280.f } });
	Map.Lamp(FVector(600.f, -1000.f, 265.f), Sun, 7.f, 520.f);
	const TArray<FSpectreCondition> Barricaded = { Flagged(TEXT("Siege_PadawansOut"), true), HasWarrant };
	for (int32 Bed = 0; Bed < 5; ++Bed) { Map.Scenery(TEXT("Barricade_Bed"), FVector(270.f + 134.f * Bed, -1190.f, 40.f * (Bed % 2)), FVector(395.f + 134.f * Bed, -1120.f, 95.f + 40.f * (Bed % 2)), Bed % 2 ? P.Cloth : P.Rust, Barricaded); }
	Map.Talker(TEXT("JuniorPadawan"), FVector2D(600.f, -1080.f), 90.f, Robe, TEXT("SiegeChildren"), Barricaded);

	// --- The practice court ---
	const FSpectreCondition Voting = AtStage(Chair, TEXT("Masters"));
	Map.Room(TEXT("Court"), FVector2D(1000.f, -650.f), FVector2D(2300.f, 650.f), 420.f, { { ESide::West, 0.f, 300.f, 340.f }, { ESide::East, 0.f, 260.f, 320.f } }, {}, false);
	Map.DoorForAny(TEXT("Door_Court"), FVector(960.f, -150.f, 0.f), FVector(990.f, 150.f, 340.f), FVector(0.f, 0.f, -335.f), { StageDone(Siege, TEXT("Young")) }, { StageDone(Chair, TEXT("Judge")) });
	Map.Column(TEXT("Court_Ring"), FVector2D(1650.f, 0.f), 900.f, 0.f, 3.f, P.Bronze);
	Map.Lamps({ FVector2D(1300.f, 0.f), FVector2D(2000.f, 0.f) }, 370.f, Sun, 22.f, 1000.f);
	for (const float Y : { -600.f, 560.f }) { Map.Box(TEXT("Court_Bench"), FVector(1300.f, Y, 0.f), FVector(2000.f, Y + 45.f, 46.f), P.Rust); }
	Map.Talker(TEXT("Bren"), FVector2D(1450.f, -480.f), 90.f, FLinearColor(0.3f, 0.28f, 0.24f), TEXT("MasterBren"), { Voting });
	Map.Talker(TEXT("Dane"), FVector2D(1900.f, 460.f), -90.f, FLinearColor(0.26f, 0.22f, 0.2f), TEXT("MasterDane"), { Voting });
	Map.Fight(TEXT("Encounter.Siege.Selan"), AtStage(Siege, TEXT("Selan")), { Map.At(TEXT("SelanDuel"), 2050.f, 0.f, 180.f), Map.At(TEXT("TempleGuard"), 1950.f, 380.f, 180.f), Map.At(TEXT("SenateOfficerAlly"), 1150.f, 260.f, 0.f) });

	// --- The Council chamber ---
	Map.Room(TEXT("Chamber"), FVector2D(2350.f, -850.f), FVector2D(3900.f, 850.f), 620.f, { { ESide::West, 0.f, 260.f, 320.f } });
	Map.DoorForAny(TEXT("Door_Chamber"), FVector(2310.f, -130.f, 0.f), FVector(2340.f, 130.f, 320.f), FVector(0.f, 0.f, -315.f), { StageDone(Siege, TEXT("Selan")) }, { StageDone(Chair, TEXT("Judge")) });
	Map.Column(TEXT("Chamber_Ring"), FVector2D(3100.f, 0.f), 1150.f, 0.f, 4.f, P.Bronze);
	Map.Lamp(FVector(3100.f, 0.f, 560.f), Sun, 60.f, 1700.f);
	Map.Decor(TEXT("Chamber_Window"), FVector(3893.f, -600.f, 120.f), FVector(3899.f, 600.f, 480.f), P.Glass);
	for (int32 Seat = 0; Seat < 9; ++Seat)
	{
		const float Angle = FMath::DegreesToRadians(-112.f + 28.f * Seat);
		Map.Column(TEXT("Seat"), FVector2D(3100.f, 0.f) + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * 690.f, 100.f, 0.f, Seat == 4 ? 34.f : 46.f, Seat == 4 ? P.Bronze : P.DarkStone);
	}
	Map.Talker(TEXT("Toll"), FVector2D(2620.f, 520.f), -60.f, FLinearColor(0.34f, 0.28f, 0.36f), TEXT("MasterToll"), { Voting });
	Map.Talker(TEXT("CouncilMaster"), FVector2D(3560.f, 120.f), 180.f, Robe, TEXT("ChairSeat"), { AtStage(Chair, TEXT("Seat")) });
	for (const FVector& Sitting : { FVector(3350.f, 500.f, -120.f), FVector(3350.f, -500.f, 120.f), FVector(3000.f, 620.f, -90.f) }) { Map.Npc(TEXT("CouncilMaster"), FVector2D(Sitting.X, Sitting.Y), Sitting.Z, Robe, { StageDone(Chair, TEXT("Judge")) }, {}); }
	Map.Talker(TEXT("Rhyne"), FVector2D(3600.f, 0.f), 180.f, RhyneColour, TEXT("SiegeRhyne"), { AtStage(Siege, TEXT("Chamber")) });
	Map.Fight(TEXT("Encounter.Siege.Rhyne"), AtStage(Siege, TEXT("Rhyne")), { Map.At(TEXT("RhyneSiege"), 3450.f, 0.f, 180.f) });
	Map.Talker(TEXT("Rhyne"), FVector2D(3720.f, 60.f), 180.f, RhyneColour, TEXT("SiegeRhyneFallen"), { AtStage(Siege, TEXT("Fallen")) });
	Map.Talker(TEXT("Elira"), FVector2D(2750.f, 0.f), 0.f, FLinearColor(0.5f, 0.18f, 0.2f), TEXT("SiegeThorne"), { AtStage(Siege, TEXT("After")) });
	return Map.Save();
}

#undef LOCTEXT_NAMESPACE
