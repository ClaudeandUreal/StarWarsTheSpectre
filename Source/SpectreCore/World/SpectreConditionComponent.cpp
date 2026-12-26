// Star Wars: The Spectre - lets a level actor follow the story.

#include "World/SpectreConditionComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Quests/SpectreQuestSubsystem.h"
#include "Story/SpectreStorySubsystem.h"

USpectreConditionComponent::USpectreConditionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void USpectreConditionComponent::BeginPlay()
{
	Super::BeginPlay();
	if (const UGameInstance* Game = GetWorld()->GetGameInstance())
	{
		Game->GetSubsystem<USpectreStorySubsystem>()->OnStoryChanged.AddUObject(this, &ThisClass::Refresh);
		Game->GetSubsystem<USpectreQuestSubsystem>()->OnQuestUpdated.AddUObject(this, &ThisClass::HandleQuestUpdated);
	}
	bPassing = Evaluate(Conditions);
	OnChanged.Broadcast(bPassing);
}

void USpectreConditionComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (const UGameInstance* Game = GetWorld()->GetGameInstance())
	{
		if (USpectreStorySubsystem* Story = Game->GetSubsystem<USpectreStorySubsystem>())
		{
			Story->OnStoryChanged.RemoveAll(this);
		}
		if (USpectreQuestSubsystem* Quests = Game->GetSubsystem<USpectreQuestSubsystem>())
		{
			Quests->OnQuestUpdated.RemoveAll(this);
		}
	}
	Super::EndPlay(Reason);
}

bool USpectreConditionComponent::Evaluate(const TArray<FSpectreCondition>& Others) const
{
	const UGameInstance* Game = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	return Game && FSpectreCondition::EvaluateAll(Others, Game->GetSubsystem<USpectreStorySubsystem>()->GetState(), Game->GetSubsystem<USpectreQuestSubsystem>()->GetLog());
}

void USpectreConditionComponent::Refresh()
{
	const bool bNow = Evaluate(Conditions);
	if (bNow != bPassing)
	{
		bPassing = bNow;
		OnChanged.Broadcast(bPassing);
	}
}
