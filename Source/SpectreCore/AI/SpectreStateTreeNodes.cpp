// Star Wars: The Spectre - the condition and the task that ST_Enemy is made of.

#include "AI/SpectreStateTreeNodes.h"
#include "AI/SpectreEnemyController.h"
#include "StateTreeExecutionContext.h"

namespace
{
	ASpectreEnemyController* GetController(const FStateTreeExecutionContext& Context)
	{
		return Cast<ASpectreEnemyController>(Context.GetOwner());
	}
}

bool FSpectreFactCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const ASpectreEnemyController* Controller = GetController(Context);
	return Controller && FSpectreTactics::Has(Controller->GetFacts(), Context.GetInstanceData(*this).Fact);
}

EStateTreeRunStatus FSpectreTacticTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult&) const
{
	ASpectreEnemyController* Controller = GetController(Context);
	if (!Controller)
	{
		return EStateTreeRunStatus::Failed;
	}
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	Data.Facts = Controller->GetFacts();
	Controller->BeginTactic(Data.Tactic);
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FSpectreTacticTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	ASpectreEnemyController* Controller = GetController(Context);
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	if (Controller->GetFacts() != Data.Facts && Controller->MayReconsider())
	{
		return EStateTreeRunStatus::Succeeded;
	}
	return Controller->RunTactic(Data.Tactic, DeltaTime) ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Succeeded;
}
