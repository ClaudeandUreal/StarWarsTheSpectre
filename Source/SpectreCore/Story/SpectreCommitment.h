// Star Wars: The Spectre - what the player is told before and after choosing a path for good (GDD 8.3, 15.4).

#pragma once

#include "CoreMinimal.h"
#include "Story/SpectreTypes.h"

class UGameInstance;
struct FSpectreStoryState;

enum class ESpectrePathOutlook : uint8
{
	/** This is the one. */
	Committed,
	/** The player can commit to it now. */
	Open,
	/** Something is missing that can still be done. */
	Unprepared,
	/** Gone for good. */
	Closed
};

struct FSpectrePathStanding
{
	ESpectrePath Path = ESpectrePath::None;
	ESpectrePathOutlook Outlook = ESpectrePathOutlook::Closed;
	/** What is missing, or what closed it. */
	FText Reason;
};

/** Everything that a commitment would end. It says what is lost in broad terms, and nothing about what is to come. */
struct FSpectreCommitmentPreview
{
	ESpectrePath Path = ESpectrePath::None;
	TArray<ESpectrePath> ClosedPaths;
	TArray<FText> EndedMissions;
	TArray<ESpectreFaction> Enemies;
	TArray<FText> CompanionsWhoRefuse;
	bool bExpelledFromJedi = false;

	/** One line for each kind of loss. */
	TArray<FText> Describe() const;
};

/** Reads the rules and the active missions, and changes nothing. */
struct SPECTRECORE_API FSpectreCommitment
{
	/** The five paths there are, in the order in which they are shown. */
	static const TArray<ESpectrePath>& GetPaths();
	static FText GetName(ESpectrePath Path);
	static FText GetName(ESpectreFaction Faction);
	static FSpectrePathStanding GetStanding(const FSpectreStoryState& State, ESpectrePath Path);
	static FSpectreCommitmentPreview Preview(const UGameInstance& Game, ESpectrePath Path);
};
