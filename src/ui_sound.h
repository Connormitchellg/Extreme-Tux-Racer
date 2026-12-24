/* --------------------------------------------------------------------
EXTREME TUXRACER - Console UI & Countdown Synthesized Audio

Generates gentle, crystalline holiday marimba/chime sound effects
procedurally into sf::SoundBuffer memory at startup (zero extra files).
---------------------------------------------------------------------*/

#ifndef UI_SOUND_H
#define UI_SOUND_H

#include "bh.h"
#include <SFML/Audio.hpp>

class CUiSound {
private:
	sf::SoundBuffer bufMove;
	sf::SoundBuffer bufConfirm;
	sf::SoundBuffer bufBack;
	sf::SoundBuffer bufReady;
	sf::SoundBuffer bufCountLow;
	sf::SoundBuffer bufCountGo;
	sf::SoundBuffer bufLogoChime;

	sf::Sound snd[4];
	int nextVoice;
	bool initialized;

	void PlayBuffer(const sf::SoundBuffer& buf, float volumeScale = 1.0f);
public:
	CUiSound();
	void Init();

	void PlayMove();
	void PlayConfirm();
	void PlayBack();
	void PlayReady();
	void PlayCountdown(int number); // 3, 2, 1, or 0 for GO!
	void PlayLogoChime();
};

extern CUiSound UiSound;

#endif
