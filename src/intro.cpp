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

#include "intro.h"
#include "audio.h"
#include "ui_sound.h"
#include "shaders.h"
#include "gui.h"
#include "font.h"
#include "course_render.h"
#include "ogl.h"
#include "view.h"
#include "env.h"
#include "hud.h"
#include "course.h"
#include "track_marks.h"
#include "particles.h"
#include "game_ctrl.h"
#include "racing.h"
#include "winsys.h"
#include "physics.h"
#include "tux.h"
#include <algorithm>
#include <cmath>

CIntro Intro;
static CKeyframe *startframe;
static CKeyframe *startframe2;
static float countdown_timer = 0.f;
static int last_count_spoken = 4;

static const float COUNTDOWN_STEP = 0.85f;
static const float COUNTDOWN_TOTAL = COUNTDOWN_STEP * 3.0f;

void abort_intro() {
	CControl *ctrl = g_game.player->ctrl;
	const TVector2d& start_pt = Course.GetStartPoint();
	ctrl->orientation_initialized = false;
	ctrl->view_init = false;
	if (g_game.splitscreen) {
		ctrl->cpos.x = start_pt.x - 1.4;
		ctrl->cpos.z = start_pt.y;

		CControl *ctrl2 = g_game.player2->ctrl;
		ctrl2->orientation_initialized = false;
		ctrl2->view_init = false;
		ctrl2->cpos.x = start_pt.x + 1.4;
		ctrl2->cpos.z = start_pt.y;
	} else {
		ctrl->cpos.x = start_pt.x;
		ctrl->cpos.z = start_pt.y;
	}

	UiSound.PlayCountdown(0);
	State::manager.RequestEnterState(Racing);
}

// =================================================================
void CIntro::Enter() {
	CControl *ctrl = g_game.player->ctrl;
	const TVector2d& start_pt = Course.GetStartPoint();
	ctrl->player_idx = 0;
	ctrl->shape = g_game.character->shape;
	ctrl->orientation_initialized = false;
	ctrl->view_init = false;
	ctrl->herring = 0;
	ctrl->score = 0;
	ctrl->finished = false;
	ctrl->finish_time = 0.f;
	ctrl->cpos.x = g_game.splitscreen ? (start_pt.x - 1.4) : start_pt.x;
	ctrl->cpos.z = start_pt.y;

	startframe = g_game.character->GetKeyframe(START);
	if (startframe && startframe->loaded) {
		startframe->Init(ctrl->cpos, -0.05, g_game.character->shape);
	}

	// reset of result values
	g_game.herring = 0;
	g_game.score = 0;
	g_game.time = 0.f;
	g_game.race_result = -1;
	g_game.raceaborted = false;

	ctrl->Init();
	ctrl->cvel = TVector3d(0, 0, 0);

	clear_particles();
	init_track_marks();
	set_view_mode(ctrl, ABOVE);
	SetCameraDistance(ctrl, 4.0);
	SetStationaryCamera(ctrl, false);
	update_view(ctrl, EPS);

	startframe2 = nullptr;
	if (g_game.splitscreen) {
		Players.AllocControl2();
		g_game.player2 = Players.GetPlayer2();
		if (g_game.character2 == nullptr) {
			std::size_t idx2 = g_game.p2_char_idx < Char.CharList.size() ? g_game.p2_char_idx : 0;
			g_game.character2 = &Char.CharList[idx2];
		}

		CControl *ctrl2 = g_game.player2->ctrl;
		ctrl2->player_idx = 1;
		ctrl2->shape = g_game.character2->shape2;
		ctrl2->orientation_initialized = false;
		ctrl2->view_init = false;
		ctrl2->herring = 0;
		ctrl2->score = 0;
		ctrl2->finished = false;
		ctrl2->finish_time = 0.f;
		ctrl2->cpos.x = start_pt.x + 1.4;
		ctrl2->cpos.z = start_pt.y;

		startframe2 = g_game.character2->GetKeyframe2(START);
		if (startframe2 && startframe2->loaded) {
			startframe2->Init(ctrl2->cpos, -0.05, g_game.character2->shape2);
		}

		ctrl2->Init();
		ctrl2->cvel = TVector3d(0, 0, 0);
		set_view_mode(ctrl2, ABOVE);
		SetCameraDistance(ctrl2, 4.0);
		SetStationaryCamera(ctrl2, false);
		update_view(ctrl2, EPS);
		InitSnow(ctrl2);
	}

	std::size_t num_items = Course.NocollArr.size();
	for (std::size_t i = 0; i < num_items; i++) {
		if (Course.NocollArr[i].collectable != -1) {
			Course.NocollArr[i].collectable = 1;
		}
	}

	InitSnow(ctrl);
	InitWind();

	Music.PlayTheme(g_game.theme_id, MUS_RACING);
	param.show_hud = true;
	countdown_timer = 0.f;
	last_count_spoken = 4;
}

static void DrawCountdownBadge(float cx, float cy, float viewportH, int number, float frac) {
	// Spring pop scale on each new digit (0..1 within its 0.85s window)
	float pop = 1.0f + 0.35f * std::exp(-frac * 7.5f);
	float alphaF = clamp(0.f, 1.f - std::max(0.f, (frac - 0.72f) / 0.28f), 1.f);
	sf::Uint8 a = (sf::Uint8)(alphaF * 255.f);

	sf::Color ringCol = (number == 3) ? sf::Color(248, 113, 113, a)
	                  : (number == 2) ? sf::Color(251, 191, 36, a)
	                                  : sf::Color(74, 222, 128, a);

	float rad = clamp(34.f, viewportH * 0.135f, 68.f) * pop;

	sf::CircleShape glow(rad + 8.f, 56);
	glow.setPosition(cx - (rad + 8.f), cy - (rad + 8.f));
	glow.setFillColor(sf::Color(ringCol.r, ringCol.g, ringCol.b, (sf::Uint8)(alphaF * 55.f)));
	Winsys.draw(glow);

	sf::CircleShape disc(rad, 56);
	disc.setPosition(cx - rad, cy - rad);
	disc.setFillColor(sf::Color(10, 20, 38, (sf::Uint8)(alphaF * 218.f)));
	disc.setOutlineThickness(std::max(3.f, rad * 0.09f));
	disc.setOutlineColor(ringCol);
	Winsys.draw(disc);

	unsigned int fsize = (unsigned int)clamp(30.f, rad * 1.25f, 88.f);
	DrawArcadeText(std::to_string(number), cx, cy - fsize * 0.66f, fsize,
	               sf::Color(255, 252, 226, a), true, true, 3.0f);
}

static void DrawCountdownOverlay(bool splitscreen) {
	int stepIdx = (int)(countdown_timer / COUNTDOWN_STEP);
	int number = 3 - stepIdx;
	if (number < 1 || number > 3) return;
	float frac = (countdown_timer - stepIdx * COUNTDOWN_STEP) / COUNTDOWN_STEP;

	float W = (float)Winsys.resolution.width;
	float H = (float)Winsys.resolution.height;

	Setup2dScene();
	Winsys.beginSFML();
	if (splitscreen) {
		float halfH = H * 0.5f;
		DrawCountdownBadge(W * 0.5f, halfH * 0.44f, halfH, number, frac);
		DrawCountdownBadge(W * 0.5f, halfH + halfH * 0.44f, halfH, number, frac);
	} else {
		DrawCountdownBadge(W * 0.5f, H * 0.40f, H, number, frac);
	}
	State::manager.DrawFadeOverlay();
	Winsys.endSFML();
}

static void RenderIntroViewport(CControl *cam_ctrl, CControl *ctrl1, CControl *ctrl2,
                                float time_step, int vx, int vy, int vw, int vh) {
	ReshapeViewport(vx, vy, vw, vh);
	Env.SetupFog();
	update_view(cam_ctrl, time_step);
	SetupViewFrustum(cam_ctrl, (double)vw / (double)std::max(1, vh));

	Env.DrawSkybox(cam_ctrl->viewpos);
	Env.DrawFog();
	Env.SetupLight();
	RenderCourse(cam_ctrl);
	DrawTrackmarks();
	DrawTrees(cam_ctrl);
	DrawSnow(cam_ctrl);

	ctrl1->GetShape()->Draw();
	if (ctrl2 != nullptr) ctrl2->GetShape()->Draw();
}

void CIntro::Loop(float time_step) {
	CControl *ctrl = g_game.player->ctrl;
	int width = Winsys.resolution.width;
	int height = Winsys.resolution.height;

	countdown_timer += time_step;
	int cur_num = 3 - (int)(countdown_timer / COUNTDOWN_STEP);
	if (cur_num >= 1 && cur_num <= 3 && cur_num < last_count_spoken) {
		last_count_spoken = cur_num;
		UiSound.PlayCountdown(cur_num);
	}
	if (countdown_timer >= COUNTDOWN_TOTAL) {
		abort_intro();
		return;
	}

	if (!g_game.splitscreen) {
		if (startframe && startframe->active) {
			startframe->Update(time_step, ctrl, ctrl->GetShape());
		}

		Shaders.BeginSceneFBO(width, height);
		ClearRenderContext();
		Env.SetupFog();

		update_view(ctrl, time_step);
		SetupViewFrustum(ctrl);

		Env.DrawSkybox(ctrl->viewpos);
		Env.DrawFog();
		Env.SetupLight();
		RenderCourse(ctrl);
		DrawTrackmarks();
		DrawTrees(ctrl);

		UpdateWind(time_step);
		UpdateSnow(time_step, ctrl);
		DrawSnow(ctrl);

		ctrl->GetShape()->Draw();
		Shaders.EndSceneFBOAndComposite(width, height, g_game.time);
		DrawHud(ctrl);
		DrawCountdownOverlay(false);

		ResetRenderMode();
		Reshape(width, height);
		Winsys.SwapBuffers();
		return;
	}

	// Horizontal split-screen intro with both characters side-by-side
	CControl *ctrl2 = g_game.player2->ctrl;
	if (startframe && startframe->active) {
		startframe->Update(time_step, ctrl, ctrl->GetShape());
	}
	if (startframe2 && startframe2->active) {
		startframe2->Update(time_step, ctrl2, ctrl2->GetShape());
	}

	UpdateWind(time_step);
	UpdateSnow(time_step, ctrl);
	UpdateSnow(time_step, ctrl2);

	int bot_h = height / 2;
	int top_h = height - bot_h;

	DisableScissor();
	Shaders.BeginSceneFBO(width, height);
	ClearRenderContext();

	RenderIntroViewport(ctrl, ctrl, ctrl2, time_step, 0, bot_h, width, top_h);
	RenderIntroViewport(ctrl2, ctrl, ctrl2, time_step, 0, 0, width, bot_h);

	DisableScissor();
	Shaders.EndSceneFBOAndComposite(width, height, g_game.time);
	DrawSplitScreenHud(ctrl, ctrl2, -1.f);
	DrawCountdownOverlay(true);

	ResetRenderMode();
	Reshape(width, height);
	Winsys.SwapBuffers();
}
// -----------------------------------------------------------------------

void CIntro::Keyb(sf::Keyboard::Key key, bool release, int x, int y) {
	if (release || countdown_timer < 0.25f)
		return;

	abort_intro();
}

void CIntro::Jbutt(unsigned int joyId, unsigned int button, bool pressed) {
	if (!pressed || countdown_timer < 0.25f)
		return;
	if (button == 0 || button == 7) // Xbox A or Start skips straight to GO!
		abort_intro();
}
