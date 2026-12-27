// Stage 1649 (GAME_SPEC §13.27, §13.28, §13.33): the hand the compendium body's tests share, a person's pace: the pointer goes where a
// hand goes, a frame at a time, and finds a thing only where the screen shows it; and the body's rectangle checks (RB1).
#pragma once

#include "lab/a11y.hpp"
#include "lab/name_cards.hpp"
#include "lab/text_spans.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>
#include "pupil.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace refbody {

struct Box {
	float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
	bool has(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; }
};

struct Hand {
	std::unique_ptr<lab::Ui> ui;
	float x = 100.0f, y = 1000.0f;
	bool held = false;
	std::vector<lab::Ui::NameCardView> cards;
	explicit Hand(const std::string &bench = "data/benches/fizz.json") {
		std::string why;
		ui = lab::Ui::open(pupil::read(bench), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
		pause(0.5);
	}
	void frame() {
		ui->pointer(x, y, held);
		ui->frame(1.0 / 60.0);
		ui->draw();
		cards = ui->name_cards();
	}
	void glide(float tx, float ty, double seconds) {
		const float ax = x, ay = y;
		const int n = std::max(1, static_cast<int>(std::lround(seconds * 60.0)));
		for (int k = 1; k <= n; ++k) {
			const double t = static_cast<double>(k) / n;
			const float s = static_cast<float>(t * t * t * (10.0 - 15.0 * t + 6.0 * t * t));
			x = ax + (tx - ax) * s;
			y = ay + (ty - ay) * s;
			frame();
		}
	}
	void pause(double seconds) {
		for (int k = 0; k < static_cast<int>(std::lround(seconds * 60.0)); ++k) {
			frame();
		}
	}
	void click() {
		held = true;
		frame();
		held = false;
		frame();
	}
	bool seen(const std::string &what, float &px, float &py) const {
		return ui->locate(what, px, py) && px >= 0.0f && px < 1920.0f && py >= 0.0f && py < 1080.0f;
	}
	bool seen(const std::string &what) const {
		float px = 0.0f, py = 0.0f;
		return seen(what, px, py);
	}
	// to a thing where the screen shows it (a person's reach), and a click on it
	void press(const std::string &what) {
		float px = 0.0f, py = 0.0f;
		if (!seen(what, px, py) && seen("booknote:clock", px, py)) { // (the notebook in the clock's menu: the hand rests on its pill)
			glide(px, py, 0.4);
			pause(0.4);
		}
		REQUIRE_MESSAGE(seen(what, px, py), what << " not on the screen");
		glide(px, py, 0.4);
		pause(0.1);
		REQUIRE_MESSAGE(ui->name_at(x, y) == what, "at " << what << ": " << ui->name_at(x, y));
		click();
		pause(0.2);
	}
	void type(const std::string &text) {
		for (const char c : text) {
			ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
			pause(0.15);
		}
	}
	void open_compendium() {
		press("notebook");
		press("notebook:tab:reference");
		press("notebook:ref:compendium");
	}
	void remember(const std::string &progress) {
		std::string why;
		REQUIRE_MESSAGE(ui->set_progress(progress, why), why);
	}
	const lab::Ui::NameCardView *card(const std::string &name) const {
		for (const lab::Ui::NameCardView &c : cards) {
			if (c.name == name && c.open) {
				return &c;
			}
		}
		return nullptr;
	}
	int alpha_of(const std::string &text) {
		const lab::DrawList &list = ui->draw();
		for (const lab::DrawCommand &c : list.commands) {
			if (c.type == lab::DrawCommand::Text && text == list.text.c_str() + c.first) {
				return static_cast<int>(c.color & 0xffu);
			}
		}
		return -1;
	}
	int count_text(const std::string &text) {
		const lab::DrawList &list = ui->draw();
		int n = 0;
		for (const lab::DrawCommand &c : list.commands) {
			n += c.type == lab::DrawCommand::Text && text == list.text.c_str() + c.first ? 1 : 0;
		}
		return n;
	}
	int count_prefix(const std::string &prefix) {
		const lab::DrawList &list = ui->draw();
		int n = 0;
		for (const lab::DrawCommand &c : list.commands) {
			n += c.type == lab::DrawCommand::Text && std::string(list.text.c_str() + c.first).rfind(prefix, 0) == 0 ? 1 : 0;
		}
		return n;
	}
#ifndef REFBODY_BASE // (the pins' file compiles on a base that has no tab)
	void tab(const Box &b, bool open = true) { ui->set_reference_tab(b.x, b.y, b.w, b.h, open); }
#endif
};

inline std::string progress_of(const std::vector<std::string> &met, const std::vector<std::string> &looked) {
	nlohmann::json j{ { "format", "chem-progress/1" }, { "done", nlohmann::json::array() } };
	if (!met.empty()) {
		j["met"] = met;
	}
	if (!looked.empty()) {
		j["looked"] = looked;
	}
	return j.dump();
}

inline std::vector<std::string> many() {
	return { "sodium_chloride", "sodium_chloride_aq", "copper_sulfate_pentahydrate", "copper_sulfate", "malachite", "water", "hydrochloric_acid_aq", "sodium_hydroxide_aq",
		"calcium_carbonate", "copper_oxide", "carbon_dioxide", "oxygen", "nitrogen", "hydrogen", "copper", "zinc", "magnesium", "iron", "silver_chloride", "barium_sulfate",
		"acetic_acid_aq", "ammonia_aq", "ethanol", "iodine", "chlorine", "helium", "sodium_bicarbonate", "sodium_carbonate", "potassium_nitrate", "calcium_hydroxide" };
}

// ---- RB1 (GAME_SPEC §18): nothing a body in a rectangle draws, and nothing it answers a press on, is outside the rectangle

// the commands first .. first + count of a list, each within BOX (a stroke's half width, a text's width at its size, its ascent and descent)
inline std::string check_RB1(const lab::DrawList &list, size_t first, size_t count, const Box &box) {
	constexpr float EPS = 0.75f;
	const auto inside = [&](float lx, float ly, float lw, float lh) { return lx >= box.x - EPS && ly >= box.y - EPS && lx + lw <= box.x + box.w + EPS && ly + lh <= box.y + box.h + EPS; };
	for (size_t k = first; k < first + count && k < list.commands.size(); ++k) {
		const lab::DrawCommand &c = list.commands[k];
		bool ok = true;
		switch (c.type) {
		case lab::DrawCommand::Rect:
		case lab::DrawCommand::Outline:
		case lab::DrawCommand::Image:
			ok = inside(c.x - c.width * 0.5f * (c.type == lab::DrawCommand::Outline ? 1.0f : 0.0f), c.y, c.w + c.width * (c.type == lab::DrawCommand::Outline ? 1.0f : 0.0f), c.h);
			break;
		case lab::DrawCommand::Line:
			ok = inside(std::min(c.x, c.w) - c.width * 0.5f, std::min(c.y, c.h) - c.width * 0.5f, std::fabs(c.w - c.x) + c.width, std::fabs(c.h - c.y) + c.width);
			break;
		case lab::DrawCommand::Circle:
			ok = inside(c.x - c.w, c.y - c.w, 2.0f * c.w, 2.0f * c.w);
			break;
		case lab::DrawCommand::Polygon:
			for (int32_t p = 0; p < c.count && ok; ++p) {
				const float px = list.points[static_cast<size_t>(2 * (c.first + p))], py = list.points[static_cast<size_t>(2 * (c.first + p) + 1)];
				ok = inside(px, py, 0.0f, 0.0f);
			}
			break;
		case lab::DrawCommand::Text: {
			const std::string s = list.text.c_str() + c.first;
			const auto face = static_cast<lab::typeset::Face>(c.w >= 1.0f ? static_cast<int>(c.w) - 1 : 0);
			const float width = static_cast<float>(lab::typeset::width(s, c.h, face));
			ok = inside(c.x, c.y - 0.8f * c.h, width, 1.05f * c.h);
			break;
		}
		default:
			break;
		}
		if (!ok) {
			return "command " + std::to_string(k) + " (type " + std::to_string(c.type) + (c.type == lab::DrawCommand::Text ? ", \"" + std::string(list.text.c_str() + c.first) + "\"" : std::string()) + ") at " +
					std::to_string(c.x) + ", " + std::to_string(c.y) + " is outside " + std::to_string(box.x) + ", " + std::to_string(box.y) + ", " + std::to_string(box.w) + " x " + std::to_string(box.h);
		}
	}
	return {};
}

// the elements of the tree named by the compendium's body that lie not within BOX ("" none)
inline std::string check_RB1_names(const std::vector<lab::a11y::Element> &tree, const Box &box) {
	constexpr float EPS = 0.75f;
	for (const lab::a11y::Element &e : tree) {
		const bool body = e.name.rfind("compendium:", 0) == 0 || e.name.rfind("ptable:", 0) == 0 || (e.name.rfind("page:", 0) == 0 && e.name.rfind("page:open:", 0) != 0);
		if (body && !(e.x >= box.x - EPS && e.y >= box.y - EPS && e.x + e.w <= box.x + box.w + EPS && e.y + e.h <= box.y + box.h + EPS)) {
			return e.name + " at " + std::to_string(e.x) + ", " + std::to_string(e.y) + ", " + std::to_string(e.w) + " x " + std::to_string(e.h) + " is outside " + std::to_string(box.x) + ", " + std::to_string(box.y) +
					", " + std::to_string(box.w) + " x " + std::to_string(box.h);
		}
	}
	return {};
}

#ifndef REFBODY_BASE
// what the body added to the screen's draw list: the commands a tab's opening puts in (first, count), from two paints of the same state
struct Extra {
	lab::DrawList list; // the list WITH the body
	size_t first = 0, count = 0;
};

inline Extra body_of(Hand &hand, const Box &box) {
	hand.tab(box, false);
	const lab::DrawList without = hand.ui->draw();
	hand.tab(box, true);
	Extra out;
	out.list = hand.ui->draw();
	const auto same = [](const lab::DrawCommand &a, const lab::DrawCommand &b) { return std::memcmp(&a, &b, sizeof a) == 0; };
	const size_t n = without.commands.size(), m = out.list.commands.size();
	REQUIRE(m >= n);
	size_t i = 0;
	while (i < n && same(without.commands[i], out.list.commands[i])) {
		++i;
	}
	out.first = i;
	out.count = m - n;
	for (size_t k = i + out.count; k < m; ++k) { // (all else as it was)
		REQUIRE_MESSAGE(same(out.list.commands[k], without.commands[k - out.count]), "the tab changed more than its own commands, at " << k);
	}
	return out;
}

#endif

} // namespace refbody
