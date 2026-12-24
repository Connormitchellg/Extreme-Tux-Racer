/* --------------------------------------------------------------------
EXTREME TUXRACER

Copyright (C) 1999-2001 Jasmin F. Patry (Tuxracer)
Copyright (C) 2010 Extreme Tux Racer Team

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation; either version 2
of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
---------------------------------------------------------------------*/

#ifdef HAVE_CONFIG_H
#include <etr_config.h>
#endif

#include "racing.h"
#include "audio.h"
#include "ui_sound.h"
#include "shaders.h"
#include "course_render.h"
#include "ogl.h"
#include "view.h"
#include "env.h"
#include "track_marks.h"
#include "hud.h"
#include "course.h"
#include "particles.h"
#include "textures.h"
#include "game_ctrl.h"
#include "game_over.h"
#include "paused.h"
#include "reset.h"
#include "winsys.h"
#include "physics.h"
#include "tux.h"
#include <algorithm>
#include <cmath>

#define MAX_JUMP_AMT 1.0
#define ROLL_DECAY 0.2
#define JUMP_MAX_START_HEIGHT 0.30
#define SPLIT_FINISH_COUNTDOWN 15.0f

CRacing Racing;

struct PlayerInputState {
	// Keyboard state (event-driven)
	bool right_turn;
	bool left_turn;
	bool key_paddling;
	bool key_charging;
	bool key_braking;
	bool key_trick;

	// Gamepad state (polled live every frame so inputs never drop or stick!)
	bool stick_turn;
	float stick_turnfact;
	bool dpad_left;
	bool dpad_right;
	bool joy_paddling;
	bool joy_braking;
	bool joy_charging;
	bool joy_trick;

	// Edge-detection for one-shot gamepad buttons
	bool prev_reset_btn;
	bool prev_pause_btn;
	bool prev_cam_btn;

	double charge_start_time;
	float reset_blink_timer;

	void Reset() {
		right_turn = false;
		left_turn = false;
		key_paddling = false;
		key_charging = false;
		key_braking = false;
		key_trick = false;

		stick_turn = false;
		stick_turnfact = 0.f;
		dpad_left = false;
		dpad_right = false;
		joy_paddling = false;
		joy_braking = false;
		joy_charging = false;
		joy_trick = false;

		prev_reset_btn = true; // ignore if held on state entry
		prev_pause_btn = true;
		prev_cam_btn = true;

		charge_start_time = 0.0;
		reset_blink_timer = 0.f;
	}
};

static PlayerInputState pinput[2];

static bool sky = true;
static bool fog = true;
static bool terr = true;
static bool trees = true;

static int newsound = -1;
static int lastsound = -1;
static float finish_countdown = -1.f;
static float both_finish_timer = 0.f;
static int prev_leader = -1;

static CControl* GetPlayerCtrl(int p) {
	if (p == 1 && g_game.splitscreen && g_game.player2 != nullptr)
		return g_game.player2->ctrl;
	return g_game.player->ctrl;
}

static void ResetSplitPlayer(int p) {
	CControl *ctrl = GetPlayerCtrl(p);
	if (!ctrl || ctrl->finished) return;

	int best_loc = -1;
	for (std::size_t i = 0; i < Course.NocollArr.size(); i++) {
		if (Course.NocollArr[i].type.reset_point && Course.NocollArr[i].pt.z > ctrl->cpos.z) {
			if (best_loc == -1 || Course.NocollArr[i].pt.z < Course.NocollArr[best_loc].pt.z) {
				best_loc = (int)i;
			}
		}
	}

	if (best_loc == -1 || Course.NocollArr[best_loc].pt.z <= ctrl->cpos.z) {
		ctrl->cpos.x = Course.GetDimensions().x / 2.0 + (p == 0 ? -1.4 : 1.4);
		ctrl->cpos.z = std::min(ctrl->cpos.z + 10.0, -1.0);
	} else {
		ctrl->cpos.x = Course.NocollArr[best_loc].pt.x + (p == 0 ? -1.2 : 1.2);
		ctrl->cpos.z = Course.NocollArr[best_loc].pt.z;
	}

	ctrl->view_init = false;
	ctrl->Init();
	break_track_marks(p);
	pinput[p].reset_blink_timer = 0.8f;
}

static void CycleCamera(int p) {
	CControl *ctrl = GetPlayerCtrl(p);
	if (!ctrl) return;
	TViewMode next = (TViewMode)((ctrl->viewmode + 1) % NUM_VIEW_MODES);
	set_view_mode(ctrl, next);
	if (p == 0) param.view_mode = next;
}

// Poll live Xbox controller axes & buttons every frame (100% reliable, zero dropped events)
static void PollGamepadForPlayer(int p) {
	PlayerInputState& inp = pinput[p];
	int jid = Winsys.GetJoystickForPlayer(p);
	if (jid < 0 || !sf::Joystick::isConnected((unsigned int)jid)) {
		inp.stick_turn = false;
		inp.stick_turnfact = 0.f;
		inp.dpad_left = false;
		inp.dpad_right = false;
		inp.joy_paddling = false;
		inp.joy_braking = false;
		inp.joy_charging = false;
		inp.joy_trick = false;
		return;
	}

	unsigned int id = (unsigned int)jid;

	// 1. Analog Left Stick X (with clean 16% deadzone rescaled to 0..1)
	float sx = sf::Joystick::hasAxis(id, sf::Joystick::X)
	           ? (sf::Joystick::getAxisPosition(id, sf::Joystick::X) / 100.f) : 0.f;
	const float dead = 0.16f;
	if (std::fabs(sx) > dead) {
		float sign = (sx < 0.f) ? -1.f : 1.f;
		inp.stick_turn = true;
		inp.stick_turnfact = sign * clamp(0.f, (std::fabs(sx) - dead) / (1.f - dead), 1.f);
	} else {
		inp.stick_turn = false;
		inp.stick_turnfact = 0.f;
	}

	// 2. D-Pad X
	float px = sf::Joystick::hasAxis(id, sf::Joystick::PovX)
	           ? (sf::Joystick::getAxisPosition(id, sf::Joystick::PovX) / 100.f) : 0.f;
	inp.dpad_left  = (px < -0.5f);
	inp.dpad_right = (px > 0.5f);

	// 3. Left Stick Y + Triggers + Face/Shoulder Buttons
	float sy = sf::Joystick::hasAxis(id, sf::Joystick::Y)
	           ? (sf::Joystick::getAxisPosition(id, sf::Joystick::Y) / 100.f) : 0.f;

	bool trig_pad = false;
	bool trig_brk = false;
#ifdef _WIN32
	if (sf::Joystick::hasAxis(id, sf::Joystick::Z)) {
		float z = sf::Joystick::getAxisPosition(id, sf::Joystick::Z) / 100.f;
		trig_pad = (z < -0.30f); // Windows Xbox RT
		trig_brk = (z > 0.30f);  // Windows Xbox LT
	}
#else
	if (sf::Joystick::hasAxis(id, sf::Joystick::R)) {
		float r = sf::Joystick::getAxisPosition(id, sf::Joystick::R) / 100.f;
		trig_pad = (r > 0.30f);  // Linux/SteamOS Xbox RT
	}
	if (sf::Joystick::hasAxis(id, sf::Joystick::Z)) {
		float z = sf::Joystick::getAxisPosition(id, sf::Joystick::Z) / 100.f;
		trig_brk = (z > 0.30f);  // Linux/SteamOS Xbox LT
	}
#endif

	bool btnA  = sf::Joystick::isButtonPressed(id, 0);
	bool btnB  = sf::Joystick::isButtonPressed(id, 1);
	bool btnX  = sf::Joystick::isButtonPressed(id, 2);
	bool btnY  = sf::Joystick::isButtonPressed(id, 3);
	bool btnLB = sf::Joystick::isButtonPressed(id, 4);
	bool btnRB = sf::Joystick::isButtonPressed(id, 5);
	bool btnBack  = sf::Joystick::isButtonPressed(id, 6);
	bool btnStart = sf::Joystick::isButtonPressed(id, 7);
	bool btnCam   = sf::Joystick::isButtonPressed(id, 8) || sf::Joystick::isButtonPressed(id, 9);

	inp.joy_paddling = btnA || (sy < -0.35f) || trig_pad;
	inp.joy_braking  = btnB || (sy > 0.35f)  || trig_brk;
	inp.joy_charging = btnX || btnRB;
	inp.joy_trick    = btnY || btnLB;

	if (btnBack && !inp.prev_reset_btn) {
		if (g_game.splitscreen) ResetSplitPlayer(p);
		else State::manager.RequestEnterState(Reset);
	}
	inp.prev_reset_btn = btnBack;

	if (btnStart && !inp.prev_pause_btn) {
		State::manager.RequestEnterState(Paused);
	}
	inp.prev_pause_btn = btnStart;

	if (btnCam && !inp.prev_cam_btn) {
		CycleCamera(p);
	}
	inp.prev_cam_btn = btnCam;
}

void CRacing::Keyb(sf::Keyboard::Key key, bool release, int x, int y) {
	if (g_game.splitscreen) {
		switch (key) {
			// Player 1
			case sf::Keyboard::W: pinput[0].key_paddling = !release; return;
			case sf::Keyboard::S: pinput[0].key_braking = !release; return;
			case sf::Keyboard::A: pinput[0].left_turn = !release; return;
			case sf::Keyboard::D: pinput[0].right_turn = !release; return;
			case sf::Keyboard::Space: pinput[0].key_charging = !release; return;
			case sf::Keyboard::T:
			case sf::Keyboard::LShift: pinput[0].key_trick = !release; return;
			case sf::Keyboard::R:
				if (!release) ResetSplitPlayer(0);
				return;

			// Player 2
			case sf::Keyboard::Up: pinput[1].key_paddling = !release; return;
			case sf::Keyboard::Down: pinput[1].key_braking = !release; return;
			case sf::Keyboard::Left: pinput[1].left_turn = !release; return;
			case sf::Keyboard::Right: pinput[1].right_turn = !release; return;
			case sf::Keyboard::RControl:
			case sf::Keyboard::Return: pinput[1].key_charging = !release; return;
			case sf::Keyboard::RShift: pinput[1].key_trick = !release; return;
			case sf::Keyboard::BackSpace:
				if (!release) ResetSplitPlayer(1);
				return;

			// P2 camera views
			case sf::Keyboard::Num7:
				if (!release) set_view_mode(GetPlayerCtrl(1), ABOVE);
				return;
			case sf::Keyboard::Num8:
				if (!release) set_view_mode(GetPlayerCtrl(1), FOLLOW);
				return;
			case sf::Keyboard::Num9:
				if (!release) set_view_mode(GetPlayerCtrl(1), BEHIND);
				return;
			default:
				break;
		}
	} else {
		switch (key) {
			case sf::Keyboard::Up:
			case sf::Keyboard::W:
				pinput[0].key_paddling = !release;
				return;
			case sf::Keyboard::Down:
			case sf::Keyboard::S:
				pinput[0].key_braking = !release;
				return;
			case sf::Keyboard::Left:
			case sf::Keyboard::A:
				pinput[0].left_turn = !release;
				return;
			case sf::Keyboard::Right:
			case sf::Keyboard::D:
				pinput[0].right_turn = !release;
				return;
			case sf::Keyboard::Space:
				pinput[0].key_charging = !release;
				return;
			case sf::Keyboard::T:
				pinput[0].key_trick = !release;
				return;
			case sf::Keyboard::R:
				if (!release) State::manager.RequestEnterState(Reset);
				return;
			default:
				break;
		}
	}

	switch (key) {
		case sf::Keyboard::Escape:
			if (!release) {
				g_game.raceaborted = true;
				g_game.race_result = -1;
				State::manager.RequestEnterState(GameOver);
			}
			break;
		case sf::Keyboard::P:
			if (!release) State::manager.RequestEnterState(Paused);
			break;
		case sf::Keyboard::C:
			if (!release) Winsys.TakeScreenshot();
			break;

		case sf::Keyboard::Num1:
			if (!release) {
				set_view_mode(g_game.player->ctrl, ABOVE);
				param.view_mode = ABOVE;
			}
			break;
		case sf::Keyboard::Num2:
			if (!release) {
				set_view_mode(g_game.player->ctrl, FOLLOW);
				param.view_mode = FOLLOW;
			}
			break;
		case sf::Keyboard::Num3:
			if (!release) {
				set_view_mode(g_game.player->ctrl, BEHIND);
				param.view_mode = BEHIND;
			}
			break;

		case sf::Keyboard::H:
			if (!release) param.show_hud = !param.show_hud;
			break;
		case sf::Keyboard::F:
			if (!release) param.display_fps = !param.display_fps;
			break;
		case sf::Keyboard::F5:
			if (!release) sky = !sky;
			break;
		case sf::Keyboard::F6:
			if (!release) fog = !fog;
			break;
		case sf::Keyboard::F7:
			if (!release) terr = !terr;
			break;
		case sf::Keyboard::F8:
			if (!release) trees = !trees;
			break;
		default:
			break;
	}
}

void CRacing::Jaxis(unsigned int joyId, sf::Joystick::Axis axis, float value) {
	// Live polling in Loop() handles all racing joystick inputs reliably.
	(void)joyId; (void)axis; (void)value;
}

void CRacing::Jbutt(unsigned int joyId, unsigned int button, bool pressed) {
	// Live polling in Loop() handles all racing joystick buttons reliably.
	(void)joyId; (void)button; (void)pressed;
}

static void CalcJumpEnergy(CControl *ctrl, PlayerInputState& inp) {
	if (ctrl->jump_charging) {
		ctrl->jump_amt = std::min(MAX_JUMP_AMT, g_game.time - inp.charge_start_time);
	} else if (ctrl->jumping) {
		ctrl->jump_amt *= (1.0 - (g_game.time - ctrl->jump_start_time) /
		                   JUMP_FORCE_DURATION);
	} else {
		ctrl->jump_amt = 0;
	}
}

static int CalcSoundVol(float fact) {
	return std::min(param.sound_volume * fact, 100.f);
}

static void SetSoundVolumes() {
	Sound.SetVolume("pickup1",    CalcSoundVol(1.0f));
	Sound.SetVolume("pickup2",    CalcSoundVol(0.8f));
	Sound.SetVolume("pickup3",    CalcSoundVol(0.8f));
	Sound.SetVolume("snow_sound", CalcSoundVol(1.5f));
	Sound.SetVolume("ice_sound",  CalcSoundVol(0.6f));
	Sound.SetVolume("rock_sound", CalcSoundVol(1.1f));
}

// ---------------------------- init ----------------------------------
static void InitPlayerRacing(CControl *ctrl, PlayerInputState& inp, bool from_pause) {
	if (param.view_mode < 0 || param.view_mode >= NUM_VIEW_MODES) {
		param.view_mode = ABOVE;
	}
	if (!from_pause) {
		set_view_mode(ctrl, param.view_mode);
		ctrl->Init();
	}

	ctrl->turn_fact = 0.0;
	ctrl->turn_animation = 0.0;
	ctrl->is_braking = false;
	ctrl->is_paddling = false;
	ctrl->jumping = false;
	ctrl->jump_charging = false;

	inp.Reset();
}

void CRacing::Enter() {
	Winsys.RefreshJoysticks();

	bool from_pause = (State::manager.PreviousState() == &Paused);
	CControl *ctrl1 = g_game.player->ctrl;
	ctrl1->player_idx = 0;
	ctrl1->shape = g_game.character->shape;
	InitPlayerRacing(ctrl1, pinput[0], from_pause);

	if (g_game.splitscreen && g_game.player2 != nullptr && g_game.player2->ctrl != nullptr) {
		CControl *ctrl2 = g_game.player2->ctrl;
		ctrl2->player_idx = 1;
		ctrl2->shape = g_game.character2->shape2;
		InitPlayerRacing(ctrl2, pinput[1], from_pause);
	}

	lastsound = -1;
	newsound = -1;
	if (!from_pause) {
		finish_countdown = -1.f;
		both_finish_timer = 0.f;
		prev_leader = -1;
		ctrl1->cvel *= 1.35;
		ctrl1->TriggerCallout("GO!", sf::Color(74, 222, 128), 1.15f);
		if (g_game.splitscreen && g_game.player2 != nullptr && g_game.player2->ctrl != nullptr) {
			g_game.player2->ctrl->cvel *= 1.35;
			g_game.player2->ctrl->TriggerCallout("GO!", sf::Color(74, 222, 128), 1.15f);
		}
	}

	g_game.raceaborted = false;

	SetSoundVolumes();
	Music.PlayTheme(g_game.theme_id, MUS_RACING);

	if (!from_pause) g_game.finish = false;

	Winsys.KeyRepeat(false);
}

// -------------------- sound -----------------------------------------

static void PlayTerrainSound(CControl *ctrl, bool airborne) {
	if (airborne == false) {
		int terridx = Course.GetTerrainIdx(ctrl->cpos.x, ctrl->cpos.z, 0.5);
		if (terridx >= 0)
			newsound = (int)Course.TerrList[terridx].sound;
		else
			newsound = -1;
	} else
		newsound = -1;

	if ((newsound != lastsound) && (lastsound >= 0))
		Sound.Halt(lastsound);
	if (newsound >= 0)
		Sound.Play(newsound, true);

	lastsound = newsound;
}

// ----------------------- controls -----------------------------------
static void CalcSteeringControls(CControl *ctrl, PlayerInputState& inp, float time_step) {
	bool lturn = inp.left_turn || inp.dpad_left;
	bool rturn = inp.right_turn || inp.dpad_right;

	if (inp.stick_turn) {
		ctrl->turn_fact = inp.stick_turnfact;
		ctrl->turn_animation += ctrl->turn_fact * 2 * time_step;
		ctrl->turn_animation = clamp(-1.0, ctrl->turn_animation, 1.0);
	} else if (lturn ^ rturn) {
		if (lturn) ctrl->turn_fact = -1.0;
		else ctrl->turn_fact = 1.0;
		ctrl->turn_animation += ctrl->turn_fact * 2 * time_step;
		ctrl->turn_animation = clamp(-1.0, ctrl->turn_animation, 1.0);
	} else {
		ctrl->turn_fact = 0.0;
		if (time_step < ROLL_DECAY) {
			ctrl->turn_animation *= 1.0 - time_step / ROLL_DECAY;
		} else {
			ctrl->turn_animation = 0.0;
		}
	}

	bool paddling = inp.key_paddling || inp.joy_paddling;
	if (paddling && ctrl->is_paddling == false) {
		ctrl->is_paddling = true;
		ctrl->paddle_time = g_game.time;
	}

	bool braking = inp.key_braking || inp.joy_braking;
	ctrl->is_braking = braking;

	bool charge = inp.key_charging || inp.joy_charging;
	bool invcharge = !charge;
	CalcJumpEnergy(ctrl, inp);
	if (charge && !ctrl->jump_charging && !ctrl->jumping) {
		ctrl->jump_charging = true;
		inp.charge_start_time = g_game.time;
	}
	if (invcharge && ctrl->jump_charging) {
		ctrl->jump_charging = false;
		ctrl->begin_jump = true;
	}
}

static void CalcFinishControls(CControl *ctrl, float timestep, bool airborne) {
	double speed = ctrl->cvel.Length();
	double dir_angle = RADIANS_TO_ANGLES(std::atan(ctrl->cvel.x / ctrl->cvel.z));

	if (std::fabs(dir_angle) > 5 && speed > 5) {
		ctrl->turn_fact = dir_angle / 20;
		if (ctrl->turn_fact < -1) ctrl->turn_fact = -1;
		if (ctrl->turn_fact > 1) ctrl->turn_fact = 1;
		ctrl->turn_animation += ctrl->turn_fact * 2 * timestep;
	} else {
		ctrl->turn_fact = 0;
		if (timestep < ROLL_DECAY) {
			ctrl->turn_animation *= 1.0 - timestep / ROLL_DECAY;
		} else ctrl->turn_animation = 0.0;
	}
}

// ----------------------- trick --------------------------------------

static void CalcTrickControls(CControl *ctrl, PlayerInputState& inp, float time_step, bool airborne) {
	bool lturn = inp.left_turn || inp.dpad_left || (inp.stick_turn && inp.stick_turnfact < -0.4f);
	bool rturn = inp.right_turn || inp.dpad_right || (inp.stick_turn && inp.stick_turnfact > 0.4f);
	bool pad = inp.key_paddling || inp.joy_paddling;
	bool trick = inp.key_trick || inp.joy_trick;

	if (airborne && trick) {
		if (lturn) ctrl->roll_left = true;
		if (rturn) ctrl->roll_right = true;
		if (pad) ctrl->front_flip = true;
		if (ctrl->is_braking) ctrl->back_flip = true;
	}

	if (ctrl->roll_left || ctrl->roll_right) {
		ctrl->roll_factor += (ctrl->roll_left ? -1 : 1) * 0.15 * time_step / 0.05;
		if (ctrl->roll_factor  > 1 || ctrl->roll_factor < -1) {
			ctrl->roll_factor = 0;
			ctrl->roll_left = ctrl->roll_right = false;
			ctrl->TriggerCallout("NICE TRICK!", sf::Color(56, 189, 248), 1.35f);
		}
	}
	if (ctrl->front_flip || ctrl->back_flip) {
		ctrl->flip_factor += (ctrl->back_flip ? -1 : 1) * 0.15 * time_step / 0.05;
		if (ctrl->flip_factor > 1 || ctrl->flip_factor < -1) {
			ctrl->flip_factor = 0;
			ctrl->front_flip = ctrl->back_flip = false;
			ctrl->TriggerCallout("NICE TRICK!", sf::Color(251, 191, 36), 1.35f);
		}
	}
}

static void DrawPlayerModel(CControl *ctrl, const PlayerInputState& inp) {
	if (inp.reset_blink_timer > 0.f) {
		if (((int)(inp.reset_blink_timer * 14.f)) % 2 == 0) return;
	}
	ctrl->GetShape()->Draw();
}

static void UpdateDynamicFovAndCallouts(CControl *ctrl, float time_step) {
	if (!ctrl) return;
	double speed_kmh = ctrl->cvel.Length() * 3.6;
	float speed_t = (float)clamp(0.0, (speed_kmh - 40.0) / 90.0, 1.0);
	float target_fov = (float)param.fov + 15.0f * speed_t;
	float alpha = clamp(0.f, time_step * 5.0f, 1.f);
	ctrl->current_fov += (target_fov - ctrl->current_fov) * alpha;

	if (ctrl->callout_timer > 0.f) {
		ctrl->callout_timer = std::max(0.f, ctrl->callout_timer - time_step);
	}

	double play_len = std::max(1.0, Course.GetPlayDimensions().y);
	if (!ctrl->final_stretch_shown && !ctrl->IsFinished() && (-ctrl->cpos.z / play_len) >= 0.85) {
		ctrl->final_stretch_shown = true;
		ctrl->TriggerCallout("FINAL STRETCH!", sf::Color(251, 191, 36), 1.7f);
	}
}

static void RenderViewportWorld(CControl *cam_ctrl, CControl *ctrl1, CControl *ctrl2,
                                float time_step, int vx, int vy, int vw, int vh) {
	ReshapeViewportFov(vx, vy, vw, vh, (double)cam_ctrl->current_fov);
	Env.SetupFog();
	update_view(cam_ctrl, time_step);
	SetupViewFrustum(cam_ctrl, (double)vw / (double)std::max(1, vh), (double)cam_ctrl->current_fov);

	if (sky) Env.DrawSkybox(cam_ctrl->viewpos);
	if (fog) Env.DrawFog();
	Env.SetupLight();
	if (terr) RenderCourse(cam_ctrl);
	DrawTrackmarks();
	if (trees) DrawTrees(cam_ctrl);
	if (param.perf_level > 2) draw_particles(cam_ctrl);

	// Both players physically exist and are rendered in both cameras!
	DrawPlayerModel(ctrl1, pinput[0]);
	if (ctrl2 != nullptr) DrawPlayerModel(ctrl2, pinput[1]);

	DrawSnow(cam_ctrl);
}

// ====================================================================
//					loop
// ====================================================================

void CRacing::Loop(float time_step) {
	sf::Joystick::update();

	if (!g_game.splitscreen) {
		// ---- Classic 1-Player Loop ----
		PollGamepadForPlayer(0);

		CControl *ctrl = g_game.player->ctrl;
		double ycoord = Course.FindYCoord(ctrl->cpos.x, ctrl->cpos.z);
		bool airborne = (bool)(ctrl->cpos.y > (ycoord + JUMP_MAX_START_HEIGHT));

		int W1 = (int)Winsys.resolution.width;
		int H1 = (int)Winsys.resolution.height;
		Shaders.BeginSceneFBO(W1, H1);
		ClearRenderContext();
		Env.SetupFog();
		CalcTrickControls(ctrl, pinput[0], time_step, airborne);

		if (!g_game.finish) CalcSteeringControls(ctrl, pinput[0], time_step);
		else CalcFinishControls(ctrl, time_step, airborne);
		PlayTerrainSound(ctrl, airborne);

		ctrl->UpdatePlayerPos(time_step);
		UpdateDynamicFovAndCallouts(ctrl, time_step);

		if (g_game.finish) IncCameraDistance(ctrl, time_step);
		ReshapeViewportFov(0, 0, W1, H1, (double)ctrl->current_fov);
		update_view(ctrl, time_step);
		UpdateTrackmarks(ctrl);

		SetupViewFrustum(ctrl, (double)W1 / (double)std::max(1, H1), (double)ctrl->current_fov);
		if (sky) Env.DrawSkybox(ctrl->viewpos);
		if (fog) Env.DrawFog();
		Env.SetupLight();
		if (terr) RenderCourse(ctrl);
		DrawTrackmarks();
		if (trees) DrawTrees(ctrl);
		if (param.perf_level > 2) {
			update_particles(time_step);
			draw_particles(ctrl);
		}
		ctrl->GetShape()->Draw();
		UpdateWind(time_step);
		UpdateSnow(time_step, ctrl);
		DrawSnow(ctrl);
		Shaders.EndSceneFBOAndComposite(W1, H1, g_game.time);
		DrawHud(ctrl);

		ResetRenderMode();
		Reshape(W1, H1);
		Winsys.SwapBuffers();
		if (g_game.finish == false) g_game.time += time_step;
		return;
	}

	// ---- 2-Player Horizontal Split-Screen Loop ----
	PollGamepadForPlayer(0);
	PollGamepadForPlayer(1);

	CControl *ctrl1 = g_game.player->ctrl;
	CControl *ctrl2 = g_game.player2->ctrl;

	if (pinput[0].reset_blink_timer > 0.f)
		pinput[0].reset_blink_timer = std::max(0.f, pinput[0].reset_blink_timer - time_step);
	if (pinput[1].reset_blink_timer > 0.f)
		pinput[1].reset_blink_timer = std::max(0.f, pinput[1].reset_blink_timer - time_step);

	double y1 = Course.FindYCoord(ctrl1->cpos.x, ctrl1->cpos.z);
	bool air1 = (ctrl1->cpos.y > (y1 + JUMP_MAX_START_HEIGHT));
	double y2 = Course.FindYCoord(ctrl2->cpos.x, ctrl2->cpos.z);
	bool air2 = (ctrl2->cpos.y > (y2 + JUMP_MAX_START_HEIGHT));

	CalcTrickControls(ctrl1, pinput[0], time_step, air1);
	CalcTrickControls(ctrl2, pinput[1], time_step, air2);

	if (!ctrl1->finished) CalcSteeringControls(ctrl1, pinput[0], time_step);
	else CalcFinishControls(ctrl1, time_step, air1);

	if (!ctrl2->finished) CalcSteeringControls(ctrl2, pinput[1], time_step);
	else CalcFinishControls(ctrl2, time_step, air2);

	if (!air1) PlayTerrainSound(ctrl1, false);
	else PlayTerrainSound(ctrl2, air2);

	// Physical penguin-to-penguin collision & bumping
	ResolvePlayerCollision(ctrl1, ctrl2, time_step);

	ctrl1->UpdatePlayerPos(time_step);
	ctrl2->UpdatePlayerPos(time_step);
	UpdateDynamicFovAndCallouts(ctrl1, time_step);
	UpdateDynamicFovAndCallouts(ctrl2, time_step);

	// Detect clean lead changes with 1.8m hysteresis margin
	if (g_game.time > 2.2f && !ctrl1->finished && !ctrl2->finished) {
		double dz = (-ctrl1->cpos.z) - (-ctrl2->cpos.z);
		if (prev_leader == -1) {
			if (dz > 1.2) prev_leader = 0;
			else if (dz < -1.2) prev_leader = 1;
		} else if (prev_leader == 1 && dz > 1.8) {
			prev_leader = 0;
			ctrl1->TriggerCallout("LEAD CHANGE!", sf::Color(254, 240, 138), 1.5f);
			UiSound.PlayConfirm();
		} else if (prev_leader == 0 && dz < -1.8) {
			prev_leader = 1;
			ctrl2->TriggerCallout("LEAD CHANGE!", sf::Color(254, 240, 138), 1.5f);
			UiSound.PlayConfirm();
		}
	}

	if (ctrl1->finished) IncCameraDistance(ctrl1, time_step);
	if (ctrl2->finished) IncCameraDistance(ctrl2, time_step);

	UpdateTrackmarks(ctrl1);
	UpdateTrackmarks(ctrl2);
	if (param.perf_level > 2) update_particles(time_step);
	UpdateWind(time_step);
	UpdateSnow(time_step, ctrl1);
	UpdateSnow(time_step, ctrl2);

	int W = (int)Winsys.resolution.width;
	int H = (int)Winsys.resolution.height;
	int bot_h = H / 2;
	int top_h = H - bot_h;

	DisableScissor();
	Shaders.BeginSceneFBO(W, H);
	ClearRenderContext();

	RenderViewportWorld(ctrl1, ctrl1, ctrl2, time_step, 0, bot_h, W, top_h);
	RenderViewportWorld(ctrl2, ctrl1, ctrl2, time_step, 0, 0, W, bot_h);

	DisableScissor();
	Shaders.EndSceneFBOAndComposite(W, H, g_game.time);
	DrawSplitScreenHud(ctrl1, ctrl2, finish_countdown);

	ResetRenderMode();
	Reshape(W, H);
	Winsys.SwapBuffers();

	if (!ctrl1->finished || !ctrl2->finished) {
		g_game.time += time_step;
	}

	if (ctrl1->finished && ctrl2->finished) {
		finish_countdown = -1.f;
		both_finish_timer += time_step;
		if ((ctrl1->cvel.Length() < 3.5 && ctrl2->cvel.Length() < 3.5) || both_finish_timer > 2.2f) {
			g_game.finish = true;
			State::manager.RequestEnterState(GameOver);
		}
	} else if (ctrl1->finished || ctrl2->finished) {
		if (finish_countdown < 0.f) {
			finish_countdown = SPLIT_FINISH_COUNTDOWN;
		} else {
			finish_countdown -= time_step;
			if (finish_countdown <= 0.f) {
				g_game.finish = true;
				State::manager.RequestEnterState(GameOver);
			}
		}
	}
}

void CRacing::Exit() {
	Winsys.KeyRepeat(true);
	Sound.HaltAll();
	break_track_marks();
}
