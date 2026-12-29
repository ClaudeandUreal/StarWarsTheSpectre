// Star Wars: The Spectre - models the parts that the levels are dressed with.

#pragma once

#include "CoreMinimal.h"

class UStaticMesh;

namespace SpectreMeshKit
{
	/** Shapes with a fixed size. Runs are 100 cm long along X, with their back at Y = 0 and Y pointing into the room. */
	enum class EShape : uint8
	{
		/** Round, radius 10, along X. */
		Pipe,
		/** A quarter turn of that pipe, from along X to up. */
		Elbow,
		/** Mouldings: 20 deep and 24 high, and 12 deep and 30 high. */
		Cornice,
		Skirting,
		/** A steel girder, 20 by 24, along X. */
		Girder,
		/** Turned shapes standing on the ground, 100 high. */
		FlutedShaft,
		Barrel,
		Urn,
		Bowl,
		/** 100 across, 24 high. */
		ColumnFoot,
		Ball,
		/** 100 in each direction, never twice the same side. */
		RockA,
		RockB,
		RockC,
		/** A hanging cloth, 100 wide and 200 long, from its upper edge down. */
		Banner,
		/** A cable that sags 20 over 200 cm along X. */
		Cable,
		/** Leaves around a stem, about 100 high. */
		Fern,
		/** A tuft of thin blades, about 100 high. */
		Grass,
		Count
	};

	/** A bevelled box. The transform gives it exactly this size, around its middle. A few hundred sizes serve for everything. */
	UStaticMesh* Box(const FVector& Size, FTransform& OutFit);

	/** A cylinder with softened rims, along Z and around its middle. */
	UStaticMesh* Drum(float Radius, float Height, FTransform& OutFit);

	UStaticMesh* Get(EShape Shape);

	/** Takes the corners and the normals of a quad, counter-clockwise from outside. */
	using FQuadSink = TFunctionRef<void(const FVector3f (&At)[4], const FVector3f (&Up)[4])>;

	/** A shape drawn elsewhere. Thin things, such as hair, keep their volume in the distance. */
	UStaticMesh* Make(const FString& Name, bool bThin, TFunctionRef<void(FQuadSink)> Draw);

	/** From now on nothing is loaded that was saved before. */
	void ForgetSaved();
}
