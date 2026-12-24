/* --------------------------------------------------------------------
EXTREME TUXRACER - Console UI & Countdown Synthesized Audio
---------------------------------------------------------------------*/

#ifdef HAVE_CONFIG_H
#include <etr_config.h>
#endif

#include "ui_sound.h"
#include <cmath>
#include <vector>
#include <algorithm>

CUiSound UiSound;

namespace {

constexpr unsigned int SAMPLE_RATE = 44100;

void SynthChord(sf::SoundBuffer& dst, float durationSec,
                const std::vector<float>& freqs,
                const std::vector<float>& delays,
                float decayRate, float amp = 0.28f) {
	std::size_t numSamples = (std::size_t)(durationSec * SAMPLE_RATE);
	std::vector<sf::Int16> samples(numSamples, 0);

	for (std::size_t i = 0; i < numSamples; i++) {
		float t = (float)i / (float)SAMPLE_RATE;
		float val = 0.f;

		for (std::size_t n = 0; n < freqs.size(); n++) {
			float d = (n < delays.size()) ? delays[n] : 0.f;
			if (t < d) continue;
			float lt = t - d;
			// Smooth fast attack (4ms) + warm exponential decay
			float attack = std::min(1.f, lt / 0.004f);
			float env = attack * std::exp(-lt * decayRate);
			float f = freqs[n];
			// Celesta / crystal bell timbre: fundamental + gentle 2nd & 3rd overtone
			float wave = std::sin(2.f * (float)M_PI * f * lt) * 0.72f
			           + std::sin(2.f * (float)M_PI * f * 2.f * lt) * 0.20f * std::exp(-lt * decayRate * 1.4f)
			           + std::sin(2.f * (float)M_PI * f * 3.f * lt) * 0.08f * std::exp(-lt * decayRate * 2.2f);
			val += wave * env;
		}

		// Gentle end fade-out to avoid clicks
		float tail = std::min(1.f, (durationSec - t) / 0.015f);
		val = clamp(-0.95f, val * amp * tail, 0.95f);
		samples[i] = (sf::Int16)(val * 32000.f);
	}

	dst.loadFromSamples(samples.data(), samples.size(), 1, SAMPLE_RATE);
}

} // anonymous namespace

CUiSound::CUiSound() : nextVoice(0), initialized(false) {}

void CUiSound::Init() {
	if (initialized) return;

	// Soft glassy tick on menu focus change (high C6 sparkle)
	SynthChord(bufMove, 0.09f, { 1046.5f }, { 0.f }, 36.f, 0.22f);

	// Warm festive fifth chime on confirm (G5 -> D6)
	SynthChord(bufConfirm, 0.32f, { 783.99f, 1174.66f }, { 0.f, 0.045f }, 9.5f, 0.26f);

	// Soft descending chime on Back (E5 -> B4)
	SynthChord(bufBack, 0.22f, { 659.25f, 493.88f }, { 0.f, 0.045f }, 13.f, 0.22f);

	// Crisp lock-in sparkle triad on Character Ready (C5 -> E5 -> G5 -> C6)
	SynthChord(bufReady, 0.45f, { 523.25f, 659.25f, 783.99f, 1046.5f }, { 0.f, 0.04f, 0.08f, 0.12f }, 7.0f, 0.22f);

	// Race start 3-2-1 bell tone (G5)
	SynthChord(bufCountLow, 0.32f, { 783.99f, 392.0f }, { 0.f, 0.f }, 9.0f, 0.30f);

	// Race start GO! joyful bright major fanfare chord (C5 + E5 + G5 + C6)
	SynthChord(bufCountGo, 0.65f, { 523.25f, 659.25f, 783.99f, 1046.5f }, { 0.f, 0.015f, 0.03f, 0.045f }, 4.5f, 0.26f);

	// Shimmering crystalline arpeggio for startup logo slam
	SynthChord(bufLogoChime, 0.95f,
	           { 523.25f, 659.25f, 783.99f, 987.77f, 1318.5f, 1567.98f },
	           { 0.f, 0.045f, 0.09f, 0.135f, 0.18f, 0.23f },
	           3.6f, 0.20f);

	initialized = true;
}

void CUiSound::PlayBuffer(const sf::SoundBuffer& buf, float volumeScale) {
	if (!initialized) Init();
	float vol = clamp(0.f, (float)param.sound_volume * 0.65f * volumeScale, 100.f);
	if (vol <= 0.5f) return;
	sf::Sound& s = snd[nextVoice];
	nextVoice = (nextVoice + 1) % 4;
	s.stop();
	s.setBuffer(buf);
	s.setVolume(vol);
	s.play();
}

void CUiSound::PlayMove()      { PlayBuffer(bufMove, 0.75f); }
void CUiSound::PlayConfirm()   { PlayBuffer(bufConfirm, 0.95f); }
void CUiSound::PlayBack()      { PlayBuffer(bufBack, 0.85f); }
void CUiSound::PlayReady()     { PlayBuffer(bufReady, 1.0f); }
void CUiSound::PlayLogoChime() { PlayBuffer(bufLogoChime, 1.05f); }

void CUiSound::PlayCountdown(int number) {
	if (number <= 0) PlayBuffer(bufCountGo, 1.15f);
	else PlayBuffer(bufCountLow, 1.0f);
}
