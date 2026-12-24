/* --------------------------------------------------------------------
EXTREME TUXRACER - Real-Time 3D Action-Camera Startup Cinema

Live 3D multi-shot action intro featuring Tux & Trixi carving down
the alpine slope, twisting banked camera orbits, soaring directly
over the camera off a jump, and snagging a spinning 3D herring in
slow-motion mid-air before transitioning into the Title Screen.
---------------------------------------------------------------------*/

#ifndef ATTRACT_INTRO_H
#define ATTRACT_INTRO_H

#include "bh.h"
#include "states.h"

class CAttractIntro : public State {
	void Enter();
	void Loop(float time_step);
	void Keyb(sf::Keyboard::Key key, bool release, int x, int y);
	void Mouse(int button, int state, int x, int y);
	void Jaxis(unsigned int joyId, sf::Joystick::Axis axis, float value);
	void Jbutt(unsigned int joyId, unsigned int button, bool pressed);
	void Exit();
public:
};

extern CAttractIntro AttractIntro;

#endif
