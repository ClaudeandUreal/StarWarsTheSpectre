// Star Wars: The Spectre - what the player is told before and after choosing a path for good (GDD 8.3, 15.4).

#include "Story/SpectreCommitment.h"
#include "Engine/GameInstance.h"
#include "Quests/SpectreQuestSubsystem.h"
#include "Story/SpectreCast.h"
#include "Story/SpectreGameplayTags.h"
#include "Story/SpectreStoryRules.h"
#include "Story/SpectreStorySubsystem.h"

#define LOCTEXT_NAMESPACE "SpectreCommitment"

const TArray<ESpectrePath>& FSpectreCommitment::GetPaths()
{
	static const TArray<ESpectrePath> Paths = { ESpectrePath::Jedi, ESpectrePath::Sith, ESpectrePath::NewOrder, ESpectrePath::Criminal, ESpectrePath::BountyHunter };
	return Paths;
}

FText FSpectreCommitment::GetName(ESpectrePath Path)
{
	switch (Path)
	{
	case ESpectrePath::Jedi:			return LOCTEXT("PathJedi", "The Jedi Order");
	case ESpectrePath::Sith:			return LOCTEXT("PathSith", "The Sith Empire");
	case ESpectrePath::NewOrder:		return LOCTEXT("PathNewOrder", "The New Order");
	case ESpectrePath::Criminal:		return LOCTEXT("PathCriminal", "The Gilded Fang");
	case ESpectrePath::BountyHunter:	return LOCTEXT("PathBountyHunter", "Bounty hunting, alone");
	default:							return LOCTEXT("PathNone", "Nobody yet");
	}
}

FText FSpectreCommitment::GetName(ESpectreFaction Faction)
{
	switch (Faction)
	{
	case ESpectreFaction::Jedi:						return LOCTEXT("FactionJedi", "the Jedi Order");
	case ESpectreFaction::Sith:						return LOCTEXT("FactionSith", "the Sith Empire");
	case ESpectreFaction::NewOrder:					return LOCTEXT("FactionNewOrder", "the New Order");
	case ESpectreFaction::GildedFang:				return LOCTEXT("FactionFang", "the Gilded Fang");
	case ESpectreFaction::RepublicStrategicCommand:	return LOCTEXT("FactionCommand", "Republic Strategic Command");
	default:										return FText::GetEmpty();
	}
}

FSpectrePathStanding FSpectreCommitment::GetStanding(const FSpectreStoryState& State, ESpectrePath Path)
{
	using enum ESpectrePathOutlook;
	if (State.CommittedPath == Path) { return { Path, Committed, LOCTEXT("Chosen", "You have chosen this path, and it can't be changed.") }; }
	if (State.CommittedPath != ESpectrePath::None) { return { Path, Closed, LOCTEXT("OtherChosen", "Closed when you chose another path.") }; }
	if (FSpectreStoryRules::CanCommit(State, Path)) { return { Path, Open, LOCTEXT("Ready", "Open. They would have you, if you asked.") }; }

	auto Missing = [&State, Path](ESpectreFaction Faction, const FText& HowTo, const FText& Refused) -> FSpectrePathStanding
	{
		return FSpectreStoryRules::CanInitiate(State, Faction) ? FSpectrePathStanding{ Path, Unprepared, HowTo } : FSpectrePathStanding{ Path, Closed, Refused };
	};
	switch (Path)
	{
	case ESpectrePath::Jedi:
		if (State.HasFlag(SpectreTags::Harrower_SidedWithNira)) { return { Path, Closed, LOCTEXT("JediTovan", "Closed aboard the Harrower, when you stood by Nira against Tovan.") }; }
		if (State.GetFaction(ESpectreFaction::Jedi).bExpelled) { return { Path, Closed, LOCTEXT("JediExpelled", "The Order has expelled you.") }; }
		return Missing(ESpectreFaction::Jedi, LOCTEXT("JediTrials", "You haven't passed the trials yet. The Grandmaster is waiting for you in the Temple."), LOCTEXT("JediNoTrials", "The Council will not offer you the trials."));

	case ESpectrePath::Sith:
		if (State.HasFlag(SpectreTags::Harrower_SidedWithTovan)) { return { Path, Closed, LOCTEXT("SithNira", "Closed aboard the Harrower, when you stood by Tovan against Nira.") }; }
		return Missing(ESpectreFaction::Sith, LOCTEXT("SithDoor", "You haven't gone through Darth Vorun's door yet. There is still a message at the Crossroads."), LOCTEXT("SithShut", "Nobody among the Sith would speak for you."));

	case ESpectrePath::NewOrder:
		return Missing(ESpectreFaction::NewOrder, LOCTEXT("NewOrderPaper", "It needs money, a world and a signature. Jorad Venn is still looking for somebody to ask for them."), LOCTEXT("NewOrderGone", "There will be no New Order without Jorad Venn."));

	case ESpectrePath::Criminal:
		return Missing(ESpectreFaction::GildedFang, LOCTEXT("FangJobs", "Vorga Nesh doesn't know your name yet. She lives below the city, and she has little things that want doing."), LOCTEXT("FangGone", "The Gilded Fang will have nothing to do with you."));

	default:
		return FSpectreStoryRules::CanTakeBountyContracts(State)
			? FSpectrePathStanding{ Path, Unprepared, LOCTEXT("Contracts", "Three contracts on the bounty board at the Crossroads.") }
			: FSpectrePathStanding{ Path, Closed, LOCTEXT("NotAlone", "Only for somebody who escaped alone, joined nobody and brought nobody along.") };
	}
}

FSpectreCommitmentPreview FSpectreCommitment::Preview(const UGameInstance& Game, ESpectrePath Path)
{
	const USpectreStorySubsystem& Story = *Game.GetSubsystem<USpectreStorySubsystem>();
	FSpectreCommitmentPreview Result;
	Result.Path = Path;

	// Try it out on a copy.
	const FSpectreStoryState& Before = Story.GetState();
	FSpectreStoryState After = Before;
	if (!FSpectreStoryRules::Commit(After, Path)) { return Result; }
	for (const FName CompanionId : FSpectreStoryRules::UpdateWillingness(After, Story.GetCast())) { Result.CompanionsWhoRefuse.Add(Story.GetDisplayName(CompanionId)); }

	for (const ESpectrePath Other : GetPaths())
	{
		if (Other != Path && GetStanding(Before, Other).Outlook != ESpectrePathOutlook::Closed) { Result.ClosedPaths.Add(Other); }
	}
	for (const ESpectreFaction Enemy : FSpectreStoryRules::GetEnemies(Path))
	{
		if (!Before.GetFaction(Enemy).bHostile) { Result.Enemies.Add(Enemy); }
	}
	Result.bExpelledFromJedi = After.GetFaction(ESpectreFaction::Jedi).bExpelled && !Before.GetFaction(ESpectreFaction::Jedi).bExpelled;
	const USpectreQuestSubsystem& Quests = *Game.GetSubsystem<USpectreQuestSubsystem>();
	for (const FName QuestId : Quests.GetQuestsEndedBy(After)) { Result.EndedMissions.Add(Quests.FindDefinition(QuestId)->DisplayName); }
	return Result;
}

TArray<FText> FSpectreCommitmentPreview::Describe() const
{
	auto Join = [](const TArray<FText>& Names) { return FText::Join(LOCTEXT("Comma", ", "), Names); };
	TArray<FText> Lines;
	TArray<FText> Names;
	for (const ESpectrePath Closed : ClosedPaths) { Names.Add(FSpectreCommitment::GetName(Closed)); }
	if (!Names.IsEmpty()) { Lines.Add(FText::Format(LOCTEXT("Closes", "Closed for good: {0}."), Join(Names))); }
	if (bExpelledFromJedi) { Lines.Add(LOCTEXT("Expelled", "You will be formally expelled from the Jedi Order.")); }
	Names.Reset();
	for (const ESpectreFaction Enemy : Enemies) { Names.Add(FSpectreCommitment::GetName(Enemy)); }
	if (!Names.IsEmpty()) { Lines.Add(FText::Format(LOCTEXT("Enemies", "Your enemies from now on: {0}."), Join(Names))); }
	if (!CompanionsWhoRefuse.IsEmpty()) { Lines.Add(FText::Format(LOCTEXT("Refuse", "Will not follow you there: {0}."), Join(CompanionsWhoRefuse))); }
	if (!EndedMissions.IsEmpty()) { Lines.Add(FText::Format(LOCTEXT("Ends", "Missions that end here: {0}."), Join(EndedMissions))); }
	return Lines;
}

#undef LOCTEXT_NAMESPACE
