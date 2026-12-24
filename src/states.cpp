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

#include "states.h"
#include "ogl.h"
#include "winsys.h"
#include "ui_sound.h"
#include <algorithm>

State::Manager State::manager(Winsys);

// Default menu gamepad navigation (works across all menus with Xbox controllers)
void State::Jaxis(unsigned int joyId, sf::Joystick::Axis axis, float value) {
	static int stick_x_dir[sf::Joystick::Count] = {};
	static int stick_y_dir[sf::Joystick::Count] = {};
	static int pov_x_dir[sf::Joystick::Count] = {};
	static int pov_y_dir[sf::Joystick::Count] = {};

	if (joyId >= sf::Joystick::Count) return;

	const float hi = 0.55f;
	const float lo = 0.30f;

	if (axis == sf::Joystick::X) {
		if (value < -hi && stick_x_dir[joyId] != -1) {
			stick_x_dir[joyId] = -1;
			State::manager.gamepad_active = true;
			UiSound.PlayMove();
			Keyb(sf::Keyboard::Left, false, 0, 0);
		} else if (value > hi && stick_x_dir[joyId] != 1) {
			stick_x_dir[joyId] = 1;
			State::manager.gamepad_active = true;
			UiSound.PlayMove();
			Keyb(sf::Keyboard::Right, false, 0, 0);
		} else if (value > -lo && value < lo) {
			stick_x_dir[joyId] = 0;
		}
	} else if (axis == sf::Joystick::Y) {
		if (value < -hi && stick_y_dir[joyId] != -1) {
			stick_y_dir[joyId] = -1;
			State::manager.gamepad_active = true;
			UiSound.PlayMove();
			Keyb(sf::Keyboard::Up, false, 0, 0);
		} else if (value > hi && stick_y_dir[joyId] != 1) {
			stick_y_dir[joyId] = 1;
			State::manager.gamepad_active = true;
			UiSound.PlayMove();
			Keyb(sf::Keyboard::Down, false, 0, 0);
		} else if (value > -lo && value < lo) {
			stick_y_dir[joyId] = 0;
		}
	} else if (axis == sf::Joystick::PovX) {
		if (value < -0.5f && pov_x_dir[joyId] != -1) {
			pov_x_dir[joyId] = -1;
			State::manager.gamepad_active = true;
			UiSound.PlayMove();
			Keyb(sf::Keyboard::Left, false, 0, 0);
		} else if (value > 0.5f && pov_x_dir[joyId] != 1) {
			pov_x_dir[joyId] = 1;
			State::manager.gamepad_active = true;
			UiSound.PlayMove();
			Keyb(sf::Keyboard::Right, false, 0, 0);
		} else if (value > -0.25f && value < 0.25f) {
			pov_x_dir[joyId] = 0;
		}
	} else if (axis == sf::Joystick::PovY) {
#ifdef _WIN32
		float yv = -value; // On Windows SFML, PovY +100 is up
#else
		float yv = value;  // On Linux/SteamOS SFML, PovY -100 is up
#endif
		if (yv < -0.5f && pov_y_dir[joyId] != -1) {
			pov_y_dir[joyId] = -1;
			State::manager.gamepad_active = true;
			UiSound.PlayMove();
			Keyb(sf::Keyboard::Up, false, 0, 0);
		} else if (yv > 0.5f && pov_y_dir[joyId] != 1) {
			pov_y_dir[joyId] = 1;
			State::manager.gamepad_active = true;
			UiSound.PlayMove();
			Keyb(sf::Keyboard::Down, false, 0, 0);
		} else if (yv > -0.25f && yv < 0.25f) {
			pov_y_dir[joyId] = 0;
		}
	}
}

void State::Jbutt(unsigned int joyId, unsigned int button, bool pressed) {
	if (!pressed) return;
	State::manager.gamepad_active = true;
	switch (button) {
		case 0: // Xbox A
		case 7: // Xbox Start
			UiSound.PlayConfirm();
			Keyb(sf::Keyboard::Return, false, 0, 0);
			break;
		case 1: // Xbox B
			UiSound.PlayBack();
			Keyb(sf::Keyboard::Escape, false, 0, 0);
			break;
		case 4: // Xbox LB
			UiSound.PlayMove();
			Keyb(sf::Keyboard::Left, false, 0, 0);
			break;
		case 5: // Xbox RB
			UiSound.PlayMove();
			Keyb(sf::Keyboard::Right, false, 0, 0);
			break;
		default:
			break;
	}
}

State::Manager::~Manager() {
	if (current)
		current->Exit();
}

void State::Manager::Run(State& entranceState) {
	current = &entranceState;
	current->Enter();
	while (!quit) {
		PollEvent();
		if (next)
			EnterNextState();
		CallLoopFunction();
	}
	current->Exit();
	previous = current;
	current = nullptr;
}

void State::Manager::RequestEnterState(State& state) {
	next = &state;
	fade_alpha = 1.0f;
}

void State::Manager::DrawFadeOverlay() {
	if (fade_alpha <= 0.005f) return;
	sf::RectangleShape veil(sf::Vector2f((float)Winsys.resolution.width, (float)Winsys.resolution.height));
	veil.setPosition(0.f, 0.f);
	veil.setFillColor(sf::Color(6, 12, 26, (sf::Uint8)(clamp(0.f, fade_alpha, 1.f) * 245.f)));
	Winsys.draw(veil);
}

void State::Manager::EnterNextState() {
	current->Exit();
	ResetRenderMode();
	DisableScissor();
	previous = current;
	current = next;
	next = nullptr;
	current->Enter();
	fade_alpha = 0.85f;
}

void State::Manager::PollEvent() {
	sf::Event event;
	sf::Keyboard::Key key;

	while (Winsys.PollEvent(event)) {
		if (!next) {
			switch (event.type) {
				case sf::Event::KeyPressed:
					key = event.key.code;
					current->Keyb(key, false, sf::Mouse::getPosition().x, sf::Mouse::getPosition().y);
					break;

				case sf::Event::KeyReleased:
					key = event.key.code;
					current->Keyb(key, true, sf::Mouse::getPosition().x, sf::Mouse::getPosition().y);
					break;

				case sf::Event::TextEntered:
					current->TextEntered(static_cast<char>(event.text.unicode));
					break;

				case sf::Event::MouseButtonPressed:
				case sf::Event::MouseButtonReleased:
					current->Mouse(event.mouseButton.button, event.type == sf::Event::MouseButtonPressed, event.mouseButton.x, event.mouseButton.y);
					break;

				case sf::Event::MouseMoved: {
					TVector2i old = cursor_pos;
					cursor_pos.x = event.mouseMove.x;
					cursor_pos.y = event.mouseMove.y;
					if (std::abs(cursor_pos.x - old.x) + std::abs(cursor_pos.y - old.y) > 4)
						gamepad_active = false;
					current->Motion(event.mouseMove.x - old.x, event.mouseMove.y - old.y);
					break;
				}

				case sf::Event::JoystickMoved: {
					float val = event.joystickMove.position / 100.f;
					current->Jaxis(event.joystickMove.joystickId, event.joystickMove.axis, val);
					break;
				}
				case sf::Event::JoystickButtonPressed:
				case sf::Event::JoystickButtonReleased:
					current->Jbutt(event.joystickButton.joystickId, event.joystickButton.button, event.type == sf::Event::JoystickButtonPressed);
					break;
				case sf::Event::JoystickConnected:
				case sf::Event::JoystickDisconnected:
					Winsys.RefreshJoysticks();
					break;

				case sf::Event::Resized:
					if (Winsys.resolution.width != event.size.width || Winsys.resolution.height != event.size.height) {
						Winsys.resolution.width = event.size.width;
						Winsys.resolution.height = event.size.height;
						Winsys.SetupVideoMode(event.size.width, event.size.height);
					}
					break;

				case sf::Event::Closed:
					quit = true;
					break;

				default:
					break;
			}
		}
	}
}

void State::Manager::CallLoopFunction() {
	check_gl_error();

	g_game.time_step = std::max(0.0001f, std::min(0.1f, timer.getElapsedTime().asSeconds()));
	timer.restart();
	if (fade_alpha > 0.f) {
		fade_alpha = std::max(0.f, fade_alpha - g_game.time_step * 4.2f);
	}
	current->Loop(g_game.time_step);
}
