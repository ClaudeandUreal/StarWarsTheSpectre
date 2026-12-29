// Star Wars: The Spectre - the look of the interface: colours, lettering, and the angled glass everything is drawn on.

#include "UI/SpectreStyle.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace SpectreStyle
{
	/** Small print has to be legible from a sofa. */
	static int32 Legible(int32 Size) { return Size < 20 ? Size + 3 : Size; }

	FSlateFontInfo Body(int32 Size) { return FCoreStyle::GetDefaultFontStyle("Regular", Legible(Size)); }
	FSlateFontInfo Bold(int32 Size) { return FCoreStyle::GetDefaultFontStyle("Medium", Legible(Size)); }

	FSlateFontInfo Label(int32 Size, int32 Spacing)
	{
		FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("BoldCondensed", Legible(Size));
		Font.LetterSpacing = Spacing;
		return Font;
	}

	FSlateFontInfo Display(int32 Size, int32 Spacing)
	{
		FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Light", Size);
		Font.LetterSpacing = Spacing;
		return Font;
	}

	const FSlateBrush* Solid() { return FCoreStyle::Get().GetBrush("GenericWhiteBox"); }

	FText Upper(const FText& Words) { return Words.ToUpper(); }

	void PaintShape(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const TArray<FVector2f>& Points, const FLinearColor& Top, const FLinearColor& Bottom)
	{
		if (Points.Num() < 3) { return; }
		const FSlateResourceHandle Handle = FSlateApplication::Get().GetRenderer()->GetResourceHandle(*Solid());
		if (!Handle.IsValid()) { return; }
		float Low = Points[0].Y;
		float High = Points[0].Y;
		for (const FVector2f& Point : Points)
		{
			Low = FMath::Min(Low, Point.Y);
			High = FMath::Max(High, Point.Y);
		}
		const FSlateRenderTransform& Transform = Geometry.GetAccumulatedRenderTransform();
		TArray<FSlateVertex> Corners;
		TArray<SlateIndex> Order;
		for (int32 Index = 0; Index < Points.Num(); ++Index)
		{
			const FLinearColor Colour = FMath::Lerp(Top, Bottom, High > Low ? (Points[Index].Y - Low) / (High - Low) : 0.f);
			Corners.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Transform, Points[Index], FVector2f(0.5f, 0.5f), Colour.ToFColor(true)));
			if (Index > 1) { Order.Append({ static_cast<SlateIndex>(0), static_cast<SlateIndex>(Index - 1), static_cast<SlateIndex>(Index) }); }
		}
		FSlateDrawElement::MakeCustomVerts(Out, Layer, Handle, Corners, Order, nullptr, 0, 0);
	}

	TArray<FVector2f> CutCorners(const FVector2f& At, const FVector2f& Size, float Cut)
	{
		const float C = FMath::Min3(Cut, Size.X * 0.5f, Size.Y * 0.5f);
		return { At + FVector2f(C, 0.f), At + FVector2f(Size.X, 0.f), At + FVector2f(Size.X, Size.Y - C), At + FVector2f(Size.X - C, Size.Y), At + FVector2f(0.f, Size.Y), At + FVector2f(0.f, C) };
	}

	void PaintFrame(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& At, const FVector2f& Size, const FLinearColor& Fill, const FLinearColor& Edge, float Cut, bool bTicks)
	{
		// Before its first layout a widget has no size, and the renderer does not accept lines without a length.
		if (Size.X < 3.f || Size.Y < 3.f) { return; }
		TArray<FVector2f> Outline = CutCorners(At, Size, Cut);
		// Light falls on the glass from above.
		const FLinearColor Lit(Fill.R * 1.9f + 0.006f, Fill.G * 1.9f + 0.009f, Fill.B * 1.9f + 0.013f, Fill.A);
		PaintShape(Out, Layer, Geometry, Outline, Lit, Fill);
		Outline.Add(FVector2f(Outline[0]));
		if (Edge.A > 0.f) { FSlateDrawElement::MakeLines(Out, Layer + 1, Geometry.ToPaintGeometry(), Outline, ESlateDrawEffect::None, Edge, true, 1.2f); }
		if (bTicks && Edge.A > 0.f)
		{
			const FLinearColor Bright(Edge.R * 1.5f, Edge.G * 1.5f, Edge.B * 1.5f, FMath::Min(Edge.A * 2.6f, 1.f));
			const float C = FMath::Min3(Cut, Size.X * 0.5f, Size.Y * 0.5f), Reach = FMath::Min(34.f, Size.X * 0.2f);
			// The cut corners carry a brighter line, and three small bars stand in the upper right.
			FSlateDrawElement::MakeLines(Out, Layer + 2, Geometry.ToPaintGeometry(), TArray<FVector2f>{ At + FVector2f(0.f, C + Reach * 0.6f), At + FVector2f(0.f, C), At + FVector2f(C, 0.f), At + FVector2f(C + Reach, 0.f) }, ESlateDrawEffect::None, Bright, true, 2.2f);
			FSlateDrawElement::MakeLines(Out, Layer + 2, Geometry.ToPaintGeometry(), TArray<FVector2f>{ At + FVector2f(Size.X, Size.Y - C - Reach * 0.6f), At + FVector2f(Size.X, Size.Y - C), At + FVector2f(Size.X - C, Size.Y), At + FVector2f(Size.X - C - Reach, Size.Y) }, ESlateDrawEffect::None, Bright, true, 2.2f);
			if (Size.X > 260.f && Size.Y > 60.f)
			{
				for (int32 Mark = 0; Mark < 3; ++Mark)
				{
					const FVector2f From = At + FVector2f(Size.X - 14.f - Mark * 9.f, 7.f);
					PaintShape(Out, Layer + 2, Geometry, { From + FVector2f(2.f, 0.f), From + FVector2f(7.f, 0.f), From + FVector2f(5.f, 3.f), From + FVector2f(0.f, 3.f) }, Bright, Bright);
				}
			}
		}
	}

	TSharedRef<SWidget> Key(const FText& Name, int32 Size)
	{
		return SNew(SSpectreFrame).Cut(5.f).Ticks(false).Fill(FLinearColor(0.75f, 0.85f, 0.95f, 0.92f)).Edge(FLinearColor(1.f, 1.f, 1.f, 0.9f)).Padding(FMargin(Size * 0.7f, Size * 0.18f))
		[
			SNew(STextBlock).Font(Label(Size, 40)).ColorAndOpacity(FLinearColor(0.01f, 0.02f, 0.035f)).Text(Name)
		];
	}

	TSharedRef<SWidget> Rule(const FText& Name, const FLinearColor& Colour)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 10.f, 0.f)
			[
				SNew(SBox).WidthOverride(18.f).HeightOverride(3.f)[SNew(SBorder).BorderImage(Solid()).BorderBackgroundColor(Colour)]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(STextBlock).Font(Label(12, 220)).ColorAndOpacity(Colour).Text(Name)
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(12.f, 0.f, 0.f, 0.f)
			[
				SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Solid()).BorderBackgroundColor(Colour.CopyWithNewOpacity(0.25f))]
			];
	}

	TSharedRef<SButton> MakeButton(TSharedRef<SWidget> Content, TFunction<FReply()> OnClicked, TAttribute<bool> IsEnabled, TAttribute<bool> IsChosen, bool bFocusable)
	{
		// The face is a frame that watches its button.
		static const FButtonStyle Bare = FButtonStyle()
			.SetNormal(FSlateNoResource()).SetHovered(FSlateNoResource()).SetPressed(FSlateNoResource()).SetDisabled(FSlateNoResource())
			.SetNormalPadding(FMargin(0.f)).SetPressedPadding(FMargin(0.f));
		const TSharedRef<SButton> Button = SNew(SButton)
			.ButtonStyle(&Bare)
			.ContentPadding(FMargin(0.f))
			.IsFocusable(bFocusable)
			.IsEnabled(MoveTemp(IsEnabled))
			.OnClicked_Lambda([OnClicked = MoveTemp(OnClicked)] { return OnClicked(); });
		const TWeakPtr<SButton> Weak = Button;
		auto Heat = [Weak, IsChosen]
		{
			const TSharedPtr<SButton> Owner = Weak.Pin();
			if (!Owner || !Owner->IsEnabled()) { return 0.f; }
			return Owner->IsPressed() ? 1.f : Owner->IsHovered() || Owner->HasAnyUserFocus().IsSet() || IsChosen.Get(false) ? 0.7f : 0.f;
		};
		Button->SetContent(SNew(SSpectreFrame).Cut(9.f).Ticks(false).Padding(FMargin(18.f, 10.f))
			.Fill_Lambda([Heat] { return FMath::Lerp(PanelLight, FLinearColor(0.03f, 0.15f, 0.3f, 0.95f), Heat()); })
			.Edge_Lambda([Heat] { return FMath::Lerp(Line.CopyWithNewOpacity(0.2f), Accent, Heat()); })
			.Bar_Lambda([Heat] { return Heat() > 0.f ? 4.f : 0.f; })
			[
				Content
			]);
		return Button;
	}

	TSharedRef<SButton> MakeButton(const FText& Caption, TFunction<FReply()> OnClicked, TAttribute<bool> IsEnabled, bool bCentred)
	{
		const TAttribute<bool> Enabled = IsEnabled;
		return MakeButton(SNew(SBox).HAlign(bCentred ? HAlign_Center : HAlign_Fill)
			[
				SNew(STextBlock).Font(Bold(15)).AutoWrapText(!bCentred).Text(Caption)
				.ColorAndOpacity_Lambda([Enabled] { return FSlateColor(Enabled.Get(true) ? SpectreStyle::Text : Muted * 0.75f); })
			], MoveTemp(OnClicked), IsEnabled);
	}
}

void SSpectreFrame::Construct(const FArguments& Args)
{
	Fill = Args._Fill;
	Edge = Args._Edge;
	Bar = Args._Bar;
	BarColour = Args._BarColour;
	Cut = Args._Cut;
	bTicks = Args._Ticks;
	ChildSlot.Padding(Args._Padding)[Args._Content.Widget];
}

int32 SSpectreFrame::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	const FVector2f Size(Geometry.GetLocalSize());
	const float Opacity = Style.GetColorAndOpacityTint().A;
	auto Faded = [Opacity](FLinearColor Colour) { Colour.A *= Opacity; return Colour; };
	SpectreStyle::PaintFrame(Out, Layer, Geometry, FVector2f::ZeroVector, Size, Faded(Fill.Get(SpectreStyle::Panel)), Faded(Edge.Get(SpectreStyle::Line)), Cut, bTicks);
	if (const float Wide = Bar.Get(0.f); Wide > 0.f)
	{
		const float C = FMath::Min(Cut, Size.Y * 0.5f);
		const FLinearColor Colour = Faded(BarColour.Get(SpectreStyle::Accent));
		SpectreStyle::PaintShape(Out, Layer + 2, Geometry, { FVector2f(0.f, C), FVector2f(Wide, FMath::Max(C - Wide, 0.f)), FVector2f(Wide, Size.Y), FVector2f(0.f, Size.Y) }, Colour, Colour);
	}
	return SCompoundWidget::OnPaint(Args, Geometry, Culling, Out, Layer + 3, Style, bParentEnabled);
}

int32 SSpectreShade::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	const float Width = Geometry.GetLocalSize().X;
	// Nothing has a size before its first layout, and a gradient without a width is an error.
	if (Width < 2.f || Geometry.GetLocalSize().Y < 2.f) { return Layer; }
	const TArray<FSlateGradientStop> Stops = { { FVector2f(0.f, 0.f), FLinearColor(0.f, 0.002f, 0.006f, 0.94f) }, { FVector2f(Width * 0.34f, 0.f), FLinearColor(0.f, 0.002f, 0.006f, 0.8f) }, { FVector2f(Width * 0.62f, 0.f), FLinearColor(0.f, 0.f, 0.f, 0.f) }, { FVector2f(Width, 0.f), FLinearColor(0.f, 0.f, 0.f, 0.f) } };
	FSlateDrawElement::MakeGradient(Out, Layer, Geometry.ToPaintGeometry(), Stops, Orient_Vertical);
	return Layer + 1;
}
