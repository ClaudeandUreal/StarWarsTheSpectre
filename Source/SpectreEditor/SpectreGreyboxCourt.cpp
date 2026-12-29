// Star Wars: The Spectre - greybox level for the court of Korriban, from the lower hall to the throne (GDD 10.2).

#include "SpectreGreyboxEndings.h"
#include "SpectreGreyboxRooms.h"

#define LOCTEXT_NAMESPACE "SpectreGreyboxCourt"

bool SpectreGreybox::BuildDarkCourt(const FPalette& Base)
{
	FPalette P = Base;
	P.Stone = Base.Black;
	const FName Shadow(TEXT("M10_2_EmperorsShadow"));
	const FLinearColor Ember(1.f, 0.3f, 0.1f);
	const FLinearColor Pale(0.55f, 0.6f, 1.f);
	const FLinearColor Robe(0.12f, 0.04f, 0.05f);
	const FLinearColor Uniform(0.14f, 0.14f, 0.17f);
	FRoomMap Map(TEXT("/Game/Levels/Korriban/L_DarkCourt"), P);
	Map.Daylight(FRotator(-9.f, 170.f, 0.f));
	Map.Start(FVector2D(-2750.f, 0.f), 0.f);
	Map.Navigation(FVector(-2950.f, -2350.f, -50.f), FVector(2100.f, 2750.f, 300.f));
	Map.Party();
	const FSpectreCondition Active = Condition(ESpectreConditionType::QuestActive, Shadow);

	// --- The lower hall, where everybody waits ---
	Map.Room(TEXT("Lower"), FVector2D(-2900.f, -800.f), FVector2D(-600.f, 800.f), 560.f, {
		{ ESide::East, 0.f, 300.f, 380.f }, { ESide::South, -1200.f, 260.f, 300.f }, { ESide::North, -1200.f, 260.f, 300.f }, { ESide::North, -2400.f, 200.f, 270.f } });
	for (const float X : { -2300.f, -1700.f, -1050.f }) { for (const float Side : { -1.f, 1.f }) { Map.Column(TEXT("Lower_Pillar"), FVector2D(X, Side * 470.f), 140.f, 0.f, 560.f, P.DarkStone); Map.Lamp(FVector(X, Side * 340.f, 230.f), Ember, 9.f, 560.f); } }
	Map.Lamp(FVector(-1700.f, 0.f, 500.f), Pale, 22.f, 1400.f);
	Map.Lamp(FVector(-2850.f, 0.f, 420.f), Pale, 14.f, 900.f);
	Map.Box(TEXT("Lower_Carpet"), FVector(-2900.f, -100.f, 0.f), FVector(-600.f, 100.f, 2.f), P.Cloth);
	Map.Terminal(FVector2D(-2850.f, -650.f), 0.f, TEXT("CourtShip"));
	Map.Crowd(TEXT("Courtier"), { FVector(-2550.f, 650.f, -60.f), FVector(-2650.f, 560.f, -20.f), FVector(-1500.f, 690.f, -90.f), FVector(-2050.f, -700.f, 80.f) }, Robe);

	const FSpectreCondition RaxusLives = Condition(ESpectreConditionType::CharacterAlive, TEXT("Raxus"));
	Map.Npc(TEXT("Raxus"), FVector2D(-1900.f, -560.f), 80.f, FLinearColor(0.2f, 0.06f, 0.05f), { RaxusLives, Flagged(TEXT("Court_RaxusDuel"), true), Flagged(TEXT("Court_RaxusExposed"), true) }, { { {}, TEXT("CourtRaxus") } });
	Map.Reading(TEXT("Prop_Dents"), FVector(-1960.f, -620.f, 0.f), FVector(-1840.f, -500.f, 3.f), P.Rust, LOCTEXT("Dents", "Look at the marks on the floor"), TEXT("CourtRaxusDead"), { Condition(ESpectreConditionType::CharacterDead, TEXT("Raxus")) });
	Map.FightWhile(TEXT("Encounter.Court.Raxus"), { AtStage(Shadow, TEXT("Rival")), Flagged(TEXT("Court_RaxusDuel")), RaxusLives }, { Map.At(TEXT("Raxus"), -1700.f, -200.f, 90.f) });
	Map.Talker(TEXT("Morrow"), FVector2D(-1550.f, 560.f), -90.f, Uniform, TEXT("CourtMorrow"));
	Map.Talker(TEXT("Vane"), FVector2D(-2150.f, 560.f), -90.f, FLinearColor(0.22f, 0.2f, 0.16f), TEXT("CourtVane"));

	// --- The hall of the trial ---
	const FSpectreCondition Trying = AtStage(Shadow, TEXT("Trial"));
	Map.Room(TEXT("Trial"), FVector2D(-1900.f, -2300.f), FVector2D(-500.f, -850.f), 480.f, { { ESide::North, -1200.f, 260.f, 300.f } });
	Map.Door(TEXT("Door_Trial"), FVector(-1330.f, -840.f, 0.f), FVector(-1070.f, -810.f, 300.f), FVector(0.f, 0.f, -295.f), { StageDone(Shadow, TEXT("Allies")) });
	Map.Lamps({ FVector2D(-1500.f, -1600.f), FVector2D(-900.f, -1600.f) }, 430.f, Pale, 18.f, 1000.f);
	for (const FVector2D& Stone : { FVector2D(-1650.f, -1250.f), FVector2D(-750.f, -1250.f), FVector2D(-1650.f, -1950.f), FVector2D(-750.f, -1950.f) }) { Map.Column(TEXT("Trial_Stone"), Stone, 130.f, 0.f, 260.f, P.DarkStone); }
	Map.Fight(TEXT("Encounter.Court.Trial"), Trying,
		{ Map.At(TEXT("EmperorsGuard"), -1500.f, -1950.f, 90.f), Map.At(TEXT("EmperorsGuard"), -900.f, -1950.f, 90.f) },
		{ Map.At(TEXT("EmperorsGuard"), -1200.f, -2150.f, 90.f), Map.At(TEXT("SithWarrior"), -800.f, -1700.f, 90.f) });
	Map.Box(TEXT("Trial_Table"), FVector(-1330.f, -2230.f, 0.f), FVector(-1070.f, -2080.f, 82.f), P.Bronze);
	Map.Prop(TEXT("Prop_Table"), FVector(-1310.f, -2210.f, 82.f), FVector(-1090.f, -2100.f, 92.f), P.GlowRed, LOCTEXT("Table", "Look at the war table"), TEXT("CourtTable"), { Trying });

	// --- The long stair, under the sky ---
	Map.Room(TEXT("Stair"), FVector2D(-1800.f, 850.f), FVector2D(-600.f, 2650.f), 110.f, { { ESide::South, -1200.f, 260.f, 300.f } }, {}, false);
	Map.Box(TEXT("Stair_Gable"), FVector(-1800.f, 800.f, 110.f), FVector(-1330.f, 845.f, 560.f), P.Stone);
	Map.Box(TEXT("Stair_Gable"), FVector(-1070.f, 800.f, 110.f), FVector(-600.f, 845.f, 560.f), P.Stone);
	Map.Door(TEXT("Door_Stair"), FVector(-1330.f, 810.f, 0.f), FVector(-1070.f, 840.f, 300.f), FVector(0.f, 0.f, -295.f), { StageDone(Shadow, TEXT("Trial")) });
	for (int32 Step = 0; Step < 9; ++Step) { Map.Decor(TEXT("Stair_Edge"), FVector(-1790.f, 1000.f + 180.f * Step, 0.f), FVector(-610.f, 1012.f + 180.f * Step, 3.f), P.Rust); }
	for (int32 Cliff = 0; Cliff < 6; ++Cliff) { Map.Box(TEXT("Cliff"), FVector(-6200.f + 1700.f * Cliff, 5200.f + 300.f * (Cliff % 2), -2200.f), FVector(-4500.f + 1700.f * Cliff, 6800.f, 300.f + 330.f * ((Cliff * 3) % 4)), P.Rust); }
	Map.Lamps({ FVector2D(-1650.f, 1200.f), FVector2D(-750.f, 2200.f) }, 260.f, Ember, 16.f, 900.f);
	const FSpectreCondition RhyneLives = Condition(ESpectreConditionType::CharacterAlive, TEXT("Rhyne"));
	Map.Talker(TEXT("Rhyne"), FVector2D(-1200.f, 1900.f), -90.f, FLinearColor(0.55f, 0.5f, 0.42f), TEXT("CourtRhyne"), { AtStage(Shadow, TEXT("Stair")), Flagged(TEXT("Court_RhyneMet"), true), RhyneLives });
	Map.FightWhile(TEXT("Encounter.Court.Rhyne"), { AtStage(Shadow, TEXT("Stair")), Flagged(TEXT("Court_RhyneMet")), RhyneLives }, { Map.At(TEXT("RhyneStair"), -1200.f, 2000.f, -90.f) });

	// --- The room with the empty cup ---
	const FSpectreCondition VorunLives = Condition(ESpectreConditionType::CharacterAlive, TEXT("Vorun"));
	Map.Room(TEXT("Study"), FVector2D(-2850.f, 850.f), FVector2D(-1850.f, 1750.f), 330.f, { { ESide::South, -2400.f, 200.f, 270.f } });
	Map.Lamps({ FVector2D(-2350.f, 1300.f) }, 290.f, Ember, 13.f, 860.f);
	Map.Box(TEXT("Study_Table"), FVector(-2440.f, 1590.f, 0.f), FVector(-2260.f, 1690.f, 72.f), P.Bronze);
	for (int32 Cup = 0; Cup < 3; ++Cup) { Map.Column(TEXT("Study_Cup"), FVector2D(-2410.f + 60.f * Cup, 1640.f), 14.f, 72.f, 86.f, P.Glass); }
	Map.Npc(TEXT("Vorun"), FVector2D(-2350.f, 1500.f), -90.f, FLinearColor(0.1f, 0.03f, 0.04f), { VorunLives, Flagged(TEXT("Court_VorunDuel"), true), Flagged(TEXT("Court_VorunExiled"), true) }, { { {}, TEXT("CourtVorun") } });
	Map.FightWhile(TEXT("Encounter.Court.Vorun"), { AtStage(Shadow, TEXT("Teacher")), Flagged(TEXT("Court_VorunDuel")), VorunLives }, { Map.At(TEXT("Vorun"), -2350.f, 1450.f, -90.f) });

	// --- The door to the throne, and who stands beside it ---
	const FSpectreCondition ShyrraLives = Condition(ESpectreConditionType::CharacterAlive, TEXT("Shyrra"));
	Map.Npc(TEXT("Shyrra"), FVector2D(-720.f, 230.f), 180.f, FLinearColor(0.3f, 0.02f, 0.1f), { ShyrraLives, Flagged(TEXT("Court_ShyrraDuel"), true), Flagged(TEXT("Court_ShyrraOutplayed"), true) }, { { {}, TEXT("CourtShyrra") } });
	Map.FightWhile(TEXT("Encounter.Court.Shyrra"), { AtStage(Shadow, TEXT("Lady")), Flagged(TEXT("Court_ShyrraDuel")), ShyrraLives }, { Map.At(TEXT("ShyrraRival"), -900.f, 0.f, 180.f) });
	Map.DoorForAny(TEXT("Door_Throne"), FVector(-590.f, -150.f, 0.f), FVector(-560.f, 150.f, 380.f), FVector(0.f, 0.f, -375.f), { StageDone(Shadow, TEXT("Stair"), true) }, { StageDone(Shadow, TEXT("Lady")) });

	// --- The throne ---
	const FSpectreCondition Storm = Flagged(TEXT("Court_MalivarUnbound"));
	Map.Room(TEXT("Throne"), FVector2D(-550.f, -950.f), FVector2D(1950.f, 950.f), 760.f, { { ESide::West, 0.f, 300.f, 380.f } }, {}, false);
	// Four slabs of roof. He'll let go of them.
	for (int32 Slab = 0; Slab < 4; ++Slab)
	{
		const float X = -600.f + 650.f * Slab;
		Map.Door(TEXT("Roof_Slab"), FVector(X, -1000.f, 760.f), FVector(X + 650.f, 1000.f, 810.f), FVector(0.f, Slab % 2 ? 4200.f : -4200.f, 900.f), { Storm });
	}
	for (const float X : { -150.f, 500.f, 1150.f }) { for (const float Side : { -1.f, 1.f }) { Map.Column(TEXT("Throne_Pillar"), FVector2D(X, Side * 640.f), 170.f, 0.f, 760.f, P.DarkStone); Map.Lamp(FVector(X, Side * 500.f, 280.f), Ember, 14.f, 760.f); } }
	Map.LampWhen(FVector(700.f, 0.f, 700.f), Pale, 90.f, 2400.f, { Storm });
	Map.Box(TEXT("Throne_Carpet"), FVector(-550.f, -110.f, 0.f), FVector(1500.f, 110.f, 2.f), P.Cloth);
	Map.Box(TEXT("Throne_Step"), FVector(1500.f, -330.f, 0.f), FVector(1950.f, 330.f, 26.f), P.Bronze);
	Map.Box(TEXT("Throne_Seat"), FVector(1740.f, -60.f, 26.f), FVector(1850.f, 60.f, 78.f), P.DarkStone);
	Map.Box(TEXT("Throne_Back"), FVector(1850.f, -90.f, 26.f), FVector(1900.f, 90.f, 420.f), P.DarkStone);
	Map.Decor(TEXT("Throne_Lamps"), FVector(1930.f, -420.f, 330.f), FVector(1944.f, 420.f, 420.f), P.GlowRed);
	// Last words, as soon as each of the three has been beaten.
	for (const TCHAR* Who : { TEXT("Raxus"), TEXT("Vorun"), TEXT("Shyrra") })
	{
		const FName Stage = FCString::Strcmp(Who, TEXT("Raxus")) == 0 ? TEXT("Rival") : FCString::Strcmp(Who, TEXT("Vorun")) == 0 ? TEXT("Teacher") : TEXT("Lady");
		Map.Scene(FName(FString(TEXT("Court")) + Who + TEXT("Fallen")), { AtStage(Shadow, Stage), Condition(ESpectreConditionType::ObjectiveCompleted, Shadow, FName(FString(TEXT("Duel")) + Who)), Condition(ESpectreConditionType::CharacterAlive, Who) });
	}
	const FSpectreCondition Finishing = AtStage(Shadow, TEXT("Storm"));
	int32 Strike = 0;
	for (const FVector2D& Place : { FVector2D(150.f, 260.f), FVector2D(820.f, -300.f), FVector2D(1250.f, 330.f), FVector2D(100.f, -420.f) }) { Map.Hazard(Place - FVector2D(130.f, 130.f), Place + FVector2D(130.f, 130.f), { Finishing }, 0.9f * Strike++, 10.f); }
	for (const FVector2D& Rubble : { FVector2D(350.f, 560.f), FVector2D(1350.f, -560.f), FVector2D(-300.f, 480.f) }) { Map.Scenery(TEXT("Throne_Rubble"), FVector(Rubble - FVector2D(80.f, 60.f), 0.f), FVector(Rubble + FVector2D(80.f, 60.f), 70.f), P.Stone, { Storm }); }

	const FSpectreCondition Emperor = Condition(ESpectreConditionType::CharacterAlive, TEXT("Malivar"));
	Map.Npc(TEXT("Malivar"), FVector2D(1650.f, 0.f), 180.f, FLinearColor(0.05f, 0.03f, 0.06f), { Emperor, Active, StageDone(Shadow, TEXT("Throne"), true) },
		{ { { AtStage(Shadow, TEXT("Throne")) }, TEXT("CourtThrone") }, { {}, TEXT("CourtMalivarReport") } });
	Map.Fight(TEXT("Encounter.Court.Malivar"), AtStage(Shadow, TEXT("Emperor")), { Map.At(TEXT("Malivar"), 1200.f, 0.f, 180.f), Map.At(TEXT("EmperorsGuard"), 950.f, 480.f, 180.f) });
	Map.Fight(TEXT("Encounter.Court.Storm"), Finishing, { Map.At(TEXT("MalivarUnbound"), 1100.f, 0.f, 180.f) });
	Map.Prop(TEXT("Prop_Throne"), FVector(1730.f, -50.f, 78.f), FVector(1840.f, 50.f, 90.f), P.Cloth, LOCTEXT("Seat", "Go to the throne"), TEXT("CourtThroneTaken"), { AtStage(Shadow, TEXT("Shadow")) });
	FilmSithEnding(Map);
	return Map.Save();
}

#undef LOCTEXT_NAMESPACE
