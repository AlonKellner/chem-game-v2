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
#include "lab/ui.hpp"
#include "lab/verify.hpp"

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

TEST_CASE("isopycnic: a micropipette's tip dipped at a height (depth:<vessel>:<mm>), at a person's pace by the pointer and by the keyboard alone: below an interface it draws what lies there, at the surface what lies on top, the two ways alike (Stage 508)") {
	// 2 mL of water under 2 mL of cyclohexane: the interface some 18 mm over the floor
	const std::string bench = R"({"format":"chem-bench/2","seed":1,"grid":[56,30],"room":{"celsius":20,"air_mol":1000},"items":[
		{"id":"tube","kind":"vessel","glassware":"ultracentrifuge_tube","volume_ml":5,"wall":"glass","wall_g":2.5,"at":[26,22],"celsius":20,
			"contents":{"water":{"g":2.0},"cyclohexane":{"g":1.55}}},
		{"id":"micro1","kind":"vessel","glassware":"pipette","volume_ml":0.2,"wall":"glass","wall_g":0.8,"at":[34,18]}]})";
	const lab::glass::Vessel *g = lab::glass::find("ultracentrifuge_tube", 5.0);
	REQUIRE(g != nullptr);
	// what the pipette holds after one dip: water and cyclohexane, mL
	const auto dipped = [&](bool by_keys, double mm) {
		std::string why;
		const std::string to = "depth:tube:" + std::to_string(std::lround(mm));
		const json tutorial = { { "format", "chem-tutorial/1" }, { "title", "A dip" }, { "steps", { { { "title", "Dip" }, { "text", "Dip the pipette." }, { "why", "Its tip at a height." }, { "checks", { { { "text", "filled" }, { "when", { { "quantity", { { "item", "micro1" }, { "what", "liquid_ml" } } }, { "compare", "above" }, { "value", 0.1 } } } } } }, { "play", { { { "drag", { "item:micro1", to } } } } } } } } };
		const std::unique_ptr<lab::Pupil> opened = lab::Pupil::open(bench, tutorial.dump(), true, why);
		REQUIRE_MESSAGE(opened != nullptr, why);
		lab::Pupil &p = *opened;
		ok(p.ui->lab(), { { "do", "wait" }, { "seconds", 1.0 } }); // (as opened, its liquids have not parted: a strict clock waits for the gesture)
		const std::vector<lab::TutorialGesture> gestures = p.ui->tutorial()->gestures();
		REQUIRE(gestures.size() == 1);
		REQUIRE_MESSAGE((by_keys ? p.keys(gestures[0], why) : p.person(gestures[0], why)), why);
		p.frames(600);
		std::pair<double, double> held{ 0.0, 0.0 };
		const std::vector<lab::SubstanceView> contents = item(p.ui->lab(), "micro1").contents;
		for (const lab::SubstanceView &s : contents) {
			if (s.species == "water") {
				held.first = s.ml;
			} else if (s.species == "cyclohexane") {
				held.second = s.ml;
			}
		}
		return held;
	};
	for (const bool by_keys : { false, true }) {
		const auto low = dipped(by_keys, 8.0), high = dipped(by_keys, 27.0);
		INFO(std::string(by_keys ? "keys" : "pointer") << ": at 8 mm " << low.first << " and " << low.second << " mL, at 27 mm " << high.first << " and " << high.second);
		CHECK(low.first == doctest::Approx(0.2).epsilon(0.05));
		CHECK(low.second < 0.002);
		CHECK(high.second == doctest::Approx(0.2).epsilon(0.05));
		CHECK(high.first < 0.002);
	}
}

TEST_CASE("isopycnic: followed strictly out of the rotor, its tube is drawn as it was when the bench opened (no condenser's picture: its link to the chamber left with the rotor) and the step's dip at 40 mm draws from it (Stage 1041)") {
	std::string why;
	const std::unique_ptr<lab::Pupil> opened = lab::Pupil::open(read("data/benches/isopycnic.json"), read("data/tutorials/isopycnic.json"), true, why);
	REQUIRE_MESSAGE(opened != nullptr, why);
	lab::Pupil &p = *opened;
	// the tube's height on the screen, px per cm, read of where its marks are
	const auto px_cm = [&] {
		float x = 0.0f, y0 = 0.0f, y40 = 0.0f;
		REQUIRE(p.ui->locate("depth:tube_a:0", x, y0));
		REQUIRE(p.ui->locate("depth:tube_a:40", x, y40));
		return static_cast<double>(y0 - y40) / 4.0;
	};
	const double at_first = px_cm();
	p.last_step = 3; // (out of the rotor)
	REQUIRE_MESSAGE(lab::follow_through(p, 400000, why), why);
	MESSAGE("at first " << at_first << " px/cm, out of the rotor " << px_cm());
	CHECK(!p.item("tube_a")->condenser);
	CHECK(px_cm() == doctest::Approx(at_first));
	std::string missed;
	REQUIRE_MESSAGE(p.drag("item:micro1", "depth:tube_a:40", missed), missed);
	p.frames(30);
	CHECK(p.ui->message().find("Not now") == std::string::npos);
	CHECK(p.item("micro1")->condensed_ml > 0.1);
}
