// Side by side in the lab (GAME_SPEC §6, §13, Stage 112): a vessel set out split from its bench, read as its left and
// right columns (each from its top's surface film down); the blue on its left runs under the water on its right within
// seconds; a burner under it heats both sides' floors; saved and loaded as it is.
#include "lab/conditions.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

std::unique_ptr<lab::Lab> open(const std::string &bench) {
	std::string why;
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}

lab::ItemView item(lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no " << id);
	return lab::ItemView{};
}

double copper(const std::vector<lab::LayerView> &side) {
	double out = 0.0;
	for (const lab::LayerView &layer : side) {
		out += lab::mol_of(layer.contents, "copper_sulfate_aq");
	}
	return out;
}

} // namespace

TEST_CASE("sides: the split bench reads as a left and a right column; the blue runs under the water within seconds and the two are one layered column (Stage 112)") {
	auto l = open(read("data/benches/sides.json"));
	l->set_checking(true);
	lab::ItemView v = item(*l, "split");
	CHECK(v.split == doctest::Approx(0.5));
	REQUIRE(v.layers.size() >= 2);
	REQUIRE(v.layers_right.size() >= 2);
	CHECK(copper(v.layers) > 0.11); // the left, blue
	CHECK(copper(v.layers_right) == 0.0); // the right, water
	CHECK(lab::mol_of(v.contents, "copper_sulfate_aq") == doctest::Approx(0.112).epsilon(1e-6)); // the whole, read as one
	CHECK(v.liquid_ml > 150.0);
	CHECK(item(*l, "layered").split == 0.0);
	std::string why;
	REQUIRE_MESSAGE(l->advance(60 * 5, why), why); // five seconds
	v = item(*l, "split");
	// the blue under the water, the two sides one column again once their layers line up
	MESSAGE("five seconds on: " << std::string(v.split > 0.0 ? "still two sides" : "one column") << ", " << v.layers.size() << " layers");
	CHECK(v.split == 0.0);
	REQUIRE(v.layers.size() >= 2);
	// (Stage 909: two layers, the water over the blue, their boundary a front on their link; it was the second of the many
	// thin layers its boundary was resolved into)
	const lab::LayerView &top = v.layers.front(), &bottom = v.layers.back();
	CHECK(lab::mol_of(top.contents, "copper_sulfate_aq") / std::max(top.liquid_ml, 1e-9) < 0.5 * lab::mol_of(bottom.contents, "copper_sulfate_aq") / std::max(bottom.liquid_ml, 1e-9));
}

TEST_CASE("sides: a split lab saved and loaded goes on exactly as the one not saved (Stage 112)") {
	auto first = open(read("data/benches/sides.json"));
	std::string why;
	REQUIRE(first->advance(60 * 2, why));
	auto second = lab::Lab::load(first->save(), why);
	REQUIRE_MESSAGE(second != nullptr, why);
	CHECK(second->digest() == first->digest());
	REQUIRE(first->advance(60 * 2, why));
	REQUIRE(second->advance(60 * 2, why));
	CHECK(second->digest() == first->digest());
}

TEST_CASE("sides: a burner under the split bench's beaker heats its floor (Stage 112)") {
	auto l = open(read("data/benches/sides.json"));
	l->set_checking(true);
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "split"})");
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 0.3})");
	ok(*l, R"({"do": "wait", "seconds": 30})");
	const lab::ItemView v = item(*l, "split");
	MESSAGE("half a minute on a low flame: its bottom " << v.layers.back().celsius << " C" << std::string(v.split > 0.0 ? ", the right's " + std::to_string(v.layers_right.back().celsius) + " C" : " (one column)"));
	CHECK(v.layers.back().celsius > 21.0);
	CHECK((v.split == 0.0 || v.layers_right.back().celsius > 21.0));
}

TEST_CASE("sides: a divider holds the bench's green over blue beside water; the command lifts it and the blue runs under the water; set in again it splits a mixed beaker (Stage 112)") {
	auto l = open(read("data/benches/divider.json"));
	l->set_checking(true);
	lab::ItemView v = item(*l, "beaker");
	CHECK(v.divider_mm == doctest::Approx(3.0));
	std::string why;
	REQUIRE_MESSAGE(l->advance(60 * 30, why), why);
	v = item(*l, "beaker");
	// half a minute behind it: what diffuses through it alone, D A dc / (its slab at D / 3.4 and the liquid either side),
	// some 2e-6 mol of the 0.084
	MESSAGE("half a minute behind the divider: " << copper(v.layers_right) << " mol of the copper across");
	CHECK(copper(v.layers_right) < 1e-5);
	CHECK(v.layers.size() >= 3); // the green over the blue (and the film over them)
	ok(*l, R"({"do": "divider", "vessel": "beaker", "on": false})");
	ok(*l, R"({"do": "wait", "seconds": 5})");
	v = item(*l, "beaker");
	// (the user's test: lifted, the two sides' layers stood at different heights) one column, layered: the water over
	// the green over the blue, at the room's temperature
	CHECK(v.split == 0.0);
	REQUIRE(v.layers.size() >= 3);
	std::string order;
	for (const lab::LayerView &layer : v.layers) {
		const double ni = lab::mol_of(layer.contents, "nickel_sulfate_aq") / std::max(layer.liquid_ml, 1e-9), cu = lab::mol_of(layer.contents, "copper_sulfate_aq") / std::max(layer.liquid_ml, 1e-9);
		order += cu > 5e-4 ? "B" : ni > 5e-4 ? "G" : "W";
		CHECK(layer.celsius == doctest::Approx(20.0).epsilon(0.01));
	}
	MESSAGE("lifted, five seconds on, from the top: " << order << " (" << v.layers.size() << " layers)");
	CHECK(order.find('W') < order.find('G'));
	CHECK(order.find('G') < order.find('B'));
	CHECK(order.rfind('W') < order.find('G')); // (no water under the green: the layers lie level, one over the other)
	CHECK(order.rfind('G') < order.find('B'));
	CHECK(v.divider_mm == 0.0);
	const double across = v.split > 0.0 ? copper(v.layers_right) : 0.0;
	MESSAGE("lifted, five seconds on: " << across << " mol of the copper on the right" << std::string(v.split > 0.0 ? "" : " (one column)"));
	CHECK((v.split == 0.0 || across > 0.02));
	std::string refused;
	CHECK_FALSE(l->command(R"({"do": "divider", "vessel": "beaker", "on": false})", refused));
	// set down a beaker of one liquid: two halves held apart
	auto mixed = open(read("data/benches/sides.json"));
	ok(*mixed, R"({"do": "divider", "vessel": "layered", "on": true})");
	ok(*mixed, R"({"do": "wait", "seconds": 2})");
	CHECK(item(*mixed, "layered").split == doctest::Approx(0.5));
	CHECK(item(*mixed, "layered").divider_mm > 0.0);
	auto saved = lab::Lab::load(mixed->save(), why);
	REQUIRE_MESSAGE(saved != nullptr, why);
	CHECK(saved->digest() == mixed->digest());
	CHECK(item(*saved, "layered").divider_mm > 0.0);
}
