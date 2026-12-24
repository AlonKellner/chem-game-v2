// A vessel's wall as rings (GAME_SPEC §6, Stage 53): its floor and rings up to its brim, each a cell of its glass;
// conduction along the glass (SCHOTT DURAN's 1.2 W/m K), natural convection into the liquid and the gas each touches
// (Churchill and Chu, as Lienhard gives them; air from Lemmon and Jacobsen 2004), the floor into the liquid by Stage
// 45's heated floor, the room by the vessel's calibrated loss shared by outside area; a burner heats the floor.
#include "chem/builtin_ids.hpp"
#include "chem/species.hpp"
#include "chem/thermo.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"
#include "lab/tables.hpp"
#include "lab/walls.hpp"
#include "chem/optics.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {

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

// a 250 mL beaker of 150 g of water on the bench, a burner beside it
const char *const BEAKER = R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "beaker", "at": [12, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80,
		"contents": {"water": {"g": 150}}},
	{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})";

} // namespace

TEST_CASE("measured: a vertical wall's natural convection is Churchill and Chu's (Lienhard eqs. 8.13a-b) and air is Lemmon and Jacobsen's (Stage 53)") {
	// Lienhard and Lienhard, A Heat Transfer Textbook, 6th ed. (v6.00, 2024), §8.3: Nu = 0.68 + 0.670 Ra^(1/4)
	// [1 + (0.492/Pr)^(9/16)]^(-4/9) for Ra up to 1e9 (8.13a); {0.825 + 0.387 Ra^(1/6) / [1 + (0.492/Pr)^(9/16)]^(8/27)}^2
	// above (8.13b). Air at 1 atm: tools/water_air.py's rows (Stage 675), from Lemmon and Jacobsen 2004's viscosity and conductivity
	// and NASA Glenn's heat capacities; the tool is held to their Table V.
	for (const double pr : { 0.71, 7.0 }) {
		const double shape = 1.0 + std::pow(0.492 / pr, 9.0 / 16.0);
		for (const double ra : { 1e3, 1e6, 1e8 }) {
			CHECK(lab::walls::nusselt(ra, pr) / (0.68 + 0.670 * std::pow(ra, 0.25) * std::pow(shape, -4.0 / 9.0)) == doctest::Approx(1.0).epsilon(1e-12));
		}
		const double root = 0.825 + 0.387 * std::pow(1e11, 1.0 / 6.0) / std::pow(shape, 8.0 / 27.0);
		CHECK(lab::walls::nusselt(1e11, pr) / (root * root) == doctest::Approx(1.0).epsilon(1e-12));
	}
	const lab::walls::Air at300 = lab::walls::air_at(300.0), at350 = lab::walls::air_at(350.0), between = lab::walls::air_at(325.0);
	CHECK(at300.k == 0.02638);
	CHECK(at300.nu == 1.576e-5);
	CHECK(at300.pr == 0.7061);
	CHECK(at350.k == 0.03);
	CHECK(between.k / (0.5 * (0.02638 + 0.03)) == doctest::Approx(1.0).epsilon(1e-12));
}

TEST_CASE("measured: a face's mass-transfer coefficient is its heat coefficient's by Chilton and Colburn's analogy (Lienhard eq. 11.73): Example 11.13's wet bulb at 15 C in dry air, 43.9 C dry (Stage 425)") {
	// Lienhard and Lienhard, A Heat Transfer Textbook, 6th ed. (v6.00, 2024), §11.7, eq. 11.73: h / (g_m c_p) = Le^(2/3)
	// (Chilton and Colburn 1934). Example 11.13 (p. 668): a wet bulb at 15 C, air of 0 % relative humidity, cp,air 1006
	// J/kg K, hfg 2.466 MJ/kg, Le 0.847 (air and water), m_s 0.01054; the bulb's balance g_m (m_s - m_e) hfg = h (Te -
	// Twb) gives Te - 15 = 28.86 K, Te = 43.9 C. The air's density cancels: any.
	const double rho = 1.2, cp = 1006.0, lewis = 0.847, hfg = 2.466e6, ms = 0.01054;
	for (const double h : { 2.0, 10.0, 50.0 }) {
		const double g_m = rho * lab::walls::mass_coefficient(h, rho * cp, lewis); // kg/m^2 s
		const double rise = g_m * ms * hfg / h;
		CAPTURE(h);
		CHECK(rise == doctest::Approx(28.86).scale(0.0).epsilon(5e-4));
		CHECK(15.0 + rise == doctest::Approx(43.9).scale(0.0).epsilon(1e-3));
	}
	// in air at a temperature (its rows'), for a vapour of a diffusion coefficient: rho c_p = k / alpha, Le = alpha / D
	const lab::walls::Air a = lab::walls::air_at(300.0);
	CHECK(lab::walls::mass_coefficient_in_air(10.0, 300.0, 8.1e-6) == doctest::Approx(10.0 * a.alpha / a.k / std::pow(a.alpha / 8.1e-6, 2.0 / 3.0)).scale(0.0).epsilon(1e-12));
	CHECK(lab::walls::mass_coefficient_in_air(10.0, 300.0, 0.0) == 0.0);
}

TEST_CASE("measured: a vessel's glass conducts at SCHOTT DURAN's 1.2 W/m K (Stage 53)") {
	// SCHOTT, DURAN borosilicate glass 3.3, technical data: thermal conductivity at 90 C, 1.2 W/(m K)
	const chem::SpeciesTable &table = chem::builtin_species();
	CHECK(table.species(chem::builtin::glass).conductivity == 1.2);
}

TEST_CASE("walls: a beaker's wall is its floor and rings of about 1 cm to its brim, their glass all of its glass (Stage 53)") {
	std::string why;
	const auto beaker = lab::glass::make("beaker", 250.0, why);
	REQUIRE_MESSAGE(beaker.has_value(), why);
	const std::vector<lab::walls::Ring> rings = lab::walls::rings_of(*beaker);
	REQUIRE(rings.size() >= 5);
	CHECK(rings.front().floor);
	CHECK(rings.front().to == doctest::Approx(lab::walls::foot(*beaker))); // (Stage 924: its floor's top, its corner's round in it)
	CHECK(rings.front().to > beaker->floor);
	CHECK(rings.back().to == doctest::Approx(beaker->height));
	double glass = 0.0;
	for (size_t k = 1; k < rings.size(); ++k) {
		CHECK(rings[k].from == doctest::Approx(rings[k - 1].to));
		CHECK(rings[k].to - rings[k].from < 1.2);
		CHECK(rings[k].to - rings[k].from > 0.8);
		CHECK(rings[k].inside_cm2 > 0.0);
		glass += rings[k].glass_cm3;
	}
	glass += rings.front().glass_cm3;
	// the glass of the whole vessel, integrated finely
	double whole = 0.0;
	const int n = 20000;
	for (int k = 0; k < n; ++k) {
		const double y = (k + 0.5) * beaker->height / n, ro = beaker->radius_outside(y), ri = beaker->radius_inside(y);
		whole += 3.14159265358979323846 * std::max(ro * ro - ri * ri, 0.0) * beaker->height / n;
	}
	CHECK(glass / whole == doctest::Approx(1.0).epsilon(1e-3));
	MESSAGE((rings.size() - 1) << " rings and a floor; " << glass << " cm3 of glass");
}

TEST_CASE("walls: a beaker of water on a flame: its floor heats first and hottest, its wet wall with the water, its dry wall cooler; let alone, all of it back to the room (Stage 53)") {
	auto l = open(BEAKER);
	l->set_checking(true);
	lab::ItemView v = item(*l, "beaker");
	REQUIRE(v.wall_c.size() == 3); // (Stage 591: its floor, its wet wall, its dry wall)
	for (const double c : v.wall_c) {
		CHECK(c == doctest::Approx(20.0).epsilon(1e-6));
	}
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "beaker"})");
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	std::string why;
	REQUIRE_MESSAGE(l->advance(60 * 120, why), why); // two minutes
	v = item(*l, "beaker");
	// (Stage 591) the brim by its wall's profile
	REQUIRE(!v.wall_profile.empty());
	const double floor = v.wall_c.front(), top = v.wall_profile.back().second;
	MESSAGE("two minutes on a full flame: the floor " << floor << " C, the water " << v.celsius << " C, the brim " << top << " C");
	CHECK(floor > v.celsius + 2.0); // the floor between the flame and the water
	CHECK(v.celsius > 30.0);
	// (Stage 946: the brim over the water held apart, known wrong, below)
	// its wet wall is near the water's temperature
	const double wet = v.wall_c[1];
	CHECK(std::fabs(wet - v.celsius) < std::fabs(top - v.celsius));
	ok(*l, R"({"do": "unheat", "burner": "burner"})");
	// six hours (a time constant of about an hour: its own outside, Stage 53); every step of the first checked, where
	// the floor, the rings and the water trade their heat fastest, the slow decay after it not (Stage 68)
	REQUIRE_MESSAGE(l->advance(60 * 3600, why), why);
	l->set_checking(false);
	REQUIRE_MESSAGE(l->advance(60 * 3600 * 5, why), why);
	v = item(*l, "beaker");
	for (const double c : v.wall_c) {
		CHECK(std::fabs(c - 20.0) < 1.0);
	}
	CHECK(std::fabs(v.celsius - 20.0) < 1.0);
}

TEST_CASE("walls: a lab with rings saved and loaded goes on exactly as the one not saved (Stage 53)") {
	auto first = open(BEAKER);
	ok(*first, R"({"do": "heat", "burner": "burner", "vessel": "beaker"})");
	ok(*first, R"({"do": "valve", "burner": "burner", "to": 0.5})");
	std::string why;
	REQUIRE(first->advance(60 * 30, why));
	auto second = lab::Lab::load(first->save(), why);
	REQUIRE_MESSAGE(second != nullptr, why);
	CHECK(second->digest() == first->digest());
	REQUIRE(first->advance(60 * 30, why));
	REQUIRE(second->advance(60 * 30, why));
	CHECK(second->digest() == first->digest());
	CHECK(item(*second, "beaker").wall_c == item(*first, "beaker").wall_c);
}


TEST_CASE("measured: a powder bed conducts as Zehner and Schlünder's stagnant bed (Stage 53)") {
	// Kandula (NASA, "On the effective thermal conductivity of porous packed beds with uniform spherical particles"),
	// eqs. 9a-c and 10: k_e / k_f = 1 - sqrt(1 - eps) + 2 sqrt(1 - eps) / (1 - lambda B) [(1 - lambda) B / (1 - lambda B)^2
	// ln(1 / (lambda B)) - (B + 1) / 2 - (B - 1) / (1 - lambda B)], lambda = k_f / k_s, B = C ((1 - eps) / eps)^(10/9),
	// C = 1.25 spheres, 1.40 broken grains. At its own form for a few beds; a grain no better than its fluid, the fluid.
	for (const double eps : { 0.4, 0.5 }) {
		for (const double ratio : { 10.0, 100.0, 1000.0 }) {
			for (const double c : { 1.25, 1.40 }) {
				const double kf = 0.026, ks = kf * ratio, lambda = kf / ks, b = c * std::pow((1.0 - eps) / eps, 10.0 / 9.0), n = 1.0 - lambda * b, root = std::sqrt(1.0 - eps);
				const double expected = kf * (1.0 - root + 2.0 * root / n * ((1.0 - lambda) * b / (n * n) * std::log(1.0 / (lambda * b)) - 0.5 * (b + 1.0) - (b - 1.0) / n));
				CHECK(lab::walls::bed_conductivity(kf, ks, eps, c) / expected == doctest::Approx(1.0).epsilon(1e-12));
			}
		}
	}
	CHECK(lab::walls::bed_conductivity(0.026, 0.02, 0.5) == 0.026);
	// (Stage 554) as its pores fill (ice in its water), it rises without a jump from a heap's to the solid's own
	double was = lab::walls::bed_conductivity(0.56, 2.2, 0.5);
	for (int k = 1; k <= 5000; ++k) {
		const double now = lab::walls::bed_conductivity(0.56, 2.2, 0.5 * (1.0 - k / 5000.0));
		CHECK(now > was);
		CHECK(now < was + 0.01);
		was = now;
	}
	CHECK(was == 2.2);
	// a bed of malachite in air is several times air's, under its grains' own
	const double bed = lab::walls::bed_conductivity(0.026, 3.59, 0.5);
	MESSAGE("a malachite bed in air: " << bed << " W/m K");
	CHECK(bed > 0.1);
	CHECK(bed < 0.5);
}

TEST_CASE("walls: a powder on a flask's floor over a flame takes its heat through its bed: malachite decomposes in a minute or two (Stage 53)") {
	// a dry flask of 2 g of malachite on a full flame: the floor's glass heats, and the bed under it
	const char *const FLASK = R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "flask", "at": [12, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "conical_flask", "wall_g": 120,
			"contents": {"malachite": {"g": 2, "particles": 2000000}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})";
	auto l = open(FLASK);
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "flask"})");
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	ok(*l, R"({"do": "wait_until", "item": "flask", "species": "malachite", "below_g": 0.01, "timeout": 600})");
	const lab::ItemView v = item(*l, "flask");
	MESSAGE("decomposed; the floor " << v.wall_c.front() << " C, the powder " << v.celsius << " C, the brim " << v.wall_c.back() << " C");
	CHECK(v.wall_c.front() > v.wall_c.back());
}

// the demo's blue solution brought to the boil by its burner at 0.25 (Stage 111: at the demo's 0.2 its steam's buoyant
// exchange at the mouth holds it just under its boil): the flask's floor stands between its boiling point and its
// cavities' onset. A floor that went in and out of boiling there pulsed its heat, and the bubbles' haze
// flickered between two pictures from frame to frame (the user's report)
TEST_CASE("walls: a floor held near its boiling onset boils steadily, its bubbles' haze alike frame to frame (Stage 53)") {
	std::string why;
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/demo.json");
	std::ostringstream text;
	text << in.rdbuf();
	auto ui = lab::Ui::open(text.str(), why);
	REQUIRE(ui != nullptr);
	for (const char *c : { R"({"do": "heat", "burner": "burner", "vessel": "flask"})", R"({"do": "tip", "species": "malachite", "from": "jar", "to": "flask", "all": true})",
				 R"({"do": "attach", "item": "balloon", "to": "flask"})", R"({"do": "valve", "burner": "burner", "to": 1})",
				 R"({"do": "wait_until", "item": "flask", "species": "malachite", "below_g": 0.005, "timeout": 1800})", R"({"do": "detach", "item": "balloon"})",
				 R"({"do": "valve", "burner": "burner", "to": 0})", R"({"do": "wait_until", "item": "flask", "below_c": 30, "timeout": 1800})",
				 R"({"do": "pour", "from": "acid", "to": "flask", "ml": 50})", R"({"do": "stir", "vessel": "flask", "on": true})", R"({"do": "valve", "burner": "burner", "to": 0.25})",
				 R"({"do": "wait_until", "item": "flask", "species": "copper_oxide", "below_g": 0.001, "timeout": 3600})", R"({"do": "stir", "vessel": "flask", "on": false})" }) {
		REQUIRE_MESSAGE(ui->lab().command(c, why), c << ": " << why);
	}
	REQUIRE(item(ui->lab(), "flask").boiling);
	double least = 1e300, most = 0.0, floor_least = 1e300, floor_most = -1e300;
	for (int k = 0; k < 30; ++k) {
		ui->frame(1.0 / 60.0);
		const lab::OpticsScene &scene = ui->optics();
		const int body = lab::optics_body(scene, "flask");
		REQUIRE(body >= 0);
		const float haze = scene.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + body * lab::optics_layout::BODY_VECS + 6) * 4]; // the bubbles' extinction at the floor
		least = std::min(least, static_cast<double>(haze));
		most = std::max(most, static_cast<double>(haze));
		const double floor_c = item(ui->lab(), "flask").wall_c.front();
		floor_least = std::min(floor_least, floor_c);
		floor_most = std::max(floor_most, floor_c);
	}
	REQUIRE(least > 0.0);
	CHECK(most / least < 1.02); // (it went 0.03 to 0.35 and back every few frames)
	CHECK(floor_most - floor_least < 0.02);
	MESSAGE("the haze " << least << " to " << most << "; the floor " << floor_least << " to " << floor_most << " C");
	// its floor's nucleating is state: saved and loaded, it goes on exactly
	auto copy = lab::Lab::load(ui->lab().save(), why);
	REQUIRE_MESSAGE(copy != nullptr, why);
	CHECK(copy->digest() == ui->lab().digest());
	REQUIRE(ui->lab().advance(60, why));
	REQUIRE(copy->advance(60, why));
	CHECK(copy->digest() == ui->lab().digest());
}

TEST_CASE("measured: a ring's loss to the room is its outside's convection and its radiation (Stage 53)") {
	// Lienhard and Lienhard, A Heat Transfer Textbook, 6th ed. (v6.00, 2024): a disc facing down, warmer than the air
	// (stable), Nu_D = 0.82 Ra_D^(1/5) Pr^0.034 (Kadambi and Drake, eq. 8.39); colder (unstable) over L* = A/P,
	// Nu = 0.560 Ra^(1/4) / [1 + (0.492/Pr)^(9/16)]^(4/9) (8.37a), 1.4 / ln(1 + 1.4 / Nu) (8.37b, at every Nu: Stage 73), 0.14 Ra^(1/3)
	// (1 + 0.0107 Pr) / (1 + 0.01 Pr) from Ra = 1e7 (8.35). Table 10.1: glass, smooth, 0.94 at 40 C; Pyrex 0.94 to
	// 0.74 over 260 to 540 C. Radiation of a small body in a large room, e sigma (Tw^2 + Tr^2)(Tw + Tr) (eqs. 1.34, 2.28)
	const auto rayleigh = [](double length, double wall_k, double air_k) {
		const double film = 0.5 * (wall_k + air_k);
		const lab::walls::Air a = lab::walls::air_at(film);
		return 9.80665 / film * std::fabs(wall_k - air_k) * length * length * length / (a.nu * a.alpha);
	};
	{ // a 7 cm base at 80 C over air at 20 C: stable
		const double d = 0.07, film = 0.5 * (353.15 + 293.15);
		const lab::walls::Air a = lab::walls::air_at(film);
		const double nu = 0.82 * std::pow(rayleigh(d, 353.15, 293.15), 0.2) * std::pow(a.pr, 0.034);
		CHECK(lab::walls::under_disc(d, 353.15, 293.15) / (nu * a.k / d) == doctest::Approx(1.0).epsilon(1e-12));
	}
	{ // the same base 10 K under the air: unstable, a thick layer (8.37b)
		const double d = 0.07, l = d / 4.0;
		const lab::walls::Air a = lab::walls::air_at(0.5 * (283.15 + 293.15));
		const double ra = rayleigh(l, 283.15, 293.15);
		REQUIRE(ra < 1e7);
		const double nu = 0.560 * std::pow(ra, 0.25) / std::pow(1.0 + std::pow(0.492 / a.pr, 9.0 / 16.0), 4.0 / 9.0);
		REQUIRE(nu < 10.0);
		CHECK(lab::walls::under_disc(d, 283.15, 293.15) / (1.4 / std::log(1.0 + 1.4 / nu) * a.k / l) == doctest::Approx(1.0).epsilon(1e-12));
	}
	{ // a 2 m plate 60 K under the air: unstable, turbulent (8.35)
		const double d = 2.0, l = d / 4.0;
		const lab::walls::Air a = lab::walls::air_at(0.5 * (233.15 + 293.15));
		const double ra = rayleigh(l, 233.15, 293.15);
		REQUIRE(ra >= 1e7);
		CHECK(lab::walls::under_disc(d, 233.15, 293.15) / (0.14 * std::cbrt(ra) * (1.0 + 0.0107 * a.pr) / (1.0 + 0.01 * a.pr) * a.k / l) == doctest::Approx(1.0).epsilon(1e-12));
	}
	CHECK(lab::walls::emittance("glass", 313.15) == 0.94);
	CHECK(lab::walls::emittance("glass", 293.15) == 0.94);
	CHECK(lab::walls::emittance("glass", 673.15) == doctest::Approx(0.84)); // 400 C: half way along Pyrex's line
	CHECK(lab::walls::emittance("glass", 1200.0) == 0.74);
	CHECK(lab::walls::emittance("latex", 300.0) == 0.0); // (none sourced: its bench's loss)
	const double sigma = 5.670374419e-8;
	CHECK(lab::walls::radiation(0.94, 300.0, 300.0) / (0.94 * 4.0 * sigma * 300.0 * 300.0 * 300.0) == doctest::Approx(1.0).epsilon(1e-12)); // (2.31)
	CHECK(lab::walls::radiation(0.94, 400.0, 300.0) * 100.0 / (0.94 * sigma * (std::pow(400.0, 4) - std::pow(300.0, 4))) == doctest::Approx(1.0).epsilon(1e-12)); // (1.34)
}

TEST_CASE("walls: a ring's glass is as thick as the vessel's wall, its floor as its floor (Stage 53)") {
	std::string why;
	const auto beaker = lab::glass::make("beaker", 250.0, why);
	REQUIRE_MESSAGE(beaker.has_value(), why);
	const std::vector<lab::walls::Ring> rings = lab::walls::rings_of(*beaker);
	CHECK(rings.front().thickness_cm == doctest::Approx(beaker->floor));
	CHECK(rings.front().base_cm2 > 0.0);
	CHECK(rings.front().base_cm2 < rings.front().outside_cm2);
	for (size_t k = 1; k < rings.size(); ++k) {
		CHECK(rings[k].base_cm2 == 0.0);
		CHECK(rings[k].thickness_cm > 0.05);
		CHECK(rings[k].thickness_cm < 0.5);
	}
}

// two conical flasks heated alike, empty, on two burners; a beaker of water at the room's 20 C
const char *const HOT_FLASKS = R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "flask", "at": [6, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "conical_flask", "wall_g": 100},
	{"id": "control", "at": [14, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "conical_flask", "wall_g": 100},
	{"id": "beaker", "at": [20, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "contents": {"water": {"g": 60}}},
	{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25},
	{"id": "burner2", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})";

TEST_CASE("walls: water poured into a hot flask cools the ring it wets first, and the ring over it through the glass, faster than a flask left alone (Stage 53)") {
	auto l = open(HOT_FLASKS);
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "flask"})");
	ok(*l, R"({"do": "heat", "burner": "burner2", "vessel": "control"})");
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 0.3})");
	ok(*l, R"({"do": "valve", "burner": "burner2", "to": 0.3})");
	std::string why;
	REQUIRE(l->advance(60 * 300, why));
	ok(*l, R"({"do": "unheat", "burner": "burner"})");
	ok(*l, R"({"do": "unheat", "burner": "burner2"})");
	const std::vector<double> hot = item(*l, "flask").wall_c;
	REQUIRE(hot == item(*l, "control").wall_c);
	REQUIRE(hot.size() == 3);
	CHECK(hot[1] > 60.0); // (the glass well over the water's 20 C)
	ok(*l, R"({"do": "pour", "from": "beaker", "to": "flask", "all": true})");
	REQUIRE(l->advance(60 * 5, why));
	// the water stands about 1.7 cm deep: its wet wall under it, its dry wall over it (Stage 591: the glass over the
	// surface read up the profile, a centimetre over it and as high as the flask's fourth centimetre from its brim)
	const lab::ItemView poured = item(*l, "flask"), alone = item(*l, "control");
	REQUIRE(poured.wall_profile.size() == alone.wall_profile.size());
	REQUIRE(poured.wall_profile.size() > 2);
	std::ostringstream o;
	for (size_t k = 0; k < poured.wall_profile.size(); ++k) {
		o << poured.wall_profile[k].first << " cm: " << poured.wall_profile[k].second << " C (alone " << alone.wall_profile[k].second << ")\n";
	}
	MESSAGE("its wet wall " << poured.wall_c[1] << " C (alone " << alone.wall_c[1] << "), split at " << poured.wall_split_cm << " cm\n" << o.str());
	const auto at = [&](const lab::ItemView &v, double cm) {
		size_t k = 1;
		while (k + 1 < v.wall_profile.size() && v.wall_profile[k].first < cm) {
			++k;
		}
		return v.wall_profile[k].second;
	};
	const double brim = poured.wall_profile.back().first, split = poured.wall_split_cm;
	const auto cooled = [&](double cm) { return at(alone, cm) - at(poured, cm); };
	// what the water took from the glass, against the flask left alone: most from what it wets; from the glass just over
	// it, its heat drawn down the glass, far more than from glass high on the wall
	const double wets = alone.wall_c[1] - poured.wall_c[1], over = cooled(split + 0.2), higher = cooled(split + 1.0), far = cooled(brim - 4.0);
	MESSAGE("cooled: its wet wall " << wets << " K, just over it " << over << ", a centimetre over " << higher << ", high on the wall " << far);
	CHECK(wets > 100.0);
	CHECK(over > 10.0 * far);
	CHECK(higher > far);
	CHECK(wets > over);
	CHECK(over > higher);
}

TEST_CASE("walls: a liquid's layer is driven by its density's span across it, Boussinesq's where its density is monotonic, never nought across water's densest (Stage 411)") {
	// (GAME_SPEC §6, Stage 411) |beta(film)| dT where both ends expand alike: the same bits as before
	for (const auto &[wall, fluid] : std::vector<std::pair<double, double>>{ { 333.15, 293.15 }, { 293.15, 343.15 }, { 274.0, 273.5 }, { 300.0, 300.0 } }) {
		const double film = chem::solvent_at(chem::builtin_species(), 0.5 * (wall + fluid)).beta;
		CHECK(lab::walls::layer_drive(wall, fluid, film) == std::fabs(film) * std::fabs(wall - fluid));
		CHECK(lab::walls::densest_span(wall, fluid) == 0.0);
		// and the wall's convection is the one before Stage 411, bit for bit (its Rayleigh number taken in the same order)
		const chem::SolventPoint w = chem::solvent_at(chem::builtin_species(), 0.5 * (wall + fluid));
		const double h = 0.05, ra = 9.80665 * std::fabs(w.beta) * std::fabs(wall - fluid) * h * h * h / (w.nu * w.alpha);
		CHECK(lab::walls::into_water(h, wall, fluid) == lab::walls::nusselt(ra, w.pr) * w.k / h);
	}
	// across water's densest (its expansion turns between 2 and 7 C in its rows): never nought while its ends differ,
	// and continuous: a wall swept from 0.5 to 14 C over water at 0 C in 1e-4 K moves it by a bounded slope, no cusp
	const double turns = lab::walls::expansion_turns_k(chem::builtin_species());
	CHECK(turns > 275.0);
	CHECK(turns < 285.0);
	double was = -1.0, least = 1.0, steepest = 0.0;
	for (double c = 0.5; c < 14.0; c += 1e-4) {
		const double wall = 273.15 + c, fluid = 273.15;
		const double drive = lab::walls::layer_drive(wall, fluid, chem::solvent_at(chem::builtin_species(), 0.5 * (wall + fluid)).beta);
		least = std::min(least, drive / (wall - fluid));
		if (was >= 0.0) {
			steepest = std::max(steepest, std::fabs(drive - was) / 1e-4);
		}
		was = drive;
	}
	MESSAGE("the least drive per kelvin " << least << ", the steepest slope " << steepest << " per K");
	CHECK(least > 1e-6); // (the film's beta nought at a wall of about 8.5 C: Boussinesq's alone gives nought there)
	CHECK(steepest < 1e-3);
	// so a wall's heat into ice water has no dip to the conduction limit where its film's beta is nought
	const double at_cusp = lab::walls::into_water(0.05, 273.15 + 8.488, 273.15), warmer = lab::walls::into_water(0.05, 273.15 + 14.0, 273.15);
	MESSAGE("into ice water over 5 cm: a wall of 8.488 C " << at_cusp << " W/m2 K, of 14 C " << warmer);
	CHECK(at_cusp > 0.3 * warmer);
}

TEST_CASE("walls: a warm tube cooling in ice water goes on alike in a room a billionth of a kelvin warmer: no ring held on its layer's cusp (Stage 411)") {
	// (Stage 404's Open, docs/TDD_411_DENSEST_WATER.md) a ring between warm water and ice water settled where its film's
	// expansion was nought, its convection there at the conduction limit with an infinite slope: its heat flickered step to
	// step and a billionth of a kelvin grew to tenths
	const auto bench = [](double room) {
		std::ostringstream s;
		s.precision(17);
		s << R"({"format": "chem-bench/2", "room": {"celsius": )" << room << R"(, "air_mol": 1000}, "items": [
			{"id": "bath", "at": [12, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "celsius": 0,
			 "contents": {"ice": {"g": 80, "particles": 1200}, "water": {"g": 100}}},
			{"id": "tube", "at": [4, 7], "kind": "vessel", "volume_ml": 18, "wall": "glass", "glassware": "test_tube", "wall_g": 25, "celsius": 60,
			 "contents": {"water": {"g": 3}}}]})";
		return s.str();
	};
	std::string why;
	auto a = lab::Lab::open(bench(20.0), why), b = lab::Lab::open(bench(20.0 + 1e-9), why);
	REQUIRE(a != nullptr);
	REQUIRE(b != nullptr);
	for (lab::Lab *l : { a.get(), b.get() }) {
		REQUIRE_MESSAGE(l->command(R"({"do": "stand", "item": "tube", "in": "bath"})", why), why);
	}
	double most = 0.0;
	for (int s = 0; s < 300; ++s) {
		for (lab::Lab *l : { a.get(), b.get() }) {
			REQUIRE_MESSAGE(l->command(R"({"do": "wait", "seconds": 1})", why), why);
		}
		const auto rings = [](lab::Lab &l) {
			for (const lab::ItemView &v : l.view().items) {
				if (v.id == "tube") {
					return v.wall_c;
				}
			}
			return std::vector<double>{};
		};
		const std::vector<double> ra = rings(*a), rb = rings(*b);
		REQUIRE(ra.size() == rb.size());
		for (size_t k = 0; k < ra.size(); ++k) {
			most = std::max(most, std::fabs(ra[k] - rb[k]));
		}
	}
	MESSAGE("the most any ring of the tube parted in 300 s: " << most << " K");
	CHECK(most < 1e-6);
}

TEST_CASE("walls: a warm tube cooling in ice water: its floor and walls cool smoothly, never a step's change past its neighbours' (Stage 663)") {
	// (docs/TDD_663_WALL_JUNCTIONS.md) Stage 591's junction between the floor and the wet wall was the steady profile's
	// heat over its means' difference, and the glass's plain link where the two disagreed: as the floor came within a
	// tenth of a kelvin of the wet wall's steady mean the conductance climbed, then fell to a tenth of it, and the floor
	// went 12.35, 13.22, 11.84, 12.38, 10.61 C from second to second
	const std::string bench = R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "bath", "at": [12, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "celsius": 0,
		 "contents": {"ice": {"g": 80, "particles": 1200}, "water": {"g": 100}}},
		{"id": "tube", "at": [4, 7], "kind": "vessel", "volume_ml": 18, "wall": "glass", "glassware": "test_tube", "wall_g": 25, "celsius": 60,
		 "contents": {"water": {"g": 3}}}]})";
	std::string why;
	auto lab = lab::Lab::open(bench, why);
	REQUIRE(lab != nullptr);
	REQUIRE_MESSAGE(lab->command(R"({"do": "stand", "item": "tube", "in": "bath"})", why), why);
	std::vector<std::vector<double>> at;
	for (int s = 0; s < 300; ++s) {
		REQUIRE_MESSAGE(lab->command(R"({"do": "wait", "seconds": 1})", why), why);
		for (const lab::ItemView &v : lab->view().items) {
			if (v.id == "tube") {
				at.push_back(v.wall_c);
			}
		}
	}
	REQUIRE(at.size() == 300);
	// each cell's change from second to second against the change before it (its second difference): past the first
	// 20 s (the glass meeting the ice water, its cells falling kelvins a second on a time of a few seconds, bending as
	// steeply as they fall) under 0.05 K, a hundredth of what 591's junction bent the floor by
	double most = 0.0;
	size_t cell = 0, when = 0;
	for (size_t k = 0; k < at[0].size(); ++k) {
		for (size_t s = 20; s < at.size(); ++s) {
			const double bend = std::fabs(at[s][k] - 2.0 * at[s - 1][k] + at[s - 2][k]);
			if (bend > most) {
				most = bend;
				cell = k;
				when = s;
			}
		}
	}
	MESSAGE("the most a cell's change from second to second bent: " << most << " K, cell " << cell << " at " << when << " s");
	CHECK(most < 0.05);
}

TEST_CASE("walls: a shape's rings are cut once and kept, the same as cut again, for every shape (Stage 570)") {
	// what draws a vessel every frame reads its rings kept (its coat, its deposit): cutting them was half a boiling
	// mixture's frame on the processor (TDD_570)
	for (const auto &[kind, ml] : { std::pair{ "beaker", 250.0 }, std::pair{ "test_tube", 18.0 } }) {
		const lab::glass::Vessel *g = lab::glass::find(kind, ml);
		REQUIRE(g != nullptr);
		const std::vector<lab::walls::Ring> cut = lab::walls::rings_of(*g);
		const std::vector<lab::walls::Ring> &kept = lab::walls::rings_kept(*g);
		CHECK(&kept == &lab::walls::rings_kept(*g));
		REQUIRE(kept.size() == cut.size());
		for (size_t k = 0; k < cut.size(); ++k) {
			CHECK(kept[k].from == cut[k].from);
			CHECK(kept[k].to == cut[k].to);
			CHECK(kept[k].glass_cm3 == cut[k].glass_cm3);
			CHECK(kept[k].inside_cm2 == cut[k].inside_cm2);
			CHECK(kept[k].outside_cm2 == cut[k].outside_cm2);
			CHECK(kept[k].radius == cut[k].radius);
		}
	}
}

TEST_CASE("measured: a metal's grains, magnesium oxide's and graphite's conduct at Lienhard's Tables A.1 and A.2 (Stage 589)") {
	// Lienhard and Lienhard, A Heat Transfer Textbook, 6th ed. v6.00 (2024), Appendix A: Table A.1, metallic solids, k at
	// 20 C (aluminium and copper pure, silver 99.99+ %); Table A.2, nonmetallic solids at 27 C: magnesium oxide
	// polycrystalline (98 % dense), AGOT graphite 138 across its extrusion axis and 220 along it, a grain of random
	// orientation their mean over its three axes
	const chem::SpeciesTable &t = *lab::builtin_tables().species;
	struct Row {
		const char *id;
		double k;
	};
	for (const Row r : { Row{ "aluminium", 237.0 }, Row{ "copper", 398.0 }, Row{ "iron", 80.0 }, Row{ "lead", 35.0 }, Row{ "magnesium", 156.0 }, Row{ "silver", 427.0 },
		     Row{ "zinc", 121.0 }, Row{ "magnesium_oxide", 48.0 }, Row{ "graphite", 165.3 } }) {
		INFO(std::string(r.id));
		const chem::SpeciesId id = t.find(r.id);
		REQUIRE(id.index >= 0);
		CHECK(t.species(id).conductivity == doctest::Approx(r.k).epsilon(0.002));
	}
	// a bed of aluminium shot in air at 700 K: its grains' conduction many times air's, under the grains' own
	const double air = lab::walls::air_at(700.0).k, bed = lab::walls::bed_conductivity(air, 237.0, 0.4);
	MESSAGE("a bed of aluminium shot in air at 700 K: " << bed << " W/m K (air's " << air << ")");
	CHECK(bed > 5.0 * air);
}

TEST_CASE("walls: what a vessel's surface sees of a band of its wall is the view between coaxial discs, Lienhard's and Incropera's (Stage 589)") {
	// two equal discs a radius apart: R = 1, S = 3, F = (3 - sqrt 5) / 2; a disc to one twice its radius a radius over it:
	// S = 6, F = (6 - sqrt 20) / 2
	CHECK(lab::walls::disc_view(1.0, 1.0, 1.0) == doctest::Approx((3.0 - std::sqrt(5.0)) / 2.0).epsilon(1e-12));
	CHECK(lab::walls::disc_view(1.0, 2.0, 1.0) == doctest::Approx((6.0 - std::sqrt(20.0)) / 2.0).epsilon(1e-12));
	// touching: all of it, or what the smaller covers; far: as a small disc's solid angle, (r2 / gap)^2
	CHECK(lab::walls::disc_view(1.0, 1.0, 0.0) == 1.0);
	CHECK(lab::walls::disc_view(2.0, 1.0, 0.0) == 0.25);
	CHECK(lab::walls::disc_view(1.0, 0.01, 100.0) == doctest::Approx(1e-8).epsilon(1e-3));
	// a cylinder's floor sees its side and its mouth, all of it: the bands' views and the mouth's come to one
	double sum = 0.0;
	for (int k = 0; k < 10; ++k) {
		sum += lab::walls::disc_view(1.0, 1.0, 0.3 * k) - lab::walls::disc_view(1.0, 1.0, 0.3 * (k + 1));
	}
	CHECK(sum + lab::walls::disc_view(1.0, 1.0, 3.0) == doctest::Approx(1.0).epsilon(1e-12));
}

TEST_CASE("measured: water radiates by its long-wave index as Lienhard's Table 10.1 gives it, 0.96; a metal's as its n + ik, low (Stage 589)") {
	// what a vessel's walls and its contents exchange is each one's emittance (lab_vessels.cpp, Inside): a liquid's from
	// its long-wave n + ik where measured (water's, Hale and Querry's), what Fresnel says it does not reflect over the
	// band; Lienhard and Lienhard (2024) Table 10.1: water, at least 0.1 mm thick, 40 C, 0.96; ice 0 C 0.97 to 0.98;
	// metals low "unless they are oxidized" (aluminium polished 0.04 to 0.06, lead polished 0.05 to 0.08)
	const chem::SpeciesTable &t = *lab::builtin_tables().species;
	const chem::SpeciesId water = t.find("water");
	const chem::optics::LwirSpectrum *n = t.media().lwir_n(water), *k = t.media().lwir_k(water);
	REQUIRE(n != nullptr);
	REQUIRE(k != nullptr);
	double e = 0.0;
	for (size_t i = 0; i < n->size(); ++i) {
		e += lab::walls::hemispherical_emittance((*n)[i], (*k)[i]);
	}
	e /= static_cast<double>(n->size());
	MESSAGE("water's emittance over 8 to 14 um: " << e);
	CHECK(e == doctest::Approx(0.96).epsilon(0.03)); // (0.94: the band's, over the hemisphere; at normal incidence 0.985)
	CHECK(t.media().lwir_emissivity("ice").value_or(0.0) == doctest::Approx(0.975).epsilon(0.01));
	CHECK(t.media().lwir_emissivity("aluminium").value_or(1.0) < 0.06);
	CHECK(t.media().lwir_emissivity("lead").value_or(1.0) < 0.08);
	// at its own form: a clear face of n 1.5 at normal incidence reflects 4 %, over a hemisphere some 9 % (0.908); none
	// for an index of one; a metal's face of n + ik = 1 + 10i hardly emits
	CHECK(lab::walls::hemispherical_emittance(1.0, 0.0) == doctest::Approx(1.0).epsilon(1e-9));
	CHECK(lab::walls::hemispherical_emittance(1.5, 0.0) == doctest::Approx(0.908).epsilon(0.003));
	CHECK(lab::walls::hemispherical_emittance(1.0, 10.0) < 0.05);
}

TEST_CASE("walls: a solid with no conductivity measured is its class's middle, the metals' or the rest's; each class's hold-out (Stage 589)") {
	// (docs/DATA_SOURCES.md "What lies in a vessel"): each measured row kept from the rest, the middle of those left held
	// against it, the typical error a factor of it (the bed's law is slow in it: a grain a hundred times its gas's
	// conducts some three times as well as one ten times it)
	const chem::SpeciesTable &t = *lab::builtin_tables().species;
	std::vector<double> metals, others;
	for (size_t i = 0; i < t.all_species().size(); ++i) {
		const chem::SpeciesDef &def = t.all_species()[i];
		if (def.wall || def.phase != chem::Phase::Solid || !(def.conductivity > 0.0)) {
			continue;
		}
		(t.media().metal(chem::SpeciesId{ static_cast<int32_t>(i) }) ? metals : others).push_back(def.conductivity);
	}
	// what the optics count a metal: the seven, mercury and the molten three, solid mercury; nothing else
	int counted = 0;
	for (size_t i = 0; i < t.all_species().size(); ++i) {
		counted += t.media().metal(chem::SpeciesId{ static_cast<int32_t>(i) }) ? 1 : 0;
	}
	CHECK(counted == 12);
	CHECK(metals.size() == 7);
	CHECK(others.size() == 8);
	const auto middle = [](std::vector<double> v) {
		std::sort(v.begin(), v.end());
		const size_t h = v.size() / 2;
		return v.size() % 2 == 1 ? v[h] : 0.5 * (v[h - 1] + v[h]);
	};
	const auto typical = [&](const std::vector<double> &rows) {
		std::vector<double> factors;
		for (size_t i = 0; i < rows.size(); ++i) {
			std::vector<double> rest = rows;
			rest.erase(rest.begin() + static_cast<std::ptrdiff_t>(i));
			const double m = middle(rest);
			factors.push_back(std::max(m / rows[i], rows[i] / m));
		}
		return middle(factors);
	};
	MESSAGE("metals' middle " << middle(metals) << " W/m K, typical factor off held out " << typical(metals) << "; the rest's " << middle(others) << ", " << typical(others));
	CHECK(middle(metals) == 156.0);
	CHECK(middle(others) == doctest::Approx(2.915).epsilon(1e-3));
	CHECK(typical(metals) == doctest::Approx(2.46).epsilon(0.01));
	CHECK(typical(others) == doctest::Approx(2.72).epsilon(0.01));
}

TEST_CASE("walls: a capped syringe stood in ice water: its barrel cold to the bath's level and warm over the beaker's brim, its air under 1 C in a minute and a half (Stage 591)") {
	// (Charles's bench: the profile had the bath and the room as one outside over the whole barrel, its air settling at
	// 1.03 C; then its air in a dry cell reaching the warm top, at 7 C)
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/charles.json");
	std::stringstream bench;
	bench << in.rdbuf();
	auto l = open(bench.str());
	ok(*l, R"({"do": "stand", "item": "s", "in": "cold"})");
	ok(*l, R"({"do": "wait", "seconds": 90})");
	const auto view = l->view();
	const auto s = std::find_if(view.items.begin(), view.items.end(), [](const lab::ItemView &v) { return v.id == "s"; });
	REQUIRE(s != view.items.end());
	CHECK(s->celsius < 1.0);
	REQUIRE(s->wall_profile.size() > 4);
	CHECK(s->wall_profile[1].second < 1.0); // (its foot's glass, in the bath)
	CHECK(s->wall_profile.back().second > 15.0); // (its top, in the room's air)
}

TEST_CASE("walls: Charles's syringe from ice water to hot water: the hot bath's dew on its outside stays there, its air holds what it held, and its line meets nothing near -272 C (Stage 591)") {
	// (each knot's dew kept by side, the inbox for the user, question 76: a knot of outside dew the plunger passed was taken
	// by the air inside, 2.5 % steam at 70 C, and the line met nothing at -253 C)
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/charles.json");
	std::stringstream bench;
	bench << in.rdbuf();
	auto l = open(bench.str());
	const auto syringe = [&]() {
		const auto view = l->view();
		const auto s = std::find_if(view.items.begin(), view.items.end(), [](const lab::ItemView &v) { return v.id == "s"; });
		REQUIRE(s != view.items.end());
		return *s;
	};
	ok(*l, R"({"do": "stand", "item": "s", "in": "cold"})");
	int waited = 0;
	for (; syringe().celsius >= 1.0 && waited < 600; ++waited) {
		ok(*l, R"({"do": "wait", "seconds": 1})");
	}
	const lab::ItemView cold = syringe();
	REQUIRE(cold.celsius < 1.0);
	ok(*l, R"({"do": "stand", "item": "s", "in": "hot"})");
	for (; syringe().celsius <= 70.0 && waited < 1200; ++waited) {
		ok(*l, R"({"do": "wait", "seconds": 1})");
	}
	const lab::ItemView hot = syringe();
	REQUIRE(hot.celsius > 70.0);
	const double zero = cold.celsius - cold.plunger_ml * (hot.celsius - cold.celsius) / (hot.plunger_ml - cold.plunger_ml);
	MESSAGE("absolute zero by the two readings " << zero << " C");
	CHECK(zero == doctest::Approx(-272.0).epsilon(0.01));
	double outside = 0.0, inside_steam = 0.0;
	for (const auto &d : hot.deposits) {
		outside += d.outside ? d.mol : 0.0;
	}
	for (const auto &c : hot.contents) {
		inside_steam += c.species == "steam" ? c.mol : 0.0;
	}
	CHECK(outside > 1e-3); // (the hot bath's steam on the barrel over its water)
	CHECK(inside_steam < 1.5e-5); // (its air's own water: 1.3e-5 mol, as main's rings hold it)
	CHECK(lab::check_WP2(hot).empty());
}

// (Stage 680) what a kept vessel's radii are kept as, against a copy of it, which nothing is kept for
TEST_CASE("glass: a kept vessel's radii, inside and out, are those its shape gives worked out afresh, bit for bit, asked in any order (Stage 680)") {
	for (const auto &[kind, ml] : { std::pair{ "beaker", 250.0 }, std::pair{ "conical_flask", 250.0 }, std::pair{ "round_flask", 250.0 }, std::pair{ "test_tube", 18.0 } }) {
		const lab::glass::Vessel *g = lab::glass::find(kind, ml);
		CAPTURE(kind);
		REQUIRE(g != nullptr);
		const lab::glass::Vessel afresh = *g;
		REQUIRE(lab::glass::kept(g));
		REQUIRE_FALSE(lab::glass::kept(&afresh));
		int apart = 0, asked = 0;
		for (int turn = 0; turn < 2; ++turn) {
			for (int i = -3; i <= 6003; ++i) {
				const double y = g->height * ((i * 2477) % 6001) / 6000.0;
				apart += g->radius_inside(y) != afresh.radius_inside(y) || g->radius_outside(y) != afresh.radius_outside(y) ? 1 : 0;
				++asked;
			}
		}
		CHECK(asked > 10000);
		CHECK(apart == 0);
	}
}

// (known wrong since Stage 946, the user's word on inbox request 620: its flame climbs its side, and on a full flame its
// dry wall at its brim stands over its water's temperature (some 213 C over 76 C after two minutes); Stage 53 said it
// stands under it. Its claim changed only by a measured source for dry glass over a Bunsen's flame, none found yet)
TEST_CASE("walls: a beaker of water on a full flame: its dry wall at its brim cooler than its water (Stage 53)" * doctest::should_fail()) {
	auto l = open(BEAKER);
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "beaker"})");
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	std::string why;
	REQUIRE_MESSAGE(l->advance(60 * 120, why), why);
	const lab::ItemView v = item(*l, "beaker");
	REQUIRE(!v.wall_profile.empty());
	const double top = v.wall_profile.back().second;
	MESSAGE("two minutes on a full flame: the water " << v.celsius << " C, the brim " << top << " C");
	CHECK(top < v.celsius);
}
