// The safety gear and the person's four bars (GAME_SPEC §13.24 "Safety", Stage 1550,
// docs/TDD_1550_THE_GEAR.md): goggles, a lab coat, gloves and a gas mask, worn on the person rather than stood on a
// square; their eyes, body, hands and lungs, each a bar full at 1 and gone at 0, every one healing by the lungs' own
// law (Stage 1220) and not a second law that resembles it. Only the MASK has a cause here: the gloves wait on the burn
// table (Stage 1551), the goggles and coat on the spill stage.
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/quantity.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <optional>
#include <string>

namespace {

// a bench with the four pieces on its hook, a beaker of ammonia solution and a burner under it: boiled in the open,
// the ammonia goes into the room's air, which is how a room is fouled here (Stage 1220's own way of it). NIOSH gives
// ammonia a short-term limit of 35 ppm and 300 as immediately dangerous.
std::string bench(double ammonia_mol, bool burner = true) {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "gear": ["goggles", "lab_coat", "gloves", "gas_mask"],
		"room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "bath", "at": [14, 7], "kind": "vessel", "volume_ml": 2000, "wall": "glass", "glassware": "beaker", "wall_g": 300},
		{"id": "cup", "at": [8, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80,
			"contents": {"water": {"g": 100}, "ammonia_aq": {"mol": )" +
			std::to_string(ammonia_mol) + R"(}}})" + (burner ? R"(,
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25})" : "") + "]}";
}

// the boil that fouls the room
void boil(lab::Lab &l) {
	std::string why;
	REQUIRE_MESSAGE(l.command(R"({"do": "heat", "burner": "burner", "vessel": "cup"})", why), why);
	REQUIRE_MESSAGE(l.command(R"({"do": "valve", "burner": "burner", "to": 0.5})", why), why);
}

std::unique_ptr<lab::Lab> open(const std::string &text) {
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), why);
}

bool refused(lab::Lab &l, const std::string &command, std::string &why) {
	return !l.command(command, why);
}

void run(lab::Lab &l, double seconds) {
	std::string why;
	REQUIRE_MESSAGE(l.advance(static_cast<int64_t>(60 * seconds), why), why);
}

double read(const lab::Lab &l, const std::string &item, const std::string &what) {
	lab::Quantity q;
	q.item = item;
	q.what = what;
	const std::optional<double> v = lab::measure(l.view(), q);
	REQUIRE(v.has_value());
	return *v;
}

} // namespace

TEST_CASE("gear: the four bars start whole and read EXACTLY one, so a goal may test them (Stage 1550)") {
	auto l = open(bench(0.0, false));
	// exactly 1.0, not 0.9999: a puzzle marks a bench spoilt at "below 1", and a rounding tail would misfire it. The
	// law clamps, so a bar that has healed is 1 and not merely near it.
	for (const char *bar : { "lungs", "eyes", "body", "hands" }) {
		CHECK(read(*l, "", bar) == 1.0);
	}
	run(*l, 600.0);
	for (const char *bar : { "lungs", "eyes", "body", "hands" }) {
		CHECK(read(*l, "", bar) == 1.0); // (ten minutes of clean air moves none of them)
	}
}

TEST_CASE("gear: a piece is worn and taken off, and only what the bench puts out (Stage 1550)") {
	auto l = open(bench(0.0, false));
	CHECK(l->view().worn.empty());
	// what the bench OFFERS is in the view too, so the screen can grey a piece the bench lacks instead of offering a
	// click that would only be refused (Screen's HUD, Stage 1570)
	REQUIRE(l->view().gear.size() == 4);
	CHECK(l->view().gear[0] == "gas_mask"); // (a set: in its own order)
	CHECK(l->view().gear[3] == "lab_coat");
	ok(*l, R"({"do": "wear", "gear": "goggles"})");
	REQUIRE(l->view().worn.size() == 1);
	CHECK(l->view().worn[0] == "goggles");
	std::string why;
	CHECK(refused(*l, R"({"do": "wear", "gear": "goggles"})", why)); // (already on)
	ok(*l, R"({"do": "take_off", "gear": "goggles"})");
	CHECK(l->view().worn.empty());
	CHECK(refused(*l, R"({"do": "take_off", "gear": "goggles"})", why)); // (not on)
	// a bench that hangs nothing on its wall lends nothing: a puzzle meaning you to go without simply puts none out
	auto no_gear = open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "cup", "at": [8, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80}]})");
	CHECK(refused(*no_gear, R"({"do": "wear", "gear": "goggles"})", why));
	CHECK(no_gear->view().gear.empty()); // (and the screen sees that it offers none)
}

TEST_CASE("gear: a worn mask keeps the lungs' bar from falling in bad air, and bare lungs fall (Stage 1550)") {
	// a gram of ammonia boiled into the room: the same boil in two labs, one masked
	auto bare = open(bench(1.0));
	auto masked = open(bench(1.0));
	ok(*masked, R"({"do": "wear", "gear": "gas_mask"})");
	boil(*bare);
	boil(*masked);
	for (int minute = 0; minute < 20 && bare->view().lungs > 0.5; ++minute) {
		run(*bare, 60.0);
		run(*masked, 60.0);
	}
	MESSAGE("boiled: bare lungs " << bare->view().lungs << ", masked " << masked->view().lungs << ", the room "
								  << bare->view().room_air);
	CHECK(bare->view().lungs <= 0.5); // (it falls)
	CHECK(masked->view().lungs == 1.0); // (the mask takes that gas away from them entirely)
	// and the ROOM's air is as foul either way: a mask on your face does not clean a room
	CHECK(masked->view().room_air == doctest::Approx(bare->view().room_air).epsilon(0.001));
	CHECK(bare->view().room_air < 1.0);
}

TEST_CASE("gear: the mask taken off in bad air, and the bar falls from then on (Stage 1550)") {
	auto l = open(bench(1.0));
	ok(*l, R"({"do": "wear", "gear": "gas_mask"})");
	boil(*l);
	for (int minute = 0; minute < 10; ++minute) {
		run(*l, 60.0);
	}
	REQUIRE(l->view().lungs == 1.0); // (spared throughout)
	REQUIRE(l->view().room_air < 1.0); // (and the room is foul, so there is something to be spared from)
	ok(*l, R"({"do": "take_off", "gear": "gas_mask"})");
	for (int minute = 0; minute < 10 && l->view().lungs > 0.5; ++minute) {
		run(*l, 60.0);
	}
	CHECK(l->view().lungs <= 0.5); // (no longer spared)
	// and put back on, it stops falling and fills again, by the one law
	ok(*l, R"({"do": "wear", "gear": "gas_mask"})");
	const double worst = l->view().lungs;
	run(*l, 60.0);
	CHECK(l->view().lungs > worst);
}

// what `square_x` reads for an item, or nothing
std::optional<double> square(const lab::Lab &l, const std::string &item, const std::string &what = "square_x") {
	lab::Quantity q;
	q.item = item;
	q.what = what;
	return lab::measure(l.view(), q);
}

TEST_CASE("gear: a vessel's square is read where it stands and NOWHERE else (Stage 1550)") {
	auto l = open(bench(0.0, false));
	CHECK(read(*l, "cup", "square_x") == 8.0);
	CHECK(read(*l, "cup", "square_y") == 7.0);
	// nothing is read of what the bench does not hold, so a goal naming it is simply never met
	CHECK_FALSE(square(*l, "no_such_cup").has_value());

	SUBCASE("stowed in the cabinet: nothing, and its square again once it is put back") {
		ok(*l, R"({"do": "stow", "item": "cup"})");
		CHECK_FALSE(square(*l, "cup").has_value());
		CHECK_FALSE(square(*l, "cup", "square_y").has_value());
		ok(*l, R"({"do": "place", "item": "cup", "at": [3, 4]})");
		CHECK(read(*l, "cup", "square_x") == 3.0); // (its new square, not the one it left)
		CHECK(read(*l, "cup", "square_y") == 4.0);
	}
	SUBCASE("standing in another vessel: nothing") {
		ok(*l, R"({"do": "stand", "item": "cup", "in": "bath"})");
		CHECK_FALSE(square(*l, "cup").has_value());
		CHECK_FALSE(square(*l, "cup", "square_y").has_value());
		CHECK(read(*l, "bath", "square_x") == 14.0); // (the one it stands IN is still read, where it stands)
	}
	SUBCASE("thrown in the trash: nothing") {
		ok(*l, R"({"do": "trash", "item": "cup"})");
		CHECK_FALSE(square(*l, "cup").has_value());
	}
}

TEST_CASE("gear: what is worn and what is hurt live through a save (Stage 1550)") {
	auto l = open(bench(1.0));
	ok(*l, R"({"do": "wear", "gear": "goggles"})");
	ok(*l, R"({"do": "wear", "gear": "gloves"})");
	boil(*l); // (no mask: the bar falls, so there is something to carry through the save)
	for (int minute = 0; minute < 20 && l->view().lungs > 0.7; ++minute) {
		run(*l, 60.0);
	}
	const double hurt = l->view().lungs;
	REQUIRE(hurt < 1.0);
	const std::string saved = l->save();
	REQUIRE(!saved.empty());
	std::string why;
	auto again = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->view().lungs == doctest::Approx(hurt).epsilon(1e-9));
	REQUIRE(again->view().worn.size() == 2);
	CHECK(again->view().worn[0] == "gloves"); // (a set: in its own order, so two equal labs save alike)
	CHECK(again->view().worn[1] == "goggles");
	// and the bench still lends what it lent, or a loaded lab could take its goggles off and never put them back
	ok(*again, R"({"do": "take_off", "gear": "goggles"})");
	ok(*again, R"({"do": "wear", "gear": "goggles"})");
	ok(*again, R"({"do": "wear", "gear": "gas_mask"})");
}
