// Star Wars: The Spectre - stand-in bodies made of simple shapes, posed by code.

#include "Player/SpectreFigureComponent.h"
#include "Combat/SpectreCombatArt.h"
#include "Combat/SpectreCombatComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Player/SpectreCharacterBase.h"

using namespace SpectreCombatArt;

namespace
{
	constexpr float HipWidth = 10.f;
	constexpr float Thigh = 45.f;
	constexpr float Shin = 45.f;
	constexpr float AnkleHeight = 7.f;

	/** The joint between two bones of fixed length, bent towards Pole. Moves End closer if it is out of reach. */
	FVector SolveJoint(const FVector& Root, FVector& End, float First, float Second, const FVector& Pole)
	{
		FVector Along = End - Root;
		const double Reach = First + Second - 0.5;
		if (Along.Size() > Reach)
		{
			End = Root + Along.GetSafeNormal() * Reach;
			Along = End - Root;
		}
		const double Length = FMath::Max(Along.Size(), 1.0);
		const FVector Direction = Along / Length;
		const double ToElbow = (FMath::Square(First) - FMath::Square(Second) + Length * Length) / (2.0 * Length);
		const double Height = FMath::Sqrt(FMath::Max(FMath::Square(First) - ToElbow * ToElbow, 0.0));
		const FVector Side = (Pole - Direction * FVector::DotProduct(Pole, Direction)).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
		return Root + Direction * ToElbow + Side * Height;
	}

	FQuat Lean(const FSpectrePose& Pose)
	{
		return FQuat(FVector::UpVector, FMath::DegreesToRadians(Pose.Twist)) * FQuat(FVector::RightVector, FMath::DegreesToRadians(Pose.Bend));
	}
}

USpectreFigureComponent::USpectreFigureComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void USpectreFigureComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const ASpectreCharacterBase* Owner = Cast<ASpectreCharacterBase>(GetOwner());
	if (!Owner || !IsBuilt() || bShattered)
	{
		return;
	}
	FTransform Space;
	FSpectrePose Pose;
	FSpectreBodyMotion Motion;
	Owner->DescribeBody(Space, Pose, Motion);
	// Someone nobody sees costs nothing, but has to be where they are: a body left behind would never come into view again.
	const bool bMoved = FVector::DistSquared(Space.GetLocation(), CurrentSpace.GetLocation()) > FMath::Square(30.0) || !Space.GetRotation().Equals(CurrentSpace.GetRotation(), 0.1);
	if (!bMoved && !Owner->WasRecentlyRendered(0.5f))
	{
		return;
	}
	Animate(Space, Pose, Motion, DeltaTime);
}

void USpectreFigureComponent::Add(EPart Part, int32 Shape, const FVector& Size, const FLinearColor& Colour, float Metallic, float Roughness, bool bGlows)
{
	FPart& New = Parts.Add(Part);
	New.Size = Size;
	New.Mesh = AddPart(*this, static_cast<EShape>(Shape), bGlows ? ELook::Core : ELook::Body, Colour);
	New.Mesh->SetUsingAbsoluteLocation(true);
	New.Mesh->SetUsingAbsoluteRotation(true);
	New.Mesh->SetUsingAbsoluteScale(true);
	if (UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(New.Mesh->GetMaterial(0)))
	{
		Material->SetScalarParameterValue(TEXT("Metallic"), Metallic);
		Material->SetScalarParameterValue(TEXT("Roughness"), Roughness);
	}
	Meshes.Add(New.Mesh);
}

void USpectreFigureComponent::AddSculpted(EPart Part, const TCHAR* Mesh, const FLinearColor& Colour, const FLinearColor& Horn, float Metal)
{
	Add(Part, static_cast<int32>(EShape::Sphere), FVector(100.f), Colour, 0.f, 0.8f);
	UStaticMeshComponent* Body = Parts[Part].Mesh;
	if (UStaticMesh* Sculpted = LoadObject<UStaticMesh>(nullptr, Mesh)) { Body->SetStaticMesh(Sculpted); }
	else { Parts[Part].Size = FVector(40.f, 40.f, 60.f); }
	UMaterialInterface* Hide = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Surfaces/M_Hide.M_Hide"), nullptr, LOAD_NoWarn);
	if (UMaterialInstanceDynamic* Look = Hide ? UMaterialInstanceDynamic::Create(Hide, Body) : nullptr)
	{
		Look->SetVectorParameterValue(TEXT("Color"), Colour);
		Look->SetVectorParameterValue(TEXT("Horn"), Horn);
		Look->SetScalarParameterValue(TEXT("Metal"), Metal);
		Body->SetMaterial(0, Look);
	}
}

void USpectreFigureComponent::Clear()
{
	for (UStaticMeshComponent* Mesh : Meshes)
	{
		if (Mesh) { Mesh->DestroyComponent(); }
	}
	Meshes.Reset();
	Parts.Reset();
	bShattered = false;
}

void USpectreFigureComponent::Build(ESpectreFigure InFigure, const FLinearColor& Colour, const FSpectreLook& Look)
{
	Clear();
	Figure = InFigure;
	constexpr int32 Cube = static_cast<int32>(EShape::Cube);
	constexpr int32 Cylinder = static_cast<int32>(EShape::Cylinder);
	constexpr int32 Sphere = static_cast<int32>(EShape::Sphere);
	constexpr int32 Cone = static_cast<int32>(EShape::Cone);
	auto Both = [this](EPart Left, EPart Right, int32 Shape, const FVector& Size, const FLinearColor& PartColour, float Metallic, float Roughness)
	{
		Add(Left, Shape, Size, PartColour, Metallic, Roughness);
		Add(Right, Shape, Size, PartColour, Metallic, Roughness);
	};
	const FLinearColor Dark = Colour * 0.45f;

	switch (Figure)
	{
	case ESpectreFigure::Person:
	{
		const FLinearColor Skin = Look.Skin;
		const float Wide = Look.Breadth;
		const FLinearColor Boots(0.05f, 0.035f, 0.025f);
		Add(EPart::Chest, Cylinder, FVector(24.f, 36.f * Wide, 50.f), Colour, 0.f, 0.85f);
		Add(EPart::Pelvis, Cylinder, FVector(23.f, 31.f * Wide, 20.f), Boots, 0.f, 0.6f);
		Add(EPart::Neck, Cylinder, FVector(10.f, 10.f, 12.f), Skin, 0.f, 0.6f);
		Add(EPart::Head, Sphere, FVector(20.f, 18.f, 25.f), Skin, 0.f, 0.6f);
		Add(EPart::Dress, Cone, FVector(46.f, 50.f, 74.f), Dark, 0.f, 0.9f);
		if (Look.Hair == TEXT("Hood"))
		{
			Add(EPart::Hair, Sphere, FVector(26.f, 25.f, 30.f), Dark, 0.f, 0.95f);
			Add(EPart::HairBack, Cone, FVector(30.f, 34.f, 30.f), Dark, 0.f, 0.95f);
		}
		else if (!Look.Hair.IsNone() && Look.Hair != TEXT("Bald"))
		{
			Add(EPart::Hair, Sphere, FVector(21.f, 20.f, 18.f), Look.HairColour, 0.f, 0.75f);
			if (Look.Hair == TEXT("Long")) { Add(EPart::HairBack, Sphere, FVector(9.f, 19.f, 34.f), Look.HairColour, 0.f, 0.75f); }
			else if (Look.Hair == TEXT("Tied")) { Add(EPart::HairBack, Sphere, FVector(7.f, 7.f, 30.f), Look.HairColour, 0.f, 0.75f); }
		}
		Both(EPart::ShoulderLeft, EPart::ShoulderRight, Sphere, FVector(15.f), Colour, 0.f, 0.85f);
		Both(EPart::UpperArmLeft, EPart::UpperArmRight, Cylinder, FVector(12.f, 12.f, 0.f), Colour, 0.f, 0.85f);
		Both(EPart::ForearmLeft, EPart::ForearmRight, Cylinder, FVector(10.f, 10.f, 0.f), Dark, 0.f, 0.8f);
		Both(EPart::HandLeft, EPart::HandRight, Sphere, FVector(9.f), Skin, 0.f, 0.6f);
		Both(EPart::ThighLeft, EPart::ThighRight, Cylinder, FVector(16.f, 16.f, 0.f), Dark, 0.f, 0.85f);
		Both(EPart::ShinLeft, EPart::ShinRight, Cylinder, FVector(12.f, 12.f, 0.f), Boots, 0.f, 0.5f);
		Both(EPart::FootLeft, EPart::FootRight, Cube, FVector(27.f, 10.f, 9.f), Boots, 0.f, 0.5f);
		break;
	}
	case ESpectreFigure::PirateDroid:
	{
		const FLinearColor Joint(0.03f, 0.03f, 0.035f);
		Add(EPart::Chest, Cube, FVector(20.f, 32.f, 36.f), Colour, 0.85f, 0.5f);
		Add(EPart::Pelvis, Cube, FVector(15.f, 22.f, 13.f), Dark, 0.85f, 0.5f);
		Add(EPart::Neck, Cylinder, FVector(6.f, 6.f, 20.f), Joint, 0.7f, 0.4f);
		Add(EPart::Head, Cube, FVector(25.f, 13.f, 15.f), Colour, 0.85f, 0.45f);
		Add(EPart::EyeLeft, Sphere, FVector(3.4f), FLinearColor(9.f, 2.6f, 0.4f), 0.f, 1.f, true);
		Add(EPart::EyeRight, Sphere, FVector(3.4f), FLinearColor(9.f, 2.6f, 0.4f), 0.f, 1.f, true);
		Both(EPart::ShoulderLeft, EPart::ShoulderRight, Sphere, FVector(11.f), Joint, 0.7f, 0.4f);
		Both(EPart::UpperArmLeft, EPart::UpperArmRight, Cylinder, FVector(6.f, 6.f, 0.f), Dark, 0.85f, 0.45f);
		Both(EPart::ForearmLeft, EPart::ForearmRight, Cylinder, FVector(7.f, 7.f, 0.f), Colour, 0.85f, 0.45f);
		Both(EPart::HandLeft, EPart::HandRight, Cube, FVector(8.f, 6.f, 8.f), Joint, 0.7f, 0.4f);
		Both(EPart::ThighLeft, EPart::ThighRight, Cylinder, FVector(8.f, 8.f, 0.f), Dark, 0.85f, 0.45f);
		Both(EPart::ShinLeft, EPart::ShinRight, Cylinder, FVector(7.f, 7.f, 0.f), Colour, 0.85f, 0.45f);
		Both(EPart::FootLeft, EPart::FootRight, Cube, FVector(27.f, 9.f, 6.f), Joint, 0.7f, 0.4f);
		break;
	}
	case ESpectreFigure::SpiderDroid:
	{
		const FLinearColor Joint(0.03f, 0.03f, 0.035f);
		Add(EPart::Pelvis, Sphere, FVector(62.f, 52.f, 30.f), Colour, 0.85f, 0.4f);
		Add(EPart::Chest, Sphere, FVector(42.f, 38.f, 26.f), Dark, 0.85f, 0.4f);
		Add(EPart::Head, Cube, FVector(18.f, 24.f, 12.f), Joint, 0.7f, 0.4f);
		Add(EPart::EyeLeft, Sphere, FVector(5.f), FLinearColor(9.f, 0.5f, 0.2f), 0.f, 1.f, true);
		Add(EPart::EyeRight, Sphere, FVector(5.f), FLinearColor(9.f, 0.5f, 0.2f), 0.f, 1.f, true);
		Both(EPart::HandLeft, EPart::HandRight, Cone, FVector(7.f, 7.f, 26.f), FLinearColor(0.35f, 0.36f, 0.38f), 0.9f, 0.25f);
		for (int32 Piece = 0; Piece < 12; ++Piece)
		{
			Add(static_cast<EPart>(static_cast<int32>(EPart::LegFirst) + Piece), Cylinder, FVector(Piece % 2 ? 5.f : 7.f, Piece % 2 ? 5.f : 7.f, 0.f), Piece % 2 ? Joint : Dark, 0.85f, 0.45f);
		}
		break;
	}
	case ESpectreFigure::Gundark:
	{
		const FLinearColor Claw(0.5f, 0.44f, 0.34f);
		Add(EPart::Chest, Sphere, FVector(46.f, 66.f, 60.f), Colour, 0.f, 0.9f);
		Add(EPart::Pelvis, Sphere, FVector(36.f, 44.f, 34.f), Dark, 0.f, 0.9f);
		Add(EPart::Head, Sphere, FVector(30.f, 28.f, 26.f), Colour, 0.f, 0.85f);
		// The ears, which are the part that people talk about.
		Add(EPart::Hair, Sphere, FVector(5.f, 74.f, 24.f), Dark, 0.f, 0.9f);
		Add(EPart::HairBack, Cube, FVector(8.f, 18.f, 9.f), Claw, 0.f, 0.5f);
		Add(EPart::EyeLeft, Sphere, FVector(4.f), FLinearColor(7.f, 5.f, 0.6f), 0.f, 1.f, true);
		Add(EPart::EyeRight, Sphere, FVector(4.f), FLinearColor(7.f, 5.f, 0.6f), 0.f, 1.f, true);
		Both(EPart::ShoulderLeft, EPart::ShoulderRight, Sphere, FVector(26.f), Colour, 0.f, 0.9f);
		Both(EPart::UpperArmLeft, EPart::UpperArmRight, Cylinder, FVector(18.f, 18.f, 0.f), Colour, 0.f, 0.9f);
		Both(EPart::ForearmLeft, EPart::ForearmRight, Cylinder, FVector(19.f, 19.f, 0.f), Dark, 0.f, 0.9f);
		Both(EPart::HandLeft, EPart::HandRight, Sphere, FVector(24.f, 20.f, 18.f), Claw, 0.f, 0.7f);
		Both(EPart::ThighLeft, EPart::ThighRight, Cylinder, FVector(22.f, 22.f, 0.f), Dark, 0.f, 0.9f);
		Both(EPart::ShinLeft, EPart::ShinRight, Cylinder, FVector(16.f, 16.f, 0.f), Colour, 0.f, 0.9f);
		Both(EPart::FootLeft, EPart::FootRight, Cube, FVector(32.f, 18.f, 9.f), Claw, 0.f, 0.7f);
		// The second pair of arms: upper arm, forearm and hand on each side.
		for (int32 Piece = 0; Piece < 6; ++Piece)
		{
			const bool bHand = Piece % 3 == 2;
			Add(static_cast<EPart>(static_cast<int32>(EPart::LegFirst) + Piece), bHand ? Sphere : Cylinder, bHand ? FVector(16.f, 13.f, 12.f) : FVector(12.f, 12.f, 0.f), bHand ? Claw : Dark, 0.f, 0.9f);
		}
		break;
	}
	case ESpectreFigure::Rancor:
	{
		AddSculpted(EPart::Chest, TEXT("/Game/Kit/SM_RancorTorso.SM_RancorTorso"), Colour);
		AddSculpted(EPart::Head, TEXT("/Game/Kit/SM_RancorSkull.SM_RancorSkull"), Colour, FLinearColor(0.f, 0.f, -1.f, 5.6f));
		AddSculpted(EPart::Neck, TEXT("/Game/Kit/SM_RancorJaw.SM_RancorJaw"), Colour, FLinearColor(0.f, 0.f, 1.f, 1.8f));
		for (const auto& Piece : { TTuple<EPart, EPart, const TCHAR*, FLinearColor>(EPart::UpperArmLeft, EPart::UpperArmRight, TEXT("/Game/Kit/SM_RancorUpperArm.SM_RancorUpperArm"), FLinearColor(0.f, 0.f, 0.f, 1000.f)),
			TTuple<EPart, EPart, const TCHAR*, FLinearColor>(EPart::ForearmLeft, EPart::ForearmRight, TEXT("/Game/Kit/SM_RancorForearm.SM_RancorForearm"), FLinearColor(-1.f, 0.f, 0.f, 15.f)),
			TTuple<EPart, EPart, const TCHAR*, FLinearColor>(EPart::HandLeft, EPart::HandRight, TEXT("/Game/Kit/SM_RancorHand.SM_RancorHand"), FLinearColor(1.f, 0.f, 0.f, 34.f)),
			TTuple<EPart, EPart, const TCHAR*, FLinearColor>(EPart::ThighLeft, EPart::ThighRight, TEXT("/Game/Kit/SM_RancorHaunch.SM_RancorHaunch"), FLinearColor(0.f, 0.f, 0.f, 1000.f)),
			TTuple<EPart, EPart, const TCHAR*, FLinearColor>(EPart::ShinLeft, EPart::ShinRight, TEXT("/Game/Kit/SM_RancorShank.SM_RancorShank"), FLinearColor(0.f, 0.f, 0.f, 1000.f)),
			TTuple<EPart, EPart, const TCHAR*, FLinearColor>(EPart::FootLeft, EPart::FootRight, TEXT("/Game/Kit/SM_RancorFoot.SM_RancorFoot"), FLinearColor(1.f, 0.f, 0.f, 26.f)) })
		{
			AddSculpted(Piece.Get<0>(), Piece.Get<2>(), Colour, Piece.Get<3>());
			AddSculpted(Piece.Get<1>(), Piece.Get<2>(), Colour, Piece.Get<3>());
		}
		AddSculpted(EPart::Dress, TEXT("/Game/Kit/SM_RancorSaddle.SM_RancorSaddle"), FLinearColor(0.34f, 0.25f, 0.13f), FLinearColor(0.f, 0.f, 0.f, 1000.f), 1.f);
		Add(EPart::EyeLeft, Sphere, FVector(2.6f), FLinearColor(5.f, 2.6f, 0.4f), 0.f, 1.f, true);
		Add(EPart::EyeRight, Sphere, FVector(2.6f), FLinearColor(5.f, 2.6f, 0.4f), 0.f, 1.f, true);
		// The box behind the pulpit that drives the harness.
		Add(EPart::HairBack, Cube, FVector(1.f, 11.f, 3.f), FLinearColor(9.f, 0.7f, 0.2f), 0.f, 1.f, true);
		break;
	}
	case ESpectreFigure::BodyguardDroid:
	{
		const FLinearColor Joint(0.09f, 0.09f, 0.1f);
		const FLinearColor Trim(0.3f, 0.24f, 0.13f);
		Add(EPart::Chest, Cube, FVector(24.f, 40.f, 40.f), Colour, 0.9f, 0.32f);
		Add(EPart::Pelvis, Cube, FVector(17.f, 24.f, 15.f), Joint, 0.9f, 0.35f);
		Add(EPart::Neck, Cylinder, FVector(8.f, 8.f, 16.f), Joint, 0.9f, 0.35f);
		Add(EPart::Head, Cylinder, FVector(17.f, 15.f, 24.f), Colour, 0.9f, 0.3f);
		Add(EPart::EyeLeft, Cube, FVector(2.f, 11.f, 2.2f), FLinearColor(5.f, 0.5f, 9.f), 0.f, 1.f, true);
		// A half-cape down the back.
		Add(EPart::Dress, Cube, FVector(3.f, 44.f, 92.f), FLinearColor(0.1f, 0.012f, 0.02f), 0.f, 0.95f);
		Both(EPart::ShoulderLeft, EPart::ShoulderRight, Cube, FVector(20.f, 15.f, 12.f), Trim, 0.9f, 0.35f);
		Both(EPart::UpperArmLeft, EPart::UpperArmRight, Cylinder, FVector(9.f, 9.f, 0.f), Joint, 0.9f, 0.35f);
		Both(EPart::ForearmLeft, EPart::ForearmRight, Cylinder, FVector(11.f, 11.f, 0.f), Colour, 0.9f, 0.3f);
		Both(EPart::HandLeft, EPart::HandRight, Cube, FVector(10.f, 8.f, 10.f), Joint, 0.9f, 0.35f);
		Both(EPart::ThighLeft, EPart::ThighRight, Cylinder, FVector(12.f, 12.f, 0.f), Colour, 0.9f, 0.3f);
		Both(EPart::ShinLeft, EPart::ShinRight, Cylinder, FVector(9.f, 9.f, 0.f), Joint, 0.9f, 0.35f);
		Both(EPart::FootLeft, EPart::FootRight, Cube, FVector(26.f, 11.f, 7.f), Trim, 0.9f, 0.35f);
		break;
	}
	}
}

void USpectreFigureComponent::Place(EPart Part, const FVector& Centre, const FQuat& Rotation)
{
	const FPart* Found = Parts.Find(Part);
	if (!Found)
	{
		return;
	}
	const FQuat Tilted = FQuat(FVector::RightVector, FMath::DegreesToRadians(CurrentPose.Tilt)) * Rotation;
	Found->Mesh->SetWorldTransform(FTransform(CurrentSpace.GetRotation() * Tilted, USpectreCombatComponent::ToWorld(CurrentSpace, CurrentPose, Centre), Found->Size / 100.0 * CurrentSpace.GetScale3D()));
}

void USpectreFigureComponent::PlaceBone(EPart Part, const FVector& From, const FVector& To, const FVector& Forward)
{
	FPart* Found = Parts.Find(Part);
	if (!Found)
	{
		return;
	}
	Found->Size.Z = FVector::Dist(From, To);
	Place(Part, (From + To) * 0.5, FRotationMatrix::MakeFromZX(To - From, Forward).ToQuat());
}

FVector USpectreFigureComponent::FootTarget(float Side, const FSpectrePose& Pose, const FVector& LocalVelocity, const FSpectreBodyMotion& Motion) const
{
	const float Wide = Motion.bArmed ? 13.f + 6.f * Pose.Crouch : 10.f;
	const float Ahead = Motion.bArmed ? -Side * (17.f + 9.f * Pose.Crouch) : 0.f;
	const FVector Standing(Ahead, Side * Wide, SpectreBody::FeetZ + AnkleHeight);

	// Half of the cycle a foot stays on the ground and travels backwards under the body, the other half it swings forward.
	const float Speed = LocalVelocity.Size2D();
	const float Stride = FMath::Clamp(34.f + Speed * 0.12f, 34.f, 118.f);
	const float Phase = FMath::Frac(StepCycle + (Side > 0.f ? 0.5f : 0.f));
	const bool bSwinging = Phase >= 0.5f;
	const float Along = bSwinging ? FMath::Lerp(-0.5f, 0.5f, FMath::SmoothStep(0.f, 1.f, (Phase - 0.5f) * 2.f)) : 0.5f - Phase * 2.f;
	const float Lift = bSwinging ? FMath::Sin((Phase - 0.5f) * UE_TWO_PI) * FMath::Clamp(9.f + Speed * 0.035f, 9.f, 34.f) : 0.f;
	const FVector Walking = FVector(0.f, Side * 9.f, SpectreBody::FeetZ + AnkleHeight + Lift) + LocalVelocity.GetSafeNormal2D() * Stride * Along;

	const FVector Hanging(Side > 0.f ? -22.f : 14.f, Side * 11.f, SpectreBody::FeetZ + (Side > 0.f ? 34.f : 22.f));
	return FMath::Lerp(FMath::Lerp(Standing, Walking, WalkAmount), Hanging, AirAmount);
}

void USpectreFigureComponent::Animate(const FTransform& Space, const FSpectrePose& Pose, const FSpectreBodyMotion& Motion, float DeltaTime)
{
	if (bShattered || Parts.IsEmpty())
	{
		return;
	}
	CurrentSpace = Space;
	CurrentPose = Pose;
	const FVector Local = Space.InverseTransformVector(Motion.Velocity);
	const float Speed = Local.Size2D();
	const float Stride = FMath::Clamp(34.f + Speed * 0.12f, 34.f, 118.f);
	StepCycle = FMath::Frac(StepCycle + Speed / (2.f * Stride) * DeltaTime);
	Breath += DeltaTime;
	WalkAmount = FMath::FInterpTo(WalkAmount, FMath::Clamp(Speed / 90.f, 0.f, 1.f), DeltaTime, 12.f);
	AirAmount = FMath::FInterpTo(AirAmount, Motion.bAirborne ? 1.f : 0.f, DeltaTime, 12.f);

	// Running leans the body and bobs it twice per cycle; standing breathes.
	FSpectrePose Body = Pose;
	Body.Bend += FMath::Clamp(static_cast<float>(Local.X) * 0.016f, -5.f, 12.f) * WalkAmount;
	const float Bob = FMath::Sin(StepCycle * 2.f * UE_TWO_PI) * 2.2f * WalkAmount + FMath::Sin(Breath * 1.7f) * 0.5f * (1.f - WalkAmount);
	const FVector Bobbing(0.f, 0.f, Bob);
	const bool bLying = FMath::Abs(Pose.Tilt) > 30.f;
	if (Figure == ESpectreFigure::SpiderDroid)
	{
		AnimateSpider(Local, DeltaTime);
		return;
	}
	if (Figure == ESpectreFigure::Rancor)
	{
		AnimateRancor(Local, Motion, DeltaTime);
		return;
	}

	const FQuat Upper = Lean(Body);
	const FQuat Hips(FVector::UpVector, FMath::DegreesToRadians(Body.Twist * 0.35f));
	const FVector Pelvis = SpectrePose::GetPelvis(Body) + Bobbing;
	FVector Chest = SpectrePose::GetChest(Body) + Bobbing;

	// Arms. A relaxed arm swings against the leg on its side.
	const bool bRelaxed = !Motion.bArmed && !bLying;
	const float Swing = FMath::Sin(StepCycle * UE_TWO_PI) * FMath::Clamp(Speed * 0.055f, 0.f, 26.f) * WalkAmount;
	FVector RightHand = Pose.Grip + Bobbing;
	FVector LeftHand = FMath::Lerp(Pose.OffHand, Pose.Grip - Pose.GetBladeDirection() * 11.0, FMath::Clamp(Pose.TwoHanded, 0.f, 1.f)) + Bobbing;
	if (bRelaxed)
	{
		RightHand += FVector(Swing, 0.f, FMath::Abs(Swing) * 0.35f);
		LeftHand += FVector(-Swing, 0.f, FMath::Abs(Swing) * 0.35f);
	}
	// The shoulders follow a weapon that is almost out of reach instead of letting go of it.
	const FVector ShoulderOffset = SpectrePose::GetShoulder(Body, 1.f) + Bobbing - Chest;
	const FVector ToGrip = RightHand - (Chest + ShoulderOffset);
	Chest += ToGrip.GetSafeNormal() * FMath::Clamp(ToGrip.Size() - (SpectreBody::UpperArm + SpectreBody::Forearm), 0.0, 9.0);
	const FVector RightShoulder = Chest + ShoulderOffset;
	const FVector LeftShoulder = Chest - ShoulderOffset;
	const FVector RightElbow = SolveJoint(RightShoulder, RightHand, SpectreBody::UpperArm, SpectreBody::Forearm, Upper.RotateVector(FVector(-0.5f, 0.75f, -0.75f)));
	const FVector LeftElbow = SolveJoint(LeftShoulder, LeftHand, SpectreBody::UpperArm, SpectreBody::Forearm, Upper.RotateVector(FVector(-0.5f, -0.75f, -0.75f)));

	const FVector Up = Upper.GetUpVector();
	const FVector Forward = Upper.GetForwardVector();
	const float ChestHeight = Parts[EPart::Chest].Size.Z;
	Place(EPart::Chest, Chest - Up * (ChestHeight * 0.5f - 7.f), Upper);
	Place(EPart::Pelvis, Pelvis + FVector(0.f, 0.f, 1.f), Hips);
	PlaceBone(EPart::UpperArmRight, RightShoulder, RightElbow, Forward);
	PlaceBone(EPart::UpperArmLeft, LeftShoulder, LeftElbow, Forward);
	PlaceBone(EPart::ForearmRight, RightElbow, RightHand, Forward);
	PlaceBone(EPart::ForearmLeft, LeftElbow, LeftHand, Forward);
	const bool bPlates = Figure == ESpectreFigure::BodyguardDroid;
	Place(EPart::ShoulderRight, RightShoulder + (bPlates ? Up * 6.0 : FVector::ZeroVector), Upper);
	Place(EPart::ShoulderLeft, LeftShoulder + (bPlates ? Up * 6.0 : FVector::ZeroVector), Upper);
	Place(EPart::HandRight, RightHand, FRotationMatrix::MakeFromX(RightHand - RightElbow).ToQuat());
	Place(EPart::HandLeft, LeftHand, FRotationMatrix::MakeFromX(LeftHand - LeftElbow).ToQuat());

	// Head: steady while the shoulders turn, and following what matters.
	float WantedYaw = Body.Twist * 0.3f;
	if (Motion.LookAt.IsSet() && !bLying)
	{
		const FVector Look = Space.InverseTransformPosition(Motion.LookAt.GetValue());
		WantedYaw = FMath::RadiansToDegrees(FMath::Atan2(Look.Y, Look.X));
		WantedYaw = FMath::Abs(WantedYaw) > 110.f ? 0.f : FMath::Clamp(WantedYaw, -70.f, 70.f);
	}
	LookYaw = FMath::FInterpTo(LookYaw, WantedYaw, DeltaTime, 9.f);
	const FQuat Gaze(FRotator(-FMath::Clamp(Body.Bend * 0.35f, -20.f, 20.f), LookYaw, 0.f));
	const FVector Skull = Chest + Up * 14.0 + FVector(0.f, 0.f, 13.f) + Gaze.GetForwardVector() * 2.0;
	PlaceBone(EPart::Neck, Chest, Skull, Forward);
	Place(EPart::Head, Skull, Gaze);
	const bool bHood = Parts.Contains(EPart::Hair) && Parts[EPart::Hair].Size.X > 24.0;
	Place(EPart::Hair, Skull + Gaze.RotateVector(bHood ? FVector(-5.f, 0.f, 2.f) : FVector(-2.6f, 0.f, 5.5f)), Gaze);
	Place(EPart::HairBack, Skull + Gaze.RotateVector(bHood ? FVector(-6.f, 0.f, -13.f) : FVector(-10.f, 0.f, -9.f)), Gaze);
	if (Figure == ESpectreFigure::BodyguardDroid)
	{
		Place(EPart::EyeLeft, Skull + Gaze.RotateVector(FVector(8.2f, 0.f, 3.f)), Gaze);
	}
	else
	{
		Place(EPart::EyeLeft, Skull + Gaze.RotateVector(FVector(12.2f, -3.6f, 2.f)), Gaze);
		Place(EPart::EyeRight, Skull + Gaze.RotateVector(FVector(12.2f, 3.6f, 2.f)), Gaze);
	}

	// Legs.
	const FVector RightHip = Pelvis + Hips.RotateVector(FVector(0.f, HipWidth, -4.f));
	const FVector LeftHip = Pelvis + Hips.RotateVector(FVector(0.f, -HipWidth, -4.f));
	FVector RightFoot = bLying ? FVector(-6.f, 14.f, SpectreBody::FeetZ + AnkleHeight) : FootTarget(1.f, Pose, Local, Motion);
	FVector LeftFoot = bLying ? FVector(6.f, -14.f, SpectreBody::FeetZ + AnkleHeight) : FootTarget(-1.f, Pose, Local, Motion);
	const FVector RightKnee = SolveJoint(RightHip, RightFoot, Thigh, Shin, FVector(1.f, 0.22f, 0.f));
	const FVector LeftKnee = SolveJoint(LeftHip, LeftFoot, Thigh, Shin, FVector(1.f, -0.22f, 0.f));
	PlaceBone(EPart::ThighRight, RightHip, RightKnee, FVector::ForwardVector);
	PlaceBone(EPart::ThighLeft, LeftHip, LeftKnee, FVector::ForwardVector);
	PlaceBone(EPart::ShinRight, RightKnee, RightFoot, FVector::ForwardVector);
	PlaceBone(EPart::ShinLeft, LeftKnee, LeftFoot, FVector::ForwardVector);
	Place(EPart::FootRight, RightFoot + FVector(6.f, 0.f, -2.f), FQuat(FVector::UpVector, 0.18f));
	Place(EPart::FootLeft, LeftFoot + FVector(6.f, 0.f, -2.f), FQuat(FVector::UpVector, -0.18f));

	if (Figure == ESpectreFigure::Gundark)
	{
		Place(EPart::Hair, Skull + Gaze.RotateVector(FVector(-4.f, 0.f, 8.f)), Gaze);
		Place(EPart::HairBack, Skull + Gaze.RotateVector(FVector(12.f, 0.f, -9.f)), Gaze);
		// The lower hands do what the upper ones do, a little later and closer to the body.
		for (int32 Index = 0; Index < 2; ++Index)
		{
			const float Side = Index ? 1.f : -1.f;
			const FVector Joint = Chest + Upper.RotateVector(FVector(6.f, Side * 24.f, -30.f));
			FVector Hand = FMath::Lerp(Joint + Upper.RotateVector(FVector(26.f, Side * 10.f, -14.f)), (Index ? RightHand : LeftHand) - FVector(0.f, 0.f, 26.f), 0.55f);
			const FVector Elbow = SolveJoint(Joint, Hand, 24.f, 24.f, Upper.RotateVector(FVector(-0.4f, Side, -0.5f)));
			const int32 First = static_cast<int32>(EPart::LegFirst) + Index * 3;
			PlaceBone(static_cast<EPart>(First), Joint, Elbow, Forward);
			PlaceBone(static_cast<EPart>(First + 1), Elbow, Hand, Forward);
			Place(static_cast<EPart>(First + 2), Hand, FRotationMatrix::MakeFromX(Hand - Elbow).ToQuat());
		}
	}
	else if (Figure == ESpectreFigure::Person)
	{
		// The robe hangs from the belt between the knees.
		const FVector Hem = (RightKnee + LeftKnee) * 0.5 - FVector(0.f, 0.f, 8.f);
		PlaceBone(EPart::Dress, Hem, Pelvis + FVector(0.f, 0.f, 26.f), FVector::ForwardVector);
	}
	else if (Figure == ESpectreFigure::BodyguardDroid)
	{
		const FVector Top = Chest - Forward * 15.0 + Up * 4.0;
		Place(EPart::Dress, Top + FVector(-8.0 - FMath::Clamp(Local.X * 0.05, -4.0, 22.0), 0.0, -44.0), Upper * FQuat(FVector::RightVector, 0.14f + FMath::Clamp(static_cast<float>(Local.X) * 0.0007f, 0.f, 0.5f)));
	}

	FadeFlash(DeltaTime);
}

void USpectreFigureComponent::AnimateSpider(const FVector& Local, float DeltaTime)
{
	// The claws are where the pose has the hands; the body rears up with them and crouches before it leaps.
	const FQuat Tilted(FVector::RightVector, FMath::DegreesToRadians(-CurrentPose.Bend * 0.5f - 6.f));
	const float Height = SpectreBody::FeetZ + 48.f - 16.f * CurrentPose.Crouch + FMath::Sin(Breath * 2.1f) * 1.2f;
	const FVector Middle(-8.f, 0.f, Height);
	Place(EPart::Pelvis, Middle, Tilted);
	const FVector Front = Middle + Tilted.RotateVector(FVector(36.f, 0.f, 4.f));
	Place(EPart::Chest, Front, Tilted);
	const FVector Face = Front + Tilted.RotateVector(FVector(22.f, 0.f, 2.f));
	Place(EPart::Head, Face, Tilted);
	Place(EPart::EyeLeft, Face + Tilted.RotateVector(FVector(9.f, -6.f, 3.f)), Tilted);
	Place(EPart::EyeRight, Face + Tilted.RotateVector(FVector(9.f, 6.f, 3.f)), Tilted);
	const FVector Blade = CurrentPose.GetBladeDirection();
	Place(EPart::HandRight, CurrentPose.Grip + Blade * 10.0, FRotationMatrix::MakeFromZX(Blade, FVector::UpVector).ToQuat());
	Place(EPart::HandLeft, CurrentPose.OffHand + FVector(10.f, 0.f, 0.f), FRotationMatrix::MakeFromZX(FVector(1.f, 0.f, 0.1f), FVector::UpVector).ToQuat());
	const FVector Step = Local.GetSafeNormal2D();
	for (int32 Leg = 0; Leg < 6; ++Leg)
	{
		const float Side = Leg % 2 ? 1.f : -1.f;
		const float Along = 30.f - 32.f * (Leg / 2);
		// Three legs stand while the other three step.
		const float Phase = FMath::Frac(StepCycle * 2.f + ((Leg + Leg / 2) % 2 ? 0.5f : 0.f));
		const float Swing = FMath::Sin(Phase * UE_TWO_PI) * 22.f * WalkAmount;
		const float Lift = FMath::Max(FMath::Cos(Phase * UE_TWO_PI), 0.f) * 16.f * WalkAmount;
		const FVector Hip = Middle + FVector(Along * 0.5f, Side * 20.f, 0.f);
		FVector Foot(Along * 1.5f + Step.X * Swing, Side * 72.f + Step.Y * Swing, SpectreBody::FeetZ + Lift + 3.f + 24.f * AirAmount);
		const FVector Knee = SolveJoint(Hip, Foot, 46.f, 58.f, FVector(0.f, Side * 0.4f, 1.f));
		PlaceBone(static_cast<EPart>(static_cast<int32>(EPart::LegFirst) + Leg * 2), Hip, Knee, FVector::ForwardVector);
		PlaceBone(static_cast<EPart>(static_cast<int32>(EPart::LegFirst) + Leg * 2 + 1), Knee, Foot, FVector::ForwardVector);
	}
	FadeFlash(DeltaTime);
}

void USpectreFigureComponent::AnimateRancor(const FVector& Local, const FSpectreBodyMotion& Motion, float DeltaTime)
{
	// Everything hangs from the shoulders: the hands lead, and the rest of the animal follows them.
	const float Speed = Local.Size2D();
	const float Tread = FMath::Sin(StepCycle * UE_TWO_PI) * WalkAmount;
	const float Bob = FMath::Abs(FMath::Cos(StepCycle * UE_TWO_PI)) * 3.f * WalkAmount + FMath::Sin(Breath * 1.3f) * 1.1f;
	const FQuat Trunk = FQuat(FVector::UpVector, FMath::DegreesToRadians(CurrentPose.Twist * 0.55f)) * FQuat(FVector::RightVector, FMath::DegreesToRadians(CurrentPose.Bend * 0.6f - 4.f)) * FQuat(FVector::ForwardVector, Tread * 0.05f);
	const FVector Hips(-14.f, 0.f, SpectreBody::FeetZ + 62.f - 24.f * CurrentPose.Crouch + Bob);
	auto OnTrunk = [&](double X, double Y, double Z) { return Hips + Trunk.RotateVector(FVector(X, Y, Z)); };
	Place(EPart::Chest, Hips, Trunk);

	float WantedYaw = CurrentPose.Twist * 0.2f;
	if (Motion.LookAt.IsSet())
	{
		const FVector Look = CurrentSpace.InverseTransformPosition(Motion.LookAt.GetValue());
		WantedYaw = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Look.Y, Look.X)), -50.f, 50.f);
	}
	LookYaw = FMath::FInterpTo(LookYaw, WantedYaw, DeltaTime, 4.f);
	// It roars when it raises its hands, and pants in between.
	const float Raised = FMath::Clamp((FMath::Max(CurrentPose.Grip.Z, CurrentPose.OffHand.Z) - 20.f) / 50.f, 0.f, 1.f);
	Gape = FMath::FInterpTo(Gape, 7.f + 4.f * FMath::Sin(Breath * 2.6f) + 34.f * Raised, DeltaTime, 7.f);
	const FQuat Gaze(FRotator(-6.f + 14.f * Raised, LookYaw + CurrentPose.Twist * 0.3f, Tread * 3.f));
	const FVector Neck = OnTrunk(50.f, 0.f, 50.f);
	const FVector Skull = Neck + Gaze.RotateVector(FVector(8.f, 0.f, 3.f));
	Place(EPart::Head, Skull, Gaze);
	const FQuat Hinge = Gaze * FQuat(FVector::RightVector, FMath::DegreesToRadians(Gape));
	Place(EPart::Neck, Skull + Gaze.RotateVector(FVector(3.f, 0.f, -8.f)), Hinge);
	for (const float Side : { -1.f, 1.f }) { Place(Side < 0.f ? EPart::EyeLeft : EPart::EyeRight, Skull + Gaze.RotateVector(FVector(20.f, 10.4f * Side, 7.5f)), Gaze); }

	for (const float Side : { -1.f, 1.f })
	{
		const bool bRight = Side > 0.f;
		const FVector Shoulder = OnTrunk(24.f, 47.f * Side, 52.f);
		// Knuckles swing along with the opposite foot while it walks.
		FVector Hand = (bRight ? CurrentPose.Grip : CurrentPose.OffHand) * FVector(1.15f, 1.2f, 1.f) + FVector(-Side * Tread * 20.f, 0.f, FMath::Max(Side * Tread, 0.f) * 8.f);
		const FVector Elbow = SolveJoint(Shoulder, Hand, 52.f, 56.f, FVector(-0.7f, Side * 0.9f, 0.25f));
		const FVector Out = FVector(0.f, Side, 0.f);
		PlaceBone(bRight ? EPart::UpperArmRight : EPart::UpperArmLeft, Shoulder, Elbow, FVector::ForwardVector);
		PlaceBone(bRight ? EPart::ForearmRight : EPart::ForearmLeft, Elbow, Hand, FVector::ForwardVector);
		const FVector Reach = ((Hand - Elbow).GetSafeNormal() + FVector(0.45f, 0.f, -0.1f)).GetSafeNormal();
		Place(bRight ? EPart::HandRight : EPart::HandLeft, Hand, FRotationMatrix::MakeFromXY(Reach, Out * Side).ToQuat());

		const FVector Hip = OnTrunk(-2.f, 21.f * Side, -6.f);
		const float Phase = FMath::Frac(StepCycle + (bRight ? 0.5f : 0.f));
		const float Stride = FMath::Clamp(18.f + Speed * 0.05f, 18.f, 46.f) * WalkAmount;
		const float Along = Phase >= 0.5f ? FMath::Lerp(-0.5f, 0.5f, FMath::SmoothStep(0.f, 1.f, (Phase - 0.5f) * 2.f)) : 0.5f - Phase * 2.f;
		const float Lift = Phase >= 0.5f ? FMath::Sin((Phase - 0.5f) * UE_TWO_PI) * 11.f * WalkAmount : 0.f;
		FVector Ankle = FVector(-10.f, 27.f * Side, SpectreBody::FeetZ + 8.f + Lift) + Local.GetSafeNormal2D() * Stride * Along;
		const FVector Knee = SolveJoint(Hip, Ankle, 32.f, 32.f, FVector(1.f, Side * 0.5f, 0.f));
		PlaceBone(bRight ? EPart::ThighRight : EPart::ThighLeft, Hip, Knee, FVector::ForwardVector);
		PlaceBone(bRight ? EPart::ShinRight : EPart::ShinLeft, Knee, Ankle, FVector::ForwardVector);
		Place(bRight ? EPart::FootRight : EPart::FootLeft, Ankle, FQuat(FVector::UpVector, Side * 0.2f));
	}

	const FVector Seat = OnTrunk(-2.f, 0.f, 80.f);
	const FQuat Level = Trunk * FQuat(FVector::RightVector, FMath::DegreesToRadians(-CurrentPose.Bend * 0.4f));
	Place(EPart::Dress, Seat, Level);
	Place(EPart::HairBack, Seat + Level.RotateVector(FVector(-25.8f, 0.f, 4.f)), Level);
	const FQuat Tilted = FQuat(FVector::RightVector, FMath::DegreesToRadians(CurrentPose.Tilt)) * Level;
	Saddle = FTransform(CurrentSpace.GetRotation() * Tilted, USpectreCombatComponent::ToWorld(CurrentSpace, CurrentPose, Seat + Level.RotateVector(FVector(-1.f, 0.f, 1.5f))));
	FadeFlash(DeltaTime);
}

void USpectreFigureComponent::FadeFlash(float DeltaTime)
{
	if (FlashLeft > 0.f)
	{
		FlashLeft = FMath::Max(FlashLeft - DeltaTime * 7.f, 0.f);
		for (const auto& Entry : Parts)
		{
			if (UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Entry.Value.Mesh->GetMaterial(0))) { Material->SetScalarParameterValue(TEXT("Flash"), FlashLeft); }
		}
	}
}

void USpectreFigureComponent::Shatter(const FVector& Velocity)
{
	if (bShattered)
	{
		return;
	}
	bShattered = true;
	if (Figure == ESpectreFigure::Rancor)
	{
		// An animal does not come apart. It is lowered to the ground by its own weight; see Tick.
		bShattered = false;
		return;
	}
	for (const auto& Entry : Parts)
	{
		UStaticMeshComponent* Mesh = Entry.Value.Mesh;
		if (Entry.Key == EPart::Dress || Entry.Key == EPart::Neck || Entry.Key == EPart::EyeLeft || Entry.Key == EPart::EyeRight)
		{
			Mesh->SetVisibility(false);
			continue;
		}
		// Scrap falls on the floor and gets in nobody's way.
		Mesh->SetCollisionObjectType(ECC_PhysicsBody);
		Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
		Mesh->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Mesh->SetSimulatePhysics(true);
		Mesh->SetLinearDamping(0.4f);
		Mesh->SetAngularDamping(1.2f);
		Mesh->SetPhysicsLinearVelocity(Velocity * FMath::FRandRange(0.35f, 0.8f) + FMath::VRand() * 130.0 + FVector(0.f, 0.f, 140.f));
		Mesh->SetPhysicsAngularVelocityInDegrees(FMath::VRand() * 360.0);
	}
}
