// Star Wars: The Spectre - the branch matrix of GDD 20, as far as it is decided by story state.

#include "Tests/SpectreTestGame.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Story/SpectreGameplayTags.h"
#include "Story/SpectreStoryRules.h"

using Rules = FSpectreStoryRules;
namespace
{
	const FName Mira(TEXT("Mira"));
	const FName Brakk(TEXT("Brakk"));

	FSpectreCastData MakeCast()
	{
		FSpectreCastData Cast;
		auto Add = [&Cast](FName Id, bool bCompanion, bool bOpposesVeyr)
		{
			FSpectreCastMember& Member = Cast.Members.AddDefaulted_GetRef();
			Member.CharacterId = Id;
			Member.bCompanion = bCompanion;
			Member.bMorallyOpposesVeyr = bOpposesVeyr;
		};
		Add(SpectreCharacters::Tovan, true, true);
		Add(SpectreCharacters::Nira, true, false);
		Add(SpectreCharacters::Sella, true, true);
		Add(SpectreCharacters::Kadr, true, true);
		Add(Mira, true, true);
		Add(Brakk, true, true);
		Add(SpectreCharacters::Talia, false, false);
		return Cast;
	}
	const FSpectreCastData TestCast = MakeCast();

	FSpectreStoryState Captured()
	{
		FSpectreStoryState State;
		State.Flags.AddTag(SpectreTags::Knows_Resolute_Plans);
		return State;
	}

	FSpectreStoryState Escaped(ESpectreEscapeMethod Method)
	{
		FSpectreStoryState State = Captured();
		if (Method == ESpectreEscapeMethod::Cooperation)
		{
			Rules::ResolveInterrogation(State, true);
		}
		Rules::Escape(State, Method, TestCast);
		return State;
	}

	FSpectreStoryState Committed(ESpectrePath Path)
	{
		FSpectreStoryState State = Escaped(ESpectreEscapeMethod::Solo);
		switch (Path)
		{
		case ESpectrePath::Jedi: State.Factions.FindOrAdd(ESpectreFaction::Jedi).bInitiated = true; break;
		case ESpectrePath::Sith: State.Factions.FindOrAdd(ESpectreFaction::Sith).bInitiated = true; break;
		case ESpectrePath::Criminal: State.Factions.FindOrAdd(ESpectreFaction::GildedFang).bInitiated = true; break;
		case ESpectrePath::BountyHunter: State.Flags.AddTag(SpectreTags::BountyHunter_ThreeContractsComplete); break;
		case ESpectrePath::NewOrder:
			State.Factions.FindOrAdd(ESpectreFaction::NewOrder).bInitiated = true;
			State.NewOrder.BaseWorld = ESpectreBaseWorld::Ryloth;
			break;
		default: break;
		}
		Rules::Commit(State, Path);
		return State;
	}

	void SurviveFinale(FSpectreStoryState& State, bool bSpare)
	{
		FName Executioner;
		Rules::ResolveVeyr(State, bSpare, TestCast, Executioner);
		State.Flags.AddTag(SpectreTags::Dathomir_FinaleSurvived);
	}

	/** Everything Elira Thorne's alliance asks for. */
	void EarnSenateAlliance(FSpectreStoryState& State)
	{
		State.Flags.AddTag(SpectreTags::SenateAlliance_Eligible);
		State.Flags.AddTag(SpectreTags::CorruptionEvidence_Acquired);
		State.Flags.AddTag(SpectreTags::SenateCorruption_Resolved);
		Rules::HandInEvidence(State, ESpectreEvidenceRecipient::RepublicSenate);
	}
}

// --- Prologue ---

SPECTRE_TEST(FSpectreInterrogationTest, "Rules.Interrogation")
bool FSpectreInterrogationTest::RunTest(const FString&)
{
	FSpectreStoryState Truthful = Captured();
	TestTrue("The truth is accepted", Rules::ResolveInterrogation(Truthful, true).bAllowed);
	TestTrue("The truth grants release", Rules::CanEscape(Truthful, ESpectreEscapeMethod::Cooperation).bAllowed);

	FSpectreStoryState Liar = Captured();
	Rules::ResolveInterrogation(Liar, false);
	TestFalse("A lie does not grant release", Rules::CanEscape(Liar, ESpectreEscapeMethod::Cooperation).bAllowed);
	TestFalse("The truth cannot be offered later", Rules::ResolveInterrogation(Liar, true).bAllowed);
	TestFalse("A refused rule changes nothing", Liar.HasFlag(SpectreTags::Gave_Resolute_Plans_To_Sith));
	TestTrue("Other routes stay open", Rules::CanEscape(Liar, ESpectreEscapeMethod::Solo).bAllowed);

	FSpectreStoryState Ignorant;
	TestFalse("Nobody can truthfully reveal plans they never saw", Rules::ResolveInterrogation(Ignorant, true).bAllowed);
	return true;
}

SPECTRE_TEST(FSpectreTrialsTest, "Rules.JediTrials")
bool FSpectreTrialsTest::RunTest(const FString&)
{
	FSpectreStoryState Leaker = Escaped(ESpectreEscapeMethod::Cooperation);
	TestTrue("Hiding the leak from the Council keeps the trials", Rules::AreJediTrialsAvailable(Leaker));
	Leaker.Flags.AddTag(SpectreTags::Admitted_Resolute_Leak_To_Council);
	TestFalse("Admitting the leak blocks the trials", Rules::AreJediTrialsAvailable(Leaker));

	const FSpectreStoryState Loyal = Escaped(ESpectreEscapeMethod::Solo);
	TestTrue("Someone who leaked nothing can take the trials", Rules::AreJediTrialsAvailable(Loyal));
	TestFalse("There are no trials before the escape", Rules::AreJediTrialsAvailable(Captured()));
	return true;
}

SPECTRE_TEST(FSpectreEscapeTest, "Rules.EscapeRoutes")
bool FSpectreEscapeTest::RunTest(const FString&)
{
	const FSpectreStoryState Solo = Escaped(ESpectreEscapeMethod::Solo);
	TestTrue("A solo escape opens the bounty route", Rules::CanTakeBountyContracts(Solo).bAllowed);
	TestFalse("A solo escape recruits nobody", Solo.HasEverRecruited());

	const FSpectreStoryState WithSella = Escaped(ESpectreEscapeMethod::CriminalPrisoner);
	TestTrue("Sella joins automatically", WithSella.HasCompanion(SpectreCharacters::Sella));
	TestFalse("Escaping with Sella closes the bounty route", Rules::CanTakeBountyContracts(WithSella).bAllowed);

	const FSpectreStoryState WithTovan = Escaped(ESpectreEscapeMethod::JediPrisoner);
	TestTrue("Tovan joins automatically", WithTovan.HasCompanion(SpectreCharacters::Tovan));
	TestFalse("Rusk does not know a player who saved no soldiers", Rules::DoesRuskRecognisePlayer(WithTovan));

	const FSpectreStoryState WithSoldiers = Escaped(ESpectreEscapeMethod::RepublicSoldiers);
	TestTrue("Rusk recognises the soldiers' rescuer", Rules::DoesRuskRecognisePlayer(WithSoldiers));

	FSpectreStoryState Twice = Solo;
	TestFalse("Routes are mutually exclusive", Rules::Escape(Twice, ESpectreEscapeMethod::JediPrisoner, TestCast).bAllowed);
	TestFalse("A refused route recruits nobody", Twice.HasCompanion(SpectreCharacters::Tovan));
	return true;
}

// --- Commitment ---

SPECTRE_TEST(FSpectreInitiationTest, "Rules.MultipleInitiations")
bool FSpectreInitiationTest::RunTest(const FString&)
{
	FSpectreStoryState State = Escaped(ESpectreEscapeMethod::Solo);
	State.Factions.FindOrAdd(ESpectreFaction::Jedi).bInitiated = true;
	State.Factions.FindOrAdd(ESpectreFaction::NewOrder).bInitiated = true;
	State.NewOrder.BaseWorld = ESpectreBaseWorld::Bothawui;

	TestTrue("Initiations do not commit the player", State.CommittedPath == ESpectrePath::None);
	TestTrue("Jedi is open", Rules::CanCommit(State, ESpectrePath::Jedi).bAllowed);
	TestTrue("New Order is open", Rules::CanCommit(State, ESpectrePath::NewOrder).bAllowed);
	TestFalse("Sith needs its own initiation", Rules::CanCommit(State, ESpectrePath::Sith).bAllowed);

	TestTrue("The player commits", Rules::Commit(State, ESpectrePath::NewOrder).bAllowed);
	TestFalse("Commitment is permanent", Rules::Commit(State, ESpectrePath::Jedi).bAllowed);
	TestTrue("The committed path is kept", State.CommittedPath == ESpectrePath::NewOrder);
	TestTrue("Leaving the Jedi means expulsion", State.GetFaction(ESpectreFaction::Jedi).bExpelled);
	TestTrue("Their initiation is still remembered", State.IsInitiated(ESpectreFaction::Jedi));
	return true;
}

SPECTRE_TEST(FSpectreHarrowerTest, "Rules.HarrowerConfrontation")
bool FSpectreHarrowerTest::RunTest(const FString&)
{
	for (const bool bSideWithTovan : { true, false })
	{
		FSpectreStoryState State = Escaped(ESpectreEscapeMethod::JediPrisoner);
		Rules::Recruit(State, SpectreCharacters::Nira, TestCast);
		State.Factions.FindOrAdd(ESpectreFaction::Jedi).bInitiated = true;
		State.Factions.FindOrAdd(ESpectreFaction::Sith).bInitiated = true;

		Rules::SetActiveParty(State, { SpectreCharacters::Tovan });
		TestFalse("Tovan alone causes no confrontation", Rules::IsHarrowerConflictForced(State));
		Rules::SetActiveParty(State, { SpectreCharacters::Tovan, SpectreCharacters::Nira });
		TestTrue("Tovan and Nira together do", Rules::IsHarrowerConflictForced(State));

		TestTrue("The conflict resolves", Rules::ResolveHarrowerConflict(State, bSideWithTovan).bAllowed);
		TestTrue("The chosen side survives", State.IsAlive(bSideWithTovan ? SpectreCharacters::Tovan : SpectreCharacters::Nira));
		TestFalse("The other dies", State.IsAlive(bSideWithTovan ? SpectreCharacters::Nira : SpectreCharacters::Tovan));
		TestEqual("Siding with Tovan keeps the Jedi path", Rules::CanCommit(State, ESpectrePath::Jedi).bAllowed, bSideWithTovan);
		TestEqual("Siding with Nira keeps the Sith path", Rules::CanCommit(State, ESpectrePath::Sith).bAllowed, !bSideWithTovan);
		TestFalse("It happens once", Rules::ResolveHarrowerConflict(State, bSideWithTovan).bAllowed);
	}
	return true;
}

SPECTRE_TEST(FSpectreBountyGateTest, "Rules.BountyHunterGate")
bool FSpectreBountyGateTest::RunTest(const FString&)
{
	FSpectreStoryState State = Escaped(ESpectreEscapeMethod::Solo);
	TestFalse("Three contracts come first", Rules::CanCommit(State, ESpectrePath::BountyHunter).bAllowed);
	State.Flags.AddTag(SpectreTags::BountyHunter_ThreeContractsComplete);

	FSpectreStoryState Initiated = State;
	Initiated.Factions.FindOrAdd(ESpectreFaction::GildedFang).bInitiated = true;
	TestFalse("No organisation is allowed", Rules::CanCommit(Initiated, ESpectrePath::BountyHunter).bAllowed);

	FSpectreStoryState Accompanied = State;
	Rules::Recruit(Accompanied, Mira, TestCast);
	Rules::Kill(Accompanied, Mira, TEXT("Test"));
	TestFalse("A companion counts even after their death", Rules::CanCommit(Accompanied, ESpectrePath::BountyHunter).bAllowed);

	TestTrue("A lone hunter commits", Rules::Commit(State, ESpectrePath::BountyHunter).bAllowed);
	TestFalse("Recruitment is disabled afterwards", Rules::Recruit(State, Mira, TestCast).bAllowed);
	TestFalse("Nobody joined", State.HasEverRecruited());
	return true;
}

// --- Companions and evidence ---

SPECTRE_TEST(FSpectrePartyTest, "Rules.Party")
bool FSpectrePartyTest::RunTest(const FString&)
{
	FSpectreStoryState State = Escaped(ESpectreEscapeMethod::JediPrisoner);
	Rules::Recruit(State, Mira, TestCast);
	Rules::Recruit(State, Brakk, TestCast);
	TestFalse("Talia is not recruitable", Rules::Recruit(State, SpectreCharacters::Talia, TestCast).bAllowed);
	TestFalse("Three is too many", Rules::SetActiveParty(State, { SpectreCharacters::Tovan, Mira, Brakk }).bAllowed);
	TestFalse("Strangers cannot join", Rules::SetActiveParty(State, { SpectreCharacters::Nira }).bAllowed);
	TestTrue("Two is fine", Rules::SetActiveParty(State, { SpectreCharacters::Tovan, Mira }).bAllowed);

	Rules::Kill(State, Mira, TEXT("First"));
	TestTrue("The dead leave the party", State.ActiveParty == TArray<FName>{ SpectreCharacters::Tovan });
	TestFalse("Nobody dies twice", Rules::Kill(State, Mira, TEXT("Second")).bAllowed);
	TestEqual("The first cause stands", State.GetFateCause(Mira), FName(TEXT("First")));
	TestFalse("The dead cannot be recruited", Rules::Recruit(State, Mira, TestCast).bAllowed);
	return true;
}

SPECTRE_TEST(FSpectreKadrTest, "Rules.KadrAndTheEvidence")
bool FSpectreKadrTest::RunTest(const FString&)
{
	FSpectreStoryState State = Escaped(ESpectreEscapeMethod::Solo);
	State.Flags.AddTag(SpectreTags::CorruptionEvidence_Acquired);
	TestFalse("Kadr must be defeated and spared first", Rules::Recruit(State, SpectreCharacters::Kadr, TestCast).bAllowed);
	Rules::Spare(State, SpectreCharacters::Kadr, TEXT("Test"));
	TestTrue("A player holding the evidence can recruit him", Rules::CanRecruit(State, SpectreCharacters::Kadr, TestCast).bAllowed);

	for (const ESpectreEvidenceRecipient Recipient : { ESpectreEvidenceRecipient::JediCouncil, ESpectreEvidenceRecipient::SithLeadership, ESpectreEvidenceRecipient::NewOrderCouncil, ESpectreEvidenceRecipient::GildedFang })
	{
		FSpectreStoryState HandedIn = State;
		TestTrue("The evidence is accepted", Rules::HandInEvidence(HandedIn, Recipient).bAllowed);
		TestFalse("Handing it to an organisation closes Kadr's route", Rules::CanRecruit(HandedIn, SpectreCharacters::Kadr, TestCast).bAllowed);
		TestFalse("It can only be handed in once", Rules::HandInEvidence(HandedIn, ESpectreEvidenceRecipient::RepublicSenate).bAllowed);
	}
	return true;
}

// --- Endings ---

SPECTRE_TEST(FSpectreJediEndingsTest, "Rules.Endings.JediAndSenator")
bool FSpectreJediEndingsTest::RunTest(const FString&)
{
	FSpectreStoryState Jedi = Committed(ESpectrePath::Jedi);
	TestFalse("Elira's distrust closes the alliance", Rules::ActivateSenateAlliance(Jedi).bAllowed);
	Rules::ResolveKorribanCampaign(Jedi);
	TestFalse("Rhyne dies on Korriban", Jedi.IsAlive(SpectreCharacters::Rhyne));
	TestFalse("There is no Temple siege", Rules::ResolveTempleSiege(Jedi).bAllowed);
	SurviveFinale(Jedi, false);
	TestTrue("The player becomes Grandmaster", Rules::DetermineEnding(Jedi) == ESpectreEnding::JediGrandmaster);

	FSpectreStoryState Senator = Committed(ESpectrePath::Jedi);
	EarnSenateAlliance(Senator);
	TestTrue("The alliance activates", Rules::ActivateSenateAlliance(Senator).bAllowed);
	TestFalse("The siege follows Korriban", Rules::ResolveTempleSiege(Senator).bAllowed);
	Rules::ResolveKorribanCampaign(Senator);
	TestTrue("Rhyne survives Korriban", Senator.IsAlive(SpectreCharacters::Rhyne));
	TestTrue("The siege happens", Rules::ResolveTempleSiege(Senator).bAllowed);
	TestFalse("Rhyne dies in the Temple", Senator.IsAlive(SpectreCharacters::Rhyne));
	SurviveFinale(Senator, false);
	TestTrue("The player becomes Senator", Rules::DetermineEnding(Senator) == ESpectreEnding::SenatorOfDathomir);

	FSpectreStoryState TooLate = Committed(ESpectrePath::Jedi);
	EarnSenateAlliance(TooLate);
	Rules::ResolveKorribanCampaign(TooLate);
	TestFalse("The alliance cannot begin once Rhyne is dead", Rules::ActivateSenateAlliance(TooLate).bAllowed);

	FSpectreStoryState Sith = Committed(ESpectrePath::Sith);
	EarnSenateAlliance(Sith);
	TestFalse("Only the Jedi path leads to the Senate", Rules::ActivateSenateAlliance(Sith).bAllowed);
	return true;
}

SPECTRE_TEST(FSpectreOtherEndingsTest, "Rules.Endings.OtherPaths")
bool FSpectreOtherEndingsTest::RunTest(const FString&)
{
	FSpectreStoryState Sith = Committed(ESpectrePath::Sith);
	SurviveFinale(Sith, false);
	TestTrue("No Sith ending while Malivar lives", Rules::DetermineEnding(Sith) == ESpectreEnding::None);
	Rules::Kill(Sith, SpectreCharacters::Malivar, TEXT("Test"));
	TestTrue("The player becomes Emperor", Rules::DetermineEnding(Sith) == ESpectreEnding::SithEmperor);

	FSpectreStoryState NewOrder = Committed(ESpectrePath::NewOrder);
	SurviveFinale(NewOrder, false);
	TestTrue("No New Order ending before the base is defended", Rules::DetermineEnding(NewOrder) == ESpectreEnding::None);
	NewOrder.Flags.AddTag(SpectreTags::NewOrder_BaseDefended);
	TestTrue("The New Order is founded", Rules::DetermineEnding(NewOrder) == ESpectreEnding::FounderOfTheNewOrder);
	TestTrue("The ending knows the chosen world", NewOrder.NewOrder.BaseWorld == ESpectreBaseWorld::Ryloth);

	FSpectreStoryState Criminal = Committed(ESpectrePath::Criminal);
	SurviveFinale(Criminal, false);
	TestTrue("No criminal ending while Vorga lives", Rules::DetermineEnding(Criminal) == ESpectreEnding::None);
	Rules::Kill(Criminal, SpectreCharacters::Vorga, TEXT("Test"));
	TestTrue("The player leads the Gilded Fang", Rules::DetermineEnding(Criminal) == ESpectreEnding::CriminalBoss);

	FSpectreStoryState Hunter = Committed(ESpectrePath::BountyHunter);
	SurviveFinale(Hunter, false);
	TestTrue("No Bounty Hunter ending before the revenge", Rules::DetermineEnding(Hunter) == ESpectreEnding::None);
	Hunter.Flags.AddTag(SpectreTags::BountyHunter_RevengeComplete);
	TestTrue("The Bounty Hunter ending", Rules::DetermineEnding(Hunter) == ESpectreEnding::BountyHunter);

	TestFalse("The standard hunter is not the Lone Spectre", Rules::IsLoneSpectreVariant(Hunter));
	Hunter.Flags.AddTag(SpectreTags::BountyHunter_AlternativeRoute);
	Hunter.Flags.AddTag(SpectreTags::Spectre_PlayerOwned);
	Hunter.Flags.AddTag(SpectreTags::NoLooseEnds_Completed);
	Rules::Kill(Hunter, SpectreCharacters::Axiom, TEXT("Test"));
	TestFalse("JINX-7 must be destroyed too", Rules::IsLoneSpectreVariant(Hunter));
	Rules::Kill(Hunter, SpectreCharacters::Jinx, TEXT("Test"));
	TestTrue("The Lone Spectre", Rules::IsLoneSpectreVariant(Hunter));
	TestTrue("It is still the Bounty Hunter ending", Rules::DetermineEnding(Hunter) == ESpectreEnding::BountyHunter);
	return true;
}

SPECTRE_TEST(FSpectreVeyrTest, "Rules.SparingVeyr")
bool FSpectreVeyrTest::RunTest(const FString&)
{
	FName Executioner;

	FSpectreStoryState WithCompanions = Escaped(ESpectreEscapeMethod::JediPrisoner);
	Rules::Recruit(WithCompanions, SpectreCharacters::Nira, TestCast);
	Rules::Recruit(WithCompanions, Mira, TestCast);
	WithCompanions.Companions[SpectreCharacters::Nira].Loyalty = 90;
	WithCompanions.Companions[SpectreCharacters::Tovan].Loyalty = 10;
	WithCompanions.Companions[Mira].Loyalty = 40;
	TestTrue("Veyr can be spared", Rules::ResolveVeyr(WithCompanions, true, TestCast, Executioner).bAllowed);
	TestEqual("The most loyal companion who opposes him acts", Executioner, Mira);
	TestFalse("Veyr dies either way", WithCompanions.IsAlive(SpectreCharacters::Veyr));
	TestTrue("The companion is credited", WithCompanions.HasFlag(SpectreTags::VarnakVeyr_KilledByCompanion));

	FSpectreStoryState Alone = Escaped(ESpectreEscapeMethod::Solo);
	Rules::ResolveVeyr(Alone, true, TestCast, Executioner);
	TestEqual("Senya stands in for a player without companions", Executioner, SpectreCharacters::Senya);

	FSpectreStoryState Hunter = Committed(ESpectrePath::BountyHunter);
	TestFalse("A Bounty Hunter is never offered mercy", Rules::ResolveVeyr(Hunter, true, TestCast, Executioner).bAllowed);
	TestTrue("A refused rule leaves him alive", Hunter.IsAlive(SpectreCharacters::Veyr));
	Rules::ResolveVeyr(Hunter, false, TestCast, Executioner);
	TestEqual("The hunter kills him personally", Executioner, SpectreCharacters::Player);
	return true;
}

// --- Integrity ---

SPECTRE_TEST(FSpectreRepairTest, "Rules.RepairLoadedState")
bool FSpectreRepairTest::RunTest(const FString&)
{
	FSpectreStoryState Sound = Escaped(ESpectreEscapeMethod::JediPrisoner);
	Rules::SetActiveParty(Sound, { SpectreCharacters::Tovan });
	TestEqual("A sound state is left alone", Rules::ValidateAndRepair(Sound).Num(), 0);
	TestEqual("The party is kept", Sound.ActiveParty.Num(), 1);

	FSpectreStoryState Broken = Sound;
	Broken.ActiveParty = { SpectreCharacters::Tovan, SpectreCharacters::Nira };
	Broken.Characters.Add(SpectreCharacters::Tovan, { ESpectreFate::Dead, TEXT("Test") });
	TestEqual("The dead and the unknown are reported", Rules::ValidateAndRepair(Broken).Num(), 2);
	TestEqual("They are removed", Broken.ActiveParty.Num(), 0);

	FSpectreStoryState Hunter = Committed(ESpectrePath::BountyHunter);
	Hunter.Companions.Add(Mira).bRecruited = true;
	Rules::ValidateAndRepair(Hunter);
	TestTrue("A hunter's companion is resolved by a mission, not deleted", Hunter.PendingRevengeTargets.Contains(Mira) && Hunter.HasCompanion(Mira));
	return true;
}

SPECTRE_TEST(FSpectreMoneyTest, "Rules.SeparateFunds")
bool FSpectreMoneyTest::RunTest(const FString&)
{
	FSpectreStoryState State;
	State.Credits = 100;
	State.NewOrder.Fund = 5000;
	TestFalse("The New Order fund never pays personal costs", Rules::SpendCredits(State, 200).bAllowed);
	TestTrue("It pays the New Order's", Rules::SpendNewOrderFund(State, 2000).bAllowed);
	TestEqual("Personal credits are untouched", State.Credits, 100);
	TestEqual("The fund went down", State.NewOrder.Fund, 3000);
	return true;
}

#endif
