// Star Wars: The Spectre - meshes, materials and sounds of the combat prototype.

#include "Combat/SpectreCombatArt.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

// --- Sound ---

USpectreSoundBank* USpectreSoundBank::Load()
{
	const FString Package = TEXT("/Game/Combat/Audio/DA_CombatSounds");
	return FPackageName::DoesPackageExist(Package) ? LoadObject<USpectreSoundBank>(nullptr, *(Package + TEXT(".DA_CombatSounds"))) : nullptr;
}

USoundBase* USpectreSoundBank::FindFirst(FName Name) const
{
	const FSpectreSoundSet* Set = Sounds.Find(Name);
	return Set && !Set->Variants.IsEmpty() ? Set->Variants[0].Get() : nullptr;
}

void USpectreSoundBank::Play(const UObject* Context, FName Name, const FVector& Location, float Volume, float Pitch)
{
	const FSpectreSoundSet* Set = Sounds.Find(Name);
	if (!Set || Set->Variants.IsEmpty())
	{
		return;
	}
	int32& Last = LastPlayed.FindOrAdd(Name, INDEX_NONE);
	int32 Pick = FMath::RandHelper(Set->Variants.Num());
	if (Pick == Last) { Pick = (Pick + 1) % Set->Variants.Num(); }
	Last = Pick;
	UGameplayStatics::PlaySoundAtLocation(Context, Set->Variants[Pick], Location, FRotator::ZeroRotator, Volume * Set->Volume,
		Pitch * FMath::FRandRange(1.f - Set->PitchVariation, 1.f + Set->PitchVariation), 0.f, Attenuation);
}

// --- Shapes ---

UStaticMesh* SpectreCombatArt::GetShape(EShape Shape)
{
	static const TCHAR* const Paths[] = {
		TEXT("/Engine/BasicShapes/Cube.Cube"), TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), TEXT("/Engine/BasicShapes/Sphere.Sphere"), TEXT("/Engine/BasicShapes/Cone.Cone") };
	return LoadObject<UStaticMesh>(nullptr, Paths[static_cast<int32>(Shape)]);
}

UMaterialInterface* SpectreCombatArt::GetMaterial(ELook Look)
{
	static const TCHAR* const Names[] = { TEXT("M_Body"), TEXT("M_BladeCore"), TEXT("M_BladeHalo"), TEXT("M_BladeTrail"), TEXT("M_Spark"), TEXT("M_Scorch"), TEXT("M_Shockwave") };
	const FString Name = Names[static_cast<int32>(Look)];
	const FString Package = TEXT("/Game/Combat/Effects/") + Name;
	UMaterialInterface* Material = FPackageName::DoesPackageExist(Package) ? LoadObject<UMaterialInterface>(nullptr, *(Package + TEXT(".") + Name)) : nullptr;
	return Material ? Material : LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
}

UStaticMeshComponent* SpectreCombatArt::AddPart(USceneComponent& Parent, EShape Shape, ELook Look, const FLinearColor& Colour)
{
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(Parent.GetOwner(), NAME_None, RF_Transient | RF_DuplicateTransient);
	Part->SetupAttachment(&Parent);
	// Before it gets its mesh: that is when a part is reported to the navigation system, which never forgets it. Every
	// character would leave a hole in the navigation mesh where it appeared.
	Part->SetCanEverAffectNavigation(false);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetStaticMesh(GetShape(Shape));
	Part->SetGenerateOverlapEvents(false);
	Part->bAffectDynamicIndirectLighting = false;
	Part->bAffectDistanceFieldLighting = false;
	Part->bVisibleInRayTracing = false;
	Part->SetCastShadow(Look == ELook::Body);
	if (UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(GetMaterial(Look), Part))
	{
		Material->SetVectorParameterValue(TEXT("Color"), Colour);
		Part->SetMaterial(0, Material);
	}
	Part->RegisterComponent();
	return Part;
}
