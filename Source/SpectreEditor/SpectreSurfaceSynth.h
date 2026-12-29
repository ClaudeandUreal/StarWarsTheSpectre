// Star Wars: The Spectre - computes tiling surface textures, so that every material in the repository is the project's own.

#pragma once

#include "CoreMinimal.h"

class UTexture2D;

/** One repeating piece of a surface, before it becomes textures. */
struct FSurfaceSample
{
	/** Height in centimetres. The relief of the normal map follows from it. */
	float Height = 0.f;
	/** Around 0.5; the material multiplies it with a tint. */
	FLinearColor Shade = FLinearColor(0.5f, 0.5f, 0.5f);
	float Roughness = 0.6f;
	float Metal = 0.f;
	/** 1 is open to the light. */
	float Openness = 1.f;
};

namespace SpectreSurfaceSynth
{
	enum class ESurface : uint8 { Ashlar, Slab, Plaster, Brushed, Plated, Rust, Cloth, Rock, Soil, Tread, Planks, Leather, Count };

	struct FSurfaceTextures
	{
		UTexture2D* Shade = nullptr;
		UTexture2D* Normal = nullptr;
		/** Red is openness, green roughness, blue metal. */
		UTexture2D* Mask = nullptr;
		/** How many centimetres one repeat covers. */
		float Tile = 200.f;
	};

	const TCHAR* GetName(ESurface Surface);

	/** Finds the three textures of a surface, or computes and saves them. */
	FSurfaceTextures Get(ESurface Surface, bool bRebuild);
}
