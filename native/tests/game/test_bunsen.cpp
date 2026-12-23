// A Bunsen burner that burns its gas (GAME_SPEC §13, The Bunsen burner; §7, A gas burner's flame; Stage 514): its methane
// from its main at its valve, its heat into what stands over it by its burnt gas's flow, the rest to the room's air and its
// light to the room; its ideal limit (the knob H11) the body at one temperature it was.
#include "chem/builtin_ids.hpp"
#include "lab/flame.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/shimmer.hpp"
#include "lab/tables.hpp"

#include "approx.hpp"

#include <doctest/doctest.h>

#include <array>
#include <cmath>
#include <memory>
#include <string>
#include <utility>
#include <vector>

using testing_support::within;

namespace {

std::string bench(const std::string &vessel = R"("glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80)", const std::string &burner = "", const std::string &more = "", double water_g = 150.0) {
	return R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000})" + more + R"(,
		"items": [
			{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25)" + burner + R"(, "at": [40, 20]},
			{"id": "pot", "kind": "vessel", )" + vessel + R"(, "at": [10, 10], "contents": {"water": {"g": )" + std::to_string(water_g) + R"(}}}
		]})";
}

std::unique_ptr<lab::Lab> open(const std::string &text) {
	std::string why;
	auto made = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(made != nullptr, why);
	return made;
}

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

void run(lab::Lab &l, double seconds) {
	std::string why;
	REQUIRE_MESSAGE(l.advance(static_cast<int64_t>(std::llround(seconds * 60.0)), why), why);
	REQUIRE(!l.failed());
}

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &i : l.view().items) {
		if (i.id == id) {
			return i;
		}
	}
	FAIL("no item " << id);
	return lab::ItemView{};
}

} // namespace

TEST_CASE("measured: a flame's heat into a pot is Laguillo et al.'s: a methane flame of 250 to 600 W from a 5 mm bore, half its air drawn in, 50 mm under a steel pot 101 mm across and 150 mm tall at 323 K, gives it the share of its gross heat their simulation does (Stage 514)") {
	// their Fig. 12, read off it: the pot's share of the gas's gross calorific power, %
	const std::vector<std::pair<double, double>> theirs = { { 250, 71.0 }, { 300, 71.6 }, { 350, 72.0 }, { 375, 72.05 }, { 400, 72.0 }, { 450, 71.5 }, { 500, 70.9 }, { 550, 70.2 }, { 600, 69.25 } };
	const double net = lab::flame::methane_j_mol(lab::builtin_table()), gross = 890.6e3; // J/mol: NIST WebBook's heat of combustion, its water condensed
	for (const auto &[w, share] : theirs) {
		const lab::flame::Gas gas{ w / gross, 0.5 };
		const lab::flame::Flame f = lab::flame::burnt(gas, net, lab::shimmer::bunsen_light(0.5 / lab::flame::bunsen().primary_air), 293.15, 0.005, 0.050);
		const double taken = lab::flame::taken_share(f, lab::flame::reached_m2(f, 0.0505, 0.150), 323.0);
		const double ours = 100.0 * taken * f.carries_w_k * (f.kelvin - 323.0) / w;
		MESSAGE(w << " W: " << ours << " % against " << share << " (its gas " << f.speed << " m/s, " << 1e3 * f.across << " mm across at " << f.kelvin << " K)");
		CHECK(ours == doctest::Approx(share).epsilon(0.12));
	}
}

TEST_CASE("measured: a flame's stagnation point is Sibulkin's law times the 1.2 to 1.8 Horsley et al. measured natural gas's flames over it (Stage 514)") {
	const lab::flame::Bunsen &b = lab::flame::bunsen();
	CHECK(b.over_laminar >= 1.2);
	CHECK(b.over_laminar <= 1.8);
	const lab::flame::Flame f = lab::flame::burnt(lab::flame::gas_at(1.0, 1.0, b.gas_ml_min), lab::flame::methane_j_mol(lab::builtin_table()), 0.045, 293.15, b.bore, b.gap);
	// (of the order of a premixed methane flame's measured 100 to 200 kW/m^2 at its stagnation point on a cold wall)
	const double flux = lab::flame::stagnation_w_m2_k(f, 323.0) * (f.kelvin - 323.0);
	MESSAGE("its stagnation flux " << flux / 1e3 << " kW/m^2; its burnt gas " << f.speed << " m/s, " << 1e3 * f.across << " mm across, " << f.kelvin << " K");
	CHECK(flux > 5e4);
	CHECK(flux < 2.5e5);
}

// (Stage 946) held to its source: the TNF workshop's fits to RADCAL as its page prints them (tnfworkshop.org/radiation,
// revised 7 June 2000), and a methane flame's burnt gas absorbing as its carbon dioxide and its water at their shares of it
TEST_CASE("measured: a flame's burnt gas absorbs as the TNF workshop's fits to RADCAL, its carbon dioxide and water at their shares of its burnt gas (Stage 946)") {
	const lab::flame::Bunsen &b = lab::flame::bunsen();
	const std::array<double, 6> h2o{ -0.23093, -1.12390, 9.41530, -2.99880, 0.51382, -1.86840e-5 }, co2{ 18.741, -121.310, 273.500, -194.050, 56.310, -5.8169 };
	for (size_t k = 0; k < 6; ++k) {
		CHECK(b.planck_h2o[k] == h2o[k]);
		CHECK(b.planck_co2[k] == co2[k]);
	}
	for (const double kelvin : { 1000.0, 1500.0, 2000.0, 2135.0, 2500.0 }) {
		const double x = 1000.0 / kelvin;
		double ah = 0.0, ac = 0.0;
		for (int k = 5; k >= 0; --k) {
			ah = ah * x + h2o[static_cast<size_t>(k)];
			ac = ac * x + co2[static_cast<size_t>(k)];
		}
		const double want = (ac * 1.0 + ah * 2.0) / (1.0 + b.air_per_mol); // (CH4 + 2 O2: a CO2 and two H2O)
		const double got = lab::flame::absorbs_per_m(lab::builtin_table(), chem::builtin::methane, b.air_per_mol, kelvin);
		MESSAGE(kelvin << " K: carbon dioxide " << ac << ", water " << ah << " 1/(m atm); its burnt gas " << got << " 1/m");
		CHECK(got == doctest::Approx(want).epsilon(1e-12));
	}
	// and its glow on a wall: optically thin across its breadth
	lab::flame::Flame f = lab::flame::burnt(lab::flame::gas_at(1.0, 1.0, b.gas_ml_min), lab::flame::methane_j_mol(lab::builtin_table()), 0.045, 293.15, b.bore, b.gap);
	CHECK(lab::flame::glow_w_m2_k(f, 500.0) == 0.0); // (none set: none)
	f.absorbs = lab::flame::absorbs_per_m(lab::builtin_table(), chem::builtin::methane, b.air_per_mol, f.kelvin);
	const double sigma = 5.670374419e-8, wall = 500.0;
	CHECK(lab::flame::glow_w_m2_k(f, wall) * (f.kelvin - wall) == doctest::Approx(f.absorbs * f.across * sigma * (std::pow(f.kelvin, 4) - std::pow(wall, 4))).epsilon(1e-9));
	CHECK(lab::flame::meets_w_m2_k(f, wall) == doctest::Approx(lab::flame::stagnation_w_m2_k(f, wall) + lab::flame::glow_w_m2_k(f, wall)).epsilon(1e-12));
	MESSAGE("its glow on a wall at " << wall << " K: " << lab::flame::glow_w_m2_k(f, wall) * (f.kelvin - wall) / 1e3 << " kW/m^2 (its emissivity " << f.absorbs * f.across << "); its stagnation point's " << lab::flame::stagnation_w_m2_k(f, wall) * (f.kelvin - wall) / 1e3);
}

TEST_CASE("bunsen: under a beaker its gas's heat goes into the beaker, its plume and its light, all of it; its carbon dioxide and steam into the room's air, its flame at its temperature at any pace (Stage 514)") {
	double given = 0.0;
	for (const std::string pace : { "fine", "guided" }) {
		auto l = open(bench());
		must(*l, R"({"do": "heat", "burner": "burner", "vessel": "pot"})");
		must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
		if (pace == "fine") {
			run(*l, 60.0); // (steps of 1/60 s)
		} else {
			must(*l, R"({"do": "wait", "seconds": 60})");
		}
		const lab::ItemView b = item(*l, "burner");
		MESSAGE(pace << ": " << b.celsius << " C; " << b.released_kj << " kJ released, " << b.vessel_kj << " into the beaker, " << b.plume_kj << " its plume, " << b.light_kj << " its light");
		CHECK(b.released_kj == doctest::Approx(57.1).epsilon(0.02)); // 105 L/h of methane for a minute
		CHECK(b.vessel_kj + b.plume_kj + b.light_kj == doctest::Approx(b.released_kj).epsilon(0.005));
		CHECK(b.light_kj == doctest::Approx(0.045 * b.released_kj).epsilon(0.03));
		CHECK(b.celsius > 1700.0);
		CHECK(b.celsius < 1960.0);
		CHECK(b.vessel_kj / b.released_kj > 0.35);
		CHECK(b.vessel_kj / b.released_kj < 0.65);
		given = given == 0.0 ? b.vessel_kj : given;
		CHECK(b.vessel_kj == doctest::Approx(given).epsilon(0.01));
	}
}

TEST_CASE("bunsen: its valve opened by twentieths gives its vessel smoothly more, shut it gives nothing and its flame is gone (Stage 514)") {
	auto l = open(bench(R"("glassware": "beaker", "volume_ml": 1000, "wall": "glass", "wall_g": 350)", "", "", 500.0));
	must(*l, R"({"do": "heat", "burner": "burner", "vessel": "pot"})");
	double last = 0.0;
	for (int k = 0; k <= 20; ++k) {
		must(*l, R"({"do": "valve", "burner": "burner", "to": )" + std::to_string(0.05 * k) + "}");
		run(*l, 1.0);
		const double w = item(*l, "burner").vessel_w;
		MESSAGE("valve " << 0.05 * k << ": " << w << " W into it, its flame at " << item(*l, "burner").celsius << " C");
		CHECK(w > last - 0.5);
		CHECK((k < 2 || w - last < 60.0));
		last = w;
	}
	must(*l, R"({"do": "valve", "burner": "burner", "to": 0})");
	run(*l, 2.0);
	CHECK(item(*l, "burner").vessel_w == within(0.0, 1e-12, 1e-9));
	CHECK(item(*l, "burner").celsius < 40.0);
}

TEST_CASE("bunsen: with its gas's burning off (H11) its flame is the body it was: 1927 C through 0.25 W/K times its valve, nothing burned; on again, it burns; its losses off (H9), all its heat goes into the vessel (Stage 514)") {
	auto l = open(bench("\"glassware\": \"beaker\", \"volume_ml\": 250, \"wall\": \"glass\", \"wall_g\": 80", "", R"(, "knobs": {"burner.gas": false})"));
	must(*l, R"({"do": "heat", "burner": "burner", "vessel": "pot"})");
	must(*l, R"({"do": "valve", "burner": "burner", "to": 0.5})");
	run(*l, 10.0);
	const lab::ItemView ideal = item(*l, "burner");
	MESSAGE("a body: " << ideal.vessel_w << " W at " << ideal.celsius << " C");
	CHECK(ideal.celsius == doctest::Approx(1927.0));
	CHECK(ideal.released_kj == 0.0);
	CHECK(ideal.vessel_w > 0.125 * 1750.0);
	CHECK(ideal.vessel_w < 0.125 * 1907.0);
	must(*l, R"({"do": "knob", "id": "burner.gas", "on": true})");
	run(*l, 5.0);
	CHECK(item(*l, "burner").released_w == doctest::Approx(0.6 * 951.0).epsilon(0.03));
	must(*l, R"({"do": "knob", "id": "burner.losses", "on": false})");
	run(*l, 5.0);
	const lab::ItemView all = item(*l, "burner");
	MESSAGE("no losses: " << all.vessel_w << " W of " << all.released_w);
	CHECK(all.vessel_w == doctest::Approx(all.released_w).epsilon(0.01));
}

TEST_CASE("bunsen: saved as it burns and loaded, it goes on to the same digest; its gas's rating is its bench's (Stage 514)") {
	auto l = open(bench("\"glassware\": \"beaker\", \"volume_ml\": 250, \"wall\": \"glass\", \"wall_g\": 80", R"(, "gas_ml_min": 35)"));
	must(*l, R"({"do": "heat", "burner": "burner", "vessel": "pot"})");
	must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	run(*l, 5.0);
	CHECK(item(*l, "burner").released_w == doctest::Approx(951.0 * 35.0 / 1750.0).epsilon(0.03));
	const std::string saved = l->save();
	std::string why;
	auto again = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	run(*l, 5.0);
	run(*again, 5.0);
	CHECK(again->digest() == l->digest());
	CHECK(again->save() == l->save());
}

TEST_CASE("bunsen: a wide vessel takes more of its flame than a narrow one, and of a low flame a larger part (Stage 514)") {
	struct Glass {
		const char *pot;
		double water;
	};
	double last = 0.0;
	for (const Glass &g : { Glass{ R"("glassware": "crucible", "volume_ml": 30, "wall": "porcelain", "wall_g": 22)", 10.0 },
				 Glass{ R"("glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100)", 100.0 },
				 Glass{ R"("glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 100)", 100.0 },
				 Glass{ R"("glassware": "beaker", "volume_ml": 1000, "wall": "glass", "wall_g": 350)", 500.0 } }) {
		auto l = open(bench(g.pot, "", "", g.water));
		must(*l, R"({"do": "heat", "burner": "burner", "vessel": "pot"})");
		double part[2] = { 0.0, 0.0 }, into = 0.0;
		for (int k = 0; k < 2; ++k) {
			must(*l, k == 0 ? R"({"do": "valve", "burner": "burner", "to": 0.2})" : R"({"do": "valve", "burner": "burner", "to": 1})");
			run(*l, 2.0);
			into = item(*l, "burner").vessel_w;
			part[k] = into / item(*l, "burner").released_w;
			MESSAGE(std::string(g.pot).substr(0, 44) << ": valve " << (k == 0 ? 0.2 : 1.0) << ", " << into << " W, " << 100.0 * part[k] << " % of it");
		}
		CHECK(part[0] > part[1]);
		CHECK(part[0] < 0.95);
		CHECK(into > last);
		last = into;
	}
}

TEST_CASE("bunsen: a vessel with no glassware takes its flame's heat as its volume's cylinder, near the beaker's (Stage 514)") {
	auto bare = open(bench(R"("volume_ml": 250, "wall": "glass", "wall_g": 100)", "", "", 100.0));
	auto made = open(bench(R"("glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100)", "", "", 100.0));
	double w[2] = { 0.0, 0.0 };
	int k = 0;
	for (lab::Lab *l : { bare.get(), made.get() }) {
		must(*l, R"({"do": "heat", "burner": "burner", "vessel": "pot"})");
		must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
		run(*l, 2.0);
		w[k++] = item(*l, "burner").vessel_w;
	}
	MESSAGE("no glassware " << w[0] << " W, a beaker " << w[1] << " W");
	CHECK(w[0] == doctest::Approx(w[1]).epsilon(0.2));
}
