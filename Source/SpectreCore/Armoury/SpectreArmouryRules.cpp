// Star Wars: The Spectre - what the player may buy, build and carry.

#include "Armoury/SpectreArmouryRules.h"
#include "Quests/SpectreQuestLog.h"

// --- Shops ---

int32 FSpectreArmouryRules::GetPrice(const FSpectreShopData& Shop, const FSpectreShopOffer& Offer, const FSpectreStoryState& State)
{
	// One percent for each point of reputation, rounded to something a person would write on a label.
	const int32 Percent = 100 - FMath::Clamp(State.GetFaction(Shop.Faction).Reputation, -MaxPriceChange, MaxPriceChange);
	return FMath::Max(5, FMath::RoundToInt32(Offer.Price * Percent / 500.0) * 5);
}

bool FSpectreArmouryRules::IsOnOffer(const FSpectreShopOffer& Offer, const FSpectreStoryState& State, const FSpectreQuestLog& Quests)
{
	return FSpectreCondition::EvaluateAll(Offer.Conditions, State, Quests);
}

FSpectreRuleResult FSpectreArmouryRules::CanBuy(const FSpectreEconomyData& Economy, FName ShopId, FName ItemId, const FSpectreStoryState& State, const FSpectreQuestLog& Quests)
{
	const FSpectreShopData* Shop = Economy.FindShop(ShopId);
	const FSpectreShopOffer* Offer = Shop ? Shop->Find(ItemId) : nullptr;
	const FSpectreItemData* Item = Economy.FindItem(ItemId);
	if (!Offer || !Item || !IsOnOffer(*Offer, State, Quests))
	{
		return FSpectreRuleResult::Refuse(FString::Printf(TEXT("%s does not sell %s."), *ShopId.ToString(), *ItemId.ToString()));
	}
	if (State.Items.FindRef(ItemId) >= Item->MaxCount)
	{
		return FSpectreRuleResult::Refuse(FString::Printf(TEXT("The player cannot carry another %s."), *ItemId.ToString()));
	}
	if (State.Credits < GetPrice(*Shop, *Offer, State))
	{
		return FSpectreRuleResult::Refuse(TEXT("Not enough personal credits."));
	}
	return FSpectreRuleResult::Allow();
}

FSpectreRuleResult FSpectreArmouryRules::Buy(const FSpectreEconomyData& Economy, FName ShopId, FName ItemId, FSpectreStoryState& State, const FSpectreQuestLog& Quests)
{
	const FSpectreRuleResult Result = CanBuy(Economy, ShopId, ItemId, State, Quests);
	if (!Result)
	{
		return Result;
	}
	const FSpectreShopData& Shop = *Economy.FindShop(ShopId);
	const FSpectreRuleResult Paid = FSpectreStoryRules::SpendCredits(State, GetPrice(Shop, *Shop.Find(ItemId), State));
	if (Paid)
	{
		++State.Items.FindOrAdd(ItemId);
	}
	return Paid;
}

// --- Lightsaber ---

const FSpectreLightsaber& FSpectreArmouryRules::GetCarried(const FSpectreSaberCatalogue& Catalogue, const FSpectreStoryState& State)
{
	return State.Lightsaber.IsBuilt() ? State.Lightsaber : Catalogue.Standard;
}

bool FSpectreArmouryRules::IsColourPermitted(const FSpectreSaberCatalogue& Catalogue, const FSpectreBladeColour& Colour, const FSpectreStoryState& State)
{
	if (State.CommittedPath == ESpectrePath::BountyHunter)
	{
		return Colour.ColourId == GetCarried(Catalogue, State).ColourId;
	}
	return Colour.Paths.Contains(State.CommittedPath);
}

bool FSpectreArmouryRules::IsColourAvailable(const FSpectreSaberCatalogue& Catalogue, const FSpectreBladeColour& Colour, const FSpectreStoryState& State, const FSpectreQuestLog& Quests)
{
	return IsColourPermitted(Catalogue, Colour, State)
		&& (Colour.ColourId == GetCarried(Catalogue, State).ColourId || Colour.FreeOnPaths.Contains(State.CommittedPath) || FSpectreCondition::EvaluateAll(Colour.Conditions, State, Quests));
}

FSpectreRuleResult FSpectreArmouryRules::CanCarry(const FSpectreSaberCatalogue& Catalogue, const FSpectreLightsaber& Lightsaber, const FSpectreStoryState& State, const FSpectreQuestLog& Quests)
{
	const FSpectreSaberConfiguration* Configuration = Catalogue.FindConfiguration(Lightsaber.ConfigurationId);
	if (!Configuration || !FSpectreCondition::EvaluateAll(Configuration->Conditions, State, Quests))
	{
		return FSpectreRuleResult::Refuse(FString::Printf(TEXT("The player cannot build the configuration %s."), *Lightsaber.ConfigurationId.ToString()));
	}
	const FSpectreBladeColour* Colour = Catalogue.FindColour(Lightsaber.ColourId);
	if (!Colour || !IsColourAvailable(Catalogue, *Colour, State, Quests))
	{
		return FSpectreRuleResult::Refuse(FString::Printf(TEXT("The blade colour %s is not open to the player."), *Lightsaber.ColourId.ToString()));
	}
	if (Lightsaber.BladeLength < Catalogue.MinBladeLength || Lightsaber.BladeLength > Catalogue.MaxBladeLength)
	{
		return FSpectreRuleResult::Refuse(TEXT("The blade length is out of range."));
	}
	for (const ESpectreSaberSlot Slot : TEnumRange<ESpectreSaberSlot>())
	{
		const FSpectreSaberPart* Part = Catalogue.FindPart(Lightsaber.Parts.FindRef(Slot));
		if (!Part || Part->Slot != Slot)
		{
			return FSpectreRuleResult::Refuse(FString::Printf(TEXT("The lightsaber has no %s."), *StaticEnum<ESpectreSaberSlot>()->GetNameStringByValue(static_cast<int64>(Slot))));
		}
		// Whatever is already in the weapon stays usable.
		if (GetCarried(Catalogue, State).Parts.FindRef(Slot) != Part->PartId && !FSpectreCondition::EvaluateAll(Part->Conditions, State, Quests))
		{
			return FSpectreRuleResult::Refuse(FString::Printf(TEXT("The player does not have the part %s."), *Part->PartId.ToString()));
		}
	}
	return FSpectreRuleResult::Allow();
}

bool FSpectreArmouryRules::EnforcePath(const FSpectreSaberCatalogue& Catalogue, const FSpectreStoryState& State, FSpectreLightsaber& Lightsaber)
{
	const FSpectreBladeColour* Current = Catalogue.FindColour(Lightsaber.ColourId);
	if (State.CommittedPath == ESpectrePath::BountyHunter || (Current && IsColourPermitted(Catalogue, *Current, State)))
	{
		return false;
	}
	// Unlocking takes effort; losing a colour must not. So the first permitted one is given whether or not it was unlocked.
	const FSpectreBladeColour* Replacement = Catalogue.Colours.FindByPredicate([&](const FSpectreBladeColour& Colour) { return IsColourPermitted(Catalogue, Colour, State); });
	if (!Replacement)
	{
		return false;
	}
	Lightsaber.ColourId = Replacement->ColourId;
	return true;
}

// --- Gear in a fight ---

const FSpectreItemData* FSpectreArmouryRules::GetBlaster(const FSpectreEconomyData& Economy, const FSpectreStoryState& State)
{
	auto Owned = [&State](const FSpectreItemData* Item) { return Item && Item->IsBlaster() && State.Items.FindRef(Item->ItemId) > 0; };
	const FSpectreItemData* Chosen = Economy.FindItem(State.BlasterId);
	return Owned(Chosen) ? Chosen : Economy.Items.FindByPredicate([&](const FSpectreItemData& Item) { return Owned(&Item); });
}

FSpectreRuleResult FSpectreArmouryRules::ChooseBlaster(const FSpectreEconomyData& Economy, FName ItemId, FSpectreStoryState& State)
{
	const FSpectreItemData* Item = Economy.FindItem(ItemId);
	if (!Item || !Item->IsBlaster() || State.Items.FindRef(ItemId) < 1)
	{
		return FSpectreRuleResult::Refuse(FString::Printf(TEXT("The player has no blaster called %s."), *ItemId.ToString()));
	}
	State.BlasterId = ItemId;
	return FSpectreRuleResult::Allow();
}

const FSpectreItemData* FSpectreArmouryRules::GetQuickItem(const FSpectreEconomyData& Economy, const FSpectreStoryState& State)
{
	auto Ready = [&State](const FSpectreItemData* Item) { return Item && Item->IsUsable() && State.Items.FindRef(Item->ItemId) > 0; };
	const FSpectreItemData* Chosen = Economy.FindItem(State.QuickItemId);
	return Ready(Chosen) ? Chosen : Economy.Items.FindByPredicate([&](const FSpectreItemData& Item) { return Ready(&Item); });
}

FSpectreRuleResult FSpectreArmouryRules::NextQuickItem(const FSpectreEconomyData& Economy, FSpectreStoryState& State)
{
	const FSpectreItemData* Now = GetQuickItem(Economy, State);
	if (!Now)
	{
		return FSpectreRuleResult::Refuse(TEXT("The player carries nothing that can be used."));
	}
	const int32 At = static_cast<int32>(Now - Economy.Items.GetData());
	for (int32 Step = 1; Step <= Economy.Items.Num(); ++Step)
	{
		const FSpectreItemData& Item = Economy.Items[(At + Step) % Economy.Items.Num()];
		if (Item.IsUsable() && State.Items.FindRef(Item.ItemId) > 0)
		{
			State.QuickItemId = Item.ItemId;
			break;
		}
	}
	return FSpectreRuleResult::Allow();
}

FSpectreRuleResult FSpectreArmouryRules::ChooseQuickItem(const FSpectreEconomyData& Economy, FName ItemId, FSpectreStoryState& State)
{
	const FSpectreItemData* Item = Economy.FindItem(ItemId);
	if (!Item || !Item->IsUsable() || State.Items.FindRef(ItemId) < 1)
	{
		return FSpectreRuleResult::Refuse(FString::Printf(TEXT("%s cannot be used."), *ItemId.ToString()));
	}
	State.QuickItemId = ItemId;
	return FSpectreRuleResult::Allow();
}

FSpectreRuleResult FSpectreArmouryRules::UseItem(const FSpectreEconomyData& Economy, FName ItemId, FSpectreStoryState& State)
{
	const FSpectreItemData* Item = Economy.FindItem(ItemId);
	int32* Count = State.Items.Find(ItemId);
	if (!Item || !Item->IsUsable() || !Count || *Count < 1)
	{
		return FSpectreRuleResult::Refuse(FString::Printf(TEXT("There is no %s left."), *ItemId.ToString()));
	}
	if (--*Count == 0) { State.Items.Remove(ItemId); }
	return FSpectreRuleResult::Allow();
}

TArray<const FSpectreItemData*> FSpectreArmouryRules::GetWorn(const FSpectreEconomyData& Economy, const FSpectreStoryState& State)
{
	TArray<const FSpectreItemData*> Worn;
	for (const FSpectreItemData& Item : Economy.Items)
	{
		if (Item.WornOn.IsNone() || State.Items.FindRef(Item.ItemId) < 1)
		{
			continue;
		}
		const FSpectreItemData** Other = Worn.FindByPredicate([&Item](const FSpectreItemData* Piece) { return Piece->WornOn == Item.WornOn; });
		if (!Other) { Worn.Add(&Item); }
		else if (Item.Defence > (*Other)->Defence) { *Other = &Item; }
	}
	return Worn;
}

FSpectreOutfit FSpectreArmouryRules::MakeOutfit(const FSpectreEconomyData& Economy, const FSpectreStoryState& State)
{
	FSpectreOutfit Outfit;
	for (const FSpectreItemData* Piece : GetWorn(Economy, State))
	{
		Outfit.Defence += Piece->Defence;
		Outfit.Health += Piece->Health;
	}
	for (const FSpectreTeaching& Teaching : Economy.Teachings)
	{
		if (!State.Teachings.Contains(Teaching.TeachingId) || !Teaching.Paths.Contains(State.CommittedPath)) { continue; }
		Outfit.Health += Teaching.Health;
		Outfit.Defence += Teaching.Defence;
		Outfit.Guard += Teaching.Guard;
		Outfit.Focus += Teaching.Focus;
		Outfit.Damage += Teaching.Damage;
		Outfit.Shots += Teaching.Shots;
		Outfit.Parry += Teaching.Parry;
		Outfit.ParryHeal += Teaching.ParryHeal;
		Outfit.ForcePower += Teaching.ForcePower;
		Outfit.ForceDamage += Teaching.ForceDamage;
		Outfit.Steadiness += Teaching.Steadiness;
	}
	return Outfit;
}

int32 FSpectreArmouryRules::GetLessonsLeft(const FSpectreEconomyData& Economy, const FSpectreStoryState& State, const FSpectreQuestLog& Quests)
{
	int32 Lessons = 0;
	for (const FSpectreLesson& Lesson : Economy.Lessons)
	{
		Lessons += Lesson.Paths.Contains(State.CommittedPath) && FSpectreCondition::EvaluateAll(Lesson.Conditions, State, Quests) ? 1 : 0;
	}
	return FMath::Max(Lessons - State.Teachings.Num(), 0);
}

FSpectreRuleResult FSpectreArmouryRules::CanLearn(const FSpectreEconomyData& Economy, FName TeachingId, const FSpectreStoryState& State, const FSpectreQuestLog& Quests)
{
	const FSpectreTeaching* Teaching = Economy.FindTeaching(TeachingId);
	if (!Teaching)
	{
		return FSpectreRuleResult::Refuse(FString::Printf(TEXT("Nobody teaches %s."), *TeachingId.ToString()));
	}
	if (State.CommittedPath == ESpectrePath::BountyHunter)
	{
		return FSpectreRuleResult::Refuse(TEXT("A Bounty Hunter learns nothing for free."));
	}
	if (!Teaching->Paths.Contains(State.CommittedPath))
	{
		return FSpectreRuleResult::Refuse(TEXT("It is not taught on this path."));
	}
	if (State.Teachings.Contains(TeachingId))
	{
		return FSpectreRuleResult::Refuse(TEXT("It is already known."));
	}
	if (!Teaching->After.IsNone() && !State.Teachings.Contains(Teaching->After))
	{
		return FSpectreRuleResult::Refuse(FString::Printf(TEXT("%s comes first."), *Teaching->After.ToString()));
	}
	if (!FSpectreCondition::EvaluateAll(Teaching->Conditions, State, Quests))
	{
		return FSpectreRuleResult::Refuse(TEXT("The room or the mentor for it is missing."));
	}
	return GetLessonsLeft(Economy, State, Quests) > 0 ? FSpectreRuleResult::Allow() : FSpectreRuleResult::Refuse(TEXT("There is no lesson left."));
}

FSpectreRuleResult FSpectreArmouryRules::Learn(const FSpectreEconomyData& Economy, FName TeachingId, FSpectreStoryState& State, const FSpectreQuestLog& Quests)
{
	const FSpectreRuleResult Allowed = CanLearn(Economy, TeachingId, State, Quests);
	if (Allowed) { State.Teachings.Add(TeachingId); }
	return Allowed;
}

FSpectreOutfit FSpectreArmouryRules::MakeSaberOutfit(const FSpectreEconomyData& Economy, const FSpectreSaberCatalogue& Catalogue, const FSpectreStoryState& State, bool bOtherShape)
{
	FSpectreOutfit Outfit = MakeOutfit(Economy, State);
	const FSpectreLightsaber& Lightsaber = GetCarried(Catalogue, State);
	if (const FSpectreSaberConfiguration* Shape = Catalogue.FindConfiguration(Lightsaber.ConfigurationId))
	{
		Outfit.MovesetId = bOtherShape && !Shape->OtherMovesetId.IsNone() ? Shape->OtherMovesetId : Shape->MovesetId;
	}
	if (State.Lightsaber.IsBuilt())
	{
		if (const FSpectreBladeColour* Colour = Catalogue.FindColour(Lightsaber.ColourId)) { Outfit.WeaponColour = Colour->Colour; }
	}
	if (Lightsaber.BladeLength > 0) { Outfit.BladeScale = Lightsaber.BladeLength / 100.f; }
	// Longer reaches further, shorter comes back sooner: that is what the workbench promises.
	Outfit.Parry += (100 - Lightsaber.BladeLength) * 0.012f;
	for (const TPair<ESpectreSaberSlot, FName>& Fitted : Lightsaber.Parts)
	{
		if (const FSpectreSaberPart* Part = Catalogue.FindPart(Fitted.Value))
		{
			Outfit.Guard += Part->Guard;
			Outfit.Focus += Part->Focus;
			Outfit.Damage += Part->Damage;
			Outfit.Parry += Part->Parry;
		}
	}
	const FName Material = Lightsaber.Parts.FindRef(ESpectreSaberSlot::Material);
	Outfit.HiltColour = Material == TEXT("Material_Bronze") ? FLinearColor(0.35f, 0.2f, 0.08f) : Material == TEXT("Material_Blackened") ? FLinearColor(0.03f, 0.03f, 0.035f) : FLinearColor(0.32f, 0.33f, 0.35f);
	return Outfit;
}

FSpectreOutfit FSpectreArmouryRules::MakeBlasterOutfit(const FSpectreEconomyData& Economy, const FSpectreStoryState& State)
{
	FSpectreOutfit Outfit = MakeOutfit(Economy, State);
	if (const FSpectreItemData* Blaster = GetBlaster(Economy, State))
	{
		Outfit.MovesetId = Blaster->MovesetId;
		Outfit.RangedDamage = Blaster->RangedDamage * (1.f + Outfit.Shots);
		Outfit.WeaponColour = Blaster->BoltColour;
		Outfit.Weapon = Blaster->Kind == ESpectreItemKind::Pistol ? ESpectreWeapon::Pistol : ESpectreWeapon::Blaster;
	}
	return Outfit;
}

// --- Data checks ---

TArray<FString> FSpectreArmouryRules::Validate(const FSpectreEconomyData& Economy)
{
	TArray<FString> Problems;
	TSet<FName> Ids;
	for (const FSpectreItemData& Item : Economy.Items)
	{
		bool bDuplicate = false;
		Ids.Add(Item.ItemId, &bDuplicate);
		const FString Name = Item.ItemId.ToString();
		if (Item.ItemId.IsNone() || bDuplicate) { Problems.Add(Name + TEXT(": the ItemId is empty or repeated.")); }
		if (Item.DisplayName.IsEmpty() || Item.Description.IsEmpty()) { Problems.Add(Name + TEXT(": an item needs a DisplayName and a Description.")); }
		if (Item.MaxCount < 1) { Problems.Add(Name + TEXT(": MaxCount must be at least 1.")); }
		if (Item.IsBlaster() && (Item.MovesetId.IsNone() || Item.RangedDamage <= 0.f)) { Problems.Add(Name + TEXT(": a blaster needs a MovesetId and RangedDamage.")); }
		if (Item.Kind == ESpectreItemKind::Armour && (Item.WornOn.IsNone() || Item.Defence <= 0.f)) { Problems.Add(Name + TEXT(": armour needs WornOn and Defence.")); }
		if (Item.Kind == ESpectreItemKind::Healing && !Item.IsUsable()) { Problems.Add(Name + TEXT(": does nothing when it is used.")); }
	}
	for (const FSpectreTeaching& Teaching : Economy.Teachings)
	{
		bool bDuplicate = false;
		Ids.Add(Teaching.TeachingId, &bDuplicate);
		const FString Name = Teaching.TeachingId.ToString();
		if (Teaching.TeachingId.IsNone() || bDuplicate) { Problems.Add(Name + TEXT(": the TeachingId is empty or repeated.")); }
		if (Teaching.DisplayName.IsEmpty() || Teaching.Description.IsEmpty() || Teaching.Branch.IsEmpty()) { Problems.Add(Name + TEXT(": a teaching needs a DisplayName, a Description and a Branch.")); }
		if (Teaching.Paths.IsEmpty() || Teaching.Paths.Contains(ESpectrePath::BountyHunter) || Teaching.Paths.Contains(ESpectrePath::None)) { Problems.Add(Name + TEXT(": a teaching belongs to a path, and never to the Bounty Hunter (GDD 5.7).")); }
		if (!Teaching.GivesAnything()) { Problems.Add(Name + TEXT(": gives nothing.")); }
		if (!Teaching.Conditions.IsEmpty() && Teaching.Needs.IsEmpty()) { Problems.Add(Name + TEXT(": has conditions, so it must say what it needs.")); }
		const FSpectreTeaching* First = Economy.FindTeaching(Teaching.After);
		if (!Teaching.After.IsNone() && (!First || First->After == Teaching.TeachingId)) { Problems.Add(Name + TEXT(": comes after something that nobody teaches.")); }
	}
	for (const FSpectreShopData& Shop : Economy.Shops)
	{
		TSet<FName> Offered;
		bool bAlwaysOpen = false;
		for (const FSpectreShopOffer& Offer : Shop.Offers)
		{
			const FString Name = Shop.ShopId.ToString() + TEXT("/") + Offer.ItemId.ToString();
			bool bDuplicate = false;
			Offered.Add(Offer.ItemId, &bDuplicate);
			const FSpectreItemData* Item = Economy.FindItem(Offer.ItemId);
			if (!Item) { Problems.Add(Name + TEXT(": there is no such item.")); }
			else if (Item->Kind == ESpectreItemKind::Story) { Problems.Add(Name + TEXT(": story items are not for sale.")); }
			if (bDuplicate) { Problems.Add(Name + TEXT(": offered twice.")); }
			if (Offer.Price < 5) { Problems.Add(Name + TEXT(": the price must be at least 5.")); }
			bAlwaysOpen |= Offer.Conditions.IsEmpty();
		}
		if (!bAlwaysOpen) { Problems.Add(Shop.ShopId.ToString() + TEXT(": every offer is conditional, so the shop could be empty.")); }
	}
	return Problems;
}

TArray<FString> FSpectreArmouryRules::Validate(const FSpectreSaberCatalogue& Catalogue)
{
	TArray<FString> Problems;
	TSet<FName> Ids;
	auto CheckId = [&](FName Id, const FText& DisplayName)
	{
		bool bDuplicate = false;
		Ids.Add(Id, &bDuplicate);
		if (Id.IsNone() || bDuplicate) { Problems.Add(Id.ToString() + TEXT(": the id is empty or repeated.")); }
		if (DisplayName.IsEmpty()) { Problems.Add(Id.ToString() + TEXT(": no DisplayName.")); }
	};
	for (const FSpectreSaberConfiguration& Configuration : Catalogue.Configurations)
	{
		CheckId(Configuration.ConfigurationId, Configuration.DisplayName);
		if (Configuration.MovesetId.IsNone()) { Problems.Add(Configuration.ConfigurationId.ToString() + TEXT(": a configuration needs a moveset of its own (GDD 5.2).")); }
	}
	for (const FSpectreSaberPart& Part : Catalogue.Parts) { CheckId(Part.PartId, Part.DisplayName); }
	for (const FSpectreBladeColour& Colour : Catalogue.Colours)
	{
		CheckId(Colour.ColourId, Colour.DisplayName);
		if (Colour.Paths.IsEmpty()) { Problems.Add(Colour.ColourId.ToString() + TEXT(": no path may carry this colour.")); }
		if (Colour.Paths.Contains(ESpectrePath::BountyHunter)) { Problems.Add(Colour.ColourId.ToString() + TEXT(": the Bounty Hunter unlocks no colours (GDD 5.3).")); }
	}

	// A player with nothing must be able to build something, and every path needs a colour.
	const FSpectreStoryState Nobody;
	const FSpectreQuestLog NoQuests;
	if (const FSpectreRuleResult Result = CanCarry(Catalogue, Catalogue.Standard, Nobody, NoQuests); !Result)
	{
		Problems.Add(TEXT("The standard lightsaber is not valid: ") + Result.Reason);
	}
	for (const ESpectrePath Path : { ESpectrePath::None, ESpectrePath::Jedi, ESpectrePath::Sith, ESpectrePath::NewOrder, ESpectrePath::Criminal })
	{
		if (!Catalogue.Colours.ContainsByPredicate([Path](const FSpectreBladeColour& Colour) { return Colour.Paths.Contains(Path); }))
		{
			Problems.Add(TEXT("No blade colour is permitted for ") + StaticEnum<ESpectrePath>()->GetNameStringByValue(static_cast<int64>(Path)) + TEXT("."));
		}
	}
	return Problems;
}
