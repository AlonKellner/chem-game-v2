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
	double seconds = 0.0, kpa = 0.0, celsius = 0.0; // (its pressure and its gas's temperature at 80 mL)
};

// the seconds a syringe's plunger takes from 80 to 30 mL on its scale from now, read each half second, and the
// pressure it is held at
Timed time_out(lab::Lab &l, const std::string &id) {
	double t = 0.0, at80 = -1.0, at30 = -1.0, was = item(l, id).plunger_ml, kpa = 0.0, celsius = 0.0;
	for (int i = 0; i < 2400 && at30 < 0.0; ++i) {
		ok(l, R"({"do":"wait","seconds":0.5})");
		t += 0.5;
		const lab::ItemView v = item(l, id);
		if (at80 < 0.0 && v.plunger_ml <= 80.0) {
			at80 = t - 0.5 * (80.0 - v.plunger_ml) / (was - v.plunger_ml);
			kpa = v.pressure_kpa;
			celsius = v.celsius;
		}
		if (at30 < 0.0 && v.plunger_ml <= 30.0) {
			at30 = t - 0.5 * (30.0 - v.plunger_ml) / (was - v.plunger_ml);
		}
		was = v.plunger_ml;
	}
	REQUIRE(at80 >= 0.0);
	REQUIRE(at30 > at80);
	CHECK(l.view().conserved);
	return Timed{ at30 - at80, kpa, celsius };
}

Timed timed(const std::string &fill) {
	auto l = open(bench(fill));
	return time_out(*l, "s");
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

TEST_CASE("effusion lab: a weighted pinhole syringe uncapped, or taken from the supplies, empties in the time of one brought open; capped, its weight holds it sealed (Stage 780)") {
	// a syringe's pinhole is made with its edge to the room: never a plain gas path, not for a step (a plain edge, its
	// conduit refused while the syringe stood over the room's pressure under its weight, emptied it in some 10 s)
	const std::string fill = R"({"hydrogen": 1})";
	const Timed open_from_the_start = timed(fill);
	const std::string syringe = R"("kind": "vessel", "volume_ml": 100, "wall": "glass", "glassware": "gas_syringe", "wall_g": 60, "plunger_ml": 90, "pinhole": "pinhole_28",
		"weight_g": 1000, "fill": )" + fill;
	auto l = open(R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "c", "at": [6, 4], "capped": true, )" + syringe + R"(},
		{"id": "t", )" + syringe + "}]}");
	// capped: the weight presses its gas to the weight's pressure and no further, sealed (the heat of that squeeze
	// going to the room, its plunger settles a little more over the first minute)
	ok(*l, R"({"do":"wait","seconds":90})");
	const double pressed = item(*l, "c").plunger_ml;
	ok(*l, R"({"do":"wait","seconds":30})");
	const lab::ItemView c = item(*l, "c");
	MESSAGE("capped under 1000 g: " << pressed << " mL after 90 s, " << c.plunger_ml << " mL after 120 s, " << c.pressure_kpa << " kPa, " << c.celsius << " C");
	CHECK(c.sealed);
	CHECK(c.plunger_ml > 75.0);
	CHECK(std::fabs(c.plunger_ml - pressed) < 0.05);
	CHECK(c.pressure_kpa > 110.0);
	CHECK(c.pressure_kpa < 115.0);
	// uncapped: it empties through its pinhole at the weight's head, as one brought open
	ok(*l, R"({"do": "cap", "item": "c", "to": 1})");
	ok(*l, R"({"do":"wait","seconds":0.5})");
	CHECK(item(*l, "c").plunger_ml > c.plunger_ml - 1.0); // (not a plain hole: half a millilitre a second at most)
	const Timed uncapped = time_out(*l, "c");
	// taken from the supplies (the palette's syringe as a bench's supply): its pinhole taken with it
	ok(*l, R"({"do": "take", "supply": "t", "at": [12, 4]})");
	const Timed taken = time_out(*l, "t");
	MESSAGE("hydrogen, 80 to 30 mL: brought open " << open_from_the_start.seconds << " s at " << open_from_the_start.kpa << " kPa, " << open_from_the_start.celsius << " C; uncapped "
												   << uncapped.seconds << " s at " << uncapped.kpa << " kPa, " << uncapped.celsius << " C; taken " << taken.seconds << " s at " << taken.kpa << " kPa, "
												   << taken.celsius << " C");
	// taken: as one brought open, to the step. Uncapped: within the gate's 3 %. One brought open passes 80 mL a few
	// seconds after its weight squeezed it, its gas still warm from that and cooling as it goes (its plunger the faster
	// for it); one uncapped after standing has given that heat to the room
	CHECK(uncapped.seconds == doctest::Approx(open_from_the_start.seconds).epsilon(0.03));
	CHECK(taken.seconds == doctest::Approx(open_from_the_start.seconds).epsilon(0.002));
}
