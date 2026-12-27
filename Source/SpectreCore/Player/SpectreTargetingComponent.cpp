// Star Wars: The Spectre - lock-on, and the target of attacks without it (GDD 5.1).

#include "Player/SpectreTargetingComponent.h"
#include "Combat/SpectreCombatComponent.h"
#include "Combat/SpectreCombatSubsystem.h"
#include "GameFramework/Controller.h"
#include "Player/SpectreCharacter.h"

namespace
{
	constexpr float LockAngle = 65.f;
	constexpr float HiddenSeconds = 2.5f;
	constexpr float FlickSize = 9.f;
	constexpr float AttackRange = 520.f;
	constexpr float ShotAngle = 16.f;
	constexpr float ThreatRange = 900.f;

	float AngleBetween(const FVector& A, const FVector& B)
	{
		return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(A.GetSafeNormal2D(), B.GetSafeNormal2D()), -1.0, 1.0)));
	}
}

USpectreTargetingComponent::USpectreTargetingComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void USpectreTargetingComponent::BeginPlay()
{
	Super::BeginPlay();
	Player = CastChecked<ASpectreCharacter>(GetOwner());
	Subsystem = USpectreCombatSubsystem::Get(this);
}

bool USpectreTargetingComponent::CanTarget(const USpectreCombatComponent& Other, float MaxDistance) const
{
	return Other.IsAlive() && Player->GetCombat()->IsHostileTo(Other) && FVector::Dist(Player->GetActorLocation(), Other.GetOwner()->GetActorLocation()) <= MaxDistance;
}

USpectreCombatComponent* USpectreTargetingComponent::GetLocked() const
{
	USpectreCombatComponent* Current = Locked.Get();
	return Current && Current->IsAlive() ? Current : nullptr;
}

USpectreCombatComponent* USpectreTargetingComponent::FindBest(float MaxAngle, float MaxDistance, const USpectreCombatComponent* Except) const
{
	const FVector View = Player->GetControlRotation().Vector();
	USpectreCombatComponent* Best = nullptr;
	float BestScore = MAX_flt;
	for (USpectreCombatComponent* Other : Subsystem->GetFighters())
	{
		if (Other == Except || !CanTarget(*Other, MaxDistance))
		{
			continue;
		}
		const FVector Offset = Other->GetChestLocation() - Player->GetPawnViewLocation();
		const float Angle = AngleBetween(Offset, View);
		// Ten degrees off centre count as much as a metre and a half.
		const float Score = Offset.Size() + Angle * 15.f;
		if (Angle <= MaxAngle && Score < BestScore && Subsystem->HasLineOfSight(Player->GetPawnViewLocation(), Other->GetChestLocation()))
		{
			Best = Other;
			BestScore = Score;
		}
	}
	return Best;
}

void USpectreTargetingComponent::Lock(USpectreCombatComponent* NewTarget)
{
	Locked = NewTarget;
	HiddenFor = 0.f;
	Flick = 0.f;
}

void USpectreTargetingComponent::ToggleLock()
{
	if (GetLocked())
	{
		Lock(nullptr);
		return;
	}
	Lock(FindBest(LockAngle, LockRange, nullptr));
	if (!GetLocked())
	{
		Recentre = 0.35f;
	}
}

void USpectreTargetingComponent::Switch(int32 Direction)
{
	const USpectreCombatComponent* Current = GetLocked();
	if (!Current)
	{
		return;
	}
	const FVector Eye = Player->GetActorLocation();
	const double CurrentYaw = (Current->GetOwner()->GetActorLocation() - Eye).Rotation().Yaw;
	USpectreCombatComponent* Next = nullptr;
	double NextOffset = 180.0;
	for (USpectreCombatComponent* Other : Subsystem->GetFighters())
	{
		if (Other == Current || !CanTarget(*Other, LockRange))
		{
			continue;
		}
		const double Offset = FRotator::NormalizeAxis((Other->GetOwner()->GetActorLocation() - Eye).Rotation().Yaw - CurrentYaw) * Direction;
		if (Offset > 0.0 && Offset < NextOffset && Subsystem->HasLineOfSight(Player->GetPawnViewLocation(), Other->GetChestLocation()))
		{
			Next = Other;
			NextOffset = Offset;
		}
	}
	if (Next)
	{
		Lock(Next);
		SwitchPause = 0.35f;
	}
}

void USpectreTargetingComponent::HandleLook(FVector2D Look)
{
	Flick += Look.X;
	if (FMath::Abs(Flick) > FlickSize && SwitchPause <= 0.f)
	{
		Switch(Flick > 0.f ? 1 : -1);
		Flick = 0.f;
	}
}

USpectreCombatComponent* USpectreTargetingComponent::FindForAttack(const FVector& Direction, bool bRanged) const
{
	if (USpectreCombatComponent* Current = GetLocked())
	{
		return Current;
	}
	USpectreCombatComponent* Best = nullptr;
	float BestScore = MAX_flt;
	if (bAssistAim && bRanged)
	{
		// Whoever is under the sights, however far away.
		return FindBest(ShotAngle, LockRange * 1.6f, nullptr);
	}
	if (bAssistAim)
	{
		for (USpectreCombatComponent* Other : Subsystem->GetFighters())
		{
			if (!CanTarget(*Other, AttackRange))
			{
				continue;
			}
			const FVector Offset = Other->GetOwner()->GetActorLocation() - Player->GetActorLocation();
			const float Angle = AngleBetween(Offset, Direction);
			const float Score = Offset.Size() + Angle * 4.f;
			// Someone within arm's reach counts even from the side.
			if (Angle <= (Offset.Size() < 200.0 ? 110.f : 60.f) && Score < BestScore)
			{
				Best = Other;
				BestScore = Score;
			}
		}
	}
	return Best;
}

USpectreCombatComponent* USpectreTargetingComponent::FindThreat() const
{
	if (USpectreCombatComponent* Current = GetLocked())
	{
		return Current;
	}
	if (!bAssistAim)
	{
		return nullptr;
	}
	// Whoever strikes next matters more than whoever stands closest.
	USpectreCombatComponent* Next = nullptr;
	float Soonest = 0.7f;
	for (USpectreCombatComponent* Other : Subsystem->GetFighters())
	{
		const bool bMeansSomeoneElse = Other->GetTarget() && Other->GetTarget() != Player->GetCombat();
		const float Seconds = bMeansSomeoneElse || !CanTarget(*Other, ThreatRange) ? MAX_flt
			: FSpectreCombatRules::IsStriking(Other->GetState(), Other->GetFighter()) ? 0.f
			: FSpectreCombatRules::GetTimeToStrike(Other->GetState(), Other->GetFighter());
		if (Seconds < Soonest)
		{
			Next = Other;
			Soonest = Seconds;
		}
	}
	return Next ? Next : FindBest(100.f, ThreatRange, nullptr);
}

void USpectreTargetingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	AController* Controller = Player->GetController();
	if (!Controller || !Subsystem)
	{
		return;
	}
	SwitchPause = FMath::Max(SwitchPause - DeltaTime, 0.f);
	Flick = FMath::FInterpTo(Flick, 0.f, DeltaTime, 5.f);

	if (Locked.IsValid() || Locked.IsStale())
	{
		USpectreCombatComponent* Current = GetLocked();
		if (!Current)
		{
			// It fell. Go on with whoever is close, or give the camera back.
			Lock(bLockNextTarget && Player->GetCombat()->IsAlive() ? FindBest(180.f, LockRange * 0.6f, nullptr) : nullptr);
			Current = GetLocked();
		}
		if (Current)
		{
			HiddenFor = Subsystem->HasLineOfSight(Player->GetPawnViewLocation(), Current->GetChestLocation()) ? 0.f : HiddenFor + DeltaTime;
			const bool bLost = HiddenFor > HiddenSeconds || !Player->GetCombat()->GetState().bArmed || !Player->GetCombat()->IsAlive() || !CanTarget(*Current, LockRange * 1.2f);
			if (bLost)
			{
				Lock(nullptr);
				Current = nullptr;
			}
		}
		if (Current)
		{
			// Slightly from above, so both fighters stay in view up close.
			const FVector Offset = Current->GetChestLocation() - Player->GetPawnViewLocation();
			const float Pitch = FMath::Clamp(static_cast<float>(Offset.Rotation().Pitch) - 9.f, -34.f, 14.f);
			const FRotator Wanted(Pitch, Offset.Rotation().Yaw, 0.f);
			Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(), Wanted, DeltaTime, 8.f));
		}
	}
	else if (Recentre > 0.f)
	{
		Recentre -= DeltaTime;
		const FRotator Behind(-8.f, Player->GetActorRotation().Yaw, 0.f);
		Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(), Behind, DeltaTime, 14.f));
	}
}
