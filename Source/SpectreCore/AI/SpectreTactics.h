// Star Wars: The Spectre - how enemies judge a situation (GDD 16.4). Pure functions; the StateTree decides what follows.

#pragma once

#include "Combat/SpectreCombatTypes.h"
#include "CoreMinimal.h"
#include "SpectreTactics.generated.h"

/** What the states of ST_Enemy ask about. */
UENUM(BlueprintType)
enum class ESpectreFact : uint8
{
	Dead,
	/** Staggered, thrown, exposed: cannot act. */
	Helpless,
	/** Knows of an opponent and fights. */
	Engaged,
	/** Its turn to attack, and it has picked how. */
	ReadyToAttack,
	/** Closer than it likes. */
	TooClose,
	/** Someone else is attacking and it wants to get behind the opponent. */
	WantsToFlank,
	/** Out of its preferred distance or without a line of sight. */
	TooFar,
	/** Notices something, but is not sure yet. */
	Suspicious,
	/** Lost its opponent and remembers where that was. */
	Searching
};

/** What a state does. */
UENUM(BlueprintType)
enum class ESpectreTactic : uint8
{
	/** For fighters that cannot act. */
	Nothing,
	Attack,
	Retreat,
	Flank,
	Approach,
	/** Circle at the preferred distance. */
	Strafe,
	/** Stop and look. */
	Watch,
	Investigate,
	Patrol
};

/** What a brain perceives. */
struct FSpectreSituation
{
	bool bAlive = true;
	bool bHelpless = false;
	bool bEngaged = false;
	/** A clear line to the opponent. */
	bool bSees = false;
	bool bHasTurn = false;
	bool bFlanking = false;
	bool bRemembers = false;
	float Distance = MAX_flt;
};

struct SPECTRECORE_API FSpectreTactics
{
	/** Facts as bits. Distances have some slack around their previous answer, so nobody dithers on a border. */
	static uint32 Assess(const FSpectreSituation& Situation, const FSpectreBehaviour& Behaviour, uint32 Previous);
	static bool Has(uint32 Facts, ESpectreFact Fact) { return (Facts & Bit(Fact)) != 0; }
	static constexpr uint32 Bit(ESpectreFact Fact) { return 1u << static_cast<uint32>(Fact); }

	/**
	 * Picks an attack by weight. Attacks that would first need a few steps count for less. Cooldowns are seconds left per
	 * move; Random is from 0 to 1. Null if nothing fits.
	 */
	static const FSpectreAttackOption* ChooseAttack(const FSpectreBehaviour& Behaviour, float Distance, float HealthFraction, const TMap<FName, float>& Cooldowns, float Random);

	/** Seconds until the next attack. */
	static float ChoosePause(const FSpectreBehaviour& Behaviour, float Aggression, float Random);
};
