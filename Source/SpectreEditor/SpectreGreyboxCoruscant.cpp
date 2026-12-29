// Star Wars: The Spectre - greybox levels for the Coruscant hub and the first steps with each faction (GDD 4.2 to 5.6).

#include "SpectreGreyboxEndings.h"
#include "SpectreGreyboxRooms.h"

#define LOCTEXT_NAMESPACE "SpectreGreyboxCoruscant"

namespace
{
	/** Once the New Order is founded and the traitors are known, he has something to ask instead of something to found. */
	TArray<FSpectreConditionalDialogue> JoradSpeaks()
	{
		FSpectreCondition Founded;
		Founded.Type = ESpectreConditionType::FactionInitiated;
		Founded.Faction = ESpectreFaction::NewOrder;
		return { { { Founded, SpectreGreybox::Finished(TEXT("M8_1_ReturnToCoruscant")) }, TEXT("JoradChoice") }, { {}, TEXT("JoradNewOrder") } };
	}
}

/** The Temple workshop, the trial hall behind it, and the small court where Jorad takes his walks (GDD 4.2, 4.3). */
bool SpectreGreybox::BuildTempleWorkshop(const FPalette& P)
{
	const FName Blade(TEXT("M4_2_BuildALightsaber"));
	const FName Trials(TEXT("M4_3_JediTrials"));
	const FLinearColor Warm(1.f, 0.82f, 0.6f);
	const FLinearColor Ghost(0.15f, 0.45f, 0.8f);

	FRoomMap Map(TEXT("/Game/Levels/Coruscant/L_TempleWorkshop"), P);
	Map.Daylight(FRotator(-32.f, 70.f, 0.f));
	Map.Start(FVector2D(-450.f, 0.f), 0.f);

	// --- Workshop ---
	Map.Room(TEXT("Workshop"), FVector2D(-600.f, -400.f), FVector2D(600.f, 400.f), 400.f, { { ESide::South, -100.f, 220.f } }, { ESide::East });
	Map.Lamps({ FVector2D(-300.f, 0.f), FVector2D(300.f, 0.f) }, 360.f, Warm, 30.f, 900.f);
	Map.LampWhen(FVector(50.f, 300.f, 240.f), Warm, 10.f, 400.f, {});
	Map.PanelProp(TEXT("Prop_Bench"), FVector(-150.f, 310.f, 0.f), FVector(250.f, 390.f, 92.f), P.Bronze, LOCTEXT("Bench", "Work at the bench"), TEXT("Workshop"), { StageDone(Blade, TEXT("FirstHilt")) });
	Map.Decor(TEXT("Bench_Tray"), FVector(-110.f, 330.f, 92.f), FVector(-10.f, 375.f, 97.f), P.Glow);
	Map.Box(TEXT("Shelf"), FVector(-560.f, 360.f, 0.f), FVector(-250.f, 398.f, 230.f), P.Bronze);
	Map.Column(TEXT("Stool"), FVector2D(-220.f, 280.f), 45.f, 0.f, 48.f, P.Bronze);
	Map.Talker(TEXT("WorkshopKeeper"), FVector2D(340.f, 250.f), -160.f, FLinearColor(0.4f, 0.26f, 0.14f), TEXT("WorkshopKeeper"));
	// Mira, who is stealing bandages (GDD 3). The crates carry a green cross that could be a smudge.
	const FName Bandages(TEXT("C0_Bandages"));
	Map.Talker(TEXT("Mira"), FVector2D(-470.f, 150.f), -20.f, FLinearColor(0.42f, 0.46f, 0.4f), TEXT("MiraTemple"), { Condition(ESpectreConditionType::CompanionRecruited, TEXT("Mira"), NAME_None, true), StageDone(Blade, TEXT("FirstHilt")), StageDone(Bandages, TEXT("Crates"), true) });
	const FVector Crates[] = { FVector(480.f, -380.f, 0.f), FVector(520.f, -250.f, 0.f), FVector(-590.f, 200.f, 0.f) };
	for (int32 Crate = 0; Crate < UE_ARRAY_COUNT(Crates); ++Crate)
	{
		Map.Clue(FString::Printf(TEXT("Crate_%d"), Crate + 1), Crates[Crate], Crates[Crate] + FVector(75.f, 75.f, 60.f), P.Bronze, LOCTEXT("Crate", "Take the crate with the green smudge"), TEXT("Mira.CrateTaken"), { AtStage(Bandages, TEXT("Crates")) });
	}
	Map.Terminal(FVector2D(-540.f, -330.f), 90.f, TEXT("TravelReturn"));

	// --- Court, outside the Temple wall ---
	Map.Room(TEXT("Court"), FVector2D(-600.f, -1150.f), FVector2D(400.f, -450.f), 330.f, {}, { ESide::North }, false);
	Map.Column(TEXT("Court_Tree"), FVector2D(-350.f, -900.f), 60.f, 0.f, 260.f, P.Bronze);
	Map.Column(TEXT("Court_Pool"), FVector2D(150.f, -850.f), 260.f, 0.f, 22.f, P.Glass);
	for (int32 Tower = 0; Tower < 9; ++Tower)
	{
		const float X = -4200.f + Tower * 1000.f;
		Map.Box(TEXT("Skyline"), FVector(X, -6500.f - 600.f * (Tower % 3), -2000.f), FVector(X + 520.f, -5900.f - 600.f * (Tower % 3), 900.f + 420.f * ((Tower * 5) % 4)), P.Hull);
	}
	Map.Npc(TEXT("Jorad"), FVector2D(-60.f, -820.f), 80.f, FLinearColor(0.5f, 0.44f, 0.32f), { IsFlagged(TEXT("Jorad_Heard_JediTooPolitical")) }, JoradSpeaks())
		->PresentWhen->Alternatives = { IsFlagged(TEXT("Jorad_Heard_AskedForAlternative")) };

	// --- Trial hall ---
	Map.Room(TEXT("Hall"), FVector2D(650.f, -900.f), FVector2D(2450.f, 900.f), 700.f, { { ESide::West, 0.f, 300.f, 320.f } });
	Map.Lamps({ FVector2D(1100.f, -500.f), FVector2D(1100.f, 500.f), FVector2D(2000.f, -500.f), FVector2D(2000.f, 500.f) }, 640.f, Warm, 55.f, 1500.f);
	for (const float X : { 850.f, 1550.f, 2250.f })
	{
		for (const float Y : { -760.f, 760.f }) { Map.Column(TEXT("Hall_Pillar"), FVector2D(X, Y), 90.f, 0.f, 700.f, P.Stone); }
	}
	Map.Column(TEXT("Hall_Ring"), FVector2D(1550.f, 0.f), 1240.f, 0.f, 3.f, P.Bronze);
	Map.Column(TEXT("Hall_Floor"), FVector2D(1550.f, 0.f), 1160.f, 0.f, 5.f, P.DarkStone);
	Map.Npc(TEXT("Rhyne"), FVector2D(850.f, 430.f), -120.f, FLinearColor(0.55f, 0.5f, 0.42f), {}, {
		{ { AtStage(Trials, TEXT("Knighthood")) }, TEXT("RhyneKnighting") },
		{ {}, TEXT("RhyneTrials") } });
	Map.Navigation(FVector(-600.f, -1150.f, -50.f), FVector(2700.f, 900.f, 300.f));
	auto Beaten = [&](const TCHAR* Objective, bool bNot = false) { return Condition(ESpectreConditionType::ObjectiveCompleted, Trials, Objective, bNot); };
	Map.FightWhile(TEXT("Encounter.Trials.Duelist"), { AtStage(Trials, TEXT("Projections")), Beaten(TEXT("Duelist"), true) }, { Map.At(TEXT("TrialProjection"), 1450.f, 0.f, 180.f) })->bExplainsControls = true;
	Map.FightWhile(TEXT("Encounter.Trials.Pair"), { AtStage(Trials, TEXT("Projections")), Beaten(TEXT("Duelist")), Beaten(TEXT("Pair"), true) }, { Map.At(TEXT("TrialProjection"), 1850.f, -330.f, 180.f), Map.At(TEXT("TrialProjection"), 1850.f, 330.f, 180.f) });
	Map.FightWhile(TEXT("Encounter.Trials.Marksman"), { AtStage(Trials, TEXT("Projections")), Beaten(TEXT("Pair")), Beaten(TEXT("Marksman"), true) }, { Map.At(TEXT("TrialMarksman"), 2330.f, 0.f, 180.f) });
	Map.Npc(TEXT("Selan"), FVector2D(1150.f, 560.f), -110.f, FLinearColor(0.34f, 0.4f, 0.5f), { AtStage(Trials, TEXT("Duel"), true) }, { { {}, TEXT("SelanChallenge") } });
	Map.Fight(TEXT("Encounter.Trials.Duel"), AtStage(Trials, TEXT("Duel")), { Map.At(TEXT("Selan"), 1700.f, 0.f, 180.f) });
	Map.Droids(FVector2D(1550.f, 0.f), 620.f, 720.f, NAME_None, TEXT("Trials.RemotesSurvived"), { AtStage(Trials, TEXT("Remotes")) });
	Map.Box(TEXT("TrialDoor_Frame"), FVector(2400.f, -760.f, 0.f), FVector(2450.f, -440.f, 320.f), P.Bronze);
	Map.Prop(TEXT("Prop_TrialDoor"), FVector(2385.f, -710.f, 0.f), FVector(2405.f, -490.f, 270.f), P.Metal, LOCTEXT("TrialDoor", "Take your place at the door"), TEXT("TrialDoor"), { AtStage(Trials, TEXT("Judgement")) });
	return Map.Save();
}

/** The hub: a loud hall under the Temple with shops, stalls, three berths and too many people who are listening (GDD 5.1). */
bool SpectreGreybox::BuildCrossroads(const FPalette& Base)
{
	FPalette P = Base;
	P.Stone = Base.Hull;
	const FName Tarin(TEXT("M5_5c_TarinVale"));
	const FLinearColor Amber(1.f, 0.7f, 0.36f);
	const FLinearColor Teal(0.3f, 0.85f, 1.f);
	const FLinearColor Pink(1.f, 0.35f, 0.55f);

	FRoomMap Map(TEXT("/Game/Levels/Coruscant/L_Crossroads"), P);
	Map.Indoors(-0.4f, 1.6f, 0.6f);
	Map.Start(FVector2D(-1250.f, 0.f), 0.f);
	Map.Navigation(FVector(-1350.f, -1750.f, -50.f), FVector(3050.f, 1450.f, 300.f));
	Map.Party();

	Map.Room(TEXT("Lift"), FVector2D(-1350.f, -200.f), FVector2D(-1050.f, 200.f), 320.f, {}, { ESide::East });
	Map.Lamp(FVector(-1200.f, 0.f, 290.f), Teal, 12.f, 500.f);

	// --- The hall ---
	Map.Room(TEXT("Hall"), FVector2D(-1000.f, -900.f), FVector2D(1400.f, 900.f), 650.f, {
		{ ESide::West, 0.f, 240.f, 280.f }, { ESide::South, -500.f, 300.f, 300.f }, { ESide::North, -750.f, 200.f, 260.f } }, { ESide::East });
	Map.Trigger(TEXT("Crossroads.Arrived"), FVector(-1000.f, -300.f, 0.f), FVector(-700.f, 300.f, 250.f));
	Map.Lamps({ FVector2D(-600.f, -300.f), FVector2D(-600.f, 400.f), FVector2D(1000.f, -300.f) }, 600.f, Amber, 60.f, 1400.f);
	Map.Lamp(FVector(200.f, 0.f, 600.f), FLinearColor(1.f, 0.9f, 0.78f), 70.f, 1600.f);
	for (const float X : { -400.f, 400.f, 1000.f })
	{
		for (const float Y : { -380.f, 380.f }) { Map.Column(TEXT("Hall_Pillar"), FVector2D(X, Y), 70.f, 0.f, 650.f, P.Metal); }
	}
	Map.Terminal(FVector2D(-920.f, 330.f), 0.f, TEXT("TravelTerminal"));
	Map.Scene(TEXT("FinaleLead"), { AtStage(TEXT("M11_1_TheSpectre"), TEXT("Lead")) });

	// Shops along the north wall, each with a counter, an awning and a sign.
	struct FStall { float X; const TCHAR* Sign; FName Seller; FName Dialogue; FLinearColor Colour; FLinearColor Light; UMaterialInterface* Awning; };
	const FStall Stalls[] = {
		{ -350.f, TEXT("VENN ARMS"), TEXT("DaroVenn"), TEXT("VendorArms"), FLinearColor(0.35f, 0.16f, 0.12f), Pink, P.Hazard },
		{ 200.f, TEXT("SUPPLIES"), TEXT("SuppliesVendor"), TEXT("VendorSupplies"), FLinearColor(0.2f, 0.32f, 0.2f), Amber, P.Cloth },
		{ 750.f, TEXT("ANTIQUES"), TEXT("PartsVendor"), TEXT("VendorParts"), FLinearColor(0.3f, 0.26f, 0.36f), Teal, P.Rust } };
	for (const FStall& Stall : Stalls)
	{
		Map.Box(TEXT("Stall_Back"), FVector(Stall.X - 190.f, 860.f, 0.f), FVector(Stall.X + 190.f, 898.f, 260.f), P.Metal);
		Map.Box(TEXT("Stall_Awning"), FVector(Stall.X - 200.f, 620.f, 262.f), FVector(Stall.X + 200.f, 898.f, 274.f), Stall.Awning);
		Map.Box(TEXT("Stall_Counter"), FVector(Stall.X - 190.f, 680.f, 0.f), FVector(Stall.X + 60.f, 740.f, 100.f), P.Black);
		Map.Decor(TEXT("Stall_Goods"), FVector(Stall.X - 170.f, 690.f, 100.f), FVector(Stall.X - 90.f, 730.f, 128.f), P.Glow);
		Map.Sign(Stall.Sign, FVector(Stall.X, 615.f, 320.f), -90.f, 52.f);
		Map.Lamp(FVector(Stall.X, 760.f, 240.f), Stall.Light, 9.f, 420.f);
		Map.Talker(Stall.Seller, FVector2D(Stall.X + 125.f, 700.f), -90.f, Stall.Colour, Stall.Dialogue);
	}

	// The south side: the board, the tea stall, the noodles.
	Map.Prop(TEXT("Prop_BountyBoard"), FVector(-60.f, -900.f, 80.f), FVector(260.f, -880.f, 240.f), P.Black, LOCTEXT("Board", "Read the bounty board"), TEXT("BountyBoard"), { Active(TEXT("M8_3e_Arrest"), true) });
	Map.Prop(TEXT("Prop_ArrestNotice"), FVector(205.f, -880.f, 100.f), FVector(255.f, -876.f, 170.f), P.GlowWhite, LOCTEXT("Handwritten", "Read the handwritten notice"), TEXT("ArrestBoard"), { Active(TEXT("M8_3e_Arrest")) })->bHiddenUnlessUsable = true;
	Map.Prop(TEXT("Prop_DeadRegister"), FVector(300.f, -898.f, 90.f), FVector(370.f, -880.f, 200.f), P.GlowRed, LOCTEXT("Register", "Read the sheet"), TEXT("DeadRegister"), { Condition(ESpectreConditionType::QuestActive, TEXT("M10_5_NoOneLeft")) })->bHiddenUnlessUsable = true;
	for (int32 Notice = 0; Notice < 3; ++Notice) { Map.Decor(TEXT("Board_Notice"), FVector(-35.f + 95.f * Notice, -880.f, 110.f), FVector(40.f + 95.f * Notice, -877.f, 215.f), P.GlowOrange); }
	Map.Sign(TEXT("CONTRACTS"), FVector(100.f, -872.f, 275.f), 90.f, 40.f);
	Map.Box(TEXT("Tea_Counter"), FVector(-900.f, -760.f, 0.f), FVector(-840.f, -480.f, 100.f), P.Bronze);
	Map.Sign(TEXT("TEA"), FVector(-990.f, -620.f, 260.f), 0.f, 60.f, FColor(180, 255, 190));
	Map.Lamp(FVector(-900.f, -620.f, 220.f), FLinearColor(0.6f, 1.f, 0.65f), 7.f, 380.f);
	Map.Box(TEXT("Noodle_Counter"), FVector(560.f, -800.f, 0.f), FVector(980.f, -740.f, 105.f), P.Rust);
	Map.Sign(TEXT("NOODLES"), FVector(770.f, -890.f, 300.f), 90.f, 64.f, FColor(255, 140, 150));
	Map.Lamp(FVector(770.f, -820.f, 240.f), Pink, 10.f, 480.f);
	for (const float X : { 610.f, 770.f, 930.f }) { Map.Column(TEXT("Noodle_Stool"), FVector2D(X, -680.f), 38.f, 0.f, 60.f, P.Metal); }

	// People. Meli's table is in the far corner, from which the lift doors can be seen.
	Map.Column(TEXT("Table"), FVector2D(1240.f, 480.f), 120.f, 0.f, 76.f, P.Bronze);
	Map.Lamp(FVector(1240.f, 480.f, 230.f), Amber, 8.f, 380.f);
	Map.LooseEnd(TEXT("Meli"), { Map.At(TEXT("MeliLast"), 1130.f, 560.f, 180.f), Map.If(Flagged(TEXT("Loose_MeliQuiet"), true), Map.At(TEXT("ContractBlade"), 900.f, 200.f, 180.f)), Map.If(Flagged(TEXT("Loose_MeliQuiet"), true), Map.At(TEXT("ContractGun"), 1200.f, -250.f, 180.f)) });
	Map.Npc(TEXT("Meli"), FVector2D(1130.f, 560.f), -150.f, FLinearColor(0.46f, 0.12f, 0.3f), { Condition(ESpectreConditionType::CharacterAlive, TEXT("Meli")) }, { { { AtStage(TEXT("B4_NoLooseEnds"), TEXT("Targets")), Flagged(TEXT("Loose_MeliMet"), true) }, TEXT("LooseMeli") }, { { Flagged(TEXT("Loose_MeliBeaten")) }, TEXT("LooseMeliEnd") }, { { AtStage(TEXT("M8_1c_UnderworldLeak"), TEXT("Ask")) }, TEXT("MeliBrokers") }, { {}, TEXT("MeliSorn") } });
	// The corner table by the docks, for people who keep their backs to the wall.
	Map.Column(TEXT("Table"), FVector2D(1230.f, -690.f), 110.f, 0.f, 76.f, P.Bronze);
	Map.Talker(TEXT("NeutralCourier"), FVector2D(1320.f, -620.f), 170.f, FLinearColor(0.3f, 0.24f, 0.14f), TEXT("CourierMeeting"), { Active(TEXT("M8_1e_NeutralHands")) });
	Map.Talker(TEXT("Aren"), FVector2D(480.f, -620.f), 120.f, FLinearColor(0.2f, 0.24f, 0.36f), TEXT("ArenCrossroads"));
	Map.Npc(TEXT("Jorad"), FVector2D(-740.f, -600.f), 40.f, FLinearColor(0.5f, 0.44f, 0.32f), { IsFlagged(TEXT("Jorad_Heard_JediTooPolitical"), true), IsFlagged(TEXT("Jorad_Heard_AskedForAlternative"), true) }, JoradSpeaks());
	Map.Column(TEXT("Table"), FVector2D(620.f, 260.f), 150.f, 0.f, 76.f, P.Bronze);
	Map.Talker(TEXT("Tovan"), FVector2D(500.f, 200.f), 150.f, FLinearColor(0.45f, 0.36f, 0.24f), TEXT("TovanHub"), { Joined(TEXT("Tovan")) });
	Map.Talker(TEXT("Sella"), FVector2D(720.f, 160.f), -120.f, FLinearColor(0.16f, 0.3f, 0.34f), TEXT("SellaHub"), { Joined(TEXT("Sella")) });
	Map.Talker(TEXT("Marren"), FVector2D(-560.f, 160.f), 180.f, FLinearColor(0.4f, 0.4f, 0.42f), TEXT("OrlinLetter"), { AtStage(TEXT("M5_6_SenatorsInvitation"), TEXT("Letter")) });
	Map.Crowd(TEXT("Narrator"), { FVector(-470.f, 590.f, 80.f), FVector(80.f, 590.f, 100.f), FVector(610.f, -660.f, -90.f), FVector(930.f, -650.f, -80.f), FVector(-130.f, -430.f, 60.f), FVector(-60.f, -350.f, -120.f), FVector(1180.f, -480.f, 60.f) }, FLinearColor(0.3f, 0.27f, 0.25f));

	// --- The comm booth nobody admits to using ---
	Map.Room(TEXT("Booth"), FVector2D(-900.f, 950.f), FVector2D(-600.f, 1250.f), 300.f, {}, { ESide::South });
	Map.Lamp(FVector(-750.f, 1100.f, 270.f), FLinearColor(0.4f, 0.55f, 1.f), 8.f, 420.f);
	Map.Prop(TEXT("Prop_Comm"), FVector(-800.f, 1170.f, 0.f), FVector(-700.f, 1240.f, 120.f), P.Black, LOCTEXT("Comm", "Play the message on the end comm"), TEXT("VorunMessage"), {});
	Map.Decor(TEXT("Comm_Light"), FVector(-775.f, 1185.f, 120.f), FVector(-725.f, 1225.f, 124.f), P.GlowRed);
	Map.Sign(TEXT("COMMS"), FVector(-750.f, 890.f, 300.f), -90.f, 40.f, FColor(150, 170, 255));

	// --- The training mat (its droids use the ones of the trials) ---
	Map.Room(TEXT("Mat"), FVector2D(-950.f, -1750.f), FVector2D(-50.f, -950.f), 420.f, {}, { ESide::North });
	Map.Lamp(FVector(-500.f, -1350.f, 380.f), Teal, 30.f, 900.f);
	Map.Column(TEXT("Mat_Ring"), FVector2D(-500.f, -1380.f), 660.f, 0.f, 3.f, P.Hazard);
	Map.Column(TEXT("Mat_Floor"), FVector2D(-500.f, -1380.f), 620.f, 0.f, 5.f, P.Cloth);
	Map.Prop(TEXT("Prop_Training"), FVector(-330.f, -1010.f, 0.f), FVector(-270.f, -960.f, 130.f), P.Hazard, LOCTEXT("Training", "Use the training corner"), TEXT("TrainingCorner"), {});
	ASpectreTrainingRemotes* Droids = Map.Droids(FVector2D(-500.f, -1380.f), 330.f, 420.f, TEXT("Crossroads.Training"), TEXT("Crossroads.TrainingDone"), {});
	// They hang closer here than in the trial hall, so they shoot more slowly.
	Droids->BoltSpeed = 480.f;
	Droids->FireInterval = 1.2f;
	Droids->Seconds = 15.f;

	// --- Three berths behind the hall ---
	Map.Room(TEXT("Dockside"), FVector2D(1450.f, -1450.f), FVector2D(2050.f, 1450.f), 500.f, { { ESide::West, 0.f, 320.f, 320.f } }, { ESide::East });
	// The hall is higher than its neighbour.
	Map.Box(TEXT("Hall_Header"), FVector(1400.f, -950.f, 500.f), FVector(1450.f, 950.f, 700.f), P.Stone);
	Map.Lamps({ FVector2D(1750.f, -950.f), FVector2D(1750.f, 0.f), FVector2D(1750.f, 950.f) }, 460.f, Amber, 26.f, 1000.f);
	UMaterialInterface* const Hulls[] = { P.Hazard, P.Hull, P.Rust };
	for (int32 Berth = 0; Berth < 3; ++Berth)
	{
		const float Y = 1000.f - 1000.f * Berth;
		const FString Label = FString::Printf(TEXT("Berth%d"), Berth + 1);
		Map.Room(Label, FVector2D(2100.f, Y - 450.f), FVector2D(3050.f, Y + 450.f), 700.f, { { ESide::West, Y, 460.f, 380.f } });
		Map.Lamp(FVector(2550.f, Y, 640.f), FLinearColor(0.7f, 0.85f, 1.f), 60.f, 1200.f);
		Map.Ship(Label + TEXT("_Ship"), FVector2D(2620.f, Y), 480.f, Hulls[Berth]);
		Map.Sign(FString::FromInt(Berth + 1), FVector(2090.f, Y + 300.f, 260.f), 180.f, 130.f);
	}
	// Two ways to leave: a broker with a barge, and a captain without one (GDD 6.2).
	Map.Box(TEXT("Broker_Desk"), FVector(1480.f, 560.f, 0.f), FVector(1560.f, 720.f, 98.f), P.Hazard);
	Map.Sign(TEXT("TRANSPORT"), FVector(1456.f, 640.f, 270.f), 0.f, 40.f);
	Map.Talker(TEXT("TransportBroker"), FVector2D(1540.f, 500.f), -20.f, FLinearColor(0.44f, 0.34f, 0.1f), TEXT("BrokerPassage"));
	Map.Talker(TEXT("Juno"), FVector2D(2230.f, -800.f), 170.f, FLinearColor(0.36f, 0.2f, 0.1f), TEXT("JunoPassage"));
	const TArray<FSpectreCondition> Trail = { AtStage(Tarin, TEXT("Trail")) };
	Map.Clue(TEXT("Clue_FuelLedger"), FVector(1455.f, -420.f, 95.f), FVector(1475.f, -330.f, 165.f), P.GlowGreen, LOCTEXT("Fuel", "Read the fuel ledger: berth two is empty, and has been fuelled twice"), TEXT("Bounty.TarinTrace"), Trail);
	Map.Clue(TEXT("Clue_Paint"), FVector(1960.f, 210.f, 0.f), FVector(2010.f, 260.f, 45.f), P.GlowWhite, LOCTEXT("Paint", "Look at the paint tin: still wet"), TEXT("Bounty.TarinTrace"), Trail);
	Map.Clue(TEXT("Clue_Laundry"), FVector(1480.f, 1180.f, 0.f), FVector(1560.f, 1280.f, 70.f), P.Cloth, LOCTEXT("Laundry", "Look through the laundry crate: eleven shirts, all with somebody else's name in them"), TEXT("Bounty.TarinTrace"), Trail);
	const TArray<FSpectreCondition> Looking = { AtStage(Tarin, TEXT("Berth")) };
	Map.Prop(TEXT("Prop_Berth1"), FVector(2290.f, 1050.f, 0.f), FVector(2340.f, 1080.f, 130.f), P.Black, LOCTEXT("Berth", "Knock on the hatch"), TEXT("BerthEmpty"), Looking);
	Map.Prop(TEXT("Prop_Berth3"), FVector(2290.f, -950.f, 0.f), FVector(2340.f, -920.f, 130.f), P.Black, LOCTEXT("Berth", "Knock on the hatch"), TEXT("BerthEmpty"), Looking);
	Map.Talker(TEXT("Tarin"), FVector2D(2240.f, 130.f), 180.f, FLinearColor(0.5f, 0.36f, 0.1f), TEXT("TarinVale"), Looking);
	Map.Fight(TEXT("Encounter.Bounty.TarinVale"), AtStage(Tarin, TEXT("Launch")), { Map.At(TEXT("HiredMuscle"), 2230.f, -210.f, 180.f), Map.At(TEXT("HiredGun"), 2230.f, 290.f, 180.f), Map.At(TEXT("HiredMuscle"), 1900.f, 0.f, 180.f) });
	Map.Switch(TEXT("Prop_Clamps"), FVector(2180.f, -440.f, 0.f), FVector(2250.f, -395.f, 130.f), P.Hazard, LOCTEXT("Clamps", "Lock the docking clamps"), TEXT("Bounty.ClampsLocked"), { AtStage(Tarin, TEXT("Launch")), Condition(ESpectreConditionType::ObjectiveCompleted, Tarin, TEXT("LockClamps"), true) });
	Map.Talker(TEXT("Tarin"), FVector2D(2240.f, 60.f), 180.f, FLinearColor(0.5f, 0.36f, 0.1f), TEXT("TarinFate"), { AtStage(Tarin, TEXT("Fate")) });
	FilmHunterEnding(Map);
	return Map.Save();
}

/** The closed house under the old embassy: black, red and swept every day (GDD 4.4). */
bool SpectreGreybox::BuildSithHouse(const FPalette& Base)
{
	FPalette P = Base;
	P.Stone = Base.Black;
	P.DarkStone = Base.Black;
	const FName Door(TEXT("M4_4_SithInitiation"));
	const FLinearColor Red(1.f, 0.12f, 0.08f);
	const FLinearColor Pale(1.f, 0.72f, 0.6f);
	const FLinearColor Robe(0.12f, 0.04f, 0.05f);

	FRoomMap Map(TEXT("/Game/Levels/Coruscant/L_SithHouse"), P);
	Map.Indoors(-1.2f, 0.8f, 0.7f);
	Map.Start(FVector2D(-280.f, 0.f), 0.f);
	Map.Navigation(FVector(-400.f, -850.f, -50.f), FVector(2250.f, 850.f, 300.f));

	Map.Room(TEXT("Threshold"), FVector2D(-400.f, -300.f), FVector2D(300.f, 300.f), 350.f, {}, { ESide::East });
	Map.Lamp(FVector(-50.f, 0.f, 310.f), Pale, 22.f, 750.f);
	Map.Terminal(FVector2D(-340.f, -230.f), 90.f, TEXT("TravelReturn"));
	Map.Talker(TEXT("Nira"), FVector2D(120.f, 130.f), -160.f, FLinearColor(0.2f, 0.05f, 0.1f), TEXT("NiraThreshold"));
	Map.Door(TEXT("Door_Floor"), FVector(310.f, -130.f, 0.f), FVector(340.f, 130.f, 300.f), FVector(0.f, -255.f, 0.f), { StageDone(Door, TEXT("Threshold")) });

	Map.Room(TEXT("Floor"), FVector2D(350.f, -850.f), FVector2D(2250.f, 850.f), 800.f, { { ESide::West, 0.f, 260.f, 300.f } });
	for (const float X : { 700.f, 1300.f, 1900.f })
	{
		for (const float Y : { -620.f, 620.f })
		{
			Map.Column(TEXT("Floor_Pillar"), FVector2D(X, Y), 110.f, 0.f, 800.f, P.Metal);
			Map.Decor(TEXT("Floor_Strip"), FVector(X - 6.f, Y - FMath::Sign(Y) * 62.f - 4.f, 40.f), FVector(X + 6.f, Y - FMath::Sign(Y) * 62.f + 4.f, 420.f), P.GlowRed);
			Map.Lamp(FVector(X, Y - FMath::Sign(Y) * 130.f, 260.f), Red, 16.f, 650.f);
		}
	}
	Map.Lamps({ FVector2D(900.f, 0.f), FVector2D(1700.f, 0.f) }, 740.f, Pale, 60.f, 1500.f);
	Map.Column(TEXT("Floor_Ring"), FVector2D(1150.f, 0.f), 800.f, 0.f, 3.f, P.GlowRed);
	Map.Column(TEXT("Floor_Inner"), FVector2D(1150.f, 0.f), 780.f, 0.f, 5.f, P.Metal);
	// The gallery that the examiner watches from, over the far end.
	Map.Box(TEXT("Gallery"), FVector(2040.f, -850.f, 330.f), FVector(2250.f, 850.f, 360.f), P.Metal);
	Map.Box(TEXT("Gallery_Rail"), FVector(2040.f, -850.f, 360.f), FVector(2052.f, 850.f, 445.f), P.Black);
	Map.Crowd(TEXT("SithInitiate"), { FVector(560.f, -700.f, 40.f), FVector(560.f, 700.f, -40.f), FVector(1600.f, 740.f, -100.f) }, Robe);

	Map.Fight(TEXT("Encounter.Sith.Initiates"), AtStage(Door, TEXT("Initiates")), { Map.At(TEXT("SithInitiate"), 1000.f, -220.f, 180.f), Map.At(TEXT("SithInitiate"), 1000.f, 220.f, 180.f), Map.At(TEXT("SithInitiate"), 1250.f, 0.f, 180.f) });
	Map.Fight(TEXT("Encounter.Sith.Droids"), AtStage(Door, TEXT("Droids")), { Map.At(TEXT("TrainingDroid"), 1650.f, -350.f, 180.f), Map.At(TEXT("TrainingDroid"), 1650.f, 0.f, 180.f), Map.At(TEXT("TrainingDroid"), 1650.f, 350.f, 180.f) })->bAlert = false;
	Map.Prop(TEXT("Prop_DroidConsole"), FVector(1010.f, 800.f, 0.f), FVector(1110.f, 848.f, 140.f), P.Metal, LOCTEXT("Console", "Look at the training console"), TEXT("SithDroidConsole"), { AtStage(Door, TEXT("Droids")) });
	Map.Decor(TEXT("Console_Light"), FVector(1030.f, 795.f, 110.f), FVector(1090.f, 800.f, 130.f), P.GlowOrange);
	Map.Npc(TEXT("SithExaminer"), FVector2D(1850.f, 0.f), 180.f, FLinearColor(0.3f, 0.28f, 0.26f), { AtStage(Door, TEXT("Examiner")) }, { { {}, TEXT("SithExaminer") } });
	Map.Fight(TEXT("Encounter.Sith.Examiner"), AtStage(Door, TEXT("ExaminerFight")), { Map.At(TEXT("SithExaminer"), 1850.f, 0.f, 180.f) });
	Map.Talker(TEXT("SithInitiate"), FVector2D(1150.f, 0.f), 180.f, FLinearColor(0.28f, 0.05f, 0.05f), TEXT("SithRival"), { AtStage(Door, TEXT("Rival")) });
	Map.Column(TEXT("Holocomm"), FVector2D(1850.f, -480.f), 130.f, 0.f, 6.f, P.Glow);
	Map.LampWhen(FVector(1850.f, -480.f, 220.f), FLinearColor(0.3f, 0.6f, 1.f), 18.f, 500.f, { AtStage(Door, TEXT("Welcome")) });
	Map.Talker(TEXT("Vorun"), FVector2D(1850.f, -480.f), 150.f, FLinearColor(0.1f, 0.4f, 0.9f), TEXT("VorunWelcome"), { AtStage(Door, TEXT("Welcome")) });
	// Later he comes in person, and brings his own chair.
	Map.Talker(TEXT("Vorun"), FVector2D(1850.f, 420.f), -140.f, FLinearColor(0.12f, 0.04f, 0.05f), TEXT("VorunChoice"), { Finished(TEXT("M8_1_ReturnToCoruscant")) });
	Map.Box(TEXT("Vorun_Chair"), FVector(1900.f, 470.f, 0.f), FVector(1960.f, 530.f, 48.f), P.Cloth);
	return Map.Save();
}

/** Marble, daylight and closed doors: where the New Order gets its money and its land, and where the main story waits (GDD 4.5, 5.6). */
bool SpectreGreybox::BuildSenateOffices(const FPalette& P)
{
	const FLinearColor Soft(1.f, 0.92f, 0.8f);
	FRoomMap Map(TEXT("/Game/Levels/Coruscant/L_SenateOffices"), P);
	Map.Daylight(FRotator(-28.f, -110.f, 0.f));
	Map.Start(FVector2D(-580.f, 0.f), 0.f);

	Map.Room(TEXT("Lobby"), FVector2D(-750.f, -400.f), FVector2D(750.f, 400.f), 480.f, { { ESide::South, -500.f, 200.f, 260.f }, { ESide::South, 0.f, 200.f, 260.f }, { ESide::South, 500.f, 200.f, 260.f } }, { ESide::North, ESide::East });
	Map.WindowWallY(TEXT("Lobby_Windows"), 400.f, -750.f, 750.f, 480.f, 300.f);
	Map.Lamps({ FVector2D(-400.f, 0.f), FVector2D(400.f, 0.f) }, 440.f, Soft, 24.f, 900.f);
	for (int32 Tower = 0; Tower < 9; ++Tower)
	{
		const float X = -4500.f + Tower * 1050.f;
		Map.Box(TEXT("Skyline"), FVector(X, 5200.f + 500.f * (Tower % 3), -2500.f), FVector(X + 480.f, 5700.f + 500.f * (Tower % 3), 500.f + 450.f * ((Tower * 7) % 4)), P.Hull);
	}
	Map.Terminal(FVector2D(-690.f, -330.f), 90.f, TEXT("TravelReturn"));
	Map.Box(TEXT("Lobby_Carpet"), FVector(-600.f, -70.f, 0.f), FVector(750.f, 70.f, 2.f), P.Cloth);

	// The delegation has taken the benches under the window.
	Map.Box(TEXT("Bench"), FVector(-260.f, 320.f, 0.f), FVector(160.f, 385.f, 46.f), P.Bronze);
	Map.Talker(TEXT("MalastareDelegate"), FVector2D(-60.f, 240.f), -90.f, FLinearColor(0.42f, 0.3f, 0.12f), TEXT("MalastareDelegation"));
	Map.Crowd(TEXT("MalastareDelegate"), { FVector(-190.f, 270.f, -60.f), FVector(80.f, 270.f, -120.f) }, FLinearColor(0.36f, 0.27f, 0.14f));

	// Three senators with three worlds to offer.
	struct FOffice { float X; const TCHAR* Sign; FName Senator; FName Dialogue; FLinearColor Colour; UMaterialInterface* Accent; };
	const FOffice Offices[] = {
		{ -500.f, TEXT("BOTHAWUI"), TEXT("Nalia"), TEXT("NaliaTerms"), FLinearColor(0.4f, 0.3f, 0.12f), P.Hazard },
		{ 0.f, TEXT("RYLOTH"), TEXT("Sura"), TEXT("SuraTerms"), FLinearColor(0.16f, 0.36f, 0.4f), P.Cloth },
		{ 500.f, TEXT("ORD MANTELL"), TEXT("Beran"), TEXT("BeranTerms"), FLinearColor(0.34f, 0.18f, 0.12f), P.Rust } };
	for (const FOffice& Office : Offices)
	{
		const bool bFirst = Office.X < -400.f;
		Map.Room(FString(TEXT("Office_")) + Office.Senator.ToString(), FVector2D(Office.X - 225.f, -950.f), FVector2D(Office.X + 225.f, -450.f), 340.f, {}, bFirst ? TArray<ESide>{ ESide::North } : TArray<ESide>{ ESide::North, ESide::West });
		Map.Lamp(FVector(Office.X, -700.f, 300.f), Soft, 16.f, 600.f);
		Map.Box(TEXT("Office_Desk"), FVector(Office.X - 60.f, -830.f, 0.f), FVector(Office.X + 170.f, -760.f, 80.f), Office.Accent);
		Map.Sign(Office.Sign, FVector(Office.X, -395.f, 310.f), 90.f, 34.f);
		Map.Talker(Office.Senator, FVector2D(Office.X - 120.f, -790.f), 90.f, Office.Colour, Office.Dialogue);
	}
	for (int32 Blanket = 0; Blanket < 4; ++Blanket) { Map.Box(TEXT("Office_Boxes"), FVector(130.f, -640.f + 55.f * Blanket, 0.f), FVector(200.f, -590.f + 55.f * Blanket, 60.f + 25.f * (Blanket % 2)), P.Stone); }

	// East: Senator Keln, who dislikes adjectives, and the line that needs a letter.
	Map.Room(TEXT("Keln"), FVector2D(800.f, -450.f), FVector2D(1350.f, -50.f), 360.f, { { ESide::West, -240.f, 200.f, 260.f } });
	Map.Box(TEXT("Keln_Header"), FVector(750.f, -450.f, 360.f), FVector(800.f, 450.f, 520.f), P.Stone);
	Map.Lamp(FVector(1080.f, -250.f, 320.f), Soft, 18.f, 700.f);
	Map.Box(TEXT("Keln_Desk"), FVector(1130.f, -400.f, 0.f), FVector(1200.f, -190.f, 80.f), P.Bronze);
	Map.Talker(TEXT("DaroKeln"), FVector2D(1100.f, -130.f), 180.f, FLinearColor(0.42f, 0.34f, 0.2f), TEXT("KelnGrant"));
	Map.Sign(TEXT("MALASTARE"), FVector(745.f, -240.f, 310.f), 180.f, 34.f);
	Map.Room(TEXT("Line"), FVector2D(800.f, 0.f), FVector2D(1350.f, 400.f), 360.f, { { ESide::West, 200.f, 240.f, 280.f } });
	Map.Lamp(FVector(1000.f, 200.f, 320.f), Soft, 18.f, 700.f);
	Map.Box(TEXT("Line_Mark"), FVector(1000.f, 0.f, 0.f), FVector(1012.f, 400.f, 2.f), P.GlowRed);
	Map.Door(TEXT("Door_Senate"), FVector(1180.f, 0.f, 0.f), FVector(1210.f, 400.f, 360.f), FVector(0.f, 0.f, -355.f), { IsFlagged(TEXT("Senate_AccessGranted")) });
	Map.Talker(TEXT("RaalTern"), FVector2D(1070.f, 120.f), 170.f, FLinearColor(0.16f, 0.2f, 0.34f), TEXT("RaalTernDoor"));
	Map.Prop(TEXT("Prop_DelegationDoor"), FVector(1332.f, 110.f, 0.f), FVector(1348.f, 290.f, 280.f), P.Bronze, LOCTEXT("DelegationDoor", "Go through to the delegation hall"), TEXT("DelegationDoor"), { IsFlagged(TEXT("Senate_AccessGranted")) });
	Map.Talker(TEXT("RalenVos"), FVector2D(320.f, 250.f), -110.f, FLinearColor(0.3f, 0.3f, 0.34f), TEXT("RalenEriadu"));
	return Map.Save();
}

/** Strategic Command: an operations room with three reports on the table and a locked annexe (GDD 5.4). */
bool SpectreGreybox::BuildStrategicCommand(const FPalette& Base)
{
	FPalette P = Base;
	P.Stone = Base.Hull;
	P.DarkStone = Base.Metal;
	const FName Boots(TEXT("M5_4_StrategicCommand"));
	const FLinearColor Cold(0.72f, 0.85f, 1.f);
	const FLinearColor AdjutantColour(0.3f, 0.32f, 0.4f);

	FRoomMap Map(TEXT("/Game/Levels/Coruscant/L_StrategicCommand"), P);
	Map.Indoors(-0.6f, 1.4f, 0.6f);
	Map.Start(FVector2D(-330.f, 0.f), 0.f);
	Map.Navigation(FVector(-450.f, -750.f, -50.f), FVector(1750.f, 1200.f, 300.f));

	Map.Room(TEXT("Entrance"), FVector2D(-450.f, -250.f), FVector2D(300.f, 250.f), 320.f, {}, { ESide::East });
	Map.Lamp(FVector(-80.f, 0.f, 290.f), Cold, 18.f, 700.f);
	Map.Terminal(FVector2D(-390.f, -190.f), 90.f, TEXT("TravelReturn"));
	Map.Box(TEXT("Entrance_Desk"), FVector(20.f, 120.f, 0.f), FVector(200.f, 200.f, 105.f), P.Metal);
	Map.Sign(TEXT("SIGN IN"), FVector(110.f, 244.f, 190.f), -90.f, 34.f);

	Map.Room(TEXT("Operations"), FVector2D(350.f, -750.f), FVector2D(1750.f, 700.f), 440.f, { { ESide::West, 0.f, 240.f, 280.f }, { ESide::North, 1050.f, 200.f, 260.f } });
	Map.Lamps({ FVector2D(700.f, -400.f), FVector2D(700.f, 400.f), FVector2D(1400.f, -400.f), FVector2D(1400.f, 400.f) }, 400.f, Cold, 22.f, 900.f);
	Map.Box(TEXT("Map_Wall"), FVector(500.f, -748.f, 120.f), FVector(1600.f, -742.f, 380.f), P.Glow);
	for (const float X : { 560.f, 860.f, 1160.f, 1460.f }) { Map.Box(TEXT("Console"), FVector(X, -640.f, 0.f), FVector(X + 180.f, -570.f, 100.f), P.Black); }
	Map.Crowd(TEXT("SoldierOfCommand"), { FVector(650.f, -520.f, -90.f), FVector(1250.f, -520.f, -90.f) }, SoldierColour);
	Map.Box(TEXT("Table"), FVector(780.f, -80.f, 0.f), FVector(1220.f, 80.f, 88.f), P.Black);
	Map.Prop(TEXT("Prop_Convoy"), FVector(810.f, -72.f, 88.f), FVector(870.f, -32.f, 96.f), P.Glow, LOCTEXT("Convoy", "Read the convoy report"), TEXT("ReportConvoy"), { StageDone(Boots, TEXT("Report")) });
	Map.Prop(TEXT("Prop_Patrol"), FVector(970.f, -72.f, 88.f), FVector(1030.f, -32.f, 96.f), P.Glow, LOCTEXT("Patrol", "Read the patrol report"), TEXT("ReportPatrol"), { StageDone(Boots, TEXT("Report")) });
	Map.Prop(TEXT("Prop_Sighting"), FVector(1130.f, -72.f, 88.f), FVector(1190.f, -32.f, 96.f), P.Glow, LOCTEXT("Sighting", "Read the sighting report"), TEXT("ReportSighting"), { StageDone(Boots, TEXT("Report")) });
	Map.Column(TEXT("Holocomm"), FVector2D(1560.f, 0.f), 140.f, 0.f, 8.f, P.Glow);
	Map.Lamp(FVector(1560.f, 0.f, 240.f), FLinearColor(0.3f, 0.6f, 1.f), 10.f, 420.f);
	Map.Talker(TEXT("Rusk"), FVector2D(1560.f, 0.f), 180.f, FLinearColor(0.14f, 0.45f, 0.9f), TEXT("RuskHolocomm"));
	Map.Npc(TEXT("Aren"), FVector2D(1000.f, 260.f), -90.f, FLinearColor(0.2f, 0.24f, 0.36f), {}, {
		{ { AtStage(Boots, TEXT("Intelligence")) }, TEXT("ArenDecision") },
		{ {}, TEXT("ArenReports") } });

	Map.Room(TEXT("Annexe"), FVector2D(800.f, 750.f), FVector2D(1450.f, 1200.f), 320.f, {}, { ESide::South });
	Map.Lamp(FVector(1120.f, 980.f, 290.f), FLinearColor(1.f, 0.86f, 0.66f), 14.f, 600.f);
	Map.Door(TEXT("Door_Annexe"), FVector(950.f, 710.f, 0.f), FVector(1150.f, 740.f, 260.f), FVector(-195.f, 0.f, 0.f), { IsFlagged(TEXT("Command_DoorOpen")) });
	Map.Prop(TEXT("Prop_AnnexeDoor"), FVector(1180.f, 690.f, 110.f), FVector(1230.f, 702.f, 170.f), P.GlowOrange, LOCTEXT("Annexe", "Speak through the door"), TEXT("AdjutantDoor"), { AtStage(Boots, TEXT("CommandKey")), IsFlagged(TEXT("Command_DoorOpen"), true) });
	Map.Box(TEXT("Annexe_Shelves"), FVector(810.f, 1140.f, 0.f), FVector(1440.f, 1198.f, 230.f), P.Bronze);
	Map.Box(TEXT("Annexe_Desk"), FVector(1280.f, 880.f, 0.f), FVector(1360.f, 1080.f, 80.f), P.Bronze);
	Map.Prop(TEXT("Prop_CommandKey"), FVector(1290.f, 950.f, 80.f), FVector(1330.f, 1010.f, 88.f), P.Hazard, LOCTEXT("Key", "Look at the command key"), TEXT("CommandKeyDrawer"), { AtStage(Boots, TEXT("CommandKey")), IsFlagged(TEXT("Command_DoorForced")) });
	Map.Npc(TEXT("Adjutant"), FVector2D(1000.f, 1040.f), -90.f, AdjutantColour, { AtStage(Boots, TEXT("CommandKey")), IsFlagged(TEXT("Command_DoorForced"), true) }, {});
	Map.FightWhile(TEXT("Encounter.Command.Adjutant"), { AtStage(Boots, TEXT("CommandKey")), IsFlagged(TEXT("Command_DoorForced")) }, { Map.At(TEXT("Adjutant"), 1000.f, 1040.f, -90.f) });
	return Map.Save();
}

#undef LOCTEXT_NAMESPACE
