// Star Wars: The Spectre - shops and the lightsaber workshop at run time.

#include "Armoury/SpectreArmourySubsystem.h"
#include "Narrative/SpectreNarrativeAssets.h"
#include "Quests/SpectreQuestSubsystem.h"
#include "SpectreCore.h"
#include "Story/SpectreGameplayTags.h"
#include "Story/SpectreStorySubsystem.h"

void USpectreArmourySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Story = Collection.InitializeDependency<USpectreStorySubsystem>();
	Quests = Collection.InitializeDependency<USpectreQuestSubsystem>();
	Story->OnStoryChanged.AddUObject(this, &ThisClass::HandleStoryChanged);

	for (const USpectreEconomyAsset* Asset : SpectreNarrativeAssets::LoadAll<USpectreEconomyAsset>())
	{
		Economy.Items.Append(Asset->Data.Items);
		Economy.Shops.Append(Asset->Data.Shops);
	}
	for (const USpectreSaberAsset* Asset : SpectreNarrativeAssets::LoadAll<USpectreSaberAsset>())
	{
		Catalogue = Asset->Data;
	}
}

void USpectreArmourySubsystem::Deinitialize()
{
	if (Story)
	{
		Story->OnStoryChanged.RemoveAll(this);
	}
	Super::Deinitialize();
}

// --- Shops ---

TArray<FSpectreShopOffer> USpectreArmourySubsystem::GetOffers(FName ShopId) const
{
	const FSpectreShopData* Shop = Economy.FindShop(ShopId);
	return Shop ? Shop->Offers.FilterByPredicate([this](const FSpectreShopOffer& Offer)
	{
		return FSpectreArmouryRules::IsOnOffer(Offer, Story->GetState(), Quests->GetLog());
	}) : TArray<FSpectreShopOffer>();
}

int32 USpectreArmourySubsystem::GetPrice(FName ShopId, FName ItemId) const
{
	const FSpectreShopData* Shop = Economy.FindShop(ShopId);
	const FSpectreShopOffer* Offer = Shop ? Shop->Find(ItemId) : nullptr;
	return Offer ? FSpectreArmouryRules::GetPrice(*Shop, *Offer, Story->GetState()) : 0;
}

FSpectreRuleResult USpectreArmourySubsystem::CanBuy(FName ShopId, FName ItemId) const
{
	return FSpectreArmouryRules::CanBuy(Economy, ShopId, ItemId, Story->GetState(), Quests->GetLog());
}

bool USpectreArmourySubsystem::Buy(FName ShopId, FName ItemId)
{
	return Story->Change(TEXT("Buy"), [&](FSpectreStoryState& State) { return FSpectreArmouryRules::Buy(Economy, ShopId, ItemId, State, Quests->GetLog()); });
}

// --- Lightsaber ---

const FSpectreLightsaber& USpectreArmourySubsystem::GetLightsaber() const
{
	return FSpectreArmouryRules::GetCarried(Catalogue, Story->GetState());
}

FLinearColor USpectreArmourySubsystem::GetBladeColour() const
{
	const FSpectreBladeColour* Colour = Catalogue.FindColour(GetLightsaber().ColourId);
	return Colour ? Colour->Colour : FLinearColor(0.05f, 0.25f, 1.f);
}

TArray<FSpectreSaberPart> USpectreArmourySubsystem::GetAvailableParts(ESpectreSaberSlot Slot) const
{
	const FName Fitted = GetLightsaber().Parts.FindRef(Slot);
	return Catalogue.Parts.FilterByPredicate([&](const FSpectreSaberPart& Part)
	{
		return Part.Slot == Slot && (Part.PartId == Fitted || FSpectreCondition::EvaluateAll(Part.Conditions, Story->GetState(), Quests->GetLog()));
	});
}

TArray<FSpectreBladeColour> USpectreArmourySubsystem::GetAvailableColours() const
{
	return Catalogue.Colours.FilterByPredicate([this](const FSpectreBladeColour& Colour)
	{
		return FSpectreArmouryRules::IsColourAvailable(Catalogue, Colour, Story->GetState(), Quests->GetLog());
	});
}

TArray<FSpectreSaberConfiguration> USpectreArmourySubsystem::GetAvailableConfigurations() const
{
	return Catalogue.Configurations.FilterByPredicate([this](const FSpectreSaberConfiguration& Configuration)
	{
		return FSpectreCondition::EvaluateAll(Configuration.Conditions, Story->GetState(), Quests->GetLog());
	});
}

bool USpectreArmourySubsystem::BuildLightsaber(const FSpectreLightsaber& Lightsaber)
{
	const bool bBuilt = Story->Change(TEXT("Build lightsaber"), [&](FSpectreStoryState& State)
	{
		const FSpectreRuleResult Result = FSpectreArmouryRules::CanCarry(Catalogue, Lightsaber, State, Quests->GetLog());
		if (Result)
		{
			State.Lightsaber = Lightsaber;
			State.Flags.AddTag(SpectreTags::Lightsaber_Built);
			// The one they took in the prison is gone for good. This one is on the belt.
			State.Flags.RemoveTag(SpectreTags::Lightsaber_Confiscated);
		}
		return Result;
	});
	if (bBuilt)
	{
		Quests->DispatchEvent(TEXT("Lightsaber.Built"));
	}
	return bBuilt;
}

void USpectreArmourySubsystem::HandleStoryChanged()
{
	// A commitment, or a save from before one, may leave the player with a colour their path forbids (GDD 5.3).
	FSpectreLightsaber Lightsaber = GetLightsaber();
	if (!Catalogue.Colours.IsEmpty() && FSpectreArmouryRules::EnforcePath(Catalogue, Story->GetState(), Lightsaber))
	{
		UE_LOG(LogSpectre, Display, TEXT("The committed path changed the blade colour to %s."), *Lightsaber.ColourId.ToString());
		Story->Change(TEXT("Blade colour"), [&](FSpectreStoryState& State)
		{
			State.Lightsaber = Lightsaber;
			return FSpectreRuleResult::Allow();
		});
	}
}
