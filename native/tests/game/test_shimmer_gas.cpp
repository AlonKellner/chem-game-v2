// A mouth's gas (GAME_SPEC §12.5, Stage 706): what an open vessel's mouth sends bends the light past it by its own index,
// rising as a plume if lighter than the room's air, over the rim and down the vessel's sides if heavier (lab/shimmer.hpp's
// mouth_of and of_wall). Drawn as a pixel is shown, never state.
#include "lab/cloud.hpp"
#include "lab/optics_scene.hpp"
#include "lab/plume.hpp"
#include "lab/shimmer.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"
#include "lab/walls.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace sh = lab::shimmer;

namespace {

constexpr double GAS_R = 8.314462618, ATM = 101325.0;

// a gas's n - 1 at a temperature and one atmosphere, from its molar refractivity
double index_at(const char *id, double kelvin) {
	return sh::molar_refractivity(id) * ATM / (GAS_R * kelvin);
}

// a beaker 7 cm tall, 3 cm across its half, at the room's temperature
sh::Wall beaker() {
	sh::Wall w;
	w.height_m = 0.07;
	w.half_width_m = 0.03;
	w.foot_m = 0.03;
	w.top_m = 0.03;
	w.wall_k = 293.15;
	return w;
}

// what a mouth sends: a gas swapped for as many moles of the room's air, `mol_s` of it a second, pure at the mouth
lab::cloud::Source sending(const char *id, double mol_s) {
	const chem::SpeciesTable &table = lab::table_of(nullptr);
	lab::cloud::Source s;
	s.mouth_m = 0.025;
	s.mouth_k = 293.15;
	s.room_k = 293.15;
	const double air_kg_mol = GAS_R / lab::plume::constants().r_air;
	const chem::SpeciesId gas = table.find(id), n2 = table.find("nitrogen");
	REQUIRE(table.has(gas));
	s.gases.push_back({ gas.index, mol_s, 1.0, 0.0 });
	s.gases.push_back({ n2.index, -mol_s, 0.0, 0.78 });
	s.light_kg_s = mol_s * (air_kg_mol - static_cast<double>(table.molar_mass_ug(gas)) * 1e-9);
	s.table = &table;
	return s;
}

// the index over the room's its plume has where it begins, and its sides' layer's at its wall
double plume_n(const sh::Shape &s) {
	return -s.refractivity * s.excess;
}
double side_n(const sh::Shape &s) {
	return -s.refractivity * s.side_delta;
}

} // namespace

TEST_CASE("measured: a gas's index is its source's at its own conditions (Stage 706)") {
	// (0 C, one atmosphere, 589.3 nm) the Particle Data Group's (Kaye and Laby's), Bideau-Mehu's, Cuthbertson's
	CHECK(index_at("nitrogen", 273.15) == doctest::Approx(2.98e-4).epsilon(1e-9));
	CHECK(index_at("oxygen", 273.15) == doctest::Approx(2.71e-4).epsilon(1e-9));
	CHECK(index_at("hydrogen", 273.15) == doctest::Approx(1.32e-4).epsilon(1e-9));
	CHECK(index_at("methane", 273.15) == doctest::Approx(4.44e-4).epsilon(1e-9));
	CHECK(index_at("carbon_dioxide", 273.15) == doctest::Approx(4.49e-4).epsilon(1e-9));
	CHECK(index_at("ammonia", 273.15) == doctest::Approx(3.766e-4).epsilon(1e-9));
	// NIST CCCBDB's static polarizabilities, as an index: 2 pi N alpha (N at 0 C, one atmosphere: 2.6868e19 cm^-3)
	CHECK(index_at("steam", 273.15) == doctest::Approx(2.0 * 3.14159265358979 * 2.6868e19 * 1.501e-24).epsilon(1e-3));
	CHECK(index_at("ethanol_vapour", 273.15) == doctest::Approx(2.0 * 3.14159265358979 * 2.6868e19 * 5.112e-24).epsilon(1e-3));
	// the same at any temperature as its density (Gladstone and Dale's)
	CHECK(index_at("carbon_dioxide", 546.3) == doctest::Approx(4.49e-4 / 2.0).epsilon(1e-9));
	// every gas the lab has bends light by one of them, or as the room's air does (named: GAME_SPEC §20)
	const chem::SpeciesTable &table = lab::table_of(nullptr);
	for (int i = 0; i < table.species_count(); ++i) {
		const chem::SpeciesDef &d = table.species(chem::SpeciesId{ i });
		if (d.phase == chem::Phase::Gas) {
			CAPTURE(std::string(d.id));
			CHECK(sh::molar_refractivity(d.id) > 0.0);
		}
	}
}

TEST_CASE("measured: the room's air bends light as its gases do, Edlen's within 1 % (Stage 706)") {
	// dry air by its moles (argon's taken as the air's own), at 0 C
	const double gases = 0.78084 * index_at("nitrogen", 273.15) + 0.20946 * index_at("oxygen", 273.15) + 0.00934 * sh::refractivity(273.15) + 0.0004 * index_at("carbon_dioxide", 273.15);
	CHECK(gases == doctest::Approx(sh::refractivity(273.15)).epsilon(0.01));
	CHECK(sh::air_molar_refractivity() * ATM / (GAS_R * 288.15) == doctest::Approx(2.77134e-4).epsilon(1e-9));
}

TEST_CASE("measured: Eckert's layer carries up the heat its wall gives (Stage 706)") {
	// up a wall x high at dt over the room: the layer's heat, rho cp u_x dt delta / 30 (its profiles' integral), against
	// all its wall gives below x, the integral of k 2 dt / delta (its profile's slope at the wall): within 1 %
	const auto &c = sh::constants();
	for (const double x : { 0.02, 0.07, 0.2 }) {
		for (const double dt : { 5.0, 40.0 }) {
			const double room = 293.15, wall = room + dt;
			const lab::walls::Air a = lab::walls::air_at(0.5 * (wall + room));
			const double delta = sh::layer_m(x, wall, room);
			const double gr = lab::plume::constants().g * dt / room * x * x * x / (a.nu * a.nu);
			const double u_x = c.layer_speed * a.nu * std::pow(c.layer_pr_offset + a.pr, -0.5) * std::sqrt(gr) / x;
			const double rho_cp = a.k / a.alpha;
			const double carried = rho_cp * u_x * dt * delta / 30.0, given = (8.0 / 3.0) * a.k * dt * x / delta;
			CAPTURE(x);
			CAPTURE(dt);
			CHECK(carried == doctest::Approx(given).epsilon(0.01));
		}
	}
}

TEST_CASE("shimmer: a mouth's gas bends light by its own index: a heavy one over the rim and down the sides, a light one rising, ammonia's and methane's though lighter more refractive, nothing sent nothing drawn (Stage 706)") {
	const double room = 293.15;
	SUBCASE("carbon dioxide falls over the rim, more refractive: its sides' layer seen, its plume sinking") {
		sh::Wall w = beaker();
		const sh::Mouth mouth = sh::mouth_of(sending("carbon_dioxide", 1e-4));
		CHECK(mouth.heavy_kg_s > 0.0);
		CHECK(mouth.index > 0.0);
		const sh::Shape s = sh::of_wall(w, room, mouth);
		CHECK(s.excess < 0.0);
		CHECK(side_n(s) > 0.0);
		CHECK(side_n(s) <= mouth.index * (1.0 + 1e-12));
	}
	SUBCASE("hydrogen rises, less refractive") {
		sh::Wall w = beaker();
		const sh::Mouth mouth = sh::mouth_of(sending("hydrogen", 1e-3));
		const sh::Shape s = sh::of_wall(w, room, mouth);
		CHECK(s.excess > 0.0);
		CHECK(plume_n(s) < 0.0);
		CHECK(std::abs(plume_n(s)) <= std::abs(mouth.index) * (1.0 + 1e-12));
	}
	SUBCASE("ammonia and methane rise, yet more refractive than the room's air") {
		for (const char *id : { "ammonia", "methane" }) {
			sh::Wall w = beaker();
			const sh::Mouth mouth = sh::mouth_of(sending(id, 3e-3));
			const sh::Shape s = sh::of_wall(w, room, mouth);
			CAPTURE(id);
			CHECK(s.excess > 0.0);
			CHECK(s.refractivity < 0.0);
			CHECK(plume_n(s) > 0.0);
		}
	}
	SUBCASE("nothing sent: the wall's own, as before") {
		sh::Wall w = beaker();
		w.wall_k = 330.0;
		w.convective_w = 0.4;
		const auto before = sh::of_wall(w, room).slots();
		const sh::Mouth mouth = sh::mouth_of(lab::cloud::Source{});
		CHECK_FALSE(mouth.any());
		CHECK(sh::of_wall(w, room, mouth).slots() == before);
	}
}

TEST_CASE("shimmer: a mouth's gas goes smoothly from rising to falling as its weight goes through the room's air's, none of it standing still (SM1) (Stage 706)") {
	// a warm beaker sending carbon dioxide, from none to four times what its heat lifts (its weight none at 1.1e-5 mol/s):
	// the index drawn where its plume begins and at its wall never steps
	const double room = 293.15;
	double last_plume = 0.0, last_side = 0.0, most = 0.0, step = 0.0;
	bool first = true, was_seen = false;
	for (int i = 0; i <= 4000; ++i) {
		sh::Wall w = beaker();
		w.wall_k = 300.0;
		w.convective_w = 0.05;
		const sh::Mouth mouth = sh::mouth_of(sending("carbon_dioxide", 1e-8 * i));
		const sh::Shape s = sh::of_wall(w, room, mouth);
		const double p = plume_n(s), d = side_n(s);
		most = std::max({ most, std::abs(p), std::abs(d) });
		const bool seen = s.half_width_m > 0.0;
		if (!first && seen && was_seen) { // (none where nothing it bends is seen at any zoom: of_heat's since Stage 380)
			step = std::max({ step, std::abs(p - last_plume), std::abs(d - last_side) });
		}
		first = false;
		was_seen = seen;
		last_plume = p;
		last_side = d;
	}
	CHECK(most > 0.0);
	CHECK(step < 0.02 * most);
}

TEST_CASE("shimmer: the aid tints a mouth's gas faintly where it goes and nowhere else, as its column of the pure gas has it (Stage 706)") {
	// a dry flask of hydrogen, its gas leaving its neck: drawn with the aid and without, its tint is seen over its mouth
	// and is faint (1 - exp(-18 x), x metres of the pure gas: no pixel more than half the way to its colour). (Stage 753:
	// a beaker's, lying under its top, is gone in under a second)
	const auto drawn = [](bool aid, std::vector<double> &out, int &x0, int &y0) {
		std::string why;
		auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "pot", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [28, 22], "contents": {"hydrogen": {"mol": 0.008}}}]})", why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->set_settings(aid ? R"({"format": "chem-settings/1", "gas_aid": true})" : R"({"format": "chem-settings/1"})", why), why);
		for (int i = 0; i < 54; ++i) {
			ui->frame(1.0 / 60.0);
		}
		const lab::OpticsScene &scene = ui->optics();
		namespace L = lab::optics_layout;
		REQUIRE(scene.table[static_cast<size_t>(L::SHIMMER_VEC) * 4] >= 1.0f);
		const float *r = &scene.table[static_cast<size_t>(L::SOURCE_BASE) * 4];
		const int w = 120, h = 120;
		x0 = static_cast<int>(r[0] + 0.5f * r[2]) - w / 2;
		y0 = static_cast<int>(r[1]) - h;
		lab::OpticsFrames frames(x0, y0, w, h);
		for (int k = 0; k < 4; ++k) {
			frames.frame(scene);
		}
		out.assign(static_cast<size_t>(w * h * 3), 0.0);
		for (int y = 0; y < h; ++y) {
			for (int x = 0; x < w; ++x) {
				double px[4];
				frames.shown(scene, x0 + x, y0 + y, px);
				for (int c = 0; c < 3; ++c) {
					out[static_cast<size_t>((y * w + x) * 3 + c)] = px[c];
				}
			}
		}
	};
	std::vector<double> bare, tinted;
	int xa = 0, ya = 0, xb = 0, yb = 0;
	drawn(false, bare, xa, ya);
	drawn(true, tinted, xb, yb);
	REQUIRE(xa == xb);
	REQUIRE(ya == yb);
	std::array<double, 3> blue{};
	REQUIRE(lab::shimmer::aid_colour("hydrogen", blue));
	double most = 0.0, moved = 0.0;
	for (size_t i = 0; i + 2 < bare.size(); i += 3) {
		for (size_t c = 0; c < 3; ++c) {
			const double gap = blue[c] - bare[i + c];
			if (std::abs(gap) > 0.2) {
				most = std::max(most, (tinted[i + c] - bare[i + c]) / gap);
			}
			moved = std::max(moved, std::abs(tinted[i + c] - bare[i + c]));
		}
	}
	MESSAGE("hydrogen over its beaker, the aid on: its most change " << moved << ", the most of the way to its colour " << most);
	CHECK(moved > 2.0 / 255.0);
	CHECK(most < 0.5);
}
