// Star Wars: The Spectre - combat data as assets, and the lookup the game uses.

#include "Combat/SpectreCombatAssets.h"
#include "Narrative/SpectreNarrativeAssets.h"
#include "SpectreCore.h"

FSpectreCombatDatabase FSpectreCombatDatabase::LoadFromAssets()
{
	FSpectreCombatDatabase Database;
	for (const USpectreCombatTuningAsset* Asset : SpectreNarrativeAssets::LoadAll<USpectreCombatTuningAsset>()) { Database.Tuning = Asset->Data; }
	for (const USpectreMovesetAsset* Asset : SpectreNarrativeAssets::LoadAll<USpectreMovesetAsset>()) { Database.Movesets.Add(Asset->Data.MovesetId, Asset->Data); }
	for (const USpectreCombatantAsset* Asset : SpectreNarrativeAssets::LoadAll<USpectreCombatantAsset>()) { Database.Combatants.Add(Asset->Data.CombatantId, Asset->Data); }
	for (const USpectreAbilityAsset* Asset : SpectreNarrativeAssets::LoadAll<USpectreAbilityAsset>()) { Database.Abilities.Add(Asset->Data.AbilityId, Asset->Data); }
	Database.Link();
	return Database;
}

void FSpectreCombatDatabase::Link()
{
	for (auto& Entry : Movesets)
	{
		// The nearest one first, then whatever that one is based on.
		const FSpectreMoveset* Base = Movesets.Find(Entry.Value.BasedOn);
		for (int32 Steps = 0; Base && Base != &Entry.Value && Steps < 8; ++Steps, Base = Movesets.Find(Base->BasedOn))
		{
			for (const FSpectreMove& Move : Base->Moves)
			{
				if (!Entry.Value.Find(Move.MoveId)) { Entry.Value.Moves.Add(Move); }
			}
		}
	}
}

FSpectreFighter FSpectreCombatDatabase::MakeFighter(FName CombatantId, ESpectreDifficulty Difficulty) const
{
	FSpectreFighter Fighter;
	Fighter.Data = Combatants.Find(CombatantId);
	Fighter.Moveset = Fighter.Data ? Movesets.Find(Fighter.Data->MovesetId) : nullptr;
	Fighter.Tuning = &Tuning;
	Fighter.Difficulty = &Tuning.GetDifficulty(Difficulty);
	Fighter.bPlayer = SpectreCombatants::IsPlayer(CombatantId);
	if (Fighter.Data)
	{
		for (const FName AbilityId : Fighter.Data->Abilities)
		{
			if (const FSpectreAbilityData* Ability = Abilities.Find(AbilityId)) { Fighter.Abilities.Add(Ability); }
		}
	}
	return Fighter;
}

void USpectreCombatLibrary::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Database = FSpectreCombatDatabase::LoadFromAssets();
	UE_CLOG(Database.Combatants.IsEmpty(), LogSpectre, Error, TEXT("No combat data. Run the SpectreContent commandlet with -Combat."));
}

FSpectreFighter USpectreCombatLibrary::MakeFighter(FName CombatantId, const FSpectreOutfit* Outfit) const
{
	FSpectreFighter Fighter = Database.MakeFighter(CombatantId, Difficulty);
	if (Outfit) { Fighter.Wear(*Outfit, Database.Movesets); }
	return Fighter;
}

void USpectreCombatLibrary::SetDifficulty(ESpectreDifficulty NewDifficulty)
{
	if (Difficulty != NewDifficulty)
	{
		Difficulty = NewDifficulty;
		OnDifficultyChanged.Broadcast();
	}
}
