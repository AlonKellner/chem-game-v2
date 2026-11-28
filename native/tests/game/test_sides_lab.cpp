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

TEST_CASE("sides: the split bench reads as a left and a right column; the blue runs under the water within seconds (Stage 112)") {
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
	REQUIRE(v.split > 0.0);
	const double right = copper(v.layers_right);
	MESSAGE("five seconds on: the right holds " << right << " mol of the copper sulfate in " << v.layers_right.size() - 1 << " layers");
	CHECK(right > 0.03);
	// on each side the blue under the water
	for (const std::vector<lab::LayerView> *side : { &v.layers, &v.layers_right }) {
		const lab::LayerView &top = side->size() > 1 ? (*side)[1] : side->front(), &bottom = side->back();
		CHECK(lab::mol_of(top.contents, "copper_sulfate_aq") / std::max(top.liquid_ml, 1e-9) < 0.5 * lab::mol_of(bottom.contents, "copper_sulfate_aq") / std::max(bottom.liquid_ml, 1e-9));
	}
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
	CHECK(item(*second, "split").split == doctest::Approx(0.5));
}

TEST_CASE("sides: a burner under a split vessel heats both sides' floors (Stage 112)") {
	auto l = open(read("data/benches/sides.json"));
	l->set_checking(true);
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "split"})");
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 0.3})");
	ok(*l, R"({"do": "wait", "seconds": 30})");
	const lab::ItemView v = item(*l, "split");
	REQUIRE(v.split > 0.0);
	MESSAGE("half a minute on a low flame: the left's bottom " << v.layers.back().celsius << " C, the right's " << v.layers_right.back().celsius << " C");
	CHECK(v.layers.back().celsius > 21.0);
	CHECK(v.layers_right.back().celsius > 21.0);
}
