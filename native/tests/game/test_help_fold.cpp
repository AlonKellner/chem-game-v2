// The puzzle's help card folded to its tab (GAME_SPEC §13.7 Puzzles, the help layer; Stage 1382, the user's look of
// 2026-12-25: "after I opened it fully, it covers a lot of the screen ... minimised by default until focused, and
// pinnable"): as the panels' booknotes are, the pointer resting on its tab opens it, a click on the tab pins it, the hand
// gone off it shuts it, and what was revealed stays. Played at a person's pace, a frame at a time.
#include "lab/a11y.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"
#include <doctest/doctest.h>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <array>
#include <cstdlib>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

struct Hand {
	std::unique_ptr<lab::Ui> ui;
	float x = 960.0f, y = 540.0f;

	Hand() {
		std::string why;
		ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
		REQUIRE_MESSAGE(ui->puzzles(pupil::puzzles_from_one(), why, data_file), why);
		ui->frame(1.0 / 60.0);
		ui->press("menu:experiments");
		ui->frame(1.0 / 60.0);
		REQUIRE(ui->press("menu:puzzles"));
		ui->frame(1.0 / 60.0);
		REQUIRE(ui->press("experiment:pour_apart"));
		ui->frame(1.0 / 60.0);
	}
	// the hand glides there over half a second, a frame at a time
	void glide(float to_x, float to_y) {
		for (int f = 1; f <= 30; ++f) {
			const float s = static_cast<float>(f) / 30.0f;
			ui->pointer(x + (to_x - x) * s, y + (to_y - y) * s, false);
			ui->frame(1.0 / 60.0);
		}
		x = to_x;
		y = to_y;
		const std::vector<lab::a11y::Element> tree = ui->elements();
		if (std::any_of(tree.begin(), tree.end(), [&](const lab::a11y::Element &e) { return e.group == "booknotes" && e.x <= x && x <= e.x + e.w && e.y <= y && y <= e.y + e.h; })) {
			for (double rested = 0.0; rested < lab::BOOKNOTE_REST_S + 1e-9; rested += 1.0 / 60.0) {
				ui->frame(1.0 / 60.0); // (Stage 1326) on a tab, the hand rests until it opens, as a person's does
			}
		}
	}
	void glide_to(const std::string &what) {
		float tx = 0.0f, ty = 0.0f;
		REQUIRE_MESSAGE(ui->locate(what, tx, ty), "not on the screen: " << what);
		glide(tx, ty);
	}
	// by the way a hand reaches it: over the tab, down into the card, onto it
	void reach_to(const std::string &what) {
		std::vector<std::array<float, 2>> way;
		REQUIRE_MESSAGE(reach::way_to(*ui, what, x, y, false, way), "no way to " << what);
		for (const auto &[wx, wy] : way) {
			glide(wx, wy);
		}
	}
	void click() {
		ui->pointer(x, y, true);
		ui->frame(1.0 / 60.0);
		ui->pointer(x, y, false);
		ui->frame(1.0 / 60.0);
	}
	bool there(const std::string &what) const {
		float tx = 0.0f, ty = 0.0f;
		return ui->locate(what, tx, ty);
	}
	std::optional<std::string> said(const std::string &name) const {
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name == name) {
				return e.value;
			}
		}
		return std::nullopt;
	}
};

bool has(const std::optional<std::string> &s, const std::string &part) {
	return s && s->find(part) != std::string::npos;
}

} // namespace

TEST_CASE("help fold: the card is folded to its tab on opening a puzzle; resting on the tab opens it, the hand gone off folds it, a hint revealed stays (Stage 1382)") {
	Hand h;
	REQUIRE(h.there("booknote:help"));
	CHECK(h.said("booknote:help") == "shut, not pinned");
	CHECK_FALSE(h.there("hint")); // folded: the card's buttons are not on the screen
	h.glide_to("booknote:help");
	CHECK(h.said("booknote:help") == "open, not pinned");
	CHECK(h.there("hint"));
	h.reach_to("hint");
	h.click();
	const std::string first = h.ui->puzzle_list()[0].hints[0];
	CHECK(has(h.said("hint:shown"), first));
	h.glide(960.0f, 700.0f); // off it, over the bench
	CHECK(h.said("booknote:help") == "shut, not pinned");
	CHECK_FALSE(h.there("hint"));
	CHECK_FALSE(h.said("hint:shown"));
	h.glide_to("booknote:help");
	CHECK(has(h.said("hint:shown"), first)); // what was revealed stays
}

TEST_CASE("help fold: a hand that brushes the tab on its way across opens nothing, at a person's pace (Stage 1382, Stage 1326's rest)") {
	Hand h;
	float tx = 0.0f, ty = 0.0f;
	REQUIRE(h.ui->locate("booknote:help", tx, ty));
	// across the tab in a third of a second, its few frames on it fewer than the rest's
	const float ax = tx - 300.0f, bx = tx + 300.0f;
	for (int f = 0; f <= 20; ++f) {
		h.ui->pointer(ax + (bx - ax) * static_cast<float>(f) / 20.0f, ty, false);
		h.ui->frame(1.0 / 60.0);
		CHECK_MESSAGE(h.said("booknote:help") == "shut, not pinned", "frame " << f);
		CHECK_FALSE(h.there("hint"));
	}
	h.ui->pointer(tx, ty, false); // then onto it, and resting: it opens
	for (double rested = 0.0; rested < lab::BOOKNOTE_REST_S + 1e-9; rested += 1.0 / 60.0) {
		h.ui->frame(1.0 / 60.0);
	}
	CHECK(h.said("booknote:help") == "open, not pinned");
}

TEST_CASE("help fold: a click on the tab pins the card open, the hand may go; another unpins it (Stage 1382)") {
	Hand h;
	h.glide_to("booknote:help");
	h.click();
	CHECK(h.said("booknote:help") == "pinned open: a press unpins it");
	h.glide(960.0f, 700.0f);
	CHECK(h.there("hint")); // pinned: open with the hand away
	h.glide_to("booknote:help");
	h.click();
	CHECK(h.said("booknote:help") == "open, not pinned");
	h.glide(960.0f, 700.0f);
	CHECK_FALSE(h.there("hint"));
	CHECK(h.said("booknote:help") == "shut, not pinned");
}

TEST_CASE("help fold: the card comes in over frames, never at once (SM1; Stage 1382)") {
	Hand h;
	float tx = 0.0f, ty = 0.0f;
	REQUIRE(h.ui->locate("booknote:help", tx, ty));
	const auto card_alpha = [&]() {
		h.ui->frame(1.0 / 60.0);
		const lab::DrawList &d = h.ui->draw();
		float hx = 0.0f, hy = 0.0f;
		int alpha = -1;
		if (h.ui->locate("hint", hx, hy)) {
			for (const lab::DrawCommand &c : d.commands) {
				if (c.type == lab::DrawCommand::Rect && c.x <= hx && hx <= c.x + c.w && c.y <= hy && hy <= c.y + c.h && c.h > 60.0f) {
					alpha = static_cast<int>(c.color & 0xffu); // the card under its hint button
				}
			}
		}
		return alpha;
	};
	h.ui->pointer(tx, ty, false); // straight onto the tab
	int at_first = card_alpha();
	for (int f = 0; f < 12 && at_first < 0; ++f) {
		at_first = card_alpha(); // (Stage 1326) it opens once the hand has rested there
	}
	CHECK(at_first >= 0);
	CHECK(at_first < 255);
	for (int f = 0; f < 30; ++f) {
		h.ui->frame(1.0 / 60.0);
	}
	CHECK(card_alpha() == 255);
}

TEST_CASE("help fold: the card turned back midway goes from where it had got to, a frame's share at a time (SM1; Stage 1382)") {
	Hand h;
	float tx = 0.0f, ty = 0.0f;
	REQUIRE(h.ui->locate("booknote:help", tx, ty));
	const auto card_alpha = [&]() {
		const lab::DrawList &d = h.ui->draw();
		int alpha = 0;
		for (const lab::DrawCommand &c : d.commands) {
			// the card: the panels' fill, 540 wide (Stage 1941: its tab is a button apart, over it), reaching below the tab (none painted: folded)
			if (c.type == lab::DrawCommand::Rect && (c.color >> 8) == 0xffffffu && std::abs(c.w - 540.0f) < 1.0f && c.y + c.h > ty + 60.0f) {
				alpha = static_cast<int>(c.color & 0xffu);
			}
		}
		return alpha;
	};
	int last = card_alpha();
	CHECK(last == 0); // folded
	h.ui->pointer(tx, ty, false); // onto the tab: it opens
	const int step = 255 / 12 + 2; // (a frame's share of 0.2 s, and rounding)
	for (int f = 0; f < 30; ++f) {
		if (f == 15) {
			h.ui->pointer(960.0f, 700.0f, false); // off it 0.1 s after its rest opened it: it folds
		}
		h.ui->frame(1.0 / 60.0);
		const int now = card_alpha();
		CHECK_MESSAGE(std::abs(now - last) <= step, "frame " << f << ": " << last << " to " << now);
		last = now;
	}
	CHECK(last == 0);
}

TEST_CASE("help fold: the keys: the focus on its tab opens the card, the focus elsewhere folds it (Stage 1382)") {
	Hand h;
	CHECK_FALSE(h.there("hint"));
	h.ui->focus("booknote:help");
	h.ui->frame(1.0 / 60.0);
	CHECK(h.said("booknote:help") == "open, not pinned");
	CHECK(h.there("hint"));
	h.ui->focus("hint");
	h.ui->frame(1.0 / 60.0);
	CHECK(h.there("hint")); // a name in the card keeps it open
	h.ui->focus("booknote:supplies");
	h.ui->frame(1.0 / 60.0);
	CHECK(h.said("booknote:help") == "shut, not pinned");
	CHECK_FALSE(h.there("hint"));
}
