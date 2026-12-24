/* --------------------------------------------------------------------
EXTREME TUXRACER - Modern Console Pause Modal

Copyright (C) 1999-2001 Jasmin F. Patry (Tuxracer)
Copyright (C) 2010 Extreme Tux Racer Team
---------------------------------------------------------------------*/

#ifdef HAVE_CONFIG_H
#include <etr_config.h>
#endif

#include "paused.h"
#include "audio.h"
#include "ui_sound.h"
#include "ogl.h"
#include "shaders.h"
#include "view.h"
#include "course_render.h"
#include "env.h"
#include "hud.h"
#include "track_marks.h"
#include "particles.h"
#include "textures.h"
#include "game_ctrl.h"
#include "game_over.h"
#include "game_type_select.h"
#include "race_select.h"
#include "intro.h"
#include "tux.h"
#include "racing.h"
#include "winsys.h"
#include "physics.h"
#include "gui.h"
#include "font.h"
#include <algorithm>

CPaused Paused;

static bool sky = true;
static bool fog = true;
static bool terr = true;
static bool trees = true;

static int pause_sel = 0;
static const int NUM_PAUSE_OPTS = 4;
static const char* kPauseLabels[NUM_PAUSE_OPTS] = {
	"RESUME RACE",
	"RESTART RACE",
	"CHANGE COURSE",
	"MAIN MENU"
};
static sf::FloatRect pauseBtnRect[NUM_PAUSE_OPTS];

static void ExecutePauseChoice(int idx) {
	UiSound.PlayConfirm();
	switch (idx) {
		case 0: // Resume
			State::manager.RequestEnterState(Racing);
			break;
		case 1: // Restart
			State::manager.RequestEnterState(Intro);
			break;
		case 2: // Change Course
			g_game.raceaborted = true;
			State::manager.RequestEnterState(RaceSelect);
			break;
		case 3: // Main Menu
		default:
			g_game.raceaborted = true;
			State::manager.RequestEnterState(GameTypeSelect);
			break;
	}
}

void CPaused::Enter() {
	pause_sel = 0;
	Winsys.ShowCursor(!param.ice_cursor);
	UiSound.PlayBack();
}

void CPaused::Keyb(sf::Keyboard::Key key, bool release, int x, int y) {
	if (release) return;
	switch (key) {
		case sf::Keyboard::Up:
		case sf::Keyboard::W:
			pause_sel = (pause_sel + NUM_PAUSE_OPTS - 1) % NUM_PAUSE_OPTS;
			UiSound.PlayMove();
			break;
		case sf::Keyboard::Down:
		case sf::Keyboard::S:
			pause_sel = (pause_sel + 1) % NUM_PAUSE_OPTS;
			UiSound.PlayMove();
			break;
		case sf::Keyboard::Return:
		case sf::Keyboard::Space:
			ExecutePauseChoice(pause_sel);
			break;
		case sf::Keyboard::Escape:
		case sf::Keyboard::P:
			UiSound.PlayConfirm();
			State::manager.RequestEnterState(Racing);
			break;
		case sf::Keyboard::C:
			Winsys.TakeScreenshot();
			break;
		case sf::Keyboard::F5: sky = !sky; break;
		case sf::Keyboard::F6: fog = !fog; break;
		case sf::Keyboard::F7: terr = !terr; break;
		case sf::Keyboard::F8: trees = !trees; break;
		default:
			break;
	}
}

void CPaused::Jbutt(unsigned int joyId, unsigned int button, bool pressed) {
	if (!pressed) return;
	State::manager.gamepad_active = true;
	if (button == 0) { // Xbox A: Confirm highlighted option
		ExecutePauseChoice(pause_sel);
	} else if (button == 1 || button == 7) { // Xbox B or Start: Resume immediately!
		UiSound.PlayConfirm();
		State::manager.RequestEnterState(Racing);
	}
}

void CPaused::Mouse(int button, int state, int x, int y) {
	if (state != 1) return;
	sf::Vector2f pt((float)x, (float)y);
	for (int i = 0; i < NUM_PAUSE_OPTS; i++) {
		if (pauseBtnRect[i].contains(pt)) {
			ExecutePauseChoice(i);
			return;
		}
	}
}

void CPaused::Motion(int x, int y) {
	sf::Vector2f pt((float)cursor_pos.x, (float)cursor_pos.y);
	for (int i = 0; i < NUM_PAUSE_OPTS; i++) {
		if (pauseBtnRect[i].contains(pt) && pause_sel != i) {
			pause_sel = i;
			UiSound.PlayMove();
			break;
		}
	}
}

// ====================================================================

static void RenderPausedViewport(CControl *cam_ctrl, CControl *ctrl1, CControl *ctrl2,
                                 int vx, int vy, int vw, int vh) {
	ReshapeViewportFov(vx, vy, vw, vh, (double)cam_ctrl->current_fov);
	Env.SetupFog();
	update_view(cam_ctrl, 0);
	SetupViewFrustum(cam_ctrl, (double)vw / (double)std::max(1, vh), (double)cam_ctrl->current_fov);

	if (sky) Env.DrawSkybox(cam_ctrl->viewpos);
	if (fog) Env.DrawFog();
	Env.SetupLight();
	if (terr) RenderCourse(cam_ctrl);
	DrawTrackmarks();
	if (trees) DrawTrees(cam_ctrl);
	DrawSnow(cam_ctrl);
	if (param.perf_level > 2) draw_particles(cam_ctrl);

	ctrl1->GetShape()->Draw();
	if (ctrl2 != nullptr) ctrl2->GetShape()->Draw();
}

void CPaused::Loop(float time_step) {
	CControl *ctrl = g_game.player->ctrl;
	int width = Winsys.resolution.width;
	int height = Winsys.resolution.height;

	if (!g_game.splitscreen) {
		Shaders.BeginSceneFBO(width, height);
		ClearRenderContext();
		Env.SetupFog();
		ReshapeViewportFov(0, 0, width, height, (double)ctrl->current_fov);
		update_view(ctrl, 0);
		SetupViewFrustum(ctrl, (double)width / (double)std::max(1, height), (double)ctrl->current_fov);

		if (sky) Env.DrawSkybox(ctrl->viewpos);
		if (fog) Env.DrawFog();
		Env.SetupLight();
		if (terr) RenderCourse(ctrl);
		DrawTrackmarks();
		if (trees) DrawTrees(ctrl);

		DrawSnow(ctrl);

		if (param.perf_level > 2) draw_particles(ctrl);
		ctrl->GetShape()->Draw();
		Shaders.EndSceneFBOAndComposite(width, height, g_game.time);

		DrawHud(ctrl);
	} else {
		CControl *ctrl2 = g_game.player2->ctrl;
		int bot_h = height / 2;
		int top_h = height - bot_h;

		DisableScissor();
		Shaders.BeginSceneFBO(width, height);
		ClearRenderContext();

		RenderPausedViewport(ctrl, ctrl, ctrl2, 0, bot_h, width, top_h);
		RenderPausedViewport(ctrl2, ctrl, ctrl2, 0, 0, width, bot_h);

		DisableScissor();
		Shaders.EndSceneFBOAndComposite(width, height, g_game.time);
		DrawSplitScreenHud(ctrl, ctrl2, -1.f);
	}

	// Modern Team Sonic Racing style Console Pause Modal
	{
		ScopedRenderMode rm(GUI);
		float W = (float)width;
		float H = (float)height;
		float sc = Winsys.scale;

		// Soft darkened alpine backdrop scrim
		sf::RectangleShape dim(sf::Vector2f(W, H));
		dim.setPosition(0.f, 0.f);
		dim.setFillColor(sf::Color(5, 11, 24, 155));
		Winsys.draw(dim);

		float mw = std::min(W * 0.80f, 450.f * sc);
		float mh = std::min(H * 0.72f, 365.f * sc);
		float mx = (W - mw) * 0.5f;
		float my = (H - mh) * 0.5f;

		DrawGlassCard(mx, my, mw, mh,
		              sf::Color(16, 36, 72, 238),
		              sf::Color(8, 18, 38, 246),
		              sf::Color(125, 210, 255, 210), 18.f * sc);

		// Slanted glowing header ribbon overlapping top of modal
		float hdrW = mw * 0.78f;
		float hdrH = 48.f * sc;
		float hdrX = (W - hdrW) * 0.5f;
		float hdrY = my - hdrH * 0.42f;
		DrawSlantedPlate(hdrX, hdrY, hdrW, hdrH, 16.f * sc,
		                 sf::Color(32, 116, 206, 250),
		                 sf::Color(16, 62, 134, 252),
		                 sf::Color(254, 215, 78, 255), 2.8f, 52);

		unsigned int hFont = (unsigned int)clamp(18.f, 26.f * sc, 36.f);
		DrawArcadeText("RACE PAUSED", W * 0.5f, hdrY + (hdrH - hFont * 1.22f) * 0.5f,
		               hFont, sf::Color(255, 250, 224), true, true, 2.2f);

		// 4 slanted racing option buttons
		float btnW = mw - 68.f * sc;
		float btnH = 46.f * sc;
		float gap = 12.f * sc;
		float startY = my + 48.f * sc;

		for (int i = 0; i < NUM_PAUSE_OPTS; i++) {
			bool sel = (i == pause_sel);
			float bx = mx + (mw - btnW) * 0.5f + (sel ? 7.f * sc : 0.f);
			float by = startY + i * (btnH + gap);
			pauseBtnRect[i] = sf::FloatRect(bx, by, btnW, btnH);

			if (sel) {
				DrawSlantedPlate(bx, by, btnW, btnH, 14.f * sc,
				                 sf::Color(28, 108, 194, 246),
				                 sf::Color(14, 54, 122, 250),
				                 sf::Color(254, 215, 78, 255), 2.6f, 54);
				// Gold accent bar
				sf::ConvexShape bar(4);
				bar.setPoint(0, sf::Vector2f(bx + 14.f * sc + 5.f, by + 3.f));
				bar.setPoint(1, sf::Vector2f(bx + 14.f * sc + 12.f, by + 3.f));
				bar.setPoint(2, sf::Vector2f(bx + 12.f, by + btnH - 3.f));
				bar.setPoint(3, sf::Vector2f(bx + 5.f, by + btnH - 3.f));
				bar.setFillColor(sf::Color(254, 215, 78));
				Winsys.draw(bar);
			} else {
				DrawSlantedPlate(bx, by, btnW, btnH, 14.f * sc,
				                 sf::Color(15, 34, 66, 200),
				                 sf::Color(9, 20, 42, 215),
				                 sf::Color(125, 200, 255, 110), 1.5f, 22);
			}

			unsigned int bFont = (unsigned int)clamp(15.f, 20.f * sc, 28.f);
			DrawArcadeText(kPauseLabels[i], bx + btnW * 0.5f, by + (btnH - bFont * 1.2f) * 0.5f,
			               bFont, sel ? sf::Color(255, 248, 206) : sf::Color(225, 238, 252),
			               sel, true, sel ? 2.0f : 1.4f);
		}

		// Colored Xbox button hints at modal footer
		float bsc = std::min(0.95f, sc);
		float footY = my + mh - 36.f * sc;
		float fx = mx + mw * 0.5f - 120.f * bsc;
		fx = DrawButtonBadge(fx, footY, "A", sf::Color(34, 197, 94), "SELECT", bsc);
		DrawButtonBadge(fx, footY, "B", sf::Color(239, 68, 68), "RESUME", bsc);

		if (param.ice_cursor && !State::manager.gamepad_active) DrawCursor();
		State::manager.DrawFadeOverlay();
	}

	ResetRenderMode();
	Reshape(width, height);
	Winsys.SwapBuffers();
}
