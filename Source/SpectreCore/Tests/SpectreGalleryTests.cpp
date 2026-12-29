// Star Wars: The Spectre - pictures of every level from fixed places, to compare how they look before and after a change.

#include "Tests/SpectreAutopilot.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "NavigationSystem.h"

namespace
{
	/** Where a visitor would stop and look: the way in, and then wherever there is the most to see that has not been seen yet. */
	TArray<FTransform> FindViews(UWorld& World, const FVector& Start, float StartYaw, int32 Count)
	{
		TArray<FTransform> Views = { FTransform(FRotator(-6.f, StartYaw, 0.f), Start + FVector(0.f, 0.f, 70.f)) };
		UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(&World);
		TArray<FVector> Places;
		FRandomStream Random(5);
		for (TActorIterator<AActor> It(&World); It; ++It)
		{
			// People, props and lamps stand where something happens.
			if (It->IsA<ASpectreNPC>() || It->IsA<ASpectreInteractableProp>() || It->ActorHasTag(TEXT("View"))) { Places.Add(It->GetActorLocation()); }
		}
		for (int32 Index = 0; Index < 60 && Navigation; ++Index)
		{
			FNavLocation Found;
			if (Navigation->GetRandomPoint(Found)) { Places.Add(Found.Location + FVector(0.f, 0.f, 90.f)); }
		}
		struct FCandidate { FTransform View; double Worth = 0.0; };
		TArray<FCandidate> Candidates;
		for (const FVector& Place : Places)
		{
			const FVector Eye = Place + FVector(Random.FRandRange(-90.f, 90.f), Random.FRandRange(-90.f, 90.f), 75.f);
			if (World.OverlapAnyTestByChannel(Eye, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(45.f))) { continue; }
			for (int32 Turn = 0; Turn < 12; ++Turn)
			{
				double Depth = 0.0;
				double Nearest = 1.e6;
				for (int32 Ray = -2; Ray <= 2; ++Ray)
				{
					FHitResult Hit;
					const FVector Way = FRotator(-4.f, Turn * 30.f + Ray * 14.f, 0.f).Vector();
					const double Distance = World.LineTraceSingleByChannel(Hit, Eye, Eye + Way * 3000.0, ECC_Visibility) ? Hit.Distance : 1100.0;
					Depth += FMath::Min(Distance, 2200.0);
					Nearest = FMath::Min(Nearest, Distance);
				}
				if (Nearest > 190.0) { Candidates.Add({ FTransform(FRotator(-5.f, Turn * 30.f, 0.f), Eye), Depth }); }
			}
		}
		Candidates.Sort([](const FCandidate& A, const FCandidate& B) { return A.Worth > B.Worth; });
		for (const double Apart : { 900.0, 450.0 })
		{
			for (const FCandidate& Candidate : Candidates)
			{
				if (Views.Num() >= Count) { return Views; }
				if (!Views.ContainsByPredicate([&](const FTransform& View) { return FVector::Dist(View.GetLocation(), Candidate.View.GetLocation()) < Apart; })) { Views.Add(Candidate.View); }
			}
		}
		return Views;
	}
}

/** Run with -SpectreGallery=Coruscant/L_JediTemple,Korriban/L_Korriban and -SpectreScreenshots. */
SPECTRE_TEST(FSpectreGalleryTest, "Gallery.Levels")
bool FSpectreGalleryTest::RunTest(const FString& Parameters)
{
	FString Wanted;
	FParse::Value(FCommandLine::Get(), TEXT("SpectreGallery="), Wanted, false);
	TArray<FString> Levels;
	Wanted.ParseIntoArray(Levels, TEXT(","));
	int32 Count = 4;
	FParse::Value(FCommandLine::Get(), TEXT("SpectreViews="), Count);
	return LaunchJourney(*this, [&Levels, Count](FSpectreAutopilot& P)
	{
		P.Begin(TEXT("M1_1_NameAndPromise"));
		P.AwaitMap(TEXT("L_JediTemple"));
		for (const FString& Level : Levels)
		{
			P.Jump(Level);
			P.Wait(1.5f);
			const FString Name = FPaths::GetBaseFilename(Level);
			const TSharedRef<TArray<FTransform>> Views = MakeShared<TArray<FTransform>>();
			P.Do(TEXT("find views of ") + Name, [&P, Views, Count]
			{
				*Views = FindViews(P.World(), P.Player().GetActorLocation(), P.Player().GetActorRotation().Yaw, Count);
				P.Controller().ConsoleCommand(TEXT("r.ScreenPercentage 100"));
				P.Player().SetActorHiddenInGame(true);
			});
			for (int32 Index = 0; Index < Count; ++Index)
			{
				P.Do(FString::Printf(TEXT("view %d"), Index), [&P, Views, Index]
				{
					if (!Views->IsValidIndex(Index)) { return; }
					ACameraActor* Camera = P.World().SpawnActor<ACameraActor>((*Views)[Index].GetLocation(), (*Views)[Index].Rotator());
					Camera->GetCameraComponent()->SetFieldOfView(80.f);
					Camera->GetCameraComponent()->SetConstraintAspectRatio(false);
					P.Controller().SetViewTarget(Camera);
				});
				P.Wait(1.6f);
				P.Shot(FString::Printf(TEXT("Gallery_%s_%d"), *Name, Index));
			}
		}
	});
}

/** Every menu and panel on top of the game, for a look at the interface. Run with -SpectreScreenshots. */
SPECTRE_TEST(FSpectrePanelsTest, "Gallery.Panels")
bool FSpectrePanelsTest::RunTest(const FString& Parameters)
{
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		P.Begin(TEXT("M1_1_NameAndPromise"));
		P.AwaitMap(TEXT("L_JediTemple"));
		P.Wait(3.f);
		P.Shot(TEXT("Panel_Playing"));
		for (const TCHAR* Panel : { TEXT("Loadout"), TEXT("Paths"), TEXT("Teachings"), TEXT("Workshop"), TEXT("Companions"), TEXT("Shop") })
		{
			P.Do(FString(TEXT("open ")) + Panel, [&P, Panel] { P.Controller().OpenPanel(Panel, TEXT("CrossroadsArms")); });
			P.Wait(0.8f);
			P.Shot(FString(TEXT("Panel_")) + Panel);
			P.Do(TEXT("close it"), [&P] { P.Controller().CloseMenu(); });
			P.Wait(0.4f);
		}
		for (const bool bJournal : { true, false })
		{
			P.Do(TEXT("open the menu"), [&P, bJournal] { P.Controller().OpenMenu(bJournal); });
			P.Wait(0.8f);
			P.Shot(bJournal ? TEXT("Panel_Journal") : TEXT("Panel_Pause"));
			P.Do(TEXT("close it"), [&P] { P.Controller().CloseMenu(); });
			P.Wait(0.4f);
		}
	});
}

#endif
