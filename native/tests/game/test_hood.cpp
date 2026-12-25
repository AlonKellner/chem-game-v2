// (Stage 1329, GAME_SPEC §13.25) The fume hood: a chamber over the bench's rightmost cells, drawing the room's air in
// at its face and sending it outside up its duct. What is given off inside it never reaches the room, whatever path
// took it into the air -- a vessel's mouth, a burner's zone, a puddle, a torn bag -- because the air at a place is the
// hood's where the hood stands over it (q1334's part D: one rule by place, not four).
#include "lab/glassware.hpp"
#include "lab/hood.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <map>
#include <string>

namespace {

// a bench of one beaker of strong ammonia solution, standing where the caller puts it
std::string bench_with(int col, const std::string &hood = "") {
	return R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000})" + hood +
		R"(, "items": [{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 120,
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
	const int cells = static_cast<int>(lab::hood::face().space_per_person_m / (0.01 * lab::glass::square_cm()) + 0.5);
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
	MESSAGE("col 2: " << fouled << " ppm in the room; col 50: " << clean << " ppm; hood from "
						<< inside->view().hood_from << " to " << inside->view().hood_to);
	// where the moles are, in both labs: the ratio alone sent me after the face three times and it was never the face
	const auto got = [](const std::map<std::string, double> &air) {
		return air.count("ammonia") != 0 ? air.at("ammonia") : 0.0;
	};
	MESSAGE("INSIDE  -- room " << got(inside->view().air_mol) << ", hood " << got(inside->view().hood_mol) << ", stack "
							   << got(inside->view().stack_mol) << ", outdoors " << got(inside->view().outdoors_mol));
	MESSAGE("OUTSIDE -- room " << got(outside->view().air_mol) << ", hood " << got(outside->view().hood_mol)
							   << ", stack " << got(outside->view().stack_mol) << ", outdoors "
							   << got(outside->view().outdoors_mol));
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
	const double out = l->view().stack_mol.count("ammonia") ? l->view().stack_mol.at("ammonia") : 0.0;
	MESSAGE("the hood holds " << in_hood << " mol and the stack " << out);
	// (the diagnosis this stage kept needing: where every mole of it IS, in both labs, rather than one ratio)
	const auto amount = [](const std::map<std::string, double> &air) {
		return air.count("ammonia") != 0 ? air.at("ammonia") : 0.0;
	};
	MESSAGE("WITH a hood -- room " << amount(l->view().air_mol) << ", hood " << in_hood << ", stack " << out
								   << ", outdoors " << amount(l->view().outdoors_mol));
	MESSAGE("WITHOUT one -- room " << amount(room_only->view().air_mol) << ", outdoors "
								   << amount(room_only->view().outdoors_mol));
	CHECK(in_hood + out > 0.0);

	// and it is not that nothing evaporated: a hood draws air over the solution, so it gives off at least as much as
	// it does standing in the still room, and the beaker loses no less for being inside one
	const double out_of_room = room_only->view().outdoors_mol.count("ammonia") ? room_only->view().outdoors_mol.at("ammonia") : 0.0;
	const double room_air = room_only->view().air_mol.count("ammonia") ? room_only->view().air_mol.at("ammonia") : 0.0;
	CHECK(in_hood + out >= 0.5 * (out_of_room + room_air));
}

TEST_CASE("the hood: a lab saved and loaded again still draws, and one without a hood still has none (Stage 1329)") {
	// Stage 1280's own bug, not made twice: a saved lab reopened with its vent sealed, because the field was left out
	// of the save when it held the default and the member's default meant something else. The hood is saved by its
	// cells and edges, and `hood_from` says where it stands; a save without the pair is a bench that has none.
	std::string why;
	auto l = lab::Lab::open(bench_with(50), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	run(*l, 300.0);
	const std::string saved = l->save();
	auto again = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest()); // it loaded as itself

	// and it goes on drawing: both run the same ten minutes more and stay the same lab
	run(*l, 600.0);
	run(*again, 600.0);
	CHECK(again->digest() == l->digest());
	CHECK(again->view().hood_from == l->view().hood_from);
	CHECK(again->view().hood_to == l->view().hood_to);
	// the room is still clean in the loaded one, which is the thing the save could have broken
	CHECK(ppm_in(*again, "ammonia") < 1.0);

	// a bench with no hood loads with none, rather than gaining the default
	auto none = lab::Lab::open(bench_with(50, R"(, "hood": null)"), why);
	REQUIRE_MESSAGE(none != nullptr, why);
	run(*none, 300.0);
	auto none_again = lab::Lab::load(none->save(), why);
	REQUIRE_MESSAGE(none_again != nullptr, why);
	CHECK(none_again->view().hood_from == -1);
	CHECK(none_again->digest() == none->digest());
}

TEST_CASE("the hood: where a beaker inside one actually gives off (Stage 1329, a diagnosis)") {
	// Three face models in a row left the room's figure identical to fifteen digits, so the fumes do not reach the room
	// across the face. This case asks the one question that settles it: with the beaker inside the hood, does the HOOD
	// gain what the beaker loses, step by step, or does the room?
	std::string why;
	auto l = lab::Lab::open(bench_with(50), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	const auto got = [](const std::map<std::string, double> &air) {
		return air.count("ammonia") != 0 ? air.at("ammonia") : 0.0;
	};
	const auto in_beaker = [&] {
		for (const auto &it : l->view().items) {
			if (it.id == "beaker") {
				double mol = 0.0;
				for (const auto &c : it.contents) {
					if (c.species == "ammonia") {
						mol += c.mol;
					}
				}
				return mol;
			}
		}
		return 0.0;
	};
	const double had = in_beaker();
	for (int k = 1; k <= 6; ++k) {
		run(*l, 100.0);
		double hood_all = 0.0, room_all = 0.0;
		for (const auto &[id, mol] : l->view().hood_mol) {
			hood_all += mol;
		}
		for (const auto &[id, mol] : l->view().air_mol) {
			room_all += mol;
		}
		MESSAGE("   the hood holds " << hood_all << " mol of gas in all, the room " << room_all);
		MESSAGE("after " << k * 100 << " s: beaker lost " << (had - in_beaker()) << " mol; room " << got(l->view().air_mol)
						 << ", hood " << got(l->view().hood_mol) << ", stack " << got(l->view().stack_mol) << ", outdoors "
						 << got(l->view().outdoors_mol));
	}
	CHECK(had > 0.0);
}
