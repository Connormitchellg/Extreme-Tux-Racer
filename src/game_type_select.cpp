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

#include "game_type_select.h"
#include "audio.h"
#include "ogl.h"
#include "textures.h"
#include "gui.h"
#include "particles.h"
#include "font.h"
#include "spx.h"
#include "credits.h"
#include "translation.h"
#include "event_select.h"
#include "race_select.h"
#include "char_select.h"
#include "config_screen.h"
#include "help.h"
#include "score.h"
#include "winsys.h"
#include <algorithm>

CGameTypeSelect GameTypeSelect;

static TTextButton* textbuttons[8];
static sf::Sprite logo;

void EnterPractice() {
	g_game.splitscreen = false;
	g_game.game_type = PRACTICING;
	State::manager.RequestEnterState(RaceSelect);
}

void EnterSplitScreen() {
	g_game.splitscreen = true;
	g_game.game_type = SPLITSCREEN;
	State::manager.RequestEnterState(CharSelect);
}

void QuitGameType() {
	if (textbuttons[0]->focussed())
		EnterSplitScreen();
	if (textbuttons[1]->focussed()) {
		g_game.splitscreen = false;
		State::manager.RequestEnterState(EventSelect);
	}
	if (textbuttons[2]->focussed())
		EnterPractice();
	if (textbuttons[3]->focussed())
		State::manager.RequestEnterState(GameConfig);
	if (textbuttons[4]->focussed())
		State::manager.RequestEnterState(Score);
	if (textbuttons[5]->focussed())
		State::manager.RequestEnterState(Help);
	if (textbuttons[6]->focussed())
		State::manager.RequestEnterState(Credits);
	if (textbuttons[7]->focussed())
		State::manager.RequestQuit();
}

void CGameTypeSelect::Mouse(int button, int state, int x, int y) {
	if (state == 1) {
		ClickGUI(x, y);
		QuitGameType();
	}
}

void CGameTypeSelect::Keyb(sf::Keyboard::Key key, bool release, int x, int y) {
	if (release) return;

	switch (key) {
		case sf::Keyboard::U:
			param.ui_snow = !param.ui_snow;
			break;
		case sf::Keyboard::Escape:
			State::manager.RequestQuit();
			break;
		case sf::Keyboard::Return:
			QuitGameType();
			break;
		case sf::Keyboard::W:
			DecreaseFocus();
			break;
		case sf::Keyboard::S:
			IncreaseFocus();
			break;
		default:
			KeyGUI(key, release);
			break;
	}
}

void CGameTypeSelect::Motion(int x, int y) {
	MouseMoveGUI(x, y);

	if (param.ui_snow) push_ui_snow(cursor_pos);
}

// ====================================================================

void CGameTypeSelect::Enter() {
	Winsys.ShowCursor(!param.ice_cursor);
	Winsys.RefreshJoysticks();

	ResetGUI();
	int top = AutoYPosN(34);
	unsigned int siz = FT.AutoSizeN(4);
	int dist = (int)(siz * 1.65f);
	textbuttons[0] = AddTextButton("2P Split-Screen", CENTER, top, siz);
	textbuttons[1] = AddTextButton(Trans.Text(1), CENTER, top + dist, siz);
	textbuttons[2] = AddTextButton(Trans.Text(2), CENTER, top + dist * 2, siz);
	textbuttons[3] = AddTextButton(Trans.Text(3), CENTER, top + dist * 3, siz);
	textbuttons[4] = AddTextButton(Trans.Text(62), CENTER, top + dist * 4, siz);
	textbuttons[5] = AddTextButton(Trans.Text(43), CENTER, top + dist * 5, siz);
	textbuttons[6] = AddTextButton(Trans.Text(4), CENTER, top + dist * 6, siz);
	textbuttons[7] = AddTextButton(Trans.Text(5), CENTER, top + dist * 7, siz);
	SetFocus(textbuttons[0]);

	const sf::Texture& titleTex = Tex.GetSFTexture(T_TITLE);
	logo.setTexture(titleTex, true);
	float targetW = std::min((float)Winsys.resolution.width * 0.54f, 580.f * Winsys.scale);
	float sc = (titleTex.getSize().x > 0) ? (targetW / (float)titleTex.getSize().x) : Winsys.scale;
	logo.setScale(sc, sc);
	logo.setPosition(((float)Winsys.resolution.width - titleTex.getSize().x * sc) * 0.5f, (float)AutoYPosN(3));

	Music.Play(param.menu_music, true);
}

void CGameTypeSelect::Loop(float time_step) {
	ScopedRenderMode rm(GUI);
	Winsys.clear();

	DrawGUIFrame();

	if (param.ui_snow) {
		update_ui_snow(time_step);
		draw_ui_snow();
	}

	Winsys.draw(logo);
	DrawGUI();

	unsigned int joyCount = Winsys.GetConnectedJoystickCount();
	FT.AutoSizeN(2);
	float statusY = (float)AutoYPosN(89);
	if (joyCount >= 2) {
		FT.SetColor(colGreen);
		FT.DrawString(CENTER, statusY, "Xbox Controllers: " + Int_StrN((int)joyCount) + " Connected  -  Ready for 2P Split-Screen!");
	} else {
		FT.SetColor(colLBlue);
		FT.DrawString(CENTER, statusY, "Controllers: " + Int_StrN((int)joyCount) + " Connected  (Plug in 2 Xbox controllers, or WASD + Arrows)");
	}

	Winsys.SwapBuffers();
}
