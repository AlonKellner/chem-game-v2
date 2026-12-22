// (Stage 780, GAME_SPEC §6 Flow between vessels, §13) Effusion on the bench: a gas syringe with a pinhole plate on its
// nozzle and a weight on its plunger drives its gas out through the pinhole at a steady head; each gas in its own time,
// by its own density and viscosity (Bunsen's method; Buckingham and Edwards 1920, NBS Sci. Paper 359).
#include "lab/glassware.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <string>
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

// a weighted syringe with Buckingham and Edwards' orifice No. 28 on its nozzle, filled to 90 mL with a gas in place of air
std::string bench(const std::string &fill) {
	return R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "s", "at": [6, 4], "kind": "vessel", "volume_ml": 100, "wall": "glass",
		"glassware": "gas_syringe", "wall_g": 60, "plunger_ml": 90, "pinhole": "pinhole_28", "weight_g": 1000, "fill": )" +
		   fill + "}]}";
}

struct Timed {
	double seconds = 0.0, kpa = 0.0;
};

// the seconds its plunger takes from 80 to 30 mL on its scale, read each half second, and the pressure it is held at
Timed timed(const std::string &fill) {
	auto l = open(bench(fill));
	double t = 0.0, at80 = -1.0, at30 = -1.0, was = item(*l, "s").plunger_ml, kpa = 0.0;
	for (int i = 0; i < 2400 && at30 < 0.0; ++i) {
		ok(*l, R"({"do":"wait","seconds":0.5})");
		t += 0.5;
		const lab::ItemView v = item(*l, "s");
		if (at80 < 0.0 && v.plunger_ml <= 80.0) {
			at80 = t - 0.5 * (80.0 - v.plunger_ml) / (was - v.plunger_ml);
			kpa = v.pressure_kpa;
		}
		if (at30 < 0.0 && v.plunger_ml <= 30.0) {
			at30 = t - 0.5 * (30.0 - v.plunger_ml) / (was - v.plunger_ml);
		}
		was = v.plunger_ml;
	}
	REQUIRE(at80 >= 0.0);
	REQUIRE(at30 > at80);
	CHECK(l->view().conserved);
	return Timed{ at30 - at80, kpa };
}

} // namespace

TEST_CASE("effusion lab: a weighted syringe empties through its pinhole, hydrogen faster than air and air faster than carbon dioxide, each in Buckingham and Edwards' time within 3 % (Stage 780)") {
	const lab::glass::Pinhole *hole = lab::glass::pinhole("pinhole_28");
	REQUIRE(hole != nullptr);
	CHECK(hole->bore == doctest::Approx(0.0069));
	CHECK(hole->plate == doctest::Approx(0.010));
	// their hydrogen (1.6 % oxygen, NBS Sci. Paper 359 section 5), the room's air, carbon dioxide
	const Timed hydrogen = timed(R"({"hydrogen": 0.984, "oxygen": 0.016})"), air = timed(R"({"nitrogen": 0.79, "oxygen": 0.21})"),
				carbon_dioxide = timed(R"({"carbon_dioxide": 1})");
	const double head = (air.kpa - 101.325) * 1000.0 / 133.322387415; // mmHg over the room's
	MESSAGE("held at " << air.kpa << " kPa (" << head << " mmHg over the room's): 50 mL out in " << hydrogen.seconds << " s of their hydrogen, " << air.seconds << " s of air, "
					   << carbon_dioxide.seconds << " s of carbon dioxide; t'/t " << hydrogen.seconds / air.seconds << " and " << carbon_dioxide.seconds / air.seconds);
	CHECK(hydrogen.seconds < air.seconds);
	CHECK(air.seconds < carbon_dioxide.seconds);
	// their plate 3 (orifice No. 28) between the heads it is read at, 127 and 58 mmHg (test_effusion.cpp), read in a
	// straight line at the weight's head
	REQUIRE(head > 58.0);
	REQUIRE(head < 127.0);
	const double along = (head - 58.0) / (127.0 - 58.0);
	CHECK(hydrogen.seconds / air.seconds == doctest::Approx(0.318 + along * (0.314 - 0.318)).epsilon(0.03));
	CHECK(carbon_dioxide.seconds / air.seconds == doctest::Approx(1.193 + along * (1.202 - 1.193)).epsilon(0.03));
}

TEST_CASE("effusion lab: a pinhole that is not in the glassware's table is refused; the syringe's pinhole and weight are saved and loaded with it (Stage 780)") {
	std::string why;
	CHECK(lab::Lab::open(R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "s", "at": [6, 4], "kind": "vessel", "volume_ml": 100,
		"wall": "glass", "glassware": "gas_syringe", "wall_g": 60, "plunger_ml": 50, "pinhole": "pinhole_99"}]})",
				  why) == nullptr);
	CHECK(why.find("pinhole_99") != std::string::npos);
	auto l = open(bench(R"({"nitrogen": 1})"));
	CHECK(lab::Lab::open(R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "s", "at": [6, 4], "kind": "vessel", "volume_ml": 100,
		"wall": "glass", "glassware": "gas_syringe", "wall_g": 60, "plunger_ml": 50, "fill": {"water": 1}}]})",
				  why) == nullptr); // (a fill is a gas)
	ok(*l, R"({"do":"wait","seconds":2})");
	const std::string saved = l->save();
	auto again = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	ok(*l, R"({"do":"wait","seconds":5})");
	ok(*again, R"({"do":"wait","seconds":5})");
	CHECK(again->digest() == l->digest());
	CHECK(item(*l, "s").plunger_ml < item(*again, "s").plunger_ml + 1e-9);
	CHECK(item(*l, "s").plunger_ml > item(*again, "s").plunger_ml - 1e-9);
}
