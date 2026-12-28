// Star Wars: The Spectre - tests for Mandalore, the companions' own stories and the last mission of each path (GDD chapters 9 and 10, 3, 5.7, 6).

#include "Tests/SpectreAlignmentStory.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Armoury/SpectreArmouryRules.h"
#include "Armoury/SpectreArmourySubsystem.h"
#include "Story/SpectreStoryRules.h"

SPECTRE_TEST(FSpectreKadrAnswersTest, "Alignment.KadrNeedsTheEvidenceAndTheRightWords")
bool FSpectreKadrAnswersTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentTests;
	// GDD 9.2, 18: he comes along only if the evidence is still in the player's hands, or in the Senate's, and only for the right words.
	for (const ESpectreEvidenceRecipient Recipient : { ESpectreEvidenceRecipient::None, ESpectreEvidenceRecipient::RepublicSenate, ESpectreEvidenceRecipient::JediCouncil, ESpectreEvidenceRecipient::GildedFang })
	{
		const FString Who = FString::FromInt(static_cast<int32>(Recipient));
		const bool bShows = Recipient == ESpectreEvidenceRecipient::None || Recipient == ESpectreEvidenceRecipient::RepublicSenate;
		FSpectreTestGame Game;
		FinishPathMission(Game, ESpectrePath::Jedi, false, Recipient);
		TestTrue(Who + TEXT(": the road to Mandalore"), IsActive(Game, Road));
		CrossMandalore(Game);
		TestTrue(Who + TEXT(": the ring"), IsDone(Game, Road) && IsActive(Game, Second));
		FaceKadr(Game, WinKadr());
		TestEqual(Who + TEXT(": he comes along"), Game.State().HasCompanion(TEXT("Kadr")), bShows);
		TestTrue(Who + TEXT(": and is alive"), Game.State().IsAlive(TEXT("Kadr")) && IsDone(Game, Second) && IsActive(Game, Puppet));
		SaveAndReload(Game);
		TestEqual(Who + TEXT(": in the save as well"), Game.State().HasCompanion(TEXT("Kadr")), bShows);
	}
	// Every wrong word, with the evidence in hand.
	const TArray<TArray<FName>> Wrong = {
		{ TEXT("Kill") }, { TEXT("Spare"), TEXT("Keep") }, { TEXT("Spare"), TEXT("Show"), TEXT("Join") }, { TEXT("Spare"), TEXT("Show"), TEXT("Pay") },
		{ TEXT("Spare"), TEXT("Show"), TEXT("Own"), TEXT("Sith") }, { TEXT("Spare"), TEXT("Show"), TEXT("Own"), TEXT("Republic") },
		{ TEXT("Spare"), TEXT("Show"), TEXT("Own"), TEXT("Unknown"), TEXT("Order") }, { TEXT("Spare"), TEXT("Show"), TEXT("Own"), TEXT("Unknown"), TEXT("Stay") } };
	for (const TArray<FName>& Answers : Wrong)
	{
		const FString Which = Answers.Last().ToString();
		FSpectreTestGame Game;
		FinishPathMission(Game, ESpectrePath::Sith);
		CrossMandalore(Game);
		FaceKadr(Game, Answers);
		TestFalse(Which + TEXT(": he does not come"), Game.State().HasCompanion(TEXT("Kadr")));
		TestEqual(Which + TEXT(": whether he lives"), Game.State().IsAlive(TEXT("Kadr")), Which != TEXT("Kill"));
		TestTrue(Which + TEXT(": the story goes on"), IsDone(Game, Second) && IsActive(Game, Puppet));
	}
	// Whoever hunts alone does not get him either.
	FSpectreTestGame Game;
	FinishPathMission(Game, ESpectrePath::BountyHunter);
	SolveMandalore(Game, WinKadr());
	TestFalse("Not for a hunter", Game.State().HasCompanion(TEXT("Kadr")));
	TestTrue("Who finds the whistle", HasFlag(Game, TEXT("Mando_ArtefactFound")) && IsActive(Game, Alone));
	return true;
}

SPECTRE_TEST(FSpectreCheckpointsTest, "Alignment.WaysPastTheCheckpoints")
bool FSpectreCheckpointsTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentTests;
	const TArray<FName> Ways = { TEXT("Word"), TEXT("Pipes"), TEXT("Fight") };
	for (const FName Passage : Ways)
	{
		FSpectreTestGame Game;
		FinishPathMission(Game, ESpectrePath::Criminal);
		Talk(Game, TEXT("MandoLanding"));
		Dispatch(Game, { TEXT("Encounter.Mando.Field") });
		TestEqual("At the posts", Game.Stage(Road), FName(TEXT("Checkpoints")));
		if (Passage == TEXT("Fight")) { Talk(Game, TEXT("MandoRoadPost"), { TEXT("Fight") }); Dispatch(Game, { TEXT("Encounter.Mando.Road") }); }
		Talk(Game, TEXT("MandoRoadLever"), { TEXT("Pull") });
		TestTrue("The road", HasFlag(Game, TEXT("Mando_RoadOpen")));
		if (Passage == TEXT("Word")) { Talk(Game, TEXT("MandoBridgePost"), { TEXT("Word"), TEXT("Leave") }); TestFalse("Not without knowing it", HasFlag(Game, TEXT("Mando_BridgeOpen"))); Talk(Game, TEXT("MandoRoadHut")); }
		if (Passage == TEXT("Pipes")) { Talk(Game, TEXT("MandoPipes"), { TEXT("Walk") }); }
		else { Talk(Game, TEXT("MandoBridgePost"), { Passage }); }
		if (Passage == TEXT("Fight")) { TestTrue("They ring", HasFlag(Game, TEXT("Mando_BridgeAlarm"))); Dispatch(Game, { TEXT("Encounter.Mando.Bridge"), TEXT("Mando.BridgePassed") }); }
		TestEqual(Passage.ToString(), Game.Stage(Road), FName(TEXT("Compound")));
	}
	return true;
}

SPECTRE_TEST(FSpectreOneEndgameTest, "Alignment.OneMissionForEachPath")
bool FSpectreOneEndgameTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentTests;
	for (const TPair<ESpectrePath, FName>& Path : Endgames())
	{
		FSpectreTestGame Game;
		ReachEndgame(Game, Path.Key);
		TestTrue(Path.Value.ToString() + TEXT(": Mandalore is over"), IsDone(Game, Puppet));
		for (const TPair<ESpectrePath, FName>& Other : Endgames())
		{
			TestEqual(Path.Value.ToString() + TEXT(" / ") + Other.Value.ToString(), IsActive(Game, Other.Value), Other.Key == Path.Key);
			if (Other.Key != Path.Key) { TestFalse("Nor later", Game.Quests->StartQuest(Other.Value)); }
		}
		TestFalse("The siege needs the alliance", IsActive(Game, Siege) || Game.Quests->StartQuest(Siege));
	}
	return true;
}

SPECTRE_TEST(FSpectreChairTest, "Alignment.TheEmptyChair")
bool FSpectreChairTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentTests;
	const TArray<TPair<FName, const TCHAR*>> Levers = { { TEXT("Flood"), TEXT("Dam_Flooded") }, { TEXT("Rescue"), TEXT("Dam_Rescued") }, { TEXT("Parley"), TEXT("Dam_Parley") } };
	for (const TPair<FName, const TCHAR*>& Lever : Levers)
	{
		FSpectreTestGame Game;
		ReachEndgame(Game, ESpectrePath::Jedi);
		TestFalse("Rhyne fell in the pass", Game.State().IsAlive(SpectreCharacters::Rhyne));
		Game.Story->ChangeReputation(ESpectreFaction::RepublicStrategicCommand, 10);
		TakeTheDam(Game, Lever.Key);
		TestTrue(Lever.Value, HasFlag(Game, Lever.Value));
		TestEqual("Then home", Game.Stage(Chair), FName(TEXT("Officer")));
		Talk(Game, TEXT("HallSelan"), { TEXT("List"), TEXT("Stop"), TEXT("Trial") });
		Dispatch(Game, { TEXT("Encounter.Chair.Selan") });
		Talk(Game, TEXT("HallSelanJudged"), { Lever.Key == TEXT("Flood") ? FName(TEXT("Court")) : Lever.Key == TEXT("Rescue") ? FName(TEXT("Exile")) : FName(TEXT("Write")) });
		TestTrue("Selan lives with it", Game.State().IsAlive(TEXT("Selan")));
		SaveAndReload(Game);

		// Each of the three can be asked again after a wrong answer.
		Talk(Game, TEXT("ChairSeat"), { TEXT("Sit") });
		TestEqual("The Council comes first", Game.Stage(Chair), FName(TEXT("Masters")));
		Talk(Game, TEXT("MasterToll"), { TEXT("Ask"), TEXT("Force") });
		TestFalse("The Force is no answer", HasFlag(Game, TEXT("Chair_TollWon")));
		Talk(Game, TEXT("MasterToll"), { TEXT("Ask"), TEXT("You") });
		Talk(Game, TEXT("MasterBren"), { TEXT("Why"), TEXT("Again"), TEXT("Truth") });
		Talk(Game, TEXT("MasterDane"), { TEXT("Yes"), TEXT("Back"), TEXT("Nineteen") });
		TestTrue("All three", HasFlag(Game, TEXT("Chair_BrenWon")) && HasFlag(Game, TEXT("Chair_DaneWon")) && HasFlag(Game, TEXT("Chair_TollWon")));
		Talk(Game, TEXT("ChairSeat"), { TEXT("Sit") });
		TestTrue("Rhyne's successor", IsDone(Game, Chair) && HasFlag(Game, TEXT("Jedi_Grandmaster")) && HasFlag(Game, TEXT("Alignment_Completed")));
		TestFalse("No siege on the Temple", Game.State().HasFlag(SpectreTags::TempleSiege_Completed));
	}
	return true;
}

SPECTRE_TEST(FSpectreSiegeTest, "Alignment.RhyneDiesOnlyOnce")
bool FSpectreSiegeTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentTests;
	// GDD 10.1, 18: his death in the war and his death in the siege exclude each other, and only the early alliance leads to the siege.
	for (const FName Children : { FName(TEXT("Out")), FName(TEXT("Stay")) })
	{
		FSpectreTestGame Game;
		ReachEndgame(Game, ESpectrePath::Jedi, true);
		TestTrue("He lives, so the other mission begins", Game.State().IsAlive(SpectreCharacters::Rhyne) && IsActive(Game, Siege) && !IsActive(Game, Chair));
		BesiegeTemple(Game, Children);
		TestTrue("Beaten, not dead", Game.State().IsAlive(SpectreCharacters::Rhyne) && Game.Stage(Siege) == TEXT("Fallen"));
		SaveAndReload(Game);
		Talk(Game, TEXT("SiegeRhyneFallen"));
		TestTrue("The siege kills him", !Game.State().IsAlive(SpectreCharacters::Rhyne) && Game.State().HasFlag(SpectreTags::TempleSiege_Completed));
		TestEqual("What the state says about it", Game.State().Characters.FindRef(SpectreCharacters::Rhyne).Cause, FName(TEXT("TempleSiege")));
		Talk(Game, TEXT("SiegeThorne"), { TEXT("Now"), TEXT("Good") });
		TestTrue("Over", IsDone(Game, Siege) && HasFlag(Game, TEXT("Senate_CivilRule")) && HasFlag(Game, TEXT("Alignment_Completed")));
		TestFalse("Nobody is offered his chair", HasFlag(Game, TEXT("Jedi_Grandmaster")) || Game.Quests->StartQuest(Chair));
	}
	// In every other playthrough the siege is refused.
	for (const ESpectrePath Path : { ESpectrePath::Jedi, ESpectrePath::Sith, ESpectrePath::NewOrder })
	{
		FSpectreTestGame Game;
		ReachEndgame(Game, Path);
		TestFalse("Not without the alliance", Game.Story->ResolveTempleSiege());
		TestFalse("Nor its ending", Game.State().HasFlag(SpectreTags::TempleSiege_Completed));
	}
	return true;
}

SPECTRE_TEST(FSpectreSuccessionTest, "Alignment.TheThroneOfTheSith")
bool FSpectreSuccessionTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentTests;
	auto ToTheRivals = [](FSpectreTestGame& Game, bool bBoth)
	{
		Talk(Game, TEXT("CourtMalivarReport"));
		Talk(Game, TEXT("CourtRaxus"), { TEXT("Cells"), TEXT("Red"), TEXT("Expose") });
		Talk(Game, TEXT("CourtMorrow"), { TEXT("Orders"), TEXT("Fewer"), TEXT("One") });
		if (bBoth) { Talk(Game, TEXT("CourtVane"), { TEXT("Boy"), TEXT("Sorry"), TEXT("Eleven") }); }
		Dispatch(Game, { TEXT("Encounter.Court.Trial") });
		Talk(Game, TEXT("CourtTable"), { TEXT("Korriban") });
	};
	auto ToTheThrone = [this](FSpectreTestGame& Game)
	{
		TestEqual("The throne room", Game.Stage(Shadow), FName(TEXT("Throne")));
		Talk(Game, TEXT("CourtThrone"), { TEXT("Alone"), TEXT("Yes") });
		Dispatch(Game, { TEXT("Encounter.Court.Malivar"), TEXT("Encounter.Court.Storm") });
		TestTrue("He is beaten, and lives until the throne is taken", Game.State().IsAlive(SpectreCharacters::Malivar));
		Talk(Game, TEXT("CourtThroneTaken"), { TEXT("Sit") });
		TestTrue("The Emperor is dead", !Game.State().IsAlive(SpectreCharacters::Malivar) && IsDone(Game, Shadow) && HasFlag(Game, TEXT("Sith_Emperor")));
	};
	{
		// By blade alone.
		FSpectreTestGame Game;
		ReachEndgame(Game, ESpectrePath::Sith);
		Talk(Game, TEXT("CourtMalivarReport"));
		Talk(Game, TEXT("CourtRaxus"), { TEXT("Duel") });
		TestTrue("A duel", HasFlag(Game, TEXT("Court_RaxusDuel")));
		Dispatch(Game, { TEXT("Encounter.Court.Raxus") });
		Talk(Game, TEXT("CourtRaxusFallen"));
		TestTrue("Raxus fell", !Game.State().IsAlive(TEXT("Raxus")) && Game.Stage(Shadow) == TEXT("Allies"));
		Talk(Game, TEXT("CourtVane"), { TEXT("Boy"), TEXT("Sorry"), TEXT("Eleven") });
		Talk(Game, TEXT("CourtTable"), { TEXT("Korriban") });
		Dispatch(Game, { TEXT("Encounter.Court.Trial") });
		Game.Dialogue->StartDialogue(TEXT("CourtTable"));
		for (const FName Place : { FName(TEXT("Yards")), FName(TEXT("Mines")), FName(TEXT("Korriban")) })
		{
			TestEqual("Not until the right answer", Game.Stage(Shadow), FName(TEXT("Trial")));
			while (Game.Dialogue->IsActive() && Game.Dialogue->GetAvailableChoices().IsEmpty()) { Game.Dialogue->Advance(); }
			Game.Dialogue->Choose(Place, true);
		}
		while (Game.Dialogue->IsActive()) { Game.Dialogue->Advance(); }
		TestTrue("Rhyne comes himself", Game.State().IsAlive(SpectreCharacters::Rhyne) && Game.Stage(Shadow) == TEXT("Stair"));
		Talk(Game, TEXT("CourtRhyne"), { TEXT("Fight") });
		Dispatch(Game, { TEXT("Encounter.Court.Rhyne") });
		Talk(Game, TEXT("CourtVorun"), { TEXT("Duel") });
		Dispatch(Game, { TEXT("Encounter.Court.Vorun") });
		Talk(Game, TEXT("CourtVorunFallen"));
		Talk(Game, TEXT("CourtShyrra"), { TEXT("Duel") });
		Dispatch(Game, { TEXT("Encounter.Court.Shyrra") });
		Talk(Game, TEXT("CourtShyrraFallen"));
		TestTrue("Nobody left", !Game.State().IsAlive(TEXT("Vorun")) && !Game.State().IsAlive(TEXT("Shyrra")));
		SaveAndReload(Game);
		ToTheThrone(Game);
	}
	{
		// By words: the rival exposed, the teacher sent away, the lady outplayed.
		FSpectreTestGame Game;
		ReachEndgame(Game, ESpectrePath::Sith);
		ToTheRivals(Game, true);
		TestTrue("Raxus lives", Game.State().IsAlive(TEXT("Raxus")) && HasFlag(Game, TEXT("Court_RaxusExposed")));
		TestTrue("Both commanders", HasFlag(Game, TEXT("Court_MorrowWon")) && HasFlag(Game, TEXT("Court_VaneWon")));
		Talk(Game, TEXT("CourtRhyne"), { TEXT("Fight") });
		Dispatch(Game, { TEXT("Encounter.Court.Rhyne") });
		Talk(Game, TEXT("CourtVorun"), { TEXT("Exile"), TEXT("Serve"), TEXT("Duel") });
		TestTrue("Vorun is settled one way or the other", Game.Stage(Shadow) == TEXT("Lady") || HasFlag(Game, TEXT("Court_VorunDuel")));
		if (HasFlag(Game, TEXT("Court_VorunDuel"))) { Dispatch(Game, { TEXT("Encounter.Court.Vorun") }); Talk(Game, TEXT("CourtVorunFallen")); }
		Talk(Game, TEXT("CourtShyrra"), { TEXT("Move"), TEXT("Both") });
		TestTrue("Outplayed", HasFlag(Game, TEXT("Court_ShyrraOutplayed")) && Game.State().IsAlive(TEXT("Shyrra")));
		ToTheThrone(Game);
	}
	return true;
}

SPECTRE_TEST(FSpectreNewWayTest, "Alignment.TheNewOrdersLastNight")
bool FSpectreNewWayTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentTests;
	{
		FSpectreTestGame Game;
		ReachEndgame(Game, ESpectrePath::NewOrder);
		const int32 Credits = Game.State().Credits;
		BuildTheWay(Game, { TEXT("Open"), TEXT("Elected"), TEXT("Neutral"), TEXT("Shared"), TEXT("Civilian") }, { TEXT("Training"), TEXT("Archive"), TEXT("Dormitory"), TEXT("Hall"), TEXT("Hangar"), TEXT("Embassy"), TEXT("Infirmary") });
		TestTrue("Five decisions", HasFlag(Game, TEXT("Way_Open")) && HasFlag(Game, TEXT("Way_Elected")) && HasFlag(Game, TEXT("Way_Neutral")) && HasFlag(Game, TEXT("Way_Shared")) && HasFlag(Game, TEXT("Way_Civilian")));
		TestFalse("Not both answers", HasFlag(Game, TEXT("Way_Founder")) || HasFlag(Game, TEXT("Way_Controlled")));
		TestFalse("The money ran out", HasFlag(Game, TEXT("Built_Infirmary")));
		TestTrue("Which was never the player's", Game.State().NewOrder.Fund < 2000 && Game.State().Credits == Credits);
		TestTrue("They stay", HasFlag(Game, TEXT("Mentor_Jedi")) && HasFlag(Game, TEXT("Mentor_Sith")) && HasFlag(Game, TEXT("Mentor_Hermit")) && HasFlag(Game, TEXT("Staff_Pilot")) && HasFlag(Game, TEXT("Staff_Envoy")));
		SaveAndReload(Game);
		HoldTheNight(Game);
		Talk(Game, TEXT("WayJorad"), { TEXT("Count"), TEXT("Vote"), TEXT("Sign") });
		TestTrue("Still here", IsDone(Game, Way) && HasFlag(Game, TEXT("NewOrder_BaseDefended")) && HasFlag(Game, TEXT("Alignment_Completed")));
	}
	{
		// Nobody can stay where there is no room for them.
		FSpectreTestGame Game;
		ReachEndgame(Game, ESpectrePath::NewOrder);
		BuildTheWay(Game, { TEXT("Controlled"), TEXT("Founder"), TEXT("Intervene"), TEXT("Restricted"), TEXT("Internal") }, { TEXT("Training") });
		TestTrue("Only the Jedi", HasFlag(Game, TEXT("Mentor_Jedi")) && !HasFlag(Game, TEXT("Mentor_Sith")) && !HasFlag(Game, TEXT("Mentor_Hermit")));
		TestEqual("One is not enough", Game.Stage(Way), FName(TEXT("Build")));
	}
	return true;
}

SPECTRE_TEST(FSpectreNewBossTest, "Alignment.TheHouseOfTheGildedFang")
bool FSpectreNewBossTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentTests;
	for (const bool bWords : { true, false })
	{
		FSpectreTestGame Game;
		ReachEndgame(Game, ESpectrePath::Criminal);
		Talk(Game, TEXT("BossVorgaReport"));
		Dispatch(Game, { TEXT("Encounter.Boss.Raid"), TEXT("Encounter.Boss.Stairs") });
		Talk(Game, TEXT("BossStudyDesk"), { TEXT("Open") });
		Talk(Game, TEXT("BossStudyLetter"), { TEXT("Read") });
		if (bWords) { Talk(Game, TEXT("BossQuill"), { TEXT("Show") }); Talk(Game, TEXT("BossOdo"), { TEXT("Show") }); }
		Talk(Game, TEXT("BossCounting"), { bWords ? FName(TEXT("Families")) : FName(TEXT("Quiet")) });
		Talk(Game, TEXT("BossVorgaFace"));
		TestEqual("She pulls the cord", Game.Stage(Boss), FName(TEXT("Fight")));
		Dispatch(Game, { TEXT("Encounter.Boss.Vorga") });
		TestFalse("Vorga is dead", Game.State().IsAlive(SpectreCharacters::Vorga));
		Talk(Game, TEXT("BossHeirs"), { TEXT("Accept"), TEXT("Fight") });
		TestEqual("Who follows without a fight", HasFlag(Game, TEXT("Fang_LieutenantsAccepted")), bWords);
		if (!bWords) { TestEqual("The old way", Game.Stage(Boss), FName(TEXT("Brawl"))); Dispatch(Game, { TEXT("Encounter.Boss.Lieutenants") }); }
		Talk(Game, TEXT("BossChair"), { bWords ? FName(TEXT("Disciplined")) : FName(TEXT("Commercial")) });
		TestTrue("The new boss", IsDone(Game, Boss) && HasFlag(Game, TEXT("Alignment_Completed")) && HasFlag(Game, bWords ? TEXT("Fang_Disciplined") : TEXT("Fang_Commercial")));
	}
	return true;
}

SPECTRE_TEST(FSpectreRegisterTest, "Alignment.TheDeadRegister")
bool FSpectreRegisterTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentTests;
	AddExpectedErrorPlain(TEXT("Queued a revenge mission"), EAutomationExpectedErrorFlags::Contains, 0);
	for (const bool bKind : { true, false })
	{
		FSpectreTestGame Game;
		ReachEndgame(Game, ESpectrePath::BountyHunter);
		if (!bKind) { SmuggleFriends(Game, { TEXT("Tovan"), TEXT("Nira") }); }
		TestEqual("Friends from before", Game.State().PendingRevengeTargets.Num(), bKind ? 0 : 2);
		HuntTheFour(Game, bKind, bKind ? TEXT("Capture") : TEXT("Kill"));
		// GDD 10.5: three of the four die in every playthrough, and Talven only if the player is too late.
		TestTrue("Orlin and Selka", !Game.State().IsAlive(TEXT("Orlin")) && !Game.State().IsAlive(TEXT("Selka")));
		TestEqual("Talven", Game.State().IsAlive(TEXT("Rusk")), bKind);
		TestEqual("Their killers", Game.State().IsAlive(TEXT("Varko")) && Game.State().IsAlive(TEXT("Kell")) && Game.State().IsAlive(TEXT("Marren")) && Game.State().IsAlive(TEXT("Drel")), bKind);
		SaveAndReload(Game);
		if (!bKind)
		{
			TestEqual("Not finished yet", Game.Stage(Alone), FName(TEXT("Friends")));
			TestFalse("Nor avenged", HasFlag(Game, TEXT("BountyHunter_RevengeComplete")));
			Talk(Game, TEXT("DeadRegister"), { TEXT("Next") });
			TestTrue("Every friend is on it", Game.State().PendingRevengeTargets.IsEmpty() && !Game.State().IsAlive(TEXT("Tovan")) && !Game.State().IsAlive(TEXT("Nira")));
			Dispatch(Game, { TEXT("Encounter.Scrap.Friends") });
		}
		TestEqual("Nobody left on it", Game.Stage(Alone), FName(TEXT("Close")));
		Talk(Game, TEXT("DeadRegister"), { TEXT("Down") });
		TestTrue("Closed", IsDone(Game, Alone) && HasFlag(Game, TEXT("BountyHunter_RevengeComplete")) && HasFlag(Game, TEXT("Alignment_Completed")));
		TestTrue("And still alone", Game.State().ActiveParty.IsEmpty());
	}
	return true;
}

namespace SpectreAlignmentTests
{
	/** One of the ten: who, their quest, what is said and done in order, and the ways it can end. */
	struct FCompanionStory
	{
		FName Who;
		FName Quest;
		TArray<FName> Talks;
		TArray<FName> Events;
		FName Decision;
		TMap<FName, FName> Endings;
	};

	inline TArray<FCompanionStory> CompanionStories()
	{
		return {
			{ TEXT("Tovan"), TEXT("C1_WeightOfTheCode"), { TEXT("CodeIlka"), TEXT("CodeList") }, { TEXT("Encounter.Old.List") }, TEXT("CodeBren"), { { TEXT("Expose"), TEXT("Code_Exposed") }, { TEXT("Accept"), TEXT("Code_Accepted") }, { TEXT("Neither"), TEXT("Code_LeftBoth") } } },
			{ TEXT("Mira"), TEXT("C2_TheUncounted"), { TEXT("PatientOld"), TEXT("PatientYoung"), TEXT("PatientSilent"), TEXT("UncountedReports") }, {}, TEXT("UncountedDecide"), { { TEXT("Publish"), TEXT("Uncounted_Published") }, { TEXT("Quiet"), TEXT("Uncounted_Quiet") } } },
			{ TEXT("Nira"), TEXT("C3_SithWithoutMaster"), { TEXT("NiraLetter") }, { TEXT("Encounter.Old.Collectors") }, TEXT("NiraDecide"), { { TEXT("Overthrow"), TEXT("Nira_AgainstVorun") }, { TEXT("Independent"), TEXT("Nira_Independent") }, { TEXT("Loyal"), TEXT("Nira_Loyal") } } },
			{ TEXT("Aren"), TEXT("C4_CivilianChain"), { TEXT("ChainReelOne"), TEXT("ChainReelTwo"), TEXT("ChainReelThree") }, { TEXT("Encounter.Old.Relay") }, TEXT("ChainDecide"), { { TEXT("Senate"), TEXT("Chain_Senate") }, { TEXT("Council"), TEXT("Chain_Council") }, { TEXT("Leverage"), TEXT("Chain_Leverage") } } },
			{ TEXT("Sella"), TEXT("C5_DebtInTheDark"), { TEXT("PawnSlate") }, { TEXT("Encounter.Old.Crew") }, TEXT("SellaDecide"), { { TEXT("Reclaim"), TEXT("Debt_NetworkTaken") }, { TEXT("Burn"), TEXT("Debt_NetworkBurned") } } },
			{ TEXT("Raxen"), TEXT("C6_LastSafehouse"), {}, { TEXT("Safehouse.BoxFound"), TEXT("Safehouse.BoxFound"), TEXT("Safehouse.BoxFound"), TEXT("Encounter.Old.Trackers") }, TEXT("RaxenDecide"), { { TEXT("Close"), TEXT("Safehouse_Closed") }, { TEXT("Turn"), TEXT("Safehouse_Turned") }, { TEXT("Vorga"), TEXT("Safehouse_Sold") } } },
			{ TEXT("Juno"), TEXT("C7_FlightPlan"), { TEXT("FlightTeck"), TEXT("FlightPhoto") }, { TEXT("Encounter.Old.Squadron") }, TEXT("FlightDecide"), { { TEXT("Named"), TEXT("Flight_Named") }, { TEXT("Unnamed"), TEXT("Flight_Unnamed") }, { TEXT("Bury"), TEXT("Flight_Buried") } } },
			{ TEXT("Brakk"), TEXT("C8_LastContract"), { TEXT("RelicRunes") }, { TEXT("Encounter.Old.Hunters") }, TEXT("RelicDecide"), { { TEXT("Return"), TEXT("Relic_Returned") }, { TEXT("Sell"), TEXT("Relic_Sold") }, { TEXT("Destroy"), TEXT("Relic_Destroyed") } } },
			{ TEXT("Kadr"), TEXT("C9_NoOnesCommand"), { TEXT("ClansDral") }, { TEXT("Encounter.Old.Sellers") }, TEXT("ClansDecide"), { { TEXT("United"), TEXT("Clans_United") }, { TEXT("Apart"), TEXT("Clans_Apart") }, { TEXT("Home"), TEXT("Clans_Home") } } },
			{ TEXT("Elo"), TEXT("C10_ShapeOfBelief"), { TEXT("BeliefOld"), TEXT("BeliefNew") }, {}, TEXT("BeliefJorad"), { { TEXT("Open"), TEXT("Belief_Open") }, { TEXT("Doctrine"), TEXT("Belief_Doctrine") } } } };
	}
}

SPECTRE_TEST(FSpectreCompanionStoriesTest, "Alignment.TenCompanionStories")
bool FSpectreCompanionStoriesTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentTests;
	FSpectreTestGame Game;
	SpectreCommitmentTests::ReachEvidence(Game);
	SpectreCommitmentTests::Join(Game, ESpectreFaction::NewOrder);
	Game.Saves->SaveToSlot(TEXT("Before"));
	for (const FCompanionStory& Story : CompanionStories())
	{
		for (const TPair<FName, FName>& Ending : Story.Endings)
		{
			const FString Name = Story.Quest.ToString() + TEXT("/") + Ending.Key.ToString();
			Game.Saves->LoadFromSlot(TEXT("Before"), false);
			TestFalse(Name + TEXT(": not without them"), Game.Quests->StartQuest(Story.Quest));
			if (Story.Who == TEXT("Kadr")) { Game.Story->SpareCharacter(TEXT("Kadr"), TEXT("Mandalore")); }
			TestTrue(Name + TEXT(": they come along"), Game.State().HasCompanion(Story.Who) || Game.Story->RecruitCompanion(Story.Who));
			Talk(Game, FName(TEXT("Flat") + Story.Who.ToString()), { TEXT("Trouble"), TEXT("Go") });
			TestTrue(Name + TEXT(": begins at home"), IsActive(Game, Story.Quest));
			const int32 Loyalty = Game.State().Companions.FindRef(Story.Who).Loyalty;
			for (const FName Conversation : Story.Talks) { Talk(Game, Conversation, { TEXT("Who") }); }
			Dispatch(Game, Story.Events);
			Talk(Game, Story.Decision, { Ending.Key, TEXT("True") });
			TestTrue(Name + TEXT(": ends"), IsDone(Game, Story.Quest) && HasFlag(Game, *Ending.Value.ToString()));
			TestTrue(Name + TEXT(": is felt"), Game.State().Companions.FindRef(Story.Who).Loyalty != Loyalty || Ending.Key == TEXT("Leverage") || Ending.Key == TEXT("Sell") || Ending.Key == TEXT("Vorga") || Ending.Key == TEXT("Doctrine"));
			for (const TPair<FName, FName>& Other : Story.Endings) { if (Other.Key != Ending.Key) { TestFalse(Name + TEXT(": only one ending"), HasFlag(Game, *Other.Value.ToString())); } }
			Talk(Game, FName(TEXT("Flat") + Story.Who.ToString()), { TEXT("Leave") });
		}
	}
	return true;
}

SPECTRE_TEST(FSpectreRecruitmentTest, "Alignment.ThreeRecruitments")
bool FSpectreRecruitmentTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentTests;
	FSpectreTestGame Game;
	SpectreCoruscantTests::Settle(Game, ESpectreEscapeMethod::Solo);
	Talk(Game, TEXT("MiraTemple"), { TEXT("Need"), TEXT("Accept") });
	TestTrue("Mira's bandages", IsActive(Game, TEXT("C0_Bandages")));
	Dispatch(Game, { TEXT("Mira.CrateTaken"), TEXT("Mira.CrateTaken"), TEXT("Mira.CrateTaken") });
	Talk(Game, TEXT("MiraClinic"), { TEXT("Join") });
	TestTrue("Mira", Game.State().HasCompanion(TEXT("Mira")) && IsDone(Game, TEXT("C0_Bandages")));

	Talk(Game, TEXT("BrakkPit"), { TEXT("Hunting"), TEXT("Horn"), TEXT("Accept") });
	TestTrue("Brakk's horn", IsActive(Game, TEXT("C0_TheHorn")));
	Game.Story->GrantCredits(2000);
	const int32 Credits = Game.State().Credits;
	Talk(Game, TEXT("PawnSlate"), { TEXT("Horn"), TEXT("Pay") });
	TestEqual("Paid for", Credits - Game.State().Credits, 1200);
	Talk(Game, TEXT("BrakkPit"), { TEXT("Stop"), TEXT("Come") });
	Talk(Game, TEXT("BrakkPit"), { TEXT("Come"), TEXT("Thank") });
	TestTrue("Brakk", Game.State().HasCompanion(TEXT("Brakk")) && IsDone(Game, TEXT("C0_TheHorn")));

	Talk(Game, TEXT("EloPrint"), { TEXT("Need"), TEXT("Who"), TEXT("Accept") });
	TestFalse("Elo does not know a stranger", IsActive(Game, TEXT("C0_OneLine")));
	SpectreCommitmentTests::Join(Game, ESpectreFaction::NewOrder);
	Talk(Game, TEXT("EloPrint"), { TEXT("Need"), TEXT("Who"), TEXT("Accept") });
	TestTrue("Elo's line", IsActive(Game, TEXT("C0_OneLine")));
	Talk(Game, TEXT("EloCandle"), { TEXT("Take") });
	Talk(Game, TEXT("EloPrint"), { TEXT("Join") });
	TestTrue("Elo", Game.State().HasCompanion(TEXT("Elo")) && IsDone(Game, TEXT("C0_OneLine")));

	// The horn can also be taken without paying.
	FSpectreTestGame Thief;
	SpectreCoruscantTests::Settle(Thief, ESpectreEscapeMethod::Solo);
	Talk(Thief, TEXT("BrakkPit"), { TEXT("Hunting"), TEXT("Horn"), TEXT("Accept") });
	Talk(Thief, TEXT("PawnSlate"), { TEXT("Horn"), TEXT("Threaten") });
	Dispatch(Thief, { TEXT("Encounter.Old.Pawn") });
	Talk(Thief, TEXT("PawnHorn"));
	TestTrue("Taken", HasFlag(Thief, TEXT("Horn_Stolen")) && Thief.Stage(TEXT("C0_TheHorn")) == TEXT("Return"));
	return true;
}

SPECTRE_TEST(FSpectreTeachingsTest, "Alignment.TeachingsBelongToAPath")
bool FSpectreTeachingsTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentTests;
	auto Learnable = [](const FSpectreTestGame& Game)
	{
		const USpectreArmourySubsystem* Armoury = Game.Story->GetGameInstance()->GetSubsystem<USpectreArmourySubsystem>();
		TArray<FName> Names;
		for (const FSpectreTeaching& Teaching : Armoury->GetEconomy().Teachings) { if (Armoury->CanLearn(Teaching.TeachingId)) { Names.Add(Teaching.TeachingId); } }
		return Names;
	};
	auto Counted = [](const FSpectreTestGame& Game, ESpectrePath Path)
	{
		int32 Count = 0;
		for (const FSpectreTeaching& Teaching : Game.Story->GetGameInstance()->GetSubsystem<USpectreArmourySubsystem>()->GetEconomy().Teachings) { Count += Teaching.Paths.Contains(Path) ? 1 : 0; }
		return Count;
	};
	{
		FSpectreTestGame Game;
		SpectreCoruscantTests::Settle(Game, ESpectreEscapeMethod::Solo);
		TestEqual("Nothing before a path is chosen", Learnable(Game).Num(), 0);
		// GDD 5.7: the New Order's is by far the broadest, and a hunter has none.
		TestTrue("The broadest", Counted(Game, ESpectrePath::NewOrder) >= 3 * Counted(Game, ESpectrePath::Jedi) && Counted(Game, ESpectrePath::Jedi) >= 3);
		TestEqual("None for a hunter", Counted(Game, ESpectrePath::BountyHunter), 0);
	}
	{
		FSpectreTestGame Game;
		FinishPathMission(Game, ESpectrePath::BountyHunter);
		TestEqual("A hunter learns nothing", Learnable(Game).Num(), 0);
	}
	FSpectreTestGame Game;
	ReachEndgame(Game, ESpectrePath::NewOrder);
	USpectreArmourySubsystem* Armoury = Game.Story->GetGameInstance()->GetSubsystem<USpectreArmourySubsystem>();
	TestTrue("Only what needs no room", Learnable(Game).Contains(TEXT("Way_Breath")) && !Learnable(Game).Contains(TEXT("Way_Wall")));
	BuildTheWay(Game, { TEXT("Open"), TEXT("Elected"), TEXT("Neutral"), TEXT("Shared"), TEXT("Civilian") }, { TEXT("Training"), TEXT("Archive"), TEXT("Dormitory") });
	TestTrue("Rooms and mentors open more", Learnable(Game).Contains(TEXT("Way_Wall")) && Learnable(Game).Contains(TEXT("Way_Sea")) && Learnable(Game).Contains(TEXT("Way_First")));
	TestFalse("In their order", Armoury->Learn(TEXT("Way_Wait")));
	TestFalse("Nor another path's", Armoury->Learn(TEXT("Jedi_Soresu")));
	const FSpectreOutfit Before = Armoury->MakeOutfit();
	int32 Lessons = Armoury->GetLessonsLeft();
	TestTrue("There are lessons, but not for everything", Lessons >= 4 && Lessons < Counted(Game, ESpectrePath::NewOrder));
	TestTrue("Learned", Armoury->Learn(TEXT("Way_Wall")) && Armoury->Learn(TEXT("Way_Wait")) && !Armoury->Learn(TEXT("Way_Wall")));
	TestEqual("Each costs one", Armoury->GetLessonsLeft(), Lessons - 2);
	const FSpectreOutfit After = Armoury->MakeOutfit();
	TestTrue("And is felt in a fight", After.Guard > Before.Guard && After.Parry > Before.Parry);
	SaveAndReload(Game);
	TestEqual("Remembered", Game.State().Teachings.Num(), 2);
	while (!Learnable(Game).IsEmpty()) { Armoury->Learn(Learnable(Game)[0]); }
	TestEqual("Until there is no lesson left", Armoury->GetLessonsLeft(), 0);
	return true;
}

#endif
