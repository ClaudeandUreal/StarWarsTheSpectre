// Star Wars: The Spectre - films the seven endings (GDD 11.4, 12.1).

#include "SpectreGreyboxEndings.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	using namespace SpectreGreybox;

	/** One line of the narrator, and what is seen meanwhile. */
	struct FView
	{
		const TCHAR* Node;
		float FieldOfView;
		FVector From;
		FVector FromLook;
		FVector To;
		FVector ToLook;
	};

	/** Counts what there is to read, so that nobody has to hurry. A line that may be replaced lasts as long as the longest of them. */
	TMap<FString, float> TimeLines(const FString& ScriptId)
	{
		TMap<FString, float> Result;
		FString Text;
		TSharedPtr<FJsonObject> Script;
		if (!FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("Narrative/Dialogue") / ScriptId + TEXT(".json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Script) || !Script) { return Result; }
		TMap<FString, float> Own;
		const TArray<TSharedPtr<FJsonValue>>& Nodes = Script->GetArrayField(TEXT("Nodes"));
		for (const TSharedPtr<FJsonValue>& Value : Nodes)
		{
			TArray<FString> Words;
			Value->AsObject()->GetStringField(TEXT("Line")).ParseIntoArrayWS(Words);
			Own.Add(Value->AsObject()->GetStringField(TEXT("NodeId")), 2.2f + Words.Num() / 3.f);
		}
		for (const TSharedPtr<FJsonValue>& Value : Nodes)
		{
			const FString Id = Value->AsObject()->GetStringField(TEXT("NodeId"));
			float Longest = Own[Id];
			const TArray<TSharedPtr<FJsonValue>>* Others = nullptr;
			if (Value->AsObject()->TryGetArrayField(TEXT("Redirects"), Others)) { for (const TSharedPtr<FJsonValue>& Other : *Others) { Longest = FMath::Max(Longest, Own.FindRef(Other->AsObject()->GetStringField(TEXT("NodeId")))); } }
			Result.Add(Id, Longest);
		}
		return Result;
	}

	class FEnding
	{
	public:
		FEnding(FStageMap& InMap, const TCHAR* InName, TArray<FView> InViews, const TCHAR* World = TEXT(""))
			: Map(InMap), Name(InName), Views(MoveTemp(InViews))
		{
			const TMap<FString, float> Lengths = TimeLines(TEXT("Ending") + Name);
			for (const FView& View : Views)
			{
				Starts.Add(Length);
				Length += Lengths.Contains(View.Node) ? Lengths[View.Node] : 8.f;
			}
			Film = MakeUnique<FCinematicBuilder>(Map, TEXT("/Game/Cinematics/LS_Ending") + Name + World, Length + Tail);
			for (int32 Index = 0; Index < Views.Num(); ++Index)
			{
				const FView& View = Views[Index];
				// The last picture stays while the title comes up.
				Film->Shot(FString::Printf(TEXT("%s%d"), *Name, Index), Starts[Index], EndOf(Index) + (Index == Views.Num() - 1 ? Tail : 0.f), View.FieldOfView, View.From, View.FromLook, View.To, View.ToLook);
				Cues.Add({ Starts[Index] + 0.4f, EndOf(Index) - Starts[Index] - 0.6f, View.Node });
			}
		}

		float StartOf(const TCHAR* Node) const { return Starts[Find(Node)]; }
		float EndOf(const TCHAR* Node) const { return EndOf(Find(Node)); }

		AActor* Cast(FName Who, const FVector& Feet, float Yaw, FLinearColor Colour)
		{
			AActor* Actor = Map.Extra(Who, Feet, Yaw, Colour);
			Stage.Add(Actor);
			return Actor;
		}

		AActor* Thing(const TCHAR* Label, const FVector& Location, const FRotator& Rotation, const TArray<FPart>& Parts)
		{
			AActor* Actor = Map.Assembly(Label, Location, Rotation, Parts);
			Stage.Add(Actor);
			return Actor;
		}

		AActor* Cruiser(const FVector& Location, float Yaw, float Size, UMaterialInterface* Hull, UMaterialInterface* Light)
		{
			AActor* Actor = Map.Cruiser(Location, FRotator(0.f, Yaw, 0.f), Size, Hull, Light);
			Stage.Add(Actor);
			return Actor;
		}

		void Lamp(const FVector& Location, FLinearColor Colour, float Intensity, float Radius)
		{
			APointLight* Light = Map.Spawn<APointLight>(TEXT("StageLamp"), Location);
			UPointLightComponent& Shine = *Light->PointLightComponent;
			Shine.SetMobility(EComponentMobility::Movable);
			Shine.SetIntensityUnits(ELightUnits::Candelas);
			Shine.SetIntensity(Intensity);
			Shine.SetAttenuationRadius(Radius);
			Shine.SetLightColor(Colour);
			Shine.SetSourceRadius(24.f);
			Stage.Add(Light);
		}

		/** Walks in a straight line between two moments. */
		void Walk(AActor& Who, float From, float To, const FVector& Start, const FVector& End)
		{
			const FRotator Facing(0.f, (End - Start).Rotation().Yaw, 0.f);
			const FVector Up(0.f, 0.f, NpcHeight);
			Film->Move(Who, From, Start + Up, Facing);
			Film->Move(Who, To, End + Up, Facing);
		}

		void Finish(TArray<FSpectreCondition> When)
		{
			const FName Quest(TEXT("M11_4_WhatTheyWrote"));
			ASpectreCinematic* Cinematic = Map.Spawn<ASpectreCinematic>(TEXT("Cinematic_Ending") + Name, FVector::ZeroVector);
			When.Insert(AtStage(Quest, TEXT("Ending")), 0);
			Cinematic->PlayWhen->Conditions = MoveTemp(When);
			Cinematic->ScriptId = FName(TEXT("Ending") + Name);
			Cinematic->Cues = Cues;
			Cinematic->TitleTime = Length + 1.f;
			Cinematic->FinishedEvent = TEXT("Cinematic.Ending");
			Cinematic->StageActors = Stage;
			Cinematic->Sequence = Film->Save();
			Cinematic->SetFolderPath(TEXT("Cinematic"));
			Map.Scene(TEXT("EndingDone"), { Condition(ESpectreConditionType::QuestCompleted, Quest), Flagged(TEXT("Ending_Told"), true) });
		}

		FStageMap& Map;
		TUniquePtr<FCinematicBuilder> Film;
		TArray<TObjectPtr<AActor>> Stage;

	private:
		static constexpr float Tail = 5.5f;

		int32 Find(const TCHAR* Node) const
		{
			const int32 Index = Views.IndexOfByPredicate([Node](const FView& View) { return FCString::Strcmp(View.Node, Node) == 0; });
			check(Index != INDEX_NONE);
			return Index;
		}
		float EndOf(int32 Index) const { return Starts.IsValidIndex(Index + 1) ? Starts[Index + 1] : Length; }

		FString Name;
		TArray<FView> Views;
		TArray<float> Starts;
		TArray<FSpectreCinematicCue> Cues;
		float Length = 0.f;
	};

	FSpectreCondition EndsAs(const TCHAR* Ending) { return Condition(ESpectreConditionType::Ending, Ending); }
	/** Most of them are told only if nobody owns the ghost ship. */
	FSpectreCondition Common() { return Condition(ESpectreConditionType::LoneSpectre, NAME_None, NAME_None, true); }

	const FLinearColor EndingRobe(0.42f, 0.34f, 0.24f);
	const FLinearColor EndingDarkRobe(0.1f, 0.03f, 0.035f);
	const FLinearColor EndingUniform(0.13f, 0.13f, 0.16f);
	const FLinearColor EndingWarm(1.f, 0.82f, 0.58f);

	/** A switched-off lightsaber, lying down. */
	TArray<FPart> Hilt(const FPalette& P) { return { { FVector(-14.f, -2.2f, 0.f), FVector(10.f, 2.2f, 4.4f), P.Metal }, { FVector(10.f, -2.8f, -0.4f), FVector(15.f, 2.8f, 4.8f), P.Bronze }, { FVector(-6.f, -2.5f, 1.f), FVector(-2.f, 2.5f, 4.9f), P.Black } }; }
}

void SpectreGreybox::FilmJediEnding(FStageMap& Map)
{
	const FPalette& P = Map.Palette;
	FEnding End(Map, TEXT("Jedi"), {
		{ TEXT("Open"), 78.f, FVector(60.f, -780.f, 560.f), FVector(1050.f, 120.f, 60.f), FVector(60.f, -520.f, 470.f), FVector(1050.f, 60.f, 80.f) },
		{ TEXT("Rhyne"), 46.f, FVector(1130.f, -210.f, 150.f), FVector(1390.f, 10.f, 58.f), FVector(1190.f, -150.f, 128.f), FVector(1390.f, 5.f, 58.f) },
		{ TEXT("Council"), 58.f, FVector(640.f, -330.f, 185.f), FVector(1000.f, 500.f, 105.f), FVector(760.f, -360.f, 185.f), FVector(1250.f, 420.f, 105.f) },
		{ TEXT("Chosen"), 40.f, FVector(1290.f, -200.f, 160.f), FVector(1015.f, 0.f, 92.f), FVector(1180.f, -110.f, 132.f), FVector(1015.f, 0.f, 88.f) },
		{ TEXT("Reform"), 42.f, FVector(1210.f, 130.f, 158.f), FVector(890.f, 0.f, 150.f), FVector(1090.f, 80.f, 166.f), FVector(890.f, 0.f, 162.f) },
		{ TEXT("Vote"), 62.f, FVector(600.f, 210.f, 230.f), FVector(1300.f, -60.f, 100.f), FVector(680.f, 110.f, 205.f), FVector(1300.f, -20.f, 105.f) },
		{ TEXT("Dathomir"), 64.f, FVector(880.f, -420.f, 210.f), FVector(980.f, -2400.f, 420.f), FVector(1000.f, -560.f, 240.f), FVector(1060.f, -2400.f, 480.f) },
		{ TEXT("Last"), 60.f, FVector(1080.f, -90.f, 150.f), FVector(1390.f, 0.f, 110.f), FVector(170.f, -10.f, 330.f), FVector(1390.f, 0.f, 110.f) } });
	AActor* Hero = End.Cast(TEXT("Player"), FVector(890.f, 0.f, 0.f), 0.f, EndingRobe);
	const float Seated = End.StartOf(TEXT("Last"));
	End.Film->Move(*Hero, 0.f, FVector(890.f, 0.f, NpcHeight), FRotator::ZeroRotator);
	End.Film->Move(*Hero, Seated - 0.05f, FVector(890.f, 0.f, NpcHeight), FRotator::ZeroRotator);
	End.Film->Move(*Hero, Seated, FVector(1390.f, 0.f, NpcHeight), FRotator(0.f, 180.f, 0.f));
	// The insignia, and what was put down beside it.
	End.Thing(TEXT("Stand"), FVector(1015.f, 0.f, 0.f), FRotator::ZeroRotator, { { FVector(-32.f, -32.f, 0.f), FVector(32.f, 32.f, 6.f), P.Bronze }, { FVector(-7.f, -7.f, 6.f), FVector(7.f, 7.f, 78.f), P.Bronze }, { FVector(-34.f, -34.f, 78.f), FVector(34.f, 34.f, 84.f), P.Stone }, { FVector(8.f, -12.f, 84.f), FVector(22.f, 2.f, 87.f), P.Glow, true } });
	End.Thing(TEXT("Hilt"), FVector(1006.f, 16.f, 84.f), FRotator(0.f, 24.f, 0.f), Hilt(P));
	End.Lamp(FVector(1080.f, -160.f, 330.f), EndingWarm, 26.f, 700.f);
	End.Lamp(FVector(1250.f, 150.f, 300.f), FLinearColor(0.8f, 0.88f, 1.f), 14.f, 800.f);
	End.Finish({ EndsAs(TEXT("JediGrandmaster")), Common() });
}

void SpectreGreybox::FilmSithEnding(FStageMap& Map)
{
	const FPalette& P = Map.Palette;
	FEnding End(Map, TEXT("Sith"), {
		{ TEXT("Open"), 66.f, FVector(-480.f, 0.f, 90.f), FVector(1700.f, 0.f, 230.f), FVector(-260.f, 0.f, 120.f), FVector(1700.f, 0.f, 220.f) },
		{ TEXT("Banners"), 60.f, FVector(300.f, -350.f, 160.f), FVector(1600.f, 500.f, 420.f), FVector(420.f, -350.f, 190.f), FVector(1600.f, 420.f, 440.f) },
		{ TEXT("Fleet"), 70.f, FVector(100.f, -300.f, 130.f), FVector(700.f, 100.f, 1500.f), FVector(100.f, -300.f, 130.f), FVector(1100.f, 200.f, 1500.f) },
		{ TEXT("Throne"), 40.f, FVector(1330.f, -170.f, 130.f), FVector(1700.f, 0.f, 175.f), FVector(1440.f, -110.f, 150.f), FVector(1700.f, 0.f, 188.f) },
		{ TEXT("Rivals"), 52.f, FVector(1560.f, 330.f, 250.f), FVector(700.f, -150.f, 90.f), FVector(1600.f, 200.f, 235.f), FVector(700.f, -60.f, 90.f) },
		{ TEXT("Empire"), 78.f, FVector(-420.f, -650.f, 560.f), FVector(1300.f, 60.f, 150.f), FVector(-420.f, 500.f, 600.f), FVector(1300.f, 0.f, 150.f) },
		{ TEXT("Dathomir"), 46.f, FVector(1390.f, 200.f, 170.f), FVector(1700.f, 0.f, 170.f), FVector(1450.f, 260.f, 175.f), FVector(1700.f, 0.f, 172.f) },
		{ TEXT("Last"), 58.f, FVector(1300.f, 0.f, 170.f), FVector(1700.f, 0.f, 160.f), FVector(-380.f, 0.f, 330.f), FVector(1700.f, 0.f, 160.f) } });
	AActor* Hero = End.Cast(TEXT("Player"), FVector(1690.f, 0.f, 26.f), 180.f, EndingDarkRobe);
	End.Stage.Add(Map.Blade(*Hero, P.GlowRed, 95.f, 116.f));
	for (int32 Row = 0; Row < 5; ++Row)
	{
		for (const float Side : { -1.f, 1.f })
		{
			const FVector Place(1250.f - 230.f * Row, Side * (230.f + 16.f * (Row % 2)), 0.f);
			End.Cast(Row % 2 ? TEXT("SithOfficer") : TEXT("Courtier"), Place, Side > 0.f ? -35.f : 35.f, Row % 2 ? EndingUniform : EndingDarkRobe);
			if (Row < 4) { End.Cast(TEXT("SithTrooper"), Place + FVector(110.f, Side * 220.f, 0.f), Side > 0.f ? -80.f : 80.f, FLinearColor(0.07f, 0.06f, 0.07f)); }
		}
	}
	// Ship after ship, until the sky is full.
	const float From = End.StartOf(TEXT("Fleet"));
	int32 Number = 0;
	for (const FVector& Place : { FVector(1500.f, -900.f, 5200.f), FVector(3400.f, 1900.f, 6400.f), FVector(-400.f, 2600.f, 7400.f), FVector(4600.f, -2600.f, 8200.f), FVector(900.f, 5200.f, 9000.f) })
	{
		AActor* Ship = End.Cruiser(Place, 160.f, 6.f, P.Hull, P.GlowRed);
		const FVector Way = FRotator(0.f, 160.f, 0.f).Vector() * (900.f + 160.f * Number++);
		End.Film->Move(*Ship, 0.f, Place - Way, FRotator(0.f, 160.f, 0.f));
		End.Film->Move(*Ship, From, Place - Way, FRotator(0.f, 160.f, 0.f));
		End.Film->Move(*Ship, End.EndOf(TEXT("Last")), Place + Way * 3.0, FRotator(0.f, 160.f, 0.f));
	}
	End.Lamp(FVector(1430.f, -190.f, 330.f), FLinearColor(1.f, 0.3f, 0.14f), 40.f, 900.f);
	End.Lamp(FVector(1780.f, 210.f, 420.f), FLinearColor(0.55f, 0.6f, 1.f), 34.f, 900.f);
	End.Lamp(FVector(600.f, 0.f, 620.f), FLinearColor(0.55f, 0.6f, 1.f), 60.f, 1900.f);
	End.Finish({ EndsAs(TEXT("SithEmperor")), Common() });
}

void SpectreGreybox::FilmNewOrderEnding(FStageMap& Map, const TCHAR* World)
{
	const FPalette& P = Map.Palette;
	FEnding End(Map, TEXT("NewOrder"), {
		{ TEXT("Open"), 72.f, FVector(-560.f, -1820.f, 190.f), FVector(60.f, -600.f, 260.f), FVector(-380.f, -1760.f, 230.f), FVector(60.f, -600.f, 270.f) },
		{ TEXT("House"), 60.f, FVector(420.f, -1250.f, 150.f), FVector(0.f, -600.f, 280.f), FVector(200.f, -1150.f, 160.f), FVector(0.f, -600.f, 250.f) },
		{ TEXT("Members"), 62.f, FVector(520.f, -480.f, 230.f), FVector(-200.f, 120.f, 110.f), FVector(380.f, -500.f, 210.f), FVector(-200.f, 160.f, 120.f) },
		{ TEXT("Books"), 48.f, FVector(-300.f, 60.f, 175.f), FVector(-20.f, 390.f, 100.f), FVector(-180.f, 90.f, 165.f), FVector(20.f, 390.f, 105.f) },
		{ TEXT("Lead"), 44.f, FVector(260.f, 60.f, 170.f), FVector(20.f, 260.f, 140.f), FVector(200.f, 110.f, 172.f), FVector(20.f, 260.f, 152.f) },
		{ TEXT("War"), 60.f, FVector(-620.f, 420.f, 250.f), FVector(420.f, -260.f, 100.f), FVector(-620.f, 300.f, 230.f), FVector(420.f, -260.f, 110.f) },
		{ TEXT("Dathomir"), 56.f, FVector(60.f, -220.f, 160.f), FVector(20.f, -900.f, 130.f), FVector(60.f, -120.f, 165.f), FVector(20.f, -900.f, 130.f) },
		{ TEXT("Last"), 66.f, FVector(60.f, -780.f, 170.f), FVector(20.f, 100.f, 150.f), FVector(-120.f, -1840.f, 420.f), FVector(20.f, -300.f, 240.f) } }, World);
	End.Cast(TEXT("Player"), FVector(20.f, 270.f, 0.f), -100.f, EndingRobe);
	struct FGuest { const TCHAR* Who; FVector At; float Yaw; FLinearColor Colour; };
	for (const FGuest& Guest : { FGuest{ TEXT("YoungScholar"), { -130.f, 290.f, 0.f }, 60.f, { 0.32f, 0.3f, 0.42f } }, FGuest{ TEXT("JediKnight"), { -330.f, 60.f, 0.f }, 20.f, EndingRobe }, FGuest{ TEXT("SithInitiate"), { -230.f, 20.f, 0.f }, 150.f, { 0.28f, 0.08f, 0.08f } },
		FGuest{ TEXT("Refugee"), { 330.f, -120.f, 0.f }, 170.f, { 0.36f, 0.3f, 0.24f } }, FGuest{ TEXT("GateMother"), { 240.f, -200.f, 0.f }, 40.f, { 0.42f, 0.34f, 0.3f } }, FGuest{ TEXT("OldGunner"), { 480.f, 240.f, 0.f }, -160.f, { 0.35f, 0.36f, 0.32f } }, FGuest{ TEXT("VillageElder"), { -500.f, -160.f, 0.f }, 30.f, { 0.3f, 0.26f, 0.18f } } })
	{
		End.Cast(Guest.Who, Guest.At, Guest.Yaw, Guest.Colour);
	}
	// They come up from the landing pad, three at a time.
	const float From = End.StartOf(TEXT("Dathomir"));
	for (int32 Index = 0; Index < 5; ++Index)
	{
		AActor* Pupil = End.Cast(TEXT("DathomirWorker"), FVector(0.f, -1700.f, 0.f), 90.f, FLinearColor(0.24f, 0.2f, 0.17f) * (0.8f + 0.12f * Index));
		const FVector Lane(-90.f + 95.f * (Index % 3), -1450.f - 170.f * (Index / 3), 0.f);
		End.Walk(*Pupil, From, End.EndOf(TEXT("Dathomir")), Lane, Lane + FVector(0.f, 620.f, 0.f));
	}
	// The big one, in the window.
	End.Thing(TEXT("Oil_Lamp"), FVector(110.f, 385.f, 78.f), FRotator::ZeroRotator, { { FVector(-9.f, -9.f, 0.f), FVector(9.f, 9.f, 10.f), P.Bronze, true }, { FVector(-6.f, -6.f, 10.f), FVector(6.f, 6.f, 30.f), P.GlowOrange, true } });
	End.Thing(TEXT("Bowl"), FVector(-60.f, 380.f, 78.f), FRotator::ZeroRotator, { { FVector(-14.f, -14.f, 0.f), FVector(14.f, 14.f, 9.f), P.Metal, true } });
	End.Lamp(FVector(110.f, 340.f, 150.f), FLinearColor(1.f, 0.66f, 0.3f), 18.f, 700.f);
	End.Lamp(FVector(0.f, -760.f, 300.f), EndingWarm, 26.f, 900.f);
	FSpectreCondition Here = Condition(ESpectreConditionType::BaseWorld);
	Here.World = static_cast<ESpectreBaseWorld>(StaticEnum<ESpectreBaseWorld>()->GetValueByNameString(World));
	End.Finish({ EndsAs(TEXT("FounderOfTheNewOrder")), Here, Common() });
}

void SpectreGreybox::FilmCriminalEnding(FStageMap& Map)
{
	const FPalette& P = Map.Palette;
	FEnding End(Map, TEXT("Criminal"), {
		{ TEXT("Open"), 68.f, FVector(-2350.f, 520.f, 210.f), FVector(-1380.f, 0.f, 190.f), FVector(-2150.f, 430.f, 190.f), FVector(-1380.f, 0.f, 190.f) },
		{ TEXT("Chair"), 64.f, FVector(-1050.f, -160.f, 150.f), FVector(700.f, -60.f, 140.f), FVector(-650.f, -160.f, 160.f), FVector(700.f, -60.f, 140.f) },
		{ TEXT("Style"), 42.f, FVector(400.f, -250.f, 140.f), FVector(690.f, -65.f, 165.f), FVector(480.f, -200.f, 158.f), FVector(690.f, -65.f, 174.f) },
		{ TEXT("Flow"), 58.f, FVector(-2480.f, -430.f, 170.f), FVector(-1750.f, 120.f, 80.f), FVector(-2320.f, -470.f, 180.f), FVector(-1650.f, 120.f, 90.f) },
		{ TEXT("House"), 52.f, FVector(560.f, 420.f, 200.f), FVector(180.f, -200.f, 120.f), FVector(480.f, 460.f, 190.f), FVector(180.f, -160.f, 125.f) },
		{ TEXT("Dathomir"), 44.f, FVector(450.f, 100.f, 170.f), FVector(690.f, -65.f, 168.f), FVector(520.f, 150.f, 172.f), FVector(690.f, -65.f, 170.f) },
		{ TEXT("Last"), 60.f, FVector(420.f, 40.f, 165.f), FVector(800.f, 0.f, 110.f), FVector(-900.f, 0.f, 300.f), FVector(800.f, 0.f, 120.f) } });
	AActor* Hero = End.Cast(TEXT("Player"), FVector(690.f, -65.f, 22.f), 180.f, FLinearColor(0.14f, 0.05f, 0.09f));
	const float Late = End.StartOf(TEXT("Last"));
	const FVector First(690.f, -65.f, 22.f + NpcHeight);
	const FVector Second(700.f, 85.f, 22.f + NpcHeight);
	End.Film->Move(*Hero, 0.f, First, FRotator(0.f, 180.f, 0.f));
	End.Film->Move(*Hero, Late - 0.05f, First, FRotator(0.f, 180.f, 0.f));
	End.Film->Move(*Hero, Late, Second, FRotator(0.f, 180.f, 0.f));
	End.Film->Move(*Hero, Late + 4.f, Second, FRotator(0.f, 180.f, 0.f));
	End.Film->Move(*Hero, Late + 5.2f, Second, FRotator(0.f, 222.f, 0.f));
	// Everybody else has gone home by then.
	struct FGuest { const TCHAR* Who; FVector At; float Yaw; FLinearColor Colour; };
	for (const FGuest& Guest : { FGuest{ TEXT("Quill"), { 230.f, -260.f, 0.f }, 20.f, { 0.4f, 0.36f, 0.3f } }, FGuest{ TEXT("UnderworldLeader"), { 60.f, -110.f, 0.f }, 10.f, { 0.26f, 0.2f, 0.14f } }, FGuest{ TEXT("Underling"), { 120.f, 130.f, 0.f }, -15.f, { 0.12f, 0.2f, 0.26f } },
		FGuest{ TEXT("UnderworldLeader"), { -120.f, 240.f, 0.f }, -20.f, { 0.3f, 0.1f, 0.12f } }, FGuest{ TEXT("Dealer"), { 280.f, 210.f, 0.f }, -30.f, { 0.2f, 0.18f, 0.22f } } })
	{
		End.Film->ShowBetween(*End.Cast(Guest.Who, Guest.At, Guest.Yaw, Guest.Colour), 0.f, Late);
	}
	const float From = End.StartOf(TEXT("Flow"));
	for (int32 Index = 0; Index < 3; ++Index)
	{
		AActor* Porter = End.Cast(TEXT("Underling"), FVector(-1450.f, 200.f, 0.f), 180.f, FLinearColor(0.16f, 0.14f, 0.16f));
		const FVector Lane(-1500.f + 130.f * Index, 60.f + 90.f * Index, 0.f);
		End.Walk(*Porter, From, End.EndOf(TEXT("Flow")), Lane, Lane + FVector(-760.f, 0.f, 0.f));
	}
	for (int32 Crate = 0; Crate < 4; ++Crate) { End.Thing(TEXT("Crate"), FVector(-1900.f + 140.f * (Crate % 3), 380.f, Crate == 3 ? 62.f : 0.f), FRotator(0.f, 12.f * Crate, 0.f), { { FVector(-50.f, -40.f, 0.f), FVector(50.f, 40.f, 62.f), Crate % 2 ? P.Rust : P.Hazard } }); }
	End.Lamp(FVector(520.f, -230.f, 330.f), FLinearColor(1.f, 0.78f, 0.35f), 26.f, 800.f);
	End.Lamp(FVector(-1800.f, 0.f, 320.f), FLinearColor(0.35f, 0.6f, 0.8f), 26.f, 1100.f);
	End.Finish({ EndsAs(TEXT("CriminalBoss")), Common() });
}

void SpectreGreybox::FilmHunterEnding(FStageMap& Map)
{
	const FPalette& P = Map.Palette;
	FEnding End(Map, TEXT("Hunter"), {
		{ TEXT("Open"), 70.f, FVector(-980.f, -60.f, 330.f), FVector(500.f, 0.f, 120.f), FVector(-760.f, -60.f, 290.f), FVector(500.f, 0.f, 120.f) },
		{ TEXT("Road"), 58.f, FVector(1560.f, -260.f, 160.f), FVector(2150.f, 40.f, 110.f), FVector(1530.f, -180.f, 160.f), FVector(1900.f, 30.f, 120.f) },
		{ TEXT("Ledger"), 44.f, FVector(-90.f, -835.f, 168.f), FVector(110.f, -775.f, 158.f), FVector(-40.f, -845.f, 166.f), FVector(110.f, -778.f, 160.f) },
		{ TEXT("Free"), 46.f, FVector(-250.f, -520.f, 150.f), FVector(100.f, -770.f, 150.f), FVector(-140.f, -560.f, 160.f), FVector(100.f, -770.f, 160.f) },
		{ TEXT("Name"), 60.f, FVector(-850.f, 480.f, 260.f), FVector(700.f, -500.f, 90.f), FVector(-700.f, 480.f, 240.f), FVector(700.f, -500.f, 100.f) },
		{ TEXT("Dathomir"), 44.f, FVector(210.f, -560.f, 150.f), FVector(100.f, -780.f, 160.f), FVector(270.f, -620.f, 160.f), FVector(100.f, -780.f, 165.f) },
		{ TEXT("Port"), 58.f, FVector(1540.f, 560.f, 210.f), FVector(1960.f, -200.f, 100.f), FVector(1560.f, 420.f, 190.f), FVector(1960.f, -200.f, 100.f) },
		{ TEXT("Last"), 52.f, FVector(1650.f, -480.f, 120.f), FVector(1960.f, -240.f, 100.f), FVector(1530.f, -1250.f, 330.f), FVector(1980.f, -100.f, 120.f) } });
	const FLinearColor Coat(0.09f, 0.075f, 0.065f);
	AActor* Hero = End.Cast(TEXT("Player"), FVector(2080.f, 40.f, 0.f), 180.f, Coat);
	End.Walk(*Hero, End.StartOf(TEXT("Road")), End.EndOf(TEXT("Road")) - 0.05f, FVector(2080.f, 40.f, 0.f), FVector(1640.f, 40.f, 0.f));
	const float Reads = End.StartOf(TEXT("Ledger"));
	const float Waits = End.StartOf(TEXT("Port"));
	const FVector Board(100.f, -780.f, NpcHeight);
	End.Film->Move(*Hero, Reads, Board, FRotator(0.f, -90.f, 0.f));
	End.Film->Move(*Hero, Waits - 0.05f, Board, FRotator(0.f, -90.f, 0.f));
	const FVector Bench(1960.f, -230.f, NpcHeight);
	End.Film->Move(*Hero, Waits, Bench, FRotator(0.f, 180.f, 0.f));
	End.Film->Move(*Hero, End.EndOf(TEXT("Last")), Bench, FRotator(0.f, 180.f, 0.f));
	End.Thing(TEXT("Bench"), FVector(2010.f, -230.f, 0.f), FRotator::ZeroRotator, { { FVector(-24.f, -120.f, 38.f), FVector(24.f, 120.f, 46.f), P.Rust }, { FVector(-20.f, -110.f, 0.f), FVector(20.f, -98.f, 38.f), P.Metal }, { FVector(-20.f, 98.f, 0.f), FVector(20.f, 110.f, 38.f), P.Metal } });
	End.Thing(TEXT("Notice"), FVector(2040.f, -60.f, 150.f), FRotator::ZeroRotator, { { FVector(-3.f, -34.f, -44.f), FVector(3.f, 34.f, 44.f), P.GlowWhite } });
	End.Lamp(FVector(210.f, -640.f, 260.f), FLinearColor(1.f, 0.7f, 0.36f), 12.f, 520.f);
	End.Lamp(FVector(1840.f, -330.f, 300.f), FLinearColor(0.7f, 0.85f, 1.f), 16.f, 700.f);
	End.Finish({ EndsAs(TEXT("BountyHunter")), Common() });
}

void SpectreGreybox::FilmSenatorEnding(FStageMap& Map)
{
	const FPalette& P = Map.Palette;
	FEnding End(Map, TEXT("Senator"), {
		{ TEXT("Open"), 72.f, FVector(-820.f, -500.f, 470.f), FVector(400.f, 60.f, 60.f), FVector(-700.f, -360.f, 420.f), FVector(400.f, 60.f, 70.f) },
		{ TEXT("Siege"), 58.f, FVector(120.f, 330.f, 200.f), FVector(200.f, 2600.f, 330.f), FVector(-60.f, 380.f, 200.f), FVector(120.f, 2600.f, 330.f) },
		{ TEXT("Law"), 50.f, FVector(300.f, -20.f, 190.f), FVector(560.f, 260.f, 110.f), FVector(300.f, 20.f, 190.f), FVector(620.f, -240.f, 110.f) },
		{ TEXT("Dathomir"), 46.f, FVector(-60.f, -160.f, 190.f), FVector(270.f, 10.f, 84.f), FVector(40.f, -120.f, 160.f), FVector(290.f, 10.f, 84.f) },
		{ TEXT("Nominate"), 44.f, FVector(-120.f, -190.f, 160.f), FVector(160.f, -400.f, 155.f), FVector(-60.f, -230.f, 162.f), FVector(160.f, -400.f, 160.f) },
		{ TEXT("Saber"), 40.f, FVector(-440.f, -60.f, 160.f), FVector(-640.f, -190.f, 88.f), FVector(-540.f, -110.f, 126.f), FVector(-640.f, -190.f, 84.f) },
		{ TEXT("Work"), 50.f, FVector(180.f, 40.f, 165.f), FVector(-180.f, -40.f, 150.f), FVector(60.f, 60.f, 168.f), FVector(-180.f, -40.f, 160.f) },
		{ TEXT("Last"), 56.f, FVector(-560.f, -120.f, 125.f), FVector(-640.f, -190.f, 86.f), FVector(-130.f, 220.f, 270.f), FVector(-660.f, -200.f, 90.f) } });
	const FLinearColor Suit(0.14f, 0.16f, 0.22f);
	AActor* Hero = End.Cast(TEXT("Player"), FVector(-420.f, -40.f, 0.f), 0.f, Suit);
	End.Film->Move(*Hero, 0.f, FVector(-860.f, -40.f, NpcHeight), FRotator::ZeroRotator);
	End.Film->Move(*Hero, End.StartOf(TEXT("Work")) - 0.05f, FVector(-860.f, -40.f, NpcHeight), FRotator::ZeroRotator);
	End.Walk(*Hero, End.StartOf(TEXT("Work")), End.EndOf(TEXT("Work")), FVector(-420.f, -40.f, 0.f), FVector(-170.f, -40.f, 0.f));
	for (int32 Seat = 0; Seat < 6; ++Seat)
	{
		const float Turn = FMath::DegreesToRadians(-100.f + 40.f * Seat);
		End.Cast(Seat % 2 ? TEXT("Delegate") : TEXT("SenateAide"), FVector(300.f + 370.f * FMath::Cos(Turn), 370.f * FMath::Sin(Turn), 0.f), FMath::RadiansToDegrees(Turn) + 180.f, FLinearColor(0.2f + 0.05f * Seat, 0.18f, 0.3f - 0.03f * Seat));
	}
	// Nine thousand names, and a small table for umbrellas.
	End.Thing(TEXT("Letter"), FVector(280.f, 10.f, 84.f), FRotator(0.f, 14.f, 0.f), { { FVector(-60.f, -38.f, 0.f), FVector(60.f, 38.f, 26.f), P.GlowWhite }, { FVector(-62.f, -5.f, 0.f), FVector(62.f, 5.f, 27.f), P.Cloth } });
	End.Thing(TEXT("Umbrella_Table"), FVector(-640.f, -190.f, 0.f), FRotator::ZeroRotator, { { FVector(-32.f, -32.f, 72.f), FVector(32.f, 32.f, 78.f), P.Bronze }, { FVector(-5.f, -5.f, 0.f), FVector(5.f, 5.f, 72.f), P.Bronze, true }, { FVector(-22.f, -22.f, 0.f), FVector(22.f, 22.f, 5.f), P.Bronze, true } });
	End.Thing(TEXT("Hilt"), FVector(-636.f, -196.f, 78.f), FRotator(0.f, 62.f, 0.f), Hilt(P));
	// What is left of the smoke over the Temple.
	for (int32 Tower = 0; Tower < 3; ++Tower) { End.Thing(TEXT("Temple_Fire"), FVector(-250.f + 420.f * Tower, 5300.f, 260.f), FRotator::ZeroRotator, { { FVector(-60.f, -10.f, 0.f), FVector(60.f, 10.f, 34.f), P.GlowOrange } }); }
	End.Lamp(FVector(-580.f, -90.f, 230.f), FLinearColor(1.f, 0.92f, 0.8f), 9.f, 420.f);
	End.Lamp(FVector(40.f, -170.f, 330.f), FLinearColor(1.f, 0.92f, 0.8f), 18.f, 800.f);
	End.Finish({ EndsAs(TEXT("SenatorOfDathomir")), Common() });
}

void SpectreGreybox::FilmLoneEnding(FStageMap& Map, const FVector& Outside)
{
	const FPalette& P = Map.Palette;
	FEnding End(Map, TEXT("Lone"), {
		{ TEXT("Open"), 54.f, Outside + FVector(8200.f, -4800.f, 1500.f), Outside + FVector(200.f, 0.f, 0.f), Outside + FVector(7000.f, -5400.f, 1300.f), Outside + FVector(0.f, 0.f, 0.f) },
		{ TEXT("Nothing"), 56.f, FVector(760.f, -440.f, 190.f), FVector(420.f, -60.f, 150.f), FVector(700.f, -360.f, 185.f), FVector(420.f, 0.f, 150.f) },
		{ TEXT("Gun"), 60.f, Outside + FVector(5400.f, 4200.f, 1500.f), Outside + FVector(1200.f, 300.f, 200.f), Outside + FVector(5000.f, 4500.f, 1500.f), Outside + FVector(600.f, 0.f, 100.f) },
		{ TEXT("Alone"), 52.f, Outside + FVector(3560.f, 2980.f, 1230.f), Outside + FVector(2900.f, 2500.f, 1000.f), Outside + FVector(3420.f, 3110.f, 1190.f), Outside + FVector(2900.f, 2480.f, 1000.f) },
		{ TEXT("Doors"), 66.f, FVector(-2140.f, 50.f, 180.f), FVector(-3600.f, -10.f, 110.f), FVector(-2060.f, 30.f, 175.f), FVector(-3600.f, 0.f, 120.f) },
		{ TEXT("Bridge"), 46.f, FVector(120.f, 210.f, 165.f), FVector(-560.f, 0.f, 150.f), FVector(-60.f, 160.f, 165.f), FVector(-560.f, 0.f, 160.f) },
		{ TEXT("Power"), 38.f, FVector(-300.f, -110.f, 150.f), FVector(-560.f, 0.f, 158.f), FVector(-370.f, -70.f, 160.f), FVector(-560.f, 0.f, 168.f) },
		{ TEXT("Friends"), 74.f, FVector(-840.f, 520.f, 360.f), FVector(500.f, 0.f, 200.f), FVector(-840.f, 300.f, 320.f), FVector(700.f, 0.f, 240.f) },
		{ TEXT("Last"), 58.f, Outside + FVector(6400.f, -2600.f, 1300.f), Outside + FVector(1800.f, 600.f, 500.f), Outside + FVector(6800.f, -2300.f, 1300.f), Outside + FVector(1600.f, 900.f, 700.f) } });
	const float Shot = End.StartOf(TEXT("Gun"));
	const float Walks = End.StartOf(TEXT("Doors"));
	const float Asked = End.StartOf(TEXT("Bridge"));
	const float Leaves = End.StartOf(TEXT("Last"));
	const float Over = End.EndOf(TEXT("Last"));
	// The lights along the hull, which go to bed one deck after another.
	for (int32 Section = 0; Section < 4; ++Section)
	{
		AActor* Lights = End.Thing(TEXT("HullLights"), Outside, FRotator::ZeroRotator, Map.CruiserWindows(-4300.f + 2100.f * Section, 10));
		End.Film->Show(*Lights, 0.f, true);
		End.Film->Show(*Lights, Shot + 2.6f + 0.9f * Section, false);
	}
	AActor* Ghost = Map.GhostShip(Outside + FVector(3000.f, 2600.f, 1040.f), FRotator(-14.f, -130.f, 0.f));
	End.Stage.Add(Ghost);
	End.Film->Move(*Ghost, 0.f, Outside + FVector(9000.f, 9000.f, 3000.f), FRotator(-14.f, -130.f, 0.f));
	End.Film->Move(*Ghost, Shot - 0.05f, Outside + FVector(9000.f, 9000.f, 3000.f), FRotator(-14.f, -130.f, 0.f));
	End.Film->Move(*Ghost, Shot, Outside + FVector(3500.f, 3200.f, 1200.f), FRotator(-14.f, -130.f, 0.f));
	End.Film->Move(*Ghost, End.StartOf(TEXT("Alone")) - 0.05f, Outside + FVector(3000.f, 2600.f, 1040.f), FRotator(-14.f, -130.f, 0.f));
	End.Film->Move(*Ghost, Leaves - 0.05f, Outside + FVector(3000.f, 2600.f, 1040.f), FRotator(-14.f, -130.f, 0.f));
	End.Film->Move(*Ghost, Leaves, Outside + FVector(4300.f, -700.f, 900.f), FRotator(4.f, 160.f, 0.f));
	End.Film->Move(*Ghost, Leaves + (Over - Leaves) * 0.55f, Outside + FVector(4200.f, -650.f, 980.f), FRotator(8.f, 40.f, 12.f));
	End.Film->Move(*Ghost, Over + 1.f, Outside + FVector(4500.f, -300.f, 1100.f), FRotator(10.f, 25.f, 0.f));
	End.Film->Move(*Ghost, Over + 1.4f, Outside + FVector(32000.f, 14000.f, 7000.f), FRotator(10.f, 25.f, 0.f));
	const FVector Muzzle = Outside + FVector(3260.f, 2900.f, 1070.f);
	const FVector Struck = Outside + FVector(900.f, 500.f, 160.f);
	AActor* Beam = End.Thing(TEXT("LongGun"), Muzzle, (Struck - Muzzle).Rotation(), { { FVector(0.f, -7.f, -7.f), FVector(FVector::Dist(Muzzle, Struck), 7.f, 7.f), P.GlowRed } });
	End.Film->ShowBetween(*Beam, Shot + 2.f, Shot + 2.35f);
	End.Lamp(Outside + FVector(3300.f, 2900.f, 1300.f), FLinearColor(0.6f, 0.72f, 1.f), 60.f, 1500.f);

	// Those who were on watch.
	const FLinearColor Officer(0.12f, 0.12f, 0.15f);
	AActor* Captain = End.Cast(TEXT("CruiserCrew"), FVector(-210.f, 20.f, 0.f), 0.f, Officer);
	End.Film->Move(*Captain, 0.f, FVector(-210.f, 20.f, NpcHeight), FRotator::ZeroRotator);
	End.Film->Move(*Captain, Asked - 0.05f, FVector(-210.f, 20.f, NpcHeight), FRotator::ZeroRotator);
	End.Film->Move(*Captain, Asked, FVector(-210.f, 20.f, NpcHeight), FRotator(0.f, 180.f, 0.f));
	for (const float Y : { -250.f, 250.f }) { End.Cast(TEXT("CruiserCrew"), FVector(470.f, Y, 0.f), 0.f, Officer); }

	// And one who does not hurry.
	AActor* Hero = End.Cast(TEXT("Player"), FVector(-3700.f, 0.f, 0.f), 0.f, FLinearColor(0.05f, 0.045f, 0.045f));
	End.Film->ShowBetween(*Hero, Walks, Leaves);
	End.Walk(*Hero, Walks, Asked - 0.05f, FVector(-3950.f, 0.f, 0.f), FVector(-2560.f, 0.f, 0.f));
	End.Film->Move(*Hero, Asked, FVector(-900.f, 0.f, NpcHeight), FRotator::ZeroRotator);
	End.Film->Move(*Hero, Asked + 3.4f, FVector(-560.f, 0.f, NpcHeight), FRotator::ZeroRotator);
	End.Film->Move(*Hero, Leaves, FVector(-560.f, 0.f, NpcHeight), FRotator::ZeroRotator);
	End.Stage.Add(Map.Blade(*Hero, P.GlowWhite));
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const FVector Post(-3150.f + 260.f * Index, Index % 2 ? 100.f : -100.f, NpcHeight);
		const float Falls = Walks + (Asked - Walks) * (0.34f + 0.17f * Index);
		AActor* Guard = End.Cast(TEXT("SithTrooper"), Post - FVector(0.f, 0.f, NpcHeight), 180.f, FLinearColor(0.2f, 0.2f, 0.24f));
		End.Film->ShowBetween(*Guard, Walks, Asked);
		End.Film->Move(*Guard, Walks, Post, FRotator(0.f, 180.f, 0.f));
		End.Film->Move(*Guard, Falls, Post, FRotator(0.f, 180.f, 0.f));
		End.Film->Move(*Guard, Falls + 0.6f, Post + FVector(80.f, 0.f, 28.f - NpcHeight), FRotator(86.f, 180.f, 0.f));
	}
	for (const float X : { -3800.f, -3100.f, -2400.f }) { End.Lamp(FVector(X, 0.f, 320.f), FLinearColor(1.f, 0.16f, 0.1f), 20.f, 900.f); }
	End.Lamp(FVector(-500.f, -200.f, 420.f), FLinearColor(1.f, 0.16f, 0.1f), 34.f, 1200.f);
	End.Lamp(FVector(300.f, 0.f, 540.f), FLinearColor(0.8f, 0.88f, 1.f), 18.f, 1300.f);
	End.Lamp(FVector(-430.f, -160.f, 240.f), FLinearColor(0.85f, 0.9f, 1.f), 7.f, 360.f);
	End.Finish({ Condition(ESpectreConditionType::LoneSpectre) });
}
