// Star Wars: The Spectre - small helpers for writing materials in code.

#pragma once

#include "CoreMinimal.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Misc/PackageName.h"
#include "SpectreContentPipeline.h"

namespace SpectreMaterialKit
{
	template <typename AssetClass>
	AssetClass* Fresh(const FString& Name)
	{
		UPackage* Package = CreatePackage(*(TEXT("/Game/Surfaces/") + Name));
		Package->MarkAsFullyLoaded();
		return NewObject<AssetClass>(Package, *Name, RF_Public | RF_Standalone);
	}

	template <typename AssetClass>
	AssetClass* Existing(const FString& Name)
	{
		const FString Package = TEXT("/Game/Surfaces/") + Name;
		return FPackageName::DoesPackageExist(Package) ? LoadObject<AssetClass>(nullptr, *(Package + TEXT(".") + Name)) : nullptr;
	}

	template <typename ExpressionClass>
	ExpressionClass* Add(UMaterial& Material, int32 X, int32 Y)
	{
		return CastChecked<ExpressionClass>(UMaterialEditingLibrary::CreateMaterialExpression(&Material, ExpressionClass::StaticClass(), X, Y));
	}

	inline void Feed(UMaterialExpressionCustom& Code, const TCHAR* Name, UMaterialExpression* From, int32 Output = 0)
	{
		FCustomInput& Input = Code.Inputs.AddDefaulted_GetRef();
		Input.InputName = Name;
		Input.Input.Connect(Output, From);
	}

	inline UMaterialExpression* Number(UMaterial& Material, const TCHAR* Name, float Default)
	{
		UMaterialExpressionScalarParameter* Result = Add<UMaterialExpressionScalarParameter>(Material, -900, Material.GetExpressions().Num() * 60);
		Result->ParameterName = Name;
		Result->DefaultValue = Default;
		return Result;
	}

	inline UMaterialExpression* Colour(UMaterial& Material, const TCHAR* Name, const FLinearColor& Default)
	{
		UMaterialExpressionVectorParameter* Result = Add<UMaterialExpressionVectorParameter>(Material, -900, Material.GetExpressions().Num() * 60);
		Result->ParameterName = Name;
		Result->DefaultValue = Default;
		return Result;
	}

	inline void Finish(UMaterial& Material)
	{
		bool bRecompile = false;
		for (const EMaterialUsage Usage : { MATUSAGE_InstancedStaticMeshes, MATUSAGE_Nanite }) { UMaterialEditingLibrary::SetMaterialUsage(&Material, Usage, bRecompile); }
		UMaterialEditingLibrary::RecompileMaterial(&Material);
		SpectreContentPipeline::SaveAsset(Material);
	}
}
