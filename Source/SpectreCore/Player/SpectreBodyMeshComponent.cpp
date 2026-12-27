// Star Wars: The Spectre - puts a skeletal body into the poses of the combat rules.

#include "Player/SpectreBodyMeshComponent.h"
#include "Combat/SpectreCombatComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Engine/World.h"
#include "Player/SpectreCharacterBase.h"
#include "Player/SpectreFigureComponent.h"

namespace
{
	/** Elbow position for a two-bone arm; Target is pulled in if it is out of reach. */
	FVector SolveElbow(const FVector& Shoulder, FVector& Target, double First, double Second, const FVector& Pole)
	{
		FVector Along = Target - Shoulder;
		if (Along.Size() > First + Second - 0.5)
		{
			Target = Shoulder + Along.GetSafeNormal() * (First + Second - 0.5);
			Along = Target - Shoulder;
		}
		const double Length = FMath::Max(Along.Size(), 1.0);
		const FVector Direction = Along / Length;
		const double Forward = (First * First - Second * Second + Length * Length) / (2.0 * Length);
		const FVector Side = (Pole - Direction * FVector::DotProduct(Pole, Direction)).GetSafeNormal();
		return Shoulder + Direction * Forward + Side * FMath::Sqrt(FMath::Max(First * First - Forward * Forward, 0.0));
	}
}

USpectreBodyMeshComponent::FBranch USpectreBodyMeshComponent::MakeBranch(FName BoneName) const
{
	FBranch Branch;
	const FReferenceSkeleton& Skeleton = GetSkeletalMeshAsset()->GetRefSkeleton();
	Branch.Bone = Skeleton.FindBoneIndex(BoneName);
	if (Branch.Bone != INDEX_NONE)
	{
		Branch.All.Add(Branch.Bone);
		// Parents always come before their children.
		for (int32 Index = Branch.Bone + 1; Index < Skeleton.GetNum(); ++Index)
		{
			if (Branch.All.Contains(Skeleton.GetParentIndex(Index))) { Branch.All.Add(Index); }
		}
	}
	return Branch;
}

void USpectreBodyMeshComponent::FindBones()
{
	const USkeletalMesh* Current = GetSkeletalMeshAsset();
	if (KnownMesh == Current)
	{
		return;
	}
	KnownMesh = Current;
	Root = MakeBranch(TEXT("pelvis"));
	LowerSpine = MakeBranch(TEXT("spine_01"));
	UpperSpine = MakeBranch(TEXT("spine_03"));
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const TCHAR* Suffix = Side == 0 ? TEXT("_l") : TEXT("_r");
		UpperArm[Side] = MakeBranch(FName(FString(TEXT("upperarm")) + Suffix));
		LowerArm[Side] = MakeBranch(FName(FString(TEXT("lowerarm")) + Suffix));
		Hand[Side] = MakeBranch(FName(FString(TEXT("hand")) + Suffix));
		Thigh[Side] = MakeBranch(FName(FString(TEXT("thigh")) + Suffix));
		Calf[Side] = MakeBranch(FName(FString(TEXT("calf")) + Suffix));
		Foot[Side] = MakeBranch(FName(FString(TEXT("foot")) + Suffix));
		Fingers[Side].Reset();
		for (const TCHAR* Finger : { TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("pinky") })
		{
			for (int32 Joint = 1; Joint <= 3; ++Joint)
			{
				Fingers[Side].Add(MakeBranch(FName(FString::Printf(TEXT("%s_%02d%s"), Finger, Joint, Suffix))));
			}
		}
	}
	const USkeletalMeshSocket* Socket = Current->FindSocket(TEXT("HandGrip_R"));
	GripInHand = Socket ? Socket->GetSocketLocalTransform() : FTransform(FVector(-9.f, 2.5f, 0.f));
}

void USpectreBodyMeshComponent::FinalizeBoneTransform()
{
	const ASpectreCharacterBase* Owner = Cast<ASpectreCharacterBase>(GetOwner());
	const USpectreCombatComponent* Combat = Owner ? Owner->GetCombat() : nullptr;
	TArray<FTransform>& Bones = GetEditableComponentSpaceTransforms();
	if (Combat && Combat->IsReady() && GetSkeletalMeshAsset() && Bones.Num() == GetSkeletalMeshAsset()->GetRefSkeleton().GetNum())
	{
		FindBones();
		const FSpectreCombatState& State = Combat->GetState();
		// Unarmed and at ease, the animation blueprint is on its own.
		const bool bPosed = State.bArmed || State.Action != ESpectreCombatAction::Ready;
		const float DeltaTime = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.f;
		ArmWeight = FMath::FInterpConstantTo(ArmWeight, bPosed ? 1.f : 0.f, DeltaTime, 6.f);
		if (ArmWeight > 0.f)
		{
			ApplyPose(Bones, Combat->GetPoseSpace(), Combat->GetPose(), FMath::SmoothStep(0.f, 1.f, ArmWeight), State.bArmed, Combat->GetFighter().Moveset->OffBladeLength > 0.f);
		}
	}
	Super::FinalizeBoneTransform();
}

void USpectreBodyMeshComponent::Rotate(TArray<FTransform>& Bones, const FBranch& Branch, const FQuat& Delta, const FVector& Pivot)
{
	for (const int32 Index : Branch.All)
	{
		FTransform& Bone = Bones[Index];
		Bone.SetTranslation(Pivot + Delta.RotateVector(Bone.GetTranslation() - Pivot));
		Bone.SetRotation((Delta * Bone.GetRotation()).GetNormalized());
	}
}

void USpectreBodyMeshComponent::SolveArm(TArray<FTransform>& Bones, const FBranch& Upper, const FBranch& Lower, const FBranch& HandBranch, const FVector& Target, const FVector& Pole, float Weight) const
{
	const FVector Shoulder = Bones[Upper.Bone].GetTranslation();
	const FVector Elbow = Bones[Lower.Bone].GetTranslation();
	const FVector Wrist = Bones[HandBranch.Bone].GetTranslation();
	FVector Goal = FMath::Lerp(Wrist, Target, static_cast<double>(Weight));
	const FVector NewElbow = SolveElbow(Shoulder, Goal, FVector::Dist(Shoulder, Elbow), FVector::Dist(Elbow, Wrist), Pole);
	Rotate(Bones, Upper, FQuat::FindBetweenVectors(Elbow - Shoulder, NewElbow - Shoulder), Shoulder);
	const FVector MovedElbow = Bones[Lower.Bone].GetTranslation();
	Rotate(Bones, Lower, FQuat::FindBetweenVectors(Bones[HandBranch.Bone].GetTranslation() - MovedElbow, Goal - MovedElbow), MovedElbow);
}

void USpectreBodyMeshComponent::Kneel(TArray<FTransform>& Bones, float Amount, const FVector& Up, const FVector& Ahead) const
{
	for (int32 Side = 0; Side < 2; ++Side)
	{
		if (Thigh[Side].Bone == INDEX_NONE || Calf[Side].Bone == INDEX_NONE || Foot[Side].Bone == INDEX_NONE) { return; }
	}
	FVector Feet[2] = { Bones[Foot[0].Bone].GetTranslation(), Bones[Foot[1].Bone].GetTranslation() };
	for (const int32 Index : Root.All) { Bones[Index].AddToTranslation(-Up * (SpectreBody::CrouchDrop * Amount)); }
	for (int32 Side = 0; Side < 2; ++Side)
	{
		// The left foot goes in front, the right knee to the floor.
		const FVector Hip = Bones[Thigh[Side].Bone].GetTranslation();
		const double Forward = FVector::DotProduct(Hip - Feet[Side], Ahead);
		Feet[Side] += Ahead * (Forward + (Side == 0 ? 34.0 : -40.0)) * Amount + Up * (Side == 0 ? 0.0 : 4.0 * Amount);
		SolveArm(Bones, Thigh[Side], Calf[Side], Foot[Side], Feet[Side], Side == 0 ? Ahead + Up * 0.4 : Ahead - Up * 0.9, 1.f);
	}
}

void USpectreBodyMeshComponent::ApplyPose(TArray<FTransform>& Bones, const FTransform& Space, const FSpectrePose& Pose, float Weight, bool bArmed, bool bBothHands) const
{
	if (Root.Bone == INDEX_NONE || LowerSpine.Bone == INDEX_NONE || UpperSpine.Bone == INDEX_NONE)
	{
		return;
	}
	const FTransform& Component = GetComponentTransform();
	auto Point = [&](const FVector& InPose) { return Component.InverseTransformPosition(Space.TransformPosition(InPose)); };
	auto Direction = [&](const FVector& InPose) { return Component.InverseTransformVectorNoScale(Space.TransformVectorNoScale(InPose)).GetSafeNormal(); };
	const FVector Right = Direction(FVector::RightVector);
	const FVector Up = Direction(FVector::UpVector);

	// Standing low is in the animations. Going down on a knee is not.
	const ASpectreCharacterBase* Body = Cast<ASpectreCharacterBase>(GetOwner());
	if (Pose.Crouch > 0.5f && Body && !Body->bIsCrouched) { Kneel(Bones, FMath::SmoothStep(0.5f, 1.f, Pose.Crouch) * Weight, Up, Direction(FVector::ForwardVector)); }

	// Shoulders against hips, in two steps so the back curves.
	const FQuat HalfLean = FQuat(Up, FMath::DegreesToRadians(Pose.Twist * 0.5f * Weight)) * FQuat(Right, FMath::DegreesToRadians(Pose.Bend * 0.5f * Weight));
	Rotate(Bones, LowerSpine, HalfLean, Bones[LowerSpine.Bone].GetTranslation());
	Rotate(Bones, UpperSpine, HalfLean, Bones[UpperSpine.Bone].GetTranslation());

	for (const FBranch* Needed : { &UpperArm[0], &UpperArm[1], &LowerArm[0], &LowerArm[1], &Hand[0], &Hand[1] })
	{
		if (Needed->Bone == INDEX_NONE) { return; }
	}
	const FVector Blade = Direction(Pose.GetBladeDirection());
	const FVector Grip = Point(Pose.Grip);

	// The palm, not the wrist, is what holds the hilt.
	auto Hold = [&](int32 Side, const FVector& PalmTarget, const FVector& Axis, bool bOnHilt)
	{
		const FVector Pole = Direction(FVector(-0.5f, Side == 1 ? 0.75f : -0.75f, -0.75f));
		const FBranch& Wrist = Hand[Side];
		const double PalmDistance = 8.5;
		// Two rounds: the forearm's direction decides where the wrist is, and the wrist decides the forearm.
		for (int32 Round = 0; Round < 2; ++Round)
		{
			const FVector Forearm = (PalmTarget - Bones[LowerArm[Side].Bone].GetTranslation()).GetSafeNormal();
			SolveArm(Bones, UpperArm[Side], LowerArm[Side], Wrist, PalmTarget - Forearm * PalmDistance, Pole, Weight);
		}
		if (bOnHilt)
		{
			// Turn the hand so that its fist closes around the hilt, with the knuckles roughly along the forearm.
			const FVector Forearm = (Bones[Wrist.Bone].GetTranslation() - Bones[LowerArm[Side].Bone].GetTranslation()).GetSafeNormal();
			FQuat GripRotation = GripInHand.GetRotation();
			if (Side == 0)
			{
				// The left hand is the mirror image of the right one; its axes point the other way.
				GripRotation = GripRotation * FQuat(FVector::UpVector, UE_PI);
			}
			const FQuat Wanted = FRotationMatrix::MakeFromZX(Axis, Forearm).ToQuat() * GripRotation.Inverse();
			const FQuat Now = Bones[Wrist.Bone].GetRotation();
			Rotate(Bones, Wrist, FQuat::Slerp(Now, Wanted, Weight) * Now.Inverse(), Bones[Wrist.Bone].GetTranslation());
			for (const FBranch& Finger : Fingers[Side])
			{
				if (Finger.Bone != INDEX_NONE)
				{
					const FTransform& Joint = Bones[Finger.Bone];
					Rotate(Bones, Finger, FQuat(Joint.GetUnitAxis(EAxis::Z), FMath::DegreesToRadians(48.f * Weight)), Joint.GetTranslation());
				}
			}
		}
	};
	Hold(1, Grip, Blade, bArmed);
	const FVector OnHilt = Point(Pose.Grip - Pose.GetBladeDirection() * 11.0);
	Hold(0, FMath::Lerp(Point(Pose.OffHand), OnHilt, FMath::Clamp(static_cast<double>(Pose.TwoHanded), 0.0, 1.0)), bBothHands ? Direction(Pose.GetOffBladeDirection()) : Blade, bArmed && (bBothHands || Pose.TwoHanded > 0.6f));

	// Falling over moves everything, around the feet.
	if (FMath::Abs(Pose.Tilt) > 0.1f)
	{
		const FVector Feet = Point(FVector(0.f, 0.f, SpectreBody::FeetZ));
		Rotate(Bones, Root, FQuat(Right, FMath::DegreesToRadians(Pose.Tilt * Weight)), Feet);
	}
}
