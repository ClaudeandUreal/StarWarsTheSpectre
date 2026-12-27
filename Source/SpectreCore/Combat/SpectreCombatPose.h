// Star Wars: The Spectre - weapon and body poses, driven by the same clock as the combat rules.

#pragma once

#include "CoreMinimal.h"
#include "SpectreCombatPose.generated.h"

/**
 * How a fighter holds a weapon. Positions are in centimetres for a body 184 cm tall, measured from the middle of the
 * character: X is forward, Y is right, Z is up.
 *
 * Animation in this project is a function of the move and its time, not a separate asset with its own length. What the
 * player sees and what the rules decide can therefore never drift apart.
 */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectrePose
{
	GENERATED_BODY()

	/** The main hand, on the hilt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pose")
	FVector Grip = FVector(14.f, 27.f, -8.f);

	/** Where the blade or barrel points. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pose")
	FVector Blade = FVector(0.f, 0.f, -1.f);

	/** The other hand, when it is not on the hilt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pose")
	FVector OffHand = FVector(8.f, -27.f, -10.f);

	/** Where a blade in the other hand points. Only movesets with two weapons look at it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pose")
	FVector OffBlade = FVector(0.f, 0.f, -1.f);

	/** 1 puts the other hand on the hilt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pose")
	float TwoHanded = 0.f;

	/** Shoulders relative to the hips, in degrees. Positive turns to the right. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pose")
	float Twist = 0.f;

	/** Upper body, in degrees. Positive bends forward. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pose")
	float Bend = 0.f;

	/** How deep the knees are bent, from 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pose")
	float Crouch = 0.f;

	/** The whole body around the feet, in degrees. 90 lies on the face, -90 on the back. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pose")
	float Tilt = 0.f;

	static FSpectrePose Lerp(const FSpectrePose& A, const FSpectrePose& B, float Alpha);

	FVector GetBladeDirection() const { return Blade.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector); }
	FVector GetOffBladeDirection() const { return OffBlade.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector); }
};

/** A pose at a moment of a move. */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectrePoseKey
{
	GENERATED_BODY()

	/** In phases rather than seconds: 0 to 1 is the wind-up, 1 to 2 the strike, 2 to 3 the recovery. Retiming a move moves its poses along. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pose")
	float At = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pose")
	FSpectrePose Pose;
};

/** The proportions poses are authored for, in the same space as the pose. Everything that draws or checks a body uses these. */
namespace SpectreBody
{
	inline constexpr float FeetZ = -92.f;
	inline constexpr float PelvisZ = 2.f;
	/** How far the pelvis sinks at Crouch 1. */
	inline constexpr float CrouchDrop = 46.f;
	/** From the pelvis to the line between the shoulders. */
	inline constexpr float Spine = 46.f;
	inline constexpr float ShoulderWidth = 19.f;
	inline constexpr float UpperArm = 32.f;
	inline constexpr float Forearm = 32.f;
	/** Shoulder to palm at full stretch. */
	inline constexpr float ArmReach = 72.f;
}

namespace SpectrePose
{
	SPECTRECORE_API FVector GetPelvis(const FSpectrePose& Pose);
	/** The point between the shoulders. */
	SPECTRECORE_API FVector GetChest(const FSpectrePose& Pose);
	/** Side is 1 for the right shoulder and -1 for the left. */
	SPECTRECORE_API FVector GetShoulder(const FSpectrePose& Pose, float Side);
	/** Leans a point with the whole body, around the feet. A body that lies down rests on the ground, not in it. */
	SPECTRECORE_API FVector ApplyTilt(const FSpectrePose& Pose, const FVector& Point);

	/**
	 * The pose at a phase. The move starts from the pose the body was in, so it can interrupt anything without a jump, and
	 * ends in the resting pose.
	 */
	SPECTRECORE_API FSpectrePose Sample(TConstArrayView<FSpectrePoseKey> Keys, float Phase, const FSpectrePose& From, const FSpectrePose& Rest);

	/** Shifts a guard so that its blade passes through the point where the other weapon arrives. Strength 0 leaves it alone. */
	SPECTRECORE_API FSpectrePose MeetAt(const FSpectrePose& Guard, const FVector& Contact, float BladeLength, float Strength);
}
