// Star Wars: The Spectre - furniture, crates, consoles and doors, built out of modelled parts to fit a given space.

#include "SpectreCreature.h"
#include "SpectreDresser.h"

namespace SpectreDresser
{
	using SpectreMeshKit::EShape;

	FFrame FFrame::Facing(const FVector& Corner, const FVector& Out)
	{
		const FVector Along = FVector::CrossProduct(Out, FVector::UpVector);
		return { FTransform(FRotationMatrix::MakeFromXY(Along, Out).ToQuat(), Corner) };
	}

	FFrame FFrame::Inside(const FBox& Bounds, FVector& OutSize)
	{
		const FVector Size = Bounds.GetSize();
		OutSize = Size.Y > Size.X ? FVector(Size.Y, Size.X, Size.Z) : Size;
		if (Size.Y > Size.X) { return { FTransform(FRotator(0.f, 90.f, 0.f), FVector(Bounds.Max.X, Bounds.Min.Y, Bounds.Min.Z)) }; }
		return { FTransform(Bounds.Min) };
	}

	void FBench::Box(const FFrame& Frame, const FVector& Min, const FVector& Max, UMaterialInterface* Material, float Pitch, bool bShadow)
	{
		const FVector Size = Max - Min;
		if (Size.GetMin() < 0.2 || !Material) { return; }
		FTransform Fit;
		UStaticMesh* Mesh = SpectreMeshKit::Box(Size, Fit);
		const FTransform Local(FRotator(0.f, 0.f, Pitch), (Min + Max) * 0.5);
		Parts.Add({ Mesh, Material, Fit * Local * Frame.Place, bShadow });
	}

	void FBench::Drum(const FFrame& Frame, const FVector& Foot, float Radius, float Height, UMaterialInterface* Material, bool bShadow)
	{
		if (Radius < 0.2f || Height < 0.2f || !Material) { return; }
		FTransform Fit;
		UStaticMesh* Mesh = SpectreMeshKit::Drum(Radius, Height, Fit);
		Parts.Add({ Mesh, Material, Fit * FTransform(Foot + FVector(0.0, 0.0, Height / 2.f)) * Frame.Place, bShadow });
	}

	void FBench::Bar(const FFrame& Frame, const FVector& From, float Length, float Radius, UMaterialInterface* Material)
	{
		if (Length < 1.f) { return; }
		Parts.Add({ SpectreMeshKit::Get(EShape::Pipe), Material, FTransform(FQuat::Identity, From, FVector(Length / 100.f, Radius / 10.f, Radius / 10.f)) * Frame.Place, Radius > 2.f });
	}

	void FBench::Shape(const FFrame& Frame, EShape Shape, const FVector& At, const FVector& Scale, UMaterialInterface* Material, float Yaw, bool bShadow)
	{
		Parts.Add({ SpectreMeshKit::Get(Shape), Material, FTransform(FRotator(0.f, Yaw, 0.f), At, Scale) * Frame.Place, bShadow });
	}

	void FBench::Plain(const FFrame& Frame, const FVector& Size, UMaterialInterface* Material)
	{
		const float Least = Size.GetMin();
		if (Least < 14.f || Size.GetMax() < 40.f) { Box(Frame, FVector::ZeroVector, Size, Material); return; }
		// A body between a foot and a lid, with a seam under the lid.
		const float Lid = FMath::Clamp(Size.Z * 0.07f, 2.5f, 9.f), Foot = FMath::Clamp(Size.Z * 0.06f, 2.f, 8.f), In = FMath::Clamp(Least * 0.04f, 1.f, 4.f);
		Box(Frame, FVector(In * 1.6f, In * 1.6f, 0.f), FVector(Size.X - In * 1.6f, Size.Y - In * 1.6f, Foot + 1.f), Theme.Dark);
		Box(Frame, FVector(In, In, Foot), FVector(Size.X - In, Size.Y - In, Size.Z - Lid - 1.f), Material);
		Box(Frame, FVector(In * 1.8f, In * 1.8f, Size.Z - Lid - 1.5f), FVector(Size.X - In * 1.8f, Size.Y - In * 1.8f, Size.Z - Lid + 0.5f), Theme.Dark);
		Box(Frame, FVector(0.f, 0.f, Size.Z - Lid), Size, Material);
		if (Size.Z > 50.f && Size.X > 60.f)
		{
			// Raised fields on both long sides.
			const int32 Fields = FMath::Clamp(FMath::RoundToInt32(Size.X / 90.f), 1, 8);
			const float Wide = (Size.X - In * 2.f) / Fields;
			for (int32 Index = 0; Index < Fields; ++Index)
			{
				const float A = In + Wide * Index + 7.f, B = In + Wide * (Index + 1) - 7.f;
				Box(Frame, FVector(A, In - 0.9f, Foot + 7.f), FVector(B, In + 1.f, Size.Z - Lid - 8.f), Material);
				Box(Frame, FVector(A, Size.Y - In - 1.f, Foot + 7.f), FVector(B, Size.Y - In + 0.9f, Size.Z - Lid - 8.f), Material);
			}
		}
	}

	void FBench::Crates(const FFrame& Frame, const FVector& Size, UMaterialInterface* Material, FRandomStream& Random)
	{
		auto Count = [](float Length) { return FMath::Clamp(FMath::RoundToInt32(Length / 85.f), 1, 6); };
		const FIntVector Number(Count(Size.X), Count(Size.Y), Count(Size.Z));
		const FVector Each = Size / FVector(Number);
		for (int32 X = 0; X < Number.X; ++X)
		{
			for (int32 Y = 0; Y < Number.Y; ++Y)
			{
				for (int32 Z = 0; Z < Number.Z; ++Z)
				{
					const FVector Low = FVector(X, Y, Z) * Each + FVector(0.8f, 0.8f, 0.f), High = FVector(X + 1, Y + 1, Z + 1) * Each - FVector(0.8f, 0.8f, 0.6f);
					const float Post = FMath::Clamp(static_cast<float>(FMath::Min(Each.X, Each.Z)) * 0.1f, 2.f, 7.f);
					UMaterialInterface* Body = Random.FRand() < 0.3f ? Theme.Panel : Material;
					Box(Frame, Low + FVector(1.6f), High - FVector(1.6f), Body);
					for (const FVector2D& Corner : { FVector2D(Low.X, Low.Y), FVector2D(High.X - Post, Low.Y), FVector2D(Low.X, High.Y - Post), FVector2D(High.X - Post, High.Y - Post) })
					{
						Box(Frame, FVector(Corner, Low.Z), FVector(Corner + FVector2D(Post), High.Z), Theme.Dark);
					}
					// Bands around the lid and the foot, a latch, and a label that nobody reads.
					Box(Frame, FVector(Low.X + 0.4f, Low.Y + 0.4f, High.Z - Post), FVector(High.X - 0.4f, High.Y - 0.4f, High.Z), Theme.Steel);
					Box(Frame, FVector(Low.X + 0.4f, Low.Y + 0.4f, Low.Z), FVector(High.X - 0.4f, High.Y - 0.4f, Low.Z + Post * 0.7f), Theme.Steel);
					const float Middle = (Low.X + High.X) / 2.f;
					for (const float Side : { Low.Y - 0.4f, High.Y - 1.4f })
					{
						Box(Frame, FVector(Middle - 5.f, Side, High.Z - Post - 9.f), FVector(Middle + 5.f, Side + 1.8f, High.Z - 1.f), Theme.Trim);
						if (Random.FRand() < 0.5f) { Box(Frame, FVector(Low.X + Post + 3.f, Side + 0.9f, Low.Z + Post + 5.f), FVector(Low.X + Post + 15.f, Side + 2.1f, Low.Z + Post + 13.f), Theme.Warning, 0.f, false); }
					}
				}
			}
		}
	}

	void FBench::Shelf(const FFrame& Frame, const FVector& Size, UMaterialInterface* Material, FRandomStream& Random)
	{
		constexpr float Side = 3.5f;
		const int32 Boards = FMath::Clamp(FMath::RoundToInt32(Size.Z / 42.f), 1, 9);
		const float Rise = (Size.Z - 6.f) / Boards;
		const int32 Bays = FMath::Clamp(FMath::RoundToInt32(Size.X / 120.f), 1, 10);
		const float Wide = Size.X / Bays;
		for (int32 Bay = 0; Bay <= Bays; ++Bay)
		{
			const float X = FMath::Clamp(Bay * Wide - Side / 2.f, 0.f, static_cast<float>(Size.X) - Side);
			Box(Frame, FVector(X, 0.f, 0.f), FVector(X + Side, Size.Y, Size.Z), Material);
		}
		Box(Frame, FVector(Side, Size.Y / 2.f - 0.6f, 4.f), FVector(Size.X - Side, Size.Y / 2.f + 0.6f, Size.Z - 2.f), Theme.Dark);
		for (int32 Board = 0; Board <= Boards; ++Board)
		{
			const float Z = 3.f + Board * Rise;
			Box(Frame, FVector(Side, 0.8f, Z - 1.4f), FVector(Size.X - Side, Size.Y - 0.8f, Z + 1.4f), Material);
			if (Board == Boards) { break; }
			// Both sides of the shelf are filled, each with whatever fits.
			for (int32 Face = 0; Face < (Size.Y > 34.f ? 2 : 1); ++Face)
			{
				const float Near = Face == 0 ? Size.Y / 2.f + 1.f : 2.f, Far = Face == 0 ? Size.Y - 2.5f : Size.Y / 2.f - 1.f;
				for (int32 Bay = 0; Bay < Bays; ++Bay)
				{
					float X = Bay * Wide + Side + 2.f;
					const float End = (Bay + 1) * Wide - Side - 2.f;
					while (X < End - 4.f)
					{
						const float Kind = Random.FRand();
						if (Kind < 0.2f) { X += Random.FRandRange(6.f, 24.f); continue; }
						const bool bBook = Kind < 0.72f;
						const float W = FMath::Min(bBook ? Random.FRandRange(2.6f, 6.f) : Random.FRandRange(12.f, 26.f), End - X);
						const float H = FMath::Min(Rise - 5.f, bBook ? Random.FRandRange(17.f, 28.f) : Random.FRandRange(10.f, 26.f));
						UMaterialInterface* Choices[] = { Theme.Leather, Theme.Fabric, Theme.Dark, Theme.Trim, Theme.Panel };
						Box(Frame, FVector(X, Near, Z + 1.4f), FVector(X + W - 0.5f, FMath::Min(Far, Near + (bBook ? 18.f : 26.f)), Z + 1.4f + H), Choices[Random.RandHelper(5)], 0.f, !bBook);
						X += W;
					}
				}
			}
		}
	}

	void FBench::Cabinet(const FFrame& Frame, const FVector& Size, UMaterialInterface* Material)
	{
		Box(Frame, FVector(1.f, 1.5f, 0.f), FVector(Size.X - 1.f, Size.Y - 1.5f, 6.f), Theme.Dark);
		Box(Frame, FVector(0.f, 1.5f, 6.f), FVector(Size.X, Size.Y - 1.5f, Size.Z), Material);
		const int32 Doors = FMath::Clamp(FMath::RoundToInt32(Size.X / 55.f), 1, 12);
		const float Wide = Size.X / Doors;
		for (int32 Door = 0; Door < Doors; ++Door)
		{
			for (const float Y : { 0.f, static_cast<float>(Size.Y) - 1.7f })
			{
				const float A = Door * Wide + 1.5f, B = (Door + 1) * Wide - 1.5f;
				Box(Frame, FVector(A, Y, 8.f), FVector(B, Y + 1.7f, Size.Z - 3.f), Material);
				const float Out = Y > 0.f ? Y + 1.f : Y - 1.2f;
				Box(Frame, FVector(B - 6.f, Out, Size.Z * 0.45f), FVector(B - 4.f, Out + 2.f, Size.Z * 0.6f), Theme.Trim, 0.f, false);
				if (Size.Z > 110.f) { for (int32 Slat = 0; Slat < 4; ++Slat) { Box(Frame, FVector(A + 8.f, Out, Size.Z - 16.f - Slat * 4.f), FVector(B - 8.f, Out + 1.8f, Size.Z - 14.3f - Slat * 4.f), Theme.Dark, 0.f, false); } }
			}
		}
	}

	void FBench::Desk(const FFrame& Frame, const FVector& Size, UMaterialInterface* Material)
	{
		const float Top = FMath::Clamp(Size.Z * 0.07f, 3.f, 7.f);
		Box(Frame, FVector(0.f, 0.f, Size.Z - Top), Size, Material);
		Box(Frame, FVector(1.5f, 1.5f, Size.Z - Top - 1.8f), FVector(Size.X - 1.5f, Size.Y - 1.5f, Size.Z - Top + 0.3f), Theme.Trim);
		const float Leg = FMath::Clamp(Size.X * 0.24f, 14.f, 60.f);
		for (const float X : { 4.f, static_cast<float>(Size.X) - 4.f - Leg })
		{
			Box(Frame, FVector(X + 1.5f, 6.f, 0.f), FVector(X + Leg - 1.5f, Size.Y - 6.f, 6.f), Theme.Dark);
			Box(Frame, FVector(X, 4.5f, 6.f), FVector(X + Leg, Size.Y - 4.5f, Size.Z - Top - 1.5f), Material);
			const int32 Drawers = FMath::Clamp(FMath::RoundToInt32(Size.Z / 26.f), 1, 4);
			const float Rise = (Size.Z - Top - 10.f) / Drawers;
			for (int32 Drawer = 0; Drawer < Drawers; ++Drawer)
			{
				for (const float Y : { 3.4f, static_cast<float>(Size.Y) - 5.f })
				{
					Box(Frame, FVector(X + 2.f, Y, 8.f + Drawer * Rise), FVector(X + Leg - 2.f, Y + 1.6f, 6.f + (Drawer + 1) * Rise), Material);
					const float Out = Y > 10.f ? Y + 1.4f : Y - 1.f;
					Box(Frame, FVector(X + Leg / 2.f - 5.f, Out, 6.5f + (Drawer + 0.55f) * Rise), FVector(X + Leg / 2.f + 5.f, Out + 1.3f, 8.2f + (Drawer + 0.55f) * Rise), Theme.Trim, 0.f, false);
				}
			}
		}
		// The front that hides somebody's knees.
		Box(Frame, FVector(4.f + Leg, Size.Y * 0.5f - 1.2f, Size.Z * 0.22f), FVector(Size.X - 4.f - Leg, Size.Y * 0.5f + 1.2f, Size.Z - Top - 1.f), Theme.Panel);
	}

	void FBench::Table(const FFrame& Frame, const FVector& Size, UMaterialInterface* Material)
	{
		const float Top = FMath::Clamp(Size.Z * 0.08f, 3.f, 7.f), Leg = FMath::Clamp(static_cast<float>(FMath::Min(Size.X, Size.Y)) * 0.1f, 4.f, 11.f);
		Box(Frame, FVector(0.f, 0.f, Size.Z - Top), Size, Material);
		Box(Frame, FVector(Leg, Leg, Size.Z - Top - 7.f), FVector(Size.X - Leg, Size.Y - Leg, Size.Z - Top), Material);
		for (const float X : { Leg * 0.6f, static_cast<float>(Size.X) - Leg * 1.6f })
		{
			for (const float Y : { Leg * 0.6f, static_cast<float>(Size.Y) - Leg * 1.6f })
			{
				Box(Frame, FVector(X, Y, 0.f), FVector(X + Leg, Y + Leg, Size.Z - Top), Material);
				Box(Frame, FVector(X - 0.8f, Y - 0.8f, 0.f), FVector(X + Leg + 0.8f, Y + Leg + 0.8f, 5.f), Theme.Trim);
			}
		}
		Box(Frame, FVector(Leg, Size.Y / 2.f - 2.f, Size.Z * 0.2f), FVector(Size.X - Leg, Size.Y / 2.f + 2.f, Size.Z * 0.2f + 5.f), Material);
	}

	void FBench::Seat(const FFrame& Frame, const FVector& Size, UMaterialInterface* Material, bool bBack)
	{
		const float Sit = bBack ? FMath::Min(46.f, static_cast<float>(Size.Z) * 0.62f) : Size.Z;
		const float Pad = FMath::Clamp(Sit * 0.24f, 3.f, 12.f);
		const int32 Cushions = FMath::Clamp(FMath::RoundToInt32(Size.X / 85.f), 1, 8);
		Box(Frame, FVector(3.f, 4.f, 0.f), FVector(Size.X - 3.f, Size.Y - 6.f, 5.f), Theme.Dark);
		Box(Frame, FVector(0.f, 1.f, 5.f), FVector(Size.X, Size.Y - 2.f, Sit - Pad), Material);
		for (int32 Cushion = 0; Cushion < Cushions; ++Cushion)
		{
			const float A = Cushion * Size.X / Cushions + 0.7f, B = (Cushion + 1) * Size.X / Cushions - 0.7f;
			Box(Frame, FVector(A, 0.f, Sit - Pad), FVector(B, Size.Y, Sit), Theme.Leather);
			if (bBack) { Box(Frame, FVector(A, 1.f, Sit + 1.f), FVector(B, FMath::Min(16.f, static_cast<float>(Size.Y) * 0.3f), Size.Z), Theme.Leather); }
		}
	}

	void FBench::Bed(const FFrame& Frame, const FVector& Size)
	{
		const float Low = Size.Z * 0.45f;
		Box(Frame, FVector(0.f, 0.f, Low * 0.4f), FVector(Size.X, Size.Y, Low), Theme.Steel);
		for (const float X : { 2.f, static_cast<float>(Size.X) - 8.f }) { for (const float Y : { 2.f, static_cast<float>(Size.Y) - 8.f }) { Box(Frame, FVector(X, Y, 0.f), FVector(X + 6.f, Y + 6.f, Low), Theme.Dark); } }
		Box(Frame, FVector(3.f, 3.f, Low), FVector(Size.X - 3.f, Size.Y - 3.f, Size.Z - 3.f), Theme.Panel == Theme.Wood ? Theme.Fabric : Theme.Leather);
		Box(Frame, FVector(Size.X * 0.3f, 1.5f, Low + 1.f), FVector(Size.X - 2.f, Size.Y - 1.5f, Size.Z), Theme.Fabric);
		Box(Frame, FVector(7.f, Size.Y * 0.18f, Size.Z - 4.f), FVector(FMath::Min(Size.X * 0.24f, 44.0), Size.Y * 0.82f, Size.Z + 4.f), Theme.Leather);
	}

	void FBench::Console(const FFrame& Frame, const FVector& Size)
	{
		Box(Frame, FVector(3.f, 3.f, 0.f), FVector(Size.X - 3.f, Size.Y - 3.f, 9.f), Theme.Dark);
		Box(Frame, FVector(0.f, 0.f, 9.f), FVector(Size.X, Size.Y, Size.Z * 0.72f), Theme.Panel);
		Box(Frame, FVector(1.5f, 1.5f, Size.Z * 0.72f), FVector(Size.X - 1.5f, Size.Y - 1.5f, Size.Z - 1.5f), Theme.Dark);
		const int32 Bays = FMath::Clamp(FMath::RoundToInt32(Size.X / 70.f), 1, 8);
		const float Wide = Size.X / Bays;
		FRandomStream Random(FMath::RoundToInt32(Size.X * 7.f + Size.Y));
		for (int32 Bay = 0; Bay < Bays; ++Bay)
		{
			const float A = Bay * Wide + 5.f, B = (Bay + 1) * Wide - 5.f;
			// A lit display let into the top, rows of keys beside it, and a cover plate below.
			Box(Frame, FVector(A, Size.Y * 0.42f, Size.Z - 1.6f), FVector(B, Size.Y - 6.f, Size.Z), Theme.Accent, 0.f, false);
			Box(Frame, FVector(A - 1.5f, Size.Y * 0.42f - 1.5f, Size.Z - 1.9f), FVector(B + 1.5f, Size.Y - 4.5f, Size.Z - 0.7f), Theme.Steel);
			for (int32 Row = 0; Row < 3; ++Row)
			{
				for (float X = A; X < B - 3.f; X += 5.f) { Box(Frame, FVector(X, 5.f + Row * 5.f, Size.Z - 1.6f), FVector(X + 3.4f, 8.4f + Row * 5.f, Size.Z - 0.3f), Random.FRand() < 0.14f ? Theme.Lamp : Theme.Steel, 0.f, false); }
			}
			for (const float Y : { -0.8f, static_cast<float>(Size.Y) - 1.f }) { Box(Frame, FVector(A, Y, 16.f), FVector(B, Y + 1.8f, Size.Z * 0.66f), Theme.Panel); }
		}
	}

	void FBench::DoorLeaf(const FFrame& Frame, const FVector& Size)
	{
		// Two leaves in one piece, with a seam, stiles, sunken fields and a band across.
		using SpectreSurfaces::ETheme;
		const bool bStone = Theme.Kind == ETheme::Temple || Theme.Kind == ETheme::Rustic || Theme.Kind == ETheme::Korriban || Theme.Kind == ETheme::Luxury || Theme.Kind == ETheme::Senate;
		UMaterialInterface* Body = bStone ? Theme.Wood : Theme.Panel;
		const float Core = FMath::Max(2.f, static_cast<float>(Size.Y) * 0.34f), Middle = Size.X / 2.f;
		Box(Frame, FVector(0.f, Core, 0.f), FVector(Size.X, Size.Y - Core, Size.Z), Theme.Dark);
		for (int32 Leaf = 0; Leaf < 2; ++Leaf)
		{
			const float A = Leaf == 0 ? 0.f : Middle + 0.5f, B = Leaf == 0 ? Middle - 0.5f : Size.X;
			const float Stile = FMath::Clamp((B - A) * 0.13f, 4.f, 14.f);
			Box(Frame, FVector(A, 0.5f, 0.f), FVector(A + Stile, Size.Y - 0.5f, Size.Z), Body);
			Box(Frame, FVector(B - Stile, 0.5f, 0.f), FVector(B, Size.Y - 0.5f, Size.Z), Body);
			const int32 Fields = FMath::Clamp(FMath::RoundToInt32(Size.Z / 95.f), 2, 5);
			for (int32 Field = 0; Field <= Fields; ++Field)
			{
				const float Z = Field * (Size.Z - Stile) / Fields;
				Box(Frame, FVector(A + Stile - 0.5f, 1.f, Z), FVector(B - Stile + 0.5f, Size.Y - 1.f, Z + Stile), Body);
				if (Field < Fields) { Box(Frame, FVector(A + Stile + 3.f, Core * 0.55f, Z + Stile + 3.f), FVector(B - Stile - 3.f, Size.Y - Core * 0.55f, Z + (Size.Z - Stile) / Fields - 3.f), Body); }
			}
			const float Handle = Leaf == 0 ? B - Stile * 0.75f : A + Stile * 0.25f;
			Box(Frame, FVector(Handle, -1.6f, 88.f), FVector(Handle + Stile * 0.5f, Size.Y + 1.6f, 122.f), Theme.Trim);
		}
		if (!bStone) { Box(Frame, FVector(2.f, -0.6f, Size.Z * 0.62f), FVector(Size.X - 2.f, Size.Y + 0.6f, Size.Z * 0.62f + 3.f), Theme.Accent, 0.f, false); }
		else { for (const float Z : { 0.f, static_cast<float>(Size.Z) - 9.f }) { Box(Frame, FVector(-0.2f, -0.4f, Z), FVector(Size.X + 0.2f, Size.Y + 0.4f, Z + 9.f), Theme.Trim); } }
	}

	bool FBench::Furnish(const FString& Label, const FFrame& Frame, const FVector& Size, UMaterialInterface* Material, FRandomStream& Random)
	{
		auto Is = [&Label](std::initializer_list<const TCHAR*> Words) { for (const TCHAR* Word : Words) { if (Label.Contains(Word, ESearchCase::CaseSensitive)) { return true; } } return false; };
		if (Size.GetMin() < 1.0) { return false; }
		if (Is({ TEXT("Crate"), TEXT("Stack"), TEXT("Boxes"), TEXT("Blocks"), TEXT("Cargo"), TEXT("Goods"), TEXT("Pile"), TEXT("Trunk") }) && Size.GetMin() > 24.0) { Crates(Frame, Size, Material, Random); }
		else if (Is({ TEXT("Shelf"), TEXT("Shelves"), TEXT("Rack"), TEXT("Racks"), TEXT("Files") }) && Size.Z > 70.0) { Shelf(Frame, Size, Theme.Wood, Random); }
		else if (Is({ TEXT("Cabinet"), TEXT("Drawers"), TEXT("Locker"), TEXT("Wardrobe") }) && Size.Z > 40.0) { Cabinet(Frame, Size, Theme.Panel); }
		else if (Is({ TEXT("Console"), TEXT("Station"), TEXT("Controls"), TEXT("Machine") }) && Size.Z > 50.0) { Console(Frame, Size); }
		else if (Is({ TEXT("Desk"), TEXT("Counter"), TEXT("Bar"), TEXT("Altar") }) && Size.Z > 50.0 && Size.X > 70.0) { Desk(Frame, Size, Theme.Wood); }
		else if (Is({ TEXT("Table") }) && Size.Z > 30.0) { Table(Frame, Size, Theme.Wood); }
		else if (Is({ TEXT("Sofa"), TEXT("Couch") })) { Seat(Frame, Size, Theme.Wood, true); }
		else if (Is({ TEXT("Bench"), TEXT("Seat"), TEXT("Stool"), TEXT("Chair") }) && Size.Z < 95.0) { Seat(Frame, Size, Theme.Wood, Size.Z > 62.0); }
		else if (Is({ TEXT("Bed"), TEXT("Bunk") }) && Size.Z < 90.0 && Size.X > 130.0) { Bed(Frame, Size); }
		else if (Is({ TEXT("Pipe"), TEXT("Pipes"), TEXT("Duct") }) && Size.X > Size.Y * 2.0)
		{
			const float Radius = FMath::Min(Size.Y, Size.Z) / 2.f;
			Bar(Frame, FVector(0.f, Size.Y / 2.f, Size.Z / 2.f), Size.X, Radius * 0.88f, Material);
			for (float X = 6.f; X < Size.X; X += 140.f) { Box(Frame, FVector(X, Size.Y / 2.f - Radius, Size.Z / 2.f - Radius), FVector(X + 5.f, Size.Y / 2.f + Radius, Size.Z / 2.f + Radius), Theme.Dark); }
		}
		else if (Is({ TEXT("Planter") }) && Size.GetMin() > 30.0)
		{
			// A stone trough, soil to just below the rim, and what the gardeners let grow.
			const float High = Size.Z * 0.86f;
			Box(Frame, FVector::ZeroVector, FVector(Size.X, Size.Y, 9.f), Material);
			Box(Frame, FVector(4.f, 4.f, 9.f), FVector(Size.X - 4.f, Size.Y - 4.f, High - 9.f), Material);
			Box(Frame, FVector(0.f, 0.f, High - 9.f), FVector(Size.X, Size.Y, High), Material);
			Box(Frame, FVector(9.f, 9.f, High - 1.f), FVector(Size.X - 9.f, Size.Y - 9.f, High + 2.5f), Theme.Ground, 0.f, false);
			UMaterialInterface* Green = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Surfaces/MI_GrassGreen.MI_GrassGreen"));
			for (float X = 22.f; Green && X < Size.X - 14.f; X += 21.f)
			{
				for (float Y = 22.f; Y < Size.Y - 14.f; Y += 21.f)
				{
					const float Tall = Random.FRandRange(0.55f, 1.25f);
					Shape(Frame, EShape::Grass, FVector(X + Random.FRandRange(-6.f, 6.f), Y + Random.FRandRange(-6.f, 6.f), High), FVector(Tall, Tall, Tall), Green, Random.FRandRange(0.f, 360.f), false);
				}
			}
		}
		else { Plain(Frame, Size, Material); }
		return true;
	}

	void FBench::FurnishRound(const FString& Label, const FVector& Centre, float Radius, float Height, UMaterialInterface* Material)
	{
		const FFrame Frame{ FTransform(Centre - FVector(0.0, 0.0, Height / 2.f)) };
		if (Label.Contains(TEXT("Tree")))
		{
			// No two of them lean the same way.
			const int32 Kind = FMath::RoundToInt32(FMath::Abs(Centre.X * 0.37 + Centre.Y * 0.73));
			const FTransform Stands(FRotator(0.f, Kind * 47 % 360, 0.f), FVector::ZeroVector, FVector(Height / 100.f) * FVector(1.0 + 0.1 * (Kind % 3), 1.0 + 0.1 * (Kind % 3), 1.0));
			Parts.Add({ SpectreCreature::GetTrunk(Kind), SpectreCreature::GetBark(), Stands * Frame.Place, true });
			Parts.Add({ SpectreCreature::GetCrown(Kind), Theme.Kind == SpectreSurfaces::ETheme::Swamp ? SpectreCreature::GetDrabLeaves() : SpectreCreature::GetLeaves(), Stands * Frame.Place, true });
			return;
		}
		if (Label.Contains(TEXT("Barrel")) || Label.Contains(TEXT("Vase")))
		{
			const bool bVase = Label.Contains(TEXT("Vase"));
			Shape(Frame, bVase ? EShape::Urn : EShape::Barrel, FVector::ZeroVector, FVector(Radius / (bVase ? 28.f : 33.f), Radius / (bVase ? 28.f : 33.f), Height / 100.f), Material);
			return;
		}
		const bool bColumn = Height > Radius * 2.6f && Height > 200.f && Radius > 11.f;
		if (bColumn)
		{
			using SpectreSurfaces::ETheme;
			const bool bFluted = Theme.Kind == ETheme::Temple || Theme.Kind == ETheme::Senate || Theme.Kind == ETheme::Luxury || Theme.Kind == ETheme::Rustic || Theme.Kind == ETheme::Korriban;
			const float Foot = FMath::Clamp(Radius * 0.55f, 10.f, 45.f);
			Shape(Frame, EShape::ColumnFoot, FVector::ZeroVector, FVector(Radius * 1.25f / 50.f, Radius * 1.25f / 50.f, Foot / 24.f), Material);
			// The capital is a foot upside down, turned over around X.
			Parts.Add({ SpectreMeshKit::Get(EShape::ColumnFoot), Material, FTransform(FRotator(0.f, 0.f, 180.f), FVector(0.0, 0.0, Height), FVector(Radius * 1.25f / 50.f, Radius * 1.25f / 50.f, Foot / 24.f)) * Frame.Place, true });
			if (bFluted) { Shape(Frame, EShape::FlutedShaft, FVector(0.0, 0.0, Foot * 0.9f), FVector(Radius / 50.f, Radius / 50.f, (Height - Foot * 1.8f) / 100.f), Material); }
			else
			{
				Drum(Frame, FVector(0.0, 0.0, Foot * 0.9f), Radius * 0.94f, Height - Foot * 1.8f, Material);
				for (float Z = Foot + 40.f; Z < Height - Foot - 20.f; Z += 130.f) { Drum(Frame, FVector(0.0, 0.0, Z), Radius * 1.01f, 9.f, Theme.Dark); }
			}
			for (const float Z : { Foot * 1.02f, Height - Foot * 1.02f - 5.f }) { Drum(Frame, FVector(0.0, 0.0, Z), Radius * 1.04f, 5.f, Theme.Trim); }
			return;
		}
		Drum(Frame, FVector::ZeroVector, Radius, Height, Material);
		if (Height > 24.f && Radius > 14.f)
		{
			for (const float Z : { Height * 0.1f, Height * 0.84f }) { Drum(Frame, FVector(0.0, 0.0, Z), Radius + FMath::Clamp(Radius * 0.03f, 0.6f, 2.5f), FMath::Clamp(Height * 0.05f, 2.f, 8.f), Theme.Trim); }
		}
	}
}
