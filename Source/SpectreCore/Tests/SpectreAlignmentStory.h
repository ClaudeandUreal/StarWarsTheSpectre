// Star Wars: The Spectre - plays Mandalore and what follows on each path on the story level (GDD chapters 9 and 10).

#pragma once

#include "Tests/SpectreCommitmentStory.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace SpectreAlignmentTests
{
	using SpectreCoruscantTests::Dispatch;
	using SpectreCoruscantTests::HasFlag;
	using SpectreCoruscantTests::IsActive;
	using SpectreCoruscantTests::IsDone;

	inline const FName Road(TEXT("M9_1_MandalorianConnection"));
	inline const FName Second(TEXT("M9_2_KadrVhett"));
	inline const FName Puppet(TEXT("M9_3_PuppetMaster"));
	inline const FName Chair(TEXT("M10_1_EmptyChair"));
	inline const FName Siege(TEXT("M10_1s_RepublicRestored"));
	inline const FName Shadow(TEXT("M10_2_EmperorsShadow"));
	inline const FName Way(TEXT("M10_3_DifferentWay"));
	inline const FName Boss(TEXT("M10_4_NewBoss"));
	inline const FName Alone(TEXT("M10_5_NoOneLeft"));
	inline const FName Squadron(TEXT("R1_BrokenSquadron"));
	inline const FName Silence(TEXT("R3_SenatorsSilence"));
	inline const FName Price(TEXT("R4_ArchivistsPrice"));
	inline const FName OldFriends(TEXT("R5_OldFriends"));

	inline const TMap<ESpectrePath, FName>& Endgames()
	{
		static const TMap<ESpectrePath, FName> Missions = { { ESpectrePath::Jedi, Chair }, { ESpectrePath::Sith, Shadow }, { ESpectrePath::NewOrder, Way }, { ESpectrePath::Criminal, Boss }, { ESpectrePath::BountyHunter, Alone } };
		return Missions;
	}

	inline void SignRegister(FSpectreTestGame& Game)
	{
		SpectreCoruscantTests::Settle(Game, ESpectreEscapeMethod::Solo);
		for (const FName Notice : { FName(TEXT("Vorn")), FName(TEXT("Ghakko")), FName(TEXT("Tarin")) }) { SpectreCoruscantTests::CloseContract(Game, Notice, TEXT("Kill")); }
		Talk(Game, TEXT("BountyBoard"), { TEXT("Sign") });
		Talk(Game, TEXT("OrlinLetter"));
		Talk(Game, TEXT("RaalTernDoor"));
		SpectreInvestigationTests::Investigate(Game);
		SpectreCommitmentTests::SolveCases(Game);
		SpectreCommitmentTests::Decide(Game, ESpectreEvidenceRecipient::None);
	}

	/** Through the first mission of a path. With the alliance, Rhyne comes home. */
	inline void FinishPathMission(FSpectreTestGame& Game, ESpectrePath Path, bool bAlliance = false, ESpectreEvidenceRecipient Recipient = ESpectreEvidenceRecipient::None)
	{
		namespace Paths = SpectreCommitmentTests;
		if (Path == ESpectrePath::BountyHunter)
		{
			SignRegister(Game);
			Talk(Game, TEXT("ArrestBoard"), { TEXT("Read"), TEXT("Take") });
			Talk(Game, TEXT("ArrestCamp"));
			Talk(Game, TEXT("ArrestLetter"));
			Talk(Game, TEXT("PellMeeting"), { TEXT("Letter"), TEXT("Three"), TEXT("Leave"), TEXT("Refuse") });
			Dispatch(Game, { TEXT("Encounter.Arrest.Pell") });
			Talk(Game, TEXT("ArrestBoard"));
			return;
		}
		Paths::ReachPath(Game, Path, bAlliance ? ESpectreEvidenceRecipient::RepublicSenate : Recipient);
		switch (Path)
		{
		case ESpectrePath::Jedi:
			if (bAlliance) { Talk(Game, TEXT("ThornePlan"), { TEXT("Join") }); }
			Paths::FightKorriban(Game);
			Talk(Game, bAlliance ? TEXT("RhyneCarried") : TEXT("RhyneFalls"));
			Talk(Game, TEXT("CouncilAfterWar"));
			break;
		case ESpectrePath::Sith:
			Paths::HoldKorriban(Game, TEXT("Spare"), TEXT("Release"), TEXT("Shyrra"));
			break;
		case ESpectrePath::NewOrder:
			Paths::Fund(Game, 4000);
			Dispatch(Game, { TEXT("Roof.Arrived") });
			Talk(Game, TEXT("RoofArrival"));
			for (const FName Visitor : { FName(TEXT("VisitorPadawan")), FName(TEXT("VisitorDefector")), FName(TEXT("VisitorHealer")), FName(TEXT("VisitorGunner")) }) { Talk(Game, Visitor, { TEXT("Join") }); }
			Talk(Game, TEXT("RoofWorks"), { TEXT("Shield") });
			Talk(Game, TEXT("RoofWorks"), { TEXT("Workshop"), TEXT("Leave") });
			Talk(Game, TEXT("JoradRoof"), { TEXT("Ready") });
			Paths::HoldRoof(Game, TEXT("Invite"));
			break;
		case ESpectrePath::Criminal:
			Talk(Game, TEXT("RaxenHeist"), { TEXT("Pass"), TEXT("Go") });
			Dispatch(Game, { TEXT("Heist.Anteroom") });
			for (const FName Stone : { FName(TEXT("Hand")), FName(TEXT("Eye")) }) { Talk(Game, TEXT("VaultStones"), { Stone, TEXT("Leave") }); }
			Talk(Game, TEXT("VaultStones"), { TEXT("Flame") });
			Dispatch(Game, { TEXT("Heist.HolocronTaken"), TEXT("Heist.HolocronTaken"), TEXT("Heist.HolocronTaken") });
			Talk(Game, TEXT("MeralCaught"), { TEXT("Sorry"), TEXT("Vorga") });
			Dispatch(Game, { TEXT("Encounter.Heist.Guard"), TEXT("Heist.Away") });
			Talk(Game, TEXT("VorgaHolocrons"), { TEXT("All") });
			break;
		default:
			break;
		}
	}

	/** As far as the ring. */
	inline void CrossMandalore(FSpectreTestGame& Game)
	{
		Talk(Game, TEXT("MandoLanding"), { TEXT("Who") });
		Dispatch(Game, { TEXT("Encounter.Mando.Field"), TEXT("Mando.RoadPassed"), TEXT("Mando.BridgePassed") });
		for (const FName Reading : { FName(TEXT("MandoOrders")), FName(TEXT("MandoPay")), FName(TEXT("MandoTapes")) }) { Talk(Game, Reading); }
	}

	inline const TArray<FName>& WinKadr()
	{
		static const TArray<FName> Answers = { TEXT("Forged"), TEXT("Spare"), TEXT("Show"), TEXT("Own"), TEXT("Unknown"), TEXT("Act") };
		return Answers;
	}

	inline void FaceKadr(FSpectreTestGame& Game, const TArray<FName>& Answers)
	{
		Talk(Game, TEXT("KadrRing"), { TEXT("Forged") });
		Dispatch(Game, { TEXT("Encounter.Mando.Kadr") });
		Talk(Game, TEXT("KadrFate"), Answers);
	}

	/** Home again, with the empty circle on the table. */
	inline void SolveMandalore(FSpectreTestGame& Game, const TArray<FName>& Answers = { TEXT("Spare"), TEXT("Keep") })
	{
		CrossMandalore(Game);
		FaceKadr(Game, Answers);
		Talk(Game, TEXT("MandoNetwork"));
		Talk(Game, TEXT("MandoExit"), { TEXT("Leave") });
	}

	inline void ReachEndgame(FSpectreTestGame& Game, ESpectrePath Path, bool bAlliance = false)
	{
		FinishPathMission(Game, Path, bAlliance);
		SolveMandalore(Game);
	}

	/** Nobody can sign the register with friends (GDD 10.5), so they come out of an old save. */
	inline void SmuggleFriends(FSpectreTestGame& Game, const TArray<FName>& Friends)
	{
		FSpectreStoryState State = Game.State();
		for (const FName Friend : Friends) { State.Companions.FindOrAdd(Friend).bRecruited = true; }
		Game.Story->RestoreState(State);
	}

	// --- Chapter 10, one path at a time ---

	inline void TakeTheDam(FSpectreTestGame& Game, FName Lever)
	{
		Talk(Game, TEXT("ChairReport"), { TEXT("Hand"), TEXT("Go") });
		Dispatch(Game, { TEXT("Encounter.Dam.Shore") });
		Talk(Game, TEXT("DamLevers"), { Lever, TEXT("Road") });
		Dispatch(Game, { TEXT("Encounter.Dam.Gallery"), TEXT("Encounter.Dam.Commander") });
	}

	inline void BesiegeTemple(FSpectreTestGame& Game, FName Children)
	{
		Talk(Game, TEXT("ThorneWarrant"), { TEXT("Read"), TEXT("Ready") });
		Talk(Game, TEXT("SiegeOfficer"), { TEXT("Read") });
		Dispatch(Game, { TEXT("Encounter.Siege.Steps"), TEXT("Encounter.Siege.Hall") });
		Talk(Game, TEXT("SiegeChildren"), { Children });
		Dispatch(Game, { TEXT("Encounter.Siege.Selan") });
		Talk(Game, TEXT("SiegeRhyne"), { TEXT("Warrant"), TEXT("Put") });
		Dispatch(Game, { TEXT("Encounter.Siege.Rhyne") });
	}

	/** Takes these decisions for the New Order, builds these works, and takes in whoever fits. */
	inline void BuildTheWay(FSpectreTestGame& Game, const TArray<FName>& Answers, const TArray<FName>& Works)
	{
		Talk(Game, TEXT("WayJorad"), { TEXT("Tell"), TEXT("Do") });
		for (const FName Question : { FName(TEXT("WayAskDoor")), FName(TEXT("WayAskLead")), FName(TEXT("WayAskWar")), FName(TEXT("WayAskBooks")), FName(TEXT("WayAskWatch")) }) { Talk(Game, Question, Answers); }
		for (const FName Work : Works) { Talk(Game, TEXT("WayWorks"), { Work, TEXT("Leave") }); }
		for (const FName Newcomer : { FName(TEXT("WayRecruitJedi")), FName(TEXT("WayRecruitSith")), FName(TEXT("WayRecruitHermit")), FName(TEXT("WayRecruitPilot")), FName(TEXT("WayRecruitEnvoy")) }) { Talk(Game, Newcomer, { TEXT("Yes"), TEXT("Later") }); }
	}

	inline void HoldTheNight(FSpectreTestGame& Game)
	{
		Talk(Game, TEXT("WayJorad"), { TEXT("Ready"), TEXT("Later") });
		Talk(Game, TEXT("WayJorad"), { TEXT("Later") });
		Dispatch(Game, { TEXT("Encounter.Way.Court") });
		Talk(Game, TEXT("WayLift"), { TEXT("Fly") });
		Dispatch(Game, { TEXT("Way.OrbitClear") });
		Talk(Game, TEXT("WayLeaders"));
		Dispatch(Game, { TEXT("Encounter.Way.Leaders") });
	}

	/** Varko Senn in time, then Kell Rusk. */
	inline void HuntTheFirstTwo(FSpectreTestGame& Game, FName Fate)
	{
		Dispatch(Game, { TEXT("Post.Arrived") });
		Talk(Game, TEXT("PostJammer"));
		Dispatch(Game, { TEXT("Post.GeneratorOn"), TEXT("Post.GeneratorOn"), TEXT("Encounter.Post.Team") });
		Talk(Game, TEXT("PostVarko"));
		Dispatch(Game, { TEXT("Encounter.Post.Varko") });
		Talk(Game, TEXT("PostVarkoFate"), { Fate });
		Talk(Game, TEXT("ScrapPilot"));
		Dispatch(Game, { TEXT("Scrap.EchoFound"), TEXT("Scrap.EchoFound"), TEXT("Scrap.EchoFound"), TEXT("Encounter.Scrap.Crew") });
		Talk(Game, TEXT("ScrapKell"));
		Dispatch(Game, { TEXT("Encounter.Scrap.Kell") });
		Talk(Game, TEXT("ScrapKellFate"), { Fate });
	}

	inline void HuntTheFour(FSpectreTestGame& Game, bool bRuskLives, FName Fate)
	{
		Talk(Game, TEXT("DeadRegister"), { TEXT("Names"), TEXT("Take") });
		Dispatch(Game, { TEXT("Post.Arrived") });
		Talk(Game, bRuskLives ? TEXT("PostJammer") : TEXT("PostTooLate"));
		Dispatch(Game, { TEXT("Post.GeneratorOn"), TEXT("Post.GeneratorOn"), TEXT("Encounter.Post.Team") });
		Talk(Game, TEXT("PostVarko"));
		Dispatch(Game, { TEXT("Encounter.Post.Varko") });
		Talk(Game, TEXT("PostVarkoFate"), { Fate });
		Talk(Game, TEXT("ScrapPilot"));
		Dispatch(Game, { TEXT("Scrap.EchoFound"), TEXT("Scrap.EchoFound"), TEXT("Scrap.EchoFound"), TEXT("Encounter.Scrap.Crew") });
		Talk(Game, TEXT("ScrapKell"));
		Dispatch(Game, { TEXT("Encounter.Scrap.Kell") });
		Talk(Game, TEXT("ScrapKellFate"), { Fate });
		Talk(Game, TEXT("ServiceOrlin"));
		Dispatch(Game, { TEXT("Service.SignFound"), TEXT("Service.SignFound"), TEXT("Service.SignFound") });
		Talk(Game, TEXT("ServiceMarren"));
		Dispatch(Game, { TEXT("Encounter.Service.Marren") });
		Talk(Game, TEXT("ServiceMarrenFate"), { Fate });
		Talk(Game, TEXT("MarketSelka"));
		Dispatch(Game, { TEXT("Encounter.Market.Raid") });
		Talk(Game, TEXT("MarketSelkaFound"));
		for (const FName Seller : { FName(TEXT("MarketRugs")), FName(TEXT("MarketClocks")), FName(TEXT("MarketMasks")) }) { Talk(Game, Seller); }
		Talk(Game, TEXT("MarketDrel"));
		Dispatch(Game, { TEXT("Encounter.Market.Drel") });
		Talk(Game, TEXT("MarketDrelFate"), { Fate });
	}
}

#endif
