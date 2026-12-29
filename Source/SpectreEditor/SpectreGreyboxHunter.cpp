// Star Wars: The Spectre - greybox levels for the names on the Dead Register (GDD 10.5). Nobody comes along.

#include "SpectreGreyboxRooms.h"
#include "Story/SpectreGameplayTags.h"

#define LOCTEXT_NAMESPACE "SpectreGreyboxHunter"

/** An abandoned listening post on the ice, with a mast on top and four voices below. */
bool SpectreGreybox::BuildListeningPost(const FPalette& P)
{
	const FName Quest(TEXT("R1_BrokenSquadron"));
	const FLinearColor Ice(0.6f, 0.8f, 1.f);
	const FLinearColor Set(1.f, 0.55f, 0.25f);
	FRoomMap Map(TEXT("/Game/Levels/Hunter/L_ListeningPost"), P);
	Map.Daylight(FRotator(-7.f, 205.f, 0.f));
	Map.Start(FVector2D(-2700.f, 0.f), 0.f);
	Map.Navigation(FVector(-2900.f, -1300.f, -50.f), FVector(2100.f, 1300.f, 300.f));

	Map.Room(TEXT("Ice"), FVector2D(-2850.f, -900.f), FVector2D(-1300.f, 900.f), 110.f, { { ESide::East, 0.f, 260.f, 300.f } }, {}, false);
	Map.Box(TEXT("Post_Front"), FVector(-1290.f, -900.f, 110.f), FVector(-1255.f, -130.f, 380.f), P.Metal);
	Map.Box(TEXT("Post_Front"), FVector(-1290.f, 130.f, 110.f), FVector(-1255.f, 900.f, 380.f), P.Metal);
	for (int32 Ridge = 0; Ridge < 10; ++Ridge) { const float Angle = FMath::DegreesToRadians(36.f * Ridge); Map.Column(TEXT("Ridge"), FVector2D(-1000.f, 0.f) + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * (6400.f + 600.f * (Ridge % 3)), 2600.f, -900.f, 240.f + 260.f * (Ridge % 4), P.GlowWhite); }
	Map.Ship(TEXT("Ship"), FVector2D(-2550.f, 620.f), 340.f, P.Black, 200.f);
	Map.Prop(TEXT("Prop_Ship"), FVector(-2700.f, 420.f, 0.f), FVector(-2580.f, 450.f, 190.f), P.GlowGreen, LOCTEXT("Ship", "Board your ship"), TEXT("PostExit"), {});
	Map.Trigger(TEXT("Post.Arrived"), FVector(-2850.f, -400.f, 0.f), FVector(-2300.f, 400.f, 250.f));
	Map.Lamp(FVector(-1450.f, 0.f, 330.f), Set, 14.f, 900.f);
	// His light, a long way out. When it goes out it stays out.
	Map.LampWhen(FVector(-3900.f, -2600.f, 120.f), FLinearColor(1.f, 0.2f, 0.1f), 60.f, 900.f, { Flagged(TEXT("Rusk_TooLate"), true) });
	Map.Box(TEXT("Capsule"), FVector(-4000.f, -2700.f, -60.f), FVector(-3800.f, -2500.f, 90.f), P.Metal);

	Map.Room(TEXT("Radio"), FVector2D(-1250.f, -500.f), FVector2D(-350.f, 500.f), 320.f, { { ESide::West, 0.f, 260.f, 300.f }, { ESide::East, 0.f, 220.f, 270.f } });
	Map.Lamps({ FVector2D(-800.f, 0.f) }, 280.f, Set, 9.f, 760.f);
	Map.Box(TEXT("Radio_Desk"), FVector(-900.f, 380.f, 0.f), FVector(-600.f, 490.f, 85.f), P.Black);
	Map.Prop(TEXT("Prop_Set"), FVector(-820.f, 400.f, 85.f), FVector(-680.f, 470.f, 140.f), P.GlowOrange, LOCTEXT("Set", "Answer the set"), TEXT("PostTalven"), { AtStage(Quest, TEXT("Jammer")), Flagged(TEXT("Rusk_TooLate"), true) });

	// The way up to the mast goes round by the back: two rooms, and a jump of steam that has never been mended.
	Map.Room(TEXT("Back"), FVector2D(-300.f, -900.f), FVector2D(900.f, 900.f), 320.f, { { ESide::West, 0.f, 220.f, 270.f }, { ESide::East, 600.f, 200.f, 260.f }, { ESide::East, -600.f, 240.f, 270.f } });
	Map.Lamps({ FVector2D(100.f, -500.f), FVector2D(100.f, 500.f), FVector2D(650.f, 0.f) }, 280.f, Ice, 8.f, 760.f);
	for (const float Y : { -260.f, 260.f }) { Map.Box(TEXT("Back_Racks"), FVector(-60.f, Y - 40.f, 0.f), FVector(560.f, Y + 40.f, 210.f), P.Black); }
	Map.Hazard(FVector2D(620.f, 420.f), FVector2D(860.f, 780.f), {}, 0.f, 10.f);
	const TArray<FSpectreCondition> Dark = { AtStage(Quest, TEXT("Power")) };
	Map.Clue(TEXT("Prop_GeneratorNorth"), FVector(20.f, 840.f, 40.f), FVector(160.f, 896.f, 150.f), P.GlowOrange, LOCTEXT("Generator", "Start the generator"), TEXT("Post.GeneratorOn"), Dark);
	Map.Clue(TEXT("Prop_GeneratorSouth"), FVector(20.f, -896.f, 40.f), FVector(160.f, -840.f, 150.f), P.GlowOrange, LOCTEXT("Generator", "Start the generator"), TEXT("Post.GeneratorOn"), Dark);

	Map.Room(TEXT("Mast"), FVector2D(950.f, 300.f), FVector2D(1650.f, 900.f), 320.f, { { ESide::West, 600.f, 200.f, 260.f } }, {}, false);
	Map.Column(TEXT("Mast_Pole"), FVector2D(1350.f, 600.f), 60.f, 0.f, 1500.f, P.Metal);
	for (int32 Dish = 0; Dish < 4; ++Dish) { Map.Decor(TEXT("Mast_Dish"), FVector(1240.f, 540.f, 480.f + 260.f * Dish), FVector(1460.f, 660.f, 500.f + 260.f * Dish), P.Hull); }
	Map.Prop(TEXT("Prop_Jammer"), FVector(1290.f, 560.f, 60.f), FVector(1316.f, 640.f, 160.f), P.GlowRed, LOCTEXT("Jammer", "Switch off the jammer"), TEXT("PostJammer"), { AtStage(Quest, TEXT("Jammer")), Flagged(TEXT("Rusk_TooLate"), true) });
	ASpectreCountdown* Clock = Map.Spawn<ASpectreCountdown>(TEXT("Countdown_Rusk"), FVector(-800.f, 0.f, 300.f));
	Clock->Seconds = 120.f;
	Clock->WarningSeconds = 40.f;
	Clock->Warning = LOCTEXT("RuskWarning", "The light on the ice is getting weaker.");
	Clock->Flag = FGameplayTag::RequestGameplayTag(TEXT("Story.Rusk_TimeUp"));
	Clock->RunsWhile->Conditions = { AtStage(Quest, TEXT("Jammer")) };
	Clock->SetFolderPath(TEXT("Encounters"));
	Map.Scene(TEXT("PostTooLate"), { AtStage(Quest, TEXT("Jammer")), Flagged(TEXT("Rusk_TimeUp")), Flagged(TEXT("Rusk_TooLate"), true) });

	Map.Door(TEXT("Door_Lower"), FVector(910.f, -720.f, 0.f), FVector(940.f, -480.f, 270.f), FVector(0.f, 235.f, 0.f), { Flagged(TEXT("Post_Powered")) });
	Map.Room(TEXT("Lower"), FVector2D(950.f, -1200.f), FVector2D(2000.f, 0.f), 340.f, { { ESide::West, -600.f, 240.f, 270.f } });
	Map.Lamps({ FVector2D(1250.f, -600.f), FVector2D(1750.f, -600.f) }, 300.f, Set, 11.f, 760.f);
	for (const FVector2D& Bank : { FVector2D(1300.f, -950.f), FVector2D(1400.f, -280.f) }) { Map.Box(TEXT("Lower_Bank"), FVector(Bank - FVector2D(100.f, 45.f), 0.f), FVector(Bank + FVector2D(100.f, 45.f), 120.f), P.Black); }
	Map.Fight(TEXT("Encounter.Post.Team"), AtStage(Quest, TEXT("Team")), { Map.At(TEXT("ContractGun"), 1600.f, -300.f, 180.f), Map.At(TEXT("ContractBlade"), 1450.f, -650.f, 180.f), Map.At(TEXT("ContractGun"), 1650.f, -950.f, 180.f) }, { Map.At(TEXT("ContractBlade"), 1850.f, -500.f, 180.f) })->StartsIn = FBox(FVector(900.f, -1250.f, -50.f), FVector(2050.f, 50.f, 400.f));
	Map.Box(TEXT("Lower_Desk"), FVector(1900.f, -720.f, 0.f), FVector(1990.f, -480.f, 82.f), P.Rust);
	Map.Talker(TEXT("Varko"), FVector2D(1830.f, -600.f), 180.f, FLinearColor(0.16f, 0.17f, 0.2f), TEXT("PostVarko"), { AtStage(Quest, TEXT("Varko")), Flagged(TEXT("Varko_Met"), true) });
	Map.FightWhile(TEXT("Encounter.Post.Varko"), { AtStage(Quest, TEXT("Varko")), Flagged(TEXT("Varko_Met")) }, { Map.At(TEXT("VarkoSenn"), 1780.f, -600.f, 180.f) });
	Map.Talker(TEXT("Varko"), FVector2D(1750.f, -560.f), 180.f, FLinearColor(0.16f, 0.17f, 0.2f), TEXT("PostVarkoFate"), { AtStage(Quest, TEXT("Fate")) });
	return Map.Save();
}

/** Wrecks in rows. One of them is still warm. */
bool SpectreGreybox::BuildScrapyard(const FPalette& P)
{
	const FName Quest(TEXT("R2_LastFlight"));
	const FName Friends(TEXT("R5_OldFriends"));
	const FLinearColor Fire(1.f, 0.4f, 0.12f);
	const FLinearColor Dusk(0.7f, 0.6f, 0.8f);
	const FLinearColor Jacket(0.34f, 0.2f, 0.1f);
	FRoomMap Map(TEXT("/Game/Levels/Hunter/L_Scrapyard"), P);
	Map.Daylight(FRotator(-10.f, 100.f, 0.f));
	Map.Start(FVector2D(-2400.f, 0.f), 0.f);
	Map.Navigation(FVector(-2650.f, -1250.f, -50.f), FVector(2350.f, 1250.f, 300.f));
	Map.Room(TEXT("Yard"), FVector2D(-2600.f, -1200.f), FVector2D(700.f, 1200.f), 380.f, { { ESide::East, 0.f, 320.f, 320.f } }, {}, false);
	for (int32 Pile = 0; Pile < 12; ++Pile) { Map.Box(TEXT("Heap"), FVector(-3600.f + 640.f * Pile, (Pile % 2 ? 1500.f : -2700.f), -200.f), FVector(-3050.f + 640.f * Pile, (Pile % 2 ? 2700.f : -1500.f), 520.f + 230.f * ((Pile * 5) % 4)), Pile % 3 ? P.Rust : P.Hull); }
	Map.Prop(TEXT("Prop_Ship"), FVector(-2590.f, -420.f, 0.f), FVector(-2560.f, -280.f, 200.f), P.GlowGreen, LOCTEXT("Ship", "Board your ship"), TEXT("PostExit"), {});
	// She came down on her back.
	Map.Assembly(TEXT("Crash"), FVector(-1500.f, 520.f, 90.f), FRotator(8.f, 34.f, 168.f), { { FVector(-330.f, -120.f, -70.f), FVector(330.f, 120.f, 90.f), P.Hull }, { FVector(330.f, -70.f, -40.f), FVector(470.f, 70.f, 50.f), P.Glass }, { FVector(-300.f, -380.f, -20.f), FVector(-40.f, 380.f, 10.f), P.Metal } }, true);
	Map.Lamp(FVector(-1650.f, 380.f, 160.f), Fire, 26.f, 900.f);
	Map.Lamps({ FVector2D(-700.f, -600.f), FVector2D(200.f, 300.f) }, 340.f, Dusk, 20.f, 1100.f);
	for (const FVector2D& Row : { FVector2D(-900.f, -250.f), FVector2D(-350.f, 420.f), FVector2D(-250.f, -700.f), FVector2D(300.f, -260.f) }) { Map.Box(TEXT("Wreck"), FVector(Row - FVector2D(190.f, 90.f), 0.f), FVector(Row + FVector2D(190.f, 90.f), 230.f), P.Rust); }
	const TArray<FSpectreCondition> Finding = { AtStage(Quest, TEXT("Crash")) };
	const FSpectreCondition Juno = Flagged(TEXT("Passage_Juno"));
	const FSpectreCondition NotJuno = Flagged(TEXT("Passage_Juno"), true);
	Map.Npc(TEXT("Juno"), FVector2D(-1500.f, 200.f), -90.f, FLinearColor(0.36f, 0.2f, 0.1f), { AtStage(Quest, TEXT("Crash")), Juno }, { { {}, TEXT("ScrapPilot") } });
	Map.Npc(TEXT("DownedPilot"), FVector2D(-1500.f, 200.f), -90.f, FLinearColor(0.3f, 0.3f, 0.26f), { AtStage(Quest, TEXT("Crash")), NotJuno }, { { {}, TEXT("ScrapPilot") } });
	const TArray<FSpectreCondition> Listening = { AtStage(Quest, TEXT("Recorder")) };
	const FText Echo = LOCTEXT("Echo", "Listen");
	Map.Clue(TEXT("Prop_EchoFirst"), FVector(-900.f, -160.f, 90.f), FVector(-860.f, -146.f, 130.f), P.GlowRed, Echo, TEXT("Scrap.EchoFound"), Listening);
	Map.Clue(TEXT("Prop_EchoSecond"), FVector(-370.f, 316.f, 90.f), FVector(-330.f, 330.f, 130.f), P.GlowRed, Echo, TEXT("Scrap.EchoFound"), Listening);
	Map.Clue(TEXT("Prop_EchoThird"), FVector(280.f, -170.f, 90.f), FVector(320.f, -156.f, 130.f), P.GlowRed, Echo, TEXT("Scrap.EchoFound"), Listening);
	Map.DoorForAny(TEXT("Door_Shed"), FVector(710.f, -160.f, 0.f), FVector(740.f, 160.f, 320.f), FVector(0.f, 315.f, 0.f), { StageDone(Quest, TEXT("Recorder")) }, { StageDone(Friends, TEXT("Letters")) });

	const FBox InShed(FVector(700.f, -950.f, -50.f), FVector(2300.f, 950.f, 400.f));
	Map.Room(TEXT("Shed"), FVector2D(750.f, -900.f), FVector2D(2250.f, 900.f), 460.f, { { ESide::West, 0.f, 320.f, 320.f } });
	Map.Lamps({ FVector2D(1150.f, -300.f), FVector2D(1850.f, 300.f) }, 400.f, Fire, 16.f, 1000.f);
	Map.Ship(TEXT("Fighter"), FVector2D(1900.f, -520.f), 380.f, P.Black, 150.f);
	Map.Column(TEXT("Barrel"), FVector2D(1500.f, 420.f), 70.f, 0.f, 95.f, P.Hazard);
	for (const FVector2D& Crate : { FVector2D(1200.f, 480.f), FVector2D(1350.f, -480.f) }) { Map.Box(TEXT("Shed_Crate"), FVector(Crate - FVector2D(80.f, 80.f), 0.f), FVector(Crate + FVector2D(80.f, 80.f), 125.f), P.Metal); }
	Map.Fight(TEXT("Encounter.Scrap.Crew"), AtStage(Quest, TEXT("Crew")), { Map.At(TEXT("ContractBlade"), 1450.f, 100.f, 180.f), Map.At(TEXT("ContractGun"), 1750.f, 350.f, 180.f), Map.At(TEXT("QuarterBrute"), 1550.f, -150.f, 180.f) }, { Map.At(TEXT("ContractGun"), 2100.f, 0.f, 180.f) })->StartsIn = InShed;
	Map.Talker(TEXT("Kell"), FVector2D(1800.f, -60.f), 180.f, Jacket, TEXT("ScrapKell"), { AtStage(Quest, TEXT("Kell")), Flagged(TEXT("Kell_Met"), true) });
	Map.FightWhile(TEXT("Encounter.Scrap.Kell"), { AtStage(Quest, TEXT("Kell")), Flagged(TEXT("Kell_Met")) }, { Map.At(TEXT("KellRusk"), 1800.f, 0.f, 180.f) });
	Map.Talker(TEXT("Kell"), FVector2D(1700.f, 60.f), 180.f, Jacket, TEXT("ScrapKellFate"), { AtStage(Quest, TEXT("Fate")) });

	// Much later: four boxes round a lamp, and a pot of soup (GDD 12.1).
	const FSpectreCondition Settling = AtStage(TEXT("B4_NoLooseEnds"), TEXT("Targets"));
	const FSpectreCondition Sitting = Flagged(TEXT("Loose_SparedMet"), true);
	const FSpectreCondition Loud = Flagged(TEXT("Loose_SparedQuiet"), true);
	struct FGuest { const TCHAR* Who; const TCHAR* Fighter; FVector2D At; float Yaw; FLinearColor Colour; };
	const FGuest Guests[] = { { TEXT("Varko"), TEXT("VarkoLast"), { 1750.f, 250.f }, 180.f, { 0.3f, 0.26f, 0.2f } }, { TEXT("Kell"), TEXT("KellLast"), { 1560.f, 60.f }, 90.f, Jacket }, { TEXT("Marren"), TEXT("MarrenLast"), { 1560.f, 420.f }, -90.f, { 0.4f, 0.4f, 0.42f } }, { TEXT("Drel"), TEXT("DrelLast"), { 1880.f, 430.f }, -130.f, { 0.24f, 0.2f, 0.3f } } };
	TArray<FSpectreSpawn> First, Second;
	for (const FGuest& Guest : Guests)
	{
		const FSpectreCondition Lives = Condition(ESpectreConditionType::CharacterAlive, Guest.Who);
		Map.Npc(Guest.Who, Guest.At, Guest.Yaw, Guest.Colour, { Settling, Lives }, { { { Sitting }, TEXT("LooseSpared") }, { { Flagged(TEXT("Loose_SparedBeaten")) }, TEXT("LooseSparedEnd") } });
		(First.Num() < 2 ? First : Second).Add(Map.If(Lives, Map.At(Guest.Fighter, Guest.At.X + 200.f, Guest.At.Y, 180.f)));
	}
	First.Add(Map.If(Loud, Map.At(TEXT("ContractGun"), 2100.f, -200.f, 180.f)));
	Map.LooseEnd(TEXT("Spared"), First)->Waves.Add(FSpectreWave{ Second });
	Map.Scenery(TEXT("Soup"), FVector(1680.f, 220.f, 0.f), FVector(1730.f, 270.f, 42.f), P.GlowOrange, { Settling, Sitting });
	// For whoever has nobody left to look for.
	Map.Prop(TEXT("Prop_ColdLamp"), FVector(1960.f, 180.f, 0.f), FVector(2010.f, 230.f, 60.f), P.Rust, LOCTEXT("ColdLamp", "Look at the lamp and the four boxes"), TEXT("LooseSpared"), { Settling, Sitting });
	// Whoever came for a friend. There are three of them in the trade who do that kind of thing.
	Map.Fight(TEXT("Encounter.Scrap.Friends"), AtStage(Friends, TEXT("Hunt")), {
		Map.If(Flagged(TEXT("Friends_RosterVale")), Map.At(TEXT("HunterVale"), 1800.f, 0.f, 180.f)),
		Map.If(Flagged(TEXT("Friends_RosterTusk")), Map.At(TEXT("HunterTusk"), 1650.f, 260.f, 180.f)) }, {
		// The Pale Man lets the others go first.
		Map.If(Flagged(TEXT("Friends_RosterPale")), Map.At(TEXT("HunterPale"), 1650.f, -260.f, 180.f)) })->StartsIn = InShed;
	return Map.Save();
}

/** What is underneath the Senate: pipes, cups and laundry. */
bool SpectreGreybox::BuildServiceLevels(const FPalette& P)
{
	const FName Quest(TEXT("R3_SenatorsSilence"));
	const FLinearColor Bulb(1.f, 0.85f, 0.6f);
	const FLinearColor MarrenColour(0.2f, 0.2f, 0.26f);
	FRoomMap Map(TEXT("/Game/Levels/Hunter/L_ServiceLevels"), P);
	Map.Indoors(-0.5f, 5.f, 0.4f);
	Map.Start(FVector2D(-2200.f, 0.f), 0.f);
	Map.Navigation(FVector(-2400.f, -1100.f, -50.f), FVector(2300.f, 1100.f, 300.f));
	Map.Room(TEXT("Entry"), FVector2D(-2350.f, -250.f), FVector2D(-1000.f, 250.f), 280.f, { { ESide::East, 0.f, 200.f, 250.f } });
	Map.Lamps({ FVector2D(-2250.f, 0.f), FVector2D(-1350.f, 0.f) }, 245.f, Bulb, 7.f, 560.f);
	Map.Prop(TEXT("Prop_Door"), FVector(-2346.f, -80.f, 0.f), FVector(-2320.f, 80.f, 220.f), P.Bronze, LOCTEXT("Door", "The service door"), TEXT("ServiceExit"), {});
	for (int32 Pipe = 0; Pipe < 3; ++Pipe) { Map.Decor(TEXT("Entry_Pipe"), FVector(-2350.f, 170.f + 24.f * Pipe, 215.f), FVector(-1000.f, 186.f + 24.f * Pipe, 231.f), Pipe % 2 ? P.Bronze : P.Hazard); }
	Map.Talker(TEXT("Orlin"), FVector2D(-1250.f, 150.f), 200.f, FLinearColor(0.42f, 0.36f, 0.24f), TEXT("ServiceOrlin"), { AtStage(Quest, TEXT("Door")) });
	Map.Fallen(FVector2D(-1250.f, 170.f), 90.f, P.Cloth);

	Map.Room(TEXT("Boilers"), FVector2D(-950.f, -950.f), FVector2D(550.f, 950.f), 400.f, { { ESide::West, 0.f, 200.f, 250.f }, { ESide::East, 550.f, 220.f, 260.f }, { ESide::East, -550.f, 220.f, 260.f } });
	Map.Door(TEXT("Door_Boilers"), FVector(-990.f, -100.f, 0.f), FVector(-960.f, 100.f, 250.f), FVector(0.f, 195.f, 0.f), { StageDone(Quest, TEXT("Door")) });
	Map.Lamps({ FVector2D(-600.f, 500.f), FVector2D(-600.f, -500.f), FVector2D(200.f, 0.f) }, 350.f, Bulb, 10.f, 860.f);
	for (const FVector2D& Boiler : { FVector2D(-450.f, 0.f), FVector2D(150.f, 520.f), FVector2D(150.f, -520.f) }) { Map.Column(TEXT("Boiler"), Boiler, 260.f, 0.f, 330.f, P.Bronze); }
	const TArray<FSpectreCondition> Trailing = { AtStage(Quest, TEXT("Trail")) };
	Map.Clue(TEXT("Prop_Thumbprint"), FVector(-820.f, 920.f, 100.f), FVector(-770.f, 946.f, 140.f), P.GlowRed, LOCTEXT("Print", "Look at the thumbprint"), TEXT("Service.SignFound"), Trailing);
	Map.Clue(TEXT("Prop_Button"), FVector(-80.f, -900.f, 0.f), FVector(-45.f, -865.f, 12.f), P.GlowWhite, LOCTEXT("Button", "Pick up the button"), TEXT("Service.SignFound"), Trailing);
	// The Senate's own guard, who doesn't know yet, and would rather ask questions first.
	Map.Watcher(FVector(350.f, 150.f, 0.f), 90.f, FVector2D(0.f, 600.f), FVector2D(-820.f, 0.f), 0.f, Trailing);
	Map.Room(TEXT("Cups"), FVector2D(600.f, 250.f), FVector2D(1400.f, 950.f), 300.f, { { ESide::West, 550.f, 220.f, 260.f }, { ESide::South, 1000.f, 220.f, 260.f } });
	Map.Lamp(FVector(1000.f, 600.f, 260.f), Bulb, 7.f, 620.f);
	for (int32 Shelf = 0; Shelf < 4; ++Shelf) { Map.Box(TEXT("Cups_Shelf"), FVector(680.f + 170.f * Shelf, 820.f, 0.f), FVector(800.f + 170.f * Shelf, 940.f, 200.f), P.GlowWhite); }
	Map.Clue(TEXT("Prop_Sleeve"), FVector(1340.f, 420.f, 90.f), FVector(1394.f, 480.f, 130.f), P.Cloth, LOCTEXT("Sleeve", "Look at the torn sleeve"), TEXT("Service.SignFound"), Trailing);

	Map.Room(TEXT("Laundry"), FVector2D(600.f, -950.f), FVector2D(2200.f, 200.f), 340.f, { { ESide::West, -550.f, 220.f, 260.f }, { ESide::North, 1000.f, 220.f, 260.f } });
	Map.Door(TEXT("Door_Laundry"), FVector(560.f, -660.f, 0.f), FVector(590.f, -440.f, 260.f), FVector(0.f, 215.f, 0.f), { StageDone(Quest, TEXT("Trail")) });
	Map.Door(TEXT("Door_LaundryNorth"), FVector(890.f, 210.f, 0.f), FVector(1110.f, 240.f, 260.f), FVector(215.f, 0.f, 0.f), { StageDone(Quest, TEXT("Trail")) });
	Map.Lamps({ FVector2D(1000.f, -400.f), FVector2D(1750.f, -400.f) }, 300.f, FLinearColor(0.8f, 0.92f, 1.f), 12.f, 860.f);
	for (const float X : { 1200.f, 1550.f }) { Map.Box(TEXT("Laundry_Tub"), FVector(X, -80.f, 0.f), FVector(X + 180.f, 60.f, 90.f), P.Metal); Map.Decor(TEXT("Laundry_Sheet"), FVector(X, -780.f, 90.f), FVector(X + 220.f, -776.f, 270.f), P.GlowWhite); }
	Map.Talker(TEXT("Marren"), FVector2D(1850.f, -350.f), 180.f, MarrenColour, TEXT("ServiceMarren"), { AtStage(Quest, TEXT("Marren")), Flagged(TEXT("Marren_Met"), true) });
	Map.FightWhile(TEXT("Encounter.Service.Marren"), { AtStage(Quest, TEXT("Marren")), Flagged(TEXT("Marren_Met")) }, { Map.At(TEXT("MarrenKoth"), 1800.f, -400.f, 180.f), Map.At(TEXT("ContractGun"), 2050.f, -750.f, 180.f) });
	Map.Talker(TEXT("Marren"), FVector2D(1750.f, -350.f), 180.f, MarrenColour, TEXT("ServiceMarrenFate"), { AtStage(Quest, TEXT("Fate")) });
	return Map.Save();
}

/** Rugs, clocks and masks, and a room under a carpet. */
bool SpectreGreybox::BuildAntiquitiesMarket(const FPalette& P)
{
	const FName Quest(TEXT("R4_ArchivistsPrice"));
	const FLinearColor Lantern(1.f, 0.62f, 0.3f);
	const FLinearColor Reading(0.95f, 0.95f, 0.85f);
	const FLinearColor DrelColour(0.3f, 0.3f, 0.32f);
	FRoomMap Map(TEXT("/Game/Levels/Hunter/L_AntiquitiesMarket"), P);
	Map.Indoors(-0.5f, 5.f, 0.4f);
	Map.Start(FVector2D(-1900.f, 0.f), 0.f);
	Map.Navigation(FVector(-2100.f, -1000.f, -50.f), FVector(2200.f, 1700.f, 300.f));
	Map.Room(TEXT("Market"), FVector2D(-2050.f, -900.f), FVector2D(850.f, 900.f), 420.f, { { ESide::North, -400.f, 200.f, 260.f }, { ESide::East, 0.f, 260.f, 300.f } });
	Map.Lamps({ FVector2D(-2000.f, 0.f), FVector2D(-1500.f, 350.f), FVector2D(-900.f, -350.f), FVector2D(-300.f, 350.f), FVector2D(350.f, -300.f) }, 330.f, Lantern, 13.f, 820.f);
	Map.Prop(TEXT("Prop_Stairs"), FVector(-2046.f, -90.f, 0.f), FVector(-2020.f, 90.f, 230.f), P.Rust, LOCTEXT("Stairs", "The back stairs"), TEXT("MarketExit"), {});
	struct FStall { FVector2D At; const TCHAR* Who; const TCHAR* Says; };
	const FStall Stalls[] = { { { -1300.f, 640.f }, TEXT("RugSeller"), TEXT("MarketRugs") }, { { -700.f, -640.f }, TEXT("ClockSeller"), TEXT("MarketClocks") }, { { 300.f, 640.f }, TEXT("MaskSeller"), TEXT("MarketMasks") } };
	for (const FStall& Stall : Stalls)
	{
		const float Inwards = Stall.At.Y > 0.f ? -1.f : 1.f;
		Map.Box(TEXT("Stall_Counter"), FVector(Stall.At.X - 160.f, Stall.At.Y + Inwards * 90.f - 30.f, 0.f), FVector(Stall.At.X + 160.f, Stall.At.Y + Inwards * 90.f + 30.f, 95.f), P.Rust);
		Map.Decor(TEXT("Stall_Roof"), FVector(Stall.At.X - 190.f, Stall.At.Y - 130.f, 250.f), FVector(Stall.At.X + 190.f, Stall.At.Y + 130.f, 262.f), P.Cloth);
		Map.Talker(Stall.Who, Stall.At, Inwards * 90.f, FLinearColor(0.3f, 0.22f, 0.16f), Stall.Says, { AtStage(Quest, TEXT("Market")) });
	}
	for (const FVector2D& Vase : { FVector2D(-1750.f, -500.f), FVector2D(-150.f, -500.f), FVector2D(650.f, -650.f) }) { Map.Column(TEXT("Market_Vase"), Vase, 90.f, 0.f, 150.f, P.Bronze); }
	Map.Fight(TEXT("Encounter.Market.Raid"), AtStage(Quest, TEXT("Guard")), { Map.At(TEXT("ContractBlade"), -1200.f, 0.f, 0.f), Map.At(TEXT("ContractGun"), -1500.f, 300.f, 0.f) }, { Map.At(TEXT("ContractGun"), -1800.f, 0.f, 0.f), Map.At(TEXT("QuarterBrute"), -1700.f, 200.f, 0.f) });

	Map.Room(TEXT("Surgery"), FVector2D(-800.f, 950.f), FVector2D(50.f, 1600.f), 270.f, { { ESide::South, -400.f, 200.f, 260.f } });
	Map.Lamp(FVector(-400.f, 1300.f, 235.f), Reading, 9.f, 620.f);
	Map.Box(TEXT("Surgery_Desk"), FVector(-500.f, 1430.f, 0.f), FVector(-250.f, 1540.f, 80.f), P.Rust);
	for (int32 Drawer = 0; Drawer < 5; ++Drawer) { Map.Box(TEXT("Surgery_Drawers"), FVector(-790.f, 1000.f + 110.f * Drawer, 0.f), FVector(-740.f, 1095.f + 110.f * Drawer, 170.f), P.Bronze); }
	Map.Talker(TEXT("Selka"), FVector2D(-380.f, 1360.f), -90.f, FLinearColor(0.32f, 0.4f, 0.42f), TEXT("MarketSelka"), { AtStage(Quest, TEXT("Selka")) });
	Map.Prop(TEXT("Prop_Recorder"), FVector(-420.f, 1440.f, 80.f), FVector(-330.f, 1500.f, 110.f), P.GlowRed, LOCTEXT("Recorder", "Go to the desk"), TEXT("MarketSelkaFound"), { AtStage(Quest, TEXT("Return")) });

	Map.Room(TEXT("Auction"), FVector2D(900.f, -800.f), FVector2D(2100.f, 800.f), 420.f, { { ESide::West, 0.f, 260.f, 300.f } });
	Map.Door(TEXT("Door_Auction"), FVector(860.f, -130.f, 0.f), FVector(890.f, 130.f, 300.f), FVector(0.f, 255.f, 0.f), { StageDone(Quest, TEXT("Market")) });
	Map.Lamps({ FVector2D(1250.f, 0.f), FVector2D(1750.f, 0.f) }, 370.f, Lantern, 16.f, 900.f);
	Map.Box(TEXT("Auction_Carpet"), FVector(1100.f, -400.f, 0.f), FVector(1900.f, 400.f, 2.f), P.Cloth);
	Map.Box(TEXT("Auction_Stand"), FVector(1980.f, -90.f, 0.f), FVector(2060.f, 90.f, 110.f), P.Bronze);
	for (const float Y : { -650.f, 610.f }) { Map.Box(TEXT("Auction_Bench"), FVector(1150.f, Y, 0.f), FVector(1850.f, Y + 45.f, 46.f), P.Rust); }
	Map.Talker(TEXT("Drel"), FVector2D(1700.f, 0.f), 180.f, DrelColour, TEXT("MarketDrel"), { AtStage(Quest, TEXT("Drel")), Flagged(TEXT("Drel_Met"), true) });
	Map.FightWhile(TEXT("Encounter.Market.Drel"), { AtStage(Quest, TEXT("Drel")), Flagged(TEXT("Drel_Met")) }, { Map.At(TEXT("DrelVanto"), 1700.f, 0.f, 180.f) });
	Map.Talker(TEXT("Drel"), FVector2D(1600.f, 60.f), 180.f, DrelColour, TEXT("MarketDrelFate"), { AtStage(Quest, TEXT("Fate")) });
	return Map.Save();
}

#undef LOCTEXT_NAMESPACE
