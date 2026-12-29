// Star Wars: The Spectre - combat data (GDD 5.6, 5.7, 16.2). Everything here is imported from Combat/*.json.

#pragma once

#include "Armoury/SpectreArmouryTypes.h"
#include "Combat/SpectreCombatPose.h"
#include "CoreMinimal.h"
#include "SpectreCombatTypes.generated.h"

UENUM(BlueprintType)
enum class ESpectreStrikeKind : uint8
{
	/** Can be blocked, parried and dodged. */
	Normal,
	/** Breaks any guard, however much of it is left: parry or dodge it. */
	GuardBreaker,
	/** Cannot be blocked or parried. Dodge it. */
	Unblockable
};

/** Every GDD difficulty effect that exists so far: damage, parry timing and aggression. Never story choices (GDD 18). */
UENUM(BlueprintType)
enum class ESpectreDifficulty : uint8
{
	Story,
	Normal,
	Hard
};

/** One attack, reaction or gesture. The same three phases time the hit, the cancel windows and the animation. */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreMove
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move")
	FName MoveId;

	/** Seconds. The part an opponent can read. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing")
	float Windup = 0.2f;

	/** Seconds in which the weapon can hit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing")
	float Active = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing")
	float Recovery = 0.3f;

	/** Until this phase the move can still be abandoned for a dodge, a block or a Force power. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing")
	float CancelUntil = 0.6f;

	/** From this phase on, anything may follow. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing")
	float CancelFrom = 2.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strike")
	ESpectreStrikeKind Kind = ESpectreStrikeKind::Normal;

	/** Multiplies the fighter's melee or ranged damage. 0 means the move does not strike. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strike")
	float Damage = 0.f;

	/** What blocking it costs. Guard-breakers do not need it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strike")
	float GuardDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strike")
	float PostureDamage = 0.f;

	/** Interrupts anyone whose stagger resistance is not higher. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strike")
	float Stagger = 0.f;

	/** Added to the fighter's own stagger resistance from the wind-up to the end of the strike. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strike")
	float Armour = 0.f;

	/** How far the fighter may step to reach a target, in centimetres. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strike")
	float Lunge = 0.f;

	/** Bolts fired, spread evenly over the strike. 0 is a melee move. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strike")
	int32 Shots = 0;

	/** What a shot adds to the weapon's heat. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strike")
	float Heat = 0.f;

	/** Half angle of the scatter in degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strike")
	float Spread = 0.f;

	/** What a light or heavy attack leads to. None starts over. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combo")
	FName NextLight;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combo")
	FName NextHeavy;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation", meta = (TitleProperty = "At"))
	TArray<FSpectrePoseKey> Keys;

	float GetLength() const { return Windup + Active + Recovery; }
	bool IsAttack() const { return Damage > 0.f; }
	/** Seconds to phases; see FSpectrePoseKey::At. */
	float PhaseAt(float Seconds) const;
	float SecondsAt(float Phase) const;
};

/** How one weapon configuration fights (GDD 5.2). A new configuration is a new file, not new code. */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreMoveset
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moveset")
	FName MovesetId;

	/** Moves that are missing here are taken from this moveset, so shared reactions are written once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moveset")
	FName BasedOn;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float BladeLength = 100.f;

	/** How close the blade must pass, on top of the body it hits. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float BladeRadius = 12.f;

	/** How far from the shoulder a hand can be. A person's arm unless the moves belong to something larger. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	float ArmReach = 72.f;

	/** True if a bolt can be sent back where it came from (GDD 5.4). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	bool bDeflectsBolts = false;

	/** A second blade out of the other end of the hilt. 0 for none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float RearBladeLength = 0.f;

	/** A blade in the other hand. 0 for none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float OffBladeLength = 0.f;

	/** Multiplies what blocking costs. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float GuardCost = 1.f;

	/** Half the angle the guard covers, or 0 for the usual one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float GuardAngle = 0.f;

	/** Multiplies the parry window. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float ParryWindow = 1.f;

	// How attacks begin.

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Openers")
	FName Light;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Openers")
	FName Heavy;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Openers")
	FName Sprint;

	/** Follows a parry. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Openers")
	FName Riposte;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Openers")
	FName Finisher;

	/** Used on opponents who survive a finisher. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Openers")
	FName EliteFinisher;

	// Resting poses.

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Poses")
	FSpectrePose Ready;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Poses")
	FSpectrePose Guard;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moves", meta = (TitleProperty = "MoveId"))
	TArray<FSpectreMove> Moves;

	const FSpectreMove* Find(FName MoveId) const
	{
		return MoveId.IsNone() ? nullptr : Moves.FindByPredicate([MoveId](const FSpectreMove& Move) { return Move.MoveId == MoveId; });
	}
};

/** Moves the rules ask for by name. Every moveset has them; see SpectreCombatValidation. */
namespace SpectreMoves
{
	inline const FName Dodge(TEXT("Dodge"));
	inline const FName ParryLeft(TEXT("ParryLeft"));
	inline const FName ParryRight(TEXT("ParryRight"));
	inline const FName ParryHigh(TEXT("ParryHigh"));
	inline const FName Flinch(TEXT("Flinch"));
	inline const FName Recoil(TEXT("Recoil"));
	inline const FName GuardBroken(TEXT("GuardBroken"));
	inline const FName Broken(TEXT("Broken"));
	inline const FName Airborne(TEXT("Airborne"));
	inline const FName Down(TEXT("Down"));
	inline const FName Finished(TEXT("Finished"));
	inline const FName Death(TEXT("Death"));
	/** Whoever gives up goes down on one knee and stays there. */
	inline const FName Yield(TEXT("Yield"));
}

/** Attributes, with the names of GDD 16.2. */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreAttributes
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
	float MaxHealth = 100.f;

	/** 0 means the fighter cannot block. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
	float MaxGuard = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
	float MaxFocus = 0.f;

	/** 0 means the fighter cannot be finished. The player has no posture: a broken guard plays that part. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
	float MaxPosture = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
	float StaggerResistance = 0.f;

	/** 0 is thrown the full distance by the Force, 1 does not move. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
	float ForceResistance = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
	float ForcePower = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
	float MeleeDamage = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
	float RangedDamage = 0.f;

	/** Part of the damage that armour takes away, from 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
	float Defence = 0.f;

	/** Multiplies the parry window. 0 can block but not parry. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
	float ParrySkill = 0.f;

	/** Part of MaxHealth that a finisher removes. 1 always kills. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
	float FinisherDamage = 1.f;

	/** Part of the damage that plates over its front take away on top of that. Its sides and its back are open. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
	float FrontDefence = 0.f;

	/** Health given back by a parry. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
	float ParryHeal = 0.f;

	/** Whoever is caught by a Force ability also loses this much health. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
	float ForceDamage = 0.f;
};

/** An attack an enemy may choose, and when. */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreAttackOption
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	FName MoveId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	float MinRange = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	float MaxRange = 200.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	float Weight = 1.f;

	/** Seconds before this attack is chosen again. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	float Cooldown = 0.f;

	/** Only once health is below this part of the maximum. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	float BelowHealth = 1.f;
};

/** What an enemy does with its body and weapon (GDD 16.4). */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreBehaviour
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Senses")
	float SightRange = 2500.f;

	/** Degrees to either side. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Senses")
	float SightAngle = 70.f;

	/** Noticed at this distance even from behind, unless the player crouches. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Senses")
	float HearingRange = 500.f;

	/** Seconds between spotting the player and acting on it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Senses")
	float ReactionTime = 0.6f;

	/** Allies this close are alerted too. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Senses")
	float CallRange = 1500.f;

	/** The distance it likes to keep between attacks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	float MinDistance = 200.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	float MaxDistance = 350.f;

	/** Closer than this it backs away. 0 never retreats. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	float RetreatDistance = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	float WalkSpeed = 180.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	float RunSpeed = 420.f;

	/** Chance to circle behind the player while someone else attacks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tactics")
	float FlankChance = 0.f;

	/** Seconds of rest between attacks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tactics")
	float MinPause = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tactics")
	float MaxPause = 2.f;

	/** Chance to raise its guard against an attack it sees coming. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tactics")
	float BlockChance = 0.f;

	/** After blocking this many attacks in a row it answers with CounterMove. 0 never does. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tactics")
	int32 CounterAfterBlocks = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tactics")
	FName CounterMove;

	/** Attacks play this much faster below half health. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tactics")
	float WoundedSpeed = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tactics", meta = (TitleProperty = "MoveId"))
	TArray<FSpectreAttackOption> Attacks;
};

/** The stand-in bodies built from simple shapes; see USpectreFigureComponent. */
UENUM(BlueprintType)
enum class ESpectreFigure : uint8
{
	Person,
	PirateDroid,
	BodyguardDroid,
	/** Low, on six legs. */
	SpiderDroid,
	/** Broad, bent, and with four arms. */
	Gundark,
	/** A tower of an animal, all arms and jaw, with a saddle on its shoulders. */
	Rancor
};

UENUM(BlueprintType)
enum class ESpectreSupport : uint8
{
	None,
	/** Closes the player's wounds. */
	Healing,
	/** Sets up a turret when a fight begins. */
	Turret
};

UENUM(BlueprintType)
enum class ESpectreWeapon : uint8
{
	Lightsaber,
	Vibroblade,
	Blaster,
	Polearm,
	ShockBaton,
	/** Hands, and the Force to turn blades and bolts aside. */
	BareHands,
	Pistol,
	/** Built into the body: nothing to hold. */
	Claws
};

/** A kind of fighter: the player, or one of the common enemies of GDD 4.3. */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreCombatantData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combatant")
	FName CombatantId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combatant")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combatant")
	bool bElite = false;

	/** Fights beside the player. Hits wear them down but never end them: who lives is up to the story. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combatant")
	bool bAlly = false;

	/** Who this is in the story, or none. The person with this name steps aside for the fight and takes over afterwards. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combatant")
	FName CharacterId;

	/** Somebody who stands on its shoulders and gives directions. Only a rancor carries anybody. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combatant")
	FName RiderId;

	/** What a companion does for the player besides fighting. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combatant")
	ESpectreSupport Support = ESpectreSupport::None;

	/** Gives up when beaten: goes down on one knee, and cannot be finished off. What happens next is up to the story. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combatant")
	bool bYields = false;

	/** Gets away when beaten: the story is not done with them. Needs bYields as well. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combatant")
	bool bEscapes = false;

	/** What it throws at the player from time to time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combatant")
	ESpectreGadgetKind Throws = ESpectreGadgetKind::None;

	/** Seconds between two throws. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combatant")
	float ThrowPause = 9.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combatant")
	FName MovesetId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combatant")
	FSpectreAttributes Attributes;

	/** Ids of force abilities. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combatant")
	TArray<FName> Abilities;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combatant")
	FSpectreBehaviour Behaviour;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	ESpectreFigure Figure = ESpectreFigure::PirateDroid;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	ESpectreWeapon Weapon = ESpectreWeapon::Vibroblade;

	/** Centimetres. Reach and body size follow it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	float Height = 184.f;

	/** Blade, edge or bolt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FLinearColor WeaponColour = FLinearColor(1.f, 0.35f, 0.1f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FLinearColor HiltColour = FLinearColor(0.32f, 0.33f, 0.35f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FLinearColor BodyColour = FLinearColor(0.1f, 0.1f, 0.11f);

	/** Pose offsets are authored for a body of this height. */
	static constexpr float ReferenceHeight = 184.f;
	float GetScale() const { return Height / ReferenceHeight; }
};

/** What somebody wears and carries on top of who they are. The player's comes from the armoury (GDD 5.3, 5.8). */
struct FSpectreOutfit
{
	/** Replace the combatant's own when set. */
	FName MovesetId;
	TOptional<ESpectreWeapon> Weapon;
	TOptional<FLinearColor> WeaponColour;
	TOptional<FLinearColor> HiltColour;
	/** Multiplies the length of every blade. */
	float BladeScale = 1.f;
	float RangedDamage = 0.f;

	// Added to the attributes.
	float Defence = 0.f;
	float Health = 0.f;
	float Guard = 0.f;
	float Focus = 0.f;
	/** Parts of the usual value. */
	float Damage = 0.f;
	float Parry = 0.f;
	float ForcePower = 0.f;
	/** Already counted in RangedDamage. */
	float Shots = 0.f;
	// Added again.
	float ParryHeal = 0.f;
	float ForceDamage = 0.f;
	float Steadiness = 0.f;

	bool operator==(const FSpectreOutfit& Other) const = default;
};

/** A Force power (GDD 5.7). Adding one is adding a file. */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreAbilityData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	FName AbilityId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	FText DisplayName;

	/** The gesture, from the user's moveset. The power is released when its strike phase begins. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	FName MoveId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	float FocusCost = 25.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	float Cooldown = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	float Range = 900.f;

	/** Degrees to either side of the aim. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	float HalfAngle = 30.f;

	/** Only the best target instead of everyone in the cone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	bool bSingleTarget = false;

	/** Speed in centimetres per second away from the user. Negative pulls. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	float Impulse = 0.f;

	/** Upward speed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	float Lift = 0.f;

	/** A pulled target lands this far in front of the user. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	float StopDistance = 0.f;

	/** Health. Multiplied by ForcePower, like the values below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	float Damage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	float GuardDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	float PostureDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	float Stagger = 0.f;

	/** Leaves targets lying down instead of stumbling. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	bool bKnocksDown = false;

	/** Sends bolts in its path back. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	bool bTurnsBolts = false;
};

USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreDifficultyData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Difficulty")
	ESpectreDifficulty Difficulty = ESpectreDifficulty::Normal;

	/** Multiplies the damage enemies do to the player. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Difficulty")
	float DamageTaken = 1.f;

	/** Multiplies the player's parry window. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Difficulty")
	float ParryWindow = 1.f;

	/** Divides the pauses between enemy attacks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Difficulty")
	float Aggression = 1.f;

	/** Enemies that may press a melee attack at the same time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Difficulty")
	int32 MeleeAttackers = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Difficulty")
	int32 RangedAttackers = 2;
};

/** Numbers that hold for everyone. */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreCombatTuning
{
	GENERATED_BODY()

	/** Seconds after raising the guard in which a block is a parry. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defence")
	float ParryWindow = 0.2f;

	/** Raising the guard again within this time gives no parry, so mashing the button does not work. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defence")
	float ParryLockout = 0.35f;

	/** After a parry, strikes in this time are parried too: a flurry needs one good reaction, not three. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defence")
	float ParryGrace = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defence")
	float ParryPosture = 34.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defence")
	float ParryFocus = 14.f;

	/** Seconds after a parry in which an attack becomes a riposte. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defence")
	float RiposteWindow = 0.9f;

	/** Half the angle a guard covers, in degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defence")
	float GuardAngle = 75.f;

	/** What stopping a bolt costs, as a part of the bolt's damage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defence")
	float BoltGuardCost = 0.8f;

	/** Damage of a bolt that was sent back, as a multiple of its original damage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defence")
	float ReturnedBoltDamage = 3.f;

	/** Posture a blocked strike still builds, as a part of its full value. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defence")
	float BlockedPosture = 0.35f;

	/** Seconds a dodge avoids everything, from its start. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defence")
	float DodgeInvulnerability = 0.28f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defence")
	float DodgeDistance = 420.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	float GuardBrokenDamage = 1.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	float BrokenDamage = 1.5f;

	/** For strikes from behind. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	float BackstabDamage = 1.3f;

	/** Share of a full posture bar added when a guard breaks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	float GuardBreakPosture = 0.35f;

	/** Seconds an opponent stays open to a finisher. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Finisher")
	float BrokenSeconds = 3.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Finisher")
	float FinisherRange = 260.f;

	/** How far apart the two stand during a finisher, for bodies of the reference height. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Finisher")
	float FinisherDistance = 115.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Finisher")
	float FinisherHealth = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Finisher")
	float FinisherFocus = 20.f;

	/** Share of a full posture bar left after recovering without being finished. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Finisher")
	float PostureAfterRecovery = 0.4f;

	// Per second, after a pause without being hit.

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recovery")
	float GuardRegeneration = 28.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recovery")
	float GuardDelay = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recovery")
	float PostureRecovery = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recovery")
	float PostureDelay = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recovery")
	float FocusRegeneration = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recovery")
	float FocusPerHit = 5.f;

	/** A weapon this hot shuts down until it is cold. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Heat")
	float HeatLimit = 100.f;

	/** Per second. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Heat")
	float Cooling = 34.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Heat")
	float CoolingDelay = 0.5f;

	/** A stim shot, while it lasts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Heat")
	float BoostDamage = 1.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Heat")
	float BoostFocus = 3.f;

	/** Seconds an early button press is remembered. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	float InputBuffer = 0.3f;

	/** Hitting a wall faster than this after a Force push hurts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	float ImpactSpeed = 500.f;

	/** Damage per 100 cm/s above ImpactSpeed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	float ImpactDamage = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	float ImpactPosture = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Difficulty", meta = (TitleProperty = "Difficulty"))
	TArray<FSpectreDifficultyData> Difficulties;

	const FSpectreDifficultyData& GetDifficulty(ESpectreDifficulty Difficulty) const;
};
