// A true solution spun to its gradient (GAME_SPEC §6 "The solution's gradient", Stage 558; T-SEP-8's experiments;
// docs/TDD_558_SPUN_SOLUTIONS.md): sucrose stronger at the foot, its molar mass by ln (n - n0) against the radius squared;
// ethanol stronger at the top, as a mole of it fills more room than its mass of solution.
#include "lab/glassware.hpp"
#include "lab/conditions.hpp"
#include "lab/instruments.hpp"
#include "lab/lab.hpp"
#include "lab/refraction.hpp"
#include "lab/tables.hpp"

#include "chem/species.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

using nlohmann::json;

constexpr double R = 8.314462618, KELVIN = 293.15, TIP = 0.0958, PI = 3.14159265358979323846;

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
std::unique_ptr<lab::Lab> opened(const std::string &bench) {
	std::string why;
	auto l = lab::Lab::open(read("data/benches/" + bench + ".json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
// both tubes spun at 50 000 rpm and stopped, tube A out
void spin(lab::Lab &l, double days) {
	for (const char *t : { "tube_a", "tube_b" }) {
		ok(l, { { "do", "load" }, { "ultracentrifuge", "ultra" }, { "item", t } });
	}
	ok(l, { { "do", "lid" }, { "ultracentrifuge", "ultra" }, { "open", false } });
	ok(l, { { "do", "spin" }, { "ultracentrifuge", "ultra" }, { "rpm", 50000 } });
	ok(l, { { "do", "wait" }, { "seconds", days * 86400.0 } });
	ok(l, { { "do", "stop" }, { "ultracentrifuge", "ultra" } });
	ok(l, { { "do", "wait" }, { "seconds", 300 } });
	ok(l, { { "do", "lid" }, { "ultracentrifuge", "ultra" }, { "open", true } });
	ok(l, { { "do", "unload" }, { "ultracentrifuge", "ultra" }, { "item", "tube_a" } });
}
// a cell of these, mol
chem::CellState solution(const chem::SpeciesTable &t, const std::vector<std::pair<const char *, double>> &holds) {
	chem::CellState c;
	c.amount.assign(static_cast<size_t>(t.species_count()), 0);
	c.particles.assign(static_cast<size_t>(t.species_count()), 0);
	for (const auto &[name, mol] : holds) {
		c.amount[static_cast<size_t>(t.find(name).index)] = static_cast<int64_t>(mol / chem::MOL_PER_QUANTUM);
	}
	return c;
}
// 0.2 mL drawn with the tip at `mm` over the tube's floor, read on the refractometer
double index_at(lab::Lab &l, const std::string &pipette, double mm) {
	ok(l, { { "do", "fill" }, { "item", pipette }, { "from", "tube_a" }, { "at_mm", mm } });
	if (item(l, "refractometer").sample.ml > 0.0) {
		ok(l, { { "do", "empty" }, { "refractometer", "refractometer" } });
	}
	ok(l, { { "do", "sample" }, { "refractometer", "refractometer" }, { "from", pipette } });
	const lab::ItemView r = item(l, "refractometer");
	REQUIRE(r.sample.nd);
	return *r.sample.nd;
}

} // namespace

TEST_CASE("measured: ethanol and water's index at 20 C is an Abbe refractometer's, to 30 % by mass: they shrink as they mix (Stage 558)") {
	// NIST's ThermoML of J. Chem. Eng. Data (je900266h), its ethanol and water alone: mass fraction, nD at 288.15 K and
	// at 298.15 K. The media's indices are 20 C's: held to the mean of the two
	struct Point {
		double w, at_15, at_25;
	};
	const std::vector<Point> points = { { 0.0, 1.33339, 1.33248 }, { 0.02468, 1.33491, 1.33402 }, { 0.0538, 1.33686, 1.33587 }, { 0.07815, 1.33854, 1.33765 }, { 0.10141, 1.34032, 1.33915 }, { 0.12493, 1.34209, 1.34095 },
		{ 0.15278, 1.34443, 1.34294 }, { 0.1778, 1.34627, 1.34475 }, { 0.20363, 1.34829, 1.34651 }, { 0.22496, 1.34976, 1.34781 }, { 0.24696, 1.35137, 1.34934 }, { 0.26993, 1.35281, 1.35056 }, { 0.29554, 1.35435, 1.35212 } };
	const chem::SpeciesTable &t = *lab::builtin_tables().species;
	const double air = lab::instruments::air_index(lab::instruments::refractometer(), 293.15, 101325.0);
	double before = 0.0;
	for (const Point &p : points) {
		const double measured = 0.5 * (p.at_15 + p.at_25);
		const double n = lab::refraction::index_d(t, solution(t, { { "ethanol", p.w / 46.068 }, { "water", (1.0 - p.w) / 18.0153 } }), 293.15) / air;
		MESSAGE((100.0 * p.w) << " %: nD " << n << " against " << measured);
		// Lorentz and Lorenz's rule over the mixture's own measured volume is itself 0.0005 high at 11 % and 0.0017 at
		// 29 % (je020173z's densities and indices): the bound is the rule's, not the volume's
		CHECK(n - measured > -0.0005);
		CHECK(n - measured < 0.00025 + 0.003 * p.w);
		CHECK(n > before);
		before = n;
	}
}

TEST_CASE("measured: a sugar solution's density at 25 C and its index at 20 C are the tables' (Stage 558)") {
	const chem::SpeciesTable &t = *lab::builtin_tables().species;
	// J. Chem. Thermodyn. 2009 (j.jct.2008.11.009) by ThermoML: mol/kg of water, kg/m3 at 298.15 K
	const std::vector<std::pair<double, double>> densities = { { 0.05215, 1003.775 }, { 0.06894, 1005.908 }, { 0.09607, 1009.319 }, { 0.10246, 1010.113 }, { 0.20345, 1022.405 }, { 0.33635, 1037.715 } };
	for (const auto &[m, measured] : densities) {
		double rho = 0.0;
		REQUIRE(chem::liquid_density(t, solution(t, { { "water", 1.0 / 18.0153 }, { "sucrose_aq", m * 1e-3 } }), 298.15, rho));
		MESSAGE(m << " mol/kg: " << rho << " against " << measured);
		CHECK(std::abs(rho - measured) < 0.5);
	}
	// the OIV's table (OIV-MA-AS2-02, Table I): per cent by mass, nD at 20 C
	const double air = lab::instruments::air_index(lab::instruments::refractometer(), 293.15, 101325.0);
	const std::vector<std::pair<double, double>> indices = { { 10, 1.34782 }, { 11, 1.34937 }, { 12, 1.35093 }, { 13, 1.35250 }, { 14, 1.35408 }, { 15, 1.35568 }, { 18, 1.36054 }, { 20, 1.36384 } };
	for (const auto &[percent, measured] : indices) {
		const double n = lab::refraction::index_d(t, solution(t, { { "water", (100.0 - percent) / 18.0153 * 0.01 }, { "sucrose_aq", percent / 342.297 * 0.01 } }), 293.15) / air;
		MESSAGE(percent << " %: nD " << n << " against " << measured);
		CHECK(std::abs(n - measured) < 0.0007);
	}
}

TEST_CASE("measured: sugar diffuses as Taylor dispersion has it, its three most dilute points at 25 C (Stage 558)") {
	const chem::SpeciesTable &t = *lab::builtin_tables().species;
	for (const double measured : { 5.25e-10, 5.21e-10, 5.20e-10 }) { // 0.002, 0.005, 0.01 mol/L (je0602061 by ThermoML)
		CHECK(chem::diffusion(t, t.find("sucrose_aq"), 298.15) == doctest::Approx(measured).epsilon(0.015));
	}
}

TEST_CASE("spun solution: a layer in a tube's round foot splits without a change of its weight: the world's entropy never falls, two days at 50 000 rpm (Stage 558)") {
	const json salt = { { "water", { { "g", 2.0 } } }, { "sodium_ion", { { "mol", 0.002 } } }, { "chloride_ion", { { "mol", 0.002 } } } };
	const json spirit = { { "water", { { "g", 1.6 } } }, { "ethanol", { { "g", 0.4 } } } };
	for (const json &contents : { salt, spirit }) {
		json items = { { { "id", "ultra" }, { "kind", "ultracentrifuge" }, { "at", { 4, 16 } } } };
		int col = 26;
		for (const char *id : { "tube_a", "tube_b" }) {
			items.push_back({ { "id", id }, { "kind", "vessel" }, { "glassware", "ultracentrifuge_tube" }, { "volume_ml", 5 }, { "wall", "glass" }, { "wall_g", 2.5 }, { "at", { col, 22 } }, { "celsius", 20 }, { "contents", contents } });
			col += 2;
		}
		std::string why;
		auto l = lab::Lab::open(json{ { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } }, { "items", items } }.dump(), why);
		REQUIRE_MESSAGE(l != nullptr, why);
		spin(*l, 2.0); // (each step's invariants, T2 among them: a fall refuses the wait)
		CHECK(item(*l, "tube_a").layers.size() >= 8);
	}
}

TEST_CASE("spun solution: four days at 50 000 rpm, and three drops weigh sugar's molecule by ln (n - n0) against the radius squared (Stage 558)") {
	auto l = opened("spin_a_solution");
	spin(*l, 4.0);
	const lab::glass::Vessel *g = lab::glass::find("ultracentrifuge_tube", 5.0);
	std::vector<double> x, y;
	const std::vector<std::pair<const char *, double>> dips = { { "micro1", 15 }, { "micro2", 9 }, { "micro3", 3 } };
	for (const auto &[p, mm] : dips) {
		const double n = index_at(*l, p, mm), r = TIP - g->floor * 0.01 - mm * 1e-3;
		MESSAGE(mm << " mm: nD " << n << ", r " << r * 100.0 << " cm");
		x.push_back(r * r);
		y.push_back(std::log(n - 1.3330));
	}
	const double w = 50000.0 * 2.0 * PI / 60.0, slope = (y[2] - y[0]) / (x[2] - x[0]);
	const double mass = slope * 2.0 * R * KELVIN / (w * w) / (1.0 - 0.620 * 1.014) * 1000.0;
	// (Stage 850) sugar is no ideal solute: what its gradient weighs is its apparent mass, M over 1 + d ln gamma / d ln m at
	// the tube's molality (a run's readings taken to no concentration give M itself), by its own terms in the table
	const chem::SpeciesTable &t = *lab::builtin_tables().species;
	double lambda = 0.0, mu = 0.0;
	for (const chem::NeutralDef &d : t.solution().neutrals) {
		if (t.solution().ions[static_cast<size_t>(d.particle)].name == "sucrose_aq") {
			lambda = d.lambda, mu = d.mu;
		}
	}
	const double m = 0.000237 / 0.001947, apparent = 342.3 / (1.0 + 2.0 * lambda * m + 6.0 * mu * m * m);
	MESSAGE("M " << mass << " g/mol, its apparent mass " << apparent);
	CHECK(lambda > 0.0);
	CHECK(mass == doctest::Approx(apparent).epsilon(0.06));
	// the middle drop on the ends' line
	CHECK(y[1] == doctest::Approx(y[0] + slope * (x[1] - x[0])).epsilon(0.02));
}

TEST_CASE("spun solution: ethanol rises: ten days at 50 000 rpm leave it stronger at the top than at the foot (Stage 558)") {
	auto l = opened("ethanol_rises");
	spin(*l, 10.0);
	const double top = index_at(*l, "micro1", 40), foot = index_at(*l, "micro2", 3);
	MESSAGE("top " << top << ", foot " << foot);
	CHECK(top - foot > 0.0015);
}

TEST_CASE("by instruments alone, a refractometer's index, a density meter's density and a centrifuge's speed go in the notebook, each in its own unit (Stage 558)") {
	std::string why;
	const json items = { { { "id", "refractometer" }, { "kind", "refractometer" }, { "at", { 46, 22 } } }, { { "id", "meter" }, { "kind", "density_meter" }, { "at", { 42, 22 } } }, { { "id", "spin" }, { "kind", "centrifuge" }, { "at", { 4, 16 } } },
		{ { "id", "beaker" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 80 }, { "at", { 30, 22 } }, { "contents", { { "water", { { "g", 50 } } } } } },
		{ { "id", "micro1" }, { "kind", "vessel" }, { "glassware", "pipette" }, { "volume_ml", 0.2 }, { "wall", "glass" }, { "wall_g", 0.8 }, { "at", { 36, 18 } }, { "contents", { { "water", { { "g", 0.19 } } } } } } };
	auto l = lab::Lab::open(json{ { "format", "chem-bench/2" }, { "readings", "instruments" }, { "seed", 3 }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } }, { "items", items } }.dump(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	CHECK_FALSE(l->command(R"({"do": "record", "item": "refractometer", "what": "nd"})", why)); // its prism is dry
	ok(*l, { { "do", "sample" }, { "refractometer", "refractometer" }, { "from", "micro1" } });
	ok(*l, { { "do", "sample" }, { "density_meter", "meter" }, { "from", "beaker" } });
	for (const auto &[id, what] : std::vector<std::pair<const char *, const char *>>{ { "refractometer", "nd" }, { "meter", "g_cm3" }, { "spin", "rpm" } }) {
		ok(*l, { { "do", "record" }, { "item", id }, { "what", what } });
	}
	const std::vector<lab::NoteEntry> notes = l->view().notebook;
	REQUIRE(notes.size() == 3);
	CHECK(notes[0].value == doctest::Approx(1.3330).epsilon(0.0003));
	CHECK(notes[0].instrument);
	CHECK(notes[0].unit.empty());
	CHECK(notes[1].value == doctest::Approx(0.998).epsilon(0.003));
	CHECK(notes[1].unit == "g/cm3");
	CHECK(notes[2].unit == "rpm");
	CHECK(lab::shown(notes[0].quantity, 1.35) == "nD 1.3500");
}

// (Stage 1306) a refused command rolls the lab back to its copy, and the original is freed: what the copy's simulation
// keeps as memos (its layers' places, shapes, densities and tables) starts empty in it and is made again from its own
// world, never read from the original's (main's sanitizers: a use after free in Simulation::placed, a lab shown after it
// was copied). Mid-spin, a lab refused a command and its twin that was not go on alike, view for view
TEST_CASE("spun solution: a command refused mid-spin rolls the lab back to its copy, whose profiles are made from its own world: it goes on as its twin does (Stage 1306)") {
	auto a = opened("spin_a_solution"), b = opened("spin_a_solution");
	for (lab::Lab *l : { a.get(), b.get() }) {
		for (const char *t : { "tube_a", "tube_b" }) {
			ok(*l, { { "do", "load" }, { "ultracentrifuge", "ultra" }, { "item", t } });
		}
		ok(*l, { { "do", "lid" }, { "ultracentrifuge", "ultra" }, { "open", false } });
		ok(*l, { { "do", "spin" }, { "ultracentrifuge", "ultra" }, { "rpm", 50000 } });
		ok(*l, { { "do", "wait" }, { "seconds", 6.0 * 3600.0 } });
		(void)l->view(); // (its memos made: the layers' places, shapes and densities)
	}
	std::string why;
	CHECK_FALSE(a->command(R"({"do": "unload", "ultracentrifuge": "ultra", "item": "no_such_tube"})", why)); // refused: rolled back
	const auto same = [&](const char *when) {
		const lab::ItemView x = item(*a, "tube_b"), y = item(*b, "tube_b");
		INFO(when);
		REQUIRE(x.layers.size() == y.layers.size());
		for (size_t k = 0; k < x.layers.size(); ++k) {
			CHECK(x.layers[k].liquid_ml == y.layers[k].liquid_ml);
			CHECK(x.layers[k].celsius == y.layers[k].celsius);
			CHECK(x.layers[k].front_mm == y.layers[k].front_mm);
		}
	};
	same("shown at once after the refusal");
	for (lab::Lab *l : { a.get(), b.get() }) {
		ok(*l, { { "do", "wait" }, { "seconds", 3600.0 } });
	}
	same("an hour on");
}
