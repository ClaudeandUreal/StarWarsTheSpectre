// Star Wars: The Spectre - skin, eyes and hair for the people of the game.

#pragma once

#include "CoreMinimal.h"

namespace SpectrePeople
{
	/**
	 * The materials of a face, and hair that is grown strand by strand on the head that ships with the engine's MetaHuman
	 * plugin. Only the strands are saved here: the head itself stays in the engine. Without the plugin nothing is built.
	 */
	bool Build(bool bRebuild);
}
