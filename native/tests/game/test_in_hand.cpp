// A vessel in the hand is a place of its own (GAME_SPEC §13.24; Stage 1803, rows heldnested and heldoff). The user,
// 2026-12-31T19:22:24Z: "When picking up a vessel which was placed in another vessel, it should be treated as if it's
// just in the hand. So pouring should be possible, as well as rigging it into something else before placing it on the
// grid first. The only situation where it should go back is if the player lets go without placing it anywhere valid."
// And 2026-12-29T18:42:50Z: a vessel in the hand is cut off from the burner and from all it was rigged to.
//
// These cases are written BEFORE the mend, and each says what the lab does today, so a reader can see what changed.
#include "lab/conditions.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/smooth_screen.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace {

using json = nlohmann::json;

// puzzle 22, "Cooling for a change": the cup, the ice bath, the funnel and the flask, without its goals
std::string cold_back() {
	json b = json::parse(pupil::read("data/puzzles/cold_back.json"));
	b.erase("goals");
	return b.dump();
}

std::unique_ptr<lab::Lab> bench(const std::string &text) {
	std::string why;
	std::unique_ptr<lab::Lab> lab = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(lab != nullptr, why);
	return lab;
}

void command(lab::Lab &lab, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(lab.command(c, why), c << ": " << why);
}

// (a copy of its own: view() gives a new view each time, and a pointer into it was read after the view had gone; main's sanitizers, 2027-01-02)
std::shared_ptr<const lab::ItemView> thing(const lab::LabView &v, const std::string &id) {
	for (const lab::ItemView &i : v.items) {
		if (i.id == id) {
			return std::make_shared<const lab::ItemView>(i);
		}
	}
	return nullptr;
}

// every species of every vessel, in 1e-12 mol: what a lift and a return must not move by a single unit. The view gives
// moles as float64, so they are taken to the kernel's own integer of 1e-12 mol and compared as integers.
std::map<std::string, long long> all_matter(const lab::Lab &lab) {
	std::map<std::string, long long> by;
	for (const lab::ItemView &i : lab.view().items) {
		for (const lab::SubstanceView &a : i.contents) {
			by[a.species] += static_cast<long long>(std::llround(a.mol * 1e12));
		}
	}
	return by;
}

} // namespace

TEST_CASE("in hand: puzzle 22's cup is lifted out of the ice bath and poured into the funnel, by the hand's own presses (Stage 1803)") {
	std::unique_ptr<lab::Lab> lab = bench(cold_back());
	command(*lab, R"({"do": "stand", "item": "cup", "in": "bath"})");
	REQUIRE(thing(lab->view(), "cup")->stands_in == "bath");

	// TODAY: "not_lifted_from_bench" -- a vessel standing in another is not a thing on the bench a hand lifts. The
	// user's wish is that it IS, and that the bath lets go of it.
	std::string why;
	const bool lifted = lab->command(R"({"do": "lift", "item": "cup"})", why);
	CHECK_MESSAGE(lifted, "the cup standing in the bath could not be lifted: " << why);
	if (!lifted) {
		return; // (the rest says nothing until it can be)
	}
	const std::shared_ptr<const lab::ItemView> cup = thing(lab->view(), "cup");
	CHECK_MESSAGE(cup->in_hand, "the cup was lifted and is not in the hand");
	CHECK_MESSAGE(cup->stands_in.empty(), "the cup is in the hand and still stands in \"" << cup->stands_in << "\"");

	// and it pours, where a standing vessel may not ("take_out_first")
	const double was_ml = cup->liquid_ml;
	REQUIRE(was_ml > 1.0);
	std::string pour_why;
	const bool poured = lab->command(R"({"do": "pour", "from": "cup", "to": "funnel", "ml": 5})", pour_why);
	CHECK_MESSAGE(poured, "the cup in the hand would not pour into the funnel: " << pour_why);
	if (poured) {
		std::string ran;
		REQUIRE_MESSAGE(lab->advance(120, ran), ran); // two seconds of pouring
		MESSAGE("the cup: " << was_ml << " mL before the pour, " << thing(lab->view(), "cup")->liquid_ml << " mL after");
		CHECK(thing(lab->view(), "cup")->liquid_ml < was_ml);
	}
}

TEST_CASE("in hand: a lift and a return move no matter at all, to the integer (Stage 1803)") {
	std::unique_ptr<lab::Lab> lab = bench(cold_back());
	command(*lab, R"({"do": "stand", "item": "cup", "in": "bath"})");
	const std::map<std::string, long long> before = all_matter(*lab);
	std::string why;
	if (!lab->command(R"({"do": "lift", "item": "cup"})", why)) {
		MESSAGE("the cup could not be lifted from the bath yet: " << why);
		return;
	}
	REQUIRE(lab->command(R"({"do": "set_down", "item": "cup"})", why));
	const std::map<std::string, long long> after = all_matter(*lab);
	CHECK_MESSAGE(before == after, "a lift and a return moved matter");
	// and it is back where it was, as it was
	CHECK(thing(lab->view(), "cup")->stands_in == "bath");
}

// `heldoff`, the user 2026-12-29T18:42:50Z: a vessel in the hand is cut off from the burner and from all it was rigged
// to, until it is put back. The Judge, 2027-01-01: a flame left burning with nothing over it stays burning.
//
// "Cut off from the burner" is not "nothing warms it". A burning lamp puts its heat into the air above it, and a vessel
// held right over that flame stands in that hot gas, as it would in a real lab: measured, it rises 0.54 C in 30 s where
// it rose 1.67 C standing on the burner, and a bystander cup across the bench rises nothing at all. So what the lift
// cuts is the BURNER'S OWN path -- `under`, the heat a burner gives the vessel it carries -- and what remains is the
// room. Two laws, the first written before any number was read, the second against the bystander:
//   held over the flame, it warms STRICTLY LESS than it did standing on the burner; and
//   carried away from the flame's square, it warms as the bystander does, within 0.05 C.
TEST_CASE("in hand: a vessel lifted off a burner is cut off from it, the flame burns on, and the return puts it back (Stage 1803)") {
	const std::string heated = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "cup", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [30, 22], "contents": {"water": {"g": 100}}},
		{"id": "other", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [8, 22], "contents": {"water": {"g": 100}}},
		{"id": "lamp", "kind": "spirit_burner", "fuel_g": 30, "at": [44, 22]}]})";
	std::unique_ptr<lab::Lab> lab = bench(heated);
	command(*lab, R"({"do": "heat", "burner": "lamp", "vessel": "cup"})");
	command(*lab, R"({"do": "light", "burner": "lamp"})");
	std::string ran;
	REQUIRE_MESSAGE(lab->advance(600, ran), ran); // ten seconds over the flame
	const double over_flame = thing(lab->view(), "cup")->celsius - thing(lab->view(), "other")->celsius;
	MESSAGE("over the flame for 10 s, the cup is " << over_flame << " C above the bystander");

	command(*lab, R"({"do": "lift", "item": "cup"})");
	const lab::LabView held = lab->view();
	CHECK_MESSAGE(thing(held, "cup")->in_hand, "the cup was lifted and is not in the hand");
	const std::shared_ptr<const lab::ItemView> flame = thing(held, "lamp");
	CHECK_MESSAGE(flame->lit, "the flame went out when the cup was lifted off it: a flame with nothing over it burns on");
	// (Stage 1803) the RECORD of the rig stands while the cup is merely held over it -- the picture is drawn from it
	// (the tripod, the gauze, the burner's own place) and cutting it at the lift moved the whole rig in a frame of no
	// time (sm1_rows.5, quota's guided pour). What the lift cuts is the HEAT, which the rise below holds to 5e-7 C
	CHECK_MESSAGE(flame->under >= 0, "the lamp let go of the cup at the lift: the rig's record is the picture's, and it stands until the cup is set down elsewhere");

	const double cup_at = thing(held, "cup")->celsius, other_at = thing(held, "other")->celsius;
	REQUIRE_MESSAGE(lab->advance(1800, ran), ran); // half a minute in the hand, over a burning flame
	const double in_hand_rise = thing(lab->view(), "cup")->celsius - cup_at;
	const double bystander_rise = thing(lab->view(), "other")->celsius - other_at;
	MESSAGE("in the hand, still over the flame's square, 30 s: the cup rose " << in_hand_rise << " C, the bystander " << bystander_rise << " C");

	// THE CONTROL, and the only honest one: the cup carries its own hot wall, which goes on warming its water wherever
	// the hand takes it (measured: the same 0.098 C in 30 s, carried 14 squares or 18). So the flame's delivery is read
	// by snuffing it at the moment of the lift and running the same 30 s: everything else is identical, wall and all,
	// so any difference between the two is the flame still reaching the held cup. The limit, written before the run:
	// equal within 0.02 C, or the lift has not cut the burner off.
	std::unique_ptr<lab::Lab> snuffed = bench(heated);
	command(*snuffed, R"({"do": "heat", "burner": "lamp", "vessel": "cup"})");
	command(*snuffed, R"({"do": "light", "burner": "lamp"})");
	REQUIRE_MESSAGE(snuffed->advance(600, ran), ran);
	command(*snuffed, R"({"do": "lift", "item": "cup"})");
	command(*snuffed, R"({"do": "snuff", "burner": "lamp"})");
	const double snuffed_at = thing(snuffed->view(), "cup")->celsius;
	REQUIRE_MESSAGE(snuffed->advance(1800, ran), ran);
	const double snuffed_rise = thing(snuffed->view(), "cup")->celsius - snuffed_at;
	MESSAGE("in the hand with the flame snuffed, 30 s: the cup rose " << snuffed_rise << " C (burning: " << in_hand_rise << " C)");
	CHECK_MESSAGE(std::abs(in_hand_rise - snuffed_rise) <= 0.02,
			"the burning flame reached the cup in the hand: it rose " << in_hand_rise << " C where the same cup with the flame snuffed rose " << snuffed_rise << " C");

	// CARRIED somewhere of its own and set down: it stays there, and the lamp carries nothing
	command(*lab, R"({"do": "move", "items": ["cup"], "by": [-18, 0]})");
	command(*lab, R"({"do": "set_down", "item": "cup"})");
	CHECK_MESSAGE(thing(lab->view(), "lamp")->under < 0, "the cup was carried away and set down, and the lamp is still under it");
}

// The other half of the same rule: the hand lets go over NOTHING valid -- it never carried it anywhere -- so the vessel
// goes back under the burner it was lifted off, and the flame is its own again.
TEST_CASE("in hand: lifted off a burner and let go at once, the vessel is back under it and warms again (Stage 1803)") {
	const std::string heated = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "cup", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [30, 22], "contents": {"water": {"g": 100}}},
		{"id": "other", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [8, 22], "contents": {"water": {"g": 100}}},
		{"id": "lamp", "kind": "spirit_burner", "fuel_g": 30, "at": [44, 22]}]})";
	std::unique_ptr<lab::Lab> lab = bench(heated);
	command(*lab, R"({"do": "heat", "burner": "lamp", "vessel": "cup"})");
	command(*lab, R"({"do": "light", "burner": "lamp"})");
	std::string ran;
	REQUIRE_MESSAGE(lab->advance(300, ran), ran);
	command(*lab, R"({"do": "lift", "item": "cup"})");
	REQUIRE(thing(lab->view(), "lamp")->under >= 0); // (Stage 1803) the heat is cut, the record stands: the cup has gone nowhere
	command(*lab, R"({"do": "set_down", "item": "cup"})");
	const lab::LabView back = lab->view();
	const int under = thing(back, "lamp")->under;
	const bool back_under = under >= 0 && back.items[static_cast<size_t>(under)].id == "cup"; // (doctest reads one comparison)
	CHECK_MESSAGE(back_under, "let go over nothing valid, and the cup is not back under the lamp it was lifted off");

	const double cup_back = thing(back, "cup")->celsius, other_back = thing(back, "other")->celsius;
	REQUIRE_MESSAGE(lab->advance(1800, ran), ran);
	const double back_rise = thing(lab->view(), "cup")->celsius - cup_back;
	const double by_rise = thing(lab->view(), "other")->celsius - other_back;
	MESSAGE("back on the burner for 30 s: the cup rose " << back_rise << " C, the bystander " << by_rise << " C");
	CHECK_MESSAGE(back_rise > by_rise + 0.05, "the cup is back under the lamp and the flame does not reach it");
}

// A bench saved with a cup in the hand opens again with it in the hand (Stage 1559, main's own case: a goal its mark does
// not meet stays unmet, the digest unmoved). The way back is not written: what the save has says it. A burner keeps its
// record of what was lifted off it, and a cup out of a bath is held over the bath's own square, which no two else share;
// so let go over nothing it goes back in the loaded lab as in the one that saved (the Judge, 2179 and 2027-01-01).
TEST_CASE("in hand: a save keeps the hand, and what it holds goes back where it was lifted from (Stage 1803)") {
	std::unique_ptr<lab::Lab> lab = bench(cold_back());
	command(*lab, R"({"do": "stand", "item": "cup", "in": "bath"})");
	command(*lab, R"({"do": "lift", "item": "cup"})");
	const std::string saved = lab->save();
	CHECK_MESSAGE(saved.find("was_in") == std::string::npos, "the save writes the hand's way back, which an older game would not know");
	CHECK_MESSAGE(saved.find("was_under") == std::string::npos, "the save writes the hand's way back to a burner");

	// the lab that wrote it is untouched, and the save holds the hand (Stage 1559)
	CHECK_MESSAGE(thing(lab->view(), "cup")->in_hand, "saving put the cup down in the player's own lab");
	std::string why;
	std::unique_ptr<lab::Lab> again = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	const std::shared_ptr<const lab::ItemView> cup = thing(again->view(), "cup");
	CHECK_MESSAGE(cup->in_hand, "the save was made with a full hand and opened with an empty one");
	CHECK_MESSAGE(cup->stands_in.empty(), "the cup opened still standing in \"" << cup->stands_in << "\", though the hand holds it");
	const std::map<std::string, long long> before = all_matter(*lab), after = all_matter(*again);
	CHECK_MESSAGE(before == after, "the save and its load hold different matter");

	// let go over nothing in the loaded lab: the square it is held over is the bath's, and says where it came from
	command(*again, R"({"do": "set_down", "item": "cup"})");
	const std::shared_ptr<const lab::ItemView> down = thing(again->view(), "cup");
	CHECK_FALSE(down->in_hand);
	CHECK_MESSAGE(down->stands_in == "bath", "let go over nothing in the loaded lab, the cup did not go back into its bath: two vessels stand on one square");

	// and in the lab that saved, which never stopped holding it, the way back is still there
	command(*lab, R"({"do": "set_down", "item": "cup"})");
	CHECK_MESSAGE(thing(lab->view(), "cup")->stands_in == "bath", "the hand that held it all along forgot the bath");
}

TEST_CASE("in hand: a cup lifted off a lit burner and saved opens in the hand, the burner under nothing and burning (Stage 1803)") {
	const std::string heated = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "cup", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [30, 22], "contents": {"water": {"g": 100}}},
		{"id": "lamp", "kind": "spirit_burner", "fuel_g": 30, "at": [44, 22]}]})";
	std::unique_ptr<lab::Lab> lab = bench(heated);
	command(*lab, R"({"do": "heat", "burner": "lamp", "vessel": "cup"})");
	command(*lab, R"({"do": "light", "burner": "lamp"})");
	command(*lab, R"({"do": "lift", "item": "cup"})");
	REQUIRE(thing(lab->view(), "lamp")->under >= 0); // (Stage 1803) the heat cut, the record standing: the cup has gone nowhere yet

	std::string why;
	std::unique_ptr<lab::Lab> again = lab::Lab::load(lab->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	const lab::LabView v = again->view();
	CHECK_MESSAGE(thing(v, "cup")->in_hand, "the save was made with the cup in the hand and opened with an empty hand");
	CHECK_MESSAGE(thing(v, "lamp")->lit, "the lamp went out across the save");
	// (Stage 1803) the rig's RECORD crosses the save with the hand, and no heat with it: what the lift cut is the heat's
	// own path, and a save carries that cut as it carries the hand (Stage 1559). Held over a burning lamp for half a
	// minute in the loaded bench, the cup must rise no more than the one the flame was snuffed under did: 5e-7 C
	std::string ran;
	const double was = thing(again->view(), "cup")->celsius;
	REQUIRE_MESSAGE(again->advance(1800, ran), ran);
	const double rose = thing(again->view(), "cup")->celsius - was;
	MESSAGE("in the hand in the LOADED bench, 30 s over the burning lamp: the cup rose " << rose << " C");
	CHECK_MESSAGE(rose < 0.02, "the loaded bench heated a cup that is in the hand: it rose " << rose << " C");
}

// The hard edge the Judge named: the old place is taken while it was held. It is put on the bench where it stands and
// the bench says so -- "put down beside ..., its place is taken" -- which is the stage's only new words.
TEST_CASE("in hand: the place it was lifted from is taken while it is held, so it is put down beside and said (Stage 1803)") {
	std::unique_ptr<lab::Lab> lab = bench(cold_back());
	command(*lab, R"({"do": "stand", "item": "cup", "in": "bath"})");
	command(*lab, R"({"do": "lift", "item": "cup"})");
	command(*lab, R"({"do": "stand", "item": "flask", "in": "bath"})"); // the bath's place, taken while the cup is held
	std::string why;
	REQUIRE_MESSAGE(lab->command(R"({"do": "set_down", "item": "cup"})", why), why);
	const lab::LabView v = lab->view();
	const std::shared_ptr<const lab::ItemView> cup = thing(v, "cup");
	CHECK_MESSAGE(cup->stands_in.empty(), "the cup went back into the bath where \"flask\" now stands");
	CHECK_MESSAGE(!cup->in_hand, "it was set down and is still in the hand");
	bool said = false;
	for (const lab::Notice &n : v.notices) {
		if (n.says.find("its place is taken") != std::string::npos) {
			said = true;
			MESSAGE("the bench says: " << n.says);
		}
	}
	CHECK_MESSAGE(said, "nothing was said when the cup could not go back to the place it was lifted from");
}

// The rest of the user's sentence, 2026-12-31T19:22:24Z: "So pouring should be possible, as well as rigging it into
// something else before placing it on the grid first." A vessel in the hand takes every command a vessel on the bench
// takes: here it is stood into another vessel straight out of the bath, with no set-down in between.
TEST_CASE("in hand: a vessel lifted out of the bath is stood into another without being set down first (Stage 1803)") {
	std::unique_ptr<lab::Lab> lab = bench(cold_back());
	command(*lab, R"({"do": "stand", "item": "cup", "in": "bath"})");
	command(*lab, R"({"do": "lift", "item": "cup"})");
	REQUIRE(thing(lab->view(), "cup")->in_hand);
	std::string why;
	const bool stood = lab->command(R"({"do": "stand", "item": "cup", "in": "flask"})", why);
	CHECK_MESSAGE(stood, "the cup in the hand could not be stood into the flask: " << why);
	if (stood) {
		CHECK(thing(lab->view(), "cup")->stands_in == "flask");
	}
}

// The Judge, 2179: "The thermometer: do NOT refuse the lift. It goes with the cup, as in a real hand, so the cup can
// be carried, poured from and stood in the bath with it." Main refused the carry -- "cannot be moved as it is:
// \"thermo\" depends on where it stands" -- because anything standing IN a vessel pins it (Stage 71). A vessel IN THE
// HAND now carries what stands in it instead, as a real hand does, and nothing else about a move changes.
TEST_CASE("in hand: a cup carries its thermometer, and is poured from and stood in a bath with it (Stage 1803)") {
	const std::string rigged = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "cup", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [10, 22], "contents": {"water": {"g": 100}}},
		{"id": "bath", "kind": "vessel", "glassware": "beaker", "volume_ml": 1000, "wall": "glass", "wall_g": 200, "at": [30, 22], "contents": {"water": {"g": 400}}},
		{"id": "far", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [44, 22]},
		{"id": "thermo", "kind": "vessel", "glassware": "thermometer", "volume_ml": 0.6, "wall": "glass", "wall_g": 0.5, "at": [18, 22]}]})";
	std::unique_ptr<lab::Lab> lab = bench(rigged);
	command(*lab, R"({"do": "stand", "item": "thermo", "in": "cup"})");
	const std::map<std::string, long long> before = all_matter(*lab);
	std::string why;
	REQUIRE_MESSAGE(lab->command(R"({"do": "lift", "item": "cup"})", why), why);

	// CARRIED, which main refused: the pair moves together and stays a pair
	REQUIRE_MESSAGE(lab->command(R"({"do": "move", "items": ["cup"], "by": [8, 0]})", why), why);
	const lab::LabView moved = lab->view();
	const std::shared_ptr<const lab::ItemView> cup = thing(moved, "cup"), thermo = thing(moved, "thermo");
	CHECK_MESSAGE(thermo->stands_in == "cup", "the thermometer was left behind when the hand carried the cup");
	const bool together = thermo->col == 26 && cup->col == 18; // each carried the same eight squares, keeping its own place in the pair
	CHECK_MESSAGE(together, "the cup went to [" << cup->col << ", " << cup->row << "] and its thermometer to ["
			<< thermo->col << ", " << thermo->row << "]: the hand did not carry them as one");

	// the carry moved no matter at all: nothing has run yet, so this is the hand's own doing and nothing else
	const std::map<std::string, long long> carried = all_matter(*lab);
	CHECK_MESSAGE(before == carried, "carrying the cup and its thermometer moved matter");

	// POURED FROM, with the thermometer still in it
	const double was = thing(lab->view(), "cup")->liquid_ml;
	REQUIRE_MESSAGE(lab->command(R"({"do": "pour", "from": "cup", "to": "far", "ml": 5})", why), why);
	std::string ran;
	REQUIRE_MESSAGE(lab->advance(600, ran), ran);
	const double gave = was - thing(lab->view(), "cup")->liquid_ml;
	MESSAGE("poured from the hand with a thermometer in it: " << gave << " mL of its " << was << " mL");
	CHECK_MESSAGE(gave > 4.5, "a cup with a thermometer in it poured " << gave << " mL where 5 mL was asked");

	// STOOD IN THE BATH with it, which main refused as well ("it is joined to something")
	REQUIRE_MESSAGE(lab->command(R"({"do": "stand", "item": "cup", "in": "bath"})", why), why);
	const lab::LabView in_bath = lab->view();
	CHECK_MESSAGE(thing(in_bath, "cup")->stands_in == "bath", "the cup with its thermometer did not go into the bath");
	CHECK_MESSAGE(thing(in_bath, "thermo")->stands_in == "cup", "the thermometer left the cup when the cup went into the bath");
	// (no conservation check across the pour: it runs ten seconds of the lab, in which an open vessel gives water to
	// the room's air, and the room is not one of the vessels all_matter weighs)
}

// The same edge at the burner: while the cup is held, another vessel goes over the lamp. The cup is put down where it
// stands and the bench says the same words it says of a bath, because the case is the same one -- the place it came
// from is not free any more.
TEST_CASE("in hand: the burner it was lifted off carries another vessel by the time it is let go (Stage 1803)") {
	const std::string two = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "cup", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [30, 22], "contents": {"water": {"g": 100}}},
		{"id": "other", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [8, 22], "contents": {"water": {"g": 100}}},
		{"id": "lamp", "kind": "spirit_burner", "fuel_g": 30, "at": [44, 22]}]})";
	std::unique_ptr<lab::Lab> lab = bench(two);
	command(*lab, R"({"do": "heat", "burner": "lamp", "vessel": "cup"})");
	command(*lab, R"({"do": "light", "burner": "lamp"})");
	command(*lab, R"({"do": "lift", "item": "cup"})");
	command(*lab, R"({"do": "heat", "burner": "lamp", "vessel": "other"})"); // the lamp's place, taken while the cup is held
	std::string why;
	REQUIRE_MESSAGE(lab->command(R"({"do": "set_down", "item": "cup"})", why), why);

	const lab::LabView v = lab->view();
	const int under = thing(v, "lamp")->under;
	const bool still_other = under >= 0 && v.items[static_cast<size_t>(under)].id == "other";
	CHECK_MESSAGE(still_other, "the cup put back took the lamp from the vessel that had gone over it");
	bool said = false;
	for (const lab::Notice &n : v.notices) {
		if (n.says.find("its place is taken") != std::string::npos && n.item == "cup") {
			said = true;
			MESSAGE("the bench says: " << n.says);
		}
	}
	CHECK_MESSAGE(said, "nothing was said when the cup could not go back over the lamp it was lifted off");
}

// The rule is one rule, not a rule about ice baths: over EVERY bench and puzzle the game ships, each vessel that stands
// in another is lifted out, let go again where the hand found it, and weighed both times. Nothing may be lost, and
// every one of them must go back where it came from.
TEST_CASE("in hand: over every shipped bench, each vessel standing in another is lifted out and let go back (Stage 1803)") {
	std::vector<std::string> files;
	for (const char *dir : { "/data/benches", "/data/puzzles" }) {
		for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + dir)) {
			if (f.path().extension() == ".json") {
				files.push_back(f.path().string());
			}
		}
	}
	std::sort(files.begin(), files.end());
	REQUIRE(files.size() >= 200); // (as Stage 1782 counts them: 120 benches and 80 puzzles)

	int benches = 0, nested = 0, lifted = 0, back = 0, made = 0, held_down = 0;
	for (const std::string &f : files) {
		json b = json::parse(pupil::read(f.substr(std::string(CHEM_REPO_ROOT).size() + 1)));
		b.erase("goals"); // a goal met on the way is not this case's business
		const std::string name = std::filesystem::path(f).stem().string();
		CAPTURE(name);
		std::string why;
		std::unique_ptr<lab::Lab> lab = lab::Lab::open(b.dump(), why);
		CHECK_MESSAGE(lab != nullptr, why);
		if (lab == nullptr) {
			continue;
		}
		++benches;
		std::vector<std::string> inner;
		for (const lab::ItemView &i : lab->view().items) {
			if (!i.stands_in.empty() && !i.in_hand) {
				inner.push_back(i.id);
			}
		}
		if (inner.empty()) {
			// the bench ships no vessel standing in another, so one is MADE: the first pair the bench will take, at
			// most thirty tries, and the case goes on with that. Without this the sweep would be two benches wide.
			std::vector<std::string> vessels;
			for (const lab::ItemView &i : lab->view().items) {
				if (i.kind == "vessel" && i.stands_in.empty() && !i.in_hand) {
					vessels.push_back(i.id);
				}
			}
			int tries = 0;
			for (size_t a = 0; a < vessels.size() && inner.empty(); ++a) {
				for (size_t c = 0; c < vessels.size() && inner.empty() && tries < 30; ++c) {
					if (a == c) {
						continue;
					}
					++tries;
					if (lab->command(json{ { "do", "stand" }, { "item", vessels[a] }, { "in", vessels[c] } }.dump(), why)) {
						inner.push_back(vessels[a]);
						++made;
					}
				}
			}
		}
		for (const std::string &id : inner) {
			const std::shared_ptr<const lab::ItemView> was = thing(lab->view(), id);
			if (was == nullptr) {
				continue;
			}
			const std::string outer = was->stands_in;
			++nested;
			const std::map<std::string, long long> before = all_matter(*lab);
			if (!lab->command(json{ { "do", "lift" }, { "item", id } }.dump(), why)) {
				// (a jar the air holds down keeps what is under it: `place` refuses it in the same words)
				MESSAGE(name << ": \"" << id << "\" standing in \"" << outer << "\" is not lifted: " << why);
				std::string placed;
				CHECK_FALSE(lab->command(json{ { "do", "place" }, { "item", id }, { "at", { 0, 0 } } }.dump(), placed));
				CHECK(why == placed);
				CHECK(thing(lab->view(), outer)->chamber);
				++held_down;
				continue;
			}
			++lifted;
			const std::shared_ptr<const lab::ItemView> held = thing(lab->view(), id);
			const bool in_hand = held != nullptr && held->in_hand; // (doctest reads one comparison)
			const bool out_of_it = held != nullptr && held->stands_in.empty();
			CHECK_MESSAGE(in_hand, name << ": \"" << id << "\" was lifted and is not in the hand");
			CHECK_MESSAGE(out_of_it, name << ": \"" << id << "\" is in the hand and still stands in something");
			REQUIRE_MESSAGE(lab->command(json{ { "do", "set_down" }, { "item", id } }.dump(), why), name << ": " << why);
			const std::shared_ptr<const lab::ItemView> down = thing(lab->view(), id);
			const bool home = down != nullptr && down->stands_in == outer;
			CHECK_MESSAGE(home, name << ": \"" << id << "\" was lifted out of \"" << outer << "\" and let go where it was, and stands in \""
					<< (down == nullptr ? std::string("nothing") : down->stands_in) << "\"");
			back += home ? 1 : 0;
			const std::map<std::string, long long> after = all_matter(*lab);
			CHECK_MESSAGE(before == after, name << ": lifting \"" << id << "\" out of \"" << outer << "\" and letting it go moved matter");
		}
	}
	MESSAGE(benches << " benches and puzzles opened, " << nested << " vessels standing in another (" << made
			<< " of them stood there by this case), " << lifted << " lifted out by the hand, " << back << " back where they were");
	CHECK(benches >= 200);
	CHECK(nested >= 100); // the rule is read on a hundred benches and more, not on the two that ship a nest
	CHECK(lifted + held_down == nested); // every one of them: the rule is general
	CHECK(back == lifted);
}

// The Judge, 2179, on still 5: the flask looked empty after the pour and the jar still read its full 22 mL. So the
// pour from the hand is read here against the same pour from the bench -- the same two vessels, the same 5 mL, once
// with the jar standing and once with it held. Whatever the hand does to a pour, the two must agree.
TEST_CASE("in hand: a vessel pours from the hand exactly as it pours from the bench (Stage 1803)") {
	const std::string pair = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "jar", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [16, 22], "contents": {"water": {"g": 22}}},
		{"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 90, "at": [30, 22]}]})";
	double standing = 0.0, held = 0.0;
	for (const bool lift : { false, true }) {
		std::unique_ptr<lab::Lab> lab = bench(pair);
		if (lift) {
			command(*lab, R"({"do": "lift", "item": "jar"})");
			REQUIRE(thing(lab->view(), "jar")->in_hand);
		}
		const double was = thing(lab->view(), "jar")->liquid_ml;
		std::string why;
		const bool poured = lab->command(R"({"do": "pour", "from": "jar", "to": "flask", "ml": 5})", why);
		CHECK_MESSAGE(poured, (lift ? "held: " : "standing: ") << why);
		std::string ran;
		REQUIRE_MESSAGE(lab->advance(600, ran), ran);
		const double went = was - thing(lab->view(), "jar")->liquid_ml;
		const double got = thing(lab->view(), "flask")->liquid_ml;
		MESSAGE(std::string(lift ? "from the hand" : "from the bench") << ": the jar gave " << went << " mL, the flask took " << got << " mL");
		(lift ? held : standing) = got;
	}
	CHECK_MESSAGE(standing > 4.5, "the pour of 5 mL from the bench did not reach the flask either: " << standing << " mL");
	CHECK_MESSAGE(std::abs(held - standing) <= 0.01, "a pour from the hand is not the pour from the bench: " << held << " mL against " << standing << " mL");
}

// THE SCREEN'S OWN HAND, which is what the user asked for (2026-12-31T19:22:24Z: "when holding a vessel inside another
// one and lifting it"). The lab's rule is reachable only if the screen asks for it, and until this stage it did not:
// ui_controls.cpp asked the lab to lift a thing only where its place was "bench", and a cup in an ice bath stands "in".
// So the pointer is driven here as a person drives it: the cup pressed in the bath and carried to the funnel.
TEST_CASE("in hand: the pointer lifts the cup out of the ice bath and carries it, on puzzle 22's own bench (Stage 1803)") {
	std::string why;
	json b = json::parse(pupil::read("data/puzzles/cold_back.json"));
	b.erase("goals");
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(b.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	const auto frames = [&](int n) {
		for (int k = 0; k < n; ++k) {
			ui->frame(1.0 / 60.0);
			ui->draw();
		}
	};
	frames(10);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "stand", "item": "cup", "in": "bath"})", why), why);
	frames(10);
	REQUIRE(thing(ui->lab().view(), "cup")->stands_in == "bath");

	float cx = 0.0f, cy = 0.0f, fx = 0.0f, fy = 0.0f;
	REQUIRE(ui->locate("item:cup", cx, cy));
	REQUIRE(ui->locate("item:funnel", fx, fy));
	ui->pointer(cx, cy, false);
	frames(2);
	ui->pointer(cx, cy, true); // pressed on the cup, in the bath
	frames(2);
	ui->pointer(cx, cy, false);
	frames(4);
	// pressed and not yet moved, the hand has not got it: the picture is rising it out of the bath, and the lab still
	// has it in there, which is what lets the bath's level fall as it rises (Stage 646, and smooth_screen's own case)
	const std::shared_ptr<const lab::ItemView> pressed = thing(ui->lab().view(), "cup");
	const bool not_yet = pressed != nullptr && !pressed->in_hand;
	CHECK_MESSAGE(not_yet, "the cup was in the hand at the press, before the picture had it clear of the bath's mouth");
	const bool still_in = pressed != nullptr && pressed->stands_in == "bath";
	CHECK_MESSAGE(still_in, "the press alone took it out of the bath");

	for (int k = 1; k <= 20; ++k) { // carried to the funnel, as a person's hand carries it
		ui->pointer(cx + (fx - cx) * static_cast<float>(k) / 20.0f, cy + (fy - cy) * static_cast<float>(k) / 20.0f, false);
		frames(1);
	}
	// carried clear of the mouth, the hand has it, and it is out of the bath
	const std::shared_ptr<const lab::ItemView> held = thing(ui->lab().view(), "cup");
	const bool lifted = held != nullptr && held->in_hand;
	CHECK_MESSAGE(lifted, "the pointer carried the cup out of the ice bath and the screen never lifted it");
	const bool out_of_the_bath = held != nullptr && held->stands_in.empty(); // (doctest reads one comparison)
	CHECK_MESSAGE(out_of_the_bath, "the cup is in the screen's hand and still stands in the bath");
	const double was = thing(ui->lab().view(), "cup")->liquid_ml;
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "pour", "from": "cup", "to": "funnel", "ml": 5})", why), why);
	frames(600); // ten seconds of it
	const double gave = was - thing(ui->lab().view(), "cup")->liquid_ml;
	MESSAGE("carried by the pointer and poured: the cup gave " << gave << " mL of its " << was << " mL");
	CHECK_MESSAGE(gave > 4.5, "the cup carried by the screen's own hand poured " << gave << " mL where 5 mL was asked");
}

// The user, 2026-12-29T18:42:50Z: "The same is true for any rigged vessel." The Judge, 2179, asks what a lift does to
// each rig. This case reads all four on one bench and writes down what the lab does: the funnel standing on the flask,
// the tube laid from the flask to another vessel, the clamp, and the rack.
TEST_CASE("in hand: every rig a vessel can be in, and what a lift does to it (Stage 1803)") {
	const std::string rigged = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 90, "at": [16, 22], "contents": {"water": {"g": 50}}},
		{"id": "funnel", "kind": "vessel", "glassware": "filter_funnel", "volume_ml": 100, "wall": "glass", "wall_g": 40, "at": [16, 12]},
		{"id": "far", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [40, 22]},
		{"id": "clamped", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [30, 22], "clamped": true}]})";
	std::unique_ptr<lab::Lab> lab = bench(rigged);
	std::string why;

	SUBCASE("a funnel standing on the flask comes with it, and is still on it when it is let go") {
		command(*lab, R"({"do": "attach", "item": "funnel", "to": "flask"})");
		REQUIRE_MESSAGE(lab->command(R"({"do": "lift", "item": "flask"})", why), why);
		const std::shared_ptr<const lab::ItemView> on = thing(lab->view(), "funnel");
		MESSAGE("the funnel while the flask is held: place \"" << on->place << "\", on \"" << on->stands_in << "\"");
		REQUIRE_MESSAGE(lab->command(R"({"do": "set_down", "item": "flask"})", why), why);
		const std::shared_ptr<const lab::ItemView> after = thing(lab->view(), "funnel");
		CHECK_MESSAGE(after->place != "cabinet", "the funnel was put away when the flask it sat on was lifted");
	}

	SUBCASE("a clamped vessel is no thing a hand lifts at all: main's own rule since Stage 1199") {
		const bool took = lab->command(R"({"do": "lift", "item": "clamped"})", why);
		CHECK_MESSAGE(!took, "a clamped vessel was lifted out of its clamp");
		MESSAGE("the clamp: " << why);
	}

	SUBCASE("a tube standing in a rack: what the lift does to it, written down") {
		std::unique_ptr<lab::Lab> racked = bench(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
			{"id": "rack", "kind": "rack", "at": [2, 13]},
			{"id": "tube", "kind": "vessel", "glassware": "test_tube", "volume_ml": 18, "wall": "glass", "wall_g": 25, "at": [16, 2], "contents": {"water": {"g": 5}}}]})");
		REQUIRE_MESSAGE(racked->command(R"({"do": "load", "rack": "rack", "item": "tube"})", why), why);
		const std::shared_ptr<const lab::ItemView> in_rack = thing(racked->view(), "tube");
		MESSAGE("a tube loaded into a rack: place \"" << in_rack->place << "\", stands in \"" << in_rack->stands_in << "\"");
		const bool took = racked->command(R"({"do": "lift", "item": "tube"})", why);
		MESSAGE("lifting it out of the rack by hand: " << (took ? std::string("done") : why));
		if (took) {
			CHECK_MESSAGE(thing(racked->view(), "tube")->in_hand, "the rack's tube was lifted and is not in the hand");
			REQUIRE_MESSAGE(racked->command(R"({"do": "set_down", "item": "tube"})", why), why);
			MESSAGE("let go over nothing, it is at place \"" << thing(racked->view(), "tube")->place << "\"");
		}
	}

	SUBCASE("a tube laid into the flask: cut off while the flask is held, and joined again when it is let go") {
		// the tube is laid straight down into the flask's mouth, in the bench's centimetres
		const lab::LabView v0 = lab->view();
		const std::shared_ptr<const lab::ItemView> f = thing(v0, "flask");
		const double square = lab::glass::square_cm();
		const double x = (f->col + 0.5 * f->w) * square, floor_cm = (v0.rows - (f->row + f->h)) * square;
		const std::string path = "[[" + std::to_string(x) + ", " + std::to_string(floor_cm + 1.0) + "], ["
				+ std::to_string(x) + ", " + std::to_string(floor_cm + 40.0) + "]]";
		const bool laid = lab->command(R"({"do": "tubing", "id": "tube", "bore_mm": 5, "path": )" + path + "}", why);
		MESSAGE("laying a tube into the flask: " << (laid ? std::string("done") : why));
		REQUIRE(laid);
		const auto ends_in_flask = [&]() {
			for (const lab::TubingView &t : lab->view().tubings) {
				if (t.id == "tube") {
					return t.a.item >= 0 || t.b.item >= 0; // an end inside a vessel (TubingView::End::item)
				}
			}
			return false;
		};
		CHECK_MESSAGE(ends_in_flask(), "the tube was laid into the flask and no end of it is in a vessel");
		REQUIRE_MESSAGE(lab->command(R"({"do": "lift", "item": "flask"})", why), why);
		MESSAGE("a tube's end in it, the flask lifted: an end still in a vessel? " << ends_in_flask());
		CHECK_MESSAGE(ends_in_flask(), "a tube's end left the flask merely because a hand held it where it stood");

		// carried away, the tube stays on the bench and its end is in nothing: the geometry does the cutting, and it
		// needs no rule of its own
		REQUIRE_MESSAGE(lab->command(R"({"do": "move", "items": ["flask"], "by": [10, 0]})", why), why);
		MESSAGE("carried ten squares: an end in a vessel? " << ends_in_flask());
		CHECK_MESSAGE(!ends_in_flask(), "the flask was carried ten squares away and the tube's end went with it");
		REQUIRE_MESSAGE(lab->command(R"({"do": "move", "items": ["flask"], "by": [-10, 0]})", why), why);
		REQUIRE_MESSAGE(lab->command(R"({"do": "set_down", "item": "flask"})", why), why);
		MESSAGE("carried back and let go: an end in a vessel again? " << ends_in_flask());
		CHECK_MESSAGE(ends_in_flask(), "the flask was carried back to the tube and the tube did not find it again");
	}
}

// What the five failing experiments were telling me (the kernel run on 3e6ea33e5: yield, copper_ore, copper_cycle,
// sulfate, separate). My first lift ran the lab's own "unheat" command to cut the burner off -- but that command is
// the player TAKING THE BURNER AWAY: it calls to_storage and sets the burner's square to -1, so picking up a beaker
// made the burner leave the bench for the cabinet, and every step after it in those tutorials was on a bench that had
// lost its burner. A lift must only break the rig. This case holds it to that.
TEST_CASE("in hand: a vessel lifted off a gas burner leaves the burner standing on its own square (Stage 1803)") {
	const std::string b = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [16, 22], "contents": {"water": {"g": 100}}},
		{"id": "funnel", "kind": "vessel", "glassware": "filter_funnel", "volume_ml": 100, "wall": "glass", "wall_g": 40, "at": [36, 22]},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25, "at": [46, 22]}]})";
	std::unique_ptr<lab::Lab> lab = bench(b);
	command(*lab, R"({"do": "heat", "burner": "burner", "vessel": "beaker"})");
	command(*lab, R"({"do": "valve", "burner": "burner", "to": 0.65})");
	std::string ran;
	REQUIRE_MESSAGE(lab->advance(600, ran), ran);
	const std::shared_ptr<const lab::ItemView> was = thing(lab->view(), "burner");
	const int col = was->col, row = was->row;
	const std::string place = was->place;
	REQUIRE(col >= 0);

	std::string why;
	REQUIRE_MESSAGE(lab->command(R"({"do": "lift", "item": "beaker"})", why), why);
	const std::shared_ptr<const lab::ItemView> now = thing(lab->view(), "burner");
	// (Stage 1803) the heat is cut at the lift; the rig's RECORD, which the picture is drawn from, stands until the
	// beaker is carried off -- and the burner does not stir from its square either way
	CHECK_MESSAGE(now->under >= 0, "the burner let go of the beaker at the lift: the record stands until it is carried off");
	const bool stayed = now->col == col && now->row == row && now->place == place;
	CHECK_MESSAGE(stayed, "lifting the beaker moved the burner off its square: it is at [" << now->col << ", " << now->row
			<< "] in \"" << now->place << "\" where it stood at [" << col << ", " << row << "] in \"" << place << "\"");
	MESSAGE("the burner after the lift: [" << now->col << ", " << now->row << "] in \"" << now->place << "\", under " << now->under);

	// and the whole gesture those tutorials make: pour it all into the funnel, carry it off, set it down
	REQUIRE_MESSAGE(lab->command(R"({"do": "pour", "from": "beaker", "to": "funnel", "all": true})", why), why);
	REQUIRE_MESSAGE(lab->advance(600, ran), ran);
	REQUIRE_MESSAGE(lab->command(R"({"do": "move", "items": ["beaker"], "by": [4, 0]})", why), why);
	REQUIRE_MESSAGE(lab->command(R"({"do": "set_down", "item": "beaker"})", why), why);
	const std::shared_ptr<const lab::ItemView> after = thing(lab->view(), "burner");
	// (the beaker is somewhere else now, so the burner is under nothing: on the bench where it was SEEN, under where the
	// beaker stood at [16, 22], not back at the square it had before it was put there, and not in the cabinet)
	const bool on_the_bench = after->place == "bench" && after->under < 0 && after->valve > 0.0;
	CHECK_MESSAGE(on_the_bench, "the burner is not on the bench and burning once the beaker is carried off: \"" << after->place << "\"");
	const bool where_seen = after->col >= 16 && after->col < 20;
	CHECK_MESSAGE(where_seen, "the burner went to column " << after->col << " as the beaker left it: it was seen under the beaker, from column 16");
	CHECK_MESSAGE(thing(lab->view(), "funnel")->liquid_ml > 99.0, "the pour from the hand did not reach the funnel");
}

// (Stage 1803; the Judge's conditions, 2027-01-01) a bench under a hand at a person's pace, its picture walked for what
// changes at once (SM1): the hand rests, presses, glides and lets go; the walk begins at rest
namespace {

struct HandWalk {
	double clock_ms = 0.0;
	std::string text;
	std::unique_ptr<lab::Ui> ui;
	std::unique_ptr<lab::SmoothScreen> screen;
	std::unique_ptr<lab::SmoothWalk> walk;
	float x = 960.0f, y = 20.0f;

	std::unique_ptr<lab::Ui> open() {
		std::string no;
		auto made = lab::Ui::open(text, no);
		REQUIRE_MESSAGE(made != nullptr, no);
		made->set_clock([this] { return clock_ms += 0.25; });
		return made;
	}
	explicit HandWalk(std::string bench, const std::vector<std::string> &commands = {}, int settled = 60) : text(std::move(bench)) {
		ui = open();
		for (const std::string &c : commands) {
			std::string why;
			REQUIRE_MESSAGE(ui->lab().command(c, why), c << ": " << why);
		}
		frames(settled, false);
	}
	void frames(int n, bool down) {
		for (int k = 0; k < n; ++k) {
			ui->pointer(x, y, down);
			walk ? walk->frame(1.0 / 60.0) : ui->frame(1.0 / 60.0);
		}
	}
	void glide(float to_x, float to_y, int n, bool down) {
		const float from_x = x, from_y = y;
		for (int k = 1; k <= n; ++k) {
			x = from_x + (to_x - from_x) * static_cast<float>(k) / static_cast<float>(n);
			y = from_y + (to_y - from_y) * static_cast<float>(k) / static_cast<float>(n);
			frames(1, down);
		}
	}
	void reach_to(const std::string &what) { // (as a hand reaches it: a shut panel over it by its booknote, reach.hpp)
		std::vector<std::array<float, 2>> way;
		REQUIRE_MESSAGE(reach::way_to(*ui, what, x, y, false, way), "not on the screen: " << what);
		for (const auto &to : way) {
			glide(to[0], to[1], 30, false);
			frames(20, false);
		}
		REQUIRE_MESSAGE(ui->name_at(x, y) == what, "under the hand: " << ui->name_at(x, y));
	}
	void begin() {
		std::vector<lab::SmoothExcluded> declared;
		std::vector<std::string> excluded;
		std::string refused;
		REQUIRE_MESSAGE(lab::smooth_excluded(pupil::read("data/smooth.json"), declared, refused), refused);
		for (const lab::SmoothExcluded &e : declared) {
			excluded.push_back(e.id);
		}
		REQUIRE_FALSE(ui->hand_busy()); // (a walk begins where its screen can be placed)
		screen = std::make_unique<lab::SmoothScreen>(*ui, [this] { return open(); });
		walk = std::make_unique<lab::SmoothWalk>(*screen, lab::SmoothMeasure{}, excluded);
		walk->keep_scenes(true);
		walk->frame(1.0 / 60.0); // (before any pointer: a place the walk can play again from, whatever the first pointer does)
		frames(2, false);
	}
	lab::ItemView item(const std::string &id) const {
		const std::shared_ptr<const lab::ItemView> v = thing(ui->lab().view(), id);
		REQUIRE_MESSAGE(v != nullptr, id);
		return *v;
	}
	double gap_mm(const std::string &burner) const {
		double gap = 0.0;
		int over = 0;
		ui->flame_floor(burner, gap, over);
		return gap * 1e3;
	}
	// the bodies at the tile that are in one of its two scenes as they are in none of the other's: shape, rectangle
	static std::string changed_by(const lab::SmoothFound &f) {
		namespace L = lab::optics_layout;
		const auto bodies = [&](const std::shared_ptr<const lab::OpticsScene> &scene) {
			std::vector<std::array<float, 8>> out;
			const size_t at = static_cast<size_t>(L::HEADER_VECS) * 4, each = static_cast<size_t>(L::BODY_VECS) * 4;
			for (size_t b = 0; scene && b < static_cast<size_t>(L::MAX_BODIES) && at + (b + 1) * each <= scene->table.size(); ++b) {
				std::array<float, 8> r{};
				std::copy_n(&scene->table[at + b * each], 8, r.begin());
				const auto fx = static_cast<float>(f.move.x), fy = static_cast<float>(f.move.y);
				if (r[2] > 0.0f && r[0] < fx + 48.0f && r[0] + r[2] > fx - 16.0f && r[1] < fy + 48.0f && r[1] + r[3] > fy - 16.0f) {
					out.push_back(r);
				}
			}
			return out;
		};
		const auto was = bodies(f.before), now = bodies(f.after);
		std::string text;
		const auto only = [&](const char *when, const auto &in, const auto &not_in) {
			for (const auto &r : in) {
				if (std::find(not_in.begin(), not_in.end(), r) == not_in.end()) {
					text += std::string("\n    ") + when;
					for (const float v : r) {
						text += " " + std::to_string(v);
					}
				}
			}
		};
		only("before", was, now);
		only("after", now, was);
		return text;
	}
	void held_smooth() {
		walk->finish();
		for (const lab::SmoothFound &f : walk->report().found) {
			MESSAGE("changed at once at " << f.screen_s << " s of the walk, a frame of " << f.frame_s * 1e9 << " ns: the tile at " << f.move.x << "," << f.move.y << ", " << f.move.samples << " samples, "
					<< f.move.eye << " on the eye, " << f.move.tiles << " tiles; " << f.alike << " alike; excluded: " << f.excluded << changed_by(f));
		}
		CHECK(walk->report().shown > 0);
		CHECK(screen->failure() == "");
		CHECK(lab::check_SM1(walk->report()) == "");
	}
};

// a beaker of water on a tripod over a lit Bunsen, and a second Bunsen, lit, with nothing over it
const char *const OVER_A_FLAME = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [20, 22], "contents": {"water": {"g": 100}}},
	{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25, "at": [40, 22]}]})";
const std::vector<std::string> LIT = { R"({"do": "heat", "burner": "burner", "vessel": "beaker"})", R"({"do": "valve", "burner": "burner", "to": 0.65})" };

} // namespace

TEST_CASE("in hand: a beaker lifted off a lit Bunsen, carried away, brought back and set down by the pointer: nothing changes at once (Stage 1803)") {
	HandWalk h(OVER_A_FLAME, LIT);
	h.reach_to("item:beaker");
	h.begin();
	const float bx = h.x, by = h.y;
	const double rigged = h.gap_mm("burner");
	CHECK(rigged > 0.0);
	h.glide(bx, by - 120.0f, 30, true);
	h.glide(bx - 260.0f, by - 120.0f, 40, true);
	CHECK(h.item("beaker").in_hand);
	CHECK(h.gap_mm("burner") == 0.0); // (Stage 557, the user: what is in the hand is before the flame, no floor for it)
	h.glide(bx, by - 120.0f, 40, true);
	h.glide(bx, by, 30, true);
	h.frames(75, false);
	h.held_smooth();
	CHECK_FALSE(h.item("beaker").in_hand); // put back over it, the burner heats it again
	CHECK(h.item("burner").under >= 0);
	CHECK(h.gap_mm("burner") == doctest::Approx(rigged));
}

TEST_CASE("in hand: a beaker lifted off a lit Bunsen and set down on the bench: the burner stays where it was seen, and nothing changes at once (Stage 1803)") {
	HandWalk h(OVER_A_FLAME, LIT);
	h.reach_to("item:beaker");
	h.begin();
	const float bx = h.x, by = h.y;
	h.glide(bx, by - 60.0f, 20, true);
	h.glide(bx + 330.0f, by + 60.0f, 45, true);
	h.frames(75, false);
	h.held_smooth();
	CHECK_FALSE(h.item("beaker").in_hand);
	CHECK(h.item("burner").under < 0);
	CHECK(h.item("burner").flame_shows());
	CHECK(h.item("burner").place == "bench");
	CHECK(h.item("burner").col < 24); // (under where the beaker stood, not the square it was taken from long before)
}

TEST_CASE("in hand: a beaker carried past a lit Bunsen not its own changes nothing at once (Stage 1803)") {
	HandWalk h(OVER_A_FLAME, { R"({"do": "valve", "burner": "burner", "to": 0.65})" });
	h.reach_to("item:beaker");
	h.begin();
	const float bx = h.x, by = h.y;
	float fx = 0.0f, fy = 0.0f;
	REQUIRE(h.ui->place_of("item:burner", fx, fy));
	h.glide(bx, by - 90.0f, 20, true);
	h.glide(fx + 200.0f, by - 90.0f, 60, true);
	h.frames(75, false);
	h.held_smooth();
	CHECK_FALSE(h.item("beaker").in_hand);
}

// the rise (the Judge, question 2255): what a thing needs to come clear of where it stood is fixed the moment it is clear
TEST_CASE("in hand: a cup in a bath let go before it is clear goes back down, lifted out it rises on, and lifted again from the bench it rises by the bench's own measure (Stage 1803)") {
	HandWalk h(cold_back(), { R"({"do": "stand", "item": "cup", "in": "bath"})" });
	h.reach_to("item:cup");
	h.begin();
	const float cx = h.x, cy = h.y;
	h.glide(cx, cy - 25.0f, 15, true); // not yet clear: back down
	h.frames(40, false);
	CHECK(h.item("cup").stands_in == "bath");
	CHECK_FALSE(h.item("cup").in_hand);
	h.x = cx;
	h.y = cy;
	h.frames(10, false);
	h.glide(cx, cy - 260.0f, 45, true); // clear, and on
	CHECK(h.item("cup").in_hand);
	CHECK(h.item("cup").stands_in.empty());
	h.glide(cx - 260.0f, cy - 40.0f, 45, true);
	h.frames(60, false);
	CHECK(h.item("cup").place == "bench");
	CHECK_FALSE(h.item("cup").in_hand);
	h.reach_to("item:cup"); // and again, from the bench
	const float ax = h.x, ay = h.y;
	h.glide(ax - 120.0f, ay - 80.0f, 30, true);
	CHECK(h.item("cup").in_hand);
	h.frames(60, false);
	h.held_smooth();
}

TEST_CASE("in hand: a game saved with the beaker in the hand over its lit burner opens with nothing jumping, and the burner has it back (Stage 1803)") {
	std::string why;
	std::unique_ptr<lab::Lab> lab = bench(OVER_A_FLAME);
	for (const std::string &c : LIT) {
		command(*lab, c);
	}
	REQUIRE_MESSAGE(lab->advance(120, why), why);
	command(*lab, R"({"do": "lift", "item": "beaker"})");
	std::unique_ptr<lab::Lab> again = lab::Lab::load(lab->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == lab->digest());
	// let go of in each, the same lab on: the record is the way back, and it crosses the save
	command(*lab, R"({"do": "set_down", "item": "beaker"})");
	command(*again, R"({"do": "set_down", "item": "beaker"})");
	CHECK(thing(again->view(), "burner")->under >= 0);
	REQUIRE_MESSAGE(lab->advance(600, why), why);
	REQUIRE_MESSAGE(again->advance(600, why), why);
	CHECK(again->digest() == lab->digest());
	CHECK(thing(again->view(), "beaker")->celsius == thing(lab->view(), "beaker")->celsius);
}

TEST_CASE("in hand: a game opened from a save with a vessel in the hand, out of its bath or off its burner: nothing jumps in its first frames, and it is back where it was (Stage 1803)") {
	struct Row {
		std::string bench, item;
		std::vector<std::string> first;
	};
	for (const Row &row : { Row{ OVER_A_FLAME, "beaker", LIT }, Row{ cold_back(), "cup", { R"({"do": "stand", "item": "cup", "in": "bath"})" } } }) {
		CAPTURE(row.item);
		std::string why;
		std::unique_ptr<lab::Lab> lab = bench(row.bench);
		for (const std::string &c : row.first) {
			command(*lab, c);
		}
		REQUIRE_MESSAGE(lab->advance(120, why), why);
		command(*lab, json{ { "do", "lift" }, { "item", row.item } }.dump());
		HandWalk h(lab->save(), {}, 0);
		h.begin();
		h.frames(45, false);
		h.held_smooth();
		CHECK_FALSE(h.item(row.item).in_hand);
		CHECK((h.item(row.item).stands_in == "bath" || h.item("burner").under >= 0));
	}
}

// (Stage 1803; the Judge's condition 6) the hand's two words are told once each in a carry, whatever the gesture does
// between: a beaker lifted off its lit burner, poured into a funnel, and let go over nothing
TEST_CASE("in hand: a whole carry with a pour in it tells the lab one lift and one set_down (Stage 1803)") {
	json b = json::parse(OVER_A_FLAME);
	b["items"].push_back(json::parse(R"({"id": "funnel", "kind": "vessel", "glassware": "filter_funnel", "volume_ml": 100, "wall": "glass", "wall_g": 40, "at": [30, 22]})"));
	HandWalk h(b.dump(), LIT);
	h.reach_to("item:beaker");
	h.ui->record("test");
	h.ui->take_journal();
	const float bx = h.x, by = h.y;
	h.glide(bx + 60.0f, by - 90.0f, 20, true);
	h.frames(5, true);
	REQUIRE(h.item("beaker").in_hand);
	std::string why;
	REQUIRE_MESSAGE(h.ui->lab().command(R"({"do": "pour", "from": "beaker", "to": "funnel", "ml": 5})", why), why);
	h.frames(120, true);
	CHECK(h.item("beaker").in_hand);
	h.glide(bx, by, 20, true); // and let go where it stood
	h.frames(40, false);
	CHECK_FALSE(h.item("beaker").in_hand);
	CHECK(h.item("burner").under >= 0);
	const std::string journal = h.ui->take_journal();
	const auto times = [&](const std::string &word) {
		int n = 0;
		for (size_t at = journal.find(word); at != std::string::npos; at = journal.find(word, at + 1)) {
			++n;
		}
		return n;
	};
	CHECK(times("\\\"lift\\\"") + times("\"do\":\"lift\"") == 1);
	CHECK(times("\\\"set_down\\\"") + times("\"do\":\"set_down\"") == 1);
}

TEST_CASE("in hand: a lift the lab refuses, from under a pumped bell jar, leaves the vessel where it stands and the hand empty (Stage 1803)") {
	const std::string b = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "jar", "kind": "vessel", "volume_ml": 3000, "wall": "glass", "glassware": "bell_jar", "wall_g": 900, "at": [20, 14]},
		{"id": "cup", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 30, "at": [40, 22], "contents": {"water": {"g": 20}}}]})";
	HandWalk h(b, { R"({"do": "stand", "item": "cup", "in": "jar"})", R"({"do": "cap", "item": "jar", "to": 0})", R"({"do": "pump", "item": "jar", "on": true})" });
	std::string why;
	REQUIRE_MESSAGE(h.ui->lab().advance(20 * 60, why), why);
	CHECK_FALSE(h.ui->lab().command(R"({"do": "lift", "item": "cup"})", why));
	CHECK_MESSAGE(why.find("let air in first") != std::string::npos, why);
	h.reach_to("item:cup");
	const float cx = h.x, cy = h.y;
	h.glide(cx, cy - 300.0f, 40, true); // and by the pointer: dragged well clear, and let go on the bench
	h.glide(cx + 500.0f, cy, 30, true);
	h.frames(40, false);
	CHECK_FALSE(h.item("cup").in_hand);
	CHECK(h.item("cup").stands_in == "jar");
	CHECK_FALSE(h.ui->hand_busy());
}

TEST_CASE("in hand: a vessel lifted out of a drying oven and put elsewhere leaves the oven on its own square (Stage 1803)") {
	json b = json::parse(pupil::read("data/benches/yield.json"));
	std::string vessel;
	for (const json &i : b["items"]) {
		if (vessel.empty() && i.value("glassware", "") == "beaker") {
			vessel = i["id"];
		}
	}
	REQUIRE_FALSE(vessel.empty());
	// out by the command and out by the hand: the same lab after, the vessel cooling the same
	std::array<double, 2> celsius{};
	for (const bool by_hand : { false, true }) {
		CAPTURE(by_hand);
		std::unique_ptr<lab::Lab> lab = bench(b.dump());
		const lab::ItemView before = *thing(lab->view(), "oven");
		command(*lab, json{ { "do", "heat" }, { "burner", "oven" }, { "vessel", vessel } }.dump());
		command(*lab, R"({"do": "valve", "burner": "oven", "to": 1})");
		command(*lab, R"({"do": "wait", "seconds": 900})");
		const double hot = thing(lab->view(), vessel)->celsius;
		if (by_hand) {
			command(*lab, json{ { "do", "lift" }, { "item", vessel } }.dump());
		}
		command(*lab, json{ { "do", "place" }, { "item", vessel }, { "at", { 2, 2 } } }.dump());
		if (by_hand) {
			command(*lab, json{ { "do", "set_down" }, { "item", vessel } }.dump());
		}
		const lab::ItemView after = *thing(lab->view(), "oven");
		CHECK(after.under < 0);
		CHECK(after.place == "bench");
		CHECK(after.col == before.col);
		CHECK(after.row == before.row);
		command(*lab, R"({"do": "wait", "seconds": 900})");
		celsius[by_hand ? 1 : 0] = thing(lab->view(), vessel)->celsius;
		MESSAGE("hot " << hot << " C, 900 s out of the oven " << celsius[by_hand ? 1 : 0] << " C");
		CHECK(hot > 50.0);
		CHECK(celsius[by_hand ? 1 : 0] < 0.5 * hot);
	}
	CHECK(celsius[1] == doctest::Approx(celsius[0]).epsilon(1e-3));
}

// (Stage 1803: the nine experiments of a drying oven failed on the runners: the dish was put in while the hand held it, had
// not changed its square, and its set_down let go of the oven it had just been given)
TEST_CASE("in hand: what a vessel is given while it is held stays when it is let go: an oven, a burner, the burner it was lifted off (Stage 1803)") {
	const char *const b = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 30, "at": [10, 20], "contents": {"water": {"g": 20}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25, "at": [24, 20]},
		{"id": "oven", "kind": "oven", "celsius": 110, "conductance": 0.3, "at": [40, 20]}]})";
	for (const std::string given : { "oven", "burner" }) {
		for (const bool from_it : { false, true }) { // (from the bench; or lifted off it, and given back to it before it is let go)
			CAPTURE(given);
			CAPTURE(from_it);
			std::unique_ptr<lab::Lab> lab = bench(b);
			const std::string heat = json{ { "do", "heat" }, { "burner", given }, { "vessel", "dish" } }.dump();
			if (from_it) {
				command(*lab, heat);
			}
			command(*lab, R"({"do": "lift", "item": "dish"})");
			command(*lab, heat);
			command(*lab, R"({"do": "set_down", "item": "dish"})");
			CHECK(thing(lab->view(), given)->under >= 0);
			CHECK_FALSE(thing(lab->view(), "dish")->in_hand);
			command(*lab, json{ { "do", "valve" }, { "burner", given }, { "to", 1 } }.dump());
			command(*lab, R"({"do": "wait", "seconds": 60})");
			CHECK(thing(lab->view(), "dish")->celsius > 21.0);
		}
	}
}

// (Stage 1803) what a player does, chips and all: the cup out of its bath, let go over the funnel (or over its own bath
// again), and each of the chips' answers. While they ask, the hand has it
TEST_CASE("in hand: a cup out of its bath let go over a vessel is held while the chips ask, and each answer does what it says (Stage 1803)") {
	json b = json::parse(pupil::read("data/puzzles/cold_back.json"));
	b.erase("goals");
	struct Row {
		std::string over, chip, ends_in;
		bool pours;
	};
	for (const Row &row : { Row{ "funnel", "panel:pour", "bath", true }, Row{ "funnel", "panel:cancel", "bath", false }, Row{ "funnel", "", "bath", false }, Row{ "bath", "panel:pour", "bath", true }, Row{ "bath", "panel:stand", "bath", false }, Row{ "bath", "panel:cancel", "bath", false } }) {
		CAPTURE(row.over);
		CAPTURE(row.chip);
		HandWalk h(b.dump(), { R"({"do": "stand", "item": "cup", "in": "bath"})" });
		h.ui->whole_view();
		h.frames(60, false);
		const double was = h.item("cup").liquid_ml;
		h.reach_to("item:cup");
		h.begin();
		const float cx = h.x, cy = h.y;
		float tx = 0.0f, ty = 0.0f;
		REQUIRE(h.ui->locate("item:" + row.over, tx, ty));
		h.glide(cx, cy - 150.0f, 30, true);
		h.glide(tx, ty - 10.0f, 30, true);
		h.frames(10, true);
		CHECK(h.item("cup").in_hand);
		h.frames(30, false);
		float px = 960.0f, py = 250.0f; // (no chip named: a press on none of them, which shuts them)
		REQUIRE((row.chip.empty() || h.ui->locate(row.chip, px, py)));
		CHECK(h.item("cup").in_hand); // (still asked: the hand has it)
		CHECK(h.item("cup").stands_in.empty());
		h.glide(px, py, 20, false);
		h.frames(3, true);
		h.frames(300, false);
		h.held_smooth();
		MESSAGE(row.chip << " over the " << row.over << ": " << was << " mL before, " << h.item("cup").liquid_ml << " after; \"" << h.ui->message() << "\"");
		CHECK((h.item("cup").liquid_ml < was - 1.0) == row.pours);
		CHECK_FALSE(h.item("cup").in_hand);
		CHECK(h.item("cup").stands_in == row.ends_in);
	}
}

TEST_CASE("in hand: a dish taken off a balance and let go over its body, or where it was seen on its pan, is back on it with nothing refused (Stage 1803)") {
	for (const bool body : { true, false }) {
		CAPTURE(body);
		HandWalk h(pupil::read("data/benches/metal_unknown.json"), { R"({"do": "weigh", "vessel": "dish_a", "balance": "scale", "onto": true})" });
		h.ui->whole_view();
		h.frames(60, false);
		const auto weighed = [&] { const int at = h.item("scale").under; return at >= 0 ? h.ui->lab().view().items[static_cast<size_t>(at)].id : std::string(); };
		REQUIRE(weighed() == "dish_a");
		h.reach_to("item:dish_a");
		h.begin();
		const float cx = h.x, cy = h.y;
		float tx = cx, ty = cy;
		REQUIRE((!body || h.ui->locate("item:scale", tx, ty)));
		h.glide(cx + 60.0f, cy - 120.0f, 30, true);
		CHECK(h.item("dish_a").in_hand);
		h.glide(tx, ty, 30, true);
		h.frames(5, true);
		h.frames(120, false);
		h.held_smooth();
		MESSAGE(h.ui->message());
		CHECK(h.ui->message().find("take it off first") == std::string::npos);
		CHECK(weighed() == "dish_a");
		CHECK_FALSE(h.item("dish_a").in_hand);
	}
}

// (the demo's step "The wash water out of its ice": met at the lift, the tutorial went on with the cup still in the hand and
// refused to have it put down: "Not now"; verify_golden.demo.person)
TEST_CASE("in hand: a step that waits for a vessel out of its bath is met as it is put down, not as it is lifted (Stage 1803)") {
	std::unique_ptr<lab::Lab> lab = bench(cold_back());
	command(*lab, R"({"do": "stand", "item": "cup", "in": "bath"})");
	lab::Cond in, in_it, on_bench;
	in.item = in_it.item = on_bench.item = "cup";
	in.place = "in";
	in_it.stands_in = "bath";
	on_bench.place = "bench";
	const auto met = [&](const lab::Cond &c) { return lab::holds(c, lab::CondContext{ lab->view(), 1.0, false, "", nullptr }); };
	CHECK((met(in) && met(in_it) && !met(on_bench)));
	command(*lab, R"({"do": "lift", "item": "cup"})");
	REQUIRE(thing(lab->view(), "cup")->in_hand);
	CHECK((met(in) && met(in_it) && !met(on_bench)));
	command(*lab, R"({"do": "set_down", "item": "cup"})"); // (let go where it was lifted: back in its bath)
	CHECK((met(in) && met(in_it) && !met(on_bench)));
	command(*lab, R"({"do": "lift", "item": "cup"})");
	command(*lab, R"({"do": "stand", "item": "cup", "in": "flask"})");
	CHECK((met(in) && !met(in_it)));
	command(*lab, R"({"do": "set_down", "item": "cup"})");
	command(*lab, R"({"do": "lift", "item": "cup"})");
	const lab::ItemView held = *thing(lab->view(), "cup");
	command(*lab, "{\"do\": \"place\", \"item\": \"cup\", \"at\": [" + std::to_string(held.col + 12) + ", " + std::to_string(held.row) + "]}");
	command(*lab, R"({"do": "set_down", "item": "cup"})");
	CHECK((!met(in) && !met(in_it) && met(on_bench)));
}
