/* --------------------------------------------------------------------
EXTREME TUXRACER - 2-Player Side-by-Side Character Select Lobby

Console-style dual-controller character select screen for 2P Split-Screen.
---------------------------------------------------------------------*/

#ifndef CHAR_SELECT_H
#define CHAR_SELECT_H

#include "bh.h"
#include "states.h"

class CCharSelect : public State {
	void Enter();
	void Loop(float time_step);
	void Keyb(sf::Keyboard::Key key, bool release, int x, int y);
	void Mouse(int button, int state, int x, int y);
	void Motion(int x, int y);
	void Jaxis(unsigned int joyId, sf::Joystick::Axis axis, float value);
	void Jbutt(unsigned int joyId, unsigned int button, bool pressed);
};

extern CCharSelect CharSelect;

#endif
