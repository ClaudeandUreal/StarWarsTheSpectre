// Star Wars: The Spectre - a fight placed in a level.

#include "AI/SpectreEncounter.h"
#include "AI/SpectreEnemyCharacter.h"
#include "AI/SpectreEnemyController.h"
#include "Combat/SpectreCombatAssets.h"
#include "Combat/SpectreCombatComponent.h"
#include "Combat/SpectreCombatSubsystem.h"
#include "Dialogue/SpectreDialogueSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Player/SpectreCharacter.h"
#include "Player/SpectrePlayerController.h"
#include "Quests/SpectreQuestSubsystem.h"
#include "Story/SpectreStorySubsystem.h"
#include "TimerManager.h"
#include "UI/SpectreHUD.h"
#include "World/SpectreConditionComponent.h"
#include "World/SpectreWorldActors.h"

#define LOCTEXT_NAMESPACE "SpectreEncounter"

namespace
{
	constexpr float WavePause = 1.6f;
	constexpr float RetryPause = 1.2f;
	constexpr float LineSeconds = 3.6f;
	constexpr float WatchEvery = 0.25f;

	ASpectreHUD* GetScreen(const UWorld& World)
	{
		const APlayerController* Controller = World.GetFirstPlayerController();
		return Controller ? Cast<ASpectreHUD>(Controller->GetHUD()) : nullptr;
	}

	ASpectreCharacter* GetPlayer(const UWorld& World)
	{
		const APlayerController* Controller = World.GetFirstPlayerController();
		return Controller ? Cast<ASpectreCharacter>(Controller->GetPawn()) : nullptr;
	}
}

ASpectreEncounter::ASpectreEncounter()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	ActiveWhen = CreateDefaultSubobject<USpectreConditionComponent>(TEXT("ActiveWhen"));
}

bool ASpectreEncounter::FollowsStory() const
{
	return !ActiveWhen->Conditions.IsEmpty();
}

void ASpectreEncounter::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	if (FollowsStory()) { ActiveWhen->OnChanged.AddUObject(this, &ThisClass::HandleStoryMoved); }
}

void ASpectreEncounter::BeginPlay()
{
	Super::BeginPlay();
	if (USpectreStorySubsystem* Story = GetGameInstance()->GetSubsystem<USpectreStorySubsystem>())
	{
		Story->OnWorldEvent.AddUObject(this, &ThisClass::HandleWorldEvent);
	}
}

void ASpectreEncounter::EndPlay(const EEndPlayReason::Type Reason)
{
	if (USpectreStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<USpectreStorySubsystem>() : nullptr)
	{
		Story->OnWorldEvent.RemoveAll(this);
	}
	Super::EndPlay(Reason);
}

void ASpectreEncounter::HandleWorldEvent(FName EventId)
{
	if (!StartEvent.IsNone() && EventId == StartEvent) { Start(); }
	else if (!StopEvent.IsNone() && EventId == StopEvent) { Stop(); }
}

void ASpectreEncounter::HandleStoryMoved(bool bPassing)
{
	GetWorldTimerManager().ClearTimer(StartTimer);
	if (bPassing) { GetWorldTimerManager().SetTimer(StartTimer, this, &ThisClass::StartWhenReady, 0.1f, true); }
	else { Stop(); }
}

void ASpectreEncounter::StartWhenReady()
{
	// Conversations and cinematics are finished first, and after loading a level the player has to arrive.
	const ASpectreCharacter* Player = GetPlayer(*GetWorld());
	const ASpectrePlayerController* Controller = Player ? Cast<ASpectrePlayerController>(Player->GetController()) : nullptr;
	const bool bThere = !StartsIn.IsValid || (Player && StartsIn.IsInsideOrOn(Player->GetActorLocation()));
	if (Controller && bThere && Controller->GetControlMode() == ESpectreControlMode::Exploration && Player->GetCombat()->IsAlive())
	{
		GetWorldTimerManager().ClearTimer(StartTimer);
		Start();
	}
}

void ASpectreEncounter::Start()
{
	for (TActorIterator<ASpectreEncounter> Other(GetWorld()); Other; ++Other)
	{
		if (*Other == this || (!Group.IsNone() && Other->Group == Group)) { Other->Stop(); }
	}
	bRunning = true;
	Wave = 0;
	if (ASpectreCharacter* Player = GetPlayer(*GetWorld()))
	{
		if (bRestorePlayer && Player->GetCombat()->IsAlive()) { Player->GetCombat()->Restore(); }
		if (ASpectrePlayerController* Controller = Cast<ASpectrePlayerController>(Player->GetController()))
		{
			Controller->OnRetry.RemoveAll(this);
			Controller->OnRetry.AddUObject(this, &ThisClass::HandleRetry);
			if (FollowsStory()) { Controller->SetRetryPoint(Player->GetActorTransform()); }
		}
	}
	if (USpectreCombatSubsystem* Fights = USpectreCombatSubsystem::Get(this)) { Fights->bExplainControls = bExplainsControls; }
	if (!Banter.IsNone()) { GetWorldTimerManager().SetTimer(BanterTimer, this, &ThisClass::CallOut, BanterPause, true, 1.5f); }
	Integrity = 1.f;
	if (Protects) { GetWorldTimerManager().SetTimer(ProtectTimer, this, &ThisClass::WatchOver, WatchEvery, true); }
	SpawnWave();
}

void ASpectreEncounter::Stop()
{
	bRunning = false;
	GetWorldTimerManager().ClearTimer(WaveTimer);
	GetWorldTimerManager().ClearTimer(ProtectTimer);
	if (GetWorldTimerManager().IsTimerActive(BanterTimer))
	{
		GetWorldTimerManager().ClearTimer(BanterTimer);
		if (ASpectreHUD* Screen = GetScreen(*GetWorld())) { Screen->ShowSubtitle(FText::GetEmpty(), FText::GetEmpty()); }
	}
	// The fallen clear themselves away.
	for (ASpectreEnemyCharacter* Fighter : Enemies)
	{
		if (!IsValid(Fighter)) { continue; }
		SetDoublesAway(Fighter->GetCombat()->GetFighter().Data->CharacterId, false);
		if (Fighter->GetCombat()->IsAlive() || Fighter->GetCombat()->GetFighter().Data->bYields) { Fighter->Destroy(); }
	}
	for (ASpectreEnemyCharacter* Fighter : Allies)
	{
		if (!IsValid(Fighter)) { continue; }
		SetDoublesAway(Fighter->GetCombat()->GetFighter().Data->CharacterId, false);
		Fighter->Destroy();
	}
	for (const FName CharacterId : Escaping) { SetDoublesAway(CharacterId, false); }
	Escaping.Reset();
	Enemies.Reset();
	Allies.Reset();
	if (USpectreCombatSubsystem* Fights = USpectreCombatSubsystem::Get(this))
	{
		Fights->ClearBolts();
		Fights->bExplainControls = false;
	}
}

void ASpectreEncounter::HandleRetry()
{
	if (bRunning)
	{
		Stop();
		bRunning = true;
		GetWorldTimerManager().SetTimer(WaveTimer, this, &ThisClass::Start, RetryPause);
	}
}

int32 ASpectreEncounter::CountAlive() const
{
	return Enemies.FilterByPredicate([](const ASpectreEnemyCharacter* Enemy) { return IsValid(Enemy) && Enemy->GetCombat()->IsAlive(); }).Num();
}

void ASpectreEncounter::SpawnWave()
{
	if (!Waves.IsValidIndex(Wave))
	{
		Win();
		return;
	}
	ASpectreCharacter* Player = GetPlayer(*GetWorld());
	if (Wave > 0 && Player && Player->GetCombat()->IsAlive() && !TendedWhen.IsEmpty() && ActiveWhen->Evaluate(TendedWhen))
	{
		Player->GetCombat()->Restore();
		if (ASpectreHUD* Screen = GetScreen(*GetWorld())) { Screen->ShowNotice(LOCTEXT("Tended", "Somebody ties a bandage round your arm, and pushes you back into it.")); }
	}
	for (const FSpectreSpawn& Spawn : Waves[Wave].Spawns)
	{
		if (!ActiveWhen->Evaluate(Spawn.When)) { continue; }
		FTransform Where(FRotator(0.f, Spawn.Yaw, 0.f), GetActorTransform().TransformPosition(Spawn.Location) + FVector(0.f, 0.f, Spawn.Overhead > 0.f ? Spawn.Overhead - 70.f : 94.f));
		ASpectreEnemyCharacter* Enemy = GetWorld()->SpawnActorDeferred<ASpectreEnemyCharacter>(ASpectreEnemyCharacter::StaticClass(), Where, this, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
		if (Spawn.bWhereTheyAre)
		{
			const FSpectreCombatantData* Known = GetGameInstance()->GetSubsystem<USpectreCombatLibrary>()->MakeFighter(Spawn.CombatantId).Data;
			for (TActorIterator<ASpectreNPC> Person(GetWorld()); Person && Known; ++Person)
			{
				if (Person->CharacterId != Known->CharacterId || Person->IsHidden()) { continue; }
				Where = FTransform(FRotator(0.f, Person->GetActorRotation().Yaw, 0.f), Person->GetActorLocation() - FVector(0.f, 0.f, Person->GetSimpleCollisionHalfHeight() - 94.f));
			}
		}
		Enemy->CombatantId = Spawn.CombatantId;
		Enemy->FinishSpawning(Where);
		if (!Enemy->GetCombat()->IsReady())
		{
			// The data is missing, and the log says so.
			Enemy->Destroy();
			continue;
		}
		SetDoublesAway(Enemy->GetCombat()->GetFighter().Data->CharacterId, true);
		if (Enemy->GetCombat()->GetFighter().Data->bEscapes) { Escaping.AddUnique(Enemy->GetCombat()->GetFighter().Data->CharacterId); }
		if (Enemy->GetCombat()->Team == ESpectreTeam::Heroes)
		{
			Allies.Add(Enemy);
			continue;
		}
		Enemies.Add(Enemy);
		Enemy->GetCombat()->OnDied.AddUObject(this, &ThisClass::HandleEnemyDied);
		ASpectreEnemyController* Controller = Cast<ASpectreEnemyController>(Enemy->GetController());
		// Reinforcements come because they know.
		if ((bAlert || Wave > 0) && Player && Controller && Player->GetCombat()->IsAlive()) { Controller->Engage(*Player->GetCombat(), FMath::FRandRange(0.3f, 0.7f)); }
		if (Ground.IsValid && Wave == 0 && Controller) { Controller->bWaits = true; }
		if (Controller) { Controller->Errand = Protects; }
		if (Spawn.Overhead > 0.f) { Enemy->Hang(); }
	}
	if (Ground.IsValid && Wave == 0) { GetWorldTimerManager().SetTimer(GroundTimer, this, &ThisClass::WatchGround, 0.1f, true); }
	// A wave of which nobody had a reason to come is over at once.
	if (CountAlive() == 0) { HandleEnemyDied(); }
}

void ASpectreEncounter::CallOut()
{
	// Lines are heard when nobody is in the middle of a conversation or a menu, and by whoever is still there to say them.
	const APlayerController* Viewer = GetWorld()->GetFirstPlayerController();
	const ASpectrePlayerController* Controller = Cast<ASpectrePlayerController>(Viewer);
	ASpectreHUD* Screen = GetScreen(*GetWorld());
	const FSpectreDialogueData* Script = GetGameInstance()->GetSubsystem<USpectreDialogueSubsystem>()->FindDefinition(Banter);
	if (!Screen || !Script || !Controller || Controller->GetControlMode() != ESpectreControlMode::Exploration)
	{
		return;
	}
	const FSpectreDialogueNode* Node = Script->FindNode(NextLine.IsNone() ? Script->StartNodeId : NextLine);
	if (!Node)
	{
		return;
	}
	NextLine = Node->NextNodeId;
	const USpectreStorySubsystem* Story = GetGameInstance()->GetSubsystem<USpectreStorySubsystem>();
	Screen->ShowSubtitle(Story->GetDisplayName(Node->SpeakerId), Story->FillIn(Node->Line));
	FTimerHandle Silence;
	GetWorldTimerManager().SetTimer(Silence, FTimerDelegate::CreateWeakLambda(this, [this]
	{
		if (ASpectreHUD* Shown = bRunning ? GetScreen(*GetWorld()) : nullptr) { Shown->ShowSubtitle(FText::GetEmpty(), FText::GetEmpty()); }
	}), LineSeconds, false);
}

void ASpectreEncounter::WatchOver()
{
	const float Before = Integrity;
	for (const ASpectreEnemyCharacter* Enemy : Enemies)
	{
		const ASpectreEnemyController* Controller = IsValid(Enemy) ? Cast<ASpectreEnemyController>(Enemy->GetController()) : nullptr;
		if (Controller && Controller->IsAtErrand()) { Integrity -= WatchEvery / ProtectsFor; }
	}
	ASpectreHUD* Screen = GetScreen(*GetWorld());
	for (const float Step : { 0.75f, 0.5f, 0.25f })
	{
		if (Screen && Before > Step && Integrity <= Step) { Screen->ShowNotice(FText::Format(LOCTEXT("Damage", "{0}: {1} left"), ProtectsName, FText::AsPercent(Step))); }
	}
	if (Integrity <= 0.f)
	{
		if (Screen) { Screen->ShowNotice(FText::Format(LOCTEXT("Broken", "{0} is lost. Once more, from the beginning."), ProtectsName)); }
		HandleRetry();
	}
}

void ASpectreEncounter::WatchGround()
{
	const APlayerController* Viewer = GetWorld()->GetFirstPlayerController();
	const ASpectreCharacter* Player = Viewer ? Cast<ASpectreCharacter>(Viewer->GetPawn()) : nullptr;
	if (!bRunning || Wave > 0)
	{
		GetWorldTimerManager().ClearTimer(GroundTimer);
		return;
	}
	if (!Player || !Player->GetCombat()->IsAlive() || !Ground.IsInsideOrOn(Player->GetActorLocation()))
	{
		return;
	}
	GetWorldTimerManager().ClearTimer(GroundTimer);
	for (ASpectreEnemyCharacter* Enemy : Enemies)
	{
		ASpectreEnemyController* Controller = IsValid(Enemy) ? Cast<ASpectreEnemyController>(Enemy->GetController()) : nullptr;
		if (!Controller) { continue; }
		Controller->bWaits = false;
		Controller->Engage(*Player->GetCombat(), FMath::FRandRange(0.1f, 0.5f));
	}
}

void ASpectreEncounter::HandleEnemyDied()
{
	if (bRunning && CountAlive() == 0)
	{
		++Wave;
		GetWorldTimerManager().SetTimer(WaveTimer, this, &ThisClass::SpawnWave, WavePause);
	}
}

void ASpectreEncounter::SetDoublesAway(FName CharacterId, bool bAway) const
{
	for (TActorIterator<ASpectreNPC> Person(GetWorld()); Person && !CharacterId.IsNone(); ++Person)
	{
		if (Person->CharacterId == CharacterId) { Person->SetAway(bAway); }
	}
}

void ASpectreEncounter::Win()
{
	bRunning = false;
	GetWorldTimerManager().ClearTimer(ProtectTimer);
	if (!Banter.IsNone())
	{
		GetWorldTimerManager().ClearTimer(BanterTimer);
		if (ASpectreHUD* Screen = GetScreen(*GetWorld())) { Screen->ShowSubtitle(FText::GetEmpty(), FText::GetEmpty()); }
	}
	for (const FName CharacterId : Escaping) { SetDoublesAway(CharacterId, false); }
	Escaping.Reset();
	// Whoever gave up is somebody to talk to now, right where they went down.
	for (ASpectreEnemyCharacter* Fighter : Enemies)
	{
		const FSpectreCombatantData* Data = IsValid(Fighter) ? Fighter->GetCombat()->GetFighter().Data : nullptr;
		if (!Data || !Data->bYields || Data->bEscapes || Data->CharacterId.IsNone()) { continue; }
		bool bReplaced = false;
		for (TActorIterator<ASpectreNPC> Person(GetWorld()); Person; ++Person)
		{
			if (Person->CharacterId != Data->CharacterId) { continue; }
			Person->TakePlace(Fighter->GetActorLocation() - FVector(0.f, 0.f, Fighter->GetSimpleCollisionHalfHeight()), Fighter->GetActorRotation().Yaw);
			bReplaced = true;
		}
		if (bReplaced) { Fighter->Destroy(); }
	}
	const APlayerController* Controller = GetWorld()->GetFirstPlayerController();
	if (ASpectreHUD* Hud = Controller ? Cast<ASpectreHUD>(Controller->GetHUD()) : nullptr; Hud && !VictoryNotice.IsEmpty())
	{
		Hud->ShowNotice(VictoryNotice);
	}
	if (WonFlag.IsValid()) { GetGameInstance()->GetSubsystem<USpectreStorySubsystem>()->SetFlag(WonFlag); }
	if (!CompletedEvent.IsNone()) { GetGameInstance()->GetSubsystem<USpectreQuestSubsystem>()->DispatchEvent(CompletedEvent); }
	OnWon.Broadcast(*this);
}

#undef LOCTEXT_NAMESPACE
