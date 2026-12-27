// Star Wars: The Spectre - combat data as assets, and the lookup the game uses.

#pragma once

#include "Combat/SpectreCombatRules.h"
#include "Combat/SpectreCombatTypes.h"
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SpectreCombatAssets.generated.h"

/** Imported from Combat/Movesets/<MovesetId>.json. */
UCLASS(BlueprintType)
class SPECTRECORE_API USpectreMovesetAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	static inline const FPrimaryAssetType AssetType = TEXT("SpectreMoveset");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat", meta = (ShowOnlyInnerProperties))
	FSpectreMoveset Data;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override { return FPrimaryAssetId(AssetType, GetFName()); }
};

/** Imported from Combat/Combatants/<CombatantId>.json. */
UCLASS(BlueprintType)
class SPECTRECORE_API USpectreCombatantAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	static inline const FPrimaryAssetType AssetType = TEXT("SpectreCombatant");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat", meta = (ShowOnlyInnerProperties))
	FSpectreCombatantData Data;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override { return FPrimaryAssetId(AssetType, GetFName()); }
};

/** Imported from Combat/Abilities/<AbilityId>.json. */
UCLASS(BlueprintType)
class SPECTRECORE_API USpectreAbilityAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	static inline const FPrimaryAssetType AssetType = TEXT("SpectreAbility");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat", meta = (ShowOnlyInnerProperties))
	FSpectreAbilityData Data;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override { return FPrimaryAssetId(AssetType, GetFName()); }
};

/** Imported from Combat/Tuning.json. */
UCLASS(BlueprintType)
class SPECTRECORE_API USpectreCombatTuningAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	static inline const FPrimaryAssetType AssetType = TEXT("SpectreCombatTuning");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat", meta = (ShowOnlyInnerProperties))
	FSpectreCombatTuning Data;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override { return FPrimaryAssetId(AssetType, GetFName()); }
};

/** All combat data. Fighters point into it, so it must outlive them and not change while they exist. */
struct SPECTRECORE_API FSpectreCombatDatabase
{
	FSpectreCombatTuning Tuning;
	TMap<FName, FSpectreMoveset> Movesets;
	TMap<FName, FSpectreCombatantData> Combatants;
	TMap<FName, FSpectreAbilityData> Abilities;

	static FSpectreCombatDatabase LoadFromAssets();

	/** Completes movesets that are based on another one. Call once, after everything is in place. */
	void Link();

	/** Not valid if the id or something it refers to is unknown. */
	FSpectreFighter MakeFighter(FName CombatantId, ESpectreDifficulty Difficulty = ESpectreDifficulty::Normal) const;
};

/** Ids the code refers to directly. Everyone else exists only in data. */
namespace SpectreCombatants
{
	inline const FName Player(TEXT("Player"));
	/** The player while somebody else has the lightsaber. */
	inline const FName PlayerUnarmed(TEXT("PlayerUnarmed"));

	/** The player with a blaster in hand. Which one is up to the outfit. */
	inline const FName PlayerRanged(TEXT("PlayerRanged"));

	inline bool IsPlayer(FName CombatantId) { return CombatantId == Player || CombatantId == PlayerUnarmed || CombatantId == PlayerRanged; }
}

/** Holds the combat data and the chosen difficulty for as long as the game runs. */
UCLASS()
class SPECTRECORE_API USpectreCombatLibrary : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	const FSpectreCombatDatabase& GetDatabase() const { return Database; }
	FSpectreFighter MakeFighter(FName CombatantId, const FSpectreOutfit* Outfit = nullptr) const;

	UFUNCTION(BlueprintPure, Category = "Spectre|Combat")
	ESpectreDifficulty GetDifficulty() const { return Difficulty; }

	/** Takes effect at once, also in a fight. */
	UFUNCTION(BlueprintCallable, Category = "Spectre|Combat")
	void SetDifficulty(ESpectreDifficulty NewDifficulty);

	FSimpleMulticastDelegate OnDifficultyChanged;

private:
	FSpectreCombatDatabase Database;
	ESpectreDifficulty Difficulty = ESpectreDifficulty::Normal;
};
