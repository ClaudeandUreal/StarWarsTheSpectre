// Star Wars: The Spectre - how enemies judge a situation, tested without a level.

#include "Tests/SpectreTestGame.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AI/SpectreTactics.h"
#include "Combat/SpectreCombatAssets.h"

using FTactics = FSpectreTactics;
using EFact = ESpectreFact;

namespace
{
	const FSpectreCombatDatabase& GetTacticsData()
	{
		static const FSpectreCombatDatabase Data = FSpectreCombatDatabase::LoadFromAssets();
		return Data;
	}

	const FSpectreBehaviour& GetBehaviour(FName CombatantId) { return GetTacticsData().Combatants.FindChecked(CombatantId).Behaviour; }
}

SPECTRE_TEST(FSpectreTacticsFactsTest, "AI.Facts")
bool FSpectreTacticsFactsTest::RunTest(const FString&)
{
	const FSpectreBehaviour& Gunner = GetBehaviour(TEXT("PirateBlaster"));
	FSpectreSituation Now;
	TestEqual(TEXT("Nothing going on"), FTactics::Assess(Now, Gunner, 0), 0u);

	Now.bSees = true;
	TestTrue(TEXT("Seeing someone makes it suspicious first"), FTactics::Has(FTactics::Assess(Now, Gunner, 0), EFact::Suspicious));
	TestFalse(TEXT("Not hostile yet"), FTactics::Has(FTactics::Assess(Now, Gunner, 0), EFact::Engaged));

	Now.bEngaged = true;
	Now.Distance = Gunner.MaxDistance + 300.f;
	uint32 Facts = FTactics::Assess(Now, Gunner, 0);
	TestTrue(TEXT("Too far away"), FTactics::Has(Facts, EFact::TooFar));
	TestFalse(TEXT("No longer merely suspicious"), FTactics::Has(Facts, EFact::Suspicious));
	Now.Distance = Gunner.MaxDistance - 10.f;
	TestTrue(TEXT("It walks well into its range before it stops"), FTactics::Has(FTactics::Assess(Now, Gunner, Facts), EFact::TooFar));
	TestFalse(TEXT("But does not set off again at once"), FTactics::Has(FTactics::Assess(Now, Gunner, 0), EFact::TooFar));
	Now.bSees = false;
	TestTrue(TEXT("Behind cover it has to come closer"), FTactics::Has(FTactics::Assess(Now, Gunner, 0), EFact::TooFar));

	Now.bSees = true;
	Now.Distance = Gunner.RetreatDistance - 10.f;
	Facts = FTactics::Assess(Now, Gunner, 0);
	TestTrue(TEXT("A gunner backs away"), FTactics::Has(Facts, EFact::TooClose));
	Now.Distance = Gunner.RetreatDistance + 50.f;
	TestTrue(TEXT("Until there is some room"), FTactics::Has(FTactics::Assess(Now, Gunner, Facts), EFact::TooClose));
	TestFalse(TEXT("A droid with a blade does not"), FTactics::Has(FTactics::Assess(Now, GetBehaviour(TEXT("PirateBlade")), 0), EFact::TooClose));

	FSpectreSituation Lost;
	Lost.bRemembers = true;
	TestTrue(TEXT("It searches where it last saw someone"), FTactics::Has(FTactics::Assess(Lost, Gunner, 0), EFact::Searching));
	return true;
}

SPECTRE_TEST(FSpectreTacticsAttackTest, "AI.Attacks")
bool FSpectreTacticsAttackTest::RunTest(const FString&)
{
	const FSpectreBehaviour& Bodyguard = GetBehaviour(TEXT("Bodyguard"));
	const TMap<FName, float> Rested;
	TMap<FName, float> Tired;
	Tired.Add(TEXT("Slam"), 1.f);
	int32 Slams = 0;
	int32 Sweeps = 0;
	for (float Random = 0.f; Random <= 1.f; Random += 0.02f)
	{
		const FSpectreAttackOption* Near = FTactics::ChooseAttack(Bodyguard, 200.f, 1.f, Rested, Random);
		if (!TestNotNull(TEXT("There is always an attack up close"), Near)) { return false; }
		TestNotEqual(TEXT("No charge up close"), Near->MoveId, FName(TEXT("Charge")));
		Slams += Near->MoveId == TEXT("Slam") ? 1 : 0;
		Sweeps += Near->MoveId == TEXT("Sweep") ? 1 : 0;
		TestNotEqual(TEXT("An attack on cooldown is left out"), FTactics::ChooseAttack(Bodyguard, 200.f, 1.f, Tired, Random)->MoveId, FName(TEXT("Slam")));
		TestEqual(TEXT("From far away it charges"), FTactics::ChooseAttack(Bodyguard, 850.f, 1.f, Rested, Random)->MoveId, FName(TEXT("Charge")));
	}
	TestTrue(TEXT("Both attacks happen, the heavier one less often"), Slams > 0 && Sweeps > Slams);
	TestNull(TEXT("Out of reach of everything"), FTactics::ChooseAttack(Bodyguard, 5000.f, 1.f, Rested, 0.5f));

	// Nobody may prefer to stand where it can do nothing.
	for (const auto& Entry : GetTacticsData().Combatants)
	{
		const FSpectreBehaviour& Behaviour = Entry.Value.Behaviour;
		if (Behaviour.Attacks.IsEmpty()) { continue; }
		for (float Distance = FMath::Max(Behaviour.MinDistance, 100.f); Distance <= Behaviour.MaxDistance; Distance += 25.f)
		{
			TestNotNull(FString::Printf(TEXT("%s has an attack from %.0f cm"), *Entry.Key.ToString(), Distance), FTactics::ChooseAttack(Behaviour, Distance, 1.f, Rested, 0.5f));
		}
	}

	TestTrue(TEXT("Harder difficulties leave less time"), FTactics::ChoosePause(Bodyguard, 1.4f, 0.5f) < FTactics::ChoosePause(Bodyguard, 1.f, 0.5f));
	TestTrue(TEXT("Easier ones more"), FTactics::ChoosePause(Bodyguard, 0.7f, 0.5f) > FTactics::ChoosePause(Bodyguard, 1.f, 0.5f));
	return true;
}

#endif
