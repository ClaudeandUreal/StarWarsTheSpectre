// Star Wars: The Spectre - the greybox combat arena (GDD 19, phase 2).

#include "SpectreGreyboxMap.h"

#define LOCTEXT_NAMESPACE "SpectreArena"

namespace SpectreGreybox
{
	/** A fighting space with cover, height and room to flank. The console by the entrance starts the encounters. */
	bool BuildCombatArena(const FPalette& P)
	{
		FGreyboxMap Map(TEXT("/Game/Levels/Testing/L_CombatArena"), P);
		Map.Daylight(FRotator(-40.f, 35.f, 0.f));
		constexpr float Half = 1800.f;
		Map.Box(TEXT("Floor"), FVector(-Half - Thick, -Half - Thick, -50.f), FVector(Half + Thick, Half + Thick, 0.f), P.DarkStone);
		Map.WallX(TEXT("West"), -Half - Thick, -Half, Half, WallHeight);
		Map.WallX(TEXT("East"), Half, -Half, Half, WallHeight);
		Map.WallY(TEXT("South"), -Half - Thick, -Half - Thick, Half + Thick, WallHeight);
		Map.WallY(TEXT("North"), Half, -Half - Thick, Half + Thick, WallHeight);
		for (const FVector2D Corner : { FVector2D(-700.f, -700.f), FVector2D(-700.f, 700.f), FVector2D(700.f, -700.f), FVector2D(700.f, 700.f) })
		{
			Map.Column(TEXT("Pillar"), Corner, 160.f, 0.f, WallHeight, P.Stone);
		}
		Map.Box(TEXT("Cover_A"), FVector(-250.f, -420.f, 0.f), FVector(250.f, -370.f, 110.f), P.Metal);
		Map.Box(TEXT("Cover_B"), FVector(-250.f, 370.f, 0.f), FVector(250.f, 420.f, 110.f), P.Metal);
		// A gallery for ranged enemies, reached by steps the player can also jump.
		Map.Box(TEXT("Ledge"), FVector(1200.f, -900.f, 0.f), FVector(Half, 900.f, 200.f), P.Stone);
		Map.Box(TEXT("Ledge_StepLow"), FVector(1000.f, -300.f, 0.f), FVector(1200.f, 300.f, 100.f), P.Bronze);
		Map.Spawn<APlayerStart>(TEXT("PlayerStart"), FVector(-1400.f, 0.f, 100.f));

		Map.SetGameMode(ASpectreArenaGameMode::StaticClass());
		Map.Navigation(FVector(-Half, -Half, -100.f), FVector(Half, Half, 700.f));
		const FName Stop(TEXT("Arena.Stop"));
		ASpectreInteractableProp* Console = Map.Prop(TEXT("Prop_ArenaConsole"), FVector(-1500.f, 330.f, 0.f), FVector(-1420.f, 450.f, 105.f), P.Metal, LOCTEXT("ArenaConsole", "Use the training console"), TEXT("ArenaConsole"), {});
		// Whoever walks up to the console ends the exercise that is running.
		FSpectreAction& End = Console->Actions.AddDefaulted_GetRef();
		End.Type = ESpectreActionType::WorldEvent;
		End.Id = Stop;
		Map.Box(TEXT("Console_Screen"), FVector(-1468.f, 345.f, 105.f), FVector(-1460.f, 435.f, 165.f), P.Glow);

		const FName Blade(TEXT("PirateBlade"));
		const FName Gunner(TEXT("PirateBlaster"));
		const FName Bodyguard(TEXT("Bodyguard"));
		auto At = [](FName Who, float X, float Y, float Z = 0.f)
		{
			FSpectreSpawn Spawn;
			Spawn.CombatantId = Who;
			Spawn.Location = FVector(X, Y, Z);
			return Spawn;
		};
		auto Exercise = [&Map, Stop](FName StartEvent, const FText& Notice, TArray<FSpectreWave> Waves)
		{
			ASpectreEncounter* Encounter = Map.Encounter(StartEvent, MoveTemp(Waves));
			Encounter->StopEvent = Stop;
			Encounter->VictoryNotice = Notice;
			Encounter->Group = TEXT("Arena");
			Encounter->bRestorePlayer = true;
		};
		Exercise(TEXT("Arena.Blades"), LOCTEXT("BladesWon", "The droids are down"), { FSpectreWave{ { At(Blade, 300.f, -160.f), At(Blade, 420.f, 190.f) } } });
		Exercise(TEXT("Arena.Gunners"), LOCTEXT("GunnersWon", "The gunners are down"), { FSpectreWave{ { At(Gunner, 700.f, -350.f), At(Gunner, 1350.f, 420.f, 200.f) } } });
		Exercise(TEXT("Arena.Bodyguard"), LOCTEXT("BodyguardWon", "The bodyguard is down"), { FSpectreWave{ { At(Bodyguard, 350.f, 0.f) } } });
		Exercise(TEXT("Arena.Squad"), LOCTEXT("SquadWon", "The whole squad is down"), {
			FSpectreWave{ { At(Blade, 250.f, -250.f), At(Blade, 300.f, 250.f), At(Gunner, 1350.f, 0.f, 200.f) } },
			FSpectreWave{ { At(Bodyguard, 500.f, 0.f), At(Gunner, 1350.f, -500.f, 200.f), At(Gunner, 900.f, 600.f) } } });
		return Map.Save();
	}
}

#undef LOCTEXT_NAMESPACE
