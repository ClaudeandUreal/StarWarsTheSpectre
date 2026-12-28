// Star Wars: The Spectre - greybox levels for the battle of Korriban, which the player sees from one of its two sides (GDD 8.3).

#include "SpectreGreyboxRooms.h"
#include "Story/SpectreGameplayTags.h"

#define LOCTEXT_NAMESPACE "SpectreGreyboxWar"

/** A landing field, a gate the height of a ship, the academy's court, and the narrow pass to the tombs behind it. */
bool SpectreGreybox::BuildKorribanValley(const FPalette& Base, bool bDefended)
{
	FPalette P = Base;
	P.Stone = Base.Rust;
	const FName Attack(TEXT("M8_3a_RedValley"));
	const FName Defence(TEXT("M8_3b_OtherSideOfTheWall"));
	const FLinearColor Torch(1.f, 0.35f, 0.12f);
	const FLinearColor Cold(0.4f, 0.6f, 1.f);
	const FLinearColor Robe(0.12f, 0.04f, 0.05f);
	const FLinearColor Jedi(0.4f, 0.33f, 0.24f);

	FRoomMap Map(bDefended ? TEXT("/Game/Levels/Korriban/L_KorribanDefence") : TEXT("/Game/Levels/Korriban/L_KorribanWar"), P);
	Map.Daylight(FRotator(bDefended ? -9.f : -22.f, bDefended ? 170.f : 128.f, 0.f));
	Map.Start(bDefended ? FVector2D(620.f, -420.f) : FVector2D(-6350.f, 0.f), bDefended ? 180.f : 0.f);
	Map.Navigation(FVector(-6700.f, -1700.f, -50.f), FVector(2700.f, 1700.f, 300.f));
	Map.Party();

	// --- The field ---
	Map.Room(TEXT("Field"), FVector2D(-6700.f, -1600.f), FVector2D(-1500.f, 1600.f), 640.f, { { ESide::East, 0.f, 620.f, 520.f } }, {}, false);
	for (int32 Cliff = 0; Cliff < 7; ++Cliff)
	{
		for (const float Side : { -1.f, 1.f })
		{
			const float X = -7400.f + 1500.f * Cliff;
			const float Height = 900.f + 260.f * ((Cliff * 3 + (Side > 0.f ? 1 : 2)) % 4);
			Map.Box(TEXT("Cliff"), FVector(X, Side > 0.f ? 1900.f + 150.f * (Cliff % 2) : -3200.f, -400.f), FVector(X + 1650.f, Side > 0.f ? 3200.f : -1900.f - 150.f * (Cliff % 2), Height), P.Stone);
		}
	}
	const FVector2D Rocks[] = { { -5600.f, 420.f }, { -5250.f, -520.f }, { -4700.f, 180.f }, { -4300.f, -820.f }, { -3850.f, 520.f }, { -3400.f, -260.f }, { -2850.f, 640.f }, { -2650.f, -620.f } };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Rocks); ++Index) { Map.Box(TEXT("Rock"), FVector(Rocks[Index].X - 70.f, Rocks[Index].Y - 90.f - 20.f * (Index % 3), 0.f), FVector(Rocks[Index].X + 70.f, Rocks[Index].Y + 90.f, 100.f + 30.f * (Index % 3)), P.DarkStone); }
	// The first transport came down on its side.
	Map.Assembly(TEXT("Wreck"), FVector(-5500.f, 1050.f, 60.f), FRotator(0.f, -28.f, 24.f), {
		{ FVector(-520.f, -170.f, 0.f), FVector(420.f, 170.f, 320.f), P.Hull }, { FVector(420.f, -110.f, 30.f), FVector(600.f, 110.f, 240.f), P.Black }, { FVector(-540.f, -420.f, 60.f), FVector(-160.f, -170.f, 100.f), P.Metal } }, true);
	Map.Lamp(FVector(-5400.f, 820.f, 220.f), Torch, 30.f, 900.f);
	Map.Ship(TEXT("Lander"), FVector2D(-6480.f, -900.f), 380.f, bDefended ? P.Hull : P.Metal, 20.f);

	// Two guns that can see the sky. On both sides of the story they were there first.
	const FVector2D Guns[] = { { -3700.f, 1330.f }, { -3150.f, -1330.f } };
	for (int32 Index = 0; Index < 2; ++Index)
	{
		const FVector2D Gun = Guns[Index];
		Map.Column(TEXT("Gun_Base"), Gun, 330.f, 0.f, 120.f, P.Black);
		Map.Assembly(TEXT("Gun_Barrels"), FVector(Gun, 190.f), FRotator(38.f, 180.f, 0.f), { { FVector(-90.f, -80.f, -60.f), FVector(90.f, 80.f, 60.f), P.Metal }, { FVector(90.f, -60.f, -14.f), FVector(520.f, -32.f, 14.f), P.Black }, { FVector(90.f, 32.f, -14.f), FVector(520.f, 60.f, 14.f), P.Black } });
		Map.Lamp(FVector(Gun.X - 200.f, Gun.Y - FMath::Sign(Gun.Y) * 260.f, 170.f), Torch, 14.f, 600.f);
		if (!bDefended)
		{
			// The northern one has a crew, who have to be dealt with first.
			TArray<FSpectreCondition> When = { AtStage(Attack, TEXT("Guns")) };
			if (Index == 0) { When.Add(Condition(ESpectreConditionType::ObjectiveCompleted, Attack, TEXT("Crew"))); }
			const float Front = Gun.Y - FMath::Sign(Gun.Y) * 172.f;
			Map.Clue(TEXT("Prop_Charge"), FVector(Gun.X - 40.f, FMath::Min(Front, Front - FMath::Sign(Gun.Y) * 24.f), 40.f), FVector(Gun.X + 40.f, FMath::Max(Front, Front - FMath::Sign(Gun.Y) * 24.f), 90.f), P.GlowOrange, LOCTEXT("Charge", "Put a charge on the gun"), TEXT("War.GunCharged"), When);
		}
	}

	// --- The gate, and the court behind it ---
	Map.Room(TEXT("Court"), FVector2D(-1450.f, -900.f), FVector2D(900.f, 900.f), 640.f, { { ESide::East, 0.f, 380.f, 420.f }, { ESide::South, -300.f, 240.f, 290.f } }, { ESide::West }, false);
	Map.Box(TEXT("Gate_Tower"), FVector(-1620.f, -520.f, 0.f), FVector(-1400.f, -320.f, 1050.f), P.DarkStone);
	Map.Box(TEXT("Gate_Tower"), FVector(-1620.f, 320.f, 0.f), FVector(-1400.f, 520.f, 1050.f), P.DarkStone);
	if (!bDefended) { Map.Door(TEXT("Door_Gate"), FVector(-1490.f, -310.f, 0.f), FVector(-1460.f, 310.f, 520.f), FVector(0.f, 0.f, -515.f), { Flagged(TEXT("War_GateBreached")) }); }
	for (const float X : { -900.f, 480.f })
	{
		for (const float Y : { -700.f, 700.f })
		{
			Map.Box(TEXT("Statue_Base"), FVector(X - 100.f, Y - 100.f, 0.f), FVector(X + 100.f, Y + 100.f, 120.f), P.DarkStone);
			Map.Box(TEXT("Statue_Robe"), FVector(X - 70.f, Y - 70.f, 120.f), FVector(X + 70.f, Y + 70.f, 820.f), P.DarkStone);
			Map.Box(TEXT("Statue_Hood"), FVector(X - 46.f, Y - 46.f, 820.f), FVector(X + 46.f, Y + 46.f, 950.f), P.Black);
			Map.Lamp(FVector(X, Y - FMath::Sign(Y) * 160.f, 210.f), Torch, 16.f, 700.f);
		}
	}
	Map.Column(TEXT("Court_Circle"), FVector2D(-200.f, 0.f), 700.f, 0.f, 3.f, P.Black);

	// --- The power cells below ---
	Map.Room(TEXT("Cells"), FVector2D(-900.f, -1900.f), FVector2D(300.f, -950.f), 380.f, {}, { ESide::North });
	Map.Lamps({ FVector2D(-300.f, -1200.f), FVector2D(-300.f, -1700.f) }, 340.f, Cold, 9.f, 700.f);
	for (const float X : { -620.f, 20.f }) { Map.Column(TEXT("Cells_Pillar"), FVector2D(X, -1400.f), 90.f, 0.f, 380.f, P.DarkStone); }

	// --- The pass ---
	Map.Room(TEXT("Pass"), FVector2D(950.f, -260.f), FVector2D(2600.f, 260.f), 760.f, {}, { ESide::West }, false);
	Map.Box(TEXT("Pass_Header"), FVector(900.f, -310.f, 640.f), FVector(950.f, 310.f, 760.f), P.Stone);
	Map.Lamps({ FVector2D(1300.f, 0.f), FVector2D(1900.f, 0.f), FVector2D(2400.f, 0.f) }, 420.f, Torch, 14.f, 700.f);
	Map.Box(TEXT("Pass_Tomb"), FVector(2560.f, -160.f, 0.f), FVector(2599.f, 160.f, 520.f), P.Black);

	if (!bDefended)
	{
		const FSpectreCondition Allied = FlagCondition(SpectreTags::SenateAlliance_Active);
		const FSpectreCondition NotAllied = FlagCondition(SpectreTags::SenateAlliance_Active, true);
		Map.Trigger(TEXT("War.Landed"), FVector(-6640.f, -400.f, 0.f), FVector(-6000.f, 400.f, 250.f));
		Map.Terminal(FVector2D(-6560.f, 500.f), 0.f, TEXT("TravelReturn"));

		// The landing field.
		Map.Talker(TEXT("RepublicSergeant"), FVector2D(-6050.f, 160.f), 180.f, SoldierColour, TEXT("WarLanding"), { AtStage(Attack, TEXT("Landing")), Flagged(TEXT("War_Briefed"), true) });
		Map.Scene(TEXT("WarLanding"), { AtStage(Attack, TEXT("Landing")), Flagged(TEXT("War_Briefed"), true) });
		Map.FightWhile(TEXT("Encounter.War.Landing"), { AtStage(Attack, TEXT("Landing")), Flagged(TEXT("War_Briefed")) },
			{ Map.At(TEXT("RepublicSoldier"), -6100.f, 320.f, 0.f), Map.At(TEXT("RepublicSoldier"), -6100.f, -360.f, 0.f), Map.At(TEXT("JediKnightAlly"), -5950.f, 120.f, 0.f),
				Map.At(TEXT("SithTrooper"), -4900.f, 450.f, 180.f), Map.At(TEXT("SithTrooper"), -4950.f, -350.f, 180.f), Map.At(TEXT("SithInitiate"), -5050.f, 60.f, 180.f), Map.At(TEXT("SithInitiate"), -5000.f, -120.f, 180.f) },
			{ Map.At(TEXT("SithWarrior"), -4500.f, 200.f, 180.f), Map.At(TEXT("SithTrooper"), -4400.f, -420.f, 180.f), Map.At(TEXT("SithTrooper"), -4450.f, 560.f, 180.f) });

		// The guns.
		ASpectreEncounter* Crew = Map.Fight(TEXT("Encounter.War.Gun"), AtStage(Attack, TEXT("Guns")),
			{ Map.At(TEXT("JediKnightAlly"), -4350.f, 500.f, 60.f), Map.At(TEXT("SithTrooper"), -3950.f, 1100.f, 200.f), Map.At(TEXT("SithTrooper"), -3420.f, 1080.f, 200.f), Map.At(TEXT("SithWarrior"), -3700.f, 1000.f, -100.f) });
		Crew->Ground = FBox(FVector(-4300.f, 450.f, 0.f), FVector(-3000.f, 1600.f, 300.f));

		// The gate.
		const FVector2D ChargeAt(-1640.f, 0.f);
		const TArray<FSpectreCondition> AtTheGate = { AtStage(Attack, TEXT("Gate")) };
		Map.Scenery(TEXT("Gate_Charge"), FVector(ChargeAt.X - 35.f, -45.f, 0.f), FVector(ChargeAt.X + 35.f, 45.f, 80.f), P.GlowOrange, AtTheGate);
		Map.Talker(TEXT("RepublicSergeant"), FVector2D(-1800.f, 150.f), 180.f, SoldierColour, TEXT("WarEngineer"), { AtStage(Attack, TEXT("Gate")), Flagged(TEXT("War_EngineerReady"), true) });
		Map.Scene(TEXT("WarEngineer"), { AtStage(Attack, TEXT("Gate")), Flagged(TEXT("War_EngineerReady"), true) }, FBox(FVector(-2300.f, -600.f, 0.f), FVector(-1500.f, 600.f, 300.f)));
		ASpectreEncounter* Gate = Map.FightWhile(TEXT("Encounter.War.Gate"), { AtStage(Attack, TEXT("Gate")), Flagged(TEXT("War_EngineerReady")) },
			{ Map.At(TEXT("RhyneAlly"), -1850.f, 260.f, 180.f), Map.At(TEXT("RepublicSoldier"), -1700.f, -240.f, 180.f),
				Map.At(TEXT("SithInitiate"), -2750.f, 250.f, 0.f), Map.At(TEXT("SithInitiate"), -2750.f, -250.f, 0.f), Map.At(TEXT("SithInitiate"), -2900.f, 0.f, 0.f) },
			{ Map.At(TEXT("SithWarrior"), -2800.f, 380.f, 0.f), Map.At(TEXT("SithWarrior"), -2800.f, -380.f, 0.f), Map.At(TEXT("SithTrooper"), -3000.f, 80.f, 0.f) });
		Map.Protect(*Gate, TEXT("Gate_Heart"), FVector(ChargeAt, 95.f), LOCTEXT("ChargeName", "The engineer's charge"), 55.f);

		// The court.
		Map.Talker(TEXT("Vorun"), FVector2D(-100.f, 0.f), 180.f, Robe, TEXT("WarVorun"), { AtStage(Attack, TEXT("Court")), Flagged(TEXT("War_VorunMet"), true) });
		Map.Scene(TEXT("WarVorun"), { AtStage(Attack, TEXT("Court")), Flagged(TEXT("War_VorunMet"), true) }, FBox(FVector(-1050.f, -900.f, 0.f), FVector(900.f, 900.f, 300.f)));
		Map.FightWhile(TEXT("Encounter.War.Vorun"), { AtStage(Attack, TEXT("Court")), Flagged(TEXT("War_VorunMet")) }, { Map.At(TEXT("Vorun"), -100.f, 0.f, 180.f) });
		Map.Talker(TEXT("Vorun"), FVector2D(-100.f, 0.f), 180.f, Robe, TEXT("WarVorunLeaves"), { AtStage(Attack, TEXT("Wounded")), Flagged(TEXT("War_VorunGone"), true) });
		Map.Scene(TEXT("WarVorunLeaves"), { AtStage(Attack, TEXT("Wounded")), Flagged(TEXT("War_VorunGone"), true) });
		Map.Talker(TEXT("Rhyne"), FVector2D(-650.f, 200.f), 0.f, FLinearColor(0.55f, 0.5f, 0.42f), TEXT("WarRhyneOrders"), { AtStage(Attack, TEXT("Wounded")), Flagged(TEXT("War_Ordered"), true) });
		Map.Scene(TEXT("WarRhyneOrders"), { AtStage(Attack, TEXT("Wounded")), Flagged(TEXT("War_VorunGone")), Flagged(TEXT("War_Ordered"), true) });

		// The wounded, and those who would rather that nobody left.
		Map.FightWhile(TEXT("Encounter.War.Rear"), { AtStage(Attack, TEXT("Wounded")), Flagged(TEXT("War_Ordered")) },
			{ Map.At(TEXT("JediKnightAlly"), -500.f, 250.f, 0.f), Map.At(TEXT("RepublicSoldier"), -900.f, -200.f, 0.f), Map.At(TEXT("TombGuard"), 560.f, 180.f, 180.f), Map.At(TEXT("TombGuard"), 560.f, -180.f, 180.f), Map.At(TEXT("SithTrooper"), 700.f, 0.f, 180.f) },
			{ Map.At(TEXT("TombGuard"), 650.f, 0.f, 180.f), Map.At(TEXT("TombGuard"), 600.f, 320.f, 180.f), Map.At(TEXT("SithTrooper"), 700.f, -320.f, 180.f) });
		const TArray<FSpectreCondition> Evacuating = { AtStage(Attack, TEXT("Wounded")), Condition(ESpectreConditionType::ObjectiveCompleted, Attack, TEXT("Rear")) };
		const TArray<FSpectreCondition> TransportDown = { StageDone(Attack, TEXT("Court")) };
		Map.Scenery(TEXT("Evacuation_Hull"), FVector(-1380.f, -860.f, 40.f), FVector(-1080.f, -480.f, 300.f), P.Hull, TransportDown);
		Map.Scenery(TEXT("Evacuation_Ramp"), FVector(-1330.f, -480.f, 0.f), FVector(-1130.f, -330.f, 6.f), P.GlowGreen, TransportDown);
		const FBox Ramp(FVector(-1400.f, -480.f, 0.f), FVector(-1060.f, -230.f, 250.f));
		Map.Wounded(FVector2D(390.f, -560.f), 90.f, P.Cloth, Ramp, TEXT("War.WoundedOut"), Evacuating);
		Map.Wounded(FVector2D(390.f, 560.f), -90.f, P.Cloth, Ramp, TEXT("War.WoundedOut"), Evacuating);
		Map.Wounded(FVector2D(-760.f, 600.f), -90.f, P.Cloth, Ramp, TEXT("War.WoundedOut"), Evacuating);

		// Where he stood.
		Map.Door(TEXT("Door_Pass"), FVector(910.f, -190.f, 0.f), FVector(940.f, 190.f, 420.f), FVector(0.f, 0.f, -415.f), { StageDone(Attack, TEXT("Wounded")) });
		for (int32 Index = 0; Index < 13; ++Index) { Map.Fallen(FVector2D(1180.f + 85.f * Index, (Index % 2 ? 1.f : -1.f) * (90.f + 25.f * (Index % 4))), 47.f * Index, P.Black); }
		const TArray<FSpectreCondition> AtTheEnd = { AtStage(Attack, TEXT("LastStand")) };
		Map.Box(TEXT("Pass_Stone"), FVector(2380.f, -40.f, 0.f), FVector(2470.f, 60.f, 90.f), P.DarkStone);
		const FBox Close(FVector(2060.f, -260.f, 0.f), FVector(2560.f, 260.f, 300.f));
		Map.Npc(TEXT("Rhyne"), FVector2D(2330.f, 10.f), 180.f, FLinearColor(0.55f, 0.5f, 0.42f), AtTheEnd, { { { Allied }, TEXT("RhyneCarried") }, { {}, TEXT("RhyneFalls") } });
		Map.Npc(TEXT("RepublicSergeant"), FVector2D(2230.f, 150.f), -90.f, FLinearColor(0.3f, 0.31f, 0.33f), { AtStage(Attack, TEXT("LastStand")), Allied }, {});
		Map.Npc(TEXT("RepublicSergeant"), FVector2D(2230.f, -150.f), 90.f, FLinearColor(0.3f, 0.31f, 0.33f), { AtStage(Attack, TEXT("LastStand")), Allied }, {});
		Map.Scene(TEXT("RhyneFalls"), { AtStage(Attack, TEXT("LastStand")), NotAllied }, Close);
		Map.Scene(TEXT("RhyneCarried"), { AtStage(Attack, TEXT("LastStand")), Allied }, Close);
		Map.Prop(TEXT("Prop_WayHome"), FVector(1980.f, 200.f, 0.f), FVector(2060.f, 258.f, 150.f), P.Glow, LOCTEXT("Home", "Call the transport"), TEXT("TravelReturn"), { StageDone(Attack, TEXT("LastStand")) })->bHiddenUnlessUsable = true;
		return Map.Save();
	}

	// --- The other side of the wall ---
	const FSpectreCondition Spent = Flagged(TEXT("Defence_InitiatesSpent"));
	const FSpectreCondition Spared = Flagged(TEXT("Defence_InitiatesSpared"));
	const FVector2D Generator(-450.f, 0.f);
	Map.Terminal(FVector2D(840.f, -780.f), 135.f, TEXT("KorribanExit"));
	Map.Column(TEXT("Generator"), Generator, 210.f, 0.f, 330.f, P.Black);
	Map.Column(TEXT("Generator_Core"), Generator, 120.f, 330.f, 520.f, P.GlowRed);
	Map.LampWhen(FVector(Generator, 620.f), FLinearColor(1.f, 0.2f, 0.12f), 70.f, 1600.f, { Flagged(TEXT("Defence_ShieldUp")) });
	Map.Talker(TEXT("Shyrra"), FVector2D(120.f, -60.f), 0.f, FLinearColor(0.2f, 0.04f, 0.16f), TEXT("ShyrraWar"));
	Map.Crowd(TEXT("SithInitiate"), { FVector(660.f, 620.f, -150.f), FVector(740.f, 540.f, -160.f), FVector(700.f, 420.f, 170.f) }, Robe);

	ASpectreEncounter* Wall = Map.Fight(TEXT("Encounter.Defence.Wall"), AtStage(Defence, TEXT("Wall")),
		{ Map.At(TEXT("ShyrraAlly"), -700.f, 240.f, 180.f), Map.At(TEXT("SithTrooperAlly"), -250.f, -260.f, 180.f), Map.If(Spared, Map.At(TEXT("SithWarriorAlly"), -800.f, -240.f, 180.f)),
			Map.If(Spent, Map.At(TEXT("SithInitiateAlly"), -950.f, -140.f, 180.f)), Map.If(Spent, Map.At(TEXT("SithInitiateAlly"), -950.f, 0.f, 180.f)), Map.If(Spent, Map.At(TEXT("SithInitiateAlly"), -950.f, 140.f, 180.f)),
			Map.At(TEXT("RepublicTrooper"), -2350.f, 260.f, 0.f), Map.At(TEXT("RepublicTrooper"), -2350.f, -260.f, 0.f), Map.At(TEXT("JediKnight"), -2200.f, 0.f, 0.f), Map.At(TEXT("RepublicTrooper"), -2500.f, 0.f, 0.f) },
		{ Map.At(TEXT("JediKnight"), -2150.f, 200.f, 0.f), Map.At(TEXT("JediKnight"), -2150.f, -200.f, 0.f), Map.At(TEXT("RepublicTrooper"), -2450.f, 60.f, 0.f) });
	Map.Protect(*Wall, TEXT("Generator_Heart"), FVector(Generator, 95.f), LOCTEXT("GeneratorName", "The shield generator"), 50.f);

	Map.Door(TEXT("Door_Cells"), FVector(-420.f, -940.f, 0.f), FVector(-180.f, -910.f, 290.f), FVector(0.f, 0.f, -285.f), { StageDone(Defence, TEXT("Wall")) });
	Map.Sign(TEXT("CELLS"), FVector(-300.f, -894.f, 340.f), 90.f, 40.f, FColor(255, 90, 60));
	const TArray<FSpectreCondition> Dark = { AtStage(Defence, TEXT("Power")) };
	const FVector2D Cells[] = { { -820.f, -1240.f }, { 240.f, -1500.f }, { -300.f, -1840.f } };
	for (const FVector2D& Cell : Cells)
	{
		Map.Clue(TEXT("Prop_Cell"), FVector(Cell.X - 40.f, Cell.Y - 40.f, 0.f), FVector(Cell.X + 40.f, Cell.Y + 40.f, 170.f), P.GlowRed, LOCTEXT("Cell", "Reset the power cell"), TEXT("Defence.CellReset"), Dark);
	}
	Map.Hazard(FVector2D(-560.f, -1330.f), FVector2D(-40.f, -1240.f), Dark, 0.f, 10.f);
	Map.Hazard(FVector2D(-560.f, -1640.f), FVector2D(-40.f, -1550.f), Dark, 1.6f, 10.f);

	ASpectreEncounter* Field = Map.Fight(TEXT("Encounter.Defence.Field"), AtStage(Defence, TEXT("Beacon")),
		{ Map.At(TEXT("SithWarriorAlly"), -1900.f, 200.f, 180.f), Map.At(TEXT("SithTrooperAlly"), -1900.f, -200.f, 180.f),
			Map.At(TEXT("RepublicTrooper"), -4500.f, 420.f, 0.f), Map.At(TEXT("RepublicTrooper"), -4550.f, -420.f, 0.f), Map.At(TEXT("JediKnight"), -4250.f, 60.f, 0.f) },
		{ Map.At(TEXT("JediKnight"), -5100.f, 260.f, 0.f), Map.At(TEXT("RepublicTrooper"), -5200.f, -300.f, 0.f), Map.At(TEXT("RepublicTrooper"), -5250.f, 120.f, 0.f) });
	Field->Ground = FBox(FVector(-6700.f, -1600.f, 0.f), FVector(-3300.f, 1600.f, 300.f));
	Map.Column(TEXT("Beacon_Mast"), FVector2D(-5750.f, 0.f), 44.f, 0.f, 620.f, P.Metal);
	Map.LampWhen(FVector(-5750.f, 0.f, 680.f), Cold, 60.f, 1800.f, { StageDone(Defence, TEXT("Beacon"), true) });
	Map.Switch(TEXT("Prop_Beacon"), FVector(-5710.f, -45.f, 0.f), FVector(-5650.f, 45.f, 120.f), P.Glow, LOCTEXT("Beacon", "Destroy the landing beacon"), TEXT("Defence.BeaconDown"), { AtStage(Defence, TEXT("Beacon")), Condition(ESpectreConditionType::ObjectiveCompleted, Defence, TEXT("Guard")) });

	const FVector2D Road(-4400.f, -40.f);
	Map.Talker(TEXT("Selan"), Road, 180.f, Jedi, TEXT("DefenceSelan"), { AtStage(Defence, TEXT("Knight")), Flagged(TEXT("Defence_SelanMet"), true) });
	Map.Scene(TEXT("DefenceSelan"), { AtStage(Defence, TEXT("Knight")), Flagged(TEXT("Defence_SelanMet"), true) }, FBox(FVector(-4900.f, -1600.f, 0.f), FVector(-3900.f, 1600.f, 300.f)));
	Map.FightWhile(TEXT("Encounter.Defence.Selan"), { AtStage(Defence, TEXT("Knight")), Flagged(TEXT("Defence_SelanMet")) }, { Map.At(TEXT("SelanWar"), Road.X, Road.Y, 180.f) });
	Map.Talker(TEXT("Selan"), Road, 180.f, Jedi, TEXT("SelanFate"), { AtStage(Defence, TEXT("Prisoner")) });

	Map.Column(TEXT("Holocomm"), FVector2D(480.f, 0.f), 150.f, 0.f, 8.f, P.Glow);
	Map.LampWhen(FVector(480.f, 0.f, 260.f), Cold, 20.f, 600.f, { AtStage(Defence, TEXT("Holo")) });
	Map.Talker(TEXT("Malivar"), FVector2D(480.f, 0.f), 180.f, FLinearColor(0.1f, 0.4f, 0.9f), TEXT("MalivarHolo"), { AtStage(Defence, TEXT("Holo")) });
	return Map.Save();
}

#undef LOCTEXT_NAMESPACE
