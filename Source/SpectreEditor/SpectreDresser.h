// Star Wars: The Spectre - turns a level of plain boxes into a place: architecture, furniture, lamps, haze and grading.

#pragma once

#include "CoreMinimal.h"
#include "SpectreMeshKit.h"
#include "SpectreSurfaces.h"

class AStaticMeshActor;
class UPointLightComponent;
class UPostProcessComponent;
class USceneComponent;
class UStaticMesh;
class UWorld;
struct FPostProcessSettings;

namespace SpectreDresser
{
	using SpectreSurfaces::ETheme;
	using SpectreSurfaces::FTheme;

	/** A box as the level builder placed it. It keeps its collision; what is seen of it may be replaced. */
	struct FPiece
	{
		AStaticMeshActor* Actor = nullptr;
		FString Label;
		FBox Bounds;
		UMaterialInterface* Material = nullptr;
		bool bRound = false;
	};

	struct FLampSpot
	{
		UPointLightComponent* Light = nullptr;
		FVector Location;
		/** Goes on and off with the story. */
		bool bSwitched = false;
	};

	/** What the level builder writes down while it works. */
	struct FNotes
	{
		TArray<FPiece> Pieces;
		TArray<FLampSpot> Lamps;
		bool bOutdoors = false;
	};

	/** One modelled part, placed in the level or on something that moves. */
	struct FPart
	{
		UStaticMesh* Mesh = nullptr;
		UMaterialInterface* Material = nullptr;
		FTransform Place;
		bool bShadow = true;
	};

	/** A corner to build from: X along, Y towards the room, Z up. */
	struct FFrame
	{
		FTransform Place;
		static FFrame Facing(const FVector& Corner, const FVector& Out);
		/** At a corner of a box, from which everything lies at positive numbers and X runs along its long side. */
		static FFrame Inside(const FBox& Bounds, FVector& OutSize);
	};

	/** Collects parts. Everything is measured in the frame it is given. */
	class FBench
	{
	public:
		TArray<FPart> Parts;
		const SpectreSurfaces::FTheme& Theme;

		explicit FBench(const SpectreSurfaces::FTheme& InTheme) : Theme(InTheme) {}

		void Box(const FFrame& Frame, const FVector& Min, const FVector& Max, UMaterialInterface* Material, float Pitch = 0.f, bool bShadow = true);
		void Drum(const FFrame& Frame, const FVector& Foot, float Radius, float Height, UMaterialInterface* Material, bool bShadow = true);
		/** Lying along X. */
		void Bar(const FFrame& Frame, const FVector& From, float Length, float Radius, UMaterialInterface* Material);
		void Shape(const FFrame& Frame, SpectreMeshKit::EShape Shape, const FVector& At, const FVector& Scale, UMaterialInterface* Material, float Yaw = 0.f, bool bShadow = true);

		/** Furniture that fills a box: Size is along, across and up. Returns false if the label means nothing to it. */
		bool Furnish(const FString& Label, const FFrame& Frame, const FVector& Size, UMaterialInterface* Material, FRandomStream& Random);
		/** The same for something that was a cylinder. */
		void FurnishRound(const FString& Label, const FVector& Centre, float Radius, float Height, UMaterialInterface* Material);
		void Crates(const FFrame& Frame, const FVector& Size, UMaterialInterface* Material, FRandomStream& Random);
		void Shelf(const FFrame& Frame, const FVector& Size, UMaterialInterface* Material, FRandomStream& Random);
		void Cabinet(const FFrame& Frame, const FVector& Size, UMaterialInterface* Material);
		void Desk(const FFrame& Frame, const FVector& Size, UMaterialInterface* Material);
		void Table(const FFrame& Frame, const FVector& Size, UMaterialInterface* Material);
		void Seat(const FFrame& Frame, const FVector& Size, UMaterialInterface* Material, bool bBack);
		void Bed(const FFrame& Frame, const FVector& Size);
		void Console(const FFrame& Frame, const FVector& Size);
		void Plain(const FFrame& Frame, const FVector& Size, UMaterialInterface* Material);
		void DoorLeaf(const FFrame& Frame, const FVector& Size);
	};

	/** Hangs parts on a component, so that they move and hide with it. */
	void Attach(AActor& Owner, USceneComponent& Parent, const TArray<FPart>& Parts, bool bMovable);

	/** The camera and the grade of a place. Darkest and Brightest limit how far the eye adapts. */
	void Grade(FPostProcessSettings& Settings, const SpectreSurfaces::FTheme& Theme, float Darkest, float Brightest, float Bias);

	/** Dresses everything that the notes mention. Nothing that the player can touch is moved. */
	void Dress(UWorld& World, const SpectreSurfaces::FTheme& Theme, FNotes& Notes);

	/** The sky, the sun and the air outdoors, for the world this level lies on. */
	void Weather(UWorld& World, const SpectreSurfaces::FTheme& Theme);

	SpectreSurfaces::ETheme FindTheme(const FString& LevelName);
}
