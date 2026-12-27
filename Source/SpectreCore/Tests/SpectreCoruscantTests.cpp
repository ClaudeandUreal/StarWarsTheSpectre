// Star Wars: The Spectre - the Coruscant hub and the initiations, played through on the story level (GDD 4.2 - 5.6, 20).

#include "Tests/SpectreTestGame.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Story/SpectreCast.h"
#include "Story/SpectreGameplayTags.h"
#include "Story/SpectreStoryRules.h"

namespace SpectreCoruscantTests
{
	const FName Workshop(TEXT("M4_2_BuildALightsaber"));
	const FName Trials(TEXT("M4_3_JediTrials"));
	const FName Sith(TEXT("M4_4_SithInitiation"));
	const FName NewOrder(TEXT("M4_5_NewOrderFirstSteps"));
	const FName Crossroads(TEXT("M5_1_Crossroads"));
	const FName Underworld(TEXT("M5_2_Underworld"));
	const FName Prove(TEXT("M5_3_ProveYourself"));
	const FName Command(TEXT("M5_4_StrategicCommand"));
	const FName Contracts(TEXT("M5_5_IndependentContracts"));
	const FName Invitation(TEXT("M5_6_SenatorsInvitation"));

	bool HasFlag(const FSpectreTestGame& Game, const TCHAR* Name)
	{
		return Game.State().HasFlag(FGameplayTag::RequestGameplayTag(FName(FString(TEXT("Story.")) + Name)));
	}

	void Dispatch(FSpectreTestGame& Game, const TArray<FName>& Events)
	{
		for (const FName Event : Events) { Game.Quests->DispatchEvent(Event); }
	}

	bool IsActive(const FSpectreTestGame& Game, FName QuestId) { return Game.Quests->GetStatus(QuestId) == ESpectreQuestStatus::Active; }
	bool IsDone(const FSpectreTestGame& Game, FName QuestId) { return Game.Quests->GetStatus(QuestId) == ESpectreQuestStatus::Completed; }

	/** Escapes, and answers the Council. */
	void Debrief(FSpectreTestGame& Game, ESpectreEscapeMethod Method, const TArray<FName>& Answers = {})
	{
		Game.Story->SetFlag(SpectreTags::Knows_Resolute_Plans);
		if (Method == ESpectreEscapeMethod::Cooperation) { Game.Story->ResolveInterrogation(true); }
		Game.Story->Escape(Method);
		Game.Quests->StartQuest(SpectreTestQuests::Council);
		Talk(Game, TEXT("CouncilDebrief"), Answers);
	}

	/** On to the Crossroads, with a lightsaber. */
	void Settle(FSpectreTestGame& Game, ESpectreEscapeMethod Method, const TArray<FName>& Answers = {})
	{
		Debrief(Game, Method, Answers);
		Talk(Game, TEXT("WorkshopKeeper"), { TEXT("Keep") });
		Game.Armoury->BuildLightsaber(Game.Armoury->GetSaberCatalogue().Standard);
		Dispatch(Game, { TEXT("Crossroads.Arrived") });
		Talk(Game, TEXT("MeliSorn"), { TEXT("Take"), TEXT("Leave") });
	}

	void TakeTrials(FSpectreTestGame& Game, FName Judgement)
	{
		Talk(Game, TEXT("RhyneTrials"));
		Dispatch(Game, { TEXT("Encounter.Trials.Marksman"), TEXT("Encounter.Trials.Duelist"), TEXT("Encounter.Trials.Pair") });
		Talk(Game, TEXT("SelanChallenge"));
		Dispatch(Game, { TEXT("Encounter.Trials.Duel"), TEXT("Trials.RemotesSurvived") });
		Talk(Game, TEXT("TrialDoor"), { Judgement });
		Talk(Game, TEXT("RhyneKnighting"));
	}

	void TakeSithTrial(FSpectreTestGame& Game, FName Fate)
	{
		Talk(Game, TEXT("VorunMessage"), { TEXT("Want"), TEXT("Accept") });
		Talk(Game, TEXT("NiraThreshold"));
		Dispatch(Game, { TEXT("Encounter.Sith.Initiates") });
		Talk(Game, TEXT("SithDroidConsole"), { TEXT("Cut") });
		Talk(Game, TEXT("SithExaminer"), { TEXT("Wait") });
		Dispatch(Game, { TEXT("Encounter.Sith.Examiner") });
		Talk(Game, TEXT("SithRival"), { Fate });
		Talk(Game, TEXT("VorunWelcome"));
	}

	void FoundNewOrder(FSpectreTestGame& Game, FName SenatorDialogue, const TArray<FName>& Grant, const TArray<FName>& Terms)
	{
		Talk(Game, TEXT("JoradNewOrder"), { TEXT("Accept") });
		Talk(Game, TEXT("MalastareDelegation"), { TEXT("Principle"), TEXT("Honest") });
		Talk(Game, TEXT("KelnGrant"), Grant);
		Talk(Game, SenatorDialogue, Terms);
	}

	void ReachVorga(FSpectreTestGame& Game)
	{
		Talk(Game, TEXT("MeliSorn"), { TEXT("Fang"), TEXT("Leave") });
		Dispatch(Game, { TEXT("LowerLevels.Arrived"), TEXT("LowerLevels.CourtReached") });
		Talk(Game, TEXT("VorgaAudience"), { TEXT("Work"), TEXT("Accept") });
	}

	void Evaluate(FSpectreTestGame& Game, FName Recipient)
	{
		Talk(Game, TEXT("ArenCrossroads"), { TEXT("Accept") });
		Talk(Game, TEXT("RuskHolocomm"));
		Talk(Game, TEXT("ReportConvoy"));
		Talk(Game, TEXT("ReportPatrol"));
		Talk(Game, TEXT("ReportSighting"));
		Talk(Game, TEXT("ArenReports"), { TEXT("Sighting") });
		Talk(Game, TEXT("AdjutantDoor"), { TEXT("Tell") });
		Talk(Game, TEXT("ArenDecision"), { Recipient });
	}

	void CloseContract(FSpectreTestGame& Game, FName Notice, FName End)
	{
		Talk(Game, TEXT("BountyBoard"), { Notice, TEXT("Leave") });
		if (Notice == TEXT("Vorn"))
		{
			Dispatch(Game, { TEXT("Bounty.VornSign"), TEXT("Bounty.VornSign"), TEXT("Bounty.VornSign") });
			Talk(Game, TEXT("VornKade"));
			Dispatch(Game, { TEXT("Encounter.Bounty.VornKade") });
			Talk(Game, TEXT("VornFate"), { End });
		}
		else if (Notice == TEXT("Ghakko"))
		{
			Talk(Game, TEXT("DenHatch"));
			Talk(Game, TEXT("DenDealer"));
			Dispatch(Game, { TEXT("Encounter.Bounty.Ghakko") });
			Talk(Game, TEXT("GhakkoFate"), { End });
		}
		else
		{
			Dispatch(Game, { TEXT("Bounty.TarinTrace"), TEXT("Bounty.TarinTrace"), TEXT("Bounty.TarinTrace") });
			Talk(Game, TEXT("TarinVale"));
			Dispatch(Game, { TEXT("Encounter.Bounty.TarinVale"), TEXT("Bounty.ClampsLocked") });
			Talk(Game, TEXT("TarinFate"), { End });
		}
	}
}

SPECTRE_TEST(FSpectreWorkshopTest, "Coruscant.BuildALightsaber")
bool FSpectreWorkshopTest::RunTest(const FString&)
{
	using namespace SpectreCoruscantTests;
	for (const FName Choice : { FName(TEXT("Keep")), FName(TEXT("Dismantle")) })
	{
		FSpectreTestGame Game;
		Debrief(Game, ESpectreEscapeMethod::Solo);
		TestTrue("The Council leads to the workshop", IsActive(Game, Workshop));
		Talk(Game, TEXT("WorkshopKeeper"), { Choice });
		const bool bKept = Choice == TEXT("Keep");
		TestEqual("The first hilt is kept or not", HasFlag(Game, TEXT("Saber_KeptAsPattern")), bKept);
		auto Offers = [&](ESpectreSaberSlot Slot, const TCHAR* PartId)
		{
			return Game.Armoury->GetAvailableParts(Slot).ContainsByPredicate([PartId](const FSpectreSaberPart& Part) { return Part.PartId == PartId; });
		};
		TestEqual("Its pattern is on the bench", Offers(ESpectreSaberSlot::Hilt, TEXT("Hilt_First")), bKept);
		TestEqual("Or its components are", Offers(ESpectreSaberSlot::Pommel, TEXT("Pommel_Weighted")) && Offers(ESpectreSaberSlot::Grip, TEXT("Grip_Leather")), !bKept);

		TestEqual("The weapon is still to be built", Game.Stage(Workshop), FName(TEXT("Build")));
		SaveAndReload(Game);
		Game.Armoury->BuildLightsaber(Game.Armoury->GetSaberCatalogue().Standard);
		TestTrue("Building it finishes the mission", IsDone(Game, Workshop));
		TestTrue("The trials are offered, and so is the city", IsActive(Game, Trials) && IsActive(Game, Crossroads));
	}

	// GDD 4.1, 4.3: the admission closes the trials, a lie does not.
	for (const bool bAdmits : { true, false })
	{
		FSpectreTestGame Game;
		Settle(Game, ESpectreEscapeMethod::Cooperation, { bAdmits ? TEXT("Truth") : TEXT("Nothing") });
		TestEqual("The admission is on record", HasFlag(Game, TEXT("Admitted_Resolute_Leak_To_Council")), bAdmits);
		TestEqual("The trials answer to it", IsActive(Game, Trials), !bAdmits);
		TestTrue("The rest of the story goes on", IsActive(Game, Invitation));
		Game.Dialogue->StartDialogue(TEXT("RhyneTrials"));
		TestEqual("Rhyne knows", Game.Node(), FName(bAdmits ? TEXT("Closed") : TEXT("Start")));
		Game.Dialogue->Abort();
	}

	// A save from the end of Phase 3 carries on.
	FSpectreTestGame Old;
	Old.Story->Escape(ESpectreEscapeMethod::Solo);
	FSpectreQuestLog Log;
	Log.Quests.Add(SpectreTestQuests::Council).Status = ESpectreQuestStatus::Completed;
	Old.Quests->RestoreLog(Log);
	Old.Quests->ContinueMainStory();
	TestTrue("An older save goes on to the workshop", IsActive(Old, Workshop));
	return true;
}

SPECTRE_TEST(FSpectreTrialsStoryTest, "Coruscant.JediTrials")
bool FSpectreTrialsStoryTest::RunTest(const FString&)
{
	using namespace SpectreCoruscantTests;
	// GDD 4.3: no single morally approved choice.
	for (const FName Judgement : { FName(TEXT("Hold")), FName(TEXT("Open")) })
	{
		FSpectreTestGame Game;
		Settle(Game, ESpectreEscapeMethod::Solo);
		TakeTrials(Game, Judgement);
		TestTrue("Either answer makes a Knight", IsDone(Game, Trials) && Game.State().IsInitiated(ESpectreFaction::Jedi));
		TestTrue("The trials are on record", Game.State().HasFlag(SpectreTags::JediTrials_Completed));
		TestEqual("The answer is remembered", HasFlag(Game, TEXT("Trial_ProtectedCivilian")), Judgement == TEXT("Open"));
		TestTrue("Nothing is committed", Game.State().CommittedPath == ESpectrePath::None);
		const bool bPurple = Game.Armoury->GetAvailableColours().ContainsByPredicate([](const FSpectreBladeColour& Colour) { return Colour.ColourId == TEXT("Purple"); });
		TestEqual("The outcome shows in the crystals (GDD 5.3)", bPurple, Judgement == TEXT("Open"));
	}
	return true;
}

SPECTRE_TEST(FSpectreSithStoryTest, "Coruscant.SithInitiation")
bool FSpectreSithStoryTest::RunTest(const FString&)
{
	using namespace SpectreCoruscantTests;
	TMap<FName, int32> Opinion;
	for (const FName Fate : { FName(TEXT("Kill")), FName(TEXT("Spare")), FName(TEXT("Shame")) })
	{
		FSpectreTestGame Game;
		Settle(Game, ESpectreEscapeMethod::Cooperation, { TEXT("Truth") });
		TakeSithTrial(Game, Fate);
		TestTrue("Every answer opens the door", IsDone(Game, Sith) && Game.State().IsInitiated(ESpectreFaction::Sith));
		TestTrue("The Sith initiation commits to nothing", Game.State().CommittedPath == ESpectrePath::None);
		TestEqual("The rival lives or dies", Game.State().IsAlive(TEXT("SithInitiate")), Fate != TEXT("Kill"));
		Opinion.Add(Fate, Game.State().Companions.FindRef(SpectreCharacters::Nira).Loyalty);

		TestFalse("Nira has not joined on her own", Game.State().HasCompanion(SpectreCharacters::Nira));
		Talk(Game, TEXT("NiraThreshold"), { TEXT("Join") });
		TestTrue("She can be asked", Game.State().HasCompanion(SpectreCharacters::Nira));
		Talk(Game, TEXT("VorunMessage"));
		TestTrue("The trial is taken once", IsDone(Game, Sith));
	}
	TestTrue("Nira's opinion depends on the choice", Opinion[TEXT("Spare")] > Opinion[TEXT("Kill")] && Opinion[TEXT("Kill")] > Opinion[TEXT("Shame")]);
	return true;
}

SPECTRE_TEST(FSpectreNewOrderStoryTest, "Coruscant.NewOrder")
bool FSpectreNewOrderStoryTest::RunTest(const FString&)
{
	using namespace SpectreCoruscantTests;
	struct FCase { const TCHAR* Dialogue; ESpectreBaseWorld World; TArray<FName> Terms; FName Land; int32 Price; TArray<FName> Grant; int32 Fund; };
	const FCase Cases[] = {
		{ TEXT("NaliaTerms"), ESpectreBaseWorld::Bothawui, { TEXT("Terms"), TEXT("Buy"), TEXT("Register"), TEXT("Embassy"), TEXT("Own"), TEXT("Share") }, TEXT("Land.Bought"), 36000, { TEXT("Council"), TEXT("Open"), TEXT("Neutral") }, 40000 },
		{ TEXT("SuraTerms"), ESpectreBaseWorld::Ryloth, { TEXT("Terms"), TEXT("Share"), TEXT("Open"), TEXT("Work"), TEXT("Join"), TEXT("Shelter") }, TEXT("Land.Shared"), 10000, { TEXT("Founder"), TEXT("Open"), TEXT("Neutral") }, 45000 },
		{ TEXT("BeranTerms"), ESpectreBaseWorld::OrdMantell, { TEXT("Terms"), TEXT("Foundry"), TEXT("Shared"), TEXT("Repair"), TEXT("Turnout"), TEXT("Rescue") }, TEXT("Land.Foundry"), 12000, { TEXT("Seat"), TEXT("First"), TEXT("Escort") }, 70000 },
	};
	for (const FCase& Case : Cases)
	{
		FSpectreTestGame Game;
		Settle(Game, ESpectreEscapeMethod::Solo);
		const int32 Credits = Game.State().Credits;

		Talk(Game, TEXT("JoradNewOrder"), { TEXT("Accept") });
		Talk(Game, TEXT("MalastareDelegation"), { TEXT("Threat") });
		TestEqual("A threat persuades nobody", Game.Stage(NewOrder), FName(TEXT("Delegation")));
		Talk(Game, Case.Dialogue, Case.Terms);
		TestEqual("No senator negotiates without money", Game.State().NewOrder.BaseWorld, ESpectreBaseWorld::None);
		Talk(Game, TEXT("MalastareDelegation"), { TEXT("Trade"), TEXT("Refuse") });
		Talk(Game, TEXT("KelnGrant"), Case.Grant);
		TestEqual("The grant follows the conditions", Game.State().NewOrder.Fund, Case.Fund);
		Talk(Game, TEXT("KelnGrant"), Case.Grant);
		TestEqual("It is paid once", Game.State().NewOrder.Fund, Case.Fund);

		// A change of mind costs nothing until the agreement is signed.
		Talk(Game, TEXT("BeranTerms"), { TEXT("Terms") });
		TestEqual("One senator agreed", Game.Stage(NewOrder), FName(TEXT("Founding")));
		Talk(Game, Case.Dialogue, Case.Terms);
		TestEqual("The world is chosen", Game.State().NewOrder.BaseWorld, Case.World);
		TestTrue("On these terms", Game.State().NewOrder.NegotiatedTerms.Contains(Case.Land));
		TestEqual("Nothing is paid yet", Game.State().NewOrder.Fund, Case.Fund);
		SaveAndReload(Game);

		Game.Dialogue->StartDialogue(TEXT("JoradNewOrder"));
		const TArray<const FSpectreDialogueChoice*> Choices = Game.Dialogue->GetAvailableChoices();
		TestEqual("Exactly one agreement can be signed", Choices.Num(), 2);
		Game.Dialogue->Choose(Choices[0]->ChoiceId, true);
		while (Game.Dialogue->IsActive()) { Game.Dialogue->Advance(); }
		TestTrue("The New Order is founded", IsDone(Game, NewOrder) && Game.State().IsInitiated(ESpectreFaction::NewOrder));
		TestEqual("The fund paid for the land", Game.State().NewOrder.Fund, Case.Fund - Case.Price);
		TestEqual("The player's credits did not", Game.State().Credits, Credits);
		TestTrue("Nothing is committed", Game.State().CommittedPath == ESpectrePath::None);
	}
	return true;
}

SPECTRE_TEST(FSpectreUnderworldStoryTest, "Coruscant.Underworld")
bool FSpectreUnderworldStoryTest::RunTest(const FString&)
{
	using namespace SpectreCoruscantTests;
	{
		FSpectreTestGame Game;
		Settle(Game, ESpectreEscapeMethod::CriminalPrisoner);
		Talk(Game, TEXT("SellaHub"), { TEXT("Vorga") });
		TestTrue("Sella offers to help", IsActive(Game, Underworld));
		Dispatch(Game, { TEXT("LowerLevels.Arrived") });
		TestEqual("She opens the front door (GDD 5.2)", Game.Stage(Underworld), FName(TEXT("Introduction")));
		Talk(Game, TEXT("SellaIntroduction"));
		TestEqual("Straight to Vorga", Game.Stage(Underworld), FName(TEXT("Audience")));
	}
	{
		FSpectreTestGame Game;
		Settle(Game, ESpectreEscapeMethod::Solo);
		Talk(Game, TEXT("MeliSorn"), { TEXT("Fang"), TEXT("Leave") });
		Dispatch(Game, { TEXT("LowerLevels.Arrived") });
		TestEqual("Everybody else finds their own way", Game.Stage(Underworld), FName(TEXT("WayIn")));
	}

	// GDD 5.3: any two of the five.
	const FName Jobs[] = { TEXT("Cylinder"), TEXT("Record"), TEXT("Debt"), TEXT("Shipment"), TEXT("Pit") };
	auto DoJob = [&](FSpectreTestGame& Game, int32 Job)
	{
		TestTrue("Raxen has the job", Talk(Game, TEXT("RaxenJobs"), { Jobs[Job], TEXT("Accept"), TEXT("Leave") }));
		switch (Job)
		{
		case 0: Dispatch(Game, { TEXT("Fang.CylinderTaken") }); Talk(Game, TEXT("RaxenJobs"), { TEXT("CylinderDone"), TEXT("Leave") }); break;
		case 1: Talk(Game, TEXT("PoliceTerminal")); break;
		case 2: Talk(Game, TEXT("NoodleStall"), { TEXT("Debt"), TEXT("Reason"), TEXT("Honest") }); break;
		case 3: Dispatch(Game, { TEXT("Fang.ChargePlaced"), TEXT("Fang.ChargePlaced"), TEXT("Fang.ChargePlaced") }); break;
		case 4: Talk(Game, TEXT("PitMaster"), { TEXT("Fang"), TEXT("Brakk"), TEXT("Reason") }); break;
		default: break;
		}
	};
	for (int32 First = 0; First < 5; ++First)
	{
		const int32 Second = (First + 2) % 5;
		FSpectreTestGame Game;
		Settle(Game, ESpectreEscapeMethod::Solo);
		ReachVorga(Game);
		DoJob(Game, First);
		TestEqual("One job is not enough", Game.Stage(Prove), FName(TEXT("Jobs")));
		SaveAndReload(Game);
		DoJob(Game, Second);
		TestEqual(FString::Printf(TEXT("%s and %s are"), *Jobs[First].ToString(), *Jobs[Second].ToString()), Game.Stage(Prove), FName(TEXT("Verdict")));
		for (const TPair<FName, int32>& Item : Game.State().Items) { TestTrue("Nothing of theirs is left over", Item.Value <= 0 || Item.Key == TEXT("ShapedCharges")); }
		Talk(Game, TEXT("VorgaAudience"));
		TestTrue("The Gilded Fang takes the player", IsDone(Game, Prove) && Game.State().IsInitiated(ESpectreFaction::GildedFang));
		TestTrue("Nothing is committed", Game.State().CommittedPath == ESpectrePath::None);
	}

	// The two jobs that can turn into a fight.
	FSpectreTestGame Game;
	Settle(Game, ESpectreEscapeMethod::Solo);
	ReachVorga(Game);
	Talk(Game, TEXT("RaxenJobs"), { TEXT("Debt"), TEXT("Accept"), TEXT("Leave") });
	Talk(Game, TEXT("NoodleStall"), { TEXT("Debt"), TEXT("Threaten") });
	TestEqual("A threat brings the guard", Game.Stage(TEXT("M5_3c_Debt")), FName(TEXT("Guard")));
	Dispatch(Game, { TEXT("Encounter.LowerLevels.StallGuard") });
	TestTrue("Who can be beaten", IsDone(Game, TEXT("M5_3c_Debt")));
	Talk(Game, TEXT("RaxenJobs"), { TEXT("Pit"), TEXT("Accept"), TEXT("Leave") });
	Talk(Game, TEXT("PitMaster"), { TEXT("Fang"), TEXT("Me") });
	TestEqual("The player's own name means the player's own fight", Game.Stage(TEXT("M5_3e_PitMatch")), FName(TEXT("Match")));
	Dispatch(Game, { TEXT("Encounter.Pit.Match") });
	TestEqual("Two jobs", Game.Stage(Prove), FName(TEXT("Verdict")));
	return true;
}

SPECTRE_TEST(FSpectreCommandStoryTest, "Coruscant.StrategicCommand")
bool FSpectreCommandStoryTest::RunTest(const FString&)
{
	using namespace SpectreCoruscantTests;
	for (const FName Recipient : { FName(TEXT("Senate")), FName(TEXT("Council")) })
	{
		FSpectreTestGame Game;
		Settle(Game, ESpectreEscapeMethod::RepublicSoldiers);
		Talk(Game, TEXT("ArenCrossroads"), { TEXT("Accept") });
		Talk(Game, TEXT("RuskHolocomm"));
		TestTrue("Rusk remembers his soldiers (GDD 20)", HasFlag(Game, TEXT("Rusk_SupportGiven")) && Game.State().Items.FindRef(TEXT("PlatedVest")) == 1);
		Talk(Game, TEXT("RuskHolocomm"));
		TestEqual("Once", Game.State().Items.FindRef(TEXT("Medpac")), 3);

		Talk(Game, TEXT("ArenReports"), { TEXT("Sighting") });
		TestFalse("Nobody can judge what they have not read", HasFlag(Game, TEXT("Command_FalseReportFound")));
		Talk(Game, TEXT("ReportConvoy"));
		Talk(Game, TEXT("ReportPatrol"));
		Talk(Game, TEXT("ReportSighting"));
		Talk(Game, TEXT("ArenReports"), { TEXT("Convoy") });
		TestEqual("The wrong report is not accepted", Game.Stage(Command), FName(TEXT("FalseReport")));
		Talk(Game, TEXT("ArenReports"), { TEXT("Sighting") });
		TestEqual("The right one is", Game.Stage(Command), FName(TEXT("CommandKey")));

		const bool bByForce = Recipient == TEXT("Council");
		Talk(Game, TEXT("AdjutantDoor"), { bByForce ? TEXT("Force") : TEXT("Calm"), TEXT("Tell") });
		if (bByForce) { Talk(Game, TEXT("CommandKeyDrawer")); }
		TestEqual("The key is back", Game.Stage(Command), FName(TEXT("Intelligence")));
		Talk(Game, TEXT("ArenDecision"), { Recipient });
		TestTrue("The player is an associate", IsDone(Game, Command) && Game.State().GetFaction(ESpectreFaction::RepublicStrategicCommand).bAffiliated);
		TestTrue("With no ending attached", Game.State().CommittedPath == ESpectrePath::None);
		TestEqual("The file went where it was sent", HasFlag(Game, TEXT("Intelligence_SharedWithSenate")), Recipient == TEXT("Senate"));

		Talk(Game, TEXT("ArenCrossroads"), { TEXT("Join"), TEXT("JoinCouncil") });
		TestEqual("Aren follows people who trust the Senate", Game.State().HasCompanion(TEXT("Aren")), Recipient == TEXT("Senate"));
		TestTrue("The four paths stay open", FSpectreStoryRules::CanInitiate(Game.State(), ESpectreFaction::Jedi).bAllowed && FSpectreStoryRules::CanInitiate(Game.State(), ESpectreFaction::NewOrder).bAllowed);
	}

	FSpectreTestGame Stranger;
	Settle(Stranger, ESpectreEscapeMethod::Solo);
	Talk(Stranger, TEXT("ArenCrossroads"), { TEXT("Accept") });
	Talk(Stranger, TEXT("RuskHolocomm"));
	TestFalse("Rusk has nothing to thank a stranger for", HasFlag(Stranger, TEXT("Rusk_SupportGiven")));
	return true;
}

SPECTRE_TEST(FSpectreBountyStoryTest, "Coruscant.BountyHunter")
bool FSpectreBountyStoryTest::RunTest(const FString&)
{
	using namespace SpectreCoruscantTests;
	{
		FSpectreTestGame Game;
		Settle(Game, ESpectreEscapeMethod::Solo);
		CloseContract(Game, TEXT("Tarin"), TEXT("Alive"));
		CloseContract(Game, TEXT("Vorn"), TEXT("Kill"));
		TestTrue("Two contracts commit to nothing", Game.State().CommittedPath == ESpectrePath::None);
		SaveAndReload(Game);
		CloseContract(Game, TEXT("Ghakko"), TEXT("Alive"));
		TestTrue("Tarin and Ghakko live, Vorn does not", Game.State().IsAlive(TEXT("Tarin")) && Game.State().IsAlive(TEXT("Ghakko")) && !Game.State().IsAlive(TEXT("VornKade")));
		TestEqual("The register is waiting", Game.Stage(Contracts), FName(TEXT("Register")));
		Talk(Game, TEXT("BountyBoard"), { TEXT("Wait") });
		TestTrue("It asks before it commits", Game.State().CommittedPath == ESpectrePath::None);
		Talk(Game, TEXT("BountyBoard"), { TEXT("Sign") });
		TestTrue("The player is a Bounty Hunter (GDD 20)", IsDone(Game, Contracts) && Game.State().CommittedPath == ESpectrePath::BountyHunter);
		TestTrue("The other doors are closed", Game.Quests->GetStatus(Trials) == ESpectreQuestStatus::Failed && !Game.Quests->CanStartQuest(Prove) && !Game.Quests->CanStartQuest(NewOrder) && !Game.Quests->CanStartQuest(Command) && !Game.Quests->CanStartQuest(Sith));
		TestEqual("The Senate has heard", Game.Stage(Invitation), FName(TEXT("Letter")));
		TestFalse("There was no free equipment", Game.State().Items.Contains(TEXT("PlatedVest")));
	}
	{
		FSpectreTestGame Game;
		Settle(Game, ESpectreEscapeMethod::Solo);
		CloseContract(Game, TEXT("Vorn"), TEXT("Alive"));
		Talk(Game, TEXT("BountyBoard"), { TEXT("Ghakko"), TEXT("Leave") });
		TakeTrials(Game, TEXT("Hold"));
		TestTrue("Joining anybody closes the board", Game.Quests->GetStatus(Contracts) == ESpectreQuestStatus::Failed && Game.Quests->GetStatus(TEXT("M5_5b_Ghakko")) == ESpectreQuestStatus::Failed);
		Game.Dialogue->StartDialogue(TEXT("BountyBoard"));
		TestEqual("And it says so", Game.Node(), FName(TEXT("Closed")));
	}
	FSpectreTestGame Accompanied;
	Settle(Accompanied, ESpectreEscapeMethod::JediPrisoner);
	Accompanied.Dialogue->StartDialogue(TEXT("BountyBoard"));
	TestEqual("Somebody with a friend is not independent", Accompanied.Node(), FName(TEXT("Closed")));
	return true;
}

SPECTRE_TEST(FSpectreInvitationTest, "Coruscant.SenatorsInvitation")
bool FSpectreInvitationTest::RunTest(const FString&)
{
	using namespace SpectreCoruscantTests;
	// GDD 5.6: any one of the five will do.
	const TPair<const TCHAR*, TFunction<void(FSpectreTestGame&)>> Ways[] = {
		{ TEXT("HowJedi"), [](FSpectreTestGame& Game) { TakeTrials(Game, TEXT("Hold")); } },
		{ TEXT("HowSith"), [](FSpectreTestGame& Game) { TakeSithTrial(Game, TEXT("Spare")); } },
		{ TEXT("HowOrder"), [](FSpectreTestGame& Game) { FoundNewOrder(Game, TEXT("SuraTerms"), {}, { TEXT("Terms") }); Talk(Game, TEXT("JoradNewOrder"), { TEXT("SignRylothBought") }); } },
		{ TEXT("HowFang"), [](FSpectreTestGame& Game)
			{
				ReachVorga(Game);
				Talk(Game, TEXT("RaxenJobs"), { TEXT("Shipment"), TEXT("Accept"), TEXT("Leave") });
				Dispatch(Game, { TEXT("Fang.ChargePlaced"), TEXT("Fang.ChargePlaced"), TEXT("Fang.ChargePlaced") });
				Talk(Game, TEXT("RaxenJobs"), { TEXT("Record"), TEXT("Accept"), TEXT("Leave") });
				Talk(Game, TEXT("PoliceTerminal"));
				Talk(Game, TEXT("VorgaAudience"));
			} },
		{ TEXT("HowCommand"), [](FSpectreTestGame& Game) { Evaluate(Game, TEXT("Senate")); } },
	};
	for (const TPair<const TCHAR*, TFunction<void(FSpectreTestGame&)>>& Way : Ways)
	{
		FSpectreTestGame Game;
		Settle(Game, ESpectreEscapeMethod::Solo);
		TestEqual("Somebody has to vouch for the player first", Game.Stage(Invitation), FName(TEXT("Introduction")));
		Way.Value(Game);
		TestEqual(FString::Printf(TEXT("%s brings the letter"), Way.Key), Game.Stage(Invitation), FName(TEXT("Letter")));

		bool bHeard = false;
		Game.Dialogue->StartDialogue(TEXT("OrlinLetter"));
		for (int32 Steps = 0; Game.Dialogue->IsActive() && Steps < 20; ++Steps)
		{
			bHeard |= Game.Node() == Way.Key;
			const TArray<const FSpectreDialogueChoice*> Choices = Game.Dialogue->GetAvailableChoices();
			if (Choices.IsEmpty()) { Game.Dialogue->Advance(); } else { Game.Dialogue->Choose(Choices[0]->ChoiceId, true); }
		}
		TestTrue(FString::Printf(TEXT("%s is how he heard"), Way.Key), bHeard);
		TestEqual("The letter is in hand", Game.State().Items.FindRef(TEXT("OrlinLetter")), 1);
		Talk(Game, TEXT("RaalTernDoor"));
		TestTrue("The Senate lets the player in", IsDone(Game, Invitation) && HasFlag(Game, TEXT("Senate_AccessGranted")));
	}
	return true;
}

SPECTRE_TEST(FSpectreAllInitiationsTest, "Coruscant.EveryInitiationBeforeCommitment")
bool FSpectreAllInitiationsTest::RunTest(const FString&)
{
	using namespace SpectreCoruscantTests;
	// GDD 20, multi-initiation, in the order the missions are numbered.
	FSpectreTestGame Game;
	Settle(Game, ESpectreEscapeMethod::Solo);
	TakeTrials(Game, TEXT("Open"));
	TakeSithTrial(Game, TEXT("Spare"));
	FoundNewOrder(Game, TEXT("NaliaTerms"), {}, { TEXT("Terms"), TEXT("Lease") });
	Talk(Game, TEXT("JoradNewOrder"), { TEXT("SignBothawuiLeased") });
	ReachVorga(Game);
	Talk(Game, TEXT("RaxenJobs"), { TEXT("Record"), TEXT("Accept"), TEXT("Leave") });
	Talk(Game, TEXT("PoliceTerminal"));
	Talk(Game, TEXT("RaxenJobs"), { TEXT("Shipment"), TEXT("Accept"), TEXT("Leave") });
	Dispatch(Game, { TEXT("Fang.ChargePlaced"), TEXT("Fang.ChargePlaced"), TEXT("Fang.ChargePlaced") });
	Talk(Game, TEXT("VorgaAudience"));
	Evaluate(Game, TEXT("Senate"));

	for (const ESpectreFaction Faction : { ESpectreFaction::Jedi, ESpectreFaction::Sith, ESpectreFaction::NewOrder, ESpectreFaction::GildedFang })
	{
		TestTrue("Initiated", Game.State().IsInitiated(Faction));
	}
	TestTrue("Affiliated", Game.State().GetFaction(ESpectreFaction::RepublicStrategicCommand).bAffiliated);
	TestTrue("And committed to nothing", Game.State().CommittedPath == ESpectrePath::None);
	for (const ESpectrePath Path : { ESpectrePath::Jedi, ESpectrePath::Sith, ESpectrePath::NewOrder, ESpectrePath::Criminal })
	{
		TestTrue("Every path can still be chosen", FSpectreStoryRules::CanCommit(Game.State(), Path).bAllowed);
	}
	SaveAndReload(Game);
	TestTrue("It survives a save", Game.State().IsInitiated(ESpectreFaction::GildedFang) && Game.State().NewOrder.BaseWorld == ESpectreBaseWorld::Bothawui);
	return true;
}

#endif
