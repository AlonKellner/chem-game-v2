// The knobs' areas (GAME_SPEC §13.19, Stage 360; docs/TDD_360_KNOB_AREAS.md): a rectangle of the bench's squares whose
// knobs are over the bench's for what stands in it (an item's own over them; the later area over one it overlaps); an
// item carried across its edge takes its new knobs at the next step; a lab with none saves and digests as before.
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <string>

namespace {

using nlohmann::json;

// two hot beakers of water, "in" at [4, 7] and "out" at [12, 7]; `bench_extra`: the bench's own fields
std::string bench(const std::string &bench_extra = "") {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000},)" + bench_extra + R"(
		"items": [
			{"id": "in", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [4, 7], "celsius": 80,
				"contents": {"water": {"g": 100}}},
			{"id": "out", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [12, 7], "celsius": 80,
				"contents": {"water": {"g": 100}}}
		]})";
}

// an area over "in"'s squares, and none of "out"'s
const char *const OVER_IN = R"("at": [2, 5], "size": [7, 7])";
const char *const SEALED = R"({"loss.room": false, "exchange.diffusion": false, "exchange.buoyancy": false})";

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

double celsius(const lab::Lab &l, const std::string &id) {
	const lab::LabView v = l.view();
	const auto at = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(at != v.items.end());
	return at->celsius;
}

// over the next 10 s, which of the two beakers cools: [in, out] (with the mouth's exchange off, only by the room's loss)
std::pair<bool, bool> cooling(lab::Lab &l) {
	ok(l, R"({"do": "wait", "seconds": 30})"); // (what a change leaves settled: its wall and head gas come to its water)
	const double in = celsius(l, "in"), out = celsius(l, "out");
	ok(l, R"({"do": "wait", "seconds": 30})");
	MESSAGE("in " << in << " C to " << celsius(l, "in") << " C, out " << out << " C to " << celsius(l, "out") << " C");
	return { in - celsius(l, "in") > 0.25, out - celsius(l, "out") > 0.25 };
}

// the mouth's exchange off at the bench: only the room's loss cools a beaker
const char *const DRY = R"("knobs": {"exchange.diffusion": false, "exchange.buoyancy": false},)";

} // namespace

TEST_CASE("knob areas: a beaker standing in an area with the room's loss off keeps its heat, one outside it on the same bench cools; the bench's area and the command's are one lab (Stage 360)") {
	auto file = open(bench(std::string(R"("areas": [{)") + OVER_IN + R"(, "knobs": )" + SEALED + "}],"));
	auto made = open(bench());
	ok(*made, std::string(R"({"do": "area", )") + OVER_IN + R"(, "knobs": )" + SEALED + "}");
	REQUIRE(made->view().areas.size() == 1);
	CHECK(made->view().areas[0].col == 2);
	CHECK(made->view().areas[0].w == 7);
	CHECK(made->view().areas[0].knobs.size() == 3);
	for (lab::Lab *l : { file.get(), made.get() }) {
		ok(*l, R"({"do": "wait", "seconds": 60})"); // (its wall come to its water, its head gas saturated)
	}
	const double in = celsius(*file, "in"), out = celsius(*file, "out");
	for (lab::Lab *l : { file.get(), made.get() }) {
		ok(*l, R"({"do": "wait", "seconds": 1200})");
	}
	MESSAGE("in the area: " << in << " C to " << celsius(*file, "in") << " C; outside it: " << out << " C to " << celsius(*file, "out") << " C");
	CHECK(std::fabs(celsius(*file, "in") - in) < 0.01);
	CHECK(celsius(*file, "out") < out - 5.0);
	CHECK(file->digest() == made->digest());
	CHECK(cooling(*file) == std::pair<bool, bool>{ false, true });
	CHECK_FALSE(file->failed());
}

TEST_CASE("knob areas: a beaker moved out of its area takes the bench's knobs at the next step, and one moved into it the area's (Stage 360)") {
	auto l = open(bench(DRY));
	ok(*l, std::string(R"({"do": "area", )") + OVER_IN + R"(, "knobs": {"loss.room": false}})");
	CHECK(cooling(*l) == std::pair<bool, bool>{ false, true });
	ok(*l, R"({"do": "move", "items": ["in"], "by": [14, 0]})");
	ok(*l, R"({"do": "move", "items": ["out"], "by": [-9, 0]})");
	ok(*l, R"({"do": "wait", "seconds": 1})");
	CHECK(cooling(*l) == std::pair<bool, bool>{ true, false });
}

TEST_CASE("knob areas: an item's own knob over its area's, its area's over the bench's, the later area over one it overlaps; an area's on is a real patch on an ideal bench (Stage 360)") {
	auto l = open(bench(R"("knobs": {"loss.room": false, "exchange.diffusion": false, "exchange.buoyancy": false},)"));
	CHECK(cooling(*l) == std::pair<bool, bool>{ false, false });
	// an area's on over the bench's off
	ok(*l, std::string(R"({"do": "area", )") + OVER_IN + R"(, "knobs": {"loss.room": true}})");
	CHECK(cooling(*l) == std::pair<bool, bool>{ true, false });
	// a later area over it, off: its knob over the earlier's
	ok(*l, R"({"do": "area", "at": [3, 8], "size": [4, 4]})");
	ok(*l, R"({"do": "knob", "id": "loss.room", "on": false, "area": 1})");
	CHECK(cooling(*l) == std::pair<bool, bool>{ false, false });
	// the item's own, over both
	ok(*l, R"({"do": "knob", "id": "loss.room", "on": true, "item": "in"})");
	CHECK(cooling(*l) == std::pair<bool, bool>{ true, false });
	ok(*l, R"({"do": "knob", "id": "loss.room", "on": false, "item": "in"})");
	ok(*l, R"({"do": "unarea", "area": 1})");
	CHECK(cooling(*l) == std::pair<bool, bool>{ false, false }); // (its own, off)
	REQUIRE(l->view().areas.size() == 1);
	// the bench's set on again takes the areas' on with it (an on over nothing off is none), as the items'
	ok(*l, R"({"do": "knob", "id": "loss.room", "on": true})");
	CHECK(l->view().areas[0].knobs.empty());
	// the item's own off let go (an on over nothing off is none), then a bench on, an earlier area off, a later area's
	// on over it: its own
	ok(*l, R"({"do": "knob", "id": "loss.room", "on": true, "item": "in"})");
	ok(*l, R"({"do": "knob", "id": "loss.room", "on": false, "area": 0})");
	CHECK(cooling(*l) == std::pair<bool, bool>{ false, true });
	ok(*l, R"({"do": "area", "at": [3, 8], "size": [4, 4], "knobs": {"loss.room": true}})");
	REQUIRE(l->view().areas[1].knobs.size() == 1);
	CHECK(cooling(*l) == std::pair<bool, bool>{ true, true });
	ok(*l, R"({"do": "unarea", "area": 1})");
	ok(*l, R"({"do": "knob", "id": "loss.room", "on": true, "area": 0})");
	CHECK(l->view().areas[0].knobs.empty());
	// a preset in an area: its knobs each the area's
	ok(*l, R"({"do": "preset", "id": "no_losses", "on": false, "area": 0})");
	CHECK_FALSE(l->view().areas[0].knobs.empty());
	ok(*l, R"({"do": "preset", "id": "no_losses", "on": true, "area": 0})");
	// (the mouth's exchange, off at the bench: on in the area, its own)
	CHECK(l->view().areas[0].knobs == std::map<std::string, bool>{ { "exchange.buoyancy", true }, { "exchange.diffusion", true } });
	CHECK_FALSE(l->failed());
}

TEST_CASE("knob areas: an area off the grid or of no squares, a knob of no such id in it, and an area there is not are refused with a reason (Stage 360)") {
	auto l = open(bench());
	std::string why;
	for (const char *c : { R"({"do": "area", "at": [26, 5], "size": [4, 4]})", R"({"do": "area", "at": [2, 5], "size": [0, 4]})", R"({"do": "area", "at": [-1, 0], "size": [2, 2]})" }) {
		CHECK_FALSE(l->command(c, why));
		CHECK(l->refusal().value_or(lab::Reason{}).id == "area_off_grid");
	}
	CHECK_FALSE(l->command(R"({"do": "area", "at": [2, 5], "size": [2, 2], "knobs": {"loss.nowhere": false}})", why));
	CHECK(l->refusal().value_or(lab::Reason{}).id == "area_knobs");
	CHECK_FALSE(l->command(R"({"do": "knob", "id": "loss.room", "on": false, "area": 0})", why));
	CHECK(l->refusal().value_or(lab::Reason{}).id == "no_such_area");
	CHECK_FALSE(l->command(R"({"do": "unarea", "area": 3})", why));
	CHECK(l->refusal().value_or(lab::Reason{}).id == "no_such_area");
	CHECK(l->view().areas.empty());
	CHECK(lab::Lab::open(bench(R"("areas": [{"at": [27, 14], "size": [3, 3]}],)"), why) == nullptr);
	CHECK(lab::Lab::open(bench(R"("areas": [{"at": [2, 5], "size": [3, 3], "knobs": {"stir.nowhere": false}}],)"), why) == nullptr);
	CHECK_FALSE(l->failed());
}

TEST_CASE("knob areas: a lab with areas, saved mid-run and loaded, goes on as the lab it was; one whose areas are all taken away is a lab with none, saved and digested as before (Stage 360)") {
	auto l = open(bench());
	ok(*l, std::string(R"({"do": "area", )") + OVER_IN + R"(, "knobs": )" + SEALED + "}");
	ok(*l, R"({"do": "wait", "seconds": 10})");
	CHECK(l->save().find("\"areas\"") != std::string::npos);
	std::string why;
	auto loaded = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(loaded != nullptr, why);
	CHECK(loaded->digest() == l->digest());
	for (lab::Lab *x : { l.get(), loaded.get() }) {
		ok(*x, R"({"do": "move", "items": ["in"], "by": [14, 0]})");
		ok(*x, R"({"do": "wait", "seconds": 10})");
	}
	CHECK(loaded->digest() == l->digest());
	// none left: as a lab that never had one
	auto none = open(bench());
	auto gone = open(bench());
	ok(*gone, std::string(R"({"do": "area", )") + OVER_IN + "}");
	ok(*gone, R"({"do": "unarea", "area": 0})");
	for (lab::Lab *x : { none.get(), gone.get() }) {
		ok(*x, R"({"do": "wait", "seconds": 10})");
	}
	CHECK(gone->save().find("\"areas\"") == std::string::npos);
	CHECK(gone->digest() == none->digest());
}
