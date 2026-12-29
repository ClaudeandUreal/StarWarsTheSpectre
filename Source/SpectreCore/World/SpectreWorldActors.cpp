// Star Wars: The Spectre - level actors that connect a map to quests and dialogue.

#include "World/SpectreWorldActors.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dialogue/SpectreDialogueSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Quests/SpectreQuestSubsystem.h"
#include "Story/SpectreStorySubsystem.h"
#include "UObject/ConstructorHelpers.h"
#include "World/SpectreConditionComponent.h"

#define LOCTEXT_NAMESPACE "SpectreWorld"

// --- ASpectreNPC ---

ASpectreNPC::ASpectreNPC(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	AutoPossessAI = EAutoPossessAI::Disabled;
	PresentWhen = CreateDefaultSubobject<USpectreConditionComponent>(TEXT("PresentWhen"));
}

void ASpectreNPC::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	PresentWhen->OnChanged.AddUObject(this, &ThisClass::SetPresent);
}

void ASpectreNPC::SetPresent(bool bPresent)
{
	if (bPresent && !Beside.IsNone())
	{
		for (TActorIterator<ASpectreNPC> Person(GetWorld()); Person; ++Person)
		{
			if (Person->CharacterId != Beside) { continue; }
			// Towards the place where they would have been, which is where there is room.
			const FVector There = Person->GetActorLocation();
			const FVector Way = (GetActorLocation() - There).GetSafeNormal2D(1.0, Person->GetActorForwardVector());
			const float Apart = Person->GetSimpleCollisionRadius() + 130.f;
			SetActorLocationAndRotation(FVector(There.X + Way.X * Apart, There.Y + Way.Y * Apart, GetActorLocation().Z), (-Way).Rotation(), false, nullptr, ETeleportType::TeleportPhysics);
		}
	}
	SetActorHiddenInGame(!bPresent || bAway);
	SetActorEnableCollision(bPresent && !bAway);
}

void ASpectreNPC::SetAway(bool bInAway)
{
	bAway = bInAway;
	SetPresent(PresentWhen->ArePassing());
}

void ASpectreNPC::TakePlace(const FVector& Feet, float Yaw)
{
	SetActorLocationAndRotation(Feet + FVector(0.f, 0.f, GetSimpleCollisionHalfHeight()), FRotator(0.f, Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
	SetAway(false);
}

FName ASpectreNPC::FindDialogue() const
{
	const FSpectreConditionalDialogue* Offered = Dialogues.FindByPredicate([this](const FSpectreConditionalDialogue& Entry) { return PresentWhen->Evaluate(Entry.Conditions); });
	return Offered ? Offered->DialogueId : NAME_None;
}

bool ASpectreNPC::CanInteract() const
{
	return PresentWhen->ArePassing() && !bAway && !FindDialogue().IsNone();
}

FText ASpectreNPC::GetInteractionPrompt() const
{
	const USpectreStorySubsystem* Story = GetGameInstance()->GetSubsystem<USpectreStorySubsystem>();
	return FText::Format(LOCTEXT("TalkTo", "Talk to {0}"), Story->GetDisplayName(CharacterId));
}

void ASpectreNPC::Interact(APawn& User)
{
	const FRotator Facing = (User.GetActorLocation() - GetActorLocation()).Rotation();
	SetActorRotation(FRotator(0.f, Facing.Yaw, 0.f));
	GetGameInstance()->GetSubsystem<USpectreDialogueSubsystem>()->StartDialogue(FindDialogue());
}

// --- ASpectreInteractableProp ---

ASpectreInteractableProp::ASpectreInteractableProp()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetStaticMesh(Cube.Object);
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	SetRootComponent(Mesh);
	UsableWhen = CreateDefaultSubobject<USpectreConditionComponent>(TEXT("UsableWhen"));
}

bool ASpectreInteractableProp::CanInteract() const
{
	// Without anything to do it is only scenery that comes and goes.
	return !bUsed && UsableWhen->ArePassing() && (!Actions.IsEmpty() || !DialogueId.IsNone());
}

void ASpectreInteractableProp::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	if (bHiddenUnlessUsable)
	{
		UsableWhen->OnChanged.AddWeakLambda(this, [this](bool bPassing)
		{
			SetActorHiddenInGame(!bPassing);
			SetActorEnableCollision(bPassing);
		});
	}
}

void ASpectreInteractableProp::Interact(APawn& User)
{
	bUsed = bOnce;
	FSpectreAction::ExecuteAll(Actions, *GetGameInstance());
	if (!DialogueId.IsNone())
	{
		GetGameInstance()->GetSubsystem<USpectreDialogueSubsystem>()->StartDialogue(DialogueId);
	}
}

// --- ASpectreQuestTrigger ---

ASpectreQuestTrigger::ASpectreQuestTrigger()
{
	PrimaryActorTick.bCanEverTick = true;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetBoxExtent(FVector(100.f));
	Box->SetCollisionProfileName(TEXT("Trigger"));
	Box->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::HandleOverlap);
	SetRootComponent(Box);
}

void ASpectreQuestTrigger::HandleOverlap(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComponent, int32 BodyIndex, bool bFromSweep, const FHitResult& Hit)
{
	const APawn* Pawn = Cast<APawn>(Other);
	if (Pawn && Pawn->IsPlayerControlled())
	{
		SetActorTickEnabled(true);
	}
}

void ASpectreQuestTrigger::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	// It starts out ticking: whoever arrives inside of it never comes in.
	if (!Pawn) { return; }
	if (!Box->IsOverlappingActor(Pawn))
	{
		SetActorTickEnabled(false);
	}
	else if (Pawn->GetVelocity().Size2D() >= MinimumSpeed)
	{
		SetActorTickEnabled(false);
		GetGameInstance()->GetSubsystem<USpectreQuestSubsystem>()->DispatchEvent(EventId);
	}
}

// --- ASpectreDoor ---

ASpectreDoor::ASpectreDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Panel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Panel"));
	Panel->SetupAttachment(RootComponent);
	Panel->SetStaticMesh(Cube.Object);
	Panel->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	OpenWhen = CreateDefaultSubobject<USpectreConditionComponent>(TEXT("OpenWhen"));
}

void ASpectreDoor::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	OpenWhen->OnChanged.AddUObject(this, &ThisClass::SetOpen);
}

void ASpectreDoor::SetOpen(bool bInOpen)
{
	bOpen = bInOpen;
	SetActorTickEnabled(true);
}

void ASpectreDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Target = bOpen ? 1.f : 0.f;
	OpenAmount = FMath::FInterpConstantTo(OpenAmount, Target, DeltaSeconds, 1.f / FMath::Max(OpenSeconds, 0.05f));
	Panel->SetRelativeLocation(OpenOffset * FMath::InterpEaseInOut(0.f, 1.f, OpenAmount, 2.f));
	if (OpenAmount == Target)
	{
		SetActorTickEnabled(false);
	}
}

#undef LOCTEXT_NAMESPACE
