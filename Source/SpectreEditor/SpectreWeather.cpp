// Star Wars: The Spectre - the sky and the air of each world. Rayleigh scattering decides the colour of the sky, Mie scattering how
// much dust or mist hangs in it, and the sun shines through both.

#include "SpectreDresser.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace SpectreDresser
{
	namespace
	{
		struct FAir
		{
			FLinearColor Sky = FLinearColor(0.175f, 0.41f, 1.f);
			float Depth = 0.0331f;
			FLinearColor Dust = FLinearColor(1.f, 0.95f, 0.86f);
			float Dusty = 0.006f;
			FLinearColor Sun = FLinearColor(1.f, 0.9f, 0.76f);
			float Power = 7.f;
			float Mist = 0.016f;
			FLinearColor MistColour = FLinearColor(0.f, 0.f, 0.f);
			bool bClouds = true;
		};

		FAir AirOf(const FString& Level, ETheme Theme)
		{
			auto Is = [&Level](std::initializer_list<const TCHAR*> Names)
			{
				for (const TCHAR* Name : Names) { if (Level == Name) { return true; } }
				return false;
			};
			FAir Air;
			if (Is({ TEXT("L_Korriban"), TEXT("L_KorribanWar"), TEXT("L_KorribanDefence"), TEXT("L_DarkCourt") }))
			{
				// Iron in the air: a rust-red sky without a cloud.
				Air = { FLinearColor(1.f, 0.46f, 0.24f), 0.03f, FLinearColor(1.f, 0.62f, 0.4f), 0.024f, FLinearColor(1.f, 0.78f, 0.58f), 7.f, 0.022f, FLinearColor(0.05f, 0.018f, 0.009f), false };
			}
			else if (Is({ TEXT("L_Mandalore") }))
			{
				// White sand and white heat.
				Air = { FLinearColor(0.62f, 0.72f, 0.82f), 0.016f, FLinearColor(1.f, 0.9f, 0.72f), 0.04f, FLinearColor(1.f, 0.86f, 0.66f), 9.f, 0.024f, FLinearColor(0.05f, 0.042f, 0.03f), false };
			}
			else if (Is({ TEXT("L_ListeningPost") }))
			{
				// Thin cold air, with a low sun.
				Air = { FLinearColor(0.16f, 0.4f, 1.f), 0.042f, FLinearColor(0.82f, 0.92f, 1.f), 0.014f, FLinearColor(1.f, 0.8f, 0.64f), 6.f, 0.034f, FLinearColor(0.018f, 0.03f, 0.05f), true };
			}
			else if (Is({ TEXT("L_Cinderworks") }))
			{
				// Smoke of a hundred years.
				Air = { FLinearColor(1.f, 0.66f, 0.34f), 0.03f, FLinearColor(1.f, 0.7f, 0.42f), 0.05f, FLinearColor(1.f, 0.74f, 0.46f), 7.f, 0.05f, FLinearColor(0.045f, 0.027f, 0.013f), true };
			}
			else if (Is({ TEXT("L_Scrapyard"), TEXT("L_AntiquitiesMarket"), TEXT("L_ServiceLevels") }))
			{
				// Sulphur.
				Air = { FLinearColor(0.6f, 0.86f, 0.36f), 0.028f, FLinearColor(1.f, 0.92f, 0.56f), 0.03f, FLinearColor(1.f, 0.86f, 0.56f), 7.f, 0.03f, FLinearColor(0.03f, 0.033f, 0.014f), true };
			}
			else if (Is({ TEXT("L_Dathomir"), TEXT("L_DathomirCity") }))
			{
				// A red dusk that lasts all year. Over the town somebody has had the smoke cleared.
				const bool bTown = Level == TEXT("L_DathomirCity");
				Air = { FLinearColor(1.f, 0.4f, 0.36f), 0.034f, FLinearColor(1.f, 0.52f, 0.42f), bTown ? 0.018f : 0.036f, FLinearColor(1.f, 0.62f, 0.46f), bTown ? 7.f : 5.f, bTown ? 0.02f : 0.05f, FLinearColor(0.04f, 0.012f, 0.011f), true };
			}
			else if (Is({ TEXT("L_NalHutta") }))
			{
				Air = { FLinearColor(0.66f, 0.8f, 0.3f), 0.03f, FLinearColor(0.96f, 0.9f, 0.5f), 0.045f, FLinearColor(1.f, 0.84f, 0.5f), 5.f, 0.07f, FLinearColor(0.03f, 0.034f, 0.012f), true };
			}
			else if (Is({ TEXT("L_SaltFlats") }))
			{
				// Nothing but white, and a sky to match.
				Air = { FLinearColor(0.2f, 0.45f, 1.f), 0.036f, FLinearColor(1.f, 0.96f, 0.9f), 0.008f, FLinearColor(1.f, 0.93f, 0.82f), 9.f, 0.008f, FLinearColor(0.012f, 0.016f, 0.024f), true };
			}
			else if (Is({ TEXT("L_OrvalDam") }))
			{
				// Spray and low cloud.
				Air = { FLinearColor(0.3f, 0.52f, 0.9f), 0.03f, FLinearColor(0.9f, 0.96f, 1.f), 0.05f, FLinearColor(0.9f, 0.94f, 1.f), 5.f, 0.06f, FLinearColor(0.028f, 0.036f, 0.044f), true };
			}
			else if (Is({ TEXT("L_TempleRyloth") }))
			{
				Air = { FLinearColor(0.85f, 0.5f, 0.55f), 0.03f, FLinearColor(1.f, 0.74f, 0.56f), 0.02f, FLinearColor(1.f, 0.78f, 0.58f), 8.f, 0.02f, FLinearColor(0.04f, 0.02f, 0.014f), true };
			}
			else if (Is({ TEXT("L_TempleOrdMantell") }))
			{
				Air = { FLinearColor(0.38f, 0.55f, 0.8f), 0.028f, FLinearColor(0.9f, 0.95f, 1.f), 0.03f, FLinearColor(1.f, 0.92f, 0.82f), 6.f, 0.035f, FLinearColor(0.02f, 0.024f, 0.028f), true };
			}
			else if (Is({ TEXT("L_TempleBothawui") }))
			{
				Air.Dusty = 0.01f;
				Air.Mist = 0.022f;
			}
			else if (Theme == ETheme::Undercity || Is({ TEXT("L_FangHouse") }))
			{
				// Evening between towers, with everybody's exhaust in it.
				Air = { FLinearColor(0.42f, 0.36f, 1.f), 0.034f, FLinearColor(1.f, 0.66f, 0.6f), 0.022f, FLinearColor(1.f, 0.68f, 0.46f), 6.f, 0.04f, FLinearColor(0.028f, 0.016f, 0.034f), true };
			}
			else
			{
				// Coruscant by day: gold, and never quite clear.
				Air.Dust = FLinearColor(1.f, 0.84f, 0.64f);
				Air.Dusty = 0.013f;
				Air.Sun = FLinearColor(1.f, 0.86f, 0.66f);
				Air.Power = 8.f;
			}
			return Air;
		}
	}

	void Weather(UWorld& World, const FTheme& Theme)
	{
		const FAir Air = AirOf(World.GetName(), Theme.Kind);
		for (TActorIterator<AActor> It(&World); It; ++It)
		{
			if (USkyAtmosphereComponent* Sky = It->FindComponentByClass<USkyAtmosphereComponent>())
			{
				Sky->SetRayleighScattering(Air.Sky);
				Sky->SetRayleighScatteringScale(Air.Depth);
				Sky->SetMieScattering(Air.Dust);
				Sky->SetMieScatteringScale(Air.Dusty);
				Sky->SetMieAbsorption(FLinearColor::White - Air.Dust * 0.9f);
				Sky->SetMieAbsorptionScale(Air.Dusty * 0.35f);
				Sky->SetHeightFogContribution(1.f);
				Sky->SetAerialPespectiveViewDistanceScale(2.5f);
			}
			else if (UDirectionalLightComponent* Sun = It->FindComponentByClass<UDirectionalLightComponent>())
			{
				Sun->SetLightColor(Air.Sun);
				Sun->SetIntensity(Air.Power);
			}
			else if (UExponentialHeightFogComponent* Haze = It->FindComponentByClass<UExponentialHeightFogComponent>())
			{
				Haze->SetFogDensity(Air.Mist);
				Haze->SetFogHeightFalloff(0.1f);
				Haze->SetFogInscatteringColor(Air.MistColour);
				Haze->SetVolumetricFogAlbedo((FLinearColor::White * 0.4f + Air.Dust * 0.55f).ToFColor(true));
				Haze->SetVolumetricFogDistance(9000.f);
				Haze->SetVolumetricFogExtinctionScale(1.2f);
			}
			else if (It->FindComponentByClass<UVolumetricCloudComponent>() && !Air.bClouds)
			{
				// Only marked here: the caller is still walking through the level.
				It->FindComponentByClass<UVolumetricCloudComponent>()->SetVisibility(false);
			}
		}
	}
}
