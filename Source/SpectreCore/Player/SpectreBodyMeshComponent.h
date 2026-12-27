// Star Wars: The Spectre - puts a skeletal body into the poses of the combat rules.

#pragma once

#include "Components/SkeletalMeshComponent.h"
#include "CoreMinimal.h"
#include "SpectreBodyMeshComponent.generated.h"

struct FSpectrePose;

/**
 * Walking and running come from the animation blueprint. The upper body then follows the same pose data as the rules and the
 * stand-in figures, solved onto the skeleton after the animation has been evaluated. This keeps a parry in step with its
 * picture without a separate animation asset per move.
 */
UCLASS()
class SPECTRECORE_API USpectreBodyMeshComponent : public USkeletalMeshComponent
{
	GENERATED_BODY()

public:
	virtual void FinalizeBoneTransform() override;

private:
	/** A bone and everything below it. */
	struct FBranch
	{
		int32 Bone = INDEX_NONE;
		TArray<int32> All;
	};

	void FindBones();
	FBranch MakeBranch(FName BoneName) const;
	void ApplyPose(TArray<FTransform>& Bones, const FTransform& Space, const FSpectrePose& Pose, float Weight, bool bArmed, bool bBothHands) const;
	/** Lowers the body between its feet, down to one knee. The animations know no such thing. */
	void Kneel(TArray<FTransform>& Bones, float Amount, const FVector& Up, const FVector& Ahead) const;
	static void Rotate(TArray<FTransform>& Bones, const FBranch& Branch, const FQuat& Delta, const FVector& Pivot);
	void SolveArm(TArray<FTransform>& Bones, const FBranch& Upper, const FBranch& Lower, const FBranch& Hand, const FVector& Target, const FVector& Pole, float Weight) const;

	TWeakObjectPtr<const USkeletalMesh> KnownMesh;
	FBranch Root;
	FBranch LowerSpine;
	FBranch UpperSpine;
	FBranch UpperArm[2];
	FBranch LowerArm[2];
	FBranch Hand[2];
	FBranch Thigh[2];
	FBranch Calf[2];
	FBranch Foot[2];
	TArray<FBranch> Fingers[2];
	/** The hilt in the space of the right hand, from the skeleton's weapon socket. */
	FTransform GripInHand;
	float ArmWeight = 0.f;
};
