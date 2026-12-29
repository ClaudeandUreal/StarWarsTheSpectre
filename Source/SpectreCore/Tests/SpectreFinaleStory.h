// Star Wars: The Spectre - plays the end of the story on the story level: the ghost ship, Dathomir and the hunter's own route (GDD chapters 11 and 12).

#pragma once

#include "Tests/SpectreAlignmentStory.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace SpectreFinaleTests
{
	using namespace SpectreAlignmentTests;

	inline const FName Ghost(TEXT("M11_1_TheSpectre"));
	inline const FName Source(TEXT("M11_2_TheSource"));
	inline const FName Circle(TEXT("M11_3_EmptyCircle"));
	inline const FName Written(TEXT("M11_4_WhatTheyWrote"));
	inline const FName Grates(TEXT("S17_BrokenChain"));
	inline const FName Heart(TEXT("S18_FoundrysHeart"));
	inline const FName Names(TEXT("S19_NamesOfTheTaken"));
	inline const FName Bounty(TEXT("B1_HuttsBounty"));
	inline const FName Maker(TEXT("B2_ShipsMaker"));
	inline const FName Crew(TEXT("B3_LastCrew"));
	inline const FName LooseEnds(TEXT("B4_NoLooseEnds"));

	/** Plays the last mission of a path to its end, from the moment it begins. */
	inline void FinishEndgame(FSpectreTestGame& Game, ESpectrePath Path, bool bAlliance = false, FName Fate = TEXT("Capture"))
	{
		if (Path == ESpectrePath::Jedi && bAlliance)
		{
			BesiegeTemple(Game, TEXT("Out"));
			Talk(Game, TEXT("SiegeRhyneFallen"));
			Talk(Game, TEXT("SiegeThorne"), { TEXT("Now"), TEXT("Good") });
		}
		else if (Path == ESpectrePath::Jedi)
		{
			TakeTheDam(Game, TEXT("Rescue"));
			Talk(Game, TEXT("HallSelan"), { TEXT("List"), TEXT("Stop"), TEXT("Trial") });
			Dispatch(Game, { TEXT("Encounter.Chair.Selan") });
			Talk(Game, TEXT("HallSelanJudged"), { TEXT("Exile") });
			Talk(Game, TEXT("MasterToll"), { TEXT("Ask"), TEXT("You") });
			Talk(Game, TEXT("MasterBren"), { TEXT("Why"), TEXT("Again"), TEXT("Truth") });
			Talk(Game, TEXT("MasterDane"), { TEXT("Yes"), TEXT("Back"), TEXT("Nineteen") });
			Talk(Game, TEXT("ChairSeat"), { TEXT("Sit") });
		}
		else if (Path == ESpectrePath::Sith)
		{
			Talk(Game, TEXT("CourtMalivarReport"));
			Talk(Game, TEXT("CourtRaxus"), { TEXT("Cells"), TEXT("Red"), TEXT("Expose") });
			Talk(Game, TEXT("CourtMorrow"), { TEXT("Orders"), TEXT("Fewer"), TEXT("One") });
			Dispatch(Game, { TEXT("Encounter.Court.Trial") });
			Talk(Game, TEXT("CourtTable"), { TEXT("Korriban") });
			Talk(Game, TEXT("CourtRhyne"), { TEXT("Fight") });
			Dispatch(Game, { TEXT("Encounter.Court.Rhyne") });
			Talk(Game, TEXT("CourtVorun"), { TEXT("Duel") });
			Dispatch(Game, { TEXT("Encounter.Court.Vorun") });
			Talk(Game, TEXT("CourtVorunFallen"));
			Talk(Game, TEXT("CourtShyrra"), { TEXT("Duel") });
			Dispatch(Game, { TEXT("Encounter.Court.Shyrra") });
			Talk(Game, TEXT("CourtShyrraFallen"));
			Talk(Game, TEXT("CourtThrone"), { TEXT("Alone"), TEXT("Yes") });
			Dispatch(Game, { TEXT("Encounter.Court.Malivar"), TEXT("Encounter.Court.Storm") });
			Talk(Game, TEXT("CourtThroneTaken"), { TEXT("Sit") });
		}
		else if (Path == ESpectrePath::NewOrder)
		{
			BuildTheWay(Game, { TEXT("Open"), TEXT("Elected"), TEXT("Neutral"), TEXT("Shared"), TEXT("Civilian") }, { TEXT("Training"), TEXT("Archive"), TEXT("Dormitory"), TEXT("Hall"), TEXT("Hangar"), TEXT("Embassy"), TEXT("Infirmary") });
			HoldTheNight(Game);
			Talk(Game, TEXT("WayJorad"), { TEXT("Count"), TEXT("Vote"), TEXT("Sign") });
		}
		else if (Path == ESpectrePath::Criminal)
		{
			Talk(Game, TEXT("BossVorgaReport"));
			Dispatch(Game, { TEXT("Encounter.Boss.Raid"), TEXT("Encounter.Boss.Stairs") });
			Talk(Game, TEXT("BossStudyDesk"), { TEXT("Open") });
			Talk(Game, TEXT("BossStudyLetter"), { TEXT("Read") });
			Talk(Game, TEXT("BossQuill"), { TEXT("Show") });
			Talk(Game, TEXT("BossOdo"), { TEXT("Show") });
			Talk(Game, TEXT("BossCounting"), { TEXT("Families") });
			Talk(Game, TEXT("BossVorgaFace"));
			Dispatch(Game, { TEXT("Encounter.Boss.Vorga") });
			Talk(Game, TEXT("BossHeirs"), { TEXT("Accept"), TEXT("Fight") });
			Talk(Game, TEXT("BossChair"), { TEXT("Disciplined") });
		}
		else
		{
			HuntTheFour(Game, true, Fate);
			Talk(Game, TEXT("DeadRegister"), { TEXT("Down") });
		}
	}

	inline void ReachFinale(FSpectreTestGame& Game, ESpectrePath Path, bool bAlliance = false)
	{
		ReachEndgame(Game, Path, bAlliance);
		FinishEndgame(Game, Path, bAlliance);
	}

	inline void SinkTheSpectre(FSpectreTestGame& Game)
	{
		Talk(Game, TEXT("FinaleLead"), { TEXT("Go") });
		Talk(Game, TEXT("SpectreArrival"));
		Dispatch(Game, { TEXT("Encounter.Spectre.Engines"), TEXT("Encounter.Spectre.Weapons") });
		Talk(Game, TEXT("SpectreGuns"));
		Dispatch(Game, { TEXT("Encounter.Spectre.Maintenance") });
		Talk(Game, TEXT("AxiomLast"), { TEXT("Warrior") });
		Dispatch(Game, { TEXT("Encounter.Spectre.Axiom") });
		Talk(Game, TEXT("SpectreDestruct"));
		Talk(Game, TEXT("SpectreShuttle"));
	}

	/** What can be done for the people of the works before anything else. */
	inline void HelpTheWorkers(FSpectreTestGame& Game)
	{
		Talk(Game, TEXT("VeshaNames"), { TEXT("What"), TEXT("Take") });
		Talk(Game, TEXT("SenyaMeet"), { TEXT("Help"), TEXT("Take") });
		Talk(Game, TEXT("YaraCompound"), { TEXT("What"), TEXT("Chain") });
		Dispatch(Game, { TEXT("Chain.GrateLoose"), TEXT("Chain.GrateLoose"), TEXT("Chain.GrateLoose"), TEXT("Names.Drawer"), TEXT("Names.Drawer"), TEXT("Names.Drawer"), TEXT("Names.Book"), TEXT("Encounter.Dathomir.Heart") });
		Talk(Game, TEXT("VeshaNames"), { TEXT("Read") });
		Talk(Game, TEXT("FoundryDrawings"));
		Talk(Game, TEXT("FoundryPlate"));
	}

	inline void CrossTheWorks(FSpectreTestGame& Game, bool bFree, bool bHelp = false)
	{
		Talk(Game, TEXT("DathomirLanding"));
		Dispatch(Game, { TEXT("Encounter.Dathomir.Landing") });
		if (bHelp) { HelpTheWorkers(Game); }
		if (!HasFlag(Game, TEXT("Dathomir_Slaves_Freed"))) { Talk(Game, TEXT("YaraCompound"), { bFree ? FName(TEXT("Free")) : FName(TEXT("Leave")), TEXT("Do"), TEXT("What") }); }
		if (Game.Stage(Source) == TEXT("Quiet"))
		{
			Talk(Game, TEXT("DathomirDuct"));
			Dispatch(Game, { TEXT("Dathomir.ThroughDucts") });
		}
		else
		{
			Dispatch(Game, { TEXT("Encounter.Dathomir.Overseers"), TEXT("Encounter.Dathomir.Foundry") });
		}
		Dispatch(Game, { TEXT("Encounter.Dathomir.Gate") });
		Talk(Game, TEXT("DathomirGate"));
	}

	/** As far as the sand, where he asks what is to become of him. */
	inline void BringDownVeyr(FSpectreTestGame& Game)
	{
		Talk(Game, TEXT("CityArrival"));
		Dispatch(Game, { TEXT("Encounter.City.Avenue") });
		Talk(Game, TEXT("VeyrHall"), { TEXT("You"), TEXT("Plan"), TEXT("Enough") });
		Dispatch(Game, { TEXT("Encounter.City.Gorvath") });
		Talk(Game, TEXT("VeyrHarness"));
		Dispatch(Game, { TEXT("Encounter.City.Harness") });
		Talk(Game, TEXT("VeyrFalls"));
		Dispatch(Game, { TEXT("Encounter.City.Veyr") });
	}

	inline void LeaveTheCity(FSpectreTestGame& Game) { Talk(Game, TEXT("CityExit"), { TEXT("Go") }); }

	/** Everything from the lead to the last chapter. */
	inline void PlayFinale(FSpectreTestGame& Game, bool bFree, bool bSpare)
	{
		SinkTheSpectre(Game);
		CrossTheWorks(Game, bFree);
		BringDownVeyr(Game);
		Talk(Game, TEXT("VeyrFate"), { bSpare ? FName(TEXT("Spare")) : FName(TEXT("Kill")) });
	}

	inline void VisitTheHutt(FSpectreTestGame& Game, bool bSpareSira)
	{
		Talk(Game, TEXT("BountyBoard"), { TEXT("Take") });
		Talk(Game, TEXT("HuttaLanding"));
		Talk(Game, TEXT("HuttaThrone"));
		Dispatch(Game, { TEXT("Encounter.Hutta.Hunters") });
		Talk(Game, TEXT("SiraStep"));
		Dispatch(Game, { TEXT("Encounter.Hutta.Sira") });
		if (bSpareSira) { Talk(Game, TEXT("SiraFate"), { TEXT("Tell"), TEXT("Ship"), TEXT("Spare") }); }
		else { Talk(Game, TEXT("SiraFate"), { TEXT("Kill") }); }
		Talk(Game, TEXT("HuttaExit"), { TEXT("Go") });
	}

	inline void FindTheMaker(FSpectreTestGame& Game, bool bFree)
	{
		Talk(Game, TEXT("DathomirEarly"));
		Talk(Game, TEXT("YaraCompound"), { bFree ? FName(TEXT("Free")) : FName(TEXT("Leave")), TEXT("Do"), TEXT("What") });
		if (bFree) { Dispatch(Game, { TEXT("Encounter.Dathomir.EarlyFoundry") }); }
		else
		{
			Talk(Game, TEXT("DathomirDuct"));
			Dispatch(Game, { TEXT("Dathomir.ThroughDucts") });
			Talk(Game, TEXT("FactoryHood"));
		}
		Talk(Game, TEXT("AxiomEarly"));
		Dispatch(Game, { TEXT("Encounter.Dathomir.Axiom") });
		Talk(Game, TEXT("AxiomEarlyEnd"));
	}

	inline void TakeTheShip(FSpectreTestGame& Game)
	{
		Talk(Game, TEXT("FlatsLanding"));
		Dispatch(Game, { TEXT("Encounter.Flats.Crew") });
		Talk(Game, TEXT("JinxLastWords"));
		Dispatch(Game, { TEXT("Encounter.Flats.Jinx") });
		Talk(Game, TEXT("FlatsRamp"));
		Talk(Game, TEXT("SpectreHold"));
		Dispatch(Game, { TEXT("Encounter.Spectre.Stowaways") });
		Talk(Game, TEXT("SpectreHelm"), { TEXT("Take"), TEXT("On"), TEXT("Stay") });
	}

	inline void TieLooseEnds(FSpectreTestGame& Game, bool bQuiet)
	{
		const FName How = bQuiet ? TEXT("Quiet") : TEXT("Open");
		for (const TCHAR* Who : { TEXT("Sira"), TEXT("Kadr"), TEXT("Rusk"), TEXT("Tern"), TEXT("Meli"), TEXT("Spared") })
		{
			const FString Name(Who);
			if (Name != TEXT("Spared") && !Game.State().IsAlive(Name == TEXT("Tern") ? FName(TEXT("RaalTern")) : FName(*Name))) { continue; }
			Talk(Game, FName(TEXT("Loose") + Name), { How });
			if (!HasFlag(Game, *(TEXT("Loose_") + Name + TEXT("Met")))) { continue; }
			// What the fight does when it is won.
			Game.Story->SetFlag(FGameplayTag::RequestGameplayTag(FName(TEXT("Story.Loose_") + Name + TEXT("Beaten"))));
			Talk(Game, FName(TEXT("Loose") + Name + TEXT("End")));
		}
		Talk(Game, TEXT("SpectreHelm"), { TEXT("Wipe"), TEXT("Home") });
	}
}

#endif
