// Star Wars: The Spectre - initiations, the New Order's money, shops and the lightsaber workshop (GDD 4.2 - 5.4, 5.3, 7.8).

#include "Tests/SpectreTestGame.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Armoury/SpectreArmouryRules.h"
#include "Story/SpectreCast.h"
#include "Story/SpectreGameplayTags.h"
#include "Story/SpectreStoryRules.h"

namespace SpectreArmouryTests
{
	/** Everything the founding agreement has to settle. */
	void SettleTerms(FSpectreStoryState& State)
	{
		for (const TCHAR* Topic : { TEXT("Land"), TEXT("Access"), TEXT("Tax"), TEXT("Security"), TEXT("Obligation") })
		{
			FSpectreStoryRules::SetNewOrderTerm(State, Topic, TEXT("Fair"));
		}
	}

	TArray<FName> Ids(const TArray<FSpectreBladeColour>& Colours)
	{
		TArray<FName> Result;
		for (const FSpectreBladeColour& Colour : Colours) { Result.Add(Colour.ColourId); }
		return Result;
	}
}

SPECTRE_TEST(FSpectreInitiationRulesTest, "Rules.InitiationsOfPhaseFour")
bool FSpectreInitiationRulesTest::RunTest(const FString&)
{
	FSpectreStoryState State;
	State.EscapeMethod = ESpectreEscapeMethod::Solo;
	TestFalse("Nobody is a Knight without the trials", FSpectreStoryRules::Initiate(State, ESpectreFaction::Jedi).bAllowed);
	TestTrue("The trials make a Knight", FSpectreStoryRules::CompleteJediTrials(State).bAllowed);
	TestTrue("The Jedi initiation is recorded", State.IsInitiated(ESpectreFaction::Jedi) && State.HasFlag(SpectreTags::JediTrials_Completed));
	TestFalse("The trials are taken once", FSpectreStoryRules::CompleteJediTrials(State).bAllowed);

	// GDD 20, multi-initiation: several, and still no commitment.
	TestTrue("The Sith take a Knight", FSpectreStoryRules::Initiate(State, ESpectreFaction::Sith).bAllowed);
	TestTrue("So does the Gilded Fang", FSpectreStoryRules::Initiate(State, ESpectreFaction::GildedFang).bAllowed);
	TestTrue("Strategic Command affiliates", FSpectreStoryRules::Affiliate(State, ESpectreFaction::RepublicStrategicCommand).bAllowed);
	TestFalse("Strategic Command initiates nobody", FSpectreStoryRules::Initiate(State, ESpectreFaction::RepublicStrategicCommand).bAllowed);
	TestTrue("Nothing is decided yet", State.CommittedPath == ESpectrePath::None);

	// The trials follow the admission, not the leak.
	FSpectreStoryState Leaked;
	Leaked.Flags.AddTag(SpectreTags::Knows_Resolute_Plans);
	FSpectreStoryRules::ResolveInterrogation(Leaked, true);
	Leaked.EscapeMethod = ESpectreEscapeMethod::Cooperation;
	TestTrue("A lie to the Council keeps the trials", FSpectreStoryRules::CanInitiate(Leaked, ESpectreFaction::Jedi).bAllowed);
	Leaked.Flags.AddTag(SpectreTags::Admitted_Resolute_Leak_To_Council);
	TestFalse("The admission closes them", FSpectreStoryRules::CanInitiate(Leaked, ESpectreFaction::Jedi).bAllowed);
	TestFalse("They cannot be completed either", FSpectreStoryRules::CompleteJediTrials(Leaked).bAllowed);
	TestFalse("A refused rule changes nothing", Leaked.HasFlag(SpectreTags::JediTrials_Completed));
	TestTrue("The Sith do not mind", FSpectreStoryRules::CanInitiate(Leaked, ESpectreFaction::Sith).bAllowed);

	TestTrue("Not even afterwards does the leak close another door", FSpectreStoryRules::CanInitiate(Leaked, ESpectreFaction::NewOrder).bAllowed);

	FSpectreStoryState Hated;
	Hated.Factions.FindOrAdd(ESpectreFaction::Sith).bHostile = true;
	TestFalse("Not after making enemies of them for good", FSpectreStoryRules::CanInitiate(Hated, ESpectreFaction::Sith).bAllowed);
	FSpectreStoryState NoVorun;
	FSpectreStoryRules::Kill(NoVorun, SpectreCharacters::Vorun, TEXT("Test"));
	TestFalse("Nor without Vorun", FSpectreStoryRules::CanInitiate(NoVorun, ESpectreFaction::Sith).bAllowed);

	TestTrue("The player commits", FSpectreStoryRules::Commit(State, ESpectrePath::Jedi).bAllowed);
	TestFalse("No initiation follows a commitment", FSpectreStoryRules::CanInitiate(State, ESpectreFaction::NewOrder).bAllowed);
	return true;
}

SPECTRE_TEST(FSpectreFoundingTest, "Rules.FoundingAgreement")
bool FSpectreFoundingTest::RunTest(const FString&)
{
	FSpectreStoryState State;
	TestFalse("There is no order without a world", FSpectreStoryRules::Initiate(State, ESpectreFaction::NewOrder).bAllowed);
	TestTrue("A world is chosen", FSpectreStoryRules::ChooseBaseWorld(State, ESpectreBaseWorld::Bothawui).bAllowed);
	TestEqual("Five topics are open", FSpectreStoryRules::GetOpenFoundingTopics(State).Num(), 5);
	TestFalse("There is no order without terms", FSpectreStoryRules::Initiate(State, ESpectreFaction::NewOrder).bAllowed);

	FSpectreStoryRules::SetNewOrderTerm(State, TEXT("Governance"), TEXT("Charter"));
	FSpectreStoryRules::SetNewOrderTerm(State, TEXT("Land"), TEXT("Bought"));
	FSpectreStoryRules::SetNewOrderTerm(State, TEXT("Land"), TEXT("Leased"));
	TestTrue("A topic has one answer", State.NewOrder.NegotiatedTerms.Contains(TEXT("Land.Leased")) && !State.NewOrder.NegotiatedTerms.Contains(TEXT("Land.Bought")));

	FSpectreStoryRules::ChooseBaseWorld(State, ESpectreBaseWorld::Ryloth);
	TestEqual("Another senator starts from nothing", FSpectreStoryRules::GetOpenFoundingTopics(State).Num(), 5);
	TestTrue("What Malastare was promised stands", State.NewOrder.NegotiatedTerms.Contains(TEXT("Governance.Charter")));

	SpectreArmouryTests::SettleTerms(State);
	TestTrue("The New Order is founded", FSpectreStoryRules::Initiate(State, ESpectreFaction::NewOrder).bAllowed);
	TestFalse("The world is settled", FSpectreStoryRules::ChooseBaseWorld(State, ESpectreBaseWorld::OrdMantell).bAllowed);
	TestFalse("So are the terms", FSpectreStoryRules::SetNewOrderTerm(State, TEXT("Tax"), TEXT("None")).bAllowed);
	return true;
}

SPECTRE_TEST(FSpectreSenateIntroductionTest, "Rules.SenateIntroduction")
bool FSpectreSenateIntroductionTest::RunTest(const FString&)
{
	const FSpectreStoryState Nobody;
	TestFalse("A stranger is not invited", FSpectreStoryRules::HasSenateIntroduction(Nobody));

	// GDD 5.6: any one of the five, or the three contracts.
	for (const ESpectreFaction Faction : { ESpectreFaction::Jedi, ESpectreFaction::Sith, ESpectreFaction::NewOrder, ESpectreFaction::GildedFang })
	{
		FSpectreStoryState State;
		State.Factions.FindOrAdd(Faction).bInitiated = true;
		TestTrue("An initiate is", FSpectreStoryRules::HasSenateIntroduction(State));
	}
	FSpectreStoryState Affiliated;
	FSpectreStoryRules::Affiliate(Affiliated, ESpectreFaction::RepublicStrategicCommand);
	TestTrue("So is an affiliate", FSpectreStoryRules::HasSenateIntroduction(Affiliated));
	FSpectreStoryState Hunter;
	Hunter.CommittedPath = ESpectrePath::BountyHunter;
	TestTrue("So is the Bounty Hunter", FSpectreStoryRules::HasSenateIntroduction(Hunter));
	TestFalse("Who affiliates with nobody", FSpectreStoryRules::Affiliate(Hunter, ESpectreFaction::RepublicStrategicCommand).bAllowed);
	return true;
}

SPECTRE_TEST(FSpectreShopTest, "Armoury.Shops")
bool FSpectreShopTest::RunTest(const FString&)
{
	FSpectreTestGame Game;
	const FName Arms(TEXT("CrossroadsArms"));
	const FName Rifle(TEXT("BlasterRifle"));
	const FName Repeater(TEXT("Repeater"));
	const FName Medpac(TEXT("Medpac"));

	// GDD 7.8: the grant is not the player's money.
	Game.Story->GrantNewOrderFund(50000);
	TestEqual("The player starts poor", Game.State().Credits, 0);
	AddExpectedErrorPlain(TEXT("Not enough personal credits"));
	TestFalse("The New Order fund buys no rifle", Game.Armoury->Buy(Arms, Rifle));
	TestEqual("And stays whole", Game.State().NewOrder.Fund, 50000);

	Game.Story->GrantCredits(2000);
	const int32 Price = Game.Armoury->GetPrice(Arms, Rifle);
	TestTrue("The player's own credits do", Game.Armoury->Buy(Arms, Rifle));
	TestEqual("At the marked price", Game.State().Credits, 2000 - Price);
	TestEqual("The rifle is in the bag", Game.State().Items.FindRef(Rifle), 1);
	TestEqual("The fund is still whole", Game.State().NewOrder.Fund, 50000);
	TestFalse("One rifle is enough", Game.Armoury->CanBuy(Arms, Rifle).bAllowed);
	TestFalse("Weapons are not sold at the supply store", Game.Armoury->CanBuy(TEXT("CrossroadsSupplies"), Rifle).bAllowed);
	for (int32 Count = 0; Count < 5; ++Count) { Game.Armoury->Buy(TEXT("CrossroadsSupplies"), Medpac); }
	TestFalse("Five medpacs are enough", Game.Armoury->CanBuy(TEXT("CrossroadsSupplies"), Medpac).bAllowed);

	// GDD 5.1: prices and stock follow reputation.
	auto Sells = [&](FName ItemId) { return Game.Armoury->GetOffers(Arms).ContainsByPredicate([ItemId](const FSpectreShopOffer& Offer) { return Offer.ItemId == ItemId; }); };
	TestFalse("The repeater is not for everybody", Sells(Repeater));
	Game.Story->Affiliate(ESpectreFaction::RepublicStrategicCommand);
	TestTrue("It is for Strategic Command", Sells(Repeater));
	Game.Story->ChangeReputation(ESpectreFaction::RepublicStrategicCommand, 10);
	TestEqual("Ten points take off ten percent", Game.Armoury->GetPrice(Arms, Rifle), FMath::RoundToInt32(Price * 0.9 / 5) * 5);
	Game.Story->ChangeReputation(ESpectreFaction::RepublicStrategicCommand, -100);
	TestTrue("Enemies pay more, within reason", Game.Armoury->GetPrice(Arms, Rifle) > Price && Game.Armoury->GetPrice(Arms, Rifle) <= Price * 5 / 4);

	SaveAndReload(Game);
	TestEqual("Purchases are saved", Game.State().Items.FindRef(Medpac), 5);
	TestEqual("So is the fund", Game.State().NewOrder.Fund, 50000);
	return true;
}

SPECTRE_TEST(FSpectreSaberTest, "Armoury.Lightsaber")
bool FSpectreSaberTest::RunTest(const FString&)
{
	const TArray<FString> Problems = FSpectreArmouryRules::Validate(FSpectreTestGame().Armoury->GetSaberCatalogue());
	for (const FString& Problem : Problems) { AddError(Problem); }

	FSpectreTestGame Game;
	for (const FSpectreSaberPart& Part : Game.Armoury->GetSaberCatalogue().Parts)
	{
		for (const FSpectreCondition& Condition : Part.Conditions)
		{
			TestTrue("A bought part can be bought", Condition.Type != ESpectreConditionType::HasItem || Game.Armoury->GetEconomy().FindItem(Condition.Id) != nullptr);
		}
	}
	TestFalse("The starting weapon is not of the player's making", Game.State().Lightsaber.IsBuilt());
	TestEqual("It is blue", Game.Armoury->GetLightsaber().ColourId, FName(TEXT("Blue")));

	FSpectreLightsaber Mine = Game.Armoury->GetLightsaber();
	Mine.ColourId = TEXT("Green");
	Mine.BladeLength = 105;
	Mine.Parts.Add(ESpectreSaberSlot::Material, TEXT("Material_Bronze"));
	TestTrue("The player builds one", Game.Armoury->BuildLightsaber(Mine));
	TestTrue("And it is remembered", Game.State().HasFlag(SpectreTags::Lightsaber_Built) && Game.Armoury->GetLightsaber().ColourId == TEXT("Green"));

	// Nothing the player is not entitled to gets past the rules, whatever the interface offers.
	auto Refuses = [&](TFunctionRef<void(FSpectreLightsaber&)> Edit)
	{
		FSpectreLightsaber Changed = Mine;
		Edit(Changed);
		return !FSpectreArmouryRules::CanCarry(Game.Armoury->GetSaberCatalogue(), Changed, Game.State(), Game.Quests->GetLog());
	};
	TestTrue("No blade without end", Refuses([](FSpectreLightsaber& Saber) { Saber.BladeLength = 300; }));
	TestTrue("No red for a Padawan", Refuses([](FSpectreLightsaber& Saber) { Saber.ColourId = TEXT("Red"); }));
	TestTrue("No yellow before the trials", Refuses([](FSpectreLightsaber& Saber) { Saber.ColourId = TEXT("Yellow"); }));
	TestTrue("No part that was not bought", Refuses([](FSpectreLightsaber& Saber) { Saber.Parts.Add(ESpectreSaberSlot::Hilt, TEXT("Hilt_Long")); }));
	TestTrue("No grip where the hilt goes", Refuses([](FSpectreLightsaber& Saber) { Saber.Parts.Add(ESpectreSaberSlot::Hilt, TEXT("Grip_Ribbed")); }));
	TestTrue("No half a weapon", Refuses([](FSpectreLightsaber& Saber) { Saber.Parts.Remove(ESpectreSaberSlot::Pommel); }));
	TestTrue("No configuration without a moveset", Refuses([](FSpectreLightsaber& Saber) { Saber.ConfigurationId = TEXT("Double"); }));

	Game.Story->AddItem(TEXT("Part_LongHilt"), 1);
	Game.Story->Escape(ESpectreEscapeMethod::Solo);
	Game.Story->CompleteJediTrials();
	TestFalse("A bought part fits", Refuses([](FSpectreLightsaber& Saber) { Saber.Parts.Add(ESpectreSaberSlot::Hilt, TEXT("Hilt_Long")); }));
	TestFalse("A Knight may carry yellow", Refuses([](FSpectreLightsaber& Saber) { Saber.ColourId = TEXT("Yellow"); }));
	Game.Story->Initiate(ESpectreFaction::Sith);
	Mine.ColourId = TEXT("Red");
	TestTrue("A Sith initiate may try red", Game.Armoury->BuildLightsaber(Mine));

	SaveAndReload(Game);
	TestEqual("The weapon is saved", Game.Armoury->GetLightsaber().ColourId, FName(TEXT("Red")));
	TestEqual("Down to its length", Game.Armoury->GetLightsaber().BladeLength, 105);
	Game.Story->CommitPath(ESpectrePath::Jedi);
	TestFalse("The Jedi path does not allow it (GDD 5.3)", Game.Armoury->GetLightsaber().ColourId == TEXT("Red"));
	TestTrue("The rest of the weapon stays", Game.Armoury->GetLightsaber().Parts.FindRef(ESpectreSaberSlot::Material) == TEXT("Material_Bronze"));
	return true;
}

SPECTRE_TEST(FSpectreSaberColourTest, "Armoury.BladeColoursByPath")
bool FSpectreSaberColourTest::RunTest(const FString&)
{
	const FSpectreTestGame Game;
	const FSpectreSaberCatalogue& Catalogue = Game.Armoury->GetSaberCatalogue();
	auto Permitted = [&](ESpectrePath Path, FName Carried)
	{
		FSpectreStoryState State;
		State.CommittedPath = Path;
		State.Lightsaber = Catalogue.Standard;
		State.Lightsaber.ColourId = Carried;
		return SpectreArmouryTests::Ids(Catalogue.Colours.FilterByPredicate([&](const FSpectreBladeColour& Colour) { return FSpectreArmouryRules::IsColourPermitted(Catalogue, Colour, State); }));
	};
	const FName Blue(TEXT("Blue"));
	const FName Red(TEXT("Red"));
	TestEqual("Six for the Jedi", Permitted(ESpectrePath::Jedi, Blue), TArray<FName>{ Blue, TEXT("Green"), TEXT("Yellow"), TEXT("Cyan"), TEXT("Purple"), TEXT("White") });
	TestEqual("Red for the Sith, and nothing else", Permitted(ESpectrePath::Sith, Red), TArray<FName>{ Red });
	TestEqual("All seven and four of its own for the New Order", Permitted(ESpectrePath::NewOrder, Blue).Num(), 11);
	TestEqual("Red and darker for the underworld", Permitted(ESpectrePath::Criminal, Red), TArray<FName>{ Red, TEXT("Crimson"), TEXT("Violet"), TEXT("BurntAmber") });
	TestEqual("The Bounty Hunter keeps what they have", Permitted(ESpectrePath::BountyHunter, TEXT("Green")), TArray<FName>{ TEXT("Green") });

	// Every commitment leaves the player with a colour that it permits.
	for (const ESpectrePath Path : { ESpectrePath::Jedi, ESpectrePath::Sith, ESpectrePath::NewOrder, ESpectrePath::Criminal, ESpectrePath::BountyHunter })
	{
		for (const FSpectreBladeColour& Before : Catalogue.Colours)
		{
			FSpectreStoryState State;
			State.CommittedPath = Path;
			State.Lightsaber = Catalogue.Standard;
			State.Lightsaber.ColourId = Before.ColourId;
			FSpectreArmouryRules::EnforcePath(Catalogue, State, State.Lightsaber);
			TestTrue("The colour is permitted", FSpectreArmouryRules::IsColourPermitted(Catalogue, *Catalogue.FindColour(State.Lightsaber.ColourId), State));
			if (Path == ESpectrePath::BountyHunter) { TestEqual("And untouched", State.Lightsaber.ColourId, Before.ColourId); }
		}
	}
	return true;
}

#endif
