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

TEST_CASE("PROBE puzzle 4: the chalk that comes over by the aim's path (Stage 1770)") {
	constexpr float kLayers = 1222.0f;
	for (const float start : { 630.0f, 700.0f }) {
		for (const int shake : { 0, 1 }) {
			Hand h;
			std::string ys;
			float aim = -1.0f;
			for (const lab::DrawCommand &c : h.ui->draw().commands) {
				if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 26.0f) < 0.01f && std::fabs(c.h - 1.0f) < 0.01f && std::fabs(c.x - 1206.9f) < 0.6f) {
					ys += std::to_string(c.y + 0.5f) + " ";
					if (std::fabs(c.y + 0.5f - 530.0f) < 3.0f) {
						aim = c.y + 0.5f;
					}
				}
			}
			MESSAGE("lines at x 1206.9: " << ys);
			REQUIRE(aim > 0.0f);
			for (int k = 0; k < 60 * 40; ++k) {
				const float t = std::min(1.0f, static_cast<float>(k) / 30.0f);
				h.ui->pointer(kLayers, start + (aim - start) * t + (shake != 0 ? static_cast<float>(k % 3) - 1.0f : 0.0f), true);
				h.ui->frame(1.0 / 60.0);
				h.ui->draw();
			}
			h.ui->pointer(kLayers, aim, false);
			for (int k = 0; k < 60; ++k) {
				h.ui->frame(1.0 / 60.0);
			}
			MESSAGE("PROBE start y " << start << ", shake " << shake << " px, aim " << aim << ": chalk in B " << grams_in(*h.ui, "cup_b", "calcium_carbonate") << " g, chalk in A " << grams_in(*h.ui, "cup_a", "calcium_carbonate") << " g, water in B " << grams_in(*h.ui, "cup_b", "water") << " g");
		}
	}
}

TEST_CASE("puzzle 4: at a person's pace, the water layer poured off by the right-hand bar, aimed at the line above the chalk, leaves the chalk and keeps the water clean (Stage 1724, note 10)") {
	Hand h;
	// (cup A's pour bar: the layers' column holds the chalk's slot at the foot and the water's above it: the line between them is the target)
	constexpr float kLayers = 1222.0f, kBoundary = 650.0f;
	bool line = false; // (the layers' column's boundary line between the chalk's slot and the water's is where the aim is: read off the drawn bar)
	for (const lab::DrawCommand &c : h.ui->draw().commands) {
		line = line || (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 26.0f) < 0.01f && std::fabs(c.h - 1.0f) < 0.01f && std::fabs(c.x - 1206.9f) < 0.6f && std::fabs(c.y + 0.5f - kBoundary) < 1.5f);
	}
	REQUIRE_MESSAGE(line, "a boundary line of the layers' column at the aim's height");
	for (int k = 0; k < 60 * 40; ++k) { // (the hand eases up to the line, then shakes by a pixel for forty seconds: no gentle control, no waiting)
		const float t = std::min(1.0f, static_cast<float>(k) / 30.0f);
		h.ui->pointer(kLayers, 700.0f + (kBoundary - 700.0f) * t + static_cast<float>(k % 3) - 1.0f, true);
		h.ui->frame(1.0 / 60.0);
		h.ui->draw();
	}
	h.ui->pointer(kLayers, kBoundary, false);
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
