// Star Wars: The Spectre - greybox tools for places made of rooms: walls with doorways, signs, people and terminals.

#pragma once

#include "Components/CapsuleComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/TextRenderActor.h"
#include "EngineUtils.h"
#include "SpectreGreyboxStage.h"
#include "World/SpectreTrainingRemotes.h"

namespace SpectreGreybox
{
	enum class ESide : uint8 { North, South, East, West };

	/** An opening in one wall of a room. At is the middle of it: X in the north and south walls, Y in the others. */
	struct FDoorway
	{
		ESide Side = ESide::North;
		float At = 0.f;
		float Width = 240.f;
		float Height = 280.f;
	};

	inline FSpectreCondition Active(FName QuestId, bool bNot = false) { return Condition(ESpectreConditionType::QuestActive, QuestId, NAME_None, bNot); }
	inline FSpectreCondition Finished(FName QuestId, bool bNot = false) { return Condition(ESpectreConditionType::QuestCompleted, QuestId, NAME_None, bNot); }
	inline FSpectreCondition Joined(FName CharacterId) { return Condition(ESpectreConditionType::CompanionRecruited, CharacterId); }
	inline FSpectreCondition IsFlagged(const TCHAR* Name, bool bNot = false) { return Flagged(Name, bNot); }

	class FRoomMap : public FStageMap
	{
	public:
		using FStageMap::FStageMap;

		/**
		 * Min and Max are the inside of the room. Its walls stand around it, 50 cm thick, so rooms that are 50 cm apart share one:
		 * leave the shared side out of one of them. The floor reaches under the south and west walls and through every doorway.
		 */
		void Room(const FString& Label, const FVector2D& Min, const FVector2D& Max, float Height, const TArray<FDoorway>& Doorways, const TArray<ESide>& Without = {}, bool bCeiling = true)
		{
			Box(Label + TEXT("_Floor"), FVector(Min.X - Thick, Min.Y - Thick, -Thick), FVector(Max, 0.f), Palette.DarkStone);
			// Not quite as far as the outside of the walls, or it flickers through the wall of a higher room next door.
			constexpr float Reach = Thick - 5.f;
			if (bCeiling) { Box(Label + TEXT("_Ceiling"), FVector(Min.X - Reach, Min.Y - Reach, Height), FVector(Max.X + Reach, Max.Y + Reach, Height + Thick), Palette.DarkStone); }
			auto Openings = [&Doorways](ESide Side)
			{
				TArray<FDoorway> Found = Doorways.FilterByPredicate([Side](const FDoorway& Doorway) { return Doorway.Side == Side; });
				Found.Sort([](const FDoorway& A, const FDoorway& B) { return A.At < B.At; });
				return Found;
			};
			if (!Without.Contains(ESide::North)) { Wall(Label + TEXT("_North"), true, Max.Y, Min.X, Max.X, Height, Openings(ESide::North)); }
			if (!Without.Contains(ESide::South)) { Wall(Label + TEXT("_South"), true, Min.Y - Thick, Min.X, Max.X, Height, Openings(ESide::South)); }
			// The corners belong to these two.
			if (!Without.Contains(ESide::East)) { Wall(Label + TEXT("_East"), false, Max.X, Min.Y - Thick, Max.Y + Thick, Height, Openings(ESide::East)); }
			if (!Without.Contains(ESide::West)) { Wall(Label + TEXT("_West"), false, Min.X - Thick, Min.Y - Thick, Max.Y + Thick, Height, Openings(ESide::West)); }
		}

		/** For places without a sky: lamps only, and an exposure that keeps dark corners dark. */
		void Indoors(float Darkest, float Brightest, float Bias)
		{
			Lens(Darkest, Brightest, Bias);
		}

		/** Something small to look at. It has no collision, so it never hides the thing it decorates from the player. */
		void Decor(const FString& Label, const FVector& Min, const FVector& Max, UMaterialInterface* Material)
		{
			const FVector Centre = (Min + Max) * 0.5;
			Assembly(Label, Centre, FRotator::ZeroRotator, { { Min - Centre, Max - Centre, Material } });
		}

		/** A small ship on the deck, with its nose to the east. */
		void Ship(const FString& Label, const FVector2D& Centre, float Length, UMaterialInterface* Material, float Yaw = 0.f)
		{
			Assembly(Label, FVector(Centre, 0.f), FRotator(0.f, Yaw, 0.f), {
				{ FVector(-Length / 2.f, -120.f, 40.f), FVector(Length / 2.f, 120.f, 250.f), Material },
				{ FVector(Length / 2.f, -75.f, 60.f), FVector(Length / 2.f + 100.f, 75.f, 190.f), Material },
				{ FVector(-Length / 2.f + 40.f, -250.f, 70.f), FVector(20.f, -120.f, 95.f), Palette.Metal },
				{ FVector(-Length / 2.f + 40.f, 120.f, 70.f), FVector(20.f, 250.f, 95.f), Palette.Metal },
				{ FVector(-Length / 2.f - 12.f, -90.f, 90.f), FVector(-Length / 2.f, 90.f, 200.f), Palette.Glow } }, true);
		}

		/** People who fill a room and say nothing. */
		void Crowd(FName CharacterId, const TArray<FVector>& PlacesAndYaw, FLinearColor Colour)
		{
			for (const FVector& Place : PlacesAndYaw) { Extra(CharacterId, FVector(Place.X, Place.Y, 0.0), Place.Z, Colour); }
		}

		void Lamps(const TArray<FVector2D>& Places, float Height, FLinearColor Colour, float Intensity, float Radius)
		{
			for (const FVector2D& Place : Places) { Lamp(FVector(Place, Height), Colour, Intensity, Radius); }
		}

		/** Yaw is the direction from which it can be read. */
		void Sign(const FString& Text, const FVector& Location, float Yaw, float Size, FColor Colour = FColor(255, 214, 140))
		{
			ATextRenderActor* Actor = Spawn<ATextRenderActor>(TEXT("Sign_") + Text, Location, FRotator(0.f, Yaw, 0.f));
			UTextRenderComponent* Render = Actor->GetTextRender();
			Render->SetMobility(EComponentMobility::Movable);
			Render->SetText(FText::AsCultureInvariant(Text));
			Render->SetWorldSize(Size);
			Render->SetTextRenderColor(Colour);
			Render->SetHorizontalAlignment(EHTA_Center);
			Render->SetVerticalAlignment(EVRTA_TextCenter);
			if (UMaterialInterface* Unlit = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/UnlitText.UnlitText"))) { Render->SetTextMaterial(Unlit); }
			Actor->SetFolderPath(TEXT("Greybox"));
		}

		/** Somebody with one conversation. */
		ASpectreNPC* Talker(FName CharacterId, const FVector2D& Location, float Yaw, FLinearColor Colour, FName DialogueId, TArray<FSpectreCondition> When = {})
		{
			return Npc(CharacterId, Location, Yaw, Colour, MoveTemp(When), { { {}, DialogueId } });
		}

		/** One of several clues that a quest counts. */
		void Clue(const FString& Label, const FVector& Min, const FVector& Max, UMaterialInterface* Material, const FText& Prompt, FName EventId, TArray<FSpectreCondition> When)
		{
			FSpectreAction Action;
			Action.Type = ESpectreActionType::QuestEvent;
			Action.Id = EventId;
			ASpectreInteractableProp* Found = Prop(Label, Min, Max, Material, Prompt, NAME_None, MoveTemp(When));
			Found->Actions = { Action };
			Found->bOnce = true;
		}

		/** Something that is only there while its conditions hold, and cannot be used. */
		void Scenery(const FString& Label, const FVector& Min, const FVector& Max, UMaterialInterface* Material, TArray<FSpectreCondition> When)
		{
			Prop(Label, Min, Max, Material, FText::GetEmpty(), NAME_None, MoveTemp(When))->bHiddenUnlessUsable = true;
		}

		/** Something to use once a visit that says what it is by itself. */
		void Reading(const FString& Label, const FVector& Min, const FVector& Max, UMaterialInterface* Material, const FText& Prompt, FName DialogueId, TArray<FSpectreCondition> When)
		{
			Prop(Label, Min, Max, Material, Prompt, DialogueId, MoveTemp(When))->bOnce = true;
		}

		/** Something that takes the player to a Marker with this event. */
		void Lift(const FString& Label, const FVector& Min, const FVector& Max, UMaterialInterface* Material, const FText& Prompt, FName EventId, TArray<FSpectreCondition> When)
		{
			FSpectreAction Action;
			Action.Type = ESpectreActionType::WorldEvent;
			Action.Id = EventId;
			Prop(Label, Min, Max, Material, Prompt, NAME_None, MoveTemp(When))->Actions = { Action };
		}

		/** Somebody whom no one came for: a shape on the floor. */
		void Fallen(const FVector2D& Location, float Yaw, UMaterialInterface* Material)
		{
			Assembly(TEXT("Fallen"), FVector(Location, 0.f), FRotator(0.f, Yaw, 0.f), {
				{ FVector(-30.f, -20.f, 2.f), FVector(32.f, 20.f, 24.f), Material },
				{ FVector(34.f, -10.f, 4.f), FVector(56.f, 10.f, 24.f), Palette.Metal, true },
				{ FVector(-112.f, -18.f, 2.f), FVector(-30.f, -3.f, 18.f), Material },
				{ FVector(-104.f, 6.f, 2.f), FVector(-30.f, 21.f, 18.f), Material },
				{ FVector(-10.f, 22.f, 2.f), FVector(4.f, 76.f, 13.f), Material } });
		}

		void PanelProp(const FString& Label, const FVector& Min, const FVector& Max, UMaterialInterface* Material, const FText& Prompt, FName PanelId, TArray<FSpectreCondition> When = {})
		{
			FSpectreAction Action;
			Action.Type = ESpectreActionType::OpenPanel;
			Action.Id = PanelId;
			Prop(Label, Min, Max, Material, Prompt, NAME_None, MoveTemp(When))->Actions = { Action };
		}

		/** A travel terminal that stands free, with its screen towards Yaw. */
		void Terminal(const FVector2D& Location, float Yaw, FName DialogueId)
		{
			const FVector At(Location, 0.f);
			Prop(TEXT("Prop_Terminal"), At + FVector(-35.f, -35.f, 0.f), At + FVector(35.f, 35.f, 150.f), Palette.Black, NSLOCTEXT("SpectreGreybox", "Terminal", "Use the travel terminal"), DialogueId, {});
			const FVector Front = FRotator(0.f, Yaw, 0.f).Vector();
			Decor(TEXT("Terminal_Screen"), At + Front * 37.0 + FVector(-4.f, -4.f, 100.f) - FVector(FMath::Abs(Front.Y), FMath::Abs(Front.X), 0.0) * 24.0,
				At + Front * 37.0 + FVector(4.f, 4.f, 142.f) + FVector(FMath::Abs(Front.Y), FMath::Abs(Front.X), 0.0) * 24.0, Palette.Glow);
			Sign(TEXT("TRAVEL"), At + Front * 20.0 + FVector(0.f, 0.f, 185.f), Yaw, 26.f, FColor(120, 190, 255));
		}

		/** Where the player came in and gets out again: a small ship behind the wall, and a post to call it with. */
		ASpectreInteractableProp* Berth(const FVector2D& Post, const FVector2D& Ship2D, float Yaw, const FText& Text, FName DialogueId, TArray<FSpectreCondition> When)
		{
			const FVector At(Post, 0.f);
			const FVector Front = FRotator(0.f, Yaw, 0.f).Vector();
			const FVector Wide(FMath::Abs(Front.Y) * 20.0, FMath::Abs(Front.X) * 20.0, 0.0);
			Decor(TEXT("Terminal_Screen"), At + Front * 32.0 + FVector(-3.f, -3.f, 88.f) - Wide, At + Front * 32.0 + FVector(3.f, 3.f, 122.f) + Wide, Palette.GlowGreen);
			Ship(TEXT("Berth_Ship"), Ship2D, 380.f, Palette.Hull, Yaw);
			return Prop(TEXT("Prop_Terminal"), At + FVector(-30.f, -30.f, 0.f), At + FVector(30.f, 30.f, 130.f), Palette.Black, Text, DialogueId, MoveTemp(When));
		}

		ASpectreTrainingRemotes* Droids(const FVector2D& Centre, float RingRadius, float FloorRadius, FName StartEvent, FName EventId, TArray<FSpectreCondition> When)
		{
			ASpectreTrainingRemotes* Actor = Spawn<ASpectreTrainingRemotes>(TEXT("TrainingRemotes"), FVector(Centre, 0.f));
			Actor->RingRadius = RingRadius;
			Actor->FloorRadius = FloorRadius;
			Actor->StartEvent = StartEvent;
			Actor->EventId = EventId;
			Actor->ActiveWhen->Conditions = MoveTemp(When);
			Actor->BoltMaterial = Palette.GlowRed;
			for (UStaticMeshComponent* Remote : Actor->Remotes) { Remote->SetMaterial(0, Palette.Metal); }
			Actor->SetFolderPath(TEXT("Encounters"));
			Actor->RerunConstructionScripts();
			return Actor;
		}

		/** A door that also opens to other guests. */
		void DoorForAny(const FString& Label, const FVector& Min, const FVector& Max, const FVector& OpenOffset, TArray<FSpectreCondition> OpenWhen, TArray<FSpectreCondition> Alternatives)
		{
			Door(Label, Min, Max, OpenOffset, MoveTemp(OpenWhen));
			for (TActorIterator<ASpectreDoor> It(World); It; ++It)
			{
				if (It->GetActorLabel() == Label) { It->OpenWhen->Alternatives = Alternatives; }
			}
		}

		/** Somebody who knows whose ship it is, once they know why the player has come (GDD 12.1). */
		ASpectreEncounter* LooseEnd(const TCHAR* Who, TArray<FSpectreSpawn> Fighters)
		{
			const FString Name(Who);
			ASpectreEncounter* Actor = FightWhile(FName(TEXT("Encounter.Loose.") + Name), { AtStage(TEXT("B4_NoLooseEnds"), TEXT("Targets")), Flagged(*(TEXT("Loose_") + Name + TEXT("Met"))), Flagged(*(TEXT("Loose_") + Name + TEXT("Beaten")), true) }, MoveTemp(Fighters));
			Actor->WonFlag = FGameplayTag::RequestGameplayTag(FName(TEXT("Story.Loose_") + Name + TEXT("Beaten")));
			return Actor;
		}

		/** The senator's rancor when it is not fighting. */
		ASpectreNPC* Beast(const FVector2D& Location, float Yaw, FName Rider, TArray<FSpectreCondition> When)
		{
			constexpr float Size = 500.f / 184.f;
			ASpectreNPC* Animal = Npc(TEXT("Gorvath"), Location, Yaw, FLinearColor(0.2f, 0.12f, 0.085f), MoveTemp(When), {});
			Animal->SkeletalBody = nullptr;
			Animal->FigureKind = ESpectreFigure::Rancor;
			Animal->BodyScale = Size;
			Animal->bKneels = true;
			Animal->RiderId = Rider;
			Animal->GetCapsuleComponent()->SetCapsuleSize(38.f * Size, 92.f * Size);
			Animal->SetActorLocation(FVector(Location, 92.f * Size + 2.f));
			Animal->RerunConstructionScripts();
			return Animal;
		}

	private:
		/** Along X or Y, starting at Line and growing to the north or east, with any openings left out. */
		void Wall(const FString& Label, bool bAlongX, float Line, float From, float To, float Height, const TArray<FDoorway>& Openings)
		{
			auto Piece = [&](const FString& Name, float A, float B, float Bottom, float Top)
			{
				if (B - A < 1.f || Top - Bottom < 1.f) { return; }
				if (bAlongX) { Box(Label + Name, FVector(A, Line, Bottom), FVector(B, Line + Thick, Top), Palette.Stone); }
				else { Box(Label + Name, FVector(Line, A, Bottom), FVector(Line + Thick, B, Top), Palette.Stone); }
			};
			float At = From;
			for (int32 Index = 0; Index < Openings.Num(); ++Index)
			{
				const FDoorway& Opening = Openings[Index];
				Piece(FString::Printf(TEXT("_%d"), Index), At, Opening.At - Opening.Width / 2.f, 0.f, Height);
				Piece(FString::Printf(TEXT("_Lintel%d"), Index), Opening.At - Opening.Width / 2.f, Opening.At + Opening.Width / 2.f, Opening.Height, Height);
				// The threshold, for walls that no floor reaches under.
				const float A = Opening.At - Opening.Width / 2.f;
				const float B = Opening.At + Opening.Width / 2.f;
				if (bAlongX) { Box(Label + TEXT("_Sill"), FVector(A, Line, -Thick), FVector(B, Line + Thick, -0.5f), Palette.DarkStone); }
				else { Box(Label + TEXT("_Sill"), FVector(Line, A, -Thick), FVector(Line + Thick, B, -0.5f), Palette.DarkStone); }
				At = B;
			}
			Piece(TEXT("_End"), At, To, 0.f, Height);
		}
	};
}
