// Star Wars: The Spectre - shared body for the player, NPCs and enemies.

#include "Player/SpectreCharacterBase.h"
#include "Animation/AnimInstance.h"
#include "Combat/SpectreCombatComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "Player/SpectreBodyMeshComponent.h"
#include "Player/SpectreFaceComponent.h"
#include "Player/SpectreFigureComponent.h"
#include "Player/SpectreRobeComponent.h"
#include "SpectreCore.h"
#include "World/SpectreStageActors.h"

namespace
{
	constexpr float StandingHalfHeight = 92.f;
	constexpr float CrouchedHalfHeight = 56.f;
	/** How far below the last footing somebody may be before it is asked whether there is any ground at all. */
	constexpr float DeepFall = 600.f;

	/** Which of the two bodies fits somebody. The story says so for the people in it; for the rest their name decides, always the same way. */
	bool IsBroad(const FString& Name)
	{
		static const TCHAR* const Broad[] = { TEXT("Jorad"), TEXT("Rhyne"), TEXT("Tovan"), TEXT("Vorun"), TEXT("Malivar"), TEXT("Rusk"), TEXT("Orlin"), TEXT("Veyr"), TEXT("Raxen"), TEXT("Brakk"), TEXT("Kadr"), TEXT("Selan"), TEXT("Marren"), TEXT("Varko"), TEXT("Drel"),
			TEXT("VornKade"), TEXT("Ghakko"), TEXT("Tarin"), TEXT("Davin"), TEXT("JassOrlo"), TEXT("Vethric"), TEXT("TempleGuard"), TEXT("Slate"), TEXT("Dral"), TEXT("RepublicCaptain"), TEXT("Morrow"), TEXT("Doorman"), TEXT("Dealer"), TEXT("PitFighter"), TEXT("Muscle"), TEXT("Brute"), TEXT("AXIOM"), TEXT("JINX"), TEXT("Tusk"), TEXT("HoodedFigure"), TEXT("Korga"), TEXT("Dax"), TEXT("HuttCook") };
		static const TCHAR* const Slender[] = { TEXT("Talia"), TEXT("Nira"), TEXT("Mira"), TEXT("Shyrra"), TEXT("Vorga"), TEXT("Sella"), TEXT("Juno"), TEXT("Elo"), TEXT("Sura"), TEXT("Sira"), TEXT("Selka"), TEXT("Vane"), TEXT("Kell"), TEXT("Delegate"), TEXT("Elira"), TEXT("Nalia"), TEXT("Meral"), TEXT("GateMother"), TEXT("Senya"), TEXT("Yara"), TEXT("Vesha"), TEXT("Meli") };
		for (const TCHAR* Word : Broad) { if (Name.StartsWith(Word, ESearchCase::CaseSensitive) || Name.EndsWith(Word, ESearchCase::CaseSensitive)) { return true; } }
		for (const TCHAR* Word : Slender) { if (Name.StartsWith(Word, ESearchCase::CaseSensitive)) { return false; } }
		return !Name.IsEmpty() && Name != TEXT("Player") && (FCrc::StrCrc32(*Name) >> 3) % 2 == 0;
	}
}

ASpectreCharacterBase::ASpectreCharacterBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<USpectreBodyMeshComponent>(ACharacter::MeshComponentName))
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(38.f, StandingHalfHeight);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -StandingHalfHeight), FRotator(0.f, -90.f, 0.f));

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->GetNavAgentPropertiesRef().bCanCrouch = true;
	Movement->SetCrouchedHalfHeight(CrouchedHalfHeight);

	Figure = CreateDefaultSubobject<USpectreFigureComponent>(TEXT("Figure"));
	Figure->SetupAttachment(GetCapsuleComponent());

	SkeletalBody = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple")));
	BodyAnimation = TSoftClassPtr<UAnimInstance>(FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C")));
}

void ASpectreCharacterBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyBody();
}

void ASpectreCharacterBase::BeginPlay()
{
	Super::BeginPlay();
	// Construction does not run again for characters placed in a level.
	ApplyBody();
	if (!RiderId.IsNone())
	{
		const FTransform Place = GetActorTransform();
		Rider = GetWorld()->SpawnActorDeferred<ASpectreExtra>(ASpectreExtra::StaticClass(), Place, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		Rider->CharacterId = RiderId;
		Rider->PlaceholderColour = FLinearColor(0.3f, 0.28f, 0.26f);
		Rider->bCarried = true;
		Rider->FinishSpawning(Place);
		Rider->SetActorEnableCollision(false);
		Rider->SetActorHiddenInGame(IsHidden());
		// After the animal has moved.
		Rider->AddTickPrerequisiteActor(this);
	}
}

void ASpectreCharacterBase::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Rider) { Rider->Destroy(); }
	Super::EndPlay(Reason);
}

void ASpectreCharacterBase::ApplyBody()
{
	const bool bHasBody = !SkeletalBody.IsNull() && FPackageName::DoesPackageExist(SkeletalBody.GetLongPackageName());
	if (bHasBody)
	{
		// Broad or slender: the cast were all cut from one pattern before. The player decides, and may change their mind.
		const TSoftObjectPtr<USkeletalMesh> Broad(FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple")));
		const TSoftObjectPtr<USkeletalMesh>& Slender = GetDefault<ASpectreCharacterBase>()->SkeletalBody;
		if (SkeletalBody == Slender || SkeletalBody == Broad)
		{
			const bool bBroad = IsPlayerControlled() || GetCastName() == TEXT("Player") ? GetLook().Breadth > 1.04f : IsBroad(GetCastName());
			SkeletalBody = bBroad && FPackageName::DoesPackageExist(Broad.GetLongPackageName()) ? Broad : Slender;
		}
		GetMesh()->SetSkeletalMesh(SkeletalBody.LoadSynchronous());
		if (!BodyAnimation.IsNull() && FPackageName::DoesPackageExist(BodyAnimation.GetLongPackageName()))
		{
			GetMesh()->SetAnimInstanceClass(BodyAnimation.LoadSynchronous());
		}
		if (HasActorBegunPlay() || IsActorBeginningPlay())
		{
			Dress();
		}
		Figure->Clear();
		return;
	}
	Figure->Build(FigureKind, PlaceholderColour, GetLook());
	// In the editor nothing ticks: take up a first pose now.
	FTransform Space;
	FSpectrePose Pose;
	FSpectreBodyMotion Motion;
	DescribeBody(Space, Pose, Motion);
	Figure->Animate(Space, Pose, Motion, 0.f);
}

FString ASpectreCharacterBase::GetCastName() const
{
	if (!CharacterId.IsNone()) { return CharacterId.ToString(); }
	return Combat && Combat->IsReady() ? Combat->GetFighter().Data->CombatantId.ToString() : FString();
}

void ASpectreCharacterBase::Dress()
{
	const TCHAR* const Path = TEXT("/Game/Surfaces/M_Outfit");
	UMaterialInterface* Outfit = FPackageName::DoesPackageExist(Path) ? LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Surfaces/M_Outfit.M_Outfit")) : nullptr;
	if (!Outfit) { return; }
	const FString Name = GetCastName();
	auto Is = [&Name](std::initializer_list<const TCHAR*> Words) { for (const TCHAR* Word : Words) { if (Name.Contains(Word, ESearchCase::CaseSensitive)) { return true; } } return false; };
	const bool bPlayer = IsPlayerControlled() || Name == TEXT("Player");
	const bool bMachine = !bPlayer && Is({ TEXT("AXIOM"), TEXT("Axiom"), TEXT("JINX"), TEXT("Jinx"), TEXT("Droid") });
	const bool bArmour = !bPlayer && Is({ TEXT("Soldier"), TEXT("Trooper"), TEXT("Sergeant"), TEXT("Captain"), TEXT("Guard"), TEXT("Gunner"), TEXT("Gun"), TEXT("Lancer"), TEXT("Marksman"), TEXT("Sentry"), TEXT("Mando"), TEXT("Rusk"), TEXT("Kadr"), TEXT("Kell"), TEXT("Bodyguard"), TEXT("Saboteur"), TEXT("Contract"), TEXT("Hunter"), TEXT("Marren"), TEXT("Constable"), TEXT("Shield"), TEXT("Pirate"), TEXT("Tarin"), TEXT("Raxus"), TEXT("Korga"), TEXT("Dax") });
	const bool bUniform = !bPlayer && Is({ TEXT("Orlin"), TEXT("Veyr"), TEXT("Senate"), TEXT("Delegate"), TEXT("Officer"), TEXT("Adjutant"), TEXT("Dealer"), TEXT("Commander"), TEXT("Technician"), TEXT("Broker"), TEXT("Courier"), TEXT("Comms"), TEXT("Agent"), TEXT("Pilot"), TEXT("Doorman"), TEXT("Selka"), TEXT("Vorga"), TEXT("Drel"), TEXT("Sella"), TEXT("Juno"), TEXT("Medic"), TEXT("Quill") });
	const bool bHooded = !bPlayer && Is({ TEXT("SithInitiate"), TEXT("Agent"), TEXT("Courtier"), TEXT("NightNovice"), TEXT("Vethric"), TEXT("Underling"), TEXT("Pale"), TEXT("HoodedFigure") });
	FSpectreLook Look = GetLook();
	const bool bBroad = bPlayer ? Look.Breadth > 1.04f : IsBroad(Name);
	if (!bPlayer && Look.Hair == TEXT("Bald") && !bBroad) { Look.Hair = TEXT("Tied"); }
	const uint32 Hash = FCrc::StrCrc32(*Name);
	// Soldiers of the line keep their helmets on. Whoever has a name shows a face.
	const bool bHelmet = bArmour && Is({ TEXT("Soldier"), TEXT("Trooper"), TEXT("Guard"), TEXT("Gunner"), TEXT("Lancer"), TEXT("Marksman"), TEXT("Sentry"), TEXT("Mando"), TEXT("Bodyguard"), TEXT("Saboteur"), TEXT("Shield"), TEXT("Pirate") });
	const bool bFace = !bMachine && !bHelmet && TakeShape(Look, bBroad, bArmour, bHooded || Look.Hair == TEXT("Hood"));
	const bool bLong = Look.Hair == TEXT("Long") || Look.Hair == TEXT("Tied");
	const FLinearColor Under = FMath::Lerp(PlaceholderColour * 0.42f, FLinearColor(0.09f, 0.075f, 0.06f), 0.35f);
	const FLinearColor Leathers[] = { { 0.075f, 0.04f, 0.022f }, { 0.03f, 0.028f, 0.028f }, { 0.12f, 0.066f, 0.034f }, { 0.05f, 0.032f, 0.024f } };
	USkeletalMeshComponent* Worn = Flesh ? Flesh.Get() : GetMesh();
	for (int32 Slot = 0; Slot < Worn->GetNumMaterials(); ++Slot)
	{
		UMaterialInstanceDynamic* Cloth = Worn->CreateDynamicMaterialInstance(Slot, Outfit);
		if (!Cloth) { continue; }
		Cloth->SetScalarParameterValue(TEXT("Kind"), bMachine ? 2.f : bArmour ? 1.f : bUniform ? 3.f : 0.f);
		// The flesh ends at the neck, and the head it was made for would reach this high.
		Cloth->SetScalarParameterValue(TEXT("Tall"), Flesh ? 160.7f : GetMesh()->GetSkeletalMeshAsset()->GetImportedBounds().GetBox().Max.Z);
		Cloth->SetScalarParameterValue(TEXT("Male"), Flesh && bBroad ? 1.f : 0.f);
		Cloth->SetScalarParameterValue(TEXT("HideHead"), bFace && !Flesh ? 151.f : 0.f);
		Cloth->SetScalarParameterValue(TEXT("Loose"), Flesh ? (bUniform ? 0.75f : 1.f) : 0.f);
		Cloth->SetVectorParameterValue(TEXT("Main"), PlaceholderColour);
		Cloth->SetVectorParameterValue(TEXT("Second"), Under.CopyWithNewOpacity(1.f));
		Cloth->SetVectorParameterValue(TEXT("Leather"), Leathers[(Hash >> 9) % UE_ARRAY_COUNT(Leathers)] * (Flesh ? 0.45f : 1.f));
		Cloth->SetVectorParameterValue(TEXT("Skin"), Look.Skin);
		Cloth->SetVectorParameterValue(TEXT("Hair"), Look.HairColour);
		Cloth->SetScalarParameterValue(TEXT("HairKind"), bHooded || Look.Hair == TEXT("Hood") ? 2.f : Look.Hair == TEXT("Bald") ? 0.f : 1.f);
		Cloth->SetScalarParameterValue(TEXT("HairLength"), bLong ? 1.6f : 0.85f);
		Cloth->SetScalarParameterValue(TEXT("Gloves"), bUniform || (Hash >> 4) % 3 == 0 ? 1.f : 0.f);
	}
	if (!bFace) { return; }
	// Nobody is told who it is, so there is nothing to see under that hood (GDD 12.1).
	if (Name == TEXT("HoodedFigure")) { Face->SetVisibility(false); }
	UStaticMesh* RobeShape = Flesh && FPackageName::DoesPackageExist(TEXT("/Game/Kit/SM_Robe")) ? LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Kit/SM_Robe.SM_Robe")) : nullptr;
	UMaterialInterface* RobeCloth = RobeShape ? LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Surfaces/M_Robe.M_Robe")) : nullptr;
	if (RobeCloth)
	{
		if (!Robe)
		{
			Robe = NewObject<USpectreRobeComponent>(this, TEXT("Robe"));
			Robe->SetStaticMesh(RobeShape);
			Robe->SetupAttachment(GetMesh());
			Robe->RegisterComponent();
			Robe->AddTickPrerequisiteComponent(GetMesh());
		}
		UMaterialInstanceDynamic* Hanging = Robe->CreateDynamicMaterialInstance(0, RobeCloth);
		Hanging->SetVectorParameterValue(TEXT("Main"), PlaceholderColour);
		Hanging->SetVectorParameterValue(TEXT("Second"), Under.CopyWithNewOpacity(1.f));
		// A robe reaches below the knee, a coat ends above it.
		Hanging->SetScalarParameterValue(TEXT("Long"), bUniform ? 0.82f : bHooded ? 1.72f : 1.42f);
		Hanging->SetScalarParameterValue(TEXT("Flare"), bUniform ? 1.f : 2.5f);
	}
	for (UMeshComponent* Part : TArray<UMeshComponent*>{ Face })
	{
		for (int32 Slot = 0; Slot < Part->GetNumMaterials(); ++Slot)
		{
			UMaterialInstanceDynamic* Skin = Cast<UMaterialInstanceDynamic>(Part->GetMaterial(Slot));
			if (!Skin) { continue; }
			Skin->SetVectorParameterValue(TEXT("Main"), PlaceholderColour);
			Skin->SetVectorParameterValue(TEXT("Second"), Under.CopyWithNewOpacity(1.f));
			Skin->SetScalarParameterValue(TEXT("Loose"), Flesh ? (bUniform ? 0.79f : 1.05f) : 0.5f);
			// Crossed over for a robe, closed to the throat for a uniform or a breastplate.
			Skin->SetVectorParameterValue(TEXT("Collar"), bUniform || bArmour ? FLinearColor(145.6f, 0.05f, 0.f) : FLinearColor(138.5f, 1.15f, 0.f));
		}
	}
}

bool ASpectreCharacterBase::TakeShape(const FSpectreLook& Look, bool bBroad, bool bPlates, bool bHooded)
{
	static const TCHAR* const HeadPath = TEXT("/MetaHumanCharacter/Face/SKM_Face");
	static const TCHAR* const FleshPath = TEXT("/MetaHumanCharacter/Body/IdentityTemplate/SKM_Body");
	auto Load = []<typename AssetClass>(AssetClass*& Out, const FString& Package)
	{
		Out = FPackageName::DoesPackageExist(Package) ? LoadObject<AssetClass>(nullptr, *(Package + TEXT(".") + FPackageName::GetShortName(Package))) : nullptr;
		return Out != nullptr;
	};
	USkeletalMesh* HeadMesh = nullptr;
	USkeletalMesh* FleshMesh = nullptr;
	UMaterialInterface* SkinMaterial = nullptr;
	UMaterialInterface* EyeMaterial = nullptr;
	UMaterialInterface* HairMaterial = nullptr;
	if (!Load(HeadMesh, HeadPath) || !Load(FleshMesh, FleshPath) || !Load(SkinMaterial, TEXT("/Game/Surfaces/M_Skin")) || !Load(EyeMaterial, TEXT("/Game/Surfaces/M_Eye")) || !Load(HairMaterial, TEXT("/Game/Surfaces/M_Hair"))) { return false; }

	if (!Face)
	{
		Face = NewObject<USpectreFaceComponent>(this, TEXT("Face"));
		Face->SetupAttachment(GetMesh());
		Face->SetSkeletalMeshAsset(HeadMesh);
		Face->RegisterComponent();
		Face->AddTickPrerequisiteComponent(GetMesh());
	}
	if (!Flesh && !bPlates)
	{
		Flesh = NewObject<USkeletalMeshComponent>(this, TEXT("Flesh"));
		Flesh->SetupAttachment(GetMesh());
		Flesh->SetSkeletalMeshAsset(FleshMesh);
		Flesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Flesh->SetDisablePostProcessBlueprint(true);
		Flesh->bUseAttachParentBound = true;
		Flesh->RegisterComponent();
		Flesh->SetLeaderPoseComponent(GetMesh());
	}
	if (Flesh)
	{
		// The body below may have been exchanged.
		Flesh->SetLeaderPoseComponent(GetMesh(), true);
		// It goes on moving, for the flesh, the weapon and the head to follow.
		GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		GetMesh()->SetRenderInMainPass(false);
		GetMesh()->SetRenderInDepthPass(false);
		GetMesh()->SetCastShadow(false);
		GetMesh()->SetVisibleInRayTracing(false);
		GetMesh()->bAffectDynamicIndirectLighting = false;
	}

	// The same name always gives the same person.
	FRandomStream Random(FCrc::StrCrc32(*(GetCastName() + TEXT("Face"))));
	auto Between = [&Random](float Low, float High) { return Random.FRandRange(Low, High); };
	const bool bOld = Look.HairColour.GetLuminance() > 0.24f && Look.HairColour.R - Look.HairColour.B < 0.08f;
	const TPair<const TCHAR*, float> Features[] = {
		{ TEXT("Jaw"), bBroad ? Between(0.15f, 0.95f) : Between(-0.75f, 0.05f) }, { TEXT("Chin"), bBroad ? Between(-0.1f, 0.6f) : Between(-0.4f, 0.2f) },
		{ TEXT("Nose"), bBroad ? Between(-0.1f, 0.65f) : Between(-0.55f, 0.15f) }, { TEXT("Bridge"), Between(-0.25f, 0.4f) },
		{ TEXT("Cheek"), Between(-0.45f, 0.5f) }, { TEXT("Brow"), bBroad ? Between(0.f, 0.3f) : Between(-0.2f, 0.05f) },
		{ TEXT("Lips"), bBroad ? Between(-0.2f, 0.1f) : Between(0.f, 0.3f) }, { TEXT("Neck"), bBroad ? Between(0.2f, 0.9f) : Between(-0.5f, 0.f) } };
	// Players choose their own looks, and nobody asked them about a beard.
	const bool bChosen = IsPlayerControlled() || CharacterId == TEXT("Player") || CharacterId.IsNone();
	const float Beard = bBroad && !bChosen ? Random.FRand() : 0.f;
	static const FLinearColor Irises[] = { { 0.1f, 0.045f, 0.02f }, { 0.07f, 0.03f, 0.015f }, { 0.13f, 0.09f, 0.035f }, { 0.09f, 0.15f, 0.2f }, { 0.08f, 0.13f, 0.07f }, { 0.13f, 0.15f, 0.16f } };
	const FLinearColor Iris = Irises[Random.RandHelper(UE_ARRAY_COUNT(Irises))];
	const FLinearColor Hair = Look.HairColour.CopyWithNewOpacity(1.f);
	const bool bBald = Look.Hair == TEXT("Bald");
	const FReferenceSkeleton& Skeleton = GetMesh()->GetSkeletalMeshAsset()->GetRefSkeleton();
	for (int32 Slot = 0; Slot < Face->GetNumMaterials(); ++Slot)
	{
		const FString Name = Face->GetMaterialSlotNames().IsValidIndex(Slot) ? Face->GetMaterialSlotNames()[Slot].ToString() : FString();
		if (Name.StartsWith(TEXT("head_")))
		{
			UMaterialInstanceDynamic* Skin = Face->CreateDynamicMaterialInstance(Slot, SkinMaterial);
			for (const TPair<const TCHAR*, float>& Feature : Features) { Skin->SetScalarParameterValue(Feature.Key, Feature.Value); }
			Skin->SetVectorParameterValue(TEXT("Skin"), Look.Skin);
			Skin->SetVectorParameterValue(TEXT("Hair"), Hair);
			Skin->SetScalarParameterValue(TEXT("Stubble"), bBroad ? (Beard > 0.3f ? 0.55f : 0.2f) : 0.f);
			Skin->SetScalarParameterValue(TEXT("Scalp"), bBald ? 0.12f : 1.f);
			Skin->SetScalarParameterValue(TEXT("Lines"), bOld ? 1.f : Between(0.f, 0.35f));
			if (!bBroad) { Skin->SetVectorParameterValue(TEXT("LipColour"), FLinearColor(Look.Skin.R * 0.62f, Look.Skin.G * 0.28f, Look.Skin.B * 0.3f, Between(0.2f, 0.8f))); }
		}
		else if (Name.StartsWith(TEXT("eyeLeft")) || Name.StartsWith(TEXT("eyeRight")))
		{
			Face->CreateDynamicMaterialInstance(Slot, EyeMaterial)->SetVectorParameterValue(TEXT("Iris"), Iris);
		}
		else if (Name.StartsWith(TEXT("eyelashes")))
		{
			UMaterialInterface* Lashes = nullptr;
			if (Load(Lashes, TEXT("/MetaHumanCharacter/Materials/MI_Eyelashes_HigherLODs"))) { Face->SetMaterial(Slot, Lashes); }
		}
	}

	for (UStaticMeshComponent* Old : Hairs) { if (Old) { Old->DestroyComponent(); } }
	Hairs.Reset();
	const int32 HeadBone = Skeleton.FindBoneIndex(TEXT("head"));
	if (HeadBone == INDEX_NONE) { return true; }
	FTransform HeadAtRest = FTransform::Identity;
	for (int32 Index = HeadBone; Index != INDEX_NONE; Index = Skeleton.GetParentIndex(Index)) { HeadAtRest *= Skeleton.GetRefBonePose()[Index]; }
	auto Wear = [&](const TCHAR* ShapeName, UMaterialInterface* Material, float Greying) -> UMaterialInstanceDynamic*
	{
		UStaticMesh* Shape = nullptr;
		if (!Load(Shape, FString(TEXT("/Game/Kit/")) + ShapeName) || !Material) { return nullptr; }
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
		Part->SetStaticMesh(Shape);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCanEverAffectNavigation(false);
		Part->SetupAttachment(GetMesh(), TEXT("head"));
		// The strands were grown upright; the bone lies on its side.
		Part->SetRelativeRotation(HeadAtRest.GetRotation().Inverse());
		Part->RegisterComponent();
		Hairs.Add(Part);
		UMaterialInstanceDynamic* Look2 = Part->CreateDynamicMaterialInstance(0, Material);
		Look2->SetVectorParameterValue(TEXT("Hair"), Hair);
		Look2->SetScalarParameterValue(TEXT("Grey"), Greying);
		for (const TPair<const TCHAR*, float>& Feature : Features) { Look2->SetScalarParameterValue(Feature.Key, Feature.Value); }
		return Look2;
	};
	const float Grey = bOld ? 0.35f : Random.FRand() < 0.2f ? 0.12f : 0.f;
	Wear(TEXT("SM_Brows"), HairMaterial, 0.f);
	if (bHooded)
	{
		UMaterialInterface* Wool = nullptr;
		if (Load(Wool, TEXT("/Game/Surfaces/MI_TempleCloth_Moving")))
		{
			if (UMaterialInstanceDynamic* Hood = Wear(TEXT("SM_Hood"), Wool, 0.f)) { Hood->SetVectorParameterValue(TEXT("Tint"), PlaceholderColour * 0.55f); }
		}
	}
	else if (!bBald)
	{
		const bool bLong = Look.Hair == TEXT("Long"), bTied = Look.Hair == TEXT("Tied");
		Wear(bLong ? TEXT("SM_HairLong") : bTied ? TEXT("SM_HairTied") : bBroad && Random.FRand() < 0.4f ? TEXT("SM_HairCrop") : TEXT("SM_HairShort"), HairMaterial, Grey);
	}
	if (Beard > 0.55f) { Wear(Beard > 0.84f ? TEXT("SM_BeardFull") : TEXT("SM_BeardShort"), HairMaterial, Grey); }
	return true;
}


FSpectreLook ASpectreCharacterBase::GetLook() const
{
	// The same person always looks the same, and two people seldom do.
	static const FLinearColor Skins[] = { { 0.55f, 0.36f, 0.26f }, { 0.42f, 0.24f, 0.15f }, { 0.24f, 0.12f, 0.07f }, { 0.12f, 0.055f, 0.03f }, { 0.62f, 0.45f, 0.35f }, { 0.33f, 0.18f, 0.1f } };
	static const FLinearColor HairColours[] = { { 0.02f, 0.015f, 0.012f }, { 0.08f, 0.035f, 0.015f }, { 0.2f, 0.125f, 0.05f }, { 0.35f, 0.34f, 0.33f }, { 0.075f, 0.018f, 0.007f } };
	static const FName Styles[] = { TEXT("Short"), TEXT("Long"), TEXT("Tied"), TEXT("Bald"), TEXT("Short") };
	FSpectreLook Look;
	const uint32 Hash = FCrc::StrCrc32(*CharacterId.ToString());
	Look.Skin = Skins[Hash % UE_ARRAY_COUNT(Skins)];
	Look.HairColour = HairColours[(Hash >> 6) % UE_ARRAY_COUNT(HairColours)];
	Look.Hair = Styles[(Hash >> 12) % UE_ARRAY_COUNT(Styles)];
	return Look;
}

void ASpectreCharacterBase::DescribeBody(FTransform& OutSpace, FSpectrePose& OutPose, FSpectreBodyMotion& OutMotion) const
{
	const UCharacterMovementComponent* Movement = GetCharacterMovement();
	OutMotion.Velocity = Movement->Velocity;
	OutMotion.bAirborne = Movement->IsFalling();
	if (Combat && Combat->IsReady())
	{
		OutSpace = Combat->GetPoseSpace();
		OutPose = Combat->GetPose();
		OutMotion.bArmed = Combat->GetState().bArmed;
		if (const USpectreCombatComponent* Target = Combat->GetTarget(); Target && Combat->IsAlive()) { OutMotion.LookAt = Target->GetChestLocation(); }
		return;
	}
	const UCapsuleComponent* Capsule = GetCapsuleComponent();
	// With every rotation, not only the turn: levels and cinematics tip over whoever falls.
	const FQuat Rotation = Capsule->GetComponentQuat();
	OutSpace = FTransform(Rotation, Capsule->GetComponentLocation() - Rotation.GetUpVector() * (Capsule->GetScaledCapsuleHalfHeight() + SpectreBody::FeetZ * BodyScale), FVector(BodyScale));
	OutPose = FSpectrePose();
	if (bKneels)
	{
		OutPose.Grip = FVector(58.f, 40.f, -78.f);
		OutPose.OffHand = FVector(50.f, -46.f, -78.f);
		OutPose.Bend = 34.f;
		OutPose.Crouch = 1.f;
	}
}

void ASpectreCharacterBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Figure->SetComponentTickEnabled(Figure->IsBuilt() && !IsHidden());
	if (Rider)
	{
		const FTransform Saddle = Figure->GetSaddle();
		Rider->SetActorLocationAndRotation(Saddle.GetLocation() + Saddle.GetRotation().GetUpVector() * Rider->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), Saddle.GetRotation());
		Rider->SetActorHiddenInGame(IsHidden());
	}
	KeepInWorld(DeltaSeconds);
}

void ASpectreCharacterBase::KeepInWorld(float DeltaSeconds)
{
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	const FVector Here = GetActorLocation();
	if (Movement->IsMovingOnGround())
	{
		FootingTimer -= DeltaSeconds;
		if (FootingTimer > 0.f) { return; }
		FootingTimer = 0.5f;
		Footing[0] = Footings > 0 ? Footing[1] : Here;
		Footing[1] = Here;
		Footings = FMath::Min(Footings + 1, 2);
		return;
	}
	if (Footings == 0 || !Movement->IsFalling() || Here.Z > Footing[0].Z - DeepFall || (Combat && Combat->IsReady() && !Combat->IsAlive())) { return; }
	// A long way down is fine, as long as there is something at the end of it.
	FHitResult Below;
	if (GetWorld()->LineTraceSingleByObjectType(Below, Here, Here - FVector(0.f, 0.f, 20000.f), FCollisionObjectQueryParams(ECC_WorldStatic))) { return; }
	UE_LOG(LogSpectre, Warning, TEXT("%s fell out of the world near %s, and is put back."), *GetName(), *Footing[1].ToCompactString());
	Movement->StopMovementImmediately();
	TeleportTo(Footing[0], GetActorRotation());
}

void ASpectreCharacterBase::MoveBlockedBy(const FHitResult& Impact)
{
	Super::MoveBlockedBy(Impact);
	if (Combat && Combat->IsReady()) { Combat->HandleBlocked(Impact); }
}

void ASpectreCharacterBase::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	if (Combat && Combat->IsReady()) { Combat->HandleLanded(); }
}
