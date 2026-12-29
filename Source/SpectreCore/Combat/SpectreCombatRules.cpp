// Star Wars: The Spectre - the rules of a fight (GDD 5.6).

#include "Combat/SpectreCombatRules.h"
#include "Story/SpectreGameplayTags.h"

using EAction = ESpectreCombatAction;
using ERequest = ESpectreCombatRequest;

namespace
{
	/** The clock never moves further than this at once, so windows are equally long at any frame rate. */
	constexpr float MaxStep = 1.f / 120.f;
	constexpr float GuardRaiseSeconds = 0.08f;
	constexpr float SettleSeconds = 0.2f;
	constexpr float ContactSeconds = 0.22f;
	/** Part of the recovery in which a stopped weapon leaves the guard. */
	constexpr float WithdrawPhase = 0.7f;
	/** Nobody stays in the grip of a finisher whose attacker has disappeared. */
	constexpr float FinishedTimeout = 4.f;
}

// --- Data helpers ---

float FSpectreMove::PhaseAt(float Seconds) const
{
	if (Seconds < Windup) { return Seconds / Windup; }
	if (Seconds < Windup + Active) { return 1.f + (Seconds - Windup) / Active; }
	return Recovery > 0.f ? FMath::Min(2.f + (Seconds - Windup - Active) / Recovery, 3.f) : 3.f;
}

float FSpectreMove::SecondsAt(float Phase) const
{
	if (Phase < 1.f) { return Phase * Windup; }
	if (Phase < 2.f) { return Windup + (Phase - 1.f) * Active; }
	return Windup + Active + (FMath::Min(Phase, 3.f) - 2.f) * Recovery;
}

const FSpectreDifficultyData& FSpectreCombatTuning::GetDifficulty(ESpectreDifficulty Difficulty) const
{
	static const FSpectreDifficultyData Default;
	const FSpectreDifficultyData* Found = Difficulties.FindByPredicate([Difficulty](const FSpectreDifficultyData& Entry) { return Entry.Difficulty == Difficulty; });
	return Found ? *Found : Default;
}

const FSpectreAbilityData* FSpectreFighter::FindAbility(FName AbilityId) const
{
	const FSpectreAbilityData* const* Found = Abilities.FindByPredicate([AbilityId](const FSpectreAbilityData* Ability) { return Ability->AbilityId == AbilityId; });
	return Found ? *Found : nullptr;
}

void FSpectreFighter::Wear(const FSpectreOutfit& Outfit, const TMap<FName, FSpectreMoveset>& Movesets)
{
	if (!IsValid())
	{
		return;
	}
	OwnData = MakeShared<FSpectreCombatantData>(*Data);
	Data = OwnData.Get();
	if (Outfit.Weapon) { OwnData->Weapon = *Outfit.Weapon; }
	if (Outfit.WeaponColour) { OwnData->WeaponColour = *Outfit.WeaponColour; }
	if (Outfit.HiltColour) { OwnData->HiltColour = *Outfit.HiltColour; }
	FSpectreAttributes& Own = OwnData->Attributes;
	Own.MaxHealth += Outfit.Health;
	Own.Defence = FMath::Min(Own.Defence + Outfit.Defence, 0.6f);
	if (Own.MaxGuard > 0.f) { Own.MaxGuard += Outfit.Guard; }
	Own.MaxFocus += Outfit.Focus;
	Own.MeleeDamage *= 1.f + Outfit.Damage;
	Own.ParrySkill *= 1.f + Outfit.Parry;
	Own.ForcePower *= 1.f + Outfit.ForcePower;
	Own.ParryHeal += Outfit.ParryHeal;
	Own.ForceDamage += Outfit.ForceDamage;
	Own.StaggerResistance += Outfit.Steadiness;
	if (Outfit.RangedDamage > 0.f) { Own.RangedDamage = Outfit.RangedDamage; }
	if (const FSpectreMoveset* Chosen = Movesets.Find(Outfit.MovesetId))
	{
		Moveset = Chosen;
		OwnData->MovesetId = Outfit.MovesetId;
	}
	if (Outfit.BladeScale != 1.f)
	{
		OwnMoveset = MakeShared<FSpectreMoveset>(*Moveset);
		OwnMoveset->BladeLength *= Outfit.BladeScale;
		OwnMoveset->RearBladeLength *= Outfit.BladeScale;
		OwnMoveset->OffBladeLength *= Outfit.BladeScale;
		Moveset = OwnMoveset.Get();
	}
}

namespace
{
	/** Whoever gives up kneels, everybody else falls. */
	FName GetLastMove(const FSpectreFighter& Fighter) { return Fighter.Data->bYields ? SpectreMoves::Yield : SpectreMoves::Death; }
}

FSpectreCombatState FSpectreCombatRules::MakeState(const FSpectreFighter& Fighter)
{
	FSpectreCombatState State;
	const FSpectreAttributes& Attributes = Fighter.Attributes();
	State.Health = Attributes.MaxHealth;
	State.Guard = Attributes.MaxGuard;
	State.Focus = Attributes.MaxFocus;
	State.From = Fighter.Moveset->Ready;
	State.Time = SettleSeconds;
	return State;
}

// --- Questions ---

float FSpectreCombatRules::GetActionLength(const FSpectreCombatState& State, const FSpectreFighter& Fighter)
{
	switch (State.Action)
	{
	case EAction::Ready:
	case EAction::Blocking:
	case EAction::Airborne:
	case EAction::Dead:
		return MAX_flt;
	case EAction::Broken:
		return Fighter.Tuning->BrokenSeconds;
	case EAction::Finished:
		return FinishedTimeout;
	default:
		{
			const FSpectreMove* Move = GetMove(State, Fighter);
			return Move ? Move->GetLength() : 0.f;
		}
	}
}

float FSpectreCombatRules::GetPhase(const FSpectreCombatState& State, const FSpectreFighter& Fighter)
{
	const FSpectreMove* Move = GetMove(State, Fighter);
	if (!Move)
	{
		return 0.f;
	}
	const bool bHeld = State.Action == EAction::Broken || State.Action == EAction::Airborne || State.Action == EAction::Finished || State.Action == EAction::Dead;
	if (!bHeld)
	{
		return Move->PhaseAt(State.Time);
	}
	// These last longer than their clip: hold the middle, and only then play the recovery.
	const float RecoveryFrom = State.Action == EAction::Broken ? GetActionLength(State, Fighter) - Move->Recovery : MAX_flt;
	if (State.Time >= RecoveryFrom)
	{
		return Move->PhaseAt(Move->Windup + Move->Active + State.Time - RecoveryFrom);
	}
	return Move->PhaseAt(FMath::Min(State.Time, Move->Windup + Move->Active * 0.999f));
}

FSpectrePose FSpectreCombatRules::GetPose(const FSpectreCombatState& State, const FSpectreFighter& Fighter)
{
	const FSpectreMoveset& Moveset = *Fighter.Moveset;
	const FSpectrePose Rest = State.bArmed ? Moveset.Ready : FSpectrePose();
	if (State.Action == EAction::Ready)
	{
		return FSpectrePose::Lerp(State.From, Rest, FMath::SmoothStep(0.f, 1.f, State.Time / SettleSeconds));
	}
	if (State.Action == EAction::Blocking)
	{
		const FSpectrePose Guard = FSpectrePose::Lerp(State.From, Moveset.Guard, FMath::SmoothStep(0.f, 1.f, State.Time / GuardRaiseSeconds));
		return State.ContactAgo < ContactSeconds ? SpectrePose::MeetAt(Guard, State.Contact, Moveset.BladeLength, 1.f - FMath::Square(State.ContactAgo / ContactSeconds)) : Guard;
	}
	const FSpectreMove* Move = GetMove(State, Fighter);
	if (!Move)
	{
		return Rest;
	}
	const float Phase = GetPhase(State, Fighter);
	const FSpectrePose Moving = SpectrePose::Sample(Move->Keys, Phase, State.From, Rest);
	if (State.StoppedAt <= 0.f)
	{
		return Moving;
	}
	return FSpectrePose::Lerp(SpectrePose::Sample(Move->Keys, State.StoppedAt, State.From, Rest), Moving, FMath::SmoothStep(2.f, 2.f + WithdrawPhase, Phase));
}

bool FSpectreCombatRules::IsStriking(const FSpectreCombatState& State, const FSpectreFighter& Fighter)
{
	const FSpectreMove* Move = State.Action == EAction::Attacking ? GetMove(State, Fighter) : nullptr;
	return Move && Move->IsAttack() && State.Time >= Move->Windup && State.Time < Move->Windup + Move->Active;
}

float FSpectreCombatRules::GetTimeToStrike(const FSpectreCombatState& State, const FSpectreFighter& Fighter)
{
	const FSpectreMove* Move = State.Action == EAction::Attacking ? GetMove(State, Fighter) : nullptr;
	return Move && Move->IsAttack() && State.Time < Move->Windup ? (Move->Windup - State.Time) / FMath::Max(State.Speed, 0.01f) : MAX_flt;
}

float FSpectreCombatRules::GetParryWindow(const FSpectreFighter& Fighter)
{
	return Fighter.Tuning->ParryWindow * Fighter.Moveset->ParryWindow * Fighter.Attributes().ParrySkill * (Fighter.bPlayer ? Fighter.Difficulty->ParryWindow : 1.f);
}

bool FSpectreCombatRules::IsParryOpen(const FSpectreCombatState& State, const FSpectreFighter& Fighter)
{
	return State.Action == EAction::Blocking && State.bParryArmed && State.Time < GetParryWindow(Fighter);
}

bool FSpectreCombatRules::IsInvulnerable(const FSpectreCombatState& State, const FSpectreFighter& Fighter)
{
	return State.bSheltered || State.Action == EAction::Finishing || State.Action == EAction::Finished || State.Action == EAction::Dead
		|| (State.Action == EAction::Dodging && State.Time < Fighter.Tuning->DodgeInvulnerability);
}

bool FSpectreCombatRules::IsHelpless(const FSpectreCombatState& State)
{
	switch (State.Action)
	{
	case EAction::Flinching:
	case EAction::Recoiling:
	case EAction::GuardBroken:
	case EAction::Broken:
	case EAction::Airborne:
	case EAction::Down:
	case EAction::Finished:
	case EAction::Dead:
		return true;
	default:
		return false;
	}
}

bool FSpectreCombatRules::CanInterrupt(const FSpectreCombatState& State, const FSpectreFighter& Fighter, ERequest Request)
{
	switch (State.Action)
	{
	case EAction::Ready:
	case EAction::Blocking:
	case EAction::Parrying:
		return true;
	case EAction::Attacking:
	case EAction::UsingForce:
	case EAction::Dodging:
	case EAction::Finishing:
		{
			const FSpectreMove* Move = GetMove(State, Fighter);
			if (!Move)
			{
				return true;
			}
			const float Phase = Move->PhaseAt(State.Time);
			const bool bDefensive = Request != ERequest::Light && Request != ERequest::Heavy;
			const bool bMayAbandon = State.Action == EAction::Attacking || State.Action == EAction::UsingForce;
			return Phase >= Move->CancelFrom || (bMayAbandon && bDefensive && Phase < Move->CancelUntil);
		}
	default:
		return false;
	}
}

float FSpectreCombatRules::GetMoveScale(const FSpectreCombatState& State, const FSpectreFighter& Fighter)
{
	switch (State.Action)
	{
	case EAction::Ready:
		return 1.f;
	case EAction::Blocking:
	case EAction::Parrying:
		return 0.4f;
	case EAction::UsingForce:
		return 0.35f;
	case EAction::Attacking:
		{
			// Enemies with guns walk while they shoot. Blades plant their feet: the lunge does the moving.
			const FSpectreMove* Move = GetMove(State, Fighter);
			return Move && Move->Shots > 0 ? 0.35f : 0.f;
		}
	default:
		return 0.f;
	}
}

float FSpectreCombatRules::GetStaggerResistance(const FSpectreCombatState& State, const FSpectreFighter& Fighter)
{
	const FSpectreMove* Move = State.Action == EAction::Attacking ? GetMove(State, Fighter) : nullptr;
	const bool bArmoured = Move && State.Time < Move->Windup + Move->Active;
	return Fighter.Attributes().StaggerResistance + (bArmoured ? Move->Armour : 0.f);
}

FGameplayTagContainer FSpectreCombatRules::GetTags(const FSpectreCombatState& State, const FSpectreFighter& Fighter)
{
	FGameplayTagContainer Tags;
	switch (State.Action)
	{
	case EAction::Attacking: Tags.AddTag(SpectreTags::State_Attacking); break;
	case EAction::Blocking:
		Tags.AddTag(SpectreTags::State_Blocking);
		if (IsParryOpen(State, Fighter)) { Tags.AddTag(SpectreTags::State_Parrying); }
		break;
	case EAction::Parrying: Tags.AddTag(SpectreTags::State_Parrying); break;
	case EAction::Dodging: Tags.AddTag(SpectreTags::State_Dodging); break;
	case EAction::UsingForce: Tags.AddTag(SpectreTags::State_UsingForce); break;
	case EAction::Flinching:
	case EAction::Recoiling:
	case EAction::Airborne:
	case EAction::Down: Tags.AddTag(SpectreTags::State_Staggered); break;
	case EAction::GuardBroken:
		Tags.AddTag(SpectreTags::State_Staggered);
		Tags.AddTag(SpectreTags::State_GuardBroken);
		break;
	case EAction::Broken:
		Tags.AddTag(SpectreTags::State_Staggered);
		Tags.AddTag(SpectreTags::State_Exposed);
		break;
	case EAction::Dead: Tags.AddTag(SpectreTags::State_Dead); break;
	default: break;
	}
	return Tags;
}

// --- Requests ---

void FSpectreCombatRules::Begin(FSpectreCombatState& State, const FSpectreFighter& Fighter, EAction Action, FName MoveId)
{
	State.From = GetPose(State, Fighter);
	State.Action = Action;
	State.MoveId = MoveId;
	State.Time = 0.f;
	State.ContactAgo = MAX_flt;
	State.StoppedAt = 0.f;
	State.Struck.Reset();
	State.Buffered = ERequest::None;
}

bool FSpectreCombatRules::TryStart(FSpectreCombatState& State, const FSpectreFighter& Fighter, ERequest Request, FName AbilityId, bool bSprinting)
{
	if (!CanInterrupt(State, Fighter, Request))
	{
		return false;
	}
	const FSpectreMoveset& Moveset = *Fighter.Moveset;
	switch (Request)
	{
	case ERequest::Light:
	case ERequest::Heavy:
		{
			const bool bHeavy = Request == ERequest::Heavy;
			const FSpectreMove* Previous = State.Action == EAction::Attacking ? GetMove(State, Fighter) : nullptr;
			FName MoveId = Previous ? (bHeavy ? Previous->NextHeavy : Previous->NextLight) : NAME_None;
			if (MoveId.IsNone() && State.RiposteTime > 0.f) { MoveId = Moveset.Riposte; }
			if (MoveId.IsNone() && bSprinting) { MoveId = Moveset.Sprint; }
			if (MoveId.IsNone()) { MoveId = bHeavy ? Moveset.Heavy : Moveset.Light; }
			return StartAttack(State, Fighter, MoveId);
		}
	case ERequest::Dodge:
		Begin(State, Fighter, EAction::Dodging, SpectreMoves::Dodge);
		State.Speed = 1.f;
		return true;
	case ERequest::Ability:
		{
			const FSpectreAbilityData* Ability = Fighter.FindAbility(AbilityId);
			if (!Ability || State.Focus < Ability->FocusCost || State.Cooldowns.FindRef(AbilityId) > 0.f)
			{
				return false;
			}
			Begin(State, Fighter, EAction::UsingForce, Ability->MoveId);
			State.Speed = 1.f;
			State.AbilityId = AbilityId;
			return true;
		}
	default:
		return false;
	}
}

ESpectreRequestResult FSpectreCombatRules::Ask(FSpectreCombatState& State, const FSpectreFighter& Fighter, ERequest Request, FName AbilityId, bool bSprinting)
{
	if (!State.IsAlive() || (!State.bArmed && (Request == ERequest::Light || Request == ERequest::Heavy)))
	{
		return ESpectreRequestResult::Refused;
	}
	if (TryStart(State, Fighter, Request, AbilityId, bSprinting))
	{
		return ESpectreRequestResult::Started;
	}
	State.Buffered = Request;
	State.BufferedAbility = AbilityId;
	State.bBufferedSprint = bSprinting;
	State.BufferedAgo = 0.f;
	return ESpectreRequestResult::Buffered;
}

ESpectreRequestResult FSpectreCombatRules::RequestAttack(FSpectreCombatState& State, const FSpectreFighter& Fighter, bool bHeavy, bool bSprinting)
{
	return Ask(State, Fighter, bHeavy ? ERequest::Heavy : ERequest::Light, NAME_None, bSprinting);
}

ESpectreRequestResult FSpectreCombatRules::RequestDodge(FSpectreCombatState& State, const FSpectreFighter& Fighter)
{
	return Ask(State, Fighter, ERequest::Dodge, NAME_None, false);
}

ESpectreRequestResult FSpectreCombatRules::RequestAbility(FSpectreCombatState& State, const FSpectreFighter& Fighter, FName AbilityId)
{
	const FSpectreAbilityData* Ability = Fighter.FindAbility(AbilityId);
	if (!Ability) { return ESpectreRequestResult::Refused; }
	if (State.Focus < Ability->FocusCost) { return ESpectreRequestResult::NotEnoughFocus; }
	if (State.Cooldowns.FindRef(AbilityId) > Fighter.Tuning->InputBuffer) { return ESpectreRequestResult::OnCooldown; }
	return Ask(State, Fighter, ERequest::Ability, AbilityId, false);
}

void FSpectreCombatRules::SetGuard(FSpectreCombatState& State, const FSpectreFighter& Fighter, bool bWanted)
{
	if (bWanted == State.bWantsGuard)
	{
		return;
	}
	State.bWantsGuard = bWanted;
	if (bWanted)
	{
		State.bParryArmed = State.ParryLockout <= 0.f;
		State.GuardPressedAgo = 0.f;
	}
}

bool FSpectreCombatRules::KeepsGuardUp(const FSpectreCombatState& State, const FSpectreFighter& Fighter)
{
	return State.bWantsGuard || (State.bParryArmed && (State.Action == EAction::Blocking ? IsParryOpen(State, Fighter) : State.GuardPressedAgo <= Fighter.Tuning->InputBuffer));
}

bool FSpectreCombatRules::StartAttack(FSpectreCombatState& State, const FSpectreFighter& Fighter, FName MoveId)
{
	const FSpectreMove* Move = Fighter.Moveset->Find(MoveId);
	if (!Move || !Move->IsAttack() || !State.bArmed || !CanInterrupt(State, Fighter, ERequest::Light) || (Move->Heat > 0.f && State.bOverheated))
	{
		return false;
	}
	Begin(State, Fighter, EAction::Attacking, MoveId);
	State.RiposteTime = 0.f;
	State.BlocksInARow = 0;
	if (Move->Heat > 0.f)
	{
		State.Heat = FMath::Min(State.Heat + Move->Heat, Fighter.Tuning->HeatLimit);
		State.bOverheated = State.Heat >= Fighter.Tuning->HeatLimit;
		State.HeatDelay = Fighter.Tuning->CoolingDelay;
	}
	const FSpectreAttributes& Attributes = Fighter.Attributes();
	State.Speed = State.Health < Attributes.MaxHealth * 0.5f ? Fighter.Data->Behaviour.WoundedSpeed : 1.f;
	return true;
}

// --- Time ---

void FSpectreCombatRules::Advance(FSpectreCombatState& State, const FSpectreFighter& Fighter, float Seconds, TArray<FSpectreCombatEvent>& OutEvents)
{
	while (Seconds > UE_SMALL_NUMBER)
	{
		const float Now = FMath::Min(Seconds, MaxStep);
		Step(State, Fighter, Now, OutEvents);
		Seconds -= Now;
	}
}

void FSpectreCombatRules::Step(FSpectreCombatState& State, const FSpectreFighter& Fighter, float Seconds, TArray<FSpectreCombatEvent>& OutEvents)
{
	const FSpectreCombatTuning& Tuning = *Fighter.Tuning;
	const FSpectreAttributes& Attributes = Fighter.Attributes();

	const float Before = State.Time;
	State.Time += Seconds * (State.Action == EAction::Attacking ? State.Speed : 1.f);
	if (!State.IsAlive())
	{
		return;
	}

	auto CountDown = [Seconds](float& Timer) { Timer = FMath::Max(Timer - Seconds, 0.f); };
	CountDown(State.ParryLockout);
	CountDown(State.ParryGrace);
	CountDown(State.RiposteTime);
	CountDown(State.GuardDelay);
	CountDown(State.PostureDelay);
	CountDown(State.HeatDelay);
	CountDown(State.Boost);
	for (auto& Cooldown : State.Cooldowns)
	{
		CountDown(Cooldown.Value);
	}
	State.GuardPressedAgo += Seconds;
	State.ContactAgo += Seconds;
	State.BufferedAgo += Seconds;

	if (State.HeatDelay <= 0.f)
	{
		State.Heat = FMath::Max(State.Heat - Tuning.Cooling * Seconds, 0.f);
		State.bOverheated &= State.Heat > 0.f;
	}
	State.Focus = FMath::Min(State.Focus + Tuning.FocusRegeneration * (State.Boost > 0.f ? Tuning.BoostFocus : 1.f) * Seconds, Attributes.MaxFocus);
	if (State.GuardDelay <= 0.f && State.Action != EAction::Blocking && State.Action != EAction::GuardBroken)
	{
		State.Guard = FMath::Min(State.Guard + Tuning.GuardRegeneration * Seconds, Attributes.MaxGuard);
	}
	if (State.PostureDelay <= 0.f && State.Action != EAction::Broken)
	{
		State.Posture = FMath::Max(State.Posture - Tuning.PostureRecovery * Seconds, 0.f);
	}

	// What happens inside the move.
	if (const FSpectreMove* Move = GetMove(State, Fighter))
	{
		auto Passed = [Before, &State](float Moment) { return Before < Moment && State.Time >= Moment; };
		if (Before <= 0.f) { OutEvents.Add({ ESpectreCombatEventType::MoveStarted, State.MoveId }); }
		if (State.Action == EAction::Attacking)
		{
			if (Passed(Move->Windup)) { OutEvents.Add({ ESpectreCombatEventType::StrikeBegan, State.MoveId }); }
			for (int32 Shot = 0; Shot < Move->Shots; ++Shot)
			{
				if (Passed(Move->Windup + Move->Active * (Shot + 0.5f) / Move->Shots)) { OutEvents.Add({ ESpectreCombatEventType::ShotFired, State.MoveId }); }
			}
			if (Passed(Move->Windup + Move->Active)) { OutEvents.Add({ ESpectreCombatEventType::StrikeEnded, State.MoveId }); }
		}
		else if (State.Action == EAction::UsingForce && Passed(Move->Windup))
		{
			if (const FSpectreAbilityData* Ability = Fighter.FindAbility(State.AbilityId))
			{
				// Paid on release: an abandoned gesture costs nothing.
				State.Focus = FMath::Max(State.Focus - Ability->FocusCost, 0.f);
				State.Cooldowns.Add(State.AbilityId, Ability->Cooldown);
				OutEvents.Add({ ESpectreCombatEventType::ForceReleased, State.AbilityId });
			}
		}
		else if (State.Action == EAction::Finishing && Passed(Move->Windup))
		{
			OutEvents.Add({ ESpectreCombatEventType::FinisherStruck, State.MoveId });
		}
	}

	if (State.Time >= GetActionLength(State, Fighter))
	{
		if (State.Action == EAction::GuardBroken)
		{
			State.Guard = Attributes.MaxGuard;
		}
		if (State.Action == EAction::Broken)
		{
			State.Posture = Attributes.MaxPosture * Tuning.PostureAfterRecovery;
			State.PostureDelay = Tuning.PostureDelay;
			OutEvents.Add({ ESpectreCombatEventType::Recovered, NAME_None });
		}
		const bool bWasFinished = State.Action == EAction::Finished;
		const ERequest Waiting = State.Buffered;
		Begin(State, Fighter, bWasFinished ? EAction::Down : EAction::Ready, bWasFinished ? SpectreMoves::Down : NAME_None);
		State.Buffered = Waiting;
	}

	if (State.Buffered != ERequest::None)
	{
		if (State.BufferedAgo > Tuning.InputBuffer)
		{
			State.Buffered = ERequest::None;
		}
		else
		{
			TryStart(State, Fighter, State.Buffered, State.BufferedAbility, State.bBufferedSprint);
		}
	}

	const bool bGuarding = KeepsGuardUp(State, Fighter);
	if (!bGuarding && State.bParryArmed)
	{
		// Unused, so this was a guess. After a real parry the next one may follow at once.
		State.ParryLockout = Tuning.ParryLockout;
		State.bParryArmed = false;
	}
	if (bGuarding && State.bArmed && Attributes.MaxGuard > 0.f && State.Action != EAction::Blocking && State.Action != EAction::Parrying
		&& CanInterrupt(State, Fighter, ERequest::None))
	{
		Begin(State, Fighter, EAction::Blocking, NAME_None);
		// Holding the button through a long recovery is not a parry; pressing it a moment too early is.
		State.bParryArmed &= State.GuardPressedAgo <= Tuning.InputBuffer;
		if (IsParryOpen(State, Fighter)) { OutEvents.Add({ ESpectreCombatEventType::ParryReady, NAME_None }); }
	}
	else if (!bGuarding && State.Action == EAction::Blocking)
	{
		Begin(State, Fighter, EAction::Ready, NAME_None);
	}
}

// --- Contact ---

FSpectreStrike FSpectreCombatRules::MakeStrike(const FSpectreFighter& Attacker, const FSpectreMove& Move)
{
	FSpectreStrike Strike;
	Strike.Kind = Move.Kind;
	Strike.bRanged = Move.Shots > 0;
	Strike.bLeavesLastBlow = Attacker.Data->bAlly;
	Strike.Damage = Move.Damage * (Strike.bRanged ? Attacker.Attributes().RangedDamage : Attacker.Attributes().MeleeDamage);
	Strike.GuardDamage = Move.GuardDamage;
	Strike.PostureDamage = Move.PostureDamage;
	Strike.Stagger = Move.Stagger;
	return Strike;
}

bool FSpectreCombatRules::AddPosture(FSpectreCombatState& State, const FSpectreFighter& Fighter, float Amount)
{
	const float MaxPosture = Fighter.Attributes().MaxPosture;
	if (MaxPosture <= 0.f || Amount <= 0.f || State.Action == EAction::Broken)
	{
		return false;
	}
	State.Posture = FMath::Min(State.Posture + Amount, MaxPosture);
	State.PostureDelay = Fighter.Tuning->PostureDelay;
	if (State.Posture < MaxPosture)
	{
		return false;
	}
	Begin(State, Fighter, EAction::Broken, SpectreMoves::Broken);
	return true;
}

bool FSpectreCombatRules::SpendGuard(FSpectreCombatState& State, const FSpectreFighter& Fighter, float Amount)
{
	State.Guard = FMath::Max(State.Guard - Amount, 0.f);
	State.GuardDelay = Fighter.Tuning->GuardDelay;
	if (State.Guard > 0.f)
	{
		return false;
	}
	Begin(State, Fighter, EAction::GuardBroken, SpectreMoves::GuardBroken);
	State.BlocksInARow = 0;
	return true;
}

FSpectreHitResult FSpectreCombatRules::ResolveStrike(FSpectreCombatState* Attacker, const FSpectreFighter* AttackerFighter,
	FSpectreCombatState& Defender, const FSpectreFighter& DefenderFighter, const FSpectreStrike& Strike, const FSpectreHitContext& Context)
{
	const FSpectreCombatTuning& Tuning = *DefenderFighter.Tuning;
	const FSpectreAttributes& Attributes = DefenderFighter.Attributes();
	FSpectreHitResult Result;
	if (IsInvulnerable(Defender, DefenderFighter))
	{
		return Result;
	}

	const bool bCovered = FMath::Abs(Context.Angle) <= (DefenderFighter.Moveset->GuardAngle > 0.f ? DefenderFighter.Moveset->GuardAngle : Tuning.GuardAngle) && Strike.Kind != ESpectreStrikeKind::Unblockable;
	const bool bParrying = IsParryOpen(Defender, DefenderFighter) || (Defender.ParryGrace > 0.f && (Defender.Action == EAction::Parrying || Defender.Action == EAction::Blocking));
	if (bCovered && bParrying)
	{
		Result.Outcome = ESpectreHitOutcome::Parried;
		const FName Clip = Context.Contact.Z > 55.f ? SpectreMoves::ParryHigh : Context.Contact.Y < 0.f ? SpectreMoves::ParryLeft : SpectreMoves::ParryRight;
		Begin(Defender, DefenderFighter, EAction::Parrying, Clip);
		// The blades touch on the frame the rules say so.
		if (const FSpectreMove* Move = GetMove(Defender, DefenderFighter); Move && !Move->Keys.IsEmpty())
		{
			Defender.From = SpectrePose::MeetAt(Move->Keys[0].Pose, Context.Contact, DefenderFighter.Moveset->BladeLength, 1.f);
		}
		Defender.Contact = Context.Contact;
		Defender.ContactAgo = 0.f;
		Defender.ParryGrace = Tuning.ParryGrace;
		Defender.ParryLockout = 0.f;
		Defender.bParryArmed = false;
		Defender.RiposteTime = Tuning.RiposteWindow;
		Defender.Health = FMath::Min(Defender.Health + Attributes.ParryHeal, Attributes.MaxHealth);
		Defender.Focus = FMath::Min(Defender.Focus + Tuning.ParryFocus, Attributes.MaxFocus);
		if (Attacker && AttackerFighter)
		{
			Result.bPostureBroken = AddPosture(*Attacker, *AttackerFighter, Tuning.ParryPosture);
			if (!Result.bPostureBroken)
			{
				Begin(*Attacker, *AttackerFighter, EAction::Recoiling, SpectreMoves::Recoil);
			}
		}
		return Result;
	}

	if (bCovered && (Defender.Action == EAction::Blocking || Defender.Action == EAction::Parrying) && Defender.Guard > 0.f)
	{
		const float Cost = Strike.Kind == ESpectreStrikeKind::GuardBreaker ? Defender.Guard : DefenderFighter.Moveset->GuardCost * (Strike.bRanged ? Strike.Damage * Tuning.BoltGuardCost : Strike.GuardDamage);
		const bool bGuardBroken = SpendGuard(Defender, DefenderFighter, Cost);
		Result.Outcome = bGuardBroken ? ESpectreHitOutcome::GuardBroken : ESpectreHitOutcome::Blocked;
		if (Attacker && AttackerFighter && !bGuardBroken && Attacker->Action == EAction::Attacking)
		{
			Attacker->StoppedAt = FMath::Clamp(GetPhase(*Attacker, *AttackerFighter), 1.f, 2.f);
		}
		Result.bInterrupted = bGuardBroken;
		Result.bPostureBroken = AddPosture(Defender, DefenderFighter, Strike.PostureDamage * Tuning.BlockedPosture + (bGuardBroken ? Attributes.MaxPosture * Tuning.GuardBreakPosture : 0.f));
		if (Defender.Action == EAction::Blocking)
		{
			++Defender.BlocksInARow;
			Defender.Contact = Context.Contact;
			Defender.ContactAgo = 0.f;
		}
		return Result;
	}

	float Damage = Strike.Damage * (1.f - Attributes.Defence);
	if (FMath::Abs(Context.Angle) < 70.f) { Damage *= 1.f - Attributes.FrontDefence; }
	if (DefenderFighter.bPlayer) { Damage *= DefenderFighter.Difficulty->DamageTaken; }
	if (Defender.Action == EAction::GuardBroken) { Damage *= Tuning.GuardBrokenDamage; }
	if (Defender.Action == EAction::Broken) { Damage *= Tuning.BrokenDamage; }
	if (Attacker && Attacker->Boost > 0.f) { Damage *= Tuning.BoostDamage; }
	if (FMath::Abs(Context.Angle) > 120.f && !Strike.bRanged) { Damage *= Tuning.BackstabDamage; }

	Result.Outcome = ESpectreHitOutcome::Hit;
	Result.Damage = FMath::Min(Damage, DefenderFighter.Data->bAlly || Strike.bLeavesLastBlow ? FMath::Max(Defender.Health - 1.f, 0.f) : Defender.Health);
	Defender.Health -= Result.Damage;
	Defender.BlocksInARow = 0;
	Defender.GuardDelay = FMath::Max(Defender.GuardDelay, Tuning.GuardDelay);
	if (Attacker && AttackerFighter)
	{
		Attacker->Focus = FMath::Min(Attacker->Focus + Tuning.FocusPerHit, AttackerFighter->Attributes().MaxFocus);
	}

	if (Defender.Health <= 0.f)
	{
		Result.Outcome = ESpectreHitOutcome::Killed;
		Begin(Defender, DefenderFighter, EAction::Dead, GetLastMove(DefenderFighter));
		return Result;
	}
	const float Resistance = GetStaggerResistance(Defender, DefenderFighter);
	// Whoever an ally would have ended stands open to the player's finisher instead.
	Result.bPostureBroken = AddPosture(Defender, DefenderFighter, Strike.bLeavesLastBlow && Defender.Health <= 1.f ? Attributes.MaxPosture : Strike.PostureDamage);
	Result.bInterrupted = Result.bPostureBroken;
	const bool bAlreadyWorse = Defender.Action == EAction::Broken || Defender.Action == EAction::GuardBroken || Defender.Action == EAction::Airborne || Defender.Action == EAction::Down;
	if (!bAlreadyWorse && Strike.Stagger > Resistance)
	{
		Begin(Defender, DefenderFighter, EAction::Flinching, SpectreMoves::Flinch);
		Result.bInterrupted = true;
	}
	return Result;
}

FSpectreForceResult FSpectreCombatRules::ResolveAbility(const FSpectreFighter& User, FSpectreCombatState& Target, const FSpectreFighter& TargetFighter, const FSpectreAbilityData& Ability)
{
	FSpectreForceResult Result;
	if (IsInvulnerable(Target, TargetFighter))
	{
		return Result;
	}
	const float Power = User.Attributes().ForcePower;
	const FSpectreAttributes& Attributes = TargetFighter.Attributes();
	Result.bAffected = true;
	Result.Throw = FMath::Clamp(1.f - Attributes.ForceResistance, 0.f, 1.f);
	Result.Damage = FMath::Min((Ability.Damage + User.Attributes().ForceDamage) * Power, Target.Health);
	Target.Health -= Result.Damage;
	if (Target.Health <= 0.f)
	{
		Result.bKilled = true;
		Begin(Target, TargetFighter, EAction::Dead, GetLastMove(TargetFighter));
		return Result;
	}

	// The Force goes around a guard, but it takes a guard to break one.
	if (Target.Action == EAction::Blocking)
	{
		Result.bGuardBroken = SpendGuard(Target, TargetFighter, Ability.GuardDamage * Power);
	}
	Result.bPostureBroken = AddPosture(Target, TargetFighter, Ability.PostureDamage * Power + (Result.bGuardBroken ? Attributes.MaxPosture * TargetFighter.Tuning->GuardBreakPosture : 0.f));
	if (Target.Action == EAction::Broken || Result.bGuardBroken)
	{
		// Still slides away, but stays open.
		return Result;
	}
	const float ArmouredResistance = GetStaggerResistance(Target, TargetFighter);
	if (Result.Throw >= 0.5f)
	{
		Begin(Target, TargetFighter, EAction::Airborne, SpectreMoves::Airborne);
		Target.bKnockdown = Ability.bKnocksDown;
	}
	else if (Ability.Stagger * Power > ArmouredResistance)
	{
		Begin(Target, TargetFighter, EAction::Flinching, SpectreMoves::Flinch);
	}
	return Result;
}

float FSpectreCombatRules::ResolveImpact(FSpectreCombatState& State, const FSpectreFighter& Fighter, float Speed)
{
	const FSpectreCombatTuning& Tuning = *Fighter.Tuning;
	if (!State.IsAlive() || Speed < Tuning.ImpactSpeed)
	{
		return 0.f;
	}
	const float Damage = FMath::Min((Speed - Tuning.ImpactSpeed) / 100.f * Tuning.ImpactDamage, State.Health);
	State.Health -= Damage;
	if (State.Health <= 0.f)
	{
		Begin(State, Fighter, EAction::Dead, GetLastMove(Fighter));
	}
	else
	{
		AddPosture(State, Fighter, Tuning.ImpactPosture);
	}
	return Damage;
}

float FSpectreCombatRules::ResolveHazard(FSpectreCombatState& State, const FSpectreFighter& Fighter, float Damage)
{
	if (!State.IsAlive() || State.Action == EAction::Finishing || State.Action == EAction::Finished)
	{
		return 0.f;
	}
	const float Taken = FMath::Min(Damage * (Fighter.bPlayer ? Fighter.Difficulty->DamageTaken : 1.f), State.Health);
	State.Health -= Taken;
	if (State.Health <= 0.f) { Begin(State, Fighter, EAction::Dead, GetLastMove(Fighter)); }
	return Taken;
}

void FSpectreCombatRules::Land(FSpectreCombatState& State, const FSpectreFighter& Fighter)
{
	if (State.Action == EAction::Airborne)
	{
		Begin(State, Fighter, State.bKnockdown ? EAction::Down : EAction::Recoiling, State.bKnockdown ? SpectreMoves::Down : SpectreMoves::Recoil);
	}
}

// --- Finishers ---

bool FSpectreCombatRules::CanFinish(const FSpectreCombatState& Attacker, const FSpectreFighter& AttackerFighter, const FSpectreCombatState& Target, const FSpectreFighter& TargetFighter, float Distance)
{
	return Attacker.bArmed && !AttackerFighter.Moveset->Finisher.IsNone()
		&& Target.Action == EAction::Broken && !TargetFighter.Data->bYields
		&& Distance <= AttackerFighter.Tuning->FinisherRange
		&& CanInterrupt(Attacker, AttackerFighter, ERequest::Light);
}

bool FSpectreCombatRules::StartFinisher(FSpectreCombatState& Attacker, const FSpectreFighter& AttackerFighter, FSpectreCombatState& Target, const FSpectreFighter& TargetFighter)
{
	if (!CanFinish(Attacker, AttackerFighter, Target, TargetFighter, 0.f))
	{
		return false;
	}
	const bool bSurvives = Target.Health > TargetFighter.Attributes().MaxHealth * TargetFighter.Attributes().FinisherDamage;
	const FSpectreMoveset& Moveset = *AttackerFighter.Moveset;
	Begin(Attacker, AttackerFighter, EAction::Finishing, bSurvives && !Moveset.EliteFinisher.IsNone() ? Moveset.EliteFinisher : Moveset.Finisher);
	Begin(Target, TargetFighter, EAction::Finished, SpectreMoves::Finished);
	return true;
}

bool FSpectreCombatRules::ResolveFinisher(FSpectreCombatState& Attacker, const FSpectreFighter& AttackerFighter, FSpectreCombatState& Target, const FSpectreFighter& TargetFighter)
{
	if (Target.Action != EAction::Finished)
	{
		return false;
	}
	const FSpectreCombatTuning& Tuning = *AttackerFighter.Tuning;
	Attacker.Health = FMath::Min(Attacker.Health + Tuning.FinisherHealth, AttackerFighter.Attributes().MaxHealth);
	Attacker.Focus = FMath::Min(Attacker.Focus + Tuning.FinisherFocus, AttackerFighter.Attributes().MaxFocus);

	const FSpectreAttributes& Attributes = TargetFighter.Attributes();
	Target.Health -= Attributes.MaxHealth * Attributes.FinisherDamage;
	Target.Posture = 0.f;
	const bool bDied = Target.Health <= 0.5f;
	if (bDied) { Target.Health = 0.f; }
	Begin(Target, TargetFighter, bDied ? EAction::Dead : EAction::Down, bDied ? SpectreMoves::Death : SpectreMoves::Down);
	return bDied;
}
