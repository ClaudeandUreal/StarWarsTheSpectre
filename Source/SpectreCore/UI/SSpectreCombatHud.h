// Star Wars: The Spectre - health, guard, Force and what the opponents are up to.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

class ASpectreCharacter;
class ASpectrePlayerController;
class USpectreCombatComponent;

/**
 * Painted directly, because most of it follows fighters around the screen. Everything that matters differs in shape or text
 * as well as in colour (GDD 18).
 */
class SSpectreCombatHud : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SSpectreCombatHud) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, ASpectrePlayerController* InController);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(100.0, 100.0); }

private:
	struct FCanvas;
	void PaintPlayer(FCanvas& Canvas, const ASpectreCharacter& Hero) const;
	/** Blaster, its heat and the quick item. */
	void PaintGear(FCanvas& Canvas, const ASpectreCharacter& Hero, const FVector2f& At) const;
	void PaintOpponent(FCanvas& Canvas, const ASpectreCharacter& Hero, const USpectreCombatComponent& Opponent) const;
	void PaintWarning(FCanvas& Canvas, const FVector2f& Centre, const USpectreCombatComponent& Opponent) const;
	/** What the gunner sees: sight, heat, shield and where to shoot. */
	void PaintGun(FCanvas& Canvas, const class ASpectreSkyGun& Gun) const;
	void PaintControls(FCanvas& Canvas, bool bSaber) const;

	TWeakObjectPtr<ASpectrePlayerController> Controller;
};
