// Grains in liquid are not tipped, a piece is (Stage 1689, GAME_SPEC §13 `tip`, the user's play note 14 of 2026-12-27, step 1): where
// a solid of grains (SETTLING_GRAINS or more, the kernel's line between a bed and a lump, Stage 316) lies in liquid that stands free,
// the tip is refused with "pour it through a filter", changing nothing, and the pair's chip is not offered. A lump alone in liquid, grains
// dry or only wetted, are tipped as before; a lump among grains is in the slurry.
#include "lab/actions.hpp"
#include "lab/lab.hpp"
#include "lab/tutorial.hpp"
#include "lab/ui.hpp"
#include "part.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace {

// a beaker holding `contents`, a flask beside it; nothing else
std::string beaker_and_flask(const nlohmann::json &contents) {
	nlohmann::json b = { { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 } } } };
	b["items"] = nlohmann::json::array({
			{ { "id", "mix" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 50 }, { "wall", "glass" }, { "wall_g", 40 }, { "at", { 10, 22 } }, { "contents", contents } },
			{ { "id", "flask" }, { "kind", "vessel" }, { "glassware", "conical_flask" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 80 }, { "at", { 28, 22 } } },
	});
	return b.dump();
}

const nlohmann::json SAND = { { "quartz", { { "g", 2 }, { "particles", 100000 } } } };
const nlohmann::json SAND_UNDER_WATER = { { "quartz", { { "g", 2 }, { "particles", 100000 } } }, { "water", { { "g", 20 } } } };
const nlohmann::json SAND_WETTED = { { "quartz", { { "g", 2 }, { "particles", 100000 } } }, { "water", { { "g", 0.05 } } } };
// the line itself: 1000 grains lie as a bed (SETTLING_GRAINS), 999 are a lump
const nlohmann::json GRAINS_1000 = { { "quartz", { { "g", 2 }, { "particles", 1000 } } }, { "water", { { "g", 20 } } } };
const nlohmann::json GRAINS_999 = { { "quartz", { { "g", 2 }, { "particles", 999 } } }, { "water", { { "g", 20 } } } };
const nlohmann::json LUMP_UNDER_WATER = { { "iron", { { "g", 5 }, { "particles", 1 } } }, { "water", { { "g", 20 } } } };
const nlohmann::json LUMP_IN_SLURRY = { { "iron", { { "g", 5 }, { "particles", 1 } } }, { "quartz", { { "g", 2 }, { "particles", 100000 } } }, { "water", { { "g", 20 } } } };

std::unique_ptr<lab::Ui> free_bench(const nlohmann::json &contents) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(beaker_and_flask(contents), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	ui->frame(1.0 / 60.0);
	return ui;
}

void frames(lab::Ui &ui, int n) {
	for (int f = 0; f < n; ++f) {
		ui.frame(1.0 / 60.0);
	}
}

lab::ItemView item(lab::Ui &ui, const std::string &id) {
	const lab::LabView v = ui.lab().view();
	const auto it = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE_MESSAGE(it != v.items.end(), id);
	return *it;
}

std::vector<std::string> tips(lab::Ui &ui) {
	std::vector<std::string> out;
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name.rfind("panel:tip:", 0) == 0) {
			out.push_back(e.name);
		}
	}
	return out;
}

// a hand at a person's pace: it glides to a name over half a second, every frame drawn, and presses there
struct Hand {
	lab::Ui &ui;
	explicit Hand(lab::Ui &on) : ui(on) {}
	float x = 960.0f, y = 540.0f;
	std::vector<std::string> seen; // every tip chip the screen showed on any frame of a glide

	void glide(const std::string &what) {
		float tx = 0.0f, ty = 0.0f;
		REQUIRE_MESSAGE(reach::locate(ui, what, tx, ty), "not on the screen: " << what);
		ui.pointer(x, y, false);
		for (int f = 1; f <= 30; ++f) {
			const float s = static_cast<float>(f) / 30.0f;
			ui.pointer(x + (tx - x) * s, y + (ty - y) * s, false);
			frames(ui, 1);
			for (const std::string &t : tips(ui)) {
				seen.push_back(t);
			}
		}
		x = tx;
		y = ty;
	}
	void press(const std::string &what, bool right = false) {
		glide(what);
		const int mods = right ? lab::Ui::ModRight : 0;
		ui.pointer(x, y, false, mods);
		ui.pointer(x, y, true, mods);
		frames(ui, 1);
		ui.pointer(x, y, false, mods);
		frames(ui, 10);
	}
	void over(const std::string &carried, const std::string &placed) {
		press("item:" + carried);
		press("item:" + placed, true);
	}
};

const char *const MESSAGE_TEXT = "pour it through a filter";

} // namespace

TEST_CASE("tip slurry: a tip of grains in liquid that stands free is refused with \"pour it through a filter\" and changes nothing; its pour is not (Stage 1689)") {
	for (const char *form : { R"({"do": "tip", "from": "mix", "to": "flask", "all": true})", R"({"do": "tip", "from": "mix", "to": "flask", "species": "quartz", "g": 1})" }) {
		for (const nlohmann::json &contents : { SAND_UNDER_WATER, GRAINS_1000 }) {
			std::unique_ptr<lab::Ui> ui = free_bench(contents);
			const double sand = lab::grams(item(*ui, "mix"), "quartz"), water = lab::grams(item(*ui, "mix"), "water");
			std::string why;
			CHECK_FALSE(ui->lab().command(form, why));
			CHECK_MESSAGE(why.find(MESSAGE_TEXT) != std::string::npos, form << ": " << why);
			CHECK(lab::grams(item(*ui, "mix"), "quartz") == doctest::Approx(sand));
			CHECK(lab::grams(item(*ui, "mix"), "water") == doctest::Approx(water));
			CHECK(lab::grams(item(*ui, "flask"), "quartz") == doctest::Approx(0.0).epsilon(1e-9));
		}
	}
	std::unique_ptr<lab::Ui> ui = free_bench(SAND_UNDER_WATER);
	std::string why;
	CHECK(ui->lab().command(R"({"do": "pour", "from": "mix", "to": "flask", "all": true})", why)); // the pour is the way
}

TEST_CASE("tip slurry: where the tip's target is itself a filter, the refusal says to pour into it (Stage 1689)") {
	nlohmann::json b = nlohmann::json::parse(beaker_and_flask(SAND_UNDER_WATER));
	b["items"].push_back({ { "id", "funnel" }, { "kind", "vessel" }, { "glassware", "filter_funnel" }, { "volume_ml", 100 }, { "wall", "glass" }, { "wall_g", 40 }, { "at", { 40, 22 } } });
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(b.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	CHECK_FALSE(ui->lab().command(R"({"do": "tip", "from": "mix", "to": "funnel", "all": true})", why));
	CHECK_MESSAGE(why.find("pour it through a filter: pour it into \"funnel\"") != std::string::npos, why);
	CHECK_FALSE(ui->lab().command(R"({"do": "tip", "from": "mix", "to": "flask", "all": true})", why));
	CHECK(why == "pour it through a filter");
}

TEST_CASE("tip slurry: a lump goes over the lip whole, even in water; a lump among grains is in the slurry; 999 grains are a lump, 1000 a bed (Stage 1689)") {
	for (const nlohmann::json &contents : { LUMP_UNDER_WATER, GRAINS_999 }) {
		std::unique_ptr<lab::Ui> ui = free_bench(contents);
		const std::string what = contents.contains("iron") ? "iron" : "quartz";
		std::string why;
		CHECK_MESSAGE(ui->lab().command(nlohmann::json{ { "do", "tip" }, { "from", "mix" }, { "to", "flask" }, { "species", what }, { "all", true } }.dump(), why), contents.dump() << ": " << why);
		CHECK(lab::grams(item(*ui, "flask"), what) > 1.9);
	}
	for (const char *what : { "iron", "quartz" }) { // both in one vessel: a slurry, whichever is named
		std::unique_ptr<lab::Ui> ui = free_bench(LUMP_IN_SLURRY);
		std::string why;
		CHECK_FALSE(ui->lab().command(nlohmann::json{ { "do", "tip" }, { "from", "mix" }, { "to", "flask" }, { "species", what }, { "all", true } }.dump(), why));
		CHECK(why.find(MESSAGE_TEXT) != std::string::npos);
		CHECK(lab::grams(item(*ui, "flask"), what) == doctest::Approx(0.0).epsilon(1e-9));
	}
}

TEST_CASE("tip slurry: grains dry, and grains only wetted, are tipped as before (Stage 1689)") {
	for (const nlohmann::json &contents : { SAND, SAND_WETTED }) {
		std::unique_ptr<lab::Ui> ui = free_bench(contents);
		std::string why;
		CHECK_MESSAGE(ui->lab().command(R"({"do": "tip", "from": "mix", "to": "flask", "all": true})", why), contents.dump() << ": " << why);
		CHECK(lab::grams(item(*ui, "flask"), "quartz") == doctest::Approx(2.0).epsilon(1e-6));
	}
}

TEST_CASE("tip slurry: at a person's pace the pair offers no tip chip over a slurry, on any frame of the way, and offers it over dry grains and a lump in water (Stage 1689)") {
	{
		std::unique_ptr<lab::Ui> ui = free_bench(SAND_UNDER_WATER);
		const lab::ItemView mix = item(*ui, "mix"), flask = item(*ui, "flask");
		CHECK(mix.slurry);
		for (const lab::PairAction &a : lab::actions(mix, flask, false)) {
			CHECK_MESSAGE(a.name.rfind("tip:", 0) != 0, "the pair offers " << a.name << " over a slurry");
		}
		Hand hand(*ui);
		hand.over("mix", "flask");
		CHECK(tips(*ui).empty());
		CHECK(hand.seen.empty());
		CHECK_FALSE(ui->press("panel:tip:solid"));
		CHECK_FALSE(ui->press("panel:tip:quartz"));
		CHECK(lab::grams(item(*ui, "flask"), "quartz") == doctest::Approx(0.0).epsilon(1e-9));
	}
	{
		std::unique_ptr<lab::Ui> ui = free_bench(SAND);
		CHECK_FALSE(item(*ui, "mix").slurry);
		Hand hand(*ui);
		hand.over("mix", "flask");
		CHECK(tips(*ui) == std::vector<std::string>{ "panel:tip:quartz" });
		hand.press("panel:tip:quartz");
		CHECK(lab::grams(item(*ui, "flask"), "quartz") == doctest::Approx(2.0).epsilon(1e-6));
	}
	{
		std::unique_ptr<lab::Ui> ui = free_bench(LUMP_UNDER_WATER);
		CHECK_FALSE(item(*ui, "mix").slurry);
		Hand hand(*ui);
		hand.over("mix", "flask");
		CHECK(tips(*ui) == std::vector<std::string>{ "panel:tip:iron" });
		hand.press("panel:tip:iron");
		CHECK(lab::grams(item(*ui, "flask"), "iron") == doctest::Approx(5.0).epsilon(1e-6));
	}
}

TEST_CASE("tip slurry: every shipped bench is told: the vessels that are slurries are exactly those named here (Stage 1689)") {
	// the slurries the benches open with (a vessel's grains in standing liquid): each named (the sweep opens every bench of both catalogues: 'benches listed' is held above 100); a bench that gains or loses one is seen
	const std::set<std::string> NAMED = {
		"benches/ammine.json:s4",
		"benches/batch_settling.json:middle",
		"benches/batch_settling.json:thick",
		"benches/batch_settling.json:thin",
		"benches/charles.json:cold",
		"benches/complexes.json:ebt_red",
		"benches/complexes.json:tetrammine",
		"benches/entropy.json:k4",
		"benches/entropy.json:k5",
		"benches/entropy.json:k6",
		"benches/entropy.json:k8",
		"benches/ksp.json:lime",
		"benches/ksp.json:lime_chloride",
		"benches/rate.json:hot",
		"benches/rate.json:still",
		"benches/rate.json:stirred",
		"benches/solubility.json:b5",
		"benches/solubility.json:b6",
		"benches/solubility.json:b7",
		"benches/solubility.json:b8",
		"benches/spin_law.json:a",
		"benches/spin_law.json:b",
		"benches/spin_law.json:c",
		"benches/thermometer.json:cold",
		"puzzles/ammonia_keeps_copper.json:water",
		"puzzles/blue_into_brown.json:water",
		"puzzles/clean_up_the_spill.json:spill", // (Stage 1903)
		"puzzles/cloud.json:cloudy",
		"puzzles/count_the_acid.json:big",
		"puzzles/count_the_acid.json:small",
		"puzzles/first_crystal.json:bath",
		"puzzles/make_solids.json:baryta",
		"puzzles/make_solids.json:brown",
		"puzzles/no_room.json:cup_a",
		"puzzles/one_burner.json:salt",
		"puzzles/one_burner.json:saltpetre",
		"puzzles/own_helper.json:water",
		"puzzles/pure_water.json:baryta",
		"puzzles/salt_from_beach.json:pool", // (Stage 1851: sand in beach water)
		"puzzles/swap.json:chalk_in_water",
		"puzzles/swap.json:salt_in_acid",
		"puzzles/three_metals.json:water",
		"puzzles/too_much.json:water",
		"puzzles/weak_base.json:water",
		"puzzles/white_and_white.json:cloudy", // (Stage 1900)
	};
	std::set<std::string> found;
	std::set<std::string> benches;
	for (const char *catalogue : { "data/experiments.json", "data/puzzles.json" }) {
		const nlohmann::json listed = nlohmann::json::parse(pupil::read(catalogue)); // (kept: a range over a temporary dangled and opened no bench)
		for (const nlohmann::json &e : listed.at("experiments")) {
			if (e.value("bench", nlohmann::json()).is_string()) {
				benches.insert(e.at("bench").get<std::string>());
			}
		}
	}
	REQUIRE_MESSAGE(benches.size() > 100, "benches listed: " << benches.size()); // (a zero-case run reports success: count what was opened)
	for (const std::string &bench : benches) {
		std::string why;
		std::unique_ptr<lab::Lab> l = lab::Lab::open(pupil::read("data/" + bench), why);
		REQUIRE_MESSAGE(l != nullptr, bench << ": " << why);
		for (const lab::ItemView &it : l->view().items) {
			if (it.slurry) {
				found.insert(bench + ":" + it.id);
			}
		}
	}
	std::string told;
	for (const std::string &f : found) {
		told += f + " ";
	}
	MESSAGE("slurries on the shipped benches: " << told);
	CHECK_MESSAGE(found == NAMED, "slurries on the shipped benches: " << told);
}

// ctest: parts 6
TEST_CASE("tip slurry: every shipped tutorial that tips is followed to its last tip with no tip refused: the same steps accepted as on main (Stage 1689)") {
	// puzzles: every solution is played by test_puzzle_solutions.cpp (PZ1), a refused step failing it by name; here, every
	// tutorial that tips is followed with its own gestures up to the step of its last tip (its steps are scripted: nothing after it
	// can meet a tip, and following the rest of a long tutorial costs minutes), and the one a tip chip is not offered to fails by name
	const nlohmann::json catalogue = nlohmann::json::parse(pupil::read("data/experiments.json"));
	struct Tipping {
		size_t at;
		std::string id, bench, tutorial;
		int last; // the step of the tutorial's last tip
	};
	std::vector<Tipping> tipping; // (the whole catalogue, whatever the part: every tutorial whose scripted steps tip)
	for (size_t at = 0; at < catalogue.at("experiments").size(); ++at) {
		const nlohmann::json &e = catalogue.at("experiments")[at];
		if (!e.value("tutorial", nlohmann::json()).is_string() || !e.value("bench", nlohmann::json()).is_string()) {
			continue;
		}
		const nlohmann::json script = nlohmann::json::parse(pupil::read("data/" + e.at("tutorial").get<std::string>()));
		int last = -1;
		for (size_t k = 0; k < script.at("steps").size(); ++k) {
			const std::string play = script.at("steps")[k].value("play", nlohmann::json::array()).dump();
			if (play.find("panel:tip") != std::string::npos || play.find("\"tip\"") != std::string::npos) {
				last = static_cast<int>(k);
			}
		}
		if (last >= 0) {
			tipping.push_back({ at, e.at("id").get<std::string>(), e.at("bench").get<std::string>(), e.at("tutorial").get<std::string>(), last });
		}
	}
	// (the floor is under today's real number, 33: a sweep that finds none, as when the chip's name or the script's format changes,
	// fails here instead of passing)
	REQUIRE_MESSAGE(tipping.size() >= 30, "tutorials whose steps tip: " << tipping.size());
	std::set<std::string> failed;
	size_t followed = 0, mine = 0;
	for (const Tipping &t : tipping) {
		mine += part().mine(t.at) ? 1 : 0;
	}
	for (const Tipping &t : tipping) {
		if (!part().mine(t.at)) {
			continue;
		}
		pupil::Pupil p("data/" + t.bench, "data/" + t.tutorial, true);
		std::string why;
		int played = 0;
		p.last_step = t.last;
		if (!lab::follow_through(p, 3 * 3600, why, &played)) {
			failed.insert(t.id);
			MESSAGE(t.id << ": " << why);
		} else {
			++followed; // (counted only once follow_through returned true: a tutorial that stuck is not followed)
		}
	}
	std::string named;
	for (const std::string &f : failed) {
		named += f + " ";
	}
	MESSAGE("tutorials followed to their last tip in this part: " << followed << " of " << tipping.size() << " in all");
	CHECK_MESSAGE(followed == mine, "followed " << followed << " of the " << mine << " that are this part's");
	CHECK_MESSAGE(failed.empty(), "tutorials stuck where a tip is not offered: " << named);
}
