// Star Wars: The Spectre - shops, the lightsaber workshop and the choice of companions.

#include "UI/SSpectrePanel.h"
#include "Armoury/SpectreArmourySubsystem.h"
#include "Engine/GameInstance.h"
#include "Framework/Application/SlateApplication.h"
#include "Player/SpectrePlayerController.h"
#include "Story/SpectreCast.h"
#include "Story/SpectreCommitment.h"
#include "Story/SpectreStorySubsystem.h"
#include "UI/SpectreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBackgroundBlur.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "SpectrePanel"

void SSpectrePanel::Construct(const FArguments& Args, ASpectrePlayerController* InController)
{
	Controller = InController;
	PanelId = Args._PanelId;
	SubId = Args._SubId;
	Armoury = InController->GetGameInstance()->GetSubsystem<USpectreArmourySubsystem>();
	Story = InController->GetGameInstance()->GetSubsystem<USpectreStorySubsystem>();
	Draft = Armoury->GetLightsaber();

	LeaveButton = MakeButton(LOCTEXT("Close", "Leave"), [this] { if (Controller.IsValid()) { Controller->CloseMenu(); } });

	ChildSlot
	[
		SNew(SBackgroundBlur).BlurStrength(8.f).HAlign(HAlign_Fill).VAlign(VAlign_Fill).Padding(0.f)
		[
		SNew(SBorder)
		.BorderImage(SpectreStyle::Solid())
		.BorderBackgroundColor(FLinearColor(0.002f, 0.006f, 0.012f, 0.55f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(1400.f).HeightOverride(900.f)
			[
				SNew(SSpectreFrame).Cut(28.f).Padding(FMargin(44.f, 36.f, 44.f, 30.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 18.f)[SAssignNew(Header, SVerticalBox)]
					+ SVerticalBox::Slot().FillHeight(1.f)
					[
						SNew(SScrollBox)
						+ SScrollBox::Slot().Padding(0.f, 0.f, 16.f, 0.f)[SAssignNew(Page, SVerticalBox)]
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 14.f, 0.f, 0.f)
					[
						LeaveButton.ToSharedRef()
					]
				]
			]
		]
		]
	];
	Refresh();
}

FReply SSpectrePanel::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	const FKey Key = Event.GetKey();
	if (Controller.IsValid() && (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right))
	{
		Controller->CloseMenu();
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(Geometry, Event);
}

void SSpectrePanel::Refresh()
{
	if (!Armoury.IsValid() || !Story.IsValid())
	{
		return;
	}
	Page->ClearChildren();
	Buttons.Reset();
	if (PanelId == TEXT("Workshop")) { ShowWorkshop(); }
	else if (PanelId == TEXT("Companions")) { ShowCompanions(); }
	else if (PanelId == TEXT("Loadout")) { ShowLoadout(); }
	else if (PanelId == TEXT("Paths")) { ShowPaths(); }
	else if (PanelId == TEXT("Teachings")) { ShowTeachings(); }
	else { ShowShop(); }
	if (!Notice.IsEmpty())
	{
		AddParagraph(Notice);
		Notice = FText::GetEmpty();
	}
}

void SSpectrePanel::Update()
{
	Refresh();
	FSlateApplication::Get().SetAllUserFocus(GetInitialFocus(), EFocusCause::SetDirectly);
}

TSharedRef<SWidget> SSpectrePanel::GetInitialFocus()
{
	// The button pressed last, or else the nearest one after it that can still be pressed, or before it.
	for (int32 Index = LastPressed; Index < Buttons.Num(); ++Index)
	{
		if (Buttons[Index]->IsEnabled()) { return Buttons[Index]; }
	}
	for (int32 Index = FMath::Min(LastPressed, Buttons.Num()) - 1; Index >= 0; --Index)
	{
		if (Buttons[Index]->IsEnabled()) { return Buttons[Index]; }
	}
	return LeaveButton.ToSharedRef();
}

// --- Building blocks ---

void SSpectrePanel::SetHeading(const FText& Heading, const FText& Under)
{
	Header->ClearChildren();
	Header->AddSlot().AutoHeight()
	[
		SNew(STextBlock).Font(SpectreStyle::Display(34, 130)).ColorAndOpacity(SpectreStyle::Text).Text(SpectreStyle::Upper(Heading))
	];
	Header->AddSlot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)
	[
		SNew(STextBlock).Font(SpectreStyle::Body(15)).ColorAndOpacity(SpectreStyle::Warm).AutoWrapText(true).Text(Under)
	];
}

void SSpectrePanel::AddParagraph(const FText& Paragraph, bool bMuted)
{
	Page->AddSlot().AutoHeight().Padding(0.f, 8.f)
	[
		SNew(STextBlock).Font(SpectreStyle::Body(14)).AutoWrapText(true).ColorAndOpacity(bMuted ? SpectreStyle::Muted : SpectreStyle::Text).Text(Paragraph)
	];
}

TSharedRef<SWidget> SSpectrePanel::MakeButton(const FText& Label, TFunction<void()> OnClick, bool bEnabled)
{
	const TSharedRef<SButton> Button = SpectreStyle::MakeButton(Label, [this, Index = Buttons.Num(), OnClick = MoveTemp(OnClick)]
	{
		// The page is about to be built again, and this button with it.
		const TFunction<void()> Action = OnClick;
		LastPressed = Index;
		Action();
		return FReply::Handled();
	}, bEnabled, true);
	Buttons.Add(Button);
	return Button;
}

void SSpectrePanel::AddCycle(const FText& Name, const FText& Value, const FText& Description, int32 Count, TFunction<void(int32)> OnStep)
{
	auto Step = [this, OnStep](int32 Direction) { return [this, OnStep, Direction] { OnStep(Direction); Update(); }; };
	Page->AddSlot().AutoHeight().Padding(0.f, 4.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(190.f)[SNew(STextBlock).Font(SpectreStyle::Label(14, 130)).ColorAndOpacity(SpectreStyle::Muted).Text(SpectreStyle::Upper(Name))]
		]
		+ SHorizontalBox::Slot().AutoWidth()[MakeButton(INVTEXT("<"), Step(-1), Count > 1)]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(290.f).HAlign(HAlign_Center)[SNew(STextBlock).Font(SpectreStyle::Bold(16)).ColorAndOpacity(SpectreStyle::Text).Text(Value)]
		]
		+ SHorizontalBox::Slot().AutoWidth()[MakeButton(INVTEXT(">"), Step(1), Count > 1)]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(20.f, 0.f, 0.f, 0.f)
		[
			SNew(STextBlock).Font(SpectreStyle::Body(13)).AutoWrapText(true).ColorAndOpacity(SpectreStyle::Muted).Text(Description)
		]
	];
}

// --- Shop ---

void SSpectrePanel::ShowShop()
{
	const FSpectreStoryState& State = Story->GetState();
	const FSpectreShopData* Shop = Armoury->GetEconomy().FindShop(SubId);
	if (!Shop)
	{
		return;
	}
	const FText Purse = FText::Format(LOCTEXT("Purse", "You have {0} credits."), State.Credits);
	// GDD 7.8: the grant must never look like the player's money.
	SetHeading(Shop->DisplayName, State.NewOrder.Fund > 0
		? FText::Format(LOCTEXT("PurseAndFund", "{0} The New Order's founding fund of {1} is not yours to spend here."), Purse, State.NewOrder.Fund)
		: Purse);

	for (const FSpectreShopOffer& Offer : Armoury->GetOffers(SubId))
	{
		const FSpectreItemData* Item = Armoury->GetEconomy().FindItem(Offer.ItemId);
		if (!Item)
		{
			continue;
		}
		const int32 Owned = State.Items.FindRef(Offer.ItemId);
		const int32 Price = Armoury->GetPrice(SubId, Offer.ItemId);
		const bool bFull = Owned >= Item->MaxCount;
		const FText Label = bFull ? LOCTEXT("Owned", "You have it")
			: State.Credits < Price ? FText::Format(LOCTEXT("TooDear", "{0} credits"), Price)
			: FText::Format(LOCTEXT("Buy", "Buy for {0}"), Price);
		Page->AddSlot().AutoHeight().Padding(0.f, 5.f)
		[
			SNew(SSpectreFrame).Cut(9.f).Ticks(false).Padding(FMargin(20.f, 11.f, 12.f, 11.f)).Fill(SpectreStyle::PanelLight.CopyWithNewOpacity(0.45f)).Edge(SpectreStyle::Line.CopyWithNewOpacity(0.14f))
			[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Font(SpectreStyle::Bold(16)).ColorAndOpacity(SpectreStyle::Text)
					.Text(Item->MaxCount > 1 ? FText::Format(LOCTEXT("ItemCount", "{0} ({1} of {2})"), Item->DisplayName, Owned, Item->MaxCount) : Item->DisplayName)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Font(SpectreStyle::Body(13)).AutoWrapText(true).ColorAndOpacity(SpectreStyle::Muted).Text(Item->Description)
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16.f, 0.f, 0.f, 0.f)
			[
				SNew(SBox).WidthOverride(210.f)
				[
					MakeButton(Label, [this, ItemId = Offer.ItemId]
					{
						Armoury->Buy(SubId, ItemId);
						Update();
					}, Armoury->CanBuy(SubId, Offer.ItemId).bAllowed)
				]
			]
			]
		];
	}
}

// --- Lightsaber workshop ---

void SSpectrePanel::ShowWorkshop()
{
	SetHeading(LOCTEXT("Workshop", "The workbench"), LOCTEXT("WorkshopUnder", "Nothing is yours until you build it."));
	Page->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 16.f)[MakeSaberPreview()];

	const TArray<FSpectreSaberConfiguration> Configurations = Armoury->GetAvailableConfigurations();
	const int32 Shape = Configurations.IndexOfByPredicate([this](const FSpectreSaberConfiguration& Entry) { return Entry.ConfigurationId == Draft.ConfigurationId; });
	if (Configurations.IsValidIndex(Shape))
	{
		AddCycle(LOCTEXT("Configuration", "Shape"), Configurations[Shape].DisplayName, Configurations[Shape].Description, Configurations.Num(), [this, Configurations, Shape](int32 Direction)
		{
			Draft.ConfigurationId = Configurations[(Shape + Direction + Configurations.Num()) % Configurations.Num()].ConfigurationId;
		});
	}

	static const FText SlotNames[] = { LOCTEXT("Hilt", "Hilt"), LOCTEXT("Grip", "Grip"), LOCTEXT("Emitter", "Emitter"), LOCTEXT("Pommel", "Pommel"), LOCTEXT("Material", "Material") };
	for (const ESpectreSaberSlot Slot : TEnumRange<ESpectreSaberSlot>())
	{
		const TArray<FSpectreSaberPart> Parts = Armoury->GetAvailableParts(Slot);
		const int32 Fitted = FMath::Max(Parts.IndexOfByPredicate([&](const FSpectreSaberPart& Part) { return Part.PartId == Draft.Parts.FindRef(Slot); }), 0);
		if (Parts.IsValidIndex(Fitted))
		{
			AddCycle(SlotNames[static_cast<int32>(Slot)], Parts[Fitted].DisplayName, Parts[Fitted].Description, Parts.Num(), [this, Parts, Fitted, Slot](int32 Direction)
			{
				Draft.Parts.Add(Slot, Parts[(Fitted + Direction + Parts.Num()) % Parts.Num()].PartId);
			});
		}
	}

	const TArray<FSpectreBladeColour> Colours = Armoury->GetAvailableColours();
	const int32 Lit = FMath::Max(Colours.IndexOfByPredicate([this](const FSpectreBladeColour& Colour) { return Colour.ColourId == Draft.ColourId; }), 0);
	if (Colours.IsValidIndex(Lit))
	{
		AddCycle(LOCTEXT("Colour", "Crystal"), Colours[Lit].DisplayName, FText::Format(LOCTEXT("ColourCount", "{0} {0}|plural(one=crystal,other=crystals) on the tray. Others answer to what you do."), Colours.Num()), Colours.Num(), [this, Colours, Lit](int32 Direction)
		{
			Draft.ColourId = Colours[(Lit + Direction + Colours.Num()) % Colours.Num()].ColourId;
		});
	}
	AddCycle(LOCTEXT("Length", "Blade length"), FText::Format(LOCTEXT("Centimetres", "{0} cm"), Draft.BladeLength), LOCTEXT("LengthUnder", "Longer reaches further. Shorter comes back sooner."), 2, [this](int32 Direction)
	{
		const FSpectreSaberCatalogue& Catalogue = Armoury->GetSaberCatalogue();
		Draft.BladeLength = FMath::Clamp(Draft.BladeLength + 5 * Direction, Catalogue.MinBladeLength, Catalogue.MaxBladeLength);
	});

	Page->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0.f, 16.f, 0.f, 0.f)
	[
		MakeButton(Story->GetState().Lightsaber.IsBuilt() ? LOCTEXT("Rebuild", "Rebuild your lightsaber") : LOCTEXT("Build", "Build your lightsaber"), [this]
		{
			Notice = Armoury->BuildLightsaber(Draft)
				? LOCTEXT("Built", "It lights the first time. They nearly always do. Nobody ever quite believes it.")
				: LOCTEXT("NotBuilt", "The pieces do not fit together like this.");
			Update();
		})
	];
}

TSharedRef<SWidget> SSpectrePanel::MakeSaberPreview() const
{
	const FSpectreSaberCatalogue& Catalogue = Armoury->GetSaberCatalogue();
	const FSpectreBladeColour* Colour = Catalogue.FindColour(Draft.ColourId);
	const FLinearColor Blade = Colour ? Colour->Colour : FLinearColor::White;
	const FName Material = Draft.Parts.FindRef(ESpectreSaberSlot::Material);
	const FLinearColor Metal = Material == TEXT("Material_Bronze") ? FLinearColor(0.35f, 0.2f, 0.08f) : Material == TEXT("Material_Blackened") ? FLinearColor(0.03f, 0.03f, 0.035f) : FLinearColor(0.4f, 0.42f, 0.45f);
	const float HiltLength = Draft.Parts.FindRef(ESpectreSaberSlot::Hilt) == TEXT("Hilt_Long") ? 190.f : 130.f;
	auto Bar = [](float Width, float Height, const FLinearColor& Tint)
	{
		return SNew(SBox).WidthOverride(Width).HeightOverride(Height)[SNew(SBorder).BorderImage(SpectreStyle::Solid()).BorderBackgroundColor(Tint)];
	};
	const FName Shape = Draft.ConfigurationId;
	const bool bBothEnds = Shape == TEXT("DoubleBladed") || Shape == TEXT("Split");
	const float Length = (bBothEnds || Shape == TEXT("Dual") ? 2.6f : Shape == TEXT("Pike") ? 2.4f : 5.f) * Draft.BladeLength;
	const float Handle = Shape == TEXT("Pike") ? 380.f : HiltLength;
	const TSharedRef<SHorizontalBox> Weapon = SNew(SHorizontalBox);
	auto AddBlade = [&]
	{
		Weapon->AddSlot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBorder).BorderImage(SpectreStyle::Solid()).BorderBackgroundColor(FLinearColor(Blade.R, Blade.G, Blade.B, 0.35f)).Padding(FMargin(6.f))
			[
				Bar(Length, 10.f, FMath::Lerp(Blade, FLinearColor::White, 0.55f))
			]
		];
	};
	if (bBothEnds) { AddBlade(); }
	const int32 Hilts = Shape == TEXT("Dual") ? 2 : 1;
	for (int32 Index = 0; Index < Hilts; ++Index)
	{
		Weapon->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(Index > 0 ? 24.f : 0.f, 0.f, 0.f, 0.f)[Bar(16.f, 30.f, Metal * 0.7f)];
		Weapon->AddSlot().AutoWidth().VAlign(VAlign_Center)[Bar(Handle, 24.f, Metal)];
		Weapon->AddSlot().AutoWidth().VAlign(VAlign_Center)[Bar(18.f, 32.f, Metal * 0.8f)];
		AddBlade();
	}
	return SNew(SBox).HeightOverride(56.f).VAlign(VAlign_Center)[Weapon];
}

// --- Companions ---

void SSpectrePanel::ShowCompanions()
{
	const FSpectreStoryState& State = Story->GetState();
	SetHeading(LOCTEXT("Companions", "Who comes with you"), LOCTEXT("CompanionsUnder", "Two at most. The others wait at the Crossroads, where there is soup."));
	bool bAnyone = false;
	for (const FSpectreCastMember& Member : Story->GetCast().Members)
	{
		if (!State.HasCompanion(Member.CharacterId))
		{
			continue;
		}
		bAnyone = true;
		const bool bActive = State.ActiveParty.Contains(Member.CharacterId);
		const int32 Loyalty = State.Companions.FindRef(Member.CharacterId).Loyalty;
		const bool bWilling = State.Companions.FindRef(Member.CharacterId).bWillingToFollow;
		const FText Feeling = !bWilling ? LOCTEXT("Refuses", "Will not follow you down this path.") : Loyalty >= 10 ? LOCTEXT("Trusts", "Trusts you.") : Loyalty >= 0 ? LOCTEXT("Willing", "Willing, for now.") : LOCTEXT("Doubts", "Has doubts about you.");
		Page->AddSlot().AutoHeight().Padding(0.f, 6.f)
		[
			SNew(SSpectreFrame).Cut(9.f).Ticks(false).Padding(FMargin(20.f, 11.f, 12.f, 11.f)).Fill(SpectreStyle::PanelLight.CopyWithNewOpacity(0.45f)).Edge(SpectreStyle::Line.CopyWithNewOpacity(0.14f))
			[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(SpectreStyle::Bold(17)).ColorAndOpacity(SpectreStyle::Text).Text(Member.DisplayName)]
				+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(SpectreStyle::Body(13)).ColorAndOpacity(SpectreStyle::Muted).Text(Feeling)]
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(250.f)
				[
					MakeButton(bActive ? LOCTEXT("Stay", "Stay here") : LOCTEXT("Come", "Come with me"), [this, bActive, Id = Member.CharacterId]
					{
						TArray<FName> Party = Story->GetState().ActiveParty;
						if (bActive) { Party.Remove(Id); } else { Party.AddUnique(Id); }
						Story->SetActiveParty(Party);
						Update();
					}, bActive || (bWilling && State.ActiveParty.Num() < FSpectreStoryRules::MaxActiveParty))
				]
			]
			]
		];
	}
	if (!bAnyone)
	{
		AddParagraph(LOCTEXT("Nobody", "There is nobody to ask."), true);
	}
}

// --- Paths ---

void SSpectrePanel::ShowPaths()
{
	const FSpectreStoryState& State = Story->GetState();
	SetHeading(LOCTEXT("Paths", "Where you stand"), State.CommittedPath == ESpectrePath::None
		? LOCTEXT("PathsOpen", "You can be known in many places, but you can only stand in one. Choosing it is for good, and you will be asked twice.")
		: LOCTEXT("PathsChosen", "You have chosen."));
	for (const ESpectrePath Path : FSpectreCommitment::GetPaths())
	{
		const FSpectrePathStanding Standing = FSpectreCommitment::GetStanding(State, Path);
		const bool bGone = Standing.Outlook == ESpectrePathOutlook::Closed;
		const FText Mark = bGone ? LOCTEXT("PathClosed", "CLOSED") : Standing.Outlook == ESpectrePathOutlook::Open ? LOCTEXT("PathOpen", "OPEN")
			: Standing.Outlook == ESpectrePathOutlook::Committed ? LOCTEXT("PathYours", "YOURS") : LOCTEXT("PathNotYet", "NOT YET");
		Page->AddSlot().AutoHeight().Padding(0.f, 9.f)
		[
			SNew(SSpectreFrame).Cut(9.f).Ticks(false).Padding(FMargin(20.f, 11.f, 12.f, 11.f)).Fill(SpectreStyle::PanelLight.CopyWithNewOpacity(0.45f)).Edge(SpectreStyle::Line.CopyWithNewOpacity(0.14f))
			[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(150.f)[SNew(STextBlock).Font(SpectreStyle::Label(14, 160)).ColorAndOpacity(bGone ? SpectreStyle::Muted : SpectreStyle::Accent).Text(Mark)]
			]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(SpectreStyle::Bold(17)).ColorAndOpacity(bGone ? SpectreStyle::Muted : SpectreStyle::Text).Text(FSpectreCommitment::GetName(Path))]
				+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(SpectreStyle::Body(14)).AutoWrapText(true).ColorAndOpacity(SpectreStyle::Muted).Text(Standing.Reason)]
			]
			]
		];
	}
}

// --- Loadout ---

void SSpectrePanel::AddSection(const FText& Name)
{
	Page->AddSlot().AutoHeight().Padding(0.f, 16.f, 0.f, 4.f)
	[
		SpectreStyle::Rule(SpectreStyle::Upper(Name))
	];
}

void SSpectrePanel::AddEntry(const FText& Name, const FText& Description, const FText& Label, TFunction<void()> OnClick, bool bEnabled)
{
	Page->AddSlot().AutoHeight().Padding(0.f, 4.f)
	[
		SNew(SSpectreFrame).Cut(9.f).Ticks(false).Padding(FMargin(20.f, 11.f, 12.f, 11.f)).Fill(SpectreStyle::PanelLight.CopyWithNewOpacity(0.45f)).Edge(SpectreStyle::Line.CopyWithNewOpacity(0.14f))
		[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(SpectreStyle::Bold(16)).ColorAndOpacity(SpectreStyle::Text).Text(Name)]
			+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(SpectreStyle::Body(13)).AutoWrapText(true).ColorAndOpacity(SpectreStyle::Muted).Text(Description)]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16.f, 0.f, 0.f, 0.f)
		[
			SNew(SBox).WidthOverride(290.f)[MakeButton(Label, MoveTemp(OnClick), bEnabled)]
		]
		]
	];
}

void SSpectrePanel::ShowLoadout()
{
	const FSpectreStoryState& State = Story->GetState();
	const FSpectreEconomyData& Economy = Armoury->GetEconomy();
	SetHeading(LOCTEXT("Loadout", "What you carry"), LOCTEXT("LoadoutUnder", "X changes weapon. G uses the quick item, B picks the next one."));

	const FSpectreItemData* Chosen = Armoury->GetBlaster();
	const FSpectreItemData* Quick = Armoury->GetQuickItem();
	const FSpectreSaberConfiguration* Shape = Armoury->GetSaberCatalogue().FindConfiguration(Armoury->GetLightsaber().ConfigurationId);
	if (State.Lightsaber.IsBuilt() && Shape)
	{
		AddSection(LOCTEXT("LightsaberSection", "LIGHTSABER"));
		AddParagraph(FText::Format(LOCTEXT("SaberLine", "{0}. {1}"), Shape->DisplayName, Shape->Description), true);
	}
	bool bBlasters = false;
	for (const FSpectreItemData& Item : Economy.Items)
	{
		if (!Item.IsBlaster() || State.Items.FindRef(Item.ItemId) < 1) { continue; }
		if (!bBlasters) { AddSection(LOCTEXT("BlasterSection", "BLASTER")); }
		bBlasters = true;
		AddEntry(Item.DisplayName, Item.Description, Chosen == &Item ? LOCTEXT("Holstered", "At your side") : LOCTEXT("Take", "Take this one"), [this, Id = Item.ItemId] { Armoury->ChooseBlaster(Id); Update(); }, Chosen != &Item);
	}
	const TArray<const FSpectreItemData*> Worn = FSpectreArmouryRules::GetWorn(Economy, State);
	if (!Worn.IsEmpty()) { AddSection(LOCTEXT("ArmourSection", "ARMOUR")); }
	for (const FSpectreItemData* Piece : Worn)
	{
		AddParagraph(FText::Format(LOCTEXT("ArmourLine", "{0}: stops {1} of every hit, {2} more health"), Piece->DisplayName, FText::AsPercent(Piece->Defence), FMath::RoundToInt(Piece->Health)), true);
	}
	bool bItems = false;
	for (const FSpectreItemData& Item : Economy.Items)
	{
		const int32 Count = State.Items.FindRef(Item.ItemId);
		if (!Item.IsUsable() || Count < 1) { continue; }
		if (!bItems) { AddSection(LOCTEXT("ItemSection", "QUICK ITEM")); }
		bItems = true;
		AddEntry(FText::Format(LOCTEXT("ItemCount", "{0} ({1} of {2})"), Item.DisplayName, Count, Item.MaxCount), Item.Description, Quick == &Item ? LOCTEXT("Ready", "Ready to use") : LOCTEXT("Pick", "Keep it ready"), [this, Id = Item.ItemId] { Armoury->ChooseQuickItem(Id); Update(); }, Quick != &Item);
	}
	if (!bBlasters && !bItems && Worn.IsEmpty())
	{
		AddParagraph(LOCTEXT("EmptyPockets", "Two pockets and nothing in either. The Crossroads has shops."), true);
	}
}

// --- Teachings ---

void SSpectrePanel::ShowTeachings()
{
	const FSpectreStoryState& State = Story->GetState();
	const FSpectreEconomyData& Economy = Armoury->GetEconomy();
	const int32 Left = Armoury->GetLessonsLeft();
	SetHeading(LOCTEXT("Teachings", "What you have been taught"), Left > 0
		? FText::Format(LOCTEXT("LessonsLeft", "There is time for {0} more {0}|plural(one=lesson,other=lessons)."), Left)
		: LOCTEXT("NoLessonsLeft", "There is no lesson left for now."));
	FString Section;
	bool bAny = false;
	for (const FSpectreTeaching& Teaching : Economy.Teachings)
	{
		if (!Teaching.Paths.Contains(State.CommittedPath)) { continue; }
		bAny = true;
		if (Teaching.Branch.ToString() != Section)
		{
			Section = Teaching.Branch.ToString();
			AddSection(Teaching.Branch);
		}
		const bool bKnown = State.Teachings.Contains(Teaching.TeachingId);
		const bool bReady = Armoury->CanLearn(Teaching.TeachingId).bAllowed;
		const FSpectreTeaching* First = Economy.FindTeaching(Teaching.After);
		const bool bLaterOn = First && !State.Teachings.Contains(First->TeachingId);
		const FText Label = bKnown ? LOCTEXT("Known", "You know this") : bReady ? LOCTEXT("Learn", "Learn it") : LOCTEXT("LearnLater", "Not yet");
		// What is missing stands with the description, because a button is too narrow for it.
		const FText Missing = bKnown || bReady ? FText::GetEmpty()
			: bLaterOn ? FText::Format(LOCTEXT("First", "First: {0}"), First->DisplayName)
			: Teaching.Needs;
		const FText Description = Missing.IsEmpty() ? Teaching.Description : FText::Format(LOCTEXT("Missing", "{0} ({1})"), Teaching.Description, Missing);
		AddEntry(Teaching.DisplayName, Description, Label, [this, Id = Teaching.TeachingId] { Armoury->Learn(Id); Update(); }, bReady);
	}
	if (!bAny)
	{
		AddParagraph(State.CommittedPath == ESpectrePath::BountyHunter ? LOCTEXT("Nobody", "Nobody teaches you anything. What you need, you buy.") : LOCTEXT("NotYet", "Teachers come with a path, and you haven't chosen one."), true);
	}
}

#undef LOCTEXT_NAMESPACE
