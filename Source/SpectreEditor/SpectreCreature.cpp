// Star Wars: The Spectre - animals and trees, sculpted out of rounded volumes that melt into each other.

#include "SpectreCreature.h"
#include "Async/ParallelFor.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialExpressionLocalPosition.h"
#include "Materials/MaterialExpressionVertexNormalWS.h"
#include "Materials/MaterialInstanceConstant.h"
#include "SpectreMaterialKit.h"
#include "SpectreMeshKit.h"

namespace SpectreCreature
{
	using namespace SpectreMaterialKit;
	using SpectreMeshKit::FQuadSink;

	namespace
	{
		using FField = TFunction<float(const FVector3f&)>;

		// --- Volumes. Negative is inside ---

		float Blend(float A, float B, float Soft)
		{
			const float H = FMath::Max(Soft - FMath::Abs(A - B), 0.f) / Soft;
			return FMath::Min(A, B) - H * H * Soft * 0.25f;
		}

		float Egg(const FVector3f& P, const FVector3f& Centre, const FVector3f& Radius)
		{
			const FVector3f Q = P - Centre;
			const float Far = (Q / Radius).Size();
			const float Steep = (Q / (Radius * Radius)).Size();
			return Steep < 1.e-6f ? -Radius.GetMin() : Far * (Far - 1.f) / Steep;
		}

		/** From A to B, thick at one end and thin at the other. */
		float Limb(const FVector3f& P, const FVector3f& A, const FVector3f& B, float ThickA, float ThickB)
		{
			const FVector3f Along = B - A;
			const float Share = FMath::Clamp(FVector3f::DotProduct(P - A, Along) / FMath::Max(Along.SizeSquared(), 1.e-4f), 0.f, 1.f);
			return (P - A - Along * Share).Size() - FMath::Lerp(ThickA, ThickB, Share);
		}

		float Block(const FVector3f& P, const FVector3f& Centre, const FVector3f& Half, float Round)
		{
			const FVector3f Q = (P - Centre).GetAbs() - Half + FVector3f(Round);
			return FVector3f(FMath::Max(Q.X, 0.f), FMath::Max(Q.Y, 0.f), FMath::Max(Q.Z, 0.f)).Size() + FMath::Min(Q.GetMax(), 0.f) - Round;
		}

		FVector3f Mirrored(const FVector3f& P) { return FVector3f(P.X, FMath::Abs(P.Y), P.Z); }

		/** Folds and lumps, so that nothing looks turned on a lathe. */
		float Lumps(const FVector3f& P, float Size, float Depth)
		{
			const FVector Q = FVector(P) / Size;
			return static_cast<float>(FMath::PerlinNoise3D(Q) + 0.5 * FMath::PerlinNoise3D(Q * 2.13 + FVector(7.1, 3.3, 5.7))) * Depth;
		}

		/** Turns a volume into a skin: one corner for every cell that the surface runs through, and one quad for every edge that crosses it. */
		void Skin(FQuadSink Quad, const FBox3f& Bounds, float Cell, const FField& Field)
		{
			const FVector3f Size = Bounds.GetSize();
			const FIntVector Count(FMath::CeilToInt32(Size.X / Cell) + 1, FMath::CeilToInt32(Size.Y / Cell) + 1, FMath::CeilToInt32(Size.Z / Cell) + 1);
			auto Index = [&Count](int32 X, int32 Y, int32 Z) { return X + Count.X * (Y + Count.Y * Z); };
			auto At = [&](int32 X, int32 Y, int32 Z) { return Bounds.Min + FVector3f(X, Y, Z) * Cell; };
			TArray<float> Depth;
			Depth.SetNumUninitialized(Count.X * Count.Y * Count.Z);
			ParallelFor(Count.Z, [&](int32 Z) { for (int32 Y = 0; Y < Count.Y; ++Y) { for (int32 X = 0; X < Count.X; ++X) { Depth[Index(X, Y, Z)] = Field(At(X, Y, Z)); } } });

			TArray<FVector3f> Corner;
			TArray<FVector3f> Up;
			Corner.SetNumZeroed(Depth.Num());
			Up.SetNumZeroed(Depth.Num());
			for (int32 Z = 0; Z + 1 < Count.Z; ++Z)
			{
				for (int32 Y = 0; Y + 1 < Count.Y; ++Y)
				{
					for (int32 X = 0; X + 1 < Count.X; ++X)
					{
						FVector3f Sum = FVector3f::ZeroVector;
						int32 Crossings = 0;
						for (int32 Axis = 0; Axis < 3; ++Axis)
						{
							for (int32 Edge = 0; Edge < 4; ++Edge)
							{
								FIntVector A(X, Y, Z);
								A[(Axis + 1) % 3] += Edge & 1;
								A[(Axis + 2) % 3] += Edge >> 1;
								FIntVector B = A;
								B[Axis] += 1;
								const float First = Depth[Index(A.X, A.Y, A.Z)];
								const float Second = Depth[Index(B.X, B.Y, B.Z)];
								if ((First < 0.f) == (Second < 0.f)) { continue; }
								Sum += FMath::Lerp(At(A.X, A.Y, A.Z), At(B.X, B.Y, B.Z), First / (First - Second));
								++Crossings;
							}
						}
						if (Crossings == 0) { continue; }
						const FVector3f Place = Sum / Crossings;
						const float Step = Cell * 0.4f;
						Corner[Index(X, Y, Z)] = Place;
						Up[Index(X, Y, Z)] = FVector3f(Field(Place + FVector3f(Step, 0, 0)) - Field(Place - FVector3f(Step, 0, 0)), Field(Place + FVector3f(0, Step, 0)) - Field(Place - FVector3f(0, Step, 0)),
							Field(Place + FVector3f(0, 0, Step)) - Field(Place - FVector3f(0, 0, Step))).GetSafeNormal();
					}
				}
			}
			for (int32 Z = 1; Z + 1 < Count.Z; ++Z)
			{
				for (int32 Y = 1; Y + 1 < Count.Y; ++Y)
				{
					for (int32 X = 1; X + 1 < Count.X; ++X)
					{
						for (int32 Axis = 0; Axis < 3; ++Axis)
						{
							FIntVector Next(X, Y, Z);
							Next[Axis] += 1;
							if ((Depth[Index(X, Y, Z)] < 0.f) == (Depth[Index(Next.X, Next.Y, Next.Z)] < 0.f)) { continue; }
							FIntVector Side(0, 0, 0), Other(0, 0, 0);
							Side[(Axis + 1) % 3] = 1;
							Other[(Axis + 2) % 3] = 1;
							const FIntVector Here(X, Y, Z);
							const FIntVector Cells[4] = { Here - Side - Other, Here - Other, Here, Here - Side };
							FVector3f Corners[4], Normals[4];
							for (int32 Number = 0; Number < 4; ++Number)
							{
								const int32 Found = Index(Cells[Number].X, Cells[Number].Y, Cells[Number].Z);
								Corners[Number] = Corner[Found];
								Normals[Number] = Up[Found];
							}
							Quad(Corners, Normals);
						}
					}
				}
			}
		}

		UStaticMesh* Sculpt(const TCHAR* Name, const FVector3f& Min, const FVector3f& Max, float Cell, const FField& Field)
		{
			return SpectreMeshKit::Make(Name, false, [&](FQuadSink Quad) { Skin(Quad, FBox3f(Min, Max), Cell, Field); });
		}

		// --- The rancor, in centimetres of a body 184 high. X is ahead. The game makes it almost three times as large ---

		/** Around the hips. The shoulders are at (22, 44, 52), the neck ends at (52, 0, 50). */
		float Torso(const FVector3f& In)
		{
			const FVector3f P = Mirrored(In);
			float D = Egg(P, { 14.f, 0.f, 42.f }, { 32.f, 38.f, 30.f });
			D = Blend(D, Egg(P, { 2.f, 0.f, 12.f }, { 25.f, 29.f, 26.f }), 16.f);
			D = Blend(D, Egg(P, { -4.f, 0.f, 58.f }, { 24.f, 32.f, 20.f }), 14.f);
			D = Blend(D, Egg(P, { 22.f, 40.f, 54.f }, { 18.f, 15.f, 17.f }), 12.f);
			D = Blend(D, Egg(P, { 34.f, 14.f, 34.f }, { 13.f, 15.f, 13.f }), 9.f);
			D = Blend(D, Limb(P, { 26.f, 0.f, 50.f }, { 54.f, 0.f, 50.f }, 20.f, 14.f), 12.f);
			D = Blend(D, Egg(P, { 0.f, 22.f, -6.f }, { 17.f, 13.f, 16.f }), 10.f);
			// The spine.
			for (int32 Bone = 0; Bone < 8; ++Bone)
			{
				const float Share = Bone / 7.f;
				const FVector3f Joint(FMath::Lerp(-22.f, 26.f, Share * Share), 0.f, FMath::Lerp(4.f, 72.f, FMath::Sin(Share * UE_HALF_PI)));
				D = Blend(D, Egg(P, Joint, { 5.f, 4.f, 6.f }), 5.f);
			}
			// Folds over the belly, and ribs that can nearly be counted.
			const float Side = FMath::Clamp((P.Y - 8.f) / 20.f, 0.f, 1.f);
			D += FMath::Sin(P.Z * 0.9f + P.X * 0.35f) * 0.75f * Side * FMath::Clamp((44.f - P.Z) / 20.f, 0.f, 1.f);
			return D + Lumps(In, 9.f, 1.5f);
		}

		/** Around the root of the neck. Without the lower jaw. */
		float Skull(const FVector3f& In)
		{
			const FVector3f P = Mirrored(In);
			float D = Egg(P, { 8.f, 0.f, 5.f }, { 20.f, 17.f, 13.f });
			D = Blend(D, Egg(P, { 24.f, 0.f, 1.f }, { 13.f, 14.f, 8.f }), 8.f);
			D = Blend(D, Egg(P, { 12.f, 11.f, 10.f }, { 11.f, 5.f, 5.f }), 5.f);
			D = Blend(D, Egg(P, { 3.f, 15.f, -2.f }, { 8.f, 5.f, 9.f }), 6.f);
			// Eyes lie deep, nostrils are only holes.
			D = -Blend(-D, Egg(P, { 21.f, 11.5f, 7.5f }, { 4.f, 3.4f, 2.8f }), 2.f);
			D = -Blend(-D, Egg(P, { 36.f, 3.6f, 4.f }, { 2.6f, 1.5f, 1.8f }), 1.2f);
			D += Lumps(In, 5.f, 0.9f);
			// The palate is flat, and the teeth hang from it.
			D = FMath::Max(D, -(P.Z + 5.f) - 0.6f * FMath::Sin(P.X * 0.4f));
			for (int32 Tooth = 0; Tooth < 7; ++Tooth)
			{
				const float Angle = FMath::DegreesToRadians(8.f + 14.f * Tooth);
				const FVector3f Root(16.f + 19.f * FMath::Cos(Angle), 13.f * FMath::Sin(Angle), -4.f);
				D = FMath::Min(D, Limb(P, Root, Root + FVector3f(1.2f, 0.4f, Tooth % 3 == 1 ? -8.5f : -5.5f), 1.7f, 0.25f));
			}
			return D;
		}

		/** Around the hinge. */
		float Jaw(const FVector3f& In)
		{
			const FVector3f P = Mirrored(In);
			float D = Limb(P, { 0.f, 12.f, 0.f }, { 27.f, 9.f, -4.f }, 5.5f, 5.f);
			D = Blend(D, Egg(P, { 28.f, 0.f, -5.f }, { 9.f, 13.f, 5.5f }), 6.f);
			D = Blend(D, Egg(P, { 14.f, 0.f, -8.f }, { 17.f, 12.f, 5.f }), 6.f);
			D += Lumps(In, 5.f, 0.8f);
			for (int32 Tooth = 0; Tooth < 6; ++Tooth)
			{
				const float Angle = FMath::DegreesToRadians(4.f + 17.f * Tooth);
				const FVector3f Root(15.f + 18.f * FMath::Cos(Angle), 12.f * FMath::Sin(Angle), -2.f);
				D = FMath::Min(D, Limb(P, Root, Root + FVector3f(1.f, 0.6f, Tooth % 3 == 0 ? 9.5f : 6.f), 1.8f, 0.25f));
			}
			return D;
		}

		/** Bones run along Z from -50 to 50 and are stretched to length. */
		float UpperArm(const FVector3f& P)
		{
			float D = Limb(P, { 0.f, 0.f, -52.f }, { 0.f, 0.f, 50.f }, 13.f, 10.f);
			D = Blend(D, Egg(P, { 4.f, 0.f, -18.f }, { 13.f, 12.f, 36.f }), 8.f);
			return D + Lumps(P * FVector3f(1.f, 1.f, 0.5f), 7.f, 1.2f);
		}

		float Forearm(const FVector3f& P)
		{
			float D = Limb(P, { 0.f, 0.f, -50.f }, { 0.f, 0.f, 52.f }, 10.5f, 8.f);
			D = Blend(D, Egg(P, { -3.f, 0.f, -20.f }, { 13.f, 13.f, 34.f }), 8.f);
			// Spurs on the elbow.
			D = Blend(D, Limb(P, { -8.f, 0.f, -40.f }, { -20.f, 0.f, -58.f }, 4.f, 0.6f), 3.f);
			return D + Lumps(P * FVector3f(1.f, 1.f, 0.5f), 7.f, 1.2f);
		}

		/** Around the wrist, with four fingers ahead. What lies beyond their last joint is claw. */
		float Hand(const FVector3f& P)
		{
			float D = Egg(P, { 7.f, 0.f, 0.f }, { 12.f, 13.f, 7.f });
			const float Across[] = { -11.f, -3.6f, 3.8f, 11.f };
			for (int32 Finger = 0; Finger < 4; ++Finger)
			{
				const FVector3f Knuckle(14.f - FMath::Abs(Across[Finger]) * 0.25f, Across[Finger], 0.f);
				const FVector3f Middle = Knuckle + FVector3f(12.f, Across[Finger] * 0.28f, 1.5f);
				const FVector3f Last = Middle + FVector3f(9.f, Across[Finger] * 0.12f, -4.f);
				D = Blend(D, Limb(P, Knuckle, Middle, 4.2f, 3.4f), 3.f);
				D = Blend(D, Limb(P, Middle, Last, 3.4f, 2.6f), 2.f);
				D = FMath::Min(D, Limb(P, Last, Last + FVector3f(14.f, 0.f, -8.f), 2.7f, 0.3f));
			}
			return D + Lumps(P, 4.f, 0.5f);
		}

		float Haunch(const FVector3f& P)
		{
			float D = Limb(P, { 0.f, 0.f, -50.f }, { 0.f, 0.f, 50.f }, 16.f, 11.f);
			D = Blend(D, Egg(P, { 5.f, 0.f, -20.f }, { 17.f, 15.f, 40.f }), 9.f);
			return D + Lumps(P * FVector3f(1.f, 1.f, 0.5f), 7.f, 1.2f);
		}

		float Shank(const FVector3f& P)
		{
			float D = Limb(P, { 0.f, 0.f, -50.f }, { 0.f, 0.f, 50.f }, 11.f, 9.f);
			D = Blend(D, Egg(P, { -5.f, 0.f, -14.f }, { 12.f, 11.f, 34.f }), 8.f);
			return D + Lumps(P * FVector3f(1.f, 1.f, 0.5f), 7.f, 1.f);
		}

		/** Around the ankle. */
		float Foot(const FVector3f& P)
		{
			float D = Egg(P, { 5.f, 0.f, -1.f }, { 17.f, 12.f, 8.f });
			for (const float Across : { -8.f, 0.f, 8.f })
			{
				const FVector3f Toe(17.f - FMath::Abs(Across) * 0.3f, Across, -3.f);
				D = Blend(D, Limb(P, Toe, Toe + FVector3f(9.f, Across * 0.25f, -1.f), 5.f, 3.8f), 3.f);
				D = FMath::Min(D, Limb(P, Toe + FVector3f(11.f, Across * 0.3f, 0.f), Toe + FVector3f(19.f, Across * 0.4f, -3.f), 2.8f, 0.4f));
			}
			D += Lumps(P, 4.f, 0.6f);
			return FMath::Max(D, -7.2f - P.Z);
		}

		/** The senator's pulpit, for riding. Around the middle of its floor. */
		float Saddle(const FVector3f& P)
		{
			const FVector3f M = Mirrored(P);
			float D = Block(P, { 0.f, 0.f, 0.f }, { 17.f, 15.f, 1.4f }, 0.8f);
			// A rail on posts, higher in front, where the lectern is.
			D = FMath::Min(D, Block(M, { 0.f, 14.f, 19.f }, { 17.f, 0.9f, 0.9f }, 0.5f));
			D = FMath::Min(D, Block(P, { 16.f, 0.f, 19.f }, { 0.9f, 14.9f, 0.9f }, 0.5f));
			for (const float X : { -16.f, 0.f, 16.f }) { D = FMath::Min(D, Limb(M, { X, 14.f, 0.f }, { X, 14.f, 19.f }, 0.8f, 0.8f)); }
			D = FMath::Min(D, Block(M, { 0.f, 14.2f, 8.f }, { 16.f, 0.4f, 7.f }, 0.3f));
			D = FMath::Min(D, Block(P, { 16.4f, 0.f, 9.f }, { 0.5f, 14.f, 8.f }, 0.3f));
			D = FMath::Min(D, Block(P, { 13.f, 0.f, 22.f }, { 4.f, 8.f, 1.3f }, 0.6f));
			// What drives the harness, bolted on behind where anybody could hit it.
			D = FMath::Min(D, Block(P, { -21.f, 0.f, 3.f }, { 4.5f, 9.f, 6.f }, 1.2f));
			D = FMath::Min(D, Limb(M, { -21.f, 6.f, 8.f }, { -21.f, 6.f, 14.f }, 1.4f, 1.f));
			// Girths, down both flanks.
			for (const float X : { -9.f, 9.f }) { D = FMath::Min(D, Limb(M, { X, 13.f, -1.f }, { X * 1.3f, 33.f, -20.f }, 1.6f, 1.6f)); }
			return D;
		}

		// --- The Hutt, who has been shot, and is in no pain. About 300 long ---

		float Hutt(const FVector3f& In)
		{
			const FVector3f P = Mirrored(In);
			float D = Egg(P, { 40.f, 0.f, 55.f }, { 62.f, 60.f, 58.f });
			D = Blend(D, Egg(P, { 52.f, 0.f, 105.f }, { 44.f, 46.f, 44.f }), 24.f);
			D = Blend(D, Egg(P, { 70.f, 0.f, 140.f }, { 36.f, 40.f, 30.f }), 14.f);
			D = Blend(D, Egg(P, { 92.f, 0.f, 130.f }, { 22.f, 32.f, 14.f }), 10.f);
			D = Blend(D, Limb(In, { 0.f, 0.f, 38.f }, { -90.f, 34.f, 24.f }, 42.f, 26.f), 24.f);
			D = Blend(D, Limb(In, { -90.f, 34.f, 24.f }, { -150.f, 96.f, 10.f }, 26.f, 9.f), 12.f);
			D = Blend(D, Limb(P, { 62.f, 46.f, 96.f }, { 92.f, 62.f, 66.f }, 10.f, 8.f), 7.f);
			D = Blend(D, Limb(P, { 92.f, 62.f, 66.f }, { 122.f, 48.f, 52.f }, 8.f, 6.f), 5.f);
			// Lids that have closed, and a mouth that has not.
			D = Blend(D, Egg(P, { 98.f, 19.f, 152.f }, { 8.f, 9.f, 7.f }), 4.f);
			D = -Blend(-D, Egg(P, { 116.f, 0.f, 126.f }, { 12.f, 26.f, 2.6f }), 3.f);
			D += FMath::Sin(P.Z * 0.3f + P.X * 0.05f) * 1.6f * FMath::Clamp((120.f - P.Z) / 60.f, 0.f, 1.f);
			return FMath::Max(D + Lumps(In, 16.f, 2.2f), -P.Z);
		}

		// --- The Spectre. Facets instead of curves, so that whatever is sent out does not come back ---

		float GhostShip(const FVector3f& In)
		{
			const FVector3f P = Mirrored(In);
			// How wide and how high the hull is, from stern to bow.
			const float Wide = P.X < 40.f ? FMath::Lerp(20.f, 30.f, FMath::Clamp((P.X + 176.f) / 150.f, 0.f, 1.f)) : FMath::Lerp(30.f, 3.f, FMath::Clamp((P.X - 40.f) / 172.f, 0.f, 1.f));
			const float High = (P.Z > 0.f ? 17.f : 12.f) * FMath::Clamp((P.X < 20.f ? 1.f : 1.f - 0.82f * (P.X - 20.f) / 192.f), 0.12f, 1.f);
			float D = (P.Y / Wide + FMath::Abs(P.Z) / High - 1.f) * FMath::Min(Wide, High) * 0.8f;
			D = FMath::Max3(D, P.X - 210.f, -174.f - P.X);
			// Flat on top and below, like something that is used to lying in wait.
			D = FMath::Max(D, FMath::Abs(P.Z + 1.f) - High * 0.72f);
			// Wings, swept back and then bent.
			const float Out = P.Y - 18.f;
			const float Lead = 26.f - Out * (P.Y < 108.f ? 0.98f : 1.5f) - (P.Y < 108.f ? 0.f : -47.f);
			const float Trail = -150.f - Out * 0.34f + (P.Y < 108.f ? 0.f : (P.Y - 108.f) * -0.25f);
			const float Droop = P.Y < 108.f ? 0.f : (P.Y - 108.f) * -0.22f;
			const float Wing = FMath::Max3((P.X - Lead) * 0.66f, (Trail - P.X) * 0.9f, FMath::Max(FMath::Abs(P.Z - Droop) - FMath::Lerp(4.6f, 1.2f, FMath::Clamp(Out / 145.f, 0.f, 1.f)) * FMath::Clamp((Lead - P.X) / 14.f, 0.15f, 1.f), P.Y - 165.f));
			D = FMath::Min(D, Wing);
			// Two fins that lean outwards, and the slot that the heat leaves by.
			const float Lean = P.Y - 46.f - (P.Z - 4.f) * 0.55f;
			D = FMath::Min(D, FMath::Max3(FMath::Abs(Lean) - 1.4f, FMath::Max(P.Z - 34.f, -P.Z), FMath::Max(-168.f - P.X, (P.X + 108.f + P.Z * 0.9f) * 0.8f)));
			D = FMath::Max(D, -Block(P, { -178.f, 0.f, 0.f }, { 12.f, 14.f, 5.5f }, 1.f));
			// The one forward cannon.
			D = FMath::Min(D, Limb(P, { 150.f, 0.f, -6.f }, { 246.f, 0.f, -3.f }, 4.6f, 2.8f));
			D = FMath::Min(D, Limb(P, { 238.f, 0.f, -3.f }, { 250.f, 0.f, -3.f }, 4.2f, 4.2f));
			// Seams between the plates.
			const float Seam = FMath::Min(FMath::Abs(FMath::Frac(P.X / 38.f + (P.Y > 60.f ? 0.5f : 0.f)) - 0.5f) * 38.f, FMath::Abs(P.Y - 62.f));
			return D + 0.45f * FMath::Clamp(1.4f - Seam, 0.f, 1.f);
		}

		float Dice(int32 A, int32 B, int32 C)
		{
			const uint32 Hash = HashCombineFast(HashCombineFast(GetTypeHash(A * 7919), GetTypeHash(B * 104729)), GetTypeHash(C * 1299709));
			return (Hash % 1024u) / 1023.f;
		}

		/** Plates of many sizes, some proud of the others, with a gap round each. */
		float Plating(float U, float V, int32 Salt)
		{
			const float X = U / 17.f, Y = V / 7.f;
			const int32 I = FMath::FloorToInt32(X), J = FMath::FloorToInt32(Y);
			const float Gap = FMath::Min(FMath::Min(X - I, 1.f - X + I) * 17.f, FMath::Min(Y - J, 1.f - Y + J) * 7.f);
			// Only some of them stand out, and the gaps are for the light to catch, not to fall into.
			const float Own = Dice(I, J, Salt);
			return (Own > 0.7f ? 0.55f : Own * 0.2f) - 0.3f * FMath::Clamp(1.1f - Gap, 0.f, 1.f);
		}

		/** A warship: a wedge 450 long with a trench round its edge, decks that step up to the bridge, and three engines. */
		float Cruiser(const FVector3f& In)
		{
			const FVector3f P = Mirrored(In);
			const float Along = FMath::Clamp((P.X + 225.f) / 450.f, 0.f, 1.f);
			const float Wide = FMath::Lerp(115.f, 5.f, Along);
			const float Fall = FMath::Clamp(1.f - P.Y / FMath::Max(Wide, 1.f), 0.f, 1.f);
			const float Plates = Plating(P.X, P.Y, P.Z > 0.f ? 3 : 5);
			const float Top = 3.f + FMath::Lerp(17.f, 4.f, Along) * Fall + Plates;
			const float Low = 3.f + FMath::Lerp(13.f, 3.f, Along) * Fall + Plates;
			float D = FMath::Max3((P.Y - Wide) * 0.97f, FMath::Max(P.Z - Top, -P.Z - Low) * 0.96f, -225.f - P.X);
			// The trench, with things in it.
			D = FMath::Max(D, -FMath::Max(FMath::Abs(P.Z) - 1.5f, Wide - 4.f - 1.8f * Dice(FMath::FloorToInt32(P.X / 5.f), 0, 9) - P.Y));
			// Decks.
			const float Deck = Plating(P.X * 1.4f, P.Y * 1.4f, 11);
			D = FMath::Min(D, FMath::Max3(P.Y - (P.X < -40.f ? 44.f : FMath::Lerp(44.f, 8.f, FMath::Clamp((P.X + 40.f) / 150.f, 0.f, 1.f))), P.Z - 21.f - Deck, FMath::Max3(-206.f - P.X, P.X - 110.f, -P.Z)) * 0.95f);
			D = FMath::Min(D, FMath::Max3(P.Y - 31.f - 0.35f * (28.f - P.Z), P.Z - 28.f - Deck, FMath::Max3(-203.f - P.X, (P.X + 60.f) * 0.9f, -P.Z)) * 0.9f);
			D = FMath::Min(D, FMath::Max3(P.Y - 22.f - 0.4f * (37.f - P.Z), P.Z - 37.f - Deck, FMath::Max3(-200.f - P.X, (P.X + 112.f + (P.Z - 28.f)) * 0.7f, -P.Z)) * 0.88f);
			// The neck, the bridge across it, and two domes that listen.
			D = FMath::Min(D, Block(P, { -172.f, 0.f, 42.f }, { 17.f + (52.f - P.Z) * 0.25f, 14.f, 12.f }, 1.f) * 0.9f);
			const float Head = FMath::Max(Block(P, { -175.f, 0.f, 58.5f }, { 15.f, 45.f, 6.5f }, 1.f), (P.X + 160.f + FMath::Abs(P.Z - 57.f) * 0.7f + P.Y * 0.12f) * 0.8f);
			D = FMath::Min(D, Head + 0.4f * Plating(P.Y * 1.6f, P.Z * 3.f, 17));
			D = FMath::Min(D, Egg(P, { -178.f, 27.f, 69.f }, { 5.5f, 5.5f, 5.f }));
			D = FMath::Min(D, Limb(P, { -181.f, 0.f, 64.f }, { -181.f, 0.f, 82.f }, 1.3f, 0.6f));
			// Turrets on the shoulders.
			for (int32 Gun = 0; Gun < 4; ++Gun)
			{
				const FVector3f At(-150.f + 38.f * Gun, 58.f - 8.f * Gun, 13.f - 0.6f * Gun);
				D = FMath::Min(D, Egg(P, At, { 5.f, 5.f, 4.f }));
				for (const float Side : { -1.6f, 1.6f }) { D = FMath::Min(D, Limb(P, At + FVector3f(2.f, Side, 1.6f), At + FVector3f(13.f, Side, 3.2f), 0.75f, 0.6f)); }
			}
			// Engines: rings, open at the back.
			for (const float Y : { 0.f, 38.f, 70.f })
			{
				const float Out = FMath::Sqrt(FMath::Square(P.Y - Y) + FMath::Square(P.Z + 2.5f)), Radius = Y > 0.f ? 9.f : 11.f;
				D = FMath::Min(D, FMath::Max(FMath::Abs(Out - Radius) - 1.3f, FMath::Abs(P.X + 226.f) - 7.f));
			}
			return D;
		}

		/** A freighter, 250 long: a spine with boxes hung on it, and a bow that somebody has painted. */
		float Freighter(const FVector3f& In)
		{
			const FVector3f P = Mirrored(In);
			const float Bow = FMath::Clamp((P.X - 70.f) / 55.f, 0.f, 1.f);
			const float Plates = Plating(P.X, P.Y + P.Z * 1.7f, 23) * 0.6f;
			float D = Block(P, { -22.f, 0.f, -1.f }, { 107.f, 21.f, 14.f }, 5.f) - Plates;
			D = FMath::Min(D, FMath::Max(Block(P, { 90.f, 0.f, -1.f }, { 35.f, 14.f - 5.f * Bow, 9.f - 3.f * Bow }, 4.f), P.X - 125.f) * 0.9f - Plates);
			// Containers along both sides, with gaps between them, on a rail.
			const float Slot = P.X + 95.f;
			const float Index = FMath::Clamp(FMath::FloorToFloat(Slot / 28.f), 0.f, 4.f);
			D = FMath::Min(D, Block(P, { -81.f + 28.f * Index, 30.5f, -2.f }, { 12.6f, 7.5f, 8.f - 1.4f * Dice(static_cast<int32>(Index), 1, 2) }, 1.2f) - 0.45f * FMath::Clamp(FMath::Abs(FMath::Frac(Slot / 4.f) - 0.5f) * 4.f - 0.6f, 0.f, 1.f));
			D = FMath::Min(D, Limb(P, { -100.f, 30.f, -12.f }, { 50.f, 30.f, -12.f }, 1.6f, 1.6f));
			// The bridge, a dish, and the engines.
			D = FMath::Min(D, Block(P, { 48.f, 0.f, 16.f }, { 15.f, 10.f, 6.f }, 2.5f));
			D = FMath::Min(D, Limb(P, { 4.f, 8.f, 12.f }, { 4.f, 8.f, 24.f }, 1.2f, 0.8f));
			D = FMath::Min(D, FMath::Max(Egg(P, { 4.f, 8.f, 28.f }, { 8.f, 8.f, 5.f }), -Egg(P, { 4.f, 8.f, 31.5f }, { 7.f, 7.f, 5.f })));
			for (const float Y : { 13.f, 33.f })
			{
				const float Out = FMath::Sqrt(FMath::Square(P.Y - Y) + FMath::Square(P.Z + 1.f)), Radius = Y > 20.f ? 6.5f : 8.5f;
				D = FMath::Min(D, FMath::Max(FMath::Abs(Out - Radius) - 1.1f, FMath::Abs(P.X + 124.f) - (Y > 20.f ? 16.f : 9.f)));
			}
			return D;
		}

		// --- Trees: a hundred years of leaning away from something ---

		struct FBranch { FVector3f From; FVector3f To; float Thick; float Thin; };

		TArray<FBranch> Grow(int32 Kind)
		{
			FRandomStream Random(41 + Kind * 17);
			TArray<FBranch> Branches;
			FVector3f At(0.f, 0.f, -3.f);
			FVector3f Way(Random.FRandRange(-0.2f, 0.2f), Random.FRandRange(-0.2f, 0.2f), 1.f);
			float Thick = 5.6f;
			for (int32 Joint = 0; Joint < 6; ++Joint)
			{
				const FVector3f Next = At + Way.GetSafeNormal() * 12.f;
				Branches.Add({ At, Next, Thick, Thick * 0.82f });
				Thick *= 0.82f;
				At = Next;
				Way += FVector3f(Random.FRandRange(-0.5f, 0.5f), Random.FRandRange(-0.5f, 0.5f), 0.1f);
				if (Joint < 2) { continue; }
				for (int32 Arm = 0; Arm < 2; ++Arm)
				{
					const float Turn = Random.FRandRange(0.f, UE_TWO_PI);
					FVector3f Out(FMath::Cos(Turn), FMath::Sin(Turn), Random.FRandRange(0.15f, 0.7f));
					FVector3f From = At;
					float Width = Thick * 0.6f;
					for (int32 Piece = 0; Piece < 3; ++Piece)
					{
						const FVector3f To = From + Out.GetSafeNormal() * Random.FRandRange(8.f, 12.f);
						Branches.Add({ From, To, Width, Width * 0.62f });
						Width *= 0.62f;
						From = To;
						Out += FVector3f(Random.FRandRange(-0.6f, 0.6f), Random.FRandRange(-0.6f, 0.6f), Random.FRandRange(-0.2f, 0.5f));
					}
				}
			}
			for (int32 Root = 0; Root < 6; ++Root)
			{
				const float Turn = UE_TWO_PI * (Root + Random.FRandRange(-0.3f, 0.3f)) / 6.f;
				Branches.Add({ { 0.f, 0.f, 5.f }, { FMath::Cos(Turn) * 15.f, FMath::Sin(Turn) * 15.f, -2.f }, 3.4f, 1.f });
			}
			return Branches;
		}

		void DrawCrown(FQuadSink Quad, int32 Kind)
		{
			FRandomStream Random(97 + Kind);
			for (const FBranch& Branch : Grow(Kind))
			{
				if (Branch.To.Z < 30.f || Branch.Thin > 1.9f) { continue; }
				for (int32 Leaf = 0; Leaf < 46; ++Leaf)
				{
					const FVector3f Root = FMath::Lerp(Branch.From, Branch.To, Random.FRandRange(0.2f, 1.1f)) + FVector3f(Random.GetUnitVector()) * Random.FRandRange(0.f, 5.f);
					const FVector3f Along = (FVector3f(Random.GetUnitVector()) + FVector3f(0.f, 0.f, -0.35f)).GetSafeNormal();
					const FVector3f Side = FVector3f::CrossProduct(Along, FVector3f(Random.GetUnitVector())).GetSafeNormal();
					const FVector3f Face = FVector3f::CrossProduct(Along, Side);
					const float Long = Random.FRandRange(2.2f, 4.4f);
					const float Wide = Long * 0.3f;
					const FVector3f At[4] = { Root, Root + Along * Long * 0.5f + Side * Wide, Root + Along * Long, Root + Along * Long * 0.5f - Side * Wide };
					// Lit like the outside of the crown instead of leaf by leaf.
					const FVector3f Soft = (Face * (Face.Z < 0.f ? -0.6f : 0.6f) + (Root - FVector3f(0.f, 0.f, 45.f)).GetSafeNormal()).GetSafeNormal();
					const FVector3f Up[4] = { Soft, Soft, Soft, Soft };
					Quad(At, Up);
					const FVector3f Under[4] = { At[3], At[2], At[1], At[0] };
					const FVector3f Down[4] = { -Soft, -Soft, -Soft, -Soft };
					Quad(Under, Down);
				}
			}
		}

		// --- What they wear ---

		const TCHAR* const HideCode = TEXT(R"(
struct FHide
{
	float Hash(float3 Q) { Q = frac(Q * 0.3183099 + 0.1); Q *= 17.0; return frac(Q.x * Q.y * Q.z * (Q.x + Q.y + Q.z)); }
	float Noise(float3 Q)
	{
		float3 I = floor(Q), F = frac(Q);
		F = F * F * (3.0 - 2.0 * F);
		return lerp(lerp(lerp(Hash(I), Hash(I + float3(1,0,0)), F.x), lerp(Hash(I + float3(0,1,0)), Hash(I + float3(1,1,0)), F.x), F.y),
			lerp(lerp(Hash(I + float3(0,0,1)), Hash(I + float3(1,0,1)), F.x), lerp(Hash(I + float3(0,1,1)), Hash(I + float3(1,1,1)), F.x), F.y), F.z);
	}
	// Scales: how far it is to the nearest of some scattered points, and to the one after that.
	float2 Scales(float3 Q)
	{
		float3 I = floor(Q), F = frac(Q);
		float A = 9.0, B = 9.0;
		for (int X = -1; X <= 1; X++) for (int Y = -1; Y <= 1; Y++) for (int Z = -1; Z <= 1; Z++)
		{
			float3 G = float3(X, Y, Z);
			float3 H = I + G;
			float3 R = G + float3(Hash(H), Hash(H + 19.0), Hash(H + 37.0)) - F;
			float D = dot(R, R);
			if (D < A) { B = A; A = D; } else if (D < B) { B = D; }
		}
		return sqrt(float2(A, B));
	}
	float Height(float3 Q) { float2 S = Scales(Q); return saturate((S.y - S.x) * 2.4) * 0.8 + Noise(Q * 3.1) * 0.3; }
} Hide;
float3 Q = P / Grain;
float Bump = Hide.Height(Q);
float2 E = float2(0.12, 0.0);
float3 Slope = float3(Hide.Height(Q + E.xyy), Hide.Height(Q + E.yxy), Hide.Height(Q + E.yyx)) - Bump;
float Horny = smoothstep(-0.6, 0.6, dot(P, Horn.xyz) - Horn.w);
float3 N = normalize(Facing);
OutNormal = normalize(N - TransformLocalVectorToWorld(Parameters, Slope / 0.12) * Relief * (1.0 - Horny) * (1.0 - Metal));
float Large = Hide.Noise(P * 0.045) * 0.6 + Hide.Noise(P * 0.13 + 5.0) * 0.4;
float3 C = Color.rgb * lerp(0.5, 1.35, Large) * lerp(0.45, 1.1, Bump);
// The belly and whatever lies in shade are paler and redder.
C = lerp(C, C * float3(1.25, 0.98, 0.86), saturate(-N.z * 0.7));
C = lerp(C, float3(0.42, 0.34, 0.22) * lerp(0.45, 1.1, Hide.Noise(P * float3(0.5, 0.5, 1.6))), Horny);
float3 Plate = Color.rgb * lerp(0.7, 1.15, Hide.Noise(P * 1.3)) * lerp(1.0, 0.45, smoothstep(0.62, 0.8, Hide.Noise(P * 0.4 + 3.0)));
C = lerp(C, Plate, Metal);
OutRough = lerp(lerp(0.78 - 0.3 * Bump * Slick, 0.32, Horny), 0.42 + 0.3 * Hide.Noise(P * 0.8), Metal);
OutGlow = Flash * float3(0.9, 0.35, 0.18);
return C;
)");

		const TCHAR* const LeafCode = TEXT(R"(
float A = frac(sin(dot(floor(P * 0.35), float3(12.9898, 78.233, 37.719))) * 43758.5453);
return Color.rgb * lerp(0.45, 1.5, A) * lerp(float3(1, 1, 1), float3(1.2, 0.7, 0.8), saturate(P.z / 100.0));
)");

		UMaterialExpression* Local(UMaterial& Material)
		{
			UMaterialExpressionLocalPosition* Place = Add<UMaterialExpressionLocalPosition>(Material, -1200, 300);
			Place->LocalOrigin = ELocalPositionOrigin::Primitive;
			return Place;
		}

		void MakeHide()
		{
			UMaterial* Material = Fresh<UMaterial>(TEXT("M_Hide"));
			Material->bTangentSpaceNormal = false;
			UMaterialExpressionCustom* Code = Add<UMaterialExpressionCustom>(*Material, -400, 0);
			Code->Description = TEXT("Hide, horn and harness");
			Code->Code = HideCode;
			Code->OutputType = CMOT_Float3;
			Code->Inputs.Reset();
			for (const TPair<const TCHAR*, ECustomMaterialOutputType>& Out : { TPair<const TCHAR*, ECustomMaterialOutputType>(TEXT("OutNormal"), CMOT_Float3), TPair<const TCHAR*, ECustomMaterialOutputType>(TEXT("OutRough"), CMOT_Float1), TPair<const TCHAR*, ECustomMaterialOutputType>(TEXT("OutGlow"), CMOT_Float3) })
			{
				FCustomOutput& Output = Code->AdditionalOutputs.AddDefaulted_GetRef();
				Output.OutputName = Out.Key;
				Output.OutputType = Out.Value;
			}
			Feed(*Code, TEXT("P"), Local(*Material));
			Feed(*Code, TEXT("Facing"), Add<UMaterialExpressionVertexNormalWS>(*Material, -1200, 420));
			Feed(*Code, TEXT("Color"), Colour(*Material, TEXT("Color"), FLinearColor(0.2f, 0.12f, 0.08f)));
			// A direction, and how far along it the horn begins.
			UMaterialExpression* Horn = Colour(*Material, TEXT("Horn"), FLinearColor(0.f, 0.f, 0.f, 1000.f));
			Feed(*Code, TEXT("Horn"), Horn, 5);
			for (const TPair<const TCHAR*, float>& Value : { TPair<const TCHAR*, float>(TEXT("Grain"), 2.2f), TPair<const TCHAR*, float>(TEXT("Relief"), 0.35f), TPair<const TCHAR*, float>(TEXT("Slick"), 0.6f), TPair<const TCHAR*, float>(TEXT("Metal"), 0.f), TPair<const TCHAR*, float>(TEXT("Flash"), 0.f) })
			{
				Feed(*Code, Value.Key, Number(*Material, Value.Key, Value.Value));
			}
			Code->RebuildOutputs();
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, FString(), MP_BaseColor);
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, TEXT("OutNormal"), MP_Normal);
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, TEXT("OutRough"), MP_Roughness);
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, TEXT("OutGlow"), MP_EmissiveColor);
			UMaterialEditingLibrary::ConnectMaterialProperty(Number(*Material, TEXT("Metal"), 0.f), FString(), MP_Metallic);
			Finish(*Material);
		}

		void MakeLeaves()
		{
			UMaterial* Material = Fresh<UMaterial>(TEXT("M_Leaves"));
			Material->SetShadingModel(MSM_TwoSidedFoliage);
			UMaterialExpressionCustom* Code = Add<UMaterialExpressionCustom>(*Material, -400, 0);
			Code->Description = TEXT("Leaves");
			Code->Code = LeafCode;
			Code->OutputType = CMOT_Float3;
			Code->Inputs.Reset();
			Feed(*Code, TEXT("P"), Local(*Material));
			Feed(*Code, TEXT("Color"), Colour(*Material, TEXT("Color"), FLinearColor(0.16f, 0.012f, 0.012f)));
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, FString(), MP_BaseColor);
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, FString(), MP_SubsurfaceColor);
			UMaterialEditingLibrary::ConnectMaterialProperty(Number(*Material, TEXT("Rough"), 0.75f), FString(), MP_Roughness);
			Finish(*Material);
		}

		void MakeKind(const TCHAR* Name, const FLinearColor& Tint, float Grain, float Relief, float Slick)
		{
			UMaterialInstanceConstant* Kind = Fresh<UMaterialInstanceConstant>(Name);
			Kind->SetParentEditorOnly(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Surfaces/M_Hide.M_Hide")));
			Kind->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Color")), Tint);
			Kind->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Grain")), Grain);
			Kind->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Relief")), Relief);
			Kind->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Slick")), Slick);
			Kind->PostEditChange();
			SpectreContentPipeline::SaveAsset(*Kind);
		}

		template <typename AssetClass>
		AssetClass* Kept(const TCHAR* Path) { return LoadObject<AssetClass>(nullptr, Path); }
	}

	bool Build(bool bRebuild)
	{
		if (bRebuild || !Existing<UMaterial>(TEXT("M_Hide"))) { MakeHide(); }
		if (bRebuild || !Existing<UMaterial>(TEXT("M_Leaves"))) { MakeLeaves(); }
		if (bRebuild || !Existing<UMaterialInstanceConstant>(TEXT("MI_HideHutt"))) { MakeKind(TEXT("MI_HideHutt"), FLinearColor(0.2f, 0.165f, 0.09f), 2.2f, 0.1f, 1.f); }
		if (bRebuild || !Existing<UMaterialInstanceConstant>(TEXT("MI_LeavesSwamp")))
		{
			UMaterialInstanceConstant* Drab = Fresh<UMaterialInstanceConstant>(TEXT("MI_LeavesSwamp"));
			Drab->SetParentEditorOnly(GetLeaves());
			Drab->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Color")), FLinearColor(0.055f, 0.075f, 0.018f));
			Drab->PostEditChange();
			SpectreContentPipeline::SaveAsset(*Drab);
		}
		if (bRebuild || !Existing<UMaterialInstanceConstant>(TEXT("MI_BarkRed"))) { MakeKind(TEXT("MI_BarkRed"), FLinearColor(0.055f, 0.032f, 0.028f), 1.1f, 0.7f, 0.f); }
		if (!bRebuild && FPackageName::DoesPackageExist(TEXT("/Game/Kit/SM_Cruiser")) && FPackageName::DoesPackageExist(TEXT("/Game/Kit/SM_TreeCrown1"))) { return true; }
		SpectreMeshKit::ForgetSaved();
		Sculpt(TEXT("SM_RancorTorso"), { -36.f, -64.f, -30.f }, { 76.f, 64.f, 86.f }, 1.5f, Torso);
		Sculpt(TEXT("SM_RancorSkull"), { -18.f, -26.f, -18.f }, { 46.f, 26.f, 24.f }, 0.7f, Skull);
		Sculpt(TEXT("SM_RancorJaw"), { -12.f, -24.f, -18.f }, { 46.f, 24.f, 14.f }, 0.7f, Jaw);
		Sculpt(TEXT("SM_RancorUpperArm"), { -22.f, -22.f, -70.f }, { 24.f, 22.f, 66.f }, 1.4f, UpperArm);
		Sculpt(TEXT("SM_RancorForearm"), { -28.f, -22.f, -68.f }, { 20.f, 22.f, 66.f }, 1.4f, Forearm);
		Sculpt(TEXT("SM_RancorHand"), { -10.f, -26.f, -22.f }, { 56.f, 26.f, 12.f }, 0.7f, Hand);
		Sculpt(TEXT("SM_RancorHaunch"), { -24.f, -24.f, -72.f }, { 30.f, 24.f, 66.f }, 1.5f, Haunch);
		Sculpt(TEXT("SM_RancorShank"), { -26.f, -20.f, -66.f }, { 20.f, 20.f, 64.f }, 1.4f, Shank);
		Sculpt(TEXT("SM_RancorFoot"), { -18.f, -20.f, -12.f }, { 44.f, 20.f, 14.f }, 0.8f, Foot);
		Sculpt(TEXT("SM_RancorSaddle"), { -32.f, -40.f, -26.f }, { 24.f, 40.f, 28.f }, 0.45f, Saddle);
		Sculpt(TEXT("SM_Hutt"), { -170.f, -90.f, -6.f }, { 140.f, 120.f, 190.f }, 3.f, Hutt);
		Sculpt(TEXT("SM_GhostShip"), { -192.f, -172.f, -26.f }, { 258.f, 172.f, 40.f }, 1.3f, GhostShip);
		Sculpt(TEXT("SM_Cruiser"), { -236.f, -120.f, -20.f }, { 228.f, 120.f, 86.f }, 1.1f, Cruiser);
		Sculpt(TEXT("SM_Freighter"), { -144.f, -44.f, -18.f }, { 128.f, 44.f, 34.f }, 0.9f, Freighter);
		for (int32 Kind = 0; Kind < 2; ++Kind)
		{
			const TArray<FBranch> Branches = Grow(Kind);
			Sculpt(*FString::Printf(TEXT("SM_TreeTrunk%d"), Kind), { -46.f, -46.f, -8.f }, { 46.f, 46.f, 104.f }, 0.8f, [&Branches](const FVector3f& P)
			{
				float D = 1000.f;
				for (const FBranch& Branch : Branches) { D = Blend(D, Limb(P, Branch.From, Branch.To, Branch.Thick, Branch.Thin), 1.6f); }
				return D + Lumps(P * FVector3f(1.f, 1.f, 0.3f), 2.4f, 0.5f);
			});
			SpectreMeshKit::Make(FString::Printf(TEXT("SM_TreeCrown%d"), Kind), true, [Kind](FQuadSink Quad) { DrawCrown(Quad, Kind); });
		}
		return true;
	}

	UStaticMesh* GetCruiser() { return Kept<UStaticMesh>(TEXT("/Game/Kit/SM_Cruiser.SM_Cruiser")); }
	UStaticMesh* GetFreighter() { return Kept<UStaticMesh>(TEXT("/Game/Kit/SM_Freighter.SM_Freighter")); }
	UStaticMesh* GetGhostShip() { return Kept<UStaticMesh>(TEXT("/Game/Kit/SM_GhostShip.SM_GhostShip")); }
	UStaticMesh* GetHutt() { return Kept<UStaticMesh>(TEXT("/Game/Kit/SM_Hutt.SM_Hutt")); }
	UMaterialInterface* GetHuttHide() { return Kept<UMaterialInterface>(TEXT("/Game/Surfaces/MI_HideHutt.MI_HideHutt")); }
	UStaticMesh* GetTrunk(int32 Kind) { return Kept<UStaticMesh>(Kind % 2 ? TEXT("/Game/Kit/SM_TreeTrunk1.SM_TreeTrunk1") : TEXT("/Game/Kit/SM_TreeTrunk0.SM_TreeTrunk0")); }
	UStaticMesh* GetCrown(int32 Kind) { return Kept<UStaticMesh>(Kind % 2 ? TEXT("/Game/Kit/SM_TreeCrown1.SM_TreeCrown1") : TEXT("/Game/Kit/SM_TreeCrown0.SM_TreeCrown0")); }
	UMaterialInterface* GetBark() { return Kept<UMaterialInterface>(TEXT("/Game/Surfaces/MI_BarkRed.MI_BarkRed")); }
	UMaterialInterface* GetDrabLeaves() { return Kept<UMaterialInterface>(TEXT("/Game/Surfaces/MI_LeavesSwamp.MI_LeavesSwamp")); }
	UMaterialInterface* GetLeaves() { return Kept<UMaterialInterface>(TEXT("/Game/Surfaces/M_Leaves.M_Leaves")); }
}
