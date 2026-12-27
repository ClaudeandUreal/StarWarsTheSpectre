// Star Wars: The Spectre - level actors for the investigation: conversations that begin by themselves, and the tracking device.

#include "World/SpectreMissionActors.h"
#include "AI/SpectreEnemyCharacter.h"
#include "AI/SpectreEnemyController.h"
#include "Combat/SpectreCombatComponent.h"
#include "Components/SphereComponent.h"
#include "Dialogue/SpectreDialogueSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Player/SpectreCharacter.h"
#include "Player/SpectrePlayerController.h"
#include "Story/SpectreStorySubsystem.h"
#include "TimerManager.h"
#include "UI/SpectreHUD.h"
#include "World/SpectreConditionComponent.h"

#define LOCTEXT_NAMESPACE "SpectreMission"

namespace SpectreMissionTimes
{
	/** Between the tracker clicking on and its target deciding to leave. */
	constexpr float NoticeNothing = 1.f;
}

// --- ASpectreScene ---

ASpectreScene::ASpectreScene()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.TickInterval = 0.1f;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	StartsWhen = CreateDefaultSubobject<USpectreConditionComponent>(TEXT("StartsWhen"));
}

void ASpectreScene::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	StartsWhen->OnChanged.AddWeakLambda(this, [this](bool bPassing)
	{
		bHeld = bHeld && bPassing;
		SetActorTickEnabled(bPassing);
	});
}

void ASpectreScene::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const ASpectrePlayerController* Controller = Cast<ASpectrePlayerController>(GetWorld()->GetFirstPlayerController());
	const ASpectreCharacter* Player = Controller ? Cast<ASpectreCharacter>(Controller->GetPawn()) : nullptr;
	if (bHeld || !StartsWhen->ArePassing() || !Player || Controller->GetControlMode() != ESpectreControlMode::Exploration || !Player->GetCombat()->IsAlive())
	{
		return;
	}
	if (Place.IsValid && !Place.IsInsideOrOn(Player->GetActorLocation()))
	{
		return;
	}
	bHeld = true;
	SetActorTickEnabled(false);
	GetGameInstance()->GetSubsystem<USpectreDialogueSubsystem>()->StartDialogue(DialogueId);
}

// --- ASpectreTracker ---

ASpectreTracker::ASpectreTracker()
{
	PrimaryActorTick.bCanEverTick = true;
	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	Sphere->SetSphereRadius(55.f);
	// It is only there to be found by the player's hands, and only while it can be. Never as WorldDynamic: blades stop at that.
	Sphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sphere->SetCollisionObjectType(ECC_Pawn);
	Sphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	SetRootComponent(Sphere);
	ActiveWhen = CreateDefaultSubobject<USpectreConditionComponent>(TEXT("ActiveWhen"));
}

ASpectreEnemyCharacter* ASpectreTracker::FindTarget() const
{
	for (TActorIterator<ASpectreEnemyCharacter> It(GetWorld()); It; ++It)
	{
		if (It->CharacterId == TargetId && It->GetCombat()->IsAlive()) { return *It; }
	}
	return nullptr;
}

void ASpectreTracker::Announce(const FText& Notice) const
{
	const APlayerController* Viewer = GetWorld()->GetFirstPlayerController();
	if (ASpectreHUD* Screen = Viewer ? Cast<ASpectreHUD>(Viewer->GetHUD()) : nullptr) { Screen->ShowNotice(Notice); }
}

void ASpectreTracker::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const USpectreStorySubsystem* Story = GetGameInstance()->GetSubsystem<USpectreStorySubsystem>();
	const ASpectreEnemyCharacter* Target = ActiveWhen->ArePassing() && !Story->HasFlag(Flag) ? FindTarget() : nullptr;
	const bool bNow = Target && Target->GetCombat()->IsActing(ESpectreCombatAction::Broken);
	if (Target) { SetActorLocation(Target->GetActorLocation()); }
	if (bNow && !bOpen)
	{
		++Windows;
		Announce(FText::Format(LOCTEXT("Window", "{0} is off balance: attach the tracker!"), Story->GetDisplayName(TargetId)));
	}
	if (bNow != bOpen) { Sphere->SetCollisionEnabled(bNow ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision); }
	bOpen = bNow;
}

FText ASpectreTracker::GetInteractionPrompt() const
{
	return FText::Format(LOCTEXT("Attach", "Attach the tracker to {0}"), GetGameInstance()->GetSubsystem<USpectreStorySubsystem>()->GetDisplayName(TargetId));
}

void ASpectreTracker::Interact(APawn& User)
{
	bOpen = false;
	Sphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetGameInstance()->GetSubsystem<USpectreStorySubsystem>()->SetFlag(Flag);
	Announce(LOCTEXT("Attached", "The tracker holds. Nobody has noticed."));
	FTimerHandle Later;
	GetWorldTimerManager().SetTimer(Later, FTimerDelegate::CreateUObject(this, &ThisClass::BreakOff), SpectreMissionTimes::NoticeNothing, false);
}

void ASpectreTracker::BreakOff() const
{
	TArray<ASpectreEnemyCharacter*> Left;
	for (TActorIterator<ASpectreEnemyCharacter> It(GetWorld()); It; ++It)
	{
		if (It->GetCombat()->IsAlive() && It->GetCombat()->Team == ESpectreTeam::Enemies) { Left.Add(*It); }
	}
	for (ASpectreEnemyCharacter* Fighter : Left) { Fighter->GetCombat()->Burn(100000.f); }
}

#undef LOCTEXT_NAMESPACE
