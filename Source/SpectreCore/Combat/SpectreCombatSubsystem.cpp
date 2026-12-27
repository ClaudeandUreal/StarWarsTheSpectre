// Star Wars: The Spectre - everything in a fight that belongs to more than one fighter: contact, bolts and turns to attack.

#include "Combat/SpectreCombatSubsystem.h"
#include "Combat/SpectreCombatComponent.h"
#include "Combat/SpectreCombatEffects.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/App.h"
#include "SpectreCore.h"

using FRules = FSpectreCombatRules;
using EAction = ESpectreCombatAction;

namespace
{
	constexpr float BoltSpeed = 3400.f;
	constexpr float ReturnedBoltSpeed = 4600.f;
	constexpr float BoltRadius = 8.f;
	/** What a returned bolt does to balance; its damage comes from the tuning. */
	constexpr float ReturnedBoltPosture = 30.f;
	constexpr float ReturnedBoltStagger = 60.f;

	/** Where a contact is, seen by whoever it reaches. Direction points from the defender to the origin of the strike. */
	FSpectreHitContext MakeContext(const USpectreCombatComponent& Defender, const FVector& Location, const FVector& ToOrigin)
	{
		FSpectreHitContext Context;
		const FVector Local = Defender.GetPoseSpace().InverseTransformVector(ToOrigin.GetSafeNormal2D());
		Context.Angle = Local.IsNearlyZero() ? 0.f : FMath::RadiansToDegrees(FMath::Atan2(Local.Y, Local.X));
		const FVector Contact = Defender.GetPoseSpace().InverseTransformPosition(Location);
		// As far as the defender can hold a blade.
		Context.Contact = FVector(FMath::Clamp(Contact.X, 25.0, 110.0), FMath::Clamp(Contact.Y, -75.0, 75.0), FMath::Clamp(Contact.Z, -60.0, 135.0));
		return Context;
	}
}

USpectreCombatSubsystem* USpectreCombatSubsystem::Get(const UObject* Context)
{
	const UWorld* World = Context ? Context->GetWorld() : nullptr;
	return World ? World->GetSubsystem<USpectreCombatSubsystem>() : nullptr;
}

bool USpectreCombatSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId USpectreCombatSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(USpectreCombatSubsystem, STATGROUP_Tickables);
}

void USpectreCombatSubsystem::OnWorldBeginPlay(UWorld& World)
{
	Super::OnWorldBeginPlay(World);
	Random.Initialize(FMath::Rand());
}

void USpectreCombatSubsystem::Deinitialize()
{
	Fighters.Reset();
	Effects = nullptr;
	Super::Deinitialize();
}

// --- Fighters ---

void USpectreCombatSubsystem::Register(USpectreCombatComponent& Fighter)
{
	Fighters.AddUnique(&Fighter);
	if (!Effects && FApp::CanEverRender())
	{
		FActorSpawnParameters Parameters;
		Parameters.ObjectFlags |= RF_Transient;
		Effects = GetWorld()->SpawnActor<ASpectreCombatEffects>(Parameters);
	}
}

void USpectreCombatSubsystem::Unregister(USpectreCombatComponent& Fighter)
{
	Fighters.Remove(&Fighter);
	ReleaseToken(Fighter);
}

bool USpectreCombatSubsystem::HasLineOfSight(const FVector& From, const FVector& To) const
{
	FCollisionObjectQueryParams Solid(ECC_WorldStatic);
	Solid.AddObjectTypesToQuery(ECC_WorldDynamic);
	return !GetWorld()->LineTraceTestByObjectType(From, To, Solid);
}

void USpectreCombatSubsystem::ReportDeath(USpectreCombatComponent& Fighter)
{
	ReleaseToken(Fighter);
	OnDeath.Broadcast(Fighter);
}

// --- Turns to attack ---

bool USpectreCombatSubsystem::AcquireToken(USpectreCombatComponent& Fighter, bool bRanged)
{
	Tokens.RemoveAll([](const FToken& Token) { return !Token.Holder.IsValid() || !Token.Holder->IsAlive(); });
	if (HasToken(Fighter))
	{
		return true;
	}
	const FSpectreDifficultyData& Difficulty = *Fighter.GetFighter().Difficulty;
	const int32 Allowed = bRanged ? Difficulty.RangedAttackers : Difficulty.MeleeAttackers;
	// Each side takes turns among itself.
	const int32 Taken = Tokens.FilterByPredicate([bRanged, &Fighter](const FToken& Token) { return Token.bRanged == bRanged && Token.Holder->Team == Fighter.Team; }).Num();
	if (Taken >= Allowed)
	{
		return false;
	}
	Tokens.Add({ &Fighter, bRanged });
	return true;
}

void USpectreCombatSubsystem::ReleaseToken(USpectreCombatComponent& Fighter)
{
	Tokens.RemoveAll([&Fighter](const FToken& Token) { return Token.Holder == &Fighter; });
}

bool USpectreCombatSubsystem::HasToken(const USpectreCombatComponent& Fighter) const
{
	return Tokens.ContainsByPredicate([&Fighter](const FToken& Token) { return Token.Holder == &Fighter; });
}

// --- Contact ---

FSpectreHitResult USpectreCombatSubsystem::Strike(USpectreCombatComponent& Attacker, USpectreCombatComponent& Defender, const FSpectreMove& Move, const FVector& Location)
{
	const FVector ToAttacker = Attacker.GetOwner()->GetActorLocation() - Defender.GetOwner()->GetActorLocation();
	const FSpectreStrike Strike = FRules::MakeStrike(Attacker.GetFighter(), Move);
	FSpectreImpact Impact;
	Impact.Attacker = &Attacker;
	Impact.Defender = &Defender;
	Impact.MoveId = Move.MoveId;
	Impact.Location = Location;
	Impact.Normal = ToAttacker.GetSafeNormal2D();
	Impact.Result = FRules::ResolveStrike(&Attacker.EditState(), &Attacker.GetFighter(), Defender.EditState(), Defender.GetFighter(), Strike, MakeContext(Defender, Location, ToAttacker));

	float Pause = 0.f;
	switch (Impact.Result.Outcome)
	{
	case ESpectreHitOutcome::Parried: Pause = 0.09f; break;
	case ESpectreHitOutcome::GuardBroken: Pause = 0.1f; break;
	case ESpectreHitOutcome::Blocked: Pause = 0.03f; break;
	case ESpectreHitOutcome::Killed: Pause = 0.08f; break;
	case ESpectreHitOutcome::Hit: Pause = Strike.Stagger >= 50.f ? 0.07f : 0.04f; break;
	default: break;
	}
	if (Pause > 0.f)
	{
		Attacker.AddHitStop(Pause);
		Defender.AddHitStop(Pause);
	}
	ReportImpact(Impact);
	if (Impact.Result.Outcome != ESpectreHitOutcome::Avoided) { Defender.HandleStruck(); }
	// Whoever is caught by a blade does not walk on through it.
	if (Impact.Result.Outcome == ESpectreHitOutcome::Parried || Impact.Result.Outcome == ESpectreHitOutcome::Blocked) { Attacker.HandleStruck(); }
	return Impact.Result;
}

USpectreCombatComponent* USpectreCombatSubsystem::FindForceTarget(const USpectreCombatComponent& User, const FSpectreAbilityData& Ability, const FVector& Direction) const
{
	const FVector Origin = User.GetChestLocation();
	USpectreCombatComponent* Best = nullptr;
	float BestScore = MAX_flt;
	for (USpectreCombatComponent* Other : Fighters)
	{
		if (!Other->IsAlive() || !User.IsHostileTo(*Other))
		{
			continue;
		}
		const FVector Offset = Other->GetChestLocation() - Origin;
		const float Angle = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Offset.GetSafeNormal2D(), Direction), -1.0, 1.0)));
		const float Score = Offset.Size() + Angle * 25.f;
		if (Offset.Size() <= Ability.Range && Angle <= Ability.HalfAngle && Score < BestScore && HasLineOfSight(Origin, Other->GetChestLocation()))
		{
			Best = Other;
			BestScore = Score;
		}
	}
	return Best;
}

void USpectreCombatSubsystem::UseForce(USpectreCombatComponent& User, const FSpectreAbilityData& Ability, const FVector& Direction)
{
	const FVector Origin = User.GetChestLocation();
	const float Cosine = FMath::Cos(FMath::DegreesToRadians(Ability.HalfAngle));
	auto InReach = [&](const FVector& Point)
	{
		const FVector Offset = Point - Origin;
		// Close by, the cone is as wide as the body in it.
		return Offset.Size() <= Ability.Range && (FVector::DotProduct(Offset.GetSafeNormal2D(), Direction) >= Cosine || (Offset.Size() < 150.0 && FVector::DotProduct(Offset, Direction) > 0.0));
	};

	TArray<USpectreCombatComponent*> Affected;
	if (Ability.bSingleTarget)
	{
		if (USpectreCombatComponent* Best = FindForceTarget(User, Ability, Direction)) { Affected.Add(Best); }
	}
	else
	{
		for (USpectreCombatComponent* Other : Fighters)
		{
			if (Other->IsAlive() && User.IsHostileTo(*Other) && InReach(Other->GetChestLocation()) && HasLineOfSight(Origin, Other->GetChestLocation())) { Affected.Add(Other); }
		}
	}

	OnForce.Broadcast(User, Ability, Direction);
	for (USpectreCombatComponent* Other : Affected) { Affect(User, *Other, Ability, User.GetOwner()->GetActorLocation()); }

	if (Ability.bTurnsBolts)
	{
		for (FSpectreBolt& Bolt : Bolts)
		{
			if (!Bolt.bSpent && Bolt.Shooter.IsValid() && User.IsHostileTo(*Bolt.Shooter) && InReach(Bolt.Position)) { TurnBolt(Bolt, User); }
		}
	}
}

void USpectreCombatSubsystem::Affect(USpectreCombatComponent& User, USpectreCombatComponent& Other, const FSpectreAbilityData& Ability, const FVector& Origin)
{
	const FSpectreForceResult Result = FRules::ResolveAbility(User.GetFighter(), Other.EditState(), Other.GetFighter(), Ability);
	if (!Result.bAffected)
	{
		return;
	}
	const FVector Offset = Other.GetOwner()->GetActorLocation() - Origin;
	const FVector Away = Offset.GetSafeNormal2D();
	FVector Velocity;
	if (Ability.Impulse >= 0.f)
	{
		const float Falloff = 1.f - 0.35f * FMath::Clamp(static_cast<float>(Offset.Size()) / Ability.Range, 0.f, 1.f);
		Velocity = (Away * Ability.Impulse * Falloff + FVector(0.f, 0.f, Ability.Lift)) * Result.Throw;
	}
	else
	{
		// A thrown body follows an arc that ends in front of the user, wherever it started.
		const float Distance = FMath::Max(static_cast<float>(Offset.Size2D()) - Ability.StopDistance, 0.f);
		const float Seconds = FMath::Clamp(Distance / -Ability.Impulse, 0.25f, 1.2f);
		const float Fall = -CastChecked<ACharacter>(Other.GetOwner())->GetCharacterMovement()->GetGravityZ();
		Velocity = (-Away * Distance / Seconds + FVector(0.f, 0.f, 0.5f * Fall * Seconds - Offset.Z / Seconds)) * Result.Throw;
	}
	Other.Throw(Velocity);

	FSpectreImpact Impact;
	Impact.Attacker = &User;
	Impact.Defender = &Other;
	Impact.MoveId = Ability.AbilityId;
	Impact.Location = Other.GetChestLocation();
	Impact.Normal = -Away;
	Impact.Result.Outcome = Result.bKilled ? ESpectreHitOutcome::Killed : Result.bGuardBroken ? ESpectreHitOutcome::GuardBroken : ESpectreHitOutcome::Hit;
	Impact.Result.Damage = Result.Damage;
	Impact.Result.bPostureBroken = Result.bPostureBroken;
	ReportImpact(Impact);
	Other.HandleStruck();
}

void USpectreCombatSubsystem::Blast(USpectreCombatComponent& User, const FSpectreAbilityData& Ability, const FVector& Origin)
{
	OnBlast.Broadcast(Origin, Ability.Range);
	for (USpectreCombatComponent* Other : TArray<USpectreCombatComponent*>(Fighters))
	{
		const float Distance = FVector::Dist(Other->GetOwner()->GetActorLocation(), Origin);
		if (!Other->IsAlive() || !User.IsHostileTo(*Other) || Distance > Ability.Range || !HasLineOfSight(Origin, Other->GetChestLocation()))
		{
			continue;
		}
		FSpectreAbilityData Weaker = Ability;
		const float Strength = FMath::GetMappedRangeValueClamped(FVector2f(Ability.Range * 0.4f, Ability.Range), FVector2f(1.f, 0.35f), Distance);
		Weaker.Damage *= Strength;
		Weaker.PostureDamage *= Strength;
		Affect(User, *Other, Weaker, Origin);
	}
}

// --- Bolts ---

void USpectreCombatSubsystem::FireBolt(USpectreCombatComponent& Shooter, const FVector& From, const FVector& Direction, const FSpectreStrike& Strike)
{
	FSpectreBolt& Bolt = Bolts.AddDefaulted_GetRef();
	Bolt.Position = From;
	Bolt.Velocity = Direction * BoltSpeed;
	Bolt.Shooter = &Shooter;
	Bolt.Strike = Strike;
	Bolt.Colour = Shooter.GetFighter().Data->WeaponColour;
}

void USpectreCombatSubsystem::TurnBolt(FSpectreBolt& Bolt, USpectreCombatComponent& By)
{
	const FVector Back = Bolt.Shooter.IsValid() && Bolt.Shooter->IsAlive() ? (Bolt.Shooter->GetChestLocation() - Bolt.Position).GetSafeNormal() : -Bolt.Velocity.GetSafeNormal();
	Bolt.Velocity = Back * ReturnedBoltSpeed;
	Bolt.Shooter = &By;
	Bolt.Strike.Damage *= By.GetFighter().Tuning->ReturnedBoltDamage;
	Bolt.Strike.PostureDamage = ReturnedBoltPosture;
	Bolt.Strike.Stagger = ReturnedBoltStagger;
	Bolt.Life = 3.f;
}

void USpectreCombatSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	for (int32 Index = Bolts.Num() - 1; Index >= 0; --Index)
	{
		// A hit can end the fight, and with it every bolt in the air.
		if (Bolts.IsValidIndex(Index) && !MoveBolt(Bolts[Index], DeltaTime) && Bolts.IsValidIndex(Index))
		{
			Bolts.RemoveAtSwap(Index);
		}
	}
}

bool USpectreCombatSubsystem::MoveBolt(FSpectreBolt& Bolt, float DeltaTime)
{
	Bolt.Life -= DeltaTime;
	if (Bolt.Life <= 0.f)
	{
		return false;
	}
	const FVector From = Bolt.Position;
	const FVector To = From + Bolt.Velocity * DeltaTime;

	FCollisionObjectQueryParams Solid(ECC_WorldStatic);
	Solid.AddObjectTypesToQuery(ECC_WorldDynamic);
	FHitResult Hit;
	const bool bHitLevel = GetWorld()->LineTraceSingleByObjectType(Hit, From, To, Solid);
	double Nearest = bHitLevel ? Hit.Distance : MAX_dbl;

	USpectreCombatComponent* Victim = nullptr;
	FVector Contact = To;
	if (!Bolt.bSpent)
	{
		for (USpectreCombatComponent* Other : Fighters)
		{
			if (!Other->IsAlive() || Bolt.Shooter == Other || (Bolt.Shooter.IsValid() && !Bolt.Shooter->IsHostileTo(*Other)) || FRules::IsInvulnerable(Other->GetState(), Other->GetFighter()))
			{
				continue;
			}
			const UCapsuleComponent* Capsule = Other->GetCharacter()->GetCapsuleComponent();
			const FVector Centre = Capsule->GetComponentLocation();
			const FVector HalfAxis(0.f, 0.f, Capsule->GetScaledCapsuleHalfHeight_WithoutHemisphere());
			FVector OnPath;
			FVector OnBody;
			FMath::SegmentDistToSegmentSafe(From, To, Centre - HalfAxis, Centre + HalfAxis, OnPath, OnBody);
			const float Reach = Other->GetBodyRadius() + BoltRadius;
			if (FVector::DistSquared(OnPath, OnBody) > FMath::Square(Reach))
			{
				continue;
			}
			// The closest point is inside the body: step back to where the bolt went in, or to the blade in front of it.
			const FVector Entry = OnPath - Bolt.Velocity.GetSafeNormal() * Other->GetBodyRadius();
			const double Distance = FVector::Dist(From, OnPath);
			if (Distance < Nearest)
			{
				Nearest = Distance;
				Victim = Other;
				Contact = Entry;
			}
		}
	}

	FSpectreImpact Impact;
	Impact.Attacker = Bolt.Shooter.Get();
	Impact.bRanged = true;
	Impact.Normal = -Bolt.Velocity.GetSafeNormal();
	if (!Victim)
	{
		Bolt.Position = To;
		if (bHitLevel)
		{
			Impact.Location = Hit.ImpactPoint;
			Impact.Normal = Hit.ImpactNormal;
			ReportImpact(Impact);
			return false;
		}
		return true;
	}

	Impact.Defender = Victim;
	Impact.Location = Contact;
	Impact.Result = FRules::ResolveStrike(nullptr, nullptr, Victim->EditState(), Victim->GetFighter(), Bolt.Strike, MakeContext(*Victim, Contact, -Bolt.Velocity));
	const bool bBlade = Victim->GetFighter().Moveset->bDeflectsBolts;
	const bool bParried = Impact.Result.Outcome == ESpectreHitOutcome::Parried;
	Impact.bDeflected = bBlade && (bParried || Impact.Result.Outcome == ESpectreHitOutcome::Blocked);
	Bolt.Position = Contact;
	if (Impact.bDeflected)
	{
		if (bParried)
		{
			TurnBolt(Bolt, *Victim);
		}
		else
		{
			Bolt.bSpent = true;
			Bolt.Life = 0.6f;
			const FVector Aside = Random.VRandCone(FVector::UpVector + Victim->GetOwner()->GetActorForwardVector(), UE_HALF_PI * 0.7f);
			Bolt.Velocity = Aside.GetSafeNormal() * BoltSpeed;
		}
	}
	const bool bFliesOn = Impact.bDeflected;
	ReportImpact(Impact);
	Victim->HandleStruck();
	return bFliesOn;
}

void USpectreCombatSubsystem::ReportImpact(const FSpectreImpact& Impact)
{
	if (Impact.Defender && Impact.Defender->GetFighter().bPlayer)
	{
		UE_LOG(LogSpectre, Verbose, TEXT("The player takes %.0f from %s at %s, %.0f left"), Impact.Result.Damage, Impact.Attacker ? *Impact.Attacker->CombatantId.ToString() : TEXT("the surroundings"),
			Impact.Attacker ? *Impact.Attacker->GetOwner()->GetActorLocation().ToCompactString() : TEXT("no place"), Impact.Defender->GetState().Health);
	}
	OnImpact.Broadcast(Impact);
}
