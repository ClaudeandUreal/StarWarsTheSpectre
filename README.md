# Star Wars: The Spectre

A story-driven, third-person action RPG in Unreal Engine 5.9. A non-commercial fan project.

The game is built in the order of the design document's production plan. **Phase 1, the technical foundation, is in place:**
the story, quest, dialogue and save systems, a playable character, and a greybox Jedi Temple in which the three Chapter 1
missions can be played from start to finish. Combat is next.

## Running it

1. Install Unreal Engine 5.9 and Visual Studio 2022 with the components in `.vsconfig`, and [Git LFS](https://git-lfs.com).
2. Open `StarWarsTheSpectre.uproject` and let it build the C++ modules.
3. Optional: replace the placeholder shapes with Epic's mannequins. They stay out of this repository because of their
   licence. With the editor closed, run `powershell -ExecutionPolicy Bypass -File Tools\AddMannequins.ps1`.
4. Press Play in `Content/Levels/Coruscant/L_JediTemple`.

| | Keyboard and mouse | Gamepad |
|---|---|---|
| Move, look | WASD, mouse | Sticks |
| Jump | Space | A / Cross |
| Sprint | Shift | Left stick click |
| Walk | Caps Lock | |
| Crouch | C or Ctrl | B / Circle |
| Interact | E | X / Square |
| Answer in dialogue | 1-6, or W/S and E | D-pad and A / Cross |
| Journal | J | View / Create |
| Menu, save and load | P (or Esc outside the editor) | Menu / Options |

## How it fits together

| Where | What |
|---|---|
| `Source/SpectreCore/Story` | Everything a playthrough remembers (`FSpectreStoryState`) and every branching rule (`FSpectreStoryRules`), as plain functions that need no level |
| `Source/SpectreCore/Quests`, `Dialogue` | Data-driven quests and conversations |
| `Source/SpectreCore/Narrative` | The conditions and actions both share, and the checks that keep data from stranding the player |
| `Source/SpectreCore/SaveGame` | Save slots and rotating autosaves |
| `Source/SpectreCore/Player`, `Interaction`, `World`, `UI` | The character, interaction, level actors and the prototype interface |
| `Source/SpectreEditor` | Builds assets from their sources |
| `Narrative/` | The cast, quests and dialogue, as JSON |

A choice in dialogue or a trigger in a level sends an event or changes the story; quests react to it. Nothing polls. Rules
that must hold whatever order content runs in, such as "commitment is permanent", live in `FSpectreStoryRules`, so no quest
can bypass them.

### Adding story content

Edit or add a file in `Narrative/Quests` or `Narrative/Dialogue`, then run `Spectre.ImportNarrative` in the editor console.
The import refuses unknown fields, missing references and dead ends, and writes nothing until every file is sound. Edit the
JSON rather than the generated assets: the next import overwrites them. New story flags go in
`Config/DefaultGameplayTags.ini`, or in `SpectreGameplayTags.h` if a rule in C++ depends on them.

The same steps from a command line, together with the input assets and greybox maps:

```
UnrealEditor-Cmd.exe StarWarsTheSpectre.uproject -run=SpectreContent [-Narrative] [-Input] [-Greybox] [-Rebuild]
```

Input assets and maps are only created if they are missing, so work done in the editor is kept. `-Rebuild` replaces them.

### Tests

Run the `Spectre` group in the editor's Session Frontend, or:

```
UnrealEditor-Cmd.exe StarWarsTheSpectre.uproject -ExecCmds="Automation RunTests Spectre; Quit" -unattended -nullrhi
```
