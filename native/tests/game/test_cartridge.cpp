// A gas cartridge burner (GAME_SPEC §13, The cartridge burner; §7, A gas burner's flame; Stage 565): a Bunsen's flame on
// butane from a rigid can of its liquid, its gas a jet's at the can's pressure over the room's, which is the liquid's
// vapour pressure: boiling cools the can, so its flame weakens as it runs, and it goes out as the can empties.
#include "chem/builtin_ids.hpp"
#include "lab/flame.hpp"
#include "lab/flame_data.hpp"
#include "lab/flame_field.hpp"
#include "lab/lab.hpp"
#include "lab/tables.hpp"

#include "approx.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <tuple>
#include <vector>

namespace {

std::string bench(const std::string &burner, double celsius = 20.0) {
	return R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": )" + std::to_string(celsius) + R"(, "air_mol": 1000},
		"items": [
			{"id": "burner", "kind": "burner", "make": "cartridge", "celsius": 1927, "conductance": 0.25)" + burner + R"(, "at": [40, 20]}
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
	REQUIRE(!l.failed());
}

lab::ItemView burner(const lab::Lab &l) {
	for (const lab::ItemView &i : l.view().items) {
		if (i.id == "burner") {
			return i;
		}
	}
	FAIL("no burner");
	return lab::ItemView{};
}

// a fuel's row in data/flame.json ("field" "fuels"): its fastest flame, cm/s, its adiabatic flame, K, its rich limit
struct Row {
	double fastest = 0.0, adiabatic_k = 0.0, rich = 0.0, molar_mass = 0.0, air = 0.0, oxygen = 0.0, diffusivity = 0.0;
};

Row row(const std::string &fuel) {
	const nlohmann::json f = nlohmann::json::parse(lab::flame::FLAME_JSON).at("field").at("fuels").at(fuel);
	const std::vector<double> s = f.at("flame_speed").at("cm_s").get<std::vector<double>>();
	return Row{ *std::max_element(s.begin(), s.end()), f.at("adiabatic_k").get<double>(), f.at("rich_limit_phi").get<double>(), f.at("molar_mass").get<double>(),
		f.at("air_mol_per_mol").get<double>(), f.at("oxygen_per_fuel").get<double>(), f.at("diffusivity_m2_s").get<double>() };
}

// butane's vapour pressure, NIST WebBook's Antoine row (Aston and Messerly 1940; Das, Reed et al. 1973), Pa
double butane_pa(double kelvin) {
	return 1e5 * std::pow(10.0, 4.35576 - 1175.581 / (kelvin - 2.071));
}

} // namespace

TEST_CASE("measured: propane's and butane's flames are NACA Report 1300's: their speeds its share of methane's, their rich limits and flame temperatures its (Stage 565)") {
	const Row methane = row("methane"), propane = row("propane"), butane = row("butane");
	// its Table XXXII: greatest flame speeds, propane 100; flame temperatures there, K; rich limits, of the stoichiometric
	CHECK(propane.fastest / methane.fastest == doctest::Approx(100.0 / 87.0).epsilon(1e-3));
	CHECK(butane.fastest / methane.fastest == doctest::Approx(97.0 / 87.0).epsilon(1e-3));
	CHECK(propane.adiabatic_k / methane.adiabatic_k == doctest::Approx(2250.0 / 2236.0).epsilon(1e-3));
	CHECK(butane.adiabatic_k / methane.adiabatic_k == doctest::Approx(2256.0 / 2236.0).epsilon(1e-3));
	CHECK(propane.rich == doctest::Approx(2.83));
	CHECK(butane.rich == doctest::Approx(3.30));
	// their stoichiometry, air 21 % oxygen; their molar masses and diffusivities the species table's
	const chem::SpeciesTable &t = lab::builtin_table();
	for (const auto &[name, f, o2] : { std::tuple{ "propane", &propane, 5.0 }, std::tuple{ "butane", &butane, 6.5 } }) {
		const chem::SpeciesId s = lab::flame::fuel_gas(t, name);
		REQUIRE(s.index >= 0);
		const double mm = static_cast<double>(t.molar_mass_ug(s)) * 1e-6;
		CHECK(f->molar_mass == doctest::Approx(mm).epsilon(1e-3));
		CHECK(f->air == doctest::Approx(o2 / 0.21).epsilon(1e-3));
		CHECK(f->oxygen == doctest::Approx(o2 * 31.998 / mm).epsilon(1e-3));
		CHECK(f->diffusivity == doctest::Approx(t.species(s).air_diffusion).epsilon(1e-3));
	}
	// the cartridge's flame field solved for its fuel, butane's row
	const lab::flame_field::Data::Burner *solved = lab::flame_field::data().burner("cartridge");
	REQUIRE(solved != nullptr);
	CHECK(solved->fuel.adiabatic_k == butane.adiabatic_k);
	// its flame strikes back as its speed squared (the report's page 191); blows off as methane's (its page 197)
	const lab::flame::Bunsen *c = lab::flame::gas_burner("cartridge");
	REQUIRE(c != nullptr);
	CHECK(c->fuel == "butane");
	CHECK(c->back_scale == doctest::Approx((97.0 / 87.0) * (97.0 / 87.0)).epsilon(1e-3));
	CHECK(lab::flame::strikes_back_per_s(*c, 1.0) == doctest::Approx(c->back_scale * lab::flame::strikes_back_per_s(1.0)));
	CHECK(lab::flame::blows_off_per_s(*c, 1.0) == lab::flame::blows_off_per_s(1.0));
}

TEST_CASE("measured: a cartridge burner wide open at 20 C burns the maker's 60 g of butane an hour, its gas falling as its can cools, and goes out as it empties (Stage 565)") {
	const lab::flame::Bunsen *c = lab::flame::gas_burner("cartridge");
	REQUIRE(c != nullptr);
	// its rated pressure, butane's vapour's at 20 C over one atmosphere
	CHECK(c->rated_pa == doctest::Approx(butane_pa(293.15) - 101325.0).epsilon(2e-3));
	CHECK(c->fuel_g == doctest::Approx(190.0));

	auto l = open(bench(""));
	const lab::ItemView full = burner(*l);
	CHECK(full.make == "cartridge");
	CHECK(full.fuel_left_g == doctest::Approx(190.0).epsilon(1e-3));
	CHECK(full.can_kpa == doctest::Approx(butane_pa(293.15) / 1000.0).epsilon(0.03)); // (the game's vapour, NIST's within its fit)
	must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	must(*l, R"({"do": "wait", "seconds": 60})");
	const lab::ItemView minute = burner(*l);
	const double first_g_h = (full.fuel_left_g - minute.fuel_left_g) * 60.0;
	MESSAGE("its first minute: " << first_g_h << " g/h, its can " << minute.can_c << " C, " << minute.can_kpa << " kPa, " << minute.released_w << " W");
	CHECK(first_g_h == doctest::Approx(60.0).epsilon(0.05));
	CHECK(minute.released_w == doctest::Approx(60.0 / 3600.0 / 58.12 * 2659.5e3).epsilon(0.06)); // (butane's heat to steam, the table's)
	CHECK(!minute.blown_out);
	CHECK(!minute.struck_back);
	// half an hour on: its can colder, its gas less
	must(*l, R"({"do": "wait", "seconds": 1800})");
	const lab::ItemView later = burner(*l);
	must(*l, R"({"do": "wait", "seconds": 60})");
	const lab::ItemView after = burner(*l);
	const double later_g_h = (later.fuel_left_g - after.fuel_left_g) * 60.0;
	MESSAGE("half an hour on: " << later_g_h << " g/h, its can " << later.can_c << " C, " << later.can_kpa << " kPa");
	CHECK(later.can_c < minute.can_c - 5.0);
	CHECK(later.can_c > -5.0);
	CHECK(later_g_h < 0.9 * first_g_h);
	CHECK(later_g_h > 0.3 * first_g_h);

	// a cartridge of 4 g: in some five minutes its liquid is gone, its vapour falls to the room's pressure, its flame out
	auto e = open(bench(R"(, "fuel_g": 4)"));
	must(*e, R"({"do": "valve", "burner": "burner", "to": 1})");
	must(*e, R"({"do": "wait", "seconds": 600})");
	const lab::ItemView empty = burner(*e);
	MESSAGE("emptied: " << empty.fuel_left_g << " g left, its can " << empty.can_c << " C, " << empty.can_kpa << " kPa, " << empty.released_w << " W");
	CHECK(empty.fuel_left_g < 1e-3);
	CHECK(empty.can_kpa < 101.325 * 1.01);
	CHECK(empty.released_w < 1.0);
}

TEST_CASE("cartridge: in a room at 0 C its butane barely boils over the room's pressure and its flame is small; at 30 C it is over its rated gas (Stage 565)") {
	double cold = 0.0, warm = 0.0;
	for (const double celsius : { 0.0, 30.0 }) {
		auto l = open(bench("", celsius));
		must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
		must(*l, R"({"do": "wait", "seconds": 10})");
		const lab::ItemView b = burner(*l);
		MESSAGE(celsius << " C: its can " << b.can_kpa << " kPa, " << b.released_w << " W");
		(celsius == 0.0 ? cold : warm) = b.released_w;
	}
	const double rated = 60.0 / 3600.0 / 58.12 * 2659.5e3;
	CHECK(cold < 0.35 * rated);
	CHECK(warm > 1.1 * rated);
}

