// (Stage 1724, the user's play of 2026-12-27, note 10: "'No room for water' is confusing. Pouring gently should not be a thing
// anymore, let's just make it a pour which targets the layers correctly. The chalk is a layer of solids at the bottom. Once we have
// the evenly spaced layer bar this will be trivial, pouring just one layer, leaving the other, their sizes are irrelevant.")
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <cstdio>
#include <memory>
#include <string>

namespace {

struct Hand {
	std::unique_ptr<lab::Ui> ui;
	explicit Hand(int idle = 0) {
		std::string why;
		ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
		REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
		REQUIRE_MESSAGE(ui->choose("no_room", why), why);
		ui->frame(1.0 / 60.0);
		for (int k = 0; k < idle; ++k) {
			ui->frame(1.0 / 60.0);
		}
		lab::Play play;
		REQUIRE_MESSAGE(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"to": "item:cup_a", "frames": 20, "button": "click"}, {"to": "item:cup_b", "frames": 60}, {"frames": 30}, {"button": "down"}, {"frames": 60}]})", play, why), why);
		while (play.next(*ui)) {
			ui->frame(1.0 / 60.0);
			ui->draw();
			REQUIRE_MESSAGE(play.missed().empty(), play.missed());
		}
	}
};

} // namespace

namespace {

double grams_in(lab::Ui &ui, const char *id, const char *species) {
	const lab::LabView v = ui.lab().view();
	const lab::ItemView *it = lab::item_of(v, id);
	REQUIRE_MESSAGE(it != nullptr, id);
	return lab::grams(*it, species);
}
bool met(lab::Ui &ui, const char *id) {
	for (const auto &g : ui.lab().view().goals) {
		if (g.id == id) {
			return g.met;
		}
	}
	FAIL("no goal " << id);
	return false;
}

} // namespace

TEST_CASE("puzzle 4: at a person's pace, the water layer poured off by the right-hand bar, aimed at the line above the chalk, leaves the chalk and keeps the water clean (Stage 1724, note 10)") {
	Hand h;
	// (cup A's pour bar: the layers' column holds the chalk's slot at the foot and the water's above it: the line between them is the target)
	// (Stage 1770: found by cup A's own bar, its box (the "pourbar" is its centre, 300 px tall: the hand starts at its foot): the line above the foot's)
	constexpr float kLayers = 1222.0f;
	float bar_x = 0.0f, bar_y = 0.0f;
	REQUIRE(h.ui->locate("pourbar", bar_x, bar_y));
	const float foot = bar_y + 150.0f;
	float boundary = -1.0f;
	for (const lab::DrawCommand &c : h.ui->draw().commands) {
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 26.0f) < 0.01f && std::fabs(c.h - 1.0f) < 0.01f && std::fabs(c.x - 1206.9f) < 0.6f) {
			const float y = c.y + 0.5f;
			if (y < foot - 3.0f && y > foot - 300.0f && y > boundary) { // (in the bar's box, not its foot line: the lowest of the lines above it)
				boundary = y;
			}
		}
	}
	REQUIRE_MESSAGE(boundary > 0.0f, "a boundary line of the layers' column in cup A's bar");
	// (known and open, ledger row Fl-4, Stage 1754: a hand that rests about 10 frames at the foot before it aims leaves 0.0207 g of chalk in B, over this limit; 1754's rests case holds 0 to 30 frames; here the hand aims at once)
	for (int k = 0; k < 60 * 40; ++k) { // (the hand, from the bar's foot, eases up to the line, then shakes by a pixel for forty seconds: no gentle control, no waiting)
		const float t = std::min(1.0f, static_cast<float>(k) / 30.0f);
		h.ui->pointer(kLayers, foot + (boundary - foot) * t + static_cast<float>(k % 3) - 1.0f, true);
		h.ui->frame(1.0 / 60.0);
		h.ui->draw();
	}
	h.ui->pointer(kLayers, boundary, false);
	for (int k = 0; k < 60; ++k) {
		h.ui->frame(1.0 / 60.0);
	}
	CHECK_MESSAGE(grams_in(*h.ui, "cup_a", "calcium_carbonate") > 0.9, "the chalk stayed in A: ", grams_in(*h.ui, "cup_a", "calcium_carbonate"), " g");
	CHECK_MESSAGE(grams_in(*h.ui, "cup_b", "water") > 69.0, "the water is in B: ", grams_in(*h.ui, "cup_b", "water"), " g");
	// (the pour stops with the water: none of the bed tipped out after it, B's goal holds its own 0.02 g)
	const double dragged = grams_in(*h.ui, "cup_b", "calcium_carbonate");
	CHECK_MESSAGE(dragged < 0.02, "no chalk came over with the water: ", dragged, " g");
	std::string why;
	REQUIRE_MESSAGE(h.ui->lab().command(R"({"do": "pour", "from": "acid", "to": "cup_a", "all": true})", why), why);
	REQUIRE_MESSAGE(h.ui->lab().command(R"({"do": "wait", "seconds": 600})", why), why);
	h.ui->frame(1.0 / 60.0);
	CHECK(met(*h.ui, "chalk_gone"));
	CHECK_MESSAGE(met(*h.ui, "water_kept"), "B holds ", grams_in(*h.ui, "cup_b", "water"), " g of water and ", dragged, " g of chalk");
}

// (Stage 1754, ledger row Fl-4: a hand that rests k frames at the bar's foot before it aims, k = 0 to 30 in steps of 2, brings
// under 0.02 g of chalk over with the water: the pour is one smooth bell to the line and stops there, whatever the rest)
TEST_CASE("puzzle 4: a hand that rests 0 to 30 frames at the bar's foot before it aims brings under 0.02 g of chalk over (Stage 1754, ledger Fl-4)") {
	for (int rest = 0; rest <= 30; rest += 2) {
		Hand h;
		constexpr float kLayers = 1222.0f;
		float bar_x = 0.0f, bar_y = 0.0f;
		REQUIRE(h.ui->locate("pourbar", bar_x, bar_y));
		const float foot = bar_y + 150.0f;
		float boundary = -1.0f;
		for (const lab::DrawCommand &c : h.ui->draw().commands) {
			if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 26.0f) < 0.01f && std::fabs(c.h - 1.0f) < 0.01f && std::fabs(c.x - 1206.9f) < 0.6f) {
				const float y = c.y + 0.5f;
				if (y < foot - 3.0f && y > foot - 300.0f && y > boundary) {
					boundary = y;
				}
			}
		}
		REQUIRE_MESSAGE(boundary > 0.0f, "a boundary line of the layers' column in cup A's bar");
		for (int k = 0; k < 60 * 40; ++k) {
			const float t = k < rest ? 0.0f : std::min(1.0f, static_cast<float>(k - rest) / 30.0f);
			h.ui->pointer(kLayers, foot + (boundary - foot) * t + static_cast<float>(k % 3) - 1.0f, true);
			h.ui->frame(1.0 / 60.0);
			if (k % 20 == 0) {
				h.ui->draw();
			}
		}
		h.ui->pointer(kLayers, boundary, false);
		for (int k = 0; k < 60; ++k) {
			h.ui->frame(1.0 / 60.0);
		}
		const double dragged = grams_in(*h.ui, "cup_b", "calcium_carbonate");
		CHECK_MESSAGE(dragged < 0.02, "rest ", rest, " frames: chalk came over with the water: ", dragged, " g");
		CHECK_MESSAGE(grams_in(*h.ui, "cup_a", "calcium_carbonate") > 0.9, "rest ", rest, " frames: the chalk stayed in A");
		CHECK_MESSAGE(grams_in(*h.ui, "cup_b", "water") > 69.0, "rest ", rest, " frames: the water is in B");
	}
}

TEST_CASE("PROBE puzzle 4 rest 28 per frame (Stage 1754, temporary)") {
	Hand h;
	constexpr float kLayers = 1222.0f;
	float bar_x = 0.0f, bar_y = 0.0f;
	REQUIRE(h.ui->locate("pourbar", bar_x, bar_y));
	const float foot = bar_y + 150.0f;
	float boundary = -1.0f;
	for (const lab::DrawCommand &c : h.ui->draw().commands) {
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 26.0f) < 0.01f && std::fabs(c.h - 1.0f) < 0.01f && std::fabs(c.x - 1206.9f) < 0.6f) {
			const float y = c.y + 0.5f;
			if (y < foot - 3.0f && y > foot - 300.0f && y > boundary) {
				boundary = y;
			}
		}
	}
	for (int k = 0; k < 60 * 6; ++k) {
		const float t = k < 28 ? 0.0f : std::min(1.0f, static_cast<float>(k - 28) / 30.0f);
		h.ui->pointer(kLayers, foot + (boundary - foot) * t + static_cast<float>(k % 3) - 1.0f, true);
		h.ui->frame(1.0 / 60.0);
		if (k % 20 == 0) {
			h.ui->draw();
		}
		if (k % 6 == 0 || (k > 100 && k < 230 && k % 2 == 0)) {
			double la = -1.0;
			for (const lab::ItemView &v : h.ui->lab().view().items) { if (v.id == "cup_a") { la = v.liquid_ml; } }
			std::printf("PROBE k %3d A liquid %.4f mL, A water %.4f g, A chalk %.4f g, B water %.4f g, B chalk %.4f g\n", k, la, grams_in(*h.ui, "cup_a", "water"), grams_in(*h.ui, "cup_a", "calcium_carbonate"), grams_in(*h.ui, "cup_b", "water"), grams_in(*h.ui, "cup_b", "calcium_carbonate"));
		}
	}
}
