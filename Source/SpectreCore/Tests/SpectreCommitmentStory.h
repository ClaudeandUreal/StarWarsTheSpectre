// Star Wars: The Spectre - plays the evidence decision, the commitment and the missions behind it on the story level.

#pragma once

#include "Tests/SpectreInvestigationStory.h"

#include "Story/SpectreCast.h"
#include "Story/SpectreStoryRules.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace SpectreCommitmentTests
{
	using SpectreCoruscantTests::Dispatch;
	using SpectreCoruscantTests::HasFlag;
	using SpectreCoruscantTests::IsActive;
	using SpectreCoruscantTests::IsDone;

	inline const FName Evidence(TEXT("M8_2_EvidenceDecision"));
	inline const FName Stand(TEXT("M8_3_WhereYouStand"));
	inline const FName QuietWord(TEXT("M8_3s_QuietWord"));
	inline const FName RedValley(TEXT("M8_3a_RedValley"));
	inline const FName Wall(TEXT("M8_3b_OtherSideOfTheWall"));
	inline const FName Roof(TEXT("M8_3c_Roof"));
	inline const FName Holocrons(TEXT("M8_3d_Holocrons"));
	inline const FName Arrest(TEXT("M8_3e_Arrest"));

	inline const TArray<FName>& PathMissions()
	{
		static const TArray<FName> Missions = { RedValley, Wall, Roof, Holocrons, Arrest };
		return Missions;
	}

	/** With the pattern proven, and the evidence in hand. The Sith house is only open to those who never took the trials. */
	inline void SolveCases(FSpectreTestGame& Game, bool bLeverage = false)
	{
		SpectreInvestigationTests::SolveTemple(Game, bLeverage ? TEXT("Leverage") : TEXT("Expose"));
		Talk(Game, TEXT("NaliaRecords"));
		SpectreInvestigationTests::ReadRecords(Game);
		Talk(Game, TEXT("ThorneHearing"));
		Talk(Game, TEXT("OrlinPattern"));
	}

	inline void ReachEvidence(FSpectreTestGame& Game, bool bSith = false, bool bLeverage = false)
	{
		SpectreInvestigationTests::ReachTraitors(Game, bSith);
		SolveCases(Game, bLeverage);
	}

	/** Gives the evidence away, or keeps it, and is asked where the player stands. */
	inline void Decide(FSpectreTestGame& Game, ESpectreEvidenceRecipient Recipient)
	{
		switch (Recipient)
		{
		case ESpectreEvidenceRecipient::JediCouncil:		Talk(Game, TEXT("RhyneCouncil"), { TEXT("Give"), TEXT("Hand"), TEXT("Wait") }); break;
		case ESpectreEvidenceRecipient::SithLeadership:		Talk(Game, TEXT("VorunChoice"), { TEXT("Give"), TEXT("Hand"), TEXT("Wait") }); break;
		case ESpectreEvidenceRecipient::NewOrderCouncil:	Talk(Game, TEXT("JoradChoice"), { TEXT("Give"), TEXT("Hand"), TEXT("Wait") }); break;
		case ESpectreEvidenceRecipient::GildedFang:			Talk(Game, TEXT("VorgaChoice"), { TEXT("Give"), TEXT("Hand"), TEXT("Wait") }); break;
		case ESpectreEvidenceRecipient::RepublicSenate:		Talk(Game, TEXT("OrlinChoice"), { TEXT("Senate"), TEXT("Give") }); break;
		default:											Talk(Game, TEXT("OrlinChoice"), { TEXT("Keep") }); break;
		}
	}

	/** Belongs to the organisation of this path, without playing its initiation. */
	inline void Join(FSpectreTestGame& Game, ESpectreFaction Faction)
	{
		if (Faction == ESpectreFaction::Jedi) { Game.Story->CompleteJediTrials(); return; }
		if (Faction == ESpectreFaction::NewOrder)
		{
			Game.Story->ChooseBaseWorld(ESpectreBaseWorld::Ryloth);
			for (const FName Topic : FSpectreStoryRules::GetOpenFoundingTopics(Game.State())) { Game.Story->SetNewOrderTerm(Topic, TEXT("Agreed")); }
		}
		Game.Story->Initiate(Faction);
	}

	inline void Commit(FSpectreTestGame& Game, ESpectrePath Path)
	{
		const TMap<ESpectrePath, FName> Rooms = { { ESpectrePath::Jedi, TEXT("RhyneCouncil") }, { ESpectrePath::Sith, TEXT("VorunChoice") }, { ESpectrePath::NewOrder, TEXT("JoradChoice") }, { ESpectrePath::Criminal, TEXT("VorgaChoice") } };
		Talk(Game, Rooms[Path], { TEXT("Commit") });
	}

	/** All the way to a committed path, with the evidence still in the player's pocket unless it says otherwise. */
	inline void ReachPath(FSpectreTestGame& Game, ESpectrePath Path, ESpectreEvidenceRecipient Recipient = ESpectreEvidenceRecipient::None)
	{
		ReachEvidence(Game, Path == ESpectrePath::Sith, Path == ESpectrePath::Criminal);
		const TMap<ESpectrePath, ESpectreFaction> Owners = { { ESpectrePath::Jedi, ESpectreFaction::Jedi }, { ESpectrePath::NewOrder, ESpectreFaction::NewOrder }, { ESpectrePath::Criminal, ESpectreFaction::GildedFang } };
		if (const ESpectreFaction* Owner = Owners.Find(Path)) { Join(Game, *Owner); }
		Decide(Game, Recipient);
		Commit(Game, Path);
	}

	/** The New Order needs money for its Temple. */
	inline void Fund(FSpectreTestGame& Game, int32 Fund)
	{
		Game.Story->GrantNewOrderFund(Fund - Game.State().NewOrder.Fund);
	}

	inline void FightKorriban(FSpectreTestGame& Game)
	{
		Talk(Game, TEXT("WarLanding"));
		Dispatch(Game, { TEXT("War.Landed"), TEXT("Encounter.War.Landing"), TEXT("Encounter.War.Gun"), TEXT("War.GunCharged"), TEXT("War.GunCharged"), TEXT("Encounter.War.Gate") });
		Talk(Game, TEXT("WarVorun"));
		Dispatch(Game, { TEXT("Encounter.War.Vorun") });
		Talk(Game, TEXT("WarRhyneOrders"));
		Dispatch(Game, { TEXT("War.WoundedOut"), TEXT("War.WoundedOut"), TEXT("War.WoundedOut"), TEXT("Encounter.War.Rear") });
	}

	inline void HoldKorriban(FSpectreTestGame& Game, FName Initiates, FName SelanFate, FName Credit)
	{
		Talk(Game, TEXT("ShyrraWar"), { Initiates });
		Dispatch(Game, { TEXT("Encounter.Defence.Wall"), TEXT("Defence.CellReset"), TEXT("Defence.CellReset"), TEXT("Defence.CellReset"), TEXT("Encounter.Defence.Field"), TEXT("Defence.BeaconDown") });
		Talk(Game, TEXT("DefenceSelan"));
		Dispatch(Game, { TEXT("Encounter.Defence.Selan") });
		Talk(Game, TEXT("SelanFate"), { SelanFate });
		Talk(Game, TEXT("MalivarHolo"), { Credit });
	}

	inline void HoldRoof(FSpectreTestGame& Game, FName Prisoners)
	{
		Dispatch(Game, { TEXT("Encounter.Roof.West"), TEXT("Roof.SkyClear"), TEXT("Encounter.Roof.East"), TEXT("Roof.DoorSealed"), TEXT("Roof.DoorSealed") });
		Talk(Game, TEXT("RoofSpeech"));
		Dispatch(Game, { TEXT("Encounter.Roof.Captains") });
		Talk(Game, TEXT("JoradRoof"), { Prisoners });
	}
}

#endif
