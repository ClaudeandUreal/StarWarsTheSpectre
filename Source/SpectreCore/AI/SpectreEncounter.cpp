// Star Wars: The Spectre - a fight placed in a level.

#include "AI/SpectreEncounter.h"
#include "AI/SpectreEnemyCharacter.h"
#include "AI/SpectreEnemyController.h"
#include "Combat/SpectreCombatComponent.h"
#include "Combat/SpectreCombatSubsystem.h"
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

namespace
{
	constexpr float WavePause = 1.6f;
	constexpr float RetryPause = 1.2f;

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
	if (Controller && Controller->GetControlMode() == ESpectreControlMode::Exploration && Player->GetCombat()->IsAlive())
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
	SpawnWave();
}

void ASpectreEncounter::Stop()
{
	bRunning = false;
	GetWorldTimerManager().ClearTimer(WaveTimer);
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
	for (const FSpectreSpawn& Spawn : Waves[Wave].Spawns)
	{
		const FTransform Where(FRotator(0.f, Spawn.Yaw, 0.f), GetActorTransform().TransformPosition(Spawn.Location) + FVector(0.f, 0.f, 94.f));
		ASpectreEnemyCharacter* Enemy = GetWorld()->SpawnActorDeferred<ASpectreEnemyCharacter>(ASpectreEnemyCharacter::StaticClass(), Where, this, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
		Enemy->CombatantId = Spawn.CombatantId;
		Enemy->FinishSpawning(Where);
		if (!Enemy->GetCombat()->IsReady())
		{
			// The data is missing, and the log says so.
			Enemy->Destroy();
			continue;
		}
		SetDoublesAway(Enemy->GetCombat()->GetFighter().Data->CharacterId, true);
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
	}
	if (Ground.IsValid && Wave == 0) { GetWorldTimerManager().SetTimer(GroundTimer, this, &ThisClass::WatchGround, 0.1f, true); }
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
	// Whoever gave up is somebody to talk to now, right where they went down.
	for (ASpectreEnemyCharacter* Fighter : Enemies)
	{
		const FSpectreCombatantData* Data = IsValid(Fighter) ? Fighter->GetCombat()->GetFighter().Data : nullptr;
		if (!Data || !Data->bYields || Data->CharacterId.IsNone()) { continue; }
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
	if (!CompletedEvent.IsNone()) { GetGameInstance()->GetSubsystem<USpectreQuestSubsystem>()->DispatchEvent(CompletedEvent); }
	OnWon.Broadcast(*this);
}
