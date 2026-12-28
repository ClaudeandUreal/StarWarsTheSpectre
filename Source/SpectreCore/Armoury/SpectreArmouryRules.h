// Star Wars: The Spectre - what the player may buy, build and carry.

#pragma once

#include "Armoury/SpectreArmouryTypes.h"
#include "Combat/SpectreCombatTypes.h"
#include "CoreMinimal.h"
#include "Story/SpectreStoryRules.h"

struct FSpectreQuestLog;

/** Pure functions, like FSpectreStoryRules: the interface asks them what to offer, and they have the last word. */
struct SPECTRECORE_API FSpectreArmouryRules
{
	/** Standing with a shop's faction moves its prices by at most this many percent either way. */
	static constexpr int32 MaxPriceChange = 20;

	// --- Shops (GDD 5.1, 5.8) ---

	static int32 GetPrice(const FSpectreShopData& Shop, const FSpectreShopOffer& Offer, const FSpectreStoryState& State);
	/** On the shelf at all. Things the player cannot afford or already has are still shown. */
	static bool IsOnOffer(const FSpectreShopOffer& Offer, const FSpectreStoryState& State, const FSpectreQuestLog& Quests);
	static FSpectreRuleResult CanBuy(const FSpectreEconomyData& Economy, FName ShopId, FName ItemId, const FSpectreStoryState& State, const FSpectreQuestLog& Quests);
	/** Pays from the player's own credits. The New Order fund is not consulted, let alone touched (GDD 7.8). */
	static FSpectreRuleResult Buy(const FSpectreEconomyData& Economy, FName ShopId, FName ItemId, FSpectreStoryState& State, const FSpectreQuestLog& Quests);

	// --- Lightsaber (GDD 5.3) ---

	/** What the player carries: their own weapon, or the standard one until they have built it. */
	static const FSpectreLightsaber& GetCarried(const FSpectreSaberCatalogue& Catalogue, const FSpectreStoryState& State);

	/** Permitted by the committed path. A Bounty Hunter keeps the colour they have and gets no other. */
	static bool IsColourPermitted(const FSpectreSaberCatalogue& Catalogue, const FSpectreBladeColour& Colour, const FSpectreStoryState& State);
	/** Permitted and unlocked. */
	static bool IsColourAvailable(const FSpectreSaberCatalogue& Catalogue, const FSpectreBladeColour& Colour, const FSpectreStoryState& State, const FSpectreQuestLog& Quests);

	static FSpectreRuleResult CanCarry(const FSpectreSaberCatalogue& Catalogue, const FSpectreLightsaber& Lightsaber, const FSpectreStoryState& State, const FSpectreQuestLog& Quests);

	/** Replaces a colour that the committed path forbids. Returns true if the weapon changed. */
	static bool EnforcePath(const FSpectreSaberCatalogue& Catalogue, const FSpectreStoryState& State, FSpectreLightsaber& Lightsaber);

	// --- Gear in a fight (GDD 5.1, 5.3) ---

	/** The blaster on the player's back: the one they picked, or else the first they own. Null if there is none. */
	static const FSpectreItemData* GetBlaster(const FSpectreEconomyData& Economy, const FSpectreStoryState& State);
	static FSpectreRuleResult ChooseBlaster(const FSpectreEconomyData& Economy, FName ItemId, FSpectreStoryState& State);
	/** What the quick key uses, or null. */
	static const FSpectreItemData* GetQuickItem(const FSpectreEconomyData& Economy, const FSpectreStoryState& State);
	/** On to the next thing that can be used. */
	static FSpectreRuleResult NextQuickItem(const FSpectreEconomyData& Economy, FSpectreStoryState& State);
	static FSpectreRuleResult ChooseQuickItem(const FSpectreEconomyData& Economy, FName ItemId, FSpectreStoryState& State);
	/** Takes one out of the bag. */
	static FSpectreRuleResult UseItem(const FSpectreEconomyData& Economy, FName ItemId, FSpectreStoryState& State);
	/** The best piece for each part of the body. */
	static TArray<const FSpectreItemData*> GetWorn(const FSpectreEconomyData& Economy, const FSpectreStoryState& State);

	// --- Teachings (GDD 5.7, 10.3) ---

	/** How many more the player may take in. */
	static int32 GetLessonsLeft(const FSpectreEconomyData& Economy, const FSpectreStoryState& State, const FSpectreQuestLog& Quests);
	static FSpectreRuleResult CanLearn(const FSpectreEconomyData& Economy, FName TeachingId, const FSpectreStoryState& State, const FSpectreQuestLog& Quests);
	static FSpectreRuleResult Learn(const FSpectreEconomyData& Economy, FName TeachingId, FSpectreStoryState& State, const FSpectreQuestLog& Quests);

	/** Armour alone, for bare hands. */
	static FSpectreOutfit MakeOutfit(const FSpectreEconomyData& Economy, const FSpectreStoryState& State);
	static FSpectreOutfit MakeSaberOutfit(const FSpectreEconomyData& Economy, const FSpectreSaberCatalogue& Catalogue, const FSpectreStoryState& State, bool bOtherShape);
	static FSpectreOutfit MakeBlasterOutfit(const FSpectreEconomyData& Economy, const FSpectreStoryState& State);

	// --- Data checks ---

	static TArray<FString> Validate(const FSpectreEconomyData& Economy);
	static TArray<FString> Validate(const FSpectreSaberCatalogue& Catalogue);
};
