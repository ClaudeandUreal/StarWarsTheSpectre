// Star Wars: The Spectre - stand-in bodies made of simple shapes, posed by code.

#pragma once

#include "Combat/SpectreCombatTypes.h"
#include "Components/SceneComponent.h"
#include "CoreMinimal.h"
#include "SpectreFigureComponent.generated.h"

class UStaticMeshComponent;

/** What a body is doing apart from its combat pose. */
struct FSpectreBodyMotion
{
	/** In world space. */
	FVector Velocity = FVector::ZeroVector;
	bool bAirborne = false;
	/** Stands with one foot forward. */
	bool bArmed = false;
	/** In world space, or unset to look ahead. */
	TOptional<FVector> LookAt;
};

/** Skin, hair and how a person is built. Droids have none of it. */
struct FSpectreLook
{
	FLinearColor Skin = FLinearColor(0.42f, 0.24f, 0.15f);
	FLinearColor HairColour = FLinearColor(0.05f, 0.03f, 0.02f);
	/** None, Short, Long, Tied or Hood. */
	FName Hair;
	/** 1 is average. */
	float Breadth = 1.f;
};

/**
 * A jointed figure that needs no assets, so a fresh clone shows readable fights. Arms and legs are solved from where the
 * weapon and the feet are; the poses are the ones the combat rules use.
 */
UCLASS(ClassGroup = "Spectre")
class SPECTRECORE_API USpectreFigureComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	USpectreFigureComponent();

	void Build(ESpectreFigure InFigure, const FLinearColor& Colour, const FSpectreLook& Look = FSpectreLook());
	void Clear();
	bool IsBuilt() const { return !Parts.IsEmpty(); }

	/** Asks the owning character how it stands, after everything that moves it has run. */
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void Animate(const FTransform& Space, const FSpectrePose& Pose, const FSpectreBodyMotion& Motion, float DeltaTime);

	/** The parts fall down one by one, as a droid does. */
	void Shatter(const FVector& Velocity);
	/** Lights up briefly when hit. */
	void Flash() { FlashLeft = 1.f; }

	/** Where somebody could ride, in the world. Only a rancor has such a place. */
	FTransform GetSaddle() const { return Saddle; }

private:
	enum class EPart : uint8
	{
		Pelvis,
		Chest,
		Head,
		EyeLeft,
		EyeRight,
		Neck,
		UpperArmLeft,
		UpperArmRight,
		ForearmLeft,
		ForearmRight,
		HandLeft,
		HandRight,
		ThighLeft,
		ThighRight,
		ShinLeft,
		ShinRight,
		FootLeft,
		FootRight,
		/** A robe, or the plates over a droid's shoulders. */
		Dress,
		ShoulderLeft,
		ShoulderRight,
		Hair,
		/** What hangs down the back. */
		HairBack,
		/** Six legs of a spider droid, each in two pieces. */
		LegFirst,
		LegLast = LegFirst + 11
	};

	struct FPart
	{
		TObjectPtr<UStaticMeshComponent> Mesh;
		/** In centimetres of the reference body. */
		FVector Size = FVector::OneVector;
	};

	void Add(EPart Part, int32 Shape, const FVector& Size, const FLinearColor& Colour, float Metallic, float Roughness, bool bGlows = false);
	/** A part with a shape of its own, in centimetres of the reference body. Beyond a distance along a direction it is horn. */
	void AddSculpted(EPart Part, const TCHAR* Mesh, const FLinearColor& Colour, const FLinearColor& Horn = FLinearColor(0.f, 0.f, 0.f, 1000.f), float Metal = 0.f);
	void AnimateRancor(const FVector& Local, const FSpectreBodyMotion& Motion, float DeltaTime);
	/** Centred on a point, with the body's orientation. */
	void Place(EPart Part, const FVector& Centre, const FQuat& Rotation);
	/** Stretched between two joints. */
	void PlaceBone(EPart Part, const FVector& From, const FVector& To, const FVector& Forward);
	FVector FootTarget(float Side, const FSpectrePose& Pose, const FVector& LocalVelocity, const FSpectreBodyMotion& Motion) const;

	TMap<EPart, FPart> Parts;
	FTransform Saddle;
	/** How far the jaw hangs open, in degrees. */
	float Gape = 4.f;

	UPROPERTY(Transient, DuplicateTransient)
	TArray<TObjectPtr<UStaticMeshComponent>> Meshes;

	ESpectreFigure Figure = ESpectreFigure::Person;
	/** Of the pose being drawn. */
	FTransform CurrentSpace;
	FSpectrePose CurrentPose;
	float StepCycle = 0.f;
	float Breath = 0.f;
	float FlashLeft = 0.f;
	float AirAmount = 0.f;
	float WalkAmount = 0.f;
	float LookYaw = 0.f;
	bool bShattered = false;
	void AnimateSpider(const FVector& Local, float DeltaTime);
	void FadeFlash(float DeltaTime);
};
