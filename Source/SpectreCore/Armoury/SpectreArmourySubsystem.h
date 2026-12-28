// Star Wars: The Spectre - shops and the lightsaber workshop at run time.

#pragma once

#include "Armoury/SpectreArmouryRules.h"
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SpectreArmourySubsystem.generated.h"

class USpectreQuestSubsystem;
class USpectreStorySubsystem;

/** Knows what is for sale and what a lightsaber can be made of. The player's belongings stay in the story state. */
UCLASS()
class SPECTRECORE_API USpectreArmourySubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	const FSpectreEconomyData& GetEconomy() const { return Economy; }
	const FSpectreSaberCatalogue& GetSaberCatalogue() const { return Catalogue; }

	/** What is on the shelf right now. */
	TArray<FSpectreShopOffer> GetOffers(FName ShopId) const;
	int32 GetPrice(FName ShopId, FName ItemId) const;
	FSpectreRuleResult CanBuy(FName ShopId, FName ItemId) const;
	bool Buy(FName ShopId, FName ItemId);

	const FSpectreLightsaber& GetLightsaber() const;
	FLinearColor GetBladeColour() const;
	TArray<FSpectreSaberPart> GetAvailableParts(ESpectreSaberSlot Slot) const;
	TArray<FSpectreBladeColour> GetAvailableColours() const;
	TArray<FSpectreSaberConfiguration> GetAvailableConfigurations() const;
	/** Sends the quest event "Lightsaber.Built". */
	bool BuildLightsaber(const FSpectreLightsaber& Lightsaber);

	// --- Gear in a fight ---

	const FSpectreItemData* GetBlaster() const;
	const FSpectreItemData* GetQuickItem() const;
	bool ChooseBlaster(FName ItemId);
	bool ChooseQuickItem(FName ItemId);
	bool NextQuickItem();
	bool UseItem(FName ItemId);

	// --- Teachings ---

	int32 GetLessonsLeft() const;
	FSpectreRuleResult CanLearn(FName TeachingId) const;
	bool Learn(FName TeachingId);

	/** Whether the lightsaber can be taken apart in a fight. */
	bool HasOtherShape() const;
	FSpectreOutfit MakeOutfit() const;
	FSpectreOutfit MakeSaberOutfit(bool bOtherShape) const;
	FSpectreOutfit MakeBlasterOutfit() const;

private:
	void HandleStoryChanged();

	UPROPERTY()
	FSpectreEconomyData Economy;

	UPROPERTY()
	FSpectreSaberCatalogue Catalogue;

	UPROPERTY()
	TObjectPtr<USpectreStorySubsystem> Story;

	UPROPERTY()
	TObjectPtr<USpectreQuestSubsystem> Quests;
};
