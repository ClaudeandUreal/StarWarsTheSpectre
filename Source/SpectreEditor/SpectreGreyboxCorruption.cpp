// Star Wars: The Spectre - greybox levels for the search for the traitors: the Temple archive and Korriban (GDD 8.1).

#include "SpectreGreyboxRooms.h"

#define LOCTEXT_NAMESPACE "SpectreGreyboxCorruption"

/** Quiet, tall and indexed, with a reading room at the end in which somebody is always mending (GDD 8.1, branch A). */
bool SpectreGreybox::BuildTempleArchive(const FPalette& P)
{
	const FName Pages(TEXT("M8_1a_TempleLeak"));
	const FLinearColor Lantern(1.f, 0.82f, 0.55f);
	const FLinearColor Shelf(0.45f, 0.7f, 1.f);
	const FLinearColor Robe(0.4f, 0.33f, 0.24f);

	FRoomMap Map(TEXT("/Game/Levels/Coruscant/L_TempleArchive"), P);
	Map.Indoors(-0.8f, 1.2f, 0.7f);
	Map.Start(FVector2D(-470.f, 0.f), 0.f);
	Map.Navigation(FVector(-600.f, -550.f, -50.f), FVector(2200.f, 550.f, 300.f));
	Map.Party();

	Map.Room(TEXT("Archive"), FVector2D(-600.f, -500.f), FVector2D(900.f, 500.f), 600.f, { { ESide::East, 0.f, 260.f, 300.f } });
	Map.Lamps({ FVector2D(-250.f, 0.f), FVector2D(450.f, 0.f) }, 540.f, Lantern, 38.f, 1200.f);
	Map.Terminal(FVector2D(-540.f, -420.f), 45.f, TEXT("TravelReturn"));
	for (int32 Row = 0; Row < 6; ++Row)
	{
		const float X = -330.f + 520.f * (Row / 2);
		const bool bNorth = Row % 2 != 0;
		// Two shelves stay away from what has to be read.
		if (Row == 3) { continue; }
		const float Y0 = bNorth ? 250.f : -500.f;
		Map.Box(TEXT("Shelf"), FVector(X, Y0, 0.f), FVector(X + 60.f, Y0 + 250.f, 380.f), P.Bronze);
		for (int32 Board = 0; Board < 4; ++Board) { Map.Decor(TEXT("Shelf_Files"), FVector(X - 4.f, Y0 + 15.f, 60.f + 85.f * Board), FVector(X - 1.f, Y0 + 235.f, 78.f + 85.f * Board), P.Glow); }
		Map.Lamp(FVector(X - 60.f, Y0 + 125.f, 220.f), Shelf, 5.f, 360.f);
	}
	const TArray<FSpectreCondition> Tracing = { AtStage(Pages, TEXT("Traces")) };
	Map.Talker(TEXT("Meral"), FVector2D(40.f, -170.f), 150.f, FLinearColor(0.35f, 0.28f, 0.4f), TEXT("MeralArchive"));
	Map.Prop(TEXT("Prop_AccessLog"), FVector(-598.f, 180.f, 90.f), FVector(-580.f, 290.f, 200.f), P.Glow, LOCTEXT("AccessLog", "Read the access log"), TEXT("ArchiveAccessLog"), Tracing);
	Map.Box(TEXT("Table_Long"), FVector(280.f, 200.f, 0.f), FVector(620.f, 300.f, 80.f), P.Bronze);
	Map.Prop(TEXT("Prop_Reports"), FVector(410.f, 215.f, 80.f), FVector(490.f, 270.f, 94.f), P.Cloth, LOCTEXT("Reports", "Look at the thin mission reports"), TEXT("ArchiveReports"), Tracing);
	Map.Prop(TEXT("Prop_Rota"), FVector(520.f, -498.f, 100.f), FVector(610.f, -484.f, 210.f), P.Cloth, LOCTEXT("Rota", "Compare the guard rota"), TEXT("ArchiveRota"), Tracing);
	Map.Talker(TEXT("NightNovice"), FVector2D(780.f, 400.f), -140.f, Robe, TEXT("IlseNight"));

	Map.Room(TEXT("Reading"), FVector2D(950.f, -450.f), FVector2D(2150.f, 450.f), 480.f, {}, { ESide::West });
	Map.Lamps({ FVector2D(1250.f, 0.f), FVector2D(1850.f, 0.f) }, 430.f, Lantern, 26.f, 900.f);
	for (const float Y : { -390.f, 310.f }) { for (const float X : { 1150.f, 1600.f }) { Map.Box(TEXT("Reading_Desk"), FVector(X, Y, 0.f), FVector(X + 200.f, Y + 80.f, 78.f), P.Bronze); } }
	Map.Box(TEXT("Reading_Window"), FVector(2138.f, -260.f, 120.f), FVector(2149.f, 260.f, 400.f), P.Glow);
	Map.Column(TEXT("Reading_Stool"), FVector2D(1980.f, 70.f), 46.f, 0.f, 48.f, P.Cloth);
	Map.Talker(TEXT("Davin"), FVector2D(1930.f, 0.f), 180.f, Robe, TEXT("DavinReading"), { AtStage(Pages, TEXT("Fight"), true), AtStage(Pages, TEXT("Surrender"), true), Finished(Pages, true) });
	Map.Fight(TEXT("Encounter.Archive.Davin"), AtStage(Pages, TEXT("Fight")), { Map.At(TEXT("DavinOrr"), 1930.f, 0.f, 180.f) });
	Map.Talker(TEXT("Davin"), FVector2D(1700.f, 0.f), 180.f, Robe, TEXT("DavinBeaten"), { AtStage(Pages, TEXT("Surrender")) });
	return Map.Save();
}

/** The academy's court, where one always has to turn one's back on somebody (GDD 8.1, branch D). */
bool SpectreGreybox::BuildKorriban(const FPalette& Base)
{
	FPalette P = Base;
	P.Stone = Base.Rust;
	P.DarkStone = Base.DarkStone;
	const FName Traitor(TEXT("M8_1d_Korriban"));
	const FLinearColor Torch(1.f, 0.35f, 0.12f);
	const FLinearColor Cold(0.4f, 0.6f, 1.f);
	const FLinearColor Robe(0.12f, 0.04f, 0.05f);
	const FName Alive[] = { TEXT("Raxus"), TEXT("Vethric") };

	FRoomMap Map(TEXT("/Game/Levels/Korriban/L_Korriban"), P);
	Map.Daylight(FRotator(-16.f, 128.f, 0.f));
	Map.Start(FVector2D(-680.f, 0.f), 0.f);
	Map.Navigation(FVector(-800.f, -1800.f, -50.f), FVector(1500.f, 1350.f, 300.f));
	Map.Party();

	// --- The court ---
	Map.Room(TEXT("Court"), FVector2D(-800.f, -800.f), FVector2D(1500.f, 800.f), 620.f, { { ESide::North, 300.f, 220.f, 280.f }, { ESide::South, 300.f, 260.f, 300.f } }, {}, false);
	Map.Trigger(TEXT("Korriban.Arrived"), FVector(-790.f, -250.f, 0.f), FVector(-480.f, 250.f, 250.f));
	Map.Terminal(FVector2D(-740.f, -560.f), 45.f, TEXT("KorribanExit"));
	Map.Column(TEXT("Court_Circle"), FVector2D(350.f, 0.f), 760.f, 0.f, 3.f, P.Black);
	Map.Column(TEXT("Court_Inner"), FVector2D(350.f, 0.f), 700.f, 0.f, 5.f, P.Stone);
	for (const float X : { -350.f, 1000.f })
	{
		for (const float Y : { -640.f, 640.f })
		{
			// Giants, all of them facing the wrong way.
			Map.Box(TEXT("Statue_Base"), FVector(X - 110.f, Y - 110.f, 0.f), FVector(X + 110.f, Y + 110.f, 130.f), P.DarkStone);
			Map.Box(TEXT("Statue_Robe"), FVector(X - 75.f, Y - 75.f, 130.f), FVector(X + 75.f, Y + 75.f, 820.f), P.DarkStone);
			Map.Box(TEXT("Statue_Hood"), FVector(X - 50.f, Y - 50.f, 820.f), FVector(X + 50.f, Y + 50.f, 960.f), P.Black);
			Map.Lamp(FVector(X, Y - FMath::Sign(Y) * 160.f, 210.f), Torch, 16.f, 700.f);
		}
	}
	for (int32 Dune = 0; Dune < 6; ++Dune) { Map.Box(TEXT("Cliff"), FVector(-5000.f + 1900.f * Dune, 4200.f + 500.f * (Dune % 2), -600.f), FVector(-3400.f + 1900.f * Dune, 5400.f, 1100.f + 380.f * ((Dune * 3) % 4)), P.Stone); }
	Map.Column(TEXT("Court_Dais"), FVector2D(1330.f, 0.f), 300.f, 0.f, 14.f, P.Black);
	Map.Box(TEXT("Court_Seat"), FVector(1380.f, -60.f, 14.f), FVector(1450.f, 60.f, 180.f), P.Black);
	Map.Talker(TEXT("Vorun"), FVector2D(-180.f, 260.f), -140.f, Robe, TEXT("VorunKorriban"));
	Map.Talker(TEXT("Shyrra"), FVector2D(1230.f, -110.f), 180.f, FLinearColor(0.2f, 0.04f, 0.16f), TEXT("ShyrraKorriban"));
	Map.Talker(TEXT("Raxus"), FVector2D(780.f, 480.f), -120.f, FLinearColor(0.24f, 0.03f, 0.03f), TEXT("RaxusKorriban"), { Condition(ESpectreConditionType::CharacterAlive, Alive[0]), AtStage(Traitor, TEXT("Rival"), true) });
	Map.Box(TEXT("Court_StampDesk"), FVector(700.f, -590.f, 0.f), FVector(860.f, -520.f, 82.f), P.Metal);
	Map.Talker(TEXT("Vethric"), FVector2D(630.f, -520.f), 110.f, FLinearColor(0.16f, 0.15f, 0.17f), TEXT("VethricKorriban"), { Condition(ESpectreConditionType::CharacterAlive, Alive[1]), AtStage(Traitor, TEXT("Traitor"), true) });
	Map.Crowd(TEXT("SithInitiate"), { FVector(-120.f, -620.f, 60.f), FVector(20.f, -640.f, 90.f), FVector(560.f, 690.f, -90.f), FVector(1300.f, 420.f, -150.f) }, Robe);
	Map.Fight(TEXT("Encounter.Korriban.Raxus"), AtStage(Traitor, TEXT("Rival")), { Map.At(TEXT("Raxus"), 620.f, 200.f, 0.f) });
	Map.Fight(TEXT("Encounter.Korriban.Vethric"), AtStage(Traitor, TEXT("Traitor")), { Map.At(TEXT("Vethric"), 620.f, -260.f, 0.f) });

	// --- The overseers' holocomm room, and the boy who copies ---
	const TArray<FSpectreCondition> Searching = { AtStage(Traitor, TEXT("Evidence")) };
	Map.Room(TEXT("Comm"), FVector2D(0.f, 850.f), FVector2D(700.f, 1350.f), 340.f, {}, { ESide::South });
	Map.Lamp(FVector(350.f, 1120.f, 300.f), Cold, 14.f, 640.f);
	Map.Prop(TEXT("Prop_CommRecords"), FVector(120.f, 1280.f, 0.f), FVector(260.f, 1348.f, 130.f), P.Black, LOCTEXT("Comm", "Read the holocomm's records"), TEXT("KorribanComm"), Searching);
	Map.Decor(TEXT("Comm_Screen"), FVector(140.f, 1274.f, 80.f), FVector(240.f, 1279.f, 124.f), P.Glow);
	Map.Box(TEXT("Comm_CopyDesk"), FVector(560.f, 1200.f, 0.f), FVector(680.f, 1270.f, 80.f), P.Metal);
	Map.Talker(TEXT("Tavik"), FVector2D(530.f, 1130.f), -110.f, FLinearColor(0.22f, 0.12f, 0.12f), TEXT("TavikRecords"));

	// --- The old tomb ---
	Map.Room(TEXT("Tomb"), FVector2D(-50.f, -1750.f), FVector2D(650.f, -850.f), 460.f, {}, { ESide::North });
	Map.Lamps({ FVector2D(60.f, -1100.f), FVector2D(540.f, -1450.f) }, 200.f, Torch, 10.f, 620.f);
	for (const float X : { 60.f, 540.f }) { Map.Column(TEXT("Tomb_Pillar"), FVector2D(X, -1250.f), 80.f, 0.f, 460.f, P.DarkStone); }
	Map.Box(TEXT("Tomb_King"), FVector(220.f, -1740.f, 0.f), FVector(380.f, -1640.f, 400.f), P.DarkStone);
	Map.Box(TEXT("Tomb_Foot"), FVector(225.f, -1640.f, 0.f), FVector(285.f, -1560.f, 40.f), P.DarkStone);
	Map.Box(TEXT("Tomb_Foot"), FVector(315.f, -1640.f, 0.f), FVector(375.f, -1560.f, 40.f), P.DarkStone);
	Map.Prop(TEXT("Prop_TombBox"), FVector(385.f, -1625.f, 0.f), FVector(425.f, -1590.f, 24.f), P.GlowGreen, LOCTEXT("Tomb", "Look behind the king's left foot"), TEXT("KorribanTomb"), Searching);
	return Map.Save();
}

#undef LOCTEXT_NAMESPACE
