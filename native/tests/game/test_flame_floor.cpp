// A flame under what stands over it on the bench (GAME_SPEC §12.5 "What a flame meets", Stage 648; Stage 320 "Under a
// floor" before it): a vessel over a burner stands on a tripod's wire gauze, a crucible in its pipeclay triangle, either's
// bottom the bench's one gap over the burner's mouth. Each rung whose free flame reaches that gap is solved again under
// each (chem_flamegen): the flame spreads under its bottom, curls up a crucible's sides, passes the gauze beside a
// beaker, and is dark within its quench layer of what it meets; read at the gap, a vessel set down onto its tripod and a
// valve turned under it are smooth changes of each channel's light (R-LIQ-8). Nothing stands at another gap: the screen
// is held to it (Ui::flame_floor).
#include "lab/flame_field.hpp"
#include "lab/flame_solve.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace ff = lab::flame_field;

namespace {

const ff::Kind &kind_of(const std::string &name) {
	const ff::Kind *k = ff::kind(name);
	REQUIRE_MESSAGE(k != nullptr, name);
	return *k;
}

const ff::Kind &bunsen() { return kind_of("bunsen"); }

// a channel's light over its box (its columns' sum times the box: what a step of it moves on the screen)
double light(const ff::Field &f, int channel) { return f.total(channel) * f.half_width_m * f.height_m; }

// the share of a field's light (its mantle's and its soot's) at `from_m` from its axis or more and `over_m` over its burner
// or more
double share_past(const ff::Field &f, double from_m, double over_m) {
	double all = 0.0, past = 0.0;
	for (int z = 0; z < ff::GRID_Z; ++z) {
		for (int x = 0; x < ff::GRID_X; ++x) {
			const double l = static_cast<double>(f.at(x, z, ff::MANTLE)) + static_cast<double>(f.at(x, z, ff::SOOT));
			all += l;
			if ((x + 0.5) / ff::GRID_X * f.half_width_m >= from_m && (z + 0.5) / ff::GRID_Z * f.height_m >= over_m) {
				past += l;
			}
		}
	}
	return all > 0.0 ? past / all : 0.0;
}

// what stands over a burner on the bench, as data/flame.json says it
nlohmann::json bench_data() { return nlohmann::json::parse(pupil::read("data/flame.json")).at("field").at("bench"); }

} // namespace

TEST_CASE("flame: no flame lives at a cold floor: its light fades to nothing within half of methane in air's quenching distance of it (Stage 320)") {
	// methane in air's quenching distance between parallel plates, 1.9 mm (docs/DATA_SOURCES.md, "A flame under a floor
	// (Stage 320)"): one wall's layer half of it. (Stage 336: the solver's cell, a sixth of a 6.5 mm radius, is about as
	// deep as the layer, so the solved fields hold it only as their wall's cell faded, some 0.6; on the screen it is
	// 0.6 px at 1x: docs/TDD_336_BUNSEN_GAS.md)
	CHECK(ff::quench_share(0.0) == 0.0);
	CHECK(ff::quench_share(0.5 * 0.95e-3) == doctest::Approx(0.5));
	CHECK(ff::quench_share(0.95e-3) == 1.0);
	CHECK(ff::quench_share(1e-2) == 1.0);
	for (int i = 1; i <= 100; ++i) {
		CHECK(ff::quench_share(0.95e-3 * i / 100.0) >= ff::quench_share(0.95e-3 * (i - 1) / 100.0));
	}
}

TEST_CASE("flame: under what stands over it on the bench, each burner's ladder is solved again at its bench gap, parameter for parameter: a rung whose free flame is short of it is its free rung itself (Stage 648)") {
	int solved = 0, kept = 0;
	for (const ff::Kind &line : ff::table()) {
		std::vector<const ff::Kind *> all{ &line };
		for (const ff::Kind &side : line.sides) {
			all.push_back(&side);
		}
		for (const ff::Kind *k : all) {
			CAPTURE(k->name);
			REQUIRE(k->bench_gap_m > 0.0);
			CHECK(k->bench_gap_m == line.bench_gap_m); // (a side's its line's)
			REQUIRE(k->floors.size() == static_cast<size_t>(ff::OVERS));
			for (const std::vector<ff::Rung> &list : k->floors) {
				REQUIRE(list.size() == k->rungs.size());
				for (size_t r = 0; r < list.size(); ++r) {
					CAPTURE(k->rungs[r].param);
					CHECK(list[r].param == k->rungs[r].param);
					if (list[r].floor > 0.0) {
						CHECK(list[r].floor == k->bench_gap_m);
						++solved;
					} else {
						CHECK(list[r].mean == k->rungs[r].mean); // (its free rung)
						++kept;
					}
				}
			}
		}
	}
	MESSAGE(solved << " rungs solved under what stands over them, " << kept << " their free rungs");
	CHECK(solved > 0);
	// the bench's gaps: a burner drawn 64 px under the bottom of the vessel over it, a spirit burner's wick 4 px under its
	// top, at 11.75 px a centimetre, to the screen's 20th of a millimetre
	CHECK(bunsen().bench_gap_m == doctest::Approx(0.05445).epsilon(1e-12));
	CHECK(kind_of("spirit").bench_gap_m == doctest::Approx(0.05105).epsilon(1e-12));
	// a Meker's flames (a hole's) never reach it
	for (const std::vector<ff::Rung> &list : kind_of("meker").floors) {
		for (const ff::Rung &r : list) {
			CHECK(r.floor == 0.0);
		}
	}
}

TEST_CASE("flame: what stands over a burner on the bench is a 250 mL beaker on its gauze and the crucible, each solved as the glassware draws it (Stage 648)") {
	const nlohmann::json bench = bench_data(), glass = nlohmann::json::parse(pupil::read("data/glassware.json"));
	const auto size_of = [&glass](const std::string &name, double ml) {
		for (const nlohmann::json &k : glass.at("kinds")) {
			if (k.at("name").get<std::string>() == name) {
				for (const nlohmann::json &s : k.at("sizes")) {
					if (s.at("ml").get<double>() == ml) {
						return s;
					}
				}
			}
		}
		FAIL("no " << name << " of " << ml << " mL");
		return nlohmann::json();
	};
	CHECK(bench.at("gauze").at("bottom_mm").get<double>() == size_of("beaker", 250).at("diameter_mm").get<double>());
	CHECK(bench.at("gauze").value("gauze", false));
	CHECK(bench.at("crucible").at("bottom_mm").get<double>() == size_of("crucible", 30).at("base_mm").get<double>());
	CHECK_FALSE(bench.at("crucible").value("gauze", false));
	// (inbox question 116) solved as drawn: the beaker straight up its height, the crucible out to its rim at its height
	CHECK(bench.at("gauze").at("height_mm").get<double>() == size_of("beaker", 250).at("height_mm").get<double>());
	CHECK(bench.at("gauze").value("rim_mm", 0.0) == 0.0);
	CHECK(bench.at("crucible").at("rim_mm").get<double>() == size_of("crucible", 30).at("diameter_mm").get<double>());
	CHECK(bench.at("crucible").at("height_mm").get<double>() == size_of("crucible", 30).at("height_mm").get<double>());
	const ff::Bench b = ff::bench_of(pupil::read("data/flame.json"));
	const ff::Body c = b.body(ff::CRUCIBLE, 0.05445, 0.2);
	CHECK(c.half_at(-0.001) == 0.0);
	CHECK(c.half_at(0.0005) == doctest::Approx(0.015).epsilon(0.02));
	CHECK(c.half_at(0.0155) == doctest::Approx(0.020));
	CHECK(c.half_at(0.031) == doctest::Approx(0.025));
	CHECK(c.half_at(0.032) == 0.0); // (open air over its rim)
	const ff::Body g = b.body(ff::GAUZE, 0.05445, 0.2);
	CHECK(g.half_at(0.05) == doctest::Approx(0.035));
}

TEST_CASE("measured: a wire gauze takes the pressure Azizi's fit gives, at its data's ends and a laboratory gauze's flow (Stage 648)") {
	// Azizi, Chem. Eng. Sci. 207 (2019) 464, eq. 12: K = (1 - a^2) / a^2 (10.76 Re^-0.8213 + 0.4537), a = ((M - b) / M)^2,
	// Re = U b / nu; fitted to 957 points of 60 screens, Re 2 to 14,000, most within 30 %
	const ff::Bench bench = ff::bench_of(pupil::read("data/flame.json"));
	REQUIRE(bench.overs == 2);
	const ff::Gauze &g = bench.gauze[ff::GAUZE];
	CHECK(bench.gauze[ff::CRUCIBLE].wire_m == 0.0); // (a crucible stands in its triangle, no gauze)
	REQUIRE(g.wire_m > 0.0);
	// a laboratory gauze, 10 mesh of 24 SWG iron wire
	CHECK(g.mesh_m == doctest::Approx(2.54e-3));
	CHECK(g.wire_m == doctest::Approx(0.559e-3));
	const double a = std::pow((g.mesh_m - g.wire_m) / g.mesh_m, 2.0), open = (1.0 - a * a) / (a * a);
	for (const double re : { 2.0, 10.0, 100.0, 1000.0, 14000.0 }) {
		CAPTURE(re);
		const double nu = 2e-4, speed = re * nu / g.wire_m;
		CHECK(g.loss(speed, nu) == doctest::Approx(open * (10.76 * std::pow(re, -0.8213) + 0.4537)).epsilon(1e-9));
	}
	// hot gas through it at 1 m/s (nu 2e-4 m^2/s, Re 2.8): K 8.65, as the paper's form gives for it
	CHECK(g.loss(1.0, 2e-4) == doctest::Approx(8.65).epsilon(0.01));
	// its high-Re plateau the paper's 0.4537, against the others it lists (0.4 to 0.52): within its 30 %
	CHECK(g.loss(1e6, 1e-5) / open == doctest::Approx(0.4537).epsilon(0.01));
	// at slow flow the other forms it lists within its 30 %: Groth and Johansson's 0.4 + 8.4 Re^-0.8 from Re 2 to 50;
	// Wakeland and Keolian's 0.4 + 11.5 / Re at a flame's own (under 2 m/s hot, Re 6), some 40 % under it at Re 20 to 50
	for (const double re : { 2.0, 5.0, 20.0, 50.0 }) {
		CAPTURE(re);
		const double ours = g.loss(re * 2e-4 / g.wire_m, 2e-4) / open;
		CHECK(std::abs(ours / (0.4 + 8.4 * std::pow(re, -0.8)) - 1.0) < 0.3);
		CHECK(std::abs(ours / (0.4 + 11.5 / re) - 1.0) < (re < 6.0 ? 0.3 : 0.45));
	}
	CHECK(g.loss(0.0, 2e-4) > 0.0); // (none at rest: no division by nought)
	CHECK(ff::Gauze{}.loss(1.0, 2e-4) == 0.0); // (no gauze: no loss)
}

TEST_CASE("flame: under what stands over it on the bench a flame spreads under its bottom, curls up a crucible's sides and is held under a gauze beside a beaker (Stage 648)") {
	const nlohmann::json bench = bench_data();
	const double beaker = 0.5e-3 * bench.at("gauze").at("bottom_mm").get<double>(), crucible = 0.5e-3 * bench.at("crucible").at("bottom_mm").get<double>();
	for (const std::string name : { "bunsen", "cartridge" }) {
		const ff::Kind &k = kind_of(name);
		const double gap = k.bench_gap_m;
		int beside = 0, rungs = 0;
		for (size_t r = 0; r < k.rungs.size(); ++r) {
			if (!(k.floors[ff::GAUZE][r].floor > 0.0)) {
				continue;
			}
			const double p = k.rungs[r].param;
			CAPTURE(name);
			CAPTURE(p);
			const ff::Field free = ff::at(k, p), on_gauze = ff::at(k, p, gap, ff::GAUZE), in_triangle = ff::at(k, p, gap, ff::CRUCIBLE);
			++rungs;
			// spread under its bottom: wider under the gauze, past the crucible's base's edge in its triangle
			CHECK(on_gauze.half_width_m >= 1.5 * free.half_width_m);
			CHECK(in_triangle.half_width_m > crucible);
			// up a crucible's sides: its light beside the crucible over its bottom
			const double up_sides = share_past(in_triangle, crucible, gap), past_beaker = share_past(on_gauze, beaker, gap);
			MESSAGE(name << " " << p << ": free " << 1e3 * free.half_width_m << " x " << 1e3 * free.height_m << " mm; on the gauze " << 1e3 * on_gauze.half_width_m << " x " << 1e3 * on_gauze.height_m
						 << " mm, " << past_beaker << " of its light past the beaker over the gauze; in the triangle " << 1e3 * in_triangle.half_width_m << " x " << 1e3 * in_triangle.height_m << " mm, "
						 << up_sides << " up the crucible's sides");
			beside += up_sides > 0.02 ? 1 : 0;
			// (as a gauze holds a flame under it: what passes it is hot gas, its light quenched at the wire; some 0.01 to
			// 0.04 % of it beside the beaker, measured)
			CHECK(past_beaker < 0.001);
		}
		CHECK(rungs > 0);
		// a lazy flame's light curls up a crucible's sides, 2 to 7 % of it; a roaring one's is in its cone, under the bottom
		CHECK(beside >= 2);
	}
}

TEST_CASE("flame: a vessel set down onto its tripod over a flame, and its valve turned under it, in small steps, is a smooth change of each channel's light (Stage 648)") {
	// (GAME_SPEC §18 SM1, R-LIQ-8; inbox request 95's condition: the free flame to the one under what stands over it as the
	// gap falls to the bench's, smooth)
	for (const std::string name : { "bunsen", "cartridge", "spirit", "spirit_isopropanol" }) {
		const ff::Kind &k = kind_of(name);
		const double lo = k.rungs.front().param, hi = k.rungs.back().param, gap = k.bench_gap_m;
		const double brightest = [&] {
			double b = 0.0;
			for (int c = 0; c < ff::CHANNELS; ++c) {
				b = std::max(b, light(ff::at(k, hi), c));
			}
			return b;
		}();
		for (const int over : { ff::GAUZE, ff::CRUCIBLE }) {
			for (int c = 0; c < ff::CHANNELS; ++c) {
				CAPTURE(name);
				CAPTURE(over);
				CAPTURE(c);
				if (!(light(ff::at(k, hi), c) > 1e-6 * brightest)) {
					continue; // (a channel it has no light in)
				}
				// set down: the gap from over its free flame to the bench's, at each rung and between
				for (const double param : { lo, 0.5 * (lo + hi), hi }) {
					CAPTURE(param);
					const double high = ff::at(k, param).height_m;
					double was = -1.0, most = 0.0, biggest = 0.0, where = 0.0;
					for (int i = 0; i <= 400; ++i) {
						const double at = std::max(gap, 1.2 * high - (1.2 * high - gap) * i / 400.0);
						const double l = light(ff::at(k, param, at, over), c);
						most = std::max(most, l);
						if (was >= 0.0 && std::abs(l - was) > biggest) {
							biggest = std::abs(l - was);
							where = at;
						}
						was = l;
					}
					MESSAGE(name << " " << param << " under " << over << ", channel " << c << ", set down: the biggest step " << biggest / std::max(most, 1e-30) << " of its most, at "
								 << 1e3 * where << " mm (its free flame " << 1e3 * high << " mm)");
					CHECK(biggest <= 0.025 * most);
				}
				// the valve (its burning) under it at the bench's gap, opened from shut: its flame its first rung's shrunk until
				// that rung, its free tip passing the bench's gap on the way
				for (const auto &[from, to] : { std::pair{ 0.0, lo }, std::pair{ lo, hi } }) {
				double was = -1.0, most = 0.0, biggest = 0.0, where = 0.0;
				for (int i = 0; i <= 400; ++i) {
					const double p = from + (to - from) * i / 400.0;
					const double l = light(ff::at(k, p, gap, over), c);
					most = std::max(most, l);
					if (was >= 0.0 && std::abs(l - was) > biggest) {
						biggest = std::abs(l - was);
						where = p;
					}
					was = l;
				}
				MESSAGE(name << " under " << over << ", channel " << c << ", the valve from " << from << ": the biggest step " << biggest / std::max(most, 1e-30) << " of its most, at " << where);
				CHECK(biggest <= 0.025 * most);
				}
			}
		}
	}
}

TEST_CASE("flame: a vessel set over each burner on the bench stands at its kind's bench gap, and the flame under it is the one solved there (Stage 648)") {
	// (inbox request 95's condition: what stands over a flame at another gap than the bench's would read a rung solved for
	// another, so the screen is held to it: every glass the bench has over a Bunsen, a beaker and a crucible over every
	// other burner. A way of holding a glass over a flame at another height fails here until its rungs are solved)
	struct Burner {
		std::string item, kind;
	};
	const Burner burners[] = {
		{ R"({"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25, "at": [28, 24]})", "bunsen" },
		{ R"({"id": "burner", "kind": "burner", "make": "cartridge", "celsius": 1927, "conductance": 0.25, "at": [28, 24]})", "cartridge" },
		{ R"({"id": "burner", "kind": "burner", "make": "meker", "celsius": 1927, "conductance": 0.25, "at": [28, 24]})", "meker" },
		{ R"({"id": "burner", "kind": "spirit_burner", "fuel_g": 30, "at": [28, 24]})", "spirit" },
	};
	struct Glass {
		std::string glassware;
		double ml = 0.0;
	};
	std::vector<Glass> every;
	const nlohmann::json glassware = nlohmann::json::parse(pupil::read("data/glassware.json")); // (held: a temporary's member dangles in a range-for)
	for (const nlohmann::json &k : glassware.at("kinds")) {
		for (const nlohmann::json &size : k.at("sizes")) {
			every.push_back({ k.at("name").get<std::string>(), size.at("ml").get<double>() });
		}
	}
	int held = 0;
	for (const Burner &b : burners) {
		for (const Glass &g : every) {
			if (b.kind != "bunsen" && !((g.glassware == "beaker" && g.ml == 250.0) || g.glassware == "crucible")) {
				continue;
			}
			CAPTURE(b.kind);
			CAPTURE(g.glassware);
			CAPTURE(g.ml);
			std::string why;
			const std::string wall = g.glassware == "crucible" ? "porcelain" : "glass";
			auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [)" + b.item + R"(, {"id": "over", "kind": "vessel", "glassware": ")" + g.glassware +
										R"(", "volume_ml": )" + std::to_string(g.ml) + R"(, "wall": ")" + wall + R"(", "wall_g": )" + (g.glassware == "crucible" ? "22" : "80") + R"(, "at": [12, 7]}]})",
				why);
			if (ui == nullptr || !ui->lab().command(R"({"do": "heat", "burner": "burner", "vessel": "over"})", why)) {
				MESSAGE(g.glassware << " " << g.ml << " mL is not set over a burner: " << why);
				continue;
			}
			const bool spirit = b.kind == "spirit";
			REQUIRE_MESSAGE(ui->lab().command(spirit ? R"({"do": "light", "burner": "burner"})" : R"({"do": "valve", "burner": "burner", "to": 1})", why), why);
			for (int i = 0; i < 240; ++i) { // (its tripod or triangle set up, its flame grown: four seconds)
				ui->frame(1.0 / 60.0);
			}
			double gap = 0.0;
			int over = ff::FREE;
			REQUIRE(ui->flame_floor("burner", gap, over));
			const ff::Kind &k = kind_of(b.kind);
			// (a flame short of what stands over it meets nothing: a Meker's, a spirit burner's but at its tallest)
			if (b.kind == "bunsen" || b.kind == "cartridge") {
				CHECK(gap > 0.0);
			}
			if (gap > 0.0) {
				++held;
				CHECK(gap == doctest::Approx(k.bench_gap_m).epsilon(1e-9));
				CHECK(over == (g.glassware == "crucible" ? ff::CRUCIBLE : ff::GAUZE));
				if (!spirit) {
					CHECK(ff::under_share(k, 1.0, gap) == 1.0); // (wide open: the rung solved there, all of it)
				}
			}
		}
	}
	MESSAGE(held << " glasses over a flame, each at its burner's bench gap");
	CHECK(held >= 10);
}

TEST_CASE("flame: over what stands over it a flame's light is the light in front of it alone, the light behind it hidden (Stage 648)") {
	// (inbox question 116) a field of light 1 everywhere, 40 cells of 1 m across and 10 up; a body 10 cells wide from the
	// 5th cell up: a line of sight over it holds what is between the body's face and the eye, beside it the whole chord
	const int Nr = 40, Nz = 10;
	const std::vector<double> f(static_cast<size_t>(Nr * Nz), 1.0);
	std::vector<unsigned char> solid(f.size(), 0);
	for (int i = 0; i < 10; ++i) {
		for (int j = 5; j < Nz; ++j) {
			solid[static_cast<size_t>(i * Nz + j)] = 1;
		}
	}
	const std::vector<double> free = ff::seen_columns(f, Nr, Nz, 1.0), seen = ff::seen_columns(f, Nr, Nz, 1.0, &solid);
	const double R = Nr - 0.5; // (the field's edge, its last cell's centre)
	for (int ix = 0; ix < Nr; ++ix) {
		const double x = ix + 0.5;
		CAPTURE(ix);
		for (int j = 0; j < Nz; ++j) {
			const size_t k = static_cast<size_t>(ix * Nz + j);
			if (j < 5 || ix >= 10) {
				CHECK(seen[k] == free[k]); // (under it and beside it: as free)
				continue;
			}
			// over it: the near half from its face (r = 10) out, at most half the free chord
			CHECK(seen[k] == doctest::Approx(std::sqrt(R * R - x * x) - std::sqrt(100.0 - x * x)).epsilon(0.03));
			CHECK(seen[k] <= 0.5 * free[k]);
		}
	}
	// its hot gas, which bends the light of the wall behind it: both halves, but for the body itself
	const std::vector<double> through = ff::seen_columns(f, Nr, Nz, 1.0, &solid, true);
	for (size_t k = 0; k < seen.size(); ++k) {
		CHECK(through[k] == (seen[k] == free[k] ? free[k] : 2.0 * seen[k]));
	}
	// the free chord, both halves
	CHECK(free[0] == doctest::Approx(2.0 * std::sqrt(R * R - 0.25)).epsilon(0.01));
}

TEST_CASE("flame: no flame under what stands over it on the bench is cut flat at its domain's top: a rung whose light reached it is solved again open over it (Stage 648)") {
	// (inbox question 116) the domain's top `above_mm` over the body's bottom cut a tall lazy flame flat there (its box at
	// the top), drawn as a flat top and, blended with a shorter rung, a band moving up the vessel
	const ff::Bench bench = ff::bench_of(pupil::read("data/flame.json"));
	int opened = 0, solved = 0;
	for (const ff::Kind &line : ff::table()) {
		std::vector<const ff::Kind *> all{ &line };
		for (const ff::Kind &side : line.sides) {
			all.push_back(&side);
		}
		for (const ff::Kind *k : all) {
			CAPTURE(k->name);
			for (int o = 0; o < static_cast<int>(k->floors.size()); ++o) {
				for (size_t r = 0; r < k->rungs.size(); ++r) {
					const ff::Rung &under = k->floors[static_cast<size_t>(o)][r];
					if (!(under.floor > 0.0)) {
						continue;
					}
					CAPTURE(o);
					CAPTURE(under.param);
					++solved;
					ff::Body body = bench.body(o, under.floor, k->rungs[r].height_m);
					REQUIRE(body.gap_m > 0.0);
					if (ff::Bench::capped(body, under.height_m)) {
						body = bench.body(o, under.floor, k->rungs[r].height_m, true);
						++opened;
					}
					CHECK_FALSE(ff::Bench::capped(body, under.height_m));
					CHECK(under.height_m < 0.985 * body.top_m);
				}
			}
		}
	}
	MESSAGE(opened << " of " << solved << " solved open over their free box");
	CHECK(solved > 0);
}

TEST_CASE("flame: under what stands over it on the bench a flame's box ends where its light does, so its light is drawn in most of its rows (Stage 648)") {
	// (its inner cone's front, a slow flame's far over the body that stops it, once set the box: 660 mm of it over a flame
	// 55 mm high, drawn in four of its rows and blended with a rung drawn in all of them)
	int solved = 0;
	double least = 1.0;
	for (const ff::Kind &line : ff::table()) {
		std::vector<const ff::Kind *> all{ &line };
		for (const ff::Kind &side : line.sides) {
			all.push_back(&side);
		}
		for (const ff::Kind *k : all) {
			for (const auto &rungs : k->floors) {
				for (const ff::Rung &under : rungs) {
					if (!(under.floor > 0.0)) {
						continue;
					}
					++solved;
					int top = 0;
					for (const ff::Channel c : { ff::INNER, ff::MANTLE, ff::SOOT }) {
						double most = 0.0;
						for (int z = 0; z < ff::GRID_Z; ++z) {
							for (int x = 0; x < ff::GRID_X; ++x) {
								most = std::max(most, static_cast<double>(under.at(x, z, c)));
							}
						}
						for (int z = 0; z < ff::GRID_Z; ++z) {
							for (int x = 0; x < ff::GRID_X && most > 0.0; ++x) {
								top = under.at(x, z, c) > 0.005 * most ? std::max(top, z + 1) : top;
							}
						}
					}
					CAPTURE(k->name);
					CAPTURE(under.param);
					CAPTURE(under.height_m);
					const double share = static_cast<double>(top) / ff::GRID_Z;
					least = std::min(least, share);
					CHECK(share > 0.7);
				}
			}
		}
	}
	MESSAGE(solved << " rungs: their light up to " << least << " of their box's height at least");
	CHECK(solved > 0);
}

TEST_CASE("flame: a crucible and a beaker over a burner, its air swept shut at full gas and its gas swept down at half air, end in no flat top and change smoothly: half the sweep's step, half the change (Stage 648)") {
	// (inbox question 116: the user's look at request 110 swept the collar under a crucible and saw a band rising through
	// it from 90 % air to 60 % and a flat top near shut, both a rung cut at its domain's top)
	for (const std::string name : { "bunsen", "cartridge" }) {
		const ff::Kind &k = kind_of(name);
		for (const int over : { ff::GAUZE, ff::CRUCIBLE }) {
			for (const bool air_swept : { true, false }) {
				CAPTURE(name);
				CAPTURE(over);
				CAPTURE(air_swept);
				// the air from open to shut at the gas wide open; the gas from wide open to a twentieth at half air
				const auto point = [air_swept](double s) { return air_swept ? ff::Point{ 1.0, 1.0 - s } : ff::Point{ 1.0 - 0.95 * s, 0.5 }; };
				const auto largest = [&](int steps) {
					std::array<double, 1 + ff::CHANNELS> most{};
					ff::Field before;
					for (int i = 0; i <= steps; ++i) {
						const ff::Field f = ff::at(k, point(static_cast<double>(i) / steps), k.bench_gap_m, over);
						if (i > 0) {
							most[0] = std::max(most[0], std::fabs(f.height_m - before.height_m));
							for (size_t n = 0; n < f.grid.size(); ++n) {
								double &of = most[1 + n % ff::CHANNELS];
								of = std::max(of, std::fabs(static_cast<double>(f.grid[n]) - before.grid[n]));
							}
						}
						before = f;
					}
					return most;
				};
				const auto whole = largest(200), half = largest(400);
				for (size_t c = 0; c < whole.size(); ++c) {
					INFO((c == 0 ? std::string("its height") : "channel " + std::to_string(c - 1)) << ": " << half[c] << " a half step, " << whole[c] << " a whole");
					CHECK(half[c] <= 0.6 * whole[c] + 1e-9);
				}
				// its top: each of its mantle and its soot in its box's top row under a twentieth of its most
				for (int i = 0; i <= 40; ++i) {
					const ff::Point p = point(i / 40.0);
					const ff::Field f = ff::at(k, p, k.bench_gap_m, over);
					for (const ff::Channel c : { ff::MANTLE, ff::SOOT }) {
						double most = 0.0, top = 0.0;
						for (int z = 0; z < ff::GRID_Z; ++z) {
							for (int x = 0; x < ff::GRID_X; ++x) {
								most = std::max(most, static_cast<double>(f.at(x, z, c)));
								top = z == ff::GRID_Z - 1 ? std::max(top, static_cast<double>(f.at(x, z, c))) : top;
							}
						}
						INFO("gas " << p.gas << ", air " << p.air << ", channel " << c << ": its top " << top << " of " << most);
						CHECK(top <= 0.05 * most);
					}
				}
			}
		}
	}
}
