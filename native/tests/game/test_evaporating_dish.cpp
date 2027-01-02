// The porcelain evaporating dish (GAME_SPEC §6 "Glass that cracks", §13; Stage 1856, docs/TDD_1856_EVAPORATING_DISH.md): its
// maker's size, and the hottest wall water wets.
#include "chem/species.hpp"
#include "lab/bubbles.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/shock.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <string>

namespace {

// a dry dish at `hot_c` beside a beaker of water at 20 C
std::string hot_dish(double hot_c, const char *wall = "porcelain") {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "hot", "at": [8, 7], "kind": "vessel", "volume_ml": 93, "glassware": "evaporating_dish", "wall_g": 54, "wall": ")" +
		std::string(wall) + R"(", "celsius": )" + std::to_string(hot_c) + R"(},
		{"id": "water", "at": [16, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80,
			"contents": {"water": {"g": 60}}}]})";
}

// seconds from the pour of 20 mL of cold water to the dish's crack, looked for each half second over 40 s; -1: none.
// (A second first: a wall's contact is an arrival against its last read.)
double cracks_after(double hot_c) {
	std::string why;
	const std::unique_ptr<lab::Lab> l = lab::Lab::open(hot_dish(hot_c), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->advance(60, why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "pour", "from": "water", "to": "hot", "ml": 20})", why), why);
	for (int half = 1; half <= 80; ++half) {
		REQUIRE_MESSAGE(l->advance(30, why), why);
		for (const lab::Notice &n : l->view().notices) {
			if (n.item == "hot" && n.says.find("cracked") != std::string::npos) {
				return 0.5 * half;
			}
		}
	}
	return -1.0;
}

} // namespace

TEST_CASE("an evaporating dish takes cold water at 250 C and cracks at 350 C; too hot to wet, it cracks only once it has cooled to where water wets it (Stage 1856)") {
	CHECK(cracks_after(250.0) < 0.0);
	const double warm = cracks_after(350.0), hot = cracks_after(500.0), hotter = cracks_after(650.0);
	MESSAGE("350 C: " << warm << " s; 500 C: " << hot << " s; 650 C: " << hotter << " s");
	CHECK(warm > 0.0);
	CHECK(warm <= 0.5);
	CHECK(hot > 2.0);
	CHECK(hotter > hot);
}

TEST_CASE("an evaporating dish's porcelain is drawn white: its wall gives light back, glass's none (Stage 1856)") {
	namespace L = lab::optics_layout;
	for (const bool porcelain : { true, false }) {
		std::string why;
		const std::unique_ptr<lab::Ui> ui = lab::Ui::open(hot_dish(20.0, porcelain ? "porcelain" : "glass"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->frame(0.0);
		const lab::OpticsScene &scene = ui->optics();
		REQUIRE(lab::check_O1(scene) == "");
		const int body = lab::optics_body(scene, "hot");
		REQUIRE(body >= 0);
		const int set = static_cast<int>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::SET) * 4]);
		const float white = scene.rows[static_cast<size_t>((set * L::ROWS_PER_SET + L::TEMPS_ROW) * L::ROW + L::WALL_WHITE_AT)];
		CHECK(white == doctest::Approx(porcelain ? 0.90 : 0.0).epsilon(1e-4));
		// and as drawn, low in the dish beside its middle: brighter than the wall behind it where it is porcelain (lit as the
		// dim room in front that glass mirrors, it was a dark grey), the pass's own pixel the reference's
		const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS) * 4];
		const int x = static_cast<int>(rect[0] + 0.56f * rect[2]), y = static_cast<int>(rect[1] + 0.6f * rect[3]);
		double dish[3], behind[3];
		lab::optics_truth(scene, x, y, dish);
		lab::optics_truth(scene, x, static_cast<int>(rect[1] - 0.5f * rect[3]), behind);
		MESSAGE((porcelain ? "porcelain " : "glass ") << dish[1] << ", the wall behind " << behind[1]);
		CHECK((dish[1] > behind[1]) == porcelain);
		CHECK(lab::check_O2(scene, x, y) == "");
	}
}

TEST_CASE("measured: the evaporating dish is Marienfeld's 6830408, 86 mm across and 33 mm high, 93 mL (Stage 1856)") {
	const lab::glass::Vessel *g = lab::glass::find("evaporating_dish", 93.0);
	REQUIRE(g != nullptr);
	CHECK(g->diameter == doctest::Approx(8.6).epsilon(1e-6)); // cm
	CHECK(g->height == doctest::Approx(3.3).epsilon(1e-6));
	MESSAGE("its inside to the brim: " << g->volume_below(g->height) << " mL");
	CHECK(g->volume_below(g->height) == doctest::Approx(93.0).epsilon(0.05));
}

TEST_CASE("measured: water's superheat limit is Skripov's as Lienhard fits it, 313 C, and no hotter wall is wetted than one that meets it there (Stage 1856)") {
	using namespace lab::shock;
	const chem::SpeciesTable &table = *lab::builtin_tables().species;
	// Lienhard 1986, after his eq. 16: T / Tc = A + (1 - A) (Tsat / Tc)^B, A 0.905 and B 8
	const double tc = 647.096, tsat = 373.124;
	CHECK(superheat_limit_k() == doctest::Approx(tc * (0.905 + 0.095 * std::pow(tsat / tc, 8.0))).epsilon(1e-4));
	const double water = water_effusivity(table, 293.15);
	for (const char *id : { "glass", "porcelain", "fused_silica" }) {
		CAPTURE(id);
		const double own = effusivity(props(*material(id), table)), k = wets_under_k(own, water, 293.15);
		MESSAGE(id << ": " << k - 273.15 << " C");
		// a wall just so hot and the water meet at the limit, by the law's own contact temperature
		CHECK(k - contact_share(own, water) * (k - 293.15) == doctest::Approx(superheat_limit_k()).epsilon(1e-9));
		CHECK(wets_under_k(own, water, 373.15) < k); // (water already warm is thrown off sooner)
	}
}

TEST_CASE("measured: water held off a wall too hot to wet takes a steam film's heat, the textbook's law and steam table, over its least flux (Stage 1856)") {
	using namespace lab::bubbles;
	// by hand at a 573.15 K film (Lienhard's Table A.6, eqs. 9.28 and 9.29), the wall at 500 C and the water at 100 C
	const double sat = 373.15, wall = 773.15, over = wall - sat;
	const double rho = 0.3840, mu = 20.29e-6, k = 0.04341, cp = 2013.0, pr = 0.941, g = 9.80665, excess = 958.0 - rho, sigma = 0.0589;
	const double h_fg = 2.257e6 + (0.968 - 0.163 / pr) * cp * over, length = 2.0 * 3.14159265 * std::sqrt(sigma / (g * excess));
	const double by_hand = 0.62 * std::pow(rho * excess * g * h_fg * k * k * k / (mu * over * length), 0.25);
	CHECK(film_boiling(wall, sat, 0.0) == doctest::Approx(by_hand).epsilon(0.01));
	// over the least flux a film stands at (Berenson's, the book's Example 9.8: 19.0 kW/m^2)
	CHECK(film_boiling(wall, sat, 0.0) * over > 19.0e3);
	// its radiation adds to it, and a wall no hotter than the water boils passes none
	CHECK(film_boiling(wall, sat, 0.8) > film_boiling(wall, sat, 0.0));
	CHECK(film_boiling(sat, sat, 0.8) == 0.0);
}
