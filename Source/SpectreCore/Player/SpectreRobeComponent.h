// Star Wars: The Spectre - the skirt of a robe or a coat, which hangs around both legs wherever they go.

#pragma once

#include "Components/StaticMeshComponent.h"
#include "CoreMinimal.h"
#include "SpectreRobeComponent.generated.h"

class USkeletalMeshComponent;

/**
 * No simulation: at every height the cloth takes the shape of a string drawn tight around the two legs, which the material works
 * out from where hips, knees and feet are. A little lag makes it swing.
 */
UCLASS()
class SPECTRECORE_API USpectreRobeComponent : public UStaticMeshComponent
{
	GENERATED_BODY()

public:
	USpectreRobeComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	static constexpr int32 Joints = 6;
	FVector Points[Joints] = {};
	FVector Swing = FVector::ZeroVector;
	FVector LastPlace = FVector::ZeroVector;
	bool bStarted = false;
};
