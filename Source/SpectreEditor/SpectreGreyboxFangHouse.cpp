// Star Wars: The Spectre - greybox level for the Gilded Fang's house on the canal (GDD 10.4).

#include "SpectreGreyboxEndings.h"
#include "SpectreGreyboxRooms.h"

#define LOCTEXT_NAMESPACE "SpectreGreyboxFangHouse"

bool SpectreGreybox::BuildFangHouse(const FPalette& P)
{
	const FName Boss(TEXT("M10_4_NewBoss"));
	const FLinearColor Gold(1.f, 0.78f, 0.35f);
	const FLinearColor Canal(0.35f, 0.6f, 0.8f);
	const FLinearColor VorgaColour(0.45f, 0.16f, 0.3f);
	const FSpectreCondition Raid = AtStage(Boss, TEXT("Raid"));
	const FSpectreCondition RaidOver = StageDone(Boss, TEXT("Raid"));
	FRoomMap Map(TEXT("/Game/Levels/Coruscant/L_FangHouse"), P);
	Map.Daylight(FRotator(-8.f, 35.f, 0.f));
	Map.Start(FVector2D(-2500.f, 0.f), 0.f);
	Map.Navigation(FVector(-2700.f, -1650.f, -50.f), FVector(1600.f, 1750.f, 300.f));
	Map.Party();

	// --- The landing, on the canal ---
	Map.Room(TEXT("Landing"), FVector2D(-2650.f, -600.f), FVector2D(-1400.f, 600.f), 60.f, {}, { ESide::East }, false);
	Map.Box(TEXT("Canal"), FVector(-6000.f, -6000.f, -420.f), FVector(-1500.f, 6000.f, -380.f), P.Glass);
	for (int32 House = 0; House < 9; ++House) { Map.Box(TEXT("Houses"), FVector(-6400.f, -5200.f + 1150.f * House, -380.f), FVector(-5500.f, -4200.f + 1150.f * House, 260.f + 260.f * ((House * 3) % 4)), House % 2 ? P.Rust : P.Metal); }
	Map.Box(TEXT("House_Front"), FVector(-1400.f, -1700.f, 0.f), FVector(-1350.f, -160.f, 760.f), P.Stone);
	Map.Box(TEXT("House_Front"), FVector(-1400.f, 160.f, 0.f), FVector(-1350.f, 1800.f, 760.f), P.Stone);
	Map.Box(TEXT("House_Front"), FVector(-1400.f, -160.f, 340.f), FVector(-1350.f, 160.f, 760.f), P.Stone);
	Map.Lamps({ FVector2D(-1700.f, 350.f), FVector2D(-1700.f, -350.f) }, 260.f, Gold, 14.f, 800.f);
	Map.Terminal(FVector2D(-2580.f, -480.f), 0.f, TEXT("TravelTerminal"));

	// --- The golden hall ---
	Map.Room(TEXT("Hall"), FVector2D(-1350.f, -800.f), FVector2D(1000.f, 800.f), 560.f, { { ESide::North, -900.f, 200.f, 270.f }, { ESide::North, 200.f, 200.f, 270.f }, { ESide::South, -500.f, 240.f, 280.f }, { ESide::East, 0.f, 420.f, 340.f } }, { ESide::West });
	for (const float X : { -850.f, -200.f, 450.f }) { for (const float Side : { -1.f, 1.f }) { Map.Column(TEXT("Hall_Pillar"), FVector2D(X, Side * 480.f), 120.f, 0.f, 560.f, P.Bronze); } }
	Map.Lamps({ FVector2D(-850.f, 0.f), FVector2D(-100.f, 0.f), FVector2D(650.f, 0.f) }, 500.f, Gold, 30.f, 1150.f);
	Map.Decor(TEXT("Hall_Ceiling"), FVector(-1300.f, -760.f, 552.f), FVector(960.f, 760.f, 558.f), P.Bronze);
	Map.Box(TEXT("Hall_Dais"), FVector(620.f, -330.f, 0.f), FVector(900.f, 330.f, 22.f), P.Cloth);
	Map.Box(TEXT("Chair_First"), FVector(760.f, -110.f, 22.f), FVector(850.f, -20.f, 75.f), P.Bronze);
	Map.Box(TEXT("Chair_FirstBack"), FVector(850.f, -110.f, 22.f), FVector(872.f, -20.f, 190.f), P.Bronze);
	Map.Box(TEXT("Chair_Second"), FVector(760.f, 40.f, 22.f), FVector(850.f, 130.f, 66.f), P.Rust);
	const FSpectreCondition VorgaLives = Condition(ESpectreConditionType::CharacterAlive, TEXT("Vorga"));
	Map.Npc(TEXT("Vorga"), FVector2D(600.f, -70.f), 180.f, VorgaColour, { VorgaLives, StageDone(Boss, TEXT("Face"), true), AtStage(Boss, TEXT("Raid"), true) }, {
		{ { AtStage(Boss, TEXT("Face")) }, TEXT("BossVorgaFace") }, { {}, TEXT("BossVorgaReport") } });
	// The front door goes first.
	Map.Door(TEXT("Door_Front"), FVector(-1390.f, -160.f, 0.f), FVector(-1360.f, 160.f, 340.f), FVector(0.f, 0.f, -335.f), { AtStage(Boss, TEXT("Fight"), true), AtStage(Boss, TEXT("Brawl"), true) });
	Map.Fight(TEXT("Encounter.Boss.Raid"), Raid,
		{ Map.At(TEXT("FangAlly"), -100.f, 260.f, 180.f), Map.At(TEXT("RaidConstable"), -1150.f, 60.f, 0.f), Map.At(TEXT("RaidConstable"), -1100.f, -220.f, 0.f), Map.At(TEXT("RaidShield"), -950.f, 0.f, 0.f) },
		{ Map.At(TEXT("RaidConstable"), -1500.f, 80.f, 0.f), Map.At(TEXT("RaidShield"), -1450.f, 0.f, 0.f) });

	// --- The back stairs, by way of the kitchen ---
	Map.Room(TEXT("Kitchen"), FVector2D(-1100.f, -1600.f), FVector2D(200.f, -850.f), 300.f, { { ESide::North, -500.f, 240.f, 280.f } });
	Map.Lamps({ FVector2D(-750.f, -1220.f), FVector2D(-120.f, -1220.f) }, 265.f, Gold, 10.f, 640.f);
	Map.Box(TEXT("Kitchen_Table"), FVector(-620.f, -1330.f, 0.f), FVector(-320.f, -1210.f, 85.f), P.Rust);
	Map.Box(TEXT("Kitchen_Stove"), FVector(20.f, -1590.f, 0.f), FVector(190.f, -1400.f, 95.f), P.Black);
	Map.FightWhile(TEXT("Encounter.Boss.Stairs"), { Raid, Condition(ESpectreConditionType::ObjectiveCompleted, Boss, TEXT("Hall")) }, { Map.At(TEXT("RaidConstable"), -950.f, -1450.f, 0.f), Map.At(TEXT("RaidShield"), -780.f, -1100.f, 0.f) }, { Map.At(TEXT("RaidConstable"), -900.f, -1000.f, 0.f) });
	Map.Npc(TEXT("Quill"), FVector2D(-150.f, -1350.f), 120.f, FLinearColor(0.4f, 0.36f, 0.3f), { AtStage(Boss, TEXT("Raid"), true), StageDone(Boss, TEXT("Face"), true) }, { { {}, TEXT("BossQuill") } });

	// --- The study, and the painting of the desk ---
	Map.Room(TEXT("Study"), FVector2D(-1250.f, 850.f), FVector2D(-350.f, 1650.f), 320.f, { { ESide::South, -900.f, 200.f, 270.f } });
	Map.Door(TEXT("Door_Study"), FVector(-1000.f, 810.f, 0.f), FVector(-800.f, 840.f, 270.f), FVector(195.f, 0.f, 0.f), { RaidOver });
	Map.Lamp(FVector(-800.f, 1250.f, 280.f), Gold, 13.f, 800.f);
	Map.Box(TEXT("Study_Desk"), FVector(-900.f, 1430.f, 0.f), FVector(-600.f, 1540.f, 80.f), P.Bronze);
	Map.Prop(TEXT("Prop_Painting"), FVector(-820.f, 1634.f, 110.f), FVector(-680.f, 1648.f, 210.f), P.GlowOrange, LOCTEXT("Painting", "Look at the painting of the desk"), TEXT("BossStudyDesk"), { AtStage(Boss, TEXT("Study")) });
	Map.Box(TEXT("Study_Sofa"), FVector(-1240.f, 1150.f, 0.f), FVector(-1150.f, 1400.f, 55.f), P.Cloth);
	Map.Prop(TEXT("Prop_Helmet"), FVector(-1150.f, 1240.f, 0.f), FVector(-1115.f, 1280.f, 30.f), P.Metal, LOCTEXT("Helmet", "Pick up the helmet"), TEXT("BossStudyLetter"), { AtStage(Boss, TEXT("Study")) });

	// --- The counting room ---
	Map.Room(TEXT("Counting"), FVector2D(-150.f, 850.f), FVector2D(650.f, 1500.f), 300.f, { { ESide::South, 200.f, 200.f, 270.f } });
	Map.Door(TEXT("Door_Counting"), FVector(100.f, 810.f, 0.f), FVector(300.f, 840.f, 270.f), FVector(195.f, 0.f, 0.f), { StageDone(Boss, TEXT("Study")) });
	Map.Lamp(FVector(250.f, 1170.f, 260.f), Canal, 11.f, 660.f);
	Map.Box(TEXT("Counting_Table"), FVector(120.f, 1240.f, 0.f), FVector(400.f, 1390.f, 80.f), P.Rust);
	Map.Prop(TEXT("Prop_Shipment"), FVector(140.f, 1255.f, 80.f), FVector(380.f, 1375.f, 90.f), P.Glow, LOCTEXT("Shipment", "Look at tonight's shipment"), TEXT("BossCounting"), { AtStage(Boss, TEXT("Turn")) });
	Map.Npc(TEXT("Odo"), FVector2D(-600.f, 620.f), -90.f, FLinearColor(0.26f, 0.2f, 0.14f), { AtStage(Boss, TEXT("Raid"), true), StageDone(Boss, TEXT("Face"), true) }, { { {}, TEXT("BossOdo") } });

	// --- The cellar door behind the chairs, and Duchess and Pudding ---
	Map.Room(TEXT("Pen"), FVector2D(1050.f, -500.f), FVector2D(1550.f, 500.f), 400.f, { { ESide::West, 0.f, 420.f, 340.f } });
	Map.Lamp(FVector(1300.f, 0.f, 350.f), FLinearColor(1.f, 0.3f, 0.2f), 10.f, 560.f);
	Map.Door(TEXT("Door_Pen"), FVector(1010.f, -210.f, 0.f), FVector(1040.f, 210.f, 340.f), FVector(0.f, 0.f, -335.f), { StageDone(Boss, TEXT("Face")) });
	for (const float Y : { -330.f, 260.f }) { Map.Box(TEXT("Pen_Bones"), FVector(1420.f, Y, 0.f), FVector(1530.f, Y + 90.f, 30.f), P.GlowWhite); }
	Map.Fight(TEXT("Encounter.Boss.Vorga"), AtStage(Boss, TEXT("Fight")), { Map.At(TEXT("VorgaNesh"), 700.f, 250.f, 180.f), Map.At(TEXT("Gundark"), 1250.f, 0.f, 180.f) }, { Map.At(TEXT("GundarkPudding"), 1300.f, 0.f, 180.f) })
		// Those who are listening are not made of stone.
		->TendedWhen = { AtStage(Boss, TEXT("Fight")) };

	// --- Those who were listening ---
	Map.Talker(TEXT("Quill"), FVector2D(150.f, -300.f), 90.f, FLinearColor(0.4f, 0.36f, 0.3f), TEXT("BossHeirs"), { AtStage(Boss, TEXT("Heirs")) });
	Map.Npc(TEXT("Odo"), FVector2D(300.f, 260.f), -120.f, FLinearColor(0.26f, 0.2f, 0.14f), { AtStage(Boss, TEXT("Heirs")) }, {});
	Map.FightWhile(TEXT("Encounter.Boss.Lieutenants"), { AtStage(Boss, TEXT("Brawl")) },
		{ Map.If(Flagged(TEXT("Boss_OdoShown"), true), Map.At(TEXT("OdoRival"), 250.f, 250.f, 180.f)), Map.If(Flagged(TEXT("Boss_OdoShown")), Map.At(TEXT("OdoAlly"), -300.f, 200.f, 0.f)), Map.At(TEXT("Underling"), 100.f, -300.f, 180.f), Map.At(TEXT("UnderlingGunner"), 500.f, 0.f, 180.f) },
		{ Map.At(TEXT("Underling"), -900.f, 600.f, 0.f) });
	Map.Prop(TEXT("Prop_Chair"), FVector(765.f, -105.f, 75.f), FVector(845.f, -25.f, 86.f), P.Cloth, LOCTEXT("Chair", "Sit down in the first chair"), TEXT("BossChair"), { AtStage(Boss, TEXT("Chair")) });
	FilmCriminalEnding(Map);
	return Map.Save();
}

#undef LOCTEXT_NAMESPACE
