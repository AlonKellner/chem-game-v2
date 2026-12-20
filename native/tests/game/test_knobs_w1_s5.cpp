// Two knobs more (GAME_SPEC §13.19; Stage 402, docs/TDD_402_PLUNGER_IONS.md): W1 piston.losses, a syringe's plunger
// frictionless and nearly dragless, so a hand's compression is reversible and a plunger let go stands where its gas
// is at the room's pressure; S5 conductivity.onsager, a liquid conducting at Kohlrausch's limit, its meter's reading
// and a circuit's current through it alike. Each a vessel's, as H1-M8 are; on, every lab as it was.
#include "lab/glassware.hpp"
#include "lab/knobs.hpp"
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

namespace {

using nlohmann::json;
using lab::ItemView;

std::unique_ptr<lab::Lab> open(const std::string &bench) {
	std::string why;
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}

ItemView item(const lab::Lab &l, const std::string &id) {
	const lab::LabView v = l.view();
	const auto at = std::find_if(v.items.begin(), v.items.end(), [&](const ItemView &x) { return x.id == id; });
	REQUIRE(at != v.items.end());
	return *at;
}

void wait(lab::Lab &l, double seconds) {
	ok(l, { { "do", "wait" }, { "seconds", seconds } });
}

// a capped gas syringe of 100 mL of air at 25 C, the room's pressure; `knobs` the bench's
std::string syringe_bench(const std::string &knobs = "") {
	return std::string(R"({"format": "chem-bench/2", "room": {"celsius": 25, "air_mol": 1000}, )") + knobs +
		R"("items": [{"id": "s", "at": [4, 4], "kind": "vessel", "volume_ml": 100, "wall": "glass", "glassware": "gas_syringe", "wall_g": 60, "plunger_ml": 100, "capped": true}]})";
}

} // namespace

TEST_CASE("knobs W1 and S5: a vessel's, in the mechanics' and the model's groups; reversible mechanics holds W1, the textbook W1, the ideal solution S5 (Stage 402)") {
	const lab::knobs::Def *w1 = lab::knobs::find("piston.losses");
	const lab::knobs::Def *s5 = lab::knobs::find("conductivity.onsager");
	REQUIRE(w1 != nullptr);
	REQUIRE(s5 != nullptr);
	CHECK(lab::knobs::group_of(*w1) == "mechanics");
	CHECK(lab::knobs::group_of(*s5) == "model");
	CHECK_FALSE(lab::knobs::is_model(*w1));
	CHECK_FALSE(lab::knobs::is_model(*s5)); // (a vessel's: an item's and an area's too)
	const auto holds = [](const char *preset, const char *id) {
		const lab::knobs::Preset *p = lab::knobs::find_preset(preset);
		REQUIRE(p != nullptr);
		return std::find(p->off.begin(), p->off.end(), id) != p->off.end();
	};
	CHECK(holds("reversible_mechanics", "piston.losses"));
	CHECK(holds("textbook", "piston.losses"));
	CHECK(holds("ideal_solution", "conductivity.onsager"));
}

TEST_CASE("knobs W1: a capped syringe pushed to 60 mL and let go: with its friction it stops short of where its air is at the room's pressure; frictionless, it comes back to it; the hand's push takes less (Stage 402)") {
	auto real = open(syringe_bench());
	auto ideal = open(syringe_bench(R"("knobs": {"piston.losses": false}, )"));
	double pushed_n[2] = { 0.0, 0.0 };
	int k = 0;
	for (lab::Lab *l : { real.get(), ideal.get() }) {
		ok(*l, { { "do", "plunger" }, { "item", "s" }, { "ml", 60 } });
		wait(*l, 0.1); // (on its way in: the hand's force against the gas, its friction and its drag)
		pushed_n[k++] = -item(*l, "s").plunger_force_n;
		wait(*l, 60.0);
		ok(*l, { { "do", "plunger" }, { "item", "s" }, { "free", true } });
		wait(*l, 60.0); // (back at the room's temperature)
		CHECK_FALSE(l->failed());
	}
	const ItemView r = item(*real, "s"), i = item(*ideal, "s");
	MESSAGE("let go: with friction " << r.plunger_ml << " mL at " << r.pressure_kpa << " kPa; frictionless " << i.plunger_ml << " mL at " << i.pressure_kpa << " kPa");
	MESSAGE("the push on its way: " << pushed_n[0] << " N, frictionless " << pushed_n[1] << " N");
	CHECK(r.plunger_ml < 99.9);
	CHECK(i.plunger_ml == doctest::Approx(100.0).epsilon(2e-4));
	CHECK(std::fabs(i.pressure_kpa - 101.325) < 0.01);
	CHECK(pushed_n[1] < pushed_n[0]);
}

TEST_CASE("knobs W1: set on the syringe mid-run it takes its plunger's losses away at the next step, and back again; saved and loaded across, the lab goes on as it was (Stage 402)") {
	auto l = open(syringe_bench());
	ok(*l, { { "do", "plunger" }, { "item", "s" }, { "ml", 70 } });
	wait(*l, 30.0);
	ok(*l, { { "do", "knob" }, { "id", "piston.losses" }, { "on", false }, { "item", "s" } });
	ok(*l, { { "do", "plunger" }, { "item", "s" }, { "free", true } });
	// (Stage 591, the user 2026-12-20: its 30 s waited as a person waits, a few seconds at a time; one wait of 30 s steps its
	// gas behind its glass, back from the chill of its let-go, a lag of its own: docs/TDD_591_WALL_PROFILES.md, Open)
	for (int k = 0; k < 15; ++k) {
		wait(*l, 2.0);
	}
	CHECK(item(*l, "s").plunger_ml == doctest::Approx(100.0).epsilon(2e-4));
	std::string why;
	auto loaded = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(loaded != nullptr, why);
	CHECK(loaded->digest() == l->digest());
	for (lab::Lab *x : { l.get(), loaded.get() }) {
		ok(*x, { { "do", "plunger" }, { "item", "s" }, { "ml", 50 } });
		wait(*x, 5.0);
		ok(*x, { { "do", "knob" }, { "id", "piston.losses" }, { "on", true }, { "item", "s" } });
		ok(*x, { { "do", "plunger" }, { "item", "s" }, { "free", true } });
		wait(*x, 30.0);
		CHECK_FALSE(x->failed());
	}
	CHECK(loaded->digest() == l->digest());
	CHECK(item(*l, "s").plunger_ml < 99.9); // (its friction again)
}

TEST_CASE("knobs S5: off in the plating beaker the meter reads its conductivity at Kohlrausch's limit, and the supply drives more current through it; on, as it was (Stage 402)") {
	auto real = open(pupil::read("data/benches/electroplating.json"));
	auto ideal = open(pupil::read("data/benches/electroplating.json"));
	ok(*ideal, { { "do", "knob" }, { "id", "conductivity.onsager" }, { "on", false }, { "item", "beaker" } });
	double amps[2] = { 0.0, 0.0 }, us_cm[2] = { 0.0, 0.0 };
	int k = 0;
	for (lab::Lab *l : { real.get(), ideal.get() }) {
		ok(*l, { { "do", "stand" }, { "item", "anode" }, { "in", "beaker" } });
		ok(*l, { { "do", "stand" }, { "item", "cathode" }, { "in", "beaker" } });
		ok(*l, { { "do", "lead" }, { "a", "psu.pos" }, { "b", "anode" } });
		ok(*l, { { "do", "lead" }, { "a", "cathode" }, { "b", "meter.a" } });
		ok(*l, { { "do", "lead" }, { "a", "meter.com" }, { "b", "psu.neg" } });
		ok(*l, { { "do", "supply" }, { "item", "psu" }, { "volts", 1.0 }, { "amps", 3.0 } });
		wait(*l, 2.0);
		const ItemView m = item(*l, "meter"), b = item(*l, "beaker");
		REQUIRE(m.amps);
		REQUIRE(b.us_cm);
		amps[k] = *m.amps;
		us_cm[k++] = *b.us_cm;
		CHECK_FALSE(l->failed());
	}
	MESSAGE("1 V across the plating cell: " << amps[0] * 1e3 << " mA, at Kohlrausch's limit " << amps[1] * 1e3 << " mA; its conductivity " << us_cm[0] << " uS/cm, at the limit " << us_cm[1]);
	CHECK(us_cm[1] > 1.1 * us_cm[0]);
	CHECK(amps[1] > 1.01 * amps[0]);
}
