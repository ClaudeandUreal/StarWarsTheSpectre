// Star Wars: The Spectre - weapon and body poses, driven by the same clock as the combat rules.

#include "Combat/SpectreCombatPose.h"

FSpectrePose FSpectrePose::Lerp(const FSpectrePose& A, const FSpectrePose& B, float Alpha)
{
	FSpectrePose Result;
	Result.Grip = FMath::Lerp(A.Grip, B.Grip, Alpha);
	// Along the shorter arc at full length, so a swing does not shrink towards the hand halfway.
	auto Swing = [Alpha](const FVector& From, const FVector& To) { return FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenNormals(From, To), Alpha).RotateVector(From); };
	Result.Blade = Swing(A.GetBladeDirection(), B.GetBladeDirection());
	Result.OffBlade = Swing(A.GetOffBladeDirection(), B.GetOffBladeDirection());
	Result.OffHand = FMath::Lerp(A.OffHand, B.OffHand, Alpha);
	Result.TwoHanded = FMath::Lerp(A.TwoHanded, B.TwoHanded, Alpha);
	Result.Twist = FMath::Lerp(A.Twist, B.Twist, Alpha);
	Result.Bend = FMath::Lerp(A.Bend, B.Bend, Alpha);
	Result.Crouch = FMath::Lerp(A.Crouch, B.Crouch, Alpha);
	Result.Tilt = FMath::Lerp(A.Tilt, B.Tilt, Alpha);
	return Result;
}

FVector SpectrePose::GetPelvis(const FSpectrePose& Pose)
{
	return FVector(0.f, 0.f, SpectreBody::PelvisZ - SpectreBody::CrouchDrop * Pose.Crouch);
}

FVector SpectrePose::GetChest(const FSpectrePose& Pose)
{
	const float Angle = FMath::DegreesToRadians(Pose.Bend);
	return GetPelvis(Pose) + FVector(FMath::Sin(Angle), 0.f, FMath::Cos(Angle)) * SpectreBody::Spine;
}

FVector SpectrePose::GetShoulder(const FSpectrePose& Pose, float Side)
{
	const float Angle = FMath::DegreesToRadians(Pose.Twist);
	return GetChest(Pose) + FVector(-FMath::Sin(Angle), FMath::Cos(Angle), 0.f) * SpectreBody::ShoulderWidth * Side;
}

FVector SpectrePose::ApplyTilt(const FSpectrePose& Pose, const FVector& Point)
{
	if (Pose.Tilt == 0.f)
	{
		return Point;
	}
	float Sine;
	float Cosine;
	FMath::SinCos(&Sine, &Cosine, FMath::DegreesToRadians(Pose.Tilt));
	const double Height = Point.Z - SpectreBody::FeetZ;
	return FVector(Point.X * Cosine + Height * Sine, Point.Y, SpectreBody::FeetZ + Height * Cosine - Point.X * Sine + 15.0 * FMath::Abs(Sine));
}

FSpectrePose SpectrePose::Sample(TConstArrayView<FSpectrePoseKey> Keys, float Phase, const FSpectrePose& From, const FSpectrePose& Rest)
{
	float PreviousAt = 0.f;
	const FSpectrePose* Previous = &From;
	float NextAt = 3.f;
	const FSpectrePose* Next = &Rest;
	for (const FSpectrePoseKey& Key : Keys)
	{
		if (Key.At <= Phase)
		{
			PreviousAt = Key.At;
			Previous = &Key.Pose;
		}
		else
		{
			NextAt = Key.At;
			Next = &Key.Pose;
			break;
		}
	}
	float Alpha = NextAt > PreviousAt ? FMath::Clamp((Phase - PreviousAt) / (NextAt - PreviousAt), 0.f, 1.f) : 1.f;
	// A strike crosses its arc at an even speed. Everything else eases in and out.
	const bool bStriking = PreviousAt >= 1.f && NextAt <= 2.f;
	if (!bStriking)
	{
		Alpha = FMath::SmoothStep(0.f, 1.f, Alpha);
	}
	return FSpectrePose::Lerp(*Previous, *Next, Alpha);
}

FSpectrePose SpectrePose::MeetAt(const FSpectrePose& Guard, const FVector& Contact, float BladeLength, float Strength)
{
	FSpectrePose Result = Guard;
	const FVector Along = Guard.GetBladeDirection();
	// The nearest spot on the blade that is not too close to the hand or the tip.
	const float Distance = FMath::Clamp(static_cast<float>(FVector::DotProduct(Contact - Guard.Grip, Along)), BladeLength * 0.35f, BladeLength * 0.8f);
	FVector Grip = Contact - Along * Distance;
	for (const float Side : { 1.f, -1.f })
	{
		const FVector Shoulder = GetShoulder(Guard, Side);
		if (Side > 0.f || Guard.TwoHanded > 0.5f) { Grip = Shoulder + (Grip - Shoulder).GetClampedToMaxSize(SpectreBody::ArmReach * 0.92); }
	}
	Result.Grip = FMath::Lerp(Guard.Grip, Grip, static_cast<double>(Strength));
	// What the arms cannot reach, the wrists turn towards.
	const FVector Towards = (Contact - Grip).GetSafeNormal();
	if (!Towards.IsNearlyZero()) { Result.Blade = FMath::Lerp(Along, Towards, static_cast<double>(Strength)).GetSafeNormal(); }
	return Result;
}
