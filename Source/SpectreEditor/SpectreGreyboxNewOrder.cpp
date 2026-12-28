// Star Wars: The Spectre - greybox level for the New Order's Temple, which stands on one of three worlds (GDD 7.8, 8.3).

#include "SpectreGreyboxRooms.h"

#define LOCTEXT_NAMESPACE "SpectreGreyboxNewOrder"

/** Most of a wall, a roof with a gun on it, and a hall in which two armies will meet. */
bool SpectreGreybox::BuildNewOrderTemple(const FPalette& Base, ESpectreBaseWorld Place)
{
	const bool bBothawui = Place == ESpectreBaseWorld::Bothawui;
	const bool bRyloth = Place == ESpectreBaseWorld::Ryloth;
	FPalette P = Base;
	P.Stone = bBothawui ? Base.Stone : bRyloth ? Base.Rust : Base.Metal;
	P.DarkStone = bRyloth ? Base.Bronze : Base.DarkStone;
	const FName Roof(TEXT("M8_3c_Roof"));
	const FLinearColor Warm(1.f, 0.82f, 0.58f);
	const FLinearColor Robe(0.45f, 0.38f, 0.28f);
	const TCHAR* Packages[] = { TEXT("/Game/Levels/NewOrder/L_TempleBothawui"), TEXT("/Game/Levels/NewOrder/L_TempleRyloth"), TEXT("/Game/Levels/NewOrder/L_TempleOrdMantell") };

	FRoomMap Map(Packages[bBothawui ? 0 : bRyloth ? 1 : 2], P);
	Map.Daylight(bBothawui ? FRotator(-34.f, -60.f, 0.f) : bRyloth ? FRotator(-14.f, -35.f, 0.f) : FRotator(-24.f, -125.f, 0.f));
	Map.Start(FVector2D(0.f, -1700.f), 90.f);
	Map.Navigation(FVector(-3200.f, -1950.f, -50.f), FVector(2650.f, 750.f, 300.f));
	Map.Party();

	const FSpectreCondition Padawan = Flagged(TEXT("Joined_Padawan"));
	const FSpectreCondition Defector = Flagged(TEXT("Joined_Defector"));
	const FSpectreCondition Sentries = Flagged(TEXT("Built_Sentries"));

	// --- The landing pad ---
	Map.Room(TEXT("Pad"), FVector2D(-650.f, -1900.f), FVector2D(650.f, -650.f), 220.f, { { ESide::North, 0.f, 320.f, 220.f } }, { ESide::North }, false);
	Map.Trigger(TEXT("Roof.Arrived"), FVector(-400.f, -1890.f, 0.f), FVector(400.f, -1300.f, 250.f));
	Map.Terminal(FVector2D(-570.f, -1650.f), 0.f, TEXT("TravelReturn"));
	Map.Ship(TEXT("OurShip"), FVector2D(330.f, -1450.f), 380.f, P.Hull, 90.f);
	Map.Sign(TEXT("THE NEW ORD"), FVector(195.f, -1450.f, 175.f), 180.f, 44.f, FColor(150, 255, 190));

	// What the neighbours are like.
	for (int32 Index = 0; Index < 9; ++Index)
	{
		const float X = -5200.f + 1250.f * Index;
		const float Rise = 160.f * ((Index * 5) % 4);
		if (bBothawui) { Map.Column(TEXT("Hill"), FVector2D(X, 5200.f + Rise), 2600.f, -900.f, 180.f + Rise, P.Cloth); }
		else if (bRyloth) { Map.Column(TEXT("Mesa"), FVector2D(X, 4600.f + 3.f * Rise), 1300.f, -900.f, 700.f + 2.f * Rise, P.Stone); }
		else { Map.Box(TEXT("Yards"), FVector(X, 4200.f, -900.f), FVector(X + 900.f, 5400.f, 300.f + 2.f * Rise), P.Hull); }
	}
	if (bBothawui) { Map.Crowd(TEXT("Narrator"), { FVector(-2300.f, 1500.f, -60.f), FVector(-2150.f, 1520.f, -70.f), FVector(-2000.f, 1500.f, -80.f) }, FLinearColor(0.4f, 0.3f, 0.12f)); Map.Box(TEXT("Hill_Near"), FVector(-2600.f, 1400.f, -400.f), FVector(-1700.f, 2000.f, 0.f), P.Cloth); }
	if (bRyloth) { for (int32 Ladder = 0; Ladder < 3; ++Ladder) { Map.Box(TEXT("Ladder"), FVector(-560.f + 90.f * Ladder, -718.f, 0.f), FVector(-540.f + 90.f * Ladder, -702.f, 420.f), P.Metal); } }
	if (!bBothawui && !bRyloth)
	{
		Map.Box(TEXT("Crane_Mast"), FVector(-1200.f, 1500.f, -200.f), FVector(-1050.f, 1650.f, 1900.f), P.Hazard);
		Map.Box(TEXT("Crane_Arm"), FVector(-1200.f, 1530.f, 1780.f), FVector(900.f, 1620.f, 1880.f), P.Hazard);
	}

	// --- The hall ---
	Map.Room(TEXT("Hall"), FVector2D(-700.f, -600.f), FVector2D(700.f, 600.f), 560.f, { { ESide::South, 0.f, 320.f, 320.f }, { ESide::West, 0.f, 320.f, 320.f }, { ESide::East, 0.f, 260.f, 300.f } });
	Map.Lamps({ FVector2D(-350.f, -250.f), FVector2D(350.f, 250.f) }, 500.f, Warm, 46.f, 1200.f);
	for (const float X : { -450.f, 450.f }) { for (const float Y : { -420.f, 420.f }) { Map.Column(TEXT("Hall_Pillar"), FVector2D(X, Y), 80.f, 0.f, 560.f, P.Stone); } }
	Map.Box(TEXT("Hall_Table"), FVector(-160.f, 330.f, 0.f), FVector(160.f, 430.f, 78.f), P.Bronze);
	Map.Prop(TEXT("Prop_Works"), FVector(-60.f, 350.f, 78.f), FVector(40.f, 410.f, 86.f), P.GlowWhite, LOCTEXT("Works", "Look at the list of works"), TEXT("RoofWorks"), { AtStage(Roof, TEXT("Build")) });
	Map.Npc(TEXT("Jorad"), FVector2D(110.f, 230.f), -110.f, FLinearColor(0.5f, 0.44f, 0.32f), {}, { { { AtStage(Roof, TEXT("Recruit")), Flagged(TEXT("Joined_Padawan"), true), Flagged(TEXT("Turned_Padawan"), true) }, TEXT("RoofArrival") }, { {}, TEXT("JoradRoof") } });
	Map.Box(TEXT("Hall_Pan"), FVector(-560.f, 480.f, 0.f), FVector(-520.f, 520.f, 16.f), P.Metal);

	struct FVisitor { FName Who; FName Dialogue; FVector2D At; FLinearColor Colour; const TCHAR* Joined; };
	const FVisitor Visitors[] = {
		{ TEXT("DoubtingPadawan"), TEXT("VisitorPadawan"), FVector2D(-560.f, -330.f), Robe, TEXT("Joined_Padawan") },
		{ TEXT("SithInitiate"), TEXT("VisitorDefector"), FVector2D(-300.f, -500.f), FLinearColor(0.28f, 0.08f, 0.08f), TEXT("Joined_Defector") },
		{ TEXT("VillageHealer"), TEXT("VisitorHealer"), FVector2D(300.f, -500.f), FLinearColor(0.3f, 0.42f, 0.34f), TEXT("Joined_Healer") },
		{ TEXT("OldGunner"), TEXT("VisitorGunner"), FVector2D(560.f, -330.f), FLinearColor(0.35f, 0.36f, 0.32f), TEXT("Joined_Engineer") } };
	for (const FVisitor& Visitor : Visitors)
	{
		Map.Talker(Visitor.Who, Visitor.At, FMath::RadiansToDegrees(FMath::Atan2(-Visitor.At.Y, -Visitor.At.X)), Visitor.Colour, Visitor.Dialogue, { AtStage(Roof, TEXT("Recruit")) })->PresentWhen->Alternatives = { Flagged(Visitor.Joined) };
	}
	Map.Scenery(TEXT("Infirmary_Bed"), FVector(520.f, 380.f, 0.f), FVector(680.f, 560.f, 55.f), P.GlowWhite, { Flagged(TEXT("Built_Infirmary")) });
	Map.Scenery(TEXT("Workshop_Bench"), FVector(-690.f, 180.f, 0.f), FVector(-620.f, 420.f, 90.f), P.Hazard, { Flagged(TEXT("Built_Workshop")) });

	// --- The west court, and the generator ---
	Map.Room(TEXT("West"), FVector2D(-2700.f, -900.f), FVector2D(-750.f, 600.f), 300.f, { { ESide::West, 0.f, 420.f, 300.f } }, { ESide::East }, false);
	Map.Box(TEXT("West_Fill"), FVector(-750.f, -900.f, 0.f), FVector(-700.f, -650.f, 300.f), P.Stone);
	Map.Box(TEXT("West_Doorstep"), FVector(-3300.f, -500.f, -50.f), FVector(-2700.f, 500.f, 0.f), P.DarkStone);
	// The lander they came in stands across the end, and the sides are walled: nobody goes over the edge.
	Map.Box(TEXT("West_Lander"), FVector(-3350.f, -550.f, -50.f), FVector(-3150.f, 550.f, 340.f), P.Hull);
	Map.Box(TEXT("West_StepSouth"), FVector(-3300.f, -550.f, -50.f), FVector(-2700.f, -400.f, 300.f), P.Stone);
	Map.Box(TEXT("West_StepNorth"), FVector(-3300.f, 400.f, -50.f), FVector(-2700.f, 550.f, 300.f), P.Stone);
	const FVector2D Generator(-1050.f, -520.f);
	Map.Column(TEXT("Generator"), Generator, 170.f, 0.f, 210.f, P.Black);
	Map.Column(TEXT("Generator_Core"), Generator, 90.f, 210.f, 330.f, P.Glow);
	Map.Lamp(FVector(Generator, 420.f), FLinearColor(0.4f, 0.8f, 1.f), 26.f, 900.f);
	for (const FVector2D& Block : { FVector2D(-1500.f, 220.f), FVector2D(-1900.f, -420.f), FVector2D(-2250.f, 260.f) }) { Map.Box(TEXT("West_Blocks"), FVector(Block - FVector2D(90.f, 60.f), 0.f), FVector(Block + FVector2D(90.f, 60.f), 105.f), P.Stone); }
	Map.Scenery(TEXT("Sentry_Post"), FVector(-1290.f, -300.f, 0.f), FVector(-1230.f, -240.f, 40.f), P.GlowGreen, { Sentries });

	const TArray<FSpectreCondition> Tended = { Flagged(TEXT("Built_Infirmary")) };
	const TArray<FSpectreCondition> TendedByHealer = { Flagged(TEXT("Joined_Healer")) };
	ASpectreEncounter* West = Map.Fight(TEXT("Encounter.Roof.West"), AtStage(Roof, TEXT("Ground")),
		{ Map.If(Padawan, Map.At(TEXT("PadawanAlly"), -1200.f, 100.f, 180.f)), Map.If(Defector, Map.At(TEXT("DefectorAlly"), -1250.f, -80.f, 180.f)), Map.If(Sentries, Map.At(TEXT("SentryDroid"), -1200.f, -330.f, 180.f)),
			Map.At(TEXT("JediKnight"), -2450.f, 140.f, 0.f), Map.If(Padawan, Map.At(TEXT("JediKnight"), -2450.f, -140.f, 0.f)), Map.At(TEXT("RepublicTrooper"), -2620.f, 0.f, 0.f) },
		{ Map.At(TEXT("RepublicTrooper"), -2600.f, 160.f, 0.f), Map.If(Padawan, Map.At(TEXT("RepublicTrooper"), -2600.f, -160.f, 0.f)), Map.At(TEXT("JediKnight"), -2400.f, 0.f, 0.f) });
	Map.Protect(*West, TEXT("Generator_Heart"), FVector(Generator, 95.f), LOCTEXT("ShieldName", "The shield generator"), 45.f);
	West->TendedWhen = TendedByHealer;

	// --- The roof ---
	const FVector2D Top(0.f, 12000.f);
	// The same country, seen from above.
	for (int32 Index = 0; Index < 14; ++Index)
	{
		const float Angle = FMath::DegreesToRadians(360.f / 14.f * Index + 9.f);
		const FVector2D Far = Top + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * (4200.f + 700.f * (Index % 3));
		const float Rise = 220.f * ((Index * 5) % 4);
		if (bBothawui) { Map.Column(TEXT("Top_Hill"), Far, 2400.f, -2600.f, -900.f + Rise, P.Cloth); }
		else if (bRyloth) { Map.Column(TEXT("Top_Mesa"), Far, 1100.f, -2600.f, -500.f + 1.6f * Rise, P.Stone); }
		else { Map.Box(TEXT("Top_Yards"), FVector(Far - FVector2D(600.f, 500.f), -2600.f), FVector(Far + FVector2D(600.f, 500.f), -700.f + 1.3f * Rise), P.Hull); }
	}
	Map.Box(TEXT("Top_Ground"), FVector(Top - FVector2D(9000.f, 5500.f), -2700.f), FVector(Top + FVector2D(9000.f, 14000.f), -2600.f), P.DarkStone);
	Map.Room(TEXT("Top"), Top - FVector2D(700.f, 700.f), Top + FVector2D(700.f, 700.f), 70.f, {}, {}, false);
	Map.Box(TEXT("Top_Tower"), FVector(Top - FVector2D(745.f, 745.f), -1500.f), FVector(Top + FVector2D(745.f, 745.f), -55.f), P.Stone);
	const TArray<FSpectreCondition> SkyIsFull = { AtStage(Roof, TEXT("Sky")) };
	Map.Lift(TEXT("Prop_Stairs"), FVector(300.f, 560.f, 0.f), FVector(440.f, 598.f, 230.f), P.Bronze, LOCTEXT("Up", "Climb to the roof"), TEXT("Roof.ToTop"), SkyIsFull);
	Map.Marker(TEXT("Roof.ToTop"), Top + FVector2D(0.f, -420.f), 90.f);
	Map.Lift(TEXT("Prop_StairsDown"), FVector(Top.X - 660.f, Top.Y - 690.f, 0.f), FVector(Top.X - 520.f, Top.Y - 650.f, 230.f), P.Bronze, LOCTEXT("Down", "Go back down"), TEXT("Roof.ToHall"), {});
	Map.Marker(TEXT("Roof.ToHall"), FVector2D(370.f, 440.f), -90.f);
	ASpectreSkyGun* Gun = Map.Spawn<ASpectreSkyGun>(TEXT("SkyGun"), FVector(Top, 55.f), FRotator(0.f, 90.f, 0.f));
	Gun->ActiveWhen->Conditions = SkyIsFull;
	Gun->CooledWhen->Conditions = { Flagged(TEXT("Built_Workshop")) };
	Gun->CooledWhen->Alternatives = { Flagged(TEXT("Joined_Engineer")) };
	Gun->SturdyWhen->Conditions = { Flagged(TEXT("Built_Shield")) };
	Gun->EventId = TEXT("Roof.SkyClear");
	Gun->HullMaterial = P.Black;
	Gun->GlowMaterial = P.GlowRed;
	Gun->BoltMaterial = P.GlowGreen;
	Gun->Base->SetMaterial(0, P.Metal);
	for (UStaticMeshComponent* Part : Gun->Parts) { Part->SetMaterial(0, P.Metal); }
	Gun->SetFolderPath(TEXT("Encounters"));

	// --- The east wing, where the drawings are ---
	Map.Room(TEXT("East"), FVector2D(750.f, -450.f), FVector2D(2400.f, 450.f), 340.f, { { ESide::North, 1300.f, 220.f, 260.f }, { ESide::East, 0.f, 240.f, 260.f } }, { ESide::West });
	Map.Lamps({ FVector2D(1100.f, 0.f), FVector2D(1650.f, 0.f), FVector2D(2150.f, 0.f) }, 300.f, Warm, 15.f, 700.f);
	for (int32 Drawing = 0; Drawing < 6; ++Drawing) { Map.Decor(TEXT("Drawing"), FVector(900.f + 210.f * Drawing, -449.f, 100.f + 12.f * (Drawing % 3)), FVector(990.f + 210.f * Drawing, -446.f, 165.f + 12.f * (Drawing % 3)), Drawing % 2 ? P.GlowWhite : P.GlowOrange); }
	for (const float X : { 1150.f, 1550.f, 1950.f }) { Map.Box(TEXT("Bunk"), FVector(X, -440.f, 0.f), FVector(X + 190.f, -350.f, 48.f), P.Cloth); }
	const TArray<FSpectreCondition> Sealing = { AtStage(Roof, TEXT("Breach")), Condition(ESpectreConditionType::ObjectiveCompleted, Roof, TEXT("East")) };
	Map.Clue(TEXT("Prop_SealNorth"), FVector(1430.f, 425.f, 100.f), FVector(1490.f, 448.f, 180.f), P.GlowRed, LOCTEXT("Seal", "Close the breached door"), TEXT("Roof.DoorSealed"), Sealing);
	Map.Clue(TEXT("Prop_SealEast"), FVector(2375.f, 160.f, 100.f), FVector(2398.f, 220.f, 180.f), P.GlowRed, LOCTEXT("Seal", "Close the breached door"), TEXT("Roof.DoorSealed"), Sealing);
	Map.Door(TEXT("Door_NorthBreach"), FVector(1190.f, 460.f, 0.f), FVector(1410.f, 490.f, 260.f), FVector(0.f, 0.f, -255.f), { AtStage(Roof, TEXT("Breach")) });
	Map.Door(TEXT("Door_EastBreach"), FVector(2410.f, -120.f, 0.f), FVector(2440.f, 120.f, 260.f), FVector(0.f, 0.f, -255.f), { AtStage(Roof, TEXT("Breach")) });
	// The pods have rammed the doorways. Nobody can hide out there.
	Map.Box(TEXT("Breach_NorthPod"), FVector(1110.f, 501.f, -20.f), FVector(1490.f, 860.f, 330.f), P.Black);
	Map.Box(TEXT("Breach_EastPod"), FVector(2451.f, -240.f, -20.f), FVector(2800.f, 240.f, 330.f), P.Black);
	Map.Fight(TEXT("Encounter.Roof.East"), AtStage(Roof, TEXT("Breach")),
		{ Map.If(Padawan, Map.At(TEXT("PadawanAlly"), 900.f, 180.f, 0.f)), Map.If(Defector, Map.At(TEXT("DefectorAlly"), 900.f, -180.f, 0.f)),
			Map.At(TEXT("SithWarrior"), 1700.f, 120.f, 180.f), Map.If(Padawan, Map.At(TEXT("SithTrooper"), 2100.f, -150.f, 180.f)), Map.At(TEXT("SithTrooper"), 2150.f, 200.f, 180.f) },
		{ Map.At(TEXT("SithWarrior"), 2250.f, 60.f, 180.f), Map.At(TEXT("SithInitiate"), 1300.f, 380.f, -90.f), Map.At(TEXT("SithInitiate"), 2250.f, -200.f, 180.f) })->TendedWhen = Tended;

	// --- Two people walking ---
	const TArray<FSpectreCondition> Meeting = { AtStage(Roof, TEXT("Hall")), Flagged(TEXT("Roof_CaptainsMet"), true) };
	Map.Npc(TEXT("JediCaptain"), FVector2D(-420.f, 0.f), 0.f, Robe, Meeting, {});
	Map.Npc(TEXT("SithCaptain"), FVector2D(420.f, 0.f), 180.f, FLinearColor(0.1f, 0.03f, 0.04f), Meeting, {});
	Map.Scene(TEXT("RoofSpeech"), Meeting, FBox(FVector(-700.f, -600.f, 0.f), FVector(700.f, 600.f, 300.f)));
	Map.FightWhile(TEXT("Encounter.Roof.Captains"), { AtStage(Roof, TEXT("Hall")), Flagged(TEXT("Roof_CaptainsMet")) },
		{ Map.If(Padawan, Map.At(TEXT("PadawanAlly"), 60.f, -350.f, 180.f)), Map.If(Defector, Map.At(TEXT("DefectorAlly"), -60.f, -350.f, 0.f)), Map.If(Sentries, Map.At(TEXT("SentryDroid"), 0.f, -480.f, 90.f)),
			Map.At(TEXT("JediCaptain"), -480.f, 0.f, 0.f), Map.At(TEXT("SithCaptain"), 480.f, 0.f, 180.f) });

	// --- Thirty-one of them, sitting in two halves of one court ---
	const TArray<FSpectreCondition> Afterwards = { AtStage(Roof, TEXT("After")) };
	for (int32 Index = 0; Index < 5; ++Index)
	{
		Map.Npc(TEXT("JediKnight"), FVector2D(-1700.f - 110.f * Index, -300.f), 90.f, Robe, Afterwards, {});
		Map.Npc(TEXT("SithTrooper"), FVector2D(-1700.f - 110.f * Index, 380.f), -90.f, FLinearColor(0.07f, 0.06f, 0.07f), Afterwards, {});
	}
	return Map.Save();
}

#undef LOCTEXT_NAMESPACE
