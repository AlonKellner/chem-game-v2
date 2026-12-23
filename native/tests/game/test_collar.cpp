// A Bunsen's gas and air set apart (GAME_SPEC §13, The Bunsen burner; §12.5, Gas and air apart; Stage 523): its valve its
// gas, its collar the air its jet draws in, its air with its gas until the collar is turned.
#include "chem/builtin_ids.hpp"
#include "lab/flame.hpp"
#include "lab/flame_field.hpp"
#include "lab/lab.hpp"
#include "lab/shimmer.hpp"

#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace ff = lab::flame_field;

namespace {

std::unique_ptr<lab::Lab> open(const std::string &burner = "") {
	std::string why;
	auto made = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25)" + burner + R"(, "at": [40, 20]},
		{"id": "lamp", "kind": "spirit_burner", "at": [46, 20]},
		{"id": "pot", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [10, 10], "contents": {"water": {"g": 150}}}]})",
			why);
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

const ff::Kind &bunsen() { return *ff::kind("bunsen"); }

bool same(const ff::Field &a, const ff::Field &b) {
	return a.half_width_m == b.half_width_m && a.height_m == b.height_m && a.grid == b.grid && a.wave == b.wave;
}

} // namespace

TEST_CASE("collar: a Bunsen's air follows its valve until its collar is turned, and again once it is given back; a lab that never turns one is the lab it was, digest for digest (Stage 523)") {
	auto l = open(), never = open();
	for (lab::Lab *x : { l.get(), never.get() }) {
		must(*x, R"({"do": "heat", "burner": "burner", "vessel": "pot"})");
		must(*x, R"({"do": "valve", "burner": "burner", "to": 0.6})");
	}
	CHECK(item(*l, "burner").air == 0.6);
	CHECK_FALSE(item(*l, "burner").collared);
	must(*l, R"({"do": "collar", "burner": "burner", "to": 0.1})");
	CHECK(item(*l, "burner").air == 0.1);
	CHECK(item(*l, "burner").collared);
	must(*l, R"({"do": "valve", "burner": "burner", "to": 0.9})");
	CHECK(item(*l, "burner").air == 0.1); // (its own now)
	must(*l, R"({"do": "collar", "burner": "burner", "to": null})");
	CHECK(item(*l, "burner").air == 0.9);
	must(*l, R"({"do": "valve", "burner": "burner", "to": 0.6})");
	CHECK(item(*l, "burner").air == 0.6);
	CHECK(never->save().find("\"collar\"") == std::string::npos);
	// set where its valve is, its flame is the line's: the same heats to the last bit
	auto line = open(), set = open();
	for (lab::Lab *x : { line.get(), set.get() }) {
		must(*x, R"({"do": "heat", "burner": "burner", "vessel": "pot"})");
		must(*x, R"({"do": "valve", "burner": "burner", "to": 0.6})");
	}
	must(*set, R"({"do": "collar", "burner": "burner", "to": 0.6})");
	run(*line, 5.0);
	run(*set, 5.0);
	CHECK(item(*line, "burner").vessel_w == item(*set, "burner").vessel_w);
	CHECK(item(*line, "pot").celsius == item(*set, "pot").celsius);
}

TEST_CASE("collar: refused past its ends and on a burner that has none; its bench's is its opening; saved and loaded it goes on to the same digest (Stage 523)") {
	auto l = open(R"(, "collar": 0.25)");
	CHECK(item(*l, "burner").air == 0.25);
	std::string why;
	CHECK_FALSE(l->command(R"({"do": "collar", "burner": "burner", "to": 1.5})", why));
	CHECK_FALSE(l->command(R"({"do": "collar", "burner": "lamp", "to": 0.5})", why));
	CHECK(why.find("collar") != std::string::npos);
	CHECK(item(*l, "burner").air == 0.25);
	must(*l, R"({"do": "heat", "burner": "burner", "vessel": "pot"})");
	must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	run(*l, 3.0);
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->save() == l->save());
	run(*l, 3.0);
	run(*again, 3.0);
	CHECK(again->digest() == l->digest());
	CHECK(item(*again, "burner").air == 0.25);
	CHECK(lab::Lab::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "b", "kind": "burner", "celsius": 1927, "conductance": 0.25, "collar": 2}]})", why) == nullptr);
}

TEST_CASE("collar: the same gas with its air shut releases the same heat, sends more of it out as light and less into the vessel (Stage 523)") {
	auto l = open();
	must(*l, R"({"do": "heat", "burner": "burner", "vessel": "pot"})");
	must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	double released[2] = {}, into[2] = {}, light[2] = {};
	for (int k = 0; k < 2; ++k) {
		must(*l, k == 0 ? R"({"do": "collar", "burner": "burner", "to": 1})" : R"({"do": "collar", "burner": "burner", "to": 0})");
		run(*l, 2.0);
		const double before = item(*l, "burner").light_kj;
		run(*l, 2.0);
		const lab::ItemView b = item(*l, "burner");
		released[k] = b.released_w;
		into[k] = b.vessel_w;
		light[k] = (b.light_kj - before) * 500.0;
	}
	MESSAGE("air open: " << into[0] << " W into the beaker and " << light[0] << " W of light, of " << released[0] << "; shut: " << into[1] << " and " << light[1] << " of " << released[1]);
	CHECK(released[1] == doctest::Approx(released[0]).epsilon(0.01));
	CHECK(into[1] < 0.95 * into[0]);
	CHECK(into[1] > 0.4 * into[0]);
	CHECK(light[1] > 2.0 * light[0]);
}

TEST_CASE("measured: a burner's jet draws in the same air a volume of gas however its gas is throttled, and more of it through a smaller orifice: Berry et al. 1921 (NBS Technologic Paper 193), R = 1658.5 X (H d)^1/2 / (Q (r + d) (r + 1)) (Stage 523)") {
	// their examples, pages 27 and 28: a 1 1/4 inch pipe burner (X 1.496 sq in), a gas of specific gravity 0.65: Q its gas
	// (cubic feet an hour), H its pressure (inches of water), r the air a volume of gas
	struct Case {
		double q, h, r;
	};
	const double d = 0.65, x = 1.496;
	const auto ratio = [&](const Case &c) { return 1658.5 * x * std::sqrt(c.h * d) / (c.q * (c.r + d) * (c.r + 1.0)); };
	CHECK(ratio({ 47.5, 4.0, 3.72 }) == doctest::Approx(4.08).epsilon(0.005));
	CHECK(ratio({ 67.0, 4.0, 3.00 }) == doctest::Approx(4.09).epsilon(0.005));
	CHECK(ratio({ 47.5, 2.0, 3.00 }) == doctest::Approx(4.08).epsilon(0.005));
	// one orifice throttled to half its pressure passes 2^-1/2 of its gas, and the law gives it the same air: the two of
	// their cases that are one orifice (67.0 at 4 inches, 47.5 at 2) have r 3.00 both
	CHECK(67.0 * std::sqrt(0.5) == doctest::Approx(47.5).epsilon(0.01));
	// so the burner's: its mixture its collar's, whatever its gas
	for (const double air : { 0.0, 0.3, 0.8, 1.0 }) {
		const ff::Stream full = ff::bunsen({ 1.0, air }), low = ff::bunsen({ 0.0, air });
		CHECK(low.oxygen == full.oxygen);
		CHECK(low.fuel == full.fuel);
		CHECK(low.kelvin == full.kelvin);
		CHECK(low.cold_speed_m_s == doctest::Approx(0.2 * full.cold_speed_m_s));
		CHECK(low.speed_m_s == doctest::Approx(0.2 * full.speed_m_s));
		const double ml = lab::flame::bunsen().gas_ml_min;
		CHECK(lab::flame::gas_at(0.3, air, ml).air == lab::flame::gas_at(1.0, air, ml).air);
	}
}

TEST_CASE("flame: gas and air apart, a Bunsen's field is the line's where one opening sets both, to the last bit, and its sides' at their rungs (Stage 523)") {
	const ff::Kind &k = bunsen();
	REQUIRE(k.sides.size() >= 2);
	CHECK(k.sides.front().toward == -1.0);
	CHECK(k.sides.back().toward == 1.0);
	ff::Kind line = k; // (the ladder alone)
	line.sides.clear();
	for (int i = 0; i <= 40; ++i) {
		const double v = i / 40.0;
		for (const double gap : { 0.0, 0.03, 0.055 }) {
			CHECK(same(ff::at(k, { v, v }, gap), ff::at(line, v, gap)));
		}
	}
	const double least = k.rungs.front().param;
	for (const ff::Kind &side : k.sides) {
		REQUIRE(side.rungs.size() == k.rungs.size());
		REQUIRE(side.floors.size() == k.floors.size());
		for (const ff::Rung &r : side.rungs) {
			const ff::Field f = ff::at(k, { ff::side_gas(r.param, side.toward, least), r.param });
			CHECK(f.height_m == doctest::Approx(r.height_m).epsilon(1e-9));
			CHECK(f.at(0, 10, ff::MANTLE) == doctest::Approx(r.at(0, 10, ff::MANTLE)).epsilon(1e-5));
		}
	}
}

TEST_CASE("flame: gas sets its size and air its colour: at one air more gas is a taller flame, at one gas less air is a sootier and no shorter one; no soot with its air open (Stage 523)") {
	const ff::Kind &k = bunsen();
	for (const double air : { 0.0, 0.3, 0.6, 1.0 }) {
		double last = 0.0;
		for (const double gas : { 0.05, 0.25, 0.5, 0.75, 1.0 }) {
			const ff::Field f = ff::at(k, { gas, air });
			MESSAGE("gas " << gas << ", air " << air << ": " << f.height_m * 1e3 << " mm high, its soot " << f.total(ff::SOOT) << ", its inner cone " << f.total(ff::INNER));
			CHECK(f.height_m > last);
			last = f.height_m;
		}
	}
	for (const double gas : { 0.05, 0.5, 1.0 }) {
		CHECK(ff::at(k, { gas, 0.05 }).total(ff::SOOT) > 10.0 * ff::at(k, { gas, 1.0 }).total(ff::SOOT));
		CHECK(ff::at(k, { gas, 0.05 }).total(ff::INNER) == 0.0);
		CHECK(ff::at(k, { gas, 1.0 }).total(ff::INNER) > 0.0);
	}
}

TEST_CASE("flame: no flame of the gas and air apart is cut off at its box's top: its soot and its mantle there under a twentieth of their most (Stage 523)") {
	for (const double gas : { 0.05, 0.5, 1.0 }) {
		for (const double air : { 0.0, 0.05, 0.15, 0.3, 0.45, 0.6, 1.0 }) {
			const ff::Field f = ff::at(bunsen(), { gas, air });
			for (const ff::Channel c : { ff::MANTLE, ff::SOOT }) {
				double most = 0.0, top = 0.0;
				for (int z = 0; z < ff::GRID_Z; ++z) {
					for (int x = 0; x < ff::GRID_X; ++x) {
						most = std::max(most, static_cast<double>(f.at(x, z, c)));
						top = z == ff::GRID_Z - 1 ? std::max(top, static_cast<double>(f.at(x, z, c))) : top;
					}
				}
				INFO("gas " << gas << ", air " << air << ", channel " << c << ": " << top << " of " << most);
				CHECK(top <= 0.05 * most);
			}
		}
	}
}

TEST_CASE("flame: a smooth turn of the gas or of the air is a smooth change of the flame, free and under a floor, with no snap at a rung or on the line: half the turn a step, half the change; a snap put in is found (Stage 523, R-LIQ-8)") {
	const ff::Kind &k = bunsen();
	// the largest change a step of `steps` over the range: the box's height, then each channel's in any cell; `snap`: a
	// field read a fiftieth of the range off past the middle (the self-test's)
	const auto largest = [&k](bool gas_turned, double held, double gap, int steps, bool snap) {
		std::array<double, 1 + ff::CHANNELS> most{};
		ff::Field before;
		for (int i = 0; i <= steps; ++i) {
			const double turned = 0.05 + 0.95 * i / steps + (snap && 2 * i > steps ? -0.02 : 0.0);
			const ff::Field f = ff::at(k, gas_turned ? ff::Point{ turned, held } : ff::Point{ std::max(held, 0.05), turned }, gap);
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
	for (const double gap : { 0.0, 0.055 }) {
		for (const double held : { 0.0, 0.1, 0.5, 1.0 }) {
			for (const bool gas_turned : { true, false }) {
				const auto whole = largest(gas_turned, held, gap, 400, false), half = largest(gas_turned, held, gap, 800, false);
				for (size_t c = 0; c < whole.size(); ++c) {
					INFO((gas_turned ? "the gas turned at air " : "the air turned at gas ") << held << ", floor " << gap << ", " << (c == 0 ? std::string("its height") : "channel " + std::to_string(c - 1)));
					CHECK(half[c] <= 0.6 * whole[c] + 1e-9);
				}
			}
		}
	}
	const auto whole = largest(true, 0.5, 0.0, 400, true), half = largest(true, 0.5, 0.0, 800, true);
	CHECK(half[0] > 0.6 * whole[0]);
}

TEST_CASE("collar: on the screen a Bunsen has two sliders, its gas and its air: the air turned by the pointer and by the keys, given back by its button, its readout saying both; a play's names find it and it is named where it is (Stage 523)") {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/benches/demo.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto click = [&](const std::string &what) {
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(reach::locate(*ui, what, x, y), what);
		ui->pointer(x, y, false);
		ui->pointer(x, y, true);
		ui->pointer(x, y, false);
		ui->frame(1.0 / 60.0);
	};
	const auto burner = [&] { return item(ui->lab(), "burner"); };
	float x = 0.0f, y = 0.0f;
	CHECK_FALSE(ui->locate("collar:burner@0.5", x, y)); // (not chosen yet)
	click("item:burner");
	click("valve:burner@0.8");
	CHECK(burner().valve == doctest::Approx(0.8).epsilon(0.01));
	CHECK(burner().air == burner().valve);
	click("collar:burner@0.25");
	CHECK(burner().collared);
	CHECK(burner().air == doctest::Approx(0.25).epsilon(0.02));
	CHECK(burner().valve == doctest::Approx(0.8).epsilon(0.01));
	REQUIRE(reach::locate(*ui, "collar:burner@0.6", x, y));
	CHECK(ui->name_at(x, y).rfind("collar:burner@0.6", 0) == 0);
	click("collar:burner:follow");
	CHECK_FALSE(burner().collared);
	CHECK(burner().air == burner().valve);
	click("collar:burner:follow"); // (and apart again, where it is)
	CHECK(burner().collared);
	CHECK(burner().air == burner().valve);
}
