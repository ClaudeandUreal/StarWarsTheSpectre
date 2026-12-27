// Star Wars: The Spectre - makes the prototype's combat sounds out of oscillators and noise.

#pragma once

#include "CoreMinimal.h"

/**
 * No recordings and nothing sampled: every sound is computed, so the public repository contains nobody else's audio. The
 * results are placeholders for a sound designer's work; USpectreSoundBank is where finished files take their place.
 */
class FSpectreAudioSynth
{
public:
	static constexpr int32 SampleRate = 44100;
	using FSignal = TArray<float>;

	explicit FSpectreAudioSynth(int32 Seed) : Random(Seed) {}

	FSignal Hum();
	FSignal Ignite();
	FSignal Retract();
	FSignal SaberSwing(bool bHeavy);
	FSignal SaberHit();
	FSignal Clash();
	FSignal Parry();
	FSignal GuardBreak();
	FSignal Swing();
	FSignal Shot();
	FSignal Deflect();
	FSignal BoltImpact();
	FSignal ForcePush();
	FSignal ForcePull();
	FSignal BodyHit();
	FSignal DroidBreak();
	FSignal Exposed();
	FSignal Finisher();
	FSignal Dodge();
	FSignal Danger();

	/** A 16-bit mono WAV file. */
	static TArray<uint8> ToWav(FSignal Signal, bool bLoops);

private:
	static FSignal Silence(float Seconds);
	static void Add(FSignal& To, const FSignal& From, float Gain, float At = 0.f);
	/** A tone whose frequency and loudness follow functions of progress from 0 to 1. Drive above 1 adds overtones. */
	FSignal Tone(float Seconds, TFunctionRef<float(float)> Frequency, TFunctionRef<float(float)> Volume, float Drive = 1.f);
	/** Noise between two moving frequencies. */
	FSignal Noise(float Seconds, TFunctionRef<float(float)> Low, TFunctionRef<float(float)> High, TFunctionRef<float(float)> Volume);
	/** Metal: partials that are no multiples of each other and die away one after the other. */
	FSignal Ring(float Seconds, TConstArrayView<float> Partials, float Decay);
	/** Sparse clicks through a narrow filter: electricity. */
	FSignal Crackle(float Seconds, float Density, TFunctionRef<float(float)> Volume);

	FRandomStream Random;
};
