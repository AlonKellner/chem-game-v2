// A gradient that makes itself (Stage 508, T-SEP-10; docs/TDD_508_ULTRACENTRIFUGE.md): beads of three plastics in one
// caesium chloride solution, spun three days: each at the height where the liquid is as dense as it; a drop drawn there
// on the refractometer is its density by its index.
#include <doctest/doctest.h>

#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "lab/glassware.hpp"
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
void wait(lab::Lab &l, double seconds) {
	ok(l, json{ { "do", "wait" }, { "seconds", seconds } });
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
double rests(const lab::ItemView &v, const std::string &species) {
	for (const lab::SubstanceView &s : v.contents) {
		if (s.species == species && !s.wall) {
			return s.rests_ml;
		}
	}
	return -1.0;
}

} // namespace

TEST_CASE("isopycnic: spun three days, each plastic's beads band at their own density, and a drop drawn there reads it by its index (Stage 508)") {
	std::string why;
	auto l = lab::Lab::open(read("data/benches/isopycnic.json"), why);
	REQUIRE_MESSAGE(l, why);
	const lab::glass::Vessel *g = lab::glass::find("ultracentrifuge_tube", 5.0);
	REQUIRE(g != nullptr);
	struct Plastic {
		const char *species, *pipette;
		double rho;
	};
	const std::vector<Plastic> plastics = { { "nylon_66", "micro1", 1.135 }, { "pmma", "micro2", 1.19 }, { "pet", "micro3", 1.39 } };
	const auto mm_of = [&](const std::string &species) { return 10.0 * (g->level(rests(item(*l, "tube_a"), species)) - g->floor); };
	// standing: nylon and PMMA float, PET lies on the floor
	wait(*l, 10.0);
	const double top = item(*l, "tube_a").condensed_ml;
	MESSAGE("standing: " << top << " mL, " << item(*l, "tube_a").liquid_ml << " of liquid; " << rests(item(*l, "tube_a"), "nylon_66") << ", " << rests(item(*l, "tube_a"), "pmma") << ", " << rests(item(*l, "tube_a"), "pet"));
	CHECK(rests(item(*l, "tube_a"), "nylon_66") > top - 0.4);
	CHECK(rests(item(*l, "tube_a"), "pmma") > top - 0.6);
	CHECK(rests(item(*l, "tube_a"), "pet") < 0.2);
	for (const char *id : { "tube_a", "tube_b" }) {
		ok(*l, { { "do", "load" }, { "ultracentrifuge", "ultra" }, { "item", id } });
	}
	ok(*l, { { "do", "lid" }, { "ultracentrifuge", "ultra" }, { "open", false } });
	ok(*l, { { "do", "spin" }, { "ultracentrifuge", "ultra" }, { "rpm", 45000 }, { "seconds", 259200 } });
	for (int k = 1; k <= 6; ++k) {
		wait(*l, 43200.0);
		MESSAGE((12 * k) << " h: " << mm_of("nylon_66") << ", " << mm_of("pmma") << ", " << mm_of("pet") << " mm");
	}
	wait(*l, 600.0);
	// each band apart from the next, the lightest highest
	CHECK(mm_of("nylon_66") > mm_of("pmma") + 8.0);
	CHECK(mm_of("pmma") > mm_of("pet") + 15.0);
	CHECK(mm_of("pet") > 5.0);
	const auto later = lab::Lab::load(l->save(), why); // (and near its rest: a week more moves none by over 2 mm)
	REQUIRE_MESSAGE(later, why);
	ok(*later, { { "do", "spin" }, { "ultracentrifuge", "ultra" }, { "rpm", 45000 } });
	wait(*later, 604800.0);
	for (const Plastic &p : plastics) {
		const double now = mm_of(p.species), then = 10.0 * (g->level(rests(item(*later, "tube_a"), p.species)) - g->floor);
		MESSAGE(std::string(p.species) << ": " << now << " mm, a week later " << then);
		CHECK(std::abs(then - now) < 2.2);
	}
	ok(*l, { { "do", "lid" }, { "ultracentrifuge", "ultra" }, { "open", true } });
	for (const char *id : { "tube_a", "tube_b" }) {
		ok(*l, { { "do", "unload" }, { "ultracentrifuge", "ultra" }, { "item", id } });
	}
	wait(*l, 300.0);
	for (const Plastic &p : plastics) {
		const double mm = mm_of(p.species);
		ok(*l, { { "do", "fill" }, { "item", p.pipette }, { "from", "tube_a" }, { "at_mm", std::round(mm) } });
		if (item(*l, "refractometer").sample.ml > 0.0) {
			ok(*l, { { "do", "empty" }, { "refractometer", "refractometer" } });
		}
		ok(*l, { { "do", "sample" }, { "refractometer", "refractometer" }, { "from", p.pipette } });
		const lab::ItemView r = item(*l, "refractometer");
		REQUIRE(r.sample.nd);
		const double rho = 10.8601 * *r.sample.nd - 13.4974;
		MESSAGE(std::string(p.species) << " at " << mm << " mm: nD " << *r.sample.nd << ", " << rho << " against " << p.rho);
		CHECK(std::abs(rho - p.rho) < 0.008);
	}
}
