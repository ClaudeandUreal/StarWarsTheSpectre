// Star Wars: The Spectre - animals and trees, sculpted out of rounded volumes that melt into each other.

#pragma once

#include "CoreMinimal.h"

class UMaterialInterface;
class UStaticMesh;

namespace SpectreCreature
{
	/** The hide, the rancor in pieces that the game moves, the Hutt who is no longer going anywhere, and the trees of Dathomir. */
	bool Build(bool bRebuild);

	UStaticMesh* GetHutt();
	UMaterialInterface* GetHuttHide();
	/** 100 high, and as wide as its crown. */
	UStaticMesh* GetTrunk(int32 Kind);
	UStaticMesh* GetCrown(int32 Kind);
	UMaterialInterface* GetBark();
	UMaterialInterface* GetLeaves();
	UMaterialInterface* GetDrabLeaves();
	/** Not an animal, but it was made the same way. */
	UStaticMesh* GetGhostShip();
	UStaticMesh* GetCruiser();
	UStaticMesh* GetFreighter();
}
