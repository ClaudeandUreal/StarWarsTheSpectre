// Star Wars: The Spectre - computes tiling surface textures, so that every material in the repository is the project's own.

#include "SpectreSurfaceSynth.h"
#include "Async/ParallelFor.h"
#include "Engine/Texture2D.h"
#include "Misc/PackageName.h"
#include "SpectreContentPipeline.h"

namespace SpectreSurfaceSynth
{
	namespace
	{
		constexpr int32 Size = 1024;

		uint32 Scramble(uint32 X)
		{
			X ^= X >> 16; X *= 0x7feb352du;
			X ^= X >> 15; X *= 0x846ca68bu;
			return X ^ (X >> 16);
		}

		/** 0 to 1, always the same for the same place. */
		float Dice(int32 X, int32 Y, uint32 Seed) { return Scramble(static_cast<uint32>(X) * 73856093u ^ static_cast<uint32>(Y) * 19349663u ^ Seed * 83492791u) / 4294967295.f; }

		int32 Wrap(int32 Value, int32 Period) { return ((Value % Period) + Period) % Period; }

		float Smooth(float A, float B, float X) { const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f); return T * T * (3.f - 2.f * T); }

		/** Gradient noise from about -1 to 1 that repeats after PeriodX and PeriodY cells. */
		float Noise(float X, float Y, int32 PeriodX, int32 PeriodY, uint32 Seed)
		{
			const int32 X0 = FMath::FloorToInt32(X);
			const int32 Y0 = FMath::FloorToInt32(Y);
			const float FX = X - X0;
			const float FY = Y - Y0;
			auto Corner = [&](int32 DX, int32 DY)
			{
				const float Angle = Dice(Wrap(X0 + DX, PeriodX), Wrap(Y0 + DY, PeriodY), Seed) * UE_TWO_PI;
				return FMath::Cos(Angle) * (FX - DX) + FMath::Sin(Angle) * (FY - DY);
			};
			const float SX = FX * FX * FX * (FX * (FX * 6.f - 15.f) + 10.f);
			const float SY = FY * FY * FY * (FY * (FY * 6.f - 15.f) + 10.f);
			return 1.5f * FMath::Lerp(FMath::Lerp(Corner(0, 0), Corner(1, 0), SX), FMath::Lerp(Corner(0, 1), Corner(1, 1), SX), SY);
		}

		/** Several octaves of it. U and V run from 0 to 1 over one repeat. */
		float Cloud(float U, float V, int32 Cells, int32 Octaves, uint32 Seed, float Gain = 0.5f, int32 Stretch = 1)
		{
			float Sum = 0.f, Weight = 1.f, Total = 0.f;
			for (int32 Octave = 0; Octave < Octaves; ++Octave)
			{
				Sum += Weight * Noise(U * Cells * Stretch, V * Cells, Cells * Stretch, Cells, Seed + Octave * 131u);
				Total += Weight;
				Weight *= Gain;
				Cells *= 2;
			}
			return Sum / Total;
		}

		/** Sharp crests: rock faces and the veins in polished stone. */
		float Crests(float U, float V, int32 Cells, int32 Octaves, uint32 Seed)
		{
			float Sum = 0.f, Weight = 1.f, Total = 0.f;
			for (int32 Octave = 0; Octave < Octaves; ++Octave)
			{
				Sum += Weight * (1.f - FMath::Min(1.f, FMath::Abs(Noise(U * Cells, V * Cells, Cells, Cells, Seed + Octave * 131u)) * 2.f));
				Total += Weight;
				Weight *= 0.5f;
				Cells *= 2;
			}
			return Sum / Total;
		}

		struct FCell { float Nearest = 9.f; float Second = 9.f; float Id = 0.f; };

		FCell Cells(float U, float V, int32 Count, uint32 Seed)
		{
			FCell Found;
			const float X = U * Count, Y = V * Count;
			const int32 X0 = FMath::FloorToInt32(X), Y0 = FMath::FloorToInt32(Y);
			for (int32 DY = -1; DY <= 1; ++DY)
			{
				for (int32 DX = -1; DX <= 1; ++DX)
				{
					const int32 WX = Wrap(X0 + DX, Count), WY = Wrap(Y0 + DY, Count);
					const float PX = X0 + DX + Dice(WX, WY, Seed), PY = Y0 + DY + Dice(WX, WY, Seed + 7u);
					const float Distance = FMath::Sqrt(FMath::Square(PX - X) + FMath::Square(PY - Y));
					if (Distance < Found.Nearest) { Found.Second = Found.Nearest; Found.Nearest = Distance; Found.Id = Dice(WX, WY, Seed + 13u); }
					else if (Distance < Found.Second) { Found.Second = Distance; }
				}
			}
			return Found;
		}

		/** Thin straight marks in every direction, as things get when people live with them. 1 in the middle of a scratch. */
		float Scratches(float U, float V, int32 Count, uint32 Seed)
		{
			float Deepest = 0.f;
			const int32 X0 = FMath::FloorToInt32(U * Count), Y0 = FMath::FloorToInt32(V * Count);
			for (int32 DY = -1; DY <= 1; ++DY)
			{
				for (int32 DX = -1; DX <= 1; ++DX)
				{
					const int32 WX = Wrap(X0 + DX, Count), WY = Wrap(Y0 + DY, Count);
					if (Dice(WX, WY, Seed + 3u) > 0.55f) { continue; }
					const FVector2f Middle(X0 + DX + Dice(WX, WY, Seed), Y0 + DY + Dice(WX, WY, Seed + 1u));
					const float Angle = Dice(WX, WY, Seed + 2u) * UE_PI;
					const FVector2f Along(FMath::Cos(Angle), FMath::Sin(Angle));
					const FVector2f Away = FVector2f(U * Count, V * Count) - Middle;
					const float Reach = 0.25f + 0.6f * Dice(WX, WY, Seed + 4u);
					const float Side = FMath::Abs(Away.X * Along.Y - Away.Y * Along.X);
					const float Forward = FMath::Abs(FVector2f::DotProduct(Away, Along)) / Reach;
					Deepest = FMath::Max(Deepest, (1.f - Smooth(0.f, 0.012f * Count / 8.f, Side)) * (1.f - Smooth(0.6f, 1.f, Forward)));
				}
			}
			return Deepest;
		}

		FLinearColor Grey(float Value) { return FLinearColor(Value, Value, Value); }
		FLinearColor Tinted(float Value, float Warmth) { return FLinearColor(Value * (1.f + Warmth), Value, Value * (1.f - Warmth)); }

		/** Blocks in courses, each row shifted by half a block. Returns the distance to the nearest joint in cm, and which block it is. */
		float Joint(float U, float V, float Tile, int32 Across, int32 Rows, float Shift, FIntPoint& OutBlock)
		{
			const float Y = V * Rows;
			OutBlock.Y = FMath::FloorToInt32(Y);
			const float X = U * Across + (OutBlock.Y % 2) * Shift;
			OutBlock.X = Wrap(FMath::FloorToInt32(X), Across);
			const float FX = FMath::Frac(X), FY = FMath::Frac(Y);
			return FMath::Min(FMath::Min(FX, 1.f - FX) * Tile / Across, FMath::Min(FY, 1.f - FY) * Tile / Rows);
		}

		FSurfaceSample Ashlar(float U, float V)
		{
			// Dressed stone in courses of 75 cm. Every block was cut from another part of the quarry.
			FIntPoint Block;
			const float Edge = Joint(U, V, 300.f, 2, 4, 0.5f, Block) + 0.35f * Cloud(U, V, 24, 3, 11u);
			const float Own = Dice(Block.X, Block.Y, 5u);
			const float Grain = Cloud(U, V, 64, 4, 21u, 0.6f);
			const float Stain = Cloud(U, V, 4, 5, 31u);
			const float Pits = Smooth(0.34f, 0.12f, Cells(U, V, 70, 41u).Nearest) * Smooth(0.f, 0.5f, Cloud(U, V, 10, 3, 43u) + 0.15f);
			const float In = Smooth(0.35f, 1.7f, Edge);
			FSurfaceSample Result;
			Result.Height = In * 0.9f + (Own - 0.5f) * 0.25f + Grain * 0.09f - Pits * 0.28f;
			Result.Shade = Tinted((0.5f + (Own - 0.5f) * 0.12f + Stain * 0.12f + Grain * 0.06f - Pits * 0.1f) * FMath::Lerp(0.5f, 1.f, In), (Dice(Block.X, Block.Y, 6u) - 0.5f) * 0.09f + Stain * 0.04f);
			Result.Roughness = 0.74f + Stain * 0.08f + Pits * 0.12f + (1.f - In) * 0.15f;
			Result.Openness = FMath::Lerp(0.35f, 1.f, In) * (1.f - Pits * 0.4f);
			return Result;
		}

		FSurfaceSample Slab(float U, float V)
		{
			// Polished slabs of one metre, veined, with traffic on them.
			FIntPoint Block;
			const float Edge = Joint(U, V, 200.f, 2, 2, 0.f, Block);
			const float OffU = Dice(Block.X, Block.Y, 3u), OffV = Dice(Block.X, Block.Y, 4u);
			const float WarpU = U + OffU + 0.035f * Cloud(U, V, 5, 3, 51u), WarpV = V + OffV + 0.035f * Cloud(U, V, 5, 3, 53u);
			// Thin veins that come and go, mostly darker than the stone.
			const float Fading = Smooth(-0.1f, 0.4f, Cloud(WarpU, WarpV, 3, 3, 63u));
			const float Veins = FMath::Pow(Crests(WarpU + 0.05f * Cloud(U, V, 11, 4, 65u), WarpV + 0.05f * Cloud(U, V, 11, 4, 67u), 3, 5, 61u), 16.f) * Fading;
			const float Clouds = Cloud(WarpU, WarpV, 4, 5, 71u);
			const float Worn = Cloud(U, V, 3, 5, 81u);
			const float Marks = Scratches(U, V, 9, 91u) * 0.6f;
			const float In = Smooth(0.12f, 0.45f, Edge);
			FSurfaceSample Result;
			Result.Height = In * 0.22f - Marks * 0.015f + Worn * 0.01f;
			Result.Shade = Tinted((0.44f + Clouds * 0.13f - Veins * 0.17f + (Dice(Block.X, Block.Y, 5u) - 0.5f) * 0.07f) * FMath::Lerp(0.3f, 1.f, In), Clouds * 0.05f);
			Result.Roughness = FMath::Clamp(0.24f + Worn * 0.16f + Marks * 0.2f + (1.f - In) * 0.5f + Cloud(U, V, 40, 3, 83u) * 0.05f, 0.08f, 1.f);
			Result.Openness = FMath::Lerp(0.5f, 1.f, In);
			return Result;
		}

		FSurfaceSample Plaster(float U, float V)
		{
			// Cast concrete with the seams and the bolt holes of its moulds, damp in places.
			FIntPoint Block;
			const float Edge = Joint(U, V, 300.f, 2, 2, 0.f, Block);
			const float Own = Dice(Block.X, Block.Y, 5u);
			const float Fine = Cloud(U, V, 48, 5, 101u, 0.6f);
			const float Damp = Smooth(0.05f, 0.45f, Cloud(U, V, 3, 5, 111u));
			const float Runs = Smooth(0.1f, 0.6f, Cloud(U, V, 2, 4, 121u, 0.6f, 14));
			const FCell Bubble = Cells(U, V, 46, 131u);
			const float Holes = Smooth(0.16f, 0.05f, Bubble.Nearest) * (Bubble.Id > 0.6f ? 1.f : 0.f);
			const float BX = FMath::Abs(FMath::Frac(U * 4.f) - 0.5f) * 75.f, BY = FMath::Abs(FMath::Frac(V * 4.f) - 0.5f) * 75.f;
			const float Bolt = Smooth(1.9f, 1.4f, FMath::Sqrt(BX * BX + BY * BY));
			const float Crack = Smooth(0.022f, 0.004f, FMath::Abs(Cloud(U, V, 4, 5, 141u))) * Smooth(0.1f, 0.4f, Cloud(U, V, 3, 2, 143u));
			const float In = Smooth(0.15f, 0.6f, Edge);
			FSurfaceSample Result;
			Result.Height = In * 0.3f + Fine * 0.07f - Holes * 0.3f - Bolt * 1.1f - Crack * 0.35f + (Own - 0.5f) * 0.15f;
			Result.Shade = Tinted((0.52f + Fine * 0.07f + (Own - 0.5f) * 0.08f - Damp * 0.13f - Runs * 0.07f - Crack * 0.2f - Holes * 0.12f) * FMath::Lerp(0.6f, 1.f, In) * (1.f - Bolt * 0.45f), -0.02f + Runs * 0.05f);
			Result.Roughness = 0.82f - Damp * 0.3f + Fine * 0.06f;
			Result.Openness = FMath::Lerp(0.5f, 1.f, In) * (1.f - Bolt * 0.6f) * (1.f - Holes * 0.5f);
			return Result;
		}

		FSurfaceSample Brushed(float U, float V)
		{
			const float Streaks = Cloud(U, V, 160, 2, 151u) * 0.4f + Noise(U * 6.f, V * 420.f, 6, 420, 153u) * 0.6f;
			const float Smudge = Cloud(U, V, 4, 5, 161u);
			const float Marks = Scratches(U, V, 8, 171u);
			const float Dirt = Smooth(0.15f, 0.6f, Cloud(U, V, 7, 5, 181u));
			FSurfaceSample Result;
			Result.Height = Streaks * 0.012f - Marks * 0.03f;
			Result.Shade = Grey(0.5f + Streaks * 0.05f + Marks * 0.12f + Smudge * 0.05f - Dirt * 0.16f);
			Result.Roughness = FMath::Clamp(0.34f + Streaks * 0.06f + Smudge * 0.12f + Dirt * 0.28f - Marks * 0.05f, 0.12f, 1.f);
			Result.Metal = 1.f - Dirt * 0.35f;
			return Result;
		}

		FSurfaceSample Plated(float U, float V)
		{
			// Painted hull plates of several sizes, screwed on, with the paint gone at the seams.
			constexpr float Tile = 300.f;
			FIntPoint Block;
			float Edge = Joint(U, V, Tile, 2, 3, 0.5f, Block);
			const bool bSplit = Dice(Block.X, Block.Y, 9u) > 0.55f;
			const float X = FMath::Frac(U * 2.f + (Block.Y % 2) * 0.5f) * 150.f, Y = FMath::Frac(V * 3.f) * 100.f;
			if (bSplit) { Edge = FMath::Min(Edge, FMath::Abs(X - 50.f)); }
			const float RX = FMath::Min(X, 150.f - X), RY = FMath::Abs(FMath::Frac(Y / 25.f) - 0.5f) * 25.f;
			const float Rivet = Smooth(1.05f, 0.75f, FMath::Sqrt(FMath::Square(RX - 4.5f) + RY * RY));
			const float Rough = Cloud(U, V, 12, 5, 191u, 0.6f);
			const float Chips = Smooth(0.02f, 0.12f, Rough * 0.9f + 0.32f * Smooth(7.f, 0.f, Edge) + 0.1f * Scratches(U, V, 7, 193u) - 0.36f);
			const float Marks = Scratches(U, V, 11, 201u);
			const float Soot = Smooth(0.05f, 0.55f, Cloud(U, V, 2, 4, 211u, 0.6f, 10));
			const float Own = Dice(Block.X + (bSplit && X > 50.f ? 7 : 0), Block.Y, 5u);
			const float In = Smooth(0.2f, 0.65f, Edge);
			FSurfaceSample Result;
			Result.Height = In * 0.55f + Rivet * 0.3f - Chips * 0.05f - Marks * 0.02f + (Own - 0.5f) * 0.3f + Cloud(U, V, 90, 2, 213u) * 0.012f;
			Result.Shade = Grey((0.5f + (Own - 0.5f) * 0.1f - Soot * 0.11f + Marks * 0.06f + Chips * 0.03f + Rough * 0.03f) * FMath::Lerp(0.25f, 1.f, In));
			Result.Roughness = FMath::Clamp(0.46f + (Own - 0.5f) * 0.08f + Soot * 0.2f + Rough * 0.07f - Chips * 0.08f, 0.15f, 1.f);
			Result.Metal = Chips * 0.95f;
			Result.Openness = FMath::Lerp(0.3f, 1.f, In) * (1.f - 0.25f * Smooth(1.8f, 1.f, FMath::Sqrt(FMath::Square(RX - 4.5f) + RY * RY)) * (1.f - Rivet));
			return Result;
		}

		FSurfaceSample Rust(float U, float V)
		{
			const float Large = Cloud(U, V, 4, 6, 221u, 0.55f);
			const float Fine = Cloud(U, V, 40, 4, 231u, 0.65f);
			const float Flakes = Cells(U, V, 26, 241u).Nearest;
			// Creeps in from a few places, with soft borders.
			const float Eaten = 0.85f * Smooth(-0.05f, 0.55f, Large + Fine * 0.3f);
			const float Runs = Smooth(0.f, 0.6f, Cloud(U, V, 2, 4, 251u, 0.6f, 16));
			FSurfaceSample Result;
			Result.Height = Fine * 0.1f * Eaten + Eaten * 0.08f + Flakes * 0.06f * Eaten;
			Result.Shade = FMath::Lerp(Grey(0.42f + Fine * 0.05f), FLinearColor(0.44f, 0.3f, 0.21f) * (0.9f + Fine * 0.4f - Flakes * 0.15f), FMath::Clamp(Eaten * 0.8f + Runs * 0.3f, 0.f, 1.f));
			Result.Roughness = FMath::Lerp(0.45f, 0.9f, Eaten) + Fine * 0.06f;
			Result.Metal = (1.f - Eaten) * 0.85f;
			Result.Openness = 1.f - Eaten * 0.12f;
			return Result;
		}

		FSurfaceSample Cloth(float U, float V)
		{
			constexpr int32 Threads = 96;
			const float X = U * Threads, Y = V * Threads;
			const int32 IX = FMath::FloorToInt32(X), IY = FMath::FloorToInt32(Y);
			const float Over = ((IX + IY) & 1) ? FMath::Abs(FMath::Sin(X * UE_PI)) : FMath::Abs(FMath::Sin(Y * UE_PI));
			const float Slub = Dice(((IX + IY) & 1) ? IX : 999, ((IX + IY) & 1) ? 999 : IY, 5u) - 0.5f;
			const float Worn = Cloud(U, V, 3, 5, 261u);
			FSurfaceSample Result;
			Result.Height = Over * 0.07f + Worn * 0.05f;
			Result.Shade = Grey(0.36f + Over * 0.18f + Slub * 0.1f + Worn * 0.08f);
			Result.Roughness = 0.9f - Over * 0.06f;
			Result.Openness = 0.65f + Over * 0.35f;
			return Result;
		}

		FSurfaceSample Rock(float U, float V)
		{
			const float WarpU = U + 0.05f * Cloud(U, V, 4, 3, 271u), WarpV = V + 0.05f * Cloud(U, V, 4, 3, 273u);
			const float Ridge = Crests(WarpU, WarpV, 4, 6, 281u);
			const float Layers = Noise(WarpU * 2.f, WarpV * 18.f, 2, 18, 291u);
			const float Fine = Cloud(U, V, 40, 5, 301u, 0.6f);
			const float Cracks = Smooth(0.07f, 0.f, Cells(WarpU, WarpV, 5, 311u).Second - Cells(WarpU, WarpV, 5, 311u).Nearest);
			FSurfaceSample Result;
			Result.Height = Ridge * 7.f + Layers * 1.4f + Fine * 0.7f - Cracks * 2.4f;
			Result.Shade = Tinted(0.36f + Ridge * 0.24f + Layers * 0.07f + Fine * 0.1f - Cracks * 0.14f, Layers * 0.05f);
			Result.Roughness = 0.86f + Fine * 0.08f;
			Result.Openness = FMath::Clamp(0.45f + Ridge * 0.7f - Cracks * 0.4f, 0.2f, 1.f);
			return Result;
		}

		FSurfaceSample Soil(float U, float V)
		{
			const float Drift = Cloud(U, V, 3, 5, 321u);
			const float Ripples = FMath::Sin((V * 22.f + 0.5f * Cloud(U, V, 5, 3, 331u)) * UE_TWO_PI) * Smooth(-0.1f, 0.4f, Drift);
			const float Fine = Cloud(U, V, 90, 3, 341u, 0.7f);
			const FCell Stone = Cells(U, V, 34, 351u);
			const float Pebble = Stone.Id > 0.72f ? Smooth(0.34f, 0.1f, Stone.Nearest) : 0.f;
			FSurfaceSample Result;
			Result.Height = Drift * 2.2f + Ripples * 0.4f + Fine * 0.2f + Pebble * 1.6f;
			Result.Shade = Tinted(0.48f + Drift * 0.1f + Ripples * 0.03f + Fine * 0.09f + Pebble * (Stone.Id - 0.86f) * 0.9f, 0.03f - Pebble * 0.05f);
			Result.Roughness = 0.94f - Pebble * 0.15f;
			Result.Openness = 0.85f + Fine * 0.1f;
			return Result;
		}

		FSurfaceSample Tread(float U, float V)
		{
			// Deck plates of a metre with raised lozenges, bright where boots go.
			FIntPoint Block;
			const float Edge = Joint(U, V, 200.f, 2, 2, 0.f, Block);
			const float X = U * 40.f, Y = V * 40.f;
			const int32 IX = FMath::FloorToInt32(X), IY = FMath::FloorToInt32(Y);
			const float FX = FMath::Frac(X) - 0.5f, FY = FMath::Frac(Y) - 0.5f;
			const float Turn = ((IX + IY) & 1) ? 1.f : -1.f;
			const float A = (FX + Turn * FY) * 0.7071f, B = (FX - Turn * FY) * 0.7071f;
			const float Lozenge = Smooth(1.f, 0.75f, FMath::Sqrt(FMath::Square(A / 0.42f) + FMath::Square(B / 0.13f))) * Smooth(4.f, 6.f, Edge);
			const float Worn = Smooth(-0.1f, 0.4f, Cloud(U, V, 3, 5, 361u));
			const float Grit = Cloud(U, V, 50, 4, 371u);
			const float BX = 50.f - FMath::Abs(FMath::Frac(U * 2.f) - 0.5f) * 100.f, BY = 50.f - FMath::Abs(FMath::Frac(V * 2.f) - 0.5f) * 100.f;
			const float Bolt = Smooth(1.7f, 1.3f, FMath::Sqrt(FMath::Square(BX - 5.f) + FMath::Square(BY - 5.f)));
			const float In = Smooth(0.25f, 0.7f, Edge);
			FSurfaceSample Result;
			Result.Height = In * 0.5f + Lozenge * 0.22f + Bolt * 0.18f + Grit * 0.015f;
			Result.Shade = Grey((0.4f + Grit * 0.06f + Lozenge * Worn * 0.22f + Bolt * 0.1f + (Dice(Block.X, Block.Y, 5u) - 0.5f) * 0.06f) * FMath::Lerp(0.25f, 1.f, In));
			Result.Roughness = FMath::Clamp(0.56f + Grit * 0.1f - Lozenge * Worn * 0.24f, 0.15f, 1.f);
			Result.Metal = FMath::Clamp(0.5f + Lozenge * Worn * 0.5f + Grit * 0.2f, 0.f, 1.f);
			Result.Openness = FMath::Lerp(0.4f, 1.f, In);
			return Result;
		}

		FSurfaceSample Planks(float U, float V)
		{
			constexpr int32 Boards = 10;
			const int32 Board = FMath::FloorToInt32(V * Boards);
			const float Across = FMath::Frac(V * Boards);
			const float Shift = Dice(Board, 0, 3u);
			const float End = FMath::Abs(FMath::Frac(U + Shift) - 0.5f) * 2.f;
			const float Edge = FMath::Min(FMath::Min(Across, 1.f - Across) * 15.f, (1.f - End) * 75.f);
			const float Grain = Noise((U + Shift) * 5.f, V * Boards * 14.f + 2.5f * Cloud(U + Shift, V, 3, 3, 381u + Board), 5, Boards * 14, 391u);
			const float Fine = Noise(U * 10.f, V * 520.f, 10, 520, 401u);
			const float In = Smooth(0.12f, 0.5f, Edge);
			const float Own = Dice(Board, 1, 5u) - 0.5f;
			FSurfaceSample Result;
			Result.Height = In * 0.5f + Grain * 0.05f + Fine * 0.03f + Own * 0.12f;
			Result.Shade = Tinted((0.47f + Own * 0.16f + Grain * 0.12f + Fine * 0.05f) * FMath::Lerp(0.3f, 1.f, In), 0.06f + Own * 0.05f);
			Result.Roughness = 0.58f + Grain * 0.08f + Cloud(U, V, 4, 4, 411u) * 0.1f;
			Result.Openness = FMath::Lerp(0.4f, 1.f, In);
			return Result;
		}

		FSurfaceSample Leather(float U, float V)
		{
			const FCell Grain = Cells(U, V, 60, 421u);
			const float Crease = Smooth(0.f, 0.3f, Grain.Second - Grain.Nearest);
			const float Worn = Cloud(U, V, 4, 5, 431u);
			const float Fold = Smooth(0.05f, 0.f, FMath::Abs(Cloud(U, V, 5, 4, 441u)));
			FSurfaceSample Result;
			Result.Height = Crease * 0.05f - Fold * 0.05f + Worn * 0.03f;
			Result.Shade = Tinted(0.42f + Crease * 0.08f + Worn * 0.16f - Fold * 0.05f, Worn * 0.05f);
			Result.Roughness = FMath::Clamp(0.56f - Worn * 0.18f - Crease * 0.05f + Fold * 0.1f, 0.2f, 1.f);
			Result.Openness = 0.75f + Crease * 0.25f;
			return Result;
		}

		struct FRecipe
		{
			const TCHAR* Name;
			float Tile;
			FSurfaceSample (*Make)(float, float);
		};

		const FRecipe Recipes[] = {
			{ TEXT("Ashlar"), 300.f, &Ashlar }, { TEXT("Slab"), 200.f, &Slab }, { TEXT("Plaster"), 300.f, &Plaster }, { TEXT("Brushed"), 120.f, &Brushed },
			{ TEXT("Plated"), 300.f, &Plated }, { TEXT("Rust"), 220.f, &Rust }, { TEXT("Cloth"), 48.f, &Cloth }, { TEXT("Rock"), 500.f, &Rock },
			{ TEXT("Soil"), 320.f, &Soil }, { TEXT("Tread"), 200.f, &Tread }, { TEXT("Planks"), 150.f, &Planks }, { TEXT("Leather"), 60.f, &Leather } };
		static_assert(UE_ARRAY_COUNT(Recipes) == static_cast<int32>(ESurface::Count));

		UTexture2D* Write(const FString& PackageName, const TArray<FColor>& Pixels, TextureCompressionSettings Compression, bool bColour)
		{
			const FString Name = FPackageName::GetShortName(PackageName);
			UPackage* Package = CreatePackage(*PackageName);
			Package->MarkAsFullyLoaded();
			UTexture2D* Texture = NewObject<UTexture2D>(Package, *Name, RF_Public | RF_Standalone);
			Texture->Source.Init(Size, Size, 1, 1, TSF_BGRA8, reinterpret_cast<const uint8*>(Pixels.GetData()));
			Texture->CompressionSettings = Compression;
			Texture->SRGB = bColour;
			Texture->LODGroup = Compression == TC_Normalmap ? TEXTUREGROUP_WorldNormalMap : TEXTUREGROUP_World;
			Texture->AddressX = TA_Wrap;
			Texture->AddressY = TA_Wrap;
			Texture->PostEditChange();
			SpectreContentPipeline::SaveAsset(*Texture);
			return Texture;
		}
	}

	const TCHAR* GetName(ESurface Surface) { return Recipes[static_cast<int32>(Surface)].Name; }

	FSurfaceTextures Get(ESurface Surface, bool bRebuild)
	{
		const FRecipe& Recipe = Recipes[static_cast<int32>(Surface)];
		const FString Folder = FString(TEXT("/Game/Surfaces/T_")) + Recipe.Name;
		FSurfaceTextures Result;
		Result.Tile = Recipe.Tile;
		auto Find = [](const FString& PackageName) { return FPackageName::DoesPackageExist(PackageName) ? LoadObject<UTexture2D>(nullptr, *(PackageName + TEXT(".") + FPackageName::GetShortName(PackageName))) : nullptr; };
		if (!bRebuild)
		{
			Result.Shade = Find(Folder + TEXT("_D"));
			Result.Normal = Find(Folder + TEXT("_N"));
			Result.Mask = Find(Folder + TEXT("_M"));
			if (Result.Shade && Result.Normal && Result.Mask) { return Result; }
		}

		TArray<FSurfaceSample> Samples;
		Samples.SetNum(Size * Size);
		ParallelFor(Size, [&](int32 Y) { for (int32 X = 0; X < Size; ++X) { Samples[Y * Size + X] = Recipe.Make((X + 0.5f) / Size, (Y + 0.5f) / Size); } });

		TArray<FColor> Shade, Normal, Mask;
		for (TArray<FColor>* Pixels : { &Shade, &Normal, &Mask }) { Pixels->SetNumUninitialized(Size * Size); }
		const float PixelsPerCm = Size / Recipe.Tile;
		ParallelFor(Size, [&](int32 Y)
		{
			for (int32 X = 0; X < Size; ++X)
			{
				const int32 At = Y * Size + X;
				const FSurfaceSample& Here = Samples[At];
				auto Height = [&](int32 DX, int32 DY) { return Samples[Wrap(Y + DY, Size) * Size + Wrap(X + DX, Size)].Height; };
				// The shader expects red along U and green along V.
				const FVector3f Up = FVector3f((Height(-1, 0) - Height(1, 0)) * 0.5f * PixelsPerCm, (Height(0, -1) - Height(0, 1)) * 0.5f * PixelsPerCm, 1.f).GetSafeNormal();
				auto Byte = [](float Value) { return static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(Value * 255.f), 0, 255)); };
				Normal[At] = FColor(Byte(Up.X * 0.5f + 0.5f), Byte(Up.Y * 0.5f + 0.5f), Byte(Up.Z * 0.5f + 0.5f), 255);
				Shade[At] = Here.Shade.GetClamped(0.f, 1.f).ToFColorSRGB();
				Mask[At] = FColor(Byte(Here.Openness), Byte(Here.Roughness), Byte(Here.Metal), 255);
			}
		});
		Result.Shade = Write(Folder + TEXT("_D"), Shade, TC_Default, true);
		Result.Normal = Write(Folder + TEXT("_N"), Normal, TC_Normalmap, false);
		Result.Mask = Write(Folder + TEXT("_M"), Mask, TC_Masks, false);
		return Result;
	}
}
