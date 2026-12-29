// Star Wars: The Spectre - models the parts that the levels are dressed with.

#include "SpectreMeshKit.h"
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "MeshDescription.h"
#include "Misc/PackageName.h"
#include "PhysicsEngine/BodySetup.h"
#include "SpectreContentPipeline.h"
#include "StaticMeshAttributes.h"

namespace SpectreMeshKit
{
	namespace
	{
		TMap<FString, UStaticMesh*> Known;
		bool bFromScratch = false;

		/** Red is 0 on edges that get knocked, green is 0 in corners that stay dirty. */
		const FVector4f Face(1.f, 1.f, 1.f, 1.f);
		const FVector4f Edge(0.f, 1.f, 1.f, 1.f);
		const FVector4f Deep(1.f, 0.35f, 1.f, 1.f);

		struct FCorner
		{
			FVector3f At;
			FVector3f Up;
			FVector4f Coat = Face;
		};

		/** Draws triangles into a mesh description. Corners run counter-clockwise seen from outside. */
		class FPen
		{
		public:
			FPen() : Attributes(Mesh)
			{
				Attributes.Register();
				Attributes.GetVertexInstanceUVs().SetNumChannels(1);
				Group = Mesh.CreatePolygonGroup();
				Attributes.GetPolygonGroupMaterialSlotNames()[Group] = TEXT("Surface");
			}

			void Triangle(const FCorner& A, const FCorner& B, const FCorner& C)
			{
				const FVector3f Across = FVector3f::CrossProduct(B.At - A.At, C.At - A.At);
				if (Across.SizeSquared() < 1.e-8f) { return; }
				// Unreal winds the other way round.
				const bool bOutward = FVector3f::DotProduct(Across, A.Up + B.Up + C.Up) >= 0.f;
				const FCorner* Order[3] = { &A, bOutward ? &C : &B, bOutward ? &B : &C };
				TArray<FVertexInstanceID> Instances;
				for (const FCorner* Corner : Order)
				{
					const FVertexID Vertex = Point(Corner->At);
					const FVertexInstanceID Instance = Mesh.CreateVertexInstance(Vertex);
					Attributes.GetVertexInstanceNormals()[Instance] = Corner->Up.GetSafeNormal();
					Attributes.GetVertexInstanceColors()[Instance] = Corner->Coat;
					const FVector3f N = Across.GetAbs();
					const FVector2f Map = N.X >= N.Y && N.X >= N.Z ? FVector2f(Corner->At.Y, Corner->At.Z) : N.Y >= N.Z ? FVector2f(Corner->At.X, Corner->At.Z) : FVector2f(Corner->At.X, Corner->At.Y);
					Attributes.GetVertexInstanceUVs().Set(Instance, 0, Map / 100.f);
					Instances.Add(Instance);
				}
				if (Mesh.GetVertexInstanceVertex(Instances[0]) == Mesh.GetVertexInstanceVertex(Instances[1]) || Mesh.GetVertexInstanceVertex(Instances[1]) == Mesh.GetVertexInstanceVertex(Instances[2])
					|| Mesh.GetVertexInstanceVertex(Instances[0]) == Mesh.GetVertexInstanceVertex(Instances[2])) { return; }
				Mesh.CreatePolygon(Group, Instances);
			}

			void Quad(const FCorner& A, const FCorner& B, const FCorner& C, const FCorner& D)
			{
				Triangle(A, B, C);
				Triangle(A, C, D);
			}

			/** Saves what has been drawn. */
			UStaticMesh* Finish(const FString& Name, bool bThin = false)
			{
				UPackage* Package = CreatePackage(*(TEXT("/Game/Kit/") + Name));
				Package->MarkAsFullyLoaded();
				UStaticMesh* Asset = NewObject<UStaticMesh>(Package, *Name, RF_Public | RF_Standalone);
				Asset->GetStaticMaterials().Add(FStaticMaterial(UMaterial::GetDefaultMaterial(MD_Surface), TEXT("Surface"), TEXT("Surface")));
				Asset->SetNumSourceModels(1);
				FMeshBuildSettings& Settings = Asset->GetSourceModel(0).BuildSettings;
				Settings.bRecomputeNormals = false;
				Settings.bRecomputeTangents = true;
				Settings.bUseMikkTSpace = false;
				Settings.bRemoveDegenerates = true;
				Settings.bGenerateLightmapUVs = false;
				Asset->CreateMeshDescription(0, MoveTemp(Mesh));
				Asset->CommitMeshDescription(0);
				Asset->GetNaniteSettings().bEnabled = true;
				if (bThin) { Asset->GetNaniteSettings().ShapePreservation = ENaniteShapePreservation::PreserveArea; }
				Asset->CreateBodySetup();
				// Nothing in the kit is ever walked into: the levels keep the simple shapes they were played with.
				Asset->GetBodySetup()->CollisionTraceFlag = CTF_UseSimpleAsComplex;
				Asset->Build(true);
				Asset->PostEditChange();
				SpectreContentPipeline::SaveAsset(*Asset);
				return Asset;
			}

		private:
			FVertexID Point(const FVector3f& At)
			{
				const FIntVector Key(FMath::RoundToInt32(At.X * 200.f), FMath::RoundToInt32(At.Y * 200.f), FMath::RoundToInt32(At.Z * 200.f));
				if (const FVertexID* Found = Points.Find(Key)) { return *Found; }
				const FVertexID Vertex = Mesh.CreateVertex();
				Attributes.GetVertexPositions()[Vertex] = At;
				Points.Add(Key, Vertex);
				return Vertex;
			}

			FMeshDescription Mesh;
			FStaticMeshAttributes Attributes;
			FPolygonGroupID Group;
			TMap<FIntVector, FVertexID> Points;
		};

		UStaticMesh* Recall(const FString& Name, TFunctionRef<void(FPen&)> Draw, bool bThin = false)
		{
			if (UStaticMesh** Found = Known.Find(Name)) { return *Found; }
			const FString Package = TEXT("/Game/Kit/") + Name;
			UStaticMesh* Mesh = !bFromScratch && FPackageName::DoesPackageExist(Package) ? LoadObject<UStaticMesh>(nullptr, *(Package + TEXT(".") + Name)) : nullptr;
			if (!Mesh)
			{
				FPen Pen;
				Draw(Pen);
				Mesh = Pen.Finish(Name, bThin);
			}
			Mesh->AddToRoot();
			Known.Add(Name, Mesh);
			return Mesh;
		}

		/** Sizes grow in steps, so that one mesh serves for everything of about that size. */
		int32 ToStep(double Size, double Step = 1.45) { return FMath::RoundToInt32(FMath::Loge(FMath::Max(Size, 0.4)) / FMath::Loge(Step)); }
		double FromStep(int32 Index, double Step = 1.45) { return FMath::Pow(Step, static_cast<double>(Index)); }

		void DrawBox(FPen& Pen, const FVector3f& Half, float Bevel)
		{
			// Every corner of the box has one point on each of the three faces that meet there.
			auto Point = [&](int32 Corner, int32 Axis, const FVector4f& Coat)
			{
				FVector3f At, Up(0.f);
				for (int32 Index = 0; Index < 3; ++Index)
				{
					const float Side = (Corner >> Index) & 1 ? 1.f : -1.f;
					At[Index] = Side * (Half[Index] - (Index == Axis ? 0.f : Bevel));
					if (Index == Axis) { Up[Index] = Side; }
				}
				return FCorner{ At, Up, Coat };
			};
			for (int32 Axis = 0; Axis < 3; ++Axis)
			{
				const int32 U = 1 << ((Axis + 1) % 3), V = 1 << ((Axis + 2) % 3);
				for (const int32 Side : { 0, 1 << Axis })
				{
					Pen.Quad(Point(Side, Axis, Face), Point(Side | U, Axis, Face), Point(Side | U | V, Axis, Face), Point(Side | V, Axis, Face));
				}
				// The four edges that run along this axis.
				const int32 AxisU = (Axis + 1) % 3, AxisV = (Axis + 2) % 3;
				for (const int32 Sides : { 0, U, V, U | V })
				{
					Pen.Quad(Point(Sides, AxisU, Edge), Point(Sides | (1 << Axis), AxisU, Edge), Point(Sides | (1 << Axis), AxisV, Edge), Point(Sides, AxisV, Edge));
				}
			}
			for (int32 Corner = 0; Corner < 8; ++Corner) { Pen.Triangle(Point(Corner, 0, Edge), Point(Corner, 1, Edge), Point(Corner, 2, Edge)); }
		}

		struct FRim { float Radius; float Z; FVector4f Coat = Face; };

		/** Turns a line around Z. Lines that meet at a sharp angle stay sharp. */
		void Turn(FPen& Pen, const TArray<FRim>& Line, int32 Sides, TFunctionRef<float(float)> Swell = [](float) { return 1.f; })
		{
			for (int32 Index = 0; Index + 1 < Line.Num(); ++Index)
			{
				auto Slope = [&](int32 At) { const FVector2f Along(Line[At + 1].Radius - Line[At].Radius, Line[At + 1].Z - Line[At].Z); return FVector2f(Along.Y, -Along.X).GetSafeNormal(); };
				const FVector2f Own = Slope(Index);
				auto Shared = [&](int32 Other) { if (Other < 0 || Other + 1 >= Line.Num()) { return Own; } const FVector2f There = Slope(Other); return FVector2f::DotProduct(Own, There) > 0.75f ? (Own + There).GetSafeNormal() : Own; };
				const FVector2f First = Shared(Index - 1), Second = Shared(Index + 1);
				for (int32 Side = 0; Side < Sides; ++Side)
				{
					auto At = [&](const FRim& Rim, const FVector2f& Up, int32 Turned)
					{
						const float Angle = UE_TWO_PI * Turned / Sides;
						const float Radius = Rim.Radius * Swell(Angle);
						return FCorner{ FVector3f(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, Rim.Z), FVector3f(FMath::Cos(Angle) * Up.X, FMath::Sin(Angle) * Up.X, Up.Y), Rim.Coat };
					};
					Pen.Quad(At(Line[Index], First, Side), At(Line[Index], First, Side + 1), At(Line[Index + 1], Second, Side + 1), At(Line[Index + 1], Second, Side));
				}
			}
		}

		/** Pulls an outline, given in Y and Z, along X. */
		void Pull(FPen& Pen, const TArray<FVector2f>& Line, float Length)
		{
			for (int32 Index = 0; Index < Line.Num(); ++Index)
			{
				const FVector2f A = Line[Index], B = Line[(Index + 1) % Line.Num()];
				const FVector2f Along = (B - A).GetSafeNormal();
				const FVector3f Up(0.f, Along.Y, -Along.X);
				const bool bNarrow = (B - A).Size() < 3.f;
				const FVector4f Coat = bNarrow ? Edge : Face;
				Pen.Quad({ FVector3f(0.f, A.X, A.Y), Up, Coat }, { FVector3f(Length, A.X, A.Y), Up, Coat }, { FVector3f(Length, B.X, B.Y), Up, Coat }, { FVector3f(0.f, B.X, B.Y), Up, Coat });
			}
			for (const float X : { 0.f, Length })
			{
				const FVector3f Up(X > 0.f ? 1.f : -1.f, 0.f, 0.f);
				for (int32 Index = 1; Index + 1 < Line.Num(); ++Index)
				{
					Pen.Triangle({ FVector3f(X, Line[0].X, Line[0].Y), Up }, { FVector3f(X, Line[Index].X, Line[Index].Y), Up }, { FVector3f(X, Line[Index + 1].X, Line[Index + 1].Y), Up });
				}
			}
		}

		/** A tube along a curve. */
		void Tube(FPen& Pen, TFunctionRef<FVector3f(float)> Curve, float Radius, int32 Pieces, int32 Sides)
		{
			auto Ring = [&](int32 Piece, int32 Side)
			{
				const float T = static_cast<float>(Piece) / Pieces;
				const FVector3f Along = (Curve(FMath::Min(T + 0.01f, 1.f)) - Curve(FMath::Max(T - 0.01f, 0.f))).GetSafeNormal();
				const FVector3f Right(0.f, 1.f, 0.f);
				const FVector3f Up = FVector3f::CrossProduct(Along, Right).GetSafeNormal();
				const float Angle = UE_TWO_PI * Side / Sides;
				const FVector3f Out = Right * FMath::Cos(Angle) + Up * FMath::Sin(Angle);
				return FCorner{ Curve(T) + Out * Radius, Out };
			};
			for (int32 Piece = 0; Piece < Pieces; ++Piece)
			{
				for (int32 Side = 0; Side < Sides; ++Side) { Pen.Quad(Ring(Piece, Side), Ring(Piece + 1, Side), Ring(Piece + 1, Side + 1), Ring(Piece, Side + 1)); }
			}
		}

		/** A cube, blown up a little and then broken: flat faces with crags, that still fill the space of a box. */
		void DrawRock(FPen& Pen, int32 Seed)
		{
			constexpr int32 Cells = 36;
			const FVector Offset(Seed * 17.3, Seed * 5.1, Seed * 9.7);
			// Broken along flat planes, as stone is.
			TArray<FPlane> Cuts;
			FRandomStream Random(Seed * 91);
			for (int32 Cut = 0; Cut < 22; ++Cut) { Cuts.Add(FPlane(Random.VRand(), Random.FRandRange(0.43f, 0.6f))); }
			auto Shape = [&](const FVector& On)
			{
				const FVector Round = On.GetSafeNormal() * 0.72;
				FVector At = FMath::Lerp(On * 0.56, Round, 0.5);
				double Amount = 0.0, Weight = 0.05;
				for (double Scale = 2.3; Scale < 28.0; Scale *= 2.2)
				{
					Amount += Weight * (0.35 - FMath::Abs(FMath::PerlinNoise3D(On * Scale + Offset)));
					Weight *= 0.5;
				}
				for (const FPlane& Cut : Cuts)
				{
					const double Over = FVector::DotProduct(At, FVector(Cut)) - Cut.W;
					if (Over > 0.0) { At -= FVector(Cut) * Over * 0.94; }
				}
				return (At + On.GetSafeNormal() * Amount) * 100.0;
			};
			for (int32 Side = 0; Side < 6; ++Side)
			{
				const int32 Axis = Side / 2;
				const double Sign = Side & 1 ? 1.0 : -1.0;
				auto Place = [&](double U, double V)
				{
					FVector On;
					On[Axis] = Sign;
					On[(Axis + 1) % 3] = U * 2.0 - 1.0;
					On[(Axis + 2) % 3] = V * 2.0 - 1.0;
					return On;
				};
				auto Corner = [&](int32 U, int32 V)
				{
					const double SU = static_cast<double>(U) / Cells, SV = static_cast<double>(V) / Cells, Small = 0.35 / Cells;
					const FVector At = Shape(Place(SU, SV));
					FVector Up = FVector::CrossProduct(Shape(Place(SU + Small, SV)) - Shape(Place(SU - Small, SV)), Shape(Place(SU, SV + Small)) - Shape(Place(SU, SV - Small))).GetSafeNormal();
					if (FVector::DotProduct(Up, At) < 0.0) { Up = -Up; }
					// Across the edge of the cube both sides have to agree.
					if (U == 0 || V == 0 || U == Cells || V == Cells) { Up = (Up + At.GetSafeNormal()).GetSafeNormal(); }
					return FCorner{ FVector3f(At), FVector3f(Up) };
				};
				for (int32 U = 0; U < Cells; ++U)
				{
					for (int32 V = 0; V < Cells; ++V) { Pen.Quad(Corner(U, V), Corner(U + 1, V), Corner(U + 1, V + 1), Corner(U, V + 1)); }
				}
			}
		}

		void DrawBanner(FPen& Pen)
		{
			constexpr int32 Across = 24, Down = 30;
			auto Hang = [](float U, float V)
			{
				const float Fold = FMath::Sin(U * UE_TWO_PI * 3.f + V * 0.8f) * (0.6f + V * 2.6f) + FMath::Sin(U * UE_TWO_PI * 1.3f + 1.f) * V * 2.f;
				// The lower edge ends in a point.
				const float Length = 200.f - 26.f * FMath::Abs(U - 0.5f) * 2.f;
				return FVector3f((U - 0.5f) * (100.f - 3.f * V), 5.f + Fold, -V * Length);
			};
			for (const float Side : { 1.f, -1.f })
			{
				auto Corner = [&](int32 X, int32 Y)
				{
					const float U = static_cast<float>(X) / Across, V = static_cast<float>(Y) / Down;
					const FVector3f Up = FVector3f::CrossProduct(Hang(U, V + 0.01f) - Hang(U, V), Hang(U + 0.01f, V) - Hang(U, V)).GetSafeNormal();
					const float Out = Up.Y >= 0.f ? Side : -Side;
					return FCorner{ Hang(U, V) + FVector3f(0.f, Side * 0.25f, 0.f), Up * Out };
				};
				for (int32 X = 0; X < Across; ++X) { for (int32 Y = 0; Y < Down; ++Y) { Pen.Quad(Corner(X, Y), Corner(X + 1, Y), Corner(X + 1, Y + 1), Corner(X, Y + 1)); } }
			}
		}

		void DrawGrass(FPen& Pen)
		{
			FRandomStream Random(23);
			for (int32 Blade = 0; Blade < 46; ++Blade)
			{
				const float Turned = Blade * 2.399f, Away = 26.f * FMath::Sqrt(Blade / 46.f);
				const float Rise = Random.FRandRange(42.f, 100.f), Lean = Random.FRandRange(8.f, 46.f), Width = Random.FRandRange(1.1f, 2.2f);
				const FVector3f Out(FMath::Cos(Turned), FMath::Sin(Turned), 0.f), Wide(-Out.Y, Out.X, 0.f), Foot = Out * Away;
				auto Rib = [&](float T) { return Foot + Out * (Lean * T * T) + FVector3f(0.f, 0.f, Rise * T * (1.f - 0.18f * T)); };
				constexpr int32 Pieces = 4;
				for (int32 Piece = 0; Piece < Pieces; ++Piece)
				{
					const float A = static_cast<float>(Piece) / Pieces, B = static_cast<float>(Piece + 1) / Pieces;
					const FVector3f WA = Wide * Width * (1.f - A), WB = Wide * Width * (1.02f - B);
					// Lit like the ground it grows from, so that a tuft does not flicker between light and dark blades.
					const FVector3f Up = (FVector3f(0.f, 0.f, 1.f) + Out * 0.35f).GetSafeNormal();
					Pen.Quad({ Rib(A) - WA, Up }, { Rib(B) - WB, Up }, { Rib(B) + WB, Up }, { Rib(A) + WA, Up });
					Pen.Quad({ Rib(A) + WA, Up }, { Rib(B) + WB, Up }, { Rib(B) - WB, Up }, { Rib(A) - WA, Up });
				}
			}
		}

		void DrawFern(FPen& Pen)
		{
			FRandomStream Random(11);
			for (int32 Leaf = 0; Leaf < 26; ++Leaf)
			{
				const float Turned = Leaf * 2.399f;
				const float Rise = Random.FRandRange(45.f, 100.f), Reach = Random.FRandRange(22.f, 58.f), Width = Random.FRandRange(3.5f, 7.f);
				const FVector3f Out(FMath::Cos(Turned), FMath::Sin(Turned), 0.f), Wide(-Out.Y, Out.X, 0.f);
				auto Rib = [&](float T) { return Out * (Reach * T * T + 3.f) + FVector3f(0.f, 0.f, Rise * (1.7f * T - 0.95f * T * T)); };
				constexpr int32 Pieces = 7;
				for (int32 Piece = 0; Piece < Pieces; ++Piece)
				{
					const float A = static_cast<float>(Piece) / Pieces, B = static_cast<float>(Piece + 1) / Pieces;
					auto Half = [&](float T) { return Width * FMath::Sin(UE_PI * FMath::Pow(T, 0.7f) * 0.97f + 0.05f); };
					for (const float Side : { 1.f, -1.f })
					{
						const FVector3f Up = FVector3f::CrossProduct(Rib(B) - Rib(A), Wide).GetSafeNormal() * -Side;
						for (const float Wing : { 1.f, -1.f })
						{
							// Each half of a leaf droops from its rib.
							auto Tip = [&](float T) { return Rib(T) + Wide * Wing * Half(T) - FVector3f(0.f, 0.f, Half(T) * 0.35f); };
							Pen.Quad({ Rib(A), Up + Wide * Wing * 0.3f * Side }, { Rib(B), Up + Wide * Wing * 0.3f * Side }, { Tip(B), Up + Wide * Wing * 0.4f * Side }, { Tip(A), Up + Wide * Wing * 0.4f * Side });
						}
					}
				}
			}
		}
	}

	void ForgetSaved() { bFromScratch = true; }

	UStaticMesh* Box(const FVector& Size, FTransform& OutFit)
	{
		// The longest side of the mesh is always along X, the shortest along Z: turning it saves many meshes.
		int32 Order[3] = { 0, 1, 2 };
		Algo::Sort(Order, [&Size](int32 A, int32 B) { return Size[A] > Size[B]; });
		int32 Steps[3];
		// Stretching along the longest side shows the least.
		const double Coarse[3] = { 2.2, 1.8, 1.45 };
		FVector Sizes, Scale;
		for (int32 Index = 0; Index < 3; ++Index)
		{
			Steps[Index] = ToStep(Size[Order[Index]], Coarse[Index]);
			Sizes[Index] = FromStep(Steps[Index], Coarse[Index]);
			Scale[Index] = Size[Order[Index]] / Sizes[Index];
		}
		FVector AxisX(0.0), AxisY(0.0);
		AxisX[Order[0]] = 1.0;
		AxisY[Order[1]] = 1.0;
		OutFit = FTransform(FRotationMatrix::MakeFromXY(AxisX, AxisY).ToQuat(), FVector::ZeroVector, Scale);
		return Recall(FString::Printf(TEXT("SM_Box_%d_%d_%d"), Steps[0], Steps[1], Steps[2]).Replace(TEXT("-"), TEXT("m")), [&](FPen& Pen)
		{
			DrawBox(Pen, FVector3f(Sizes * 0.5), FMath::Clamp(static_cast<float>(Sizes.Z) * 0.09f, 0.08f, 2.2f));
		});
	}

	UStaticMesh* Drum(float Radius, float Height, FTransform& OutFit)
	{
		const int32 Wide = ToStep(Radius), High = ToStep(Height);
		const float R = FromStep(Wide), H = FromStep(High);
		OutFit = FTransform(FQuat::Identity, FVector::ZeroVector, FVector(Radius / R, Radius / R, Height / H));
		return Recall(FString::Printf(TEXT("SM_Drum_%d_%d"), Wide, High).Replace(TEXT("-"), TEXT("m")), [&](FPen& Pen)
		{
			const float Bevel = FMath::Clamp(FMath::Min(R, H * 0.5f) * 0.12f, 0.08f, 2.2f);
			const int32 Sides = R > 60.f ? 48 : R > 12.f ? 32 : R > 3.f ? 20 : 12;
			Turn(Pen, { { 0.f, -H / 2.f }, { R - Bevel, -H / 2.f }, { R, -H / 2.f + Bevel, Edge }, { R, -H / 2.f + Bevel }, { R, H / 2.f - Bevel }, { R, H / 2.f - Bevel, Edge }, { R - Bevel, H / 2.f, Edge }, { R - Bevel, H / 2.f }, { 0.f, H / 2.f } }, Sides);
		});
	}

	UStaticMesh* Get(EShape Shape)
	{
		switch (Shape)
		{
		case EShape::Pipe: return Recall(TEXT("SM_Pipe"), [](FPen& Pen) { Tube(Pen, [](float T) { return FVector3f(T * 100.f, 0.f, 0.f); }, 10.f, 1, 20); });
		case EShape::Elbow: return Recall(TEXT("SM_Elbow"), [](FPen& Pen) { Tube(Pen, [](float T) { return FVector3f(22.f * FMath::Sin(T * UE_HALF_PI), 0.f, 22.f * (1.f - FMath::Cos(T * UE_HALF_PI))); }, 10.f, 8, 20); });
		case EShape::Cable: return Recall(TEXT("SM_Cable"), [](FPen& Pen) { Tube(Pen, [](float T) { return FVector3f(T * 200.f, 0.f, 80.f * (T * T - T)); }, 1.4f, 16, 8); });
		case EShape::Cornice: return Recall(TEXT("SM_Cornice"), [](FPen& Pen) { Pull(Pen, { { 0.f, 0.f }, { 4.f, 0.f }, { 5.f, 1.f }, { 5.f, 5.f }, { 7.f, 6.5f }, { 10.f, 9.f }, { 13.f, 12.5f }, { 14.5f, 16.f }, { 17.f, 16.f }, { 18.f, 17.f }, { 18.f, 19.f }, { 20.f, 20.f }, { 20.f, 24.f }, { 0.f, 24.f } }, 100.f); });
		case EShape::Skirting: return Recall(TEXT("SM_Skirting"), [](FPen& Pen) { Pull(Pen, { { 0.f, 0.f }, { 12.f, 0.f }, { 12.f, 14.f }, { 11.f, 15.f }, { 8.f, 16.f }, { 7.f, 18.f }, { 7.f, 25.f }, { 5.5f, 27.5f }, { 3.f, 30.f }, { 0.f, 30.f } }, 100.f); });
		case EShape::Girder: return Recall(TEXT("SM_Girder"), [](FPen& Pen)
		{
			// An I, given as three slabs so that every outline stays convex.
			Pull(Pen, { { -10.f, 0.f }, { 10.f, 0.f }, { 10.f, 3.f }, { -10.f, 3.f } }, 100.f);
			Pull(Pen, { { -1.6f, 3.f }, { 1.6f, 3.f }, { 1.6f, 21.f }, { -1.6f, 21.f } }, 100.f);
			Pull(Pen, { { -10.f, 21.f }, { 10.f, 21.f }, { 10.f, 24.f }, { -10.f, 24.f } }, 100.f);
		});
		case EShape::FlutedShaft: return Recall(TEXT("SM_FlutedShaft"), [](FPen& Pen) { Turn(Pen, { { 50.f, 0.f }, { 49.f, 40.f }, { 46.f, 100.f } }, 160, [](float Angle) { return 1.f - 0.055f * FMath::Pow(FMath::Abs(FMath::Sin(Angle * 10.f)), 0.6f); }); });
		case EShape::Barrel: return Recall(TEXT("SM_Barrel"), [](FPen& Pen) { Turn(Pen, { { 0.f, 0.f }, { 31.f, 0.f }, { 33.f, 2.f, Edge }, { 33.f, 5.f, Edge }, { 31.f, 7.f }, { 31.f, 31.f }, { 33.f, 32.5f, Edge }, { 33.f, 35.5f, Edge }, { 31.f, 37.f }, { 31.f, 63.f }, { 33.f, 64.5f, Edge }, { 33.f, 67.5f, Edge }, { 31.f, 69.f }, { 31.f, 93.f }, { 33.f, 95.f, Edge }, { 33.f, 99.f, Edge }, { 32.f, 100.f, Edge }, { 30.f, 100.f }, { 30.f, 97.f, Deep }, { 0.f, 97.f } }, 36); });
		case EShape::Urn: return Recall(TEXT("SM_Urn"), [](FPen& Pen) { Turn(Pen, { { 0.f, 0.f }, { 15.f, 0.f }, { 16.f, 2.f, Edge }, { 14.f, 5.f }, { 10.f, 9.f }, { 14.f, 16.f }, { 22.f, 28.f }, { 27.f, 42.f }, { 28.f, 54.f }, { 25.f, 67.f }, { 18.f, 77.f }, { 12.f, 84.f }, { 11.f, 90.f }, { 14.f, 96.f }, { 18.f, 99.f, Edge }, { 17.f, 100.f, Edge }, { 12.f, 97.f }, { 9.f, 90.f, Deep }, { 0.f, 88.f, Deep } }, 40); });
		case EShape::Bowl: return Recall(TEXT("SM_Bowl"), [](FPen& Pen) { Turn(Pen, { { 0.f, 0.f }, { 14.f, 1.f }, { 28.f, 8.f }, { 40.f, 20.f }, { 47.f, 34.f }, { 50.f, 48.f }, { 50.f, 50.f, Edge }, { 47.f, 50.f, Edge }, { 44.f, 35.f }, { 36.f, 22.f }, { 24.f, 12.f }, { 0.f, 6.f } }, 40); });
		case EShape::ColumnFoot: return Recall(TEXT("SM_ColumnFoot"), [](FPen& Pen) { Turn(Pen, { { 0.f, 0.f }, { 49.f, 0.f }, { 50.f, 1.f, Edge }, { 50.f, 7.f }, { 48.5f, 9.f, Edge }, { 46.f, 9.5f }, { 47.f, 12.f }, { 46.5f, 15.f }, { 44.f, 17.f }, { 41.f, 18.f, Deep }, { 41.5f, 20.f }, { 41.f, 23.f }, { 40.f, 24.f }, { 0.f, 24.f } }, 48); });
		case EShape::Ball: return Recall(TEXT("SM_Ball"), [](FPen& Pen) { TArray<FRim> Line; for (int32 Index = 0; Index <= 16; ++Index) { const float Angle = UE_PI * Index / 16.f; Line.Add({ 50.f * FMath::Sin(Angle), -50.f * FMath::Cos(Angle) }); } Turn(Pen, Line, 32); });
		case EShape::RockA: return Recall(TEXT("SM_RockA"), [](FPen& Pen) { DrawRock(Pen, 1); });
		case EShape::RockB: return Recall(TEXT("SM_RockB"), [](FPen& Pen) { DrawRock(Pen, 2); });
		case EShape::RockC: return Recall(TEXT("SM_RockC"), [](FPen& Pen) { DrawRock(Pen, 5); });
		case EShape::Banner: return Recall(TEXT("SM_Banner"), [](FPen& Pen) { DrawBanner(Pen); });
		case EShape::Fern: return Recall(TEXT("SM_Fern"), [](FPen& Pen) { DrawFern(Pen); });
		case EShape::Grass: return Recall(TEXT("SM_Grass"), [](FPen& Pen) { DrawGrass(Pen); });
		default: checkNoEntry(); return nullptr;
		}
	}

	UStaticMesh* Make(const FString& Name, bool bThin, TFunctionRef<void(FQuadSink)> Draw)
	{
		return Recall(Name, [&](FPen& Pen)
		{
			Draw([&Pen](const FVector3f (&At)[4], const FVector3f (&Up)[4]) { Pen.Quad({ At[0], Up[0] }, { At[1], Up[1] }, { At[2], Up[2] }, { At[3], Up[3] }); });
		}, bThin);
	}
}
