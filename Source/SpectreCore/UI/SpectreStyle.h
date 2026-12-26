// Star Wars: The Spectre - shared look of the prototype interface.

#pragma once

#include "CoreMinimal.h"
#include "Styling/CoreStyle.h"

namespace SpectreStyle
{
	inline const FLinearColor Panel(0.012f, 0.016f, 0.024f, 0.88f);
	inline const FLinearColor PanelLight(0.05f, 0.065f, 0.09f, 0.92f);
	inline const FLinearColor Text(0.86f, 0.88f, 0.9f);
	inline const FLinearColor Muted(0.45f, 0.5f, 0.56f);
	/** The starting lightsaber's blue. */
	inline const FLinearColor Accent(0.22f, 0.55f, 1.f);

	inline FSlateFontInfo Body(int32 Size = 14) { return FCoreStyle::GetDefaultFontStyle("Regular", Size); }
	inline FSlateFontInfo Bold(int32 Size = 14) { return FCoreStyle::GetDefaultFontStyle("Bold", Size); }

	inline const FSlateBrush* Solid() { return FCoreStyle::Get().GetBrush("WhiteBrush"); }
}
