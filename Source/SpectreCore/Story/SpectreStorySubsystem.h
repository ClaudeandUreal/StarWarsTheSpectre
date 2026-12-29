// Star Wars: The Spectre - runtime owner of the story state.

#pragma once

#include "CoreMinimal.h"
#include "Story/SpectreCast.h"
#include "Story/SpectreStoryRules.h"
#include "Story/SpectreStoryState.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SpectreStorySubsystem.generated.h"

DECLARE_MULTICAST_DELEGATE(FSpectreStoryChanged);
DECLARE_MULTICAST_DELEGATE_OneParam(FSpectreWorldEvent, FName /*EventId*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FSpectrePanelRequest, FName /*PanelId*/, FName /*SubId*/);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSpectreWorldEventDynamic, FName, EventId);

/**
 * Owns the FSpectreStoryState of the running playthrough. Every change goes through here so that listeners hear about it
 * and FSpectreStoryRules gets to refuse it.
 */
UCLASS()
class SPECTRECORE_API USpectreStorySubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	const FSpectreStoryState& GetState() const { return State; }
	const FSpectreCastData& GetCast() const { return Cast; }
	void SetCast(const FSpectreCastData& InCast) { Cast = InCast; }

	/** Localised speaker name. The player's own name for "Player", the raw id if the cast does not know them. */
	UFUNCTION(BlueprintPure, Category = "Spectre|Story")
	FText GetDisplayName(FName CharacterId) const;

	/** Replaces {PlayerName} in a written line. */
	FText FillIn(const FText& Line) const;

	/** Fired after any change to the story state. */
	FSpectreStoryChanged OnStoryChanged;

	/** Fired by the WorldEvent action. Levels use it to start combat, open doors and play cinematics. */
	FSpectreWorldEvent OnWorldEvent;

	UPROPERTY(BlueprintAssignable, Category = "Spectre|Story", meta = (DisplayName = "On World Event"))
	FSpectreWorldEventDynamic OnWorldEventBP;

	/** Somebody wants to show the player their wares. The controller opens the panel when the conversation is over. */
	FSpectrePanelRequest OnPanelRequested;
	void RequestPanel(FName PanelId, FName SubId) { OnPanelRequested.Broadcast(PanelId, SubId); }

	void ResetForNewGame(const FString& PlayerName);
	void RestoreState(const FSpectreStoryState& Loaded);

	UFUNCTION(BlueprintPure, Category = "Spectre|Story")
	bool HasFlag(FGameplayTag Flag) const { return State.HasFlag(Flag); }

	UFUNCTION(BlueprintCallable, Category = "Spectre|Story")
	void SetFlag(FGameplayTag Flag);

	UFUNCTION(BlueprintCallable, Category = "Spectre|Story")
	void ClearFlag(FGameplayTag Flag);

	UFUNCTION(BlueprintCallable, Category = "Spectre|Story")
	void ChangeReputation(ESpectreFaction Faction, int32 Delta);

	bool Initiate(ESpectreFaction Faction);
	bool Affiliate(ESpectreFaction Faction);
	bool CompleteJediTrials();
	bool ChooseBaseWorld(ESpectreBaseWorld World);
	bool SetNewOrderTerm(FName Topic, FName Answer);
	void ChangeLoyalty(FName CharacterId, int32 Delta);
	void AddItem(FName ItemId, int32 Delta);
	void GrantCredits(int32 Amount);
	void GrantNewOrderFund(int32 Amount);
	bool SpendCredits(int32 Amount);
	/** The Malastare grant pays for the New Order and nothing else (GDD 7.8). */
	bool SpendNewOrderFund(int32 Amount);
	void SetChapter(FName ChapterId, FName PlanetId);
	void SetMission(FName MissionId);
	void SetAppearance(const FSpectreAppearance& Appearance);

	bool ResolveInterrogation(bool bTruthfullyGaveResolutePlans);
	bool Escape(ESpectreEscapeMethod Method);
	bool RecruitCompanion(FName CharacterId);
	bool SetActiveParty(const TArray<FName>& Party);
	bool KillCharacter(FName CharacterId, FName Cause);
	bool SpareCharacter(FName CharacterId, FName Cause);
	bool ResolveHarrowerConflict(bool bSideWithTovan);
	/** Spared, somebody else kills him (GDD 11.4). */
	UFUNCTION(BlueprintCallable, Category = "Spectre|Story")
	bool ResolveVeyr(bool bSpare);
	bool HandInEvidence(ESpectreEvidenceRecipient Recipient);
	bool CommitPath(ESpectrePath Path);
	bool JoinSenateAlliance();
	bool ResolveKorribanCampaign();
	bool ResolveTempleSiege();
	bool ExpelFromFaction(ESpectreFaction Faction);

	/** For rules that live outside FSpectreStoryRules. A refused change must leave the state alone. */
	bool Change(const TCHAR* What, TFunctionRef<FSpectreRuleResult(FSpectreStoryState&)> Rule);

	void RecordStatement(FName DialogueId, FName TopicId, ESpectreStatementKind Kind);
	void ExposeLie(FName TopicId);
	void RecordDecision(const FText& Description);

	UFUNCTION(BlueprintCallable, Category = "Spectre|Story")
	void BroadcastWorldEvent(FName EventId);

private:
	bool Report(const TCHAR* What, const FSpectreRuleResult& Result);

	UPROPERTY()
	FSpectreStoryState State;

	UPROPERTY()
	FSpectreCastData Cast;
};
