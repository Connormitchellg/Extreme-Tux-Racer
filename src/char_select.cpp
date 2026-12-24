/* --------------------------------------------------------------------
EXTREME TUXRACER - 2-Player Side-by-Side Character Select Lobby

Console-style dual-controller character select screen for 2P Split-Screen.
---------------------------------------------------------------------*/

#ifdef HAVE_CONFIG_H
#include <etr_config.h>
#endif

#include "char_select.h"
#include "ogl.h"
#include "textures.h"
#include "audio.h"
#include "ui_sound.h"
#include "gui.h"
#include "particles.h"
#include "font.h"
#include "spx.h"
#include "game_ctrl.h"
#include "game_type_select.h"
#include "race_select.h"
#include "winsys.h"
#include <cmath>
#include <algorithm>
#include <cctype>

CCharSelect CharSelect;

static std::size_t p1_idx = 0;
static std::size_t p2_idx = 1;
static bool p1_ready = false;
static bool p2_ready = false;
static float p1_pop = 0.f;
static float p2_pop = 0.f;
static float lobby_time = 0.f;
static float launch_timer = -1.f;
static int axis_dir[2] = {0, 0};

// Card layout cached for mouse clicks
static sf::FloatRect cardRect[2];
static sf::FloatRect readyRect[2];
static sf::FloatRect leftArrRect[2];
static sf::FloatRect rightArrRect[2];

static std::string GetCharacterTagline(const std::string& name) {
	std::string low = name;
	for (char& c : low) c = (char)std::tolower((unsigned char)c);
	if (low.find("tux") != std::string::npos)    return "Classic Alpine Ace";
	if (low.find("trixi") != std::string::npos)  return "Speedy Powder Pro";
	if (low.find("samuel") != std::string::npos) return "Holiday Daredevil";
	if (low.find("boris") != std::string::npos)  return "Mountain Heavyweight";
	return "Snow Slope Challenger";
}

static void SyncSelections() {
	if (Char.CharList.empty()) return;
	g_game.p1_char_idx = p1_idx % Char.CharList.size();
	g_game.p2_char_idx = p2_idx % Char.CharList.size();
	g_game.character = &Char.CharList[g_game.p1_char_idx];
	g_game.character2 = &Char.CharList[g_game.p2_char_idx];
}

static void StepChar(int player, int dir) {
	if (Char.CharList.empty()) return;
	std::size_t n = Char.CharList.size();
	if (player == 0) {
		if (p1_ready) return;
		p1_idx = (p1_idx + n + (dir > 0 ? 1 : (n - 1))) % n;
		p1_pop = 1.f;
	} else {
		if (p2_ready) return;
		p2_idx = (p2_idx + n + (dir > 0 ? 1 : (n - 1))) % n;
		p2_pop = 1.f;
	}
	SyncSelections();
	UiSound.PlayMove();
}

static void SetReady(int player, bool ready) {
	if (player == 0) {
		if (p1_ready == ready) return;
		p1_ready = ready;
		p1_pop = 1.f;
	} else {
		if (p2_ready == ready) return;
		p2_ready = ready;
		p2_pop = 1.f;
	}
	if (ready) {
		UiSound.PlayReady();
	} else {
		UiSound.PlayBack();
		launch_timer = -1.f;
	}
	if (p1_ready && p2_ready && launch_timer < 0.f) {
		SyncSelections();
		launch_timer = 0.55f;
	}
}

static void QuickConfirmAll() {
	p1_ready = true;
	p2_ready = true;
	p1_pop = 1.f;
	p2_pop = 1.f;
	SyncSelections();
	UiSound.PlayReady();
	if (launch_timer < 0.f) launch_timer = 0.35f;
}

void CCharSelect::Enter() {
	Winsys.ShowCursor(!param.ice_cursor);
	Winsys.RefreshJoysticks();
	Music.Play(param.menu_music, true);

	std::size_t n = Char.CharList.size();
	p1_idx = (n > 0) ? (g_game.p1_char_idx % n) : 0;
	p2_idx = (n > 0) ? (g_game.p2_char_idx % n) : 0;
	p1_ready = false;
	p2_ready = false;
	p1_pop = 0.f;
	p2_pop = 0.f;
	lobby_time = 0.f;
	launch_timer = -1.f;
	axis_dir[0] = 0;
	axis_dir[1] = 0;
}

void CCharSelect::Jaxis(unsigned int joyId, sf::Joystick::Axis axis, float value) {
	int player = Winsys.GetPlayerForJoystick(joyId);
	if (player < 0 || player > 1) player = 0;

	if (axis == sf::Joystick::X || axis == sf::Joystick::PovX) {
		const float hi = 0.55f;
		const float lo = 0.28f;
		if (value < -hi && axis_dir[player] != -1) {
			axis_dir[player] = -1;
			State::manager.gamepad_active = true;
			StepChar(player, -1);
		} else if (value > hi && axis_dir[player] != 1) {
			axis_dir[player] = 1;
			State::manager.gamepad_active = true;
			StepChar(player, 1);
		} else if (value > -lo && value < lo) {
			axis_dir[player] = 0;
		}
	}
}

void CCharSelect::Jbutt(unsigned int joyId, unsigned int button, bool pressed) {
	if (!pressed) return;
	State::manager.gamepad_active = true;
	int player = Winsys.GetPlayerForJoystick(joyId);
	if (player < 0 || player > 1) player = 0;

	switch (button) {
		case 0: // Xbox A: Ready!
			if (player == 0) {
				if (!p1_ready) SetReady(0, true);
				else if (Winsys.GetConnectedJoystickCount() < 2) SetReady(1, true);
			} else {
				SetReady(1, true);
			}
			break;
		case 1: // Xbox B: Unready, or go back to Main Menu if already unready
			if (player == 0) {
				if (p1_ready) SetReady(0, false);
				else if (p2_ready && Winsys.GetConnectedJoystickCount() < 2) SetReady(1, false);
				else {
					UiSound.PlayBack();
					State::manager.RequestEnterState(GameTypeSelect);
				}
			} else {
				if (p2_ready) SetReady(1, false);
				else {
					UiSound.PlayBack();
					State::manager.RequestEnterState(GameTypeSelect);
				}
			}
			break;
		case 2: // Xbox X: Cycle P1
			StepChar(0, 1);
			break;
		case 3: // Xbox Y: Cycle P2 (super handy when testing with 1 controller!)
			StepChar(1, 1);
			break;
		case 4: // Xbox LB: Prev character
			StepChar(player, -1);
			break;
		case 5: // Xbox RB: Next character
			StepChar(player, 1);
			break;
		case 7: // Xbox Start: Lock both & head to Course Select!
			QuickConfirmAll();
			break;
		default:
			break;
	}
}

void CCharSelect::Keyb(sf::Keyboard::Key key, bool release, int x, int y) {
	if (release) return;
	switch (key) {
		case sf::Keyboard::Escape:
			if (p1_ready || p2_ready) {
				p1_ready = false;
				p2_ready = false;
				launch_timer = -1.f;
				UiSound.PlayBack();
			} else {
				UiSound.PlayBack();
				State::manager.RequestEnterState(GameTypeSelect);
			}
			break;
		// Player 1 keyboard (WASD + Space)
		case sf::Keyboard::A:
			StepChar(0, -1);
			break;
		case sf::Keyboard::D:
			StepChar(0, 1);
			break;
		case sf::Keyboard::W:
		case sf::Keyboard::Space:
			SetReady(0, !p1_ready);
			break;
		// Player 2 keyboard (Arrows + Return)
		case sf::Keyboard::Left:
			StepChar(1, -1);
			break;
		case sf::Keyboard::Right:
			StepChar(1, 1);
			break;
		case sf::Keyboard::Up:
			SetReady(1, !p2_ready);
			break;
		case sf::Keyboard::Return:
			if (!p2_ready) {
				SetReady(1, true);
			} else if (!p1_ready) {
				SetReady(0, true);
			} else {
				QuickConfirmAll();
			}
			break;
		default:
			break;
	}
}

void CCharSelect::Mouse(int button, int state, int x, int y) {
	if (state != 1) return;
	sf::Vector2f pt((float)x, (float)y);
	for (int p = 0; p < 2; p++) {
		if (leftArrRect[p].contains(pt)) {
			StepChar(p, -1);
			return;
		}
		if (rightArrRect[p].contains(pt)) {
			StepChar(p, 1);
			return;
		}
		if (readyRect[p].contains(pt)) {
			SetReady(p, !(p == 0 ? p1_ready : p2_ready));
			return;
		}
		if (cardRect[p].contains(pt)) {
			StepChar(p, 1);
			return;
		}
	}
}

void CCharSelect::Motion(int x, int y) {
	if (param.ui_snow) push_ui_snow(cursor_pos);
}

static void DrawPlayerCard(int player, float cx, float cy, float cw, float ch,
                           std::size_t charIdx, bool ready, float pop) {
	float sc = Winsys.scale;
	sf::Color baseAccent = (player == 0) ? sf::Color(56, 189, 248) : sf::Color(251, 191, 36);
	sf::Color readyAccent(74, 222, 128);
	sf::Color accent = ready ? readyAccent : baseAccent;

	float popLift = pop * 6.f * sc;
	float x = cx - cw * 0.5f;
	float y = cy - ch * 0.5f - popLift;

	cardRect[player] = sf::FloatRect(x, y, cw, ch);

	// Chamfered Team Sonic Racing frosted glass card!
	sf::Color topBg = ready ? sf::Color(16, 62, 56, 232) : sf::Color(16, 36, 72, 224);
	sf::Color botBg = ready ? sf::Color(8, 30, 32, 242)  : sf::Color(8, 18, 38, 238);
	DrawGlassCard(x, y, cw, ch, topBg, botBg, accent, 18.f * sc);

	// Slanted glossy player header plate
	float hdrH = 44.f * sc;
	sf::Color hTop = ready ? sf::Color(24, 152, 86, 235)
	               : (player == 0 ? sf::Color(22, 118, 196, 235) : sf::Color(204, 124, 24, 235));
	sf::Color hBot = ready ? sf::Color(14, 96, 56, 242)
	               : (player == 0 ? sf::Color(12, 68, 134, 242) : sf::Color(138, 76, 12, 242));
	DrawSlantedPlate(x + 12.f * sc, y + 10.f * sc, cw - 24.f * sc, hdrH, 12.f * sc,
	                 hTop, hBot, sf::Color(255, 255, 255, 165), 1.8f, 48);

	unsigned int hdrSize = (unsigned int)std::max(14.f, 19.f * sc);
	std::string hdrText = (player == 0) ? "PLAYER 1  -  TOP" : "PLAYER 2  -  BOTTOM";
	DrawArcadeText(hdrText, cx, y + 10.f * sc + (hdrH - hdrSize * 1.2f) * 0.5f,
	               hdrSize, sf::Color(255, 255, 255), true, true, 1.8f);

	// Portrait box
	float portSize = std::min(cw * 0.52f, ch * 0.40f);
	float portX = cx - portSize * 0.5f;
	float portY = y + hdrH + 28.f * sc;

	DrawGlassCard(portX - 8.f * sc, portY - 8.f * sc, portSize + 16.f * sc, portSize + 16.f * sc,
	              sf::Color(10, 22, 46, 225), sf::Color(6, 14, 30, 235),
	              sf::Color(accent.r, accent.g, accent.b, 215), 10.f * sc);

	if (!Char.CharList.empty()) {
		const TCharacter& chInfo = Char.CharList[charIdx % Char.CharList.size()];
		if (chInfo.preview != nullptr) {
			chInfo.preview->DrawFrame((int)portX, (int)portY, (int)portSize, (int)portSize, 0, sf::Color::Transparent);
		}

		// Left / Right chevron buttons around portrait
		float arrW = 42.f * sc;
		float arrH = 54.f * sc;
		float arrY = portY + (portSize - arrH) * 0.5f;
		float leftArrX = portX - arrW - 18.f * sc;
		float rightArrX = portX + portSize + 18.f * sc;
		leftArrRect[player] = sf::FloatRect(leftArrX, arrY, arrW, arrH);
		rightArrRect[player] = sf::FloatRect(rightArrX, arrY, arrW, arrH);

		if (!ready) {
			float sway = std::sin(lobby_time * 4.5f) * 3.f * sc;
			FT.SetSize((unsigned int)std::max(20.f, 34.f * sc));
			FT.SetColor(accent);
			FT.DrawString(leftArrX + 8.f * sc - sway, arrY + 4.f * sc, "<");
			FT.DrawString(rightArrX + 10.f * sc + sway, arrY + 4.f * sc, ">");
		}

		// Character Name
		unsigned int nameSize = (unsigned int)std::max(18.f, 30.f * sc);
		FT.SetSize(nameSize);
		FT.SetColor(sf::Color(255, 255, 255));
		float nw = FT.GetTextWidth(chInfo.name);
		float nameY = portY + portSize + 18.f * sc;
		FT.DrawString(cx - nw * 0.5f, nameY, chInfo.name);

		// Tagline
		unsigned int tagSize = (unsigned int)std::max(12.f, 16.f * sc);
		FT.SetSize(tagSize);
		FT.SetColor(sf::Color(186, 218, 245));
		std::string tag = GetCharacterTagline(chInfo.name);
		float tw = FT.GetTextWidth(tag);
		FT.DrawString(cx - tw * 0.5f, nameY + nameSize * 1.28f, tag);

		// Index dots (1..N)
		int total = (int)Char.CharList.size();
		float dotSpan = 16.f * sc;
		float dotsStart = cx - (total - 1) * dotSpan * 0.5f;
		float dotY = nameY + nameSize * 1.28f + tagSize * 1.6f;
		for (int i = 0; i < total; i++) {
			bool active = ((std::size_t)i == charIdx % Char.CharList.size());
			float r = (active ? 5.f : 3.2f) * sc;
			sf::CircleShape dot(r);
			dot.setPosition(dotsStart + i * dotSpan - r, dotY - r);
			dot.setFillColor(active ? accent : sf::Color(148, 163, 184, 120));
			Winsys.draw(dot);
		}
	}

	// Bottom Slanted Ready Plate
	float pillW = cw - 44.f * sc;
	float pillH = 46.f * sc;
	float pillX = cx - pillW * 0.5f;
	float pillY = y + ch - pillH - 18.f * sc;
	readyRect[player] = sf::FloatRect(pillX, pillY, pillW, pillH);

	float pulse = 0.72f + 0.28f * std::sin(lobby_time * 4.2f);
	if (ready) {
		DrawSlantedPlate(pillX, pillY, pillW, pillH, 13.f * sc,
		                 sf::Color(38, 196, 98, 245),
		                 sf::Color(18, 128, 64, 250),
		                 sf::Color(254, 240, 138, 255), 2.6f, 55);
	} else {
		DrawSlantedPlate(pillX, pillY, pillW, pillH, 13.f * sc,
		                 sf::Color(18, 40, 78, 224),
		                 sf::Color(10, 22, 46, 236),
		                 sf::Color(accent.r, accent.g, accent.b, (sf::Uint8)(180 * pulse + 65)), 2.2f, 30);
	}

	unsigned int pillFont = (unsigned int)std::max(14.f, 19.f * sc);
	std::string pillLabel;
	if (ready) {
		pillLabel = "READY!  (B to change)";
	} else {
		bool hasCtrl = (Winsys.GetJoystickForPlayer(player) >= 0);
		if (hasCtrl)
			pillLabel = "PRESS A TO READY";
		else
			pillLabel = (player == 0) ? "A/D PICK - SPACE READY" : "ARROWS - ENTER READY";
	}
	DrawArcadeText(pillLabel, cx, pillY + (pillH - pillFont * 1.2f) * 0.5f,
	               pillFont, ready ? sf::Color(255, 252, 220) : sf::Color(241, 248, 255),
	               ready, true, 1.8f);
}

void CCharSelect::Loop(float time_step) {
	lobby_time += time_step;
	p1_pop = std::max(0.f, p1_pop - time_step * 5.0f);
	p2_pop = std::max(0.f, p2_pop - time_step * 5.0f);

	if (launch_timer >= 0.f) {
		launch_timer -= time_step;
		if (launch_timer <= 0.f) {
			launch_timer = -1.f;
			SyncSelections();
			State::manager.RequestEnterState(RaceSelect);
			return;
		}
	}

	ScopedRenderMode rm(GUI);
	Winsys.clear();

	DrawGUIBackground(Winsys.scale);

	if (param.ui_snow) {
		update_ui_snow(time_step);
		draw_ui_snow();
	}

	float W = (float)Winsys.resolution.width;
	float H = (float)Winsys.resolution.height;
	float sc = Winsys.scale;

	// Slanted Header Banner
	float headW = std::min(W * 0.58f, 540.f * sc);
	float headH = 54.f * sc;
	DrawSlantedPlate((W - headW) * 0.5f, (float)AutoYPosN(6), headW, headH, 18.f * sc,
	                 sf::Color(22, 86, 166, 232), sf::Color(12, 42, 96, 240),
	                 sf::Color(254, 215, 78, 245), 2.6f, 46);
	unsigned int titleSize = (unsigned int)std::max(20.f, 30.f * sc);
	DrawArcadeText("CHOOSE YOUR RACERS", W * 0.5f, (float)AutoYPosN(6) + (headH - titleSize * 1.22f) * 0.5f,
	               titleSize, sf::Color(255, 250, 224), true, true, 2.2f);

	// Side-by-side frosted cards
	float cardW = std::min(W * 0.39f, 430.f * sc);
	float cardH = std::min(H * 0.62f, 445.f * sc);
	float gap = std::min(W * 0.055f, 56.f * sc);
	float cy = H * 0.535f;

	DrawPlayerCard(0, W * 0.5f - (cardW * 0.5f + gap * 0.5f), cy, cardW, cardH, p1_idx, p1_ready, p1_pop);
	DrawPlayerCard(1, W * 0.5f + (cardW * 0.5f + gap * 0.5f), cy, cardW, cardH, p2_idx, p2_ready, p2_pop);

	// Slanted "VS" racing diamond medallion between cards
	float vsW = 68.f * sc;
	float vsH = 52.f * sc;
	DrawSlantedPlate(W * 0.5f - vsW * 0.5f, cy - vsH * 0.5f, vsW, vsH, 14.f * sc,
	                 sf::Color(244, 158, 22, 250), sf::Color(178, 86, 12, 252),
	                 sf::Color(255, 248, 198, 255), 2.8f, 60);
	unsigned int vsSize = (unsigned int)std::max(16.f, 24.f * sc);
	DrawArcadeText("VS", W * 0.5f, cy - vsSize * 0.65f, vsSize, sf::Color(255, 255, 255), true, true, 2.2f);

	// All-ready celebratory overlay strip
	if (p1_ready && p2_ready) {
		float banW = std::min(W * 0.62f, 620.f * sc);
		float banH = 48.f * sc;
		DrawSlantedPlate((W - banW) * 0.5f, (float)AutoYPosN(83), banW, banH, 16.f * sc,
		                 sf::Color(34, 178, 88, 248), sf::Color(18, 112, 56, 252),
		                 sf::Color(254, 240, 138, 255), 2.8f, 52);
		unsigned int bf = (unsigned int)std::max(14.f, 20.f * sc);
		DrawArcadeText("ALL RACERS READY!  HEADING TO THE SLOPES...",
		               W * 0.5f, (float)AutoYPosN(83) + (banH - bf * 1.2f) * 0.5f,
		               bf, sf::Color(255, 252, 224), true, true, 2.0f);
	}

	// Bottom Xbox legend bar with real colored circular Xbox button icons!
	float barH = std::max(36.f, 40.f * sc);
	sf::VertexArray bar(sf::Quads, 4);
	bar[0] = sf::Vertex(sf::Vector2f(0.f, H - barH), sf::Color(10, 22, 46, 232));
	bar[1] = sf::Vertex(sf::Vector2f(W, H - barH), sf::Color(10, 22, 46, 232));
	bar[2] = sf::Vertex(sf::Vector2f(W, H), sf::Color(5, 11, 24, 248));
	bar[3] = sf::Vertex(sf::Vector2f(0.f, H), sf::Color(5, 11, 24, 248));
	Winsys.draw(bar);

	sf::RectangleShape barTop(sf::Vector2f(W, 2.f));
	barTop.setPosition(0.f, H - barH);
	barTop.setFillColor(sf::Color(254, 215, 78, 175));
	Winsys.draw(barTop);

	float bsc = std::min(1.0f, sc);
	float by = H - barH + (barH - 23.f * bsc) * 0.5f;
	float bx = std::max(16.f, (W - 650.f * bsc) * 0.5f);
	bx = DrawButtonBadge(bx, by, "STICK", sf::Color(71, 85, 105), "PICK", bsc);
	bx = DrawButtonBadge(bx, by, "A", sf::Color(34, 197, 94), "READY", bsc);
	bx = DrawButtonBadge(bx, by, "B", sf::Color(239, 68, 68), "BACK", bsc);
	bx = DrawButtonBadge(bx, by, "Y", sf::Color(234, 179, 8), "SWITCH P2", bsc);
	DrawButtonBadge(bx, by, "START", sf::Color(56, 132, 224), "CONTINUE", bsc);

	DrawCursor();
	State::manager.DrawFadeOverlay();

	Winsys.SwapBuffers();
}
