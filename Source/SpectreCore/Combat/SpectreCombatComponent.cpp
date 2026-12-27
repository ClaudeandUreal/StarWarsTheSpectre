// Star Wars: The Spectre - a fighter in the world: runs the combat rules and moves the body and blade.

#include "Combat/SpectreCombatComponent.h"
#include "Combat/SpectreCombatAssets.h"
#include "Combat/SpectreCombatSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "SpectreCore.h"

using FRules = FSpectreCombatRules;
using EAction = ESpectreCombatAction;

namespace
{
	/** The blade is checked this often, whatever the frame rate. The rules use the same step. */
	constexpr float SweepStep = 1.f / 120.f;
	constexpr float TrailSeconds = 0.13f;
	/** A raised guard meets the other blade this far in front of the body. */
	constexpr float GuardDepth = 22.f;
	constexpr float HitStopSpeed = 0.06f;
	const FName SlideName(TEXT("SpectreSlide"));

	/** Degrees per second. Enemies turn slowly enough to be sidestepped. */
	constexpr float HeroTurnRate = 1100.f;
	constexpr float EnemyTurnRate = 260.f;
	constexpr float ReadyTurnRate = 620.f;
}

USpectreCombatComponent::USpectreCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
	bWantsInitializeComponent = true;
}

void USpectreCombatComponent::InitializeComponent()
{
	Super::InitializeComponent();
	Character = Cast<ACharacter>(GetOwner());
	Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (Movement)
	{
		// What is drawn this frame is where the character stands after moving.
		AddTickPrerequisiteComponent(Movement);
	}
}

void USpectreCombatComponent::BeginPlay()
{
	Super::BeginPlay();
	Subsystem = USpectreCombatSubsystem::Get(this);
	Library = GetWorld()->GetGameInstance() ? GetWorld()->GetGameInstance()->GetSubsystem<USpectreCombatLibrary>() : nullptr;
	if (Library.IsValid())
	{
		Library->OnDifficultyChanged.AddUObject(this, &ThisClass::RefreshFighter);
	}
	if (!CombatantId.IsNone() && !IsReady())
	{
		Setup(CombatantId, State.bArmed);
	}
	if (Subsystem)
	{
		Subsystem->Register(*this);
	}
}

void USpectreCombatComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Subsystem) { Subsystem->Unregister(*this); }
	if (Library.IsValid()) { Library->OnDifficultyChanged.RemoveAll(this); }
	Super::EndPlay(Reason);
}

void USpectreCombatComponent::RefreshFighter()
{
	if (Library.IsValid())
	{
		Fighter = Library->MakeFighter(CombatantId, Outfit.GetPtrOrNull());
	}
}

bool USpectreCombatComponent::Setup(FName InCombatantId, bool bArmed, const FSpectreOutfit* InOutfit)
{
	CombatantId = InCombatantId;
	Outfit.Reset();
	if (InOutfit) { Outfit = *InOutfit; }
	const UGameInstance* Game = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	Library = Game ? Game->GetSubsystem<USpectreCombatLibrary>() : nullptr;
	RefreshFighter();
	if (!Character || !IsReady())
	{
		UE_LOG(LogSpectre, Error, TEXT("%s: there is no combatant \"%s\"."), *GetNameSafe(GetOwner()), *CombatantId.ToString());
		Fighter = FSpectreFighter();
		return false;
	}
	State.bArmed = bArmed;
	Restore();
	return true;
}

bool USpectreCombatComponent::Swap(FName InCombatantId, const FSpectreOutfit& InOutfit)
{
	if (!CanSwap() || !Library.IsValid() || !Library->MakeFighter(InCombatantId, &InOutfit).IsValid())
	{
		return false;
	}
	const float OldHealth = Fighter.Attributes().MaxHealth;
	State.From = FRules::GetPose(State, Fighter);
	State.Time = 0.f;
	CombatantId = InCombatantId;
	Outfit = InOutfit;
	RefreshFighter();
	// New armour protects at once; taking it off never kills.
	const FSpectreAttributes& Attributes = Fighter.Attributes();
	State.Health = FMath::Clamp(State.Health + FMath::Max(Attributes.MaxHealth - OldHealth, 0.f), 1.f, Attributes.MaxHealth);
	State.Guard = FMath::Min(State.Guard, Attributes.MaxGuard);
	State.Focus = FMath::Min(State.Focus, Attributes.MaxFocus);
	Trail.Reset();
	SecondTrail.Reset();
	UpdatePose(GetPoseSpace());
	return true;
}

float USpectreCombatComponent::Burn(float Damage)
{
	const float Taken = IsReady() ? FRules::ResolveHazard(State, Fighter, Damage) : 0.f;
	if (Taken > 0.f)
	{
		FSpectreImpact Impact;
		Impact.Defender = this;
		Impact.Result.Outcome = State.IsAlive() ? ESpectreHitOutcome::Hit : ESpectreHitOutcome::Killed;
		Impact.Result.Damage = Taken;
		Impact.Location = Character->GetActorLocation() - FVector(0.f, 0.f, 60.f);
		if (Subsystem) { Subsystem->ReportImpact(Impact); }
		HandleStruck();
	}
	return Taken;
}

void USpectreCombatComponent::Heal(float Amount)
{
	if (IsAlive()) { State.Health = FMath::Min(State.Health + Amount, Fighter.Attributes().MaxHealth); }
}

void USpectreCombatComponent::Restore()
{
	if (!IsReady())
	{
		return;
	}
	const bool bArmed = State.bArmed;
	State = FRules::MakeState(Fighter);
	State.bArmed = bArmed;
	State.From = bArmed ? Fighter.Moveset->Ready : FSpectrePose();
	Target.Reset();
	FinisherTarget.Reset();
	Trail.Reset();
	SecondTrail.Reset();
	bDeathAnnounced = false;
	bImpactPending = false;
	HitStop = 0.f;
	Character->CustomTimeDilation = 1.f;
	StopSlide();
	Aim = Character->GetActorForwardVector();
	PreviousSpace = GetPoseSpace();
	UpdatePose(PreviousSpace);
	OnStruck.Broadcast();
}

// --- What a fighter can do ---

ESpectreRequestResult USpectreCombatComponent::RequestAttack(bool bHeavy, bool bSprinting)
{
	return IsReady() ? FRules::RequestAttack(State, Fighter, bHeavy, bSprinting) : ESpectreRequestResult::Refused;
}

ESpectreRequestResult USpectreCombatComponent::RequestDodge(const FVector& Direction)
{
	if (!IsReady())
	{
		return ESpectreRequestResult::Refused;
	}
	// The slide starts with the move, which may be a moment later.
	DodgeDirection = Direction.IsNearlyZero() ? -Character->GetActorForwardVector() : Direction.GetSafeNormal2D();
	return FRules::RequestDodge(State, Fighter);
}

ESpectreRequestResult USpectreCombatComponent::RequestAbility(FName AbilityId)
{
	return IsReady() ? FRules::RequestAbility(State, Fighter, AbilityId) : ESpectreRequestResult::Refused;
}

void USpectreCombatComponent::SetGuard(bool bWanted)
{
	if (IsReady()) { FRules::SetGuard(State, Fighter, bWanted); }
}

bool USpectreCombatComponent::StartAttack(FName MoveId)
{
	return IsReady() && FRules::StartAttack(State, Fighter, MoveId);
}

void USpectreCombatComponent::SetArmed(bool bArmed)
{
	if (IsReady() && State.bArmed != bArmed && State.Action == EAction::Ready)
	{
		State.From = FRules::GetPose(State, Fighter);
		State.Time = 0.f;
		State.bArmed = bArmed;
		OnArmedChanged.Broadcast();
	}
}

USpectreCombatComponent* USpectreCombatComponent::FindFinisherTarget() const
{
	USpectreCombatComponent* Best = nullptr;
	float BestDistance = MAX_flt;
	if (IsReady() && Subsystem)
	{
		for (USpectreCombatComponent* Other : Subsystem->GetFighters())
		{
			if (!Other->IsReady() || !IsHostileTo(*Other))
			{
				continue;
			}
			const float Distance = FVector::Dist(Character->GetActorLocation(), Other->Character->GetActorLocation());
			if (Distance < BestDistance && FRules::CanFinish(State, Fighter, Other->State, Other->Fighter, Distance) && Subsystem->HasLineOfSight(GetChestLocation(), Other->GetChestLocation()))
			{
				Best = Other;
				BestDistance = Distance;
			}
		}
	}
	return Best;
}

bool USpectreCombatComponent::TryFinisher()
{
	USpectreCombatComponent* Victim = FindFinisherTarget();
	if (!Victim || !FRules::StartFinisher(State, Fighter, Victim->State, Victim->Fighter))
	{
		return false;
	}
	FinisherTarget = Victim;
	Target = Victim;
	Victim->Target = this;
	Victim->StopSlide();

	// Step to the distance the two moves are made for, in either direction.
	const FVector Offset = Victim->Character->GetActorLocation() - Character->GetActorLocation();
	const float Wanted = Fighter.Tuning->FinisherDistance * 0.5f * (Fighter.Data->GetScale() + Victim->Fighter.Data->GetScale());
	const float Seconds = FRules::GetMove(State, Fighter)->Windup * 0.6f;
	Slide(Offset.GetSafeNormal2D() * (Offset.Size2D() - Wanted) / Seconds, Seconds);
	Victim->HandleStruck();
	return true;
}

// --- What happens to it ---

void USpectreCombatComponent::Throw(const FVector& Velocity)
{
	StopSlide();
	if (State.Action == EAction::Airborne)
	{
		AirborneTime = 0.f;
		bImpactPending = true;
		Character->LaunchCharacter(Velocity, true, true);
	}
	else if (IsAlive())
	{
		Slide(FVector(Velocity.X, Velocity.Y, 0.f), 0.3f);
	}
}

void USpectreCombatComponent::HandleBlocked(const FHitResult& Hit)
{
	if (State.Action != EAction::Airborne || !bImpactPending || Hit.ImpactNormal.Z > 0.6f)
	{
		return;
	}
	const float Speed = -FVector::DotProduct(Movement->Velocity, Hit.ImpactNormal);
	if (Speed < Fighter.Tuning->ImpactSpeed)
	{
		return;
	}
	bImpactPending = false;
	auto Report = [this, &Hit](USpectreCombatComponent& Who, float Damage)
	{
		FSpectreImpact Impact;
		Impact.Defender = &Who;
		Impact.Result.Outcome = Who.State.IsAlive() ? ESpectreHitOutcome::Hit : ESpectreHitOutcome::Killed;
		Impact.Result.Damage = Damage;
		Impact.Location = Hit.ImpactPoint;
		Impact.Normal = Hit.ImpactNormal;
		Subsystem->ReportImpact(Impact);
		Who.HandleStruck();
	};
	// Whoever stands in the way is knocked over as well.
	USpectreCombatComponent* Other = Hit.GetActor() ? Hit.GetActor()->FindComponentByClass<USpectreCombatComponent>() : nullptr;
	if (Other && Other->IsReady() && Other->IsAlive() && !IsHostileTo(*Other))
	{
		Report(*Other, FRules::ResolveImpact(Other->State, Other->Fighter, Speed));
	}
	Report(*this, FRules::ResolveImpact(State, Fighter, Speed));
}

void USpectreCombatComponent::HandleLanded()
{
	if (State.Action == EAction::Airborne)
	{
		Movement->Velocity *= 0.25f;
		FRules::Land(State, Fighter);
	}
}

void USpectreCombatComponent::AddHitStop(float Seconds)
{
	HitStop = FMath::Max(HitStop, Seconds);
	Character->CustomTimeDilation = HitStopSpeed;
}

void USpectreCombatComponent::HandleStruck()
{
	if (FRules::IsHelpless(State) || State.StoppedAt > 0.f) { StopSlide(); }
	if (!State.IsAlive()) { AnnounceDeath(); }
	OnStruck.Broadcast();
}

void USpectreCombatComponent::AnnounceDeath()
{
	if (!bDeathAnnounced)
	{
		bDeathAnnounced = true;
		if (Subsystem) { Subsystem->ReportDeath(*this); }
		OnDied.Broadcast();
	}
}

// --- Movement ---

void USpectreCombatComponent::Slide(const FVector& Velocity, float Seconds)
{
	const TSharedPtr<FRootMotionSource_ConstantForce> Source = MakeShared<FRootMotionSource_ConstantForce>();
	Source->InstanceName = SlideName;
	Source->AccumulateMode = ERootMotionAccumulateMode::Override;
	Source->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
	Source->Priority = 5;
	Source->Force = Velocity;
	Source->Duration = Seconds;
	Source->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::SetVelocity;
	Source->FinishVelocityParams.SetVelocity = FVector::ZeroVector;
	Movement->RemoveRootMotionSource(SlideName);
	Movement->ApplyRootMotionSource(Source);
}

void USpectreCombatComponent::StopSlide()
{
	Movement->RemoveRootMotionSource(SlideName);
}

FVector USpectreCombatComponent::GetIntendedDirection() const
{
	const FVector ToTarget = Target.IsValid() ? (Target->Character->GetActorLocation() - Character->GetActorLocation()).GetSafeNormal2D() : FVector::ZeroVector;
	return ToTarget.IsNearlyZero() ? Aim : ToTarget;
}

void USpectreCombatComponent::UpdateFacing(float DeltaTime)
{
	const float ActingRate = Team == ESpectreTeam::Heroes ? HeroTurnRate : EnemyTurnRate;
	float Rate = 0.f;
	switch (State.Action)
	{
	case EAction::Ready:
	case EAction::Blocking:
		Rate = bFaceTarget ? ReadyTurnRate : 0.f;
		break;
	case EAction::Parrying:
	case EAction::Finished:
		Rate = ReadyTurnRate;
		break;
	case EAction::Attacking:
	case EAction::UsingForce:
	case EAction::Finishing:
		// Committed once the strike begins.
		Rate = FRules::GetPhase(State, Fighter) < 0.95f ? ActingRate : 0.f;
		break;
	default:
		break;
	}
	Movement->bOrientRotationToMovement = !bFaceTarget && State.Action == EAction::Ready;

	const FVector Direction = GetIntendedDirection();
	if (Rate > 0.f && !Direction.IsNearlyZero())
	{
		const FRotator Now = Character->GetActorRotation();
		Character->SetActorRotation(FRotator(0.f, FMath::FixedTurn(Now.Yaw, Direction.Rotation().Yaw, Rate * DeltaTime), 0.f));
	}
}

void USpectreCombatComponent::UpdateLunge()
{
	const FSpectreMove* Move = State.Action == EAction::Attacking && !bLunged ? FRules::GetMove(State, Fighter) : nullptr;
	if (!Move || Move->Lunge <= 0.f)
	{
		return;
	}
	const float Lead = FMath::Min(0.16f, Move->Windup * 0.5f);
	if (State.Time < Move->Windup - Lead)
	{
		return;
	}
	bLunged = true;

	FVector Direction = GetIntendedDirection();
	if (FVector::DotProduct(Direction, Character->GetActorForwardVector()) < 0.75f)
	{
		Direction = Character->GetActorForwardVector();
	}
	float Distance = Move->Lunge * 0.35f;
	if (Target.IsValid())
	{
		const float Gap = FVector::Dist2D(Target->Character->GetActorLocation(), Character->GetActorLocation());
		// Hand forward plus a good half of the blade.
		const float Ideal = Fighter.Data->GetScale() * (50.f + Fighter.Moveset->BladeLength * 0.55f);
		// A charge does not stop where its victim stood.
		Distance = FMath::Clamp(Move->Kind == ESpectreStrikeKind::Unblockable ? Gap + 100.f : Gap - Ideal, 0.f, Move->Lunge);
	}
	if (Distance > 4.f)
	{
		const float Seconds = (Lead + Move->Active * 0.6f) / FMath::Max(State.Speed, 0.1f);
		Slide(Direction * Distance / Seconds, Seconds);
	}
}

// --- Body ---

FTransform USpectreCombatComponent::GetPoseSpace() const
{
	const UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
	const float Scale = IsReady() ? Fighter.Data->GetScale() : 1.f;
	if (bHanging)
	{
		const FVector Ceiling = Capsule->GetComponentLocation() + FVector(0.f, 0.f, Capsule->GetScaledCapsuleHalfHeight());
		return FTransform(FRotator(0.f, Capsule->GetComponentRotation().Yaw, 180.f), Ceiling + FVector(0.f, 0.f, SpectreBody::FeetZ * Scale), FVector(Scale));
	}
	const FVector Feet = Capsule->GetComponentLocation() - FVector(0.f, 0.f, Capsule->GetScaledCapsuleHalfHeight());
	return FTransform(FRotator(0.f, Capsule->GetComponentRotation().Yaw, 0.f), Feet - FVector(0.f, 0.f, SpectreBody::FeetZ * Scale), FVector(Scale));
}

FVector USpectreCombatComponent::ToWorld(const FTransform& Space, const FSpectrePose& Pose, const FVector& Point)
{
	return Space.TransformPosition(SpectrePose::ApplyTilt(Pose, Point));
}

FVector USpectreCombatComponent::GetChestLocation() const
{
	return GetPoseSpace().TransformPosition(FVector(0.f, 0.f, Character && Character->bIsCrouched ? -5.f : 32.f));
}

float USpectreCombatComponent::GetBodyRadius() const
{
	return Character->GetCapsuleComponent()->GetScaledCapsuleRadius();
}

void USpectreCombatComponent::UpdatePose(const FTransform& Space)
{
	Pose = FRules::GetPose(State, Fighter);

	// Crouched movement lowers the whole upper body.
	if (CrouchAmount > 0.f)
	{
		const float Lowered = SpectreBody::CrouchDrop * CrouchAmount * (1.f - Pose.Crouch);
		Pose.Crouch = FMath::Lerp(Pose.Crouch, 1.f, CrouchAmount);
		Pose.Grip.Z -= Lowered;
		Pose.OffHand.Z -= Lowered;
	}

	// Guns point at what they shoot. The pose itself aims level.
	const FSpectreMove* Move = State.Action == EAction::Attacking ? FRules::GetMove(State, Fighter) : nullptr;
	if (Move && Move->Shots > 0 && Target.IsValid())
	{
		const FVector ToTarget = Space.InverseTransformPosition(Target->GetChestLocation()) - Pose.Grip;
		const float Phase = Move->PhaseAt(State.Time);
		const float Weight = FMath::Clamp(Phase / 0.6f, 0.f, 1.f) * FMath::Clamp((3.f - Phase) / 0.6f, 0.f, 1.f);
		const float Pitch = FMath::Atan2(ToTarget.Z, FMath::Max(ToTarget.Size2D(), 1.0)) * Weight;
		const FQuat Aiming(FVector::RightVector, -Pitch);
		const FVector Pivot = SpectrePose::GetShoulder(Pose, 1.f);
		Pose.Grip = Pivot + Aiming.RotateVector(Pose.Grip - Pivot);
		Pose.Blade = Aiming.RotateVector(Pose.Blade);
	}

	BladeBase = ToWorld(Space, Pose, Pose.Grip);
	BladeTip = ToWorld(Space, Pose, Pose.Grip + Pose.GetBladeDirection() * Fighter.Moveset->BladeLength);
	if (Fighter.Moveset->OffBladeLength > 0.f)
	{
		SecondBase = ToWorld(Space, Pose, Pose.OffHand);
		SecondTip = ToWorld(Space, Pose, Pose.OffHand + Pose.GetOffBladeDirection() * Fighter.Moveset->OffBladeLength);
	}
	else if (Fighter.Moveset->RearBladeLength > 0.f)
	{
		SecondBase = BladeBase;
		SecondTip = ToWorld(Space, Pose, Pose.Grip - Pose.GetBladeDirection() * Fighter.Moveset->RearBladeLength);
	}
}

bool USpectreCombatComponent::GetSecondBlade(FVector& OutBase, FVector& OutTip) const
{
	OutBase = SecondBase;
	OutTip = SecondTip;
	return IsReady() && (Fighter.Moveset->OffBladeLength > 0.f || Fighter.Moveset->RearBladeLength > 0.f);
}

// --- Time ---

void USpectreCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!IsReady() || !Character || DeltaTime <= 0.f)
	{
		return;
	}
	if (HitStop > 0.f)
	{
		// This component is slowed down too; the pause itself is counted in real time.
		HitStop -= DeltaTime / FMath::Max(Character->CustomTimeDilation, 0.01f);
		if (HitStop <= 0.f) { Character->CustomTimeDilation = 1.f; }
	}

	UpdateFacing(DeltaTime);
	CrouchAmount = FMath::FInterpConstantTo(CrouchAmount, Character->bIsCrouched ? 0.75f : 0.f, DeltaTime, 5.f);
	for (TArray<FTrailPoint>* Points : { &Trail, &SecondTrail })
	{
		for (FTrailPoint& Point : *Points) { Point.Age += DeltaTime; }
		Points->RemoveAll([](const FTrailPoint& Point) { return Point.Age > TrailSeconds; });
	}

	const FTransform Space = GetPoseSpace();
	float Elapsed = 0.f;
	while (Elapsed < DeltaTime - UE_SMALL_NUMBER)
	{
		const float Now = FMath::Min(DeltaTime - Elapsed, SweepStep);
		Elapsed += Now;
		Events.Reset();
		FRules::Advance(State, Fighter, Now, Events);
		for (const FSpectreCombatEvent& Event : TArray<FSpectreCombatEvent>(Events))
		{
			HandleEvent(Event);
		}
		UpdateLunge();
		if (FRules::IsStriking(State, Fighter))
		{
			FTransform Between;
			Between.Blend(PreviousSpace, Space, Elapsed / DeltaTime);
			UpdatePose(Between);
			Trail.Add({ BladeBase, BladeTip, DeltaTime - Elapsed });
			FVector Base;
			FVector Tip;
			if (GetSecondBlade(Base, Tip)) { SecondTrail.Add({ Base, Tip, DeltaTime - Elapsed }); }
			const float PauseBefore = HitStop;
			SweepStrike();
			// The pause begins at the contact, not at the end of the frame: otherwise the blade is drawn past what it hit.
			if (HitStop > PauseBefore) { break; }
		}
	}
	UpdatePose(Space);
	PreviousSpace = Space;

	if (State.Action == EAction::Airborne)
	{
		AirborneTime += DeltaTime;
		if (AirborneTime > 0.15f && Movement->IsMovingOnGround()) { HandleLanded(); }
	}
}

void USpectreCombatComponent::HandleEvent(const FSpectreCombatEvent& Event)
{
	switch (Event.Type)
	{
	case ESpectreCombatEventType::MoveStarted:
		bLunged = false;
		bStruckLevel = false;
		if (State.Action == EAction::Dodging)
		{
			const FSpectreMove* Move = FRules::GetMove(State, Fighter);
			const float Seconds = Move->Windup + Move->Active;
			Slide(DodgeDirection * Fighter.Tuning->DodgeDistance / Seconds, Seconds);
		}
		break;
	case ESpectreCombatEventType::ShotFired:
		if (const FSpectreMove* Move = FRules::GetMove(State, Fighter)) { Fire(*Move); }
		break;
	case ESpectreCombatEventType::ForceReleased:
		if (const FSpectreAbilityData* Ability = Fighter.FindAbility(Event.Id); Ability && Subsystem) { Subsystem->UseForce(*this, *Ability, GetIntendedDirection()); }
		break;
	case ESpectreCombatEventType::FinisherStruck:
		if (USpectreCombatComponent* Victim = FinisherTarget.Get(); Victim && Victim->State.Action == EAction::Finished)
		{
			FSpectreImpact Impact;
			Impact.Attacker = this;
			Impact.Defender = Victim;
			Impact.Result.Damage = Victim->State.Health;
			const bool bKilled = FRules::ResolveFinisher(State, Fighter, Victim->State, Victim->Fighter);
			Impact.Result.Outcome = bKilled ? ESpectreHitOutcome::Killed : ESpectreHitOutcome::Hit;
			Impact.Result.Damage -= Victim->State.Health;
			Impact.Location = Victim->GetChestLocation();
			Impact.Normal = -GetIntendedDirection();
			Impact.MoveId = Event.Id;
			Impact.bFinisher = true;
			AddHitStop(0.12f);
			Victim->AddHitStop(0.12f);
			if (Subsystem) { Subsystem->ReportImpact(Impact); }
			Victim->HandleStruck();
		}
		FinisherTarget.Reset();
		break;
	default:
		break;
	}
	OnEvent.Broadcast(Event);
	if (Subsystem) { Subsystem->ReportEvent(*this, Event); }
}

void USpectreCombatComponent::Fire(const FSpectreMove& Move)
{
	UpdatePose(GetPoseSpace());
	const FVector At = Target.IsValid() ? Target->GetChestLocation() : BladeTip + (BladeTip - BladeBase);
	// Seen from the shoulder, so a target right in front of the muzzle is not missed sideways.
	const FVector From = Target.IsValid() && FVector::DistSquared2D(At, Character->GetActorLocation()) < FMath::Square(180.0) ? GetChestLocation() : BladeTip;
	const FVector Direction = FMath::VRandCone((At - From).GetSafeNormal(), FMath::DegreesToRadians(Move.Spread));
	if (Subsystem) { Subsystem->FireBolt(*this, From, Direction, FRules::MakeStrike(Fighter, Move)); }
}

void USpectreCombatComponent::SweepStrike()
{
	const FSpectreMove* Move = FRules::GetMove(State, Fighter);
	if (!Subsystem || !Move || Move->Shots > 0)
	{
		return;
	}
	const FVector Chest = GetChestLocation();
	FVector OtherBase;
	FVector OtherTip;
	const bool bSecond = GetSecondBlade(OtherBase, OtherTip);
	for (USpectreCombatComponent* Other : TArray<USpectreCombatComponent*>(Subsystem->GetFighters()))
	{
		if (!Other->IsAlive() || !IsHostileTo(*Other) || State.Struck.Contains(Other->GetUniqueID()))
		{
			continue;
		}
		// An enemy only hurts whoever it means to. The others were not warned.
		if (Team == ESpectreTeam::Enemies && Target.IsValid() && Other != Target)
		{
			continue;
		}
		const UCapsuleComponent* Capsule = Other->Character->GetCapsuleComponent();
		const FVector Centre = Capsule->GetComponentLocation();
		const FVector HalfAxis(0.f, 0.f, Capsule->GetScaledCapsuleHalfHeight_WithoutHemisphere());
		const bool bGuarding = Other->State.Action == EAction::Blocking || Other->State.Action == EAction::Parrying;
		FVector OnBlade;
		FVector OnBody;
		FMath::SegmentDistToSegmentSafe(BladeBase, BladeTip, Centre - HalfAxis, Centre + HalfAxis, OnBlade, OnBody);
		if (bSecond)
		{
			// Whichever blade gets there.
			FVector OnOther;
			FVector OnOtherBody;
			FMath::SegmentDistToSegmentSafe(OtherBase, OtherTip, Centre - HalfAxis, Centre + HalfAxis, OnOther, OnOtherBody);
			if (FVector::DistSquared(OnOther, OnOtherBody) < FVector::DistSquared(OnBlade, OnBody))
			{
				OnBlade = OnOther;
				OnBody = OnOtherBody;
			}
		}
		const float Reach = Other->GetBodyRadius() + Fighter.Moveset->BladeRadius + (bGuarding ? GuardDepth : 0.f);
		if (FVector::DistSquared(OnBlade, OnBody) > FMath::Square(Reach) || !Subsystem->HasLineOfSight(Chest, Other->GetChestLocation()))
		{
			continue;
		}
		State.Struck.Add(Other->GetUniqueID());
		Subsystem->Strike(*this, *Other, *Move, OnBlade);
		if (!FRules::IsStriking(State, Fighter))
		{
			return;
		}
	}

	// Once per swing, the level answers with sparks.
	FHitResult Hit;
	if (!bStruckLevel && GetWorld()->LineTraceSingleByObjectType(Hit, BladeBase, BladeTip, FCollisionObjectQueryParams(ECC_WorldStatic)))
	{
		bStruckLevel = true;
		FSpectreImpact Impact;
		Impact.Attacker = this;
		Impact.Location = Hit.ImpactPoint;
		Impact.Normal = Hit.ImpactNormal;
		Impact.MoveId = Move->MoveId;
		Subsystem->ReportImpact(Impact);
	}
}
