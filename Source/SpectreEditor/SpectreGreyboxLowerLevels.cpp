// Star Wars: The Spectre - greybox levels for the lower levels of Coruscant and transport yard 9 (GDD 5.2, 5.3 and 5.5).

#include "SpectreGreyboxRooms.h"

#define LOCTEXT_NAMESPACE "SpectreGreyboxLowerLevels"

/**
 * One street with everything on it. Vorga's people hold a barricade halfway up: what lies before it is open to anybody, what
 * lies behind it to those who fought, sneaked or were introduced. Every stealth room has places in which nobody can ever look.
 */
bool SpectreGreybox::BuildLowerLevels(const FPalette& Base)
{
	FPalette P = Base;
	P.Stone = Base.Metal;
	P.DarkStone = Base.Black;
	const FName Elbows(TEXT("M5_2_Underworld"));
	const FName Cylinder(TEXT("M5_3a_DataCylinder"));
	const FName Record(TEXT("M5_3b_FalseRecord"));
	const FName Debt(TEXT("M5_3c_Debt"));
	const FName Shipment(TEXT("M5_3d_Shipment"));
	const FName Match(TEXT("M5_3e_PitMatch"));
	const FName House(TEXT("M5_5b_Ghakko"));
	const FName Money(TEXT("M8_1c_UnderworldLeak"));
	const FLinearColor Amber(1.f, 0.62f, 0.28f);
	const FLinearColor Green(0.35f, 1.f, 0.5f);
	const FLinearColor Violet(0.65f, 0.3f, 1.f);
	const FLinearColor Pink(1.f, 0.25f, 0.5f);
	const FLinearColor Cold(0.65f, 0.8f, 1.f);
	const FLinearColor Thug(0.22f, 0.17f, 0.12f);

	FRoomMap Map(TEXT("/Game/Levels/Coruscant/L_LowerLevels"), P);
	Map.Indoors(-0.8f, 1.2f, 0.7f);
	Map.Start(FVector2D(-880.f, 0.f), 0.f);
	Map.Navigation(FVector(-1000.f, -1750.f, -50.f), FVector(4250.f, 1900.f, 300.f));
	Map.Party({ AtStage(Match, TEXT("Match"), true) });

	// --- Lift and street ---
	Map.Room(TEXT("Lift"), FVector2D(-1000.f, -200.f), FVector2D(-650.f, 200.f), 320.f, {}, { ESide::East });
	Map.Lamp(FVector(-820.f, 0.f, 290.f), Cold, 10.f, 450.f);
	Map.Room(TEXT("Street"), FVector2D(-600.f, -350.f), FVector2D(3000.f, 350.f), 700.f, {
		{ ESide::West, 0.f, 240.f, 280.f },
		{ ESide::North, 0.f, 420.f, 330.f }, { ESide::North, 850.f, 180.f, 250.f }, { ESide::North, 2350.f, 180.f, 250.f }, { ESide::North, 2790.f, 220.f, 270.f },
		{ ESide::South, -450.f, 180.f, 250.f }, { ESide::South, 620.f, 180.f, 250.f }, { ESide::South, 1700.f, 200.f, 260.f }, { ESide::South, 2700.f, 240.f, 270.f } }, { ESide::East });
	Map.Trigger(TEXT("LowerLevels.Arrived"), FVector(-600.f, -250.f, 0.f), FVector(-300.f, 250.f, 250.f));
	Map.Terminal(FVector2D(-540.f, 280.f), -90.f, TEXT("TravelReturn"));
	const FLinearColor Neon[] = { Amber, Pink, Cold, Violet, Amber, Green, Pink };
	for (int32 Index = 0; Index < 7; ++Index)
	{
		const float X = -300.f + 520.f * Index;
		const float Side = Index % 2 ? 1.f : -1.f;
		Map.Lamp(FVector(X, 260.f * Side, 420.f), Neon[Index], 15.f, 800.f);
		Map.Decor(TEXT("Street_Neon"), FVector(X - 90.f, Side * 346.f - 4.f, 400.f), FVector(X + 90.f, Side * 346.f + 4.f, 414.f), Index % 3 ? P.GlowOrange : P.Glow);
		Map.Box(TEXT("Street_Pipe"), FVector(X + 180.f, -350.f, 560.f), FVector(X + 220.f, 350.f, 600.f), P.Rust);
	}
	Map.Crowd(TEXT("Narrator"), { FVector(165.f, -300.f, 20.f), FVector(255.f, -300.f, 160.f), FVector(1180.f, 250.f, -70.f), FVector(420.f, 260.f, -100.f), FVector(2520.f, -250.f, 100.f) }, FLinearColor(0.24f, 0.22f, 0.24f));
	Map.Talker(TEXT("Sella"), FVector2D(-120.f, 130.f), 180.f, FLinearColor(0.16f, 0.3f, 0.34f), TEXT("SellaIntroduction"), { AtStage(Elbows, TEXT("Introduction")) });
	Map.Talker(TEXT("Pell"), FVector2D(-210.f, -270.f), 70.f, FLinearColor(0.2f, 0.24f, 0.36f), TEXT("InspectorDaro"));

	Map.DoorForAny(TEXT("Barricade"), FVector(2190.f, -350.f, 0.f), FVector(2240.f, 350.f, 240.f), FVector(0.f, 0.f, -238.f),
		{ Condition(ESpectreConditionType::ObjectiveCompleted, Elbows, TEXT("FightIn")) },
		{ StageDone(Elbows, TEXT("WayIn")), StageDone(Elbows, TEXT("Introduction")), IsFlagged(TEXT("Fang_Admitted")),
			// Whoever Meli has not told anything is let through as well.
			StageDone(Money, TEXT("Ask")) });
	// The rest of the street is anybody's. The last stretch before the barricade is theirs.
	Map.Fight(TEXT("Encounter.LowerLevels.Underlings"), AtStage(Elbows, TEXT("WayIn")), { Map.At(TEXT("Underling"), 2000.f, -170.f, 180.f), Map.At(TEXT("Underling"), 2000.f, 160.f, 180.f), Map.At(TEXT("UnderlingGunner"), 2130.f, -40.f, 180.f), Map.At(TEXT("Underling"), 2130.f, 230.f, 180.f) })
		->Ground = FBox(FVector(1945.f, -350.f, 0.f), FVector(2190.f, 350.f, 240.f));

	// --- The service way round the barricade: one guard, an alcove and a stack of crates ---
	const TArray<FSpectreCondition> OnTheWayIn = { AtStage(Elbows, TEXT("WayIn")) };
	Map.Room(TEXT("Service"), FVector2D(700.f, 400.f), FVector2D(2500.f, 900.f), 320.f, { { ESide::North, 1350.f, 140.f, 250.f } }, { ESide::South });
	Map.Lamps({ FVector2D(1450.f, 650.f), FVector2D(2200.f, 650.f) }, 290.f, Green, 8.f, 650.f);
	Map.Lamp(FVector(820.f, 650.f, 290.f), Amber, 5.f, 450.f);
	Map.Box(TEXT("Service_Screen"), FVector(950.f, 400.f, 0.f), FVector(1000.f, 640.f, 320.f), P.Metal);
	Map.Box(TEXT("Service_Crates"), FVector(1700.f, 400.f, 0.f), FVector(1750.f, 700.f, 320.f), P.Metal);
	Map.Room(TEXT("Alcove"), FVector2D(1250.f, 950.f), FVector2D(1720.f, 1220.f), 300.f, {}, { ESide::South });
	Map.Lamp(FVector(1500.f, 1100.f, 270.f), Amber, 3.f, 350.f);
	Map.Watcher(FVector(1250.f, 760.f, 0.f), 0.f, FVector2D(400.f, 0.f), FVector2D(850.f, 550.f), 90.f, OnTheWayIn);

	// --- Lower market: noodles, a stall without a name, and a man with a hat ---
	Map.Room(TEXT("Market"), FVector2D(-600.f, 400.f), FVector2D(600.f, 1050.f), 460.f, {}, { ESide::South });
	Map.Lamps({ FVector2D(-300.f, 700.f), FVector2D(300.f, 700.f) }, 420.f, Amber, 22.f, 850.f);
	Map.Box(TEXT("Noodle_Counter"), FVector(-520.f, 880.f, 0.f), FVector(-180.f, 940.f, 104.f), P.Hazard);
	Map.Box(TEXT("Noodle_Awning"), FVector(-540.f, 820.f, 260.f), FVector(-60.f, 1048.f, 270.f), P.Cloth);
	Map.Sign(TEXT("NOODLES"), FVector(-300.f, 815.f, 310.f), -90.f, 54.f, FColor(255, 160, 140));
	Map.Lamp(FVector(-300.f, 900.f, 230.f), Pink, 7.f, 400.f);
	Map.Talker(TEXT("NoodleSeller"), FVector2D(-110.f, 910.f), -90.f, FLinearColor(0.46f, 0.38f, 0.28f), TEXT("NoodleStall"));
	Map.Npc(TEXT("StallGuard"), FVector2D(-430.f, 780.f), -60.f, FLinearColor(0.16f, 0.12f, 0.1f), { AtStage(Debt, TEXT("Guard"), true), StageDone(Debt, TEXT("Guard"), true) }, {});
	Map.Fight(TEXT("Encounter.LowerLevels.StallGuard"), AtStage(Debt, TEXT("Guard")), { Map.At(TEXT("StallGuard"), -330.f, 680.f, -60.f) });
	Map.Box(TEXT("Stall_Counter"), FVector(250.f, 900.f, 0.f), FVector(500.f, 960.f, 100.f), P.Black);
	Map.Lamp(FVector(420.f, 960.f, 230.f), Violet, 7.f, 400.f);
	Map.Talker(TEXT("UndercityVendor"), FVector2D(190.f, 930.f), -100.f, FLinearColor(0.26f, 0.2f, 0.34f), TEXT("UndercityStall"));

	// --- Police post beside the lift ---
	Map.Room(TEXT("Police"), FVector2D(-600.f, -1150.f), FVector2D(300.f, -400.f), 320.f, {}, { ESide::North });
	Map.Lamps({ FVector2D(-350.f, -800.f), FVector2D(100.f, -800.f) }, 290.f, Cold, 11.f, 650.f);
	Map.Box(TEXT("Police_Partition"), FVector(-600.f, -640.f, 0.f), FVector(-200.f, -590.f, 320.f), P.Hull);
	Map.Box(TEXT("Police_Cabinet"), FVector(50.f, -1150.f, 0.f), FVector(100.f, -920.f, 320.f), P.Hull);
	Map.Sign(TEXT("POLICE"), FVector(-450.f, -345.f, 300.f), 90.f, 44.f, FColor(130, 170, 255));
	Map.Prop(TEXT("Prop_PoliceTerminal"), FVector(170.f, -1148.f, 0.f), FVector(270.f, -1110.f, 140.f), P.Black, LOCTEXT("PoliceTerminal", "Use the evidence terminal"), TEXT("PoliceTerminal"), {});
	Map.Decor(TEXT("Police_Screen"), FVector(185.f, -1110.f, 95.f), FVector(255.f, -1106.f, 132.f), P.Glow);
	Map.Watcher(FVector(-450.f, -800.f, 0.f), 0.f, FVector2D(450.f, 0.f), FVector2D(-400.f, -500.f), -90.f, { AtStage(Record, TEXT("Plant")) });

	// --- Counting house: two men and a camera ---
	const TArray<FSpectreCondition> Stealing = { AtStage(Cylinder, TEXT("Take")) };
	Map.Room(TEXT("Counting"), FVector2D(500.f, -1200.f), FVector2D(1400.f, -400.f), 320.f, {}, { ESide::North });
	Map.Lamps({ FVector2D(950.f, -600.f), FVector2D(850.f, -1000.f) }, 290.f, Amber, 10.f, 650.f);
	Map.Lamp(FVector(620.f, -300.f, 300.f), Green, 12.f, 420.f);
	Map.Decor(TEXT("Counting_Sign"), FVector(590.f, -350.f, 275.f), FVector(650.f, -342.f, 305.f), P.GlowGreen);
	Map.Box(TEXT("Counting_Wall"), FVector(500.f, -800.f, 0.f), FVector(1250.f, -750.f, 320.f), P.Stone);
	Map.Box(TEXT("Counting_Screen"), FVector(720.f, -560.f, 0.f), FVector(770.f, -400.f, 320.f), P.Metal);
	Map.Box(TEXT("Counting_Screen"), FVector(950.f, -560.f, 0.f), FVector(1000.f, -400.f, 320.f), P.Metal);
	Map.Box(TEXT("Counting_Screen"), FVector(1200.f, -950.f, 0.f), FVector(1250.f, -800.f, 320.f), P.Metal);
	Map.Box(TEXT("Counting_Desk"), FVector(1040.f, -1198.f, 0.f), FVector(1200.f, -1140.f, 88.f), P.Bronze);
	const FVector2D CountingDoor(620.f, -470.f);
	Map.Watcher(FVector(800.f, -640.f, 0.f), 0.f, FVector2D(350.f, 0.f), CountingDoor, -90.f, Stealing);
	Map.Watcher(FVector(560.f, -1000.f, 0.f), 0.f, FVector2D(340.f, 0.f), CountingDoor, -90.f, Stealing);
	ASpectreWatcher* Camera = Map.Watcher(FVector(530.f, -1170.f, 250.f), 35.f, FVector2D::ZeroVector, CountingDoor, -90.f, Stealing);
	Camera->SweepDegrees = 40.f;
	Camera->SweepSeconds = 6.f;
	Camera->Range = 620.f;
	FSpectreAction Taken;
	Taken.Type = ESpectreActionType::GrantItem;
	Taken.Id = TEXT("DataCylinder");
	Taken.Value = 1;
	FSpectreAction Reported;
	Reported.Type = ESpectreActionType::QuestEvent;
	Reported.Id = TEXT("Fang.CylinderTaken");
	ASpectreInteractableProp* Prize = Map.Prop(TEXT("Prop_Cylinder"), FVector(1105.f, -1185.f, 88.f), FVector(1140.f, -1150.f, 125.f), P.GlowGreen, LOCTEXT("Cylinder", "Take the data cylinder"), NAME_None, Stealing);
	Prize->Actions = { Taken, Reported };
	Prize->bHiddenUnlessUsable = true;

	// --- The gambling den behind the laundry ---
	Map.Room(TEXT("Den"), FVector2D(1500.f, -1250.f), FVector2D(2400.f, -400.f), 340.f, { { ESide::South, 1640.f, 160.f, 250.f }, { ESide::South, 1950.f, 160.f, 250.f }, { ESide::South, 2260.f, 160.f, 250.f } }, { ESide::North });
	Map.Lamps({ FVector2D(1750.f, -800.f), FVector2D(2150.f, -800.f) }, 300.f, Violet, 15.f, 750.f);
	Map.Lamp(FVector(1950.f, -700.f, 280.f), Amber, 10.f, 500.f);
	Map.Sign(TEXT("LAUNDRY"), FVector(1700.f, -345.f, 310.f), 90.f, 48.f, FColor(190, 220, 255));
	Map.Door(TEXT("Door_Den"), FVector(1600.f, -390.f, 0.f), FVector(1800.f, -360.f, 260.f), FVector(195.f, 0.f, 0.f), { IsFlagged(TEXT("Ghakko_DoorOpen")) });
	Map.Talker(TEXT("Doorman"), FVector2D(1540.f, -290.f), 80.f, FLinearColor(0.12f, 0.12f, 0.15f), TEXT("DenDoor"));
	Map.Prop(TEXT("Prop_DenHatch"), FVector(1845.f, -352.f, 20.f), FVector(1925.f, -340.f, 100.f), P.Metal, LOCTEXT("Hatch", "Look at the service hatch"), TEXT("DenHatch"), {});
	Map.Marker(TEXT("Den.Inside"), FVector2D(2300.f, -520.f), 180.f);
	Map.Box(TEXT("Den_Coats"), FVector(2150.f, -470.f, 0.f), FVector(2230.f, -400.f, 170.f), P.Cloth);
	Map.Column(TEXT("Den_Table"), FVector2D(1950.f, -760.f), 200.f, 0.f, 80.f, P.Cloth);
	Map.Talker(TEXT("Dealer"), FVector2D(1950.f, -610.f), -90.f, FLinearColor(0.4f, 0.4f, 0.36f), TEXT("DenDealer"));
	Map.Crowd(TEXT("Narrator"), { FVector(1860.f, -900.f, 50.f), FVector(2050.f, -900.f, 120.f) }, FLinearColor(0.3f, 0.2f, 0.26f));
	Map.Box(TEXT("Den_Bar"), FVector(1700.f, -1060.f, 0.f), FVector(1755.f, -700.f, 105.f), P.Bronze);
	Map.Prop(TEXT("Prop_FuseBox"), FVector(1500.f, -930.f, 100.f), FVector(1515.f, -860.f, 190.f), P.Hazard, LOCTEXT("Fuses", "Open the fuse box"), TEXT("DenFuseBox"), { Active(House) });
	for (int32 Back = 0; Back < 3; ++Back)
	{
		const float X = 1640.f + 310.f * Back;
		TArray<ESide> Shared = { ESide::North };
		if (Back > 0) { Shared.Add(ESide::West); }
		Map.Room(FString::Printf(TEXT("DenBack%d"), Back + 1), FVector2D(X - 130.f, -1700.f), FVector2D(X + 130.f, -1300.f), 300.f, {}, Shared);
		Map.Lamp(FVector(X, -1500.f, 270.f), Back == 1 ? Pink : Amber, 7.f, 450.f);
		TArray<FSpectreCondition> Opens = { StageDone(House, TEXT("Table")) };
		if (Back != 1) { Opens = { Condition(ESpectreConditionType::QuestCompleted, House) }; }
		Map.Door(FString::Printf(TEXT("Door_Back%d"), Back + 1), FVector(X - 80.f, -1290.f, 0.f), FVector(X + 80.f, -1260.f, 250.f), FVector(0.f, 0.f, -248.f), Opens);
	}
	Map.Decor(TEXT("RedDoor_Mark"), FVector(1870.f, -1248.f, 256.f), FVector(2030.f, -1244.f, 268.f), P.GlowRed);
	// His floor: it glows until somebody finds the fuse box.
	Map.LampWhen(FVector(1950.f, -1420.f, 40.f), FLinearColor(1.f, 0.1f, 0.05f), 14.f, 320.f, { IsFlagged(TEXT("Ghakko_TrapsCut"), true) });
	Map.Fight(TEXT("Encounter.Bounty.Ghakko"), AtStage(House, TEXT("Fight")), { Map.At(TEXT("Ghakko"), 1950.f, -1560.f, 90.f), Map.At(TEXT("HiredMuscle"), 1750.f, -1120.f, 90.f), Map.At(TEXT("HiredMuscle"), 2150.f, -1120.f, 90.f) });
	Map.Hazard(FVector2D(1830.f, -1500.f), FVector2D(2070.f, -1310.f), { Active(House), IsFlagged(TEXT("Ghakko_TrapsCut"), true) });
	Map.Hazard(FVector2D(1840.f, -1240.f), FVector2D(2060.f, -1130.f), { Active(House), IsFlagged(TEXT("Ghakko_TrapsCut"), true) }, 1.7f);
	Map.Talker(TEXT("Ghakko"), FVector2D(1950.f, -1480.f), 90.f, FLinearColor(0.35f, 0.3f, 0.1f), TEXT("GhakkoFate"), { AtStage(House, TEXT("Fate")) });

	// --- Behind the barricade: Vorga's court ---
	Map.Room(TEXT("Court"), FVector2D(3050.f, -700.f), FVector2D(4250.f, 700.f), 520.f, { { ESide::West, 0.f, 280.f, 310.f } });
	Map.Box(TEXT("Court_Header"), FVector(3000.f, -400.f, 520.f), FVector(3050.f, 400.f, 750.f), P.Stone);
	Map.Trigger(TEXT("LowerLevels.CourtReached"), FVector(3090.f, -250.f, 0.f), FVector(3350.f, 250.f, 250.f));
	Map.Marker(TEXT("LowerLevels.ToCourt"), FVector2D(3250.f, 0.f), 0.f);
	Map.Lamps({ FVector2D(3400.f, -400.f), FVector2D(3400.f, 400.f) }, 470.f, Amber, 26.f, 1000.f);
	Map.Lamp(FVector(3950.f, 0.f, 440.f), Violet, 34.f, 1000.f);
	Map.Box(TEXT("Court_Rug"), FVector(3200.f, -150.f, 0.f), FVector(3900.f, 150.f, 3.f), P.Cloth);
	Map.Column(TEXT("Court_Dais"), FVector2D(4050.f, 0.f), 380.f, 0.f, 12.f, P.Bronze);
	for (int32 Cushion = 0; Cushion < 9; ++Cushion)
	{
		const float Angle = FMath::DegreesToRadians(-80.f + 20.f * Cushion);
		Map.Column(TEXT("Cushion"), FVector2D(4050.f + 150.f * FMath::Cos(Angle), 160.f * FMath::Sin(Angle)), 80.f, 12.f, 34.f + 6.f * (Cushion % 3), Cushion % 2 ? P.Cloth : P.Hazard);
	}
	const FName Heist(TEXT("M8_3d_Holocrons"));
	const FSpectreCondition Belongs = [] { FSpectreCondition Result; Result.Type = ESpectreConditionType::FactionInitiated; Result.Faction = ESpectreFaction::GildedFang; return Result; }();
	Map.Npc(TEXT("Vorga"), FVector2D(3920.f, 0.f), 180.f, FLinearColor(0.5f, 0.2f, 0.36f), {}, {
		{ { AtStage(Heist, TEXT("Return")) }, TEXT("VorgaHolocrons") },
		{ { Belongs, Finished(TEXT("M8_1_ReturnToCoruscant")) }, TEXT("VorgaChoice") },
		{ {}, TEXT("VorgaAudience") } });
	Map.Npc(TEXT("Raxen"), FVector2D(3650.f, 590.f), -100.f, FLinearColor(0.24f, 0.34f, 0.2f), {}, { { { AtStage(Heist, TEXT("Plan")) }, TEXT("RaxenHeist") }, { { Finished(Heist) }, TEXT("RaxenHeist") }, { {}, TEXT("RaxenJobs") } });
	Map.Crowd(TEXT("Underling"), { FVector(3150.f, -330.f, 20.f), FVector(3150.f, 330.f, -20.f), FVector(3800.f, -480.f, 90.f), FVector(3950.f, -460.f, 110.f) }, Thug);

	// --- The dock of the Black Tide: three crates in three corners ---
	const TArray<FSpectreCondition> Planting = { AtStage(Shipment, TEXT("Plant")) };
	Map.Room(TEXT("DockWay"), FVector2D(2600.f, 400.f), FVector2D(2950.f, 900.f), 300.f, {}, { ESide::South, ESide::North });
	Map.Lamp(FVector(2780.f, 650.f, 270.f), Cold, 6.f, 480.f);
	Map.Room(TEXT("Dock"), FVector2D(2600.f, 950.f), FVector2D(4000.f, 1900.f), 600.f, { { ESide::South, 2790.f, 220.f, 270.f } });
	Map.Lamps({ FVector2D(2950.f, 1600.f), FVector2D(3700.f, 1600.f), FVector2D(3500.f, 1150.f) }, 540.f, Cold, 24.f, 1000.f);
	Map.Box(TEXT("Dock_Stack"), FVector(2750.f, 1180.f, 0.f), FVector(2920.f, 1230.f, 260.f), P.Hazard);
	Map.Box(TEXT("Dock_Stack"), FVector(3180.f, 950.f, 0.f), FVector(3230.f, 1200.f, 260.f), P.Hazard);
	Map.Box(TEXT("Dock_Stack"), FVector(3390.f, 950.f, 0.f), FVector(3440.f, 1320.f, 260.f), P.Hazard);
	Map.Box(TEXT("Dock_Stack"), FVector(3290.f, 1575.f, 0.f), FVector(3340.f, 1900.f, 260.f), P.Hazard);
	Map.Box(TEXT("Dock_Stack"), FVector(3720.f, 1230.f, 0.f), FVector(3770.f, 1500.f, 260.f), P.Hazard);
	Map.Clue(TEXT("Crate_South"), FVector(3275.f, 952.f, 0.f), FVector(3345.f, 1000.f, 95.f), P.Rust, LOCTEXT("Charge", "Put a charge on the crate"), TEXT("Fang.ChargePlaced"), Planting);
	Map.Clue(TEXT("Crate_North"), FVector(3130.f, 1840.f, 0.f), FVector(3230.f, 1898.f, 95.f), P.Rust, LOCTEXT("Charge", "Put a charge on the crate"), TEXT("Fang.ChargePlaced"), Planting);
	Map.Clue(TEXT("Crate_East"), FVector(3945.f, 1370.f, 0.f), FVector(3998.f, 1470.f, 95.f), P.Rust, LOCTEXT("Charge", "Put a charge on the crate"), TEXT("Fang.ChargePlaced"), Planting);
	const FVector2D DockDoor(2790.f, 1040.f);
	Map.Watcher(FVector(2950.f, 1420.f, 0.f), 0.f, FVector2D(500.f, 0.f), DockDoor, 90.f, Planting);
	Map.Watcher(FVector(3600.f, 1080.f, 0.f), 90.f, FVector2D(0.f, 700.f), DockDoor, 90.f, Planting);

	// --- Dirty money: the same sum in three places, and the bridge it went over (GDD 8.1, branch C) ---
	const TArray<FSpectreCondition> Tracing = { AtStage(Money, TEXT("Trace")) };
	Map.Reading(TEXT("Prop_PaymentPolice"), FVector(-110.f, -1149.f, 90.f), FVector(-30.f, -1136.f, 190.f), P.GlowOrange, LOCTEXT("PaymentPolice", "Read the note on the board"), TEXT("PaymentPolice"), Tracing);
	Map.Reading(TEXT("Prop_PaymentCounting"), FVector(1050.f, -1185.f, 88.f), FVector(1098.f, -1145.f, 104.f), P.Cloth, LOCTEXT("PaymentCounting", "Read the Black Tide's books"), TEXT("PaymentCounting"), Tracing);
	Map.Reading(TEXT("Prop_PaymentDock"), FVector(2606.f, 1560.f, 0.f), FVector(2690.f, 1650.f, 72.f), P.Rust, LOCTEXT("PaymentDock", "Open the box marked TEETH"), TEXT("PaymentDock"), Tracing);
	Map.Box(TEXT("Orlo_Desk"), FVector(3790.f, 1790.f, 0.f), FVector(3940.f, 1860.f, 80.f), P.Bronze);
	Map.Lamp(FVector(3850.f, 1740.f, 230.f), Amber, 9.f, 420.f);
	Map.Talker(TEXT("JassOrlo"), FVector2D(3730.f, 1780.f), -110.f, FLinearColor(0.42f, 0.36f, 0.12f), TEXT("BrokerOrlo"), { StageDone(Money, TEXT("Ask")), IsFlagged(TEXT("Broker_Attacked"), true) });
	Map.Fight(TEXT("Encounter.Underworld.Broker"), AtStage(Money, TEXT("Fight")), { Map.At(TEXT("HiredMuscle"), 3560.f, 1500.f, 90.f), Map.At(TEXT("HiredGun"), 3500.f, 1800.f, 0.f) }, { Map.At(TEXT("HiredMuscle"), 3880.f, 1580.f, 90.f) });
	Map.Prop(TEXT("Prop_OrloLedger"), FVector(3840.f, 1800.f, 80.f), FVector(3895.f, 1845.f, 94.f), P.Cloth, LOCTEXT("OrloLedger", "Take the broker's ledger"), TEXT("OrloLedger"), { AtStage(Money, TEXT("Ledger")) })->bHiddenUnlessUsable = true;

	// --- The fighting pit ---
	Map.Room(TEXT("PitWay"), FVector2D(2500.f, -750.f), FVector2D(2950.f, -400.f), 300.f, {}, { ESide::North, ESide::South });
	Map.Lamp(FVector(2700.f, -580.f, 270.f), Amber, 7.f, 480.f);
	Map.Room(TEXT("Pit"), FVector2D(2500.f, -1750.f), FVector2D(3850.f, -800.f), 560.f, { { ESide::North, 2700.f, 240.f, 270.f } });
	Map.Lamp(FVector(3200.f, -1300.f, 500.f), FLinearColor(1.f, 0.86f, 0.66f), 60.f, 1100.f);
	Map.Lamps({ FVector2D(2620.f, -1100.f), FVector2D(3700.f, -1500.f) }, 480.f, Pink, 16.f, 800.f);
	Map.Box(TEXT("Pit_RailNorth"), FVector(2900.f, -1000.f, 0.f), FVector(3600.f, -985.f, 105.f), P.Metal);
	Map.Box(TEXT("Pit_RailSouth"), FVector(2900.f, -1650.f, 0.f), FVector(3600.f, -1635.f, 105.f), P.Metal);
	Map.Box(TEXT("Pit_RailEast"), FVector(3585.f, -1650.f, 0.f), FVector(3600.f, -985.f, 105.f), P.Metal);
	Map.Box(TEXT("Pit_RailWestA"), FVector(2900.f, -1200.f, 0.f), FVector(2915.f, -985.f, 105.f), P.Metal);
	Map.Box(TEXT("Pit_RailWestB"), FVector(2900.f, -1650.f, 0.f), FVector(2915.f, -1420.f, 105.f), P.Metal);
	Map.Box(TEXT("Pit_Sand"), FVector(2915.f, -1635.f, 0.f), FVector(3585.f, -1000.f, 3.f), P.Stone);
	Map.Sign(TEXT("NEXT MATCH AT THE BELL"), FVector(3250.f, -805.f, 330.f), -90.f, 44.f);
	Map.Talker(TEXT("PitMaster"), FVector2D(2800.f, -960.f), 110.f, FLinearColor(0.36f, 0.16f, 0.12f), TEXT("PitMaster"));
	Map.Box(TEXT("Pit_Bench"), FVector(2505.f, -1450.f, 0.f), FVector(2560.f, -1150.f, 46.f), P.Bronze);
	Map.Npc(TEXT("Brakk"), FVector2D(2610.f, -1300.f), 20.f, FLinearColor(0.2f, 0.32f, 0.16f), { Condition(ESpectreConditionType::CompanionRecruited, TEXT("Brakk"), NAME_None, true) }, { { {}, TEXT("BrakkPit") } });
	Map.Crowd(TEXT("Narrator"), { FVector(3100.f, -910.f, -90.f), FVector(3260.f, -900.f, -80.f), FVector(3450.f, -920.f, -110.f), FVector(3690.f, -1250.f, 180.f), FVector(3700.f, -1420.f, 170.f) }, FLinearColor(0.28f, 0.22f, 0.2f));
	Map.Fight(TEXT("Encounter.Pit.Match"), AtStage(Match, TEXT("Match")), { Map.At(TEXT("PitFighter"), 3350.f, -1320.f, 180.f) });
	return Map.Save();
}

/** Yard 9: four dead transports in the last light. One of them is damp (GDD 5.5). */
bool SpectreGreybox::BuildTransportYard(const FPalette& Base)
{
	FPalette P = Base;
	P.Stone = Base.Rust;
	const FName Dry(TEXT("M5_5a_VornKade"));
	const FLinearColor VornColour(0.34f, 0.2f, 0.16f);

	FRoomMap Map(TEXT("/Game/Levels/Coruscant/L_TransportYard"), P);
	Map.Daylight(FRotator(-9.f, 35.f, 0.f));
	Map.Start(FVector2D(-1600.f, 0.f), 0.f);
	Map.Navigation(FVector(-1800.f, -1500.f, -50.f), FVector(1900.f, 1500.f, 300.f));
	Map.Party();

	Map.Room(TEXT("Yard"), FVector2D(-1800.f, -1500.f), FVector2D(1900.f, 1500.f), 380.f, {}, {}, false);
	Map.Terminal(FVector2D(-1720.f, -250.f), 0.f, TEXT("TravelReturn"));
	Map.Sign(TEXT("YARD 9 - CLOSED"), FVector(-1740.f, 200.f, 300.f), 0.f, 60.f);
	Map.Lamps({ FVector2D(-1500.f, 0.f), FVector2D(100.f, 0.f) }, 330.f, FLinearColor(1.f, 0.7f, 0.4f), 30.f, 900.f);

	struct FHulk { FVector2D At; float Yaw; bool bHis; };
	const FHulk Hulks[] = { { FVector2D(-700.f, 850.f), 8.f, false }, { FVector2D(-600.f, -900.f), -12.f, false }, { FVector2D(850.f, 850.f), -6.f, false }, { FVector2D(950.f, -800.f), 5.f, true } };
	int32 Number = 0;
	for (const FHulk& Hulk : Hulks)
	{
		const FRotator Turn(0.f, Hulk.Yaw, 0.f);
		const float Side = Hulk.At.Y > 0.f ? -1.f : 1.f;
		Map.Assembly(FString::Printf(TEXT("Hulk%d"), ++Number), FVector(Hulk.At, 0.f), Turn, {
			{ FVector(-600.f, -230.f, 30.f), FVector(600.f, 230.f, 420.f), P.Hull },
			{ FVector(600.f, -170.f, 60.f), FVector(800.f, 170.f, 330.f), P.Metal },
			{ FVector(-640.f, -300.f, 0.f), FVector(-380.f, 300.f, 60.f), P.Metal },
			{ FVector(-200.f, -90.f, 420.f), FVector(120.f, 90.f, 520.f), P.Rust },
			{ FVector(-660.f, -170.f, 90.f), FVector(-600.f, 170.f, 360.f), P.Black } }, true);
		// The hatch is in the middle of the side that faces the lane.
		const FVector Hatch = FVector(Hulk.At, 0.f) + Turn.RotateVector(FVector(100.f, Side * 236.f, 0.f));
		const FVector Half(55.f, 14.f, 0.f);
		Map.Prop(FString::Printf(TEXT("Prop_Hatch%d"), Number), Hatch - Half + FVector(0.f, 0.f, 40.f), Hatch + Half + FVector(0.f, 0.f, 230.f), P.Bronze, LOCTEXT("Hatch", "Knock on the hatch"), Hulk.bHis ? TEXT("VornKade") : TEXT("HulkDry"), { AtStage(Dry, TEXT("Hulk")) });
	}
	Map.Box(TEXT("Scrap"), FVector(-150.f, 250.f, 0.f), FVector(120.f, 480.f, 140.f), P.Rust);
	Map.Box(TEXT("Scrap"), FVector(100.f, -420.f, 0.f), FVector(260.f, -200.f, 95.f), P.Metal);
	Map.Box(TEXT("Scrap"), FVector(-1200.f, 300.f, 0.f), FVector(-1050.f, 520.f, 110.f), P.Metal);

	// Much later, somebody camps here who would like to be found.
	const FName Arrest(TEXT("M8_3e_Arrest"));
	const TArray<FSpectreCondition> OnHisTrail = { AtStage(Arrest, TEXT("Trail")) };
	Map.Scenery(TEXT("Camp_Blanket"), FVector(-560.f, 330.f, 0.f), FVector(-470.f, 420.f, 12.f), P.Cloth, { Active(Arrest) });
	Map.Prop(TEXT("Prop_Camp"), FVector(-430.f, 350.f, 0.f), FVector(-390.f, 390.f, 45.f), P.Metal, LOCTEXT("Camp", "Look at the little stove"), TEXT("ArrestCamp"), OnHisTrail)->bHiddenUnlessUsable = true;
	Map.Prop(TEXT("Prop_Letter"), FVector(150.f, -330.f, 95.f), FVector(200.f, -290.f, 101.f), P.GlowWhite, LOCTEXT("Letter", "Read the unfinished letter"), TEXT("ArrestLetter"), OnHisTrail)->bHiddenUnlessUsable = true;
	Map.Scenery(TEXT("Camp_Crate"), FVector(400.f, -30.f, 0.f), FVector(480.f, 50.f, 50.f), P.Bronze, { AtStage(Arrest, TEXT("Meet")) });
	Map.Talker(TEXT("PellDamar"), FVector2D(360.f, 10.f), 180.f, FLinearColor(0.38f, 0.4f, 0.36f), TEXT("PellMeeting"), { AtStage(Arrest, TEXT("Meet")) });
	Map.Fight(TEXT("Encounter.Arrest.Pell"), AtStage(Arrest, TEXT("Fight")), { Map.At(TEXT("PellDamar"), 360.f, 10.f, 180.f) });

	const TArray<FSpectreCondition> Searching = { AtStage(Dry, TEXT("Yard")) };
	Map.Clue(TEXT("Clue_Sealant"), FVector(-40.f, 225.f, 0.f), FVector(10.f, 249.f, 40.f), P.GlowWhite, LOCTEXT("Sealant", "Look at the sealant tin: it was opened this week"), TEXT("Bounty.VornSign"), Searching);
	Map.Clue(TEXT("Clue_Cable"), FVector(270.f, -330.f, 0.f), FVector(330.f, -270.f, 30.f), P.Black, LOCTEXT("Cable", "Feel the cable: it is warm"), TEXT("Bounty.VornSign"), Searching);
	Map.Clue(TEXT("Clue_WaterLine"), FVector(1480.f, -330.f, 0.f), FVector(1560.f, -250.f, 60.f), P.Glass, LOCTEXT("Water", "Look at the barrel: there is a water line, and it has not rained"), TEXT("Bounty.VornSign"), Searching);
	Map.Box(TEXT("Hulk_Pipe"), FVector(1500.f, -590.f, 20.f), FVector(1530.f, -330.f, 44.f), P.Metal);
	Map.LampWhen(FVector(1050.f, -480.f, 260.f), FLinearColor(0.4f, 0.8f, 1.f), 8.f, 380.f, {});
	Map.Fight(TEXT("Encounter.Bounty.VornKade"), AtStage(Dry, TEXT("Fight")), { Map.At(TEXT("VornKade"), 1050.f, -250.f, 170.f) });
	Map.Talker(TEXT("VornKade"), FVector2D(1050.f, -250.f), 170.f, VornColour, TEXT("VornFate"), { AtStage(Dry, TEXT("Fate")) });
	return Map.Save();
}

#undef LOCTEXT_NAMESPACE
