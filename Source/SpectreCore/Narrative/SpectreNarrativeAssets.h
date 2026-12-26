// Star Wars: The Spectre - loading of narrative definitions.

#pragma once

#include "CoreMinimal.h"
#include "Engine/AssetManager.h"

namespace SpectreNarrativeAssets
{
	/** Loads every asset of a narrative type (see PrimaryAssetTypesToScan in DefaultGame.ini), in a stable order. */
	template <typename AssetClass>
	TArray<const AssetClass*> LoadAll()
	{
		TArray<const AssetClass*> Assets;
		if (const UAssetManager* Manager = UAssetManager::GetIfInitialized())
		{
			TArray<FPrimaryAssetId> Ids;
			Manager->GetPrimaryAssetIdList(AssetClass::AssetType, Ids);
			Ids.Sort([](const FPrimaryAssetId& A, const FPrimaryAssetId& B) { return A.PrimaryAssetName.LexicalLess(B.PrimaryAssetName); });
			for (const FPrimaryAssetId& Id : Ids)
			{
				if (const AssetClass* Asset = Cast<AssetClass>(Manager->GetPrimaryAssetPath(Id).TryLoad()))
				{
					Assets.Add(Asset);
				}
			}
		}
		return Assets;
	}
}
