// Star Wars: The Spectre - the project's materials: one physically based master, and the looks each kind of place is made of.

#pragma once

#include "CoreMinimal.h"
#include "SpectreSurfaceSynth.h"

class UMaterial;
class UMaterialInterface;

namespace SpectreSurfaces
{
	/** How a surface of the master material is treated. */
	struct FLook
	{
		FLinearColor Tint = FLinearColor(0.5f, 0.5f, 0.5f);
		/** What shows where the coating is gone. */
		FLinearColor Under = FLinearColor(0.42f, 0.42f, 0.43f);
		/** Multiplies the roughness of the texture. Below 1 is more polished. */
		float Rough = 1.f;
		float Relief = 1.f;
		/** Bare edges. Only parts of the kit know where their edges are. */
		float Wear = 0.5f;
		/** Dirt that gathers where walls meet the floor. */
		float Grime = 0.5f;
		/** Puddles, on whatever faces up. */
		float Wet = 0.f;
		/** Multiplies the size of the texture. */
		float Scale = 1.f;
	};

	/** The kinds of place in the story. Each has its own stone, metal, cloth and light. */
	enum class ETheme : uint8 { Temple, Senate, Republic, Derelict, Prison, Undercity, Sith, Korriban, Luxury, Mandalore, Rustic, RedRustic, GreyRustic, Frost, Foundry, Dathomir, Newtown, Spectre, Swamp, Salt, Count };

	/** Everything a level needs to know about the look of its place. */
	struct FTheme
	{
		ETheme Kind = ETheme::Temple;
		UMaterialInterface* Wall = nullptr;
		UMaterialInterface* Floor = nullptr;
		UMaterialInterface* Ceiling = nullptr;
		UMaterialInterface* Trim = nullptr;
		UMaterialInterface* Panel = nullptr;
		UMaterialInterface* Dark = nullptr;
		UMaterialInterface* Fabric = nullptr;
		/** The same cloth on the floor, where the lamps shine straight at it. */
		UMaterialInterface* Carpet = nullptr;
		UMaterialInterface* Wood = nullptr;
		UMaterialInterface* Leather = nullptr;
		UMaterialInterface* Steel = nullptr;
		UMaterialInterface* Rust = nullptr;
		UMaterialInterface* Warning = nullptr;
		UMaterialInterface* Ground = nullptr;
		UMaterialInterface* Rock = nullptr;
		/** What grows there, if anything does. */
		UMaterialInterface* Grass = nullptr;
		UMaterialInterface* Facade = nullptr;
		UMaterialInterface* Lamp = nullptr;
		UMaterialInterface* Accent = nullptr;
		FLinearColor LampColour = FLinearColor::White;
		FLinearColor AccentColour = FLinearColor::White;
		/** Haze indoors: how thick, and what colour it takes on. */
		float Haze = 0.02f;
		FLinearColor HazeColour = FLinearColor(0.4f, 0.45f, 0.5f);
		/** Colour grading: shadows and highlights are pushed apart a little, differently for each place. */
		FLinearColor Shadows = FLinearColor(1.f, 1.f, 1.f);
		FLinearColor Highlights = FLinearColor(1.f, 1.f, 1.f);
		float Saturation = 1.f;
		float Contrast = 1.05f;
	};

	/** The textures, the master materials and every look. Existing assets are kept unless bRebuild. */
	bool Build(bool bRebuild);

	const FTheme& Get(ETheme Theme);

	/** What lies behind the stars: a band of them too far away to tell apart, and thin clouds. For the inside of a very large ball. */
	UMaterialInterface* GetDeepSpace();

	/** The same look for something that moves: its texture travels with it. */
	UMaterialInterface* Moving(UMaterialInterface* Material);
}
