// A density column (Stage 485, T-SEP-11; docs/TDD_485_FLOATING_AND_BANDING.md): four tinted salt solutions poured
// densest first into a measuring cylinder, then plastic beads dropped in, each resting on the first liquid denser than
// it, read by its mark on the cylinder's scale.
#include <doctest/doctest.h>

#include <fstream>
#include <memory>
#include <sstream>
#include <string>

#include <nlohmann/json.hpp>

#include "lab/lab.hpp"

namespace {

using nlohmann::json;

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}
void ok(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return {};
}
// where a solid rests in the cylinder, the truth (-1: none there)
double rests(const lab::ItemView &v, const std::string &species) {
	for (const lab::SubstanceView &s : v.contents) {
		if (s.species == species && !s.wall) {
			return s.rests_ml;
		}
	}
	return -1.0;
}

} // namespace

TEST_CASE("density column: four salt solutions poured gently, densest first, stand in four layers, and each kind of bead rests on the first liquid denser than it (Stage 485)") {
	std::string why;
	auto l = lab::Lab::open(read("data/benches/density_column.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	for (const std::string from : { "salt_26", "salt_20", "salt_10", "water" }) {
		ok(*l, json{ { "do", "pour" }, { "from", from }, { "to", "cylinder" }, { "all", true }, { "gentle", true } });
		ok(*l, json{ { "do", "wait" }, { "seconds", 5 } });
	}
	// (each 20 mL, laid on the last: their salt from the top down 0, 10, 20 and 26 %, an interface's few millimetres
	// graded between)
	const lab::ItemView poured = item(*l, "cylinder");
	REQUIRE(poured.layers.size() >= 4);
	double was = -1.0;
	for (const lab::LayerView &y : poured.layers) {
		double salt = 0.0, water = 0.0;
		for (const lab::SubstanceView &s : y.contents) {
			salt += s.species == "sodium_ion" ? s.g * 58.44 / 22.99 : 0.0;
			water += s.species == "water" ? s.g : 0.0;
		}
		const double share = salt / (salt + water);
		CHECK(share >= was - 1e-6); // (none lighter under one denser)
		was = share;
	}
	CHECK(was > 0.25);
	for (const std::string from : { "pp", "hdpe", "ps", "nylon", "pmma", "pet" }) {
		ok(*l, json{ { "do", "tip" }, { "from", from }, { "to", "cylinder" }, { "all", true } });
		ok(*l, json{ { "do", "wait" }, { "seconds", 5 } });
	}
	ok(*l, json{ { "do", "wait" }, { "seconds", 60 } });
	const lab::ItemView c = item(*l, "cylinder");
	for (const lab::SubstanceView &s : c.contents) {
		if (s.phase == 's' && !s.wall) {
			MESSAGE(s.species << ": rests at " << s.rests_ml << " mL, read " << s.read_rests_ml.value_or(-1.0) << " mL");
		}
	}
	// polypropylene (0.905) and polyethylene (0.95) float on the water; polystyrene (1.05) rests on the 10 % salt
	// (1.071), nylon (1.14) on the 20 % (1.148), PMMA (1.19) on the 26 % (1.197); PET (1.39) on the floor
	CHECK(rests(c, "polypropylene") == doctest::Approx(c.condensed_ml).epsilon(0.01));
	CHECK(rests(c, "polyethylene") == doctest::Approx(c.condensed_ml).epsilon(0.01));
	CHECK(rests(c, "polystyrene") == doctest::Approx(62.6).epsilon(0.03));
	CHECK(rests(c, "nylon_66") == doctest::Approx(41.7).epsilon(0.03));
	CHECK(rests(c, "pmma") == doctest::Approx(20.9).epsilon(0.03));
	CHECK(rests(c, "pet") == 0.0);
	// (the picture's: four slabs, from the lowest: PMMA, nylon, polystyrene, the two that float; PET alone on the floor)
	REQUIRE(c.slabs.size() == 4);
	const char *const on[] = { "pmma", "nylon_66", "polystyrene" };
	for (size_t k = 0; k < 3; ++k) {
		REQUIRE(c.slabs[k].solids.size() == 1);
		CHECK(c.slabs[k].solids[0].first == on[k]);
		CHECK(c.slabs[k].from_ml == doctest::Approx(rests(c, on[k])).epsilon(1e-6));
		CHECK(c.slabs[k].to_ml < c.slabs[k + 1].from_ml);
	}
	CHECK(c.slabs[3].solids.size() == 2);
	CHECK(c.slabs[3].to_ml == doctest::Approx(c.condensed_ml).epsilon(1e-6));
	REQUIRE(c.strata.size() == 1);
	CHECK(c.strata[0].solids[0].first == "pet");
}

TEST_CASE("density column: the solutions poured at once, not laid gently, mix as they land, and the beads sort only into what floats on the mixture and what sinks in it (Stage 485)") {
	std::string why;
	auto l = lab::Lab::open(read("data/benches/density_column.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	for (const std::string from : { "salt_26", "salt_20", "salt_10", "water" }) {
		ok(*l, json{ { "do", "pour" }, { "from", from }, { "to", "cylinder" }, { "all", true } });
		ok(*l, json{ { "do", "wait" }, { "seconds", 5 } });
	}
	for (const std::string from : { "ps", "nylon" }) {
		ok(*l, json{ { "do", "tip" }, { "from", from }, { "to", "cylinder" }, { "all", true } });
	}
	ok(*l, json{ { "do", "wait" }, { "seconds", 10 } });
	const lab::ItemView c = item(*l, "cylinder");
	MESSAGE("mixed: polystyrene at " << rests(c, "polystyrene") << " mL, nylon at " << rests(c, "nylon_66") << " mL of " << c.condensed_ml);
	// (the mixture some 1.10 g/cm3: polystyrene floats on it, nylon sinks through it)
	CHECK(rests(c, "polystyrene") == doctest::Approx(c.condensed_ml).epsilon(0.01));
	CHECK(rests(c, "nylon_66") == 0.0);
}
