// A slurry is not tipped (Stage 1689, GAME_SPEC §13 `tip`, the user's play note 14 of 2026-12-27, step 1): a hand tips solids;
// where liquid stands free over or among them (more than the solids' pores keep wet) the tip is refused with "pour it through a
// filter", changing nothing, and the pair's chip is not offered; dry solids, and solids only wetted, are tipped as before.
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

TEST_CASE("tip slurry: a tip from a vessel where liquid stands free is refused with \"pour it through a filter\" and changes nothing; its pour is not (Stage 1689)") {
	for (const char *form : { R"({"do": "tip", "from": "mix", "to": "flask", "all": true})", R"({"do": "tip", "from": "mix", "to": "flask", "species": "quartz", "g": 1})" }) {
		std::unique_ptr<lab::Ui> ui = free_bench(SAND_UNDER_WATER);
		const double sand = lab::grams(item(*ui, "mix"), "quartz"), water = lab::grams(item(*ui, "mix"), "water");
		std::string why;
		CHECK_FALSE(ui->lab().command(form, why));
		CHECK_MESSAGE(why.find(MESSAGE_TEXT) != std::string::npos, form << ": " << why);
		CHECK(lab::grams(item(*ui, "mix"), "quartz") == doctest::Approx(sand));
		CHECK(lab::grams(item(*ui, "mix"), "water") == doctest::Approx(water));
		CHECK(lab::grams(item(*ui, "flask"), "quartz") == doctest::Approx(0.0).epsilon(1e-9));
	}
	std::unique_ptr<lab::Ui> ui = free_bench(SAND_UNDER_WATER);
	std::string why;
	CHECK(ui->lab().command(R"({"do": "pour", "from": "mix", "to": "flask", "all": true})", why)); // the pour is the way
}

TEST_CASE("tip slurry: dry solids, and solids only wetted, are tipped as before (Stage 1689)") {
	for (const nlohmann::json &contents : { SAND, SAND_WETTED }) {
		std::unique_ptr<lab::Ui> ui = free_bench(contents);
		std::string why;
		CHECK_MESSAGE(ui->lab().command(R"({"do": "tip", "from": "mix", "to": "flask", "all": true})", why), contents.dump() << ": " << why);
		CHECK(lab::grams(item(*ui, "flask"), "quartz") == doctest::Approx(2.0).epsilon(1e-6));
	}
}

TEST_CASE("tip slurry: at a person's pace the pair offers no tip chip over a slurry, on any frame of the way, and offers it over dry solids (Stage 1689)") {
	{
		std::unique_ptr<lab::Ui> ui = free_bench(SAND_UNDER_WATER);
		const lab::ItemView mix = item(*ui, "mix"), flask = item(*ui, "flask");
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
		Hand hand(*ui);
		hand.over("mix", "flask");
		CHECK(tips(*ui) == std::vector<std::string>{ "panel:tip:quartz" });
		hand.press("panel:tip:quartz");
		CHECK(lab::grams(item(*ui, "flask"), "quartz") == doctest::Approx(2.0).epsilon(1e-6));
	}
}

// ctest: parts 6
TEST_CASE("tip slurry: no shipped puzzle solution and no shipped tutorial tips a slurry (Stage 1689)") {
	// puzzles: every solution is played by test_puzzle_solutions.cpp (PZ1), a refused step failing it by name; here, every
	// tutorial that tips is followed with its own gestures, and the one a tip chip is not offered to fails by name
	const nlohmann::json catalogue = nlohmann::json::parse(pupil::read("data/experiments.json"));
	std::set<std::string> failed;
	for (const nlohmann::json &e : catalogue.at("experiments")) {
		if (!e.value("tutorial", nlohmann::json()).is_string() || !e.value("bench", nlohmann::json()).is_string()) {
			continue;
		}
		const std::string text = pupil::read("data/" + e.at("tutorial").get<std::string>());
		if (text.find("panel:tip") == std::string::npos && text.find("\"tip\"") == std::string::npos) {
			continue;
		}
		if (!part().mine(static_cast<size_t>(&e - &catalogue.at("experiments")[0]))) {
			continue;
		}
		pupil::Pupil p("data/" + e.at("bench").get<std::string>(), "data/" + e.at("tutorial").get<std::string>(), true);
		std::string why;
		int played = 0;
		if (!lab::follow_through(p, 3 * 3600, why, &played)) {
			failed.insert(e.at("id").get<std::string>());
			MESSAGE(e.at("id").get<std::string>() << ": " << why);
		}
	}
	std::string named;
	for (const std::string &f : failed) {
		named += f + " ";
	}
	CHECK_MESSAGE(failed.empty(), "tutorials stuck where a tip is not offered: " << named);
}
