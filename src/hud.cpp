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

#include "hud.h"
#include "ogl.h"
#include "textures.h"
#include "spx.h"
#include "particles.h"
#include "font.h"
#include "gui.h"
#include "course.h"
#include "physics.h"
#include "winsys.h"
#include "game_ctrl.h"
#include <algorithm>
#include <cmath>


#define GAUGE_IMG_SIZE 128
#define ENERGY_GAUGE_BOTTOM 3.0
#define ENERGY_GAUGE_HEIGHT 103.0
#define ENERGY_GAUGE_CENTER_X 71.0
#define ENERGY_GAUGE_CENTER_Y 55.0
#define GAUGE_WIDTH 128.0
#define SPEEDBAR_OUTER_RADIUS  (ENERGY_GAUGE_CENTER_X)
#define SPEEDBAR_BASE_ANGLE 225
#define SPEEDBAR_MAX_ANGLE 45
#define SPEEDBAR_GREEN_MAX_SPEED  (MAX_PADDLING_SPEED * 3.6)
#define SPEEDBAR_YELLOW_MAX_SPEED 100
#define SPEEDBAR_RED_MAX_SPEED 160
#define SPEEDBAR_GREEN_FRACTION 0.5
#define SPEEDBAR_YELLOW_FRACTION 0.25
#define SPEEDBAR_RED_FRACTION 0.25
#define CIRCLE_DIVISIONS 10

static const GLubyte energy_background_color[]   = { 51,  51,  51, 0 };
static const GLubyte energy_foreground_color[]   = { 138, 150, 255, 128 };
static const GLubyte speedbar_background_color[] = { 51,  51,  51, 0 };
static const GLubyte hud_white[]                 = { 255, 255, 255, 255 };

static void draw_time(double time, sf::Color color) {
	Tex.Draw(T_TIME, 10, 10, 1);

	int min, sec, hundr;
	GetTimeComponents(time, &min, &sec, &hundr);
	std::string timestr = Int_StrN(min, 2);
	std::string secstr = Int_StrN(sec, 2);
	std::string hundrstr = Int_StrN(hundr, 2);

	timestr += ':';
	timestr += secstr;

	if (param.use_papercut_font < 2) {
		Tex.DrawNumStr(timestr, 50, 12, 1, color);
		Tex.DrawNumStr(hundrstr, 170, 12, 0.7f, color);
	} else {
		Winsys.beginSFML();
		FT.SetColor(color);
		FT.SetSize(30);
		FT.DrawString(138, 3, hundrstr);
		FT.SetSize(42);
		FT.DrawString(53, 3, timestr);
		Winsys.endSFML();
	}
}

static void draw_herring_count(int herring_count, sf::Color color) {
	Tex.Draw(HERRING_ICON, Winsys.resolution.width - 59, 12, 1);

	std::string hcountstr = Int_StrN(herring_count, 3);
	if (param.use_papercut_font < 2) {
		Tex.DrawNumStr(hcountstr, Winsys.resolution.width - 130, 12, 1, color);
	} else {
		Winsys.beginSFML();
		FT.SetColor(color);
		FT.DrawString(Winsys.resolution.width - 125, 3, hcountstr);
		Winsys.endSFML();
	}
}

TVector2d calc_new_fan_pt(double angle) {
	return TVector2d(
	           ENERGY_GAUGE_CENTER_X + std::cos(ANGLES_TO_RADIANS(angle)) * SPEEDBAR_OUTER_RADIUS,
	           ENERGY_GAUGE_CENTER_Y + std::sin(ANGLES_TO_RADIANS(angle)) * SPEEDBAR_OUTER_RADIUS);
}

void draw_partial_tri_fan(double fraction) {
	double angle = SPEEDBAR_BASE_ANGLE +
	               (SPEEDBAR_MAX_ANGLE - SPEEDBAR_BASE_ANGLE) * fraction;

	int divs = (int)((SPEEDBAR_BASE_ANGLE - angle) * CIRCLE_DIVISIONS / 360.0) + 1;
	double cur_angle = SPEEDBAR_BASE_ANGLE;
	double angle_incr = 360.0 / CIRCLE_DIVISIONS;

	glBegin(GL_TRIANGLE_FAN);
	glVertex2f(ENERGY_GAUGE_CENTER_X,
	           ENERGY_GAUGE_CENTER_Y);

	for (int i=0; i<divs; i++) {
		TVector2d pt = calc_new_fan_pt(cur_angle);
		glVertex2f(pt.x, pt.y);
		cur_angle -= angle_incr;
	}

	if (cur_angle+angle_incr > angle + EPS) {
		cur_angle = angle;
		TVector2d pt = calc_new_fan_pt(cur_angle);
		glVertex2f(pt.x, pt.y);
	}

	glEnd();
}

void draw_gauge(double speed, double energy) {
	static const GLfloat xplane[4] = {1.f / GAUGE_IMG_SIZE, 0.f, 0.f, 0.f };
	static const GLfloat yplane[4] = {0.f, 1.f / GAUGE_IMG_SIZE, 0.f, 0.f };

	ScopedRenderMode rm(GAUGE_BARS);

	if (Tex.GetTexture(GAUGE_ENERGY) == nullptr) return;
	if (Tex.GetTexture(GAUGE_SPEED) == nullptr) return;
	if (Tex.GetTexture(GAUGE_OUTLINE) == nullptr) return;

	Tex.BindTex(GAUGE_ENERGY);
	glTexGenfv(GL_S, GL_OBJECT_PLANE, xplane);
	glTexGenfv(GL_T, GL_OBJECT_PLANE, yplane);

	glPushMatrix();
	glTranslatef(Winsys.resolution.width - GAUGE_WIDTH, 0, 0);
	Tex.BindTex(GAUGE_ENERGY);
	float y = ENERGY_GAUGE_BOTTOM + energy * ENERGY_GAUGE_HEIGHT;

	const GLfloat vtx1 [] = {
		0.f, y,
		GAUGE_IMG_SIZE, y,
		GAUGE_IMG_SIZE, GAUGE_IMG_SIZE,
		0.f, GAUGE_IMG_SIZE
	};
	const GLfloat vtx2 [] = {
		0.f, 0.f,
		GAUGE_IMG_SIZE, 0.f,
		GAUGE_IMG_SIZE, y,
		0.f, y
	};
	glEnableClientState(GL_VERTEX_ARRAY);

	glColor4ubv(energy_background_color);
	glVertexPointer(2, GL_FLOAT, 0, vtx1);
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

	glColor4ubv(energy_foreground_color);
	glVertexPointer(2, GL_FLOAT, 0, vtx2);
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

	glDisableClientState(GL_VERTEX_ARRAY);

	double speedbar_frac = 0.0;

	if (speed > SPEEDBAR_GREEN_MAX_SPEED) {
		speedbar_frac = SPEEDBAR_GREEN_FRACTION;

		if (speed > SPEEDBAR_YELLOW_MAX_SPEED) {
			speedbar_frac += SPEEDBAR_YELLOW_FRACTION;
			if (speed > SPEEDBAR_RED_MAX_SPEED) {
				speedbar_frac += SPEEDBAR_RED_FRACTION;
			} else {
				speedbar_frac += (speed - SPEEDBAR_YELLOW_MAX_SPEED) /
				                 (SPEEDBAR_RED_MAX_SPEED - SPEEDBAR_YELLOW_MAX_SPEED) * SPEEDBAR_RED_FRACTION;
			}
		} else {
			speedbar_frac += (speed - SPEEDBAR_GREEN_MAX_SPEED) /
			                 (SPEEDBAR_YELLOW_MAX_SPEED - SPEEDBAR_GREEN_MAX_SPEED) * SPEEDBAR_YELLOW_FRACTION;
		}
	} else {
		speedbar_frac +=  speed/SPEEDBAR_GREEN_MAX_SPEED * SPEEDBAR_GREEN_FRACTION;
	}

	glColor4ubv(speedbar_background_color);
	Tex.BindTex(GAUGE_SPEED);
	draw_partial_tri_fan(1.0);
	glColor4ubv(hud_white);
	draw_partial_tri_fan(std::min(1.0, speedbar_frac));

	glColor4ubv(hud_white);
	Tex.BindTex(GAUGE_OUTLINE);
	static const GLshort vtx3 [] = {
		0, 0,
		GAUGE_IMG_SIZE, 0,
		GAUGE_IMG_SIZE, GAUGE_IMG_SIZE,
		0, GAUGE_IMG_SIZE
	};
	glEnableClientState(GL_VERTEX_ARRAY);

	glVertexPointer(2, GL_SHORT, 0, vtx3);
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

	glDisableClientState(GL_VERTEX_ARRAY);
	glPopMatrix();
}

void DrawSpeed(double speed) {
	std::string speedstr = Int_StrN((int)speed, 3);
	if (param.use_papercut_font < 2) {
		Tex.DrawNumStr(speedstr,
		               Winsys.resolution.width - 87, Winsys.resolution.height-73, 1, colWhite);
	} else {
		Winsys.beginSFML();
		FT.SetColor(colDDYell);
		FT.DrawString(Winsys.resolution.width - 82, Winsys.resolution.height - 80, speedstr);
		Winsys.endSFML();
	}
}

void DrawWind(float dir, float speed, const CControl *ctrl) {
	if (g_game.wind_id < 1) return;

	static const int texHeight = Tex.GetSFTexture(SPEEDMETER).getSize().y;
	static const int texWidth = Tex.GetSFTexture(SPEEDMETER).getSize().x;

	Tex.Draw(SPEEDMETER, 5, Winsys.resolution.height-5-texHeight, 1.0);
	glDisable(GL_TEXTURE_2D);


	float alpha, red, blue;
	if (speed <= 50) {
		alpha = speed / 50;
		red = 0;
	} else {
		alpha = 1.f;
		red = (speed - 50) / 50;
	}
	blue = 1.f - red;

	glPushMatrix();
	glColor4f(red, 0, blue, alpha);
	glTranslatef(5 + texWidth / 2, 5 + texHeight / 2, 0);
	glRotatef(dir, 0, 0, 1);
	glEnableClientState(GL_VERTEX_ARRAY);
	static const int len = 45;
	static const GLshort vtx1 [] = {
		-5, 0,
		    5, 0,
		    5, -len,
		    - 5, -len
	    };
	glVertexPointer(2, GL_SHORT, 0, vtx1);
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

	// direction indicator
	float dir_angle = RADIANS_TO_ANGLES(std::atan2(ctrl->cvel.x, ctrl->cvel.z));

	glColor4f(0, 0.5, 0, 1.0);
	glRotatef(dir_angle - dir, 0, 0, 1);
	static const GLshort vtx2 [] = {
		-2, 0,
		    2, 0,
		    2, -50,
		    -2, -50
	    };
	glVertexPointer(2, GL_SHORT, 0, vtx2);
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
	glDisableClientState(GL_VERTEX_ARRAY);
	glPopMatrix();

	glEnable(GL_TEXTURE_2D);

	Tex.Draw(SPEED_KNOB, 5 + texWidth / 2 - 8, Winsys.resolution.height - 5 - texWidth / 2 - 8, 1.0);
	std::string windstr = Int_StrN((int)speed, 3);
	if (param.use_papercut_font < 2) {
		Tex.DrawNumStr(windstr, 120, Winsys.resolution.height - 45, 1, colWhite);
	} else {
		Winsys.beginSFML();
		FT.SetColor(colDDYell);
		FT.DrawString(120, Winsys.resolution.height - 50, windstr);
		Winsys.endSFML();
	}
}

void DrawFps() {
	const  int   maxFrames = 50;
	static int   numFrames = 0;
	static float averagefps = 0;
	static float sumTime = 0;

	if (!param.display_fps)
		return;

	if (numFrames >= maxFrames) {
		averagefps = 1 / sumTime * maxFrames;
		numFrames = 0;
		sumTime = 0;
	} else {
		sumTime += g_game.time_step;
		numFrames++;
	}
	if (averagefps < 1) return;

	std::string fpsstr = Int_StrN((int)averagefps);
	if (param.use_papercut_font < 2) {
		Tex.DrawNumStr(fpsstr, (Winsys.resolution.width - 60) / 2, 10, 1, colWhite);
	} else {
		Winsys.beginSFML();
		if (averagefps >= 35)
			FT.SetColor(colWhite);
		else
			FT.SetColor(colRed);
		FT.DrawString(-1, 3, fpsstr);
		Winsys.endSFML();
	}
}

void DrawPercentBar(float fact, float x, float y) {
	Tex.BindTex(T_ENERGY_MASK);
	glColor4f(1.0, 1.0, 1.0, 1.0);

	const GLfloat tex[] = {
		0, 1,
		1, 1,
		1, 1 - fact,
		0, 1 - fact
	};
	const GLfloat vtx[] = {
		x, y,
		x + 32, y,
		x + 32, y + fact * 128,
		x, y + fact * 128
	};

	glEnableClientState(GL_VERTEX_ARRAY);
	glEnableClientState(GL_TEXTURE_COORD_ARRAY);

	glVertexPointer(2, GL_FLOAT, 0, vtx);
	glTexCoordPointer(2, GL_FLOAT, 0, tex);
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

	glDisableClientState(GL_TEXTURE_COORD_ARRAY);
	glDisableClientState(GL_VERTEX_ARRAY);
}

void DrawCoursePosition(const CControl *ctrl) {
	double fact = ctrl->cpos.z / Course.GetPlayDimensions().y;
	if (fact > 1.0) fact = 1.0;
	glEnable(GL_TEXTURE_2D);
	DrawPercentBar(-fact, Winsys.resolution.width - 48, 280-128);
	Tex.Draw(T_MASK_OUTLINE, Winsys.resolution.width - 48, Winsys.resolution.height - 280, 1.0);
}

// Forward declarations for modern slanted racing HUD
static void DrawSpeedLines(float top_y, float height, double speed_kmh, int seed);
static void DrawCalloutBanner(const CControl *ctrl, float top_y, float height);
static void DrawVectorHerring(float cx, float cy, float scale);
static std::string FormatRaceTime(double t);

static void DrawSlantedSpeedModule(float modX, float modY, float modW, float modH,
                                   double speed_kmh, double jump_amt) {
	float slant = 14.f;
	DrawSlantedPlate(modX, modY, modW, modH, slant,
	                 sf::Color(14, 32, 66, 224), sf::Color(7, 16, 34, 236),
	                 sf::Color(125, 210, 255, 195), 2.0f, 32);

	unsigned int spFont = (unsigned int)clamp(24.f, modH * 0.48f, 44.f);
	sf::Color spNumCol = (speed_kmh > 105.0) ? sf::Color(255, 224, 110) : sf::Color(255, 255, 255);
	DrawArcadeText(Int_StrN((int)speed_kmh, 3), modX + slant + 10.f, modY + 2.f,
	               spFont, spNumCol, true, false, 2.2f);

	unsigned int unitFont = (unsigned int)clamp(11.f, modH * 0.19f, 16.f);
	DrawArcadeText("KM/H", modX + modW - unitFont * 3.8f, modY + spFont * 0.42f,
	               unitFont, sf::Color(125, 214, 255), true, false, 1.4f);

	// Slanted segmented speed gauge bar
	float barX = modX + 14.f;
	float barW = modW - 34.f;
	float spBarY = modY + modH - 25.f;
	float spFrac = (float)clamp(0.0, speed_kmh / 145.0, 1.0);
	DrawSlantedPlate(barX, spBarY, barW, 8.f, 4.f,
	                 sf::Color(18, 30, 52, 235), sf::Color(12, 22, 40, 240),
	                 sf::Color(120, 180, 230, 80), 1.f, 0);

	if (spFrac > 0.01f) {
		sf::Color spTop = (speed_kmh > 105.0) ? sf::Color(255, 112, 92)
		                : (speed_kmh > 65.0)  ? sf::Color(255, 222, 96)
		                                      : sf::Color(86, 238, 148);
		sf::Color spBot = (speed_kmh > 105.0) ? sf::Color(215, 42, 42)
		                : (speed_kmh > 65.0)  ? sf::Color(232, 152, 24)
		                                      : sf::Color(32, 178, 92);
		DrawSlantedPlate(barX, spBarY, std::max(8.f, barW * spFrac), 8.f, 4.f,
		                 spTop, spBot, sf::Color::Transparent, 0.f, 48);
	}

	// Slanted electric-cyan jump energy bar right underneath
	float jpBarY = modY + modH - 13.f;
	float jpFrac = (float)clamp(0.0, jump_amt, 1.0);
	DrawSlantedPlate(barX - 3.f, jpBarY, barW, 6.f, 3.f,
	                 sf::Color(16, 28, 48, 230), sf::Color(10, 18, 34, 240),
	                 sf::Color(100, 170, 220, 70), 1.f, 0);
	if (jpFrac > 0.01f) {
		DrawSlantedPlate(barX - 3.f, jpBarY, std::max(6.f, barW * jpFrac), 6.f, 3.f,
		                 sf::Color(115, 228, 255), sf::Color(32, 146, 236),
		                 sf::Color::Transparent, 0.f, 55);
	}
}

// -------------------------------------------------------
//   Modern Slanted 1-Player Racing HUD
// -------------------------------------------------------
void DrawHud(const CControl *ctrl) {
	if (!param.show_hud)
		return;

	double speed_kmh = ctrl->cvel.Length() * 3.6;
	float W = (float)Winsys.resolution.width;
	float H = (float)Winsys.resolution.height;
	float pad = 16.f;

	Setup2dScene();
	Winsys.beginSFML();

	DrawSpeedLines(0.f, H, speed_kmh, 0);
	DrawCalloutBanner(ctrl, 0.f, H);

	unsigned int fsize = (unsigned int)clamp(18.f, H * 0.036f, 30.f);
	float pillH = fsize * 1.65f;

	// 1. Top-Left Slanted Timer Plate
	float tW = fsize * 9.0f;
	sf::Color timeCol = colWhite;
	double shownTime = g_game.time;
	if (g_game.game_type == CUPRACING) {
		if (g_game.time < g_game.race->time.z)      { shownTime = g_game.race->time.z - g_game.time; timeCol = colGold; }
		else if (g_game.time < g_game.race->time.y) { shownTime = g_game.race->time.y - g_game.time; timeCol = colSilver; }
		else if (g_game.time < g_game.race->time.x) { shownTime = g_game.race->time.x - g_game.time; timeCol = colBronze; }
		else                                        { shownTime = g_game.time; timeCol = colLRed; }
	}
	DrawSlantedPlate(pad, pad, tW, pillH, 12.f,
	                 sf::Color(14, 34, 68, 222), sf::Color(7, 16, 36, 235),
	                 sf::Color(56, 189, 248, 215), 2.0f, 34);
	DrawArcadeText("TIME", pad + 20.f, pad + (pillH - fsize * 0.8f) * 0.5f,
	               (unsigned int)(fsize * 0.65f), sf::Color(148, 214, 255), true, false, 1.4f);
	DrawArcadeText(FormatRaceTime(shownTime), pad + 24.f + fsize * 2.5f, pad + (pillH - fsize * 1.22f) * 0.5f,
	               fsize, timeCol, true, false, 2.0f);

	// 2. Top-Right Slanted Herring Counter Plate
	float hW = fsize * 5.6f;
	float hX = W - hW - pad;
	DrawSlantedPlate(hX, pad, hW, pillH, 12.f,
	                 sf::Color(16, 34, 68, 222), sf::Color(8, 16, 36, 235),
	                 sf::Color(254, 215, 78, 225), 2.0f, 36);
	DrawVectorHerring(hX + 34.f, pad + pillH * 0.5f, clamp(0.85f, fsize / 22.f, 1.3f));
	DrawArcadeText(Int_StrN(g_game.herring, 3), hX + 60.f, pad + (pillH - fsize * 1.22f) * 0.5f,
	               fsize, sf::Color(254, 224, 96), true, false, 2.0f);

	// 3. Bottom-Right Slanted Turbo Speedometer & Jump Charge
	float modW = clamp(185.f, W * 0.17f, 250.f);
	float modH = clamp(74.f, H * 0.115f, 98.f);
	DrawSlantedSpeedModule(W - modW - pad, H - modH - pad, modW, modH, speed_kmh, ctrl->jump_amt);

	// 4. Right-Edge Sleek Course Progress Bar
	float barH = clamp(140.f, H * 0.28f, 240.f);
	float barX = W - 26.f;
	float barY = (H - barH) * 0.5f;
	sf::RectangleShape track(sf::Vector2f(8.f, barH));
	track.setPosition(barX, barY);
	track.setFillColor(sf::Color(10, 20, 38, 200));
	track.setOutlineThickness(1.5f);
	track.setOutlineColor(sf::Color(254, 215, 78, 185));
	Winsys.draw(track);

	double play_len = std::max(1.0, Course.GetPlayDimensions().y);
	float prog = (float)clamp(0.0, -ctrl->cpos.z / play_len, 1.0);
	sf::CircleShape dot(6.5f);
	dot.setFillColor(sf::Color(56, 189, 248));
	dot.setOutlineThickness(1.8f);
	dot.setOutlineColor(colWhite);
	dot.setPosition(barX - 2.5f, barY + prog * barH - 6.5f);
	Winsys.draw(dot);

	Winsys.endSFML();

	if (param.display_fps) {
		ScopedRenderMode rm(TEXFONT);
		DrawFps();
	}
}

// -------------------------------------------------------
//   Horizontal Split-Screen HUD (P1 top, P2 bottom)
// -------------------------------------------------------
static std::string FormatRaceTime(double t) {
	int min, sec, hundr;
	GetTimeComponents(t, &min, &sec, &hundr);
	return Int_StrN(min, 2) + ":" + Int_StrN(sec, 2) + "." + Int_StrN(hundr, 2);
}

static void DrawVectorHerring(float cx, float cy, float scale) {
	// Sleek modern stylized golden-cyan fish icon (body + forked tail)
	sf::ConvexShape body;
	body.setPointCount(4);
	body.setPoint(0, sf::Vector2f(cx + 14.f * scale, cy));
	body.setPoint(1, sf::Vector2f(cx + 1.f * scale, cy - 8.f * scale));
	body.setPoint(2, sf::Vector2f(cx - 11.f * scale, cy));
	body.setPoint(3, sf::Vector2f(cx + 1.f * scale, cy + 8.f * scale));
	body.setFillColor(sf::Color(115, 214, 250));
	body.setOutlineThickness(1.5f);
	body.setOutlineColor(sf::Color(255, 222, 102));
	Winsys.draw(body);

	sf::ConvexShape tail;
	tail.setPointCount(3);
	tail.setPoint(0, sf::Vector2f(cx - 9.f * scale, cy));
	tail.setPoint(1, sf::Vector2f(cx - 18.f * scale, cy - 7.f * scale));
	tail.setPoint(2, sf::Vector2f(cx - 18.f * scale, cy + 7.f * scale));
	tail.setFillColor(sf::Color(255, 214, 82));
	Winsys.draw(tail);

	sf::CircleShape eye(2.f * scale);
	eye.setFillColor(sf::Color(12, 22, 38));
	eye.setPosition(cx + 6.f * scale, cy - 3.f * scale);
	Winsys.draw(eye);
}

static void DrawSpeedLines(float top_y, float height, double speed_kmh, int seed) {
	if (speed_kmh < 85.0) return;
	float intensity = (float)clamp(0.0, (speed_kmh - 85.0) / 55.0, 1.0);
	float W = (float)Winsys.resolution.width;
	float cy = top_y + height * 0.5f;

	for (int i = 0; i < 10; i++) {
		float side = (i % 2 == 0) ? -1.f : 1.f;
		int idx = i / 2;
		float phase = std::fmod((float)g_game.time * (7.5f + idx * 1.3f) + idx * 0.37f + seed * 0.53f, 1.0f);
		float yNorm = ((idx + 0.5f) / 5.0f) * 2.0f - 1.0f; // -0.8 .. +0.8
		float edgeY = cy + yNorm * height * 0.42f;
		float len = (45.f + 95.f * intensity) * (0.65f + 0.35f * phase);
		float edgeX = (side < 0.f) ? (W * (0.01f + 0.055f * (1.f - phase)))
		                           : (W * (0.99f - 0.055f * (1.f - phase)));
		float angle = (side < 0.f ? 1.f : -1.f) * yNorm * 16.f;
		sf::Uint8 alpha = (sf::Uint8)(intensity * (1.f - phase) * 95.f);

		sf::RectangleShape streak(sf::Vector2f(len, 2.2f));
		streak.setOrigin(side < 0.f ? 0.f : len, 1.1f);
		streak.setPosition(edgeX, edgeY);
		streak.setRotation(angle);
		streak.setFillColor(sf::Color(225, 245, 255, alpha));
		Winsys.draw(streak);
	}
}

static void DrawCalloutBanner(const CControl *ctrl, float top_y, float height) {
	if (!ctrl || ctrl->callout_timer <= 0.f || ctrl->callout_text.empty()) return;

	float fade = clamp(0.f, ctrl->callout_timer / 0.35f, 1.f);
	sf::Uint8 a = (sf::Uint8)(fade * 255.f);

	bool isGo = (ctrl->callout_text == "GO!");
	unsigned int fsize = (unsigned int)clamp(isGo ? 36.f : 22.f,
	                                         height * (isGo ? 0.16f : 0.09f),
	                                         isGo ? 68.f : 42.f);
	sf::Text meas(ctrl->callout_text, FT.getCurrentFont(), fsize);
	meas.setStyle(sf::Text::Bold | sf::Text::Italic);
	float tw = meas.getLocalBounds().width;
	float cx = (float)Winsys.resolution.width * 0.5f;
	float cy = top_y + height * (isGo ? 0.32f : 0.22f) - (1.f - fade) * 14.f;

	float padX = 34.f;
	float bh = fsize * 1.32f + 14.f;
	float bw = tw + padX * 2.f;
	DrawSlantedPlate(cx - bw * 0.5f, cy - 7.f, bw, bh, 16.f,
	                 sf::Color(16, 40, 82, (sf::Uint8)(fade * 228.f)),
	                 sf::Color(8, 18, 38, (sf::Uint8)(fade * 240.f)),
	                 sf::Color(ctrl->callout_color.r, ctrl->callout_color.g, ctrl->callout_color.b, a),
	                 2.6f, (sf::Uint8)(fade * 48.f));

	sf::Color txtCol(ctrl->callout_color.r, ctrl->callout_color.g, ctrl->callout_color.b, a);
	DrawArcadeText(ctrl->callout_text, cx, cy, fsize, txtCol, true, true, 2.5f);
}

static void DrawSplitPlayerOverlay(const CControl *ctrl, const CControl *other,
                                   int half_top_y, int half_height,
                                   const char *label, const sf::Color& badge_col,
                                   float finish_countdown) {
	int W = (int)Winsys.resolution.width;
	double speed_kmh = ctrl->cvel.Length() * 3.6;

	// Determine live placement (1ST or 2ND)
	bool is_first = true;
	if (ctrl->finished && other->finished) {
		is_first = (ctrl->finish_time <= other->finish_time);
	} else if (ctrl->finished) {
		is_first = true;
	} else if (other->finished) {
		is_first = false;
	} else {
		is_first = (-ctrl->cpos.z >= -other->cpos.z);
	}

	// Render razor-sharp modern vector HUD via SFML
	Winsys.beginSFML();

	// 0. Subtle high-speed anime/arcade edge lines + dynamic callout banners
	DrawSpeedLines((float)half_top_y, (float)half_height, speed_kmh, ctrl->player_idx);
	DrawCalloutBanner(ctrl, (float)half_top_y, (float)half_height);

	unsigned int fsize = (unsigned int)clamp(15.f, half_height * 0.064f, 26.f);
	float pad = 12.f;

	// 1. Top-Left Slanted Racing Rank + Timer Plate: [P1] [1ST] [00:00.00]
	float pillH = fsize * 1.72f;
	float pillW = fsize * 13.0f;
	float topY = (float)half_top_y + 10.f;
	DrawSlantedPlate(pad, topY, pillW, pillH, 12.f,
	                 sf::Color(14, 32, 66, 224), sf::Color(7, 16, 36, 236),
	                 badge_col, 2.2f, 34);

	// Slanted player-color stripe on left
	sf::ConvexShape stripe(4);
	stripe.setPoint(0, sf::Vector2f(pad + 14.f, topY + 2.f));
	stripe.setPoint(1, sf::Vector2f(pad + 21.f, topY + 2.f));
	stripe.setPoint(2, sf::Vector2f(pad + 10.f, topY + pillH - 2.f));
	stripe.setPoint(3, sf::Vector2f(pad + 3.f, topY + pillH - 2.f));
	stripe.setFillColor(badge_col);
	Winsys.draw(stripe);

	DrawArcadeText(label, pad + 26.f, topY + (pillH - fsize * 1.2f) * 0.5f,
	               fsize, badge_col, true, false, 1.8f);

	// Glowing metallic 1ST (gold) / 2ND (chrome) mini-plate inside
	float rkX = pad + 26.f + fsize * 2.15f;
	float rkW = fsize * 2.85f;
	DrawSlantedPlate(rkX, topY + 4.f, rkW, pillH - 8.f, 8.f,
	                 is_first ? sf::Color(238, 178, 28, 248) : sf::Color(96, 114, 138, 235),
	                 is_first ? sf::Color(166, 102, 12, 252) : sf::Color(54, 68, 88, 245),
	                 sf::Color(255, 255, 255, 175), 1.4f, 48);
	DrawArcadeText(is_first ? "1ST" : "2ND", rkX + rkW * 0.5f, topY + (pillH - fsize * 1.15f) * 0.5f,
	               (unsigned int)(fsize * 0.92f),
	               is_first ? sf::Color(255, 252, 224) : sf::Color(236, 244, 252), true, true, 1.8f);

	double shown_time = ctrl->finished ? ctrl->finish_time : g_game.time;
	DrawArcadeText(FormatRaceTime(shown_time), rkX + rkW + 12.f, topY + (pillH - fsize * 1.2f) * 0.5f,
	               fsize, ctrl->finished ? sf::Color(74, 222, 128) : sf::Color(255, 255, 255), true, false, 1.8f);

	// 2. Top-Right Slanted Golden Herring Counter Plate
	float hPillW = fsize * 5.6f;
	float hPillX = (float)W - hPillW - pad;
	DrawSlantedPlate(hPillX, topY, hPillW, pillH, 12.f,
	                 sf::Color(16, 34, 68, 224), sf::Color(8, 16, 36, 236),
	                 sf::Color(254, 215, 78, 225), 2.0f, 36);

	DrawVectorHerring(hPillX + 32.f, topY + pillH * 0.5f, clamp(0.75f, fsize / 22.f, 1.15f));
	DrawArcadeText(Int_StrN(ctrl->herring, 3), hPillX + 56.f, topY + (pillH - fsize * 1.2f) * 0.5f,
	               fsize, sf::Color(254, 224, 96), true, false, 2.0f);

	// 3. Bottom-Right Slanted Turbo Speedometer & Jump Charge Module
	float modW = clamp(165.f, (float)W * 0.155f, 235.f);
	float modH = clamp(66.f, half_height * 0.185f, 88.f);
	float modX = (float)W - modW - pad;
	float modY = (float)(half_top_y + half_height) - modH - 10.f;
	DrawSlantedSpeedModule(modX, modY, modW, modH, speed_kmh, ctrl->jump_amt);

	// 4. Slanted Status Banner (FINISHED or countdown)
	if (ctrl->finished) {
		unsigned int bsize = (unsigned int)clamp(22.f, half_height * 0.095f, 38.f);
		float bw = bsize * 7.2f;
		float bh = bsize * 1.45f;
		float by = (float)half_top_y + half_height * 0.13f;
		DrawSlantedPlate((W - bw) * 0.5f, by, bw, bh, 14.f,
		                 sf::Color(232, 168, 24, 240), sf::Color(158, 96, 12, 248),
		                 sf::Color(255, 248, 198, 255), 2.5f, 54);
		DrawArcadeText("FINISHED!", W * 0.5f, by + (bh - bsize * 1.2f) * 0.5f,
		               bsize, sf::Color(255, 252, 224), true, true, 2.4f);
	} else if (finish_countdown > 0.f) {
		unsigned int bsize = (unsigned int)clamp(18.f, half_height * 0.085f, 34.f);
		std::string cd = "HURRY!  " + Int_StrN((int)std::ceil(finish_countdown)) + "s";
		float bw = bsize * 7.6f;
		float bh = bsize * 1.45f;
		float by = (float)half_top_y + half_height * 0.13f;
		DrawSlantedPlate((W - bw) * 0.5f, by, bw, bh, 14.f,
		                 sf::Color(210, 42, 48, 238), sf::Color(136, 18, 26, 246),
		                 sf::Color(254, 215, 78, 255), 2.4f, 45);
		DrawArcadeText(cd, W * 0.5f, by + (bh - bsize * 1.2f) * 0.5f,
		               bsize, sf::Color(255, 250, 224), true, true, 2.2f);
	}

	Winsys.endSFML();
}

void DrawSplitScreenHud(const CControl *ctrl1, const CControl *ctrl2, float finish_countdown) {
	int W = (int)Winsys.resolution.width;
	int H = (int)Winsys.resolution.height;
	int half_h = H / 2;

	Setup2dScene();

	// Crisp alpine champagne-gold & midnight horizontal divider bar between P1 (top) and P2 (bottom)
	Winsys.beginSFML();
	sf::RectangleShape divider(sf::Vector2f((float)W, 4.f));
	divider.setPosition(0.f, (float)half_h - 2.f);
	divider.setFillColor(sf::Color(10, 20, 38, 245));
	divider.setOutlineThickness(1.2f);
	divider.setOutlineColor(sf::Color(252, 214, 102, 215));
	Winsys.draw(divider);

	// Shared course progress bar on left-center edge showing both P1 and P2 positions
	if (param.show_hud) {
		float bar_x = 18.f;
		float bar_h = clamp(120.f, H * 0.34f, 260.f);
		float bar_y = (H - bar_h) * 0.5f;
		sf::RectangleShape track(sf::Vector2f(8.f, bar_h));
		track.setPosition(bar_x, bar_y);
		track.setFillColor(sf::Color(10, 20, 38, 195));
		track.setOutlineThickness(1.5f);
		track.setOutlineColor(sf::Color(252, 214, 102, 180));
		Winsys.draw(track);

		double play_len = std::max(1.0, Course.GetPlayDimensions().y);
		float p1_prog = (float)clamp(0.0, -ctrl1->cpos.z / play_len, 1.0);
		float p2_prog = (float)clamp(0.0, -ctrl2->cpos.z / play_len, 1.0);

		sf::CircleShape dot1(6.f);
		dot1.setFillColor(sf::Color(56, 189, 248));
		dot1.setOutlineThickness(1.5f);
		dot1.setOutlineColor(colWhite);
		dot1.setPosition(bar_x - 2.f, bar_y + p1_prog * bar_h - 6.f);
		Winsys.draw(dot1);

		sf::CircleShape dot2(6.f);
		dot2.setFillColor(sf::Color(251, 146, 60));
		dot2.setOutlineThickness(1.5f);
		dot2.setOutlineColor(colWhite);
		dot2.setPosition(bar_x - 2.f, bar_y + p2_prog * bar_h - 6.f);
		Winsys.draw(dot2);
	}
	Winsys.endSFML();

	if (!param.show_hud)
		return;

	static const sf::Color colP1(56, 189, 248);  // Glacier cyan
	static const sf::Color colP2(251, 146, 60);  // Warm holiday amber

	DrawSplitPlayerOverlay(ctrl1, ctrl2, 0, half_h, "P1", colP1, finish_countdown);
	DrawSplitPlayerOverlay(ctrl2, ctrl1, half_h, H - half_h, "P2", colP2, finish_countdown);

	{
		ScopedRenderMode rm(TEXFONT);
		DrawFps();
	}
}
