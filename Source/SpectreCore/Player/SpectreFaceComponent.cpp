// Star Wars: The Spectre - a head that follows the body it sits on, blinks, looks about and moves its mouth when it speaks.

#include "Player/SpectreFaceComponent.h"
#include "Animation/AnimInstance.h"
#include "Engine/SkeletalMesh.h"

USpectreFaceComponent::USpectreFaceComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	bUseAttachParentBound = true;
	bDisableClothSimulation = true;
	SetDisablePostProcessBlueprint(true);
	VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	// Nothing but the pose at rest: what moves is decided below.
	AnimClass = UAnimInstance::StaticClass();
}

void USpectreFaceComponent::Speak(int32 Letters)
{
	Speech = FMath::Clamp(Letters / 15.f, 0.6f, 9.f);
}

void USpectreFaceComponent::FindBones(const USkeletalMesh& Body)
{
	if (KnownBody == &Body && Bones.Num() == GetSkeletalMeshAsset()->GetRefSkeleton().GetNum()) { return; }
	KnownBody = &Body;
	Random.Initialize(GetTypeHash(GetOwner() ? GetOwner()->GetName() : GetName()));
	NextBlink = Random.FRandRange(0.3f, 4.f);

	const FReferenceSkeleton& Skeleton = GetSkeletalMeshAsset()->GetRefSkeleton();
	TArray<FTransform> Rest;
	Rest.SetNum(Skeleton.GetNum());
	Bones.Reset();
	Bones.SetNum(Skeleton.GetNum());
	TArray<int32> Above;
	Above.SetNum(Skeleton.GetNum());
	for (int32 Index = 0; Index < Skeleton.GetNum(); ++Index)
	{
		const int32 Parent = Skeleton.GetParentIndex(Index);
		Rest[Index] = Parent == INDEX_NONE ? Skeleton.GetRefBonePose()[Index] : Skeleton.GetRefBonePose()[Index] * Rest[Parent];
		FBone& Bone = Bones[Index];
		const FName Name = Skeleton.GetBoneName(Index);
		Bone.Body = Body.GetRefSkeleton().FindBoneIndex(Name);
		Above[Index] = Index;
		if (Bone.Body == INDEX_NONE && Parent != INDEX_NONE)
		{
			Bone.Body = Bones[Parent].Body;
			Above[Index] = Above[Parent];
			// Whatever hangs on a part of the face moves with it.
			Bone.Part = Bones[Parent].Part;
			Bone.Side = Bones[Parent].Side;
		}
		Bone.Offset = Rest[Index].GetRelativeTransform(Rest[Above[Index]]);
		Bone.Rest = Rest[Index];

		const FString Text = Name.ToString();
		if (Text == TEXT("head")) { HeadAtRest = Rest[Index]; }
		if (Text == TEXT("FACIAL_C_Jaw")) { Bone.Part = EPart::Jaw; JawAt = Rest[Index].GetTranslation(); }
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const TCHAR* const Letter = Side == 0 ? TEXT("L") : TEXT("R");
			auto Is = [&](const TCHAR* Ending) { return Text == FString::Printf(TEXT("FACIAL_%s_%s"), Letter, Ending); };
			if (Is(TEXT("Eye"))) { Bone.Part = EPart::Eye; EyeAt[Side] = Rest[Index].GetTranslation(); }
			else if (Is(TEXT("EyelidUpperA"))) { Bone.Part = EPart::UpperLid; }
			else if (Is(TEXT("EyelidUpperB"))) { Bone.Part = EPart::UpperLidFold; }
			else if (Is(TEXT("EyelidLowerA")) || Is(TEXT("EyelidLowerB"))) { Bone.Part = EPart::LowerLid; }
			else { continue; }
			Bone.Side = static_cast<int8>(Side);
		}
	}
}

void USpectreFaceComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Clock += DeltaTime;
	NextBlink -= DeltaTime;
	if (NextBlink < 0.f)
	{
		// Now and then twice.
		NextBlink = Random.FRand() < 0.16f ? 0.32f : Random.FRandRange(1.8f, 6.f);
		Blink = 1.f;
	}
	Blink = FMath::Max(0.f, Blink - DeltaTime / 0.24f);
	NextGlance -= DeltaTime;
	if (NextGlance < 0.f)
	{
		NextGlance = Random.FRandRange(0.5f, 3.2f);
		Glance = FVector2D(Random.FRandRange(-6.f, 6.f), Random.FRandRange(-2.5f, 2.5f));
	}
	Gaze = FMath::Vector2DInterpTo(Gaze, Glance, DeltaTime, 26.f);
	Speech = FMath::Max(0.f, Speech - DeltaTime);
	// Syllables come about four to a second, and never evenly.
	const float Talk = Speech > 0.f ? FMath::Max(0.f, 0.35f + 0.5f * FMath::Sin(Clock * 25.f) * (0.6f + 0.4f * FMath::Sin(Clock * 7.3f + 1.f)) + 0.3f * FMath::Sin(Clock * 11.f)) : 0.f;
	Mouth = FMath::FInterpTo(Mouth, Talk, DeltaTime, 22.f);
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void USpectreFaceComponent::FinalizeBoneTransform()
{
	const USkeletalMeshComponent* Body = Cast<USkeletalMeshComponent>(GetAttachParent());
	TArray<FTransform>& Places = GetEditableComponentSpaceTransforms();
	if (Body && Body->GetSkeletalMeshAsset() && GetSkeletalMeshAsset() && Places.Num() == GetSkeletalMeshAsset()->GetRefSkeleton().GetNum())
	{
		FindBones(*Body->GetSkeletalMeshAsset());
		const TArray<FTransform>& Lead = Body->GetComponentSpaceTransforms();
		// Shut quickly, opened a little slower.
		const float Shut = bEyesShut ? 1.f : FMath::Sin(UE_PI * FMath::Pow(Blink, 1.5f));
		const FVector Across = FVector::XAxisVector;
		const FQuat Upper(Across, FMath::DegreesToRadians(-41.f * Shut + 0.35f * Gaze.Y));
		const FQuat Fold(Across, FMath::DegreesToRadians(-22.f * Shut));
		const FQuat Lower(Across, FMath::DegreesToRadians(3.f * Shut));
		const FQuat Look = FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(Gaze.X)) * FQuat(Across, FMath::DegreesToRadians(Gaze.Y));
		const FQuat Open(Across, FMath::DegreesToRadians(-7.5f * Mouth));
		for (int32 Index = 0; Index < Bones.Num(); ++Index)
		{
			const FBone& Bone = Bones[Index];
			if (!Lead.IsValidIndex(Bone.Body)) { continue; }
			if (Bone.Part == EPart::Still)
			{
				Places[Index] = Bone.Offset * Lead[Bone.Body];
				continue;
			}
			const FQuat& Turn = Bone.Part == EPart::UpperLid ? Upper : Bone.Part == EPart::UpperLidFold ? Fold : Bone.Part == EPart::LowerLid ? Lower : Bone.Part == EPart::Eye ? Look : Open;
			const FVector& Pivot = Bone.Part == EPart::Jaw ? JawAt : EyeAt[Bone.Side];
			FTransform Place = Bone.Rest;
			Place.SetTranslation(Pivot + Turn.RotateVector(Place.GetTranslation() - Pivot));
			Place.SetRotation(Turn * Place.GetRotation());
			Places[Index] = Place.GetRelativeTransform(HeadAtRest) * Lead[Bone.Body];
		}
	}
	Super::FinalizeBoneTransform();
}
