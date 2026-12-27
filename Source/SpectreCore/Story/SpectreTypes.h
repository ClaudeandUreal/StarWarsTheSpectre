// Star Wars: The Spectre - shared story enums.

#pragma once

#include "CoreMinimal.h"
#include "Misc/EnumRange.h"
#include "SpectreTypes.generated.h"

/** The permanent midpoint commitment (GDD 8.3). The Senator ending is a branch of Jedi, not a path of its own. */
UENUM(BlueprintType)
enum class ESpectrePath : uint8
{
	None,
	Jedi,
	Sith,
	NewOrder,
	Criminal,
	BountyHunter
};

/** Organisations the player can be initiated into or affiliated with before committing (GDD 14.1). */
UENUM(BlueprintType)
enum class ESpectreFaction : uint8
{
	None,
	Jedi,
	Sith,
	NewOrder,
	GildedFang,
	RepublicStrategicCommand
};

/** How the player left the Keizar-Volvec (GDD 3.3). Mutually exclusive. */
UENUM(BlueprintType)
enum class ESpectreEscapeMethod : uint8
{
	None,
	Cooperation,
	Solo,
	JediPrisoner,
	CriminalPrisoner,
	RepublicSoldiers
};

UENUM(BlueprintType)
enum class ESpectreBaseWorld : uint8
{
	None,
	Bothawui,
	Ryloth,
	OrdMantell
};

/** Who received the corruption findings (GDD 8.2). None means the player still holds them. */
UENUM(BlueprintType)
enum class ESpectreEvidenceRecipient : uint8
{
	None,
	JediCouncil,
	SithLeadership,
	NewOrderCouncil,
	GildedFang,
	RepublicSenate
};

UENUM(BlueprintType)
enum class ESpectreFate : uint8
{
	Alive,
	Spared,
	Dead
};

/** The six endings (GDD 12). The Lone Spectre is a variant of BountyHunter, not a seventh ending. */
UENUM(BlueprintType)
enum class ESpectreEnding : uint8
{
	None,
	JediGrandmaster,
	SithEmperor,
	FounderOfTheNewOrder,
	CriminalBoss,
	BountyHunter,
	SenatorOfDathomir
};

/** The parts of a lightsaber the player can change (GDD 5.3). */
UENUM(BlueprintType)
enum class ESpectreSaberSlot : uint8
{
	Hilt,
	Grip,
	Emitter,
	Pommel,
	Material
};
ENUM_RANGE_BY_FIRST_AND_LAST(ESpectreSaberSlot, ESpectreSaberSlot::Hilt, ESpectreSaberSlot::Material);

UENUM(BlueprintType)
enum class ESpectreStatementKind : uint8
{
	None,
	Truth,
	Lie,
	Withheld
};
