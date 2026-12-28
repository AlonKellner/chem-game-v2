#pragma once

// (Stage 679, GAME_SPEC §13.1 "The lab across the screen, its panels behind booknotes") the way a hand reaches a name of
// the screen as it is now, for a test's own hand that glides there a frame at a time: straight to it where it is on the
// screen; in a shut panel, by the panel's booknote (over it the panel opens) and across into the panel (its reach keeps
// it open; Stage 1326: rested on until it opens, lab::BOOKNOTE_REST_S); under an open panel, off the panels
// first (the top bar's empty part). Finding it moves the screen's pointer;
// it is put back where the hand was, as the hand was (`down`), before the way is given.

#include "lab/a11y.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <array>
#include <string>
#include <vector>

namespace reach {

// (Stage 1575) after a dip, the frames until its light is at its most: the loop spent, its drop's salt all gone into the
// flame (it leaves the loop from nought as the loop dries and heats), at 60 a second; ten minutes at most. Its seconds
inline double to_dip_peak(lab::Ui &ui) {
	const auto loaded = [&ui] {
		for (const lab::ItemView &v : ui.lab().view().items) {
			if (!v.flame_bead.empty()) {
				return true;
			}
		}
		return false;
	};
	int f = 0;
	for (; f < 36000 && loaded(); ++f) {
		ui.frame(1.0 / 60.0);
	}
	REQUIRE_MESSAGE(!loaded(), "its loop never came to be spent");
	return f / 60.0;
}

// (Stage 1607, docs/TDD_1607_THE_SUBJECT_IN_VIEW.md) What of WHAT ("item:flask") a test that zoomed to it would not see: "" where
// its top, its foot and its two sides are on the screen and nothing covers them. Since Stage 779 a zoom's subject may stand
// past the screen's foot, and a test of its pixels pass seeing little (Stage 1566). It asks for places alone: nothing is
// drawn, no record or count of rays moves.
inline std::string cut_off(const lab::Ui &ui, const std::string &what, const std::vector<std::string> &parts = { "0.5,0.0", "0.5,1.0", "0.0,0.5", "1.0,0.5" }) {
	std::string out;
	for (const std::string &part : parts) {
		float x = -1.0f, y = -1.0f;
		if (!ui.locate(what + "@" + part, x, y) || x < 0.0f || y < 0.0f || x > 1920.0f || y > 1080.0f) {
			out += (out.empty() ? "" : "; ") + what + " is not seen at " + part;
		}
	}
	return out;
}

// The same for a flame over BURNER ("item:burner"): the burner's top and middle are seen (its foot may be past the screen's), and
// over its top there is four times its height of the screen.
inline std::string flame_cut_off(const lab::Ui &ui, const std::string &burner) {
	std::string out = cut_off(ui, burner, { "0.5,0.0", "0.0,0.5", "0.5,0.5", "1.0,0.5" });
	float x = 0.0f, top = 0.0f, middle = 0.0f;
	if (out.empty() && ui.locate(burner + "@0.5,0.0", x, top) && ui.locate(burner + "@0.5,0.5", x, middle) && top < 8.0f * (middle - top)) {
		out = "the flame over " + burner + " may pass the screen's top: the burner's top at " + std::to_string(static_cast<int>(top)) + ", " + std::to_string(static_cast<int>(2.0f * (middle - top))) + " px tall";
	}
	return out;
}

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

// (Stage 779) A control behind a booknote that opens under the hand, reached at a person's pace: where `what` is not on
// the screen (or is empty: whatever the panel holds) but the booknote `note` is, the hand glides from (from_x, from_y)
// to the booknote over 0.4 s and rests there 0.4 s (its panel opens and settles), and the glide that follows starts from
// the booknote. False, nothing moved, where `what` is already shown or there is no such booknote.
inline bool rest_on_note(lab::Ui &ui, const std::string &note, const std::string &what, float &from_x, float &from_y) {
	float x = 0.0f, y = 0.0f, cx = 0.0f, cy = 0.0f;
	if ((!what.empty() && ui.locate(what, x, y)) || !ui.locate(note, cx, cy)) {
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

// (Stage 779) A control in the clock's menu: its pill first. One place for every test whose hand goes to a control the
// menu holds (the notebook, the experiments, pause, reset, ...).
inline bool rest_on_pill(lab::Ui &ui, const std::string &what, float &from_x, float &from_y) {
	return rest_on_note(ui, "booknote:clock", what, from_x, from_y);
}

// (Stage 1382) A control on a puzzle's help card, or what the card tells (`what` empty), the card folded to its tab: the
// tab first, as a person opens it. One place for every test whose hand goes to the card (next, previous, a hint, the
// walk-through) or reads it (its title, the tables it gives).
// The hand goes by the tab whenever it is not on the card already: the card open by the keys alone folds as the hand
// moves off it, as it does for a person.
inline bool on_help_card(const std::string &name) {
	if (name == "puzzle:next_solved") {
		return false; // (Stage 1670) the solved puzzle's own button, on the room's top: not the card's
	}
	for (const char *part : { "puzzle:", "hint:", "walkthrough:", "given:", "booknote:help" }) {
		if (name.rfind(part, 0) == 0) {
			return true;
		}
	}
	return false;
}

inline bool rest_on_help(lab::Ui &ui, const std::string &what, float &from_x, float &from_y) {
	if (!what.empty() && (!on_help_card(what) || on_help_card(ui.name_at(from_x, from_y)))) {
		return false; // (not the card's; or the hand on it already, which keeps it open)
	}
	return rest_on_note(ui, "booknote:help", "", from_x, from_y);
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
