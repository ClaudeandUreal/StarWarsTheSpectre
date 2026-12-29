// Star Wars: The Spectre - runtime owner of the story state.

#include "Story/SpectreStorySubsystem.h"
#include "Narrative/SpectreNarrativeAssets.h"
#include "SpectreCore.h"

void USpectreStorySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	for (const USpectreCastAsset* Asset : SpectreNarrativeAssets::LoadAll<USpectreCastAsset>())
	{
		Cast.Members.Append(Asset->Data.Members);
	}
}

FText USpectreStorySubsystem::GetDisplayName(FName CharacterId) const
{
	if (CharacterId == SpectreCharacters::Player)
	{
		return FText::FromString(State.PlayerName);
	}
	const FSpectreCastMember* Member = Cast.Find(CharacterId);
	return Member ? Member->DisplayName : FText::FromName(CharacterId);
}

FText USpectreStorySubsystem::FillIn(const FText& Line) const
{
	FFormatNamedArguments Arguments;
	Arguments.Add(TEXT("PlayerName"), FText::FromString(State.PlayerName));
	return FText::Format(Line, Arguments);
}

void USpectreStorySubsystem::ResetForNewGame(const FString& PlayerName)
{
	State = FSpectreStoryState();
	State.PlayerName = PlayerName;
	OnStoryChanged.Broadcast();
}

void USpectreStorySubsystem::RestoreState(const FSpectreStoryState& Loaded)
{
	State = Loaded;
	for (const FString& Issue : FSpectreStoryRules::ValidateAndRepair(State))
	{
		UE_LOG(LogSpectre, Warning, TEXT("Loaded story state: %s"), *Issue);
	}
	FSpectreStoryRules::UpdateWillingness(State, Cast);
	OnStoryChanged.Broadcast();
}

void USpectreStorySubsystem::SetFlag(FGameplayTag Flag)
{
	if (Flag.IsValid() && !State.HasFlag(Flag))
	{
		State.Flags.AddTag(Flag);
		OnStoryChanged.Broadcast();
	}
}

void USpectreStorySubsystem::ClearFlag(FGameplayTag Flag)
{
	if (State.Flags.RemoveTag(Flag))
	{
		OnStoryChanged.Broadcast();
	}
}

void USpectreStorySubsystem::ChangeReputation(ESpectreFaction Faction, int32 Delta)
{
	State.Factions.FindOrAdd(Faction).Reputation += Delta;
	OnStoryChanged.Broadcast();
}

bool USpectreStorySubsystem::Initiate(ESpectreFaction Faction)
{
	return Report(TEXT("Initiate"), FSpectreStoryRules::Initiate(State, Faction));
}

bool USpectreStorySubsystem::Affiliate(ESpectreFaction Faction)
{
	return Report(TEXT("Affiliate"), FSpectreStoryRules::Affiliate(State, Faction));
}

bool USpectreStorySubsystem::CompleteJediTrials()
{
	return Report(TEXT("Jedi trials"), FSpectreStoryRules::CompleteJediTrials(State));
}

bool USpectreStorySubsystem::ChooseBaseWorld(ESpectreBaseWorld World)
{
	return Report(TEXT("Choose base world"), FSpectreStoryRules::ChooseBaseWorld(State, World));
}

bool USpectreStorySubsystem::SetNewOrderTerm(FName Topic, FName Answer)
{
	return Report(TEXT("New Order term"), FSpectreStoryRules::SetNewOrderTerm(State, Topic, Answer));
}

bool USpectreStorySubsystem::SpendCredits(int32 Amount)
{
	return Report(TEXT("Spend credits"), FSpectreStoryRules::SpendCredits(State, Amount));
}

bool USpectreStorySubsystem::SpendNewOrderFund(int32 Amount)
{
	return Report(TEXT("Spend New Order fund"), FSpectreStoryRules::SpendNewOrderFund(State, Amount));
}

bool USpectreStorySubsystem::Change(const TCHAR* What, TFunctionRef<FSpectreRuleResult(FSpectreStoryState&)> Rule)
{
	return Report(What, Rule(State));
}

void USpectreStorySubsystem::ChangeLoyalty(FName CharacterId, int32 Delta)
{
	State.Companions.FindOrAdd(CharacterId).Loyalty += Delta;
	FSpectreStoryRules::UpdateWillingness(State, Cast);
	OnStoryChanged.Broadcast();
}

void USpectreStorySubsystem::AddItem(FName ItemId, int32 Delta)
{
	int32& Count = State.Items.FindOrAdd(ItemId);
	Count = FMath::Max(0, Count + Delta);
	if (Count == 0)
	{
		State.Items.Remove(ItemId);
	}
	OnStoryChanged.Broadcast();
}

void USpectreStorySubsystem::GrantCredits(int32 Amount)
{
	State.Credits += FMath::Max(0, Amount);
	OnStoryChanged.Broadcast();
}

void USpectreStorySubsystem::GrantNewOrderFund(int32 Amount)
{
	State.NewOrder.Fund += FMath::Max(0, Amount);
	OnStoryChanged.Broadcast();
}

void USpectreStorySubsystem::SetChapter(FName ChapterId, FName PlanetId)
{
	State.CurrentChapter = ChapterId;
	State.CurrentPlanet = PlanetId;
	OnStoryChanged.Broadcast();
}

void USpectreStorySubsystem::SetMission(FName MissionId)
{
	if (State.CurrentMission != MissionId)
	{
		State.CurrentMission = MissionId;
		OnStoryChanged.Broadcast();
	}
}

void USpectreStorySubsystem::SetAppearance(const FSpectreAppearance& Appearance)
{
	State.Appearance = Appearance;
	OnStoryChanged.Broadcast();
}

bool USpectreStorySubsystem::ResolveInterrogation(bool bTruthfullyGaveResolutePlans)
{
	return Report(TEXT("Interrogation"), FSpectreStoryRules::ResolveInterrogation(State, bTruthfullyGaveResolutePlans));
}

bool USpectreStorySubsystem::Escape(ESpectreEscapeMethod Method)
{
	return Report(TEXT("Escape"), FSpectreStoryRules::Escape(State, Method, Cast));
}

bool USpectreStorySubsystem::RecruitCompanion(FName CharacterId)
{
	return Report(TEXT("Recruit"), FSpectreStoryRules::Recruit(State, CharacterId, Cast));
}

bool USpectreStorySubsystem::SetActiveParty(const TArray<FName>& Party)
{
	return Report(TEXT("Set active party"), FSpectreStoryRules::SetActiveParty(State, Party));
}

bool USpectreStorySubsystem::KillCharacter(FName CharacterId, FName Cause)
{
	return Report(TEXT("Kill character"), FSpectreStoryRules::Kill(State, CharacterId, Cause));
}

bool USpectreStorySubsystem::SpareCharacter(FName CharacterId, FName Cause)
{
	return Report(TEXT("Spare character"), FSpectreStoryRules::Spare(State, CharacterId, Cause));
}

bool USpectreStorySubsystem::ResolveHarrowerConflict(bool bSideWithTovan)
{
	return Report(TEXT("Harrower conflict"), FSpectreStoryRules::ResolveHarrowerConflict(State, bSideWithTovan));
}

bool USpectreStorySubsystem::ResolveVeyr(bool bSpare)
{
	FName Executioner;
	return Report(TEXT("Resolve Veyr"), FSpectreStoryRules::ResolveVeyr(State, bSpare, Cast, Executioner));
}

bool USpectreStorySubsystem::HandInEvidence(ESpectreEvidenceRecipient Recipient)
{
	return Report(TEXT("Hand in evidence"), FSpectreStoryRules::HandInEvidence(State, Recipient));
}

bool USpectreStorySubsystem::CommitPath(ESpectrePath Path)
{
	const FSpectreRuleResult Result = FSpectreStoryRules::Commit(State, Path);
	if (Result) { FSpectreStoryRules::UpdateWillingness(State, Cast); }
	return Report(TEXT("Commit path"), Result);
}

bool USpectreStorySubsystem::JoinSenateAlliance()
{
	return Report(TEXT("Join the Senate alliance"), FSpectreStoryRules::ActivateSenateAlliance(State));
}

bool USpectreStorySubsystem::ResolveKorribanCampaign()
{
	return Report(TEXT("Resolve the Korriban campaign"), FSpectreStoryRules::ResolveKorribanCampaign(State));
}

bool USpectreStorySubsystem::ResolveTempleSiege()
{
	return Report(TEXT("Resolve the Temple siege"), FSpectreStoryRules::ResolveTempleSiege(State));
}

bool USpectreStorySubsystem::ExpelFromFaction(ESpectreFaction Faction)
{
	return Report(TEXT("Expel from a faction"), FSpectreStoryRules::Expel(State, Faction));
}

void USpectreStorySubsystem::RecordStatement(FName DialogueId, FName TopicId, ESpectreStatementKind Kind)
{
	if (Kind != ESpectreStatementKind::None && !TopicId.IsNone())
	{
		State.Statements.Add({ DialogueId, TopicId, Kind, false });
		OnStoryChanged.Broadcast();
	}
}

void USpectreStorySubsystem::ExposeLie(FName TopicId)
{
	for (int32 Index = State.Statements.Num() - 1; Index >= 0; --Index)
	{
		FSpectreStatementRecord& Record = State.Statements[Index];
		if (Record.TopicId == TopicId)
		{
			Record.bExposed = true;
			OnStoryChanged.Broadcast();
			return;
		}
	}
}

void USpectreStorySubsystem::RecordDecision(const FText& Description)
{
	State.Decisions.Add({ Description, State.CurrentMission, FDateTime::UtcNow() });
	OnStoryChanged.Broadcast();
}

void USpectreStorySubsystem::BroadcastWorldEvent(FName EventId)
{
	OnWorldEvent.Broadcast(EventId);
	OnWorldEventBP.Broadcast(EventId);
}

bool USpectreStorySubsystem::Report(const TCHAR* What, const FSpectreRuleResult& Result)
{
	if (Result)
	{
		OnStoryChanged.Broadcast();
	}
	else
	{
		UE_LOG(LogSpectre, Warning, TEXT("%s refused: %s"), What, *Result.Reason);
	}
	return Result.bAllowed;
}
