// Stage 1941 (GAME_SPEC §13.7 Puzzles, the help layer; the user, 2027-01-02T09:47:24Z: "I want the help menu to be somewhere with the rest of the
// top menus, the clock and the health bars. Maybe as just a question mark icon in a ciruclar/square button, so it's compact"):
// a puzzle's help is a small square with a question mark in the top row, its card under it. Played at a person's pace.
#include "lab/a11y.hpp"
#include "lab/text_metrics.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reference_hand.hpp"
#include <doctest/doctest.h>
#include <algorithm>
#include <cmath>
#include <optional>
#include <string>

namespace {

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

lab::a11y::Element told(lab::Ui &ui, const std::string &name) {
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name == name) {
			return e;
		}
	}
	return {};
}

void open_puzzle(refbody::Hand &h, const std::string &id) {
	std::string why;
	REQUIRE_MESSAGE(h.ui->puzzles(pupil::puzzles_from_one(), why, data_file), why);
	h.ui->press("menu:experiments");
	h.pause(0.2);
	REQUIRE(h.ui->press("menu:puzzles"));
	h.pause(0.2);
	REQUIRE(h.ui->press("experiment:" + id));
	h.pause(0.5);
}

// the help's card as it is painted: 540 wide, white; none: w 0
lab::DrawCommand card_of(lab::Ui &ui) {
	lab::DrawCommand out{};
	for (const lab::DrawCommand &c : ui.draw().commands) {
		if (c.type == lab::DrawCommand::Rect && (c.color >> 8) == 0xffffffu && std::fabs(c.w - 540.0f) < 1.0f) {
			out = c;
		}
	}
	return out;
}

} // namespace

TEST_CASE("help top: a question mark in a small square stands in the top row, clear of the bars and the clock, and is told as help (Stage 1941)") {
	refbody::Hand h;
	open_puzzle(h, "one_cup_short");
	const lab::a11y::Element help = told(*h.ui, "booknote:help");
	REQUIRE(help.w > 0.0f);
	CHECK(help.w == help.h);
	CHECK(help.w <= 52.0f);
	CHECK(help.y + help.h <= 64.0f); // in the top row, over the room
	CHECK(help.label.find("help") != std::string::npos);
	for (const lab::a11y::Element &e : h.ui->elements()) {
		if (e.name == help.name || e.w <= 0.0f || e.y >= 64.0f || e.w > 1000.0f) {
			continue;
		}
		const bool apart = e.x + e.w <= help.x || help.x + help.w <= e.x || e.y + e.h <= help.y || help.y + help.h <= e.y;
		CHECK_MESSAGE(apart, e.name << " lies on the help's button");
	}
	int marks = 0, words = 0;
	const lab::DrawList &d = h.ui->draw();
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text) {
			const std::string said = d.text.c_str() + c.first;
			marks += said == "?" && c.x > help.x && c.x < help.x + help.w && c.y > help.y && c.y < help.y + help.h;
			words += said == "help";
		}
	}
	CHECK(marks == 1);
	CHECK(words == 0);
}

TEST_CASE("help top: a hand that rests on the question mark opens the card under it, goes down to a hint and presses it, leaves and it folds; a click keeps it (Stage 1941)") {
	refbody::Hand h;
	open_puzzle(h, "one_cup_short");
	float x = 0.0f, y = 0.0f;
	REQUIRE(h.seen("booknote:help", x, y));
	h.glide(x, y, 0.5);
	h.pause(0.6);
	const lab::a11y::Element help = told(*h.ui, "booknote:help");
	const lab::DrawCommand card = card_of(*h.ui);
	REQUIRE(card.w > 0.0f);
	CHECK(card.y >= help.y + help.h); // under the button, not on it
	CHECK(card.y - (help.y + help.h) <= 12.0f);
	REQUIRE(h.seen("hint", x, y));
	h.glide(x, y, 0.8); // aslant across the gap, slowly: it stays open
	REQUIRE(h.seen("hint", x, y));
	h.click();
	h.pause(0.1);
	CHECK(told(*h.ui, "hint:shown").w > 0.0f);
	h.glide(960.0f, 700.0f, 0.5);
	h.pause(0.5);
	CHECK(card_of(*h.ui).w == 0.0f);
	REQUIRE(h.seen("booknote:help", x, y));
	h.glide(x, y, 0.5);
	h.pause(0.6);
	h.click();
	h.glide(960.0f, 700.0f, 0.5);
	h.pause(0.5);
	CHECK(card_of(*h.ui).w > 0.0f); // pinned
	CHECK(told(*h.ui, "hint:shown").w > 0.0f);
}

TEST_CASE("help top: the card pinned as its puzzle is solved goes down under the next puzzle's button, a little each frame, and no word of it lies under the button (Stage 1941)") {
	refbody::Hand h;
	open_puzzle(h, "pour_apart");
	float x = 0.0f, y = 0.0f;
	REQUIRE(h.seen("booknote:help", x, y));
	h.glide(x, y, 0.5);
	h.pause(0.6);
	h.click();
	h.glide(960.0f, 700.0f, 0.5);
	h.pause(0.3);
	float last = card_of(*h.ui).y;
	REQUIRE(last > 0.0f);
	const float shut = last;
	std::string why;
	const auto pour = [](const char *from, const char *to, double ml) {
		return std::string(R"({"do": "pour", "from": ")") + from + R"(", "to": ")" + to + (ml > 0.0 ? "\", \"ml\": " + std::to_string(ml) : std::string("\", \"all\": true")) + "}";
	};
	const std::string wait = R"({"do": "wait", "seconds": 60})";
	for (const std::string &c : { pour("acid", "cup_a", 0), wait, pour("layers", "cup_c", 28), pour("layers", "cup_b", 0), wait }) {
		REQUIRE_MESSAGE(h.ui->lab().command(c, why), c << ": " << why);
		h.pause(1.0 / 60.0);
		const float now = card_of(*h.ui).y;
		CHECK(std::fabs(now - last) <= 4.0f);
		last = now;
	}
	for (int f = 0; f < 1800 && told(*h.ui, "puzzle:next_solved").w <= 0.0f; ++f) {
		h.pause(1.0 / 60.0);
		const float now = card_of(*h.ui).y;
		CHECK(std::fabs(now - last) <= 4.0f);
		last = now;
	}
	for (int f = 0; f < 30; ++f) {
		h.pause(1.0 / 60.0);
		const float now = card_of(*h.ui).y;
		CHECK(std::fabs(now - last) <= 4.0f);
		last = now;
	}
	const lab::a11y::Element next = told(*h.ui, "puzzle:next_solved");
	REQUIRE(next.w > 0.0f);
	CHECK(last >= next.y + next.h);
	CHECK(last > shut);
}

TEST_CASE("help top: while the passes compile, the card that says so covers no button of the top row, and the question mark opens its card by the hand (Stage 1941)") {
	refbody::Hand h;
	open_puzzle(h, "one_cup_short");
	h.ui->set_preparing(3, 15);
	h.pause(0.3);
	lab::DrawCommand over{};
	float words_end = 0.0f;
	const lab::DrawList &d = h.ui->draw();
	for (size_t k = 0; k < d.commands.size(); ++k) {
		const lab::DrawCommand &c = d.commands[k];
		if (c.type != lab::DrawCommand::Text) {
			continue;
		}
		const std::string said = d.text.c_str() + c.first;
		if (said.rfind("Preparing the optical pass", 0) == 0) {
			for (size_t g = 0; g < k; ++g) { // (its card: the last fill under its words)
				const lab::DrawCommand &r = d.commands[g];
				if (r.type == lab::DrawCommand::Rect && c.x >= r.x && c.x < r.x + r.w && c.y >= r.y && c.y < r.y + r.h) {
					over = r;
				}
			}
		}
		if (said.rfind("Preparing the optical pass", 0) == 0 || said.rfind("the lab works meanwhile", 0) == 0) {
			words_end = std::max(words_end, c.x + static_cast<float>(lab::typeset::width(said, c.h)));
		}
	}
	REQUIRE(over.w > 0.0f);
	CHECK(words_end <= over.x + over.w - 8.0f);
	int top = 0;
	for (const lab::a11y::Element &e : h.ui->elements()) {
		if (e.w <= 0.0f || e.y >= 64.0f || e.w > 1000.0f) {
			continue;
		}
		++top;
		const bool apart = e.x + e.w <= over.x || over.x + over.w <= e.x || e.y + e.h <= over.y || over.y + over.h <= e.y;
		CHECK_MESSAGE(apart, e.name << " lies under the card");
	}
	CHECK(top >= 3); // (the help, the gear, the clock)
	float x = 0.0f, y = 0.0f;
	REQUIRE(h.seen("booknote:help", x, y));
	h.glide(x, y, 0.5);
	h.pause(0.6);
	CHECK(card_of(*h.ui).w > 0.0f);
	h.click();
	h.glide(960.0f, 700.0f, 0.5);
	h.pause(0.5);
	CHECK(card_of(*h.ui).w > 0.0f); // pinned by the click: the press was the button's
}

TEST_CASE("help top: the tags of the goals handed in to Storage leave Supplies' tiles as it opens, a little a frame, and stand again once it is shut (Stage 1941)") {
	refbody::Hand h("data/benches/lab.json");
	// (how much of the tags beside the Storage tab is seen: the most opaque "#" of them)
	const auto seen = [&]() {
		const lab::DrawList &d = h.ui->draw();
		uint32_t most = 0;
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text && d.text[static_cast<size_t>(c.first)] == '#' && c.x < 200.0f && c.y > 600.0f) {
				most = std::max(most, c.color & 0xffu);
			}
		}
		return static_cast<int>(most);
	};
	REQUIRE(seen() == 255);
	float x = 0.0f, y = 0.0f;
	REQUIRE(h.seen("booknote:supplies", x, y));
	// rested on, the panel slides in, and out once the pointer leaves it: the tags fade with it
	int was = 255, step = 0, between = 0;
	const auto watch = [&](double seconds) {
		for (int k = 0; k < static_cast<int>(std::lround(seconds * 60.0)); ++k) {
			h.frame();
			const int now = seen();
			step = std::max(step, std::abs(now - was));
			between += now > 0 && now < 255 ? 1 : 0;
			was = now;
		}
	};
	h.x = x;
	h.y = y;
	watch(1.5);
	CHECK(seen() == 0);
	CHECK(between >= 5);
	between = 0;
	h.x = 1200.0f;
	h.y = 600.0f;
	watch(1.5);
	CHECK(seen() == 255);
	CHECK(between >= 5);
	CHECK(step <= 80); // (never there in one frame and gone in the next)
	// pressed, the panel stands open at once (Stage 1326), and no tag is left on it
	h.press("booknote:supplies");
	CHECK(seen() == 0);
}
