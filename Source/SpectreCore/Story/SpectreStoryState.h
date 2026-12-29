// Star Wars: The Spectre - persistent story state (GDD 15.1).

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Story/SpectreTypes.h"
#include "SpectreStoryState.generated.h"

/** Cosmetic choices from character creation. Ids refer to cosmetic assets, so the save stays small and moddable. */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreAppearance
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance")
	FName BodyId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance")
	FName VoiceId;

	/** Slot (Hair, Scar, Tattoo, ...) to cosmetic id. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance")
	TMap<FName, FName> CosmeticSlots;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance")
	FLinearColor SkinTone = FLinearColor(0.42f, 0.24f, 0.15f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance")
	FLinearColor HairColour = FLinearColor(0.05f, 0.03f, 0.02f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance")
	FLinearColor RobeColour = FLinearColor(0.45f, 0.32f, 0.2f);
};

/** Standing with one organisation. Commitment lives in FSpectreStoryState::CommittedPath, never here (GDD 14.1). */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreFactionStanding
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Faction")
	bool bInitiated = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Faction")
	bool bAffiliated = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Faction")
	bool bExpelled = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Faction")
	bool bHostile = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Faction")
	int32 Reputation = 0;
};

/** Companion relationship (GDD 6.3). Life and death is tracked per character in FSpectreCharacterRecord. */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreCompanionState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Companion")
	bool bRecruited = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Companion")
	bool bWillingToFollow = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Companion")
	int32 Loyalty = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Companion")
	int32 IdeologicalAgreement = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Companion")
	int32 PersonalQuestStage = 0;
};

USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreCharacterRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
	ESpectreFate Fate = ESpectreFate::Alive;

	/** Why the fate was recorded, for example "KorribanWar" or "TempleSiege". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
	FName Cause;
};

/** Something the player claimed in dialogue. Main-story lies are recorded here and never interrupted (GDD 14.3). */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreStatementRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FName DialogueId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FName TopicId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	ESpectreStatementKind Kind = ESpectreStatementKind::None;

	/** Set only by side-quest dialogue that catches the lie. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	bool bExposed = false;
};

/** Human-readable record of a major choice (GDD 15.3). */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreDecisionRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ledger")
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ledger")
	FName MissionId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ledger")
	FDateTime When = FDateTime(0);
};

/** The player's lightsaber (GDD 4.2, 5.3). Ids refer to Narrative/Lightsaber.json. */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreLightsaber
{
	GENERATED_BODY()

	/** Empty until the player has built one: then the catalogue's standard weapon applies. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lightsaber")
	FName ConfigurationId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lightsaber")
	FName ColourId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lightsaber")
	TMap<ESpectreSaberSlot, FName> Parts;

	/** Centimetres. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lightsaber")
	int32 BladeLength = 100;

	bool IsBuilt() const { return !ConfigurationId.IsNone(); }
};

/** Terms of the New Order founding agreement (GDD 4.5). */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreNewOrderState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "New Order")
	ESpectreBaseWorld BaseWorld = ESpectreBaseWorld::None;

	/** The earmarked Malastare grant. Never merged with personal credits (GDD 7.8). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "New Order")
	int32 Fund = 0;

	/** One "Topic.Answer" per topic; see FSpectreStoryRules::SetNewOrderTerm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "New Order")
	TArray<FName> NegotiatedTerms;

	/** Governance question (Membership, Leadership, ...) to the chosen answer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "New Order")
	TMap<FName, FName> GovernanceChoices;
};

/**
 * Everything the story remembers about a playthrough. Plain data: the rules that change it live in FSpectreStoryRules,
 * and gameplay code reaches it through USpectreStorySubsystem.
 */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreStoryState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player")
	FString PlayerName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player")
	FSpectreAppearance Appearance;

	/** The blaster within reach, and what the quick key uses. Both may name something that has been sold or used up since. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Player")
	FName BlasterId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Player")
	FName QuickItemId;

	/** Teachings the player has taken in (GDD 5.7, 10.3). Change it through USpectreArmourySubsystem. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Player")
	TArray<FName> Teachings;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player")
	int32 Credits = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player")
	TMap<FName, int32> Items;

	/** Change it through USpectreArmourySubsystem, which knows what the player is entitled to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Player")
	FSpectreLightsaber Lightsaber;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progress")
	FName CurrentChapter;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progress")
	FName CurrentPlanet;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progress")
	FName CurrentMission;

	/** Read freely, but write only through FSpectreStoryRules::Commit: the value is immutable once set. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Progress")
	ESpectrePath CommittedPath = ESpectrePath::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Progress")
	ESpectreEscapeMethod EscapeMethod = ESpectreEscapeMethod::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Progress")
	ESpectreEvidenceRecipient EvidenceRecipient = ESpectreEvidenceRecipient::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Progress")
	ESpectreEnding Ending = ESpectreEnding::None;

	/** Whose hand it was in the end (GDD 11.4). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Progress")
	FName VeyrKiller;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flags")
	FGameplayTagContainer Flags;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factions")
	TMap<ESpectreFaction, FSpectreFactionStanding> Factions;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Companions")
	TMap<FName, FSpectreCompanionState> Companions;

	/** At most two (GDD 6.1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Companions")
	TArray<FName> ActiveParty;

	/** Companions who must be removed by an authored revenge mission before the Bounty Hunter story continues (GDD 10.5). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Companions")
	TArray<FName> PendingRevengeTargets;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Characters")
	TMap<FName, FSpectreCharacterRecord> Characters;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "New Order")
	FSpectreNewOrderState NewOrder;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	TArray<FSpectreStatementRecord> Statements;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ledger")
	TArray<FSpectreDecisionRecord> Decisions;

	bool HasFlag(const FGameplayTag& Flag) const { return Flags.HasTagExact(Flag); }

	const FSpectreFactionStanding& GetFaction(ESpectreFaction Faction) const;
	bool IsInitiated(ESpectreFaction Faction) const { return GetFaction(Faction).bInitiated; }

	ESpectreFate GetFate(FName CharacterId) const;
	FName GetFateCause(FName CharacterId) const;
	bool IsAlive(FName CharacterId) const { return GetFate(CharacterId) != ESpectreFate::Dead; }

	const FSpectreCompanionState* FindCompanion(FName CharacterId) const { return Companions.Find(CharacterId); }
	/** Recruited and still alive. */
	bool HasCompanion(FName CharacterId) const;
	/** True if anyone was ever recruited, even if they have since died. */
	bool HasEverRecruited() const;

	/** The most recent statement on a topic, or None. */
	ESpectreStatementKind GetStatement(FName TopicId) const;
};
