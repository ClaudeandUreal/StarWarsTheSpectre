// Star Wars: The Spectre - the look of the interface: colours, lettering, and the angled glass everything is drawn on.

#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"

class FSlateWindowElementList;
class SHorizontalBox;
class SVerticalBox;

namespace SpectreStyle
{
	/** Dark glass, lighter at the top. */
	inline const FLinearColor Panel(0.006f, 0.011f, 0.019f, 0.9f);
	inline const FLinearColor PanelLight(0.022f, 0.042f, 0.066f, 0.86f);
	inline const FLinearColor Line(0.3f, 0.55f, 0.78f, 0.34f);
	inline const FLinearColor Text(0.87f, 0.91f, 0.95f);
	inline const FLinearColor Muted(0.42f, 0.51f, 0.6f);
	/** The starting lightsaber's blue. */
	inline const FLinearColor Accent(0.2f, 0.62f, 1.f);
	/** Old bronze, for names and for what has been earned. */
	inline const FLinearColor Warm(0.95f, 0.64f, 0.3f);
	inline const FLinearColor Alarm(1.f, 0.16f, 0.08f);

	/** Something to read. */
	FSlateFontInfo Body(int32 Size = 14);
	FSlateFontInfo Bold(int32 Size = 14);
	/** Narrow capitals with air between them, for labels. Give it upper case. */
	FSlateFontInfo Label(int32 Size = 12, int32 Spacing = 160);
	/** Thin and wide, for the names of places and pages. */
	FSlateFontInfo Display(int32 Size = 30, int32 Spacing = 120);

	const FSlateBrush* Solid();

	/** A filled shape without holes. Colours are given for the top and the bottom of it. */
	void PaintShape(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const TArray<FVector2f>& Points, const FLinearColor& Top, const FLinearColor& Bottom);

	/** The outline of a panel with its upper left and lower right corners cut off. */
	TArray<FVector2f> CutCorners(const FVector2f& At, const FVector2f& Size, float Cut);

	/** The whole panel. Uses three layers. */
	void PaintFrame(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& At, const FVector2f& Size, const FLinearColor& Fill, const FLinearColor& Edge, float Cut, bool bTicks);

	/** A key or button to press, drawn as one. */
	TSharedRef<SWidget> Key(const FText& Name, int32 Size = 12);

	/** A label in capitals between two lines. */
	TSharedRef<SWidget> Rule(const FText& Name, const FLinearColor& Colour = Accent);

	/** What stands on a button. The button itself has to be made without a face of its own: see MakeButton. */
	TSharedRef<class SButton> MakeButton(TSharedRef<SWidget> Content, TFunction<FReply()> OnClicked, TAttribute<bool> IsEnabled = true, TAttribute<bool> IsChosen = false, bool bFocusable = true);

	/** For buttons with one line of text. */
	TSharedRef<class SButton> MakeButton(const FText& Label, TFunction<FReply()> OnClicked, TAttribute<bool> IsEnabled = true, bool bCentred = false);

	FText Upper(const FText& Words);
}

/** A panel of dark glass with cut corners, thin edges and a few marks. */
class SSpectreFrame : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SSpectreFrame) : _Fill(SpectreStyle::Panel), _Edge(SpectreStyle::Line), _Cut(16.f), _Ticks(true), _Bar(0.f), _BarColour(SpectreStyle::Accent), _Padding(FMargin(24.f, 18.f)) {}
		SLATE_ATTRIBUTE(FLinearColor, Fill)
		SLATE_ATTRIBUTE(FLinearColor, Edge)
		SLATE_ARGUMENT(float, Cut)
		SLATE_ARGUMENT(bool, Ticks)
		/** Width of a bright strip along the left side. */
		SLATE_ATTRIBUTE(float, Bar)
		SLATE_ATTRIBUTE(FLinearColor, BarColour)
		SLATE_ARGUMENT(FMargin, Padding)
		SLATE_DEFAULT_SLOT(FArguments, Content)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;

private:
	TAttribute<FLinearColor> Fill;
	TAttribute<FLinearColor> Edge;
	TAttribute<float> Bar;
	TAttribute<FLinearColor> BarColour;
	float Cut = 16.f;
	bool bTicks = true;
};

/** Darkens the left of the picture, softly, so that words can stand on it without a box around them. */
class SSpectreShade : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SSpectreShade) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args) { SetVisibility(EVisibility::HitTestInvisible); }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1.0, 1.0); }
};
