// Star Wars: The Spectre - brings the active companions into a level (GDD 9).

#include "AI/SpectreParty.h"
#include "AI/SpectreEnemyCharacter.h"
#include "AI/SpectreEnemyController.h"
#include "Combat/SpectreCombatComponent.h"
#include "Combat/SpectreCombatSubsystem.h"
#include "Combat/SpectreGadget.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "NavigationSystem.h"
#include "Player/SpectreCharacter.h"
#include "Story/SpectreStorySubsystem.h"
#include "World/SpectreConditionComponent.h"
#include "World/SpectreWorldActors.h"

namespace SpectrePartyLimits
{
	constexpr float LookEvery = 0.25f;
	/** Further away than this, or on another floor, they catch up out of sight. */
	constexpr float Lost = 1900.f;
	constexpr float LostHeight = 260.f;
	constexpr float CalmSeconds = 2.5f;
	constexpr float HealBelow = 0.6f;
	constexpr float HealAmount = 22.f;
	constexpr float HealPause = 14.f;
	constexpr float TurretPause = 40.f;
}

ASpectreParty::ASpectreParty()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	AlongWhen = CreateDefaultSubobject<USpectreConditionComponent>(TEXT("AlongWhen"));
}

void ASpectreParty::EndPlay(const EEndPlayReason::Type Reason)
{
	Members.Reset();
	Super::EndPlay(Reason);
}

bool ASpectreParty::IsFighting() const
{
	for (const USpectreCombatComponent* Fighter : USpectreCombatSubsystem::Get(this)->GetFighters())
	{
		const APawn* Body = Cast<APawn>(Fighter->GetOwner());
		const ASpectreEnemyController* Mind = Body ? Cast<ASpectreEnemyController>(Body->GetController()) : nullptr;
		if (Fighter->Team == ESpectreTeam::Enemies && Fighter->IsAlive() && Mind && Mind->IsEngaged()) { return true; }
	}
	return false;
}

bool ASpectreParty::IsElsewhere(FName CharacterId) const
{
	for (TActorIterator<ASpectreNPC> Person(GetWorld()); Person; ++Person)
	{
		if (Person->CharacterId == CharacterId && !Person->IsHidden()) { return true; }
	}
	for (TActorIterator<ASpectreEnemyCharacter> Fighter(GetWorld()); Fighter; ++Fighter)
	{
		if (Fighter->CharacterId == CharacterId && Members.FindRef(CharacterId) != *Fighter) { return true; }
	}
	return false;
}

void ASpectreParty::PutBeside(ASpectreEnemyCharacter& Member, const ASpectreCharacter& Player, int32 Place) const
{
	const FRotator View(0.f, Player.GetControlRotation().Yaw, 0.f);
	const float Side = Place % 2 ? -1.f : 1.f;
	const UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	for (const FVector& Offset : { FVector(-90.f, Side * 130.f, 0.f), FVector(-170.f, Side * 60.f, 0.f), FVector(-90.f, -Side * 130.f, 0.f), FVector(-230.f, 0.f, 0.f), FVector(120.f, Side * 120.f, 0.f) })
	{
		FNavLocation Ground;
		const FVector Wanted = Player.GetActorLocation() + View.RotateVector(Offset);
		if (Navigation && Navigation->ProjectPointToNavigation(Wanted, Ground, FVector(60.f, 60.f, 180.f))
			&& USpectreCombatSubsystem::Get(this)->HasLineOfSight(Player.GetActorLocation(), Ground.Location + FVector(0.f, 0.f, 90.f))
			&& Member.TeleportTo(Ground.Location + FVector(0.f, 0.f, Member.GetSimpleCollisionHalfHeight() + 3.f), View))
		{
			return;
		}
	}
}

void ASpectreParty::Bring(FName CharacterId, FName CombatantId, const ASpectreCharacter& Player, int32 Place)
{
	const FTransform Where(FRotator(0.f, Player.GetControlRotation().Yaw, 0.f), Player.GetActorLocation() - Player.GetActorForwardVector() * 120.0);
	ASpectreEnemyCharacter* Member = GetWorld()->SpawnActorDeferred<ASpectreEnemyCharacter>(ASpectreEnemyCharacter::StaticClass(), Where, this, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	Member->CombatantId = CombatantId;
	Member->FinishSpawning(Where);
	if (!Member->GetCombat()->IsReady())
	{
		Member->Destroy();
		return;
	}
	Members.Add(CharacterId, Member);
	PutBeside(*Member, Player, Place);
}

void ASpectreParty::Help(FName CharacterId, ASpectreEnemyCharacter& Member, ASpectreCharacter& Player, bool bFighting)
{
	using namespace SpectrePartyLimits;
	float& Pause = Pauses.FindOrAdd(CharacterId);
	USpectreCombatComponent& Combat = *Member.GetCombat();
	if (!Combat.IsAlive() || Pause > 0.f)
	{
		return;
	}
	switch (Combat.GetFighter().Data->Support)
	{
	case ESpectreSupport::Healing:
		if (Player.GetCombat()->IsAlive() && Player.GetCombat()->GetHealthFraction() < HealBelow && FVector::Dist(Player.GetActorLocation(), Member.GetActorLocation()) < 1200.0)
		{
			Player.GetCombat()->Heal(HealAmount);
			Pause = HealPause;
		}
		break;
	case ESpectreSupport::Turret:
		if (bFighting && Combat.GetTarget() && ASpectreGadget::Deploy(Combat, ESpectreGadgetKind::Turret, Combat.GetTarget()->GetOwner()->GetActorLocation() - Member.GetActorLocation())) { Pause = TurretPause; }
		break;
	default:
		break;
	}
}

void ASpectreParty::Tick(float DeltaSeconds)
{
	using namespace SpectrePartyLimits;
	Super::Tick(DeltaSeconds);
	for (TPair<FName, float>& Pause : Pauses) { Pause.Value -= DeltaSeconds; }
	NextLook -= DeltaSeconds;
	const APlayerController* Viewer = GetWorld()->GetFirstPlayerController();
	ASpectreCharacter* Player = Viewer ? Cast<ASpectreCharacter>(Viewer->GetPawn()) : nullptr;
	const USpectreStorySubsystem* Story = GetGameInstance()->GetSubsystem<USpectreStorySubsystem>();
	if (NextLook > 0.f || !Player || !Story || !USpectreCombatSubsystem::Get(this))
	{
		return;
	}
	NextLook = LookEvery;
	const bool bFighting = IsFighting();
	CalmFor = bFighting ? 0.f : CalmFor + LookEvery;

	TArray<FName> Wanted = AlongWhen->ArePassing() ? Story->GetState().ActiveParty : TArray<FName>();
	Wanted.RemoveAll([this](FName Id) { return IsElsewhere(Id); });
	for (auto It = Members.CreateIterator(); It; ++It)
	{
		if (!IsValid(It->Value)) { It.RemoveCurrent(); }
		else if (!Wanted.Contains(It->Key))
		{
			It->Value->Destroy();
			It.RemoveCurrent();
		}
	}
	for (int32 Place = 0; Place < Wanted.Num(); ++Place)
	{
		const FName Id = Wanted[Place];
		ASpectreEnemyCharacter* Member = Members.FindRef(Id);
		if (!Member)
		{
			const FSpectreCastMember* Data = Story->GetCast().Find(Id);
			if (Data && !Data->CombatantId.IsNone() && Player->GetCharacterMovement()->IsMovingOnGround()) { Bring(Id, Data->CombatantId, *Player, Place); }
			continue;
		}
		if (ASpectreEnemyController* Mind = Cast<ASpectreEnemyController>(Member->GetController())) { Mind->bWaits = !bFighting; }
		if (!Member->GetCombat()->IsAlive())
		{
			float& Down = DownFor.FindOrAdd(Id);
			Down += LookEvery;
			if (FMath::Min(CalmFor, Down) >= CalmSeconds) { Member->GetUp(); }
			continue;
		}
		DownFor.Remove(Id);
		if (CalmFor >= CalmSeconds)
		{
			Member->GetCombat()->Heal(4.f);
			const FVector Offset = Member->GetActorLocation() - Player->GetActorLocation();
			if (Offset.Size2D() > Lost || FMath::Abs(Offset.Z) > LostHeight) { PutBeside(*Member, *Player, Place); }
		}
		Help(Id, *Member, *Player, bFighting);
	}
}
