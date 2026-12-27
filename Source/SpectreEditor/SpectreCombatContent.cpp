// Star Wars: The Spectre - materials, sounds and the enemy StateTree of the combat slice.

#include "AI/SpectreStateTreeNodes.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Combat/SpectreCombatArt.h"
#include "Components/StateTreeAIComponentSchema.h"
#include "Factories/SoundFactory.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionAdd.h"
#include "Materials/MaterialExpressionConstant.h"
#include "Materials/MaterialExpressionConstant2Vector.h"
#include "Materials/MaterialExpressionConstant3Vector.h"
#include "Materials/MaterialExpressionFresnel.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionOneMinus.h"
#include "Materials/MaterialExpressionPerInstanceCustomData.h"
#include "Materials/MaterialExpressionPower.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionSphereMask.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Misc/PackageName.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
#include "SpectreAudioSynth.h"
#include "SpectreContentPipeline.h"
#include "StateTree.h"
#include "StateTreeCompilerLog.h"
#include "StateTreeEditingSubsystem.h"
#include "StateTreeEditorData.h"
#include "StateTreeState.h"

namespace
{
	template <typename AssetClass>
	AssetClass* NewCombatAsset(const FString& PackageName)
	{
		UPackage* Package = CreatePackage(*PackageName);
		// Replaces a file of this name that was never loaded.
		Package->MarkAsFullyLoaded();
		AssetClass* Asset = NewObject<AssetClass>(Package, *FPackageName::GetShortName(PackageName), RF_Public | RF_Standalone);
		FAssetRegistryModule::AssetCreated(Asset);
		return Asset;
	}

	/** Wires up one material. */
	class FMaterialBuilder
	{
	public:
		FMaterialBuilder(const TCHAR* Name)
			: Material(NewCombatAsset<UMaterial>(FString(TEXT("/Game/Combat/Effects/")) + Name))
		{
		}

		template <typename ExpressionClass>
		ExpressionClass* Node()
		{
			Row += 120;
			return CastChecked<ExpressionClass>(UMaterialEditingLibrary::CreateMaterialExpression(Material, ExpressionClass::StaticClass(), -300 - Row, Row));
		}

		UMaterialExpression* Vector(const TCHAR* Name, const FLinearColor& Default)
		{
			UMaterialExpressionVectorParameter* Parameter = Node<UMaterialExpressionVectorParameter>();
			Parameter->ParameterName = Name;
			Parameter->DefaultValue = Default;
			return Parameter;
		}

		UMaterialExpression* Scalar(const TCHAR* Name, float Default)
		{
			UMaterialExpressionScalarParameter* Parameter = Node<UMaterialExpressionScalarParameter>();
			Parameter->ParameterName = Name;
			Parameter->DefaultValue = Default;
			return Parameter;
		}

		UMaterialExpression* Colour(const FLinearColor& Value)
		{
			UMaterialExpressionConstant3Vector* Constant = Node<UMaterialExpressionConstant3Vector>();
			Constant->Constant = Value;
			return Constant;
		}

		UMaterialExpression* Multiply(UMaterialExpression* A, UMaterialExpression* B, const TCHAR* OutputB = TEXT(""))
		{
			UMaterialExpression* Product = Node<UMaterialExpressionMultiply>();
			Link(A, TEXT(""), Product, TEXT("A"));
			Link(B, OutputB, Product, TEXT("B"));
			return Product;
		}

		UMaterialExpression* Scale(UMaterialExpression* A, float Factor)
		{
			UMaterialExpressionMultiply* Product = Node<UMaterialExpressionMultiply>();
			Product->ConstB = Factor;
			Link(A, TEXT(""), Product, TEXT("A"));
			return Product;
		}

		/** 1 where a surface faces the camera, 0 at its outline. */
		UMaterialExpression* Facing(float Sharpness)
		{
			UMaterialExpressionFresnel* Fresnel = Node<UMaterialExpressionFresnel>();
			Fresnel->Exponent = 1.f;
			Fresnel->BaseReflectFraction = 0.f;
			UMaterialExpression* Inverse = Node<UMaterialExpressionOneMinus>();
			Link(Fresnel, TEXT(""), Inverse, TEXT(""));
			UMaterialExpressionPower* Power = Node<UMaterialExpressionPower>();
			Power->ConstExponent = Sharpness;
			Link(Inverse, TEXT(""), Power, TEXT("Base"));
			return Power;
		}

		/** 1 at an outline, 0 where a surface faces the camera. */
		UMaterialExpression* Rim(float Sharpness)
		{
			UMaterialExpressionFresnel* Fresnel = Node<UMaterialExpressionFresnel>();
			Fresnel->Exponent = Sharpness;
			Fresnel->BaseReflectFraction = 0.f;
			return Fresnel;
		}

		/** A soft disc in the middle of the texture coordinates. */
		UMaterialExpression* Disc(float Radius, float Hardness)
		{
			UMaterialExpressionConstant2Vector* Centre = Node<UMaterialExpressionConstant2Vector>();
			Centre->R = 0.5f;
			Centre->G = 0.5f;
			UMaterialExpressionSphereMask* Mask = Node<UMaterialExpressionSphereMask>();
			Mask->AttenuationRadius = Radius;
			Mask->HardnessPercent = Hardness;
			Link(Node<UMaterialExpressionTextureCoordinate>(), TEXT(""), Mask, TEXT("A"));
			Link(Centre, TEXT(""), Mask, TEXT("B"));
			return Mask;
		}

		void Link(UMaterialExpression* From, const TCHAR* Output, UMaterialExpression* To, const TCHAR* Input)
		{
			const bool bLinked = UMaterialEditingLibrary::ConnectMaterialExpressions(From, Output, To, Input);
			UE_CLOG(!bLinked, LogSpectreContent, Error, TEXT("%s: could not connect %s to %s.%s"), *Material->GetName(), *From->GetName(), *To->GetName(), Input);
			bValid &= bLinked;
		}

		void Result(UMaterialExpression* From, EMaterialProperty Property, const TCHAR* Output = TEXT(""))
		{
			const bool bLinked = UMaterialEditingLibrary::ConnectMaterialProperty(From, Output, Property);
			UE_CLOG(!bLinked, LogSpectreContent, Error, TEXT("%s: could not connect a result"), *Material->GetName());
			bValid &= bLinked;
		}

		void Glowing(EBlendMode Blend, bool bTwoSided)
		{
			Material->SetShadingModel(MSM_Unlit);
			Material->BlendMode = Blend;
			Material->TwoSided = bTwoSided;
		}

		bool Save()
		{
			const TArray<FString> Errors = UMaterialEditingLibrary::RecompileMaterial(Material);
			for (const FString& Error : Errors) { UE_LOG(LogSpectreContent, Error, TEXT("%s: %s"), *Material->GetName(), *Error); }
			return SpectreContentPipeline::SaveAsset(*Material) && bValid && Errors.IsEmpty();
		}

		UMaterial* Material;

	private:
		int32 Row = 0;
		bool bValid = true;
	};

	bool BuildMaterials()
	{
		bool bSaved = true;
		{
			FMaterialBuilder Body(TEXT("M_Body"));
			Body.Result(Body.Vector(TEXT("Color"), FLinearColor(0.3f, 0.3f, 0.3f)), MP_BaseColor);
			Body.Result(Body.Scalar(TEXT("Metallic"), 0.8f), MP_Metallic);
			Body.Result(Body.Scalar(TEXT("Roughness"), 0.45f), MP_Roughness);
			// Lights up from its outline when hit.
			Body.Result(Body.Multiply(Body.Multiply(Body.Colour(FLinearColor(6.f, 2.6f, 0.9f)), Body.Scalar(TEXT("Flash"), 0.f)), Body.Rim(1.5f)), MP_EmissiveColor);
			bSaved &= Body.Save();
		}
		{
			FMaterialBuilder Core(TEXT("M_BladeCore"));
			Core.Glowing(BLEND_Opaque, false);
			Core.Result(Core.Vector(TEXT("Color"), FLinearColor(4.f, 6.f, 9.f)), MP_EmissiveColor);
			bSaved &= Core.Save();
		}
		{
			FMaterialBuilder Halo(TEXT("M_BladeHalo"));
			Halo.Glowing(BLEND_Additive, false);
			Halo.Result(Halo.Multiply(Halo.Vector(TEXT("Color"), FLinearColor(0.3f, 1.5f, 7.f)), Halo.Facing(3.f)), MP_EmissiveColor);
			bSaved &= Halo.Save();
		}
		{
			FMaterialBuilder Trail(TEXT("M_BladeTrail"));
			Trail.Glowing(BLEND_Additive, true);
			UMaterialExpression* Colour = Trail.Node<UMaterialExpressionVertexColor>();
			Trail.Result(Trail.Scale(Trail.Multiply(Colour, Colour, TEXT("A")), 5.f), MP_EmissiveColor);
			bSaved &= Trail.Save();
		}
		{
			FMaterialBuilder Spark(TEXT("M_Spark"));
			Spark.Glowing(BLEND_Opaque, false);
			UMaterialEditingLibrary::SetBaseMaterialUsage(Spark.Material, MATUSAGE_InstancedStaticMeshes, true);
			Spark.Result(Spark.Node<UMaterialExpressionPerInstanceCustomData3Vector>(), MP_EmissiveColor);
			bSaved &= Spark.Save();
		}
		{
			FMaterialBuilder Scorch(TEXT("M_Scorch"));
			Scorch.Material->MaterialDomain = MD_DeferredDecal;
			Scorch.Material->BlendMode = BLEND_Translucent;
			Scorch.Result(Scorch.Colour(FLinearColor(0.008f, 0.007f, 0.006f)), MP_BaseColor);
			UMaterialExpressionConstant* Rough = Scorch.Node<UMaterialExpressionConstant>();
			Rough->R = 0.9f;
			Scorch.Result(Rough, MP_Roughness);
			Scorch.Result(Scorch.Scale(Scorch.Disc(0.48f, 20.f), 0.85f), MP_Opacity);
			Scorch.Result(Scorch.Multiply(Scorch.Multiply(Scorch.Colour(FLinearColor(14.f, 3.4f, 0.4f)), Scorch.Disc(0.24f, 10.f)), Scorch.Scalar(TEXT("Heat"), 0.f)), MP_EmissiveColor);
			bSaved &= Scorch.Save();
		}
		{
			FMaterialBuilder Wave(TEXT("M_Shockwave"));
			Wave.Glowing(BLEND_Additive, true);
			Wave.Result(Wave.Multiply(Wave.Vector(TEXT("Color"), FLinearColor(0.4f, 0.7f, 1.2f)), Wave.Rim(3.f)), MP_EmissiveColor);
			bSaved &= Wave.Save();
		}
		return bSaved;
	}

	bool BuildSounds()
	{
		using FSynth = FSpectreAudioSynth;
		const FString Folder = TEXT("/Game/Combat/Audio/");
		bool bSaved = true;

		USoundAttenuation* Attenuation = NewCombatAsset<USoundAttenuation>(Folder + TEXT("SA_Combat"));
		Attenuation->Attenuation.bAttenuate = true;
		Attenuation->Attenuation.bSpatialize = true;
		Attenuation->Attenuation.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound;
		Attenuation->Attenuation.AttenuationShapeExtents = FVector(500.f, 0.f, 0.f);
		Attenuation->Attenuation.FalloffDistance = 4200.f;
		bSaved &= SpectreContentPipeline::SaveAsset(*Attenuation);

		USpectreSoundBank* Bank = NewCombatAsset<USpectreSoundBank>(Folder + TEXT("DA_CombatSounds"));
		Bank->Attenuation = Attenuation;

		USoundFactory* Factory = NewObject<USoundFactory>();
		Factory->SuppressImportDialogs();
		// The same seed every time: a rebuild gives the same files.
		FSynth Synth(1977);
		auto Make = [&](FName Name, int32 Variants, float Volume, float PitchVariation, TFunctionRef<FSynth::FSignal()> Compute, bool bLoops = false)
		{
			FSpectreSoundSet& Set = Bank->Sounds.Add(Name);
			Set.Volume = Volume;
			Set.PitchVariation = PitchVariation;
			for (int32 Index = 0; Index < Variants; ++Index)
			{
				const FString AssetName = FString::Printf(TEXT("SW_%s%s"), *Name.ToString(), Variants > 1 ? *FString::FromInt(Index + 1) : TEXT(""));
				UPackage* Package = CreatePackage(*(Folder + AssetName));
				Package->MarkAsFullyLoaded();
				const TArray<uint8> File = FSynth::ToWav(Compute(), bLoops);
				const uint8* Data = File.GetData();
				USoundWave* Wave = Cast<USoundWave>(Factory->FactoryCreateBinary(USoundWave::StaticClass(), Package, *AssetName, RF_Public | RF_Standalone, nullptr, TEXT("wav"), Data, Data + File.Num(), GWarn));
				if (!Wave)
				{
					UE_LOG(LogSpectreContent, Error, TEXT("Could not create %s"), *AssetName);
					bSaved = false;
					continue;
				}
				Wave->bLooping = bLoops;
				Set.Variants.Add(Wave);
				bSaved &= SpectreContentPipeline::SaveAsset(*Wave);
			}
		};
		Make(SpectreSounds::Hum, 1, 0.5f, 0.f, [&] { return Synth.Hum(); }, true);
		Make(SpectreSounds::Ignite, 1, 0.8f, 0.03f, [&] { return Synth.Ignite(); });
		Make(SpectreSounds::Retract, 1, 0.7f, 0.03f, [&] { return Synth.Retract(); });
		Make(SpectreSounds::SaberSwing, 3, 0.55f, 0.08f, [&] { return Synth.SaberSwing(false); });
		Make(SpectreSounds::SaberHeavy, 2, 0.7f, 0.06f, [&] { return Synth.SaberSwing(true); });
		Make(SpectreSounds::SaberHit, 3, 0.8f, 0.08f, [&] { return Synth.SaberHit(); });
		Make(SpectreSounds::Clash, 3, 0.8f, 0.1f, [&] { return Synth.Clash(); });
		Make(SpectreSounds::Parry, 2, 1.f, 0.04f, [&] { return Synth.Parry(); });
		Make(SpectreSounds::GuardBreak, 2, 1.f, 0.05f, [&] { return Synth.GuardBreak(); });
		Make(SpectreSounds::Swing, 3, 0.6f, 0.1f, [&] { return Synth.Swing(); });
		Make(SpectreSounds::Shot, 3, 0.6f, 0.06f, [&] { return Synth.Shot(); });
		Make(SpectreSounds::Deflect, 2, 0.8f, 0.08f, [&] { return Synth.Deflect(); });
		Make(SpectreSounds::BoltImpact, 2, 0.6f, 0.1f, [&] { return Synth.BoltImpact(); });
		Make(SpectreSounds::ForcePush, 1, 1.f, 0.05f, [&] { return Synth.ForcePush(); });
		Make(SpectreSounds::ForcePull, 1, 1.f, 0.05f, [&] { return Synth.ForcePull(); });
		Make(SpectreSounds::BodyHit, 3, 0.7f, 0.1f, [&] { return Synth.BodyHit(); });
		Make(SpectreSounds::DroidBreak, 2, 0.9f, 0.08f, [&] { return Synth.DroidBreak(); });
		Make(SpectreSounds::Exposed, 1, 0.55f, 0.f, [&] { return Synth.Exposed(); });
		Make(SpectreSounds::Finisher, 1, 1.f, 0.03f, [&] { return Synth.Finisher(); });
		Make(SpectreSounds::Dodge, 2, 0.5f, 0.1f, [&] { return Synth.Dodge(); });
		Make(SpectreSounds::Danger, 1, 0.55f, 0.f, [&] { return Synth.Danger(); });
		return SpectreContentPipeline::SaveAsset(*Bank) && bSaved;
	}

	/** Reads like the design document's list of enemy states (GDD 16.4), most urgent first. */
	bool BuildBrain()
	{
		UStateTree* Tree = NewCombatAsset<UStateTree>(TEXT("/Game/Combat/AI/ST_Enemy"));
		UStateTreeEditorData* Data = NewObject<UStateTreeEditorData>(Tree, NAME_None, RF_Transactional);
		Tree->EditorData = Data;
		Data->Schema = NewObject<UStateTreeAIComponentSchema>(Data);
		UStateTreeState& Root = Data->AddRootState();

		auto AddState = [&Root](UStateTreeState& Parent, const TCHAR* Name, TOptional<ESpectreFact> Fact, TOptional<ESpectreTactic> Tactic) -> UStateTreeState&
		{
			UStateTreeState& State = Parent.AddChildState(Name);
			if (Fact) { State.AddEnterCondition<FSpectreFactCondition>().GetInstanceData().Fact = *Fact; }
			if (Tactic)
			{
				State.AddTask<FSpectreTacticTask>().GetInstanceData().Tactic = *Tactic;
				State.AddTransition(EStateTreeTransitionTrigger::OnStateCompleted, EStateTreeTransitionType::GotoState, &Root);
			}
			return State;
		};
		AddState(Root, TEXT("Dead"), ESpectreFact::Dead, ESpectreTactic::Nothing);
		AddState(Root, TEXT("Staggered"), ESpectreFact::Helpless, ESpectreTactic::Nothing);
		UStateTreeState& Combat = AddState(Root, TEXT("Combat"), ESpectreFact::Engaged, {});
		AddState(Combat, TEXT("Attack"), ESpectreFact::ReadyToAttack, ESpectreTactic::Attack);
		AddState(Combat, TEXT("Retreat"), ESpectreFact::TooClose, ESpectreTactic::Retreat);
		AddState(Combat, TEXT("Flank"), ESpectreFact::WantsToFlank, ESpectreTactic::Flank);
		AddState(Combat, TEXT("Approach"), ESpectreFact::TooFar, ESpectreTactic::Approach);
		AddState(Combat, TEXT("Strafe"), {}, ESpectreTactic::Strafe);
		AddState(Root, TEXT("Alert"), ESpectreFact::Suspicious, ESpectreTactic::Watch);
		AddState(Root, TEXT("Investigate"), ESpectreFact::Searching, ESpectreTactic::Investigate);
		AddState(Root, TEXT("Patrol"), {}, ESpectreTactic::Patrol);

		FStateTreeCompilerLog Log;
		const bool bCompiled = UStateTreeEditingSubsystem::CompileStateTree(Tree, Log);
		if (!bCompiled)
		{
			Log.DumpToLog(LogSpectreContent);
			UE_LOG(LogSpectreContent, Error, TEXT("ST_Enemy did not compile."));
			return false;
		}
		return SpectreContentPipeline::SaveAsset(*Tree);
	}
}

bool SpectreContentPipeline::BuildCombatArt(bool bRebuild)
{
	auto Wanted = [bRebuild](const TCHAR* PackageName)
	{
		const bool bBuild = bRebuild || !FPackageName::DoesPackageExist(PackageName);
		UE_CLOG(!bBuild, LogSpectreContent, Display, TEXT("Combat art: kept the existing %s and its companions."), PackageName);
		return bBuild;
	};
	bool bSaved = true;
	if (Wanted(TEXT("/Game/Combat/Effects/M_Body"))) { bSaved &= BuildMaterials(); }
	if (Wanted(TEXT("/Game/Combat/Audio/DA_CombatSounds"))) { bSaved &= BuildSounds(); }
	if (Wanted(TEXT("/Game/Combat/AI/ST_Enemy"))) { bSaved &= BuildBrain(); }
	return bSaved;
}
