# Star Wars: The Spectre

A story-driven, third-person action RPG in Unreal Engine 5.9. A non-commercial fan project.

The game is built in the order of the design document's production plan. In place so far:

- **Phase 1, the technical foundation:** the story, quest, dialogue and save systems, a playable character, and the three
  Chapter 1 missions.
- **Phase 2, the combat slice:** single-lightsaber combat with combos, block, parry, dodge, stagger and finishers; Force Push
  and Force Pull; a pirate droid with a vibroblade, a pirate gunner and an elite bodyguard droid; and an arena to fight them in.
- **Phase 3, the prologue and the prison:** the opening, the Meridian, Talia's death, the interrogation, all five ways out of
  Keizar-Volvec, and the return to the Council.
- **Phase 4, the Coruscant hub and the initiations:** building a lightsaber, the Crossroads with its shops and training
  corner, and the way into each organisation: the Jedi trials, the Sith house, the founding of the New Order, the Gilded
  Fang, Strategic Command and three independent bounties. Any one of them leads to the senator's letter.
- **Phase 5, the investigation:** the neutral delegation, the wreck of the Harrower and the quarrel aboard it, the
  Cinderworks on Eriadu and the tracker on JINX-7, Vanguard Station, the Dead Drop and AXIOM-0, and the corruption inside the
  Temple, the Senate, the underworld and the Sith academy on Korriban.
- **Phase 6, the commitment:** who gets the evidence, the choice of one path that cannot be taken back, and the mission
  behind each: the attack on Korriban, its defence, the first siege of the New Order's temple, the theft of the holocrons,
  and the hunter's own arrest.
- **Phase 7, Mandalore and what each path makes of it:** the Mandalorian compound with its three ways in, Kadr Vhett and the
  one hand behind the war; the stories of all ten companions; and the mission that ends each path's own story: the dam at
  Orval, or the siege of the Jedi Temple for whoever made a pact with the Senate; the Sith succession; the New Order's
  founding and the night it is attacked; the takeover of the Gilded Fang; and the hunter's five names.

- **Phase 8, the finale and the endings:** the ghost ship from inside and the way off her before she blows up; the works on
  Dathomir, through the front with the people who work there or underneath without them; the white city, the rancor, and the
  man in the middle of the circle; six endings, one for each path and one for the pact with the Senate. The bounty hunter has
  a route of their own: a Hutt who is overdue, the ship's maker, the last of her crew, and a ship to keep, which ends the
  story differently.

The whole story can be played from a new game to the ending of each path, in generated levels with real fights. What the shops
sell counts in them: eight blasters that overheat, armour, medpacs and stims, grenades, mines and a turret, and lightsaber
parts. The lightsaber comes in five shapes with moves of their own. Active companions come along, fight and get up again.
People of the story who are beaten kneel, and the story decides what becomes of them.

What is missing and cannot be made in code: modelled clothes and faces of their own for the cast, facial animation, modelled
droids, creatures and ships, recorded voices, music and ambience. Until then people wear coats and robes made from the
mannequins' own shape, with generated skin and hair, and the rancor, the Hutt and all ships are sculpted by the editor
module. Lightsaber forms and Force powers beyond Push and Pull are not in yet either.

## Running it

1. Install Unreal Engine 5.9 and Visual Studio 2022 with the components in `.vsconfig`, and [Git LFS](https://git-lfs.com).
2. Open `StarWarsTheSpectre.uproject` and let it build the C++ modules.
3. Optional: replace the placeholder shapes with Epic's mannequins. They stay out of this repository because of their
   licence. With the editor closed, run `powershell -ExecutionPolicy Bypass -File Tools\AddMannequins.ps1`.
4. For the story, press Play in `Content/Levels/Coruscant/L_JediTemple` and choose New game; it moves between the levels by
   itself. For combat, press Play in `Content/Levels/Testing/L_CombatArena`; the console next to the start sets up the fights
   and the difficulty.

| | Keyboard and mouse | Gamepad |
|---|---|---|
| Move, look | WASD, mouse | Sticks |
| Jump | Space | A / Cross |
| Sprint | Shift | Left stick click |
| Walk | Caps Lock | |
| Crouch | C or Ctrl | B / Circle |
| Interact | E | X / Square |
| Answer in dialogue | 1-9, or W/S and E | D-pad and A / Cross |
| Climb onto something up to chest height | Space, facing it | A / Cross |
| Journal | J | View / Create |
| Equipment | I, or in the menu | In the menu |
| Change weapon: lightsaber, its other shape, blaster | X | D-pad down |
| Use the quick item, pick the next | G, B | D-pad right, left |
| Menu, save and load | P (or Esc outside the editor) | Menu / Options |
| Leave a shop or the workbench | Esc | B / Circle |
| Light or put away the lightsaber | T; the left mouse button also lights it | D-pad up |

With the lightsaber lit:

| | Keyboard and mouse | Gamepad |
|---|---|---|
| Light attack, finisher | Left mouse button | RB / R1 |
| Heavy attack | F or mouse button 5 | RT / R2 |
| Block (hold), parry (press just before the hit) | Right mouse button | LB / L1 |
| Dodge | C or mouse button 4, with a direction | B / Circle |
| Force Push, Force Pull | Q, R | LT / L2, Y / Triangle |
| Lock on, switch target | Tab or middle button, mouse wheel | Right stick click, flick the right stick |
| Crouch | Ctrl | |

An attack announces itself above the opponent. White can be blocked, parried or dodged; an amber "guard breaker" goes through
a block but can be parried; a red "unblockable" can only be dodged. A parry just in time also sends blaster bolts back. Broken
posture leaves an opponent open to a finisher.

Between the capture and a new lightsaber the player fights with bare hands and the Force, with the same keys: T raises them.
They turn blades and bolts aside, but do not send bolts back.

A blaster keeps firing while the light attack is held. Watch the heat bar: at the end of it the weapon stops until it has
cooled down.

## How it fits together

| Where | What |
|---|---|
| `Source/SpectreCore/Story` | Everything a playthrough remembers (`FSpectreStoryState`) and every branching rule (`FSpectreStoryRules`), as plain functions that need no level |
| `Source/SpectreCore/Quests`, `Dialogue` | Data-driven quests and conversations |
| `Source/SpectreCore/Narrative` | The conditions and actions both share, and the checks that keep data from stranding the player |
| `Source/SpectreCore/Armoury` | Items, shops and the lightsaber workshop, with their rules |
| `Source/SpectreCore/SaveGame` | Save slots and rotating autosaves |
| `Source/SpectreCore/Combat` | The combat rules (`FSpectreCombatRules`) as plain functions, the component that runs them on a character, bolts, effects and sounds |
| `Source/SpectreCore/AI` | What enemies perceive and do, and the encounters that place them |
| `Source/SpectreCore/Player`, `Interaction`, `World`, `UI` | The character, interaction, level actors and the prototype interface |
| `Source/SpectreEditor` | Builds assets from their sources |
| `Narrative/` | The cast, quests, dialogue, shops and lightsaber parts, as JSON |
| `Combat/` | Moves, fighters, Force powers, tuning and difficulty, as JSON |

A choice in dialogue or a trigger in a level sends an event or changes the story; quests react to it. Nothing polls. Rules
that must hold whatever order content runs in, such as "commitment is permanent", live in `FSpectreStoryRules`, so no quest
can bypass them.

### Combat

A move is a file entry with three phases - wind-up, strike, recovery - and poses at points in them. The same clock decides
when it hits, when it can be parried and what the body looks like, so what is seen and what counts cannot drift apart. During
a strike the blade that is drawn is also the blade that is tested for contact.

- To change a fighter or a weapon, edit the files in `Combat/` and run `Spectre.ImportCombat` in the editor console. The
  import refuses moves the arms cannot reach, attacks without a way to answer them, and names that do not exist.
- What an enemy does is decided in the StateTree `Content/Combat/AI/ST_Enemy`, from facts that `FSpectreTactics` works out.
  Values such as distances, pauses and favourite attacks are in the fighter's file.
- To add a fight to a level, place an `ASpectreEncounter` and list its waves. A fight of the story gets `ActiveWhen`, usually
  the stage of a mission, and runs for as long as that holds: it is there again after loading a save, starts over after a
  defeat, and reports `CompletedEvent` to the quests once, when it is won. An exercise gets a `StartEvent` instead.
- A fighter with `bAlly` in its file fights beside the player and follows them. It leaves the last blow to the player: whoever
  it would have beaten stands open to a finisher. It cannot be beaten itself, unless it has `bYields`, like the companions:
  they go down on one knee and get up after the fight.
- `ASpectreParty` brings the active companions into a level. `Cast.json` says which fighter each of them is.
- `bYields` also marks opponents the story still needs. When the encounter is won, the character with the same `CharacterId`
  takes the fighter's place, right there, and can be spoken to.
- `bEscapes`, together with `bYields`, is for opponents who get away: they leave the level when they are beaten. `Throws`
  gives a fighter grenades or mines; a red ring on the floor shows how far to step back.
- `StartsIn` on an encounter is the place where the player has to be for it to begin, so nobody shoots across half a level.
- `Overhead` in a wave hangs a fighter from the ceiling until the fight begins. `Banter` on the encounter is a conversation
  whose lines are called out during the fight, and `Protects` something the opponents try to break: if it does, the fight
  starts over.
- Nobody strikes at a player who is in a conversation.
- What the player wears and holds reaches the rules as an `FSpectreOutfit`, made by `FSpectreArmouryRules` from
  `Narrative/Economy.json` and `Narrative/Lightsaber.json`.
- The flag `Story.Lightsaber_Confiscated` decides whether the player has the lightsaber (`Player`) or not (`PlayerUnarmed`).
  Building one at the workbench clears it.
- Attributes and states carry the names the design document plans for the Gameplay Ability System (`State.Combat.*` and so
  on), but the prototype does not use that system: the rules are plain functions that tests can run without a level.
- Sounds are computed by `FSpectreAudioSynth` and figures are built from simple shapes. `DA_CombatSounds` is where recorded
  sounds take their place.

### Levels

| Level | Missions |
|---|---|
| `Prologue/L_Harrower` | The opening: `LS_GhostShip` |
| `Coruscant/L_JediTemple` | Chapter 1 |
| `Meridian/L_Meridian` | The supply run, the attack and `LS_TaliaDeath` |
| `Keizar/L_SalvageShip` | Waking among the scavengers |
| `Keizar/L_KeizarVolvec` | The cell, the interrogation and the five escapes |
| `Coruscant/L_CouncilChamber` | The Council's questions |
| `Coruscant/L_TempleWorkshop` | The workbench, the Jedi trials, and Jorad's court |
| `Coruscant/L_Crossroads` | The hub: shops, companions, the bounty board, Tarin Vale, the senator's letter |
| `Coruscant/L_SithHouse` | The Sith initiation |
| `Coruscant/L_SenateOffices` | The New Order's money and land, and the door to the main story |
| `Coruscant/L_LowerLevels` | The Gilded Fang and its five jobs, and Ghakko's den |
| `Coruscant/L_StrategicCommand` | The three reports |
| `Coruscant/L_TransportYard` | Vorn Kade |
| `Coruscant/L_DelegationHall` | The neutral delegation, the Senate's records, and the evidence from both sides |
| `Harrower/L_HarrowerWreck` | The search of the wreck, and the quarrel between Tovan and Nira |
| `Eriadu/L_Cinderworks` | The droid factory, JINX-7 and the tracker |
| `Vanguard/L_VanguardStation` | The defence of the station: hangar, hull, reactor and the stolen craft |
| `DeadDrop/L_DeadDrop` | The Spectre's hideout, and AXIOM-0 |
| `Coruscant/L_TempleArchive` | The missing pages, and Davin Orr |
| `Korriban/L_Korriban` | The traitor at the academy |
| `Korriban/L_KorribanWar` | The Jedi path: guns, gate, Vorun, the wounded, and Rhyne's last stand |
| `Korriban/L_KorribanDefence` | The Sith path: the wall, the shield, the beacon and Selan |
| `NewOrder/L_TempleBothawui`, `L_TempleRyloth`, `L_TempleOrdMantell` | The New Order's path, on the world that was chosen: four visitors, the works, two courts and the gun on the roof |
| `Coruscant/L_HolocronVault` | The Gilded Fang's path: three ways in, the vault and Meral |
| `Mandalore/L_Mandalore` | The compound: the front, the bridge or the way under it, the ring, and the map table |
| `Coruscant/L_OldQuarter` | The companions' stories, and the flat they meet in |
| `Republic/L_OrvalDam` | The Jedi path: the shore, the levers and the gallery |
| `Coruscant/L_TempleHalls` | The siege of the Jedi Temple |
| `Korriban/L_DarkCourt` | The Sith path: the rivals, the trial and the chair |
| `NewOrder/L_SecondPage` | The New Order's ship and its one gun |
| `Coruscant/L_FangHouse` | The Gilded Fang's path: the house on the canal, the raid and the gundarks |
| `Hunter/L_ListeningPost`, `L_Scrapyard`, `L_ServiceLevels`, `L_AntiquitiesMarket` | The hunter's names |
| `Spectre/L_Spectre` | The ghost ship: engines, weapons, the crawl, the bridge and the way out; later the player's own |
| `Dathomir/L_Dathomir` | The wood, the works and the gate, and what can be done for the people in them |
| `Dathomir/L_DathomirCity` | The avenue, the white house and the arena |
| `Hunter/L_NalHutta`, `L_SaltFlats` | The hunter's own route: the Hutt, and the last of the crew |
| `Testing/L_CombatArena` | None: a place to fight |

`ASpectreScene` is a conversation that begins by itself, anywhere in a level or in one place of it. `ASpectreTracker` is
something to press onto an opponent whose posture is broken. `ASpectreSkyGun` is a gun to stand at, and `ASpectreWounded`
somebody to carry. Whoever falls out of a level is put back where they last stood, with a warning in the log that says where
the hole is.

The bounty hunter's path has no level of its own: the notice hangs at the Crossroads, and Pell Damar camps in
`Coruscant/L_TransportYard`.

The levels are generated by `Source/SpectreEditor/SpectreGreybox*.cpp`, and the cinematics with them. A cinematic can be
skipped with two presses of E, apart from Talia's death, which cannot be skipped until it has happened.

### The commitment

`FSpectreStoryRules::Commit` stores exactly one path, sets who is an enemy from then on, and refuses a second one. Quests
name the paths they belong to, and close when another is chosen. `FSpectreCommitment` works out beforehand what a choice
would cost, for the warning in the conversation and for the page "Paths" in the menu. `ValidateAndRepair` checks a loaded
save against the same rules.

### What chapter 10 depends on

- Kadr Vhett comes along only if the evidence and the conversation with him allow it (`CanConvinceKadr`).
- Grandmaster Rhyne can die in the war or in the siege, never in both: each of the two missions is closed by the other.
- The siege needs `Story.SenateAlliance_Active`, which only the early pact with Senator Thorne sets.
- The New Order's works, mentors and rules of the house are flags; the mentors' `Teachings` in `Narrative/Economy.json` are
  what the player can learn from them. The other paths have a few of their own.

### How it ends

- `FSpectreStoryRules::DetermineEnding` names the ending from what has happened, once Veyr is dead and the player has left
  the city. `IsLoneSpectreVariant` replaces it for a hunter who owns the ship and has left nobody who could say so.
- `FSpectreStoryRules::ResolveVeyr` decides who kills him if the player does not. A hunter is not asked.
- The endings are filmed in places the player knows, by `SpectreGreyboxEndings.cpp`. Each shot lasts as long as its line of
  `Narrative/Dialogue/Ending*.json` takes to read, so a longer line makes a longer shot.
- `LooseEnd` in a level is somebody who knows whose ship it is.

### How it looks

Nothing in `Content/Surfaces` or `Content/Kit` was imported: the editor module computes all of it.

| Where | What |
|---|---|
| `SpectreSurfaceSynth`, `SpectreSurfaces` | Textures with height, wear and dirt, and one palette for each kind of place (`ETheme`) |
| `SpectreMeshKit`, `SpectreFurniture` | Columns, cornices, doors, consoles, crates and beds, from the names and sizes of the boxes in a level |
| `SpectreDresser` | Goes over a finished level: walls get panels and pipes, lamps get fittings, floors get stones and grass |
| `SpectreWeather` | Sky, sun, fog and what is in the air |
| `SpectreCreature` | The rancor, the Hutt, trees, the ghost ship, a warship and a freighter, sculpted as distance fields |
| `SpectrePeople` | Skin, hair and robes for the mannequins |

None of this changes what the player can stand on or walk through: the boxes of the level keep their collision. Rebuild it all
with `-run=SpectreContent -Greybox -Surfaces -Rebuild`. The hair comes from Unreal's own MetaHuman plugin, which the project
therefore needs. `Spectre.Gallery.Levels` with `-SpectreGallery=Dathomir/L_Dathomir -SpectreScreenshots` takes pictures of
levels from several places.

### Adding story content

Edit or add a file in `Narrative/Quests` or `Narrative/Dialogue`, then run `Spectre.ImportNarrative` in the editor console.
The import refuses unknown fields, missing references and dead ends, and writes nothing until every file is sound. Edit the
JSON rather than the generated assets: the next import overwrites them. New story flags go in
`Config/DefaultGameplayTags.ini`, or in `SpectreGameplayTags.h` if a rule in C++ depends on them.

The same steps from a command line, together with the input assets and greybox maps:

```
UnrealEditor-Cmd.exe StarWarsTheSpectre.uproject -run=SpectreContent [-Narrative] [-Combat] [-Art] [-Input] [-Greybox] [-Surfaces] [-Rebuild] [-Only=L_Meridian,L_Harrower]
```

Combat materials and sounds (`-Art`), input assets and maps are only created if they are missing, so work done in the editor
is kept. `-Rebuild` replaces them; `-Only` limits that to the named levels.

### Tests

Run the `Spectre` group in the editor's Session Frontend, or:

```
UnrealEditor-Cmd.exe StarWarsTheSpectre.uproject -ExecCmds="Automation RunTests Spectre; Quit" -unattended -nullrhi
```

`Spectre.Rules`, `Spectre.Systems`, `Spectre.Armoury`, `Spectre.ChapterOne`, `Spectre.Prologue`, `Spectre.Coruscant`,
`Spectre.Investigation`, `Spectre.Corruption`, `Spectre.Commitment`, `Spectre.Alignment` and `Spectre.Finale` check the story without a level, `Spectre.Combat` and `Spectre.AI` the rules of a fight. `Spectre.Play` presses keys to play the story, one journey per test,
and to win every kind of fight in the arena with three different tactics; the journeys need `-game`. Without
a renderer, `-benchmark -UseFixedTimeStep -FPS=60` makes those much faster than real time; `-FPS=30` shows that a slow machine
plays by the same rules, and `-SpectreSeed=2` makes the enemies decide differently. With a renderer and in real time,
`-SpectreMeasure` adds the arena's frame rate. `-SpectreScreenshots` saves pictures in `Saved/SpectreScreenshots`; use it with
the fixed clock, because taking a picture holds up the frame.
