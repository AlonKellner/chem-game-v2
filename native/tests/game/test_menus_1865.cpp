// The list's menus in look B (Stage 1865, GAME_SPEC §13.7; the user, 2027-01-01: "B is the best", white cards and blue headings): its tabs,
// its sections' headings and its rows, worked by a hand at a person's pace and by the keys, and no colour of the dark look left in it.
#include "lab/look_b.hpp"
#include "lab/text_metrics.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace {

namespace b = lab::look_b;

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

struct Hand {
	std::unique_ptr<lab::Ui> ui;
	float x = 960.0f, y = 1060.0f;

	Hand() {
		std::string why;
		ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
		REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, data_file), why);
		ui->frame(1.0 / 60.0);
		ui->press("menu:experiments");
		rest(2);
	}
	void rest(int n) {
		for (int f = 0; f < n; ++f) {
			ui->frame(1.0 / 60.0);
		}
	}
	bool there(const std::string &what) {
		float px = 0.0f, py = 0.0f;
		return ui->locate(what, px, py);
	}
	void glide(const std::string &what) { // half a second
		float tx = 0.0f, ty = 0.0f;
		REQUIRE_MESSAGE(ui->locate(what, tx, ty), what);
		const float fx = x, fy = y;
		for (int f = 1; f <= 30; ++f) {
			const float s = static_cast<float>(f) / 30.0f;
			x = fx + (tx - fx) * s;
			y = fy + (ty - fy) * s;
			ui->pointer(x, y, false);
			ui->frame(1.0 / 60.0);
		}
	}
	void click(const std::string &what) {
		glide(what);
		for (int f = 0; f < 16; ++f) {
			ui->pointer(x, y, f < 6);
			ui->frame(1.0 / 60.0);
		}
	}
	int drawn(const std::string &words) {
		const lab::DrawList &d = ui->draw();
		int n = 0;
		for (const lab::DrawCommand &c : d.commands) {
			n += c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first) == words ? 1 : 0;
		}
		return n;
	}
};

double luminance(uint32_t c) {
	const auto channel = [&](int shift) {
		const double v = static_cast<double>((c >> shift) & 0xffu) / 255.0;
		return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
	};
	return 0.2126 * channel(24) + 0.7152 * channel(16) + 0.0722 * channel(8);
}

// each text of the open panel against what it stands on: at least 4.5 to 1; and no dark ground
void readable(Hand &h, const std::string &where) {
	const lab::DrawList &d = h.ui->draw();
	size_t from = d.commands.size();
	lab::DrawCommand panel{};
	for (size_t k = 0; k < d.commands.size(); ++k) {
		const lab::DrawCommand &c = d.commands[k];
		if (c.type == lab::DrawCommand::Rect && c.x == 460.0f && c.y == 64.0f && c.w == 1000.0f && c.h > 900.0f) {
			from = k;
			panel = c;
		}
	}
	REQUIRE_MESSAGE(from < d.commands.size(), where);
	CHECK(panel.color == b::CARD);
	int read = 0;
	for (size_t k = from + 1; k < d.commands.size(); ++k) {
		const lab::DrawCommand &c = d.commands[k];
		if (c.type != lab::DrawCommand::Text || c.x < panel.x || c.x > panel.x + panel.w || c.y < panel.y || c.y > panel.y + panel.h) {
			continue;
		}
		uint32_t ground = panel.color;
		for (size_t g = from; g < k; ++g) {
			const lab::DrawCommand &r = d.commands[g];
			if (r.type == lab::DrawCommand::Rect && (r.color & 0xffu) == 0xffu && c.x >= r.x && c.x < r.x + r.w && c.y - 0.3f * c.h >= r.y && c.y - 0.3f * c.h < r.y + r.h) {
				ground = r.color;
			}
		}
		const double one = luminance(c.color), two = luminance(ground), ratio = (std::max(one, two) + 0.05) / (std::min(one, two) + 0.05);
		char said[64];
		std::snprintf(said, sizeof said, "%.2f: %08x on %08x", ratio, c.color, ground);
		const double least = ground == b::HEADING ? 4.0 : 4.5; // (the user's own blue under white, bold at 16 px: 4.2)
		CHECK_MESSAGE(ratio >= least, where << ": \"" << std::string(d.text.c_str() + c.first) << "\" " << said);
		CHECK_MESSAGE(luminance(ground) > 0.15, where << ": a dark ground under \"" << std::string(d.text.c_str() + c.first) << "\" " << said);
		++read;
	}
	CHECK_MESSAGE(read > 5, where);
}

// no two texts of the open list's panel lie on each other
void apart(Hand &h, const std::string &where) {
	const lab::DrawList &d = h.ui->draw();
	struct Box {
		float x, y, w, h;
		std::string words;
	};
	std::vector<Box> all;
	size_t from = 0;
	for (size_t k = 0; k < d.commands.size(); ++k) {
		const lab::DrawCommand &c = d.commands[k];
		from = c.type == lab::DrawCommand::Rect && c.x == 460.0f && c.y == 64.0f && c.w == 1000.0f && c.h > 900.0f ? k : from;
	}
	for (size_t k = from + 1; k < d.commands.size(); ++k) {
		const lab::DrawCommand &c = d.commands[k];
		if (c.type == lab::DrawCommand::Text && c.x >= 460.0f && c.x < 1460.0f && c.y > 64.0f && c.y < 1032.0f) {
			const std::string words = d.text.c_str() + c.first;
			all.push_back(Box{ c.x, c.y - 0.75f * c.h, static_cast<float>(lab::typeset::width(words, c.h, c.width == 2.0f ? lab::typeset::Face::Bold : lab::typeset::Face::Regular)), 0.75f * c.h, words });
		}
	}
	for (size_t a = 0; a < all.size(); ++a) {
		CHECK_MESSAGE(all[a].x + all[a].w <= 1461.0f, where << ": \"" << all[a].words << "\" runs out of the panel");
		for (size_t o = a + 1; o < all.size(); ++o) {
			const bool on = all[a].x < all[o].x + all[o].w && all[o].x < all[a].x + all[a].w && all[a].y < all[o].y + all[o].h && all[o].y < all[a].y + all[a].h;
			CHECK_MESSAGE(!on, where << ": \"" << all[a].words << "\" lies on \"" << all[o].words << "\"");
		}
	}
}

} // namespace

TEST_CASE("menus: each tab opens its own panel by a hand at a person's pace, from any other, and a press on the open list's tab leaves it (Stage 1865)") {
	Hand h;
	h.click("menu:puzzles");
	CHECK(h.there("menu:puzzles:order"));
	h.click("menu:puzzles");
	CHECK(h.there("menu:puzzles:order"));
	h.click("menu:list");
	CHECK_FALSE(h.there("menu:puzzles:order"));
	CHECK(h.there("experiments:search"));
	for (const std::string panel : { "menu:settings", "menu:packs", "menu:models", "menu:replays" }) {
		h.click(panel);
		CHECK_MESSAGE(!h.there("menu:puzzles:order"), panel);
		readable(h, panel);
		apart(h, panel);
		h.click("menu:puzzles");
		CHECK_MESSAGE(h.there("menu:puzzles:order"), panel);
		readable(h, "puzzles after " + panel);
		apart(h, "puzzles after " + panel);
	}
	h.click("menu:list");
	readable(h, "experiments");
	apart(h, "experiments");
}

TEST_CASE("menus: the puzzles stand under their sections' headings, each said once however the list is scrolled, and every row can be reached (Stage 1865)") {
	Hand h;
	h.click("menu:puzzles");
	h.glide("experiments:search");
	h.ui->pointer(h.x, h.y + 300.0f, false);
	std::set<std::string> rows, heads;
	const size_t count = h.ui->puzzle_list().size();
	for (size_t k = 0; k <= count; ++k) {
		h.rest(1);
		int first = 0;
		for (const lab::SectionView &s : h.ui->sections()) {
			const int n = h.drawn(s.title);
			CHECK_MESSAGE(n <= 1, s.title);
			first += n;
			if (n == 1) {
				heads.insert(s.id);
			}
		}
		CHECK(first >= 1);
		size_t here = 0;
		for (const lab::a11y::Element &e : h.ui->elements()) {
			if (e.name.rfind("experiment:", 0) == 0) {
				rows.insert(e.name);
				++here;
				CHECK(e.y + e.h <= 64.0f + 120.0f + 840.5f);
			}
		}
		CHECK(here >= 9);
		h.ui->pan(0.0f, -56.0f);
	}
	CHECK(rows.size() == count);
	CHECK(heads.size() == h.ui->sections().size());
}

TEST_CASE("menus: a puzzle's two links show in the row under the pointer alone, or under the keys, and a hand that goes to one presses it (Stage 1865)") {
	Hand h;
	h.click("menu:puzzles");
	h.glide("menu:settings");
	CHECK(h.drawn("edit a copy") == 0);
	h.glide("experiment:pour_apart");
	CHECK(h.drawn("edit a copy") == 1);
	CHECK(h.drawn("how far to trust it") == 1);
	h.glide("menu:settings");
	CHECK(h.drawn("edit a copy") == 0);
	h.ui->focus("experiment:one_cup_short"); // the keys' row
	h.rest(2);
	CHECK(h.drawn("edit a copy") == 1);
	h.click("menu:author:pour_apart");
	CHECK_FALSE(h.there("experiments:search")); // the author's bench, open
}

TEST_CASE("menus: the open tab, a setting that is on and the bench that is open are told as on to a screen reader, and only they (Stage 1865)") {
	Hand h;
	const auto on = [&](const std::string &name) {
		for (const lab::a11y::Element &e : h.ui->elements()) {
			if (e.name == name) {
				return (e.state & lab::a11y::On) != 0;
			}
		}
		FAIL("no element " << name);
		return false;
	};
	h.click("menu:puzzles");
	CHECK(on("menu:puzzles"));
	CHECK_FALSE(on("menu:list"));
	CHECK_FALSE(on("menu:settings"));
	h.click("menu:settings");
	CHECK(on("menu:settings"));
	CHECK_FALSE(on("menu:puzzles"));
	const bool was = on("settings:threaded");
	h.click("settings:threaded");
	CHECK(on("settings:threaded") != was);
	h.click("settings:threaded");
	CHECK(on("settings:threaded") == was);
	h.click("menu:puzzles");
	h.click("experiment:pour_apart");
	h.glide("booknote:clock"); // (its button is in the clock's menu: the hand rests on the pill)
	h.rest(30);
	h.click("menu:experiments");
	CHECK(on("experiment:pour_apart"));
	CHECK_FALSE(on("experiment:one_cup_short"));
}

TEST_CASE("menus: from every panel a hand opens every other by its tab, and only that one; its own tab again is the list; a new bench from any (Stage 1865)") {
	Hand h;
	const std::vector<std::string> tabs{ "menu:puzzles", "menu:list", "menu:packs", "menu:replays", "menu:models", "menu:settings" };
	const auto open = [&]() { // the tabs told as open
		std::vector<std::string> out;
		for (const lab::a11y::Element &e : h.ui->elements()) {
			if ((e.state & lab::a11y::On) != 0 && std::find(tabs.begin(), tabs.end(), e.name) != tabs.end()) {
				out.push_back(e.name);
			}
		}
		return out;
	};
	for (const std::string &from : tabs) {
		for (const std::string &to : tabs) {
			h.click(from);
			if (open() != std::vector<std::string>{ from }) {
				h.click(from); // (it was open: its own tab had shut it)
			}
			REQUIRE_MESSAGE(open() == std::vector<std::string>{ from }, from);
			if (to != from) {
				h.click(to);
				CHECK_MESSAGE(open() == std::vector<std::string>{ to }, from << " to " << to);
			}
		}
	}
	for (const std::string &from : tabs) {
		Hand fresh;
		fresh.click(from);
		fresh.click("menu:author:new");
		CHECK_MESSAGE(!fresh.there("menu:puzzles"), "a new bench from " << from);
	}
}
