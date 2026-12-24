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

#include "game_over.h"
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
#include "gui.h"
#include "font.h"
#include "spx.h"
#include "game_ctrl.h"
#include "translation.h"
#include "score.h"
#include "race_select.h"
#include "event.h"
#include "intro.h"
#include "course.h"
#include "winsys.h"
#include "physics.h"
#include "tux.h"
#include <algorithm>

CGameOver GameOver;

static CKeyframe *final_frame;
static int highscore_pos = MAX_SCORES;

void QuitGameOver() {
	if (g_game.game_type == PRACTICING || g_game.game_type == SPLITSCREEN) {
		State::manager.RequestEnterState(RaceSelect);
	} else {
		State::manager.RequestEnterState(Event);
	}
}

void CGameOver::Keyb(sf::Keyboard::Key key, bool release, int x, int y) {
	if (release) return;
	if (key == sf::Keyboard::Enter || key == sf::Keyboard::Escape) QuitGameOver();
	else if (g_game.splitscreen && key == sf::Keyboard::R) State::manager.RequestEnterState(Intro);
}

void CGameOver::Mouse(int button, int state, int x, int y) {
	if (state == 1) QuitGameOver();
}

void CGameOver::Jbutt(unsigned int joyId, unsigned int button, bool pressed) {
	if (!pressed) return;
	if (g_game.splitscreen && button == 3) { // Xbox Y: Instant Rematch!
		State::manager.RequestEnterState(Intro);
		return;
	}
	if (button == 0 || button == 1 || button == 7) { // A, B, Start
		QuitGameOver();
	}
}

static int CalcSplitPlayerScore(const CControl *ctrl) {
	if (!ctrl) return 0;
	int herringpt = ctrl->herring * 10;
	double t = ctrl->finished ? ctrl->finish_time : g_game.time;
	double timept = ctrl->finished ? (Course.GetDimensions().y - (t * 10.0)) : 0.0;
	int sc = (int)(herringpt + timept);
	return sc < 0 ? 0 : sc;
}

static std::string FormatPodiumTime(double t) {
	int m, s, h;
	GetTimeComponents(t, &m, &s, &h);
	return Int_StrN(m, 2) + ":" + Int_StrN(s, 2) + "." + Int_StrN(h, 2);
}

static void DrawPodiumStatPill(float x, float y, float w, float h,
                               const char* label, const std::string& val,
                               const sf::Color& accent, float sc) {
	DrawSlantedPlate(x, y, w, h, 8.f * sc,
	                 sf::Color(16, 36, 68, 224), sf::Color(9, 20, 42, 236),
	                 sf::Color(accent.r, accent.g, accent.b, 175), 1.6f, 24);
	unsigned int lblSz = (unsigned int)clamp(10.f, 12.f * sc, 15.f);
	unsigned int valSz = (unsigned int)clamp(14.f, 19.f * sc, 24.f);
	DrawArcadeText(label, x + 16.f * sc, y + (h - lblSz * 1.15f) * 0.5f,
	               lblSz, sf::Color(175, 205, 235), false, false, 1.2f);
	DrawArcadeText(val, x + w - 18.f * sc, y + (h - valSz * 1.2f) * 0.5f,
	               valSz, accent, true, false, 1.8f);
}

static void DrawPodiumRacerCard(float x, float y, float w, float h,
                                int place, int playerIdx, const CControl* ctrl,
                                const TCharacter* ch, float sc) {
	bool isFirst = (place == 1);
	sf::Color pCol = (playerIdx == 0) ? sf::Color(56, 189, 248) : sf::Color(251, 191, 36);
	sf::Color borderCol = isFirst ? sf::Color(254, 215, 78) : sf::Color(168, 192, 218);

	DrawGlassCard(x, y, w, h,
	              isFirst ? sf::Color(22, 48, 86, 242) : sf::Color(14, 30, 58, 234),
	              isFirst ? sf::Color(10, 22, 46, 248) : sf::Color(8, 16, 34, 242),
	              borderCol, 16.f * sc);

	// Slanted Rank Header Ribbon (1ST GOLD vs 2ND CHROME)
	float hdrH = 42.f * sc;
	DrawSlantedPlate(x + 12.f * sc, y + 10.f * sc, w - 24.f * sc, hdrH, 12.f * sc,
	                 isFirst ? sf::Color(232, 168, 24, 248) : sf::Color(88, 108, 134, 240),
	                 isFirst ? sf::Color(168, 102, 12, 252) : sf::Color(48, 62, 82, 246),
	                 sf::Color(255, 255, 255, 190), 1.8f, 52);

	unsigned int rkSz = (unsigned int)clamp(16.f, 22.f * sc, 28.f);
	std::string rkTxt = (isFirst ? "1ST  -  " : "2ND  -  ") + std::string(playerIdx == 0 ? "PLAYER 1" : "PLAYER 2");
	DrawArcadeText(rkTxt, x + w * 0.5f, y + 10.f * sc + (hdrH - rkSz * 1.2f) * 0.5f,
	               rkSz, isFirst ? sf::Color(255, 252, 224) : sf::Color(236, 244, 252), true, true, 2.0f);

	// Portrait + Character Name + Big Italic Finish Time
	float topRowY = y + hdrH + 22.f * sc;
	float portSz = clamp(56.f, 76.f * sc, 96.f);
	float portX = x + 18.f * sc;
	DrawGlassCard(portX - 4.f, topRowY - 4.f, portSz + 8.f, portSz + 8.f,
	              sf::Color(8, 18, 36, 230), sf::Color(5, 11, 24, 240), pCol, 8.f * sc);
	if (ch && ch->preview) {
		ch->preview->DrawFrame((int)portX, (int)topRowY, (int)portSz, (int)portSz, 0, sf::Color::Transparent);
	}

	float infoX = portX + portSz + 18.f * sc;
	unsigned int nameSz = (unsigned int)clamp(16.f, 22.f * sc, 28.f);
	DrawArcadeText(ch ? ch->name : (playerIdx == 0 ? "Tux" : "Trixi"),
	               infoX, topRowY + 2.f, nameSz, pCol, true, false, 1.8f);

	unsigned int timeSz = (unsigned int)clamp(20.f, 28.f * sc, 36.f);
	std::string timeStr = ctrl->finished ? FormatPodiumTime(ctrl->finish_time) : "DNF";
	DrawArcadeText(timeStr, infoX, topRowY + nameSz * 1.32f, timeSz,
	               ctrl->finished ? sf::Color(255, 255, 255) : sf::Color(248, 113, 113), true, false, 2.2f);

	// Clean stat pill stack (Fish, Score, Avg Speed)
	float pillX = x + 16.f * sc;
	float pillW = w - 32.f * sc;
	float pillH = 34.f * sc;
	float pGap = 8.f * sc;
	float py = topRowY + portSz + 18.f * sc;

	double t = std::max(0.1, (double)(ctrl->finished ? ctrl->finish_time : g_game.time));
	int avgKmh = (int)(ctrl->way / t * 3.6 + 0.5);

	// Right-aligned stat values helper inside each pill
	auto drawStatRow = [&](float ry, const char* lbl, const std::string& val, const sf::Color& col) {
		DrawSlantedPlate(pillX, ry, pillW, pillH, 9.f * sc,
		                 sf::Color(16, 36, 68, 220), sf::Color(9, 20, 42, 232),
		                 sf::Color(col.r, col.g, col.b, 155), 1.5f, 22);
		unsigned int ls = (unsigned int)clamp(11.f, 14.f * sc, 17.f);
		unsigned int vs = (unsigned int)clamp(15.f, 19.f * sc, 24.f);
		DrawArcadeText(lbl, pillX + 18.f * sc, ry + (pillH - ls * 1.2f) * 0.5f,
		               ls, sf::Color(186, 212, 238), false, false, 1.2f);
		sf::Text meas(val, FT.getCurrentFont(), vs);
		meas.setStyle(sf::Text::Bold | sf::Text::Italic);
		float vw = meas.getLocalBounds().width;
		DrawArcadeText(val, pillX + pillW - vw - 22.f * sc, ry + (pillH - vs * 1.25f) * 0.5f,
		               vs, col, true, false, 1.8f);
	};

	drawStatRow(py, "HERRINGS", Int_StrN(ctrl->herring), sf::Color(254, 215, 78));
	drawStatRow(py + (pillH + pGap), "SCORE", Int_StrN(ctrl->score) + " PTS", sf::Color(56, 189, 248));
	drawStatRow(py + (pillH + pGap) * 2.f, "AVG SPEED", Int_StrN(avgKmh) + " KM/H", sf::Color(74, 222, 128));
}

static void SplitScreenGameOverMessage(const CControl *ctrl1, const CControl *ctrl2) {
	float W = (float)Winsys.resolution.width;
	float H = (float)Winsys.resolution.height;
	float sc = Winsys.scale;

	// Soft midnight scrim over paused 3D finish background
	sf::RectangleShape dim(sf::Vector2f(W, H));
	dim.setPosition(0.f, 0.f);
	dim.setFillColor(sf::Color(5, 11, 24, 155));
	Winsys.draw(dim);

	if (g_game.raceaborted) {
		float mw = std::min(W * 0.72f, 520.f * sc);
		float mh = 165.f * sc;
		float mx = (W - mw) * 0.5f;
		float my = (H - mh) * 0.5f;
		DrawGlassCard(mx, my, mw, mh, sf::Color(16, 36, 72, 240), sf::Color(8, 18, 38, 248),
		              sf::Color(148, 214, 255, 220), 16.f * sc);
		DrawArcadeText("RACE ENDED", W * 0.5f, my + 24.f * sc,
		               (unsigned int)clamp(22.f, 30.f * sc, 38.f), sf::Color(255, 248, 215), true, true, 2.2f);
		float bsc = std::min(1.0f, sc);
		float bx = W * 0.5f - 175.f * bsc;
		bx = DrawButtonBadge(bx, my + mh - 50.f * sc, "Y", sf::Color(234, 179, 8), "REMATCH", bsc);
		DrawButtonBadge(bx, my + mh - 50.f * sc, "A", sf::Color(34, 197, 94), "COURSES", bsc);
		return;
	}

	// Determine winner: finished beats DNF; faster time wins; tie-breaker = more herrings
	int winner = 0; // 0 = tie, 1 = P1, 2 = P2
	if (ctrl1->finished && !ctrl2->finished) winner = 1;
	else if (!ctrl1->finished && ctrl2->finished) winner = 2;
	else if (ctrl1->finished && ctrl2->finished) {
		if (ctrl1->finish_time + 0.01f < ctrl2->finish_time) winner = 1;
		else if (ctrl2->finish_time + 0.01f < ctrl1->finish_time) winner = 2;
		else if (ctrl1->herring > ctrl2->herring) winner = 1;
		else if (ctrl2->herring > ctrl1->herring) winner = 2;
	} else {
		if (-ctrl1->cpos.z > -ctrl2->cpos.z) winner = 1;
		else if (-ctrl2->cpos.z > -ctrl1->cpos.z) winner = 2;
	}

	// Giant glowing slanted Championship Winner Banner
	float banW = std::min(W * 0.68f, 620.f * sc);
	float banH = 62.f * sc;
	float banY = H * 0.09f;
	sf::Color bTop = (winner == 1) ? sf::Color(26, 134, 216, 250)
	               : (winner == 2) ? sf::Color(224, 132, 22, 250)
	                               : sf::Color(214, 162, 24, 250);
	sf::Color bBot = (winner == 1) ? sf::Color(12, 72, 146, 252)
	               : (winner == 2) ? sf::Color(146, 72, 10, 252)
	                               : sf::Color(142, 92, 12, 252);
	DrawSlantedPlate((W - banW) * 0.5f, banY, banW, banH, 20.f * sc,
	                 bTop, bBot, sf::Color(254, 224, 96, 255), 3.0f, 58);

	std::string winTitle = (winner == 1) ? "PLAYER 1 WINS!"
	                     : (winner == 2) ? "PLAYER 2 WINS!"
	                                     : "PHOTO FINISH TIE!";
	unsigned int winSz = (unsigned int)clamp(24.f, 36.f * sc, 46.f);
	DrawArcadeText(winTitle, W * 0.5f, banY + (banH - winSz * 1.24f) * 0.5f,
	               winSz, sf::Color(255, 252, 226), true, true, 2.6f);

	// Side-by-side Podium Cards (winner card slightly elevated!)
	float cardW = std::min(W * 0.42f, 430.f * sc);
	float cardH = std::min(H * 0.55f, 335.f * sc);
	float gap = std::min(W * 0.04f, 36.f * sc);
	float baseY = banY + banH + 34.f * sc;
	float p1Lift = (winner == 1) ? -12.f * sc : 6.f * sc;
	float p2Lift = (winner == 2) ? -12.f * sc : 6.f * sc;

	int p1Place = (winner == 2) ? 2 : 1;
	int p2Place = (winner == 1) ? 2 : 1;

	DrawPodiumRacerCard(W * 0.5f - cardW - gap * 0.5f, baseY + p1Lift, cardW, cardH,
	                    p1Place, 0, ctrl1, g_game.character, sc);
	DrawPodiumRacerCard(W * 0.5f + gap * 0.5f, baseY + p2Lift, cardW, cardH,
	                    p2Place, 1, ctrl2, g_game.character2, sc);

	// Sleek bottom Action Strip with colored Xbox buttons
	float actW = std::min(W * 0.72f, 560.f * sc);
	float actH = 48.f * sc;
	float actY = std::min(H - actH - 18.f * sc, baseY + cardH + 26.f * sc);
	DrawSlantedPlate((W - actW) * 0.5f, actY, actW, actH, 14.f * sc,
	                 sf::Color(14, 30, 58, 236), sf::Color(8, 16, 34, 246),
	                 sf::Color(254, 215, 78, 210), 2.0f, 32);

	float bsc = std::min(1.0f, sc);
	float by = actY + (actH - 23.f * bsc) * 0.5f;
	float bx = W * 0.5f - 210.f * bsc;
	bx = DrawButtonBadge(bx, by, "Y", sf::Color(234, 179, 8), "INSTANT REMATCH", bsc);
	DrawButtonBadge(bx, by, "A", sf::Color(34, 197, 94), "COURSE SELECT", bsc);
}

void GameOverMessage(const CControl *ctrl) {
	float W = (float)Winsys.resolution.width;
	float H = (float)Winsys.resolution.height;
	float sc = Winsys.scale;

	float mw = std::min(W * 0.78f, 500.f * sc);
	float mh = g_game.raceaborted ? 160.f * sc : 330.f * sc;
	float mx = (W - mw) * 0.5f;
	float my = H * 0.14f;

	DrawGlassCard(mx, my, mw, mh,
	              sf::Color(16, 36, 72, 236), sf::Color(8, 18, 38, 246),
	              sf::Color(254, 215, 78, 225), 16.f * sc);

	float hdrW = mw * 0.80f;
	float hdrH = 46.f * sc;
	DrawSlantedPlate((W - hdrW) * 0.5f, my - hdrH * 0.42f, hdrW, hdrH, 16.f * sc,
	                 sf::Color(28, 114, 204, 248), sf::Color(14, 58, 128, 252),
	                 sf::Color(254, 215, 78, 255), 2.6f, 52);

	std::string title = g_game.raceaborted ? "RACE ENDED" : "FINISH RESULTS";
	if (!g_game.raceaborted && g_game.game_type == CUPRACING) {
		title = Trans.Text(22 + g_game.race_result);
	}
	unsigned int tSz = (unsigned int)clamp(18.f, 24.f * sc, 32.f);
	DrawArcadeText(title, W * 0.5f, my - hdrH * 0.42f + (hdrH - tSz * 1.2f) * 0.5f,
	               tSz, sf::Color(255, 250, 220), true, true, 2.2f);

	if (g_game.raceaborted) {
		float bsc = std::min(1.0f, sc);
		DrawButtonBadge(W * 0.5f - 85.f * bsc, my + mh - 52.f * sc, "A", sf::Color(34, 197, 94), "CONTINUE", bsc);
		return;
	}

	float pillX = mx + 26.f * sc;
	float pillW = mw - 52.f * sc;
	float pillH = 38.f * sc;
	float gap = 10.f * sc;
	float py = my + 44.f * sc;

	auto drawRow = [&](float ry, const char* lbl, const std::string& val, const sf::Color& col) {
		DrawSlantedPlate(pillX, ry, pillW, pillH, 10.f * sc,
		                 sf::Color(16, 36, 68, 220), sf::Color(9, 20, 42, 232),
		                 sf::Color(col.r, col.g, col.b, 160), 1.6f, 22);
		unsigned int ls = (unsigned int)clamp(12.f, 15.f * sc, 19.f);
		unsigned int vs = (unsigned int)clamp(16.f, 21.f * sc, 26.f);
		DrawArcadeText(lbl, pillX + 20.f * sc, ry + (pillH - ls * 1.2f) * 0.5f,
		               ls, sf::Color(186, 212, 238), false, false, 1.3f);
		sf::Text meas(val, FT.getCurrentFont(), vs);
		meas.setStyle(sf::Text::Bold | sf::Text::Italic);
		DrawArcadeText(val, pillX + pillW - meas.getLocalBounds().width - 24.f * sc,
		               ry + (pillH - vs * 1.22f) * 0.5f, vs, col, true, false, 1.8f);
	};

	drawRow(py, "TIME", FormatPodiumTime(g_game.time), sf::Color(255, 255, 255));
	drawRow(py + (pillH + gap), "HERRINGS", Int_StrN(g_game.herring), sf::Color(254, 215, 78));
	drawRow(py + (pillH + gap) * 2.f, "SCORE", Int_StrN(g_game.score) + " PTS", sf::Color(56, 189, 248));
	int avgKmh = (int)(ctrl->way / std::max(0.1, (double)g_game.time) * 3.6 + 0.5);
	drawRow(py + (pillH + gap) * 3.f, "AVG SPEED", Int_StrN(avgKmh) + " KM/H", sf::Color(74, 222, 128));

	if (g_game.game_type != CUPRACING && highscore_pos < MAX_SCORES) {
		std::string hs = "NEW HIGH SCORE  #" + Int_StrN(highscore_pos + 1) + "!";
		DrawArcadeText(hs, W * 0.5f, py + (pillH + gap) * 4.f + 4.f * sc,
		               (unsigned int)clamp(15.f, 20.f * sc, 26.f), sf::Color(254, 240, 138), true, true, 2.0f);
	}

	float bsc = std::min(1.0f, sc);
	DrawButtonBadge(W * 0.5f - 85.f * bsc, my + mh - 40.f * sc, "A", sf::Color(34, 197, 94), "CONTINUE", bsc);
}

// =========================================================================
void CGameOver::Enter() {
	if (g_game.splitscreen) {
		CControl *ctrl1 = g_game.player->ctrl;
		CControl *ctrl2 = g_game.player2->ctrl;
		ctrl1->score = CalcSplitPlayerScore(ctrl1);
		ctrl2->score = CalcSplitPlayerScore(ctrl2);
		if (g_game.raceaborted) {
			Music.PlayTheme(g_game.theme_id, MUS_LOSTRACE);
		} else {
			Music.PlayTheme(g_game.theme_id, MUS_WONRACE);
		}
		final_frame = nullptr;
		SetStationaryCamera(true);
		return;
	}

	if (!g_game.raceaborted) highscore_pos = Score.CalcRaceResult();

	if (g_game.game_type == CUPRACING) {
		if (g_game.race_result >= 0) {
			Music.PlayTheme(g_game.theme_id, MUS_WONRACE);
		} else {
			Music.PlayTheme(g_game.theme_id, MUS_LOSTRACE);
		}
	} else {
		if (g_game.raceaborted) {
			Music.PlayTheme(g_game.theme_id, MUS_LOSTRACE);
		} else {
			Music.PlayTheme(g_game.theme_id, MUS_WONRACE);
		}
	}


	if (g_game.raceaborted || !g_game.use_keyframe) {
		final_frame = nullptr;
	} else {
		if (g_game.game_type == CUPRACING) {
			if (g_game.race_result < 0)
				final_frame = g_game.character->GetKeyframe(LOSTRACE);
			else final_frame = g_game.character->GetKeyframe(WONRACE);
		} else final_frame = g_game.character->GetKeyframe(FINISH);

		if (!g_game.raceaborted) {
			const CControl *ctrl = g_game.player->ctrl;
			final_frame->Init(ctrl->cpos, -0.18);
		}
	}
	SetStationaryCamera(true);
}

static void RenderGameOverViewport(CControl *cam_ctrl, CControl *ctrl1, CControl *ctrl2,
                                   int vx, int vy, int vw, int vh) {
	ReshapeViewport(vx, vy, vw, vh);
	Env.SetupFog();
	update_view(cam_ctrl, 0);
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

void CGameOver::Loop(float time_step) {
	CControl *ctrl = g_game.player->ctrl;
	int width = Winsys.resolution.width;
	int height = Winsys.resolution.height;

	if (!g_game.splitscreen) {
		Shaders.BeginSceneFBO(width, height);
		ClearRenderContext();
		Env.SetupFog();

		update_view(ctrl, 0);

		if (final_frame != nullptr) final_frame->Update(time_step);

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
		{
			ScopedRenderMode rm(GUI);
			if (final_frame != nullptr) {
				if (!final_frame->active) GameOverMessage(ctrl);
			} else GameOverMessage(ctrl);
			State::manager.DrawFadeOverlay();
		}
		ResetRenderMode();
		Reshape(width, height);
		Winsys.SwapBuffers();
		return;
	}

	CControl *ctrl2 = g_game.player2->ctrl;
	UpdateWind(time_step);
	UpdateSnow(time_step, ctrl);
	UpdateSnow(time_step, ctrl2);

	int bot_h = height / 2;
	int top_h = height - bot_h;

	DisableScissor();
	Shaders.BeginSceneFBO(width, height);
	ClearRenderContext();
	RenderGameOverViewport(ctrl, ctrl, ctrl2, 0, bot_h, width, top_h);
	RenderGameOverViewport(ctrl2, ctrl, ctrl2, 0, 0, width, bot_h);

	DisableScissor();
	Shaders.EndSceneFBOAndComposite(width, height, g_game.time);
	DrawSplitScreenHud(ctrl, ctrl2, -1.f);
	{
		ScopedRenderMode rm(GUI);
		SplitScreenGameOverMessage(ctrl, ctrl2);
		State::manager.DrawFadeOverlay();
	}
	ResetRenderMode();
	Reshape(width, height);
	Winsys.SwapBuffers();
}
