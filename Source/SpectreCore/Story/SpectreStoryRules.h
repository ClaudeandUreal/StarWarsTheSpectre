// Star Wars: The Spectre - the rules that decide which story branches are open.

#pragma once

#include "CoreMinimal.h"
#include "Story/SpectreStoryState.h"

struct FSpectreCastData;

/** Outcome of a rule. A refused rule never changes the state, and says why in terms a designer can act on. */
struct FSpectreRuleResult
{
	bool bAllowed = true;
	FString Reason;

	static FSpectreRuleResult Allow() { return {}; }
	static FSpectreRuleResult Refuse(FString InReason) { return { false, MoveTemp(InReason) }; }

	explicit operator bool() const { return bAllowed; }
};

/**
 * Pure functions over FSpectreStoryState. They hold every branching rule in the design document that must stay true
 * whatever order content calls them in, so quests and dialogue cannot put a playthrough into a contradictory state.
 * No world or subsystem access: the whole branch matrix (GDD 20) is testable without loading a level.
 */
struct SPECTRECORE_API FSpectreStoryRules
{
	static constexpr int32 MaxActiveParty = 2;

	// --- Prologue (GDD 3.2 - 4.3) ---

	/** Telling Vorun the truth about the RNS Resolute grants release. Anything else closes that option for good. */
	static FSpectreRuleResult ResolveInterrogation(FSpectreStoryState& State, bool bTruthfullyGaveResolutePlans);

	static FSpectreRuleResult CanEscape(const FSpectreStoryState& State, ESpectreEscapeMethod Method);
	/** Records the route and applies its automatic recruit (Tovan or Sella). */
	static FSpectreRuleResult Escape(FSpectreStoryState& State, ESpectreEscapeMethod Method, const FSpectreCastData& Cast);

	/** Blocked only by giving the plans to the Sith and then admitting it to the Council. */
	static bool AreJediTrialsAvailable(const FSpectreStoryState& State);

	/** General Rusk recognises the player for bringing his soldiers home (GDD 3.3). */
	static bool DoesRuskRecognisePlayer(const FSpectreStoryState& State);

	// --- Companions (GDD 6) ---

	static FSpectreRuleResult CanRecruit(const FSpectreStoryState& State, FName CharacterId, const FSpectreCastData& Cast);
	static FSpectreRuleResult Recruit(FSpectreStoryState& State, FName CharacterId, const FSpectreCastData& Cast);
	static FSpectreRuleResult SetActiveParty(FSpectreStoryState& State, const TArray<FName>& Party);

	/** Death is permanent. Killing someone who is already dead is refused, so their first cause of death stands. */
	static FSpectreRuleResult Kill(FSpectreStoryState& State, FName CharacterId, FName Cause);
	static FSpectreRuleResult Spare(FSpectreStoryState& State, FName CharacterId, FName Cause);

	/** Tovan and Nira both aboard the Harrower: one dies and the other's rival path closes (GDD 6.2). */
	static bool IsHarrowerConflictForced(const FSpectreStoryState& State);
	static FSpectreRuleResult ResolveHarrowerConflict(FSpectreStoryState& State, bool bSideWithTovan);

	// --- Initiations (GDD 4.3 - 5.4) ---

	/** Several initiations can be completed before the commitment, and none after it. */
	static FSpectreRuleResult CanInitiate(const FSpectreStoryState& State, ESpectreFaction Faction);
	static FSpectreRuleResult Initiate(FSpectreStoryState& State, ESpectreFaction Faction);
	/** Republic Strategic Command only affiliates: it has no ending of its own (GDD 5.4). */
	static FSpectreRuleResult Affiliate(FSpectreStoryState& State, ESpectreFaction Faction);
	/** Makes the player a Jedi Knight. */
	static FSpectreRuleResult CompleteJediTrials(FSpectreStoryState& State);

	/** The candidate world can change until the founding agreement is signed. */
	static FSpectreRuleResult ChooseBaseWorld(FSpectreStoryState& State, ESpectreBaseWorld World);
	/** Records "Topic.Answer". A topic has one answer, so negotiating again replaces it. */
	static FSpectreRuleResult SetNewOrderTerm(FSpectreStoryState& State, FName Topic, FName Answer);
	/** The topics that still have to be settled with the world's senator. */
	static TArray<FName> GetOpenFoundingTopics(const FSpectreStoryState& State);

	/** Any organisation, or the three closed contracts, opens Senator Orlin's door (GDD 5.6). */
	static bool HasSenateIntroduction(const FSpectreStoryState& State);

	// --- Investigation (GDD 8.2, 9.2) ---

	static FSpectreRuleResult HandInEvidence(FSpectreStoryState& State, ESpectreEvidenceRecipient Recipient);
	static FSpectreRuleResult CanHandInEvidence(const FSpectreStoryState& State);
	static FSpectreRuleResult CanConvinceKadr(const FSpectreStoryState& State);

	// --- Commitment (GDD 5.5, 8.3) ---

	/** The bounty board is open only to a solo escapee with no organisation and no companion history. */
	static FSpectreRuleResult CanTakeBountyContracts(const FSpectreStoryState& State);
	static FSpectreRuleResult CanCommit(const FSpectreStoryState& State, ESpectrePath Path);
	/** Who becomes an enemy of whoever walks this path. */
	static TArray<ESpectreFaction> GetEnemies(ESpectrePath Path);
	static FSpectreRuleResult Commit(FSpectreStoryState& State, ESpectrePath Path);
	/** Formal removal from an organisation. The Jedi can expel a Padawan who never took the trials (GDD 5.5). */
	static FSpectreRuleResult Expel(FSpectreStoryState& State, ESpectreFaction Faction);

	/** Loyalty at which a companion follows the player anywhere. */
	static constexpr int32 FollowsAnywhere = 25;
	/** Decides which companions still follow the committed path, and takes the others out of the party. Returns who refuses. */
	static TArray<FName> UpdateWillingness(FSpectreStoryState& State, const FSpectreCastData& Cast);

	// --- Jedi / Senator split (GDD 10.1) ---

	/**
	 * Joining Elira Thorne's plan. Must happen before the Korriban campaign, because it decides whether Rhyne survives it.
	 * Once active, the Temple siege is the only way this playthrough ends, so nobody is left without an ending.
	 */
	static FSpectreRuleResult CanJoinSenateAlliance(const FSpectreStoryState& State);
	static FSpectreRuleResult ActivateSenateAlliance(FSpectreStoryState& State);
	static FSpectreRuleResult ResolveKorribanCampaign(FSpectreStoryState& State);
	static FSpectreRuleResult ResolveTempleSiege(FSpectreStoryState& State);

	// --- Finale (GDD 11.4, 12) ---

	/** Senya may stand in when the player has no companion. Never offered to a Bounty Hunter. */
	static bool CanSpareVeyr(const FSpectreStoryState& State);
	/** Resolves Veyr's death. Sparing him only changes who does it: OutExecutioner names the companion. */
	static FSpectreRuleResult ResolveVeyr(FSpectreStoryState& State, bool bSpare, const FSpectreCastData& Cast, FName& OutExecutioner);

	static ESpectreEnding DetermineEnding(const FSpectreStoryState& State);
	/** The Lone Spectre cinematic replaces the standard Bounty Hunter one (GDD 12.1). */
	static bool IsLoneSpectreVariant(const FSpectreStoryState& State);

	// --- Economy (GDD 7.8) ---

	static FSpectreRuleResult SpendCredits(FSpectreStoryState& State, int32 Amount);
	static FSpectreRuleResult SpendNewOrderFund(FSpectreStoryState& State, int32 Amount);

	// --- Integrity ---

	/** Checks a loaded state for contradictions and repairs those that have one safe answer. Returns what it found. */
	static TArray<FString> ValidateAndRepair(FSpectreStoryState& State);

private:
	static void ExpelFromJedi(FSpectreStoryState& State);
	static void SetFlag(FSpectreStoryState& State, const FGameplayTag& Flag) { State.Flags.AddTag(Flag); }
};
