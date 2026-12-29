// Star Wars: The Spectre - levels for the bounty hunter who gets there before everybody else (GDD 12.1).

#include "SpectreGreyboxRooms.h"

#define LOCTEXT_NAMESPACE "SpectreGreyboxRoute"

namespace
{
	const FName RouteBounty(TEXT("B1_HuttsBounty"));
	const FName RouteCrew(TEXT("B3_LastCrew"));
	const FLinearColor RouteKorgaColour(0.3f, 0.08f, 0.05f);
	const FLinearColor RouteDaxColour(0.16f, 0.17f, 0.13f);
	const FLinearColor RouteSiraColour(0.12f, 0.2f, 0.24f);
}

/** A house on the mud, whose owner has been paid a visit already. */
bool SpectreGreybox::BuildNalHutta(const FPalette& P)
{
	using namespace SpectreGreybox;
	const FLinearColor Sick(0.75f, 0.9f, 0.4f);
	const FLinearColor Lantern(1.f, 0.62f, 0.25f);
	FRoomMap Map(TEXT("/Game/Levels/Hunter/L_NalHutta"), P);
	Map.Daylight(FRotator(-22.f, 70.f, 0.f));
	Map.Start(FVector2D(-3250.f, 0.f), 0.f);
	Map.Navigation(FVector(-3500.f, -1000.f, -50.f), FVector(2050.f, 1650.f, 300.f));

	// --- The mud ---
	Map.Room(TEXT("Mud"), FVector2D(-3400.f, -900.f), FVector2D(-1600.f, 900.f), 110.f, { { ESide::North, -2450.f, 220.f, 110.f } }, { ESide::East }, false);
	Map.Box(TEXT("Mud_Water"), FVector(-9000.f, -8000.f, -95.f), FVector(6000.f, 8000.f, -60.f), P.Glass);
	FRandomStream Random(5);
	for (int32 Tree = 0; Tree < 26; ++Tree)
	{
		const float Turn = UE_TWO_PI * Tree / 26.f;
		const float Far = Random.FRandRange(2700.f, 5200.f);
		Map.Column(TEXT("Swamp_Tree"), FVector2D(-1800.f + FMath::Cos(Turn) * Far * 1.3f, FMath::Sin(Turn) * Far), 80.f, -90.f, Random.FRandRange(700.f, 1200.f), P.Rust);
	}
	for (const FVector2D& Pool : { FVector2D(-2900.f, -480.f), FVector2D(-2150.f, 420.f), FVector2D(-2300.f, -620.f) }) { Map.Column(TEXT("Mud_Pool"), Pool, 330.f, 0.f, 2.f, P.Glass); }
	Map.Berth(FVector2D(-3320.f, -260.f), FVector2D(-3830.f, -260.f), 0.f, LOCTEXT("Ship", "Go back to the ship"), TEXT("HuttaExit"), {});
	Map.Scene(TEXT("HuttaLanding"), { AtStage(RouteBounty, TEXT("Travel")) });
	Map.Lamps({ FVector2D(-1750.f, 330.f), FVector2D(-1750.f, -330.f) }, 230.f, Lantern, 16.f, 800.f);

	// --- The hall. The front has been shot off ---
	Map.Room(TEXT("Hall"), FVector2D(-1550.f, -500.f), FVector2D(-350.f, 500.f), 420.f, { { ESide::West, 0.f, 360.f, 380.f } }, { ESide::East });
	for (const float Side : { -1.f, 1.f }) { Map.Box(TEXT("House_Front"), FVector(-1600.f, Side > 0.f ? 550.f : -950.f, 0.f), FVector(-1550.f, Side > 0.f ? 950.f : -550.f, 420.f), P.Stone); }
	Map.Assembly(TEXT("Door_Shot"), FVector(-1420.f, 210.f, 60.f), FRotator(8.f, 24.f, 78.f), { { FVector(-150.f, -14.f, -170.f), FVector(150.f, 14.f, 170.f), P.Bronze } }, true);
	for (const float X : { -1150.f, -650.f }) { for (const float Side : { -1.f, 1.f }) { Map.Column(TEXT("Hall_Pillar"), FVector2D(X, Side * 330.f), 90.f, 0.f, 420.f, P.Bronze); } }
	Map.Lamps({ FVector2D(-1000.f, 0.f), FVector2D(-500.f, 0.f) }, 370.f, Lantern, 16.f, 900.f);
	Map.Box(TEXT("Hall_Table"), FVector(-1010.f, -470.f, 0.f), FVector(-790.f, -390.f, 78.f), P.Rust);
	Map.Talker(TEXT("HuttCook"), FVector2D(-900.f, -300.f), 90.f, FLinearColor(0.62f, 0.6f, 0.52f), TEXT("HuttaCook"), { Active(RouteBounty) });
	Map.Fallen(FVector2D(-720.f, 260.f), 40.f, P.Black);
	Map.Fallen(FVector2D(-1280.f, -220.f), 200.f, P.Black);

	// --- The room in which he had been so comfortable ---
	Map.Room(TEXT("Throne"), FVector2D(-300.f, -900.f), FVector2D(1950.f, 900.f), 640.f, { { ESide::West, 0.f, 360.f, 340.f } });
	Map.Box(TEXT("Throne_Dais"), FVector(1250.f, -420.f, 0.f), FVector(1750.f, 420.f, 34.f), P.Bronze);
	Map.Model(TEXT("Borga"), SpectreCreature::GetHutt(), SpectreCreature::GetHuttHide(), FVector(1500.f, 0.f, 34.f), 184.f, 1.15f);
	Map.Box(TEXT("Throne_Cushion"), FVector(1300.f, 250.f, 34.f), FVector(1420.f, 380.f, 62.f), P.Cloth);
	for (const float X : { 200.f, 900.f }) { for (const float Side : { -1.f, 1.f }) { Map.Column(TEXT("Throne_Pillar"), FVector2D(X, Side * 520.f), 130.f, 0.f, 640.f, P.Stone); Map.Lamp(FVector(X, Side * 400.f, 260.f), Lantern, 14.f, 700.f); } }
	Map.Lamp(FVector(1500.f, 0.f, 560.f), Sick, 40.f, 1300.f);
	Map.Column(TEXT("Eel_Tank"), FVector2D(1780.f, 700.f), 200.f, 0.f, 250.f, P.Glass);
	Map.Column(TEXT("Eel_Base"), FVector2D(1780.f, 700.f), 216.f, 0.f, 34.f, P.Bronze);
	Map.Column(TEXT("Eel_Water"), FVector2D(1780.f, 700.f), 190.f, 34.f, 40.f, P.GlowGreen);
	Map.Column(TEXT("Eel_Lid"), FVector2D(1780.f, 700.f), 216.f, 250.f, 268.f, P.Bronze);
	for (const FVector2D& Table : { FVector2D(350.f, 250.f), FVector2D(600.f, -330.f) }) { Map.Box(TEXT("Throne_Table"), FVector(Table - FVector2D(100.f, 45.f), 0.f), FVector(Table + FVector2D(100.f, 45.f), 76.f), P.Rust); }
	const FSpectreCondition Arguing = AtStage(RouteBounty, TEXT("Palace"));
	const FSpectreCondition Fighting = AtStage(RouteBounty, TEXT("Hunters"));
	Map.Npc(TEXT("Korga"), FVector2D(950.f, 150.f), 180.f, RouteKorgaColour, { Arguing }, {});
	Map.Npc(TEXT("Dax"), FVector2D(1000.f, -230.f), 170.f, RouteDaxColour, { Arguing }, {});
	Map.Npc(TEXT("Sira"), FVector2D(1160.f, -560.f), 150.f, RouteSiraColour, { Arguing }, {})->PresentWhen->Alternatives = { Fighting };
	Map.Scene(TEXT("HuttaThrone"), { Arguing }, FBox(FVector(-280.f, -880.f, 0.f), FVector(1900.f, 880.f, 300.f)));
	Map.Fight(TEXT("Encounter.Hutta.Hunters"), Fighting, { Map.At(TEXT("KorgaVex"), 950.f, 150.f, 180.f), Map.At(TEXT("DaxRell"), 1000.f, -230.f, 170.f) })->Banter = TEXT("HuttaBanter");
	const FSpectreCondition Alone = AtStage(RouteBounty, TEXT("Sira"));
	Map.Npc(TEXT("Sira"), FVector2D(900.f, -350.f), 170.f, RouteSiraColour, { Alone, Flagged(TEXT("Hutta_SiraReady"), true) }, {});
	Map.Scene(TEXT("SiraStep"), { Alone, Flagged(TEXT("Hutta_SiraReady"), true) });
	Map.FightWhile(TEXT("Encounter.Hutta.Sira"), { Alone, Flagged(TEXT("Hutta_SiraReady")) }, { Map.At(TEXT("SiraVenn"), 900.f, -350.f, 170.f) });
	const FSpectreCondition SiraLives = Condition(ESpectreConditionType::CharacterAlive, TEXT("Sira"));
	Map.Talker(TEXT("Sira"), FVector2D(700.f, 0.f), 180.f, RouteSiraColour, TEXT("SiraFate"), { AtStage(RouteBounty, TEXT("Fate")), SiraLives });

	// --- Where she puts the kettle on, much later ---
	Map.Room(TEXT("Hut"), FVector2D(-2800.f, 950.f), FVector2D(-2050.f, 1600.f), 280.f, {}, { ESide::South });
	Map.Box(TEXT("Hut_Front"), FVector(-2850.f, 900.f, 110.f), FVector(-2560.f, 950.f, 280.f), P.Rust);
	Map.Box(TEXT("Hut_Front"), FVector(-2340.f, 900.f, 110.f), FVector(-2000.f, 950.f, 280.f), P.Rust);
	Map.Lamp(FVector(-2420.f, 1330.f, 230.f), Lantern, 9.f, 560.f);
	Map.Column(TEXT("Hut_Table"), FVector2D(-2250.f, 1420.f), 110.f, 0.f, 74.f, P.Bronze);
	Map.Column(TEXT("Hut_Kettle"), FVector2D(-2260.f, 1420.f), 26.f, 74.f, 98.f, P.Metal);
	Map.Npc(TEXT("Sira"), FVector2D(-2430.f, 1390.f), -90.f, RouteSiraColour, { AtStage(TEXT("B4_NoLooseEnds"), TEXT("Targets")), SiraLives }, {
		{ { Flagged(TEXT("Loose_SiraMet"), true) }, TEXT("LooseSira") }, { { Flagged(TEXT("Loose_SiraBeaten")) }, TEXT("LooseSiraEnd") } });
	Map.LooseEnd(TEXT("Sira"), { Map.At(TEXT("SiraLast"), -2430.f, 1390.f, -90.f), Map.If(Flagged(TEXT("Loose_SiraQuiet"), true), Map.At(TEXT("ContractBlade"), -1900.f, 100.f, 180.f)), Map.If(Flagged(TEXT("Loose_SiraQuiet"), true), Map.At(TEXT("ContractGun"), -1750.f, -200.f, 180.f)) });
	return Map.Save();
}

/** Salt, as far as anybody can see, and one ship on it (GDD 12.1). */
bool SpectreGreybox::BuildSaltFlats(const FPalette& P)
{
	const FSpectreCondition All = AtStage(RouteCrew, TEXT("Crew"));
	const FSpectreCondition Last = AtStage(RouteCrew, TEXT("Jinx"));
	const FSpectreCondition NotReady = Flagged(TEXT("Flats_JinxReady"), true);
	FRoomMap Map(TEXT("/Game/Levels/Hunter/L_SaltFlats"), P);
	Map.Daylight(FRotator(-31.f, -120.f, 0.f));
	Map.Start(FVector2D(-4700.f, 0.f), 0.f);
	Map.Navigation(FVector(-5000.f, -2000.f, -50.f), FVector(1900.f, 2000.f, 300.f));
	// Ridges of salt keep everybody on the pan.
	Map.Room(TEXT("Pan"), FVector2D(-4950.f, -1900.f), FVector2D(1850.f, 1900.f), 85.f, {}, {}, false);
	Map.Box(TEXT("Pan_Far"), FVector(-60000.f, -60000.f, -80.f), FVector(60000.f, 60000.f, -56.f), P.Stone);
	for (int32 Hill = 0; Hill < 12; ++Hill)
	{
		const float Turn = UE_TWO_PI * Hill / 12.f + 0.2f;
		Map.Column(TEXT("Far_Mesa"), FVector2D(FMath::Cos(Turn), FMath::Sin(Turn)) * (21000.f + 2600.f * (Hill % 3)), 6200.f + 900.f * (Hill % 4), -200.f, 700.f + 460.f * ((Hill * 5) % 4), P.Rust);
	}
	Map.Berth(FVector2D(-4860.f, -260.f), FVector2D(-5420.f, -260.f), 0.f, LOCTEXT("Lander", "Go back to the lander"), TEXT("TravelTerminal"), {});
	for (const FVector2D& Block : { FVector2D(-3300.f, 420.f), FVector2D(-3000.f, -520.f), FVector2D(-2350.f, 120.f), FVector2D(-1900.f, 850.f), FVector2D(-1750.f, -780.f), FVector2D(-1150.f, 330.f), FVector2D(-1050.f, -420.f) })
	{
		Map.Box(TEXT("Salt_Rock"), FVector(Block - FVector2D(90.f, 70.f), 0.f), FVector(Block + FVector2D(90.f, 70.f), 115.f), P.Stone);
	}

	// --- The Spectre, by daylight ---
	constexpr float Size = 7.f;
	Map.GhostShip(FVector(700.f, 0.f, 330.f), FRotator(0.f, 180.f, 0.f), Size);
	for (const FVector2D& Leg : { FVector2D(-250.f, 0.f), FVector2D(1350.f, 330.f), FVector2D(1350.f, -330.f) })
	{
		Map.Column(TEXT("Ship_Leg"), Leg, 44.f, 0.f, 300.f, P.Metal);
		Map.Column(TEXT("Ship_Foot"), Leg, 150.f, 0.f, 16.f, P.Hull);
	}
	Map.Assembly(TEXT("Ship_Ramp"), FVector(330.f, 0.f, 0.f), FRotator(-24.f, 0.f, 0.f), { { FVector(0.f, -85.f, 0.f), FVector(640.f, 85.f, 12.f), P.Metal } });
	Map.Box(TEXT("Ship_Well"), FVector(620.f, -110.f, 0.f), FVector(940.f, 110.f, 270.f), P.Black);
	for (const float Y : { -84.f, 78.f }) { Map.Decor(TEXT("Ramp_Light"), FVector(584.f, Y, 10.f), FVector(592.f, Y + 6.f, 215.f), P.GlowRed); }
	Map.Lamp(FVector(560.f, 0.f, 210.f), FLinearColor(1.f, 0.14f, 0.08f), 26.f, 900.f);
	Map.Prop(TEXT("Prop_Ramp"), FVector(590.f, -70.f, 0.f), FVector(618.f, 70.f, 200.f), P.Metal, LOCTEXT("Ramp", "Look at the ramp"), TEXT("FlatsRamp"), { AtStage(RouteCrew, TEXT("Ramp")) });

	Map.Scene(TEXT("FlatsLanding"), { AtStage(RouteCrew, TEXT("Travel")) });
	ASpectreEncounter* Ring = Map.Fight(TEXT("Encounter.Flats.Crew"), All,
		{ Map.At(TEXT("PirateBlade"), -1500.f, 300.f, 180.f), Map.At(TEXT("PirateBlade"), -1450.f, -250.f, 180.f), Map.At(TEXT("PirateBlaster"), -900.f, 60.f, 180.f) },
		{ Map.At(TEXT("PirateBlade"), -400.f, 400.f, 180.f), Map.At(TEXT("Saboteur"), -500.f, -300.f, 180.f), Map.At(TEXT("PirateBlaster"), -200.f, 500.f, 180.f) });
	Ring->Waves.Add(FSpectreWave{ { Map.At(TEXT("Bodyguard"), -300.f, 0.f, 180.f), Map.At(TEXT("PirateBlade"), -350.f, -450.f, 180.f) } });
	Ring->Banter = TEXT("FlatsBanter");
	Map.Npc(TEXT("JINX-7"), FVector2D(150.f, 220.f), 180.f, FLinearColor(0.2f, 0.17f, 0.1f), { All }, {});
	Map.Npc(TEXT("JINX-7"), FVector2D(-250.f, 0.f), 180.f, FLinearColor(0.2f, 0.17f, 0.1f), { Last, NotReady }, {});
	Map.Scene(TEXT("JinxLastWords"), { Last, NotReady });
	Map.FightWhile(TEXT("Encounter.Flats.Jinx"), { Last, Flagged(TEXT("Flats_JinxReady")) }, { Map.At(TEXT("JinxLast"), -250.f, 0.f, 180.f) })->Banter = TEXT("JinxLastBanter");
	return Map.Save();
}

#undef LOCTEXT_NAMESPACE
