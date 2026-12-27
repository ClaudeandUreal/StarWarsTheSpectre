// Star Wars: The Spectre - what the player may buy, build and carry.

#pragma once

#include "Armoury/SpectreArmouryTypes.h"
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

	// --- Data checks ---

	static TArray<FString> Validate(const FSpectreEconomyData& Economy);
	static TArray<FString> Validate(const FSpectreSaberCatalogue& Catalogue);
};
