// Star Wars: The Spectre - conditions and actions shared by quests, dialogue and level actors (GDD 14.2).

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Story/SpectreTypes.h"
#include "SpectreNarrativeTypes.generated.h"

class UGameInstance;
struct FSpectreQuestLog;
struct FSpectreStoryState;

UENUM(BlueprintType)
enum class ESpectreConditionType : uint8
{
	/** Flag */
	HasFlag,
	/** Id = quest */
	QuestActive,
	QuestCompleted,
	QuestFailed,
	/** Id = quest, SubId = stage */
	QuestAtStage,
	QuestStageCompleted,
	/** Id = quest, SubId = objective */
	ObjectiveCompleted,
	/** Id = quest, SubId = outcome */
	QuestOutcome,
	/** Faction */
	FactionInitiated,
	FactionAffiliated,
	FactionExpelled,
	FactionHostile,
	/** Faction, Value = minimum */
	ReputationAtLeast,
	/** Path */
	CommittedPath,
	CanCommitPath,
	/** Escape */
	EscapeMethod,
	/** Id = character */
	CompanionRecruited,
	CompanionInParty,
	CharacterAlive,
	CharacterDead,
	CharacterSpared,
	/** Id = character, Value = minimum */
	LoyaltyAtLeast,
	/** Id = item, Value = minimum count */
	HasItem,
	CreditsAtLeast,
	/** Id = topic */
	ToldTruth,
	ToldLie,
	JediTrialsAvailable,
	CanTakeBountyContracts,
	CanConvinceKadr,
	/** Faction */
	CanInitiate,
	/** Id = character */
	CanRecruit,
	/** Any organisation, or the three closed contracts */
	HasSenateIntroduction,
	/** World */
	BaseWorld,
	/** Id = topic, SubId = answer. None accepts any answer. */
	NewOrderTerm,
	/** Every topic of the founding agreement is settled */
	FoundingTermsComplete,
	/** Value = minimum in the earmarked New Order fund, which is not the player's money */
	NewOrderFundAtLeast,
	/** Recipient = who got the corruption findings. None: the player still has them, or never found them */
	EvidenceWentTo,
	CanHandInEvidence,
	CanJoinSenateAlliance,
	/** Id = character, or None for anybody: somebody who still has to be avenged (GDD 10.5) */
	RevengePending,
	/** Id = the name of an ending in ESpectreEnding: the one that this story leads to (GDD chapter 12) */
	Ending,
	/** The bounty hunter's other ending, with The Spectre (GDD 12.1) */
	LoneSpectre,
	/** Id = who killed Varnak Veyr */
	VeyrKilledBy
};

/** One test against the story. Which fields matter depends on Type; see ESpectreConditionType. */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreCondition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Condition")
	ESpectreConditionType Type = ESpectreConditionType::HasFlag;

	/** Passes when the test fails. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Condition")
	bool bNot = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Condition", meta = (Categories = "Story"))
	FGameplayTag Flag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Condition")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Condition")
	FName SubId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Condition")
	int32 Value = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Condition")
	ESpectreFaction Faction = ESpectreFaction::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Condition")
	ESpectrePath Path = ESpectrePath::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Condition")
	ESpectreEscapeMethod Escape = ESpectreEscapeMethod::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Condition")
	ESpectreBaseWorld World = ESpectreBaseWorld::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Condition")
	ESpectreEvidenceRecipient Recipient = ESpectreEvidenceRecipient::None;

	bool Evaluate(const FSpectreStoryState& Story, const FSpectreQuestLog& Quests) const;

	static bool EvaluateAll(const TArray<FSpectreCondition>& Conditions, const FSpectreStoryState& Story, const FSpectreQuestLog& Quests);
};

UENUM(BlueprintType)
enum class ESpectreActionType : uint8
{
	/** Flag */
	SetFlag,
	ClearFlag,
	/** Id = quest */
	StartQuest,
	FailQuest,
	/** Id = event, Value = count. Advances any objective waiting for it. */
	QuestEvent,
	/** Faction, Value = delta */
	ChangeReputation,
	/** Faction */
	Initiate,
	Affiliate,
	/** Id = character */
	RecruitCompanion,
	/** Id = character, Value = delta */
	ChangeLoyalty,
	/** Id = character, SubId = cause */
	KillCharacter,
	SpareCharacter,
	/** Id = item, Value = count */
	GrantItem,
	RemoveItem,
	/** Value = amount */
	GrantCredits,
	GrantNewOrderFund,
	/** Escape */
	Escape,
	/** Value 1 = truthfully gave the RNS Resolute plans, 0 = anything else */
	ResolveInterrogation,
	/** Path */
	CommitPath,
	/** Text = ledger line */
	RecordDecision,
	/** Id = chapter, SubId = planet */
	SetChapter,
	Autosave,
	/** Id = event. Broadcast to the level: combat, cinematics, doors. */
	WorldEvent,
	/** Id = full path of a level, for example /Game/Levels/Meridian/L_Meridian. Waits until quests and dialogue are at rest. */
	Travel,
	/** Value = amount. A choice that spends must also ask for CreditsAtLeast or NewOrderFundAtLeast. */
	SpendCredits,
	SpendNewOrderFund,
	/** World */
	ChooseBaseWorld,
	/** Id = topic, SubId = answer */
	SetNewOrderTerm,
	CompleteJediTrials,
	/** Id = panel (Shop, Workshop, Companions), SubId = shop. Opens when the conversation is over. */
	OpenPanel,
	/** Id = quest. Starts it if it can start, and says nothing if it cannot: for work that not every player is eligible for. */
	OfferQuest,
	/** Id = Tovan or Nira: whom the player stood by when the two of them fought aboard the Harrower. The other one is dead. */
	ResolveHarrower,
	/** Recipient */
	HandInEvidence,
	JoinSenateAlliance,
	/** Ends the Jedi campaign on Korriban, and decides whether Rhyne survives it */
	ResolveKorribanCampaign,
	ResolveTempleSiege,
	/** Faction */
	Expel,
	/** Id = Spare or Kill. Spared, Veyr dies by somebody else's hand (GDD 11.4) */
	ResolveVeyr
};

/** One change to the story. Which fields matter depends on Type; see ESpectreActionType. */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreAction
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Action")
	ESpectreActionType Type = ESpectreActionType::SetFlag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Action", meta = (Categories = "Story"))
	FGameplayTag Flag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Action")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Action")
	FName SubId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Action")
	int32 Value = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Action")
	ESpectreFaction Faction = ESpectreFaction::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Action")
	ESpectrePath Path = ESpectrePath::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Action")
	ESpectreEscapeMethod Escape = ESpectreEscapeMethod::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Action")
	ESpectreBaseWorld World = ESpectreBaseWorld::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Action")
	ESpectreEvidenceRecipient Recipient = ESpectreEvidenceRecipient::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Action")
	FText Text;

	static void ExecuteAll(const TArray<FSpectreAction>& Actions, UGameInstance& GameInstance);
	void Execute(UGameInstance& GameInstance) const;
};
