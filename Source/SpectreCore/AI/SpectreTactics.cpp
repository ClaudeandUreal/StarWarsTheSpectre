// Star Wars: The Spectre - how enemies judge a situation (GDD 16.4).

#include "AI/SpectreTactics.h"

namespace
{
	constexpr float Hysteresis = 90.f;
	/** An attack may be chosen from this far outside its range. */
	constexpr float ApproachAllowance = 260.f;
}

uint32 FSpectreTactics::Assess(const FSpectreSituation& Situation, const FSpectreBehaviour& Behaviour, uint32 Previous)
{
	uint32 Facts = 0;
	auto Set = [&Facts](ESpectreFact Fact, bool bTrue) { if (bTrue) { Facts |= Bit(Fact); } };
	Set(ESpectreFact::Dead, !Situation.bAlive);
	Set(ESpectreFact::Helpless, Situation.bHelpless);
	if (Situation.bEngaged)
	{
		const float RetreatUntil = Behaviour.RetreatDistance + (Has(Previous, ESpectreFact::TooClose) ? Hysteresis * 1.5f : 0.f);
		const float ApproachUntil = Behaviour.MaxDistance - (Has(Previous, ESpectreFact::TooFar) ? Hysteresis : 0.f);
		Set(ESpectreFact::Engaged, true);
		Set(ESpectreFact::ReadyToAttack, Situation.bHasTurn);
		Set(ESpectreFact::TooClose, Behaviour.RetreatDistance > 0.f && Situation.Distance < RetreatUntil);
		Set(ESpectreFact::WantsToFlank, Situation.bFlanking);
		Set(ESpectreFact::TooFar, !Situation.bSees || Situation.Distance > ApproachUntil);
	}
	else
	{
		Set(ESpectreFact::Suspicious, Situation.bSees);
		Set(ESpectreFact::Searching, Situation.bRemembers);
	}
	return Facts;
}

const FSpectreAttackOption* FSpectreTactics::ChooseAttack(const FSpectreBehaviour& Behaviour, float Distance, float HealthFraction, const TMap<FName, float>& Cooldowns, float Random)
{
	auto GetWeight = [&](const FSpectreAttackOption& Option)
	{
		if (Distance < Option.MinRange || Distance > Option.MaxRange + ApproachAllowance || HealthFraction > Option.BelowHealth || Cooldowns.FindRef(Option.MoveId) > 0.f)
		{
			return 0.f;
		}
		return Distance <= Option.MaxRange ? Option.Weight : Option.Weight * 0.35f;
	};
	float Total = 0.f;
	for (const FSpectreAttackOption& Option : Behaviour.Attacks) { Total += GetWeight(Option); }
	float Left = FMath::Clamp(Random, 0.f, 0.9999f) * Total;
	for (const FSpectreAttackOption& Option : Behaviour.Attacks)
	{
		const float Weight = GetWeight(Option);
		if (Weight > 0.f && Left < Weight) { return &Option; }
		Left -= Weight;
	}
	return nullptr;
}

float FSpectreTactics::ChoosePause(const FSpectreBehaviour& Behaviour, float Aggression, float Random)
{
	return FMath::Lerp(Behaviour.MinPause, Behaviour.MaxPause, FMath::Clamp(Random, 0.f, 1.f)) / FMath::Max(Aggression, 0.1f);
}
