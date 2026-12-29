// Star Wars: The Spectre - greybox levels for the Keizar-Volvec prison and the Council chamber (GDD 3.2 to 4.1).

#include "SpectreGreyboxEndings.h"
#include "SpectreGreyboxStage.h"

#define LOCTEXT_NAMESPACE "SpectreGreyboxKeizar"

namespace
{
	using namespace SpectreGreybox;

	const FName Questioned(TEXT("M3_2_Interrogation"));
	const FName PrisonBreak(TEXT("M3_3_PrisonBreak"));
	const FName Council(TEXT("M4_1_CouncilsQuestions"));

	const FLinearColor GuardColour(0.12f, 0.11f, 0.13f);
	const FLinearColor KeizarTovanColour(0.45f, 0.36f, 0.24f);
	const FLinearColor KeizarSellaColour(0.16f, 0.3f, 0.34f);
	const FLinearColor CouncilColour(0.38f, 0.29f, 0.2f);

	/** A small craft the player leaves on. */
	void AddBoat(FStageMap& Map, const FString& Label, const FVector2D& Centre, float Length, UMaterialInterface* Material)
	{
		const FVector At(Centre, 0.f);
		Map.Assembly(Label, At, FRotator::ZeroRotator, {
			{ FVector(-Length / 2.f, -130.f, 40.f), FVector(Length / 2.f, 130.f, 250.f), Material },
			{ FVector(Length / 2.f, -80.f, 60.f), FVector(Length / 2.f + 110.f, 80.f, 190.f), Material },
			{ FVector(-Length / 2.f + 40.f, -290.f, 70.f), FVector(20.f, -130.f, 95.f), Map.Palette.Metal },
			{ FVector(-Length / 2.f + 40.f, 130.f, 70.f), FVector(20.f, 290.f, 95.f), Map.Palette.Metal },
			{ FVector(-Length / 2.f - 12.f, -90.f, 90.f), FVector(-Length / 2.f, 90.f, 200.f), Map.Palette.Glow } }, true);
	}
}

/**
 * A cargo hauler with a prison welded into it: brown, low and patched. The player's cell is the hub, and each of the five ways
 * out has its own door and its own part of the deck, so that no route can cross into another.
 */
bool SpectreGreybox::BuildKeizarVolvec(const FPalette& Base)
{
	FPalette P = Base;
	P.Stone = Base.Rust;
	P.DarkStone = Base.Metal;
	P.Bronze = Base.Hazard;
	FStageMap Map(TEXT("/Game/Levels/Keizar/L_KeizarVolvec"), P);
	Map.Space(FRotator(-35.f, 60.f, 0.f), 2.f);
	Map.Start(FVector2D(250.f, 200.f), 90.f);

	const FLinearColor Sodium(1.f, 0.66f, 0.3f);
	const FLinearColor Cold(0.65f, 0.8f, 1.f);
	const FSpectreCondition Choosing = AtStage(PrisonBreak, TEXT("Cells"));
	const FSpectreCondition CellOpen = Flagged(TEXT("Keizar_CellOpen"));
	const FSpectreCondition ByCooperation = Flagged(TEXT("KeizarRoute_Cooperation"));
	const FSpectreCondition ByStealth = Flagged(TEXT("KeizarRoute_Solo"));
	const FSpectreCondition WithTovan = Flagged(TEXT("KeizarRoute_JediPrisoner"));
	const FSpectreCondition SoldiersFree = StageDone(PrisonBreak, TEXT("Republic_Free"));
	const FSpectreCondition SellaFree = StageDone(PrisonBreak, TEXT("Criminal_Controls"));

	// --- Three cells in a row. The player's is in the middle ---
	Map.Deck(TEXT("Cells"), FVector2D(-600.f, -50.f), FVector2D(1100.f, 550.f), 320.f);
	Map.WallY(TEXT("Cells_SouthA"), -50.f, -600.f, 0.f, 320.f);
	Map.WallY(TEXT("Cells_South"), -50.f, 0.f, 500.f, 320.f, { 275.f }, 150.f, CrouchClearance);
	Map.WallY(TEXT("Cells_SouthB"), -50.f, 500.f, 1100.f, 320.f);
	Map.WallY(TEXT("Cells_North"), 500.f, -600.f, 1100.f, 320.f, { -300.f, 250.f, 800.f }, 200.f, 250.f);
	Map.WallX(TEXT("Cells_West"), -600.f, 0.f, 500.f, 320.f);
	Map.WallX(TEXT("Cells_East"), 1050.f, 0.f, 500.f, 320.f);
	Map.GrilleX(TEXT("Grille_West"), -50.f, 0.f, 500.f, 320.f, 250.f);
	Map.GrilleX(TEXT("Grille_East"), 500.f, 0.f, 500.f, 320.f, 250.f);
	Map.Door(TEXT("Door_Player"), FVector(150.f, 510.f, 0.f), FVector(350.f, 540.f, 250.f), FVector(-195.f, 0.f, 0.f), { CellOpen });
	Map.Door(TEXT("Door_Tovan"), FVector(-400.f, 510.f, 0.f), FVector(-200.f, 540.f, 250.f), FVector(-195.f, 0.f, 0.f), { WithTovan });
	Map.Door(TEXT("Door_Sella"), FVector(700.f, 510.f, 0.f), FVector(900.f, 540.f, 250.f), FVector(-195.f, 0.f, 0.f), { SellaFree });
	Map.Box(TEXT("Cell_Bunk"), FVector(20.f, 20.f, 0.f), FVector(120.f, 180.f, 45.f), P.Cloth);
	Map.Lamp(FVector(250.f, 250.f, 300.f), Cold, 16.f, 600.f);
	Map.Lamp(FVector(-300.f, 250.f, 300.f), Cold, 12.f, 550.f);
	Map.Lamp(FVector(800.f, 250.f, 300.f), Cold, 12.f, 550.f);

	Map.Prop(TEXT("Prop_WestGrille"), FVector(0.f, 175.f, 95.f), FVector(12.f, 325.f, 105.f), P.Metal, LOCTEXT("WestGrille", "Speak through the west grille"), TEXT("TovanGrille"), { StageDone(PrisonBreak, TEXT("Cells"), true) });
	Map.Prop(TEXT("Prop_EastGrille"), FVector(488.f, 175.f, 95.f), FVector(500.f, 325.f, 105.f), P.Metal, LOCTEXT("EastGrille", "Speak through the east grille"), TEXT("SellaGrille"), { StageDone(PrisonBreak, TEXT("Cells"), true) });
	Map.Prop(TEXT("Prop_Guard"), FVector(355.f, 490.f, 125.f), FVector(410.f, 500.f, 165.f), P.Hazard, LOCTEXT("Guard", "Answer the guard"), TEXT("CellGuard"), { AtStage(Questioned, TEXT("Cell")) });
	Map.Prop(TEXT("Prop_Soldiers"), FVector(430.f, 490.f, 125.f), FVector(490.f, 500.f, 165.f), P.Metal, LOCTEXT("Soldiers", "Call across the corridor"), TEXT("SoldiersSlot"), { Choosing });
	Map.Prop(TEXT("Prop_Vent"), FVector(365.f, 0.f, 40.f), FVector(395.f, 10.f, 110.f), P.Metal, LOCTEXT("Vent", "Look at the loose vent cover"), TEXT("ServiceVent"), { Choosing });
	Map.Prop(TEXT("Prop_CellControls"), FVector(50.f, 488.f, 100.f), FVector(115.f, 500.f, 180.f), P.GlowGreen, LOCTEXT("Controls", "Slice the cell controls"), TEXT("CellControls"), { AtStage(PrisonBreak, TEXT("Criminal_Controls")) });
	Map.Npc(TEXT("Tovan"), FVector2D(-170.f, 250.f), 0.f, KeizarTovanColour, { Flagged(TEXT("KeizarRoute_JediPrisoner"), true) }, {});
	Map.Npc(TEXT("Sella"), FVector2D(680.f, 250.f), 180.f, KeizarSellaColour, { StageDone(PrisonBreak, TEXT("Criminal_Controls"), true) }, {});

	// --- Cell block corridor ---
	Map.Deck(TEXT("Block"), FVector2D(-650.f, 550.f), FVector2D(1150.f, 950.f), 320.f);
	Map.WallY(TEXT("Block_North"), 900.f, -600.f, 1100.f, 320.f, { -325.f, 250.f, 1000.f }, 200.f, 250.f);
	Map.WallX(TEXT("Block_West"), -650.f, 500.f, 950.f, 320.f, 725.f, 200.f, 250.f);
	Map.WallX(TEXT("Block_East"), 1100.f, 500.f, 950.f, 320.f, 725.f, 200.f, 250.f);
	Map.Door(TEXT("Exit_Hangar"), FVector(-425.f, 910.f, 0.f), FVector(-225.f, 940.f, 250.f), FVector(-195.f, 0.f, 0.f), { ByCooperation });
	Map.Door(TEXT("Exit_Service"), FVector(-640.f, 625.f, 0.f), FVector(-610.f, 825.f, 250.f), FVector(0.f, 0.f, 245.f), { StageDone(PrisonBreak, TEXT("Jedi_Guards")) });
	Map.Door(TEXT("Exit_LowerDecks"), FVector(1110.f, 625.f, 0.f), FVector(1140.f, 825.f, 250.f), FVector(0.f, 0.f, 245.f), { SellaFree });
	Map.Door(TEXT("Exit_Cargo"), FVector(900.f, 910.f, 0.f), FVector(1100.f, 940.f, 250.f), FVector(-195.f, 0.f, 0.f), { SoldiersFree });
	Map.Door(TEXT("Door_Soldiers"), FVector(150.f, 910.f, 0.f), FVector(350.f, 940.f, 250.f), FVector(-195.f, 0.f, 0.f), { SoldiersFree });
	for (const float X : { -350.f, 250.f, 850.f })
	{
		Map.Lamp(FVector(X, 725.f, 295.f), Sodium, 20.f, 650.f);
	}

	// --- Soldiers' cell, across the corridor ---
	Map.Deck(TEXT("Barracks"), FVector2D(-100.f, 950.f), FVector2D(600.f, 1450.f), 320.f);
	Map.WallX(TEXT("Barracks_West"), -150.f, 950.f, 1500.f, 320.f);
	Map.WallX(TEXT("Barracks_East"), 600.f, 950.f, 1500.f, 320.f);
	Map.WallY(TEXT("Barracks_North"), 1450.f, -100.f, 600.f, 320.f);
	Map.Lamp(FVector(250.f, 1200.f, 300.f), Cold, 14.f, 600.f);
	Map.Npc(TEXT("RepublicSergeant"), FVector2D(250.f, 1130.f), -90.f, SoldierColour, { StageDone(PrisonBreak, TEXT("Republic_Free"), true) }, {});
	for (const FVector2D& Post : { FVector2D(60.f, 1250.f), FVector2D(420.f, 1280.f), FVector2D(200.f, 1360.f) })
	{
		Map.Npc(TEXT("RepublicSoldier"), Post, -90.f, SoldierColour, { StageDone(PrisonBreak, TEXT("Republic_Free"), true) }, {});
	}

	// --- Interrogation room, two decks up ---
	Map.Deck(TEXT("Questions"), FVector2D(5000.f, 0.f), FVector2D(5700.f, 600.f), 350.f);
	Map.WallX(TEXT("Questions_West"), 4950.f, -50.f, 650.f, 350.f);
	Map.WallX(TEXT("Questions_East"), 5700.f, -50.f, 650.f, 350.f);
	Map.WallY(TEXT("Questions_South"), -50.f, 5000.f, 5700.f, 350.f);
	Map.WallY(TEXT("Questions_North"), 600.f, 5000.f, 5700.f, 350.f);
	Map.Box(TEXT("Questions_Table"), FVector(5290.f, 180.f, 0.f), FVector(5380.f, 420.f, 76.f), P.Black);
	Map.Box(TEXT("Questions_Strip"), FVector(5694.f, 60.f, 250.f), FVector(5700.f, 540.f, 256.f), P.GlowRed);
	Map.Lamp(FVector(5330.f, 300.f, 320.f), FLinearColor(1.f, 0.9f, 0.8f), 26.f, 800.f);
	Map.Marker(TEXT("Keizar.ToInterrogation"), FVector2D(5130.f, 300.f), 0.f);
	Map.Marker(TEXT("Keizar.ToCell"), FVector2D(250.f, 300.f), 90.f);
	Map.Npc(TEXT("Vorun"), FVector2D(5470.f, 260.f), 180.f, FLinearColor(0.09f, 0.03f, 0.04f), {}, { { { AtStage(Questioned, TEXT("Questions")) }, TEXT("Interrogation") } });
	Map.Npc(TEXT("Nira"), FVector2D(5560.f, 450.f), 200.f, FLinearColor(0.2f, 0.05f, 0.1f), {}, {});

	// --- Route A: under escort, north to the hangar ---
	Map.Deck(TEXT("Escort"), FVector2D(-450.f, 950.f), FVector2D(-200.f, 2450.f), 300.f, FVector2D(0.f, 5.f));
	Map.WallX(TEXT("Escort_West"), -500.f, 950.f, 2450.f, 300.f);
	Map.WallX(TEXT("Escort_East"), -200.f, 1450.f, 2450.f, 300.f);
	Map.Lamp(FVector(-325.f, 1300.f, 280.f), Sodium, 16.f, 650.f);
	Map.Lamp(FVector(-325.f, 1950.f, 280.f), Sodium, 16.f, 650.f);
	Map.Deck(TEXT("Hangar"), FVector2D(-1700.f, 2450.f), FVector2D(500.f, 3750.f), 700.f);
	Map.WallY(TEXT("Hangar_South"), 2400.f, -1750.f, 550.f, 700.f, { -325.f }, 250.f, 260.f);
	Map.WallX(TEXT("Hangar_West"), -1750.f, 2450.f, 3750.f, 700.f);
	Map.WallX(TEXT("Hangar_East"), 500.f, 2450.f, 3750.f, 700.f);
	Map.WallY(TEXT("Hangar_North"), 3750.f, -1750.f, 550.f, 700.f, { -600.f }, 1500.f, 560.f);
	Map.Box(TEXT("Hangar_Field"), FVector(-1350.f, 3770.f, 0.f), FVector(150.f, 3774.f, 560.f), P.Glass);
	AddBoat(Map, TEXT("Shuttle_Escort"), FVector2D(-900.f, 3250.f), 700.f, P.Hull);
	for (const float X : { -1200.f, 0.f }) { Map.Lamp(FVector(X, 3050.f, 640.f), Cold, 70.f, 1700.f); }
	Map.Npc(TEXT("EscortOfficer"), FVector2D(250.f, 740.f), -90.f, GuardColour, { Flagged(TEXT("Gave_Resolute_Plans_To_Sith")), Choosing }, { { {}, TEXT("EscortOffer") } });
	Map.Npc(TEXT("EscortOfficer"), FVector2D(-420.f, 2850.f), -90.f, GuardColour, { ByCooperation, Flagged(TEXT("Escort_Disabled"), true) }, { { { AtStage(PrisonBreak, TEXT("Coop_Hangar")) }, TEXT("EscortHangar") } });
	Map.Switch(TEXT("Prop_Beacon"), FVector(180.f, 2480.f, 0.f), FVector(330.f, 2560.f, 115.f), P.GlowGreen, LOCTEXT("Beacon", "Use the stolen keycard"), TEXT("Keizar.BeaconRemoved"), { AtStage(PrisonBreak, TEXT("Coop_Beacon")) });
	Map.Switch(TEXT("Prop_BoardShuttle"), FVector(-700.f, 3090.f, 50.f), FVector(-600.f, 3118.f, 200.f), P.GlowWhite, LOCTEXT("BoardShuttle", "Board the shuttle"), TEXT("Keizar.Coop.Boarded"), { AtStage(PrisonBreak, TEXT("Coop_Shuttle")) });

	// --- Route C: with Tovan, west along the service deck ---
	const FName Guard(TEXT("CellGuard"));
	const FName Gunner(TEXT("CellGunner"));
	const FName Soldier(TEXT("RepublicSoldier"));
	Map.Navigation(FVector(-3850.f, 0.f, -50.f), FVector(1150.f, 1450.f, 300.f));
	Map.Fight(TEXT("Encounter.Keizar.CellBlock"), AtStage(PrisonBreak, TEXT("Jedi_Guards")), {
		Map.At(Guard, 120.f, 760.f, 180.f), Map.At(Guard, 620.f, 720.f, 180.f), Map.At(Guard, -430.f, 800.f, 0.f),
		Map.At(TEXT("Tovan"), -300.f, 640.f, 0.f) })->bExplainsControls = true;
	Map.Deck(TEXT("Service"), FVector2D(-2650.f, 550.f), FVector2D(-650.f, 900.f), 320.f);
	Map.WallY(TEXT("Service_South"), 500.f, -2650.f, -650.f, 320.f);
	Map.WallY(TEXT("Service_North"), 900.f, -2650.f, -650.f, 320.f);
	for (const float X : { -1000.f, -1650.f, -2300.f }) { Map.Lamp(FVector(X, 725.f, 295.f), Sodium, 18.f, 700.f); }
	Map.Box(TEXT("Service_Crate"), FVector(-1400.f, 560.f, 0.f), FVector(-1280.f, 680.f, 120.f), P.Hazard);
	Map.Box(TEXT("Service_Crate"), FVector(-2000.f, 780.f, 0.f), FVector(-1880.f, 890.f, 120.f), P.Hazard);
	Map.Fight(TEXT("Encounter.Keizar.ServiceDeck"), AtStage(PrisonBreak, TEXT("Jedi_Deck")), {
		Map.At(Guard, -1250.f, 780.f, 0.f), Map.At(Gunner, -1750.f, 660.f, 0.f), Map.At(Guard, -2250.f, 760.f, 0.f),
		Map.At(TEXT("Tovan"), -500.f, 640.f, 180.f) })->bAlert = false;
	Map.Deck(TEXT("ServiceBay"), FVector2D(-3800.f, 100.f), FVector2D(-2650.f, 1400.f), 550.f);
	Map.WallX(TEXT("ServiceBay_East"), -2700.f, 50.f, 1450.f, 550.f, 725.f, 260.f, 270.f);
	Map.WallX(TEXT("ServiceBay_West"), -3850.f, 50.f, 1450.f, 550.f);
	Map.WallY(TEXT("ServiceBay_South"), 50.f, -3800.f, -2700.f, 550.f);
	Map.WallY(TEXT("ServiceBay_North"), 1400.f, -3800.f, -2700.f, 550.f);
	AddBoat(Map, TEXT("Shuttle_Service"), FVector2D(-3350.f, 725.f), 500.f, P.Hull);
	Map.Lamp(FVector(-3200.f, 725.f, 500.f), Cold, 55.f, 1300.f);

	Map.Npc(TEXT("Tovan"), FVector2D(-2900.f, 480.f), 45.f, KeizarTovanColour, { AtStage(PrisonBreak, TEXT("Jedi_Shuttle")) }, {});
	Map.Switch(TEXT("Prop_BoardService"), FVector(-3300.f, 565.f, 50.f), FVector(-3200.f, 593.f, 200.f), P.GlowWhite, LOCTEXT("BoardService", "Board the service shuttle with Tovan"), TEXT("Keizar.Jedi.Boarded"), { AtStage(PrisonBreak, TEXT("Jedi_Shuttle")) });

	// --- Route D: with Sella, east and unseen through the lower decks ---
	Map.Deck(TEXT("Lower"), FVector2D(1150.f, 250.f), FVector2D(3350.f, 1250.f), 350.f);
	Map.WallY(TEXT("Lower_South"), 200.f, 1150.f, 3350.f, 350.f);
	Map.WallY(TEXT("Lower_North"), 1250.f, 1150.f, 3350.f, 350.f);
	Map.WallX(TEXT("Lower_WestA"), 1100.f, 200.f, 500.f, 350.f);
	Map.WallX(TEXT("Lower_WestB"), 1100.f, 950.f, 1300.f, 350.f);
	Map.WallX(TEXT("Lower_East"), 3300.f, 250.f, 1250.f, 350.f, 725.f, 200.f, 250.f);
	for (const FBox2D& Stack : { FBox2D(FVector2D(1500.f, 480.f), FVector2D(1680.f, 900.f)), FBox2D(FVector2D(2010.f, 250.f), FVector2D(2230.f, 670.f)), FBox2D(FVector2D(2050.f, 850.f), FVector2D(2270.f, 1250.f)), FBox2D(FVector2D(2600.f, 520.f), FVector2D(2780.f, 930.f)) })
	{
		Map.Box(TEXT("Lower_Stack"), FVector(Stack.Min, 0.f), FVector(Stack.Max, 240.f), P.Hazard);
	}
	for (const float X : { 1400.f, 2140.f, 2900.f }) { Map.Lamp(FVector(X, 750.f, 320.f), Sodium, 16.f, 800.f); }
	Map.Watcher(FVector(1900.f, 400.f, 0.f), 90.f, FVector2D(0.f, 700.f), FVector2D(1230.f, 725.f), 0.f, { AtStage(PrisonBreak, TEXT("Criminal_Decks")) });
	Map.Watcher(FVector(2430.f, 1100.f, 0.f), -90.f, FVector2D(0.f, -700.f), FVector2D(1230.f, 725.f), 0.f, { AtStage(PrisonBreak, TEXT("Criminal_Decks")) });
	Map.Trigger(TEXT("Keizar.LowerDeckCrossed"), FVector(2980.f, 250.f, 0.f), FVector(3290.f, 1250.f, 300.f));
	Map.Npc(TEXT("Sella"), FVector2D(980.f, 640.f), 0.f, KeizarSellaColour, { AtStage(PrisonBreak, TEXT("Criminal_Decks")) }, {});
	Map.Npc(TEXT("Sella"), FVector2D(3190.f, 960.f), 0.f, KeizarSellaColour, { AtStage(PrisonBreak, TEXT("Criminal_Hatch")) }, {});
	Map.Npc(TEXT("Sella"), FVector2D(3480.f, 960.f), 0.f, KeizarSellaColour, { AtStage(PrisonBreak, TEXT("Criminal_Boat")) }, {});
	Map.Prop(TEXT("Prop_Hatch"), FVector(3288.f, 520.f, 100.f), FVector(3300.f, 590.f, 180.f), P.GlowGreen, LOCTEXT("Hatch", "Slice the smuggling hatch"), TEXT("SmugglingHatch"), { AtStage(PrisonBreak, TEXT("Criminal_Hatch")) });
	Map.Door(TEXT("Door_Hatch"), FVector(3310.f, 625.f, 0.f), FVector(3340.f, 825.f, 250.f), FVector(0.f, -195.f, 0.f), { StageDone(PrisonBreak, TEXT("Criminal_Hatch")) });
	Map.Deck(TEXT("BoatBay"), FVector2D(3350.f, 250.f), FVector2D(4300.f, 1150.f), 420.f);
	Map.Box(TEXT("BoatBay_Header"), FVector(3300.f, 200.f, 400.f), FVector(3350.f, 1200.f, 470.f), P.Stone);
	Map.WallX(TEXT("BoatBay_East"), 4300.f, 200.f, 1200.f, 420.f);
	Map.WallY(TEXT("BoatBay_South"), 200.f, 3350.f, 4300.f, 420.f);
	Map.WallY(TEXT("BoatBay_North"), 1150.f, 3350.f, 4300.f, 420.f);
	AddBoat(Map, TEXT("Boat_Sella"), FVector2D(3900.f, 725.f), 380.f, P.Cloth);
	Map.Lamp(FVector(3700.f, 725.f, 390.f), Cold, 40.f, 1000.f);
	Map.Switch(TEXT("Prop_BoardBoat"), FVector(3930.f, 565.f, 50.f), FVector(4030.f, 593.f, 200.f), P.GlowWhite, LOCTEXT("BoardBoat", "Board the boat with Sella"), TEXT("Keizar.Criminal.Boarded"), { AtStage(PrisonBreak, TEXT("Criminal_Boat")) });

	// --- Route E: with the soldiers, north along the guarded cargo route ---
	Map.Navigation(FVector(600.f, 900.f, -50.f), FVector(1850.f, 4550.f, 300.f));
	Map.Fight(TEXT("Encounter.Keizar.Keys"), AtStage(PrisonBreak, TEXT("Republic_Keys")), { Map.At(Guard, 250.f, 800.f, -90.f) })->bExplainsControls = true;
	Map.Switch(TEXT("Prop_SoldiersLock"), FVector(380.f, 888.f, 100.f), FVector(440.f, 900.f, 170.f), P.GlowGreen, LOCTEXT("Unlock", "Unlock the soldiers' cell"), TEXT("Keizar.SoldiersFreed"), { AtStage(PrisonBreak, TEXT("Republic_Free")) });
	Map.Deck(TEXT("Cargo"), FVector2D(700.f, 950.f), FVector2D(1350.f, 3400.f), 420.f);
	// Where a higher room joins a lower one, the step above the door is closed, or the sun shines in.
	Map.Box(TEXT("Cargo_Header"), FVector(650.f, 900.f, 370.f), FVector(1400.f, 950.f, 470.f), P.Stone);
	Map.WallX(TEXT("Cargo_West"), 650.f, 950.f, 3400.f, 420.f);
	Map.WallX(TEXT("Cargo_East"), 1350.f, 1300.f, 3400.f, 420.f);
	Map.WallX(TEXT("Cargo_EastA"), 1350.f, 950.f, 1300.f, 420.f);
	Map.WallY(TEXT("Cargo_South"), 900.f, 1150.f, 1400.f, 420.f);
	for (const FVector2D& Crate : { FVector2D(720.f, 1500.f), FVector2D(1150.f, 1950.f), FVector2D(740.f, 2350.f), FVector2D(1140.f, 2850.f) })
	{
		Map.Box(TEXT("Cargo_Crate"), FVector(Crate, 0.f), FVector(Crate + FVector2D(190.f, 190.f), 170.f), P.Hazard);
	}
	for (const float Y : { 1300.f, 2000.f, 2700.f }) { Map.Lamp(FVector(1025.f, Y, 390.f), Sodium, 26.f, 900.f); }
	// Half of the guards stand along the route. The others are in the lifter bay and come when they hear the fight end.
	Map.Fight(TEXT("Encounter.Keizar.CargoRoute"), AtStage(PrisonBreak, TEXT("Republic_Cargo")), {
			Map.At(Guard, 1000.f, 1600.f, -90.f), Map.At(Gunner, 1040.f, 2200.f, -90.f), Map.At(Guard, 920.f, 2700.f, -90.f),
			Map.At(Soldier, 790.f, 1080.f, 90.f), Map.At(Soldier, 1230.f, 1090.f, 90.f), Map.At(Soldier, 1280.f, 1220.f, 90.f) },
		{ Map.At(Guard, 900.f, 3650.f, -90.f), Map.At(Guard, 1150.f, 3650.f, -90.f), Map.At(Gunner, 1025.f, 3750.f, -90.f) })->bAlert = false;
	Map.Deck(TEXT("LifterBay"), FVector2D(600.f, 3450.f), FVector2D(1800.f, 4500.f), 600.f);
	Map.WallY(TEXT("LifterBay_South"), 3400.f, 550.f, 1850.f, 600.f, { 1025.f }, 400.f, 300.f);
	Map.WallX(TEXT("LifterBay_West"), 550.f, 3450.f, 4550.f, 600.f);
	Map.WallX(TEXT("LifterBay_East"), 1800.f, 3450.f, 4550.f, 600.f);
	Map.WallY(TEXT("LifterBay_North"), 4500.f, 600.f, 1800.f, 600.f);
	AddBoat(Map, TEXT("Lifter"), FVector2D(1200.f, 4150.f), 800.f, P.Hazard);
	Map.Lamp(FVector(1200.f, 3850.f, 550.f), Cold, 60.f, 1400.f);
	Map.Switch(TEXT("Prop_BoardLifter"), FVector(1300.f, 3990.f, 50.f), FVector(1400.f, 4018.f, 200.f), P.GlowWhite, LOCTEXT("BoardLifter", "Board the cargo lifter with the soldiers"), TEXT("Keizar.Republic.Boarded"), { AtStage(PrisonBreak, TEXT("Republic_Lifter")) });

	Map.Npc(TEXT("RepublicSergeant"), FVector2D(1380.f, 3700.f), 180.f, SoldierColour, { AtStage(PrisonBreak, TEXT("Republic_Lifter")) }, {});
	Map.Npc(TEXT("RepublicSoldier"), FVector2D(1480.f, 3820.f), 180.f, SoldierColour, { AtStage(PrisonBreak, TEXT("Republic_Lifter")) }, {});
	Map.Npc(TEXT("RepublicSoldier"), FVector2D(740.f, 3760.f), 45.f, SoldierColour, { AtStage(PrisonBreak, TEXT("Republic_Lifter")) }, {});

	// --- Route B: alone, south through the vent. The hardest way out ---
	Map.Door(TEXT("Vent_Cover"), FVector(200.f, -40.f, 0.f), FVector(350.f, -20.f, CrouchClearance), FVector(-155.f, 0.f, 0.f), { ByStealth });
	Map.Box(TEXT("Crawl_Floor"), FVector(150.f, -500.f, -Thick), FVector(400.f, -50.f, 0.f), P.DarkStone);
	Map.Box(TEXT("Crawl_Roof"), FVector(150.f, -500.f, CrouchClearance), FVector(400.f, -50.f, CrouchClearance + Thick), P.DarkStone);
	Map.Box(TEXT("Crawl_West"), FVector(150.f, -500.f, 0.f), FVector(200.f, -50.f, CrouchClearance), P.Stone);
	Map.Box(TEXT("Crawl_East"), FVector(350.f, -500.f, 0.f), FVector(400.f, -50.f, CrouchClearance), P.Stone);

	Map.Deck(TEXT("Alley"), FVector2D(-1700.f, -950.f), FVector2D(1700.f, -500.f), 300.f);
	Map.WallY(TEXT("Alley_North"), -550.f, -1700.f, 1700.f, 300.f, { 275.f }, 150.f, CrouchClearance);
	Map.WallY(TEXT("Alley_South"), -950.f, -1700.f, 1700.f, 300.f, { 1000.f }, 200.f, 250.f);
	Map.WallX(TEXT("Alley_West"), -1750.f, -950.f, -500.f, 300.f);
	Map.WallX(TEXT("Alley_East"), 1700.f, -950.f, -500.f, 300.f);
	for (const FBox2D& Duct : { FBox2D(FVector2D(-330.f, -900.f), FVector2D(-230.f, -740.f)), FBox2D(FVector2D(-900.f, -710.f), FVector2D(-800.f, -550.f)), FBox2D(FVector2D(620.f, -900.f), FVector2D(720.f, -740.f)) })
	{
		Map.Box(TEXT("Alley_Duct"), FVector(Duct.Min, 0.f), FVector(Duct.Max, 300.f), P.Metal);
	}
	for (const float X : { -1400.f, -550.f, 275.f, 1200.f }) { Map.Lamp(FVector(X, -725.f, 275.f), Cold, 7.f, 550.f); }

	const FSpectreCondition CamerasOn = AtStage(PrisonBreak, TEXT("Solo_Cameras"));
	const FVector2D VentMouth(275.f, -640.f);
	ASpectreWatcher* CameraA = Map.Watcher(FVector(-560.f, -570.f, 250.f), -45.f, FVector2D::ZeroVector, VentMouth, 180.f, { CamerasOn });
	CameraA->SweepDegrees = 40.f;
	CameraA->SweepSeconds = 7.f;
	CameraA->Range = 620.f;
	ASpectreWatcher* CameraB = Map.Watcher(FVector(-1250.f, -570.f, 250.f), -45.f, FVector2D::ZeroVector, VentMouth, 180.f, { CamerasOn });
	CameraB->SweepDegrees = 40.f;
	CameraB->SweepSeconds = 8.f;
	CameraB->Range = 560.f;
	Map.Switch(TEXT("Prop_CameraJunction"), FVector(-1700.f, -780.f, 80.f), FVector(-1670.f, -680.f, 190.f), P.GlowGreen, LOCTEXT("Junction", "Disable the cameras"), TEXT("Keizar.CamerasDisabled"), { CamerasOn });
	// Paces outside the guard room, and never sees as far as the vent.
	Map.Watcher(FVector(1000.f, -640.f, 0.f), 0.f, FVector2D(600.f, 0.f), VentMouth, 180.f, { ByStealth })->Range = 620.f;

	// Guard room: one bored guard and the credentials.
	Map.Deck(TEXT("GuardRoom"), FVector2D(600.f, -1650.f), FVector2D(1400.f, -950.f), 300.f);
	Map.WallX(TEXT("GuardRoom_West"), 550.f, -1650.f, -950.f, 300.f);
	Map.WallX(TEXT("GuardRoom_East"), 1400.f, -1650.f, -950.f, 300.f);
	Map.Box(TEXT("GuardRoom_Desk"), FVector(1080.f, -1330.f, 0.f), FVector(1240.f, -1250.f, 90.f), P.Metal);
	Map.Lamp(FVector(1000.f, -1300.f, 280.f), Sodium, 14.f, 700.f);
	// Whoever he catches starts again behind the duct, out of his sight and out of the patrol's.
	ASpectreWatcher* DeskGuard = Map.Watcher(FVector(1300.f, -1200.f, 0.f), 200.f, FVector2D::ZeroVector, FVector2D(560.f, -850.f), 60.f, { ByStealth });
	DeskGuard->SweepDegrees = 75.f;
	DeskGuard->SweepSeconds = 10.f;
	// Not as far as the locker, so there is time to look around there.
	DeskGuard->Range = 540.f;
	Map.Switch(TEXT("Prop_Credentials"), FVector(610.f, -1600.f, 0.f), FVector(690.f, -1500.f, 180.f), P.Hazard, LOCTEXT("Credentials", "Steal the access credentials"), TEXT("Keizar.CredentialsStolen"), { AtStage(PrisonBreak, TEXT("Solo_Credentials")) });
	Map.Door(TEXT("Door_Gallery"), FVector(800.f, -1690.f, 0.f), FVector(1000.f, -1660.f, 250.f), FVector(-195.f, 0.f, 0.f), { StageDone(PrisonBreak, TEXT("Solo_Credentials")) });

	// The long gallery, walked by two patrols, and the skiff beyond it.
	Map.Deck(TEXT("Gallery"), FVector2D(600.f, -2800.f), FVector2D(3000.f, -1650.f), 400.f);
	Map.WallY(TEXT("Gallery_North"), -1700.f, 550.f, 3050.f, 400.f, { 900.f }, 200.f, 250.f);
	Map.WallY(TEXT("Gallery_South"), -2850.f, 550.f, 3050.f, 400.f);
	Map.WallX(TEXT("Gallery_West"), 550.f, -2800.f, -1700.f, 400.f);
	Map.WallX(TEXT("Gallery_East"), 3000.f, -2800.f, -1700.f, 400.f, -2250.f, 240.f, 260.f);
	for (const float X : { 1250.f, 1850.f, 2450.f })
	{
		Map.Box(TEXT("Gallery_Pier"), FVector(X, -2020.f, 0.f), FVector(X + 160.f, -1860.f, 400.f), P.Stone);
		Map.Box(TEXT("Gallery_Pier"), FVector(X, -2640.f, 0.f), FVector(X + 160.f, -2480.f, 400.f), P.Stone);
		Map.Lamp(FVector(X + 80.f, -2250.f, 370.f), Cold, 14.f, 800.f);
	}
	// Cover to wait behind: beside the door, and halfway between the two patrols.
	Map.Box(TEXT("Gallery_Screen"), FVector(1080.f, -1930.f, 0.f), FVector(1160.f, -1700.f, 400.f), P.Stone);
	Map.Box(TEXT("Gallery_Crates"), FVector(1850.f, -2170.f, 0.f), FVector(2060.f, -2090.f, 220.f), P.Hazard);
	Map.Box(TEXT("Gallery_Crates"), FVector(1800.f, -2410.f, 0.f), FVector(2010.f, -2330.f, 220.f), P.Hazard);
	const FVector2D GalleryDoor(900.f, -1780.f);
	Map.Watcher(FVector(1550.f, -1800.f, 0.f), -90.f, FVector2D(0.f, -900.f), GalleryDoor, -90.f, { ByStealth });
	Map.Watcher(FVector(2230.f, -2700.f, 0.f), 90.f, FVector2D(0.f, 900.f), GalleryDoor, -90.f, { ByStealth });
	Map.Deck(TEXT("SkiffBay"), FVector2D(3050.f, -2700.f), FVector2D(3900.f, -1800.f), 420.f);
	Map.Box(TEXT("SkiffBay_Header"), FVector(3000.f, -2850.f, 400.f), FVector(3050.f, -1650.f, 470.f), P.Stone);
	Map.WallX(TEXT("SkiffBay_East"), 3900.f, -2750.f, -1750.f, 420.f);
	Map.WallY(TEXT("SkiffBay_South"), -2750.f, 3050.f, 3900.f, 420.f);
	Map.WallY(TEXT("SkiffBay_North"), -1800.f, 3050.f, 3900.f, 420.f);
	AddBoat(Map, TEXT("Skiff"), FVector2D(3520.f, -2250.f), 320.f, P.Metal);
	Map.Lamp(FVector(3400.f, -2250.f, 390.f), Cold, 40.f, 1000.f);
	Map.Switch(TEXT("Prop_BoardSkiff"), FVector(3560.f, -2410.f, 50.f), FVector(3660.f, -2382.f, 200.f), P.GlowWhite, LOCTEXT("BoardSkiff", "Board the maintenance skiff"), TEXT("Keizar.Solo.Boarded"), { AtStage(PrisonBreak, TEXT("Solo_Skiff")) });

	return Map.Save();
}

/** An antechamber and the round-table room above Coruscant where the Council sits (GDD 4.1). */
bool SpectreGreybox::BuildCouncilChamber(const FPalette& P)
{
	FStageMap Map(TEXT("/Game/Levels/Coruscant/L_CouncilChamber"), P);
	Map.Daylight(FRotator(-24.f, 152.f, 0.f));
	Map.Start(FVector2D(-850.f, 0.f), 0.f);

	Map.Deck(TEXT("Ante"), FVector2D(-1000.f, -350.f), FVector2D(0.f, 350.f), 450.f);
	Map.WallX(TEXT("Ante_West"), -1050.f, -400.f, 400.f, 450.f);
	Map.WallY(TEXT("Ante_South"), -400.f, -1000.f, 0.f, 450.f);
	Map.WindowWallY(TEXT("Ante_North"), 350.f, -1000.f, 0.f, 450.f, 250.f);
	Map.Lamp(FVector(-500.f, 0.f, 400.f), FLinearColor(1.f, 0.86f, 0.66f), 40.f, 1000.f);

	Map.Deck(TEXT("Chamber"), FVector2D(-50.f, -900.f), FVector2D(1850.f, 900.f), 700.f);
	Map.WallX(TEXT("Chamber_West"), -50.f, -900.f, 900.f, 700.f, 0.f, 300.f, 340.f);
	Map.WallX(TEXT("Chamber_East"), 1800.f, -900.f, 900.f, 700.f);
	Map.WindowWallY(TEXT("Chamber_South"), -950.f, -50.f, 1850.f, 700.f, 300.f);
	Map.WindowWallY(TEXT("Chamber_North"), 900.f, -50.f, 1850.f, 700.f, 300.f);
	Map.Column(TEXT("Chamber_Ring"), FVector2D(900.f, 0.f), 620.f, 0.f, 6.f, P.Bronze);
	Map.Column(TEXT("Chamber_Inlay"), FVector2D(900.f, 0.f), 540.f, 0.f, 8.f, P.Stone);
	Map.Lamp(FVector(900.f, 0.f, 620.f), FLinearColor(1.f, 0.9f, 0.76f), 80.f, 1800.f);

	// Eleven masters and an empty seat, which was Talia's.
	for (int32 Seat = 0; Seat < 12; ++Seat)
	{
		const float Angle = -150.f + 300.f * Seat / 11.f;
		const FVector2D Place = FVector2D(900.f, 0.f) + FVector2D(FMath::Cos(FMath::DegreesToRadians(Angle)), FMath::Sin(FMath::DegreesToRadians(Angle))) * 640.f;
		Map.Column(TEXT("Seat"), Place, 110.f, 0.f, 46.f, P.DarkStone);
		if (Seat != 3 && Seat != 5 && Seat != 6)
		{
			Map.Npc(TEXT("CouncilMaster"), FVector2D(900.f, 0.f) + (Place - FVector2D(900.f, 0.f)) * 0.86f, Angle + 180.f, CouncilColour, {}, {});
		}
	}
	// He goes to Korriban with the fleet, and does not come back to this room.
	const FName Investigation(TEXT("M8_1_ReturnToCoruscant"));
	const FName Valley(TEXT("M8_3a_RedValley"));
	Map.Npc(TEXT("Rhyne"), FVector2D(1330.f, -70.f), 180.f, FLinearColor(0.55f, 0.5f, 0.42f), { StageDone(Valley, TEXT("Muster"), true) }, {
		{ { AtStage(Council, TEXT("Report")) }, TEXT("CouncilDebrief") },
		{ { Condition(ESpectreConditionType::QuestCompleted, Investigation) }, TEXT("RhyneCouncil") } });
	Map.Npc(TEXT("CouncilMaster"), FVector2D(1330.f, 110.f), 180.f, CouncilColour, {}, { { { AtStage(TEXT("M10_1_EmptyChair"), TEXT("Report")) }, TEXT("ChairReport") }, { { StageDone(Valley, TEXT("LastStand")) }, TEXT("CouncilAfterWar") } });
	Map.Prop(TEXT("Prop_Terminal"), FVector(-985.f, 230.f, 0.f), FVector(-915.f, 300.f, 150.f), P.Black, NSLOCTEXT("SpectreGreybox", "Terminal", "Use the travel terminal"), TEXT("TravelReturn"), { Condition(ESpectreConditionType::QuestCompleted, Investigation) });
	Map.Npc(TEXT("Mira"), FVector2D(-420.f, 210.f), 200.f, FLinearColor(0.42f, 0.46f, 0.4f), { AtStage(Council, TEXT("Report")) }, { { {}, TEXT("MiraAntechamber") } });
	FilmJediEnding(Map);
	return Map.Save();
}

#undef LOCTEXT_NAMESPACE
