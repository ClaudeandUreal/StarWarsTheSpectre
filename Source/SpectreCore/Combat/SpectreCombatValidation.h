// Star Wars: The Spectre - checks that combat data plays the way it reads.

#pragma once

#include "CoreMinimal.h"

struct FSpectreCombatDatabase;
struct FSpectreMove;
struct FSpectreMoveset;

namespace SpectreCombatValidation
{
	/** Readable problems; an empty array means the data is sound. */
	SPECTRECORE_API TArray<FString> Validate(const FSpectreCombatDatabase& Database);

	/**
	 * How close a move's blade comes to an upright opponent straight ahead, measured to the opponent's axis. The scale is
	 * the attacker's; the opponent has the reference height.
	 */
	SPECTRECORE_API float GetClosestPass(const FSpectreMoveset& Moveset, const FSpectreMove& Move, float Scale, float Distance);
}
