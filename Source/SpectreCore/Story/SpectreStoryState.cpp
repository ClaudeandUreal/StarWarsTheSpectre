// Star Wars: The Spectre - persistent story state (GDD 15.1).

#include "Story/SpectreStoryState.h"

const FSpectreFactionStanding& FSpectreStoryState::GetFaction(ESpectreFaction Faction) const
{
	static const FSpectreFactionStanding Unknown;
	const FSpectreFactionStanding* Found = Factions.Find(Faction);
	return Found ? *Found : Unknown;
}

ESpectreFate FSpectreStoryState::GetFate(FName CharacterId) const
{
	const FSpectreCharacterRecord* Record = Characters.Find(CharacterId);
	return Record ? Record->Fate : ESpectreFate::Alive;
}

FName FSpectreStoryState::GetFateCause(FName CharacterId) const
{
	const FSpectreCharacterRecord* Record = Characters.Find(CharacterId);
	return Record ? Record->Cause : NAME_None;
}

bool FSpectreStoryState::HasCompanion(FName CharacterId) const
{
	const FSpectreCompanionState* Companion = Companions.Find(CharacterId);
	return Companion && Companion->bRecruited && IsAlive(CharacterId);
}

bool FSpectreStoryState::HasEverRecruited() const
{
	for (const TPair<FName, FSpectreCompanionState>& Pair : Companions)
	{
		if (Pair.Value.bRecruited)
		{
			return true;
		}
	}
	return false;
}

ESpectreStatementKind FSpectreStoryState::GetStatement(FName TopicId) const
{
	for (int32 Index = Statements.Num() - 1; Index >= 0; --Index)
	{
		if (Statements[Index].TopicId == TopicId)
		{
			return Statements[Index].Kind;
		}
	}
	return ESpectreStatementKind::None;
}
