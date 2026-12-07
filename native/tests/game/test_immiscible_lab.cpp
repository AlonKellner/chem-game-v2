// Liquids that do not mix, in the lab (GAME_SPEC §6, §10, §13.7, Stage 99): the experiment oil_and_water (an oil, then
// mercury, poured into a blue solution: three layers by their densities, which stay layers through a stir), played
// through the screen with its own gestures, strict and free and at a person's pace, its report held.
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <cmath>
#include <string>
#include <vector>

using lab::TutorialView;
using pupil::Pupil;

namespace {

void completed(Pupil &p) {
	REQUIRE(p.tutorial().state == TutorialView::Complete);
	CHECK(p.ui->lab().view().conserved);
	CHECK(p.drawn("Tutorial complete"));
	for (const std::string &r : p.tutorial().results) {
		MESSAGE(r);
	}
}

lab::ItemView item(Pupil &p, const std::string &id) {
	const lab::LabView view = p.ui->lab().view();
	for (const lab::ItemView &v : view.items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no " << id);
	return lab::ItemView{};
}

// a layer's grams of a species
double grams(const lab::LayerView &layer, const std::string &species) {
	double g = 0.0;
	for (const lab::SubstanceView &s : layer.contents) {
		g += s.species == species ? s.g : 0.0;
	}
	return g;
}

} // namespace

TEST_CASE("experiment oil_and_water: followed with its own gestures, strict, the beaker holds dodecane over the blue solution over mercury, each layer its own liquid and the copper all in the water; the report holds (Stage 99)") {
	Pupil p("data/benches/oil_and_water.json", "data/tutorials/oil_and_water.json");
	pupil::follow_through(p, 600);
	completed(p);
	for (int f = 0; f < 1200; ++f) { // (the last of the mercury down, and each liquid in its place)
		p.ui->frame(1.0 / 60.0);
	}
	const lab::ItemView beaker = item(p, "blue");
	// its layers that hold liquid, from the top
	std::vector<const lab::LayerView *> wet;
	for (const lab::LayerView &layer : beaker.layers) {
		if (layer.liquid_ml > 0.5) {
			wet.push_back(&layer);
		}
	}
	REQUIRE(wet.size() >= 3);
	const lab::LayerView &top = *wet.front(), &bottom = *wet.back();
	CHECK(grams(top, "dodecane") > 29.0);
	CHECK(grams(top, "water") < 0.01);
	CHECK(grams(bottom, "mercury") > 134.9);
	CHECK(grams(bottom, "water") < 1e-6);
	double water = 0.0, copper_in_water = 0.0, copper_elsewhere = 0.0;
	for (const lab::LayerView *layer : wet) {
		const bool watery = grams(*layer, "water") > 1.0;
		water += watery ? grams(*layer, "water") : 0.0;
		for (const lab::SubstanceView &s : layer->contents) {
			if (s.species.find("copper") != std::string::npos || s.species.find("Cu") != std::string::npos) {
				(watery ? copper_in_water : copper_elsewhere) += s.mol;
			}
		}
	}
	CHECK(water > 79.0);
	CHECK(copper_in_water > 0.0159);
	// (Stage 256) none but the trace the oil's own trace of water holds by its share (a molality is per a cell's water)
	CHECK(copper_elsewhere < 1e-4 * copper_in_water);
	MESSAGE("the beaker: " << wet.size() << " layers of liquid; the top " << top.liquid_ml << " mL of dodecane with " << grams(top, "water") * 1000.0 << " mg of water in it, the bottom "
						   << bottom.liquid_ml << " mL of mercury");
	p.click("report:0:0"); // over the solution
	p.click("report:1:0"); // stay two layers
	p.click("report:2:0"); // under both
	p.click("report:3");
	p.type("3");
	p.click("report:check");
	p.ui->frame(1.0 / 60.0);
	CHECK(!p.drawn("not quite"));
	CHECK(!p.drawn("yours is off by"));
	CHECK(!p.drawn("cannot be worked out")); // (Stage 199) every truth worked out
}

TEST_CASE("experiment oil_and_water: played as a person plays it, strict, it completes (Stage 99)") {
	Pupil p("data/benches/oil_and_water.json", "data/tutorials/oil_and_water.json");
	pupil::play_as_person(p, 600);
	completed(p);
}

TEST_CASE("experiment oil_and_water: followed with its own gestures, free, it completes; saved in the middle and loaded, it goes on as it would have (Stage 99)") {
	Pupil p("data/benches/oil_and_water.json", "data/tutorials/oil_and_water.json", false);
	pupil::follow_through(p, 600);
	completed(p);
	// the layered beaker saved and loaded: the same lab
	const std::string saved = p.ui->lab().save();
	std::string why;
	auto again = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == p.ui->lab().digest());
}

TEST_CASE("experiment oil_and_water: the beaker of three liquids is drawn in three strata, where its column's layers meet at boundaries; left to stand, its picture's shape stands (its indices do not move with the last digits of its liquids' volumes), so its pixels are read to the end (Stage 127)") {
	namespace layout = lab::optics_layout;
	Pupil p("data/benches/oil_and_water.json", "data/tutorials/oil_and_water.json");
	pupil::follow_through(p, 600);
	completed(p);
	for (int f = 0; f < 1200; ++f) {
		p.ui->frame(1.0 / 60.0);
	}
	// its layers that hold liquid: two of them meet the liquid under them at a boundary (the oil's, the solution's last)
	const lab::ItemView beaker = item(p, "blue");
	int wet = 0, boundaries = 0;
	for (const lab::LayerView &layer : beaker.layers) {
		wet += layer.liquid_ml > 0.5 ? 1 : 0;
		boundaries += layer.liquid_ml > 0.5 && layer.apart ? 1 : 0;
	}
	CHECK(wet >= 3);
	CHECK(boundaries == 2);
	// its body in the scene: three strata, mercury's the lowest (a metal's k), the others clear
	const size_t block = static_cast<size_t>(layout::SHAPE_BLOCK) * 4;
	int body = -1;
	{
		const lab::OpticsScene &s = p.ui->optics();
		for (size_t b = 0; b < s.lies.size() / block; ++b) {
			body = s.lies[b * block + layout::STRATA_LIE] > 1.5 ? static_cast<int>(b) : body;
		}
		REQUIRE(body >= 0);
		const double *lie = &s.lies[static_cast<size_t>(body) * block];
		REQUIRE(lie[layout::STRATA_LIE] == 3.0);
		CHECK(lie[layout::STRATA_LIE + 1] < lie[layout::STRATA_LIE + 2]);
		CHECK(lie[layout::STRATA_LIE + 2] < lie[15]);
		const auto k_of = [&](int j) { return s.rows[(static_cast<size_t>(lie[layout::STRATA_SETS + j]) * layout::ROWS_PER_SET + layout::LIQUID_K_ROW) * layout::ROW + 170]; };
		CHECK(k_of(0) > 4.0f);
		CHECK(k_of(1) == 0.0f);
		CHECK(k_of(2) == 0.0f);
	}
	// left to stand ten seconds: its shape tag stands (what its pixels' histories follow: a change begins every one of
	// them again), and what lies in it changes seldom (a level drawn to a sixty-fourth of a pixel)
	int shapes = 0, contents = 0;
	double shape_was = 0.0, content_was = 0.0;
	for (int f = 0; f < 600; ++f) {
		p.ui->frame(1.0 / 60.0);
		const double *lie = &p.ui->optics().lies[static_cast<size_t>(body) * block];
		shapes += f > 0 && lie[28] != shape_was ? 1 : 0;
		contents += f > 0 && lie[30] != content_was ? 1 : 0;
		shape_was = lie[28];
		content_was = lie[30];
	}
	CHECK(shapes == 0);
	CHECK(contents <= 6);
	MESSAGE("the three liquids left to stand 600 frames: the shape's tag changed " << shapes << " times, the contents' " << contents);
}
