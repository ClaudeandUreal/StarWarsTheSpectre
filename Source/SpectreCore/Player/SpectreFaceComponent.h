// Star Wars: The Spectre - a head that follows the body it sits on, blinks, looks about and moves its mouth when it speaks.

#pragma once

#include "Components/SkeletalMeshComponent.h"
#include "CoreMinimal.h"
#include "SpectreFaceComponent.generated.h"

/**
 * Attached to a body whose skeleton has the same names. Bones that both have are copied from the body after it has been
 * animated; the hundreds that only a face has keep their place on the head, apart from the few that are moved here.
 */
UCLASS()
class SPECTRECORE_API USpectreFaceComponent : public USkeletalMeshComponent
{
	GENERATED_BODY()

public:
	USpectreFaceComponent(const FObjectInitializer& ObjectInitializer);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void FinalizeBoneTransform() override;

	/** Speaks for about as long as it takes to say this many letters. */
	void Speak(int32 Letters);
	/** For the dead, and for those who have been knocked out. */
	void SetEyesShut(bool bShut) { bEyesShut = bShut; }

private:
	enum class EPart : uint8 { Still, UpperLid, UpperLidFold, LowerLid, Eye, Jaw };

	struct FBone
	{
		/** The same bone in the body, or the nearest one above that the body has. */
		int32 Body = INDEX_NONE;
		/** Place in the space of that bone. */
		FTransform Offset;
		/** Place in the space of the head at rest. */
		FTransform Rest;
		EPart Part = EPart::Still;
		int8 Side = 0;
	};

	void FindBones(const USkeletalMesh& Body);

	TArray<FBone> Bones;
	TWeakObjectPtr<const USkeletalMesh> KnownBody;
	FVector EyeAt[2] = { FVector::ZeroVector, FVector::ZeroVector };
	FVector JawAt = FVector::ZeroVector;
	FTransform HeadAtRest;

	float Clock = 0.f;
	float NextBlink = 1.f;
	float Blink = 0.f;
	float Speech = 0.f;
	float Mouth = 0.f;
	float NextGlance = 1.f;
	FVector2D Glance = FVector2D::ZeroVector;
	FVector2D Gaze = FVector2D::ZeroVector;
	FRandomStream Random;
	bool bEyesShut = false;
};
