// Star Wars: The Spectre - greybox materials and the Jedi Temple (GDD 19, phase 1).

#include "SpectreGreyboxMap.h"
#include "SpectreCreature.h"
#include "SpectrePeople.h"
#include "Story/SpectreGameplayTags.h"

#include "Materials/MaterialExpressionConstant.h"

#define LOCTEXT_NAMESPACE "SpectreGreybox"

namespace
{
	template <typename AssetClass>
	AssetClass* NewAsset(const FString& PackageName)
	{
		return NewObject<AssetClass>(CreatePackage(*PackageName), *FPackageName::GetShortName(PackageName), RF_Public | RF_Standalone);
	}

	SpectreGreybox::FPalette BuildPalette()
	{
		const FString Folder = TEXT("/Game/Greybox/");
		auto Existing = [](const FString& PackageName) -> UMaterialInterface*
		{
			return FPackageName::DoesPackageExist(PackageName) ? LoadObject<UMaterialInterface>(nullptr, *(PackageName + TEXT(".") + FPackageName::GetShortName(PackageName))) : nullptr;
		};
		auto Tint = [&](const TCHAR* Name, FLinearColor Colour, UMaterialInterface* Parent = nullptr) -> UMaterialInterface*
		{
			if (UMaterialInterface* Found = Existing(Folder + Name)) { return Found; }
			UMaterialInstanceConstant* Instance = NewAsset<UMaterialInstanceConstant>(Folder + Name);
			Instance->SetParentEditorOnly(Parent ? Parent : LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")));
			UMaterialEditingLibrary::SetMaterialInstanceVectorParameterValue(Instance, TEXT("Color"), Colour);
			SpectreContentPipeline::SaveAsset(*Instance);
			return Instance;
		};

		SpectreGreybox::FPalette Palette;
		Palette.Stone = Tint(TEXT("MI_Stone"), FLinearColor(0.60f, 0.55f, 0.46f));
		Palette.DarkStone = Tint(TEXT("MI_DarkStone"), FLinearColor(0.26f, 0.235f, 0.2f));
		Palette.Bronze = Tint(TEXT("MI_Bronze"), FLinearColor(0.32f, 0.17f, 0.06f));
		Palette.Metal = Tint(TEXT("MI_Metal"), FLinearColor(0.2f, 0.23f, 0.27f));
		Palette.Cloth = Tint(TEXT("MI_Cloth"), FLinearColor(0.07f, 0.13f, 0.28f));
		Palette.Hull = Tint(TEXT("MI_Hull"), FLinearColor(0.42f, 0.45f, 0.48f));
		Palette.Black = Tint(TEXT("MI_Black"), FLinearColor(0.045f, 0.045f, 0.055f));
		Palette.Rust = Tint(TEXT("MI_Rust"), FLinearColor(0.30f, 0.20f, 0.13f));
		Palette.Hazard = Tint(TEXT("MI_Hazard"), FLinearColor(0.62f, 0.40f, 0.05f));

		Palette.Glow = Existing(Folder + TEXT("M_Glow"));
		if (!Palette.Glow)
		{
			UMaterial* Glow = NewAsset<UMaterial>(Folder + TEXT("M_Glow"));
			Glow->SetShadingModel(MSM_Unlit);
			UMaterialExpressionVectorParameter* Colour = CastChecked<UMaterialExpressionVectorParameter>(UMaterialEditingLibrary::CreateMaterialExpression(Glow, UMaterialExpressionVectorParameter::StaticClass(), -300, 0));
			Colour->ParameterName = TEXT("Color");
			Colour->DefaultValue = FLinearColor(0.6f, 2.4f, 6.f);
			UMaterialEditingLibrary::ConnectMaterialProperty(Colour, FString(), MP_EmissiveColor);
			UMaterialEditingLibrary::RecompileMaterial(Glow);
			SpectreContentPipeline::SaveAsset(*Glow);
			Palette.Glow = Glow;
		}
		// Star fields draw many copies of one mesh.
		if (UMaterial* GlowBase = Palette.Glow->GetMaterial(); !GlowBase->GetUsageByFlag(MATUSAGE_InstancedStaticMeshes) || !GlowBase->GetUsageByFlag(MATUSAGE_Nanite))
		{
			bool bRecompile = false;
			UMaterialEditingLibrary::SetMaterialUsage(GlowBase, MATUSAGE_InstancedStaticMeshes, bRecompile);
			UMaterialEditingLibrary::SetMaterialUsage(GlowBase, MATUSAGE_Nanite, bRecompile);
			UMaterialEditingLibrary::RecompileMaterial(GlowBase);
			SpectreContentPipeline::SaveAsset(*GlowBase);
		}
		Palette.GlowRed = Tint(TEXT("MI_GlowRed"), FLinearColor(6.f, 0.12f, 0.08f), Palette.Glow);
		Palette.GlowGreen = Tint(TEXT("MI_GlowGreen"), FLinearColor(0.3f, 4.5f, 0.6f), Palette.Glow);
		Palette.GlowOrange = Tint(TEXT("MI_GlowOrange"), FLinearColor(8.f, 2.6f, 0.4f), Palette.Glow);
		Palette.GlowWhite = Tint(TEXT("MI_GlowWhite"), FLinearColor(2.6f, 2.7f, 3.f), Palette.Glow);

		Palette.Glass = Existing(Folder + TEXT("M_Glass"));
		if (UMaterial* Pane = Palette.Glass ? Palette.Glass->GetMaterial() : nullptr; Pane && !Pane->GetUsageByFlag(MATUSAGE_InstancedStaticMeshes))
		{
			bool bRecompile = false;
			for (const EMaterialUsage Usage : { MATUSAGE_InstancedStaticMeshes, MATUSAGE_Nanite }) { UMaterialEditingLibrary::SetMaterialUsage(Pane, Usage, bRecompile); }
			UMaterialEditingLibrary::RecompileMaterial(Pane);
			SpectreContentPipeline::SaveAsset(*Pane);
		}
		if (!Palette.Glass)
		{
			UMaterial* Glass = NewAsset<UMaterial>(Folder + TEXT("M_Glass"));
			Glass->BlendMode = BLEND_Translucent;
			Glass->SetShadingModel(MSM_Unlit);
			UMaterialExpressionConstant* Opacity = CastChecked<UMaterialExpressionConstant>(UMaterialEditingLibrary::CreateMaterialExpression(Glass, UMaterialExpressionConstant::StaticClass(), -300, 200));
			Opacity->R = 0.1f;
			UMaterialExpressionVectorParameter* Colour = CastChecked<UMaterialExpressionVectorParameter>(UMaterialEditingLibrary::CreateMaterialExpression(Glass, UMaterialExpressionVectorParameter::StaticClass(), -300, 0));
			Colour->ParameterName = TEXT("Color");
			Colour->DefaultValue = FLinearColor(0.02f, 0.03f, 0.04f);
			UMaterialEditingLibrary::ConnectMaterialProperty(Colour, FString(), MP_EmissiveColor);
			UMaterialEditingLibrary::ConnectMaterialProperty(Opacity, FString(), MP_Opacity);
			UMaterialEditingLibrary::RecompileMaterial(Glass);
			SpectreContentPipeline::SaveAsset(*Glass);
			Palette.Glass = Glass;
		}
		return Palette;
	}

	const FName MissionPromise(TEXT("M1_1_NameAndPromise"));
	const FName MissionDoubt(TEXT("M1_2_DisillusionedJedi"));
	const FName MissionBriefing(TEXT("M1_3_WarBriefing"));

}

namespace SpectreGreybox
{
	/**
	 * Training hall -> movement gallery -> atrium, with the briefing room to the north and the healers' wing and archives
	 * to the south. X runs east, Y runs north.
	 */
	bool BuildJediTemple(const FPalette& P)
	{
		using EType = ESpectreConditionType;
		FGreyboxMap Map(TEXT("/Game/Levels/Coruscant/L_JediTemple"), P);
		Map.Daylight(FRotator(-48.f, -62.f, 0.f));
		Map.Box(TEXT("Plateau"), FVector(-20000.f, -20000.f, -1600.f), FVector(27000.f, 20000.f, -1500.f), P.DarkStone);

		// Training hall, open to the sky between the colonnades.
		Map.Box(TEXT("Hall_Floor"), FVector(-1250.f, -1050.f, -50.f), FVector(1250.f, 1050.f, 0.f), P.DarkStone);
		Map.Box(TEXT("Hall_Mat"), FVector(-420.f, -420.f, 0.f), FVector(420.f, 420.f, 4.f), P.Cloth);
		Map.WallX(TEXT("Hall_West"), -1250.f, -1050.f, 1050.f, WallHeight);
		Map.WallX(TEXT("Hall_East"), 1200.f, -1050.f, 1050.f, WallHeight, 0.f, 300.f, 350.f);
		Map.WindowWallY(TEXT("Hall_North"), 1000.f, -1200.f, 1200.f, WallHeight, 400.f);
		Map.WindowWallY(TEXT("Hall_South"), -1050.f, -1200.f, 1200.f, WallHeight, 400.f);
		Map.Box(TEXT("Hall_RoofNorth"), FVector(-1250.f, 600.f, WallHeight), FVector(1250.f, 1050.f, WallHeight + 40.f), P.Stone);
		Map.Box(TEXT("Hall_RoofSouth"), FVector(-1250.f, -1050.f, WallHeight), FVector(1250.f, -600.f, WallHeight + 40.f), P.Stone);
		for (int32 Index = -2; Index <= 2; ++Index)
		{
			Map.Column(FString::Printf(TEXT("Hall_ColumnN%d"), Index + 2), FVector2D(Index * 450.f, 650.f), 80.f, 0.f, WallHeight, P.Stone);
			Map.Column(FString::Printf(TEXT("Hall_ColumnS%d"), Index + 2), FVector2D(Index * 450.f, -650.f), 80.f, 0.f, WallHeight, P.Stone);
		}
		for (int32 Index = 0; Index < 3; ++Index)
		{
			const FVector2D Post(700.f, -500.f + Index * 160.f);
			Map.Column(FString::Printf(TEXT("Hall_TrainingPost%d"), Index), Post, 34.f, 0.f, 175.f, P.Bronze);
		}
		Map.Spawn<APlayerStart>(TEXT("PlayerStart"), FVector(-900.f, 0.f, 100.f));

		// Movement gallery: walk, jump the channel, duck the beam, sprint the last stretch.
		Map.Box(TEXT("Gallery_FloorA"), FVector(1250.f, -300.f, -150.f), FVector(2200.f, 300.f, 0.f), P.DarkStone);
		Map.Box(TEXT("Gallery_Channel"), FVector(2200.f, -300.f, -150.f), FVector(2500.f, 300.f, -PitDepth), P.Cloth);
		Map.Box(TEXT("Gallery_FloorB"), FVector(2500.f, -300.f, -150.f), FVector(4800.f, 300.f, 0.f), P.DarkStone);
		Map.WindowWallY(TEXT("Gallery_South"), -300.f, 1250.f, 4800.f, WallHeight, 450.f);
		Map.WallY(TEXT("Gallery_North"), 250.f, 1250.f, 4800.f, WallHeight);
		Map.Box(TEXT("Gallery_Roof"), FVector(1250.f, -300.f, WallHeight), FVector(4800.f, 300.f, WallHeight + 40.f), P.Stone);
		Map.Box(TEXT("Gallery_Beam"), FVector(3000.f, -250.f, CrouchClearance), FVector(3200.f, 250.f, WallHeight), P.Bronze);
		Map.Trigger(TEXT("Temple.Course.Walk"), FVector(1500.f, -250.f, 0.f), FVector(1700.f, 250.f, 300.f));
		Map.Trigger(TEXT("Temple.Course.Jump"), FVector(2560.f, -250.f, 0.f), FVector(2700.f, 250.f, 300.f));
		Map.Trigger(TEXT("Temple.Course.Crouch"), FVector(3240.f, -250.f, 0.f), FVector(3380.f, 250.f, 300.f));
		Map.Trigger(TEXT("Temple.Course.Sprint"), FVector(4450.f, -250.f, 0.f), FVector(4600.f, 250.f, 300.f), 600.f);

		// Atrium.
		constexpr float AtriumHeight = 700.f;
		Map.Box(TEXT("Atrium_Floor"), FVector(4800.f, -1250.f, -50.f), FVector(7250.f, 1250.f, 0.f), P.DarkStone);
		Map.WallX(TEXT("Atrium_West"), 4800.f, -1250.f, 1250.f, AtriumHeight, 0.f, 400.f, 400.f);
		Map.WallX(TEXT("Atrium_East"), 7200.f, -1250.f, 1250.f, AtriumHeight);
		Map.WallY(TEXT("Atrium_North"), 1200.f, 4850.f, 7200.f, AtriumHeight, { 6000.f });
		Map.WallY(TEXT("Atrium_South"), -1250.f, 4850.f, 7200.f, AtriumHeight, { 5400.f, 6600.f });
		Map.Box(TEXT("Atrium_RoofNorth"), FVector(4800.f, 750.f, AtriumHeight), FVector(7250.f, 1250.f, AtriumHeight + 40.f), P.Stone);
		Map.Box(TEXT("Atrium_RoofSouth"), FVector(4800.f, -1250.f, AtriumHeight), FVector(7250.f, -750.f, AtriumHeight + 40.f), P.Stone);
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const float X = 5250.f + Index * 500.f;
			Map.Column(FString::Printf(TEXT("Atrium_ColumnN%d"), Index), FVector2D(X, 780.f), 100.f, 0.f, AtriumHeight, P.Stone);
			Map.Column(FString::Printf(TEXT("Atrium_ColumnS%d"), Index), FVector2D(X, -780.f), 100.f, 0.f, AtriumHeight, P.Stone);
		}
		Map.Column(TEXT("Atrium_PoolRim"), FVector2D(6000.f, 0.f), 620.f, 0.f, 45.f, P.Stone);
		Map.Column(TEXT("Atrium_Pool"), FVector2D(6000.f, 0.f), 560.f, 40.f, 48.f, P.Cloth);
		Map.Column(TEXT("Atrium_Monument"), FVector2D(6000.f, 0.f), 130.f, 45.f, 420.f, P.Bronze);

		// Briefing room.
		Map.Box(TEXT("Briefing_Floor"), FVector(5350.f, 1250.f, -50.f), FVector(6650.f, 2500.f, 0.f), P.Metal);
		Map.WallX(TEXT("Briefing_West"), 5350.f, 1250.f, 2500.f, WallHeight);
		Map.WallX(TEXT("Briefing_East"), 6600.f, 1250.f, 2500.f, WallHeight);
		Map.WallY(TEXT("Briefing_North"), 2450.f, 5400.f, 6600.f, WallHeight);
		Map.Box(TEXT("Briefing_Roof"), FVector(5350.f, 1250.f, WallHeight), FVector(6650.f, 2500.f, WallHeight + 40.f), P.Stone);
		Map.Lamp(FVector(6000.f, 1850.f, 420.f), FLinearColor(0.55f, 0.75f, 1.f), 90.f, 1400.f);
		Map.Lamp(FVector(6000.f, 2350.f, 300.f), FLinearColor(1.f, 0.82f, 0.6f), 30.f, 900.f);
		// The RNS Resolute, as a hologram.
		Map.Box(TEXT("Holo_Hull"), FVector(5860.f, 1830.f, 175.f), FVector(6140.f, 1870.f, 200.f), P.Glow);
		Map.Box(TEXT("Holo_Bridge"), FVector(6060.f, 1838.f, 200.f), FVector(6110.f, 1862.f, 228.f), P.Glow);
		Map.Box(TEXT("Holo_Wings"), FVector(5980.f, 1780.f, 182.f), FVector(6120.f, 1920.f, 190.f), P.Glow);
		Map.Prop(TEXT("Prop_Holotable"), FVector(5840.f, 1740.f, 0.f), FVector(6160.f, 1960.f, 95.f), P.Metal, LOCTEXT("Holotable", "Study the fleet projection"), TEXT("ResolutePlans"),
			{ Condition(EType::QuestAtStage, MissionBriefing, TEXT("Plans")) });
		Map.Door(TEXT("Door_Briefing"), FVector(5850.f, 1205.f, 0.f), FVector(6150.f, 1245.f, 350.f), FVector(305.f, 0.f, 0.f),
			{ Condition(EType::QuestCompleted, MissionDoubt) });

		// Healers' wing and archives.
		Map.Box(TEXT("South_Floor"), FVector(4800.f, -2500.f, -50.f), FVector(7250.f, -1250.f, 0.f), P.DarkStone);
		Map.WallX(TEXT("Healers_West"), 4800.f, -2500.f, -1250.f, WallHeight);
		Map.WallX(TEXT("South_Divider"), 5975.f, -2500.f, -1250.f, WallHeight);
		Map.WallX(TEXT("Archives_East"), 7200.f, -2500.f, -1250.f, WallHeight);
		Map.WindowWallY(TEXT("South_Windows"), -2500.f, 4850.f, 7200.f, WallHeight, 390.f);
		Map.Box(TEXT("South_Roof"), FVector(4800.f, -2500.f, WallHeight), FVector(7250.f, -1250.f, WallHeight + 40.f), P.Stone);
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const float X = 4960.f + Index * 260.f;
			Map.Box(FString::Printf(TEXT("Healers_Cot%d"), Index), FVector(X, -2420.f, 0.f), FVector(X + 95.f, -2210.f, 55.f), P.Cloth);
		}
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const float Y = -2350.f + Index * 220.f;
			Map.Box(FString::Printf(TEXT("Archives_ShelfW%d"), Index), FVector(6090.f, Y, 0.f), FVector(6400.f, Y + 45.f, 260.f), P.Bronze);
			Map.Box(FString::Printf(TEXT("Archives_ShelfE%d"), Index), FVector(6840.f, Y, 0.f), FVector(7150.f, Y + 45.f, 260.f), P.Bronze);
		}
		Map.Lamp(FVector(5400.f, -1850.f, 420.f), FLinearColor(1.f, 0.9f, 0.76f), 45.f, 1300.f);
		Map.Lamp(FVector(6600.f, -1850.f, 420.f), FLinearColor(1.f, 0.84f, 0.62f), 45.f, 1300.f);

		// The course opens once Talia has explained it, and stays open.
		Map.Door(TEXT("Door_Course"), FVector(1205.f, -150.f, 0.f), FVector(1245.f, 150.f, 350.f), FVector(0.f, 305.f, 0.f),
			{ Condition(EType::QuestStageCompleted, MissionPromise, TEXT("MeetTalia")) });

		const FLinearColor Robe(0.42f, 0.3f, 0.18f);
		const FLinearColor PaleRobe(0.7f, 0.64f, 0.52f);
		Map.Npc(TEXT("Talia"), FVector2D(0.f, 0.f), 180.f, PaleRobe,
			{ Condition(EType::QuestCompleted, MissionDoubt, NAME_None, true) },
			{ { { Condition(EType::QuestAtStage, MissionPromise, TEXT("MeetTalia")) }, TEXT("TaliaWelcome") }, { {}, TEXT("TaliaReminder") } });
		Map.Npc(TEXT("Talia"), FVector2D(6000.f, 2200.f), -90.f, PaleRobe,
			{ Condition(EType::QuestCompleted, MissionDoubt) },
			{ { { Condition(EType::QuestAtStage, MissionBriefing, TEXT("Assemble")) }, TEXT("BriefingArrival") },
			  { { Condition(EType::QuestAtStage, MissionBriefing, TEXT("Debrief")) }, TEXT("BriefingEnd") } });

		const FSpectreCondition DoubtUnderway = Condition(EType::QuestAtStage, MissionDoubt, TEXT("Question"));
		Map.Npc(TEXT("Jorad"), FVector2D(5350.f, 450.f), -140.f, FLinearColor(0.16f, 0.2f, 0.26f),
			{ FlagCondition(SpectreTags::Jorad_In_Temple), Condition(EType::QuestCompleted, MissionPromise) },
			{ { { DoubtUnderway }, TEXT("JoradAtrium") } });
		Map.Npc(TEXT("DoubtingPadawan"), FVector2D(5350.f, 450.f), -140.f, Robe,
			{ FlagCondition(SpectreTags::Jorad_In_Temple, true), Condition(EType::QuestCompleted, MissionPromise) },
			{ { { DoubtUnderway }, TEXT("DoubtingPadawan") } });

		Map.Npc(TEXT("JuniorPadawan"), FVector2D(6700.f, 480.f), -160.f, Robe, {},
			{ { { Condition(EType::QuestAtStage, MissionDoubt, TEXT("Droid")) }, TEXT("DamagedDroid") } });
		Map.Column(TEXT("DamagedDroid_Body"), FVector2D(6800.f, 400.f), 60.f, 0.f, 70.f, P.Metal);
		Map.Box(TEXT("DamagedDroid_Head"), FVector(6845.f, 330.f, 0.f), FVector(6885.f, 370.f, 34.f), P.Metal);

		const FSpectreCondition TourOpen = Condition(EType::QuestAtStage, MissionBriefing, TEXT("Assemble"));
		Map.Npc(TEXT("Mira"), FVector2D(5400.f, -1950.f), 90.f, FLinearColor(0.62f, 0.66f, 0.6f), {}, { { { TourOpen }, TEXT("HealersWing") } });
		Map.Npc(TEXT("Meral"), FVector2D(6620.f, -1950.f), 90.f, FLinearColor(0.35f, 0.28f, 0.4f), {}, { { { TourOpen }, TEXT("ArchiveVisit") } });
		Map.Npc(TEXT("Selan"), FVector2D(6550.f, -520.f), -20.f, FLinearColor(0.3f, 0.2f, 0.12f), {}, { { { TourOpen }, TEXT("CommandDebate") } });
		Map.Npc(TEXT("JediKnight"), FVector2D(6700.f, -580.f), 160.f, Robe, {}, {});
		Map.Prop(TEXT("Prop_Manifest"), FVector(7040.f, 860.f, 0.f), FVector(7180.f, 1040.f, 110.f), P.Metal, LOCTEXT("Manifest", "Read the shipping manifest"), TEXT("SupplyManifest"), { TourOpen });

		return Map.Save();
	}
}

bool SpectreContentPipeline::BuildGreybox(bool bRebuild, const TArray<FString>& Only)
{
	auto Wanted = [bRebuild, &Only](const TCHAR* PackageName)
	{
		// Naming levels limits what is rebuilt. A level that is missing is always built.
		const bool bChosen = Only.IsEmpty() || Only.Contains(FPackageName::GetShortName(PackageName));
		const bool bBuild = (bRebuild && bChosen) || !FPackageName::DoesPackageExist(PackageName);
		UE_CLOG(!bBuild, LogSpectreContent, Display, TEXT("Greybox: kept the existing %s."), PackageName);
		return bBuild;
	};

	const SpectreGreybox::FPalette Palette = BuildPalette();
	bool bSaved = SpectreSurfaces::Build(FParse::Param(FCommandLine::Get(), TEXT("Surfaces")));
	// "-Surfaces" also computes the textures, materials and models anew.
	if (FParse::Param(FCommandLine::Get(), TEXT("Surfaces"))) { SpectreMeshKit::ForgetSaved(); }
	bSaved &= SpectrePeople::Build(FParse::Param(FCommandLine::Get(), TEXT("Surfaces")) || FParse::Param(FCommandLine::Get(), TEXT("People")));
	bSaved &= SpectreCreature::Build(FParse::Param(FCommandLine::Get(), TEXT("Surfaces")) || FParse::Param(FCommandLine::Get(), TEXT("Creatures")));
	if (Wanted(TEXT("/Game/Levels/Coruscant/L_JediTemple"))) { bSaved &= SpectreGreybox::BuildJediTemple(Palette); }
	if (Wanted(TEXT("/Game/Levels/Testing/L_CombatArena"))) { bSaved &= SpectreGreybox::BuildCombatArena(Palette); }
	if (Wanted(TEXT("/Game/Levels/Prologue/L_Harrower"))) { bSaved &= SpectreGreybox::BuildHarrower(Palette); }
	if (Wanted(TEXT("/Game/Levels/Meridian/L_Meridian"))) { bSaved &= SpectreGreybox::BuildMeridian(Palette); }
	if (Wanted(TEXT("/Game/Levels/Keizar/L_SalvageShip"))) { bSaved &= SpectreGreybox::BuildSalvageShip(Palette); }
	if (Wanted(TEXT("/Game/Levels/Keizar/L_KeizarVolvec"))) { bSaved &= SpectreGreybox::BuildKeizarVolvec(Palette); }
	if (Wanted(TEXT("/Game/Levels/Coruscant/L_CouncilChamber"))) { bSaved &= SpectreGreybox::BuildCouncilChamber(Palette); }
	if (Wanted(TEXT("/Game/Levels/Coruscant/L_TempleWorkshop"))) { bSaved &= SpectreGreybox::BuildTempleWorkshop(Palette); }
	if (Wanted(TEXT("/Game/Levels/Coruscant/L_Crossroads"))) { bSaved &= SpectreGreybox::BuildCrossroads(Palette); }
	if (Wanted(TEXT("/Game/Levels/Coruscant/L_SithHouse"))) { bSaved &= SpectreGreybox::BuildSithHouse(Palette); }
	if (Wanted(TEXT("/Game/Levels/Coruscant/L_SenateOffices"))) { bSaved &= SpectreGreybox::BuildSenateOffices(Palette); }
	if (Wanted(TEXT("/Game/Levels/Coruscant/L_StrategicCommand"))) { bSaved &= SpectreGreybox::BuildStrategicCommand(Palette); }
	if (Wanted(TEXT("/Game/Levels/Coruscant/L_LowerLevels"))) { bSaved &= SpectreGreybox::BuildLowerLevels(Palette); }
	if (Wanted(TEXT("/Game/Levels/Coruscant/L_TransportYard"))) { bSaved &= SpectreGreybox::BuildTransportYard(Palette); }
	if (Wanted(TEXT("/Game/Levels/Coruscant/L_DelegationHall"))) { bSaved &= SpectreGreybox::BuildDelegationHall(Palette); }
	if (Wanted(TEXT("/Game/Levels/Harrower/L_HarrowerWreck"))) { bSaved &= SpectreGreybox::BuildHarrowerWreck(Palette); }
	if (Wanted(TEXT("/Game/Levels/Eriadu/L_Cinderworks"))) { bSaved &= SpectreGreybox::BuildCinderworks(Palette); }
	if (Wanted(TEXT("/Game/Levels/Vanguard/L_VanguardStation"))) { bSaved &= SpectreGreybox::BuildVanguardStation(Palette); }
	if (Wanted(TEXT("/Game/Levels/DeadDrop/L_DeadDrop"))) { bSaved &= SpectreGreybox::BuildDeadDrop(Palette); }
	if (Wanted(TEXT("/Game/Levels/Coruscant/L_TempleArchive"))) { bSaved &= SpectreGreybox::BuildTempleArchive(Palette); }
	if (Wanted(TEXT("/Game/Levels/Korriban/L_Korriban"))) { bSaved &= SpectreGreybox::BuildKorriban(Palette); }
	if (Wanted(TEXT("/Game/Levels/Korriban/L_KorribanWar"))) { bSaved &= SpectreGreybox::BuildKorribanValley(Palette, false); }
	if (Wanted(TEXT("/Game/Levels/Korriban/L_KorribanDefence"))) { bSaved &= SpectreGreybox::BuildKorribanValley(Palette, true); }
	if (Wanted(TEXT("/Game/Levels/NewOrder/L_TempleBothawui"))) { bSaved &= SpectreGreybox::BuildNewOrderTemple(Palette, ESpectreBaseWorld::Bothawui); }
	if (Wanted(TEXT("/Game/Levels/NewOrder/L_TempleRyloth"))) { bSaved &= SpectreGreybox::BuildNewOrderTemple(Palette, ESpectreBaseWorld::Ryloth); }
	if (Wanted(TEXT("/Game/Levels/NewOrder/L_TempleOrdMantell"))) { bSaved &= SpectreGreybox::BuildNewOrderTemple(Palette, ESpectreBaseWorld::OrdMantell); }
	if (Wanted(TEXT("/Game/Levels/Coruscant/L_HolocronVault"))) { bSaved &= SpectreGreybox::BuildHolocronVault(Palette); }
	if (Wanted(TEXT("/Game/Levels/Hunter/L_AntiquitiesMarket"))) { bSaved &= SpectreGreybox::BuildAntiquitiesMarket(Palette); }
	if (Wanted(TEXT("/Game/Levels/Korriban/L_DarkCourt"))) { bSaved &= SpectreGreybox::BuildDarkCourt(Palette); }
	if (Wanted(TEXT("/Game/Levels/Coruscant/L_FangHouse"))) { bSaved &= SpectreGreybox::BuildFangHouse(Palette); }
	if (Wanted(TEXT("/Game/Levels/Hunter/L_ListeningPost"))) { bSaved &= SpectreGreybox::BuildListeningPost(Palette); }
	if (Wanted(TEXT("/Game/Levels/Mandalore/L_Mandalore"))) { bSaved &= SpectreGreybox::BuildMandalore(Palette); }
	if (Wanted(TEXT("/Game/Levels/Coruscant/L_OldQuarter"))) { bSaved &= SpectreGreybox::BuildOldQuarter(Palette); }
	if (Wanted(TEXT("/Game/Levels/Republic/L_OrvalDam"))) { bSaved &= SpectreGreybox::BuildOrvalDam(Palette); }
	if (Wanted(TEXT("/Game/Levels/Hunter/L_Scrapyard"))) { bSaved &= SpectreGreybox::BuildScrapyard(Palette); }
	if (Wanted(TEXT("/Game/Levels/NewOrder/L_SecondPage"))) { bSaved &= SpectreGreybox::BuildSecondPage(Palette); }
	if (Wanted(TEXT("/Game/Levels/Hunter/L_ServiceLevels"))) { bSaved &= SpectreGreybox::BuildServiceLevels(Palette); }
	if (Wanted(TEXT("/Game/Levels/Coruscant/L_TempleHalls"))) { bSaved &= SpectreGreybox::BuildTempleHalls(Palette); }
	if (Wanted(TEXT("/Game/Levels/Spectre/L_Spectre"))) { bSaved &= SpectreGreybox::BuildSpectre(Palette); }
	if (Wanted(TEXT("/Game/Levels/Dathomir/L_Dathomir"))) { bSaved &= SpectreGreybox::BuildDathomir(Palette); }
	if (Wanted(TEXT("/Game/Levels/Dathomir/L_DathomirCity"))) { bSaved &= SpectreGreybox::BuildDathomirCity(Palette); }
	if (Wanted(TEXT("/Game/Levels/Hunter/L_NalHutta"))) { bSaved &= SpectreGreybox::BuildNalHutta(Palette); }
	if (Wanted(TEXT("/Game/Levels/Hunter/L_SaltFlats"))) { bSaved &= SpectreGreybox::BuildSaltFlats(Palette); }
	return bSaved;
}

#undef LOCTEXT_NAMESPACE
