// Star Wars: The Spectre - the investigation, played through on the story level (GDD 6 - 8.1, 20).

#include "Tests/SpectreInvestigationStory.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Story/SpectreCast.h"
#include "Story/SpectreStoryRules.h"

SPECTRE_TEST(FSpectreDelegationTest, "Investigation.TheDelegationIsHeard")
bool FSpectreDelegationTest::RunTest(const FString&)
{
	using namespace SpectreInvestigationTests;
	FSpectreTestGame Game;
	ReachSenate(Game);
	TestTrue("The Senate's door leads on", IsActive(Game, Delegation));
	Dispatch(Game, { TEXT("Delegation.Arrived") });
	Talk(Game, TEXT("OrlinWelcome"));
	Talk(Game, TEXT("ThorneOversight"), { TEXT("Jedi"), TEXT("Agree") });
	Talk(Game, TEXT("BeranDelegation"));
	Talk(Game, TEXT("BeranDelegation"));
	Talk(Game, TEXT("OrlinCharge"));
	TestEqual("Nobody is skipped, and nobody counts twice", Game.Stage(Delegation), FName(TEXT("Introductions")));
	Talk(Game, TEXT("SuraDelegation"));
	Talk(Game, TEXT("TernSecurity"));
	TestEqual("Senator Veyr is part of it", Game.Stage(Delegation), FName(TEXT("Introductions")));
	Talk(Game, TEXT("VeyrProgress"));
	TestEqual("Everybody has been heard", Game.Stage(Delegation), FName(TEXT("Charge")));
	Talk(Game, TEXT("OrlinCharge"));
	TestTrue("On to the wreck", IsDone(Game, Delegation) && IsActive(Game, Passage));

	// GDD 6.1: what the player says to Senator Thorne decides a later ending.
	for (const TPair<FName, bool>& Answer : { TPair<FName, bool>(TEXT("Agree"), true), TPair<FName, bool>(TEXT("Unsure"), false), TPair<FName, bool>(TEXT("Defend"), false), TPair<FName, bool>(TEXT("Insult"), false) })
	{
		FSpectreTestGame Other;
		ReachSenate(Other);
		HearDelegation(Other, { TEXT("Jedi"), Answer.Key });
		TestEqual(FString::Printf(TEXT("Eligible after %s"), *Answer.Key.ToString()), HasFlag(Other, TEXT("SenateAlliance_Eligible")), Answer.Value);
		if (HasFlag(Other, TEXT("Thorne_Offended")))
		{
			Talk(Other, TEXT("ThorneOversight"), { TEXT("Agree") });
			TestFalse("An insult is not taken back", HasFlag(Other, TEXT("SenateAlliance_Eligible")));
		}
	}
	return true;
}

SPECTRE_TEST(FSpectrePassageTest, "Investigation.FourWaysToTheWreck")
bool FSpectrePassageTest::RunTest(const FString&)
{
	using namespace SpectreInvestigationTests;
	struct FWay { FName Dialogue; TArray<FName> Choices; const TCHAR* Flag; int32 Cost; };
	const TArray<FWay> Ways = {
		{ TEXT("BrokerPassage"), { TEXT("Haggle"), TEXT("PayLess") }, TEXT("Passage_Broker"), 150 },
		{ TEXT("JunoPassage"), { TEXT("Fly"), TEXT("Wreck"), TEXT("Family"), TEXT("Go") }, TEXT("Passage_Juno"), 0 },
		{ TEXT("GuardPassage"), { TEXT("Light"), TEXT("Relieve") }, TEXT("Passage_Escort"), 0 },
		{ TEXT("ShuttleCrate"), { TEXT("Hide") }, TEXT("Passage_Stowaway"), 0 },
	};
	for (const FWay& Way : Ways)
	{
		FSpectreTestGame Game;
		ReachSenate(Game);
		HearDelegation(Game);
		Game.Story->GrantCredits(1000);
		const int32 Before = Game.State().Credits;
		Talk(Game, Way.Dialogue, Way.Choices);
		TestTrue(FString::Printf(TEXT("%s gets there"), Way.Flag), HasFlag(Game, Way.Flag) && IsDone(Game, Passage) && IsActive(Game, Wreck));
		TestEqual("What it cost", Before - Game.State().Credits, Way.Cost);
		for (const FWay& Other : Ways) { TestTrue("One way in only", Other.Flag == Way.Flag || !HasFlag(Game, Other.Flag)); }
	}

	// GDD 6.2: the captain can be asked to stay.
	FSpectreTestGame Game;
	ReachSenate(Game);
	HearDelegation(Game);
	Talk(Game, TEXT("JunoPassage"), { TEXT("Fly"), TEXT("Wreck"), TEXT("Know"), TEXT("Crew") });
	TestTrue("Juno comes along", Game.State().FindCompanion(FName(TEXT("Juno"))) && Game.State().FindCompanion(FName(TEXT("Juno")))->bRecruited && IsActive(Game, Wreck));
	return true;
}

SPECTRE_TEST(FSpectreQuarrelTest, "Investigation.TheQuarrelAboardTheHarrower")
bool FSpectreQuarrelTest::RunTest(const FString&)
{
	using namespace SpectreInvestigationTests;
	// GDD 6.3: it only happens with both of them there, and then it cannot be avoided.
	for (const bool bWithTovan : { true, false })
	{
		FSpectreTestGame Game;
		const ESpectrePath Lost = bWithTovan ? ESpectrePath::Sith : ESpectrePath::Jedi;
		if (bWithTovan)
		{
			ReachSenate(Game, true);
		}
		else
		{
			SpectreCoruscantTests::Settle(Game, ESpectreEscapeMethod::Solo);
			SpectreCoruscantTests::TakeTrials(Game, TEXT("Hold"));
			Talk(Game, TEXT("OrlinLetter"));
			Talk(Game, TEXT("RaalTernDoor"));
		}
		TestTrue("The path is open before", FSpectreStoryRules::CanCommit(Game.State(), Lost).bAllowed);
		HearDelegation(Game);
		Talk(Game, TEXT("ShuttleCrate"));
		TestTrue("Both can be recruited", Game.Story->RecruitCompanion(SpectreCharacters::Tovan) && Game.Story->RecruitCompanion(SpectreCharacters::Nira));
		Game.Story->SetActiveParty({ SpectreCharacters::Tovan, SpectreCharacters::Nira });
		SearchWreck(Game);
		TestEqual("They quarrel", Game.Stage(Wreck), FName(TEXT("Quarrel")));
		Talk(Game, TEXT("HarrowerLog"));
		TestEqual("The log does not get around it", Game.Stage(Wreck), FName(TEXT("Quarrel")));
		Talk(Game, TEXT("HarrowerQuarrel"), { TEXT("Stop"), bWithTovan ? TEXT("Tovan") : TEXT("Nira") });
		TestEqual("There is no third answer", Game.Stage(Wreck), FName(TEXT("Duel")));
		TestTrue("Nobody has died of an argument yet", Game.State().IsAlive(SpectreCharacters::Tovan) && Game.State().IsAlive(SpectreCharacters::Nira));
		SaveAndReload(Game);
		Dispatch(Game, { TEXT("Encounter.Harrower.Quarrel") });
		Talk(Game, bWithTovan ? TEXT("HarrowerNiraLast") : TEXT("HarrowerTovanLast"));
		TestEqual("Tovan", Game.State().IsAlive(SpectreCharacters::Tovan), bWithTovan);
		TestEqual("Nira", Game.State().IsAlive(SpectreCharacters::Nira), !bWithTovan);
		TestTrue("It is remembered", HasFlag(Game, bWithTovan ? TEXT("Harrower_SidedWithTovan") : TEXT("Harrower_SidedWithNira")));
		TestFalse("And closed for good afterwards", FSpectreStoryRules::CanCommit(Game.State(), Lost).bAllowed);
		TestEqual("Then the log", Game.Stage(Wreck), FName(TEXT("Knowledge")));
		FindSticker(Game);
		TestTrue("The mission goes on", HasFlag(Game, TEXT("Harrower_InsideInformation")) && IsActive(Game, Cinderworks));
	}
	for (const FName Alone : { SpectreCharacters::Tovan, SpectreCharacters::Nira, FName() })
	{
		FSpectreTestGame Game;
		ReachSenate(Game);
		HearDelegation(Game);
		Talk(Game, TEXT("ShuttleCrate"));
		Game.Story->RecruitCompanion(SpectreCharacters::Tovan);
		Game.Story->RecruitCompanion(SpectreCharacters::Nira);
		TArray<FName> Party;
		if (!Alone.IsNone()) { Party.Add(Alone); }
		Game.Story->SetActiveParty(Party);
		SearchWreck(Game);
		TestEqual("No quarrel without the two of them", Game.Stage(Wreck), FName(TEXT("Knowledge")));
		FindSticker(Game);
		TestTrue("Both live", Game.State().IsAlive(SpectreCharacters::Tovan) && Game.State().IsAlive(SpectreCharacters::Nira));
	}
	return true;
}

SPECTRE_TEST(FSpectreTrackerTest, "Investigation.TheTrackerIsOnJinx")
bool FSpectreTrackerTest::RunTest(const FString&)
{
	using namespace SpectreInvestigationTests;
	for (const bool bInTheDuel : { true, false })
	{
		FSpectreTestGame Game;
		ReachSenate(Game);
		HearDelegation(Game);
		Talk(Game, TEXT("ShuttleCrate"));
		SearchWreck(Game);
		FindSticker(Game);
		TestEqual("Commander Tern's device", Game.State().Items.FindRef(TEXT("TrackingDevice")), 1);
		ClearCinderworks(Game);
		TestTrue("Up to the loading deck", IsActive(Game, Signal));
		if (bInTheDuel)
		{
			AttachTracker(Game);
		}
		else
		{
			Talk(Game, TEXT("JinxMeeting"));
			Dispatch(Game, { TEXT("Tracker.DuelOver") });
			TestEqual("There is a second chance", Game.Stage(Signal), FName(TEXT("Claw")));
			Talk(Game, TEXT("ClawControl"));
			TestTrue("The claw holds him", HasFlag(Game, TEXT("Cinderworks_ClawDown")) && !HasFlag(Game, TEXT("Spectre_TrackerAttached")));
			Talk(Game, TEXT("JinxCaught"));
			Talk(Game, TEXT("AxiomDeparture"));
		}
		TestTrue("It is on him", HasFlag(Game, TEXT("Spectre_TrackerAttached")) && IsDone(Game, Signal) && IsActive(Game, Vanguard));
		TestEqual("And no longer in the pocket", Game.State().Items.FindRef(TEXT("TrackingDevice")), 0);

		HoldVanguard(Game);
		TestTrue("The General points the way", IsDone(Game, Vanguard) && IsActive(Game, DeadDrop));
		TestFalse("It still blinks", HasFlag(Game, TEXT("Spectre_TrackerDestroyed")));
		TakeDeadDrop(Game);
		TestTrue("They find it, and it is gone", HasFlag(Game, TEXT("Spectre_TrackerDestroyed")));
		TestTrue("The columns stay", IsDone(Game, DeadDrop) && Game.State().Items.FindRef(TEXT("PirateData")) == 1 && IsActive(Game, Traitors));
	}
	return true;
}

SPECTRE_TEST(FSpectreHideoutTest, "Investigation.EvidenceFromBothSides")
bool FSpectreHideoutTest::RunTest(const FString&)
{
	using namespace SpectreInvestigationTests;
	FSpectreTestGame Game;
	ReachSenate(Game);
	HearDelegation(Game);
	Talk(Game, TEXT("ShuttleCrate"));
	SearchWreck(Game);
	FindSticker(Game);
	ClearCinderworks(Game);
	AttachTracker(Game);
	HoldVanguard(Game);
	Talk(Game, TEXT("DeadDropArrival"));
	Dispatch(Game, { TEXT("Encounter.DeadDrop.RepairBay"), TEXT("DeadDrop.MastDown"), TEXT("DeadDrop.MastDown"), TEXT("Encounter.DeadDrop.Array") });
	TestEqual("All three masts", Game.Stage(DeadDrop), FName(TEXT("Signals")));
	Dispatch(Game, { TEXT("DeadDrop.MastDown"), TEXT("Encounter.DeadDrop.Axiom") });
	Talk(Game, TEXT("JinxFarewell"));
	// GDD 7.4: the Republic's secrets alone would only prove half of it.
	Talk(Game, TEXT("ColumnRepublic"));
	Talk(Game, TEXT("ColumnKeys"));
	TestFalse("Both sides have to be read", IsDone(Game, DeadDrop));
	Talk(Game, TEXT("ColumnSith"));
	TestTrue("Now it is proof", IsDone(Game, DeadDrop));
	return true;
}

SPECTRE_TEST(FSpectreTempleLeakTest, "Corruption.TheTemplesArchive")
bool FSpectreTempleLeakTest::RunTest(const FString&)
{
	using namespace SpectreInvestigationTests;
	for (const TPair<FName, const TCHAR*>& End : { TPair<FName, const TCHAR*>(TEXT("Expose"), TEXT("Archive_Exposed")), TPair<FName, const TCHAR*>(TEXT("Private"), TEXT("Archive_Private")), TPair<FName, const TCHAR*>(TEXT("Leverage"), TEXT("Archive_Leverage")) })
	{
		FSpectreTestGame Game;
		ReachTraitors(Game);
		SolveTemple(Game, End.Key);
		if (End.Key == TEXT("Private"))
		{
			TestEqual("He draws", Game.Stage(Temple), FName(TEXT("Fight")));
			Dispatch(Game, { TEXT("Encounter.Archive.Davin") });
			Talk(Game, TEXT("DavinBeaten"));
		}
		TestTrue(FString::Printf(TEXT("%s settles it"), *End.Key.ToString()), IsDone(Game, Temple) && HasFlag(Game, End.Value) && HasFlag(Game, TEXT("Archive_CulpritKnown")));
		TestTrue("He lives in every case", Game.State().IsAlive(TEXT("Davin")));
	}
	return true;
}

SPECTRE_TEST(FSpectreSenateLeakTest, "Corruption.TheSenatesRecords")
bool FSpectreSenateLeakTest::RunTest(const FString&)
{
	using namespace SpectreInvestigationTests;
	// GDD 8.1: three ways in.
	{
		FSpectreTestGame Game;
		ReachTraitors(Game);
		Talk(Game, TEXT("NaliaRecords"));
		TestEqual("Senator Vos has the key", Game.Stage(Senate), FName(TEXT("Records")));
		ReadRecords(Game);
		Talk(Game, TEXT("ThorneHearing"));
		TestTrue("A hearing with Senator Thorne", IsDone(Game, Senate) && HasFlag(Game, TEXT("SenateHearing_WithThorne")) && HasFlag(Game, TEXT("SenateCorruption_Resolved")));
	}
	{
		FSpectreTestGame Game;
		ReachTraitors(Game, false, { TEXT("Jedi"), TEXT("Insult") }, { TEXT("Refuse") });
		Talk(Game, TEXT("NaliaRecords"));
		TestEqual("Whoever refused her help gets none", Game.Stage(Senate), FName(TEXT("WayIn")));
		Talk(Game, TEXT("EavesdropStairs"));
		TestEqual("Half a conversation is not enough", Game.Stage(Senate), FName(TEXT("WayIn")));
		Talk(Game, TEXT("EavesdropWindow"));
		TestEqual("The whole of it is", Game.Stage(Senate), FName(TEXT("Records")));
		ReadRecords(Game);
		Talk(Game, TEXT("ThorneHearing"));
		TestFalse("Senator Thorne has not forgotten", HasFlag(Game, TEXT("SenateHearing_WithThorne")));
		Talk(Game, TEXT("NaliaSettles"), { TEXT("Give"), TEXT("Yes") });
		TestTrue("Quietly, then", IsDone(Game, Senate) && HasFlag(Game, TEXT("SenateLeak_Quiet")));
	}
	for (const bool bSell : { true, false })
	{
		FSpectreTestGame Game;
		ReachTraitors(Game);
		Talk(Game, TEXT("SenateVent"));
		ReadRecords(Game);
		const int32 Before = Game.State().Credits;
		if (bSell) { Talk(Game, TEXT("IlanDace"), { TEXT("Sell"), TEXT("Take") }); } else { Talk(Game, TEXT("OrlinSettles")); }
		TestTrue("Settled", IsDone(Game, Senate) && HasFlag(Game, bSell ? TEXT("SenateLeak_Sold") : TEXT("SenateLeak_Orlin")));
		TestEqual("The stationery money", Game.State().Credits - Before, bSell ? 2000 : 0);
	}
	return true;
}

SPECTRE_TEST(FSpectreUnderworldLeakTest, "Corruption.TheBroker")
bool FSpectreUnderworldLeakTest::RunTest(const FString&)
{
	using namespace SpectreInvestigationTests;
	for (const TPair<FName, const TCHAR*>& End : { TPair<FName, const TCHAR*>(TEXT("Share"), TEXT("Broker_Bargain")), TPair<FName, const TCHAR*>(TEXT("Frighten"), TEXT("Broker_Frightened")), TPair<FName, const TCHAR*>(TEXT("End"), TEXT("Broker_Attacked")) })
	{
		FSpectreTestGame Game;
		ReachTraitors(Game);
		FindBroker(Game);
		Talk(Game, TEXT("BrokerOrlo"), { TEXT("Teeth"), End.Key });
		if (End.Key == TEXT("End"))
		{
			Dispatch(Game, { TEXT("Encounter.Underworld.Broker") });
			Talk(Game, TEXT("OrloLedger"));
		}
		TestTrue(FString::Printf(TEXT("%s gets the ledger"), *End.Key.ToString()), IsDone(Game, LowerCity) && HasFlag(Game, End.Value) && HasFlag(Game, TEXT("Underworld_LedgerHeld")));
	}
	return true;
}

SPECTRE_TEST(FSpectreKorribanTest, "Corruption.Korriban")
bool FSpectreKorribanTest::RunTest(const FString&)
{
	using namespace SpectreInvestigationTests;
	for (const TPair<FName, const TCHAR*>& End : { TPair<FName, const TCHAR*>(TEXT("Expose"), TEXT("Korriban_Exposed")), TPair<FName, const TCHAR*>(TEXT("Frame"), TEXT("Korriban_FramedRaxus")), TPair<FName, const TCHAR*>(TEXT("Conceal"), TEXT("Korriban_Concealed")) })
	{
		FSpectreTestGame Game;
		ReachTraitors(Game, true);
		TestTrue("A Sith initiate may land there", IsActive(Game, Korriban) && !IsActive(Game, Courier));
		SearchKorriban(Game);
		Talk(Game, TEXT("ShyrraKorriban"), { End.Key });
		if (End.Key != TEXT("Conceal"))
		{
			Dispatch(Game, { End.Key == TEXT("Frame") ? FName(TEXT("Encounter.Korriban.Raxus")) : FName(TEXT("Encounter.Korriban.Vethric")) });
		}
		TestTrue(FString::Printf(TEXT("%s settles it"), *End.Key.ToString()), IsDone(Game, Korriban) && HasFlag(Game, End.Value) && HasFlag(Game, TEXT("Tavik_Trusts")));
		TestEqual("Raxus", Game.State().IsAlive(TEXT("Raxus")), End.Key != TEXT("Frame"));
		TestEqual("Vethric", Game.State().IsAlive(TEXT("Vethric")), End.Key != TEXT("Expose"));
	}

	FSpectreTestGame Game;
	ReachTraitors(Game);
	TestTrue("Nobody else may, but a courier may", !IsActive(Game, Korriban) && IsActive(Game, Courier));
	Talk(Game, TEXT("BeranCourier"));
	Talk(Game, TEXT("CourierMeeting"), { TEXT("Boots"), TEXT("Truth") });
	TestTrue("The same name on the letter", IsDone(Game, Courier) && Game.State().Items.FindRef(TEXT("VethricLetter")) == 1);
	return true;
}

SPECTRE_TEST(FSpectrePatternTest, "Corruption.TwoCasesShowThePattern")
bool FSpectrePatternTest::RunTest(const FString&)
{
	using namespace SpectreInvestigationTests;
	FSpectreTestGame Game;
	ReachTraitors(Game);
	TestEqual("The cases are open", Game.Stage(Traitors), FName(TEXT("Cases")));
	SolveTemple(Game, TEXT("Expose"));
	TestEqual("One is not enough", Game.Stage(Traitors), FName(TEXT("Cases")));
	TestFalse("Nothing is proven yet", HasFlag(Game, TEXT("CorruptionEvidence_Acquired")));
	SaveAndReload(Game);
	FindBroker(Game);
	Talk(Game, TEXT("BrokerOrlo"), { TEXT("Teeth"), TEXT("Frighten") });
	TestEqual("Two are", Game.Stage(Traitors), FName(TEXT("Pattern")));
	Talk(Game, TEXT("OrlinPattern"));
	TestTrue("One hand, on neither side", IsDone(Game, Traitors) && HasFlag(Game, TEXT("CorruptionEvidence_Acquired")));
	TestTrue("The others can still be closed", IsActive(Game, Senate));
	Talk(Game, TEXT("SenateVent"));
	ReadRecords(Game);
	Talk(Game, TEXT("OrlinSettles"));
	TestTrue("And are", IsDone(Game, Senate));
	return true;
}

SPECTRE_TEST(FSpectreNoNameTest, "Investigation.NobodyNamesTheSpectre")
bool FSpectreNoNameTest::RunTest(const FString&)
{
	// GDD 7.4 and 8.1: Senator Veyr is one of nine senators, and nothing in this part of the story says more than that.
	FSpectreTestGame Game;
	const TArray<FName> Allowed = { TEXT("OrlinWelcome"), TEXT("VeyrProgress") };
	for (const TCHAR* Id : { TEXT("OrlinCharge"), TEXT("OrlinEvidence"), TEXT("OrlinPattern"), TEXT("OrlinHolocomm"), TEXT("HarrowerLog"), TEXT("JinxMeeting"), TEXT("JinxBanter"), TEXT("JinxFarewell"), TEXT("AxiomDeparture"), TEXT("AxiomVault"), TEXT("AxiomBanter"),
		TEXT("ColumnRepublic"), TEXT("ColumnSith"), TEXT("ColumnKeys"), TEXT("DavinReading"), TEXT("IlanDace"), TEXT("BrokerOrlo"), TEXT("OrloLedger"), TEXT("KorribanTomb"), TEXT("RecordsLedger"), TEXT("RecordsContracts"), TEXT("RecordsLetters"), TEXT("CourierMeeting") })
	{
		const FSpectreDialogueData* Dialogue = Game.Dialogue->FindDefinition(Id);
		if (!TestTrue(FString::Printf(TEXT("%s exists"), Id), Dialogue != nullptr) || Allowed.Contains(FName(Id))) { continue; }
		for (const FSpectreDialogueNode& Node : Dialogue->Nodes)
		{
			const FString Line = Node.Line.ToString();
			TestFalse(FString::Printf(TEXT("%s/%s names nobody"), Id, *Node.NodeId.ToString()), Line.Contains(TEXT("Veyr")) || Line.Contains(TEXT("Dathomir")) || Line.Contains(TEXT("Spectre")) || Node.SpeakerId == TEXT("Veyr"));
		}
	}
	return true;
}

#endif
