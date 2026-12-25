// (Stage 1329, GAME_SPEC §13.25) The fume hood: a chamber over the bench's rightmost cells, drawing the room's air in
// at its face and sending it outside up its duct. What is given off inside it never reaches the room, whatever path
// took it into the air -- a vessel's mouth, a burner's zone, a puddle, a torn bag -- because the air at a place is the
// hood's where the hood stands over it (q1334's part D: one rule by place, not four).
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <string>

namespace {

// a bench of one beaker of strong ammonia solution, standing where the caller puts it
std::string bench_with(int col, const std::string &hood = "") {
	return R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000})" + hood +
		R"(, "items": [{"id": "beaker", "kind": "vessel", "volume_ml": 400, "wall": "glass", "glassware": "beaker",
		 "at": [)" + std::to_string(col) + R"(, 10], "contents": {"water": {"g": 200}, "ammonia_aq": {"mol": 2.0}}}]})";
}

double ppm_in(const lab::Lab &l, const std::string &gas) {
	double whole = 0.0, there = 0.0;
	for (const auto &[id, mol] : l.view().air_mol) {
		whole += mol;
		if (id == gas) {
			there = mol;
		}
	}
	return whole > 0.0 ? 1e6 * there / whole : 0.0;
}

void run(lab::Lab &l, double seconds) {
	std::string why;
	REQUIRE_MESSAGE(l.advance(static_cast<int64_t>(seconds * 60.0), why), why);
}

} // namespace

TEST_CASE("the hood: a bench has one over its rightmost cells, as wide as a person is owed (Stage 1329)") {
	std::string why;
	auto l = lab::Lab::open(bench_with(2), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	// the default is OSHA's own width for one person (C.4(b), 0.762 m), in the bench's own squares
	const int cells = static_cast<int>(std::lround(lab::hood::face().space_per_person_m / (0.01 * lab::glass::square_cm())));
	CHECK(cells == 22);
	// it stands at the right edge: a cell of the hood is a cell of the bench
	CHECK(l->save().find("\"hood\"") != std::string::npos);
}

TEST_CASE("the hood: what is given off inside it never reaches the room (Stage 1329)") {
	std::string why;
	auto outside = lab::Lab::open(bench_with(2), why); // the left of the bench, in the room's own air
	REQUIRE_MESSAGE(outside != nullptr, why);
	auto inside = lab::Lab::open(bench_with(50), why); // inside the hood's cells (34 to 55)
	REQUIRE_MESSAGE(inside != nullptr, why);

	run(*outside, 600.0);
	run(*inside, 600.0);

	// the same beaker of the same solution for the same ten minutes: in the room it fouls the air, in the hood it does
	// not. `air_mol` is the room's own air, so the hood's contents are not in it
	const double fouled = ppm_in(*outside, "ammonia"), clean = ppm_in(*inside, "ammonia");
	CHECK(fouled > 0.0);
	CHECK(clean < 0.01 * fouled);
}

TEST_CASE("the hood: a bench that says it has none keeps everything in the room (Stage 1329)") {
	std::string why;
	auto none = lab::Lab::open(bench_with(50, R"(, "hood": null)"), why);
	REQUIRE_MESSAGE(none != nullptr, why);
	auto with = lab::Lab::open(bench_with(50), why);
	REQUIRE_MESSAGE(with != nullptr, why);
	run(*none, 600.0);
	run(*with, 600.0);
	// the same beaker in the same place: with no hood over it, it fouls the room as any other place would
	CHECK(ppm_in(*none, "ammonia") > 100.0 * ppm_in(*with, "ammonia"));
	CHECK(none->save().find("\"hood\"") == std::string::npos);
}

TEST_CASE("the hood: a bench says where and how wide, and is refused where that is off the bench (Stage 1329)") {
	std::string why;
	CHECK(lab::Lab::open(bench_with(2, R"(, "hood": {"col": 40, "cols": 8})"), why) != nullptr);
	CHECK(lab::Lab::open(bench_with(2, R"(, "hood": {"col": 50, "cols": 10})"), why) == nullptr); // past the right edge
	CHECK(why.find("stands on the bench") != std::string::npos);
	CHECK(lab::Lab::open(bench_with(2, R"(, "hood": {"cols": 0})"), why) == nullptr); // a hood of no cells is no hood
	CHECK(lab::Lab::open(bench_with(2, R"(, "hood": 4)"), why) == nullptr); // not a number
	CHECK(why.find("an object") != std::string::npos);
}

TEST_CASE("the hood: the gas is outside the building, not gone (C1, Stage 1329)") {
	std::string why;
	auto l = lab::Lab::open(bench_with(50), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	auto room_only = lab::Lab::open(bench_with(50, R"(, "hood": null)"), why);
	REQUIRE_MESSAGE(room_only != nullptr, why);
	run(*l, 1200.0);
	run(*room_only, 1200.0);

	// the room's air is clean, and the ammonia is accounted for: some in the hood, the rest already outside. The
	// kernel's own C1 asserts through every step of a debug build besides, so this is the reading, not the proof.
	const double in_hood = l->view().hood_mol.count("ammonia") ? l->view().hood_mol.at("ammonia") : 0.0;
	const double out = l->view().outdoors_mol.count("ammonia") ? l->view().outdoors_mol.at("ammonia") : 0.0;
	MESSAGE("the hood holds ", in_hood, " mol and the outdoors ", out);
	CHECK(in_hood + out > 0.0);

	// and it is not that nothing evaporated: a hood draws air over the solution, so it gives off at least as much as
	// it does standing in the still room, and the beaker loses no less for being inside one
	const double out_of_room = room_only->view().outdoors_mol.count("ammonia") ? room_only->view().outdoors_mol.at("ammonia") : 0.0;
	const double room_air = room_only->view().air_mol.count("ammonia") ? room_only->view().air_mol.at("ammonia") : 0.0;
	CHECK(in_hood + out >= 0.5 * (out_of_room + room_air));
}
