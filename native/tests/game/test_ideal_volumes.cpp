// Ideal volumes in the lab (GAME_SPEC §13.19 "Model knobs"; Stage 370, docs/TDD_370_IDEAL_VOLUMES.md): V1
// volume.expansion and V3 surface.capillarity, the model's, the whole bench's (V2 is left: Open). A switch of
// them is never refused: where it moves a sealed vessel's temperature (its energy held, its volumes part of it) the lab
// warns of it, naming the vessel and the shift, and the person decides; switched back, it is as it was. With V1 off a
// mercury thermometer's thread stands at its 25 C mark; with V3 off a capillary's water stands at the beaker's.
#include "lab/knobs.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

using nlohmann::json;

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

std::unique_ptr<lab::Lab> open(const std::string &text) {
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}

void wait(lab::Lab &l, double seconds) {
	ok(l, json{ { "do", "wait" }, { "seconds", seconds } }.dump());
}

void knob(lab::Lab &l, const std::string &id, bool on) {
	ok(l, json{ { "do", "knob" }, { "id", id }, { "on", on } }.dump());
}

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	const lab::LabView v = l.view();
	const auto at = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(at != v.items.end());
	return *at;
}

// the warnings the lab has noted of an item
int warnings(const lab::Lab &l, const std::string &id) {
	const lab::LabView v = l.view();
	return static_cast<int>(std::count_if(v.notices.begin(), v.notices.end(), [&](const lab::Notice &n) { return n.level == lab::Notice::Warning && n.item == id; }));
}

// the room at 20 C; a conical flask of 100 g of water and a stopper that holds (a kilonewton), a burner; an open beaker
// of 100 g of water at 60 C
const char *const BENCH = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "flask", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "conical_flask", "wall_g": 100, "at": [2, 6], "contents": {"water": {"g": 100}}},
	{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [18, 6], "celsius": 60, "contents": {"water": {"g": 100}}},
	{"id": "stopper", "kind": "stopper", "wall": "latex", "wall_g": 8, "hold_n": 1000, "loss": 0.1},
	{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})";

} // namespace

TEST_CASE("ideal volumes: V1 and V3 are the model's, the group \"model\", in a preset of their own and the textbook's; V1 warns, V3 changes any time; V2 is no knob yet (Stage 370)") {
	for (const char *id : { "volume.expansion", "surface.capillarity" }) {
		CAPTURE(id);
		const lab::knobs::Def *d = lab::knobs::find(id);
		REQUIRE(d != nullptr);
		CHECK(lab::knobs::is_model(*d));
		CHECK(lab::knobs::group_of(*d) == "model");
		CHECK(d->when == (std::string(id) == "surface.capillarity" ? "anytime" : "warns"));
		for (const char *preset : { "ideal_volumes", "textbook" }) {
			const lab::knobs::Preset *p = lab::knobs::find_preset(preset);
			REQUIRE(p != nullptr);
			CHECK(std::find(p->off.begin(), p->off.end(), id) != p->off.end());
		}
	}
	// (V2 off fails a tube's liquid-full slug, which has no pressure but its squeeze: docs/TDD_370_IDEAL_VOLUMES.md, Open)
	CHECK(lab::knobs::find("volume.compressibility") == nullptr);
}

TEST_CASE("ideal volumes: V1 switched while a heated flask is sealed is taken, never refused: the flask's temperature moves (its energy held) and a warning names it and the shift; an open beaker's stays to the bit, unwarned; switched back, the flask is at its temperature again; S1's switch over pure water moves it under a microkelvin and warns of nothing (Stage 370)") {
	auto l = open(BENCH);
	ok(*l, R"({"do": "attach", "item": "stopper", "to": "flask"})");
	REQUIRE(item(*l, "flask").sealed);
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "flask"})");
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	wait(*l, 90.0);
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 0})");
	wait(*l, 2.0);
	const lab::ItemView flask = item(*l, "flask"), beaker = item(*l, "beaker");
	REQUIRE(flask.sealed);
	REQUIRE(flask.pressure_kpa > 105.0); // (heated sealed: over the room's)
	MESSAGE("the sealed flask at " << flask.celsius << " C, " << flask.pressure_kpa << " kPa; the open beaker at " << beaker.celsius << " C");
	const int before = warnings(*l, "flask");
	knob(*l, "activity.electrolyte", false); // (S1: what a state means but its temperature)
	CHECK(warnings(*l, "flask") == before);
	CHECK(std::fabs(item(*l, "flask").celsius - flask.celsius) < 1e-6); // (water's own ions' excess: under the warning's microkelvin)
	knob(*l, "activity.electrolyte", true);

	knob(*l, "volume.expansion", false);
	const lab::ItemView moved = item(*l, "flask");
	CHECK(warnings(*l, "flask") == before + 1);
	CHECK(warnings(*l, "beaker") == 0);
	CHECK(moved.celsius != flask.celsius);
	CHECK(item(*l, "beaker").celsius == beaker.celsius);
	const lab::LabView v = l->view();
	const lab::Notice &said = v.notices.back();
	CHECK(said.item == "flask");
	CHECK(said.says.find("moved its temperature") != std::string::npos);
	CHECK(said.says.find("Switch the knob back to undo it") != std::string::npos);
	MESSAGE(said.says << " (" << moved.celsius - flask.celsius << " K)");

	knob(*l, "volume.expansion", true);
	CHECK(item(*l, "flask").celsius == doctest::Approx(flask.celsius).epsilon(1e-12));
	CHECK(warnings(*l, "flask") == before + 2); // (switched back: its move back told too)
	// it runs on, conserving, under either model
	knob(*l, "volume.expansion", false);
	wait(*l, 10.0);
	CHECK(l->view().conserved);
	CHECK_FALSE(l->failed());
}

TEST_CASE("ideal volumes: V1 off, a mercury thermometer's thread stands at its 25 C mark (its glass's own growth aside) in ice water and hot water alike; on, it reads each (Stage 370)") {
	const json bench_json = json::parse(read("data/benches/thermometer.json"));
	json off_json = bench_json;
	off_json["knobs"] = { { "volume.expansion", false } };
	auto off = open(off_json.dump());
	auto on = open(bench_json.dump());
	double reads[2][2] = {};
	for (int k = 0; k < 2; ++k) {
		lab::Lab &l = k == 0 ? *off : *on;
		wait(l, 2.0);
		int at = 0;
		for (const char *into : { "cold", "hot" }) {
			ok(l, json{ { "do", "stand" }, { "item", "thermo" }, { "in", into } }.dump());
			wait(l, 60.0);
			reads[k][at++] = item(l, "thermo").reads_c;
		}
	}
	MESSAGE("V1 off it reads " << reads[0][0] << " C in ice water and " << reads[0][1] << " C in hot; on " << reads[1][0] << " and " << reads[1][1]);
	CHECK(reads[1][1] - reads[1][0] > 40.0);
	for (const double c : reads[0]) {
		CHECK(c > 20.0);
		CHECK(c < 30.0);
	}
	CHECK(std::fabs(reads[0][1] - reads[0][0]) < 5.0);
	CHECK_FALSE(off->failed());
}

TEST_CASE("ideal volumes: V3 off, three capillaries standing in a beaker of water hold it at the beaker's level, no Jurin's height in any; on, the finest holds the most (Stage 370)") {
	const json bench_json = json::parse(read("data/benches/capillary.json"));
	json off_json = bench_json;
	off_json["knobs"] = { { "surface.capillarity", false } };
	auto off = open(off_json.dump());
	auto on = open(bench_json.dump());
	for (lab::Lab *l : { off.get(), on.get() }) {
		wait(*l, 20.0);
	}
	const lab::LabView a = off->view(), b = on->view();
	REQUIRE(a.tubings.size() == 3);
	REQUIRE(b.tubings.size() == 3);
	for (size_t k = 0; k < 3; ++k) {
		CAPTURE(a.tubings[k].id);
		MESSAGE(a.tubings[k].id << ": " << 10.0 * a.tubings[k].rise_cm << " mm off, " << 10.0 * b.tubings[k].rise_cm << " mm on");
		CHECK(std::fabs(a.tubings[k].rise_cm) < 0.1);
		CHECK(b.tubings[k].rise_cm > 1.0);
	}
	CHECK(a.conserved);
	CHECK_FALSE(off->failed());
}


TEST_CASE("ideal volumes: since Stage 341 S1 off moves an open beaker of potassium chloride solution's temperature (its heat of dilution, none in the ideal model): taken, never refused, and warned of; back, as it was (Stage 370)") {
	auto l = open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 25, "air_mol": 1000}, "items": [
		{"id": "brine", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [4, 7], "celsius": 25,
			"contents": {"water": {"g": 100}, "potassium_chloride_aq": {"mol": 0.25}}}]})");
	wait(*l, 2.0);
	const double was = item(*l, "brine").celsius;
	knob(*l, "activity.electrolyte", false);
	const double now = item(*l, "brine").celsius;
	MESSAGE("2.5 mol/kg of KCl: " << was << " C real, " << now << " C ideal; " << l->view().notices.back().says);
	CHECK(warnings(*l, "brine") == 1);
	CHECK(now != was);
	knob(*l, "activity.electrolyte", true);
	CHECK(item(*l, "brine").celsius == doctest::Approx(was).epsilon(1e-12));
	CHECK(lab::knobs::find("activity.electrolyte")->when == "warns");
	CHECK_FALSE(l->failed());
}
