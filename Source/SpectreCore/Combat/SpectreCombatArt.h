// Star Wars: The Spectre - meshes, materials and sounds of the combat prototype.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SpectreCombatArt.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class USceneComponent;
class USoundAttenuation;
class USoundBase;
class UStaticMesh;
class UStaticMeshComponent;

USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreSoundSet
{
	GENERATED_BODY()

	/** One is picked at random, never the same twice in a row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	TArray<TObjectPtr<USoundBase>> Variants;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	float Volume = 1.f;

	/** Random pitch change in both directions. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	float PitchVariation = 0.06f;
};

/** Names the sounds that combat asks for, so that finished recordings can replace the synthesised ones in the editor. */
UCLASS(BlueprintType)
class SPECTRECORE_API USpectreSoundBank : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	TMap<FName, FSpectreSoundSet> Sounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	TObjectPtr<USoundAttenuation> Attenuation;

	void Play(const UObject* Context, FName Name, const FVector& Location, float Volume = 1.f, float Pitch = 1.f);
	USoundBase* FindFirst(FName Name) const;

	/** Null in a clone whose content has not been built. */
	static USpectreSoundBank* Load();

private:
	TMap<FName, int32> LastPlayed;
};

namespace SpectreSounds
{
	inline const FName Ignite(TEXT("Ignite"));
	inline const FName Retract(TEXT("Retract"));
	inline const FName Hum(TEXT("Hum"));
	inline const FName SaberSwing(TEXT("SaberSwing"));
	inline const FName SaberHeavy(TEXT("SaberHeavy"));
	inline const FName SaberHit(TEXT("SaberHit"));
	inline const FName Clash(TEXT("Clash"));
	inline const FName Parry(TEXT("Parry"));
	inline const FName GuardBreak(TEXT("GuardBreak"));
	inline const FName Swing(TEXT("Swing"));
	inline const FName Shot(TEXT("Shot"));
	inline const FName Deflect(TEXT("Deflect"));
	inline const FName BoltImpact(TEXT("BoltImpact"));
	inline const FName ForcePush(TEXT("ForcePush"));
	inline const FName ForcePull(TEXT("ForcePull"));
	inline const FName BodyHit(TEXT("BodyHit"));
	inline const FName DroidBreak(TEXT("DroidBreak"));
	inline const FName Exposed(TEXT("Exposed"));
	inline const FName Finisher(TEXT("Finisher"));
	inline const FName Dodge(TEXT("Dodge"));
	/** Announces an attack that a plain block does not stop. */
	inline const FName Danger(TEXT("Danger"));
}

/** Shapes and materials shared by the figures, weapons and effects. */
namespace SpectreCombatArt
{
	enum class EShape : uint8
	{
		Cube,
		Cylinder,
		Sphere,
		Cone
	};

	enum class ELook : uint8
	{
		/** Color, Metallic, Roughness, Flash */
		Body,
		/** Color. Opaque light. */
		Core,
		/** Color. Soft light around a core. */
		Halo,
		/** Vertex colours. */
		Trail,
		/** Colour from three custom data floats per instance. */
		Spark,
		/** Heat */
		Scorch,
		/** Color */
		Shockwave
	};

	SPECTRECORE_API UStaticMesh* GetShape(EShape Shape);
	/** Falls back to an engine material if the content has not been built. */
	SPECTRECORE_API UMaterialInterface* GetMaterial(ELook Look);

	/**
	 * A shape without collision for use as a body part or weapon. It has no influence on indirect light, distance fields or
	 * ray tracing: dozens of small moving parts would cost more there than they add.
	 */
	SPECTRECORE_API UStaticMeshComponent* AddPart(USceneComponent& Parent, EShape Shape, ELook Look, const FLinearColor& Colour);
}
