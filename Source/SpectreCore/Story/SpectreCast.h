// Star Wars: The Spectre - the named cast (GDD 3).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Story/SpectreTypes.h"
#include "SpectreCast.generated.h"

/** Ids of characters the story rules refer to directly. Everyone else exists only in the cast asset. */
namespace SpectreCharacters
{
	inline const FName Player(TEXT("Player"));
	inline const FName Narrator(TEXT("Narrator"));
	inline const FName Talia(TEXT("Talia"));
	inline const FName Tovan(TEXT("Tovan"));
	inline const FName Nira(TEXT("Nira"));
	inline const FName Sella(TEXT("Sella"));
	inline const FName Kadr(TEXT("Kadr"));
	inline const FName Vorun(TEXT("Vorun"));
	inline const FName Jorad(TEXT("Jorad"));
	inline const FName Senya(TEXT("Senya"));
	inline const FName Rhyne(TEXT("Rhyne"));
	inline const FName Malivar(TEXT("Malivar"));
	inline const FName Vorga(TEXT("Vorga"));
	inline const FName Veyr(TEXT("Veyr"));
	inline const FName Sira(TEXT("Sira"));
	inline const FName Axiom(TEXT("AXIOM-0"));
	inline const FName Jinx(TEXT("JINX-7"));
}

USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreCastMember
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast")
	FName CharacterId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast")
	FText DisplayName;

	/** Narrative role, kept as a writing reference. Never shown to the player: it can contain spoilers. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast")
	FString DesignRole;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast")
	bool bCompanion = false;

	/** Who fights when they come along: Combat/Combatants/<CombatantId>.json. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast")
	FName CombatantId;

	/** Preferred executioner when Veyr is spared (GDD 11.4). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast")
	bool bMorallyOpposesVeyr = false;

	/** Paths this companion will not walk with the player (GDD 6.3), unless they have come to trust them a great deal. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast")
	TArray<ESpectrePath> RefusesPaths;
};

USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreCastData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast", meta = (TitleProperty = "CharacterId"))
	TArray<FSpectreCastMember> Members;

	const FSpectreCastMember* Find(FName CharacterId) const
	{
		return Members.FindByPredicate([CharacterId](const FSpectreCastMember& Member) { return Member.CharacterId == CharacterId; });
	}

	bool IsCompanion(FName CharacterId) const
	{
		const FSpectreCastMember* Member = Find(CharacterId);
		return Member && Member->bCompanion;
	}
};

/** Imported from Narrative/Cast.json. */
UCLASS(BlueprintType)
class SPECTRECORE_API USpectreCastAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	static inline const FPrimaryAssetType AssetType = TEXT("SpectreCast");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast", meta = (ShowOnlyInnerProperties))
	FSpectreCastData Data;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override { return FPrimaryAssetId(AssetType, GetFName()); }
};
