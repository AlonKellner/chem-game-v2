#pragma once

// (Stage 679, GAME_SPEC §13.1 "The lab across the screen, its panels behind booknotes") the way a hand reaches a name of
// the screen as it is now, for a test's own hand that glides there a frame at a time: straight to it where it is on the
// screen; in a shut panel, by the panel's booknote (over it the panel opens) and across into the panel (its reach keeps
// it open; Stage 1326: rested on until it opens, lab::BOOKNOTE_REST_S); under an open panel, off the panels
// first (the top bar's empty part). Finding it moves the screen's pointer;
// it is put back where the hand was, as the hand was (`down`), before the way is given.

#include "lab/a11y.hpp"
#include "lab/ui.hpp"

#include <array>
#include <string>
#include <vector>

namespace reach {

inline bool way_to(lab::Ui &ui, const std::string &what, float from_x, float from_y, bool down, std::vector<std::array<float, 2>> &way) {
	way.clear();
	float x = 0.0f, y = 0.0f;
	ui.pointer(from_x, from_y, down); // (from where the hand is: the screen's pointer may have been left elsewhere)
	if (ui.locate(what, x, y)) {
		way.push_back({ x, y });
		return true;
	}
	for (const lab::a11y::Element &note : ui.elements()) {
		if (note.group != "booknotes") {
			continue;
		}
		const float bx = note.x + note.w / 2.0f, by = note.y + note.h / 2.0f;
		ui.pointer(bx, by, down);
		ui.hand_rests(lab::BOOKNOTE_REST_S); // (Stage 1326: its panel opens once the hand rests on it)
		if (ui.locate(what, x, y)) {
			const float ex = x > bx ? note.x + note.w + 24.0f : note.x - 24.0f; // (into the panel beside it, on its side)
			// (Stage 779: the clock's menu opens under its pill: into it downward)
			// (Stage 1326: rested on, a leg standing on it, until its panel opens)
			way = y > note.y + note.h ? std::vector<std::array<float, 2>>{ { bx, by }, { bx, by }, { bx, note.y + note.h + 12.0f }, { x, y } } : std::vector<std::array<float, 2>>{ { bx, by }, { bx, by }, { ex, by }, { x, y } };
			ui.pointer(from_x, from_y, down);
			return true;
		}
	}
	ui.pointer(1450.0f, 32.0f, down);
	const bool off = ui.locate(what, x, y);
	if (off) {
		way = { { 1450.0f, 32.0f }, { x, y } };
	}
	ui.pointer(from_x, from_y, down);
	return off;
}

// (Stage 779) A control in the clock's menu, reached at a person's pace: where `what` is not on the screen but the clock's
// pill is, the hand glides from (from_x, from_y) to the pill over 0.4 s and rests there 0.4 s (the menu opens), and the
// glide that follows starts from the pill. False, nothing moved, where `what` is already shown or there is no pill. One
// place for every test whose hand goes to a control the menu holds (the notebook, the experiments, pause, reset, ...).
inline bool rest_on_pill(lab::Ui &ui, const std::string &what, float &from_x, float &from_y) {
	float x = 0.0f, y = 0.0f, cx = 0.0f, cy = 0.0f;
	if (ui.locate(what, x, y) || !ui.locate("booknote:clock", cx, cy)) {
		return false;
	}
	for (int f = 1; f <= 24; ++f) {
		const float s = static_cast<float>(f) / 24.0f;
		ui.pointer(from_x + (cx - from_x) * s, from_y + (cy - from_y) * s, false);
		ui.frame(1.0 / 60.0);
	}
	for (int f = 0; f < 24; ++f) {
		ui.frame(1.0 / 60.0);
	}
	from_x = cx;
	from_y = cy;
	return true;
}

// The name found as a hand that jumps finds it (a test's click: no frames between): where it is now; else the panel it is
// in opened by its booknote and the pointer left just inside it (the panel's reach keeps it open while the hand goes on to
// it); else off the panels (the top bar's empty part), the pointer left there. Its button up: a thing is carried so (a
// click takes it up, another puts it down); a test that holds the button down goes by reach::way_to.
inline bool locate(lab::Ui &ui, const std::string &what, float &x, float &y) {
	if (ui.locate(what, x, y)) {
		return true;
	}
	const bool down = false;
	std::vector<lab::a11y::Element> notes;
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.group == "booknotes") {
			notes.push_back(e);
		}
	}
	for (const lab::a11y::Element &note : notes) {
		const float bx = note.x + note.w / 2.0f, by = note.y + note.h / 2.0f;
		ui.pointer(bx, by, down);
		ui.hand_rests(lab::BOOKNOTE_REST_S); // (Stage 1326: its panel opens once the hand rests on it)
		if (ui.locate(what, x, y)) {
			if (y > note.y + note.h) {
				ui.pointer(bx, note.y + note.h + 12.0f, down); // (Stage 779: into the clock's menu, under its pill)
			} else {
				ui.pointer(x > bx ? note.x + note.w + 24.0f : note.x - 24.0f, by, down); // (into the panel beside it, on its side)
			}
			if (ui.locate(what, x, y)) {
				return true;
			}
		}
	}
	ui.pointer(1450.0f, 32.0f, down);
	return ui.locate(what, x, y);
}

} // namespace reach
