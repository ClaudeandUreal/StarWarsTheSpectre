// Star Wars: The Spectre - the greybox combat arena (GDD 19, phase 2).

#include "SpectreGreyboxMap.h"

namespace SpectreGreybox
{
	/** An empty fighting space with cover, height and room to flank, ready for the combat slice (GDD phase 2). */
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
		return Map.Save();
	}
}
