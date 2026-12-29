// Star Wars: The Spectre - conditions and actions shared by quests, dialogue and level actors (GDD 14.2).

#include "Narrative/SpectreNarrativeTypes.h"
#include "Engine/GameInstance.h"
#include "Quests/SpectreQuestLog.h"
#include "Quests/SpectreQuestSubsystem.h"
#include "SaveGame/SpectreSaveSubsystem.h"
#include "SpectreCore.h"
#include "Story/SpectreCast.h"
#include "Story/SpectreStoryRules.h"
#include "Story/SpectreStorySubsystem.h"

bool FSpectreCondition::Evaluate(const FSpectreStoryState& Story, const FSpectreQuestLog& Quests) const
{
	const FSpectreQuestProgress* Quest = Quests.Find(Id);

	bool bPassed = false;
	switch (Type)
	{
	case ESpectreConditionType::HasFlag:				bPassed = Story.HasFlag(Flag); break;
	case ESpectreConditionType::QuestActive:			bPassed = Quests.GetStatus(Id) == ESpectreQuestStatus::Active; break;
	case ESpectreConditionType::QuestCompleted:			bPassed = Quests.GetStatus(Id) == ESpectreQuestStatus::Completed; break;
	case ESpectreConditionType::QuestFailed:			bPassed = Quests.GetStatus(Id) == ESpectreQuestStatus::Failed; break;
	case ESpectreConditionType::QuestAtStage:			bPassed = Quest && Quest->Status == ESpectreQuestStatus::Active && Quest->CurrentStageId == SubId; break;
	case ESpectreConditionType::QuestStageCompleted:	bPassed = Quest && Quest->CompletedStages.Contains(SubId); break;
	case ESpectreConditionType::ObjectiveCompleted:		bPassed = Quest && Quest->CompletedObjectives.Contains(SubId); break;
	case ESpectreConditionType::QuestOutcome:			bPassed = Quest && Quest->Status == ESpectreQuestStatus::Completed && Quest->OutcomeId == SubId; break;
	case ESpectreConditionType::FactionInitiated:		bPassed = Story.GetFaction(Faction).bInitiated; break;
	case ESpectreConditionType::FactionAffiliated:		bPassed = Story.GetFaction(Faction).bAffiliated; break;
	case ESpectreConditionType::FactionExpelled:		bPassed = Story.GetFaction(Faction).bExpelled; break;
	case ESpectreConditionType::FactionHostile:			bPassed = Story.GetFaction(Faction).bHostile; break;
	case ESpectreConditionType::ReputationAtLeast:		bPassed = Story.GetFaction(Faction).Reputation >= Value; break;
	case ESpectreConditionType::CommittedPath:			bPassed = Story.CommittedPath == Path; break;
	case ESpectreConditionType::CanCommitPath:			bPassed = FSpectreStoryRules::CanCommit(Story, Path).bAllowed; break;
	case ESpectreConditionType::EscapeMethod:			bPassed = Story.EscapeMethod == Escape; break;
	case ESpectreConditionType::CompanionRecruited:		bPassed = Story.HasCompanion(Id); break;
	case ESpectreConditionType::CompanionInParty:		bPassed = Story.ActiveParty.Contains(Id); break;
	case ESpectreConditionType::CharacterAlive:			bPassed = Story.IsAlive(Id); break;
	case ESpectreConditionType::CharacterDead:			bPassed = !Story.IsAlive(Id); break;
	case ESpectreConditionType::CharacterSpared:		bPassed = Story.GetFate(Id) == ESpectreFate::Spared; break;
	case ESpectreConditionType::LoyaltyAtLeast:			bPassed = Story.HasCompanion(Id) && Story.FindCompanion(Id)->Loyalty >= Value; break;
	case ESpectreConditionType::HasItem:				bPassed = Story.Items.FindRef(Id) >= Value; break;
	case ESpectreConditionType::CreditsAtLeast:			bPassed = Story.Credits >= Value; break;
	case ESpectreConditionType::ToldTruth:				bPassed = Story.GetStatement(Id) == ESpectreStatementKind::Truth; break;
	case ESpectreConditionType::ToldLie:				bPassed = Story.GetStatement(Id) == ESpectreStatementKind::Lie; break;
	case ESpectreConditionType::JediTrialsAvailable:	bPassed = FSpectreStoryRules::AreJediTrialsAvailable(Story); break;
	case ESpectreConditionType::CanTakeBountyContracts:	bPassed = FSpectreStoryRules::CanTakeBountyContracts(Story).bAllowed; break;
	case ESpectreConditionType::CanConvinceKadr:		bPassed = FSpectreStoryRules::CanConvinceKadr(Story).bAllowed; break;
	case ESpectreConditionType::CanInitiate:			bPassed = FSpectreStoryRules::CanInitiate(Story, Faction).bAllowed; break;
	case ESpectreConditionType::CanRecruit:				bPassed = Story.CommittedPath != ESpectrePath::BountyHunter && Story.IsAlive(Id) && !Story.HasCompanion(Id) && (Id != SpectreCharacters::Kadr || FSpectreStoryRules::CanConvinceKadr(Story).bAllowed); break;
	case ESpectreConditionType::HasSenateIntroduction:	bPassed = FSpectreStoryRules::HasSenateIntroduction(Story); break;
	case ESpectreConditionType::BaseWorld:				bPassed = Story.NewOrder.BaseWorld == World; break;
	case ESpectreConditionType::NewOrderTerm:
	{
		const FString Term = Id.ToString() + TEXT(".") + (SubId.IsNone() ? FString() : SubId.ToString());
		bPassed = Story.NewOrder.NegotiatedTerms.ContainsByPredicate([this, &Term](FName Agreed)
		{
			return SubId.IsNone() ? Agreed.ToString().StartsWith(Term) : Agreed == FName(Term);
		});
		break;
	}
	case ESpectreConditionType::FoundingTermsComplete:	bPassed = FSpectreStoryRules::GetOpenFoundingTopics(Story).IsEmpty(); break;
	case ESpectreConditionType::NewOrderFundAtLeast:	bPassed = Story.NewOrder.Fund >= Value; break;
	case ESpectreConditionType::EvidenceWentTo:			bPassed = Story.EvidenceRecipient == Recipient; break;
	case ESpectreConditionType::CanHandInEvidence:		bPassed = FSpectreStoryRules::CanHandInEvidence(Story).bAllowed; break;
	case ESpectreConditionType::CanJoinSenateAlliance:	bPassed = FSpectreStoryRules::CanJoinSenateAlliance(Story).bAllowed; break;
	case ESpectreConditionType::RevengePending:			bPassed = Id.IsNone() ? !Story.PendingRevengeTargets.IsEmpty() : Story.PendingRevengeTargets.Contains(Id); break;
	case ESpectreConditionType::Ending:					bPassed = StaticEnum<ESpectreEnding>()->GetNameStringByValue(static_cast<int64>(FSpectreStoryRules::DetermineEnding(Story))) == Id.ToString(); break;
	case ESpectreConditionType::LoneSpectre:			bPassed = FSpectreStoryRules::IsLoneSpectreVariant(Story); break;
	case ESpectreConditionType::VeyrKilledBy:			bPassed = !Story.IsAlive(SpectreCharacters::Veyr) && Story.VeyrKiller == Id; break;
	}
	return bPassed != bNot;
}

bool FSpectreCondition::EvaluateAll(const TArray<FSpectreCondition>& Conditions, const FSpectreStoryState& Story, const FSpectreQuestLog& Quests)
{
	for (const FSpectreCondition& Condition : Conditions)
	{
		if (!Condition.Evaluate(Story, Quests))
		{
			return false;
		}
	}
	return true;
}

void FSpectreAction::ExecuteAll(const TArray<FSpectreAction>& Actions, UGameInstance& GameInstance)
{
	for (const FSpectreAction& Action : Actions)
	{
		Action.Execute(GameInstance);
	}
}

void FSpectreAction::Execute(UGameInstance& GameInstance) const
{
	USpectreStorySubsystem* Story = GameInstance.GetSubsystem<USpectreStorySubsystem>();
	USpectreQuestSubsystem* Quests = GameInstance.GetSubsystem<USpectreQuestSubsystem>();
	check(Story && Quests);

	switch (Type)
	{
	case ESpectreActionType::SetFlag:				Story->SetFlag(Flag); break;
	case ESpectreActionType::ClearFlag:				Story->ClearFlag(Flag); break;
	case ESpectreActionType::StartQuest:			Quests->StartQuest(Id); break;
	case ESpectreActionType::OfferQuest:			if (Quests->CanStartQuest(Id)) { Quests->StartQuest(Id); } break;
	case ESpectreActionType::FailQuest:				Quests->FailQuest(Id); break;
	case ESpectreActionType::ResolveHarrower:		Story->ResolveHarrowerConflict(Id == SpectreCharacters::Tovan); break;
	case ESpectreActionType::HandInEvidence:		Story->HandInEvidence(Recipient); break;
	case ESpectreActionType::JoinSenateAlliance:	Story->JoinSenateAlliance(); break;
	case ESpectreActionType::ResolveKorribanCampaign:	Story->ResolveKorribanCampaign(); break;
	case ESpectreActionType::ResolveTempleSiege:	Story->ResolveTempleSiege(); break;
	case ESpectreActionType::Expel:					Story->ExpelFromFaction(Faction); break;
	case ESpectreActionType::ResolveVeyr:			Story->ResolveVeyr(Id == TEXT("Spare")); break;
	case ESpectreActionType::QuestEvent:			Quests->DispatchEvent(Id, Value); break;
	case ESpectreActionType::ChangeReputation:		Story->ChangeReputation(Faction, Value); break;
	case ESpectreActionType::Initiate:				Story->Initiate(Faction); break;
	case ESpectreActionType::Affiliate:				Story->Affiliate(Faction); break;
	case ESpectreActionType::RecruitCompanion:		Story->RecruitCompanion(Id); break;
	case ESpectreActionType::ChangeLoyalty:			Story->ChangeLoyalty(Id, Value); break;
	case ESpectreActionType::KillCharacter:			Story->KillCharacter(Id, SubId); break;
	case ESpectreActionType::SpareCharacter:		Story->SpareCharacter(Id, SubId); break;
	case ESpectreActionType::GrantItem:				Story->AddItem(Id, Value); break;
	case ESpectreActionType::RemoveItem:			Story->AddItem(Id, -Value); break;
	case ESpectreActionType::GrantCredits:			Story->GrantCredits(Value); break;
	case ESpectreActionType::GrantNewOrderFund:		Story->GrantNewOrderFund(Value); break;
	case ESpectreActionType::SpendCredits:			Story->SpendCredits(Value); break;
	case ESpectreActionType::SpendNewOrderFund:		Story->SpendNewOrderFund(Value); break;
	case ESpectreActionType::ChooseBaseWorld:		Story->ChooseBaseWorld(World); break;
	case ESpectreActionType::SetNewOrderTerm:		Story->SetNewOrderTerm(Id, SubId); break;
	case ESpectreActionType::CompleteJediTrials:	Story->CompleteJediTrials(); break;
	case ESpectreActionType::OpenPanel:				Story->RequestPanel(Id, SubId); break;
	case ESpectreActionType::Escape:				Story->Escape(Escape); break;
	case ESpectreActionType::ResolveInterrogation:	Story->ResolveInterrogation(Value != 0); break;
	case ESpectreActionType::CommitPath:			Story->CommitPath(Path); break;
	case ESpectreActionType::RecordDecision:		Story->RecordDecision(Text); break;
	case ESpectreActionType::SetChapter:			Story->SetChapter(Id, SubId); break;
	case ESpectreActionType::WorldEvent:			Story->BroadcastWorldEvent(Id); break;
	case ESpectreActionType::Travel:
		if (USpectreSaveSubsystem* Saves = GameInstance.GetSubsystem<USpectreSaveSubsystem>())
		{
			Saves->RequestTravel(Id);
		}
		break;
	case ESpectreActionType::Autosave:
		if (USpectreSaveSubsystem* Saves = GameInstance.GetSubsystem<USpectreSaveSubsystem>())
		{
			Saves->RequestAutosave();
		}
		break;
	}
}
