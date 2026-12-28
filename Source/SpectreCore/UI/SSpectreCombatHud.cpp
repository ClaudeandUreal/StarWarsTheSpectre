// Star Wars: The Spectre - health, guard, Force and what the opponents are up to.

#include "UI/SSpectreCombatHud.h"
#include "AI/SpectreEnemyController.h"
#include "Armoury/SpectreArmourySubsystem.h"
#include "Combat/SpectreCombatComponent.h"
#include "Combat/SpectreCombatSubsystem.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Character.h"
#include "Player/SpectreCharacter.h"
#include "Player/SpectreGameMode.h"
#include "Player/SpectrePlayerController.h"
#include "Player/SpectreTargetingComponent.h"
#include "Rendering/DrawElements.h"
#include "Story/SpectreStorySubsystem.h"
#include "UI/SpectreStyle.h"
#include "World/SpectreWarActors.h"

#define LOCTEXT_NAMESPACE "SpectreCombatHud"

namespace
{
	const FLinearColor HealthColour(0.62f, 0.09f, 0.07f);
	const FLinearColor GuardColour(0.75f, 0.78f, 0.82f);
	const FLinearColor FocusColour(0.2f, 0.5f, 1.f);
	const FLinearColor PostureColour(0.95f, 0.62f, 0.12f);
	const FLinearColor WarnNormal(0.95f, 0.95f, 0.95f);
	const FLinearColor WarnHeavy(1.f, 0.5f, 0.06f);
	const FLinearColor WarnUnblockable(1.f, 0.07f, 0.05f);
	constexpr float ShowRange = 2600.f;
}

/** Drawing in the widget's own units, whatever the resolution. */
struct SSpectreCombatHud::FCanvas
{
	const FGeometry& Geometry;
	FSlateWindowElementList& Out;
	int32 Layer;
	FVector2f Size;
	/** Viewport pixels to widget units. */
	FVector2f PixelScale;
	const APlayerController& Viewer;

	void Box(const FVector2f& At, const FVector2f& BoxSize, const FLinearColor& Colour) const
	{
		FSlateDrawElement::MakeBox(Out, Layer, Geometry.ToPaintGeometry(BoxSize, FSlateLayoutTransform(At)), SpectreStyle::Solid(), ESlateDrawEffect::None, Colour);
	}

	void Bar(const FVector2f& At, const FVector2f& BarSize, float Fraction, const FLinearColor& Colour) const
	{
		Box(At - FVector2f(2.f, 2.f), BarSize + FVector2f(4.f, 4.f), FLinearColor(0.f, 0.f, 0.f, 0.6f));
		Box(At, FVector2f(BarSize.X * FMath::Clamp(Fraction, 0.f, 1.f), BarSize.Y), Colour);
	}

	void Lines(const TArray<FVector2f>& Points, const FLinearColor& Colour, float Thickness) const
	{
		// A dark edge keeps it readable against a bright background.
		FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, FLinearColor(0.f, 0.f, 0.f, 0.55f * Colour.A), true, Thickness + 2.5f);
		FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Colour, true, Thickness);
	}

	void Polygon(const FVector2f& Centre, float Radius, int32 Corners, float Turn, const FLinearColor& Colour, float Thickness) const
	{
		TArray<FVector2f> Points;
		for (int32 Index = 0; Index <= Corners; ++Index)
		{
			const float Angle = Turn + UE_TWO_PI * Index / Corners;
			Points.Add(Centre + FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius);
		}
		Lines(Points, Colour, Thickness);
	}

	/** Alignment is 0 for left, 0.5 for centred, 1 for right. */
	void Text(const FVector2f& At, const FText& Line, const FSlateFontInfo& Font, const FLinearColor& Colour, float Alignment = 0.f) const
	{
		const FVector2f TextSize(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Line, Font));
		const FVector2f From = At - FVector2f(TextSize.X * Alignment, 0.f);
		FSlateDrawElement::MakeText(Out, Layer, Geometry.ToPaintGeometry(TextSize, FSlateLayoutTransform(From + FVector2f(1.f, 1.f))), Line, Font, ESlateDrawEffect::None, FLinearColor(0.f, 0.f, 0.f, 0.8f * Colour.A));
		FSlateDrawElement::MakeText(Out, Layer, Geometry.ToPaintGeometry(TextSize, FSlateLayoutTransform(From)), Line, Font, ESlateDrawEffect::None, Colour);
	}

	bool Project(const FVector& World, FVector2f& OutAt) const
	{
		FVector2D Pixels;
		if (!Viewer.ProjectWorldLocationToScreen(World, Pixels, true))
		{
			return false;
		}
		OutAt = FVector2f(Pixels) * PixelScale;
		return OutAt.X > -60.f && OutAt.Y > -60.f && OutAt.X < Size.X + 60.f && OutAt.Y < Size.Y + 60.f;
	}
};

void SSpectreCombatHud::Construct(const FArguments& Args, ASpectrePlayerController* InController)
{
	Controller = InController;
	SetVisibility(EVisibility::HitTestInvisible);
	ForceVolatile(true);
}

int32 SSpectreCombatHud::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	const ASpectreCharacter* Hero = Controller.IsValid() ? Cast<ASpectreCharacter>(Controller->GetPawn()) : nullptr;
	const USpectreCombatComponent* Combat = Hero ? Hero->GetCombat() : nullptr;
	if (!Combat || !Combat->IsReady() || Controller->GetControlMode() != ESpectreControlMode::Exploration)
	{
		return Layer;
	}
	int32 Width = 0;
	int32 Height = 0;
	Controller->GetViewportSize(Width, Height);
	const FVector2f Size(Geometry.GetLocalSize());
	FCanvas Canvas{ Geometry, Out, Layer + 1, Size, FVector2f(Size.X / FMath::Max(Width, 1), Size.Y / FMath::Max(Height, 1)), *Controller };

	if (const ASpectreSkyGun* Gun = Cast<ASpectreSkyGun>(Hero->GetOccupation()))
	{
		PaintGun(Canvas, *Gun);
		return Layer + 2;
	}
	const FSpectreCombatState& State = Combat->GetState();
	const USpectreCombatSubsystem* Fights = USpectreCombatSubsystem::Get(Hero);
	if (Fights)
	{
		for (const USpectreCombatComponent* Other : Fights->GetFighters())
		{
			if (Other->IsReady() && Other->IsAlive() && Combat->IsHostileTo(*Other)) { PaintOpponent(Canvas, *Hero, *Other); }
		}
	}
	if (State.bArmed || Combat->GetHealthFraction() < 1.f) { PaintPlayer(Canvas, *Hero); }

	const ASpectreGameMode* GameMode = Hero->GetWorld()->GetAuthGameMode<ASpectreGameMode>();
	if ((GameMode && GameMode->bShowsControls) || (Fights && Fights->bExplainControls)) { PaintControls(Canvas, Combat->GetFighter().Data->Weapon == ESpectreWeapon::Lightsaber); }

	if (!Combat->IsAlive())
	{
		Canvas.Text(FVector2f(Size.X * 0.5f, Size.Y * 0.4f), LOCTEXT("Defeated", "DEFEATED"), SpectreStyle::Bold(44), FLinearColor(0.85f, 0.16f, 0.12f), 0.5f);
	}
	return Layer + 2;
}

void SSpectreCombatHud::PaintGun(FCanvas& Canvas, const ASpectreSkyGun& Gun) const
{
	const FVector2f Centre = Canvas.Size * 0.5f;
	const FLinearColor Sight = Gun.IsJammed() ? WarnUnblockable : WarnNormal;
	Canvas.Polygon(Centre, 26.f, 32, 0.f, Sight, 2.f);
	Canvas.Lines({ Centre - FVector2f(44.f, 0.f), Centre - FVector2f(14.f, 0.f) }, Sight, 2.f);
	Canvas.Lines({ Centre + FVector2f(14.f, 0.f), Centre + FVector2f(44.f, 0.f) }, Sight, 2.f);
	Canvas.Lines({ Centre + FVector2f(0.f, 14.f), Centre + FVector2f(0.f, 44.f) }, Sight, 2.f);

	for (const ASpectreSkyGun::FBomber& Bomber : Gun.GetBombers())
	{
		FVector2f At;
		FVector2f Ahead;
		if (Bomber.bDropped || !Canvas.Project(Bomber.GetLocation(), At)) { continue; }
		// Closer than two seconds is urgent.
		const FLinearColor Colour = Bomber.Way > 0.72f ? WarnUnblockable : WarnHeavy;
		Canvas.Polygon(At, 24.f, 4, UE_HALF_PI * 0.5f, Colour, 2.f);
		if (Canvas.Project(Gun.GetLead(Bomber), Ahead)) { Canvas.Polygon(Ahead, 7.f, 12, 0.f, Colour, 2.5f); }
	}

	const FVector2f At(Centre.X - 150.f, Canvas.Size.Y - 96.f);
	const FSlateFontInfo Small = SpectreStyle::Bold(11);
	Canvas.Text(At + FVector2f(-12.f, -5.f), LOCTEXT("GunHeat", "HEAT"), Small, WarnNormal, 1.f);
	Canvas.Bar(At, FVector2f(300.f, 9.f), Gun.GetHeat(), Gun.IsJammed() ? WarnUnblockable : FMath::Lerp(FocusColour, WarnHeavy, Gun.GetHeat()));
	Canvas.Text(At + FVector2f(-12.f, 19.f), LOCTEXT("GunShield", "SHIELD"), Small, WarnNormal, 1.f);
	Canvas.Bar(At + FVector2f(0.f, 24.f), FVector2f(300.f, 9.f), Gun.GetShield(), GuardColour);
	Canvas.Text(FVector2f(Centre.X, At.Y - 34.f), FText::Format(LOCTEXT("GunLeft", "Bombers left: {0}"), Gun.GetLeft()), SpectreStyle::Bold(15), WarnNormal, 0.5f);
}

void SSpectreCombatHud::PaintPlayer(FCanvas& Canvas, const ASpectreCharacter& Hero) const
{
	const USpectreCombatComponent& Combat = *Hero.GetCombat();
	const FSpectreCombatState& State = Combat.GetState();
	const FSpectreAttributes& Attributes = Combat.GetFighter().Attributes();
	const float Now = Hero.GetWorld()->GetTimeSeconds();
	const FVector2f At(44.f, Canvas.Size.Y - 118.f);
	const FSlateFontInfo Small = SpectreStyle::Bold(10);

	auto Row = [&](float Y, const FText& Name, float Value, float Max, float Thickness, FLinearColor Colour, bool bAlarm)
	{
		// Low values blink; the number says the rest.
		if (bAlarm && FMath::Frac(Now * 2.2f) < 0.4f) { Colour = FMath::Lerp(Colour, FLinearColor::White, 0.5f); }
		Canvas.Bar(At + FVector2f(64.f, Y), FVector2f(270.f, Thickness), Value / FMath::Max(Max, 1.f), Colour);
		Canvas.Text(At + FVector2f(0.f, Y + Thickness * 0.5f - 8.f), Name, Small, SpectreStyle::Text);
		Canvas.Text(At + FVector2f(344.f, Y + Thickness * 0.5f - 8.f), FText::AsNumber(FMath::CeilToInt(Value)), Small, SpectreStyle::Text);
	};
	Row(0.f, LOCTEXT("Health", "HEALTH"), State.Health, Attributes.MaxHealth, 15.f, HealthColour, State.Health < Attributes.MaxHealth * 0.3f);
	Row(25.f, LOCTEXT("Guard", "GUARD"), State.Guard, Attributes.MaxGuard, 9.f, GuardColour, State.Guard < Attributes.MaxGuard * 0.3f);
	Row(43.f, State.Boost > 0.f ? LOCTEXT("FocusBoosted", "FOCUS+") : LOCTEXT("Focus", "FOCUS"), State.Focus, Attributes.MaxFocus, 9.f, FocusColour, false);
	PaintGear(Canvas, Hero, At);

	float X = At.X + 64.f;
	const FText Keys[] = { LOCTEXT("PushKey", "Q"), LOCTEXT("PullKey", "R") };
	int32 Index = 0;
	for (const FSpectreAbilityData* Ability : Combat.GetFighter().Abilities)
	{
		const float Cooldown = State.Cooldowns.FindRef(Ability->AbilityId);
		const bool bReady = Cooldown <= 0.f && State.Focus >= Ability->FocusCost;
		const bool bRefused = Hero.GetRefusedAbility() == Ability->AbilityId && Now - Hero.GetRefusedTime() < 0.4f;
		const FVector2f Slot(X, At.Y + 62.f);
		Canvas.Box(Slot, FVector2f(130.f, 24.f), bRefused ? FLinearColor(0.4f, 0.05f, 0.04f, 0.9f) : FLinearColor(0.01f, 0.014f, 0.02f, 0.7f));
		if (Cooldown > 0.f) { Canvas.Box(Slot, FVector2f(130.f * FMath::Clamp(Cooldown / FMath::Max(Ability->Cooldown, 0.01f), 0.f, 1.f), 24.f), FLinearColor(0.2f, 0.5f, 1.f, 0.25f)); }
		const FText Name = Keys[FMath::Min(Index, 1)].IsEmpty() ? Ability->DisplayName : FText::Format(LOCTEXT("AbilityLine", "{0}  {1}"), Keys[FMath::Min(Index, 1)], Ability->DisplayName);
		Canvas.Text(Slot + FVector2f(8.f, 4.f), Name, Small, bReady ? SpectreStyle::Text : SpectreStyle::Muted);
		X += 140.f;
		++Index;
	}
}

void SSpectreCombatHud::PaintGear(FCanvas& Canvas, const ASpectreCharacter& Hero, const FVector2f& At) const
{
	const USpectreArmourySubsystem* Armoury = Hero.GetGameInstance() ? Hero.GetGameInstance()->GetSubsystem<USpectreArmourySubsystem>() : nullptr;
	const USpectreStorySubsystem* Story = Hero.GetGameInstance() ? Hero.GetGameInstance()->GetSubsystem<USpectreStorySubsystem>() : nullptr;
	if (!Armoury || !Story)
	{
		return;
	}
	const FSpectreCombatState& State = Hero.GetCombat()->GetState();
	const FSlateFontInfo Small = SpectreStyle::Bold(10);
	float Y = At.Y - 34.f;
	if (const FSpectreItemData* Item = Armoury->GetQuickItem())
	{
		Canvas.Text(FVector2f(At.X, Y), FText::Format(LOCTEXT("QuickItem", "G  {0} x{1}"), Item->DisplayName, Story->GetState().Items.FindRef(Item->ItemId)), SpectreStyle::Body(11), SpectreStyle::Text);
		Y -= 24.f;
	}
	if (!Hero.IsShooting())
	{
		return;
	}
	// How hot it is, and whether it still works: a word as well as a colour.
	const FSpectreItemData* Blaster = Armoury->GetBlaster();
	const float Limit = Hero.GetCombat()->GetFighter().Tuning->HeatLimit;
	const FLinearColor Hot = State.bOverheated ? FLinearColor(1.f, 0.1f, 0.05f) : FMath::Lerp(FLinearColor(0.9f, 0.75f, 0.3f), FLinearColor(1.f, 0.3f, 0.05f), State.Heat / Limit);
	Canvas.Bar(FVector2f(At.X + 64.f, Y), FVector2f(270.f, 9.f), State.Heat / Limit, Hot);
	Canvas.Text(FVector2f(At.X, Y - 4.f), LOCTEXT("Heat", "HEAT"), Small, SpectreStyle::Text);
	Canvas.Text(FVector2f(At.X + 64.f, Y - 24.f), State.bOverheated ? LOCTEXT("Overheated", "OVERHEATED: WAIT") : Blaster ? Blaster->DisplayName : FText::GetEmpty(), Small, State.bOverheated ? Hot : SpectreStyle::Text);
	// Where it points.
	const FVector2f Centre = Canvas.Size * 0.5f;
	Canvas.Polygon(Centre, 7.f, 20, 0.f, SpectreStyle::Text.CopyWithNewOpacity(0.8f), 1.5f);
}

void SSpectreCombatHud::PaintOpponent(FCanvas& Canvas, const ASpectreCharacter& Hero, const USpectreCombatComponent& Opponent) const
{
	const ACharacter* Body = Opponent.GetCharacter();
	const float Distance = FVector::Dist(Body->GetActorLocation(), Hero.GetActorLocation());
	const ASpectreEnemyController* Mind = Cast<ASpectreEnemyController>(Body->GetController());
	const bool bLocked = Hero.GetTargeting()->GetLocked() == &Opponent;
	if (Distance > ShowRange || (Mind && !Mind->IsEngaged() && !bLocked && Opponent.GetHealthFraction() >= 1.f))
	{
		return;
	}
	const FSpectreCombatState& State = Opponent.GetState();
	const FSpectreFighter& Fighter = Opponent.GetFighter();
	const float Scale = Fighter.Data->GetScale();
	FVector2f Chest = FVector2f::ZeroVector;
	FVector2f Head = FVector2f::ZeroVector;
	const bool bAhead = Canvas.Project(Opponent.GetChestLocation(), Chest) && Canvas.Project(Body->GetActorLocation() + FVector(0.f, 0.f, 118.f * Scale), Head);
	// Blows meant for an ally are the ally's to answer.
	const bool bMeansPlayer = Opponent.GetTarget() == Hero.GetCombat();
	const bool bInView = bAhead && Head.X > 40.f && Head.X < Canvas.Size.X - 40.f && Head.Y > 70.f && Head.Y < Canvas.Size.Y;
	if (bMeansPlayer && !bInView)
	{
		// A blow from outside the picture is announced at the edge it comes from.
		FVector Eye;
		FRotator View;
		Controller->GetPlayerViewPoint(Eye, View);
		const bool bRight = View.UnrotateVector(Body->GetActorLocation() - Eye).Y > 0.0;
		PaintWarning(Canvas, FVector2f(bRight ? Canvas.Size.X - 210.f : 70.f, Canvas.Size.Y * 0.45f), Opponent);
	}
	if (!bAhead)
	{
		return;
	}
	const float Fade = FMath::Clamp((ShowRange - Distance) / 600.f, 0.25f, 1.f);
	const float Width = (Fighter.Data->bElite ? 170.f : 92.f) * FMath::GetMappedRangeValueClamped(FVector2f(400.f, 2200.f), FVector2f(1.f, 0.6f), Distance);
	const FVector2f BarAt = Head - FVector2f(Width * 0.5f, 6.f);
	Canvas.Bar(BarAt, FVector2f(Width, 7.f), Opponent.GetHealthFraction(), HealthColour.CopyWithNewOpacity(Fade));
	Canvas.Bar(BarAt + FVector2f(0.f, 11.f), FVector2f(Width, 3.f), State.Posture / FMath::Max(Fighter.Attributes().MaxPosture, 1.f), PostureColour.CopyWithNewOpacity(Fade));
	if (Fighter.Data->bElite || bLocked)
	{
		Canvas.Text(BarAt + FVector2f(Width * 0.5f, -20.f), Fighter.Data->DisplayName, SpectreStyle::Bold(11), SpectreStyle::Text, 0.5f);
	}

	const float Size = FMath::Clamp(9000.f / FMath::Max(Distance, 100.f), 12.f, 34.f) * Scale;
	if (State.Action == ESpectreCombatAction::Broken)
	{
		if (Hero.GetCombat()->FindFinisherTarget() == &Opponent)
		{
			Canvas.Polygon(Chest, Size * (1.f + 0.12f * FMath::Sin(Hero.GetWorld()->GetTimeSeconds() * 9.f)), 4, 0.f, PostureColour, 3.f);
			Canvas.Text(Chest + FVector2f(0.f, Size + 8.f), LOCTEXT("Finish", "LEFT CLICK / RB: FINISH"), SpectreStyle::Bold(13), PostureColour, 0.5f);
		}
		else
		{
			Canvas.Text(BarAt + FVector2f(Width * 0.5f, 18.f), LOCTEXT("Exposed", "EXPOSED"), SpectreStyle::Bold(11), PostureColour, 0.5f);
		}
	}
	else if (bLocked)
	{
		// Four corners around the target.
		for (int32 Corner = 0; Corner < 4; ++Corner)
		{
			const FVector2f Side(Corner & 1 ? 1.f : -1.f, Corner & 2 ? 1.f : -1.f);
			const FVector2f At = Chest + Side * Size;
			Canvas.Lines({ At - FVector2f(Side.X * Size * 0.45f, 0.f), At, At - FVector2f(0.f, Side.Y * Size * 0.45f) }, SpectreStyle::Accent, 2.f);
		}
	}
	if (bMeansPlayer && bInView) { PaintWarning(Canvas, BarAt + FVector2f(Width * 0.5f, -42.f), Opponent); }
}

void SSpectreCombatHud::PaintWarning(FCanvas& Canvas, const FVector2f& Centre, const USpectreCombatComponent& Opponent) const
{
	const FSpectreCombatState& State = Opponent.GetState();
	const FSpectreMove* Move = State.Action == ESpectreCombatAction::Attacking ? FSpectreCombatRules::GetMove(State, Opponent.GetFighter()) : nullptr;
	const float Phase = FSpectreCombatRules::GetPhase(State, Opponent.GetFighter());
	if (!Move || !Move->IsAttack() || Phase >= 1.2f)
	{
		return;
	}
	// The outline closes in on the solid shape and meets it when the strike comes: that is when to parry.
	const float Closing = 1.f + 1.3f * FMath::Clamp(1.f - Phase, 0.f, 1.f);
	constexpr float Radius = 11.f;
	switch (Move->Kind)
	{
	case ESpectreStrikeKind::Normal:
		Canvas.Polygon(Centre, Radius * 0.7f, 20, 0.f, WarnNormal, 2.f);
		Canvas.Polygon(Centre, Radius * 0.7f * Closing, 20, 0.f, WarnNormal.CopyWithNewOpacity(0.7f), 1.5f);
		break;
	case ESpectreStrikeKind::GuardBreaker:
		Canvas.Polygon(Centre, Radius, 3, -UE_HALF_PI, WarnHeavy, 3.f);
		Canvas.Polygon(Centre, Radius * Closing, 3, -UE_HALF_PI, WarnHeavy.CopyWithNewOpacity(0.7f), 2.f);
		Canvas.Text(Centre + FVector2f(28.f, -9.f), LOCTEXT("Heavy", "PARRY OR DODGE"), SpectreStyle::Bold(11), WarnHeavy);
		break;
	case ESpectreStrikeKind::Unblockable:
		Canvas.Lines({ Centre + FVector2f(-Radius, -Radius), Centre + FVector2f(Radius, Radius) }, WarnUnblockable, 4.f);
		Canvas.Lines({ Centre + FVector2f(Radius, -Radius), Centre + FVector2f(-Radius, Radius) }, WarnUnblockable, 4.f);
		Canvas.Polygon(Centre, Radius * 1.3f * Closing, 4, UE_HALF_PI * 0.5f, WarnUnblockable.CopyWithNewOpacity(0.7f), 2.f);
		Canvas.Text(Centre + FVector2f(28.f, -9.f), LOCTEXT("Unblockable", "DODGE"), SpectreStyle::Bold(11), WarnUnblockable);
		break;
	}
}

void SSpectreCombatHud::PaintControls(FCanvas& Canvas, bool bSaber) const
{
	const FText Lines[] = {
		LOCTEXT("ControlsAttack", "Left click  attack        F  heavy, beats down a guard"),
		LOCTEXT("ControlsGuard", "Right click  hold to block, press just before a strike to parry"),
		LOCTEXT("ControlsDodge", "C  dodge        Q / R  Force Push / Pull"),
		LOCTEXT("ControlsGear", "X  change weapon        G  use item, B  next item        I  equipment"),
		bSaber ? LOCTEXT("ControlsLock", "Tab  lock on, mouse wheel switches        T  lightsaber") : LOCTEXT("ControlsLockUnarmed", "Tab  lock on, mouse wheel switches        T  raise your hands") };
	FVector2f At(Canvas.Size.X - 40.f, Canvas.Size.Y - 139.f);
	for (const FText& Line : Lines)
	{
		Canvas.Text(At, Line, SpectreStyle::Body(11), SpectreStyle::Text.CopyWithNewOpacity(0.75f), 1.f);
		At.Y += 21.f;
	}
}

#undef LOCTEXT_NAMESPACE
