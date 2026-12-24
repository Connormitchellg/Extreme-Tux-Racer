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

#include "gui.h"
#include "textures.h"
#include "font.h"
#include "ogl.h"
#include "states.h"
#include "winsys.h"
#include <algorithm>
#include <vector>


#define CURSOR_SIZE 10

static std::vector<TWidget*> Widgets;
static int lock_focussed = -1;
static int focussed = -1;
static bool locked_LR = false;
static bool locked_UD = false;

static TWidget* AddWidget(TWidget* widget) {
	if (Widgets.size() == focussed) {
		widget->focus = true;
		widget->Focussed();
	}
	Widgets.push_back(widget);
	return widget;
}

static bool Inside(int x, int y, const TRect& Rect) {
	return (x >= Rect.left
	        && x <= Rect.left + Rect.width
	        && y >= Rect.top
	        && y <= Rect.top + Rect.height);
}

TWidget::TWidget(int x, int y, int width, int height, bool interactive_)
	: active(true)
	, visible(true)
	, interactive(interactive_)
	, focus(false) {
	mouseRect.top = y;
	mouseRect.left = x;
	mouseRect.height = height;
	mouseRect.width = width;
	position.x = x;
	position.y = y;
}

bool TWidget::Click(int x, int y) {
	return active && visible && Inside(x, y, mouseRect);
}

void TWidget::MouseMove(int x, int y) {
	bool ofocus = focus;
	focus = interactive && active && visible && Inside(x, y, mouseRect);
	if (ofocus != focus)
		Focussed();
}


TLabel::TLabel(const sf::String& string, int x, int y, const sf::Color& color)
	: TWidget(x, y, 0, 0, false)
	, text(string, FT.getCurrentFont(), FT.GetSize()) {
	if (x == CENTER)
		text.setPosition((Winsys.resolution.width - text.getLocalBounds().width) / 2, y);
	else
		text.setPosition(x, y);
	text.setFillColor(color);
	text.setOutlineColor(color);
}

void TLabel::Focussed(bool masterFocus) {
	focus = masterFocus && active;
	if (focus) {
		text.setFillColor(colDYell);
		text.setOutlineColor(colDYell);
	} else {
		text.setFillColor(colWhite);
		text.setOutlineColor(colWhite);
	}
}

void TLabel::Draw() const {
	Winsys.draw(text);
}

sf::Vector2f TLabel::GetSize() const {
	return sf::Vector2f(text.getLocalBounds().width, text.getLocalBounds().height);

}

TLabel* AddLabel(const sf::String& string, int x, int y, const sf::Color& color) {
	return static_cast<TLabel*>(AddWidget(new TLabel(string, x, y, color)));
}


TFramedText::TFramedText(int x, int y, int width, int height, int line, const sf::Color& backcol, const sf::String& string, unsigned int ftsize, bool borderFocus_)
	: TWidget(x, y, width, height, false)
	, frame(sf::Vector2f(width - line * 2, height - line * 2))
	, text(string, FT.getCurrentFont(), ftsize)
	, borderFocus(borderFocus_) {
	text.setPosition(x + line + 20, y + line);
	if (!borderFocus) {
		text.setFillColor(colWhite);
		text.setOutlineColor(colWhite);
	} else {
		text.setFillColor(colDYell);
		text.setOutlineColor(colDYell);
	}
	frame.setPosition(x + line, y + line);
	frame.setOutlineThickness(line);
	frame.setFillColor(sf::Color(12, 26, 48, 215));
	frame.setOutlineColor(sf::Color(148, 214, 255, 160));
}

void TFramedText::Activated() {
	if (!active) {
		text.setFillColor(colLGrey);
		text.setOutlineColor(colLGrey);
	} else if (borderFocus || focus) {
		text.setFillColor(colDYell);
		text.setOutlineColor(colDYell);
	} else {
		text.setFillColor(colWhite);
		text.setOutlineColor(colWhite);
	}
}

void TFramedText::Focussed(bool masterFocus) {
	focus = masterFocus && active;
	if (focus) {
		frame.setFillColor(sf::Color(18, 42, 70, 235));
		frame.setOutlineColor(colDYell);
		if (!borderFocus) {
			text.setFillColor(colDYell);
			text.setOutlineColor(colDYell);
		}
	} else {
		frame.setFillColor(sf::Color(12, 26, 48, 215));
		frame.setOutlineColor(sf::Color(148, 214, 255, 150));
		if (!borderFocus) {
			text.setFillColor(colWhite);
			text.setOutlineColor(colWhite);
		}
	}
}

void TFramedText::Draw() const {
	sf::Vector2f pos = frame.getPosition();
	sf::Vector2f sz = frame.getSize();
	sf::Color topCol = focus ? sf::Color(22, 58, 108, 240) : sf::Color(14, 30, 58, 224);
	sf::Color botCol = focus ? sf::Color(12, 34, 68, 245) : sf::Color(8, 18, 36, 232);
	sf::Color bCol   = focus ? sf::Color(254, 215, 78, 255) : sf::Color(125, 200, 255, 165);
	DrawSlantedPlate(pos.x, pos.y, sz.x, sz.y, 12.f, topCol, botCol, bCol, focus ? 2.6f : 1.8f, focus ? 44 : 24);

	sf::Text shadow = text;
	shadow.setStyle(sf::Text::Bold);
	shadow.setPosition(text.getPosition().x + 2.f, text.getPosition().y + 2.f);
	shadow.setFillColor(sf::Color(4, 10, 22, 180));
	Winsys.draw(shadow);

	sf::Text fg = text;
	fg.setStyle(sf::Text::Bold);
	fg.setOutlineThickness(1.4f);
	fg.setOutlineColor(sf::Color(6, 14, 28, 220));
	Winsys.draw(fg);
}

TFramedText* AddFramedText(int x, int y, int width, int height, int line, const sf::Color& backcol, const sf::String& text, unsigned int ftsize, bool borderFocus) {
	return static_cast<TFramedText*>(AddWidget(new TFramedText(x, y, width, height, line, backcol, text, ftsize, borderFocus)));
}

TTextButton::TTextButton(int x, int y, const sf::String& text_, int ftsize)
	: TWidget(x, y, 0, 0)
	, text(text_, FT.getCurrentFont(), ftsize) {
	if (ftsize < 0) {
		ftsize = (int)FT.AutoSizeN(4);
		text.setCharacterSize(ftsize);
	}

	int len = (int)text.getLocalBounds().width;
	if (x == CENTER) position.x = (Winsys.resolution.width - len) / 2;
	text.setPosition((float)position.x, (float)position.y);

	int padX = std::max(24, ftsize);
	int padY = std::max(4, ftsize / 5);
	int minPillW = (x == CENTER) ? std::max(len + padX * 2, (int)(320 * Winsys.scale)) : (len + padX * 2);
	int pillLeft = (x == CENTER) ? ((int)Winsys.resolution.width - minPillW) / 2 : (position.x - padX);
	int pillH = ftsize + padY * 2 + 4;

	mouseRect.left = pillLeft;
	mouseRect.top = position.y - padY / 2;
	mouseRect.width = minPillW;
	mouseRect.height = pillH;

	pill.setSize(sf::Vector2f((float)minPillW, (float)pillH));
	pill.setPosition((float)pillLeft, (float)mouseRect.top);
	pill.setFillColor(sf::Color(10, 22, 42, 155));
	pill.setOutlineThickness(1.5f);
	pill.setOutlineColor(sf::Color(148, 214, 255, 75));

	accent.setSize(sf::Vector2f(5.f, (float)pillH - 8.f));
	accent.setPosition((float)pillLeft + 5.f, (float)mouseRect.top + 4.f);
	accent.setFillColor(sf::Color(252, 214, 102, 255));

	text.setFillColor(colWhite);
	text.setOutlineColor(colWhite);
}

void TTextButton::Focussed() {
	if (focus) {
		pill.setFillColor(sf::Color(18, 46, 76, 232));
		pill.setOutlineThickness(2.2f);
		pill.setOutlineColor(colDYell);
		text.setFillColor(colDYell);
		text.setOutlineColor(colDYell);
	} else {
		pill.setFillColor(sf::Color(10, 22, 42, 155));
		pill.setOutlineThickness(1.5f);
		pill.setOutlineColor(sf::Color(148, 214, 255, 75));
		text.setFillColor(colWhite);
		text.setOutlineColor(colWhite);
	}
}

void TTextButton::Draw() const {
	float x = pill.getPosition().x + (focus ? 8.f : 0.f);
	float y = pill.getPosition().y;
	float w = pill.getSize().x;
	float h = pill.getSize().y;
	float slant = std::min(16.f, h * 0.34f);

	if (focus) {
		// Vibrant Team Sonic Racing / console active gradient pill with sliding chevron!
		DrawSlantedPlate(x, y, w, h, slant,
		                 sf::Color(28, 104, 188, 244),
		                 sf::Color(14, 52, 118, 248),
		                 sf::Color(254, 215, 78, 255), 2.8f, 52);

		// Glowing slanted gold speed stripe on left edge
		sf::ConvexShape stripe(4);
		stripe.setPoint(0, sf::Vector2f(x + slant + 5.f, y + 3.f));
		stripe.setPoint(1, sf::Vector2f(x + slant + 13.f, y + 3.f));
		stripe.setPoint(2, sf::Vector2f(x + 13.f, y + h - 3.f));
		stripe.setPoint(3, sf::Vector2f(x + 5.f, y + h - 3.f));
		stripe.setFillColor(sf::Color(254, 215, 78, 255));
		Winsys.draw(stripe);

		sf::Text chev(">>", FT.getCurrentFont(), std::max(14u, (unsigned int)(text.getCharacterSize() * 0.72f)));
		chev.setStyle(sf::Text::Bold | sf::Text::Italic);
		chev.setFillColor(sf::Color(254, 228, 115));
		chev.setOutlineThickness(1.5f);
		chev.setOutlineColor(sf::Color(6, 14, 28, 220));
		chev.setPosition(x + slant + 18.f, y + (h - chev.getCharacterSize() * 1.25f) * 0.5f);
		Winsys.draw(chev);
	} else {
		DrawSlantedPlate(x, y, w, h, slant,
		                 sf::Color(15, 32, 62, 188),
		                 sf::Color(8, 18, 38, 205),
		                 sf::Color(125, 200, 255, 110), 1.6f, 22);
	}

	sf::Text fg = text;
	fg.setStyle(focus ? (sf::Text::Bold | sf::Text::Italic) : sf::Text::Bold);
	float tx = text.getPosition().x + (focus ? 8.f : 0.f);
	float ty = text.getPosition().y;

	sf::Text shadow = fg;
	shadow.setPosition(tx + 2.f, ty + 2.5f);
	shadow.setFillColor(sf::Color(4, 10, 22, 185));
	Winsys.draw(shadow);

	fg.setPosition(tx, ty);
	fg.setFillColor(focus ? sf::Color(255, 248, 210) : sf::Color(235, 244, 255));
	fg.setOutlineThickness(focus ? 2.0f : 1.4f);
	fg.setOutlineColor(sf::Color(6, 14, 28, 230));
	Winsys.draw(fg);
}

TTextButton* AddTextButton(const sf::String& text, int x, int y, int ftsize) {
	return static_cast<TTextButton*>(AddWidget(new TTextButton(x, y, text, ftsize)));
}

TTextButton* AddTextButtonN(const sf::String& text, int x, int y, int rel_ftsize) {
	unsigned int siz = FT.AutoSizeN(rel_ftsize);
	return AddTextButton(text, x, y, siz);
}


TTextField::TTextField(int x, int y, int width, int height, const sf::String& text_)
	: TWidget(x, y, width, height)
	, text(text_, FT.getCurrentFont(), FT.AutoSizeN(5))
	, frame(sf::Vector2f(width-6.f, height-6.f))
	, cursorShape(sf::Vector2f(2.f, 30.f * Winsys.scale))
	, maxLng(32)
	, time(0.0)
	, cursor(false) {
	text.setPosition(mouseRect.left + 20, mouseRect.top);
	cursorShape.setFillColor(colYellow);
	frame.setPosition(x + 3, y + 3);
	frame.setOutlineThickness(3);
	frame.setFillColor(colMBackgr);
	frame.setOutlineColor(colWhite);
	SetCursorPos(0);
}

void TTextField::Draw() const {
	Winsys.draw(frame);
	Winsys.draw(text);
	if (cursor && focus)
		Winsys.draw(cursorShape);
}

void TTextField::TextEnter(char c) {
	if (c != '\b') {
		sf::String string = text.getString();
		string.insert(cursorPos, c);
		text.setString(string);
		SetCursorPos(cursorPos+1);
	}
}

void TTextField::SetCursorPos(std::size_t new_pos) {
	cursorPos = new_pos;
	cursorShape.setPosition(text.findCharacterPos(cursorPos).x, mouseRect.top + 9);
}

void TTextField::Focussed() {
	if (focus) {
		text.setFillColor(colDYell);
		text.setOutlineColor(colDYell);
		frame.setOutlineColor(colDYell);
	} else {
		text.setFillColor(colWhite);
		text.setOutlineColor(colWhite);
		frame.setOutlineColor(colWhite);
	}
}

bool TTextField::Click(int x, int y) {
	if (TWidget::Click(x, y)) {
		cursorPos = 0;
		float first = text.findCharacterPos(cursorPos).x;
		for (;;) {
			float second = text.findCharacterPos(cursorPos + 1).x;
			if ((first + second) / 2.f >= x || cursorPos >= text.getString().getSize())
				break;
			cursorPos++;
			first = second;
		}
		cursorShape.setPosition(text.findCharacterPos(cursorPos).x, mouseRect.top + 9);
		return true;
	}
	return false;
}

static void eraseFromText(sf::Text& text, std::size_t pos) {
	sf::String str = text.getString();
	str.erase(pos, 1);
	text.setString(str);
}
void TTextField::Key(sf::Keyboard::Key key, bool released) {
	switch (key) {
		case sf::Keyboard::Delete:
			if (cursorPos < text.getString().getSize()) eraseFromText(text, cursorPos);
			break;
		case sf::Keyboard::BackSpace:
			if (cursorPos > 0) { eraseFromText(text, cursorPos-1); SetCursorPos(cursorPos - 1); }
			break;
		case sf::Keyboard::Right:
			if (cursorPos < text.getString().getSize()) SetCursorPos(cursorPos + 1);
			break;
		case sf::Keyboard::Left:
			if (cursorPos > 0) SetCursorPos(cursorPos - 1);
			break;
		case sf::Keyboard::Home:
			SetCursorPos(0);
			break;
		case sf::Keyboard::End:
			SetCursorPos(text.getString().getSize());
			break;
		default:
			break;
	}
}

void TTextField::UpdateCursor(float timestep) {
	time += timestep;
	if (time > CRSR_PERIODE) {
		time = 0;
		cursor = !cursor;
	}
}

TTextField* AddTextField(const sf::String& text, int x, int y, int width, int height) {
	locked_LR = true;
	return static_cast<TTextField*>(AddWidget(new TTextField(x, y, width, height, text)));
}

TCheckbox::TCheckbox(int x, int y, int width, const sf::String& tag_)
	: TWidget(x, y, 32 * Winsys.scale / 0.8f, 32 * Winsys.scale / 0.8f)
	, text(tag_, FT.getCurrentFont(), FT.GetSize())
	, back(Tex.GetSFTexture(CHECKBOX))
	, checkmark(Tex.GetSFTexture(CHECKMARK_SMALL))
	, checked(false) {
	text.setPosition(x, y);
	back.setPosition(x + width - 32, y);
	checkmark.setPosition(x + width - 32, y);
	mouseRect.left = x + width - 32;
	back.setScale(Winsys.scale / 0.8f, Winsys.scale / 0.8f);
	checkmark.setScale(Winsys.scale / 0.8f, Winsys.scale / 0.8f);
}

void TCheckbox::SetPosition(int x, int y) {
	text.setPosition(x, y);
	back.setPosition(x, y);
	checkmark.setPosition(x, y);
}

void TCheckbox::Focussed() {
	if (focus) {
		text.setFillColor(colDYell);
		text.setOutlineColor(colDYell);
	} else {
		text.setFillColor(colWhite);
		text.setOutlineColor(colWhite);
	}
}

void TCheckbox::Draw() const {
	Winsys.draw(back);
	if (checked)
		Winsys.draw(checkmark);
	Winsys.draw(text);
}

bool TCheckbox::Click(int x, int y) {
	if (active && visible && Inside(x, y, mouseRect)) {
		checked = !checked;
		return true;
	}
	return false;
}

void TCheckbox::Key(sf::Keyboard::Key key, bool released) {
	if (released) return;

	if (key == sf::Keyboard::Space || key == sf::Keyboard::Return) {
		checked = !checked;
	}
}

TCheckbox* AddCheckbox(int x, int y, int width, const sf::String& tag) {
	return static_cast<TCheckbox*>(AddWidget(new TCheckbox(x, y, width, tag)));
}

TIconButton::TIconButton(int x, int y, const sf::Texture& texture, float size_, int max_, int value_)
	: TWidget(x, y, 32, 32)
	, sprite(texture)
	, frame(sf::Vector2f(size_, size_))
	, size(size_)
	, maximum(max_)
	, value(value_) {
	sprite.setScale(size / (texture.getSize().x / 2.f), size / (texture.getSize().y / 2.f));
	sprite.setPosition(x, y);
	frame.setPosition(x, y);
	frame.setOutlineColor(colWhite);
	frame.setOutlineThickness(3.f);
	SetValue(value_);
}

void TIconButton::SetValue(int _value) {
	value = _value;
	if (value > maximum)
		value = 0;
	else if (value < 0)
		value = maximum;

	sf::Vector2u texSize = sprite.getTexture()->getSize();
	switch (value) {
		case 0:
			sprite.setTextureRect(sf::IntRect(0, 0, texSize.x / 2, texSize.y / 2));
			break;
		case 1:
			sprite.setTextureRect(sf::IntRect(texSize.x / 2, 0, texSize.x / 2, texSize.y / 2));
			break;
		case 2:
			sprite.setTextureRect(sf::IntRect(0, texSize.y / 2, texSize.x / 2, texSize.y / 2));
			break;
		case 3:
			sprite.setTextureRect(sf::IntRect(texSize.x / 2, texSize.y / 2, texSize.x / 2, texSize.y / 2));
			break;
	}
}

void TIconButton::Draw() const {
	Winsys.draw(frame);
	Winsys.draw(sprite);
}

void TIconButton::Focussed() {
	if (focus)
		frame.setOutlineColor(colDYell);
	else
		frame.setOutlineColor(colWhite);
}

bool TIconButton::Click(int x, int y) {
	if (Inside(x, y, mouseRect)) {
		SetValue(value + 1);
		return true;
	}
	return false;
}

void TIconButton::Key(sf::Keyboard::Key key, bool released) {
	if (released) return;

	if (key == sf::Keyboard::Down) { // Arrow down/left
		SetValue(value - 1);
	} else if (key == sf::Keyboard::Up) { // Arrow up/right
		SetValue(value + 1);
	}
}

TIconButton* AddIconButton(int x, int y, const sf::Texture& texture, float size, int maximum, int value) {
	locked_UD = true;
	return static_cast<TIconButton*>(AddWidget(new TIconButton(x, y, texture, size, maximum, value)));
}

TArrow::TArrow(int x, int y, bool down_)
	: TWidget(x, y, 32 * Winsys.scale / 0.8f, 16 * Winsys.scale / 0.8f)
	, sprite(Tex.GetSFTexture(LB_ARROWS))
	, down(down_) {
	sprite.setPosition(x, y);
	sprite.setScale(Winsys.scale / 0.8f, Winsys.scale / 0.8f);

	SetTexture();
}

void TArrow::Focussed() {
	SetTexture();
}

void TArrow::Activated() {
	SetTexture();
}

void TArrow::SetTexture() {
	static const float textl[6] = { 0.5f, 0.f, 0.5f, 0.5f, 0.f, 0.5f };
	static const float texbr[6] = { 0.5f, 0.5f, 0.f, 0.75f, 0.75f, 0.25f };

	int type = 0;
	if (active)
		type = 1;
	if (focus)
		type++;
	if (down)
		type += 3;

	sf::Vector2u texSize = sprite.getTexture()->getSize();
	sprite.setTextureRect(sf::IntRect(textl[type] * texSize.x, texbr[type] * texSize.y, texSize.x / 2, texSize.y / 4));
}

void TArrow::Draw() const {
	Winsys.draw(sprite);
}

TArrow* AddArrow(int x, int y, bool down) {
	return static_cast<TArrow*>(AddWidget(new TArrow(x, y, down)));
}


TUpDown::TUpDown(int x, int y, int min_, int max_, int value_, int distance, bool swapArrows_)
	: TWidget(x, y, 32 * Winsys.scale / 0.8f, (32 + distance)*Winsys.scale / 0.8f)
	, up(x, y + (16 + distance)*Winsys.scale / 0.8f, true)
	, down(x, y, false)
	, higher(swapArrows_ ? up : down)
	, lower(swapArrows_ ? down : up)
	, value(value_)
	, minimum(min_)
	, maximum(max_)
	, swapArrows(swapArrows_) {
	lower.SetActive(value < maximum);
	higher.SetActive(value > minimum);
}

void TUpDown::Draw() const {
	up.Draw();
	down.Draw();
}

bool TUpDown::Click(int x, int y) {
	if (active && visible && lower.Click(x, y)) {
		value++;
		higher.SetActive(true);
		if (value == maximum)
			lower.SetActive(false);
		return true;
	}
	if (active && visible && higher.Click(x, y)) {
		lower.SetActive(true);
		value--;
		if (value == minimum)
			higher.SetActive(false);
		return true;
	}
	return false;
}

void TUpDown::Key(sf::Keyboard::Key key, bool released) {
	if (released) return;

	if ((!swapArrows && key == sf::Keyboard::Up) || (swapArrows && key == sf::Keyboard::Down)) { // Arrow up
		if (value > minimum) {
			value--;
			lower.SetActive(true);
			if (value == minimum)
				higher.SetActive(false);
		}
	} else if ((!swapArrows && key == sf::Keyboard::Down) || (swapArrows && key == sf::Keyboard::Up)) { // Arrow down
		if (value < maximum) {
			value++;
			higher.SetActive(true);
			if (value == maximum)
				lower.SetActive(false);
		}
	}
}

void TUpDown::MouseMove(int x, int y) {
	bool ofocus = focus;
	focus = active && visible && Inside(x, y, mouseRect);
	if (ofocus != focus)
		Focussed();
	up.MouseMove(x, y);
	down.MouseMove(x, y);
}

void TUpDown::SetValue(int value_) {
	value = clamp(minimum, value_, maximum);
	lower.SetActive(value < maximum);
	higher.SetActive(value > minimum);
}
void TUpDown::SetMinimum(int min_) {
	minimum = min_;
	value = clamp(minimum, value, maximum);
	lower.SetActive(value < maximum);
	higher.SetActive(value > minimum);
}
void TUpDown::SetMaximum(int max_) {
	maximum = max_;
	value = clamp(minimum, value, maximum);
	lower.SetActive(value < maximum);
	higher.SetActive(value > minimum);
}

TUpDown* AddUpDown(int x, int y, int minimum, int maximum, int value, int distance, bool swapArrows) {
	locked_UD = true;
	return static_cast<TUpDown*>(AddWidget(new TUpDown(x, y, minimum, maximum, value, distance, swapArrows)));
}

// ------------------ Modern Racing Console UI Primitives -----------------------------

void DrawSlantedPlate(float x, float y, float w, float h, float slant,
                      const sf::Color& topCol, const sf::Color& botCol,
                      const sf::Color& borderCol, float borderThick,
                      sf::Uint8 glossAlpha) {
	// 1. Soft offset drop shadow
	sf::ConvexShape sh(4);
	sh.setPoint(0, sf::Vector2f(x + slant + 3.f, y + 4.f));
	sh.setPoint(1, sf::Vector2f(x + w + 3.f, y + 4.f));
	sh.setPoint(2, sf::Vector2f(x + w - slant + 3.f, y + h + 4.f));
	sh.setPoint(3, sf::Vector2f(x + 3.f, y + h + 4.f));
	sh.setFillColor(sf::Color(3, 8, 18, (sf::Uint8)(topCol.a * 0.52f)));
	Winsys.draw(sh);

	// 2. Vertical gradient fill quad
	sf::VertexArray grad(sf::Quads, 4);
	grad[0] = sf::Vertex(sf::Vector2f(x + slant, y), topCol);
	grad[1] = sf::Vertex(sf::Vector2f(x + w, y), topCol);
	grad[2] = sf::Vertex(sf::Vector2f(x + w - slant, y + h), botCol);
	grad[3] = sf::Vertex(sf::Vector2f(x, y + h), botCol);
	Winsys.draw(grad);

	// 3. Upper-half frosted glossy sheen
	if (glossAlpha > 0) {
		float midH = h * 0.46f;
		float midSlant = slant * (1.f - 0.46f);
		sf::VertexArray sheen(sf::Quads, 4);
		sheen[0] = sf::Vertex(sf::Vector2f(x + slant, y + 1.f), sf::Color(255, 255, 255, glossAlpha));
		sheen[1] = sf::Vertex(sf::Vector2f(x + w - 1.f, y + 1.f), sf::Color(255, 255, 255, glossAlpha));
		sheen[2] = sf::Vertex(sf::Vector2f(x + w - (slant - midSlant) - 1.f, y + midH), sf::Color(255, 255, 255, 4));
		sheen[3] = sf::Vertex(sf::Vector2f(x + midSlant, y + midH), sf::Color(255, 255, 255, 4));
		Winsys.draw(sheen);
	}

	// 4. Crisp angled border outline
	if (borderThick > 0.f && borderCol.a > 0) {
		sf::ConvexShape outline(4);
		outline.setPoint(0, sf::Vector2f(x + slant, y));
		outline.setPoint(1, sf::Vector2f(x + w, y));
		outline.setPoint(2, sf::Vector2f(x + w - slant, y + h));
		outline.setPoint(3, sf::Vector2f(x, y + h));
		outline.setFillColor(sf::Color::Transparent);
		outline.setOutlineThickness(borderThick);
		outline.setOutlineColor(borderCol);
		Winsys.draw(outline);
	}
}

void DrawGlassCard(float x, float y, float w, float h,
                   const sf::Color& topCol, const sf::Color& botCol,
                   const sf::Color& accentCol, float cornerCut) {
	float c = std::min(cornerCut, std::min(w, h) * 0.25f);

	// Soft drop shadow
	sf::ConvexShape sh(6);
	sh.setPoint(0, sf::Vector2f(x + c + 4.f, y + 6.f));
	sh.setPoint(1, sf::Vector2f(x + w + 4.f, y + 6.f));
	sh.setPoint(2, sf::Vector2f(x + w + 4.f, y + h - c + 6.f));
	sh.setPoint(3, sf::Vector2f(x + w - c + 4.f, y + h + 6.f));
	sh.setPoint(4, sf::Vector2f(x + 4.f, y + h + 6.f));
	sh.setPoint(5, sf::Vector2f(x + 4.f, y + c + 6.f));
	sh.setFillColor(sf::Color(3, 8, 18, 145));
	Winsys.draw(sh);

	// Chamfered gradient body (tri-fan from center for seamless vertical gradient)
	sf::Color midCol(
		(sf::Uint8)((topCol.r + botCol.r) / 2),
		(sf::Uint8)((topCol.g + botCol.g) / 2),
		(sf::Uint8)((topCol.b + botCol.b) / 2),
		(sf::Uint8)((topCol.a + botCol.a) / 2));

	sf::VertexArray fan(sf::TriangleFan, 8);
	fan[0] = sf::Vertex(sf::Vector2f(x + w * 0.5f, y + h * 0.5f), midCol);
	fan[1] = sf::Vertex(sf::Vector2f(x + c, y), topCol);
	fan[2] = sf::Vertex(sf::Vector2f(x + w, y), topCol);
	fan[3] = sf::Vertex(sf::Vector2f(x + w, y + h - c), botCol);
	fan[4] = sf::Vertex(sf::Vector2f(x + w - c, y + h), botCol);
	fan[5] = sf::Vertex(sf::Vector2f(x, y + h), botCol);
	fan[6] = sf::Vertex(sf::Vector2f(x, y + c), topCol);
	fan[7] = fan[1];
	Winsys.draw(fan);

	// Subtle frosted glossy top bevel highlight
	sf::VertexArray sheen(sf::Quads, 4);
	sheen[0] = sf::Vertex(sf::Vector2f(x + c, y + 1.f), sf::Color(255, 255, 255, 28));
	sheen[1] = sf::Vertex(sf::Vector2f(x + w - 1.f, y + 1.f), sf::Color(255, 255, 255, 28));
	sheen[2] = sf::Vertex(sf::Vector2f(x + w - 1.f, y + std::min(h * 0.28f, 44.f)), sf::Color(255, 255, 255, 0));
	sheen[3] = sf::Vertex(sf::Vector2f(x + 1.f, y + std::min(h * 0.28f, 44.f)), sf::Color(255, 255, 255, 0));
	Winsys.draw(sheen);

	// Crisp chamfered border
	sf::ConvexShape outline(6);
	outline.setPoint(0, sf::Vector2f(x + c, y));
	outline.setPoint(1, sf::Vector2f(x + w, y));
	outline.setPoint(2, sf::Vector2f(x + w, y + h - c));
	outline.setPoint(3, sf::Vector2f(x + w - c, y + h));
	outline.setPoint(4, sf::Vector2f(x, y + h));
	outline.setPoint(5, sf::Vector2f(x, y + c));
	outline.setFillColor(sf::Color::Transparent);
	outline.setOutlineThickness(2.2f);
	outline.setOutlineColor(accentCol);
	Winsys.draw(outline);
}

void DrawArcadeText(const sf::String& str, float x, float y, unsigned int size,
                    const sf::Color& fillCol, bool italic, bool centered, float outlinePx) {
	sf::Text t(str, FT.getCurrentFont(), size);
	t.setStyle(italic ? (sf::Text::Bold | sf::Text::Italic) : sf::Text::Bold);
	if (centered) {
		sf::FloatRect b = t.getLocalBounds();
		x -= b.width * 0.5f + b.left;
	}
	sf::Text sh = t;
	sh.setPosition(x + 2.2f, y + 2.8f);
	sh.setFillColor(sf::Color(4, 10, 22, (sf::Uint8)(fillCol.a * 0.72f)));
	Winsys.draw(sh);

	t.setPosition(x, y);
	t.setFillColor(fillCol);
	if (outlinePx > 0.f) {
		t.setOutlineThickness(outlinePx);
		t.setOutlineColor(sf::Color(6, 14, 28, (sf::Uint8)(fillCol.a * 0.92f)));
	}
	Winsys.draw(t);
}

float DrawButtonBadge(float x, float y, const char* btnLabel,
                      const sf::Color& btnCol, const char* actionLabel, float scale) {
	float sc = std::max(0.75f, scale);
	float rad = 11.5f * sc;
	bool widePill = (btnLabel[0] != '\0' && btnLabel[1] != '\0');
	float badgeW = widePill ? (rad * 2.0f + 16.f * sc) : (rad * 2.0f);
	float badgeH = rad * 2.0f;

	if (widePill) {
		DrawSlantedPlate(x, y, badgeW, badgeH, 4.f * sc,
		                 btnCol,
		                 sf::Color((sf::Uint8)(btnCol.r * 0.72f), (sf::Uint8)(btnCol.g * 0.72f), (sf::Uint8)(btnCol.b * 0.72f), 255),
		                 sf::Color(255, 255, 255, 190), 1.4f, 55);
	} else {
		sf::CircleShape circle(rad, 48);
		circle.setPosition(x, y);
		circle.setFillColor(btnCol);
		circle.setOutlineThickness(1.6f);
		circle.setOutlineColor(sf::Color(255, 255, 255, 210));
		Winsys.draw(circle);

		// Gloss highlight on top half of Xbox button
		sf::CircleShape gloss(rad * 0.65f, 36);
		gloss.setScale(1.f, 0.55f);
		gloss.setPosition(x + rad * 0.35f, y + rad * 0.14f);
		gloss.setFillColor(sf::Color(255, 255, 255, 75));
		Winsys.draw(gloss);
	}

	unsigned int bfSize = (unsigned int)std::max(10.f, (widePill ? 11.5f : 13.f) * sc);
	sf::Text bt(btnLabel, FT.getCurrentFont(), bfSize);
	bt.setStyle(sf::Text::Bold);
	sf::FloatRect bb = bt.getLocalBounds();
	bt.setPosition(x + (badgeW - bb.width) * 0.5f - bb.left,
	               y + (badgeH - bb.height) * 0.5f - bb.top - 1.f);
	bt.setFillColor(sf::Color(255, 255, 255));
	bt.setOutlineThickness(1.2f);
	bt.setOutlineColor(sf::Color(6, 14, 28, 230));
	Winsys.draw(bt);

	float curX = x + badgeW + 7.f * sc;
	if (actionLabel && actionLabel[0] != '\0') {
		unsigned int afSize = (unsigned int)std::max(11.f, 14.5f * sc);
		sf::Text at(actionLabel, FT.getCurrentFont(), afSize);
		at.setStyle(sf::Text::Bold);
		at.setPosition(curX, y + (badgeH - afSize * 1.15f) * 0.5f);
		at.setFillColor(sf::Color(232, 242, 252));
		at.setOutlineThickness(1.1f);
		at.setOutlineColor(sf::Color(6, 14, 28, 210));
		Winsys.draw(at);
		curX += at.getLocalBounds().width + 24.f * sc;
	}
	return curX;
}

void DrawFrameX(int x, int y, int w, int h, int line, const sf::Color& backcol, const sf::Color& framecol, float transp) {
	sf::Uint8 a = (sf::Uint8)clamp(0.f, backcol.a * transp, 255.f);
	sf::Color topC(backcol.r, backcol.g, backcol.b, a);
	sf::Color botC((sf::Uint8)(backcol.r * 0.65f), (sf::Uint8)(backcol.g * 0.65f), (sf::Uint8)(backcol.b * 0.72f), a);
	sf::Color brdC(framecol.r, framecol.g, framecol.b, (sf::Uint8)clamp(0.f, framecol.a * transp, 255.f));
	DrawGlassCard((float)x, (float)y, (float)w, (float)h, topC, botC, brdC, 12.f);
}

void DrawBonusExt(int y, std::size_t numraces, std::size_t num) {
	std::size_t maxtux = numraces * 3;
	if (num > maxtux) return;

	static const sf::Color col2(115, 166, 217);

	int lleft[3];

	int framewidth = (int)numraces * 40 + 8;
	int totalwidth = framewidth * 3 + 8;
	int xleft = (Winsys.resolution.width - totalwidth) / 2;
	lleft[0] = xleft;
	lleft[1] = xleft + framewidth + 4;
	lleft[2] = xleft + framewidth + framewidth + 8;

	DrawFrameX(lleft[0], y, framewidth, 40, 1, col2, colBlack, 1);
	DrawFrameX(lleft[1], y, framewidth, 40, 1, col2, colBlack, 1);
	DrawFrameX(lleft[2], y, framewidth, 40, 1, col2, colBlack, 1);

	static sf::Sprite tuxbonus(Tex.GetSFTexture(TUXBONUS));
	sf::Vector2u size = tuxbonus.getTexture()->getSize();
	tuxbonus.setTextureRect(sf::IntRect(0, 0, size.x, size.y/2));

	for (std::size_t i=0; i<maxtux; i++) {
		std::size_t majr = (i/numraces);
		std::size_t minr = i - majr * numraces;
		if (majr > 2) majr = 2;
		int x = lleft[majr] + (int)minr * 40 + 6;

		if (i<num) {
			tuxbonus.setPosition(x, y + 4);
			Winsys.draw(tuxbonus);
		}
	}
}

void DrawGUIFrame() {
	float W = (float)Winsys.resolution.width;
	float H = (float)Winsys.resolution.height;

	// Full-screen illustrated cozy alpine winter backdrop (cover-fitted)
	if (Tex.GetTexture(MENU_BG) != nullptr) {
		const sf::Texture& bgTex = Tex.GetSFTexture(MENU_BG);
		sf::Sprite bg(bgTex);
		float tw = (float)bgTex.getSize().x;
		float th = (float)bgTex.getSize().y;
		if (tw > 0.f && th > 0.f) {
			float sx = W / tw;
			float sy = H / th;
			float sc = std::max(sx, sy);
			bg.setScale(sc, sc);
			bg.setPosition((W - tw * sc) * 0.5f, (H - th * sc) * 0.5f);
			Winsys.draw(bg);
		}
	}

	// Subtle dark frosted scrim so modern text & widgets pop with high contrast
	sf::RectangleShape scrim(sf::Vector2f(W, H));
	scrim.setPosition(0.f, 0.f);
	scrim.setFillColor(sf::Color(6, 14, 28, 72));
	Winsys.draw(scrim);

	// Sleek bottom console-style Xbox controller legend bar with colored circular buttons!
	float barH = std::max(36.f, 40.f * Winsys.scale);
	sf::VertexArray footer(sf::Quads, 4);
	footer[0] = sf::Vertex(sf::Vector2f(0.f, H - barH), sf::Color(10, 22, 46, 228));
	footer[1] = sf::Vertex(sf::Vector2f(W, H - barH), sf::Color(10, 22, 46, 228));
	footer[2] = sf::Vertex(sf::Vector2f(W, H), sf::Color(5, 11, 24, 245));
	footer[3] = sf::Vertex(sf::Vector2f(0.f, H), sf::Color(5, 11, 24, 245));
	Winsys.draw(footer);

	sf::RectangleShape topRule(sf::Vector2f(W, 2.f));
	topRule.setPosition(0.f, H - barH);
	topRule.setFillColor(sf::Color(254, 215, 78, 175));
	Winsys.draw(topRule);

	float sc = std::min(1.05f, Winsys.scale);
	float by = H - barH + (barH - 23.f * sc) * 0.5f;
	float totalEst = 520.f * sc;
	float bx = std::max(18.f, (W - totalEst) * 0.5f);
	bx = DrawButtonBadge(bx, by, "A", sf::Color(34, 197, 94), "SELECT", sc);
	bx = DrawButtonBadge(bx, by, "B", sf::Color(239, 68, 68), "BACK", sc);
	bx = DrawButtonBadge(bx, by, "LB/RB", sf::Color(56, 132, 224), "SWITCH", sc);
	DrawButtonBadge(bx, by, "STICK", sf::Color(71, 85, 105), "NAVIGATE", sc);
}

void DrawGUIBackground(float scale) {
	DrawGUIFrame();

	float W = (float)Winsys.resolution.width;
	if (Tex.GetTexture(T_TITLE) != nullptr) {
		const sf::Texture& titleTex = Tex.GetSFTexture(T_TITLE);
		sf::Sprite logo(titleTex);
		float tw = (float)titleTex.getSize().x;
		float targetW = std::min(W * 0.40f, 440.f * scale);
		float s = (tw > 0.f) ? (targetW / tw) : (0.5f * scale);
		logo.setScale(s, s);
		logo.setPosition((W - tw * s) * 0.5f, 8.f);
		Winsys.draw(logo);
	}
}

void DrawCursor() {
	static sf::Sprite s(Tex.GetSFTexture(MOUSECURSOR));
	static bool init = false;
	if (!init) {
		s.setScale((double) Winsys.resolution.width / 1400, (double) Winsys.resolution.width / 1400);
		init = true;
	}
	s.setPosition(cursor_pos.x, cursor_pos.y);
	Winsys.draw(s);
}


// ------------------ Main GUI functions ---------------------------------------------

void DrawGUI() {
	for (std::size_t i = 0; i < Widgets.size(); i++)
		if (Widgets[i]->GetVisible())
			Widgets[i]->Draw();
	if (param.ice_cursor && !State::manager.gamepad_active)
		DrawCursor();
	State::manager.DrawFadeOverlay();
}

TWidget* ClickGUI(int x, int y) {
	TWidget* clicked = nullptr;
	for (std::size_t i = 0; i < Widgets.size(); i++) {
		if (Widgets[i]->Click(x, y)) {
			clicked = Widgets[i];
			lock_focussed = focussed;
		}
	}
	return clicked;
}

TWidget* MouseMoveGUI(int x, int y) {
	if (x != 0 || y != 0) {
		focussed = -1;
		for (std::size_t i = 0; i < Widgets.size(); i++) {
			Widgets[i]->MouseMove(cursor_pos.x, cursor_pos.y);
			if (Widgets[i]->focussed())
				focussed = (int)i;
		}
	}
	if (focussed == -1) {
		focussed = lock_focussed;
		if (focussed != -1) {
			Widgets[focussed]->focus = true;
			Widgets[focussed]->Focussed();
		}
		return 0;
	}

	return Widgets[focussed];
}

TWidget* KeyGUI(sf::Keyboard::Key key, bool released) {
	if (!released) {
		switch (key) {
			case sf::Keyboard::Tab:
				if (sf::Keyboard::isKeyPressed(sf::Keyboard::LShift) || sf::Keyboard::isKeyPressed(sf::Keyboard::RShift))
					DecreaseFocus();
				else
					IncreaseFocus();
				break;
			case sf::Keyboard::Up:
				if (!locked_UD)
					DecreaseFocus();
				break;
			case sf::Keyboard::Left:
				if (!locked_LR)
					DecreaseFocus();
				break;
			case sf::Keyboard::Down:
				if (!locked_UD)
					IncreaseFocus();
				break;
			case sf::Keyboard::Right:
				if (!locked_LR)
					IncreaseFocus();
				break;
			default:
				break;
		}
	}
	if (focussed == -1)
		return 0;
	Widgets[focussed]->Key(key, released);
	return Widgets[focussed];
}

TWidget* TextEnterGUI(char text) {
	if (focussed == -1)
		return 0;
	Widgets[focussed]->TextEnter(text);
	return Widgets[focussed];
}

void SetFocus(TWidget* widget) {
	if (!widget)
		focussed = -1;
	else
		for (std::size_t i = 0; i < Widgets.size(); i++) {
			if (Widgets[i] == widget) {
				Widgets[i]->focus = true;
				Widgets[i]->Focussed();
				focussed = (int)i;
				break;
			} else if (Widgets[i]->focus) {
				Widgets[i]->focus = false;
				Widgets[i]->Focussed();
			}
		}
}

void IncreaseFocus() {
	if (focussed >= 0) {
		Widgets[focussed]->focus = false;
		Widgets[focussed]->Focussed();
	}

	focussed++;
	if (focussed >= (int)Widgets.size())
		focussed = 0;
	int end = focussed;
	// Select only active widgets
	do {
		if (Widgets[focussed]->GetActive() && Widgets[focussed]->GetInteractive())
			break;

		focussed++;
		if (focussed >= (int)Widgets.size())
			focussed = 0;
	} while (end != focussed);

	if (focussed >= 0) {
		Widgets[focussed]->focus = true;
		Widgets[focussed]->Focussed();
	}
	lock_focussed = focussed;
}
void DecreaseFocus() {
	if (focussed >= 0) {
		Widgets[focussed]->focus = false;
		Widgets[focussed]->Focussed();
	}

	if (focussed > 0)
		focussed--;
	else
		focussed = (int)Widgets.size()-1;
	int end = focussed;
	// Select only active widgets
	do {
		if (Widgets[focussed]->GetActive() && Widgets[focussed]->GetInteractive())
			break;

		if (focussed > 0)
			focussed--;
		else
			focussed = (int)Widgets.size()-1;
	} while (end != focussed);

	if (focussed >= 0) {
		Widgets[focussed]->focus = true;
		Widgets[focussed]->Focussed();
	}
	lock_focussed = focussed;
}

void ResetGUI() {
	for (std::size_t i = 0; i < Widgets.size(); i++)
		delete Widgets[i];
	Widgets.clear();
	focussed = 0;
	lock_focussed = -1;
	locked_LR = locked_UD = false;
}

// ---------------------------------------------------------------

int AutoYPosN(int percent) {
	return Winsys.resolution.height * percent / 100;
}

TArea AutoAreaN(int top_perc, int bott_perc, unsigned int w) {
	TArea res;
	res.top = AutoYPosN(top_perc);
	res.bottom = AutoYPosN(bott_perc);
	if (w > Winsys.resolution.width) w = Winsys.resolution.width;
	res.left = (Winsys.resolution.width - w) / 2;
	res.right = Winsys.resolution.width - res.left;
	return res;
}
