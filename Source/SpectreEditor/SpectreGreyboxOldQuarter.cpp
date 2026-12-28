// Star Wars: The Spectre - greybox level for Coruscant's old quarter: the crew's flat, and the doors that their own stories lead to (GDD 3).

#include "SpectreGreyboxRooms.h"

#define LOCTEXT_NAMESPACE "SpectreGreyboxOldQuarter"

bool SpectreGreybox::BuildOldQuarter(const FPalette& P)
{
	const FLinearColor Warm(1.f, 0.72f, 0.42f);
	const FLinearColor Cold(0.5f, 0.65f, 1.f);
	const FLinearColor Coat(0.24f, 0.2f, 0.18f);
	const FLinearColor TovanColour(0.45f, 0.36f, 0.24f), MiraColour(0.62f, 0.66f, 0.6f), NiraColour(0.2f, 0.05f, 0.1f), ArenColour(0.2f, 0.24f, 0.36f), SellaColour(0.16f, 0.3f, 0.34f);
	const FLinearColor RaxenColour(0.24f, 0.34f, 0.2f), JunoColour(0.36f, 0.2f, 0.1f), BrakkColour(0.2f, 0.32f, 0.16f), KadrColour(0.16f, 0.2f, 0.24f), EloColour(0.34f, 0.3f, 0.42f);
	const FName Bandages(TEXT("C0_Bandages")), Horn(TEXT("C0_TheHorn")), Line(TEXT("C0_OneLine"));
	const FName Code(TEXT("C1_WeightOfTheCode")), Uncounted(TEXT("C2_TheUncounted")), Master(TEXT("C3_SithWithoutMaster")), Chain(TEXT("C4_CivilianChain")), Debt(TEXT("C5_DebtInTheDark"));
	const FName Safehouse(TEXT("C6_LastSafehouse")), Flight(TEXT("C7_FlightPlan")), Contract(TEXT("C8_LastContract")), Command(TEXT("C9_NoOnesCommand")), Belief(TEXT("C10_ShapeOfBelief"));
	auto With = [](FName Id) { return Condition(ESpectreConditionType::CompanionRecruited, Id); };

	FRoomMap Map(TEXT("/Game/Levels/Coruscant/L_OldQuarter"), P);
	Map.Daylight(FRotator(-7.f, 62.f, 0.f));
	Map.Start(FVector2D(-2950.f, 0.f), 0.f);
	Map.Navigation(FVector(-3100.f, -1250.f, -50.f), FVector(3300.f, 1550.f, 300.f));
	Map.Party();

	// --- The street ---
	Map.Room(TEXT("Street"), FVector2D(-3050.f, -350.f), FVector2D(2050.f, 350.f), 420.f, {
		{ ESide::South, -2100.f, 170.f, 250.f }, { ESide::South, -1350.f, 150.f, 250.f }, { ESide::South, -550.f, 180.f, 250.f }, { ESide::South, 500.f, 240.f, 280.f },
		{ ESide::North, -2150.f, 170.f, 250.f }, { ESide::North, -1400.f, 170.f, 250.f }, { ESide::North, -650.f, 170.f, 250.f }, { ESide::North, 1000.f, 220.f, 300.f },
		{ ESide::East, 0.f, 300.f, 320.f } }, {}, false);
	for (int32 Tower = 0; Tower < 12; ++Tower)
	{
		const float X = -3500.f + 640.f * Tower, Side = Tower % 2 ? -1.f : 1.f, Height = 1500.f + 700.f * ((Tower * 5) % 4);
		Map.Box(TEXT("Tower"), FVector(X, Side > 0.f ? 2300.f : -3300.f, -1200.f), FVector(X + 480.f, Side > 0.f ? 3300.f : -2300.f, Height), Tower % 3 ? P.Metal : P.DarkStone);
	}
	Map.Lamps({ FVector2D(-2500.f, 0.f), FVector2D(-1400.f, 0.f), FVector2D(-250.f, 0.f), FVector2D(900.f, 0.f), FVector2D(1750.f, 0.f) }, 370.f, Warm, 16.f, 900.f);
	for (const float X : { -2700.f, -1750.f, -100.f, 1500.f }) { Map.Box(TEXT("Street_Crate"), FVector(X, 230.f, 0.f), FVector(X + 130.f, 345.f, 110.f), P.Rust); }
	for (const float X : { -1000.f, 80.f, 1250.f }) { Map.Box(TEXT("Street_Bench"), FVector(X, -345.f, 0.f), FVector(X + 220.f, -285.f, 48.f), P.Cloth); }
	Map.Terminal(FVector2D(-3000.f, -260.f), 0.f, TEXT("TravelTerminal"));
	Map.Crowd(TEXT("Commuter"), { FVector(-1900.f, -250.f, 60.f), FVector(-300.f, 260.f, -70.f), FVector(1400.f, -200.f, 170.f) }, Coat);
	// Raxen's boxes. They are small, and grey, and there is a friendly light on each.
	const TArray<FSpectreCondition> Boxes = { AtStage(Safehouse, TEXT("Boxes")) };
	const FText Box = LOCTEXT("Box", "Take the grey box");
	Map.Clue(TEXT("Prop_BoxLedge"), FVector(-1010.f, -300.f, 50.f), FVector(-975.f, -282.f, 72.f), P.GlowGreen, Box, TEXT("Safehouse.BoxFound"), Boxes);
	Map.Clue(TEXT("Prop_BoxDrain"), FVector(190.f, 326.f, 20.f), FVector(230.f, 348.f, 50.f), P.GlowGreen, Box, TEXT("Safehouse.BoxFound"), Boxes);
	Map.Clue(TEXT("Prop_BoxLamp"), FVector(1700.f, -348.f, 110.f), FVector(1735.f, -326.f, 140.f), P.GlowGreen, Box, TEXT("Safehouse.BoxFound"), Boxes);
	Map.Fight(TEXT("Encounter.Old.Trackers"), AtStage(Safehouse, TEXT("Trackers")),
		{ Map.At(TEXT("QuarterKnife"), 700.f, 100.f, 180.f), Map.At(TEXT("QuarterGun"), 1000.f, -120.f, 180.f), Map.At(TEXT("QuarterGun"), 900.f, 180.f, 180.f) },
		{ Map.At(TEXT("QuarterKnife"), 1700.f, 60.f, 180.f), Map.At(TEXT("QuarterBrute"), 1850.f, -60.f, 180.f) });
	Map.Talker(TEXT("Raxen"), FVector2D(500.f, 120.f), -140.f, RaxenColour, TEXT("RaxenDecide"), { AtStage(Safehouse, TEXT("Decide")) });
	Map.FightWhile(TEXT("Encounter.Old.Pawn"), { AtStage(Horn, TEXT("Find")), Flagged(TEXT("Horn_Threatened")) }, { Map.At(TEXT("QuarterBrute"), -1150.f, 60.f, 180.f), Map.At(TEXT("QuarterKnife"), -1050.f, -160.f, 180.f) });

	// --- The flat. Nobody lives here on their own. ---
	Map.Room(TEXT("Flat"), FVector2D(-2550.f, 400.f), FVector2D(-1800.f, 1150.f), 300.f, { { ESide::South, -2150.f, 170.f, 250.f } });
	Map.Lamps({ FVector2D(-2350.f, 700.f), FVector2D(-1980.f, 900.f) }, 265.f, Warm, 7.f, 520.f);
	Map.Box(TEXT("Flat_Table"), FVector(-2270.f, 720.f, 0.f), FVector(-2090.f, 840.f, 76.f), P.Rust);
	Map.Box(TEXT("Flat_Kettle"), FVector(-2200.f, 760.f, 76.f), FVector(-2175.f, 785.f, 100.f), P.Metal);
	Map.Box(TEXT("Flat_Bed"), FVector(-2545.f, 1040.f, 0.f), FVector(-2320.f, 1145.f, 45.f), P.Cloth);
	Map.Box(TEXT("Flat_Shelf"), FVector(-1840.f, 420.f, 0.f), FVector(-1802.f, 640.f, 190.f), P.Rust);
	// At the end of their own stories they are out in the quarter, so nobody stands in two places at once.
	struct FTenant { const TCHAR* Id; FVector2D At; float Yaw; const FLinearColor& Colour; FName Quest; const TCHAR* Out; };
	const FTenant Tenants[] = { { TEXT("Tovan"), { -2480.f, 520.f }, 60.f, TovanColour, Code, TEXT("Master") }, { TEXT("Mira"), { -2320.f, 860.f }, -40.f, MiraColour, Uncounted, TEXT("Decide") }, { TEXT("Nira"), { -1870.f, 760.f }, 180.f, NiraColour, Master, TEXT("Decide") }, { TEXT("Aren"), { -1900.f, 480.f }, 150.f, ArenColour, Chain, TEXT("Decide") },
		{ TEXT("Sella"), { -2020.f, 1090.f }, -100.f, SellaColour, Debt, TEXT("Decide") }, { TEXT("Raxen"), { -1860.f, 1060.f }, -140.f, RaxenColour, Safehouse, TEXT("Decide") }, { TEXT("Juno"), { -2170.f, 1090.f }, -90.f, JunoColour, Flight, TEXT("Decide") }, { TEXT("Brakk"), { -2480.f, 720.f }, 0.f, BrakkColour, Contract, TEXT("Decide") },
		{ TEXT("Kadr"), { -2370.f, 460.f }, 90.f, KadrColour, Command, TEXT("Decide") }, { TEXT("Elo"), { -2470.f, 930.f }, -30.f, EloColour, Belief, TEXT("Jorad") } };
	for (const FTenant& One : Tenants) { Map.Talker(One.Id, One.At, One.Yaw, One.Colour, FName(FString(TEXT("Flat")) + One.Id), { With(One.Id), Condition(ESpectreConditionType::CompanionInParty, One.Id, NAME_None, true), AtStage(One.Quest, One.Out, true) }); }
	Map.Prop(TEXT("Prop_Letters"), FVector(-1838.f, 480.f, 192.f), FVector(-1806.f, 560.f, 206.f), P.GlowWhite, LOCTEXT("Letters", "Look through the letters"), TEXT("FlatLetters"), {});

	// --- The clinic ---
	Map.Room(TEXT("Clinic"), FVector2D(-2550.f, -1000.f), FVector2D(-1700.f, -400.f), 300.f, { { ESide::North, -2100.f, 170.f, 250.f }, { ESide::South, -1850.f, 150.f, 240.f } });
	Map.Lamps({ FVector2D(-2350.f, -700.f), FVector2D(-1900.f, -700.f) }, 265.f, FLinearColor(0.85f, 0.95f, 1.f), 9.f, 600.f);
	for (int32 Bed = 0; Bed < 4; ++Bed) { Map.Box(TEXT("Clinic_Bed"), FVector(-2520.f + 160.f * Bed, -990.f, 0.f), FVector(-2430.f + 160.f * Bed, -790.f, 55.f), P.GlowWhite); }
	const TArray<FSpectreCondition> Asking = { AtStage(Uncounted, TEXT("Ask")) };
	Map.Talker(TEXT("PatientOld"), FVector2D(-2475.f, -740.f), 90.f, FLinearColor(0.6f, 0.6f, 0.55f), TEXT("PatientOld"), Asking);
	Map.Talker(TEXT("PatientYoung"), FVector2D(-2315.f, -740.f), 90.f, FLinearColor(0.5f, 0.58f, 0.6f), TEXT("PatientYoung"), Asking);
	Map.Talker(TEXT("PatientSilent"), FVector2D(-2155.f, -740.f), 90.f, FLinearColor(0.55f, 0.5f, 0.5f), TEXT("PatientSilent"), Asking);
	Map.Talker(TEXT("Mira"), FVector2D(-1960.f, -520.f), 110.f, MiraColour, TEXT("MiraClinic"), { AtStage(Bandages, TEXT("Deliver")) });
	Map.Talker(TEXT("Mira"), FVector2D(-1960.f, -520.f), 110.f, MiraColour, TEXT("MiraQuarter"), { Condition(ESpectreConditionType::QuestCompleted, Bandages), Condition(ESpectreConditionType::CompanionRecruited, TEXT("Mira"), NAME_None, true) });
	Map.Room(TEXT("Records"), FVector2D(-2050.f, -1400.f), FVector2D(-1650.f, -1050.f), 270.f, { { ESide::North, -1850.f, 150.f, 240.f } });
	Map.Lamp(FVector(-1850.f, -1230.f, 235.f), Warm, 5.f, 380.f);
	Map.Box(TEXT("Records_Desk"), FVector(-1960.f, -1395.f, 0.f), FVector(-1740.f, -1320.f, 78.f), P.Rust);
	Map.Prop(TEXT("Prop_Reports"), FVector(-1910.f, -1385.f, 78.f), FVector(-1790.f, -1330.f, 92.f), P.Cloth, LOCTEXT("Reports", "Read the reports"), TEXT("UncountedReports"), { AtStage(Uncounted, TEXT("Records")) });
	Map.Talker(TEXT("Mira"), FVector2D(-1720.f, -1180.f), 160.f, MiraColour, TEXT("UncountedDecide"), { AtStage(Uncounted, TEXT("Decide")) });

	// --- The room behind the shutters ---
	Map.Room(TEXT("Relay"), FVector2D(-1600.f, -950.f), FVector2D(-1100.f, -400.f), 270.f, { { ESide::North, -1350.f, 150.f, 250.f } });
	Map.Lamp(FVector(-1350.f, -680.f, 235.f), Cold, 6.f, 480.f);
	const TCHAR* Reels[] = { TEXT("One"), TEXT("Two"), TEXT("Three") };
	for (int32 Reel = 0; Reel < 3; ++Reel)
	{
		const float X = -1540.f + 150.f * Reel;
		Map.Box(TEXT("Relay_Rack"), FVector(X, -945.f, 0.f), FVector(X + 110.f, -890.f, 180.f), P.Black);
		Map.Prop(FString(TEXT("Prop_Reel")) + Reels[Reel], FVector(X + 20.f, -890.f, 95.f), FVector(X + 90.f, -880.f, 150.f), P.Glow, LOCTEXT("Reel", "Listen to the reel"), FName(FString(TEXT("ChainReel")) + Reels[Reel]), { AtStage(Chain, TEXT("Room")) });
	}
	Map.Door(TEXT("Door_Relay"), FVector(-1425.f, -390.f, 0.f), FVector(-1275.f, -360.f, 250.f), FVector(145.f, 0.f, 0.f), { Condition(ESpectreConditionType::QuestActive, Chain) });
	Map.Fight(TEXT("Encounter.Old.Relay"), AtStage(Chain, TEXT("Caught")), { Map.At(TEXT("Agent"), -1100.f, 60.f, -160.f), Map.At(TEXT("Agent"), -1650.f, 140.f, -40.f) }, { Map.At(TEXT("Agent"), -950.f, -200.f, 160.f), Map.At(TEXT("QuarterBrute"), -1000.f, 80.f, 180.f) });
	Map.Talker(TEXT("Aren"), FVector2D(-1180.f, -560.f), 160.f, ArenColour, TEXT("ChainDecide"), { AtStage(Chain, TEXT("Decide")) });

	// --- The Grounded, where pilots go who no longer fly ---
	Map.Room(TEXT("Grounded"), FVector2D(-1050.f, -1200.f), FVector2D(-50.f, -400.f), 300.f, { { ESide::North, -550.f, 180.f, 250.f } });
	Map.Lamps({ FVector2D(-800.f, -800.f), FVector2D(-300.f, -800.f) }, 265.f, FLinearColor(1.f, 0.5f, 0.3f), 9.f, 620.f);
	Map.Box(TEXT("Grounded_Bar"), FVector(-1000.f, -1100.f, 0.f), FVector(-930.f, -600.f, 105.f), P.Bronze);
	for (const FVector2D& Table : { FVector2D(-700.f, -1000.f), FVector2D(-420.f, -980.f), FVector2D(-160.f, -640.f) }) { Map.Column(TEXT("Grounded_Table"), Table, 95.f, 0.f, 75.f, P.Rust); }
	Map.Talker(TEXT("Teck"), FVector2D(-700.f, -880.f), 90.f, FLinearColor(0.3f, 0.26f, 0.2f), TEXT("FlightTeck"), { AtStage(Flight, TEXT("Bar")) });
	Map.Prop(TEXT("Prop_Photo"), FVector(-560.f, -1198.f, 120.f), FVector(-470.f, -1188.f, 185.f), P.GlowWhite, LOCTEXT("Photo", "Look at the picture"), TEXT("FlightPhoto"), { AtStage(Flight, TEXT("Bar")) });
	Map.Fight(TEXT("Encounter.Old.Squadron"), AtStage(Flight, TEXT("Others")), { Map.At(TEXT("QuarterFist"), -300.f, -900.f, 160.f), Map.At(TEXT("QuarterFist"), -800.f, -560.f, -40.f), Map.At(TEXT("QuarterFist"), -200.f, -780.f, 170.f), Map.At(TEXT("QuarterBrute"), -550.f, -480.f, -90.f) });
	Map.Talker(TEXT("Juno"), FVector2D(-420.f, -820.f), 100.f, JunoColour, TEXT("FlightDecide"), { AtStage(Flight, TEXT("Decide")) });
	Map.Talker(TEXT("Dral"), FVector2D(-160.f, -760.f), 120.f, KadrColour, TEXT("ClansDral"), { AtStage(Command, TEXT("Ask")) });

	// --- The yard ---
	Map.Room(TEXT("Yard"), FVector2D(0.f, -1200.f), FVector2D(1100.f, -400.f), 340.f, { { ESide::North, 500.f, 240.f, 280.f } }, {}, false);
	Map.Lamp(FVector(550.f, -800.f, 320.f), Cold, 14.f, 800.f);
	Map.Box(TEXT("Yard_Trough"), FVector(420.f, -1180.f, 0.f), FVector(700.f, -1090.f, 60.f), P.Rust);
	Map.Prop(TEXT("Prop_Axe"), FVector(500.f, -1090.f, 5.f), FVector(620.f, -1070.f, 45.f), P.Cloth, LOCTEXT("Axe", "Unwrap what's under the trough"), TEXT("RelicRunes"), { AtStage(Contract, TEXT("Runes")) });
	for (const FVector2D& Pile : { FVector2D(180.f, -700.f), FVector2D(900.f, -760.f) }) { Map.Box(TEXT("Yard_Pile"), FVector(Pile - FVector2D(70.f, 70.f), 0.f), FVector(Pile + FVector2D(70.f, 70.f), 120.f), P.Metal); }
	Map.Fight(TEXT("Encounter.Old.Hunters"), AtStage(Contract, TEXT("Hunters")), { Map.At(TEXT("QuarterGun"), 380.f, -470.f, -90.f), Map.At(TEXT("QuarterKnife"), 560.f, -520.f, -90.f), Map.At(TEXT("QuarterBrute"), 700.f, -480.f, -90.f) }, { Map.At(TEXT("QuarterGun"), 460.f, -300.f, -90.f), Map.At(TEXT("QuarterLance"), 540.f, -260.f, -90.f) });
	Map.Talker(TEXT("Brakk"), FVector2D(560.f, -900.f), 90.f, BrakkColour, TEXT("RelicDecide"), { AtStage(Contract, TEXT("Decide")) });

	// --- Slate and Daughter ---
	Map.Room(TEXT("Pawn"), FVector2D(-1750.f, 400.f), FVector2D(-1100.f, 950.f), 280.f, { { ESide::South, -1400.f, 170.f, 250.f } });
	Map.Lamp(FVector(-1420.f, 680.f, 245.f), Warm, 7.f, 520.f);
	Map.Box(TEXT("Pawn_Counter"), FVector(-1560.f, 780.f, 0.f), FVector(-1200.f, 830.f, 105.f), P.Bronze);
	for (int32 Shelf = 0; Shelf < 6; ++Shelf) { Map.Decor(TEXT("Pawn_Wares"), FVector(-1745.f, 460.f + 75.f * Shelf, 40.f + 28.f * (Shelf % 3)), FVector(-1710.f, 505.f + 75.f * Shelf, 90.f + 28.f * (Shelf % 3)), Shelf % 2 ? P.Bronze : P.Glass); }
	Map.Talker(TEXT("Slate"), FVector2D(-1380.f, 885.f), -90.f, FLinearColor(0.3f, 0.34f, 0.3f), TEXT("PawnSlate"));
	Map.Prop(TEXT("Prop_Horn"), FVector(-1240.f, 402.f, 130.f), FVector(-1140.f, 418.f, 175.f), P.Bronze, LOCTEXT("Horn", "Look at the horn"), TEXT("PawnHorn"), { AtStage(Horn, TEXT("Find")) });
	Map.Prop(TEXT("Prop_LetterBox"), FVector(-1190.f, 780.f, 105.f), FVector(-1130.f, 830.f, 135.f), P.Rust, LOCTEXT("LetterBox", "Search the box of letters"), TEXT("NiraLetter"), { AtStage(Master, TEXT("Letter")) });

	// --- The printing office ---
	Map.Room(TEXT("Print"), FVector2D(-1050.f, 400.f), FVector2D(-250.f, 1050.f), 290.f, { { ESide::South, -650.f, 170.f, 250.f } });
	Map.Lamps({ FVector2D(-850.f, 720.f), FVector2D(-420.f, 720.f) }, 255.f, Warm, 7.f, 520.f);
	Map.Box(TEXT("Print_Press"), FVector(-980.f, 860.f, 0.f), FVector(-760.f, 1030.f, 190.f), P.Black);
	Map.Box(TEXT("Print_Bench"), FVector(-640.f, 980.f, 0.f), FVector(-320.f, 1045.f, 85.f), P.Rust);
	const TArray<FSpectreCondition> Proofs = { AtStage(Belief, TEXT("Proofs")) };
	Map.Prop(TEXT("Prop_ProofOld"), FVector(-620.f, 985.f, 85.f), FVector(-540.f, 1035.f, 95.f), P.Cloth, LOCTEXT("ProofOld", "Read the first proof"), TEXT("BeliefOld"), Proofs);
	Map.Prop(TEXT("Prop_ProofNew"), FVector(-420.f, 985.f, 85.f), FVector(-340.f, 1035.f, 95.f), P.GlowWhite, LOCTEXT("ProofNew", "Read the second proof"), TEXT("BeliefNew"), Proofs);
	Map.Talker(TEXT("Elo"), FVector2D(-700.f, 820.f), -90.f, EloColour, TEXT("EloPrint"), { Condition(ESpectreConditionType::CompanionRecruited, TEXT("Elo"), NAME_None, true) });
	Map.Talker(TEXT("Jorad"), FVector2D(-480.f, 760.f), -110.f, FLinearColor(0.36f, 0.34f, 0.3f), TEXT("BeliefJorad"), { AtStage(Belief, TEXT("Jorad")) });
	Map.Npc(TEXT("Elo"), FVector2D(-340.f, 640.f), 150.f, EloColour, { AtStage(Belief, TEXT("Jorad")) }, {});

	// --- The chapel ---
	Map.Room(TEXT("Chapel"), FVector2D(450.f, 400.f), FVector2D(1550.f, 1500.f), 460.f, { { ESide::South, 1000.f, 220.f, 300.f } });
	Map.Lamps({ FVector2D(1000.f, 700.f), FVector2D(1000.f, 1200.f) }, 400.f, Warm, 9.f, 760.f);
	Map.Box(TEXT("Chapel_Altar"), FVector(880.f, 1400.f, 0.f), FVector(1120.f, 1470.f, 100.f), P.Stone);
	for (int32 Row = 0; Row < 4; ++Row) { for (const float Side : { -1.f, 1.f }) { Map.Box(TEXT("Chapel_Bench"), FVector(1000.f + Side * 280.f - 140.f, 640.f + 170.f * Row, 0.f), FVector(1000.f + Side * 280.f + 140.f, 685.f + 170.f * Row, 95.f), P.Rust); } }
	for (int32 Candle = 0; Candle < 6; ++Candle) { Map.Column(TEXT("Chapel_Candle"), FVector2D(1510.f, 620.f + 140.f * Candle), 22.f, 0.f, 105.f, P.Bronze); Map.Decor(TEXT("Chapel_Flame"), FVector(1503.f, 613.f + 140.f * Candle, 106.f), FVector(1517.f, 627.f + 140.f * Candle, 122.f), P.GlowOrange); }
	Map.Prop(TEXT("Prop_Candle"), FVector(1486.f, 885.f, 40.f), FVector(1498.f, 915.f, 100.f), P.Cloth, LOCTEXT("Candle", "Look behind the third candle"), TEXT("EloCandle"), { AtStage(Line, TEXT("Fetch")) });
	Map.Watcher(FVector(1360.f, 1390.f, 0.f), 180.f, FVector2D(-240.f, 0.f), FVector2D(1000.f, 520.f), 90.f, { AtStage(Line, TEXT("Fetch")) });
	Map.Watcher(FVector(620.f, 560.f, 0.f), 90.f, FVector2D(0.f, 760.f), FVector2D(1000.f, 520.f), 90.f, { AtStage(Line, TEXT("Fetch")) });
	Map.Talker(TEXT("Ilka"), FVector2D(780.f, 1330.f), -70.f, FLinearColor(0.4f, 0.32f, 0.28f), TEXT("CodeIlka"), { Condition(ESpectreConditionType::QuestActive, Code) });
	Map.Prop(TEXT("Prop_List"), FVector(454.f, 1000.f, 90.f), FVector(466.f, 1200.f, 240.f), P.Black, LOCTEXT("List", "Read the names on the wall"), TEXT("CodeList"), {});
	Map.Fight(TEXT("Encounter.Old.List"), AtStage(Code, TEXT("Hold")), { Map.At(TEXT("Agent"), 900.f, 520.f, 90.f), Map.At(TEXT("Agent"), 1100.f, 520.f, 90.f), Map.At(TEXT("QuarterLance"), 1000.f, 470.f, 90.f), Map.At(TEXT("QuarterKnife"), 1000.f, 580.f, 90.f) });
	Map.Talker(TEXT("Bren"), FVector2D(1180.f, 560.f), 100.f, FLinearColor(0.3f, 0.28f, 0.24f), TEXT("CodeBren"), { AtStage(Code, TEXT("Master")) });
	Map.Npc(TEXT("Tovan"), FVector2D(1060.f, 680.f), -50.f, TovanColour, { AtStage(Code, TEXT("Master")) }, {});

	// --- The warehouse at the end of the street, which has had several owners ---
	// Nobody in there shoots across the whole quarter.
	const FBox InWarehouse(FVector(2060.f, -700.f, -50.f), FVector(3300.f, 700.f, 400.f));
	Map.Room(TEXT("Warehouse"), FVector2D(2100.f, -650.f), FVector2D(3250.f, 650.f), 400.f, { { ESide::West, 0.f, 300.f, 320.f } });
	Map.Lamps({ FVector2D(2400.f, -250.f), FVector2D(2900.f, 250.f) }, 350.f, Cold, 12.f, 760.f);
	for (const FVector2D& Stack : { FVector2D(2420.f, 340.f), FVector2D(2640.f, -380.f), FVector2D(2860.f, 60.f) }) { Map.Box(TEXT("Warehouse_Stack"), FVector(Stack - FVector2D(90.f, 90.f), 0.f), FVector(Stack + FVector2D(90.f, 90.f), 150.f), P.Rust); }
	Map.Box(TEXT("Warehouse_Carpet"), FVector(2960.f, -620.f, 0.f), FVector(3240.f, -260.f, 3.f), P.Cloth);
	Map.Box(TEXT("Warehouse_Desk"), FVector(3090.f, -540.f, 0.f), FVector(3160.f, -340.f, 78.f), P.Bronze);
	Map.Fight(TEXT("Encounter.Old.Collectors"), AtStage(Master, TEXT("Collect")), { Map.At(TEXT("SithInitiate"), 2900.f, -200.f, 180.f), Map.At(TEXT("SithInitiate"), 2900.f, 300.f, 180.f), Map.At(TEXT("SithTrooper"), 3100.f, 0.f, 180.f) }, { Map.At(TEXT("SithWarrior"), 2250.f, 0.f, 0.f) })->StartsIn = InWarehouse;
	Map.Talker(TEXT("Nira"), FVector2D(2900.f, 420.f), -150.f, NiraColour, TEXT("NiraDecide"), { AtStage(Master, TEXT("Decide")) });
	Map.Fight(TEXT("Encounter.Old.Crew"), AtStage(Debt, TEXT("Crew")), { Map.At(TEXT("QuarterGun"), 3050.f, 200.f, 180.f), Map.At(TEXT("QuarterKnife"), 2750.f, 200.f, 180.f), Map.At(TEXT("QuarterBrute"), 2850.f, -200.f, 180.f) }, { Map.At(TEXT("QuarterGun"), 3100.f, -150.f, 180.f) })->StartsIn = InWarehouse;
	Map.Talker(TEXT("Sella"), FVector2D(3000.f, 300.f), 180.f, SellaColour, TEXT("SellaDecide"), { AtStage(Debt, TEXT("Decide")) });
	Map.Fight(TEXT("Encounter.Old.Sellers"), AtStage(Command, TEXT("Sellers")), { Map.At(TEXT("Agent"), 2900.f, 300.f, 180.f), Map.At(TEXT("QuarterLance"), 2760.f, -80.f, 180.f) }, { Map.At(TEXT("Agent"), 3120.f, 100.f, 180.f), Map.At(TEXT("QuarterKnife"), 3080.f, 420.f, 180.f) })->StartsIn = InWarehouse;
	Map.Talker(TEXT("Kadr"), FVector2D(2950.f, 400.f), 180.f, KadrColour, TEXT("ClansDecide"), { AtStage(Command, TEXT("Decide")) });
	Map.Crowd(TEXT("ClanEnvoy"), { FVector(3120.f, 480.f, -140.f), FVector(3140.f, 330.f, 170.f) }, FLinearColor(0.3f, 0.2f, 0.16f));
	return Map.Save();
}

#undef LOCTEXT_NAMESPACE
