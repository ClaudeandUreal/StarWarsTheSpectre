// Star Wars: The Spectre - editor-only content pipeline.

#include "HAL/IConsoleManager.h"
#include "Modules/ModuleManager.h"
#include "SpectreContentPipeline.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, SpectreEditor);

static FAutoConsoleCommand ImportNarrativeCommand(
	TEXT("Spectre.ImportNarrative"),
	TEXT("Imports Narrative/*.json into the quest, dialogue and cast assets. Restart play to use the result."),
	FConsoleCommandDelegate::CreateLambda([] { SpectreContentPipeline::ImportNarrative(); }));

static FAutoConsoleCommand ImportCombatCommand(
	TEXT("Spectre.ImportCombat"),
	TEXT("Imports moves, fighters, Force powers and tuning from Combat/*.json."),
	FConsoleCommandDelegate::CreateLambda([] { SpectreContentPipeline::ImportCombat(); }));
