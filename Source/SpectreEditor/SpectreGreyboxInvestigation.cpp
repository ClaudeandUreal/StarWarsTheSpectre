// Star Wars: The Spectre - greybox levels for the investigation: the delegation, the wreck, Eriadu, Vanguard and the hideout (GDD 6 and 7).

#include "SpectreGreyboxEndings.h"
#include "SpectreGreyboxRooms.h"
#include "Story/SpectreGameplayTags.h"
#include "World/SpectreMissionActors.h"

#define LOCTEXT_NAMESPACE "SpectreGreyboxInvestigation"

namespace SpectreInvestigation
{
	inline const FLinearColor OrlinColour(0.4f, 0.38f, 0.34f);
	inline const FLinearColor JunoColour(0.36f, 0.2f, 0.1f);
	inline const FLinearColor AxiomColour(0.03f, 0.03f, 0.035f);
	inline const FLinearColor JinxColour(0.42f, 0.2f, 0.04f);
	inline const FLinearColor TrooperColour(0.3f, 0.32f, 0.36f);
	inline const FLinearColor RuskColour(0.16f, 0.2f, 0.3f);
}

/** Nine worlds in one room, the corridor behind it, a locked records room and a small landing pad (GDD 6.1, 6.2 and 8.1). */
bool SpectreGreybox::BuildDelegationHall(const FPalette& P)
{
	using namespace SpectreInvestigation;
	const FName Delegation(TEXT("M6_1_NeutralDelegation"));
	const FName Traitors(TEXT("M8_1_ReturnToCoruscant"));
	const FName Leak(TEXT("M8_1b_SenateLeak"));
	const FName Courier(TEXT("M8_1e_NeutralHands"));
	const FLinearColor Soft(1.f, 0.92f, 0.8f);
	const FLinearColor Dim(0.8f, 0.86f, 1.f);

	FRoomMap Map(TEXT("/Game/Levels/Coruscant/L_DelegationHall"), P);
	Map.Daylight(FRotator(-32.f, -70.f, 0.f));
	Map.Start(FVector2D(-760.f, 0.f), 0.f);
	Map.Navigation(FVector(-900.f, -700.f, -50.f), FVector(3700.f, 1400.f, 300.f));
	Map.Party();

	// --- The hall: a round table, nine chairs and a few too many opinions ---
	Map.Room(TEXT("Hall"), FVector2D(-900.f, -600.f), FVector2D(900.f, 600.f), 620.f, { { ESide::East, 0.f, 260.f, 300.f } }, { ESide::North });
	Map.WindowWallY(TEXT("Hall_Windows"), 600.f, -900.f, 900.f, 620.f, 300.f);
	Map.Lamps({ FVector2D(-450.f, 0.f), FVector2D(250.f, 0.f) }, 570.f, Soft, 34.f, 1200.f);
	Map.Trigger(TEXT("Delegation.Arrived"), FVector(-880.f, -250.f, 0.f), FVector(-520.f, 250.f, 250.f));
	Map.Terminal(FVector2D(-830.f, -500.f), 90.f, TEXT("DelegationWay"));
	Map.Box(TEXT("Hall_Carpet"), FVector(-800.f, -80.f, 0.f), FVector(-60.f, 80.f, 2.f), P.Cloth);
	Map.Column(TEXT("Hall_Table"), FVector2D(300.f, 0.f), 420.f, 0.f, 78.f, P.Bronze);
	Map.Column(TEXT("Hall_TableTop"), FVector2D(300.f, 0.f), 440.f, 78.f, 84.f, P.Metal);
	for (int32 Seat = 0; Seat < 9; ++Seat)
	{
		const float Angle = 2.f * PI * Seat / 9.f + 0.35f;
		const FVector2D Place(300.f + 285.f * FMath::Cos(Angle), 285.f * FMath::Sin(Angle));
		Map.Column(TEXT("Hall_Chair"), Place, 58.f, 0.f, 46.f, P.Cloth);
	}
	for (const float X : { -560.f, 760.f }) { for (const float Y : { -470.f, 470.f }) { Map.Column(TEXT("Hall_Pillar"), FVector2D(X, Y), 80.f, 0.f, 620.f, P.Stone); } }
	// What other people left untidy.
	for (int32 Chair = 0; Chair < 4; ++Chair) { Map.Box(TEXT("Hall_StackedChair"), FVector(-215.f, -390.f, 40.f * Chair), FVector(-155.f, -330.f, 40.f * Chair + 34.f), P.Cloth); }

	Map.Npc(TEXT("Orlin"), FVector2D(-120.f, -300.f), 150.f, OrlinColour, {}, {
		{ { AtStage(Traitors, TEXT("Return")) }, TEXT("OrlinEvidence") },
		{ { AtStage(Traitors, TEXT("Pattern")) }, TEXT("OrlinPattern") },
		{ { AtStage(Leak, TEXT("Decide")) }, TEXT("OrlinSettles") },
		{ { Active(Traitors) }, TEXT("OrlinEvidence") },
		{ { Finished(Traitors) }, TEXT("OrlinChoice") },
		{ { AtStage(Delegation, TEXT("Charge")) }, TEXT("OrlinCharge") },
		{ {}, TEXT("OrlinWelcome") } });
	Map.Talker(TEXT("Veyr"), FVector2D(-280.f, 400.f), -100.f, FLinearColor(0.1f, 0.1f, 0.13f), TEXT("VeyrProgress"));
	Map.Npc(TEXT("Elira"), FVector2D(160.f, -450.f), 110.f, FLinearColor(0.12f, 0.2f, 0.36f), {}, { { { AtStage(TEXT("M10_1s_RepublicRestored"), TEXT("Warrant")) }, TEXT("ThorneWarrant") }, { { AtStage(Leak, TEXT("Decide")) }, TEXT("ThorneHearing") }, { { Active(TEXT("M8_3s_QuietWord")) }, TEXT("ThornePlan") }, { {}, TEXT("ThorneOversight") } });
	Map.Npc(TEXT("Nalia"), FVector2D(680.f, 330.f), -150.f, FLinearColor(0.4f, 0.3f, 0.12f), { AtStage(Leak, TEXT("WayIn"), true) }, { { { AtStage(Leak, TEXT("Decide")) }, TEXT("NaliaSettles") }, { {}, TEXT("NaliaDelegation") } });
	Map.Npc(TEXT("Beran"), FVector2D(690.f, -330.f), 160.f, FLinearColor(0.34f, 0.18f, 0.12f), {}, { { { AtStage(Courier, TEXT("Tesh")) }, TEXT("BeranCourier") }, { {}, TEXT("BeranDelegation") } });
	Map.Talker(TEXT("Sura"), FVector2D(200.f, 430.f), -80.f, FLinearColor(0.16f, 0.36f, 0.4f), TEXT("SuraDelegation"));
	Map.Box(TEXT("Hall_CrewLists"), FVector(70.f, 460.f, 0.f), FVector(150.f, 540.f, 82.f), P.Metal);
	Map.Npc(TEXT("RaalTern"), FVector2D(-690.f, 330.f), -60.f, FLinearColor(0.16f, 0.2f, 0.34f), { Condition(ESpectreConditionType::CharacterAlive, TEXT("RaalTern")) }, {
		{ { AtStage(TEXT("B4_NoLooseEnds"), TEXT("Targets")), Flagged(TEXT("Loose_TernMet"), true) }, TEXT("LooseTern") }, { { Flagged(TEXT("Loose_TernBeaten")) }, TEXT("LooseTernEnd") }, { {}, TEXT("TernSecurity") } });
	Map.LooseEnd(TEXT("Tern"), { Map.At(TEXT("TernLast"), -690.f, 330.f, -60.f), Map.If(Flagged(TEXT("Loose_TernQuiet"), true), Map.At(TEXT("RepublicTrooper"), 700.f, 150.f, 180.f)), Map.If(Flagged(TEXT("Loose_TernQuiet"), true), Map.At(TEXT("RepublicTrooper"), 700.f, -150.f, 180.f)) });
	Map.Crowd(TEXT("Narrator"), { FVector(-470.f, -460.f, 40.f), FVector(-400.f, -400.f, -140.f), FVector(500.f, 480.f, -90.f) }, FLinearColor(0.3f, 0.28f, 0.3f));

	// --- The corridor in which nobody ever says anything ---
	const TArray<FSpectreCondition> FindingAWay = { AtStage(Leak, TEXT("WayIn")) };
	Map.Room(TEXT("Corridor"), FVector2D(950.f, -180.f), FVector2D(2350.f, 180.f), 340.f, { { ESide::North, 1500.f, 200.f, 260.f }, { ESide::South, 1500.f, 160.f, 250.f } }, { ESide::West, ESide::East });
	Map.Lamps({ FVector2D(1150.f, 0.f), FVector2D(1700.f, 0.f), FVector2D(2200.f, 0.f) }, 305.f, Soft, 11.f, 560.f);
	Map.Talker(TEXT("Nalia"), FVector2D(1130.f, 105.f), -120.f, FLinearColor(0.4f, 0.3f, 0.12f), TEXT("NaliaRecords"), FindingAWay);
	Map.Column(TEXT("Corridor_Pillar"), FVector2D(1870.f, 130.f), 70.f, 0.f, 340.f, P.Stone);
	Map.Prop(TEXT("Prop_Window"), FVector(1930.f, 164.f, 90.f), FVector(2050.f, 180.f, 240.f), P.Glass, LOCTEXT("Window", "Listen behind the pillar"), TEXT("EavesdropWindow"), FindingAWay);
	Map.Box(TEXT("Corridor_Steps"), FVector(2110.f, -180.f, 0.f), FVector(2340.f, -110.f, 18.f), P.DarkStone);
	Map.Box(TEXT("Corridor_Steps"), FVector(2160.f, -180.f, 18.f), FVector(2340.f, -110.f, 36.f), P.DarkStone);
	Map.Box(TEXT("Corridor_Portrait"), FVector(2215.f, -180.f, 120.f), FVector(2305.f, -172.f, 240.f), P.Bronze);
	Map.Prop(TEXT("Prop_Stairs"), FVector(2225.f, -172.f, 130.f), FVector(2295.f, -166.f, 230.f), P.Cloth, LOCTEXT("Stairs", "Listen by the stairs"), TEXT("EavesdropStairs"), FindingAWay);

	Map.Room(TEXT("Committee"), FVector2D(1250.f, 230.f), FVector2D(1750.f, 700.f), 340.f, {}, { ESide::South });
	Map.Lamp(FVector(1500.f, 480.f, 300.f), Soft, 13.f, 560.f);
	Map.Box(TEXT("Committee_Desk"), FVector(1440.f, 540.f, 0.f), FVector(1700.f, 610.f, 80.f), P.Bronze);
	Map.Box(TEXT("Committee_Slot"), FVector(1255.f, 640.f, 0.f), FVector(1330.f, 700.f, 130.f), P.Metal);
	Map.Sign(TEXT("COMMITTEE"), FVector(1500.f, 175.f, 300.f), -90.f, 30.f);
	Map.Talker(TEXT("IlanDace"), FVector2D(1370.f, 560.f), -80.f, FLinearColor(0.38f, 0.36f, 0.3f), TEXT("IlanDace"), { StageDone(Leak, TEXT("WayIn")), Condition(ESpectreConditionType::QuestCompleted, Leak, NAME_None, true) });

	const TArray<FSpectreCondition> Inside = { AtStage(Leak, TEXT("Records")) };
	Map.Room(TEXT("Records"), FVector2D(1250.f, -750.f), FVector2D(1750.f, -230.f), 340.f, {}, { ESide::North });
	Map.Lamp(FVector(1500.f, -500.f, 300.f), Dim, 9.f, 560.f);
	Map.Door(TEXT("Door_Records"), FVector(1420.f, -222.f, 0.f), FVector(1580.f, -192.f, 250.f), FVector(0.f, 0.f, -248.f), { IsFlagged(TEXT("SenateRecords_Open")) });
	Map.Box(TEXT("Records_Cabinet"), FVector(1250.f, -750.f, 0.f), FVector(1300.f, -300.f, 220.f), P.Metal);
	Map.Box(TEXT("Records_Table"), FVector(1420.f, -600.f, 0.f), FVector(1580.f, -500.f, 78.f), P.Bronze);
	Map.Reading(TEXT("Prop_Ledger"), FVector(1460.f, -575.f, 78.f), FVector(1535.f, -525.f, 90.f), P.Cloth, LOCTEXT("Ledger", "Read the office ledger"), TEXT("RecordsLedger"), Inside);
	Map.Reading(TEXT("Prop_Contracts"), FVector(1690.f, -680.f, 0.f), FVector(1748.f, -560.f, 130.f), P.Hazard, LOCTEXT("Contracts", "Read the shipping contracts"), TEXT("RecordsContracts"), Inside);
	Map.Reading(TEXT("Prop_Letters"), FVector(1300.f, -450.f, 70.f), FVector(1330.f, -350.f, 150.f), P.Stone, LOCTEXT("Letters", "Open the drawer marked WEATHER"), TEXT("RecordsLetters"), Inside);

	// --- Service passage: a shaft at the far end, and one guard who likes to walk ---
	Map.Room(TEXT("Service"), FVector2D(2400.f, -650.f), FVector2D(2900.f, 180.f), 320.f, { { ESide::West, 0.f, 200.f, 260.f } }, { ESide::North });
	Map.Lamp(FVector(2650.f, 0.f, 290.f), Dim, 9.f, 520.f);
	Map.Lamp(FVector(2520.f, -480.f, 290.f), Dim, 5.f, 420.f);
	Map.Box(TEXT("Service_Screen"), FVector(2640.f, -260.f, 0.f), FVector(2780.f, -220.f, 320.f), P.Metal);
	Map.Prop(TEXT("Prop_Vent"), FVector(2884.f, -600.f, 20.f), FVector(2898.f, -500.f, 100.f), P.Black, LOCTEXT("Vent", "Look at the ventilation shaft"), TEXT("SenateVent"), FindingAWay);
	Map.Watcher(FVector(2480.f, -480.f, 0.f), 0.f, FVector2D(200.f, 0.f), FVector2D(2150.f, 60.f), 0.f, { AtStage(Leak, TEXT("WayIn")), IsFlagged(TEXT("SenateRecords_Open"), true) });

	// --- The pad ---
	Map.Room(TEXT("Pad"), FVector2D(2400.f, 230.f), FVector2D(3700.f, 1400.f), 320.f, { { ESide::South, 2650.f, 200.f, 260.f } }, {}, false);
	Map.Ship(TEXT("Pad_Shuttle"), FVector2D(3150.f, 980.f), 640.f, P.Hull);
	Map.Column(TEXT("Pad_Ring"), FVector2D(3150.f, 980.f), 760.f, 0.f, 3.f, P.Hazard);
	Map.Talker(TEXT("DelegationGuard"), FVector2D(2820.f, 560.f), -130.f, FLinearColor(0.16f, 0.2f, 0.34f), TEXT("GuardPassage"));
	for (int32 Crate = 0; Crate < 4; ++Crate)
	{
		if (Crate == 2) { continue; }
		Map.Box(TEXT("Pad_Crate"), FVector(3080.f + 140.f * Crate, 260.f, 0.f), FVector(3180.f + 140.f * Crate, 360.f, 95.f), P.Rust);
	}
	Map.Prop(TEXT("Prop_Pears"), FVector(3360.f, 260.f, 0.f), FVector(3460.f, 360.f, 95.f), P.Hazard, LOCTEXT("Pears", "Look at the third crate on the left"), TEXT("ShuttleCrate"), {});
	for (int32 Tower = 0; Tower < 8; ++Tower)
	{
		const float X = -3500.f + Tower * 1300.f;
		Map.Box(TEXT("Skyline"), FVector(X, 5400.f + 600.f * (Tower % 3), -2500.f), FVector(X + 560.f, 6000.f + 600.f * (Tower % 3), 600.f + 420.f * ((Tower * 5) % 4)), P.Hull);
	}
	FilmSenatorEnding(Map);
	return Map.Save();
}

/** The dreadnought from the opening, a month later: black, narrow and frozen, with a hole in its side (GDD 6.3 and 6.4). */
bool SpectreGreybox::BuildHarrowerWreck(const FPalette& Base)
{
	using namespace SpectreInvestigation;
	FPalette P = Base;
	P.Stone = Base.Black;
	P.DarkStone = Base.Metal;
	const FName Wreck(TEXT("M6_3_HarrowerWreck"));
	const FName Sticker(TEXT("M6_4_EriaduSticker"));
	const FLinearColor Emergency(1.f, 0.16f, 0.08f);
	const FLinearColor Frost(0.55f, 0.75f, 1.f);
	const FLinearColor Ember(1.f, 0.5f, 0.15f);

	FRoomMap Map(TEXT("/Game/Levels/Harrower/L_HarrowerWreck"), P);
	Map.Space(FRotator(-24.f, 65.f, 0.f), 1.6f, -1.6f);
	Map.Start(FVector2D(130.f, 0.f), 0.f);
	Map.Navigation(FVector(0.f, -1300.f, -50.f), FVector(3900.f, 900.f, 300.f));
	// The two who quarrel are on the bridge for as long as it takes.
	Map.Party({ AtStage(Wreck, TEXT("Quarrel"), true), AtStage(Wreck, TEXT("Duel"), true), AtStage(Wreck, TEXT("Aftermath"), true) });
	Map.Scene(TEXT("HarrowerArrival"), { AtStage(Wreck, TEXT("Arrive")) });

	// --- The forward lock ---
	Map.Room(TEXT("Lock"), FVector2D(0.f, -300.f), FVector2D(600.f, 300.f), 420.f, { { ESide::East, 0.f, 260.f, 300.f }, { ESide::South, 300.f, 240.f, 280.f } });
	Map.Lamp(FVector(300.f, 0.f, 380.f), Frost, 9.f, 650.f);
	Map.LampWhen(FVector(80.f, 200.f, 330.f), FLinearColor(1.f, 0.93f, 0.8f), 20.f, 650.f, { IsFlagged(TEXT("Passage_Escort")) });
	Map.Prop(TEXT("Prop_WayOut"), FVector(2.f, -110.f, 0.f), FVector(16.f, 110.f, 280.f), P.Hull, LOCTEXT("WayOut", "Leave the wreck"), TEXT("HarrowerExit"), {});
	Map.Prop(TEXT("Prop_WreckedDroid"), FVector(390.f, 170.f, 0.f), FVector(500.f, 235.f, 42.f), P.Rust, LOCTEXT("Droid", "Examine the pirate droid"), TEXT("HarrowerDroid"), {});
	Map.Decor(TEXT("Droid_Head"), FVector(345.f, 185.f, 0.f), FVector(375.f, 215.f, 32.f), P.Metal);
	Map.Prop(TEXT("Prop_Holocomm"), FVector(520.f, -290.f, 0.f), FVector(590.f, -230.f, 115.f), P.Hull, LOCTEXT("Holocomm", "Call Senator Orlin"), TEXT("OrlinHolocomm"), { StageDone(Sticker, TEXT("Droid")) });
	Map.LampWhen(FVector(555.f, -250.f, 180.f), Frost, 12.f, 380.f, { AtStage(Sticker, TEXT("Report")) });

	// --- The hole that the broker's pilot would not look at ---
	Map.Room(TEXT("Breach"), FVector2D(0.f, -950.f), FVector2D(600.f, -350.f), 420.f, {}, { ESide::North, ESide::South });
	Map.Lamp(FVector(120.f, -480.f, 330.f), Emergency, 6.f, 480.f);
	Map.Box(TEXT("Breach_Torn"), FVector(-50.f, -1000.f, 0.f), FVector(130.f, -950.f, 420.f), P.Stone);
	Map.Box(TEXT("Breach_Torn"), FVector(470.f, -1000.f, 0.f), FVector(650.f, -950.f, 420.f), P.Stone);
	Map.Box(TEXT("Breach_Torn"), FVector(130.f, -1000.f, 330.f), FVector(470.f, -950.f, 420.f), P.Stone);
	Map.Box(TEXT("Breach_Torn"), FVector(130.f, -1000.f, 0.f), FVector(230.f, -950.f, 70.f), P.Rust);
	Map.Box(TEXT("Breach_Field"), FVector(130.f, -980.f, 0.f), FVector(470.f, -974.f, 330.f), P.Glass);
	Map.Marker(TEXT("Harrower.AtBreach"), FVector2D(300.f, -760.f), 90.f);

	// --- The spine: you could walk for an hour ---
	Map.Room(TEXT("Spine"), FVector2D(650.f, -200.f), FVector2D(2650.f, 200.f), 420.f, {
		{ ESide::North, 1250.f, 200.f, 260.f }, { ESide::North, 2050.f, 200.f, 260.f }, { ESide::South, 1350.f, 260.f, 300.f }, { ESide::South, 2250.f, 220.f, 280.f } }, { ESide::West, ESide::East });
	for (int32 Lamp = 0; Lamp < 4; ++Lamp)
	{
		const float X = 850.f + 520.f * Lamp;
		const float Side = Lamp % 2 ? 1.f : -1.f;
		Map.Lamp(FVector(X, 150.f * Side, 70.f), Emergency, 7.f, 520.f);
		Map.Decor(TEXT("Spine_Strip"), FVector(X - 70.f, 196.f * Side - 3.f, 40.f), FVector(X + 70.f, 196.f * Side + 3.f, 50.f), P.GlowRed);
		Map.Box(TEXT("Spine_Rib"), FVector(X + 210.f, -200.f, 330.f), FVector(X + 250.f, 200.f, 420.f), P.Metal);
	}
	Map.Fallen(FVector2D(980.f, 130.f), 20.f, P.Cloth);
	Map.Fallen(FVector2D(1780.f, -120.f), 160.f, P.Cloth);

	// --- Officers' deck, with somebody's hobby behind a panel ---
	Map.Room(TEXT("Quarters"), FVector2D(900.f, 250.f), FVector2D(1650.f, 850.f), 300.f, {}, { ESide::South });
	Map.Lamp(FVector(1280.f, 560.f, 265.f), Frost, 7.f, 560.f);
	Map.Box(TEXT("Quarters_Bed"), FVector(900.f, 560.f, 0.f), FVector(1000.f, 770.f, 48.f), P.Cloth);
	Map.Prop(TEXT("Prop_Letter"), FVector(1080.f, 780.f, 0.f), FVector(1230.f, 848.f, 82.f), P.Hull, LOCTEXT("Letter", "Look at the desk"), TEXT("HarrowerQuarters"), {});
	Map.Prop(TEXT("Prop_Locker"), FVector(1636.f, 600.f, 50.f), FVector(1649.f, 700.f, 210.f), P.Hull, LOCTEXT("Locker", "Look behind the clean panel"), TEXT("HarrowerLocker"), {});
	Map.Marker(TEXT("Harrower.AtQuarters"), FVector2D(1540.f, 480.f), 180.f);
	Map.Room(TEXT("Bunks"), FVector2D(1700.f, 250.f), FVector2D(2400.f, 850.f), 300.f, {}, { ESide::South, ESide::West });
	Map.Lamp(FVector(2050.f, 560.f, 265.f), Frost, 6.f, 520.f);
	for (int32 Bunk = 0; Bunk < 5; ++Bunk)
	{
		Map.Box(TEXT("Bunks_Low"), FVector(1720.f + 115.f * Bunk, 700.f, 20.f), FVector(1810.f + 115.f * Bunk, 850.f, 50.f), P.Cloth);
		Map.Box(TEXT("Bunks_High"), FVector(1720.f + 115.f * Bunk, 700.f, 140.f), FVector(1810.f + 115.f * Bunk, 850.f, 165.f), P.Cloth);
	}
	Map.Prop(TEXT("Prop_EmptyBunk"), FVector(2310.f, 640.f, 20.f), FVector(2398.f, 850.f, 50.f), P.Hull, LOCTEXT("Bunk", "Look at the bunk without a blanket"), TEXT("HarrowerBunks"), {});

	// --- Cargo: they left the coats ---
	Map.Room(TEXT("Cargo"), FVector2D(900.f, -1250.f), FVector2D(1800.f, -250.f), 420.f, {}, { ESide::North });
	Map.Lamps({ FVector2D(1150.f, -550.f), FVector2D(1550.f, -1000.f) }, 380.f, Emergency, 9.f, 700.f);
	for (int32 Crate = 0; Crate < 7; ++Crate)
	{
		const float X = 920.f + 120.f * (Crate % 4);
		const float Y = -1230.f + 130.f * (Crate / 4);
		Map.Box(TEXT("Cargo_Crate"), FVector(X, Y, 0.f), FVector(X + 105.f, Y + 105.f, 100.f + 60.f * (Crate % 2)), Crate % 3 ? P.Hull : P.Rust);
	}
	Map.Box(TEXT("Cargo_Emperor"), FVector(1690.f, -480.f, 0.f), FVector(1770.f, -400.f, 260.f), P.Bronze);
	Map.Prop(TEXT("Prop_EmptyBay"), FVector(902.f, -820.f, 60.f), FVector(916.f, -620.f, 170.f), P.Hazard, LOCTEXT("Bay", "Read the label on the empty bay"), TEXT("HarrowerCargo"), {});
	Map.Marker(TEXT("Harrower.AtCargo"), FVector2D(1700.f, -1140.f), 90.f);
	Map.Fight(TEXT("Encounter.Harrower.Scavengers"), AtStage(Wreck, TEXT("Search")), { Map.At(TEXT("PirateBlade"), 1130.f, -720.f, 0.f), Map.At(TEXT("PirateBlaster"), 1020.f, -980.f, 0.f), Map.Overhead(TEXT("SpiderDroid"), 1300.f, -500.f, 420.f) })
		->Ground = FBox(FVector(900.f, -1250.f, 0.f), FVector(1800.f, -270.f, 300.f));

	// --- The power trunk ---
	Map.Room(TEXT("Trunk"), FVector2D(1850.f, -1000.f), FVector2D(2600.f, -250.f), 420.f, {}, { ESide::North, ESide::West });
	Map.Lamp(FVector(2230.f, -560.f, 120.f), Ember, 16.f, 600.f);
	Map.Prop(TEXT("Prop_Trunk"), FVector(2130.f, -720.f, 0.f), FVector(2330.f, -600.f, 150.f), P.Rust, LOCTEXT("Trunk", "Examine the melted power trunk"), TEXT("HarrowerOvercharge"), {});
	Map.Box(TEXT("Trunk_Upper"), FVector(2170.f, -700.f, 230.f), FVector(2290.f, -620.f, 420.f), P.Rust);
	for (int32 Drip = 0; Drip < 5; ++Drip) { Map.Column(TEXT("Trunk_Drip"), FVector2D(2140.f + 45.f * Drip, -735.f + 30.f * (Drip % 2)), 16.f, 0.f, 25.f + 22.f * ((Drip * 3) % 4), P.GlowOrange); }
	Map.Column(TEXT("Trunk_Pool"), FVector2D(2230.f, -660.f), 330.f, 0.f, 3.f, P.GlowOrange);

	// --- The bridge ---
	Map.Room(TEXT("Bridge"), FVector2D(2700.f, -700.f), FVector2D(3900.f, 700.f), 560.f, { { ESide::West, 0.f, 300.f, 320.f } });
	Map.Lamps({ FVector2D(3050.f, -380.f), FVector2D(3050.f, 380.f) }, 500.f, Emergency, 13.f, 900.f);
	Map.Lamp(FVector(3700.f, 0.f, 420.f), Frost, 26.f, 1000.f);
	Map.Box(TEXT("Bridge_Window"), FVector(3880.f, -560.f, 130.f), FVector(3898.f, 560.f, 430.f), P.Hull);
	Map.Decor(TEXT("Bridge_FrostLine"), FVector(3874.f, -560.f, 205.f), FVector(3879.f, 560.f, 209.f), P.GlowWhite);
	Map.Decor(TEXT("Bridge_Hand"), FVector(3873.f, -120.f, 190.f), FVector(3878.f, -104.f, 212.f), P.GlowWhite);
	for (const float Y : { -470.f, 470.f }) { Map.Box(TEXT("Bridge_Station"), FVector(3420.f, Y - 90.f, 0.f), FVector(3500.f, Y + 90.f, 100.f), P.Hull); }
	Map.Prop(TEXT("Prop_CutConsole"), FVector(3390.f, -250.f, 0.f), FVector(3460.f, -170.f, 96.f), P.Hull, LOCTEXT("Bridge", "Examine the bridge"), TEXT("HarrowerBridge"), {});
	Map.Box(TEXT("Bridge_CutConsole"), FVector(3400.f, -145.f, 0.f), FVector(3470.f, -70.f, 70.f), P.Hull);
	Map.Decor(TEXT("Bridge_CutEdge"), FVector(3395.f, -168.f, 60.f), FVector(3465.f, -164.f, 98.f), P.GlowOrange);
	Map.Fallen(FVector2D(3300.f, -330.f), 70.f, P.Cloth);
	Map.Fallen(FVector2D(3560.f, 330.f), -150.f, P.Cloth);
	Map.Fallen(FVector2D(3560.f, -480.f), 10.f, P.Cloth);
	ASpectreInteractableProp* Log = Map.Prop(TEXT("Prop_TacticalLog"), FVector(3490.f, 270.f, 0.f), FVector(3530.f, 300.f, 34.f), P.GlowGreen, LOCTEXT("Log", "Look at what the tactical officer is holding"), TEXT("HarrowerTacticalLog"), { AtStage(Wreck, TEXT("Search")), Condition(ESpectreConditionType::ObjectiveCompleted, Wreck, TEXT("Log"), true) });
	Log->bHiddenUnlessUsable = true;
	Map.Prop(TEXT("Prop_BridgeConsole"), FVector(3700.f, -90.f, 0.f), FVector(3770.f, 90.f, 108.f), P.Hull, LOCTEXT("Console", "Use the bridge console"), TEXT("HarrowerLog"), { AtStage(Wreck, TEXT("Knowledge")) });
	Map.Decor(TEXT("Bridge_Screen"), FVector(3694.f, -60.f, 70.f), FVector(3699.f, 20.f, 102.f), P.Glow);

	// --- Tovan and Nira (GDD 6.3) ---
	const TArray<FSpectreCondition> Quarrel = { AtStage(Wreck, TEXT("Quarrel")) };
	const FLinearColor TovanColour(0.45f, 0.36f, 0.24f);
	const FLinearColor NiraColour(0.2f, 0.05f, 0.1f);
	Map.Talker(TEXT("Tovan"), FVector2D(3150.f, 150.f), -90.f, TovanColour, TEXT("HarrowerQuarrel"), Quarrel);
	Map.Talker(TEXT("Nira"), FVector2D(3150.f, -150.f), 90.f, NiraColour, TEXT("HarrowerQuarrel"), Quarrel);
	const FSpectreCondition Duel = AtStage(Wreck, TEXT("Duel"));
	const FSpectreCondition Aftermath = AtStage(Wreck, TEXT("Aftermath"));
	const FSpectreCondition WithTovan = IsFlagged(TEXT("Harrower_SideTovanChosen"));
	const FSpectreCondition WithNira = IsFlagged(TEXT("Harrower_SideNiraChosen"));
	Map.FightWhile(TEXT("Encounter.Harrower.Quarrel"), { Duel, WithTovan }, { Map.At(TEXT("NiraRival"), 3300.f, -150.f, 180.f), Map.At(TEXT("TovanAlly"), 3000.f, 220.f, 0.f) });
	Map.FightWhile(TEXT("Encounter.Harrower.Quarrel"), { Duel, WithNira }, { Map.At(TEXT("TovanRival"), 3300.f, 150.f, 180.f), Map.At(TEXT("NiraAlly"), 3000.f, -220.f, 0.f) });
	Map.Talker(TEXT("Nira"), FVector2D(3300.f, -150.f), 180.f, NiraColour, TEXT("HarrowerNiraLast"), { Aftermath, WithTovan });
	Map.Npc(TEXT("Tovan"), FVector2D(3050.f, 260.f), -50.f, TovanColour, { Aftermath, WithTovan }, {});
	Map.Talker(TEXT("Tovan"), FVector2D(3300.f, 150.f), 180.f, TovanColour, TEXT("HarrowerTovanLast"), { Aftermath, WithNira });
	Map.Npc(TEXT("Nira"), FVector2D(3050.f, -260.f), 50.f, NiraColour, { Aftermath, WithNira }, {});
	return Map.Save();
}

/** A closed line with a warm floor, and the loading deck on its roof (GDD 7.1 and 7.2). */
bool SpectreGreybox::BuildCinderworks(const FPalette& Base)
{
	using namespace SpectreInvestigation;
	FPalette P = Base;
	P.Stone = Base.Rust;
	const FName Works(TEXT("M7_1_Cinderworks"));
	const FName Signal(TEXT("M7_2_CatchTheSignal"));
	const FLinearColor Furnace(1.f, 0.5f, 0.18f);
	const FLinearColor Sodium(1.f, 0.72f, 0.35f);
	const FLinearColor Alarm(1.f, 0.1f, 0.05f);
	const FLinearColor Worker(0.34f, 0.28f, 0.2f);

	FRoomMap Map(TEXT("/Game/Levels/Eriadu/L_Cinderworks"), P);
	Map.Daylight(FRotator(-7.f, -52.f, 0.f));
	Map.Start(FVector2D(-470.f, 0.f), 0.f);
	Map.Navigation(FVector(-600.f, -750.f, -50.f), FVector(8300.f, 1100.f, 300.f));
	Map.Party();
	Map.Scene(TEXT("CinderworksArrival"), { AtStage(Works, TEXT("Travel")) });

	// --- The yard, the time clock and an office with forms ---
	Map.Room(TEXT("Yard"), FVector2D(-600.f, -600.f), FVector2D(600.f, 600.f), 450.f, { { ESide::East, 0.f, 300.f, 320.f }, { ESide::North, -350.f, 200.f, 260.f } }, {}, false);
	Map.Lamps({ FVector2D(-100.f, -480.f), FVector2D(450.f, 420.f) }, 380.f, Sodium, 22.f, 900.f);
	Map.Terminal(FVector2D(-540.f, -480.f), 90.f, TEXT("CinderworksExit"));
	Map.Box(TEXT("Yard_Clock"), FVector(330.f, 360.f, 0.f), FVector(390.f, 440.f, 210.f), P.Hull);
	Map.Decor(TEXT("Yard_ClockFace"), FVector(324.f, 375.f, 140.f), FVector(329.f, 425.f, 190.f), P.GlowOrange);
	Map.Sign(TEXT("CINDERWORKS"), FVector(594.f, 0.f, 385.f), 180.f, 74.f, FColor(255, 170, 90));
	Map.Sign(TEXT("LINE 4 CLOSED"), FVector(594.f, -330.f, 230.f), 180.f, 34.f, FColor(255, 110, 80));
	Map.Talker(TEXT("Nara"), FVector2D(260.f, 340.f), -150.f, FLinearColor(0.5f, 0.3f, 0.12f), TEXT("NaraShift"));
	Map.Crowd(TEXT("Narrator"), { FVector(-120.f, 420.f, 0.f), FVector(-20.f, 440.f, 0.f), FVector(90.f, 420.f, 0.f), FVector(180.f, -420.f, 170.f), FVector(-260.f, -330.f, 100.f) }, Worker);
	for (int32 Stack = 0; Stack < 5; ++Stack)
	{
		const float X = -900.f + 1500.f * Stack;
		Map.Column(TEXT("Chimney"), FVector2D(X, 2300.f + 420.f * (Stack % 2)), 360.f, -800.f, 1900.f + 300.f * (Stack % 3), P.Hull);
		Map.Column(TEXT("Chimney_Rim"), FVector2D(X, 2300.f + 420.f * (Stack % 2)), 372.f, 1700.f + 300.f * (Stack % 3), 1760.f + 300.f * (Stack % 3), P.GlowOrange);
	}
	Map.Room(TEXT("Office"), FVector2D(-600.f, 650.f), FVector2D(-100.f, 1100.f), 320.f, {}, { ESide::South });
	Map.Lamp(FVector(-350.f, 860.f, 285.f), Sodium, 14.f, 560.f);
	Map.Box(TEXT("Office_Desk"), FVector(-330.f, 930.f, 0.f), FVector(-140.f, 1000.f, 80.f), P.Bronze);
	Map.Box(TEXT("Office_Forms"), FVector(-600.f, 1000.f, 0.f), FVector(-480.f, 1098.f, 240.f), P.Hull);
	Map.Talker(TEXT("Leston"), FVector2D(-400.f, 940.f), -80.f, FLinearColor(0.3f, 0.3f, 0.34f), TEXT("LestonOffice"));

	// --- The depot ---
	const TArray<FSpectreCondition> Looking = { AtStage(Works, TEXT("Components")) };
	Map.Room(TEXT("Depot"), FVector2D(650.f, -500.f), FVector2D(1550.f, 500.f), 450.f, {}, { ESide::West, ESide::East });
	Map.Lamps({ FVector2D(900.f, -200.f), FVector2D(1300.f, 200.f) }, 410.f, Sodium, 22.f, 850.f);
	for (const float Y : { -330.f, 250.f }) { Map.Box(TEXT("Depot_Shelf"), FVector(980.f, Y, 0.f), FVector(1240.f, Y + 80.f, 260.f), P.Metal); }
	Map.Reading(TEXT("Prop_Knees"), FVector(720.f, -480.f, 0.f), FVector(830.f, -390.f, 90.f), P.Hazard, LOCTEXT("Knees", "Open the crate with the orange stickers"), TEXT("ComponentKnees"), Looking);
	Map.Reading(TEXT("Prop_Eyes"), FVector(1410.f, 390.f, 0.f), FVector(1520.f, 480.f, 90.f), P.Hull, LOCTEXT("Eyes", "Open the crate with the straw"), TEXT("ComponentEyes"), Looking);
	Map.Reading(TEXT("Prop_Labels"), FVector(1080.f, -50.f, 0.f), FVector(1190.f, 50.f, 90.f), P.Cloth, LOCTEXT("Labels", "Read the label on the empty crate"), TEXT("ComponentLabels"), Looking);
	Map.Decor(TEXT("Eyes_Light"), FVector(1430.f, 410.f, 90.f), FVector(1500.f, 460.f, 93.f), P.GlowRed);

	// --- The assembly line ---
	Map.Room(TEXT("Assembly"), FVector2D(1600.f, -700.f), FVector2D(3400.f, 700.f), 560.f, { { ESide::West, 0.f, 300.f, 320.f }, { ESide::East, 0.f, 300.f, 320.f } });
	Map.Door(TEXT("Door_Assembly"), FVector(1560.f, -150.f, 0.f), FVector(1590.f, 150.f, 320.f), FVector(0.f, 0.f, -318.f), { StageDone(Works, TEXT("Components")) });
	Map.Lamps({ FVector2D(1950.f, 0.f), FVector2D(2500.f, 0.f), FVector2D(3050.f, 0.f) }, 500.f, Furnace, 34.f, 1100.f);
	for (const float Y : { -430.f, 330.f })
	{
		Map.Box(TEXT("Line_Belt"), FVector(1850.f, Y, 0.f), FVector(3150.f, Y + 100.f, 88.f), P.Black);
		for (int32 Droid = 0; Droid < 5; ++Droid)
		{
			const float X = 1930.f + 260.f * Droid;
			Map.Decor(TEXT("Line_Torso"), FVector(X, Y + 30.f, 88.f), FVector(X + 60.f, Y + 70.f, 150.f + 20.f * (Droid % 2)), P.Metal);
			Map.Decor(TEXT("Line_Eye"), FVector(X + 22.f, Y + 26.f, 130.f), FVector(X + 38.f, Y + 30.f, 136.f), Droid % 2 ? P.GlowRed : P.GlowOrange);
			Map.Box(TEXT("Line_Arm"), FVector(X + 130.f, Y + 30.f, 260.f), FVector(X + 160.f, Y + 70.f, 560.f), P.Hazard);
		}
	}
	Map.Hazard(FVector2D(2180.f, -140.f), FVector2D(2330.f, 140.f), { AtStage(Works, TEXT("Assembly")) }, 0.f, 9.f);
	Map.Hazard(FVector2D(2720.f, -140.f), FVector2D(2870.f, 140.f), { AtStage(Works, TEXT("Assembly")) }, 1.6f, 9.f);
	Map.Fight(TEXT("Encounter.Cinderworks.Assembly"), AtStage(Works, TEXT("Assembly")),
		{ Map.At(TEXT("PirateBlade"), 2450.f, -170.f, 180.f), Map.At(TEXT("PirateBlaster"), 2980.f, 130.f, 180.f), Map.Overhead(TEXT("SpiderDroid"), 2500.f, 60.f, 560.f) },
		{ Map.At(TEXT("PirateBlade"), 3250.f, 0.f, 180.f), Map.Overhead(TEXT("SpiderDroid"), 2900.f, -200.f, 560.f) })
		->Ground = FBox(FVector(1640.f, -700.f, 0.f), FVector(3400.f, 700.f, 300.f));

	// --- The machine hall, whose lights belong to whoever stands at the switchboxes ---
	const FSpectreCondition Dark = AtStage(Works, TEXT("Dark"));
	const FSpectreCondition Running = AtStage(Works, TEXT("Dark"), true);
	Map.Room(TEXT("Machines"), FVector2D(3450.f, -600.f), FVector2D(4700.f, 600.f), 500.f, { { ESide::East, 0.f, 260.f, 300.f } }, { ESide::West });
	Map.Box(TEXT("Machines_Header"), FVector(3400.f, -650.f, 500.f), FVector(3450.f, 650.f, 555.f), P.Stone);
	Map.Door(TEXT("Door_Machines"), FVector(3410.f, -150.f, 0.f), FVector(3440.f, 150.f, 320.f), FVector(0.f, 0.f, -318.f), { StageDone(Works, TEXT("Assembly")) });
	for (const FVector2D& Place : { FVector2D(3800.f, 0.f), FVector2D(4350.f, 0.f) }) { Map.LampWhen(FVector(Place, 450.f), Sodium, 40.f, 1100.f, { Running }); }
	for (const FVector2D& Place : { FVector2D(3520.f, 540.f), FVector2D(4100.f, -540.f), FVector2D(4640.f, 540.f) })
	{
		Map.LampWhen(FVector(Place, 160.f), Alarm, 8.f, 650.f, { Dark });
		Map.Scenery(TEXT("Machines_Alarm"), FVector(Place - FVector2D(12.f, 12.f), 150.f), FVector(Place + FVector2D(12.f, 12.f), 174.f), P.GlowRed, { Dark });
	}
	for (int32 Machine = 0; Machine < 4; ++Machine)
	{
		const float X = 3650.f + 620.f * (Machine / 2);
		const float Y = Machine % 2 ? 380.f : -540.f;
		Map.Box(TEXT("Machine"), FVector(X, Y, 0.f), FVector(X + 260.f, Y + 160.f, 230.f), P.Hull);
		const float Face = Machine % 2 ? Y - 5.f : Y + 160.f;
		Map.Scenery(TEXT("Machine_Running"), FVector(X + 40.f, Face, 90.f), FVector(X + 220.f, Face + 5.f, 150.f), P.GlowOrange, { Running });
	}
	Map.Hazard(FVector2D(3950.f, -300.f), FVector2D(4130.f, -120.f), { Dark }, 0.f, 10.f);
	Map.Hazard(FVector2D(4150.f, 130.f), FVector2D(4330.f, 310.f), { Dark }, 1.8f, 10.f);
	Map.Fight(TEXT("Encounter.Cinderworks.Saboteurs"), Dark, { Map.At(TEXT("Saboteur"), 4050.f, -430.f, 180.f), Map.At(TEXT("Saboteur"), 4250.f, 430.f, 180.f), Map.Overhead(TEXT("SpiderDroid"), 4400.f, 0.f, 500.f) })
		->Ground = FBox(FVector(3480.f, -600.f, 0.f), FVector(4700.f, 600.f, 300.f));
	Map.Fight(TEXT("Encounter.Cinderworks.Bodyguard"), AtStage(Works, TEXT("Guard")), { Map.At(TEXT("Bodyguard"), 4580.f, 0.f, 180.f) });

	// --- Up ---
	Map.Room(TEXT("Lift"), FVector2D(4750.f, -200.f), FVector2D(5150.f, 200.f), 320.f, {}, { ESide::West });
	Map.Lamp(FVector(4950.f, 0.f, 285.f), Sodium, 13.f, 500.f);
	Map.Door(TEXT("Door_Lift"), FVector(4710.f, -130.f, 0.f), FVector(4740.f, 130.f, 300.f), FVector(0.f, 0.f, -298.f), { StageDone(Works, TEXT("Guard")) });
	Map.Lift(TEXT("Prop_LiftUp"), FVector(5136.f, -40.f, 90.f), FVector(5149.f, 40.f, 170.f), P.GlowGreen, LOCTEXT("LiftUp", "Ride the freight lift to the loading deck"), TEXT("Cinderworks.ToDeck"), { StageDone(Works, TEXT("Guard")) });
	Map.Marker(TEXT("Cinderworks.ToDeck"), FVector2D(6720.f, 0.f), 0.f);
	Map.Marker(TEXT("Cinderworks.ToHall"), FVector2D(4930.f, 0.f), 180.f);

	// --- The loading deck: a claw, a song and a black ship ---
	Map.Room(TEXT("Deck"), FVector2D(6500.f, -700.f), FVector2D(8300.f, 700.f), 300.f, {}, { ESide::East }, false);
	Map.Box(TEXT("Deck_Field"), FVector(8300.f, -700.f, 0.f), FVector(8308.f, 700.f, 500.f), P.Glass);
	Map.Lamps({ FVector2D(6800.f, -550.f), FVector2D(6800.f, 550.f), FVector2D(7700.f, -550.f), FVector2D(7700.f, 550.f) }, 270.f, Sodium, 22.f, 1000.f);
	Map.Lift(TEXT("Prop_LiftDown"), FVector(6502.f, -40.f, 90.f), FVector(6515.f, 40.f, 170.f), P.GlowGreen, LOCTEXT("LiftDown", "Ride the freight lift down"), TEXT("Cinderworks.ToHall"), { AtStage(Signal, TEXT("Duel"), true), AtStage(Signal, TEXT("Claw"), true) });
	Map.Terminal(FVector2D(6570.f, -600.f), 90.f, TEXT("CinderworksExit"));
	for (int32 Crate = 0; Crate < 4; ++Crate) { Map.Box(TEXT("Deck_Crate"), FVector(7000.f + 190.f * Crate, 560.f, 0.f), FVector(7120.f + 190.f * Crate, 680.f, 110.f), Crate % 2 ? P.Hazard : P.Hull); }
	const TArray<FSpectreCondition> StillHere = { Condition(ESpectreConditionType::QuestCompleted, Signal, NAME_None, true) };
	Map.Scenery(TEXT("PirateShip"), FVector(8010.f, -170.f, 90.f), FVector(8280.f, 170.f, 250.f), P.Black, StillHere);
	Map.Scenery(TEXT("PirateShip_Wing"), FVector(8090.f, -520.f, 150.f), FVector(8240.f, 520.f, 172.f), P.Black, StillHere);
	Map.Scenery(TEXT("PirateShip_Eye"), FVector(8003.f, -60.f, 175.f), FVector(8009.f, 60.f, 187.f), P.GlowRed, StillHere);

	const FSpectreCondition Gantry = AtStage(Signal, TEXT("Gantry"));
	const FSpectreCondition Duel = AtStage(Signal, TEXT("Duel"));
	const FSpectreCondition Claw = AtStage(Signal, TEXT("Claw"));
	const FSpectreCondition Away = AtStage(Signal, TEXT("Away"));
	Map.Scene(TEXT("JinxMeeting"), { Gantry }, FBox(FVector(6500.f, -700.f, -50.f), FVector(8300.f, 700.f, 400.f)));
	Map.Npc(TEXT("JINX-7"), FVector2D(7450.f, -130.f), 180.f, JinxColour, { Gantry }, {});
	Map.Npc(TEXT("AXIOM-0"), FVector2D(7880.f, 260.f), -170.f, AxiomColour, { Gantry }, {});
	Map.Npc(TEXT("AXIOM-0"), FVector2D(7880.f, 260.f), -170.f, AxiomColour, { Duel }, {});
	Map.Npc(TEXT("AXIOM-0"), FVector2D(7880.f, 260.f), -170.f, AxiomColour, { Claw }, {});
	Map.Npc(TEXT("AXIOM-0"), FVector2D(7900.f, 120.f), 180.f, AxiomColour, { Away }, {});
	Map.Npc(TEXT("JINX-7"), FVector2D(7900.f, -120.f), 180.f, JinxColour, { Away }, {});
	ASpectreEncounter* Fight = Map.Fight(TEXT("Tracker.DuelOver"), Duel, { Map.At(TEXT("Jinx"), 7450.f, -130.f, 180.f), Map.At(TEXT("PirateBlade"), 7300.f, 280.f, 180.f) });
	Fight->Banter = TEXT("JinxBanter");
	ASpectreTracker* Tracker = Map.Spawn<ASpectreTracker>(TEXT("Tracker"), FVector(7450.f, -130.f, 100.f));
	Tracker->ActiveWhen->Conditions = { Duel };
	Tracker->TargetId = TEXT("JINX-7");
	Tracker->Flag = SpectreTags::Spectre_TrackerAttached;
	Tracker->SetFolderPath(TEXT("Encounters"));

	// The second chance hangs over the deck.
	const FVector2D Under(7350.f, -120.f);
	const FSpectreCondition Down = IsFlagged(TEXT("Cinderworks_ClawDown"));
	Map.Box(TEXT("Claw_Beam"), FVector(Under.X - 25.f, -750.f, 470.f), FVector(Under.X + 25.f, 750.f, 510.f), P.Hazard);
	for (const float Y : { -750.f, 700.f }) { Map.Box(TEXT("Claw_Post"), FVector(Under.X - 25.f, Y, 300.f), FVector(Under.X + 25.f, Y + 50.f, 470.f), P.Hazard); }
	Map.Column(TEXT("Claw_Chain"), Under, 14.f, 330.f, 470.f, P.Metal);
	Map.Box(TEXT("Claw_Palm"), FVector(Under.X - 80.f, Under.Y - 80.f, 300.f), FVector(Under.X + 80.f, Under.Y + 80.f, 330.f), P.Metal);
	for (const FVector2D& Finger : { FVector2D(-76.f, -76.f), FVector2D(76.f, -76.f), FVector2D(-76.f, 76.f), FVector2D(76.f, 76.f) })
	{
		Map.Scenery(TEXT("Claw_Finger"), FVector(Under + Finger - FVector2D(6.f, 6.f), 0.f), FVector(Under + Finger + FVector2D(6.f, 6.f), 300.f), P.Hazard, { Claw, Down });
	}
	Map.Prop(TEXT("Prop_ClawControl"), FVector(7050.f, 420.f, 0.f), FVector(7120.f, 490.f, 118.f), P.Hazard, LOCTEXT("Claw", "Use the loading claw"), TEXT("ClawControl"), { Claw, IsFlagged(TEXT("Cinderworks_ClawDown"), true) });
	Map.LampWhen(FVector(7085.f, 455.f, 210.f), FLinearColor(0.4f, 1.f, 0.5f), 14.f, 420.f, { Claw });
	Map.Npc(TEXT("JINX-7"), FVector2D(7560.f, -300.f), 60.f, JinxColour, { Claw, IsFlagged(TEXT("Cinderworks_ClawDown"), true) }, {});
	Map.Talker(TEXT("JINX-7"), Under, 180.f, JinxColour, TEXT("JinxCaught"), { Claw, Down });
	Map.Scene(TEXT("JinxLeaves"), { Claw, IsFlagged(TEXT("Cinderworks_ClawDown"), true) });
	Map.Scene(TEXT("AxiomDeparture"), { Away });
	return Map.Save();
}

/** The largest Republic base in the sector, on its worst day (GDD 7.3). */
bool SpectreGreybox::BuildVanguardStation(const FPalette& Base)
{
	using namespace SpectreInvestigation;
	FPalette P = Base;
	P.Stone = Base.Hull;
	P.DarkStone = Base.Metal;
	const FName Station(TEXT("M7_3_VanguardStation"));
	const FLinearColor White(0.85f, 0.92f, 1.f);
	const FLinearColor Alarm(1.f, 0.2f, 0.1f);
	const FLinearColor Core(0.3f, 0.75f, 1.f);

	FRoomMap Map(TEXT("/Game/Levels/Vanguard/L_VanguardStation"), P);
	Map.Space(FRotator(-30.f, 140.f, 0.f), 3.f, -1.f);
	Map.Start(FVector2D(-760.f, -520.f), 25.f);
	Map.Navigation(FVector(-900.f, -2400.f, -50.f), FVector(3250.f, 850.f, 300.f));
	Map.Party();

	// --- The hangar ---
	Map.Room(TEXT("Hangar"), FVector2D(-900.f, -800.f), FVector2D(1000.f, 800.f), 650.f, { { ESide::East, -300.f, 220.f, 280.f }, { ESide::East, 500.f, 240.f, 280.f }, { ESide::South, -500.f, 200.f, 260.f } }, { ESide::North });
	Map.Trigger(TEXT("Vanguard.Arrived"), FVector(-890.f, -650.f, 0.f), FVector(-560.f, -380.f, 250.f));
	Map.Box(TEXT("Hangar_Post"), FVector(-950.f, 800.f, 0.f), FVector(-800.f, 850.f, 650.f), P.Stone);
	Map.Box(TEXT("Hangar_Post"), FVector(900.f, 800.f, 0.f), FVector(1050.f, 850.f, 650.f), P.Stone);
	Map.Box(TEXT("Hangar_Lintel"), FVector(-800.f, 800.f, 560.f), FVector(900.f, 850.f, 650.f), P.Stone);
	Map.Box(TEXT("Hangar_Field"), FVector(-800.f, 822.f, 0.f), FVector(900.f, 828.f, 560.f), P.Glass);
	Map.Lamps({ FVector2D(-450.f, -300.f), FVector2D(450.f, -300.f), FVector2D(0.f, 400.f) }, 600.f, White, 55.f, 1400.f);
	Map.Lamp(FVector(850.f, 600.f, 350.f), Alarm, 12.f, 700.f);
	Map.Terminal(FVector2D(-840.f, -200.f), -45.f, TEXT("VanguardExit"));
	Map.Sign(TEXT("VANGUARD"), FVector(-250.f, -794.f, 420.f), 90.f, 110.f, FColor(170, 200, 255));
	Map.Ship(TEXT("Hangar_Fighter"), FVector2D(-450.f, 480.f), 420.f, P.Hull);
	for (const float Y : { -480.f, -80.f }) { Map.Box(TEXT("Hangar_Barricade"), FVector(-160.f, Y, 0.f), FVector(-110.f, Y + 240.f, 105.f), P.Hazard); }
	Map.Npc(TEXT("Rusk"), FVector2D(-420.f, -260.f), 200.f, RuskColour, { Condition(ESpectreConditionType::CharacterAlive, TEXT("Rusk")) }, {
		{ { AtStage(TEXT("B4_NoLooseEnds"), TEXT("Targets")), Flagged(TEXT("Loose_RuskMet"), true) }, TEXT("LooseRusk") },
		{ { Flagged(TEXT("Loose_RuskBeaten")) }, TEXT("LooseRuskEnd") },
		{ { AtStage(Station, TEXT("Orders")) }, TEXT("RuskPlatform") },
		{ { AtStage(Station, TEXT("Report")) }, TEXT("RuskAftermath") },
		{ {}, TEXT("RuskVanguard") } });
	Map.LooseEnd(TEXT("Rusk"), { Map.At(TEXT("RuskLast"), -420.f, -260.f, 180.f), Map.If(Flagged(TEXT("Loose_RuskQuiet"), true), Map.At(TEXT("RepublicTrooper"), -80.f, 250.f, 180.f)), Map.If(Flagged(TEXT("Loose_RuskQuiet"), true), Map.At(TEXT("RepublicTrooper"), 100.f, -100.f, 180.f)) });
	Map.Crowd(TEXT("RepublicSoldier"), { FVector(-600.f, 130.f, 0.f), FVector(-700.f, 40.f, -30.f), FVector(-300.f, -620.f, 40.f) }, TrooperColour);
	Map.Fight(TEXT("Encounter.Vanguard.Hangar"), AtStage(Station, TEXT("Hangar")),
		{ Map.At(TEXT("RepublicSoldier"), -240.f, -330.f, 0.f), Map.At(TEXT("RepublicSoldier"), -240.f, 60.f, 0.f), Map.At(TEXT("PirateBlade"), 480.f, 250.f, 180.f), Map.At(TEXT("PirateBlade"), 560.f, -150.f, 180.f), Map.At(TEXT("PirateBlaster"), 820.f, 60.f, 180.f) },
		{ Map.At(TEXT("PirateBlade"), 780.f, 400.f, 200.f), Map.At(TEXT("PirateBlaster"), 860.f, -480.f, 180.f), Map.Overhead(TEXT("SpiderDroid"), 500.f, 200.f, 650.f) });

	// --- Outside. The field holds the air in; the vents are another matter ---
	const FSpectreCondition Outside = AtStage(Station, TEXT("Platform"));
	Map.Door(TEXT("Door_Hull"), FVector(-600.f, -840.f, 0.f), FVector(-400.f, -810.f, 260.f), FVector(0.f, 0.f, -258.f), { StageDone(Station, TEXT("Orders")) });
	Map.Box(TEXT("Hull_WalkA"), FVector(-650.f, -2050.f, -50.f), FVector(-350.f, -850.f, 0.f), P.Metal);
	Map.Box(TEXT("Hull_WalkB"), FVector(-350.f, -2050.f, -50.f), FVector(1400.f, -1750.f, 0.f), P.Metal);
	Map.Box(TEXT("Hull_Platform"), FVector(1400.f, -2350.f, -50.f), FVector(2200.f, -1450.f, 0.f), P.Hull);
	struct FField { FVector2D Min; FVector2D Max; };
	for (const FField& Field : { FField{ { -656.f, -2056.f }, { -650.f, -850.f } }, FField{ { -350.f, -1750.f }, { -344.f, -850.f } }, FField{ { -650.f, -2056.f }, { 1400.f, -2050.f } }, FField{ { -350.f, -1750.f }, { 1400.f, -1744.f } },
		FField{ { 1394.f, -2350.f }, { 1400.f, -2050.f } }, FField{ { 1394.f, -1750.f }, { 1400.f, -1450.f } }, FField{ { 1400.f, -2356.f }, { 2200.f, -2350.f } }, FField{ { 1400.f, -1450.f }, { 2200.f, -1444.f } }, FField{ { 2200.f, -2350.f }, { 2206.f, -1450.f } } })
	{
		Map.Box(TEXT("Hull_Field"), FVector(Field.Min, 0.f), FVector(Field.Max, 420.f), P.Glass);
		Map.Box(TEXT("Hull_Rail"), FVector(Field.Min, 0.f), FVector(Field.Max + FVector2D(1.f, 1.f), 12.f), P.Glow);
	}
	Map.Lamps({ FVector2D(-500.f, -1300.f), FVector2D(-400.f, -1900.f), FVector2D(500.f, -1900.f), FVector2D(1800.f, -1900.f) }, 330.f, White, 14.f, 900.f);
	Map.Hazard(FVector2D(-650.f, -1330.f), FVector2D(-350.f, -1170.f), { Outside }, 0.f, 10.f);
	Map.Hazard(FVector2D(0.f, -2050.f), FVector2D(160.f, -1750.f), { Outside }, 1.2f, 10.f);
	Map.Hazard(FVector2D(800.f, -2050.f), FVector2D(960.f, -1750.f), { Outside }, 2.4f, 10.f);
	const FText Breaker = LOCTEXT("Breaker", "Reset the breaker");
	Map.Clue(TEXT("Breaker_1"), FVector(-645.f, -1580.f, 0.f), FVector(-595.f, -1500.f, 130.f), P.Hazard, Breaker, TEXT("Vanguard.Breaker"), { Outside });
	Map.Clue(TEXT("Breaker_2"), FVector(420.f, -2045.f, 0.f), FVector(500.f, -1995.f, 130.f), P.Hazard, Breaker, TEXT("Vanguard.Breaker"), { Outside });
	Map.Clue(TEXT("Breaker_3"), FVector(1160.f, -1805.f, 0.f), FVector(1240.f, -1755.f, 130.f), P.Hazard, Breaker, TEXT("Vanguard.Breaker"), { Outside });
	Map.Prop(TEXT("Prop_FireControl"), FVector(1900.f, -1960.f, 0.f), FVector(1960.f, -1840.f, 112.f), P.Black, LOCTEXT("Fire", "Use the platform's fire control"), TEXT("PlatformConsole"), { Outside });
	Map.Column(TEXT("Cannon_Base"), FVector2D(1650.f, -2180.f), 260.f, 0.f, 150.f, P.Metal);
	Map.Assembly(TEXT("Cannon_Barrels"), FVector(1650.f, -2180.f, 210.f), FRotator(18.f, -70.f, 0.f), {
		{ FVector(-120.f, -70.f, -60.f), FVector(110.f, 70.f, 60.f), P.Hull },
		{ FVector(110.f, -50.f, -14.f), FVector(460.f, -22.f, 14.f), P.Metal },
		{ FVector(110.f, 22.f, -14.f), FVector(460.f, 50.f, 14.f), P.Metal } }, true);
	Map.LampWhen(FVector(1650.f, -2050.f, 260.f), FLinearColor(0.4f, 1.f, 0.6f), 26.f, 800.f, { StageDone(Station, TEXT("Platform")) });

	// --- Operations, and the reactor's control room behind it ---
	const FBox Inner(FVector(1060.f, -800.f, 0.f), FVector(3200.f, 150.f, 300.f));
	Map.Room(TEXT("Operations"), FVector2D(1050.f, -800.f), FVector2D(2200.f, 150.f), 420.f, { { ESide::East, -300.f, 220.f, 280.f } }, { ESide::West });
	Map.Door(TEXT("Door_Operations"), FVector(1010.f, -410.f, 0.f), FVector(1040.f, -190.f, 280.f), FVector(0.f, 0.f, -278.f), { StageDone(Station, TEXT("Platform")) });
	Map.Lamps({ FVector2D(1350.f, -300.f), FVector2D(1900.f, -300.f) }, 380.f, White, 24.f, 900.f);
	for (const float X : { 1330.f, 1750.f }) { Map.Box(TEXT("Operations_Desk"), FVector(X, -720.f, 0.f), FVector(X + 180.f, -650.f, 100.f), P.Metal); Map.Decor(TEXT("Operations_Screen"), FVector(X + 10.f, -798.f, 140.f), FVector(X + 170.f, -793.f, 260.f), P.Glow); }
	Map.Room(TEXT("Reactor"), FVector2D(2250.f, -800.f), FVector2D(3200.f, 150.f), 420.f, {}, { ESide::West });
	Map.Lamps({ FVector2D(2500.f, 0.f), FVector2D(2500.f, -650.f) }, 380.f, White, 14.f, 750.f);
	Map.Column(TEXT("Reactor_Core"), FVector2D(3060.f, -560.f), 170.f, 0.f, 420.f, P.Glow);
	Map.Lamp(FVector(2930.f, -560.f, 220.f), Core, 26.f, 900.f);
	const FVector2D Console(2820.f, -250.f);
	Map.Box(TEXT("Reactor_Console"), FVector(Console - FVector2D(40.f, 80.f), 0.f), FVector(Console + FVector2D(40.f, 80.f), 108.f), P.Hazard);
	Map.Decor(TEXT("Reactor_Panel"), FVector(Console.X - 46.f, Console.Y - 60.f, 80.f), FVector(Console.X - 41.f, Console.Y + 60.f, 104.f), P.GlowGreen);
	Map.Talker(TEXT("StationTechnician"), FVector2D(3110.f, 70.f), -130.f, FLinearColor(0.5f, 0.42f, 0.14f), TEXT("ReactorTechnician"));
	ASpectreEncounter* Reactor = Map.Fight(TEXT("Encounter.Vanguard.Reactor"), AtStage(Station, TEXT("Reactor")),
		{ Map.At(TEXT("RepublicSoldier"), 2560.f, -120.f, 180.f), Map.At(TEXT("PirateBlade"), 1650.f, -180.f, 0.f), Map.At(TEXT("Saboteur"), 1700.f, -450.f, 0.f), Map.At(TEXT("Saboteur"), 1500.f, -60.f, 0.f) },
		{ Map.At(TEXT("PirateBlade"), 1150.f, -300.f, 0.f), Map.Overhead(TEXT("SpiderDroid"), 2400.f, -500.f, 420.f) });
	Reactor->Ground = Inner;
	Reactor->Protects = Map.Empty(TEXT("Reactor_Heart"), FVector(Console, 95.f));
	Reactor->ProtectsName = LOCTEXT("ReactorName", "The reactor console");
	Reactor->ProtectsFor = 60.f;
	Map.Fight(TEXT("Encounter.Vanguard.Bodyguard"), AtStage(Station, TEXT("Guard")), { Map.At(TEXT("RepublicSoldier"), 2350.f, -430.f, 180.f), Map.At(TEXT("Bodyguard"), 1350.f, -300.f, 0.f) });

	// --- The boarding craft: a tick with a door ---
	FPalette Tick = P;
	Map.Room(TEXT("Craft"), FVector2D(1050.f, 250.f), FVector2D(1950.f, 780.f), 320.f, {}, { ESide::West });
	Map.Door(TEXT("Door_Craft"), FVector(1010.f, 380.f, 0.f), FVector(1040.f, 620.f, 280.f), FVector(0.f, 0.f, -278.f), { StageDone(Station, TEXT("Guard")), StageDone(Station, TEXT("Craft"), true) });
	Map.Lamps({ FVector2D(1300.f, 500.f), FVector2D(1750.f, 500.f) }, 285.f, Alarm, 14.f, 600.f);
	for (int32 Rack = 0; Rack < 3; ++Rack) { Map.Box(TEXT("Craft_Rack"), FVector(1200.f + 220.f * Rack, 700.f, 0.f), FVector(1330.f + 220.f * Rack, 780.f, 200.f), Tick.Black); }
	Map.Decor(TEXT("Craft_Edge"), FVector(995.f, 380.f, 280.f), FVector(999.f, 620.f, 292.f), P.GlowRed);
	Map.Fight(TEXT("Encounter.Vanguard.Craft"), AtStage(Station, TEXT("Craft")), { Map.At(TEXT("PirateBlade"), 1420.f, 400.f, 180.f), Map.At(TEXT("PirateBlaster"), 1850.f, 480.f, 180.f), Map.Overhead(TEXT("SpiderDroid"), 1650.f, 560.f, 320.f) })
		->Ground = FBox(FVector(1060.f, 250.f, 0.f), FVector(1950.f, 780.f, 300.f));
	Map.Switch(TEXT("Prop_CraftClamps"), FVector(940.f, 680.f, 0.f), FVector(998.f, 760.f, 130.f), P.Hazard, LOCTEXT("CraftClamps", "Cut the clamps of the boarding craft"), TEXT("Vanguard.CraftReleased"), { AtStage(Station, TEXT("Craft")), Condition(ESpectreConditionType::ObjectiveCompleted, Station, TEXT("ClearCraft")) });
	return Map.Save();
}

/** An asteroid with a door in it, and a mat (GDD 7.4). */
bool SpectreGreybox::BuildDeadDrop(const FPalette& Base)
{
	using namespace SpectreInvestigation;
	FPalette P = Base;
	P.Stone = Base.DarkStone;
	P.DarkStone = Base.Metal;
	const FName Hideout(TEXT("M7_4_DeadDrop"));
	const FLinearColor Weld(0.6f, 0.8f, 1.f);
	const FLinearColor Alarm(1.f, 0.14f, 0.06f);
	const FLinearColor Violet(0.5f, 0.4f, 1.f);

	FRoomMap Map(TEXT("/Game/Levels/DeadDrop/L_DeadDrop"), P);
	Map.Indoors(-1.2f, 0.9f, 0.7f);
	Map.Start(FVector2D(-570.f, 0.f), 0.f);
	Map.Navigation(FVector(-700.f, -750.f, -50.f), FVector(4150.f, 750.f, 300.f));
	Map.Party();
	Map.Scene(TEXT("DeadDropArrival"), { AtStage(Hideout, TEXT("Travel")) });

	Map.Room(TEXT("Mouth"), FVector2D(-700.f, -250.f), FVector2D(-100.f, 250.f), 360.f, {}, { ESide::East });
	Map.Lamp(FVector(-400.f, 0.f, 320.f), Weld, 14.f, 650.f);
	Map.Terminal(FVector2D(-640.f, -190.f), 45.f, TEXT("DeadDropExit"));
	Map.Decor(TEXT("Mouth_Mat"), FVector(-300.f, -70.f, 0.f), FVector(-190.f, 70.f, 4.f), P.Hazard);
	Map.Sign(TEXT("WELCOME?"), FVector(-108.f, 0.f, 325.f), 180.f, 34.f, FColor(255, 190, 120));

	// --- The repair bay ---
	Map.Room(TEXT("Bay"), FVector2D(-50.f, -600.f), FVector2D(1400.f, 600.f), 480.f, { { ESide::West, 0.f, 260.f, 290.f } }, { ESide::East });
	Map.Lamps({ FVector2D(300.f, 0.f), FVector2D(1000.f, 0.f) }, 440.f, Weld, 32.f, 1000.f);
	for (int32 Bench = 0; Bench < 4; ++Bench)
	{
		const float X = 200.f + 620.f * (Bench / 2);
		const float Y = Bench % 2 ? 440.f : -540.f;
		Map.Box(TEXT("Bay_Bench"), FVector(X, Y, 0.f), FVector(X + 260.f, Y + 100.f, 85.f), P.Rust);
		Map.Decor(TEXT("Bay_Legless"), FVector(X + 40.f, Y + 30.f, 85.f), FVector(X + 110.f, Y + 75.f, 170.f), P.Metal);
		Map.Decor(TEXT("Bay_Eye"), FVector(X + 65.f, Y + (Bench % 2 ? 26.f : 75.f), 145.f), FVector(X + 85.f, Y + (Bench % 2 ? 30.f : 79.f), 152.f), P.GlowRed);
	}
	Map.Fight(TEXT("Encounter.DeadDrop.RepairBay"), AtStage(Hideout, TEXT("RepairBay")),
		{ Map.At(TEXT("PirateBlade"), 820.f, 220.f, 180.f), Map.At(TEXT("PirateBlaster"), 1220.f, 0.f, 180.f) },
		{ Map.At(TEXT("Saboteur"), 1250.f, -250.f, 180.f), Map.Overhead(TEXT("SpiderDroid"), 900.f, 250.f, 480.f), Map.Overhead(TEXT("SpiderDroid"), 500.f, -250.f, 480.f) })
		->Ground = FBox(FVector(-20.f, -600.f, 0.f), FVector(1400.f, 600.f, 300.f));

	// --- The signal array: what keeps this place off the charts ---
	const FSpectreCondition Jammed = AtStage(Hideout, TEXT("Signals"));
	Map.Room(TEXT("Array"), FVector2D(1450.f, -700.f), FVector2D(2900.f, 700.f), 620.f, { { ESide::West, 0.f, 260.f, 290.f }, { ESide::East, 0.f, 260.f, 290.f } });
	Map.Door(TEXT("Door_Array"), FVector(1410.f, -130.f, 0.f), FVector(1440.f, 130.f, 290.f), FVector(0.f, 0.f, -288.f), { StageDone(Hideout, TEXT("RepairBay")) });
	Map.Lamps({ FVector2D(1800.f, 200.f), FVector2D(2500.f, 0.f) }, 560.f, Violet, 30.f, 1100.f);
	int32 Mast = 0;
	for (const FVector2D& Place : { FVector2D(1850.f, -470.f), FVector2D(2250.f, 480.f), FVector2D(2650.f, -430.f) })
	{
		++Mast;
		Map.Column(TEXT("Mast"), Place, 70.f, 0.f, 620.f, P.Metal);
		for (int32 Ring = 0; Ring < 3; ++Ring) { Map.Column(TEXT("Mast_Ring"), Place, 130.f, 260.f + 110.f * Ring, 272.f + 110.f * Ring, P.Glow); }
		Map.LampWhen(FVector(Place, 200.f) + FVector(0.f, Place.Y < 0.f ? 90.f : -90.f, 0.f), Alarm, 12.f, 480.f, { Jammed });
		const float Side = Place.Y < 0.f ? 1.f : -1.f;
		const FVector2D Box(Place.X, Place.Y + 60.f * Side);
		Map.Clue(FString::Printf(TEXT("Mast_%d"), Mast), FVector(Box - FVector2D(35.f, 24.f), 0.f), FVector(Box + FVector2D(35.f, 24.f), 125.f), P.Hazard, LOCTEXT("Mast", "Shut the mast down"), TEXT("DeadDrop.MastDown"), { Jammed });
	}
	Map.Fight(TEXT("Encounter.DeadDrop.Array"), Jammed,
		{ Map.At(TEXT("PirateBlaster"), 2700.f, 0.f, 180.f), Map.At(TEXT("PirateBlade"), 2250.f, -150.f, 180.f), Map.Overhead(TEXT("SpiderDroid"), 2050.f, 150.f, 620.f) },
		{ Map.At(TEXT("PirateBlade"), 2780.f, 150.f, 180.f), Map.Overhead(TEXT("SpiderDroid"), 2400.f, 0.f, 620.f) })
		->Ground = FBox(FVector(1480.f, -700.f, 0.f), FVector(2900.f, 700.f, 300.f));

	// --- The vault ---
	const FSpectreCondition Waiting = AtStage(Hideout, TEXT("Axiom"));
	const FSpectreCondition Faced = IsFlagged(TEXT("DeadDrop_AxiomFaced"));
	Map.Room(TEXT("Vault"), FVector2D(2950.f, -600.f), FVector2D(4150.f, 600.f), 520.f, {}, { ESide::West });
	Map.Box(TEXT("Vault_Header"), FVector(2900.f, -650.f, 520.f), FVector(2950.f, 650.f, 615.f), P.Stone);
	Map.Door(TEXT("Door_Vault"), FVector(2910.f, -130.f, 0.f), FVector(2940.f, 130.f, 290.f), FVector(0.f, 0.f, -288.f), { StageDone(Hideout, TEXT("Signals")) });
	Map.Lamps({ FVector2D(3300.f, 0.f), FVector2D(3800.f, 0.f) }, 480.f, Weld, 30.f, 1000.f);
	Map.Scene(TEXT("AxiomVault"), { Waiting, IsFlagged(TEXT("DeadDrop_AxiomFaced"), true) }, FBox(FVector(2960.f, -600.f, -50.f), FVector(4150.f, 600.f, 400.f)));
	Map.Npc(TEXT("AXIOM-0"), FVector2D(3700.f, 0.f), 180.f, AxiomColour, { Waiting, IsFlagged(TEXT("DeadDrop_AxiomFaced"), true) }, {});
	Map.FightWhile(TEXT("Encounter.DeadDrop.Axiom"), { Waiting, Faced }, { Map.At(TEXT("Axiom"), 3700.f, 0.f, 180.f) })->Banter = TEXT("AxiomBanter");
	Map.Prop(TEXT("Prop_Speaker"), FVector(3000.f, 380.f, 0.f), FVector(3060.f, 440.f, 125.f), P.Black, LOCTEXT("Speaker", "Answer the speaker"), TEXT("JinxFarewell"), { StageDone(Hideout, TEXT("Axiom")) });
	Map.LampWhen(FVector(3060.f, 410.f, 200.f), FLinearColor(1.f, 0.6f, 0.2f), 16.f, 450.f, { AtStage(Hideout, TEXT("Farewell")) });
	const TArray<FSpectreCondition> Reading = { StageDone(Hideout, TEXT("Farewell")) };
	struct FRecord { FVector2D Place; FName Dialogue; UMaterialInterface* Light; FText Prompt; };
	for (const FRecord& Record : { FRecord{ { 3950.f, -330.f }, TEXT("ColumnRepublic"), P.Glow, LOCTEXT("Column1", "Read the first data column") }, FRecord{ { 4040.f, 0.f }, TEXT("ColumnSith"), P.GlowRed, LOCTEXT("Column2", "Read the second data column") }, FRecord{ { 3950.f, 330.f }, TEXT("ColumnKeys"), P.GlowGreen, LOCTEXT("Column3", "Read the third data column") } })
	{
		Map.Prop(TEXT("Prop_") + Record.Dialogue.ToString(), FVector(Record.Place - FVector2D(35.f, 35.f), 0.f), FVector(Record.Place + FVector2D(35.f, 35.f), 230.f), P.Black, Record.Prompt, Record.Dialogue, Reading);
		Map.Decor(TEXT("Column_Light"), FVector(Record.Place.X - 41.f, Record.Place.Y - 6.f, 20.f), FVector(Record.Place.X - 36.f, Record.Place.Y + 6.f, 215.f), Record.Light);
	}
	return Map.Save();
}

#undef LOCTEXT_NAMESPACE
