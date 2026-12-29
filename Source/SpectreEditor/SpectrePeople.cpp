// Star Wars: The Spectre - skin, eyes and hair for the people of the game.

#include "SpectrePeople.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/SubsurfaceProfile.h"
#include "Engine/Texture.h"
#include "Materials/MaterialExpressionLocalPosition.h"
#include "Materials/MaterialExpressionPreSkinnedNormal.h"
#include "Materials/MaterialExpressionPreSkinnedPosition.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionTextureObjectParameter.h"
#include "Materials/MaterialExpressionVertexInterpolator.h"
#include "Materials/MaterialExpressionVertexNormalWS.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "SpectreMaterialKit.h"
#include "SpectreMeshKit.h"

namespace SpectrePeople
{
	namespace
	{
		using namespace SpectreMaterialKit;
		using SpectreMeshKit::FQuadSink;

		const TCHAR* const Plugin = TEXT("/MetaHumanCharacter/");
		/** The head bone in the head's own space, in which the face looks along Y. */
		const FVector3f HeadBone(0.f, 0.92f, 154.49f);
		/** An egg that follows the skull. */
		const FVector3f SkullCentre(0.f, 2.2f, 162.2f);
		const FVector3f SkullSize(7.9f, 9.8f, 9.7f);

		/** Height of the hairline around the head, by the angle from the nose. The shader has the same table. */
		float Hairline(const FVector3f& P)
		{
			static const FVector2f Line[] = { { 0.f, 166.7f }, { 22.f, 166.6f }, { 42.f, 165.4f }, { 56.f, 163.4f }, { 68.f, 161.4f }, { 77.f, 158.4f }, { 87.f, 158.4f }, { 91.f, 162.8f }, { 116.f, 162.4f }, { 124.f, 157.f }, { 142.f, 152.6f }, { 181.f, 151.6f } };
			const float Angle = FMath::RadiansToDegrees(FMath::Atan2(FMath::Abs(P.X), P.Y - 2.2f));
			for (int32 Index = 1; Index < UE_ARRAY_COUNT(Line); ++Index)
			{
				if (Angle <= Line[Index].X) { return P.Z - FMath::GetMappedRangeValueClamped(FVector2f(Line[Index - 1].X, Line[Index].X), FVector2f(Line[Index - 1].Y, Line[Index].Y), Angle); }
			}
			return -100.f;
		}

		const TCHAR* const SkinCode = TEXT(R"(
struct FBlotch
{
	float Hash(float3 Q) { Q = frac(Q * 0.3183099 + 0.1); Q *= 17.0; return frac(Q.x * Q.y * Q.z * (Q.x + Q.y + Q.z)); }
	float Noise(float3 Q)
	{
		float3 I = floor(Q), F = frac(Q);
		F = F * F * (3.0 - 2.0 * F);
		return lerp(lerp(lerp(Hash(I), Hash(I + float3(1,0,0)), F.x), lerp(Hash(I + float3(0,1,0)), Hash(I + float3(1,1,0)), F.x), F.y),
			lerp(lerp(Hash(I + float3(0,0,1)), Hash(I + float3(1,0,1)), F.x), lerp(Hash(I + float3(0,1,1)), Hash(I + float3(1,1,1)), F.x), F.y), F.z);
	}
	float Many(float3 Q) { return Noise(Q) * 0.5 + Noise(Q * 2.1 + 5.0) * 0.3 + Noise(Q * 4.3 + 9.0) * 0.2; }
} Cloudy;
float X = abs(P.x);
float2 UV = Coords;
float3 Cheeks = Texture2DSample(RegionA, RegionASampler, UV).rgb;
float3 Parts = Texture2DSample(RegionB, RegionBSampler, UV).rgb;
float3 Blotch = float3(Cloudy.Many(P * 0.9), Cloudy.Many(P * 1.7 + 31.0), Cloudy.Many(P * 1.3 + 77.0));
float3 Pores = Texture2DSample(Pore, PoreSampler, UV * 26.0).xyz;
float Open = Texture2DSample(Hollow, HollowSampler, UV).a;
float Bake = Texture2DSample(Shine, ShineSampler, UV).r;
// Blood lies nearer to the surface in some places than in others.
float3 C = Skin * (0.9 + 0.2 * Blotch.g);
float Flush = saturate(Cheeks.r * 0.42 + Cheeks.b * 0.6 + Parts.b * 0.45 + Cheeks.g * 0.12) * lerp(0.6, 1.0, Blotch.r);
C = lerp(C, Skin * float3(1.2, 0.76, 0.7), Flush);
C = lerp(C, Skin * float3(0.74, 0.55, 0.55), Parts.g * 0.45);
C = lerp(C, Skin * lerp(float3(0.92, 0.55, 0.52), LipColour.rgb * 2.0, LipColour.a), smoothstep(0.12, 0.6, Parts.r) * 0.85);
C *= lerp(0.74, 1.0, smoothstep(1.0, 3.0, length(float2(X - 3.2, (P.z - 160.7) * 1.35))));
float Age = Lines * saturate(1.0 - abs(frac(P.z * 0.62 + sin(P.x * 0.7) * 0.18) - 0.5) * 5.0) * smoothstep(163.8, 164.6, P.z) * smoothstep(4.6, 2.4, X) * step(8.0, P.y);
C *= 1.0 - Age * 0.2;
// Where a beard would grow.
float Jaw = smoothstep(147.4, 149.0, P.z) * smoothstep(2.0, 4.0, P.y) * smoothstep(1.0, -0.6, P.z - (155.2 + max(X - 4.4, 0.0) * 0.9)) * smoothstep(0.75, 1.15, length(float2(P.x / 2.7, (P.z - 153.4) / 1.05)));
float Grain = frac(sin(dot(floor(UV * 900.0), float2(12.9898, 78.233))) * 43758.5453);
C = lerp(C, Hair.rgb * 0.8 + Skin * 0.12, Jaw * Stubble * (0.3 + 0.5 * Grain));
// The scalp below the hair.
float Angle = degrees(atan2(X, P.y - 2.2));
float Edge = Angle < 22.0 ? 166.65 : Angle < 42.0 ? lerp(166.6, 165.4, (Angle - 22.0) / 20.0) : Angle < 56.0 ? lerp(165.4, 163.4, (Angle - 42.0) / 14.0) : Angle < 68.0 ? lerp(163.4, 161.4, (Angle - 56.0) / 12.0) : Angle < 77.0 ? lerp(161.4, 158.4, (Angle - 68.0) / 9.0) : Angle < 87.0 ? 158.4 : Angle < 91.0 ? lerp(158.4, 162.8, (Angle - 87.0) / 4.0) : Angle < 116.0 ? 162.6 : Angle < 124.0 ? lerp(162.4, 157.0, (Angle - 116.0) / 8.0) : Angle < 142.0 ? lerp(157.0, 152.6, (Angle - 124.0) / 18.0) : 152.0;
bool bEar = X > 8.0 && P.z < 162.6;
C = lerp(C, Hair.rgb * 0.75 + Skin * 0.05, bEar ? 0.0 : smoothstep(-0.2, 1.2, P.z - Edge + (Blotch.b - 0.5) * 1.4) * Scalp * (0.75 + 0.25 * Grain));
// Paint or tattoos: bars that follow the bones of the face.
float Bars = min(abs(frac(P.z * 0.21 + X * 0.045 + 0.1) - 0.5), abs(X - 1.0 - max(P.z - 163.0, 0.0) * 0.6) * 0.3 + step(P.z, 162.0));
C = lerp(C, Mark.rgb, Mark.a * smoothstep(0.13, 0.1, Bars) * smoothstep(0.6, 1.6, length(float2(X - 3.1, P.z - 160.3)) - 0.6) * step(148.0, P.z) * (1.0 - Parts.r));
float Rough = lerp(0.42, 0.62, Bake) + (Blotch.r - 0.5) * 0.1 - Parts.r * 0.14 + Jaw * Stubble * 0.12;
float Raw = 1.0, Bump = 0.55;
C *= lerp(0.62, 1.0, saturate(Open * 1.15));
// The neck disappears in whatever is worn.
float Line = P.y > 1.0 ? Collar.x + X * Collar.y : Collar.x + 6.0;
float Under = Line - P.z;
if (Under > 0.0)
{
	float Weave = 0.94 + 0.12 * (Blotch.r - 0.5);
	C = lerp(Second, Main, step(1.3, Under)) * Weave * lerp(0.45, 1.0, saturate(abs(Under - 1.3) * 5.0)) * lerp(0.5, 1.0, saturate(Under * 4.0));
	Rough = 0.88; Raw = 0.0; Bump = 0.0;
}
C += Flash * 0.4;
OutRough = saturate(Rough);
OutNormal = normalize(float3((Pores.xy * 2.0 - (Pores.z > 0.0 ? 1.0 : 0.0)) * Bump * 0.35, 1.0));
OutRaw = Raw;
OutGlow = Flash * float3(1.0, 0.75, 0.5);
return C;
)");

		/** Every face has the same bones. These move the skin by up to a centimetre, along its own normal. */
		const TCHAR* const GrownCode = TEXT(R"(
float3 P = P0 + float3(0.0, 0.92, 154.49);
float X = abs(P.x);
float Far = 0.0;
#define HILL(CX, CY, CZ, R) exp(-(pow(X - (CX), 2.0) + pow(P.y - (CY), 2.0) + pow(P.z - (CZ), 2.0)) / ((R) * (R)))
Far += Jaw * (HILL(5.6, 5.4, 152.2, 2.9) + 0.4 * HILL(3.2, 9.0, 150.4, 2.0));
Far += Chin * HILL(0.0, 11.9, 149.9, 1.7);
Far += Cheek * HILL(5.0, 9.2, 157.2, 2.1);
Far += Brow * HILL(2.8, 11.2, 163.2, 1.9);
Far += Lips * HILL(0.0, 12.3, 153.4, 1.4);
return Away * max(Far, -0.6);
)");

		const TCHAR* const ShapeCode = TEXT(R"(
float X = abs(P.x);
float Far = 0.0;
#define HILL(CX, CY, CZ, R) exp(-(pow(X - (CX), 2.0) + pow(P.y - (CY), 2.0) + pow(P.z - (CZ), 2.0)) / ((R) * (R)))
Far += Jaw * (HILL(5.6, 5.4, 152.2, 2.9) + 0.4 * HILL(3.2, 9.0, 150.4, 2.0));
Far += Chin * HILL(0.0, 11.9, 149.9, 1.7);
Far += Nose * (HILL(0.0, 13.8, 157.0, 1.5) + 0.6 * HILL(0.9, 12.6, 156.6, 0.9));
Far += Bridge * HILL(0.0, 12.2, 160.2, 1.2);
Far += Cheek * HILL(5.0, 9.2, 157.2, 2.1);
Far += Brow * HILL(2.8, 11.2, 163.2, 1.9);
Far += Lips * HILL(0.0, 12.3, 153.4, 1.4);
Far += Neck * smoothstep(149.0, 146.0, P.z) * smoothstep(138.0, 144.0, P.z);
float Line = P.y > 1.0 ? Collar.x + X * Collar.y : Collar.x + 6.0;
// The seam to the body is one line of shared corners: both sides have to stand off by the same amount there.
Far += step(P.z, Line) * Loose * lerp(1.0, 0.45, smoothstep(141.5, 147.0, P.z));
// The body it was not made for is a little smaller: the edge runs on below the clothes, so that nobody looks in.
return Away * Far - normalize(TransformLocalVectorToWorld(Parameters, float3(0, 0, 1))) * 4.5 * smoothstep(139.5, 135.0, P.z);
)");

		const TCHAR* const EyeCode = TEXT(R"(
float2 D = Coords - 0.5;
float R = length(D);
float Turn = atan2(D.y, D.x);
float3 White = Texture2DSample(Sclera, ScleraSampler, Coords).rgb * float3(0.86, 0.84, 0.82);
float Ray = sin(Turn * 41.0 + sin(Turn * 7.0) * 3.0) * 0.5 + sin(Turn * 97.0 + 1.3) * 0.3;
float In = saturate((R - 0.055) / 0.1);
float3 C = Iris * (0.75 + 0.35 * Ray * In) * lerp(1.5, 0.7, In);
C = lerp(C, Iris * float3(1.5, 1.1, 0.6), exp(-pow((In - 0.18) * 6.0, 2.0)) * 0.5);
C *= lerp(1.0, 0.18, smoothstep(0.12, 0.158, R));
C *= smoothstep(0.052, 0.062, R);
C = lerp(C, White, smoothstep(0.152, 0.17, R));
// The lid throws a shadow on the ball.
C *= lerp(0.38, 1.0, smoothstep(0.27, 0.44, Coords.y));
OutGlow = Iris * Glow * smoothstep(0.165, 0.12, R) * smoothstep(0.05, 0.07, R);
return C;
)");

		const TCHAR* const HairCode = TEXT(R"(
float Lock = frac(sin(dot(floor(P * 2.3), float3(12.9898, 78.233, 37.719))) * 43758.5453);
float Strand = frac(sin(dot(floor(P * float3(17.0, 9.0, 5.0)), float3(39.346, 11.135, 83.155))) * 24634.634);
float3 C = Hair.rgb * (0.62 + 0.4 * Lock + 0.45 * Strand);
C = lerp(C, float3(0.5, 0.49, 0.47), Grey * step(1.0 - Grey, Strand));
OutRough = 0.38 + 0.2 * Strand;
OutGlow = Flash * float3(1.0, 0.75, 0.5);
return C;
)");

		/**
		 * The mesh is only a grid: its angle around the body and its way down from belt (1) to hem (0) are all that counts. At each
		 * height the cloth is the outline around two circles, one for each leg.
		 */
		const TCHAR* const RobeCode = TEXT(R"(
float Down = 1.0 - saturate(P.z / 100.0);
float Turn = atan2(P.y, P.x);
float2 Way = float2(cos(Turn), sin(Turn));
float Inner = length(P.xy) < 40.0 ? 1.0 : 0.0;
float Reach = Down * Long;
float3 L, R;
if (Reach < 1.0) { L = lerp(HipL, KneeL, Reach); R = lerp(HipR, KneeR, Reach); }
else { L = lerp(KneeL, FootL, Reach - 1.0); R = lerp(KneeR, FootR, Reach - 1.0); }
// The belt sits above the hips.
float3 Rise = float3(0, 0, 4.0 * saturate(1.0 - Reach * 3.0));
L += Rise; R += Rise;
float Thick = lerp(15.5, 11.5, saturate(Reach * 1.3)) + Down * Down * Flare;
float3 Waist = (L + R) * 0.5;
float A = dot(L.xy, Way), B = dot(R.xy, Way);
float Share = saturate(0.5 + (A - B) / 9.0);
float3 Mid = lerp(R, L, Share);
float2 Round = Mid.xy + Way * (Thick * float2(1.0, 0.86));
float2 Belt = Waist.xy + Way * float2(17.9, 13.6) + float2(0, 1.6);
float2 Flat = lerp(Belt, Round, smoothstep(0.0, 0.3, Down));
float Fold = (sin(Turn * 9.0 + sin(Turn * 3.0) * 1.4) * 0.6 + sin(Turn * 17.0 + 1.0) * 0.3) * Down * 1.9;
Flat += Way * (Fold - Inner * 0.5) + Swing.xy * Down * Down;
float3 At = float3(Flat, Mid.z + Swing.z * 0.2 * Down + abs(Swing.y) * 0.12 * Down);
OutWay = normalize(float3(Way + float2(-Way.y, Way.x) * cos(Turn * 9.0 + sin(Turn * 3.0) * 1.4) * 0.45 * Down, 0.12)) * (Inner > 0.5 ? -1.0 : 1.0);
return TransformLocalVectorToWorld(Parameters, At - P);
)");

		const TCHAR* const RobeLook = TEXT(R"(
float Down = 1.0 - saturate(P.z / 100.0);
float Turn = atan2(P.y, P.x);
float Around = Turn * 26.0, Along = Down * Long * 42.0;
float2 Weave = float2(Around, Along) / 26.0;
float3 Shade = Texture2DSample(ClothShade, ClothShadeSampler, Weave).rgb;
float3 Bump = UnpackNormalMap(Texture2DSample(ClothNormal, ClothNormalSampler, Weave)).xyz;
float3 C = Main * 2.0 * lerp(0.5, Shade.g, 0.8);
float Hem = Long * 42.0 * (1.0 - Down);
if (Hem < 3.4) { C = Second * 2.0 * lerp(0.5, Shade.g, 0.8); }
C *= 1.0 - 0.6 * saturate(1.0 - abs(Hem - 3.4) / 0.4);
// It opens in front, one side over the other.
float Front = abs(Turn - 1.44) * 20.0;
C *= 1.0 - 0.7 * saturate(1.0 - Front / 0.45);
float Fold = sin(Turn * 9.0 + sin(Turn * 3.0) * 1.4) * 0.6 + sin(Turn * 17.0 + 1.0) * 0.3;
C *= 1.0 + Fold * 0.24 * Down;
C = lerp(C, float3(0.13, 0.105, 0.08), saturate((9.0 - Hem) / 9.0) * 0.35);
C *= length(P.xy) < 40.0 ? 0.35 : 1.0;
float3 Out = normalize(TransformLocalVectorToWorld(Parameters, Facing));
float3 Side = normalize(cross(Out, float3(0, 0, 1)) + 0.0001);
OutNormal = normalize(Out + (Side * Bump.x + cross(Side, Out) * Bump.y) * 0.4);
OutGlow = Flash * float3(1.0, 0.75, 0.5);
return C;
)");

		UTexture* PluginTexture(const TCHAR* Path)
		{
			const FString Package = FString(Plugin) + Path;
			return LoadObject<UTexture>(nullptr, *(Package + TEXT(".") + FPackageName::GetShortName(Package)));
		}

		UMaterialExpressionCustom* Shader(UMaterial& Material, const TCHAR* Description, const TCHAR* Code, std::initializer_list<TPair<const TCHAR*, ECustomMaterialOutputType>> Outputs, int32 Y = 0)
		{
			UMaterialExpressionCustom* Result = Add<UMaterialExpressionCustom>(Material, -300, Y);
			Result->Description = Description;
			Result->Code = Code;
			Result->OutputType = CMOT_Float3;
			Result->Inputs.Reset();
			for (const TPair<const TCHAR*, ECustomMaterialOutputType>& Output : Outputs)
			{
				FCustomOutput& Extra = Result->AdditionalOutputs.AddDefaulted_GetRef();
				Extra.OutputName = Output.Key;
				Extra.OutputType = Output.Value;
			}
			Result->RebuildOutputs();
			return Result;
		}

		void FeedTexture(UMaterial& Material, UMaterialExpressionCustom& Code, const TCHAR* Name, const TCHAR* Path)
		{
			UMaterialExpressionTextureObjectParameter* Object = Add<UMaterialExpressionTextureObjectParameter>(Material, -900, -200);
			Object->ParameterName = Name;
			Object->Texture = PluginTexture(Path);
			Object->AutoSetSampleType();
			Feed(Code, Name, Object);
		}

		void FeedNumbers(UMaterial& Material, UMaterialExpressionCustom& Code, std::initializer_list<const TCHAR*> Names)
		{
			for (const TCHAR* Name : Names) { Feed(Code, Name, Number(Material, Name, 0.f)); }
		}

		void FinishFor(UMaterial& Material, bool bSkeletal)
		{
			bool bRecompile = false;
			if (bSkeletal) { UMaterialEditingLibrary::SetMaterialUsage(&Material, MATUSAGE_SkeletalMesh, bRecompile); }
			Finish(Material);
		}

		/** The colour parameter with its fourth number. */
		UMaterialExpression* Colour4(UMaterial& Material, UMaterialExpressionCustom& Code, const TCHAR* Name, const FLinearColor& Default)
		{
			UMaterialExpression* Made = Colour(Material, Name, Default);
			Feed(Code, Name, Made, Made->GetOutputs().Num() - 1);
			return Made;
		}

		void MakeSkin()
		{
			UMaterial* Material = Fresh<UMaterial>(TEXT("M_Skin"));
			Material->SetShadingModel(MSM_SubsurfaceProfile);
			Material->SubsurfaceProfile = LoadObject<USubsurfaceProfile>(nullptr, TEXT("/MetaHumanCharacter/Lookdev_UHM/Skin/Materials/SSP_skin_unified.SSP_skin_unified"));
			UMaterialExpressionCustom* Code = Shader(*Material, TEXT("Skin"), SkinCode, { { TEXT("OutNormal"), CMOT_Float3 }, { TEXT("OutRough"), CMOT_Float1 }, { TEXT("OutRaw"), CMOT_Float1 }, { TEXT("OutGlow"), CMOT_Float3 } });
			UMaterialExpressionVertexInterpolator* Carrier = Add<UMaterialExpressionVertexInterpolator>(*Material, -600, 300);
			Carrier->Input.Connect(0, Add<UMaterialExpressionPreSkinnedPosition>(*Material, -900, 300));
			Feed(*Code, TEXT("P"), Carrier);
			Feed(*Code, TEXT("Coords"), Add<UMaterialExpressionTextureCoordinate>(*Material, -900, 200));
			FeedTexture(*Material, *Code, TEXT("RegionA"), TEXT("Lookdev_UHM/Skin/Textures/T_SkinAccentRegions_001"));
			FeedTexture(*Material, *Code, TEXT("RegionB"), TEXT("Lookdev_UHM/Skin/Textures/T_SkinAccentRegions_002"));
			FeedTexture(*Material, *Code, TEXT("Pore"), TEXT("Textures/T_SkinMicroNormal"));
			FeedTexture(*Material, *Code, TEXT("Hollow"), TEXT("Textures/T_MH_BentNormal_AO"));
			FeedTexture(*Material, *Code, TEXT("Shine"), TEXT("Textures/T_RoughnessBake"));
			Feed(*Code, TEXT("Skin"), Colour(*Material, TEXT("Skin"), FLinearColor(0.42f, 0.24f, 0.15f)));
			Feed(*Code, TEXT("Main"), Colour(*Material, TEXT("Main"), FLinearColor(0.45f, 0.32f, 0.2f)));
			Feed(*Code, TEXT("Second"), Colour(*Material, TEXT("Second"), FLinearColor(0.2f, 0.15f, 0.1f)));
			Colour4(*Material, *Code, TEXT("Hair"), FLinearColor(0.03f, 0.02f, 0.015f));
			Colour4(*Material, *Code, TEXT("LipColour"), FLinearColor(0.5f, 0.1f, 0.1f, 0.f));
			Colour4(*Material, *Code, TEXT("Mark"), FLinearColor(0.f, 0.f, 0.f, 0.f));
			UMaterialExpression* Collar = Colour4(*Material, *Code, TEXT("Collar"), FLinearColor(141.f, 0.9f, 0.f, 0.f));
			FeedNumbers(*Material, *Code, { TEXT("Stubble"), TEXT("Scalp"), TEXT("Lines"), TEXT("Flash") });
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, FString(), MP_BaseColor);
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, TEXT("OutNormal"), MP_Normal);
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, TEXT("OutRough"), MP_Roughness);
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, TEXT("OutRaw"), MP_Opacity);
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, TEXT("OutGlow"), MP_EmissiveColor);

			UMaterialExpressionCustom* Shape = Shader(*Material, TEXT("The features of one person"), ShapeCode, {}, 700);
			Feed(*Shape, TEXT("P"), Add<UMaterialExpressionPreSkinnedPosition>(*Material, -900, 700));
			Feed(*Shape, TEXT("Away"), Add<UMaterialExpressionVertexNormalWS>(*Material, -900, 800));
			Feed(*Shape, TEXT("Collar"), Collar, Collar->GetOutputs().Num() - 1);
			FeedNumbers(*Material, *Shape, { TEXT("Jaw"), TEXT("Chin"), TEXT("Nose"), TEXT("Bridge"), TEXT("Cheek"), TEXT("Brow"), TEXT("Lips"), TEXT("Neck"), TEXT("Loose") });
			UMaterialEditingLibrary::ConnectMaterialProperty(Shape, FString(), MP_WorldPositionOffset);
			FinishFor(*Material, true);
		}

		void MakeRobe()
		{
			UMaterial* Material = Fresh<UMaterial>(TEXT("M_Robe"));
			Material->bTangentSpaceNormal = false;
			UMaterialExpressionCustom* Hang = Shader(*Material, TEXT("The outline of two legs"), RobeCode, { { TEXT("OutWay"), CMOT_Float3 } }, 700);
			UMaterialExpression* Place = Add<UMaterialExpressionLocalPosition>(*Material, -1200, 300);
			CastChecked<UMaterialExpressionLocalPosition>(Place)->LocalOrigin = ELocalPositionOrigin::Primitive;
			CastChecked<UMaterialExpressionLocalPosition>(Place)->IncludedOffsets = EPositionIncludedOffsets::ExcludeOffsets;
			Feed(*Hang, TEXT("P"), Place);
			const TPair<const TCHAR*, FLinearColor> Joints[] = { { TEXT("HipL"), FLinearColor(10.f, 2.5f, 94.f) }, { TEXT("HipR"), FLinearColor(-10.f, 2.5f, 94.f) }, { TEXT("KneeL"), FLinearColor(12.f, 2.5f, 50.f) },
				{ TEXT("KneeR"), FLinearColor(-12.f, 2.5f, 50.f) }, { TEXT("FootL"), FLinearColor(14.f, 0.f, 8.f) }, { TEXT("FootR"), FLinearColor(-14.f, 0.f, 8.f) }, { TEXT("Swing"), FLinearColor(0.f, 0.f, 0.f) } };
			for (const TPair<const TCHAR*, FLinearColor>& Joint : Joints) { Feed(*Hang, Joint.Key, Colour(*Material, Joint.Key, Joint.Value)); }
			UMaterialExpression* Long = Number(*Material, TEXT("Long"), 1.4f);
			Feed(*Hang, TEXT("Long"), Long);
			Feed(*Hang, TEXT("Flare"), Number(*Material, TEXT("Flare"), 5.f));
			UMaterialEditingLibrary::ConnectMaterialProperty(Hang, FString(), MP_WorldPositionOffset);

			auto Carried = [&](UMaterialExpression* From, int32 Output)
			{
				UMaterialExpressionVertexInterpolator* Carrier = Add<UMaterialExpressionVertexInterpolator>(*Material, -600, 300);
				Carrier->Input.Connect(Output, From);
				return Carrier;
			};
			UMaterialExpressionCustom* Look = Shader(*Material, TEXT("Cloth"), RobeLook, { { TEXT("OutNormal"), CMOT_Float3 }, { TEXT("OutGlow"), CMOT_Float3 } });
			Feed(*Look, TEXT("P"), Carried(Place, 0));
			Feed(*Look, TEXT("Facing"), Carried(Hang, 1));
			Feed(*Look, TEXT("Long"), Long);
			for (const TPair<const TCHAR*, const TCHAR*>& Map : { TPair<const TCHAR*, const TCHAR*>(TEXT("ClothShade"), TEXT("/Game/Surfaces/T_Cloth_D.T_Cloth_D")), TPair<const TCHAR*, const TCHAR*>(TEXT("ClothNormal"), TEXT("/Game/Surfaces/T_Cloth_N.T_Cloth_N")) })
			{
				UMaterialExpressionTextureObjectParameter* Object = Add<UMaterialExpressionTextureObjectParameter>(*Material, -900, -200);
				Object->ParameterName = Map.Key;
				Object->Texture = LoadObject<UTexture>(nullptr, Map.Value);
				Object->AutoSetSampleType();
				Feed(*Look, Map.Key, Object);
			}
			Feed(*Look, TEXT("Main"), Colour(*Material, TEXT("Main"), FLinearColor(0.45f, 0.32f, 0.2f)));
			Feed(*Look, TEXT("Second"), Colour(*Material, TEXT("Second"), FLinearColor(0.2f, 0.15f, 0.1f)));
			FeedNumbers(*Material, *Look, { TEXT("Flash") });
			UMaterialEditingLibrary::ConnectMaterialProperty(Look, FString(), MP_BaseColor);
			UMaterialEditingLibrary::ConnectMaterialProperty(Look, TEXT("OutNormal"), MP_Normal);
			UMaterialEditingLibrary::ConnectMaterialProperty(Look, TEXT("OutGlow"), MP_EmissiveColor);
			UMaterialEditingLibrary::ConnectMaterialProperty(Number(*Material, TEXT("Rough"), 0.9f), FString(), MP_Roughness);
			FinishFor(*Material, false);
		}

		/** Two layers, so that the inside can be seen. How far out they stand tells the material which is which. */
		void DrawRobe(FQuadSink Quad)
		{
			constexpr int32 Cells = 72, Rows = 26;
			for (const float Radius : { 50.f, 30.f })
			{
				auto Place = [&](int32 Cell, int32 Row) { const float Turn = UE_TWO_PI * Cell / Cells; return FVector3f(FMath::Cos(Turn) * Radius, FMath::Sin(Turn) * Radius, 100.f * Row / Rows); };
				const float Out = Radius > 40.f ? 1.f : -1.f;
				for (int32 Cell = 0; Cell < Cells; ++Cell)
				{
					for (int32 Row = 0; Row < Rows; ++Row)
					{
						const FVector3f At[4] = { Place(Cell, Row), Place(Cell + 1, Row), Place(Cell + 1, Row + 1), Place(Cell, Row + 1) };
						FVector3f Up[4];
						for (int32 Corner = 0; Corner < 4; ++Corner) { Up[Corner] = FVector3f(At[Corner].X, At[Corner].Y, 0.f).GetSafeNormal() * Out; }
						Quad(At, Up);
					}
				}
			}
		}

		void MakeEye()
		{
			UMaterial* Material = Fresh<UMaterial>(TEXT("M_Eye"));
			UMaterialExpressionCustom* Code = Shader(*Material, TEXT("Eye"), EyeCode, { { TEXT("OutGlow"), CMOT_Float3 } });
			Feed(*Code, TEXT("Coords"), Add<UMaterialExpressionTextureCoordinate>(*Material, -900, 200));
			FeedTexture(*Material, *Code, TEXT("Sclera"), TEXT("Lookdev_UHM/Eye/Textures/T_EyeSclera_D"));
			Feed(*Code, TEXT("Iris"), Colour(*Material, TEXT("Iris"), FLinearColor(0.12f, 0.06f, 0.03f)));
			FeedNumbers(*Material, *Code, { TEXT("Glow") });
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, FString(), MP_BaseColor);
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, TEXT("OutGlow"), MP_EmissiveColor);
			UMaterialEditingLibrary::ConnectMaterialProperty(Number(*Material, TEXT("Rough"), 0.06f), FString(), MP_Roughness);
			FinishFor(*Material, true);
		}

		void MakeHair()
		{
			UMaterial* Material = Fresh<UMaterial>(TEXT("M_Hair"));
			Material->TwoSided = true;
			UMaterialExpressionCustom* Code = Shader(*Material, TEXT("Hair"), HairCode, { { TEXT("OutRough"), CMOT_Float1 }, { TEXT("OutGlow"), CMOT_Float3 } });
			Feed(*Code, TEXT("P"), Add<UMaterialExpressionLocalPosition>(*Material, -900, 300));
			Colour4(*Material, *Code, TEXT("Hair"), FLinearColor(0.03f, 0.02f, 0.015f));
			FeedNumbers(*Material, *Code, { TEXT("Grey"), TEXT("Flash") });
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, FString(), MP_BaseColor);
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, TEXT("OutRough"), MP_Roughness);
			UMaterialEditingLibrary::ConnectMaterialProperty(Code, TEXT("OutGlow"), MP_EmissiveColor);
			UMaterialEditingLibrary::ConnectMaterialProperty(Number(*Material, TEXT("Shine"), 0.32f), FString(), MP_Specular);
			// Whatever grows on a face goes where the face goes: without this a strong jaw swallows its own beard.
			UMaterialExpressionCustom* Shape = Shader(*Material, TEXT("Along with the face"), GrownCode, {}, 700);
			UMaterialExpressionLocalPosition* Place = Add<UMaterialExpressionLocalPosition>(*Material, -900, 700);
			Place->IncludedOffsets = EPositionIncludedOffsets::ExcludeOffsets;
			Feed(*Shape, TEXT("P0"), Place);
			Feed(*Shape, TEXT("Away"), Add<UMaterialExpressionVertexNormalWS>(*Material, -900, 850));
			FeedNumbers(*Material, *Shape, { TEXT("Jaw"), TEXT("Chin"), TEXT("Cheek"), TEXT("Brow"), TEXT("Lips") });
			UMaterialEditingLibrary::ConnectMaterialProperty(Shape, FString(), MP_WorldPositionOffset);
			FinishFor(*Material, false);
		}

		// --- Hair ---

		struct FRoot { FVector3f At; FVector3f Up; };

		class FHead
		{
		public:
			explicit FHead(const USkeletalMesh& Mesh)
			{
				const FSkeletalMeshLODRenderData& Lod = Mesh.GetResourceForRendering()->LODRenderData[1];
				const FSkelMeshRenderSection& Skin = Lod.RenderSections[0];
				TArray<uint32> Indices;
				Lod.MultiSizeIndexContainer.GetIndexBuffer(Indices);
				for (uint32 Index = Skin.BaseIndex; Index < Skin.BaseIndex + Skin.NumTriangles * 3; Index += 3)
				{
					FFace& Face = Faces.AddDefaulted_GetRef();
					for (int32 Corner = 0; Corner < 3; ++Corner)
					{
						Face.At[Corner] = Lod.StaticVertexBuffers.PositionVertexBuffer.VertexPosition(Indices[Index + Corner]);
						Face.Up[Corner] = FVector3f(Lod.StaticVertexBuffers.StaticMeshVertexBuffer.VertexTangentZ(Indices[Index + Corner]));
					}
					Whole += FVector3f::CrossProduct(Face.At[1] - Face.At[0], Face.At[2] - Face.At[0]).Size();
					Sums.Add(Whole);
				}
			}

			/** Points all over the parts of the head that are wanted. */
			TArray<FRoot> Sow(int32 Count, int32 Seed, TFunctionRef<bool(const FVector3f&)> Wanted) const
			{
				FRandomStream Random(Seed);
				TArray<FRoot> Roots;
				for (int32 Try = 0; Try < Count * 400 && Roots.Num() < Count; ++Try)
				{
					const int32 Which = FMath::Min(Algo::LowerBound(Sums, static_cast<double>(Random.FRand()) * Whole), Faces.Num() - 1);
					float A = Random.FRand(), B = Random.FRand();
					if (A + B > 1.f) { A = 1.f - A; B = 1.f - B; }
					const FFace& Face = Faces[Which];
					const FVector3f At = Face.At[0] * (1.f - A - B) + Face.At[1] * A + Face.At[2] * B;
					if (Wanted(At)) { Roots.Add({ At, (Face.Up[0] * (1.f - A - B) + Face.Up[1] * A + Face.Up[2] * B).GetSafeNormal() }); }
				}
				return Roots;
			}

		private:
			struct FFace { FVector3f At[3]; FVector3f Up[3]; };
			TArray<FFace> Faces;
			TArray<double> Sums;
			double Whole = 0.0;
		};

		/** A flat ribbon along some points, rounded by its normals and pointed at its end. */
		void Ribbon(FQuadSink Quad, const TArray<FVector3f>& Points, const FVector3f& Outward, float Width)
		{
			auto Side = [&](int32 Index)
			{
				const FVector3f Along = Points[FMath::Min(Index + 1, Points.Num() - 1)] - Points[FMath::Max(Index - 1, 0)];
				const FVector3f Out = ((Points[Index] - SkullCentre) / (SkullSize * SkullSize)).GetSafeNormal() + Outward * 0.3f;
				return FVector3f::CrossProduct(Along, Out).GetSafeNormal();
			};
			for (int32 Index = 0; Index + 1 < Points.Num(); ++Index)
			{
				const float TA = static_cast<float>(Index) / (Points.Num() - 1), TB = static_cast<float>(Index + 1) / (Points.Num() - 1);
				const float WA = Width * (1.f - 0.82f * TA * TA) * 0.5f, WB = Width * (1.f - 0.82f * TB * TB) * 0.5f;
				const FVector3f SA = Side(Index), SB = Side(Index + 1);
				const FVector3f Along = (Points[Index + 1] - Points[Index]).GetSafeNormal();
				const FVector3f UA = FVector3f::CrossProduct(SA, Along).GetSafeNormal(), UB = FVector3f::CrossProduct(SB, Along).GetSafeNormal();
				const FVector3f A = Points[Index] - HeadBone, B = Points[Index + 1] - HeadBone;
				const FVector3f At[4] = { A - SA * WA, B - SB * WB, B + SB * WB, A + SA * WA };
				const FVector3f Up[4] = { UA - SA * 0.55f, UB - SB * 0.55f, UB + SB * 0.55f, UA + SA * 0.55f };
				Quad(At, Up);
			}
		}

		enum class ECut : uint8 { Crop, Short, Long, Tied };

		const FVector3f Bun(0.f, -10.6f, 164.2f);

		/** Where a hair wants to go from here. */
		FVector3f Comb(ECut Cut, const FVector3f& At, const FRoot& Root)
		{
			const FVector3f Out = ((At - SkullCentre) / (SkullSize * SkullSize)).GetSafeNormal();
			FVector3f Way(0.f, -1.f, 0.f);
			const float Side = Root.At.X > 1.6f ? 1.f : -1.f;
			switch (Cut)
			{
			case ECut::Crop: Way = FVector3f(0.f, 0.35f, -0.4f); break;
			case ECut::Short: Way = Root.At.Z > 164.f ? FVector3f(Side * 0.55f, -0.9f, 0.05f) : FVector3f(0.f, -0.55f, -0.85f); break;
			case ECut::Long: Way = FVector3f(Side * 0.8f, -0.75f, At.Z > 166.f ? -0.2f : -2.4f); break;
			case ECut::Tied: Way = (Bun - At).GetSafeNormal(); break;
			}
			// Along the skull, as long as there is one below.
			return At.Z > 158.f ? (Way - Out * FVector3f::DotProduct(Way, Out)).GetSafeNormal() : Way.GetSafeNormal();
		}

		void Grow(FQuadSink Quad, const FHead& Head, ECut Cut)
		{
			FRandomStream Random(17 + static_cast<int32>(Cut));
			const int32 Count = Cut == ECut::Crop ? 9000 : Cut == ECut::Short ? 10500 : 9000;
			const TArray<FRoot> Roots = Head.Sow(Count, 31, [&](const FVector3f& P) { return Hairline(P) > Random.FRandRange(-0.15f, 0.8f) && !(FMath::Abs(P.X) > 7.95f && P.Z < 162.7f); });
			for (const FRoot& Root : Roots)
			{
				const float Top = FMath::SmoothStep(161.f, 168.f, Root.At.Z);
				float Length = 0.f, Lift = 0.f, Width = 0.17f, Shell = 0.f;
				int32 Pieces = 5;
				switch (Cut)
				{
				case ECut::Crop: Length = 0.9f; Lift = 0.75f; Pieces = 2; Width = 0.12f; Shell = 0.1f; break;
				case ECut::Short: Length = FMath::Lerp(1.7f, 6.2f, Top); Lift = FMath::Lerp(0.2f, 0.42f, Top); Shell = Random.FRandRange(0.12f, FMath::Lerp(0.55f, 1.5f, Top)); break;
				case ECut::Long: Length = 23.f - (Root.At.Z < 160.f ? 11.f : 0.f); Lift = 0.28f; Pieces = 11; Width = 0.24f; Shell = Random.FRandRange(0.2f, 1.7f); break;
				case ECut::Tied: Length = FVector3f::Dist(Root.At, Bun) * 1.32f; Lift = 0.3f; Pieces = 9; Width = 0.22f; Shell = Random.FRandRange(0.12f, 0.75f); break;
				}
				Length *= Random.FRandRange(0.78f, 1.12f);
				// Neighbours hold together in locks.
				const FVector3f Cell = Root.At / 1.15f;
				FRandomStream Lock(FMath::FloorToInt32(Cell.X) * 7919 + FMath::FloorToInt32(Cell.Y) * 104729 + FMath::FloorToInt32(Cell.Z) * 1299709);
				const FVector3f Wander = FVector3f(Lock.VRand()) * (Cut == ECut::Tied ? 0.04f : Cut == ECut::Long ? 0.07f : 0.17f) + FVector3f(Random.VRand()) * 0.045f;
				const float Wave = Lock.FRandRange(0.f, 6.28f);
				TArray<FVector3f> Points = { Root.At - Root.Up * 0.12f };
				FVector3f Way = (Root.Up * Lift + Comb(Cut, Root.At, Root) * (1.f - Lift * 0.6f)).GetSafeNormal();
				FVector3f At = Root.At;
				for (int32 Piece = 1; Piece <= Pieces; ++Piece)
				{
					const float T = static_cast<float>(Piece) / Pieces;
					Way = FMath::Lerp(Way, Comb(Cut, At, Root), Cut == ECut::Crop ? 0.15f : 0.55f) + Wander;
					if (Cut == ECut::Long) { Way += FVector3f(FMath::Sin(Wave + T * 9.f), FMath::Cos(Wave + T * 8.f), 0.f) * 0.09f; }
					At += Way.GetSafeNormal() * (Length / Pieces);
					// Never through the skull, and each hair in its own layer.
					if (At.Z > 157.5f)
					{
						const FVector3f From = At - SkullCentre;
						const float Deep = (From / SkullSize).Size(), Least = 1.f + Shell * FMath::Min(1.f, T * 2.2f) / 9.f;
						if (Deep < Least || (Cut == ECut::Tied && Deep > Least && FVector3f::Dist(At, Bun) > 3.5f)) { At = SkullCentre + From * (Least / Deep); }
					}
					else if (Cut == ECut::Long)
					{
						// Beside the neck and behind the shoulders, never across the face.
						const float Least = 6.6f + Shell;
						if (At.Y > 1.5f && FMath::Abs(At.X) < 8.2f) { At.X = FMath::Sign(Root.At.X) * FMath::Max(FMath::Abs(At.X), 8.2f + Shell * 0.5f); }
						const float Round = FVector2f(At.X, At.Y).Size();
						if (Round < Least) { At.X *= Least / Round; At.Y *= Least / Round; }
					}
					Points.Add(At);
				}
				Ribbon(Quad, Points, Root.Up, Width * Random.FRandRange(0.7f, 1.2f));
			}
			if (Cut != ECut::Tied) { return; }
			// The knot at the back.
			for (int32 Turn = 0; Turn < 900; ++Turn)
			{
				const FVector3f Axis = (FVector3f(0.f, -1.f, 0.35f) + FVector3f(Random.VRand()) * 0.75f).GetSafeNormal();
				FVector3f A, B;
				Axis.FindBestAxisVectors(A, B);
				const float Start = Random.FRandRange(0.f, 6.28f), Radius = Random.FRandRange(2.3f, 3.05f);
				TArray<FVector3f> Points;
				for (int32 Piece = 0; Piece <= 7; ++Piece) { const float Angle = Start + Piece * 0.27f; Points.Add(Bun + (A * FMath::Cos(Angle) + B * FMath::Sin(Angle)) * Radius + Axis * Random.FRandRange(-0.03f, 0.03f)); }
				Ribbon(Quad, Points, (Points[3] - Bun).GetSafeNormal(), 0.24f);
			}
		}

		void GrowBrows(FQuadSink Quad, const FHead& Head)
		{
			static const FVector2f Arch[] = { { 1.35f, 162.35f }, { 2.6f, 162.8f }, { 4.1f, 163.05f }, { 5.3f, 162.75f }, { 6.1f, 162.15f } };
			auto Nearest = [](const FVector2f& P, FVector2f& OutAlong, float& OutT)
			{
				float Best = 100.f;
				for (int32 Index = 0; Index + 1 < UE_ARRAY_COUNT(Arch); ++Index)
				{
					const FVector2f Way = Arch[Index + 1] - Arch[Index];
					const float T = FMath::Clamp(FVector2f::DotProduct(P - Arch[Index], Way) / Way.SizeSquared(), 0.f, 1.f);
					const float Far = FVector2f::Distance(P, Arch[Index] + Way * T);
					if (Far < Best) { Best = Far; OutAlong = Way.GetSafeNormal(); OutT = (Index + T) / (UE_ARRAY_COUNT(Arch) - 1); }
				}
				return Best;
			};
			FRandomStream Random(77);
			const TArray<FRoot> Roots = Head.Sow(760, 5, [&](const FVector3f& P)
			{
				FVector2f Along; float T = 0.f;
				return P.Y > 5.f && Nearest(FVector2f(FMath::Abs(P.X), P.Z), Along, T) < FMath::Lerp(0.33f, 0.09f, T * T);
			});
			for (const FRoot& Root : Roots)
			{
				FVector2f Along; float T = 0.f;
				Nearest(FVector2f(FMath::Abs(Root.At.X), Root.At.Z), Along, T);
				const float Side = FMath::Sign(Root.At.X);
				FVector3f Way(Side * Along.X, 0.f, Along.Y + FMath::Lerp(0.75f, -0.25f, T));
				Way += FVector3f(Random.VRand()) * 0.2f;
				Way = (Way - Root.Up * FVector3f::DotProduct(Way, Root.Up)).GetSafeNormal();
				const float Length = Random.FRandRange(0.5f, 0.85f);
				TArray<FVector3f> Points;
				for (int32 Piece = 0; Piece <= 3; ++Piece) { const float S = Piece / 3.f; Points.Add(Root.At + Way * (Length * S) + Root.Up * (0.02f + 0.1f * S * (1.f - 0.6f * S))); }
				Ribbon(Quad, Points, Root.Up, 0.055f);
			}
		}

		void GrowBeard(FQuadSink Quad, const FHead& Head, bool bFull)
		{
			FRandomStream Random(99);
			const TArray<FRoot> Roots = Head.Sow(bFull ? 6500 : 5200, 8, [&](const FVector3f& P)
			{
				const float X = FMath::Abs(P.X);
				if (P.Y < 3.2f || P.Z < 147.8f || FVector2f(P.X / 2.75f, (P.Z - 153.4f) / 1.15f).Size() < 1.f || X > 8.f) { return false; }
				const float Line = X < 2.9f ? 155.5f : 153.4f + (X - 2.9f) * 1.15f;
				return P.Z < Line - Random.FRandRange(0.f, 0.5f);
			});
			for (const FRoot& Root : Roots)
			{
				const float Front = FMath::SmoothStep(4.f, 10.f, Root.At.Y) * FMath::SmoothStep(155.f, 150.f, Root.At.Z);
				const float Length = (bFull ? FMath::Lerp(1.3f, 3.6f, Front) : FMath::Lerp(0.35f, 0.7f, Front)) * Random.FRandRange(0.7f, 1.15f);
				FVector3f Way = (Root.Up * 0.7f + FVector3f(FMath::Sign(Root.At.X) * (Root.At.Z > 154.2f ? 0.8f : 0.1f), 0.1f, -1.f)).GetSafeNormal();
				TArray<FVector3f> Points = { Root.At - Root.Up * 0.05f };
				FVector3f At = Root.At;
				const int32 Pieces = bFull ? 5 : 2;
				for (int32 Piece = 0; Piece < Pieces; ++Piece)
				{
					Way = (Way + FVector3f(-0.06f * Root.At.X / 7.f, 0.04f, -0.42f) + FVector3f(Random.VRand()) * 0.16f).GetSafeNormal();
					At += Way * (Length / Pieces);
					Points.Add(At);
				}
				Ribbon(Quad, Points, Root.Up, bFull ? 0.14f : 0.09f);
			}
		}

		/** Cloth over the head: arches from shoulder to shoulder, closing behind. */
		void DrawHood(FQuadSink Quad)
		{
			constexpr int32 Rows = 22, Cells = 44;
			auto Place = [](float Row, float Cell, float Off)
			{
				const float S = Row / Rows, A = (Cell / Cells - 0.5f) * 2.f;
				// From the brim, which stands out over the forehead, to the back of the head.
				const float Y = FMath::Lerp(12.6f, -11.4f, FMath::Pow(S, 1.25f)) - Off * (S > 0.9f ? 1.f : 0.f);
				const float Close = FMath::Sqrt(FMath::Max(0.02f, 1.f - FMath::Pow(FMath::Max(0.f, (S - 0.35f) / 0.66f), 2.6f)));
				const float Wide = FMath::Lerp(8.6f, 10.6f, FMath::Min(S * 3.f, 1.f)) * Close + 0.4f + Off, High = (13.6f + 0.6f * FMath::Sin(S * 9.f)) * Close + Off;
				const float Middle = 160.6f;
				FVector3f P;
				if (FMath::Abs(A) < 0.6f)
				{
					const float Turn = A / 0.6f * UE_HALF_PI;
					P = FVector3f(FMath::Sin(Turn) * Wide, Y, Middle + FMath::Cos(Turn) * High);
				}
				else
				{
					// Down to the shoulders, wider and in folds.
					const float Down = (FMath::Abs(A) - 0.6f) / 0.4f;
					P = FVector3f(FMath::Sign(A) * (Wide + 5.4f * Down * Down), Y * (1.f - 0.12f * Down) - 1.6f * Down, Middle - Down * 17.5f);
				}
				const float Fold = FMath::Sin(Cell * 0.9f + S * 7.f) * 0.22f + FMath::Sin(S * 17.f + Cell * 0.35f) * 0.3f;
				return P + FVector3f(FMath::Sign(P.X) * Fold, 0.f, Fold * 0.6f) * FMath::Min(1.f, S * 4.f);
			};
			auto Draw = [&](float Off, float Turned)
			{
				auto Normal = [&](int32 Row, int32 Cell) { return FVector3f::CrossProduct(Place(Row + 0.2f, Cell, Off) - Place(Row - 0.2f, Cell, Off), Place(Row, Cell + 0.2f, Off) - Place(Row, Cell - 0.2f, Off)).GetSafeNormal(); };
				for (int32 Row = 0; Row < Rows; ++Row)
				{
					for (int32 Cell = 0; Cell < Cells; ++Cell)
					{
						const int32 R[4] = { Row, Row + 1, Row + 1, Row }, C[4] = { Cell, Cell, Cell + 1, Cell + 1 };
						FVector3f At[4], Up[4];
						for (int32 Corner = 0; Corner < 4; ++Corner)
						{
							const FVector3f P = Place(R[Corner], C[Corner], Off);
							FVector3f N = Normal(R[Corner], C[Corner]);
							if (FVector3f::DotProduct(N, P - FVector3f(0.f, 0.f, 158.f)) < 0.f) { N = -N; }
							At[Corner] = P - HeadBone;
							Up[Corner] = N * Turned;
						}
						Quad(At, Up);
					}
				}
			};
			Draw(0.35f, 1.f);
			Draw(0.f, -1.f);
			// The brim has a thickness.
			for (int32 Cell = 0; Cell < Cells; ++Cell)
			{
				const FVector3f Ahead(0.f, 1.f, 0.f);
				const FVector3f At[4] = { Place(0, Cell, 0.f) - HeadBone, Place(0, Cell + 1, 0.f) - HeadBone, Place(0, Cell + 1, 0.35f) - HeadBone, Place(0, Cell, 0.35f) - HeadBone };
				const FVector3f Up[4] = { Ahead, Ahead, Ahead, Ahead };
				Quad(At, Up);
			}
		}
	}

	bool Build(bool bRebuild)
	{

		if (!FPackageName::DoesPackageExist(TEXT("/MetaHumanCharacter/Face/SKM_Face")))
		{
			UE_LOG(LogSpectreContent, Display, TEXT("People: the MetaHuman plugin is not there, so heads stay as they are."));
			return true;
		}
		if (bRebuild || !Existing<UMaterial>(TEXT("M_Skin"))) { MakeSkin(); }
		if (bRebuild || !Existing<UMaterial>(TEXT("M_Eye"))) { MakeEye(); }
		if (bRebuild || !Existing<UMaterial>(TEXT("M_Hair"))) { MakeHair(); }
		if (bRebuild || !Existing<UMaterial>(TEXT("M_Robe"))) { MakeRobe(); }
		if (!bRebuild && FPackageName::DoesPackageExist(TEXT("/Game/Kit/SM_Robe"))) { return true; }
		SpectreMeshKit::ForgetSaved();
		const FHead Head(*LoadObject<USkeletalMesh>(nullptr, TEXT("/MetaHumanCharacter/Face/SKM_Face.SKM_Face")));
		SpectreMeshKit::Make(TEXT("SM_HairCrop"), true, [&](FQuadSink Quad) { Grow(Quad, Head, ECut::Crop); });
		SpectreMeshKit::Make(TEXT("SM_HairShort"), true, [&](FQuadSink Quad) { Grow(Quad, Head, ECut::Short); });
		SpectreMeshKit::Make(TEXT("SM_HairLong"), true, [&](FQuadSink Quad) { Grow(Quad, Head, ECut::Long); });
		SpectreMeshKit::Make(TEXT("SM_HairTied"), true, [&](FQuadSink Quad) { Grow(Quad, Head, ECut::Tied); });
		SpectreMeshKit::Make(TEXT("SM_Brows"), true, [&](FQuadSink Quad) { GrowBrows(Quad, Head); });
		SpectreMeshKit::Make(TEXT("SM_BeardShort"), true, [&](FQuadSink Quad) { GrowBeard(Quad, Head, false); });
		SpectreMeshKit::Make(TEXT("SM_BeardFull"), true, [&](FQuadSink Quad) { GrowBeard(Quad, Head, true); });
		SpectreMeshKit::Make(TEXT("SM_Hood"), false, [](FQuadSink Quad) { DrawHood(Quad); });
		if (UStaticMesh* Robe = SpectreMeshKit::Make(TEXT("SM_Robe"), false, [](FQuadSink Quad) { DrawRobe(Quad); }); Robe->GetNaniteSettings().bEnabled)
		{
			// Its corners go wherever the material says, which Nanite could not foresee.
			Robe->GetNaniteSettings().bEnabled = false;
			Robe->PostEditChange();
			SpectreContentPipeline::SaveAsset(*Robe);
		}
		return true;
	}
}
