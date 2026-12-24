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

#include <sys/stat.h>

#include "winsys.h"
#include "course.h"
#include "game_ctrl.h"
#include "score.h"
#include "ogl.h"
#include "models3d.h"
#include "shaders.h"
#include "translation.h"
#include <iostream>

TVector2i cursor_pos(0, 0);

CWinsys Winsys;

CWinsys::CWinsys()
	: numJoysticks(0)
	, sfmlRenders(false)
	, auto_resolution(800, 600)
	, scale(1.f) {
	playerJoyId[0] = -1;
	playerJoyId[1] = -1;
	RefreshJoysticks();

	sf::VideoMode desktopMode = sf::VideoMode::getDesktopMode();
	resolutions[0] = TScreenRes(desktopMode.width, desktopMode.height);
	resolutions[1] = TScreenRes(800, 600);
	resolutions[2] = TScreenRes(1024, 768);
	resolutions[3] = TScreenRes(1152, 864);
	resolutions[4] = TScreenRes(1280, 960);
	resolutions[5] = TScreenRes(1280, 1024);
	resolutions[6] = TScreenRes(1360, 768);
	resolutions[7] = TScreenRes(1400, 1050);
	resolutions[8] = TScreenRes(1440, 900);
	resolutions[9] = TScreenRes(1680, 1050);
}

const TScreenRes& CWinsys::GetResolution(std::size_t idx) const {
	if (idx >= NUM_RESOLUTIONS || (idx == 0 && !param.fullscreen)) return auto_resolution;
	return resolutions[idx];
}

std::string CWinsys::GetResName(std::size_t idx) const {
	if (idx >= NUM_RESOLUTIONS) return "800 x 600";
	if (idx == 0) return (Trans.Text(110));
	std::string line = Int_StrN(resolutions[idx].width);
	line += " x " + Int_StrN(resolutions[idx].height);
	return line;
}

float CWinsys::CalcScreenScale() const {
	if (resolution.height < 768) return 0.78f;
	else return (resolution.height / 768.f);
}

void CWinsys::SetupVideoMode(const TScreenRes& res) {
	int bpp = 32;
	switch (param.bpp_mode) {
		case 16:
		case 32:
			bpp = param.bpp_mode;
			break;
		case 0:
		default:
			param.bpp_mode = 0;
			bpp = sf::VideoMode::getDesktopMode().bitsPerPixel;
			break;
	}
	sf::Uint32 style = sf::Style::Close | sf::Style::Titlebar;
	if (param.fullscreen)
		style |= sf::Style::Fullscreen;

	resolution = res;

	ResetRenderMode();
	Models3D.Reset();
	Shaders.Shutdown();

#ifdef USE_STENCIL_BUFFER
	unsigned int stencilBits = 8;
#else
	unsigned int stencilBits = 0;
#endif
	sf::ContextSettings ctx(24, stencilBits, 8, 2, 1);
	window.create(sf::VideoMode(resolution.width, resolution.height, bpp), WINDOW_TITLE, style, ctx);
	if (window.getSettings().antialiasingLevel == 0) {
		sf::ContextSettings ctx4(24, stencilBits, 4, 2, 1);
		window.create(sf::VideoMode(resolution.width, resolution.height, bpp), WINDOW_TITLE, style, ctx4);
	}
	glEnable(0x809D); // GL_MULTISAMPLE for razor-smooth hardware MSAA on all diagonals & circles!
	Message("Hardware MSAA level: ", Int_StrN((int)window.getSettings().antialiasingLevel));
	if (param.framerate)
		window.setFramerateLimit(param.framerate);
#ifdef _WIN32
#ifdef UNICODE
	HICON icon = LoadIcon(GetModuleHandle(NULL), (LPCWSTR)IDI_APPLICATION);
#else
	HICON icon = LoadIcon(GetModuleHandle(NULL), (LPCSTR)IDI_APPLICATION);
#endif
	SendMessageW(window.getSystemHandle(), WM_SETICON, ICON_BIG, (LPARAM)icon);
	SendMessageW(window.getSystemHandle(), WM_SETICON, ICON_SMALL, (LPARAM)icon);
#endif

	scale = CalcScreenScale();
	if (param.use_quad_scale) scale = std::sqrt(scale);
}

void CWinsys::SetupVideoMode(std::size_t idx) {
	SetupVideoMode(GetResolution(idx));
}

void CWinsys::SetupVideoMode(int width, int height) {
	SetupVideoMode(TScreenRes(width, height));
}

void CWinsys::Init() {
	SetupVideoMode(GetResolution(param.res_type));
}

void CWinsys::KeyRepeat(bool repeat) {
	window.setKeyRepeatEnabled(repeat);
}

static bool IsValidGamepad(unsigned int i) {
	if (!sf::Joystick::isConnected(i)) return false;
	return sf::Joystick::getButtonCount(i) >= 6 &&
	       sf::Joystick::hasAxis(i, sf::Joystick::X) &&
	       sf::Joystick::hasAxis(i, sf::Joystick::Y);
}

void CWinsys::RefreshJoysticks() {
	sf::Joystick::update();
	// Keep existing assignments if still connected
	for (int p = 0; p < 2; p++) {
		if (playerJoyId[p] >= 0 && !IsValidGamepad((unsigned int)playerJoyId[p])) {
			playerJoyId[p] = -1;
		}
	}
	// Assign newly connected valid gamepads to free player slots
	numJoysticks = 0;
	for (unsigned int i = 0; i < sf::Joystick::Count; i++) {
		if (IsValidGamepad(i)) {
			numJoysticks++;
			if ((int)i == playerJoyId[0] || (int)i == playerJoyId[1])
				continue;
			if (playerJoyId[0] < 0)
				playerJoyId[0] = (int)i;
			else if (playerJoyId[1] < 0)
				playerJoyId[1] = (int)i;
		}
	}
}

int CWinsys::GetPlayerForJoystick(unsigned int joyId) {
	if ((int)joyId == playerJoyId[0]) return 0;
	if ((int)joyId == playerJoyId[1]) return 1;
	RefreshJoysticks();
	if ((int)joyId == playerJoyId[0]) return 0;
	if ((int)joyId == playerJoyId[1]) return 1;
	return -1;
}

int CWinsys::GetJoystickForPlayer(int player) const {
	if (player < 0 || player > 1) return -1;
	return playerJoyId[player];
}

void CWinsys::Quit() {
	Score.SaveHighScore();
	SaveMessages();
	if (g_game.argument < 1) Players.SavePlayers();
	window.close();
}

void CWinsys::Terminate() {
	Quit();
	std::exit(0);
}

void CWinsys::PrintJoystickInfo() const {
	if (numJoysticks == 0) {
		std::cout << "No joystick found\n";
		return;
	}
	std::cout << '\n';
	for (unsigned int i = 0; i < numJoysticks; i++) {
		std::cout << "Joystick " << i << '\n';
		int buttons = sf::Joystick::getButtonCount(i);
		std::cout << "Joystick has " << buttons << " button" << (buttons == 1 ? "" : "s") << '\n';
		std::cout << "Axes: ";
		if (sf::Joystick::hasAxis(i, sf::Joystick::R)) std::cout << "R ";
		if (sf::Joystick::hasAxis(i, sf::Joystick::U)) std::cout << "U ";
		if (sf::Joystick::hasAxis(i, sf::Joystick::V)) std::cout << "V ";
		if (sf::Joystick::hasAxis(i, sf::Joystick::X)) std::cout << "X ";
		if (sf::Joystick::hasAxis(i, sf::Joystick::Y)) std::cout << "Y ";
		if (sf::Joystick::hasAxis(i, sf::Joystick::Z)) std::cout << "Z ";
		std::cout << '\n';
	}
}

void CWinsys::TakeScreenshot() const {
	sf::Texture tex;
	tex.create(window.getSize().x, window.getSize().y);
	tex.update(window);
	sf::Image img = tex.copyToImage();

	std::string path = param.screenshot_dir;

#if !defined (OS_WIN32_MINGW) && !defined (OS_WIN32_MSC)
	const char *cpath = path.c_str();

	if (!DirExists(cpath)) {
		mkdir(cpath, 0775);
	}
#endif /* WIN32 */

	path += SEP;
	path += g_game.course->dir;
	path += '_';
	path += GetTimeString();

	path += SCREENSHOT_FORMAT;
	img.saveToFile(path);
}
