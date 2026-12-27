// Star Wars: The Spectre - makes the prototype's combat sounds out of oscillators and noise.

#include "SpectreAudioSynth.h"

using FSignal = FSpectreAudioSynth::FSignal;

namespace
{
	constexpr float Rate = FSpectreAudioSynth::SampleRate;

	/** Rises over Attack, falls to nothing at the end. Times are parts of the whole. */
	float Hit(float T, float Attack, float Power)
	{
		return T < Attack ? T / FMath::Max(Attack, 0.0001f) : FMath::Pow(1.f - (T - Attack) / (1.f - Attack), Power);
	}

	/** Loudest at Peak. */
	float Bell(float T, float Peak, float Power = 1.5f)
	{
		const float Side = T < Peak ? T / Peak : (1.f - T) / (1.f - Peak);
		return FMath::Pow(FMath::Clamp(Side, 0.f, 1.f), Power);
	}
}

FSignal FSpectreAudioSynth::Silence(float Seconds)
{
	FSignal Signal;
	Signal.SetNumZeroed(FMath::CeilToInt32(Seconds * Rate));
	return Signal;
}

void FSpectreAudioSynth::Add(FSignal& To, const FSignal& From, float Gain, float At)
{
	const int32 Start = FMath::RoundToInt32(At * Rate);
	if (To.Num() < Start + From.Num()) { To.SetNumZeroed(Start + From.Num()); }
	for (int32 Index = 0; Index < From.Num(); ++Index) { To[Start + Index] += From[Index] * Gain; }
}

FSignal FSpectreAudioSynth::Tone(float Seconds, TFunctionRef<float(float)> Frequency, TFunctionRef<float(float)> Volume, float Drive)
{
	FSignal Signal = Silence(Seconds);
	double Phase = Random.FRand();
	for (int32 Index = 0; Index < Signal.Num(); ++Index)
	{
		const float T = static_cast<float>(Index) / Signal.Num();
		Phase += Frequency(T) / Rate;
		const float Sine = FMath::Sin(static_cast<float>(FMath::Frac(Phase)) * UE_TWO_PI);
		Signal[Index] = (Drive > 1.f ? FMath::Tanh(Sine * Drive) : Sine) * Volume(T);
	}
	return Signal;
}

FSignal FSpectreAudioSynth::Noise(float Seconds, TFunctionRef<float(float)> Low, TFunctionRef<float(float)> High, TFunctionRef<float(float)> Volume)
{
	FSignal Signal = Silence(Seconds);
	// Two one-pole filters on either side.
	float Below[2] = { 0.f, 0.f };
	float Above[2] = { 0.f, 0.f };
	for (int32 Index = 0; Index < Signal.Num(); ++Index)
	{
		const float T = static_cast<float>(Index) / Signal.Num();
		const float HighGain = 1.f - FMath::Exp(-UE_TWO_PI * High(T) / Rate);
		const float LowGain = 1.f - FMath::Exp(-UE_TWO_PI * Low(T) / Rate);
		float Sample = Random.FRandRange(-1.f, 1.f);
		for (float& Memory : Below) { Memory += (Sample - Memory) * HighGain; Sample = Memory; }
		for (float& Memory : Above) { Memory += (Sample - Memory) * LowGain; Sample -= Memory; }
		// Narrow bands carry less energy.
		Signal[Index] = Sample * Volume(T) * FMath::Sqrt(9000.f / FMath::Max(High(T), 60.f)) * 1.6f;
	}
	return Signal;
}

FSignal FSpectreAudioSynth::Ring(float Seconds, TConstArrayView<float> Partials, float Decay)
{
	FSignal Signal = Silence(Seconds);
	for (int32 Index = 0; Index < Partials.Num(); ++Index)
	{
		const float Frequency = Partials[Index] * Random.FRandRange(0.985f, 1.015f);
		const float Fade = Decay * (1.f + Index * 0.55f);
		Add(Signal, Tone(Seconds, [Frequency](float) { return Frequency; }, [Fade](float T) { return FMath::Min(T * 400.f, 1.f) * FMath::Exp(-T * Fade); }), 1.f / (1.f + Index * 0.6f));
	}
	return Signal;
}

FSignal FSpectreAudioSynth::Crackle(float Seconds, float Density, TFunctionRef<float(float)> Volume)
{
	FSignal Signal = Silence(Seconds);
	float Charge = 0.f;
	float Colour = 0.f;
	for (int32 Index = 0; Index < Signal.Num(); ++Index)
	{
		const float T = static_cast<float>(Index) / Signal.Num();
		if (Random.FRand() < Density / Rate) { Charge = Random.FRandRange(0.4f, 1.f); }
		Charge *= 0.993f;
		const float Sample = Random.FRandRange(-1.f, 1.f) * Charge;
		Colour += (Sample - Colour) * 0.35f;
		Signal[Index] = (Sample - Colour) * Volume(T) * 1.4f;
	}
	return Signal;
}

// --- The lightsaber ---

FSignal FSpectreAudioSynth::Hum()
{
	// Everything completes whole cycles in two seconds, so the loop has no seam.
	constexpr float Seconds = 2.f;
	FSignal Signal = Silence(Seconds);
	const TPair<float, float> Partials[] = { { 94.f, 1.f }, { 95.5f, 0.7f }, { 188.f, 0.42f }, { 190.5f, 0.3f }, { 283.5f, 0.2f }, { 378.f, 0.1f }, { 47.f, 0.35f } };
	for (int32 Index = 0; Index < Signal.Num(); ++Index)
	{
		const float Time = Index / Rate;
		float Sample = 0.f;
		for (const TPair<float, float>& Partial : Partials) { Sample += FMath::Sin(UE_TWO_PI * Partial.Key * Time + Partial.Key) * Partial.Value; }
		const float Tremble = 1.f + 0.1f * FMath::Sin(UE_TWO_PI * 3.f * Time) + 0.06f * FMath::Sin(UE_TWO_PI * 7.5f * Time);
		Signal[Index] = FMath::Tanh(Sample * Tremble * 0.85f) * 0.6f;
	}
	return Signal;
}

FSignal FSpectreAudioSynth::Ignite()
{
	FSignal Signal = Noise(0.6f, [](float T) { return 300.f + 900.f * T; }, [](float T) { return 2500.f + 5000.f * T; }, [](float T) { return Hit(T, 0.04f, 3.f) * 0.8f; });
	Add(Signal, Tone(0.6f, [](float T) { return FMath::Lerp(52.f, 96.f, FMath::Min(T * 3.f, 1.f)); }, [](float T) { return FMath::Min(T * 9.f, 1.f) * (1.f - T * T); }, 2.6f), 0.55f);
	Add(Signal, Tone(0.35f, [](float T) { return FMath::Lerp(240.f, 1150.f, T * T); }, [](float T) { return Bell(T, 0.35f); }, 1.8f), 0.2f);
	return Signal;
}

FSignal FSpectreAudioSynth::Retract()
{
	FSignal Signal = Noise(0.5f, [](float T) { return 900.f - 600.f * T; }, [](float T) { return FMath::Lerp(6000.f, 900.f, T); }, [](float T) { return Bell(T, 0.3f, 1.2f) * 0.5f; });
	Add(Signal, Tone(0.5f, [](float T) { return FMath::Lerp(105.f, 38.f, T); }, [](float T) { return Hit(T, 0.03f, 1.3f); }, 2.6f), 0.55f);
	return Signal;
}

FSignal FSpectreAudioSynth::SaberSwing(bool bHeavy)
{
	const float Seconds = bHeavy ? 0.58f : 0.4f;
	const float Base = (bHeavy ? 82.f : 104.f) * Random.FRandRange(0.94f, 1.06f);
	// The pitch rises as the blade comes past and falls behind it.
	auto Pass = [Base](float T) { return Base * (1.f + 1.05f * Bell(T, 0.42f, 1.f)); };
	FSignal Signal = Tone(Seconds, Pass, [](float T) { return Bell(T, 0.42f); }, 2.8f);
	Add(Signal, Tone(Seconds, [&Pass](float T) { return Pass(T) * 2.02f; }, [](float T) { return Bell(T, 0.45f, 2.f); }, 1.6f), 0.4f);
	Add(Signal, Noise(Seconds, [](float) { return 180.f; }, [](float T) { return 500.f + 1700.f * Bell(T, 0.42f); }, [](float T) { return Bell(T, 0.42f, 2.f); }), 0.5f);
	return Signal;
}

FSignal FSpectreAudioSynth::SaberHit()
{
	FSignal Signal = Noise(0.42f, [](float) { return 900.f; }, [](float T) { return FMath::Lerp(9000.f, 2500.f, T); }, [](float T) { return Hit(T, 0.01f, 2.6f); });
	Add(Signal, Crackle(0.42f, 260.f, [](float T) { return Hit(T, 0.02f, 1.2f); }), 0.9f);
	Add(Signal, Tone(0.16f, [](float T) { return FMath::Lerp(190.f, 60.f, T); }, [](float T) { return Hit(T, 0.02f, 2.f); }, 2.f), 0.8f);
	return Signal;
}

FSignal FSpectreAudioSynth::Clash()
{
	FSignal Signal = Noise(0.45f, [](float) { return 500.f; }, [](float T) { return FMath::Lerp(9000.f, 1800.f, T); }, [](float T) { return Hit(T, 0.005f, 4.f); });
	Add(Signal, Tone(0.45f, [](float T) { return 122.f + 60.f * FMath::Exp(-T * 9.f); }, [](float T) { return Hit(T, 0.01f, 2.f); }, 4.f), 0.6f);
	Add(Signal, Ring(0.45f, { 1130.f, 1870.f, 2790.f, 4130.f }, 9.f), 0.32f);
	Add(Signal, Crackle(0.4f, 180.f, [](float T) { return Hit(T, 0.02f, 1.5f); }), 0.6f);
	return Signal;
}

FSignal FSpectreAudioSynth::Parry()
{
	FSignal Signal = Clash();
	Add(Signal, Ring(0.85f, { 1420.f, 2130.f, 3370.f, 4490.f, 5980.f }, 4.6f), 0.75f);
	Add(Signal, Noise(0.12f, [](float) { return 2500.f; }, [](float) { return 12000.f; }, [](float T) { return Hit(T, 0.01f, 3.f); }), 0.9f);
	return Signal;
}

FSignal FSpectreAudioSynth::GuardBreak()
{
	FSignal Signal = Clash();
	Add(Signal, Tone(0.75f, [](float T) { return FMath::Lerp(130.f, 34.f, FMath::Sqrt(T)); }, [](float T) { return Hit(T, 0.01f, 1.8f); }, 2.4f), 1.1f);
	Add(Signal, Crackle(0.7f, 90.f, [](float T) { return Hit(T, 0.02f, 1.2f); }), 0.8f);
	Add(Signal, Tone(0.5f, [](float T) { return FMath::Lerp(720.f, 210.f, T); }, [](float T) { return Hit(T, 0.05f, 2.f); }, 3.f), 0.25f);
	return Signal;
}

// --- Other weapons ---

FSignal FSpectreAudioSynth::Swing()
{
	const float Pitch = Random.FRandRange(0.85f, 1.15f);
	FSignal Signal = Noise(0.32f, [](float) { return 350.f; }, [Pitch](float T) { return Pitch * (700.f + 2600.f * Bell(T, 0.5f)); }, [](float T) { return Bell(T, 0.5f, 2.f); });
	Add(Signal, Tone(0.32f, [Pitch](float T) { return Pitch * 610.f * (1.f + 0.3f * Bell(T, 0.5f)); }, [](float T) { return Bell(T, 0.5f, 3.f); }), 0.07f);
	return Signal;
}

FSignal FSpectreAudioSynth::Shot()
{
	const float Pitch = Random.FRandRange(0.94f, 1.06f);
	FSignal Signal = Tone(0.26f, [Pitch](float T) { return Pitch * (170.f + 1750.f * FMath::Exp(-T * 6.5f)); }, [](float T) { return Hit(T, 0.01f, 2.2f); }, 2.4f);
	Add(Signal, Tone(0.26f, [Pitch](float T) { return Pitch * (90.f + 830.f * FMath::Exp(-T * 5.f)); }, [](float T) { return Hit(T, 0.01f, 2.6f); }, 3.f), 0.6f);
	Add(Signal, Noise(0.09f, [](float) { return 900.f; }, [](float) { return 8000.f; }, [](float T) { return Hit(T, 0.02f, 3.f); }), 0.7f);
	return Signal;
}

FSignal FSpectreAudioSynth::Deflect()
{
	FSignal Signal = Clash();
	Add(Signal, Tone(0.3f, [](float T) { return 420.f + 1900.f * FMath::Exp(-T * 5.f); }, [](float T) { return Hit(T, 0.02f, 2.f); }, 1.8f), 0.5f);
	return Signal;
}

FSignal FSpectreAudioSynth::BoltImpact()
{
	FSignal Signal = Noise(0.24f, [](float) { return 250.f; }, [](float T) { return FMath::Lerp(7000.f, 900.f, T); }, [](float T) { return Hit(T, 0.01f, 3.f); });
	Add(Signal, Tone(0.16f, [](float T) { return FMath::Lerp(210.f, 70.f, T); }, [](float T) { return Hit(T, 0.01f, 2.f); }), 0.7f);
	Add(Signal, Crackle(0.24f, 150.f, [](float T) { return 1.f - T; }), 0.4f);
	return Signal;
}

// --- The Force ---

FSignal FSpectreAudioSynth::ForcePush()
{
	FSignal Signal = Noise(0.85f, [](float) { return 45.f; }, [](float T) { return 90.f + 1100.f * Bell(T, 0.18f, 1.f); }, [](float T) { return Hit(T, 0.1f, 1.8f); });
	Add(Signal, Tone(0.85f, [](float T) { return FMath::Lerp(92.f, 31.f, T); }, [](float T) { return Hit(T, 0.04f, 1.6f); }, 1.6f), 1.1f);
	return Signal;
}

FSignal FSpectreAudioSynth::ForcePull()
{
	FSignal Signal = Noise(0.7f, [](float) { return 60.f; }, [](float T) { return 120.f + 1300.f * T * T; }, [](float T) { return Bell(T, 0.78f, 1.6f); });
	Add(Signal, Tone(0.7f, [](float T) { return FMath::Lerp(34.f, 96.f, T); }, [](float T) { return Bell(T, 0.75f, 1.2f); }, 1.6f), 0.95f);
	return Signal;
}

// --- Bodies ---

FSignal FSpectreAudioSynth::BodyHit()
{
	FSignal Signal = Ring(0.32f, { 176.f, 431.f, 912.f, 1490.f }, 10.f);
	Add(Signal, Noise(0.1f, [](float) { return 200.f; }, [](float) { return 4200.f; }, [](float T) { return Hit(T, 0.01f, 3.f); }), 0.9f);
	return Signal;
}

FSignal FSpectreAudioSynth::DroidBreak()
{
	FSignal Signal = GuardBreak();
	float At = 0.05f;
	for (int32 Piece = 0; Piece < 7; ++Piece)
	{
		const float Size = Random.FRandRange(0.6f, 2.f);
		Add(Signal, Ring(0.3f, { 240.f * Size, 570.f * Size, 1220.f * Size }, 12.f), Random.FRandRange(0.25f, 0.6f), At);
		At += Random.FRandRange(0.06f, 0.2f);
	}
	Add(Signal, Tone(0.7f, [](float T) { return FMath::Lerp(880.f, 120.f, T) * (1.f + 0.12f * FMath::Sin(T * 90.f)); }, [](float T) { return Bell(T, 0.2f); }, 3.f), 0.2f);
	return Signal;
}

FSignal FSpectreAudioSynth::Exposed()
{
	FSignal Signal = Tone(0.2f, [](float) { return 660.f; }, [](float T) { return Hit(T, 0.05f, 1.f); }, 1.5f);
	Add(Signal, Tone(0.36f, [](float) { return 440.f; }, [](float T) { return Hit(T, 0.04f, 1.2f); }, 1.5f), 1.f, 0.13f);
	return Signal;
}

FSignal FSpectreAudioSynth::Finisher()
{
	FSignal Signal = SaberHit();
	Add(Signal, GuardBreak(), 0.8f);
	Add(Signal, Tone(1.1f, [](float T) { return FMath::Lerp(70.f, 28.f, T); }, [](float T) { return Hit(T, 0.02f, 1.6f); }, 2.f), 1.f);
	return Signal;
}

FSignal FSpectreAudioSynth::Dodge()
{
	return Noise(0.28f, [](float) { return 160.f; }, [](float T) { return 500.f + 1200.f * Bell(T, 0.4f); }, [](float T) { return Bell(T, 0.4f, 1.6f); });
}

FSignal FSpectreAudioSynth::Danger()
{
	FSignal Signal = Tone(0.4f, [](float T) { return FMath::Lerp(300.f, 620.f, T); }, [](float T) { return Bell(T, 0.75f, 1.f); }, 2.6f);
	Add(Signal, Tone(0.4f, [](float T) { return FMath::Lerp(317.f, 655.f, T); }, [](float T) { return Bell(T, 0.75f, 1.f); }, 2.6f), 0.7f);
	return Signal;
}

// --- File ---

TArray<uint8> FSpectreAudioSynth::ToWav(FSignal Signal, bool bLoops)
{
	float Peak = 0.01f;
	for (const float Sample : Signal) { Peak = FMath::Max(Peak, FMath::Abs(Sample)); }
	const int32 Fade = bLoops ? 0 : FMath::Min(Signal.Num() / 4, 220);

	TArray<int16> Samples;
	Samples.SetNumUninitialized(Signal.Num());
	for (int32 Index = 0; Index < Signal.Num(); ++Index)
	{
		// No clicks at either end.
		const float Edge = Fade > 0 ? FMath::Min3(1.f, static_cast<float>(Index) / 40.f, static_cast<float>(Signal.Num() - 1 - Index) / Fade) : 1.f;
		Samples[Index] = static_cast<int16>(FMath::Clamp(Signal[Index] / Peak * 0.82f * Edge, -1.f, 1.f) * 32767.f);
	}

	const uint32 DataSize = Samples.Num() * sizeof(int16);
	TArray<uint8> File;
	auto Write = [&File](const void* Data, int32 Size) { File.Append(static_cast<const uint8*>(Data), Size); };
	auto Write32 = [&Write](uint32 Value) { Write(&Value, 4); };
	auto Write16 = [&Write](uint16 Value) { Write(&Value, 2); };
	Write("RIFF", 4);
	Write32(36 + DataSize);
	Write("WAVEfmt ", 8);
	Write32(16);
	Write16(1);
	Write16(1);
	Write32(SampleRate);
	Write32(SampleRate * 2);
	Write16(2);
	Write16(16);
	Write("data", 4);
	Write32(DataSize);
	Write(Samples.GetData(), DataSize);
	return File;
}
