// Star Wars: The Spectre - everything in a fight that belongs to more than one fighter: contact, bolts and turns to attack.

#pragma once

#include "Combat/SpectreCombatRules.h"
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SpectreCombatSubsystem.generated.h"

class ASpectreCombatEffects;
class USpectreCombatComponent;

/** One contact, after the rules have decided it. Effects, sound, interface and tests listen to these. */
struct FSpectreImpact
{
	/** Null if the attacker is gone, for example the shooter of a late bolt. */
	USpectreCombatComponent* Attacker = nullptr;
	/** Null if a blade or bolt met the level. */
	USpectreCombatComponent* Defender = nullptr;
	FSpectreHitResult Result;
	FVector Location = FVector::ZeroVector;
	/** Away from what was hit. */
	FVector Normal = FVector::UpVector;
	FName MoveId;
	bool bRanged = false;
	bool bFinisher = false;
	/** The bolt flies on, back to where it came from or off to the side. */
	bool bDeflected = false;
};

struct FSpectreBolt
{
	FVector Position = FVector::ZeroVector;
	FVector Velocity = FVector::ZeroVector;
	TWeakObjectPtr<USpectreCombatComponent> Shooter;
	FSpectreStrike Strike;
	FLinearColor Colour = FLinearColor::Red;
	float Life = 3.f;
	/** Sparks off a guard: still visible, no longer dangerous. */
	bool bSpent = false;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FSpectreImpactDelegate, const FSpectreImpact&);
DECLARE_MULTICAST_DELEGATE_TwoParams(FSpectreCombatEventDelegate, USpectreCombatComponent&, const FSpectreCombatEvent&);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FSpectreForceDelegate, USpectreCombatComponent& /*User*/, const FSpectreAbilityData&, const FVector& /*Direction*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FSpectreDeathDelegate, USpectreCombatComponent&);
DECLARE_MULTICAST_DELEGATE_TwoParams(FSpectreBlastDelegate, const FVector& /*Origin*/, float /*Range*/);

UCLASS()
class SPECTRECORE_API USpectreCombatSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static USpectreCombatSubsystem* Get(const UObject* Context);

	// --- Fighters ---

	void Register(USpectreCombatComponent& Fighter);
	void Unregister(USpectreCombatComponent& Fighter);
	const TArray<TObjectPtr<USpectreCombatComponent>>& GetFighters() const { return Fighters; }
	/** True if nothing solid is in the way. Bodies do not count. */
	bool HasLineOfSight(const FVector& From, const FVector& To) const;

	// --- Turns to attack (GDD 16.4). Enemies ask before they strike, so a crowd stays readable. ---

	bool AcquireToken(USpectreCombatComponent& Fighter, bool bRanged);
	void ReleaseToken(USpectreCombatComponent& Fighter);
	bool HasToken(const USpectreCombatComponent& Fighter) const;

	// --- Contact ---

	/** Lets the rules decide a strike and tells everyone. */
	FSpectreHitResult Strike(USpectreCombatComponent& Attacker, USpectreCombatComponent& Defender, const FSpectreMove& Move, const FVector& Location);
	void UseForce(USpectreCombatComponent& User, const FSpectreAbilityData& Ability, const FVector& Direction);
	/** An explosion: throws the User's enemies away from Origin, less the further off they are. */
	void Blast(USpectreCombatComponent& User, const FSpectreAbilityData& Ability, const FVector& Origin);
	/** The best target in an ability's cone, or null. */
	USpectreCombatComponent* FindForceTarget(const USpectreCombatComponent& User, const FSpectreAbilityData& Ability, const FVector& Direction) const;
	void ReportImpact(const FSpectreImpact& Impact);
	void ReportEvent(USpectreCombatComponent& Fighter, const FSpectreCombatEvent& Event) { OnEvent.Broadcast(Fighter, Event); }
	void ReportDeath(USpectreCombatComponent& Fighter);

	// --- Bolts ---

	void FireBolt(USpectreCombatComponent& Shooter, const FVector& From, const FVector& Direction, const FSpectreStrike& Strike);
	const TArray<FSpectreBolt>& GetBolts() const { return Bolts; }
	void ClearBolts() { Bolts.Reset(); }

	/** The fight going on is one of the first: the screen lists the controls. */
	bool bExplainControls = false;

	FSpectreImpactDelegate OnImpact;
	FSpectreCombatEventDelegate OnEvent;
	FSpectreForceDelegate OnForce;
	FSpectreDeathDelegate OnDeath;
	FSpectreBlastDelegate OnBlast;

	virtual void OnWorldBeginPlay(UWorld& World) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/** Returns false once the bolt is gone. */
	bool MoveBolt(FSpectreBolt& Bolt, float DeltaTime);
	void TurnBolt(FSpectreBolt& Bolt, USpectreCombatComponent& By);
	/** What the Force or an explosion at Origin does to one fighter. */
	void Affect(USpectreCombatComponent& User, USpectreCombatComponent& Other, const FSpectreAbilityData& Ability, const FVector& Origin);

	UPROPERTY(Transient)
	TArray<TObjectPtr<USpectreCombatComponent>> Fighters;

	UPROPERTY(Transient)
	TObjectPtr<ASpectreCombatEffects> Effects;

	struct FToken
	{
		TWeakObjectPtr<USpectreCombatComponent> Holder;
		bool bRanged = false;
	};
	TArray<FToken> Tokens;
	TArray<FSpectreBolt> Bolts;
	FRandomStream Random;
};
