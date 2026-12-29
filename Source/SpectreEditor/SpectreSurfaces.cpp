// Star Wars: The Spectre - the project's materials: one physically based master, and the looks each kind of place is made of.

#include "SpectreSurfaces.h"
#include "Engine/Texture2D.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionComponentMask.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionLocalPosition.h"
#include "Materials/MaterialExpressionPreSkinnedNormal.h"
#include "Materials/MaterialExpressionPreSkinnedPosition.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureObjectParameter.h"
#include "Materials/MaterialExpressionTransform.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionVertexInterpolator.h"
#include "Materials/MaterialExpressionVertexNormalWS.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Misc/PackageName.h"
#include "SpectreContentPipeline.h"
#include "SpectreMaterialKit.h"
#include "SpectrePeople.h"

namespace SpectreSurfaces
{
	namespace
	{
		using namespace SpectreMaterialKit;
		using SpectreSurfaceSynth::ESurface;


		/** Projects three textures from three sides, so that no shape needs texture coordinates and nothing is ever stretched. */
		const TCHAR* const SurfaceCode = TEXT(R"(
float3 World = WSHackToFloat(GetWorldPosition(Parameters));
float3 Facing = normalize(Parameters.TangentToWorld[2]);
float3 P = lerp(World, Local, UseLocal);
float3 N = lerp(Facing, normalize(LocalNormal), UseLocal);
float3 Q = P / Tile;
float3 DX = ddx(Q), DY = ddy(Q);
float3 W = pow(abs(N), 8.0);
W /= W.x + W.y + W.z;
float3 Shade = 0, Offset = 0, Packed = 0;
BRANCH if (W.x > 0.02)
{
	float2 UV = float2(Q.y, -Q.z), A = float2(DX.y, -DX.z), B = float2(DY.y, -DY.z);
	float3 T = UnpackNormalMap(Texture2DSampleGrad(Norm, NormSampler, UV, A, B)).xyz;
	Shade += W.x * Texture2DSampleGrad(Diff, DiffSampler, UV, A, B).rgb;
	Packed += W.x * Texture2DSampleGrad(Mask, MaskSampler, UV, A, B).rgb;
	Offset += W.x * float3(0, T.x, -T.y);
}
BRANCH if (W.y > 0.02)
{
	float2 UV = float2(Q.x, -Q.z), A = float2(DX.x, -DX.z), B = float2(DY.x, -DY.z);
	float3 T = UnpackNormalMap(Texture2DSampleGrad(Norm, NormSampler, UV, A, B)).xyz;
	Shade += W.y * Texture2DSampleGrad(Diff, DiffSampler, UV, A, B).rgb;
	Packed += W.y * Texture2DSampleGrad(Mask, MaskSampler, UV, A, B).rgb;
	Offset += W.y * float3(T.x, 0, -T.y);
}
BRANCH if (W.z > 0.02)
{
	float2 UV = Q.xy, A = DX.xy, B = DY.xy;
	float3 T = UnpackNormalMap(Texture2DSampleGrad(Norm, NormSampler, UV, A, B)).xyz;
	Shade += W.z * Texture2DSampleGrad(Diff, DiffSampler, UV, A, B).rgb;
	Packed += W.z * Texture2DSampleGrad(Mask, MaskSampler, UV, A, B).rgb;
	Offset += W.z * float3(T.xy, 0);
}
// The same texture, seven times as large, breaks up the repeat. It also decides where dirt and water gather.
float2 Wide = (W.z > 0.5 ? Q.xy : float2(Q.x + Q.y, -Q.z)) * 0.143;
float Drift = dot(Texture2DSampleBias(Diff, DiffSampler, Wide + 0.37, 1.5).rgb, 0.3333);
float Patch = saturate((Drift - 0.17) * 3.2);
Shade *= 2.0 * lerp(0.82, 1.18, Patch);
float Edge = 1.0 - Coat.r;
float Bare = saturate((Edge * 1.5 + (Patch - 0.5) * 0.7 + (Packed.g - 0.5) * 0.6 - 0.55) * 2.6) * Wear * step(0.02, Edge);
float Metal = saturate(max(Packed.b, Bare * 0.9));
float3 Base = Shade * lerp(Tint, Under, saturate(Packed.b * CoatOnly + Bare));
float Rough = saturate(Packed.g * RoughScale - Bare * 0.12);
float Low = saturate(1.0 - (World.z - Ground) / 90.0) * step(Ground - 5.0, World.z) * saturate(1.0 - abs(Facing.z) * 1.4);
float Dirt = saturate((Low * 0.9 + (1.0 - Packed.r) * 0.8 + (1.0 - Coat.g) * 0.8) * (0.45 + 0.9 * (1.0 - Patch))) * Grime;
Base *= lerp(float3(1, 1, 1), float3(0.34, 0.29, 0.24), Dirt * 0.8);
Rough = saturate(Rough + Dirt * 0.22);
Metal *= 1.0 - Dirt * 0.6;
float Pool = Wet * saturate((0.62 - Patch) * 3.5) * saturate(Facing.z * 4.0 - 3.0);
Base *= lerp(1.0, 0.45, Pool);
Rough = lerp(Rough, 0.04, Pool * 0.95);
Offset *= Relief * (1.0 - Pool * 0.92);
float3 OffsetWorld = UseLocal > 0.5 ? TransformLocalVectorToWorld(Parameters, Offset) : Offset;
OutNormal = normalize(Facing + OffsetWorld);
OutRough = Rough;
OutMetal = Metal;
OutOpen = saturate(Packed.r * lerp(0.55, 1.0, Coat.g));
return Base;
)");

		/**
		 * Clothes for a bare body, cut by where a point lies on it before it is posed. The body faces +Y and stands along Z.
		 * Kind 0 is a wrapped tunic with a belt, 1 armour over cloth, 2 a machine, 3 a fitted uniform.
		 */
		const TCHAR* const OutfitCode = TEXT(R"(
float3 Q = P / Tall * 180.0;
float X = abs(Q.x);
float3 Facing = normalize(Parameters.TangentToWorld[2]);
float3 N = normalize(PN);
// The chest of a man is flattened by the vertices; the light has to know.
float Pecs = Male * smoothstep(106.0, 116.0, Q.z) * smoothstep(141.0, 135.0, Q.z) * smoothstep(17.5, 14.5, X) * smoothstep(-0.15, 0.12, N.y);
float Muscle = 0.16 * cos((Q.z - 121.0) * 0.42) * smoothstep(1.0, 4.0, X);
float3 Even = normalize(float3(Q.x * 0.045, 1.0, Muscle * step(118.0, Q.z)));
Facing = normalize(Facing + TransformLocalVectorToWorld(Parameters, (Even - N) * Pecs * 0.95));
float2 Reach = float2(X - 16.0, 146.0 - Q.z);
float Out = length(Reach);
bool bArm = X > 17.5 + max(0.0, 107.0 - Q.z) * 0.5 && Q.z > 84.0 && Out > 6.0;
bool bHead = Q.z > 152.0 && X < 15.0;
float Front = Q.y;
// How far a point is from the edge of its piece, in centimetres; seams are dark and hems stand out.
float Seam = 100.0;
float3 Colour = Main;
float Rough = 0.88, Metal = 0.0, IsCloth = 1.0, Lift = 0.0, Glow = 0.0;
#define PIECE(D) Seam = min(Seam, abs(D))
if (Kind < 0.5 || Kind > 2.5)
{
	bool bSuit = Kind > 2.5;
	if (bArm)
	{
		PIECE(Out - 45.0);
		if (Out > 45.0 && !bSuit) { Colour = Leather; IsCloth = 0.0; Rough = 0.55; }
		if (Out > 53.0) { Colour = Gloves > 0.5 ? Leather : Skin; IsCloth = 0.0; Rough = 0.5; PIECE(Out - 53.0); }
		else if (Out > 40.0 && Out < 45.0) { Colour = Second; PIECE(Out - 40.0); }
	}
	else if (Q.z > 98.0 && Q.z < 107.0)
	{
		Colour = Leather; IsCloth = 0.0; Rough = 0.42; PIECE(Q.z - 98.0); PIECE(Q.z - 107.0); Lift = 1.0;
		if (X < 3.6 && Front > 0.0 && abs(Q.z - 102.5) < 3.2) { Colour = float3(0.62, 0.52, 0.36); Metal = 1.0; Rough = 0.3; }
	}
	else if (Q.z > 107.0)
	{
		if (bSuit)
		{
			// A closed front with a row of fasteners, and a high collar.
			PIECE(Front > 0.0 ? Q.x - 5.0 : 100.0);
			if (Front > 0.0 && abs(Q.x - 5.0) < 1.0 && frac(Q.z / 9.0) < 0.2) { Colour = float3(0.7, 0.6, 0.42); Metal = 1.0; Rough = 0.3; IsCloth = 0.0; }
			if (Q.z > 147.0) { Colour = Second; PIECE(Q.z - 147.0); }
			if (X > 12.0 && Q.z > 141.0) { Colour = Second; PIECE(X - 12.0); }
		}
		else
		{
			// One side of the tunic crosses over the other.
			float Edge = (Q.z - 113.0) * 0.26;
			bool bOver = Q.x < Edge;
			if (Front > 0.0)
			{
				PIECE(Q.x - Edge);
				float V = (Q.z - 134.0) * 0.42;
				if (X < V) { Colour = Second; PIECE(X - V); }
				else if (abs(Q.x - Edge) < 2.4 && bOver) { Colour = Main * 0.62; PIECE(Q.x - Edge + 2.4); }
			}
			// Broad bands over the shoulders.
			if (X > 7.5 && X < 13.0 && Q.z > 107.0) { Colour = lerp(Colour, Main * 0.72, 0.85); PIECE(X - 7.5); PIECE(X - 13.0); }
		}
	}
	else if (Q.z > (bSuit ? 88.0 : 82.0))
	{
		PIECE(Q.z - (bSuit ? 88.0 : 82.0));
		// A robe is open in front below the belt, and has a hem of the other cloth.
		if (!bSuit) { if (Front > 0.0) { PIECE(Q.x - 3.0); } if (Q.z < 84.5) { Colour = Second; PIECE(Q.z - 84.5); } }
	}
	else if (Q.z > 47.0) { Colour = bSuit ? Main * 0.55 : lerp(Second, Main, 0.35); PIECE(X - 10.0 + step(Front, 0.0) * 50.0); }
	else
	{
		Colour = Leather; IsCloth = 0.0; Rough = 0.46; PIECE(Q.z - 47.0);
		if (Q.z > 41.0) { Colour = Leather * 1.7; PIECE(Q.z - 41.0); }
		if (Q.z < 3.0) { Colour = Leather * 0.4; Rough = 0.9; }
	}
}
else
{
	// Hard plates over a dark suit, or nothing but plates.
	bool bMachine = Kind > 1.5;
	bool bPlate = false;
	if (bArm)
	{
		bPlate = Out < 17.0 || (Out > 28.0 && Out < 46.0) || Out > 54.0;
		PIECE(Out - 17.0); PIECE(Out - 28.0); PIECE(Out - 46.0); PIECE(Out - 54.0);
	}
	else if (Q.z > 107.0) { bPlate = Q.z > 116.0 && X < 15.5; PIECE(Q.z - 116.0); PIECE(X - 15.5); if (Front > 0.0) { PIECE(X); PIECE(Q.z - 131.0 - X * 0.3); } }
	else if (Q.z > 97.0) { bPlate = false; PIECE(Q.z - 97.0); }
	else if (Q.z > 82.0) { bPlate = X < 9.0; PIECE(X - 9.0); PIECE(Q.z - 82.0); }
	else if (Q.z > 55.0) { bPlate = Q.z < 78.0 && (Front > 0.0 || X > 12.0); PIECE(Q.z - 55.0); PIECE(Q.z - 78.0); }
	else { bPlate = Q.z < 51.0 && Q.z > 9.0 || Q.z < 6.0; PIECE(Q.z - 51.0); PIECE(Q.z - 9.0); }
	if (bMachine && !bPlate) { Colour = float3(0.05, 0.052, 0.058); Rough = 0.5; Metal = 0.8; IsCloth = 0.0; }
	else if (bPlate) { Colour = Main; Rough = 0.42; Metal = bMachine ? 0.85 : 0.35; IsCloth = 0.0; Lift = 1.0; }
	else { Colour = Second * 0.5; Rough = 0.9; }
	if (!bArm && Q.z > 97.0 && Q.z < 104.0) { Colour = Leather; Rough = 0.5; Metal = 0.0; IsCloth = 0.0; PIECE(Q.z - 104.0); }
}
if (bHead)
{
	Seam = 100.0;
	float3 H = float3(Q.x, Q.y - HeadY, Q.z - 167.0);
	bool bFace = N.y > 0.12;
	IsCloth = 0.0; Metal = 0.0; Lift = 0.0;
	if (Kind > 0.5 && Kind < 2.5)
	{
		// A helmet: a dark band to look out of, and vents below it.
		Colour = Kind > 1.5 ? Main * 0.8 : Main; Rough = 0.36; Metal = Kind > 1.5 ? 0.85 : 0.35;
		PIECE(H.z - 5.0); PIECE(H.z + 3.0);
		if (bFace && H.z < 4.0 && H.z > -2.0) { Colour = float3(0.004, 0.005, 0.007); Rough = 0.06; Metal = 0.0; Seam = 100.0; if (Kind > 1.5) { Glow = step(abs(abs(H.x) - 3.2), 1.25) * step(abs(H.z - 1.0), 1.0); } }
		else if (bFace && X < 3.2 && H.z < -5.0 && H.z > -11.0) { Colour *= 0.35 + 0.65 * step(0.45, frac(H.z / 1.6)); }
		if (abs(H.x) < 1.1 && H.z > 5.0) { Colour = Second; PIECE(abs(H.x) - 1.1); }
	}
	else
	{
		Colour = Skin; Rough = 0.5;
		// Sunken eyes, brows and lips are only hinted at: this body has no face of its own.
		if (bFace)
		{
			float Eye = length(float2((X - 3.1) * 0.8, (H.z - 1.4) * 1.5));
			Colour *= lerp(0.5, 1.0, smoothstep(0.6, 2.6, Eye));
			Colour *= lerp(0.62, 1.0, smoothstep(0.0, 0.7, abs(H.z + 6.2) + max(X - 2.2, 0.0)));
			Colour = lerp(Hair, Colour, smoothstep(0.25, 0.75, abs(H.z - 3.9 + X * 0.1) + max(X - 5.0, 0.0) + max(1.4 - X, 0.0)));
		}
		float Line = H.z - (5.4 - X * 0.18) + min(N.y - 0.2, 0.0) * 14.0 * HairLength;
		if (HairKind > 0.5 && HairKind < 1.5 && Line > 0.0)
		{
			float Strand = frac(sin(floor(atan2(H.x, H.z) * 34.0)) * 437.5);
			Colour = Hair * (0.7 + 0.6 * Strand); Rough = 0.42 + 0.2 * Strand; PIECE(Line * 0.5);
		}
		if (HairKind > 1.5)
		{
			// A hood, drawn up.
			float Rim = length(float2(H.x * 1.15, (H.z + 0.5) * 0.82)) - 7.2;
			if (!bFace || Rim > 0.0) { Colour = Main * 0.72; Rough = 0.92; IsCloth = 1.0; PIECE(Rim); }
			else { Colour *= 0.55 + 0.45 * saturate(-Rim / 5.0); }
		}
	}
}
float3 W = pow(abs(N), 6.0); W /= W.x + W.y + W.z;
float2 UV = W.x > W.y && W.x > W.z ? P.yz : W.y > W.z ? P.xz : P.xy;
float2 Weave = UV / lerp(26.0, 20.0, IsCloth);
float3 ShadeA = lerp(Texture2DSample(LeatherShade, LeatherShadeSampler, Weave).rgb, Texture2DSample(ClothShade, ClothShadeSampler, Weave).rgb, IsCloth);
float3 BumpA = lerp(UnpackNormalMap(Texture2DSample(LeatherNormal, LeatherNormalSampler, Weave)).xyz, UnpackNormalMap(Texture2DSample(ClothNormal, ClothNormalSampler, Weave)).xyz, IsCloth);
// Folds run down the cloth, deeper where it hangs free.
float Fold = sin(Q.x * 0.55 + sin(Q.z * 0.11 + Q.y * 0.2) * 1.8) * 0.5 + sin(Q.x * 1.25 - Q.z * 0.07) * 0.25;
float Bend = IsCloth * (0.10 + 0.12 * saturate((108.0 - Q.z) / 40.0));
bool bSkin = bHead || (bArm && Out > 53.0 && Gloves < 0.5 && (Kind < 0.5 || Kind > 2.5));
Colour *= bSkin ? 1.0 : 2.0 * lerp(0.5, ShadeA.g, 0.8);
Colour *= 1.0 + Fold * Bend * 1.4;
float Dark = 1.0 - 0.62 * saturate(1.0 - Seam / 0.55);
Colour *= Dark;
// A bright rim beside the seam, where a hem or the edge of a plate turns over.
Colour *= 1.0 + 0.35 * saturate(1.0 - abs(Seam - 1.0) / 0.45) * (0.4 + Lift);
float Dust = saturate((26.0 - Q.z) / 26.0) * 0.45;
Colour = lerp(Colour, float3(0.13, 0.105, 0.08), Dust * (bHead ? 0.0 : 1.0) * 0.6);
float3 Side = normalize(cross(Facing, float3(0, 0, 1)) + 0.0001);
float Strength = bSkin ? 0.06 : 0.42;
OutNormal = normalize(Facing + Side * (BumpA.x * Strength + cos(Q.x * 0.55 + sin(Q.z * 0.11 + Q.y * 0.2) * 1.8) * Bend) + cross(Side, Facing) * BumpA.y * Strength);
OutRough = saturate(Rough + (ShadeA.r - 0.5) * 0.25 + Dust * 0.3);
OutMetal = Metal;
OutGlow = Glow * Light * 9.0 + Flash * float3(1.0, 0.75, 0.5);
OutShow = HideHead > 0.5 && Q.z > HideHead ? 0.0 : 1.0;
return Colour;
)");

		const TCHAR* const HangCode = TEXT(R"(
float3 Q = P / Tall * 180.0;
float X = abs(Q.x);
float Out = length(float2(X - 16.0, 146.0 - Q.z));
float Far = 0.0;
if (X > 17.5 + max(0.0, 107.0 - Q.z) * 0.5 && Q.z > 84.0 && Out > 6.0) { Far = Out < 53.0 ? 0.8 + 1.5 * smoothstep(18.0, 50.0, Out) : 0.0; }
else if (Q.z > 150.0) { Far = 0.0; }
else if (Q.z > 107.0) { Far = 1.05; }
else if (Q.z > 98.0) { Far = 0.7; }
else if (Q.z > (Kind > 2.5 ? 88.0 : 82.0)) { Far = 1.2 + 1.5 * (98.0 - Q.z) / 14.0; }
else if (Q.z > 47.0) { Far = 1.0; }
else if (Q.z > 40.0) { Far = 1.2; }
else { Far = Q.z > 4.0 ? 0.45 : 0.2; }
Far *= Loose;
// The one body there is belongs to a woman. For a man the chest goes flat and wide, and the waist loses its curve.
#define HILL(CX, CY, CZ, R) exp(-(pow(X - (CX), 2.0) + pow(Q.y - (CY), 2.0) + pow(Q.z - (CZ), 2.0)) / ((R) * (R)))
if (Q.z < 150.0 && !(X > 17.5 && Out > 6.0 && Q.z > 84.0))
{
	Far += Male * 2.3 * exp(-pow((Q.z - 112.0) / 9.0, 2.0)) * smoothstep(5.0, 11.0, X);
	Far -= Male * 1.7 * exp(-pow((Q.z - 90.0) / 8.0, 2.0)) * smoothstep(9.0, 16.0, X);
	Far += Male * 1.6 * exp(-pow((Q.z - 107.0) / 14.0, 2.0)) * smoothstep(8.0, 3.0, X) * step(0.0, Q.y);
}
else if (X > 17.5 && Out > 6.0) { Far += Male * 0.7 * smoothstep(50.0, 20.0, Out); }
// Measured on the body: whatever stands out from a flat chest goes back, and the hollow below it is filled.
float Window = smoothstep(106.0, 116.0, Q.z) * smoothstep(141.0, 135.0, Q.z) * smoothstep(17.0, 13.0, X) * step(2.0, Q.y);
float Flat = 12.7 - 0.012 * X * X;
float Push = Male * Window * clamp(Flat - Q.y, -5.0, 4.5 * smoothstep(0.0, 0.35, PN.y) * smoothstep(15.5, 12.5, X));
return Away * Far + normalize(TransformLocalVectorToWorld(Parameters, float3(0, 1, 0))) * Push * Tall / 180.0;

)");

		/** The outside of tall buildings at some distance: rows of windows, of which some are lit. */
		const TCHAR* const FacadeCode = TEXT(R"(
float3 World = WSHackToFloat(GetWorldPosition(Parameters));
float3 Facing = normalize(Parameters.TangentToWorld[2]);
float2 Q = abs(Facing.x) > abs(Facing.y) ? World.yz : World.xz;
float Up = saturate(abs(Facing.z) * 4.0 - 2.0);
float2 Cell = Q / float2(Pitch, Pitch * 1.35);
float2 Id = floor(Cell), F = frac(Cell);
float2 Soft = max(fwidth(Cell), 0.02);
float Pane = smoothstep(0.16 - Soft.x, 0.16 + Soft.x, F.x) * smoothstep(0.84 + Soft.x, 0.84 - Soft.x, F.x) * smoothstep(0.24 - Soft.y, 0.24 + Soft.y, F.y) * smoothstep(0.8 + Soft.y, 0.8 - Soft.y, F.y);
float Far = saturate(max(Soft.x, Soft.y) * 1.6 - 0.4);
float Roll = frac(sin(dot(Id, float2(12.9898, 78.233))) * 43758.5453);
float Floor = frac(sin(Id.y * 91.17) * 4375.85);
float Lit = step(1.0 - LitShare * (0.4 + 1.3 * Floor), Roll);
Lit = lerp(Lit * Pane, LitShare * 0.42, Far) * (1.0 - Up);
float Band = step(0.9, frac(Cell.y / 7.0));
float3 Warm = lerp(LightA, LightB, frac(Roll * 17.0));
OutGlow = Warm * Lit * (0.35 + 0.65 * frac(Roll * 7.3)) * Strength;
OutRough = lerp(0.62, 0.18, Pane * (1.0 - Up) * (1.0 - Far));
return Tint * lerp(1.0, 0.35, Pane * (1.0 - Far) * (1.0 - Up)) * (1.0 + Band * 0.5) * (0.8 + 0.4 * Floor);
)");

		const TCHAR* const SpaceCode = TEXT(R"(
struct FClouds
{
	float Hash(float3 P) { P = frac(P * 0.3183099 + 0.1); P *= 17.0; return frac(P.x * P.y * P.z * (P.x + P.y + P.z)); }
	float Noise(float3 X)
	{
		float3 I = floor(X), F = frac(X);
		F = F * F * (3.0 - 2.0 * F);
		return lerp(lerp(lerp(Hash(I), Hash(I + float3(1,0,0)), F.x), lerp(Hash(I + float3(0,1,0)), Hash(I + float3(1,1,0)), F.x), F.y),
			lerp(lerp(Hash(I + float3(0,0,1)), Hash(I + float3(1,0,1)), F.x), lerp(Hash(I + float3(0,1,1)), Hash(I + float3(1,1,1)), F.x), F.y), F.z);
	}
	float Many(float3 X) { float V = 0.0, A = 0.5; for (int Index = 0; Index < 5; ++Index) { V += A * Noise(X); X = X * 2.03 + 7.1; A *= 0.5; } return V; }
} Clouds;
float3 D = -normalize(Parameters.CameraVector);
float3 Pole = normalize(float3(0.35, 0.5, 0.79));
float Height = dot(D, Pole);
float Warp = Clouds.Many(D * 3.1 + 4.0);
float Band = exp(-pow(abs(Height + (Warp - 0.5) * 0.22) * 4.4, 2.0));
float Lanes = smoothstep(0.38, 0.66, Clouds.Many(D * 5.7 + Warp * 1.6));
float3 Milk = lerp(float3(0.10, 0.12, 0.17), float3(0.24, 0.17, 0.12), Clouds.Many(D * 2.0 + 11.0)) * Band * (1.0 - 0.82 * Lanes);
float Near = smoothstep(0.5, 0.85, Clouds.Many(D * 1.7 + 21.0 + Warp));
float3 Veil = lerp(TintA, TintB, smoothstep(0.35, 0.65, Clouds.Many(D * 2.6 + 33.0))) * Near * (0.4 + 0.6 * Warp);
float3 Cell = D * 260.0;
float Star = Clouds.Hash(floor(Cell));
float Point = step(0.9965 - 0.004 * Band, Star) * smoothstep(0.42, 0.05, length(frac(Cell) - 0.5));
return Strength * (Milk * 0.45 + Veil * 0.16 + Point * (0.4 + 2.2 * frac(Star * 971.0)) * lerp(float3(1.0, 0.82, 0.66), float3(0.7, 0.84, 1.0), frac(Star * 337.0)));
)");

		UMaterial* MakeSurfaceMaster(const SpectreSurfaceSynth::FSurfaceTextures& Example)
		{
			UMaterial* Material = Fresh<UMaterial>(TEXT("M_Surface"));
			Material->bTangentSpaceNormal = false;
			UMaterialExpressionCustom* Code = Add<UMaterialExpressionCustom>(*Material, -300, 0);
			Code->Description = TEXT("Three-sided projection with wear, dirt and water");
			Code->Code = SurfaceCode;
			Code->OutputType = CMOT_Float3;
			Code->Inputs.Reset();
			struct FMap { const TCHAR* Input; const TCHAR* Parameter; UTexture2D* Texture; EMaterialSamplerType Type; };
			for (const FMap& Map : { FMap{ TEXT("Diff"), TEXT("Shade"), Example.Shade, SAMPLERTYPE_Color }, FMap{ TEXT("Norm"), TEXT("Normal"), Example.Normal, SAMPLERTYPE_Normal }, FMap{ TEXT("Mask"), TEXT("Mask"), Example.Mask, SAMPLERTYPE_Masks } })
			{
				UMaterialExpressionTextureObjectParameter* Object = Add<UMaterialExpressionTextureObjectParameter>(*Material, -900, -200);
				Object->ParameterName = Map.Parameter;
				Object->Texture = Map.Texture;
				Object->SamplerType = Map.Type;
				Feed(*Code, Map.Input, Object);
			}
			Feed(*Code, TEXT("Local"), Add<UMaterialExpressionLocalPosition>(*Material, -900, 300));
			UMaterialExpressionTransform* Turned = Add<UMaterialExpressionTransform>(*Material, -600, 400);
			Turned->TransformSourceType = TRANSFORMSOURCE_World;
			Turned->TransformType = TRANSFORM_Local;
			Turned->Input.Connect(0, Add<UMaterialExpressionVertexNormalWS>(*Material, -900, 400));
			Feed(*Code, TEXT("LocalNormal"), Turned);
			Feed(*Code, TEXT("Coat"), Add<UMaterialExpressionVertexColor>(*Material, -900, 500));
			Feed(*Code, TEXT("Tint"), Colour(*Material, TEXT("Tint"), FLinearColor(0.5f, 0.5f, 0.5f)));
			Feed(*Code, TEXT("Under"), Colour(*Material, TEXT("Under"), FLinearColor(0.42f, 0.42f, 0.43f)));
			for (const TPair<const TCHAR*, float>& Value : TArray<TPair<const TCHAR*, float>>{ { TEXT("Tile"), 200.f }, { TEXT("RoughScale"), 1.f }, { TEXT("Relief"), 1.f }, { TEXT("Wear"), 0.5f }, { TEXT("Grime"), 0.5f },
				{ TEXT("Wet"), 0.f }, { TEXT("Ground"), 0.f }, { TEXT("UseLocal"), 0.f }, { TEXT("CoatOnly"), 1.f } })
			{
				Feed(*Code, Value.Key, Number(*Material, Value.Key, Value.Value));
			}
			for (const TPair<const TCHAR*, ECustomMaterialOutputType>& Output : TArray<TPair<const TCHAR*, ECustomMaterialOutputType>>{ { TEXT("OutNormal"), CMOT_Float3 }, { TEXT("OutRough"), CMOT_Float1 }, { TEXT("OutMetal"), CMOT_Float1 }, { TEXT("OutOpen"), CMOT_Float1 } })
			{
				FCustomOutput& Extra = Code->AdditionalOutputs.AddDefaulted_GetRef();
				Extra.OutputName = Output.Key;
				Extra.OutputType = Output.Value;
			}
			Code->RebuildOutputs();
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, FString(), MP_BaseColor);
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, TEXT("OutNormal"), MP_Normal);
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, TEXT("OutRough"), MP_Roughness);
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, TEXT("OutMetal"), MP_Metallic);
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, TEXT("OutOpen"), MP_AmbientOcclusion);
			Finish(*Material);
			return Material;
		}

		UMaterial* MakeFacadeMaster()
		{
			UMaterial* Material = Fresh<UMaterial>(TEXT("M_Facade"));
			UMaterialExpressionCustom* Code = Add<UMaterialExpressionCustom>(*Material, -300, 0);
			Code->Description = TEXT("Windows of a distant building");
			Code->Code = FacadeCode;
			Code->OutputType = CMOT_Float3;
			Code->Inputs.Reset();
			Feed(*Code, TEXT("Tint"), Colour(*Material, TEXT("Tint"), FLinearColor(0.16f, 0.17f, 0.2f)));
			Feed(*Code, TEXT("LightA"), Colour(*Material, TEXT("LightA"), FLinearColor(1.f, 0.62f, 0.3f)));
			Feed(*Code, TEXT("LightB"), Colour(*Material, TEXT("LightB"), FLinearColor(0.55f, 0.75f, 1.f)));
			Feed(*Code, TEXT("Pitch"), Number(*Material, TEXT("Pitch"), 260.f));
			Feed(*Code, TEXT("LitShare"), Number(*Material, TEXT("LitShare"), 0.35f));
			Feed(*Code, TEXT("Strength"), Number(*Material, TEXT("Strength"), 6.f));
			for (const TPair<const TCHAR*, ECustomMaterialOutputType>& Output : TArray<TPair<const TCHAR*, ECustomMaterialOutputType>>{ { TEXT("OutGlow"), CMOT_Float3 }, { TEXT("OutRough"), CMOT_Float1 } })
			{
				FCustomOutput& Extra = Code->AdditionalOutputs.AddDefaulted_GetRef();
				Extra.OutputName = Output.Key;
				Extra.OutputType = Output.Value;
			}
			Code->RebuildOutputs();
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, FString(), MP_BaseColor);
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, TEXT("OutGlow"), MP_EmissiveColor);
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, TEXT("OutRough"), MP_Roughness);
			Finish(*Material);
			return Material;
		}

		UMaterial* MakeOutfitMaster(const SpectreSurfaceSynth::FSurfaceTextures& Cloth, const SpectreSurfaceSynth::FSurfaceTextures& Leather)
		{
			UMaterial* Material = Fresh<UMaterial>(TEXT("M_Outfit"));
			Material->bTangentSpaceNormal = false;
			UMaterialExpressionCustom* Code = Add<UMaterialExpressionCustom>(*Material, -300, 0);
			Code->Description = TEXT("Clothes by place on the body");
			Code->Code = OutfitCode;
			Code->OutputType = CMOT_Float3;
			Code->Inputs.Reset();
			struct FMap { const TCHAR* Input; UTexture2D* Texture; EMaterialSamplerType Type; };
			for (const FMap& Map : { FMap{ TEXT("ClothShade"), Cloth.Shade, SAMPLERTYPE_Color }, FMap{ TEXT("ClothNormal"), Cloth.Normal, SAMPLERTYPE_Normal }, FMap{ TEXT("LeatherShade"), Leather.Shade, SAMPLERTYPE_Color }, FMap{ TEXT("LeatherNormal"), Leather.Normal, SAMPLERTYPE_Normal } })
			{
				UMaterialExpressionTextureObjectParameter* Object = Add<UMaterialExpressionTextureObjectParameter>(*Material, -900, -200);
				Object->ParameterName = Map.Input;
				Object->Texture = Map.Texture;
				Object->SamplerType = Map.Type;
				Feed(*Code, Map.Input, Object);
			}
			// Only the vertices know where they were before the pose.
			auto Carried = [&](UMaterialExpression* From)
			{
				UMaterialExpressionVertexInterpolator* Carrier = Add<UMaterialExpressionVertexInterpolator>(*Material, -600, 300);
				Carrier->Input.Connect(0, From);
				return Carrier;
			};
			Feed(*Code, TEXT("P"), Carried(Add<UMaterialExpressionPreSkinnedPosition>(*Material, -900, 300)));
			Feed(*Code, TEXT("PN"), Carried(Add<UMaterialExpressionPreSkinnedNormal>(*Material, -900, 400)));
			for (const TPair<const TCHAR*, FLinearColor>& Value : TArray<TPair<const TCHAR*, FLinearColor>>{ { TEXT("Main"), FLinearColor(0.45f, 0.32f, 0.2f) }, { TEXT("Second"), FLinearColor(0.2f, 0.15f, 0.1f) }, { TEXT("Leather"), FLinearColor(0.07f, 0.04f, 0.025f) },
				{ TEXT("Skin"), FLinearColor(0.42f, 0.24f, 0.15f) }, { TEXT("Hair"), FLinearColor(0.03f, 0.02f, 0.015f) }, { TEXT("Light"), FLinearColor(1.f, 0.25f, 0.05f) } }) { Feed(*Code, Value.Key, Colour(*Material, Value.Key, Value.Value)); }
			for (const TPair<const TCHAR*, float>& Value : TArray<TPair<const TCHAR*, float>>{ { TEXT("Kind"), 0.f }, { TEXT("Tall"), 180.f }, { TEXT("HeadY"), 0.f }, { TEXT("HairKind"), 1.f }, { TEXT("HairLength"), 1.f }, { TEXT("Gloves"), 0.f }, { TEXT("Flash"), 0.f }, { TEXT("HideHead"), 0.f }, { TEXT("Male"), 0.f } }) { Feed(*Code, Value.Key, Number(*Material, Value.Key, Value.Value)); }
			for (const TPair<const TCHAR*, ECustomMaterialOutputType>& Output : TArray<TPair<const TCHAR*, ECustomMaterialOutputType>>{ { TEXT("OutNormal"), CMOT_Float3 }, { TEXT("OutRough"), CMOT_Float1 }, { TEXT("OutMetal"), CMOT_Float1 }, { TEXT("OutGlow"), CMOT_Float3 }, { TEXT("OutShow"), CMOT_Float1 } })
			{
				FCustomOutput& Extra = Code->AdditionalOutputs.AddDefaulted_GetRef();
				Extra.OutputName = Output.Key;
				Extra.OutputType = Output.Value;
			}
			Code->RebuildOutputs();
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, FString(), MP_BaseColor);
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, TEXT("OutNormal"), MP_Normal);
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, TEXT("OutRough"), MP_Roughness);
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, TEXT("OutMetal"), MP_Metallic);
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, TEXT("OutGlow"), MP_EmissiveColor);
			Material->BlendMode = BLEND_Masked;
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, TEXT("OutShow"), MP_OpacityMask);
			// Cloth stands off the body, most of all where it ends.
			UMaterialExpressionCustom* Hang = Add<UMaterialExpressionCustom>(*Material, -300, 700);
			Hang->Description = TEXT("How far the cloth hangs from the body");
			Hang->Code = HangCode;
			Hang->OutputType = CMOT_Float3;
			Hang->Inputs.Reset();
			Feed(*Hang, TEXT("P"), Add<UMaterialExpressionPreSkinnedPosition>(*Material, -900, 700));
			Feed(*Hang, TEXT("PN"), Add<UMaterialExpressionPreSkinnedNormal>(*Material, -900, 900));
			Feed(*Hang, TEXT("Away"), Add<UMaterialExpressionVertexNormalWS>(*Material, -900, 800));
			Feed(*Hang, TEXT("Tall"), Number(*Material, TEXT("Tall"), 180.f));
			Feed(*Hang, TEXT("Kind"), Number(*Material, TEXT("Kind"), 0.f));
			Feed(*Hang, TEXT("Loose"), Number(*Material, TEXT("Loose"), 0.f));
			Feed(*Hang, TEXT("Male"), Number(*Material, TEXT("Male"), 0.f));
			UMaterialEditingLibrary::ConnectMaterialProperty(Hang, FString(), MP_WorldPositionOffset);
			bool bRecompile = false;

			UMaterialEditingLibrary::SetMaterialUsage(Material, MATUSAGE_SkeletalMesh, bRecompile);
			Finish(*Material);
			return Material;
		}

		UMaterial* MakeLightMaster()
		{
			UMaterial* Material = Fresh<UMaterial>(TEXT("M_Light"));
			Material->SetShadingModel(MSM_Unlit);
			UMaterialEditingLibrary::ConnectMaterialProperty(Colour(*Material, TEXT("Color"), FLinearColor(4.f, 4.f, 4.f)), FString(), MP_EmissiveColor);
			Finish(*Material);
			return Material;
		}

		FTheme Themes[static_cast<int32>(ETheme::Count)];

		class FWorkshop
		{
		public:
			explicit FWorkshop(bool bInRebuild) : bRebuild(bInRebuild)
			{
				for (int32 Index = 0; Index < static_cast<int32>(ESurface::Count); ++Index) { Textures[Index] = SpectreSurfaceSynth::Get(static_cast<ESurface>(Index), bRebuild); }
				auto Master = [this](const TCHAR* Name, TFunctionRef<UMaterial*()> Make) { UMaterial* Found = bRebuild ? nullptr : Existing<UMaterial>(Name); return Found ? Found : Make(); };
				SurfaceMaster = Master(TEXT("M_Surface"), [this] { return MakeSurfaceMaster(Textures[0]); });
				FacadeMaster = Master(TEXT("M_Facade"), [] { return MakeFacadeMaster(); });
				LightMaster = Master(TEXT("M_Light"), [] { return MakeLightMaster(); });
				Master(TEXT("M_Outfit"), [this] { return MakeOutfitMaster(Textures[static_cast<int32>(ESurface::Cloth)], Textures[static_cast<int32>(ESurface::Leather)]); });
			}

			UMaterialInterface* Surface(const TCHAR* Name, ESurface Kind, const FLook& Look, bool bLocal = false)
			{
				return Instance(Name, SurfaceMaster, [&](UMaterialInstanceConstant& Made)
				{
					const SpectreSurfaceSynth::FSurfaceTextures& Maps = Textures[static_cast<int32>(Kind)];
					Made.SetTextureParameterValueEditorOnly(FName(TEXT("Shade")), Maps.Shade);
					Made.SetTextureParameterValueEditorOnly(FName(TEXT("Normal")), Maps.Normal);
					Made.SetTextureParameterValueEditorOnly(FName(TEXT("Mask")), Maps.Mask);
					Made.SetVectorParameterValueEditorOnly(FName(TEXT("Tint")), Look.Tint);
					Made.SetVectorParameterValueEditorOnly(FName(TEXT("Under")), Look.Under);
					// Bare metals keep their own colour; painted ones show another below the paint.
					const bool bCoated = Kind == ESurface::Plated || Kind == ESurface::Tread;
					for (const TPair<const TCHAR*, float>& Value : TArray<TPair<const TCHAR*, float>>{ { TEXT("Tile"), Maps.Tile * Look.Scale }, { TEXT("RoughScale"), Look.Rough }, { TEXT("Relief"), Look.Relief },
						{ TEXT("Wear"), Look.Wear }, { TEXT("Grime"), Look.Grime }, { TEXT("Wet"), Look.Wet }, { TEXT("UseLocal"), bLocal ? 1.f : 0.f }, { TEXT("CoatOnly"), bCoated ? 1.f : 0.f } })
					{
						Made.SetScalarParameterValueEditorOnly(FName(Value.Key), Value.Value);
					}
				});
			}

			UMaterialInterface* Light(const TCHAR* Name, const FLinearColor& Glow)
			{
				return Instance(Name, LightMaster, [&](UMaterialInstanceConstant& Made) { Made.SetVectorParameterValueEditorOnly(FName(TEXT("Color")), Glow); });
			}

			UMaterialInterface* Facade(const TCHAR* Name, const FLinearColor& Tint, const FLinearColor& A, const FLinearColor& B, float Share, float Strength, float Pitch)
			{
				return Instance(Name, FacadeMaster, [&](UMaterialInstanceConstant& Made)
				{
					Made.SetVectorParameterValueEditorOnly(FName(TEXT("Tint")), Tint);
					Made.SetVectorParameterValueEditorOnly(FName(TEXT("LightA")), A);
					Made.SetVectorParameterValueEditorOnly(FName(TEXT("LightB")), B);
					Made.SetScalarParameterValueEditorOnly(FName(TEXT("LitShare")), Share);
					Made.SetScalarParameterValueEditorOnly(FName(TEXT("Strength")), Strength);
					Made.SetScalarParameterValueEditorOnly(FName(TEXT("Pitch")), Pitch);
				});
			}

		private:
			UMaterialInterface* Instance(const TCHAR* Name, UMaterial* Parent, TFunctionRef<void(UMaterialInstanceConstant&)> Set)
			{
				if (!bRebuild)
				{
					if (UMaterialInterface* Found = Existing<UMaterialInterface>(Name)) { return Found; }
				}
				UMaterialInstanceConstant* Made = Fresh<UMaterialInstanceConstant>(Name);
				Made->SetParentEditorOnly(Parent);
				Set(*Made);
				Made->PostEditChange();
				SpectreContentPipeline::SaveAsset(*Made);
				return Made;
			}

			bool bRebuild;
			SpectreSurfaceSynth::FSurfaceTextures Textures[static_cast<int32>(ESurface::Count)];
			UMaterial* SurfaceMaster = nullptr;
			UMaterial* FacadeMaster = nullptr;
			UMaterial* LightMaster = nullptr;
		};

		FLook Beneath(FLook Look, FLinearColor Under)
		{
			Look.Under = Under;
			return Look;
		}

		FLook Look(FLinearColor Tint, float Rough = 1.f, float Wear = 0.5f, float Grime = 0.5f, float Wet = 0.f, float Relief = 1.f, float Scale = 1.f)
		{
			FLook Result;
			Result.Tint = Tint;
			Result.Rough = Rough;
			Result.Wear = Wear;
			Result.Grime = Grime;
			Result.Wet = Wet;
			Result.Relief = Relief;
			Result.Scale = Scale;
			return Result;
		}
	}

	const FTheme& Get(ETheme Theme) { return Themes[static_cast<int32>(Theme)]; }

	UMaterialInterface* GetDeepSpace()
	{
		if (UMaterial* Found = Existing<UMaterial>(TEXT("M_DeepSpace"))) { return Found; }
		UMaterial* Material = Fresh<UMaterial>(TEXT("M_DeepSpace"));
		Material->SetShadingModel(MSM_Unlit);
		Material->TwoSided = true;
		UMaterialExpressionCustom* Code = Add<UMaterialExpressionCustom>(*Material, -300, 0);
		Code->Description = TEXT("The galaxy from inside");
		Code->Code = SpaceCode;
		Code->OutputType = CMOT_Float3;
		Code->Inputs.Reset();
		Feed(*Code, TEXT("TintA"), Colour(*Material, TEXT("TintA"), FLinearColor(0.05f, 0.16f, 0.3f)));
		Feed(*Code, TEXT("TintB"), Colour(*Material, TEXT("TintB"), FLinearColor(0.3f, 0.06f, 0.12f)));
		Feed(*Code, TEXT("Strength"), Number(*Material, TEXT("Strength"), 0.55f));
		UMaterialEditingLibrary::ConnectMaterialProperty(Code, FString(), MP_EmissiveColor);
		UMaterialEditingLibrary::RecompileMaterial(Material);
		SpectreContentPipeline::SaveAsset(*Material);
		return Material;
	}

	UMaterialInterface* Moving(UMaterialInterface* Material)
	{

		static TMap<UMaterialInterface*, UMaterialInterface*> Known;
		if (!Material || Material->GetMaterial()->GetName() != TEXT("M_Surface") || Material->GetName().EndsWith(TEXT("_Moving"))) { return Material; }
		if (UMaterialInterface** Found = Known.Find(Material)) { return *Found; }
		const FString Name = Material->GetName() + TEXT("_Moving");
		UMaterialInterface* Result = Existing<UMaterialInterface>(Name);
		if (!Result)
		{
			UMaterialInstanceConstant* Made = Fresh<UMaterialInstanceConstant>(Name);
			Made->SetParentEditorOnly(Material);
			Made->SetScalarParameterValueEditorOnly(FName(TEXT("UseLocal")), 1.f);
			Made->SetScalarParameterValueEditorOnly(FName(TEXT("Grime")), 0.15f);
			Made->PostEditChange();
			SpectreContentPipeline::SaveAsset(*Made);
			Result = Made;
		}
		Result->AddToRoot();
		return Known.Add(Material, Result);
	}

	bool Build(bool bRebuild)
	{
		FWorkshop Make(bRebuild);
		const FLinearColor Silver(0.56f, 0.57f, 0.58f);

		// What every place shares.
		UMaterialInterface* Steel = Make.Surface(TEXT("MI_Steel"), ESurface::Brushed, Look(FLinearColor(0.42f, 0.44f, 0.47f), 1.f, 0.3f, 0.5f));
		UMaterialInterface* DarkSteel = Make.Surface(TEXT("MI_DarkSteel"), ESurface::Brushed, Look(FLinearColor(0.12f, 0.125f, 0.135f), 1.15f, 0.8f, 0.4f));
		UMaterialInterface* BronzeTrim = Make.Surface(TEXT("MI_BronzeTrim"), ESurface::Brushed, Look(FLinearColor(0.56f, 0.33f, 0.14f), 0.95f, 0.14f, 0.3f));
		UMaterialInterface* Gold = Make.Surface(TEXT("MI_Gold"), ESurface::Brushed, Look(FLinearColor(0.83f, 0.58f, 0.24f), 0.75f, 0.2f, 0.25f));
		UMaterialInterface* Copper = Make.Surface(TEXT("MI_Copper"), ESurface::Brushed, Look(FLinearColor(0.42f, 0.17f, 0.09f), 1.f, 0.6f, 0.5f));
		UMaterialInterface* Rusted = Make.Surface(TEXT("MI_Rusted"), ESurface::Rust, Look(FLinearColor(0.42f, 0.36f, 0.32f), 1.f, 0.5f, 0.6f));
		UMaterialInterface* Warning = Make.Surface(TEXT("MI_Warning"), ESurface::Plated, Look(FLinearColor(0.68f, 0.38f, 0.035f), 1.f, 0.9f, 0.5f, 0.f, 0.6f, 0.4f));
		Make.Surface(TEXT("MI_Leaves"), ESurface::Leather, Look(FLinearColor(0.045f, 0.15f, 0.035f), 1.f, 0.f, 0.f));
		UMaterialInterface* GreenGrass = Make.Surface(TEXT("MI_GrassGreen"), ESurface::Leather, Look(FLinearColor(0.1f, 0.17f, 0.04f), 1.f, 0.f, 0.f));
		UMaterialInterface* StrawGrass = Make.Surface(TEXT("MI_GrassStraw"), ESurface::Leather, Look(FLinearColor(0.36f, 0.27f, 0.12f), 1.f, 0.f, 0.f));
		UMaterialInterface* DeadGrass = Make.Surface(TEXT("MI_GrassDead"), ESurface::Leather, Look(FLinearColor(0.17f, 0.1f, 0.06f), 1.f, 0.f, 0.f));
		UMaterialInterface* Oak = Make.Surface(TEXT("MI_Oak"), ESurface::Planks, Look(FLinearColor(0.3f, 0.165f, 0.08f), 0.9f, 0.25f, 0.4f));
		UMaterialInterface* Ebony = Make.Surface(TEXT("MI_Ebony"), ESurface::Planks, Look(FLinearColor(0.085f, 0.045f, 0.028f), 0.62f, 0.15f, 0.25f));
		UMaterialInterface* BrownHide = Make.Surface(TEXT("MI_BrownHide"), ESurface::Leather, Look(FLinearColor(0.2f, 0.095f, 0.045f), 1.f, 0.3f, 0.3f));
		UMaterialInterface* BlackHide = Make.Surface(TEXT("MI_BlackHide"), ESurface::Leather, Look(FLinearColor(0.045f, 0.042f, 0.045f), 0.9f, 0.3f, 0.2f));
		const FLinearColor WindowWarm(1.f, 0.6f, 0.28f), WindowCool(0.5f, 0.72f, 1.f);

		auto Set = [&](ETheme Kind) -> FTheme&
		{
			FTheme& Theme = Themes[static_cast<int32>(Kind)];
			Theme = FTheme();
			Theme.Kind = Kind;
			Theme.Steel = Steel;
			Theme.Dark = DarkSteel;
			Theme.Trim = Steel;
			Theme.Rust = Rusted;
			Theme.Warning = Warning;
			Theme.Wood = Oak;
			Theme.Leather = BrownHide;
			return Theme;
		};

		{
			FTheme& T = Set(ETheme::Temple);
			T.Wall = Make.Surface(TEXT("MI_TempleWall"), ESurface::Ashlar, Look(FLinearColor(0.56f, 0.44f, 0.31f), 0.95f, 0.f, 0.45f));
			T.Floor = Make.Surface(TEXT("MI_TempleFloor"), ESurface::Slab, Look(FLinearColor(0.3f, 0.215f, 0.14f), 0.9f, 0.f, 0.3f));
			T.Ceiling = Make.Surface(TEXT("MI_TempleCeiling"), ESurface::Plaster, Look(FLinearColor(0.4f, 0.32f, 0.23f), 1.f, 0.f, 0.3f));
			T.Panel = Make.Surface(TEXT("MI_TemplePanel"), ESurface::Slab, Look(FLinearColor(0.46f, 0.35f, 0.24f), 1.7f, 0.f, 0.3f, 0.f, 0.8f, 1.5f));
			T.Trim = BronzeTrim;
			T.Fabric = Make.Surface(TEXT("MI_TempleCloth"), ESurface::Cloth, Look(FLinearColor(0.07f, 0.13f, 0.26f), 1.f, 0.f, 0.2f));
			T.Carpet = Make.Surface(TEXT("MI_TempleCarpet"), ESurface::Cloth, Look(FLinearColor(0.018f, 0.036f, 0.085f), 1.f, 0.f, 0.2f));
			T.Ground = Make.Surface(TEXT("MI_TempleGround"), ESurface::Slab, Look(FLinearColor(0.34f, 0.29f, 0.23f), 2.f, 0.f, 0.4f, 0.f, 1.f, 3.f));
			T.Rock = Make.Surface(TEXT("MI_TempleRock"), ESurface::Rock, Look(FLinearColor(0.36f, 0.3f, 0.23f)));
			T.Facade = Make.Facade(TEXT("MI_CityDay"), FLinearColor(0.34f, 0.35f, 0.37f), WindowWarm, WindowCool, 0.16f, 2.2f, 420.f);
			T.LampColour = FLinearColor(1.f, 0.69f, 0.4f);
			T.Lamp = Make.Light(TEXT("MI_LampWarm"), FLinearColor(9.f, 5.2f, 2.3f));
			T.AccentColour = FLinearColor(0.3f, 0.6f, 1.f);
			T.Accent = Make.Light(TEXT("MI_AccentBlue"), FLinearColor(0.7f, 2.2f, 6.f));
			T.Haze = 0.018f; T.HazeColour = FLinearColor(0.75f, 0.58f, 0.4f);
			T.Shadows = FLinearColor(0.95f, 0.98f, 1.06f); T.Highlights = FLinearColor(1.04f, 1.f, 0.94f);
		}
		{
			FTheme& T = Set(ETheme::Senate);
			T.Wall = Make.Surface(TEXT("MI_SenateWall"), ESurface::Slab, Look(FLinearColor(0.44f, 0.45f, 0.47f), 1.5f, 0.f, 0.25f, 0.f, 1.f, 1.5f));
			T.Floor = Make.Surface(TEXT("MI_SenateFloor"), ESurface::Slab, Look(FLinearColor(0.075f, 0.085f, 0.115f), 0.7f, 0.f, 0.15f));
			T.Ceiling = Make.Surface(TEXT("MI_SenateCeiling"), ESurface::Plaster, Look(FLinearColor(0.34f, 0.36f, 0.39f), 0.9f, 0.f, 0.15f, 0.f, 0.6f));
			T.Panel = Make.Surface(TEXT("MI_SenatePanel"), ESurface::Planks, Look(FLinearColor(0.13f, 0.075f, 0.045f), 0.6f, 0.f, 0.15f, 0.f, 0.7f, 2.f));
			T.Trim = Gold;
			T.Wood = Ebony; T.Leather = BlackHide;
			T.Fabric = Make.Surface(TEXT("MI_SenateCloth"), ESurface::Cloth, Look(FLinearColor(0.035f, 0.08f, 0.2f), 1.f, 0.f, 0.1f));
			T.Carpet = Make.Surface(TEXT("MI_SenateCarpet"), ESurface::Cloth, Look(FLinearColor(0.01f, 0.024f, 0.075f), 1.f, 0.f, 0.1f));
			T.Ground = Make.Surface(TEXT("MI_CityGround"), ESurface::Plaster, Look(FLinearColor(0.26f, 0.27f, 0.29f), 0.9f, 0.f, 0.5f, 0.f, 1.f, 2.f));
			T.Rock = Themes[0].Rock;
			T.Facade = Make.Facade(TEXT("MI_CityDusk"), FLinearColor(0.13f, 0.14f, 0.18f), WindowWarm, WindowCool, 0.42f, 7.f, 340.f);
			T.LampColour = FLinearColor(1.f, 0.88f, 0.74f);
			T.Lamp = Make.Light(TEXT("MI_LampNeutral"), FLinearColor(7.f, 5.9f, 4.7f));
			T.AccentColour = FLinearColor(0.25f, 0.55f, 1.f);
			T.Accent = Themes[0].Accent;
			T.Haze = 0.012f; T.HazeColour = FLinearColor(0.5f, 0.56f, 0.68f);
			T.Shadows = FLinearColor(0.94f, 0.98f, 1.08f); T.Highlights = FLinearColor(1.03f, 1.f, 0.96f);
		}
		{
			FTheme& T = Set(ETheme::Republic);
			T.Wall = Make.Surface(TEXT("MI_HullWall"), ESurface::Plated, Look(FLinearColor(0.36f, 0.39f, 0.43f), 1.f, 0.7f, 0.45f));
			T.Floor = Make.Surface(TEXT("MI_DeckFloor"), ESurface::Tread, Look(FLinearColor(0.115f, 0.125f, 0.14f), 0.9f, 0.6f, 0.45f));
			T.Ceiling = Make.Surface(TEXT("MI_HullDark"), ESurface::Plated, Look(FLinearColor(0.13f, 0.145f, 0.165f), 1.05f, 0.6f, 0.5f));
			T.Panel = Make.Surface(TEXT("MI_HullPanel"), ESurface::Plated, Look(FLinearColor(0.25f, 0.28f, 0.32f), 0.95f, 0.8f, 0.4f, 0.f, 1.f, 0.6f));
			T.Fabric = Make.Surface(TEXT("MI_Upholstery"), ESurface::Cloth, Look(FLinearColor(0.12f, 0.055f, 0.045f), 1.f, 0.f, 0.25f));
			T.Leather = BlackHide;
			T.Ground = Themes[1].Ground; T.Rock = Themes[0].Rock; T.Facade = Themes[1].Facade;
			T.LampColour = FLinearColor(0.72f, 0.86f, 1.f);
			T.Lamp = Make.Light(TEXT("MI_LampCool"), FLinearColor(4.4f, 6.2f, 8.4f));
			T.AccentColour = FLinearColor(1.f, 0.36f, 0.1f);
			T.Accent = Make.Light(TEXT("MI_AccentOrange"), FLinearColor(7.f, 2.2f, 0.4f));
			T.Haze = 0.02f; T.HazeColour = FLinearColor(0.35f, 0.47f, 0.6f);
			T.Shadows = FLinearColor(0.92f, 0.99f, 1.09f); T.Highlights = FLinearColor(1.03f, 1.f, 0.96f);
			T.Contrast = 1.08f;
		}
		{
			FTheme& T = Set(ETheme::Derelict);
			T.Wall = Make.Surface(TEXT("MI_WreckWall"), ESurface::Plated, Look(FLinearColor(0.17f, 0.18f, 0.18f), 1.15f, 1.f, 1.f));
			T.Floor = Make.Surface(TEXT("MI_WreckFloor"), ESurface::Tread, Look(FLinearColor(0.085f, 0.08f, 0.075f), 1.1f, 0.9f, 0.9f, 0.35f));
			T.Ceiling = Rusted;
			T.Panel = Rusted;
			T.Trim = Make.Surface(TEXT("MI_DullSteel"), ESurface::Brushed, Look(FLinearColor(0.25f, 0.24f, 0.23f), 1.4f, 0.8f, 0.9f));
			T.Fabric = Make.Surface(TEXT("MI_Canvas"), ESurface::Cloth, Look(FLinearColor(0.2f, 0.17f, 0.12f), 1.f, 0.f, 0.7f));
			T.Ground = Themes[1].Ground; T.Rock = Themes[0].Rock; T.Facade = Themes[1].Facade;
			T.LampColour = FLinearColor(1.f, 0.62f, 0.32f);
			T.Lamp = Make.Light(TEXT("MI_LampAmber"), FLinearColor(8.f, 3.7f, 1.1f));
			T.AccentColour = FLinearColor(1.f, 0.12f, 0.06f);
			T.Accent = Make.Light(TEXT("MI_AccentRed"), FLinearColor(6.5f, 0.35f, 0.15f));
			T.Haze = 0.045f; T.HazeColour = FLinearColor(0.42f, 0.38f, 0.33f);
			T.Shadows = FLinearColor(0.93f, 1.f, 1.05f); T.Highlights = FLinearColor(1.06f, 1.f, 0.92f);
			T.Saturation = 0.9f; T.Contrast = 1.1f;
		}
		{
			FTheme& T = Set(ETheme::Prison);
			T.Wall = Make.Surface(TEXT("MI_CellWall"), ESurface::Plaster, Look(FLinearColor(0.25f, 0.275f, 0.28f), 1.f, 0.f, 0.9f));
			T.Floor = Make.Surface(TEXT("MI_CellFloor"), ESurface::Plaster, Look(FLinearColor(0.12f, 0.13f, 0.135f), 0.7f, 0.f, 0.6f, 0.45f, 0.8f, 0.66f));
			T.Ceiling = Make.Surface(TEXT("MI_CellCeiling"), ESurface::Plaster, Look(FLinearColor(0.16f, 0.175f, 0.18f), 1.f, 0.f, 0.6f));
			T.Panel = Make.Surface(TEXT("MI_CellPanel"), ESurface::Plated, Look(FLinearColor(0.15f, 0.18f, 0.18f), 1.1f, 0.9f, 0.7f, 0.f, 1.f, 0.7f));
			T.Trim = Themes[3].Trim;
			T.Fabric = Themes[3].Fabric; T.Leather = BlackHide;
			T.Ground = Make.Surface(TEXT("MI_Dust"), ESurface::Soil, Look(FLinearColor(0.33f, 0.27f, 0.2f)));
			T.Rock = Make.Surface(TEXT("MI_GreyRock"), ESurface::Rock, Look(FLinearColor(0.23f, 0.215f, 0.2f)));
			T.Facade = Themes[1].Facade;
			T.LampColour = FLinearColor(0.8f, 1.f, 0.9f);
			T.Lamp = Make.Light(TEXT("MI_LampSickly"), FLinearColor(4.6f, 6.8f, 5.6f));
			T.AccentColour = Themes[3].AccentColour; T.Accent = Themes[3].Accent;
			T.Haze = 0.035f; T.HazeColour = FLinearColor(0.35f, 0.44f, 0.42f);
			T.Shadows = FLinearColor(0.93f, 1.02f, 1.03f); T.Highlights = FLinearColor(0.99f, 1.02f, 0.97f);
			T.Saturation = 0.85f; T.Contrast = 1.1f;
		}
		{
			FTheme& T = Set(ETheme::Undercity);
			T.Wall = Make.Surface(TEXT("MI_AlleyWall"), ESurface::Plaster, Look(FLinearColor(0.24f, 0.205f, 0.18f), 0.95f, 0.f, 1.f));
			T.Floor = Make.Surface(TEXT("MI_AlleyFloor"), ESurface::Plaster, Look(FLinearColor(0.1f, 0.1f, 0.11f), 0.85f, 0.f, 0.5f, 1.f, 1.f, 0.66f));
			T.Ceiling = Make.Surface(TEXT("MI_AlleyCeiling"), ESurface::Plated, Look(FLinearColor(0.1f, 0.105f, 0.11f), 1.1f, 0.9f, 0.9f));
			T.Panel = Make.Surface(TEXT("MI_AlleyPanel"), ESurface::Plated, Look(FLinearColor(0.09f, 0.185f, 0.19f), 1.05f, 1.f, 0.9f, 0.f, 1.f, 0.7f));
			T.Trim = Themes[3].Trim;
			T.Fabric = Make.Surface(TEXT("MI_Awning"), ESurface::Cloth, Look(FLinearColor(0.3f, 0.07f, 0.04f), 1.f, 0.f, 0.6f));
			T.Ground = T.Floor; T.Rock = Themes[4].Rock;
			T.Facade = Make.Facade(TEXT("MI_CityNight"), FLinearColor(0.05f, 0.052f, 0.065f), WindowWarm, FLinearColor(0.3f, 0.9f, 1.f), 0.5f, 9.f, 300.f);
			T.LampColour = FLinearColor(1.f, 0.66f, 0.38f);
			T.Lamp = Themes[3].Lamp;
			T.AccentColour = FLinearColor(0.1f, 0.85f, 1.f);
			T.Accent = Make.Light(TEXT("MI_AccentCyan"), FLinearColor(0.4f, 5.f, 6.5f));
			T.Haze = 0.05f; T.HazeColour = FLinearColor(0.3f, 0.36f, 0.45f);
			T.Shadows = FLinearColor(0.9f, 1.f, 1.1f); T.Highlights = FLinearColor(1.08f, 1.f, 0.92f);
			T.Saturation = 1.06f; T.Contrast = 1.12f;
		}
		{
			FTheme& T = Set(ETheme::Sith);
			T.Wall = Make.Surface(TEXT("MI_SithWall"), ESurface::Slab, Look(FLinearColor(0.085f, 0.075f, 0.082f), 1.3f, 0.f, 0.3f, 0.f, 1.2f, 1.6f));
			T.Floor = Make.Surface(TEXT("MI_SithFloor"), ESurface::Slab, Look(FLinearColor(0.045f, 0.04f, 0.045f), 0.55f, 0.f, 0.2f));
			T.Ceiling = Make.Surface(TEXT("MI_SithCeiling"), ESurface::Plaster, Look(FLinearColor(0.07f, 0.062f, 0.066f), 1.f, 0.f, 0.3f));
			T.Panel = Make.Surface(TEXT("MI_SithPanel"), ESurface::Brushed, Look(FLinearColor(0.1f, 0.085f, 0.09f), 0.8f, 0.7f, 0.2f));
			T.Trim = Copper;
			T.Wood = Ebony; T.Leather = BlackHide;
			T.Fabric = Make.Surface(TEXT("MI_SithCloth"), ESurface::Cloth, Look(FLinearColor(0.26f, 0.012f, 0.016f), 1.f, 0.f, 0.15f));
			T.Ground = Make.Surface(TEXT("MI_RedSand"), ESurface::Soil, Look(FLinearColor(0.38f, 0.15f, 0.08f)));
			T.Rock = Make.Surface(TEXT("MI_RedRock"), ESurface::Rock, Look(FLinearColor(0.31f, 0.125f, 0.075f)));
			T.Facade = Make.Facade(TEXT("MI_CitySith"), FLinearColor(0.05f, 0.035f, 0.04f), FLinearColor(1.f, 0.2f, 0.08f), WindowWarm, 0.22f, 6.f, 380.f);
			T.LampColour = FLinearColor(1.f, 0.42f, 0.2f);
			T.Lamp = Make.Light(TEXT("MI_LampEmber"), FLinearColor(8.5f, 2.3f, 0.6f));
			T.AccentColour = FLinearColor(1.f, 0.05f, 0.04f);
			T.Accent = Themes[3].Accent;
			T.Haze = 0.035f; T.HazeColour = FLinearColor(0.42f, 0.2f, 0.18f);
			T.Shadows = FLinearColor(1.03f, 0.95f, 1.02f); T.Highlights = FLinearColor(1.06f, 0.98f, 0.94f);
			T.Contrast = 1.14f;
		}
		{
			FTheme& T = Set(ETheme::Korriban);
			T = Themes[static_cast<int32>(ETheme::Sith)];
			T.Kind = ETheme::Korriban;
			T.Wall = Make.Surface(TEXT("MI_TombWall"), ESurface::Ashlar, Look(FLinearColor(0.32f, 0.155f, 0.095f), 1.f, 0.f, 0.7f, 0.f, 1.3f));
			T.Floor = Make.Surface(TEXT("MI_TombFloor"), ESurface::Ashlar, Look(FLinearColor(0.2f, 0.105f, 0.07f), 0.95f, 0.f, 0.7f, 0.f, 0.9f, 0.7f));
			T.Ceiling = Make.Surface(TEXT("MI_TombCeiling"), ESurface::Ashlar, Look(FLinearColor(0.16f, 0.08f, 0.055f), 1.f, 0.f, 0.6f, 0.f, 1.f, 1.3f));
			T.Panel = Make.Surface(TEXT("MI_TombPanel"), ESurface::Ashlar, Look(FLinearColor(0.23f, 0.105f, 0.068f), 0.95f, 0.f, 0.5f, 0.f, 1.4f, 0.5f));
			T.Haze = 0.03f; T.HazeColour = FLinearColor(0.6f, 0.3f, 0.2f);
		}
		{
			FTheme& T = Set(ETheme::Luxury);
			T.Wall = Make.Surface(TEXT("MI_HouseWall"), ESurface::Slab, Look(FLinearColor(0.12f, 0.155f, 0.13f), 0.9f, 0.f, 0.2f, 0.f, 0.9f, 1.8f));
			T.Floor = Make.Surface(TEXT("MI_HouseFloor"), ESurface::Slab, Look(FLinearColor(0.42f, 0.34f, 0.25f), 0.65f, 0.f, 0.2f, 0.f, 1.f, 0.8f));
			T.Ceiling = Make.Surface(TEXT("MI_HouseCeiling"), ESurface::Plaster, Look(FLinearColor(0.3f, 0.23f, 0.15f), 0.9f, 0.f, 0.2f, 0.f, 0.5f));
			T.Panel = Ebony; T.Trim = Gold; T.Wood = Ebony; T.Leather = BrownHide;
			T.Fabric = Make.Surface(TEXT("MI_HouseCloth"), ESurface::Cloth, Look(FLinearColor(0.24f, 0.022f, 0.035f), 1.f, 0.f, 0.15f));
			T.Ground = Themes[1].Ground; T.Rock = Themes[4].Rock; T.Facade = Themes[5].Facade;
			T.LampColour = FLinearColor(1.f, 0.67f, 0.36f);
			T.Lamp = Themes[0].Lamp;
			T.AccentColour = FLinearColor(1.f, 0.55f, 0.18f);
			T.Accent = Themes[2].Accent;
			T.Haze = 0.028f; T.HazeColour = FLinearColor(0.6f, 0.42f, 0.24f);
			T.Shadows = FLinearColor(0.94f, 1.f, 1.02f); T.Highlights = FLinearColor(1.07f, 1.01f, 0.9f);
			T.Saturation = 1.05f; T.Contrast = 1.1f;
		}
		{
			FTheme& T = Set(ETheme::Mandalore);
			T.Wall = Make.Surface(TEXT("MI_ClanWall"), ESurface::Plated, Look(FLinearColor(0.27f, 0.285f, 0.29f), 1.1f, 0.9f, 0.8f, 0.f, 1.2f, 1.3f));
			T.Floor = Make.Surface(TEXT("MI_ClanFloor"), ESurface::Plaster, Look(FLinearColor(0.17f, 0.165f, 0.155f), 0.9f, 0.f, 0.8f));
			T.Ceiling = Make.Surface(TEXT("MI_ClanCeiling"), ESurface::Plated, Look(FLinearColor(0.13f, 0.13f, 0.13f), 1.1f, 0.8f, 0.7f));
			T.Panel = Make.Surface(TEXT("MI_ClanPanel"), ESurface::Plated, Look(FLinearColor(0.2f, 0.075f, 0.04f), 1.05f, 1.f, 0.7f, 0.f, 1.f, 0.7f));
			T.Trim = DarkSteel;
			T.Fabric = Themes[3].Fabric; T.Leather = BlackHide;
			T.Ground = Make.Surface(TEXT("MI_GreyDust"), ESurface::Soil, Look(FLinearColor(0.4f, 0.37f, 0.33f)));
			T.Rock = Themes[4].Rock; T.Facade = Themes[0].Facade;
			T.LampColour = FLinearColor(1.f, 0.7f, 0.42f);
			T.Lamp = Themes[3].Lamp; T.AccentColour = Themes[2].AccentColour; T.Accent = Themes[2].Accent;
			T.Haze = 0.028f; T.HazeColour = FLinearColor(0.5f, 0.48f, 0.45f);
			T.Shadows = FLinearColor(0.95f, 1.f, 1.05f); T.Highlights = FLinearColor(1.04f, 1.f, 0.95f);
			T.Saturation = 0.92f; T.Contrast = 1.1f;
		}
		{
			FTheme& T = Set(ETheme::Rustic);
			T.Wall = Make.Surface(TEXT("MI_OldWall"), ESurface::Ashlar, Look(FLinearColor(0.37f, 0.335f, 0.27f), 1.f, 0.f, 0.9f, 0.f, 1.4f, 0.8f));
			T.Floor = Make.Surface(TEXT("MI_OldFloor"), ESurface::Ashlar, Look(FLinearColor(0.23f, 0.2f, 0.16f), 0.85f, 0.f, 0.6f, 0.15f, 0.9f, 0.66f));
			T.Ceiling = Make.Surface(TEXT("MI_OldCeiling"), ESurface::Planks, Look(FLinearColor(0.2f, 0.12f, 0.065f), 1.1f, 0.f, 0.6f, 0.f, 1.f, 1.6f));
			T.Panel = Make.Surface(TEXT("MI_OldPanel"), ESurface::Planks, Look(FLinearColor(0.27f, 0.165f, 0.09f), 1.05f, 0.f, 0.6f));
			T.Trim = BronzeTrim;
			T.Fabric = Make.Surface(TEXT("MI_OldCloth"), ESurface::Cloth, Look(FLinearColor(0.1f, 0.2f, 0.17f), 1.f, 0.f, 0.4f));
			T.Ground = Make.Surface(TEXT("MI_Earth"), ESurface::Soil, Look(FLinearColor(0.29f, 0.235f, 0.15f)));
			T.Rock = Make.Surface(TEXT("MI_MossRock"), ESurface::Rock, Look(FLinearColor(0.23f, 0.24f, 0.16f)));
			T.Facade = Themes[0].Facade;
			T.LampColour = Themes[0].LampColour; T.Lamp = Themes[0].Lamp;
			T.AccentColour = FLinearColor(0.35f, 1.f, 0.6f);
			T.Accent = Make.Light(TEXT("MI_AccentGreen"), FLinearColor(0.6f, 5.f, 2.2f));
			T.Haze = 0.03f; T.HazeColour = FLinearColor(0.6f, 0.55f, 0.42f);
			T.Shadows = FLinearColor(0.95f, 1.01f, 1.02f); T.Highlights = FLinearColor(1.05f, 1.01f, 0.93f);
		}		// The same Temple on two other worlds: red sandstone, and what a port has left over.
		for (const bool bRed : { true, false })
		{
			const FTheme Base = Themes[static_cast<int32>(ETheme::Rustic)];
			FTheme& T = Themes[static_cast<int32>(bRed ? ETheme::RedRustic : ETheme::GreyRustic)];
			T = Base;
			T.Wall = Make.Surface(bRed ? TEXT("MI_RedWall") : TEXT("MI_GreyWall"), bRed ? ESurface::Ashlar : ESurface::Plaster, bRed ? Look(FLinearColor(0.44f, 0.22f, 0.13f), 1.05f, 0.f, 0.7f, 0.f, 1.4f, 0.8f) : Look(FLinearColor(0.31f, 0.32f, 0.33f), 1.f, 0.f, 1.f));
			T.Floor = Make.Surface(bRed ? TEXT("MI_RedFloor") : TEXT("MI_GreyFloor"), ESurface::Ashlar, bRed ? Look(FLinearColor(0.27f, 0.15f, 0.095f), 0.95f, 0.f, 0.6f, 0.f, 0.9f, 0.66f) : Look(FLinearColor(0.15f, 0.155f, 0.165f), 0.8f, 0.f, 0.6f, 0.5f, 0.9f, 0.66f));
			T.Ground = Make.Surface(bRed ? TEXT("MI_RedEarth") : TEXT("MI_GreyEarth"), ESurface::Soil, bRed ? Look(FLinearColor(0.42f, 0.2f, 0.11f)) : Look(FLinearColor(0.2f, 0.195f, 0.185f)));
			T.Rock = Make.Surface(bRed ? TEXT("MI_RedRock") : TEXT("MI_PortRock"), ESurface::Rock, bRed ? Look(FLinearColor(0.38f, 0.19f, 0.12f)) : Look(FLinearColor(0.2f, 0.2f, 0.21f)));
			T.Fabric = Make.Surface(bRed ? TEXT("MI_RedCloth") : TEXT("MI_GreyCloth"), ESurface::Cloth, bRed ? Look(FLinearColor(0.32f, 0.17f, 0.035f), 1.f, 0.f, 0.4f) : Look(FLinearColor(0.12f, 0.15f, 0.22f), 1.f, 0.f, 0.4f));
			if (!bRed) { T.LampColour = Themes[2].LampColour; T.Lamp = Themes[2].Lamp; }
			T.HazeColour = bRed ? FLinearColor(0.7f, 0.45f, 0.3f) : FLinearColor(0.45f, 0.5f, 0.56f);
		}

		{
			FTheme& T = Set(ETheme::Frost);
			T = Themes[static_cast<int32>(ETheme::Republic)];
			T.Kind = ETheme::Frost;
			T.Wall = Make.Surface(TEXT("MI_FrostWall"), ESurface::Plated, Look(FLinearColor(0.44f, 0.48f, 0.52f), 1.f, 0.9f, 0.6f, 0.f, 1.f, 1.2f));
			T.Ground = Make.Surface(TEXT("MI_Snow"), ESurface::Soil, Look(FLinearColor(0.72f, 0.79f, 0.88f), 0.7f, 0.f, 0.f, 0.2f, 0.6f, 1.6f));
			T.Rock = Make.Surface(TEXT("MI_IceRock"), ESurface::Rock, Look(FLinearColor(0.42f, 0.5f, 0.58f), 0.6f));
			T.Haze = 0.03f; T.HazeColour = FLinearColor(0.55f, 0.68f, 0.82f);
		}
		{
			FTheme& T = Set(ETheme::Foundry);
			T = Themes[static_cast<int32>(ETheme::Derelict)];
			T.Kind = ETheme::Foundry;
			T.Wall = Make.Surface(TEXT("MI_WorksWall"), ESurface::Plaster, Look(FLinearColor(0.17f, 0.15f, 0.135f), 1.f, 0.f, 1.f));
			T.Ceiling = T.Panel;
			T.Accent = Themes[2].Accent; T.AccentColour = Themes[2].AccentColour;
			T.Haze = 0.055f; T.HazeColour = FLinearColor(0.5f, 0.35f, 0.24f);
		}
		{
			// Red ground, black roots, and sheds that were put up in a year.
			FTheme& T = Set(ETheme::Dathomir);
			T = Themes[static_cast<int32>(ETheme::Derelict)];
			T.Kind = ETheme::Dathomir;
			T.Wall = Make.Surface(TEXT("MI_ShedWall"), ESurface::Plated, Look(FLinearColor(0.2f, 0.17f, 0.16f), 1.05f, 0.7f, 1.f, 0.f, 1.2f));
			T.Floor = Make.Surface(TEXT("MI_ShedFloor"), ESurface::Plaster, Look(FLinearColor(0.11f, 0.085f, 0.08f), 0.85f, 0.f, 1.f, 0.25f));
			T.Ceiling = Make.Surface(TEXT("MI_ShedCeiling"), ESurface::Plated, Look(FLinearColor(0.09f, 0.075f, 0.075f), 1.1f, 0.6f, 0.8f));
			T.Ground = Make.Surface(TEXT("MI_RedSoil"), ESurface::Soil, Look(FLinearColor(0.15f, 0.045f, 0.032f), 0.95f, 0.f, 0.3f, 0.2f));
			T.Rock = Make.Surface(TEXT("MI_BlackRock"), ESurface::Ashlar, Look(FLinearColor(0.07f, 0.05f, 0.05f), 0.95f, 0.f, 0.3f, 0.f, 1.6f, 2.4f));
			T.Facade = T.Rock;
			T.LampColour = FLinearColor(1.f, 0.62f, 0.34f);
			T.Haze = 0.04f; T.HazeColour = FLinearColor(0.62f, 0.2f, 0.14f);
			T.Shadows = FLinearColor(1.05f, 0.93f, 0.96f); T.Highlights = FLinearColor(1.06f, 0.98f, 0.92f);
			T.Saturation = 1.06f; T.Contrast = 1.14f;
		}
		{
			// A town that was finished before anybody was asked: pale, straight, swept twice a day.
			FTheme& T = Set(ETheme::Newtown);
			T = Themes[static_cast<int32>(ETheme::Senate)];
			T.Kind = ETheme::Newtown;
			T.Wall = Make.Surface(TEXT("MI_TownWall"), ESurface::Slab, Look(FLinearColor(0.5f, 0.46f, 0.42f), 0.9f, 0.f, 0.12f, 0.f, 0.8f, 1.6f));
			T.Floor = Make.Surface(TEXT("MI_TownFloor"), ESurface::Slab, Look(FLinearColor(0.3f, 0.27f, 0.25f), 0.7f, 0.f, 0.15f, 0.1f, 0.9f, 1.1f));
			T.Ceiling = Make.Surface(TEXT("MI_TownCeiling"), ESurface::Plaster, Look(FLinearColor(0.4f, 0.37f, 0.34f), 0.95f, 0.f, 0.1f, 0.f, 0.5f));
			T.Fabric = Make.Surface(TEXT("MI_TownCloth"), ESurface::Cloth, Look(FLinearColor(0.3f, 0.03f, 0.03f), 1.f, 0.f, 0.05f));
			T.Ground = Make.Surface(TEXT("MI_ArenaSand"), ESurface::Soil, Look(FLinearColor(0.4f, 0.24f, 0.17f), 1.f, 0.f, 0.2f));
			T.Rock = Themes[static_cast<int32>(ETheme::Dathomir)].Rock;
			T.LampColour = FLinearColor(1.f, 0.86f, 0.68f);
			T.Haze = 0.02f; T.HazeColour = FLinearColor(0.6f, 0.36f, 0.28f);
			T.Shadows = FLinearColor(1.02f, 0.97f, 0.98f); T.Highlights = FLinearColor(1.05f, 1.f, 0.94f);
			T.Saturation = 0.96f; T.Contrast = 1.1f;
		}
		{
			// The ghost ship: nothing in it was made for anybody with eyes.
			FTheme& T = Set(ETheme::Spectre);
			T = Themes[static_cast<int32>(ETheme::Derelict)];
			T.Kind = ETheme::Spectre;
			T.Wall = Make.Surface(TEXT("MI_GhostWall"), ESurface::Plated, Beneath(Look(FLinearColor(0.045f, 0.05f, 0.06f), 0.72f, 0.05f, 0.25f, 0.f, 1.1f, 1.4f), FLinearColor(0.085f, 0.095f, 0.11f)));
			T.Floor = Make.Surface(TEXT("MI_GhostFloor"), ESurface::Plated, Beneath(Look(FLinearColor(0.035f, 0.038f, 0.045f), 0.6f, 0.05f, 0.3f, 0.f, 0.9f, 0.8f), FLinearColor(0.085f, 0.095f, 0.11f)));
			T.Ceiling = Make.Surface(TEXT("MI_GhostCeiling"), ESurface::Plated, Beneath(Look(FLinearColor(0.03f, 0.032f, 0.036f), 0.9f, 0.05f, 0.3f, 0.f, 1.2f, 1.8f), FLinearColor(0.085f, 0.095f, 0.11f)));
			T.Panel = T.Wall;
			T.LampColour = FLinearColor(0.62f, 0.8f, 1.f);
			T.AccentColour = FLinearColor(1.f, 0.12f, 0.07f);
			T.Haze = 0.03f; T.HazeColour = FLinearColor(0.2f, 0.32f, 0.45f);
			T.Shadows = FLinearColor(0.9f, 0.99f, 1.1f); T.Highlights = FLinearColor(1.02f, 1.f, 1.f);
			T.Saturation = 0.9f; T.Contrast = 1.18f;
		}
		{
			// Everything sweats.
			FTheme& T = Set(ETheme::Swamp);
			T = Themes[static_cast<int32>(ETheme::Undercity)];
			T.Kind = ETheme::Swamp;
			T.Wall = Make.Surface(TEXT("MI_PalaceWall"), ESurface::Plaster, Look(FLinearColor(0.23f, 0.19f, 0.11f), 0.8f, 0.f, 1.f, 0.f, 1.3f, 1.2f));
			T.Floor = Make.Surface(TEXT("MI_PalaceFloor"), ESurface::Ashlar, Look(FLinearColor(0.13f, 0.12f, 0.07f), 0.7f, 0.f, 1.f, 0.55f, 1.1f));
			T.Ceiling = Make.Surface(TEXT("MI_PalaceCeiling"), ESurface::Plaster, Look(FLinearColor(0.15f, 0.12f, 0.07f), 0.9f, 0.f, 1.f, 0.f, 1.2f));
			T.Ground = Make.Surface(TEXT("MI_Mud"), ESurface::Soil, Look(FLinearColor(0.085f, 0.075f, 0.035f), 0.7f, 0.f, 0.6f, 0.7f));
			T.LampColour = FLinearColor(1.f, 0.72f, 0.36f);
			T.Haze = 0.045f; T.HazeColour = FLinearColor(0.42f, 0.46f, 0.2f);
			T.Shadows = FLinearColor(0.97f, 1.02f, 0.9f); T.Highlights = FLinearColor(1.05f, 1.02f, 0.88f);
			T.Saturation = 1.f; T.Contrast = 1.1f;
		}
		{
			// A sea that dried up. There is nothing on it to rest the eyes on.
			FTheme& T = Set(ETheme::Salt);
			T = Themes[static_cast<int32>(ETheme::Mandalore)];
			T.Kind = ETheme::Salt;
			T.Ground = Make.Surface(TEXT("MI_Salt"), ESurface::Soil, Look(FLinearColor(0.72f, 0.7f, 0.66f), 0.8f, 0.f, 0.f, 0.1f, 0.8f, 1.8f));
			T.Floor = T.Ground;
			T.Wall = Make.Surface(TEXT("MI_SaltCrust"), ESurface::Ashlar, Look(FLinearColor(0.6f, 0.57f, 0.52f), 0.9f, 0.f, 0.1f, 0.f, 1.5f, 1.6f));
			T.Rock = T.Wall;
			T.Haze = 0.012f; T.HazeColour = FLinearColor(0.6f, 0.68f, 0.8f);
			T.Shadows = FLinearColor(0.92f, 0.98f, 1.1f); T.Highlights = FLinearColor(1.04f, 1.01f, 0.95f);
			T.Saturation = 1.04f; T.Contrast = 1.12f;
		}
		UMaterialInterface* RedGrass = Make.Surface(TEXT("MI_GrassRed"), ESurface::Leather, Look(FLinearColor(0.2f, 0.022f, 0.02f), 1.f, 0.f, 0.2f));
		auto Grows = [&](std::initializer_list<ETheme> Kinds, UMaterialInterface* Grass) { for (const ETheme Kind : Kinds) { Themes[static_cast<int32>(Kind)].Grass = Grass; } };
		Grows({ ETheme::Rustic, ETheme::Republic, ETheme::GreyRustic }, GreenGrass);
		Grows({ ETheme::Mandalore, ETheme::Derelict }, StrawGrass);
		Grows({ ETheme::Korriban, ETheme::RedRustic, ETheme::Foundry }, DeadGrass);
		Grows({ ETheme::Dathomir }, RedGrass);
		Grows({ ETheme::Swamp }, GreenGrass);
		Grows({ ETheme::Spectre, ETheme::Newtown, ETheme::Salt }, nullptr);
		// Hoods are made of this, and they move.
		Moving(Themes[0].Fabric);
		return true;
	}
}
