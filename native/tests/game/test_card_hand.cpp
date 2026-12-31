// (Stage 779; the user, 2026-12-23, inbox request 673, the second rejection: "Something is very wrong here. I want to
// solve this problem at the root") The cards beside what the pointer is over, held to what a person sees, frame by frame:
// the experiment opened as the game opens it (its menu, its own fitted view, never the whole room), the pointer moved as a
// hand moves it (eased, overshooting its mark and coming back, pausing, passing over the vessel, the card and the bar),
// each frame's card read off the screen's own draw list. Each test checks the sequence, not only where it ends.
//
// Every frame's pointer is written as a play ("chem-play/1": the same steps, a frame each, a picture each) into
// $CARD_PLAYS when it is set, so a host plays the same frames on the GPU and shows them (make card-strips).
#include "lab/lab.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>
#include "pupil.hpp"
#include "reach.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

// a card on the screen: its rectangle, and its texts in the order drawn
struct Card {
	bool shown = false;
	float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
	std::vector<std::string> lines;
	bool same_place(const Card &o) const {
		return shown && o.shown && std::fabs(x - o.x) < 0.5f && std::fabs(y - o.y) < 0.5f && std::fabs(w - o.w) < 0.5f && std::fabs(h - o.h) < 0.5f;
	}
	// what it says, its numbers left out (the lab runs: a reading's last digit may move)
	std::string words() const {
		std::string out;
		for (const std::string &l : lines) {
			for (const char c : l) {
				out += (c >= '0' && c <= '9') || c == '.' ? '#' : c;
			}
			out += " | ";
		}
		return out;
	}
	// the layer it tells: "layer k of n..." or "its liquid"; "" the vessel whole
	std::string layer() const {
		for (const std::string &l : lines) {
			if (l.rfind("layer ", 0) == 0 || l == "its liquid") {
				return l;
			}
		}
		return "";
	}
	std::string said() const {
		std::string out = shown ? "" : "(no card)";
		for (const std::string &l : lines) {
			out += l + " | ";
		}
		return out;
	}
};

// the card that names `id` (its name the first text on it), as the screen draws it now
Card card_of(lab::Ui &ui, const std::string &id) {
	const lab::DrawList &d = ui.draw();
	Card out;
	// (Stage 1773) the card as the player has it: found by its layers bar, whatever words it tells
	if (float bx = 0.0f, by = 0.0f; ui.locate("card-bar:" + id + "@0", bx, by)) {
		const lab::DrawCommand *card = nullptr;
		for (const lab::DrawCommand &c : d.commands) {
			const bool about = c.type == lab::DrawCommand::Rect && c.width >= 2.0f && c.w >= 60.0f && bx >= c.x && bx <= c.x + c.w && by >= c.y && by <= c.y + c.h;
			card = about && (card == nullptr || c.w * c.h < card->w * card->h) ? &c : card;
		}
		if (card != nullptr) {
			out.shown = true;
			out.x = card->x, out.y = card->y, out.w = card->w, out.h = card->h;
			for (const lab::DrawCommand &c : d.commands) {
				if (c.type == lab::DrawCommand::Text && c.x >= out.x && c.x <= out.x + out.w && c.y >= out.y && c.y <= out.y + out.h) {
					out.lines.emplace_back(&d.text[static_cast<size_t>(c.first)]);
				}
			}
			return out;
		}
	}
	for (const lab::DrawCommand &t : d.commands) {
		if (t.type != lab::DrawCommand::Text || std::string(&d.text[static_cast<size_t>(t.first)]) != id) {
			continue;
		}
		const lab::DrawCommand *card = nullptr;
		for (const lab::DrawCommand &c : d.commands) {
			// (its name at its top: the card's own first line)
			const bool about = c.type == lab::DrawCommand::Rect && c.width >= 2.0f && c.w >= 120.0f && t.x >= c.x && t.x <= c.x + c.w && t.y >= c.y && t.y <= c.y + 48.0f;
			card = about && (card == nullptr || c.w * c.h < card->w * card->h) ? &c : card;
		}
		if (card == nullptr) {
			continue;
		}
		out.shown = true;
		out.x = card->x, out.y = card->y, out.w = card->w, out.h = card->h;
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text && c.x >= out.x && c.x <= out.x + out.w && c.y >= out.y && c.y <= out.y + out.h) {
				out.lines.emplace_back(&d.text[static_cast<size_t>(c.first)]);
			}
		}
		return out;
	}
	return out;
}

// a burner's card: the card its knobs are on (none: not shown)
Card knobs_of(lab::Ui &ui, const std::string &burner) {
	float x = 0.0f, y = 0.0f;
	Card out;
	if (!ui.locate("knob:gas:" + burner + "@0", x, y)) {
		return out;
	}
	const lab::DrawList &d = ui.draw();
	const lab::DrawCommand *card = nullptr;
	for (const lab::DrawCommand &c : d.commands) {
		const bool about = c.type == lab::DrawCommand::Rect && c.width >= 2.0f && c.w >= 120.0f && x >= c.x && x <= c.x + c.w && y >= c.y && y <= c.y + c.h;
		card = about && (card == nullptr || c.w * c.h < card->w * card->h) ? &c : card;
	}
	if (card != nullptr) {
		out.shown = true;
		out.x = card->x, out.y = card->y, out.w = card->w, out.h = card->h;
	}
	return out;
}

// A hand at a person's pace: the screen opened as the game opens it, then moved a frame at a time; every frame's pointer a
// step of the play it writes
struct Hand {
	std::unique_ptr<lab::Ui> ui;
	std::string name, steps;
	float x = 960.0f, y = 140.0f;
	bool down = false;
	int frame = 0;
	std::function<void(int)> each; // (after each frame: what the test reads)

	Hand(const std::string &experiment, const std::string &called) : name(called) {
		std::string why;
		ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why); // (the game's first bench, as the host opens it)
		REQUIRE_MESSAGE(ui != nullptr, why);
		// (the catalogue, read as the host reads it)
		REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
		// (an experiment chosen from the menu, as a person opens it; none: the game's first bench, as it opens)
		run((experiment.empty() ? std::string() : R"({"to": "menu:experiments", "button": "click"}, {"to": "experiment:)" + experiment + R"(", "button": "click"}, )") + R"({"to": [960, 140], "frames": 120, "mark": "opened"})", false);
	}
	~Hand() {
		const char *dir = std::getenv("CARD_PLAYS");
		if (dir != nullptr && *dir != '\0') {
			std::ofstream out(std::string(dir) + "/" + name + ".json");
			out << R"({"format": "chem-play/1", "note": "Stage 779: test_card_hand.cpp's )" << name << R"(, a frame a step, a picture each", "steps": [)" << steps << "]}\n";
		}
	}
	void run(const std::string &more, bool read = true) {
		lab::Play play;
		std::string why;
		REQUIRE_MESSAGE(lab::Play::read(R"({"format": "chem-play/1", "steps": [)" + more + "]}", play, why), why);
		while (play.next(*ui)) {
			ui->frame(1.0 / 60.0);
			ui->draw(); // (as the host draws each frame)
			REQUIRE_MESSAGE(play.missed().empty(), play.missed());
			if (read) {
				++frame;
				if (each) {
					each(frame);
				}
			}
		}
		steps += (steps.empty() ? "" : ", ") + more;
	}
	void step(float to_x, float to_y, const char *button = nullptr) {
		char buf[160];
		std::snprintf(buf, sizeof buf, R"({"to": [%.1f, %.1f], "shot": "%s-%04d"%s%s%s})", to_x, to_y, name.c_str(), frame + 1, button != nullptr ? R"(, "button": ")" : "", button != nullptr ? button : "", button != nullptr ? "\"" : "");
		x = to_x, y = to_y;
		// (one frame of the hand, as the play written plays it: a Play read a step at a time would let the button go
		// between its steps, the play whole holds it)
		const bool was = held;
		if (button != nullptr && std::string(button) == "down") {
			ui->pointer(x, y, was);
			held = true;
			ui->pointer(x, y, true);
		} else if (button != nullptr && std::string(button) == "up") {
			held = false;
			ui->pointer(x, y, false);
		} else {
			ui->pointer(x, y, held);
		}
		ui->frame(1.0 / 60.0);
		ui->draw();
		++frame;
		if (each) {
			each(frame);
		}
		steps += std::string(steps.empty() ? "" : ", ") + buf;
	}
	bool held = false;
	// to (tx, ty) in `seconds`, eased (a minimum-jerk reach), past it by `over` px and back, bowed aside by `bow` px
	void glide(float tx, float ty, double seconds, float over = 0.0f, float bow = 0.0f) {
		const float ax = x, ay = y, dx = tx - ax, dy = ty - ay, len = std::max(1e-3f, std::hypot(dx, dy));
		const float ux = dx / len, uy = dy / len;
		const int n = std::max(1, static_cast<int>(std::lround(seconds * 60.0)));
		const int out = over > 0.0f ? static_cast<int>(0.8 * n) : n; // (the reach past it, then back)
		const auto jerk = [](double t) { return t * t * t * (10.0 - 15.0 * t + 6.0 * t * t); };
		for (int k = 1; k <= n; ++k) {
			float px = 0.0f, py = 0.0f;
			if (k <= out) {
				const float s = static_cast<float>(jerk(static_cast<double>(k) / out)), b = bow * static_cast<float>(std::sin(3.14159265358979 * k / out));
				px = ax + (dx + ux * over) * s - uy * b;
				py = ay + (dy + uy * over) * s + ux * b;
			} else {
				const float s = static_cast<float>(jerk(static_cast<double>(k - out) / (n - out)));
				px = tx + ux * over * (1.0f - s);
				py = ty + uy * over * (1.0f - s);
			}
			step(px, py);
		}
	}
	void pause(double seconds) {
		for (int k = 0; k < static_cast<int>(std::lround(seconds * 60.0)); ++k) {
			step(x, y);
		}
	}
	void press() {
		down = true;
		step(x, y, "down");
	}
	void release() {
		down = false;
		step(x, y, "up");
	}
	void at(const std::string &what, float &px, float &py) {
		REQUIRE_MESSAGE(ui->locate(what, px, py), what);
	}
	// where a thing is as a hand finds it (Stage 290: brought into the view first, where it is out of it)
	void find(const std::string &what, float &px, float &py) {
		REQUIRE_MESSAGE(reach::locate(*ui, what, px, py), what);
	}
};

} // namespace

// (the user: "With the cursor on the details bar, the layer's details don't show"; "the details change height and
// content as the cursor moves onto them"; "they can stay up and flicker while the cursor is above the vessel")
static void two_layers_hovered(bool facts) {
	Hand hand("layers", "vessel_card");
	hand.ui->set_card_facts(facts); // (Stage 1773: facts on, the older card's rows, which the layer's words are read from; off, the player's compact card, steady the same)
	const std::string id = "beaker";
	std::vector<Card> seen; // (each frame's card, from the first frame read)
	std::vector<std::string> phase_of;
	std::vector<float> pointer_y;
	std::string phase = "to the vessel";
	hand.each = [&](int) {
		seen.push_back(card_of(*hand.ui, id));
		phase_of.push_back(phase);
		pointer_y.push_back(hand.y);
	};
	int layers = 0;
	{
		const lab::LabView v = hand.ui->lab().view();
		const auto it = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &i) { return i.id == id; });
		REQUIRE(it != v.items.end());
		layers = static_cast<int>(it->layers.size());
		REQUIRE(layers >= 2);
	}
	const std::string n = std::to_string(layers), top = "layer 1 of " + n + ", the top", bottom = "layer " + n + " of " + n + ", the bottom";
	float vx = 0.0f, vy = 0.0f;
	hand.find("item:" + id, vx, vy);
	hand.glide(vx, vy, 0.7, 24.0f, 18.0f); // (to it, past it and back)
	hand.pause(0.7); // (past the card's half second of rest, Stage 1764)
	const size_t first = static_cast<size_t>(std::find_if(seen.begin(), seen.end(), [](const Card &c) { return c.shown; }) - seen.begin());
	REQUIRE_MESSAGE(first < seen.size(), "no card for the vessel hovered");
	const Card placed = seen.back(); // (where it is as the person, paused, sees it)
	// the bar's layers where the person sees them now
	float tx = 0.0f, ty = 0.0f, bx = 0.0f, by = 0.0f;
	hand.at("card-layer:" + id + "@0", tx, ty);
	hand.at("card-layer:" + id + "@" + std::to_string(layers - 1), bx, by);
	phase = "to the top layer on the bar";
	hand.glide(tx, ty, 0.8, 16.0f, -20.0f);
	phase = "on the top layer";
	const size_t top_from = seen.size();
	hand.pause(0.6);
	const size_t top_to = seen.size();
	phase = "down the bar";
	hand.glide(bx, by, 1.2);
	phase = "on the bottom layer";
	const size_t bottom_from = seen.size();
	hand.pause(0.6);
	const size_t bottom_to = seen.size();
	phase = "over the card's text";
	hand.glide(bx, placed.y + 24.0f, 0.5); // (up the bar and out by the card's top, over no neighbour: a neighbour under the card wins the pointer, Stage 1764)
	hand.glide(placed.x + placed.w - 24.0f, placed.y + 30.0f, 0.6, 10.0f); // (a corner of the card's text over no neighbour: where one lies under the card it wins the pointer, Stage 1764)
	hand.pause(0.4);
	phase = "back over the vessel";
	hand.glide(vx, placed.y + 24.0f, 0.2); // (along the card's top, over no neighbour, then down onto the vessel: a hand off the card and off the vessel is a card's grace, 0.2 s, Stage 1764)
	hand.glide(vx, vy + 10.0f, 0.3, 20.0f, 12.0f);
	hand.pause(0.3);
	const float edge_x = vx < placed.x ? placed.x + 10.0f : placed.x + placed.w - 10.0f;
	const float across_y = std::min(std::max(vy + 10.0f, placed.y + 30.0f), placed.y + placed.h - 30.0f);
	hand.glide(edge_x, across_y, 0.2, 20.0f, 12.0f); // (up again by the way of the calm route, reversed: across the gap to the card's edge, up it, and to the card's corner, over no neighbour: Stage 1764)
	hand.glide(edge_x, placed.y + 24.0f, 0.2);
	hand.glide(placed.x + placed.w - 24.0f, placed.y + 30.0f, 0.3, 10.0f);
	hand.pause(0.4);
	phase = "back over the vessel, calmly";
	// a person who has read the card goes calmly back at main's pace; the hand is off the card and the vessel only for the gap itself
	// (Stage 1764: along the card's top, where no neighbour lies under it, and down its edge nearest the vessel, before main's way across)
	hand.glide(edge_x, placed.y + 24.0f, 0.4);
	hand.glide(edge_x, across_y, 0.2);
	hand.glide(vx, vy + 10.0f, 0.8, 20.0f, 12.0f);
	hand.pause(0.3);
	phase = "up the vessel and off its top";
	const size_t up_from = seen.size();
	hand.glide(vx, vy - 140.0f, 1.0);
	hand.pause(0.4);
	phase = "away";
	hand.glide(700.0f, 90.0f, 0.6); // (the wall over the bench: nothing there)
	hand.pause(0.6);
	const size_t away_to = seen.size();
	// the card, shown, is where it first showed, the same size, every frame it shows
	for (size_t k = first; k < seen.size(); ++k) {
		if (seen[k].shown) {
			CHECK_MESSAGE(seen[k].same_place(seen[first]), "frame " << k << " (" << phase_of[k] << "): the card at " << seen[k].x << "," << seen[k].y << " " << seen[k].w << "x" << seen[k].h << ", it first showed at " << seen[first].x << "," << seen[first].y << " " << seen[first].w << "x" << seen[first].h);
		}
	}
	// shown every frame from its first until the pointer goes away: never gone and back (flicker)
	size_t gone = seen.size();
	for (size_t k = first; k < seen.size(); ++k) {
		if (!seen[k].shown) {
			gone = k;
			break;
		}
	}
	for (size_t k = gone; k < seen.size(); ++k) {
		CHECK_MESSAGE(!seen[k].shown, "frame " << k << " (" << phase_of[k] << "): the card back after it went at frame " << gone << " (" << phase_of[gone] << ")");
	}
	CHECK_MESSAGE(gone < away_to, "the card stayed with the pointer gone away");
	// it goes once the pointer has left the vessel, upward off its top or away, and not before: never while the pointer is
	// on the vessel, its card, or on the way between them
	if (gone < seen.size()) {
		CHECK_MESSAGE((phase_of[gone] == "up the vessel and off its top" || phase_of[gone] == "away"), "the card went at frame " << gone << " (" << phase_of[gone] << ")");
		CHECK_MESSAGE((phase_of[gone] == "away" || pointer_y[gone] < vy - 60.0f), "the card went at frame " << gone << " with the pointer at " << pointer_y[gone] << ", the vessel's middle at " << vy);
	}
	// on the bar's top layer: that layer's own, every frame of the pause; on its bottom, its own; down the bar, never back
	for (size_t k = top_from; facts && k < top_to; ++k) {
		CHECK_MESSAGE(seen[k].layer() == top, "frame " << k << " on the top layer: " << seen[k].said());
		CHECK_MESSAGE(seen[k].words() == seen[top_from].words(), "frame " << k << " on the top layer, the card changed: " << seen[k].said());
	}
	for (size_t k = bottom_from; facts && k < bottom_to; ++k) {
		CHECK_MESSAGE(seen[k].layer() == bottom, "frame " << k << " on the bottom layer: " << seen[k].said());
		CHECK_MESSAGE(seen[k].words() == seen[bottom_from].words(), "frame " << k << " on the bottom layer, the card changed: " << seen[k].said());
	}
	// the layers it tells, frame by frame, as the pointer goes up the vessel and off it: each layer passed once, from the
	// lower up, never back to one passed; off the liquid, the last kept or the vessel whole, and not a layer again after it
	const auto number = [](const std::string &l) { return l.rfind("layer ", 0) == 0 ? std::atoi(l.c_str() + 6) : l == "its liquid" ? 1 : 0; };
	std::vector<std::string> told;
	for (size_t k = up_from; k < away_to; ++k) {
		if (seen[k].shown && (told.empty() || told.back() != seen[k].layer())) {
			told.push_back(seen[k].layer());
		}
	}
	std::string sequence;
	for (const std::string &t : told) {
		sequence += "[" + t + "] ";
	}
	for (size_t k = 1; facts && k < told.size(); ++k) {
		const int was = number(told[k - 1]), now = number(told[k]);
		CHECK_MESSAGE((now == 0 || (was != 0 && now < was)), "up the vessel and off it the card told, in turn: " << sequence);
	}
}

TEST_CASE("card hand: a vessel of two layers hovered, its card steady in place and size from the first frame it shows to the last; the pointer on its bar's top layer and then its bottom tells each, never back; passing over the vessel and off it, no flicker (Stage 779)") {
	two_layers_hovered(true);
}

TEST_CASE("card hand: a vessel of two layers hovered, its compact card (the layers bar alone) steady in place and size, never flickering, going once the pointer has left (Stage 1773)") {
	two_layers_hovered(false);
}

// (the user: "the burner controls still can't be used")
TEST_CASE("card hand: a burner under a beaker, hovered, its card's gas knob reached across the beaker, past the knob and back, pressed and turned round at a person's pace: its gas follows step by step and stays where let go; then its air knob turned back to three tenths, step by step, the gas left as it was; the card does not move (Stage 779)") {
	// (the game's first bench, as it opens, no tutorial holding the hand: a gas burner taken from the supplies onto the bench)
	Hand hand("", "burner_knob");
	float bx = 0.0f, by = 0.0f;
	hand.at("booknote:supplies", bx, by); // (Supplies opened as a person opens it: the pointer on its booknote)
	hand.glide(bx, by, 0.8, 14.0f, 12.0f);
	hand.pause(0.4);
	hand.at("item:burner", bx, by); // (its box, in the panel the booknote opened)
	hand.glide(bx, by, 0.5, 8.0f, 6.0f);
	hand.pause(0.3);
	hand.press(); // (a click on its box: taken, in hand)
	hand.pause(0.1);
	hand.release();
	CHECK(hand.ui->lab().last_taken() == "burner");
	float sx = 0.0f, sy = 0.0f;
	hand.find("square:26,21", sx, sy);
	hand.glide(sx, sy, 0.9, 0.0f, 30.0f);
	hand.pause(0.2);
	hand.press(); // (a click on a square: set down there)
	hand.pause(0.1);
	hand.release();
	hand.pause(0.3);
	hand.glide(sx + 260.0f, sy - 260.0f, 0.5); // (the hand off it, as after setting a thing down)
	hand.pause(1.0);
	std::string id;
	{
		const lab::LabView v = hand.ui->lab().view();
		for (const lab::ItemView &i : v.items) {
			id = i.kind == "burner" && i.place == "bench" && id.empty() ? i.id : id;
		}
	}
	if (id.empty()) {
		const lab::LabView v = hand.ui->lab().view();
		for (const lab::ItemView &i : v.items) {
			if (i.kind == "burner") {
				MESSAGE(i.id << " " << i.place);
			}
		}
		MESSAGE("square at " << sx << "," << sy << "; taken '" << hand.ui->lab().last_taken() << "'");
	}
	REQUIRE_MESSAGE(!id.empty(), "no burner set on the bench");
	std::vector<Card> cards;
	std::vector<double> valve, air;
	hand.each = [&](int) {
		cards.push_back(knobs_of(*hand.ui, id));
		const lab::LabView v = hand.ui->lab().view();
		const auto it = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &i) { return i.id == id; });
		valve.push_back(it != v.items.end() ? it->valve : -1.0);
		air.push_back(it != v.items.end() ? it->air : -1.0);
	};
	hand.find("item:" + id, bx, by);
	hand.glide(bx, by, 0.7, 20.0f, 14.0f);
	hand.pause(0.6); // (hovered: its card)
	if (cards.empty() || !cards.back().shown) { // (what the screen says about the burner, to see why)
		const lab::DrawList &d = hand.ui->draw();
		std::string near;
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text && std::fabs(c.x - bx) < 500.0f && std::fabs(c.y - by) < 400.0f) {
				near += std::string(&d.text[static_cast<size_t>(c.first)]) + " @" + std::to_string(static_cast<int>(c.x)) + "," + std::to_string(static_cast<int>(c.y)) + " | ";
			}
		}
		float dx = 0.0f, dy = 0.0f;
		MESSAGE("the burner at " << bx << "," << by << "; details open: " << hand.ui->locate("details:close", dx, dy) << "; texts near: " << near);
		const lab::LabView v = hand.ui->lab().view();
		for (const lab::ItemView &i : v.items) {
			MESSAGE(i.id << " " << i.kind << " place " << i.place);
		}
	}
	REQUIRE_MESSAGE((!cards.empty() && cards.back().shown), "no knobs' card for the burner hovered and clicked");
	const Card placed = cards.back();
	const size_t shown_from = cards.size() - 1;
	float kx = 0.0f, ky = 0.0f;
	hand.at("knob:gas:" + id + "@0", kx, ky);
	// the arc's places, as the person sees the knob now: none to six tenths
	std::vector<std::pair<float, float>> arc;
	for (int k = 0; k <= 40; ++k) {
		float ax = 0.0f, ay = 0.0f;
		hand.at("knob:gas:" + id + "@" + std::to_string(0.6 * k / 40.0), ax, ay);
		arc.emplace_back(ax, ay);
	}
	// to the knob by way of what stands over the burner (a hand's way crosses it: up over the flask), past the knob and back
	hand.glide(bx + 0.3f * (kx - bx), by - 90.0f, 0.2);
	hand.glide(kx, ky, 0.5, 18.0f, -16.0f);
	hand.pause(0.3);
	const size_t pressed = cards.size();
	hand.press();
	for (const auto &[ax, ay] : arc) { // (round, two thirds of a second)
		hand.step(ax, ay);
	}
	hand.pause(0.3);
	hand.release();
	const size_t let_go = cards.size();
	hand.pause(0.5);
	// then its air: across to the air knob, pressed where it stands, turned back to three tenths
	REQUIRE(!air.empty());
	const double air_from = air.back();
	float qx = 0.0f, qy = 0.0f;
	hand.at("knob:air:" + id + "@" + std::to_string(air_from), qx, qy);
	std::vector<std::pair<float, float>> back;
	for (int k = 0; k <= 30; ++k) {
		float ax = 0.0f, ay = 0.0f;
		hand.at("knob:air:" + id + "@" + std::to_string(air_from + (0.3 - air_from) * k / 30.0), ax, ay);
		back.emplace_back(ax, ay);
	}
	hand.glide(qx, qy, 0.5, 14.0f, 10.0f);
	hand.pause(0.3);
	const size_t air_pressed = cards.size();
	hand.press();
	for (const auto &[ax, ay] : back) {
		hand.step(ax, ay);
	}
	hand.pause(0.3);
	hand.release();
	const size_t air_let_go = cards.size();
	hand.pause(0.5);
	hand.glide(700.0f, 90.0f, 0.6);
	hand.pause(0.3);
	// the air, frame by frame: down with the pointer, a little at a time, never up, to three tenths; the gas left as it was
	for (size_t k = air_pressed + 1; k < air_let_go && k < air.size(); ++k) {
		CHECK_MESSAGE(air[k] <= air[k - 1] + 1e-9, "frame " << k << ": air back from " << air[k - 1] << " to " << air[k]);
		CHECK_MESSAGE(air[k - 1] - air[k] <= 0.05, "frame " << k << ": air from " << air[k - 1] << " to " << air[k] << " in one frame");
		CHECK_MESSAGE(valve[k] == doctest::Approx(valve[let_go - 1]), "frame " << k << ": the gas moved with the air, to " << valve[k]);
	}
	CHECK_MESSAGE(air[air_let_go - 1] == doctest::Approx(0.3).epsilon(0.05), "the air let go at " << air[air_let_go - 1]);
	// the knobs' card where it first showed, every frame from then until the pointer went away
	for (size_t k = shown_from; k < air_let_go + 30 && k < cards.size(); ++k) {
		CHECK_MESSAGE(cards[k].same_place(placed), "frame " << k << ": the knobs' card at " << cards[k].x << "," << cards[k].y << " (shown " << cards[k].shown << "), first at " << placed.x << "," << placed.y);
	}
	// the gas, frame by frame: none until pressed, then up with the pointer, a little at a time, never down, to six tenths
	for (size_t k = 0; k < pressed && k < valve.size(); ++k) {
		CHECK_MESSAGE(valve[k] == doctest::Approx(0.0), "frame " << k << ": gas " << valve[k] << " before the knob was pressed");
	}
	for (size_t k = pressed + 1; k < let_go && k < valve.size(); ++k) {
		CHECK_MESSAGE(valve[k] >= valve[k - 1] - 1e-9, "frame " << k << ": gas back from " << valve[k - 1] << " to " << valve[k]);
		CHECK_MESSAGE(valve[k] - valve[k - 1] <= 0.05, "frame " << k << ": gas from " << valve[k - 1] << " to " << valve[k] << " in one frame");
	}
	REQUIRE(!valve.empty());
	if (!(valve[let_go - 1] == doctest::Approx(0.6).epsilon(0.05))) { // (what the screen says, to see why)
		const lab::DrawList &d = hand.ui->draw();
		std::string all;
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text && (c.y < 140.0f || c.y > 980.0f)) {
				all += std::string(&d.text[static_cast<size_t>(c.first)]) + " | ";
			}
		}
		MESSAGE("the knob at " << kx << "," << ky << "; the screen's edges say: " << all);
	}
	CHECK_MESSAGE(valve[let_go - 1] == doctest::Approx(0.6).epsilon(0.05), "the gas let go at " << valve[let_go - 1]);
}
