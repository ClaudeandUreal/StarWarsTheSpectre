// Star Wars: The Spectre - how it ends. Each ending is filmed in a place that the player already knows (GDD 11.4, 12.1).

#pragma once

#include "SpectreGreyboxStage.h"

namespace SpectreGreybox
{
	void FilmJediEnding(FStageMap& Map);
	void FilmSithEnding(FStageMap& Map);
	void FilmNewOrderEnding(FStageMap& Map, const TCHAR* World);
	void FilmCriminalEnding(FStageMap& Map);
	void FilmHunterEnding(FStageMap& Map);
	void FilmSenatorEnding(FStageMap& Map);
	/** Needs the hull of a great ship around Outside. */
	void FilmLoneEnding(FStageMap& Map, const FVector& Outside);
}
