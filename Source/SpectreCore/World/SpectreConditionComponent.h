// Star Wars: The Spectre - lets a level actor follow the story.

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Narrative/SpectreNarrativeTypes.h"
#include "SpectreConditionComponent.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FSpectreConditionsChanged, bool /*bPassing*/);

/** Re-checks its conditions whenever the story or a quest changes, and reports when the answer does. */
UCLASS(ClassGroup = (Spectre), meta = (BlueprintSpawnableComponent))
class SPECTRECORE_API USpectreConditionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USpectreConditionComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	TArray<FSpectreCondition> Conditions;

	/** Any one of these is enough by itself, for a door that opens to more than one kind of guest. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	TArray<FSpectreCondition> Alternatives;

	bool ArePassing() const { return bPassing; }

	/** Evaluates another list against the same story. */
	bool Evaluate(const TArray<FSpectreCondition>& Others) const;

	/** Also fires once from BeginPlay with the starting answer, so bind before then. */
	FSpectreConditionsChanged OnChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void Refresh();
	bool EvaluateOwn() const;
	void HandleQuestUpdated(FName QuestId) { Refresh(); }

	bool bPassing = false;
};
