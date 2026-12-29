// Star Wars: The Spectre - the rules that decide which story branches are open.

#include "Story/SpectreStoryRules.h"
#include "Story/SpectreCast.h"
#include "Story/SpectreGameplayTags.h"

namespace
{
	const FName CauseKorribanWar(TEXT("KorribanWar"));
	const FName CauseTempleSiege(TEXT("TempleSiege"));
	const FName CauseHarrower(TEXT("HarrowerConflict"));

	/** What the founding agreement has to settle (GDD 4.5). */
	const FName FoundingTopics[] = { TEXT("Land"), TEXT("Access"), TEXT("Tax"), TEXT("Security"), TEXT("Obligation") };

	template <typename EnumType>
	FString NameOf(EnumType Value)
	{
		return StaticEnum<EnumType>()->GetNameStringByValue(static_cast<int64>(Value));
	}
}

// --- Prologue ---

FSpectreRuleResult FSpectreStoryRules::ResolveInterrogation(FSpectreStoryState& State, bool bTruthfullyGaveResolutePlans)
{
	if (State.EscapeMethod != ESpectreEscapeMethod::None)
	{
		return FSpectreRuleResult::Refuse(TEXT("The player has already escaped."));
	}
	if (State.HasFlag(SpectreTags::Interrogation_Release_Closed))
	{
		return FSpectreRuleResult::Refuse(TEXT("The interrogation release was already lost in this playthrough."));
	}
	if (bTruthfullyGaveResolutePlans)
	{
		if (!State.HasFlag(SpectreTags::Knows_Resolute_Plans))
		{
			return FSpectreRuleResult::Refuse(TEXT("The player never saw the RNS Resolute plans, so cannot reveal them truthfully."));
		}
		SetFlag(State, SpectreTags::Gave_Resolute_Plans_To_Sith);
	}
	else
	{
		SetFlag(State, SpectreTags::Interrogation_Release_Closed);
	}
	return FSpectreRuleResult::Allow();
}

FSpectreRuleResult FSpectreStoryRules::CanEscape(const FSpectreStoryState& State, ESpectreEscapeMethod Method)
{
	if (Method == ESpectreEscapeMethod::None)
	{
		return FSpectreRuleResult::Refuse(TEXT("No escape method was given."));
	}
	if (State.EscapeMethod != ESpectreEscapeMethod::None)
	{
		return FSpectreRuleResult::Refuse(FString::Printf(TEXT("Escape routes are exclusive and the player already used %s."), *NameOf(State.EscapeMethod)));
	}
	if (Method == ESpectreEscapeMethod::Cooperation && !State.HasFlag(SpectreTags::Gave_Resolute_Plans_To_Sith))
	{
		return FSpectreRuleResult::Refuse(TEXT("Vorun only releases a player who truthfully gave him the RNS Resolute plans."));
	}
	return FSpectreRuleResult::Allow();
}

FSpectreRuleResult FSpectreStoryRules::Escape(FSpectreStoryState& State, ESpectreEscapeMethod Method, const FSpectreCastData& Cast)
{
	const FSpectreRuleResult Result = CanEscape(State, Method);
	if (!Result)
	{
		return Result;
	}

	const FName Recruit =
		Method == ESpectreEscapeMethod::JediPrisoner ? SpectreCharacters::Tovan :
		Method == ESpectreEscapeMethod::CriminalPrisoner ? SpectreCharacters::Sella : NAME_None;
	if (!Recruit.IsNone())
	{
		const FSpectreRuleResult Recruited = FSpectreStoryRules::Recruit(State, Recruit, Cast);
		if (!Recruited)
		{
			return Recruited;
		}
	}

	State.EscapeMethod = Method;
	return FSpectreRuleResult::Allow();
}

bool FSpectreStoryRules::AreJediTrialsAvailable(const FSpectreStoryState& State)
{
	const bool bAdmittedLeak = State.HasFlag(SpectreTags::Gave_Resolute_Plans_To_Sith) && State.HasFlag(SpectreTags::Admitted_Resolute_Leak_To_Council);
	return State.EscapeMethod != ESpectreEscapeMethod::None
		&& !bAdmittedLeak
		&& !State.HasFlag(SpectreTags::JediTrials_Completed)
		&& !State.GetFaction(ESpectreFaction::Jedi).bExpelled;
}

bool FSpectreStoryRules::DoesRuskRecognisePlayer(const FSpectreStoryState& State)
{
	return State.EscapeMethod == ESpectreEscapeMethod::RepublicSoldiers;
}

// --- Companions ---

FSpectreRuleResult FSpectreStoryRules::CanRecruit(const FSpectreStoryState& State, FName CharacterId, const FSpectreCastData& Cast)
{
	if (!Cast.IsCompanion(CharacterId))
	{
		return FSpectreRuleResult::Refuse(FString::Printf(TEXT("%s is not a companion in the cast."), *CharacterId.ToString()));
	}
	if (State.CommittedPath == ESpectrePath::BountyHunter)
	{
		return FSpectreRuleResult::Refuse(TEXT("A committed Bounty Hunter cannot recruit companions."));
	}
	if (!State.IsAlive(CharacterId))
	{
		return FSpectreRuleResult::Refuse(FString::Printf(TEXT("%s is dead."), *CharacterId.ToString()));
	}
	if (CharacterId == SpectreCharacters::Kadr)
	{
		return CanConvinceKadr(State);
	}
	return FSpectreRuleResult::Allow();
}

FSpectreRuleResult FSpectreStoryRules::Recruit(FSpectreStoryState& State, FName CharacterId, const FSpectreCastData& Cast)
{
	const FSpectreRuleResult Result = CanRecruit(State, CharacterId, Cast);
	if (Result)
	{
		State.Companions.FindOrAdd(CharacterId).bRecruited = true;
	}
	return Result;
}

FSpectreRuleResult FSpectreStoryRules::SetActiveParty(FSpectreStoryState& State, const TArray<FName>& Party)
{
	if (Party.Num() > MaxActiveParty)
	{
		return FSpectreRuleResult::Refuse(FString::Printf(TEXT("The active party is limited to %d companions."), MaxActiveParty));
	}
	if (State.CommittedPath == ESpectrePath::BountyHunter && !Party.IsEmpty())
	{
		return FSpectreRuleResult::Refuse(TEXT("A committed Bounty Hunter travels alone."));
	}
	TArray<FName> Unique;
	for (const FName Member : Party)
	{
		if (!State.HasCompanion(Member))
		{
			return FSpectreRuleResult::Refuse(FString::Printf(TEXT("%s is not a living, recruited companion."), *Member.ToString()));
		}
		if (!State.FindCompanion(Member)->bWillingToFollow)
		{
			return FSpectreRuleResult::Refuse(FString::Printf(TEXT("%s refuses to follow the player's current path."), *Member.ToString()));
		}
		Unique.AddUnique(Member);
	}
	State.ActiveParty = MoveTemp(Unique);
	return FSpectreRuleResult::Allow();
}

FSpectreRuleResult FSpectreStoryRules::Kill(FSpectreStoryState& State, FName CharacterId, FName Cause)
{
	if (CharacterId.IsNone() || CharacterId == SpectreCharacters::Player)
	{
		return FSpectreRuleResult::Refuse(TEXT("Not a character whose death can be recorded."));
	}
	if (!State.IsAlive(CharacterId))
	{
		return FSpectreRuleResult::Refuse(FString::Printf(TEXT("%s already died (%s)."), *CharacterId.ToString(), *State.GetFateCause(CharacterId).ToString()));
	}
	State.Characters.Add(CharacterId, { ESpectreFate::Dead, Cause });
	State.ActiveParty.Remove(CharacterId);
	State.PendingRevengeTargets.Remove(CharacterId);
	return FSpectreRuleResult::Allow();
}

FSpectreRuleResult FSpectreStoryRules::Spare(FSpectreStoryState& State, FName CharacterId, FName Cause)
{
	if (CharacterId == SpectreCharacters::Veyr)
	{
		return FSpectreRuleResult::Refuse(TEXT("Veyr's fate is decided by ResolveVeyr."));
	}
	if (CharacterId.IsNone() || !State.IsAlive(CharacterId))
	{
		return FSpectreRuleResult::Refuse(FString::Printf(TEXT("%s cannot be spared."), *CharacterId.ToString()));
	}
	State.Characters.Add(CharacterId, { ESpectreFate::Spared, Cause });
	return FSpectreRuleResult::Allow();
}

bool FSpectreStoryRules::IsHarrowerConflictForced(const FSpectreStoryState& State)
{
	return State.ActiveParty.Contains(SpectreCharacters::Tovan) && State.ActiveParty.Contains(SpectreCharacters::Nira);
}

FSpectreRuleResult FSpectreStoryRules::ResolveHarrowerConflict(FSpectreStoryState& State, bool bSideWithTovan)
{
	if (!IsHarrowerConflictForced(State))
	{
		return FSpectreRuleResult::Refuse(TEXT("The confrontation only happens with both Tovan and Nira in the active party."));
	}
	const FSpectreRuleResult Result = Kill(State, bSideWithTovan ? SpectreCharacters::Nira : SpectreCharacters::Tovan, CauseHarrower);
	if (Result)
	{
		SetFlag(State, bSideWithTovan ? SpectreTags::Harrower_SidedWithTovan : SpectreTags::Harrower_SidedWithNira);
	}
	return Result;
}

// --- Initiations ---

FSpectreRuleResult FSpectreStoryRules::CanInitiate(const FSpectreStoryState& State, ESpectreFaction Faction)
{
	if (State.CommittedPath != ESpectrePath::None)
	{
		return FSpectreRuleResult::Refuse(FString::Printf(TEXT("The player is permanently committed to %s."), *NameOf(State.CommittedPath)));
	}
	const FSpectreFactionStanding& Standing = State.GetFaction(Faction);
	if (Standing.bInitiated)
	{
		return FSpectreRuleResult::Refuse(FString::Printf(TEXT("The %s initiation is already complete."), *NameOf(Faction)));
	}
	if (Standing.bExpelled || Standing.bHostile)
	{
		return FSpectreRuleResult::Refuse(FString::Printf(TEXT("%s will have nothing to do with the player."), *NameOf(Faction)));
	}

	switch (Faction)
	{
	case ESpectreFaction::Jedi:
		return AreJediTrialsAvailable(State) || State.HasFlag(SpectreTags::JediTrials_Completed)
			? FSpectreRuleResult::Allow()
			: FSpectreRuleResult::Refuse(TEXT("The Council does not offer the player the trials."));

	case ESpectreFaction::Sith:
		return State.IsAlive(SpectreCharacters::Vorun)
			? FSpectreRuleResult::Allow()
			: FSpectreRuleResult::Refuse(TEXT("Vorun is dead, and nobody else would sponsor the player."));

	case ESpectreFaction::NewOrder:
		return State.IsAlive(SpectreCharacters::Jorad)
			? FSpectreRuleResult::Allow()
			: FSpectreRuleResult::Refuse(TEXT("Jorad Venn is dead, and the New Order with him."));

	case ESpectreFaction::GildedFang:
		return State.IsAlive(SpectreCharacters::Vorga)
			? FSpectreRuleResult::Allow()
			: FSpectreRuleResult::Refuse(TEXT("Vorga Nesh is dead."));

	case ESpectreFaction::RepublicStrategicCommand:
		return FSpectreRuleResult::Refuse(TEXT("Republic Strategic Command affiliates people; it does not initiate them."));

	default:
		return FSpectreRuleResult::Refuse(TEXT("No faction was given."));
	}
}

FSpectreRuleResult FSpectreStoryRules::Initiate(FSpectreStoryState& State, ESpectreFaction Faction)
{
	const FSpectreRuleResult Result = CanInitiate(State, Faction);
	if (!Result)
	{
		return Result;
	}
	if (Faction == ESpectreFaction::Jedi && !State.HasFlag(SpectreTags::JediTrials_Completed))
	{
		return FSpectreRuleResult::Refuse(TEXT("The Jedi trials are not complete."));
	}
	if (Faction == ESpectreFaction::NewOrder)
	{
		if (State.NewOrder.BaseWorld == ESpectreBaseWorld::None)
		{
			return FSpectreRuleResult::Refuse(TEXT("The New Order has no founding world yet."));
		}
		if (const TArray<FName> Open = GetOpenFoundingTopics(State); !Open.IsEmpty())
		{
			return FSpectreRuleResult::Refuse(FString::Printf(TEXT("The founding agreement does not settle %s yet."), *Open[0].ToString()));
		}
	}
	State.Factions.FindOrAdd(Faction).bInitiated = true;
	return FSpectreRuleResult::Allow();
}

FSpectreRuleResult FSpectreStoryRules::Affiliate(FSpectreStoryState& State, ESpectreFaction Faction)
{
	if (Faction == ESpectreFaction::None)
	{
		return FSpectreRuleResult::Refuse(TEXT("No faction was given."));
	}
	if (State.CommittedPath == ESpectrePath::BountyHunter)
	{
		return FSpectreRuleResult::Refuse(TEXT("A committed Bounty Hunter belongs to nobody."));
	}
	if (State.GetFaction(Faction).bHostile)
	{
		return FSpectreRuleResult::Refuse(FString::Printf(TEXT("%s is hostile to the player."), *NameOf(Faction)));
	}
	State.Factions.FindOrAdd(Faction).bAffiliated = true;
	return FSpectreRuleResult::Allow();
}

FSpectreRuleResult FSpectreStoryRules::CompleteJediTrials(FSpectreStoryState& State)
{
	if (!AreJediTrialsAvailable(State))
	{
		return FSpectreRuleResult::Refuse(TEXT("The Jedi trials are not open to the player."));
	}
	if (const FSpectreRuleResult Result = CanInitiate(State, ESpectreFaction::Jedi); !Result)
	{
		return Result;
	}
	SetFlag(State, SpectreTags::JediTrials_Completed);
	return Initiate(State, ESpectreFaction::Jedi);
}

FSpectreRuleResult FSpectreStoryRules::ChooseBaseWorld(FSpectreStoryState& State, ESpectreBaseWorld World)
{
	if (World == ESpectreBaseWorld::None)
	{
		return FSpectreRuleResult::Refuse(TEXT("No world was given."));
	}
	if (State.IsInitiated(ESpectreFaction::NewOrder))
	{
		return FSpectreRuleResult::Refuse(TEXT("The founding agreement is signed."));
	}
	if (State.NewOrder.BaseWorld != World)
	{
		// What one senator granted does not bind another.
		State.NewOrder.BaseWorld = World;
		State.NewOrder.NegotiatedTerms.RemoveAll([](FName Term)
		{
			FString Topic;
			return Term.ToString().Split(TEXT("."), &Topic, nullptr) && MakeArrayView(FoundingTopics).Contains(FName(Topic));
		});
	}
	return FSpectreRuleResult::Allow();
}

FSpectreRuleResult FSpectreStoryRules::SetNewOrderTerm(FSpectreStoryState& State, FName Topic, FName Answer)
{
	if (Topic.IsNone() || Answer.IsNone())
	{
		return FSpectreRuleResult::Refuse(TEXT("A term needs a topic and an answer."));
	}
	if (State.IsInitiated(ESpectreFaction::NewOrder))
	{
		return FSpectreRuleResult::Refuse(TEXT("The founding agreement is signed."));
	}
	const FString Prefix = Topic.ToString() + TEXT(".");
	State.NewOrder.NegotiatedTerms.RemoveAll([&Prefix](FName Term) { return Term.ToString().StartsWith(Prefix); });
	State.NewOrder.NegotiatedTerms.Add(FName(Prefix + Answer.ToString()));
	return FSpectreRuleResult::Allow();
}

TArray<FName> FSpectreStoryRules::GetOpenFoundingTopics(const FSpectreStoryState& State)
{
	TArray<FName> Open;
	for (const FName Topic : FoundingTopics)
	{
		const FString Prefix = Topic.ToString() + TEXT(".");
		if (!State.NewOrder.NegotiatedTerms.ContainsByPredicate([&Prefix](FName Term) { return Term.ToString().StartsWith(Prefix); }))
		{
			Open.Add(Topic);
		}
	}
	return Open;
}

bool FSpectreStoryRules::HasSenateIntroduction(const FSpectreStoryState& State)
{
	if (State.CommittedPath == ESpectrePath::BountyHunter)
	{
		return true;
	}
	for (const TPair<ESpectreFaction, FSpectreFactionStanding>& Pair : State.Factions)
	{
		if (Pair.Value.bInitiated || Pair.Value.bAffiliated)
		{
			return true;
		}
	}
	return false;
}

// --- Investigation ---

FSpectreRuleResult FSpectreStoryRules::CanHandInEvidence(const FSpectreStoryState& State)
{
	if (!State.HasFlag(SpectreTags::CorruptionEvidence_Acquired))
	{
		return FSpectreRuleResult::Refuse(TEXT("The player has no corruption evidence yet."));
	}
	if (State.EvidenceRecipient != ESpectreEvidenceRecipient::None)
	{
		return FSpectreRuleResult::Refuse(FString::Printf(TEXT("The evidence already went to %s."), *NameOf(State.EvidenceRecipient)));
	}
	return FSpectreRuleResult::Allow();
}

FSpectreRuleResult FSpectreStoryRules::HandInEvidence(FSpectreStoryState& State, ESpectreEvidenceRecipient Recipient)
{
	if (Recipient == ESpectreEvidenceRecipient::None)
	{
		return FSpectreRuleResult::Refuse(TEXT("No recipient was given."));
	}
	const FSpectreRuleResult Result = CanHandInEvidence(State);
	if (Result) { State.EvidenceRecipient = Recipient; }
	return Result;
}

FSpectreRuleResult FSpectreStoryRules::CanConvinceKadr(const FSpectreStoryState& State)
{
	if (State.CommittedPath == ESpectrePath::BountyHunter)
	{
		return FSpectreRuleResult::Refuse(TEXT("A committed Bounty Hunter cannot recruit companions."));
	}
	if (State.GetFate(SpectreCharacters::Kadr) != ESpectreFate::Spared)
	{
		return FSpectreRuleResult::Refuse(TEXT("Kadr must be defeated and spared first."));
	}
	if (!State.HasFlag(SpectreTags::CorruptionEvidence_Acquired))
	{
		return FSpectreRuleResult::Refuse(TEXT("There is no evidence to show Kadr."));
	}
	// The Senate is not one of the four organisations, so handing findings to it leaves Kadr's route open (GDD 8.2).
	if (State.EvidenceRecipient != ESpectreEvidenceRecipient::None && State.EvidenceRecipient != ESpectreEvidenceRecipient::RepublicSenate)
	{
		return FSpectreRuleResult::Refuse(FString::Printf(TEXT("The findings were handed to %s."), *NameOf(State.EvidenceRecipient)));
	}
	return FSpectreRuleResult::Allow();
}

// --- Commitment ---

FSpectreRuleResult FSpectreStoryRules::CanTakeBountyContracts(const FSpectreStoryState& State)
{
	if (State.EscapeMethod != ESpectreEscapeMethod::Solo)
	{
		return FSpectreRuleResult::Refuse(TEXT("The bounty route needs a solo escape from the Keizar-Volvec."));
	}
	for (const TPair<ESpectreFaction, FSpectreFactionStanding>& Pair : State.Factions)
	{
		if (Pair.Value.bInitiated || Pair.Value.bAffiliated)
		{
			return FSpectreRuleResult::Refuse(FString::Printf(TEXT("The player already belongs to %s."), *NameOf(Pair.Key)));
		}
	}
	if (State.HasEverRecruited())
	{
		return FSpectreRuleResult::Refuse(TEXT("The player has recruited a companion."));
	}
	return FSpectreRuleResult::Allow();
}

FSpectreRuleResult FSpectreStoryRules::CanCommit(const FSpectreStoryState& State, ESpectrePath Path)
{
	if (State.CommittedPath != ESpectrePath::None)
	{
		return FSpectreRuleResult::Refuse(FString::Printf(TEXT("The player is permanently committed to %s."), *NameOf(State.CommittedPath)));
	}

	auto RequireInitiation = [&State](ESpectreFaction Faction)
	{
		return State.IsInitiated(Faction)
			? FSpectreRuleResult::Allow()
			: FSpectreRuleResult::Refuse(FString::Printf(TEXT("The %s initiation is not complete."), *NameOf(Faction)));
	};

	switch (Path)
	{
	case ESpectrePath::Jedi:
		if (State.HasFlag(SpectreTags::Harrower_SidedWithNira))
		{
			return FSpectreRuleResult::Refuse(TEXT("Siding with Nira against Tovan closed the Jedi path."));
		}
		if (State.GetFaction(ESpectreFaction::Jedi).bExpelled)
		{
			return FSpectreRuleResult::Refuse(TEXT("The player was expelled from the Jedi Order."));
		}
		return RequireInitiation(ESpectreFaction::Jedi);

	case ESpectrePath::Sith:
		if (State.HasFlag(SpectreTags::Harrower_SidedWithTovan))
		{
			return FSpectreRuleResult::Refuse(TEXT("Siding with Tovan against Nira closed the Sith path."));
		}
		return RequireInitiation(ESpectreFaction::Sith);

	case ESpectrePath::NewOrder:
		if (State.NewOrder.BaseWorld == ESpectreBaseWorld::None)
		{
			return FSpectreRuleResult::Refuse(TEXT("The New Order has no founding world yet."));
		}
		return RequireInitiation(ESpectreFaction::NewOrder);

	case ESpectrePath::Criminal:
		return RequireInitiation(ESpectreFaction::GildedFang);

	case ESpectrePath::BountyHunter:
		if (!State.HasFlag(SpectreTags::BountyHunter_ThreeContractsComplete))
		{
			return FSpectreRuleResult::Refuse(TEXT("The three early bounty contracts are not complete."));
		}
		return CanTakeBountyContracts(State);

	default:
		return FSpectreRuleResult::Refuse(TEXT("No path was given."));
	}
}

TArray<ESpectreFaction> FSpectreStoryRules::GetEnemies(ESpectrePath Path)
{
	switch (Path)
	{
	case ESpectrePath::Jedi:		return { ESpectreFaction::Sith };
	case ESpectrePath::Sith:		return { ESpectreFaction::Jedi, ESpectreFaction::RepublicStrategicCommand };
	// Neither side of the war forgives a third one.
	case ESpectrePath::NewOrder:	return { ESpectreFaction::Jedi, ESpectreFaction::Sith };
	case ESpectrePath::Criminal:	return { ESpectreFaction::Jedi };
	default:						return {};
	}
}

FSpectreRuleResult FSpectreStoryRules::Commit(FSpectreStoryState& State, ESpectrePath Path)
{
	const FSpectreRuleResult Result = CanCommit(State, Path);
	if (!Result)
	{
		return Result;
	}
	State.CommittedPath = Path;
	if (Path == ESpectrePath::Sith || Path == ESpectrePath::NewOrder || Path == ESpectrePath::Criminal)
	{
		ExpelFromJedi(State);
	}
	for (const ESpectreFaction Enemy : GetEnemies(Path)) { State.Factions.FindOrAdd(Enemy).bHostile = true; }
	return Result;
}

FSpectreRuleResult FSpectreStoryRules::Expel(FSpectreStoryState& State, ESpectreFaction Faction)
{
	if (Faction == ESpectreFaction::None)
	{
		return FSpectreRuleResult::Refuse(TEXT("No organisation was given."));
	}
	if (State.GetFaction(Faction).bExpelled)
	{
		return FSpectreRuleResult::Refuse(FString::Printf(TEXT("The player was already expelled from %s."), *NameOf(Faction)));
	}
	const bool bPadawan = Faction == ESpectreFaction::Jedi;
	if (!bPadawan && !State.IsInitiated(Faction) && !State.GetFaction(Faction).bAffiliated)
	{
		return FSpectreRuleResult::Refuse(FString::Printf(TEXT("The player never belonged to %s."), *NameOf(Faction)));
	}
	State.Factions.FindOrAdd(Faction).bExpelled = true;
	State.Factions.FindOrAdd(Faction).bHostile = true;
	return FSpectreRuleResult::Allow();
}

TArray<FName> FSpectreStoryRules::UpdateWillingness(FSpectreStoryState& State, const FSpectreCastData& Cast)
{
	TArray<FName> Refusing;
	if (State.CommittedPath == ESpectrePath::None) { return Refusing; }
	for (TPair<FName, FSpectreCompanionState>& Pair : State.Companions)
	{
		const FSpectreCastMember* Member = Cast.Find(Pair.Key);
		const bool bRefuses = Member && Member->RefusesPaths.Contains(State.CommittedPath) && Pair.Value.Loyalty < FollowsAnywhere;
		Pair.Value.bWillingToFollow = !bRefuses;
		if (bRefuses)
		{
			State.ActiveParty.Remove(Pair.Key);
			if (State.HasCompanion(Pair.Key)) { Refusing.Add(Pair.Key); }
		}
	}
	return Refusing;
}

void FSpectreStoryRules::ExpelFromJedi(FSpectreStoryState& State)
{
	// Initiation stays true: it is history, and later dialogue refers to it (GDD 8.3).
	if (State.IsInitiated(ESpectreFaction::Jedi))
	{
		State.Factions.FindOrAdd(ESpectreFaction::Jedi).bExpelled = true;
	}
}

// --- Jedi / Senator split ---

FSpectreRuleResult FSpectreStoryRules::CanJoinSenateAlliance(const FSpectreStoryState& State)
{
	if (State.HasFlag(SpectreTags::SenateAlliance_Active))
	{
		return FSpectreRuleResult::Refuse(TEXT("The player is already part of the alliance."));
	}
	if (!State.HasFlag(SpectreTags::SenateAlliance_Eligible))
	{
		return FSpectreRuleResult::Refuse(TEXT("The player never won Elira Thorne's trust."));
	}
	if (State.CommittedPath != ESpectrePath::None && State.CommittedPath != ESpectrePath::Jedi)
	{
		return FSpectreRuleResult::Refuse(TEXT("The Senate alliance belongs to the Jedi path."));
	}
	if (!State.HasFlag(SpectreTags::SenateCorruption_Resolved))
	{
		return FSpectreRuleResult::Refuse(TEXT("The Senate corruption investigation is not complete."));
	}
	if (State.EvidenceRecipient != ESpectreEvidenceRecipient::RepublicSenate)
	{
		return FSpectreRuleResult::Refuse(TEXT("The evidence was not shared with the Senate."));
	}
	if (State.HasFlag(SpectreTags::KorribanCampaign_Completed))
	{
		return FSpectreRuleResult::Refuse(TEXT("Rhyne's fate on Korriban is already decided."));
	}
	return FSpectreRuleResult::Allow();
}

FSpectreRuleResult FSpectreStoryRules::ActivateSenateAlliance(FSpectreStoryState& State)
{
	const FSpectreRuleResult Result = CanJoinSenateAlliance(State);
	if (Result) { SetFlag(State, SpectreTags::SenateAlliance_Active); }
	return Result;
}

FSpectreRuleResult FSpectreStoryRules::ResolveKorribanCampaign(FSpectreStoryState& State)
{
	if (State.CommittedPath != ESpectrePath::Jedi)
	{
		return FSpectreRuleResult::Refuse(TEXT("Only the Jedi path attacks Korriban."));
	}
	if (State.HasFlag(SpectreTags::KorribanCampaign_Completed))
	{
		return FSpectreRuleResult::Refuse(TEXT("The Korriban campaign is already over."));
	}
	if (!State.HasFlag(SpectreTags::SenateAlliance_Active))
	{
		const FSpectreRuleResult Killed = Kill(State, SpectreCharacters::Rhyne, CauseKorribanWar);
		if (!Killed)
		{
			return Killed;
		}
	}
	SetFlag(State, SpectreTags::KorribanCampaign_Completed);
	return FSpectreRuleResult::Allow();
}

FSpectreRuleResult FSpectreStoryRules::ResolveTempleSiege(FSpectreStoryState& State)
{
	if (State.CommittedPath != ESpectrePath::Jedi || !State.HasFlag(SpectreTags::SenateAlliance_Active))
	{
		return FSpectreRuleResult::Refuse(TEXT("The Temple siege needs the Jedi path and an active Senate alliance."));
	}
	if (!State.HasFlag(SpectreTags::KorribanCampaign_Completed))
	{
		return FSpectreRuleResult::Refuse(TEXT("The siege follows the Korriban campaign."));
	}
	const FSpectreRuleResult Killed = Kill(State, SpectreCharacters::Rhyne, CauseTempleSiege);
	if (Killed)
	{
		SetFlag(State, SpectreTags::TempleSiege_Completed);
	}
	return Killed;
}

// --- Finale ---

bool FSpectreStoryRules::CanSpareVeyr(const FSpectreStoryState& State)
{
	return State.CommittedPath != ESpectrePath::BountyHunter && State.IsAlive(SpectreCharacters::Veyr);
}

FSpectreRuleResult FSpectreStoryRules::ResolveVeyr(FSpectreStoryState& State, bool bSpare, const FSpectreCastData& Cast, FName& OutExecutioner)
{
	OutExecutioner = NAME_None;
	if (bSpare && !CanSpareVeyr(State))
	{
		return FSpectreRuleResult::Refuse(TEXT("A Bounty Hunter must kill Veyr personally."));
	}

	FName Executioner = SpectreCharacters::Player;
	if (bSpare)
	{
		// Highest loyalty among those who morally oppose him, then highest loyalty overall, then Senya.
		Executioner = NAME_None;
		int32 BestLoyalty = 0;
		bool bBestOpposes = false;
		for (const TPair<FName, FSpectreCompanionState>& Pair : State.Companions)
		{
			if (!State.HasCompanion(Pair.Key))
			{
				continue;
			}
			const FSpectreCastMember* Member = Cast.Find(Pair.Key);
			const bool bOpposes = Member && Member->bMorallyOpposesVeyr;
			const bool bBetter = Executioner.IsNone()
				|| (bOpposes && !bBestOpposes)
				|| (bOpposes == bBestOpposes && Pair.Value.Loyalty > BestLoyalty);
			if (bBetter)
			{
				Executioner = Pair.Key;
				BestLoyalty = Pair.Value.Loyalty;
				bBestOpposes = bOpposes;
			}
		}
		if (Executioner.IsNone())
		{
			Executioner = SpectreCharacters::Senya;
		}
	}

	const FSpectreRuleResult Killed = Kill(State, SpectreCharacters::Veyr, FName(TEXT("DathomirFinale")));
	if (Killed)
	{
		SetFlag(State, bSpare ? SpectreTags::VarnakVeyr_KilledByCompanion : SpectreTags::VarnakVeyr_KilledByPlayer);
		OutExecutioner = Executioner;
		State.VeyrKiller = Executioner;
	}
	return Killed;
}

ESpectreEnding FSpectreStoryRules::DetermineEnding(const FSpectreStoryState& State)
{
	if (!State.HasFlag(SpectreTags::Dathomir_FinaleSurvived) || State.IsAlive(SpectreCharacters::Veyr))
	{
		return ESpectreEnding::None;
	}

	switch (State.CommittedPath)
	{
	case ESpectrePath::Jedi:
		if (State.HasFlag(SpectreTags::TempleSiege_Completed) && State.GetFateCause(SpectreCharacters::Rhyne) == CauseTempleSiege)
		{
			return ESpectreEnding::SenatorOfDathomir;
		}
		return State.GetFateCause(SpectreCharacters::Rhyne) == CauseKorribanWar ? ESpectreEnding::JediGrandmaster : ESpectreEnding::None;

	case ESpectrePath::Sith:
		return State.IsAlive(SpectreCharacters::Malivar) ? ESpectreEnding::None : ESpectreEnding::SithEmperor;

	case ESpectrePath::NewOrder:
		return State.HasFlag(SpectreTags::NewOrder_BaseDefended) ? ESpectreEnding::FounderOfTheNewOrder : ESpectreEnding::None;

	case ESpectrePath::Criminal:
		return State.IsAlive(SpectreCharacters::Vorga) ? ESpectreEnding::None : ESpectreEnding::CriminalBoss;

	case ESpectrePath::BountyHunter:
	{
		const bool bRevengeDone = State.HasFlag(SpectreTags::BountyHunter_RevengeComplete) && State.PendingRevengeTargets.IsEmpty();
		return bRevengeDone && State.HasFlag(SpectreTags::VarnakVeyr_KilledByPlayer) ? ESpectreEnding::BountyHunter : ESpectreEnding::None;
	}

	default:
		return ESpectreEnding::None;
	}
}

bool FSpectreStoryRules::IsLoneSpectreVariant(const FSpectreStoryState& State)
{
	return State.CommittedPath == ESpectrePath::BountyHunter
		&& State.HasFlag(SpectreTags::BountyHunter_AlternativeRoute)
		&& State.HasFlag(SpectreTags::Spectre_PlayerOwned)
		&& State.HasFlag(SpectreTags::NoLooseEnds_Completed)
		&& !State.IsAlive(SpectreCharacters::Axiom)
		&& !State.IsAlive(SpectreCharacters::Jinx);
}

// --- Economy ---

FSpectreRuleResult FSpectreStoryRules::SpendCredits(FSpectreStoryState& State, int32 Amount)
{
	if (Amount < 0 || Amount > State.Credits)
	{
		return FSpectreRuleResult::Refuse(TEXT("Not enough personal credits."));
	}
	State.Credits -= Amount;
	return FSpectreRuleResult::Allow();
}

FSpectreRuleResult FSpectreStoryRules::SpendNewOrderFund(FSpectreStoryState& State, int32 Amount)
{
	if (Amount < 0 || Amount > State.NewOrder.Fund)
	{
		return FSpectreRuleResult::Refuse(TEXT("Not enough in the New Order fund."));
	}
	State.NewOrder.Fund -= Amount;
	return FSpectreRuleResult::Allow();
}

// --- Integrity ---

TArray<FString> FSpectreStoryRules::ValidateAndRepair(FSpectreStoryState& State)
{
	TArray<FString> Issues;

	// Nobody dead or unrecruited may stand in the party.
	for (int32 Index = State.ActiveParty.Num() - 1; Index >= 0; --Index)
	{
		if (!State.HasCompanion(State.ActiveParty[Index]) || Index >= MaxActiveParty)
		{
			Issues.Add(FString::Printf(TEXT("Removed %s from the active party."), *State.ActiveParty[Index].ToString()));
			State.ActiveParty.RemoveAt(Index);
		}
	}

	// GDD 6.4 / 10.5: companions carried into the Bounty Hunter route must be resolved by a revenge mission, not deleted.
	if (State.CommittedPath == ESpectrePath::BountyHunter)
	{
		if (!State.ActiveParty.IsEmpty())
		{
			Issues.Add(TEXT("Emptied the active party of a committed Bounty Hunter."));
			State.ActiveParty.Reset();
		}
		for (const TPair<FName, FSpectreCompanionState>& Pair : State.Companions)
		{
			if (State.HasCompanion(Pair.Key) && !State.PendingRevengeTargets.Contains(Pair.Key))
			{
				Issues.Add(FString::Printf(TEXT("Queued a revenge mission for %s."), *Pair.Key.ToString()));
				State.PendingRevengeTargets.Add(Pair.Key);
			}
		}
	}

	const bool bLeftTheJedi = State.CommittedPath == ESpectrePath::Sith || State.CommittedPath == ESpectrePath::NewOrder || State.CommittedPath == ESpectrePath::Criminal;
	if (bLeftTheJedi && State.IsInitiated(ESpectreFaction::Jedi) && !State.GetFaction(ESpectreFaction::Jedi).bExpelled)
	{
		Issues.Add(TEXT("Restored the Jedi expulsion that the committed path requires."));
		ExpelFromJedi(State);
	}

	for (const ESpectreFaction Enemy : GetEnemies(State.CommittedPath))
	{
		if (!State.GetFaction(Enemy).bHostile)
		{
			Issues.Add(FString::Printf(TEXT("Made %s an enemy, as the committed path requires."), *NameOf(Enemy)));
			State.Factions.FindOrAdd(Enemy).bHostile = true;
		}
	}

	// The findings cannot have gone anywhere before they existed.
	if (State.EvidenceRecipient != ESpectreEvidenceRecipient::None && !State.HasFlag(SpectreTags::CorruptionEvidence_Acquired))
	{
		Issues.Add(TEXT("Took back evidence that was never found."));
		State.EvidenceRecipient = ESpectreEvidenceRecipient::None;
	}

	// The alliance and the campaign belong to the Jedi path. Before the commitment the alliance may already have been made.
	if (State.HasFlag(SpectreTags::SenateAlliance_Active) && State.CommittedPath != ESpectrePath::None && State.CommittedPath != ESpectrePath::Jedi)
	{
		Issues.Add(TEXT("Ended a Senate alliance that the committed path does not have."));
		State.Flags.RemoveTag(SpectreTags::SenateAlliance_Active);
	}
	if (State.HasFlag(SpectreTags::KorribanCampaign_Completed) && State.CommittedPath != ESpectrePath::Jedi)
	{
		Issues.Add(TEXT("Removed a Korriban campaign that only the Jedi path has."));
		State.Flags.RemoveTag(SpectreTags::KorribanCampaign_Completed);
	}

	if (State.HasFlag(SpectreTags::Harrower_SidedWithTovan) && State.HasFlag(SpectreTags::Harrower_SidedWithNira))
	{
		// Whoever is dead tells us which side was really taken.
		const FGameplayTag Wrong = State.IsAlive(SpectreCharacters::Tovan) ? SpectreTags::Harrower_SidedWithNira : SpectreTags::Harrower_SidedWithTovan;
		Issues.Add(FString::Printf(TEXT("Removed the contradictory flag %s."), *Wrong.ToString()));
		State.Flags.RemoveTag(Wrong);
	}

	return Issues;
}
