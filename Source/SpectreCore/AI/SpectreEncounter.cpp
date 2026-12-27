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
		}
	}
	SpawnWave();
}

void ASpectreEncounter::Stop()
{
	bRunning = false;
	GetWorldTimerManager().ClearTimer(WaveTimer);
	for (ASpectreEnemyCharacter* Enemy : Enemies)
	{
		if (IsValid(Enemy)) { Enemy->Destroy(); }
	}
	Enemies.Reset();
	if (USpectreCombatSubsystem* Fights = USpectreCombatSubsystem::Get(this)) { Fights->ClearBolts(); }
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
		Enemies.Add(Enemy);
		Enemy->GetCombat()->OnDied.AddUObject(this, &ThisClass::HandleEnemyDied);
		ASpectreEnemyController* Controller = Cast<ASpectreEnemyController>(Enemy->GetController());
		if (bAlert && Player && Controller && Player->GetCombat()->IsAlive()) { Controller->Engage(*Player->GetCombat(), FMath::FRandRange(0.3f, 0.7f)); }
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
