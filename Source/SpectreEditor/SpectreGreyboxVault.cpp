// Star Wars: The Spectre - greybox level for the holocron heist: the Jedi Temple at the third bell (GDD 8.3).

#include "SpectreGreyboxRooms.h"

#define LOCTEXT_NAMESPACE "SpectreGreyboxVault"

/** One long gallery with alcoves, three ways into it, and at its end a room that listens. */
bool SpectreGreybox::BuildHolocronVault(const FPalette& P)
{
	const FName Heist(TEXT("M8_3d_Holocrons"));
	const FLinearColor Moon(0.45f, 0.6f, 1.f);
	const FLinearColor Lantern(1.f, 0.78f, 0.45f);
	FRoomMap Map(TEXT("/Game/Levels/Coruscant/L_HolocronVault"), P);
	Map.Indoors(-1.2f, 0.9f, 0.5f);
	Map.Start(FVector2D(-3350.f, -700.f), 90.f);
	Map.Navigation(FVector(-3500.f, -1500.f, -50.f), FVector(2200.f, 700.f, 300.f));

	const TArray<FSpectreCondition> Sneaking = { AtStage(Heist, TEXT("Inside")) };

	// --- The ways in ---
	Map.Room(TEXT("Cistern"), FVector2D(-3500.f, -900.f), FVector2D(-3200.f, -300.f), 260.f, {}, { ESide::North });
	Map.Lamp(FVector(-3350.f, -600.f, 220.f), Moon, 5.f, 460.f);
	Map.Column(TEXT("Cistern_Grating"), FVector2D(-3350.f, -760.f), 120.f, 0.f, 3.f, P.Metal);
	Map.Scene(TEXT("HeistArrival"), { AtStage(Heist, TEXT("Inside")), Flagged(TEXT("Heist_Inside"), true) });
	Map.Marker(TEXT("Heist.Cistern"), FVector2D(-3350.f, -700.f), 90.f);
	Map.Room(TEXT("Linen"), FVector2D(-1500.f, -900.f), FVector2D(-1000.f, -300.f), 280.f, {}, { ESide::North });
	Map.Lamp(FVector(-1250.f, -650.f, 240.f), Lantern, 5.f, 420.f);
	for (int32 Pile = 0; Pile < 4; ++Pile) { Map.Box(TEXT("Linen_Robes"), FVector(-1480.f, -870.f + 130.f * Pile, 0.f), FVector(-1400.f, -770.f + 130.f * Pile, 90.f + 30.f * (Pile % 2)), P.Cloth); }
	Map.Marker(TEXT("Heist.LinenRoom"), FVector2D(-1250.f, -720.f), 90.f);

	// --- The gallery ---
	Map.Room(TEXT("Gallery"), FVector2D(-3500.f, -250.f), FVector2D(550.f, 250.f), 420.f, { { ESide::South, -3350.f, 200.f, 240.f }, { ESide::South, -1250.f, 220.f, 250.f }, { ESide::South, 250.f, 260.f, 280.f },
		{ ESide::North, -2700.f, 200.f, 260.f }, { ESide::North, -1900.f, 200.f, 260.f }, { ESide::North, -500.f, 200.f, 260.f }, { ESide::North, 300.f, 200.f, 260.f } }, { ESide::East });
	// Alcoves to stand in: deep enough that nobody who walks past looks into the corner.
	for (const float X : { -2700.f, -1900.f, -500.f, 300.f })
	{
		// The last one turns the other way, because the anteroom begins there.
		const bool bWest = X > 0.f;
		const FVector2D Deep = bWest ? FVector2D(X - 330.f, X + 100.f) : FVector2D(X - 100.f, X + 330.f);
		Map.Room(TEXT("Alcove"), FVector2D(Deep.X, 300.f), FVector2D(Deep.Y, 520.f), 280.f, {}, { ESide::South });
	}
	Map.Lamps({ FVector2D(-2900.f, 0.f), FVector2D(-1600.f, 0.f), FVector2D(-250.f, 0.f) }, 380.f, Moon, 9.f, 760.f);
	for (int32 Window = 0; Window < 6; ++Window) { Map.Decor(TEXT("Gallery_Moonlight"), FVector(-3100.f + 620.f * Window, 246.f, 260.f), FVector(-2950.f + 620.f * Window, 249.f, 390.f), P.Glass); }
	Map.Watcher(FVector(-2350.f, 60.f, 0.f), 180.f, FVector2D(-650.f, 0.f), FVector2D(-3350.f, -560.f), 90.f, Sneaking);
	Map.Watcher(FVector(-1000.f, -40.f, 0.f), 0.f, FVector2D(850.f, 0.f), FVector2D(-1070.f, -790.f), 120.f, Sneaking);

	// Past the first patrol, if one has a pass.
	Map.Marker(TEXT("Heist.PassDoor"), FVector2D(-240.f, 420.f), -90.f);

	// --- The anteroom: three stones and a verse ---
	Map.Room(TEXT("Anteroom"), FVector2D(600.f, -450.f), FVector2D(1400.f, 450.f), 420.f, { { ESide::West, 0.f, 260.f, 300.f }, { ESide::East, 0.f, 240.f, 280.f } });
	Map.Trigger(TEXT("Heist.Anteroom"), FVector(680.f, -400.f, 0.f), FVector(1100.f, 400.f, 250.f));
	Map.Lamp(FVector(1000.f, 0.f, 370.f), Lantern, 14.f, 800.f);
	const TArray<FSpectreCondition> Listening = { AtStage(Heist, TEXT("Seals")) };
	Map.Prop(TEXT("Prop_Verse"), FVector(860.f, 432.f, 90.f), FVector(1140.f, 446.f, 230.f), P.Bronze, LOCTEXT("Verse", "Read the verse on the wall"), TEXT("VaultVerse"), Listening);
	Map.Prop(TEXT("Prop_Plaque"), FVector(930.f, -446.f, 110.f), FVector(1070.f, -434.f, 190.f), P.Bronze, LOCTEXT("Plaque", "Read the brass plate"), TEXT("VaultPlaque"), Listening);
	Map.Prop(TEXT("Prop_Stones"), FVector(1365.f, 170.f, 90.f), FVector(1392.f, 330.f, 170.f), P.Bronze, LOCTEXT("Stones", "Touch the three stones"), TEXT("VaultStones"), Listening);
	// A flame, a closed eye and an open hand.
	Map.Decor(TEXT("Stone_Flame"), FVector(1354.f, 183.f, 105.f), FVector(1364.f, 219.f, 157.f), P.GlowOrange);
	Map.Decor(TEXT("Stone_Eye"), FVector(1354.f, 232.f, 124.f), FVector(1364.f, 268.f, 136.f), P.Black);
	Map.Decor(TEXT("Stone_Hand"), FVector(1354.f, 281.f, 105.f), FVector(1364.f, 317.f, 157.f), P.GlowWhite);
	Map.Door(TEXT("Door_Vault"), FVector(1410.f, -120.f, 0.f), FVector(1440.f, 120.f, 280.f), FVector(0.f, 0.f, -275.f), { Flagged(TEXT("Vault_Open")) });

	// --- The safest room in the city ---
	Map.Room(TEXT("Vault"), FVector2D(1450.f, -350.f), FVector2D(2150.f, 350.f), 360.f, {}, { ESide::West });
	Map.Lamp(FVector(1800.f, 0.f, 320.f), Moon, 18.f, 800.f);
	Map.Box(TEXT("Vault_Shelf"), FVector(2080.f, -300.f, 0.f), FVector(2148.f, 300.f, 60.f), P.Bronze);
	for (int32 Upper = 1; Upper < 4; ++Upper) { Map.Box(TEXT("Vault_Shelf"), FVector(2100.f, -300.f, 60.f + 75.f * Upper), FVector(2148.f, 300.f, 66.f + 75.f * Upper), P.Bronze); }
	const TArray<FSpectreCondition> Taking = { AtStage(Heist, TEXT("Take")) };
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const float Y = -190.f + 190.f * Index;
		Map.Clue(TEXT("Prop_Holocron"), FVector(2092.f, Y - 14.f, 60.f), FVector(2120.f, Y + 14.f, 88.f), P.Glow, LOCTEXT("Holocron", "Take the holocron"), TEXT("Heist.HolocronTaken"), Taking);
	}
	Map.Prop(TEXT("Prop_LeadBox"), FVector(1960.f, 290.f, 0.f), FVector(2030.f, 340.f, 34.f), P.Black, LOCTEXT("LeadBox", "Open the lead box"), TEXT("FourthHolocron"), Taking);

	// --- The way out ---
	Map.Talker(TEXT("Meral"), FVector2D(900.f, 60.f), 0.f, FLinearColor(0.35f, 0.28f, 0.4f), TEXT("MeralCaught"), { AtStage(Heist, TEXT("Caught")) });
	// Whoever was polite to the archivist meets only the guard at the door.
	const FSpectreCondition Rung = Flagged(TEXT("Meral_Persuaded"), true);
	Map.Fight(TEXT("Encounter.Heist.Guard"), AtStage(Heist, TEXT("Out")),
		{ Map.At(TEXT("TempleGuard"), 150.f, 90.f, 0.f), Map.At(TEXT("TempleGuard"), 150.f, -90.f, 0.f) },
		{ Map.If(Rung, Map.At(TEXT("TempleGuard"), -350.f, 0.f, 0.f)), Map.If(Rung, Map.At(TEXT("JediKnight"), -450.f, 120.f, 0.f)) });
	Map.Door(TEXT("Door_Pad"), FVector(120.f, -290.f, 0.f), FVector(380.f, -260.f, 280.f), FVector(0.f, 0.f, -275.f), { AtStage(Heist, TEXT("Out")), Condition(ESpectreConditionType::ObjectiveCompleted, Heist, TEXT("Guards")) });
	Map.Room(TEXT("Pad"), FVector2D(-100.f, -1400.f), FVector2D(600.f, -300.f), 260.f, {}, { ESide::North }, false);
	Map.Lamp(FVector(250.f, -700.f, 240.f), Moon, 14.f, 900.f);
	Map.Ship(TEXT("Speeder"), FVector2D(250.f, -1180.f), 260.f, P.Hazard, 90.f);
	Map.Npc(TEXT("Raxen"), FVector2D(80.f, -950.f), 80.f, FLinearColor(0.24f, 0.34f, 0.2f), { AtStage(Heist, TEXT("Out")) }, {});
	Map.Switch(TEXT("Prop_Speeder"), FVector(200.f, -948.f, 70.f), FVector(300.f, -934.f, 170.f), P.GlowGreen, LOCTEXT("Away", "Get on the speeder"), TEXT("Heist.Away"), { AtStage(Heist, TEXT("Out")), Condition(ESpectreConditionType::ObjectiveCompleted, Heist, TEXT("Guards")) });
	return Map.Save();
}

#undef LOCTEXT_NAMESPACE
