// Star Wars: The Spectre - items, shops and lightsaber parts (GDD 5.2, 5.3, 5.8). Imported from Narrative/Economy.json and Narrative/Lightsaber.json.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Narrative/SpectreNarrativeTypes.h"
#include "Story/SpectreStoryState.h"
#include "SpectreArmouryTypes.generated.h"

UENUM(BlueprintType)
enum class ESpectreItemKind : uint8
{
	/** Belongs to a mission. Never sold. */
	Story,
	Pistol,
	Rifle,
	Gadget,
	Armour,
	Healing,
	Upgrade,
	SaberPart
};

/** Things that are thrown or put down. */
UENUM(BlueprintType)
enum class ESpectreGadgetKind : uint8
{
	None,
	Grenade,
	Mine,
	Turret
};

USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreItemData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FName ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	ESpectreItemKind Kind = ESpectreItemKind::Story;

	/** How many the player can carry. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	int32 MaxCount = 1;

	// --- What it does in a fight. Zero or none: nothing. ---

	/** For blasters: Combat/Movesets/<MovesetId>.json. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FName MovesetId;

	/** Of one bolt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float RangedDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FLinearColor BoltColour = FLinearColor(1.f, 0.12f, 0.04f);

	/** Armour is worn as soon as it is owned: the best piece on each part of the body counts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Armour")
	FName WornOn;

	/** The part of every hit that it stops. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Armour")
	float Defence = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Armour")
	float Health = 0.f;

	/** Health given back at once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Use")
	float Heals = 0.f;

	/** Seconds of harder blows and faster focus. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Use")
	float BoostSeconds = 0.f;

	/** Empties the heat out of a blaster. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Use")
	bool bCools = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Use")
	ESpectreGadgetKind Gadget = ESpectreGadgetKind::None;

	bool IsBlaster() const { return Kind == ESpectreItemKind::Pistol || Kind == ESpectreItemKind::Rifle; }
	/** Can be used up in a fight. */
	bool IsUsable() const { return Heals > 0.f || BoostSeconds > 0.f || bCools || Gadget != ESpectreGadgetKind::None; }
};

USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreShopOffer
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Offer")
	FName ItemId;

	/** Before the discount for standing with the shop's faction. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Offer")
	int32 Price = 0;

	/** Not on the shelf unless these pass. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Offer")
	TArray<FSpectreCondition> Conditions;
};

USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreShopData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FName ShopId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FText DisplayName;

	/** Reputation with this faction changes the prices (GDD 5.1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	ESpectreFaction Faction = ESpectreFaction::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop", meta = (TitleProperty = "ItemId"))
	TArray<FSpectreShopOffer> Offers;

	const FSpectreShopOffer* Find(FName ItemId) const
	{
		return Offers.FindByPredicate([ItemId](const FSpectreShopOffer& Offer) { return Offer.ItemId == ItemId; });
	}
};

/** Something a path teaches its own (GDD 5.7). The New Order has by far the most of them, but needs the rooms and the mentors first (GDD 10.3). */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreTeaching
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teaching")
	FName TeachingId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teaching")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teaching")
	FText Description;

	/** What it is listed under. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teaching")
	FText Branch;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teaching")
	TArray<ESpectrePath> Paths;

	/** Has to be learned first. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teaching")
	FName After;

	/** The room and the mentor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teaching")
	TArray<FSpectreCondition> Conditions;

	/** Shown while the conditions do not pass. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teaching")
	FText Needs;

	// --- What it gives. Parts of the usual value, except for health, guard, focus and steadiness. ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teaching")
	float Health = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teaching")
	float Defence = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teaching")
	float Guard = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teaching")
	float Focus = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teaching")
	float Damage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teaching")
	float Shots = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teaching")
	float Parry = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teaching")
	float ParryHeal = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teaching")
	float ForcePower = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teaching")
	float ForceDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teaching")
	float Steadiness = 0.f;

	bool GivesAnything() const { return Health > 0.f || Defence > 0.f || Guard > 0.f || Focus > 0.f || Damage > 0.f || Shots > 0.f || Parry > 0.f || ParryHeal > 0.f || ForcePower > 0.f || ForceDamage > 0.f || Steadiness > 0.f; }
};

/** Each one that passes is a teaching the player may take in. */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreLesson
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lesson")
	TArray<ESpectrePath> Paths;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lesson")
	TArray<FSpectreCondition> Conditions;
};

USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreEconomyData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy", meta = (TitleProperty = "ItemId"))
	TArray<FSpectreItemData> Items;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy", meta = (TitleProperty = "ShopId"))
	TArray<FSpectreShopData> Shops;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy", meta = (TitleProperty = "TeachingId"))
	TArray<FSpectreTeaching> Teachings;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy")
	TArray<FSpectreLesson> Lessons;

	const FSpectreTeaching* FindTeaching(FName TeachingId) const
	{
		return Teachings.FindByPredicate([TeachingId](const FSpectreTeaching& Teaching) { return Teaching.TeachingId == TeachingId; });
	}
	const FSpectreItemData* FindItem(FName ItemId) const
	{
		return Items.FindByPredicate([ItemId](const FSpectreItemData& Item) { return Item.ItemId == ItemId; });
	}
	const FSpectreShopData* FindShop(FName ShopId) const
	{
		return Shops.FindByPredicate([ShopId](const FSpectreShopData& Shop) { return Shop.ShopId == ShopId; });
	}
};

// --- Lightsaber ---

USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreSaberPart
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	FName PartId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	ESpectreSaberSlot Slot = ESpectreSaberSlot::Hilt;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	FText Description;

	// Small differences: a lightsaber should feel like its maker, not make the others useless.

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	float Guard = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	float Focus = 0.f;

	/** Parts of the usual damage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	float Damage = 0.f;

	/** Parts of the usual time in which a parry works. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	float Parry = 0.f;

	/** Hidden until these pass. Parts from a shop ask for the item. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	TArray<FSpectreCondition> Conditions;
};

USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreBladeColour
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colour")
	FName ColourId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colour")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colour")
	FLinearColor Colour = FLinearColor::White;

	/** The committed paths that may carry it. None in this list means before any commitment (GDD 5.3). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colour")
	TArray<ESpectrePath> Paths;

	/** Committed paths on which it needs no unlocking: the New Order gives its members every standard colour. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colour")
	TArray<ESpectrePath> FreeOnPaths;

	/** What it takes to unlock it, on top of the path. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colour")
	TArray<FSpectreCondition> Conditions;
};

/** Single, dual, double-bladed... Each fights with a moveset of its own; one without a moveset is not offered (GDD 5.2). */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreSaberConfiguration
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Configuration")
	FName ConfigurationId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Configuration")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Configuration")
	FText Description;

	/** Combat/Movesets/<MovesetId>.json. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Configuration")
	FName MovesetId;

	/** What it turns into when it is taken apart in the middle of a fight. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Configuration")
	FName OtherMovesetId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Configuration")
	TArray<FSpectreCondition> Conditions;
};

USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreSaberCatalogue
{
	GENERATED_BODY()

	/** What the player starts the game with. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lightsaber")
	FSpectreLightsaber Standard;

	/** Centimetres. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lightsaber")
	int32 MinBladeLength = 90;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lightsaber")
	int32 MaxBladeLength = 110;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lightsaber", meta = (TitleProperty = "ConfigurationId"))
	TArray<FSpectreSaberConfiguration> Configurations;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lightsaber", meta = (TitleProperty = "PartId"))
	TArray<FSpectreSaberPart> Parts;

	/** In order of preference: the first permitted colour replaces one that a commitment forbids. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lightsaber", meta = (TitleProperty = "ColourId"))
	TArray<FSpectreBladeColour> Colours;

	const FSpectreSaberPart* FindPart(FName PartId) const
	{
		return Parts.FindByPredicate([PartId](const FSpectreSaberPart& Part) { return Part.PartId == PartId; });
	}
	const FSpectreBladeColour* FindColour(FName ColourId) const
	{
		return Colours.FindByPredicate([ColourId](const FSpectreBladeColour& Colour) { return Colour.ColourId == ColourId; });
	}
	const FSpectreSaberConfiguration* FindConfiguration(FName ConfigurationId) const
	{
		return Configurations.FindByPredicate([ConfigurationId](const FSpectreSaberConfiguration& Configuration) { return Configuration.ConfigurationId == ConfigurationId; });
	}
};

/** Imported from Narrative/Economy.json. */
UCLASS(BlueprintType)
class SPECTRECORE_API USpectreEconomyAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	static inline const FPrimaryAssetType AssetType = TEXT("SpectreEconomy");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy", meta = (ShowOnlyInnerProperties))
	FSpectreEconomyData Data;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override { return FPrimaryAssetId(AssetType, GetFName()); }
};

/** Imported from Narrative/Lightsaber.json. */
UCLASS(BlueprintType)
class SPECTRECORE_API USpectreSaberAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	static inline const FPrimaryAssetType AssetType = TEXT("SpectreLightsaber");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lightsaber", meta = (ShowOnlyInnerProperties))
	FSpectreSaberCatalogue Data;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override { return FPrimaryAssetId(AssetType, GetFName()); }
};
