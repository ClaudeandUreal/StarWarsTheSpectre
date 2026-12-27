// Star Wars: The Spectre - brings the active companions into a level (GDD 9).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SpectreParty.generated.h"

class ASpectreCharacter;
class ASpectreEnemyCharacter;
class USpectreConditionComponent;

/**
 * One in every level that companions come along to. They walk beside the player, leave it to the player to start a fight,
 * and get up again when it is over. Whoever has a part to play in the level itself, or in the fight going on, is left to it.
 */
UCLASS()
class SPECTRECORE_API ASpectreParty : public AActor
{
	GENERATED_BODY()

public:
	ASpectreParty();

	/** Some moments belong to the player alone. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<USpectreConditionComponent> AlongWhen;

	const TMap<FName, TObjectPtr<ASpectreEnemyCharacter>>& GetMembers() const { return Members; }

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	bool IsFighting() const;
	bool IsElsewhere(FName CharacterId) const;
	void Bring(FName CharacterId, FName CombatantId, const ASpectreCharacter& Player, int32 Place);
	void PutBeside(ASpectreEnemyCharacter& Member, const ASpectreCharacter& Player, int32 Place) const;
	void Help(FName CharacterId, ASpectreEnemyCharacter& Member, ASpectreCharacter& Player, bool bFighting);

	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<ASpectreEnemyCharacter>> Members;

	/** Seconds until a companion can do their special thing again. */
	TMap<FName, float> Pauses;
	/** How long somebody has been on the ground. */
	TMap<FName, float> DownFor;
	float NextLook = 0.f;
	float CalmFor = 0.f;
};
