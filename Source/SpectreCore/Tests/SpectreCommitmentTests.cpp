// Star Wars: The Spectre - tests for the commitment to a path, what it closes, and the five missions behind it (GDD 8.2, 8.3, 15.4).

#include "Tests/SpectreCommitmentStory.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Story/SpectreCommitment.h"
#include "Story/SpectreStoryRules.h"

namespace SpectreCommitmentTests
{
	const TArray<ESpectrePath> JoinedPaths = { ESpectrePath::Jedi, ESpectrePath::Sith, ESpectrePath::NewOrder, ESpectrePath::Criminal };
}

SPECTRE_TEST(FSpectreEvidenceDecisionTest, "Commitment.EvidenceGoesToOnePlace")
bool FSpectreEvidenceDecisionTest::RunTest(const FString&)
{
	using namespace SpectreCommitmentTests;
	for (const ESpectreEvidenceRecipient Recipient : { ESpectreEvidenceRecipient::JediCouncil, ESpectreEvidenceRecipient::SithLeadership, ESpectreEvidenceRecipient::NewOrderCouncil, ESpectreEvidenceRecipient::GildedFang, ESpectreEvidenceRecipient::RepublicSenate, ESpectreEvidenceRecipient::None })
	{
		const FString Who = FString::FromInt(static_cast<int32>(Recipient));
		FSpectreTestGame Game;
		ReachEvidence(Game);
		if (Recipient == ESpectreEvidenceRecipient::NewOrderCouncil) { Join(Game, ESpectreFaction::NewOrder); }
		TestTrue(Who + TEXT(": the question is asked"), IsActive(Game, Evidence) && !IsActive(Game, Stand));
		Decide(Game, Recipient);
		TestTrue(Who + TEXT(": it is answered"), IsDone(Game, Evidence) && IsActive(Game, Stand));
		TestTrue(Who + TEXT(": who has it"), Game.State().EvidenceRecipient == Recipient);
		TestTrue(Who + TEXT(": nobody is committed by it"), Game.State().CommittedPath == ESpectrePath::None);

		// GDD 8.2: a player who keeps it can still hand it in. Nobody can hand it in twice.
		Decide(Game, ESpectreEvidenceRecipient::RepublicSenate);
		TestTrue(Who + TEXT(": afterwards"), Game.State().EvidenceRecipient == (Recipient == ESpectreEvidenceRecipient::None ? ESpectreEvidenceRecipient::RepublicSenate : Recipient));
	}
	return true;
}

SPECTRE_TEST(FSpectreOnePathTest, "Commitment.OnlyOnePath")
bool FSpectreOnePathTest::RunTest(const FString&)
{
	using namespace SpectreCommitmentTests;
	const TMap<ESpectrePath, FName> Missions = { { ESpectrePath::Jedi, RedValley }, { ESpectrePath::Sith, Wall }, { ESpectrePath::NewOrder, Roof }, { ESpectrePath::Criminal, Holocrons } };
	for (const ESpectrePath Path : JoinedPaths)
	{
		const FString Name = FSpectreCommitment::GetName(Path).ToString();
		FSpectreTestGame Game;
		ReachPath(Game, Path);
		TestTrue(Name + TEXT(": committed"), Game.State().CommittedPath == Path && IsDone(Game, Stand));
		for (const FName Mission : PathMissions()) { TestEqual(Name + TEXT(": ") + Mission.ToString(), IsActive(Game, Mission), Mission == Missions[Path]); }
		for (const ESpectreFaction Enemy : FSpectreStoryRules::GetEnemies(Path)) { TestTrue(Name + TEXT(": makes enemies"), Game.State().GetFaction(Enemy).bHostile); }

		for (const ESpectrePath Other : FSpectreCommitment::GetPaths())
		{
			if (Other == Path) { continue; }
			TestFalse(Name + TEXT(": no second path"), Game.Story->CommitPath(Other));
			TestTrue(Name + TEXT(": the page says so"), FSpectreCommitment::GetStanding(Game.State(), Other).Outlook == ESpectrePathOutlook::Closed);
		}
		// Neither the other rooms nor their missions offer anything any more.
		for (const ESpectrePath Other : JoinedPaths) { Commit(Game, Other); }
		for (const FName Mission : PathMissions()) { TestTrue(Name + TEXT(": stays closed"), Mission == Missions[Path] || !Game.Quests->StartQuest(Mission)); }
		TestTrue(Name + TEXT(": still the same path"), Game.State().CommittedPath == Path);

		SaveAndReload(Game);
		TestTrue(Name + TEXT(": in the save as well"), Game.State().CommittedPath == Path && IsActive(Game, Missions[Path]));
	}
	return true;
}

SPECTRE_TEST(FSpectrePreviewTest, "Commitment.TheWarningIsTrue")
bool FSpectrePreviewTest::RunTest(const FString&)
{
	using namespace SpectreCommitmentTests;
	for (const ESpectrePath Path : JoinedPaths)
	{
		const FString Name = FSpectreCommitment::GetName(Path).ToString();
		FSpectreTestGame Game;
		ReachEvidence(Game, Path == ESpectrePath::Sith);
		Decide(Game, ESpectreEvidenceRecipient::None);
		Game.Story->RecruitCompanion(TEXT("Tovan"));
		Game.Story->SetActiveParty({ TEXT("Tovan") });
		if (Path == ESpectrePath::Jedi) { Join(Game, ESpectreFaction::Jedi); }
		if (Path != ESpectrePath::Jedi && Path != ESpectrePath::Sith) { Join(Game, Path == ESpectrePath::NewOrder ? ESpectreFaction::NewOrder : ESpectreFaction::GildedFang); }
		if (Path == ESpectrePath::Criminal) { Join(Game, ESpectreFaction::Jedi); }

		const FSpectreStoryState Before = Game.State();
		const TArray<FName> ActiveBefore = Game.Quests->GetActiveQuests();
		const FSpectreCommitmentPreview Preview = FSpectreCommitment::Preview(*Game.Story->GetGameInstance(), Path);
		TestTrue(Name + TEXT(": looking changes nothing"), Game.State().CommittedPath == ESpectrePath::None && Game.Quests->GetActiveQuests() == ActiveBefore && Game.State().ActiveParty == Before.ActiveParty);

		Commit(Game, Path);
		TestTrue(Name + TEXT(": committed"), Game.State().CommittedPath == Path);
		TArray<FString> Ended;
		for (const FName QuestId : ActiveBefore)
		{
			if (Game.Quests->GetStatus(QuestId) == ESpectreQuestStatus::Failed) { Ended.Add(Game.Quests->FindDefinition(QuestId)->DisplayName.ToString()); }
		}
		TArray<FString> Promised;
		for (const FText& Mission : Preview.EndedMissions) { Promised.Add(Mission.ToString()); }
		Ended.Sort();
		Promised.Sort();
		TestEqual(Name + TEXT(": the missions that end"), FString::Join(Ended, TEXT("|")), FString::Join(Promised, TEXT("|")));
		for (const ESpectreFaction Enemy : Preview.Enemies) { TestTrue(Name + TEXT(": the enemies"), !Before.GetFaction(Enemy).bHostile && Game.State().GetFaction(Enemy).bHostile); }
		TestEqual(Name + TEXT(": the expulsion"), Preview.bExpelledFromJedi, Game.State().GetFaction(ESpectreFaction::Jedi).bExpelled && !Before.GetFaction(ESpectreFaction::Jedi).bExpelled);
		TestEqual(Name + TEXT(": Tovan"), Preview.CompanionsWhoRefuse.Num(), Path == ESpectrePath::Sith ? 1 : 0);
		TestEqual(Name + TEXT(": Tovan's place"), Game.State().ActiveParty.Contains(TEXT("Tovan")), Path != ESpectrePath::Sith);
		TestFalse(Name + TEXT(": says something"), Preview.Describe().IsEmpty());
	}
	return true;
}

SPECTRE_TEST(FSpectreStandingTest, "Commitment.ThePageGivesReasons")
bool FSpectreStandingTest::RunTest(const FString&)
{
	using enum ESpectrePathOutlook;
	auto Outlook = [](const FSpectreTestGame& Game, ESpectrePath Path) { return FSpectreCommitment::GetStanding(Game.State(), Path).Outlook; };
	FSpectreTestGame Game;
	SpectreCoruscantTests::Settle(Game, ESpectreEscapeMethod::Solo);
	for (const ESpectrePath Path : FSpectreCommitment::GetPaths())
	{
		const FSpectrePathStanding Standing = FSpectreCommitment::GetStanding(Game.State(), Path);
		TestTrue(TEXT("Nothing is open or shut at first: ") + Standing.Reason.ToString(), Standing.Outlook == Unprepared && !Standing.Reason.IsEmpty());
	}
	Game.Story->Initiate(ESpectreFaction::GildedFang);
	TestTrue("Joining opens a path", Outlook(Game, ESpectrePath::Criminal) == Open);
	TestTrue("And ends the lonely one", Outlook(Game, ESpectrePath::BountyHunter) == Closed);
	TestTrue("The others are still possible", Outlook(Game, ESpectrePath::Jedi) == Unprepared && Outlook(Game, ESpectrePath::NewOrder) == Unprepared);

	Game.Story->RecruitCompanion(TEXT("Tovan"));
	Game.Story->RecruitCompanion(TEXT("Nira"));
	Game.Story->SetActiveParty({ TEXT("Tovan"), TEXT("Nira") });
	Game.Story->ResolveHarrowerConflict(true);
	TestTrue("Tovan's side closes the Sith", Outlook(Game, ESpectrePath::Sith) == Closed);
	Game.Story->CompleteJediTrials();
	TestTrue("Two open doors", Outlook(Game, ESpectrePath::Jedi) == Open && Outlook(Game, ESpectrePath::Criminal) == Open);
	return true;
}

SPECTRE_TEST(FSpectreLateJoinerTest, "Commitment.NobodyIsLeftWithoutAPath")
bool FSpectreLateJoinerTest::RunTest(const FString&)
{
	using namespace SpectreCommitmentTests;
	// Somebody who came this far by way of Strategic Command alone, and belongs to nobody.
	FSpectreTestGame Game;
	ReachEvidence(Game);
	Decide(Game, ESpectreEvidenceRecipient::None);
	for (const ESpectrePath Path : JoinedPaths) { TestFalse("Not committed yet", FSpectreStoryRules::CanCommit(Game.State(), Path).bAllowed); }
	SaveAndReload(Game);
	TestTrue("The question waits", IsActive(Game, Stand));

	int32 Reachable = 0;
	for (const ESpectrePath Path : JoinedPaths) { Reachable += FSpectreCommitment::GetStanding(Game.State(), Path).Outlook == ESpectrePathOutlook::Unprepared ? 1 : 0; }
	TestTrue("There are ways left", Reachable >= 2);

	// Vorga's door is still open, and leads all the way.
	SpectreCoruscantTests::ReachVorga(Game);
	TestTrue("Her little things", IsActive(Game, SpectreCoruscantTests::Prove) || Game.State().IsInitiated(ESpectreFaction::GildedFang));
	Game.Story->Initiate(ESpectreFaction::GildedFang);
	Commit(Game, ESpectrePath::Criminal);
	TestTrue("A late start is a start", IsActive(Game, Holocrons));
	return true;
}

SPECTRE_TEST(FSpectreCommitmentSaveTest, "Commitment.SavesCannotMixPaths")
bool FSpectreCommitmentSaveTest::RunTest(const FString&)
{
	using namespace SpectreCommitmentTests;
	// Before: everything that was possible is still possible in the loaded game.
	{
		FSpectreTestGame Game;
		ReachEvidence(Game);
		Join(Game, ESpectreFaction::Jedi);
		Join(Game, ESpectreFaction::NewOrder);
		Join(Game, ESpectreFaction::GildedFang);
		Decide(Game, ESpectreEvidenceRecipient::None);
		for (const ESpectrePath Path : { ESpectrePath::Jedi, ESpectrePath::NewOrder, ESpectrePath::Criminal })
		{
			Game.Saves->SaveToSlot(TEXT("Crossroads"));
			Commit(Game, Path);
			TestTrue("One of three", Game.State().CommittedPath == Path);
			Game.Saves->LoadFromSlot(TEXT("Crossroads"), false);
			TestTrue("And back at the crossroads", Game.State().CommittedPath == ESpectrePath::None && IsActive(Game, Stand) && !Game.State().GetFaction(ESpectreFaction::Jedi).bExpelled);
		}
	}
	// After: a save that claims two things at once is put right.
	{
		FSpectreTestGame Game;
		ReachPath(Game, ESpectrePath::NewOrder);
		FSpectreStoryState State = Game.State();
		State.Flags.AddTag(SpectreTags::SenateAlliance_Active);
		State.Flags.AddTag(SpectreTags::KorribanCampaign_Completed);
		State.Factions.FindOrAdd(ESpectreFaction::Sith).bHostile = false;
		State.Factions.FindOrAdd(ESpectreFaction::Jedi).bExpelled = false;
		FSpectreQuestLog Log = Game.Quests->GetLog();
		FSpectreQuestProgress Smuggled;
		Smuggled.Status = ESpectreQuestStatus::Active;
		Smuggled.CurrentStageId = TEXT("Muster");
		Log.Quests.Add(RedValley, Smuggled);
		AddExpectedError(TEXT("Loaded story state"), EAutomationExpectedErrorFlags::Contains, 0);
		AddExpectedError(TEXT("closed by the committed path"), EAutomationExpectedErrorFlags::Contains, 1);
		Game.Quests->ResetForNewGame();
		Game.Story->RestoreState(State);
		Game.Quests->RestoreLog(Log);
		TestTrue("The path stays", Game.State().CommittedPath == ESpectrePath::NewOrder && IsActive(Game, Roof));
		TestFalse("The other war is gone", IsActive(Game, RedValley));
		TestFalse("So are its results", Game.State().HasFlag(SpectreTags::SenateAlliance_Active) || Game.State().HasFlag(SpectreTags::KorribanCampaign_Completed));
		TestTrue("And its enemies are back", Game.State().GetFaction(ESpectreFaction::Sith).bHostile);
	}
	return true;
}

SPECTRE_TEST(FSpectreJediWarTest, "Commitment.JediAttackKorriban")
bool FSpectreJediWarTest::RunTest(const FString&)
{
	using namespace SpectreCommitmentTests;
	// GDD 8.3: only the Senate's alliance saves Rhyne.
	for (const int32 Case : { 0, 1, 2 })
	{
		FSpectreTestGame Game;
		ReachPath(Game, ESpectrePath::Jedi, Case == 0 ? ESpectreEvidenceRecipient::JediCouncil : ESpectreEvidenceRecipient::RepublicSenate);
		TestEqual("Senator Thorne only speaks to those who gave the Senate the evidence", IsActive(Game, QuietWord), Case != 0);
		if (Case != 0) { Talk(Game, TEXT("ThornePlan"), { Case == 1 ? FName(TEXT("Join")) : FName(TEXT("Refuse")) }); }
		TestEqual("The alliance", Game.State().HasFlag(SpectreTags::SenateAlliance_Active), Case == 1);
		FightKorriban(Game);
		SaveAndReload(Game);
		TestEqual("The pass", Game.Stage(RedValley), FName(TEXT("LastStand")));
		Talk(Game, Case == 1 ? TEXT("RhyneCarried") : TEXT("RhyneFalls"));
		TestEqual("Rhyne", Game.State().IsAlive(SpectreCharacters::Rhyne), Case == 1);
		TestTrue("The campaign is over", Game.State().HasFlag(SpectreTags::KorribanCampaign_Completed));
		Talk(Game, TEXT("CouncilAfterWar"));
		TestTrue("Reported", IsDone(Game, RedValley));
		TestEqual("How it ended", Game.Quests->GetLog().Find(RedValley)->OutcomeId, Case == 1 ? FName(TEXT("RhyneLives")) : FName(TEXT("RhyneFell")));
	}
	return true;
}

SPECTRE_TEST(FSpectreSithWarTest, "Commitment.SithDefendKorriban")
bool FSpectreSithWarTest::RunTest(const FString&)
{
	using namespace SpectreCommitmentTests;
	const TArray<TPair<FName, const TCHAR*>> Fates = { { TEXT("Release"), TEXT("Selan_Released") }, { TEXT("Prisoner"), TEXT("Selan_Prisoner") }, { TEXT("Kill"), nullptr } };
	for (const TPair<FName, const TCHAR*>& Fate : Fates)
	{
		FSpectreTestGame Game;
		ReachPath(Game, ESpectrePath::Sith);
		TestTrue("A Padawan who never took the trials isn't a Jedi to be expelled, but is an enemy", Game.State().GetFaction(ESpectreFaction::Jedi).bHostile);
		HoldKorriban(Game, Fate.Value ? TEXT("Spare") : TEXT("Spend"), Fate.Key, Fate.Value ? TEXT("Shyrra") : TEXT("Initiates"));
		TestTrue(Fate.Key.ToString(), IsDone(Game, Wall) && (!Fate.Value || HasFlag(Game, Fate.Value)));
		TestEqual("Selan", Game.State().IsAlive(TEXT("Selan")), Fate.Value != nullptr);
		TestTrue("Rhyne isn't touched by this side of it", Game.State().IsAlive(SpectreCharacters::Rhyne) && !Game.State().HasFlag(SpectreTags::KorribanCampaign_Completed));
		TestEqual("Who got the credit", HasFlag(Game, TEXT("Defence_CreditShyrra")), Fate.Value != nullptr);
		TestTrue("The shield", HasFlag(Game, TEXT("Defence_ShieldUp")));
	}
	return true;
}

SPECTRE_TEST(FSpectreRoofTest, "Commitment.NewOrderHoldsItsTemple")
bool FSpectreRoofTest::RunTest(const FString&)
{
	using namespace SpectreCommitmentTests;
	FSpectreTestGame Game;
	ReachPath(Game, ESpectrePath::NewOrder);
	Fund(Game, 5000);
	Dispatch(Game, { TEXT("Roof.Arrived") });
	Talk(Game, TEXT("RoofArrival"));
	Talk(Game, TEXT("VisitorPadawan"), { TEXT("Join") });
	Talk(Game, TEXT("VisitorDefector"), { TEXT("Join") });
	Talk(Game, TEXT("VisitorHealer"), { TEXT("Refuse") });
	TestEqual("One is still waiting", Game.Stage(Roof), FName(TEXT("Recruit")));
	Talk(Game, TEXT("VisitorHealer"), { TEXT("Join") });
	TestFalse("Nobody is asked twice", HasFlag(Game, TEXT("Joined_Healer")));
	Talk(Game, TEXT("VisitorGunner"), { TEXT("Join") });
	TestTrue("Three of four", HasFlag(Game, TEXT("Joined_Padawan")) && HasFlag(Game, TEXT("Joined_Defector")) && HasFlag(Game, TEXT("Joined_Engineer")));

	const int32 Credits = Game.State().Credits;
	Talk(Game, TEXT("JoradRoof"), { TEXT("Ready"), TEXT("More") });
	TestEqual("Not without works", Game.Stage(Roof), FName(TEXT("Build")));
	Talk(Game, TEXT("RoofWorks"), { TEXT("Shield") });
	SaveAndReload(Game);
	Talk(Game, TEXT("RoofWorks"), { TEXT("Workshop"), TEXT("Leave") });
	TestEqual("The fund pays", Game.State().NewOrder.Fund, 1000);
	Talk(Game, TEXT("RoofWorks"), { TEXT("Infirmary"), TEXT("Leave") });
	TestFalse("And runs out", HasFlag(Game, TEXT("Built_Infirmary")));
	TestEqual("The player doesn't", Game.State().Credits, Credits);
	Talk(Game, TEXT("JoradRoof"), { TEXT("Ready") });
	TestEqual("The bell", Game.Stage(Roof), FName(TEXT("Ground")));
	HoldRoof(Game, TEXT("Invite"));
	TestTrue("Still here", IsDone(Game, Roof) && HasFlag(Game, TEXT("NewOrder_FirstSiegeHeld")) && HasFlag(Game, TEXT("Siege_PrisonersInvited")));
	return true;
}

SPECTRE_TEST(FSpectreHeistTest, "Commitment.TheHolocrons")
bool FSpectreHeistTest::RunTest(const FString&)
{
	using namespace SpectreCommitmentTests;
	const TArray<TPair<FName, FName>> Ways = { { TEXT("Pass"), TEXT("All") }, { TEXT("Laundry"), TEXT("Two") }, { TEXT("Drains"), TEXT("Three") } };
	for (const TPair<FName, FName>& Way : Ways)
	{
		FSpectreTestGame Game;
		ReachPath(Game, ESpectrePath::Criminal);
		Talk(Game, TEXT("RaxenHeist"), { Way.Key, TEXT("Go") });
		Dispatch(Game, { TEXT("Heist.Anteroom") });
		TestEqual("At the vault", Game.Stage(Holocrons), FName(TEXT("Seals")));
		// The wrong order sets it back, however far one was.
		Talk(Game, TEXT("VaultStones"), { TEXT("Eye") });
		TestFalse("The eye isn't first", HasFlag(Game, TEXT("Vault_SealFirst")));
		Game.Dialogue->StartDialogue(TEXT("VaultStones"));
		Game.Dialogue->Choose(TEXT("Hand"), true);
		while (Game.Dialogue->IsActive() && Game.Dialogue->GetAvailableChoices().IsEmpty()) { Game.Dialogue->Advance(); }
		Game.Dialogue->Choose(TEXT("Flame"), true);
		while (Game.Dialogue->IsActive()) { Game.Dialogue->Advance(); }
		TestFalse("The flame isn't second", HasFlag(Game, TEXT("Vault_SealFirst")) || HasFlag(Game, TEXT("Vault_Open")));
		Game.Dialogue->StartDialogue(TEXT("VaultStones"));
		for (const FName Stone : { FName(TEXT("Hand")), FName(TEXT("Eye")), FName(TEXT("Flame")) })
		{
			while (Game.Dialogue->IsActive() && Game.Dialogue->GetAvailableChoices().IsEmpty()) { Game.Dialogue->Advance(); }
			Game.Dialogue->Choose(Stone, true);
		}
		while (Game.Dialogue->IsActive()) { Game.Dialogue->Advance(); }
		TestTrue("The vault", HasFlag(Game, TEXT("Vault_Open")));
		TestEqual("Three to take", Game.Stage(Holocrons), FName(TEXT("Take")));
		if (Way.Value == TEXT("Three")) { Talk(Game, TEXT("FourthHolocron"), { TEXT("Take") }); }
		Dispatch(Game, { TEXT("Heist.HolocronTaken"), TEXT("Heist.HolocronTaken"), TEXT("Heist.HolocronTaken") });
		Talk(Game, TEXT("MeralCaught"), { TEXT("Sorry"), TEXT("Vorga") });
		Dispatch(Game, { TEXT("Encounter.Heist.Guard"), TEXT("Heist.Away") });
		const int32 Before = Game.State().Credits;
		Talk(Game, TEXT("VorgaHolocrons"), { Way.Value });
		TestTrue(Way.Key.ToString(), IsDone(Game, Holocrons));
		TestEqual("Paid", Game.State().Credits - Before, Way.Value == TEXT("Two") ? 5000 : 8000);
		TestEqual("One is missing", HasFlag(Game, TEXT("Holocron_KeptBack")), Way.Value != TEXT("All"));
	}
	return true;
}

SPECTRE_TEST(FSpectreArrestTest, "Commitment.TheHunterStaysAlone")
bool FSpectreArrestTest::RunTest(const FString&)
{
	using namespace SpectreCommitmentTests;
	FSpectreTestGame Game;
	SpectreCoruscantTests::Settle(Game, ESpectreEscapeMethod::Solo);
	SpectreCoruscantTests::CloseContract(Game, TEXT("Vorn"), TEXT("Kill"));
	SpectreCoruscantTests::CloseContract(Game, TEXT("Ghakko"), TEXT("Kill"));
	SpectreCoruscantTests::CloseContract(Game, TEXT("Tarin"), TEXT("Kill"));
	Talk(Game, TEXT("BountyBoard"), { TEXT("Sign") });
	TestTrue("On this path from the third contract on", Game.State().CommittedPath == ESpectrePath::BountyHunter);

	// GDD 8.3: nobody comes along, and no organisation has anything for them.
	for (const FSpectreCastMember& Member : Game.Story->GetCast().Members)
	{
		if (Member.bCompanion) { TestFalse(Member.CharacterId.ToString() + TEXT(" does not come along"), Game.Story->RecruitCompanion(Member.CharacterId)); }
	}
	for (const ESpectreFaction Faction : { ESpectreFaction::Jedi, ESpectreFaction::Sith, ESpectreFaction::NewOrder, ESpectreFaction::GildedFang })
	{
		TestFalse("Nobody initiates them", Game.Story->Initiate(Faction));
	}
	for (const FName Mission : PathMissions()) { TestTrue("No other mission", Mission == Arrest || !Game.Quests->StartQuest(Mission)); }

	// They never have to say where they stand.
	Talk(Game, TEXT("OrlinLetter"));
	Talk(Game, TEXT("RaalTernDoor"));
	SpectreInvestigationTests::Investigate(Game);
	SolveCases(Game);
	TestTrue("They solve it like everybody else", IsActive(Game, Evidence));
	Decide(Game, ESpectreEvidenceRecipient::None);
	TestTrue("Nobody asks them", IsDone(Game, Stand) && IsActive(Game, Arrest));
	const int32 Before = Game.State().Credits;
	Talk(Game, TEXT("ArrestBoard"), { TEXT("Read"), TEXT("Take") });
	Talk(Game, TEXT("ArrestCamp"));
	Talk(Game, TEXT("ArrestLetter"));
	Talk(Game, TEXT("PellMeeting"), { TEXT("Letter"), TEXT("Three"), TEXT("Leave"), TEXT("Refuse") });
	TestEqual("He draws", Game.Stage(Arrest), FName(TEXT("Fight")));
	TestTrue("And not before", Game.State().IsAlive(TEXT("PellDamar")) && !Game.State().GetFaction(ESpectreFaction::Jedi).bExpelled);
	Dispatch(Game, { TEXT("Encounter.Arrest.Pell") });
	// GDD 5.5: the expulsion is formal, also for a Padawan who never became a Knight.
	TestTrue("Dead, and expelled for it", !Game.State().IsAlive(TEXT("PellDamar")) && Game.State().GetFaction(ESpectreFaction::Jedi).bExpelled);
	SaveAndReload(Game);
	Talk(Game, TEXT("ArrestBoard"));
	TestTrue("Paid", IsDone(Game, Arrest));
	TestEqual("Three thousand", Game.State().Credits - Before, 3000);
	TestTrue("Still nobody", Game.State().ActiveParty.IsEmpty());
	return true;
}

#endif
