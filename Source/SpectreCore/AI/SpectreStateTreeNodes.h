// Star Wars: The Spectre - the condition and the task that ST_Enemy is made of.

#pragma once

#include "AI/SpectreTactics.h"
#include "CoreMinimal.h"
#include "StateTreeConditionBase.h"
#include "StateTreeTaskBase.h"
#include "SpectreStateTreeNodes.generated.h"

USTRUCT()
struct FSpectreFactConditionData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Parameter")
	ESpectreFact Fact = ESpectreFact::Engaged;
};

/** Passes while something is true of the enemy; see FSpectreTactics::Assess. */
USTRUCT(meta = (DisplayName = "Spectre: Fact", Category = "Spectre"))
struct SPECTRECORE_API FSpectreFactCondition : public FStateTreeConditionCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FSpectreFactConditionData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

USTRUCT()
struct FSpectreTacticTaskData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Parameter")
	ESpectreTactic Tactic = ESpectreTactic::Nothing;

	/** The facts this state was chosen for. */
	UPROPERTY()
	uint32 Facts = 0;
};

/** Does one thing until it is finished or the situation changes. Then the tree chooses again. */
USTRUCT(meta = (DisplayName = "Spectre: Tactic", Category = "Spectre"))
struct SPECTRECORE_API FSpectreTacticTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FSpectreTacticTaskData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
};
