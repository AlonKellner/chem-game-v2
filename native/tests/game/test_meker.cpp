// A Meker burner (GAME_SPEC §13, The Meker burner; §12.5, A grid of small flames; Stage 595): a Bunsen's valve and air on
// the bench's gas main, its mouth a head of a grid of square holes, a small premixed cone over each: its flame one hole's,
// solved, repeated over every hole of its head, short, and as wide as its head; it never strikes back down its holes.
#include "lab/flame.hpp"
#include "lab/flame_data.hpp"
#include "lab/flame_field.hpp"
#include "lab/lab.hpp"
#include "lab/tables.hpp"
#include "chem/builtin_ids.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

namespace {

namespace ff = lab::flame_field;

std::string bench(const std::string &make, const std::string &over = "") {
	return R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000},
		"items": [
			{"id": "burner", "kind": "burner", "make": ")" + make + R"(", "celsius": 1927, "conductance": 0.25, "at": [28, 24]})" + over + R"(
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

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &i : l.view().items) {
		if (i.id == id) {
			return i;
		}
	}
	FAIL("no " << id);
	return lab::ItemView{};
}

nlohmann::json flame_json() { return nlohmann::json::parse(lab::flame::FLAME_JSON); }

} // namespace

TEST_CASE("measured: a Meker's grid is Meker's own, square holes 2 mm across at 2.6 mm in a head of 32 mm, narrower than methane's quenching distance: it never strikes back (Stage 595)") {
	// (Meker's catalogue, 1933: holes 2 mm square between nickel strips 0.6 mm thick; Labomoderne's head, 32 mm)
	const ff::Grid *g = ff::grid_of("meker");
	REQUIRE(g != nullptr);
	CHECK(g->hole_m == doctest::Approx(0.002));
	CHECK(g->pitch_m == doctest::Approx(0.0026));
	CHECK(g->head_m == doctest::Approx(0.032));
	int holes = 0;
	for (const auto &[x, n] : g->columns) {
		holes += n;
		CHECK(std::abs(x) <= g->reach_m);
		// (each column's mirror holds as many)
		CHECK(std::count_if(g->columns.begin(), g->columns.end(), [&](const auto &c) { return std::abs(c.first + x) < 1e-12 && c.second == n; }) == 1);
	}
	CHECK(holes == g->holes);
	CHECK(g->holes == 97);
	// every hole wholly within its head
	CHECK(g->reach_m + 0.5 * g->hole_m * std::sqrt(2.0) <= 0.5 * g->head_m);
	CHECK(ff::grid_of("bunsen") == nullptr);

	// its gas, Labomoderne's Meker on natural gas: 120 L an hour; each hole's solved flame its share of it
	const lab::flame::Bunsen *m = lab::flame::gas_burner("meker");
	REQUIRE(m != nullptr);
	CHECK(m->gas_ml_min == doctest::Approx(120.0 * 1000.0 / 60.0));
	const ff::Data::Burner *hole = ff::data().burner("meker");
	REQUIRE(hole != nullptr);
	CHECK(hole->gas_ml_min * g->holes == doctest::Approx(m->gas_ml_min).epsilon(1e-5));
	CHECK(hole->bore_mm == doctest::Approx(2.0));
	CHECK(hole->primary_air == 1.0); // (all the air it needs: Meker's)
	CHECK(m->bore == doctest::Approx(g->head_m)); // (its holes light one another: it holds over its head as one mouth)
	// NACA Report 1300's Table XXXII: methane's stoichiometric mixture passes no slit under 0.100 in
	CHECK(flame_json().at("meker").at("quenching_mm").get<double>() == doctest::Approx(2.54));
	CHECK(m->back_scale == 0.0);
	for (double phi = 0.5; phi <= 1.6; phi += 0.05) {
		CHECK(lab::flame::strikes_back_per_s(*m, phi) == 0.0);
	}
	CHECK(lab::flame::blows_off_per_s(*m, 1.0) == lab::flame::blows_off_per_s(1.0));
}

TEST_CASE("meker: one hole's flame repeated over the head: as wide as its head, as tall as one hole's, its cones side by side, its hot gas one gas no hotter than one flame's middle (Stage 595)") {
	const ff::Kind *k = ff::kind("meker");
	REQUIRE(k != nullptr);
	const ff::Grid &g = *ff::grid_of("meker");
	REQUIRE(!k->rungs.empty());
	const ff::Kind *b = ff::kind("bunsen");
	REQUIRE(b != nullptr);
	const ff::Field open = ff::at(*k, ff::Point(1.0, 1.0)), bunsen = ff::at(*b, ff::Point(1.0, 1.0));
	MESSAGE("meker wide open: " << open.half_width_m * 2e3 << " mm wide, " << open.height_m * 1e3 << " mm tall; the Bunsen's " << bunsen.half_width_m * 2e3 << " by " << bunsen.height_m * 1e3);
	// as wide as its head (its last holes' flames to within a rim of its edge), short: under half a Bunsen's
	CHECK(open.half_width_m > 0.5 * g.head_m * 0.85);
	CHECK(open.half_width_m < 0.5 * g.head_m * 1.5);
	CHECK(open.height_m < 0.5 * bunsen.height_m);
	// its inner cones side by side at their foot: the column at a hole's middle brighter than the column between two holes
	// (a line of sight through a column of holes meets each cone across its middle)
	const double foot = 0.02; // (a fiftieth of its height)
	const auto inner = [&](double x_m) { return open.read(ff::INNER, x_m / open.half_width_m, foot); };
	CHECK(inner(0.0) > 1.2 * inner(0.5 * g.pitch_m));
	CHECK(inner(g.pitch_m) > 1.2 * inner(1.5 * g.pitch_m));
	// its light even across its head: the column at half its head's radius as bright as its middle's by its chord
	const double chord = std::sqrt(1.0 - std::pow(2.0 * g.pitch_m / (0.5 * g.head_m), 2.0));
	CHECK(inner(2.0 * g.pitch_m) / inner(0.0) > 0.8 * chord);
	// its last column's holes fewer than its middle's: as bright as their count's share
	const double last = g.columns.back().second, middle = g.columns[g.columns.size() / 2].second;
	MESSAGE("its last column's cones " << inner(g.reach_m) / inner(0.0) << " of its middle's; its holes " << last / middle);
	CHECK(inner(g.reach_m) / inner(0.0) == doctest::Approx(last / middle).epsilon(0.25));
	// its many small flames drawn still
	for (const ff::Rung &r : k->rungs) {
		CHECK(std::all_of(r.wave.begin(), r.wave.end(), [](const auto &w) { return std::all_of(w.begin(), w.end(), [](float v) { return v == 0.0f; }); }));
	}
	CHECK(ff::flicker_hz("meker") == ff::puff_hz(g.head_m));
}

TEST_CASE("meker: on the bench's gas main, wide open it burns its 2000 mL of methane a minute, open or shut its collar never strikes back, and it heats a crucible over it (Stage 595)") {
	auto l = open(bench("meker"));
	const lab::ItemView shut = item(*l, "burner");
	CHECK(shut.make == "meker");
	CHECK(shut.fuel_left_g == 0.0); // (no can)
	must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	must(*l, R"({"do": "wait", "seconds": 20})");
	const lab::ItemView lit = item(*l, "burner");
	const lab::flame::Bunsen &m = *lab::flame::gas_burner("meker");
	const double mol_s = lab::flame::gas_at(m, 1.0, 1.0, m.gas_ml_min).mol_s;
	MESSAGE("wide open: " << lit.released_w << " W, flame " << lit.celsius << " C");
	CHECK(lit.released_w == doctest::Approx(mol_s * lab::flame::methane_j_mol(lab::builtin_table())).epsilon(0.02));
	CHECK(!lit.struck_back);
	CHECK(!lit.blown_out);
	for (const double valve : { 0.05, 0.3, 1.0 }) {
		for (const double collar : { 0.0, 0.5, 1.0 }) {
			auto s = open(bench("meker"));
			must(*s, R"({"do": "valve", "burner": "burner", "to": )" + std::to_string(valve) + "}");
			must(*s, R"({"do": "collar", "burner": "burner", "to": )" + std::to_string(collar) + "}");
			must(*s, R"({"do": "wait", "seconds": 5})");
			CHECK_MESSAGE(!item(*s, "burner").struck_back, valve << " open, its collar " << collar);
		}
	}
	// an empty porcelain crucible over it: a minute wide open, against a Bunsen's at the same gas
	const std::string crucible = R"(,
			{"id": "crucible", "kind": "vessel", "glassware": "crucible", "volume_ml": 30, "wall": "porcelain", "wall_g": 22, "at": [12, 7]})";
	double heated[2] = { 0.0, 0.0 };
	for (int n = 0; n < 2; ++n) {
		auto h = open(bench(n == 0 ? "meker" : "bunsen", crucible));
		must(*h, R"({"do": "heat", "burner": "burner", "vessel": "crucible"})");
		must(*h, R"({"do": "valve", "burner": "burner", "to": 1})");
		must(*h, R"({"do": "wait", "seconds": 60})");
		heated[n] = item(*h, "crucible").celsius;
	}
	MESSAGE("a crucible a minute over it: " << heated[0] << " C; over a Bunsen: " << heated[1] << " C");
	CHECK(heated[0] > 200.0);
}

TEST_CASE("meker: a grid's flames merged: where each hole's gas is a disc wider than its pitch, its head's column is one disc of that gas over the whole head, not their sum; its cones, apart, summed (Stage 595)") {
	const ff::Grid &g = *ff::grid_of("meker");
	// a hole's rung of discs 3 mm in radius, each channel's emission one a metre: a column 2 sqrt(a^2 - x^2)
	ff::Rung hole;
	hole.half_width_m = 0.003;
	hole.height_m = 0.01;
	for (int z = 0; z < ff::GRID_Z; ++z) {
		for (int x = 0; x < ff::GRID_X; ++x) {
			const double at = (x + 0.5) / ff::GRID_X * hole.half_width_m;
			for (int c = 0; c < ff::CHANNELS; ++c) {
				hole.mean[static_cast<size_t>((z * ff::GRID_X + x) * ff::CHANNELS + c)] = static_cast<float>(2.0 * std::sqrt(std::max(hole.half_width_m * hole.half_width_m - at * at, 0.0)));
			}
		}
	}
	const ff::Rung head = ff::tiled(g, hole);
	CHECK(head.half_width_m == doctest::Approx(g.reach_m + hole.half_width_m));
	CHECK(head.height_m == hole.height_m);
	const double whole = 2.0 * (g.reach_m + hole.half_width_m); // (one disc over the head, its middle's column)
	MESSAGE("its middle's hot gas " << head.at(0, 20, ff::HOT) << " m against one disc's " << whole << "; its cones' " << head.at(0, 20, ff::INNER));
	CHECK(head.at(0, 20, ff::HOT) == doctest::Approx(whole).epsilon(0.05));
	CHECK(head.at(0, 20, ff::MANTLE) == head.at(0, 20, ff::HOT));
	CHECK(head.at(0, 20, ff::INNER) > 2.0 * whole); // (summed: a line of sight meets every cone of its column of holes)
}
