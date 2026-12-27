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
		if (IsValid(Fighter) && Fighter->GetCombat()->IsAlive()) { Fighter->Destroy(); }
	}
	for (ASpectreEnemyCharacter* Fighter : Allies)
	{
		if (IsValid(Fighter)) { Fighter->Destroy(); }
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

void ASpectreEncounter::Win()
{
	bRunning = false;
	const APlayerController* Controller = GetWorld()->GetFirstPlayerController();
	if (ASpectreHUD* Hud = Controller ? Cast<ASpectreHUD>(Controller->GetHUD()) : nullptr; Hud && !VictoryNotice.IsEmpty())
	{
		Hud->ShowNotice(VictoryNotice);
	}
	if (!CompletedEvent.IsNone()) { GetGameInstance()->GetSubsystem<USpectreQuestSubsystem>()->DispatchEvent(CompletedEvent); }
	OnWon.Broadcast(*this);
}
