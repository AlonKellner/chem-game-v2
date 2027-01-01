// (Stage 1783, GAME_SPEC §13.5 "A goal of the level"; the user, 2026-12-29: "a loader of the amount of solid saltpetre in the
// level", "way more forgiving", "it should measure the percentage of saltpetre and the mass at the same time") a goal of no
// vessel and no slot reads a substance in every vessel together; "Where a crystal starts" asks one, and forgives.
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <optional>
#include <string>

namespace {

using nlohmann::json;

// a cup of 6 g of sand and an empty one, and a goal of 10 g of sand in the level; `goal` its JSON
std::string sands(const std::string &goal) {
	return R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "a", "at": [0, 0], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "contents": {"quartz": {"g": 6, "particles": 600}}},
		{"id": "b", "at": [8, 0], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "contents": {"quartz": {"g": 2, "particles": 200}}}],
	"goals": [)" + goal + "]}";
}

std::unique_ptr<lab::Lab> open(const std::string &bench) {
	std::string why;
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void run(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
json wait_s(double s) {
	return json{ { "do", "wait" }, { "seconds", s } };
}
lab::Goal goal(const lab::Lab &l, const std::string &id) {
	for (const lab::Goal &g : l.view().goals) {
		if (g.id == id) {
			return g;
		}
	}
	FAIL("no goal " << id);
	return {};
}
double solid(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &i : l.view().items) {
		if (i.id == id) {
			return lab::grams(i, "potassium_nitrate");
		}
	}
	return -1.0;
}

// the puzzle as a player may do it: cooled, a spoon tipped in, stirred or not
std::unique_ptr<lab::Lab> grown(double cool, const char *spoon, double seconds, bool stirred) {
	auto l = open(pupil::read("data/puzzles/first_crystal.json"));
	run(*l, json{ { "do", "stand" }, { "item", "cup" }, { "in", "bath" } });
	run(*l, wait_s(cool));
	if (spoon != nullptr) {
		run(*l, json{ { "do", "tip" }, { "from", spoon }, { "to", "cup" }, { "species", std::string(spoon) == "salt_grain" ? "sodium_chloride" : "potassium_nitrate" }, { "all", true } });
	}
	if (stirred) {
		run(*l, json{ { "do", "stir" }, { "vessel", "cup" }, { "on", true } });
	}
	run(*l, wait_s(seconds));
	if (stirred) {
		run(*l, json{ { "do", "stir" }, { "vessel", "cup" }, { "on", false } });
	}
	return l;
}
// the cup on the paper, `share` of its solid tipped after it
void filtered(lab::Lab &l, double share) {
	run(l, json{ { "do", "place" }, { "item", "cup" }, { "at", { 5, 22 } } });
	run(l, json{ { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
	run(l, json{ { "do", "pour" }, { "from", "cup" }, { "to", "funnel" }, { "all", true } });
	if (const double left = solid(l, "cup"); left > 0.01) {
		run(l, json{ { "do", "tip" }, { "from", "cup" }, { "to", "funnel" }, { "species", "potassium_nitrate" }, { "g", left * share } });
	}
	run(l, wait_s(120));
}

} // namespace

TEST_CASE("level goal: what every vessel holds together is read, wherever it is moved, its way from what the level began with; the lab and its view read the same (Stage 1783)") {
	auto l = open(sands(R"({"id": "sand", "name": "sand", "terms": [{"quantity": {"what": "quartz", "measure": "g"}, "compare": "at_least", "value": 10}]},
		{"id": "less", "name": "less sand", "terms": [{"quantity": {"what": "quartz", "measure": "g"}, "compare": "at_most", "value": 4}]},
		{"id": "there", "name": "sand there", "terms": [{"quantity": {"what": "quartz", "measure": "g"}, "compare": "at_least", "value": 7.9}]})"));
	CHECK_FALSE(goal(*l, "sand").met);
	CHECK(goal(*l, "sand").progress == doctest::Approx(0.0)); // (8 g there from the start: no way made)
	CHECK(goal(*l, "there").met); // neither cup holds it alone
	const std::optional<double> read = lab::measure(l->view(), lab::Quantity{ "", "quartz", "g" });
	REQUIRE(read);
	CHECK(*read == doctest::Approx(8.0).epsilon(1e-6));
	run(*l, json{ { "do", "tip" }, { "from", "a" }, { "to", "b" }, { "species", "quartz" }, { "all", true } });
	run(*l, wait_s(1));
	CHECK(goal(*l, "there").met);
	CHECK(*lab::measure(l->view(), lab::Quantity{ "", "quartz", "g" }) == doctest::Approx(8.0).epsilon(1e-6));
	CHECK(goal(*l, "less").terms[0].quantity.item.empty());
	CHECK_FALSE(goal(*l, "less").met);
}

TEST_CASE("level goal: one that reads anything but grams is refused as the bench opens, not left never to be met (Stage 1783)") {
	std::string why;
	const auto l = lab::Lab::open(sands(R"({"id": "sand", "name": "sand", "terms": [{"quantity": {"what": "quartz", "measure": "purity"}, "compare": "at_least", "value": 10}]})"), why);
	CHECK(l == nullptr);
	CHECK_MESSAGE(why.find("a goal of the level") != std::string::npos, why);
}

TEST_CASE("puzzle Where a crystal starts: goal 1's percent rises from 0 as the saltpetre comes, never falls, and is still met once the crystals are on the paper (Stage 1783)") {
	auto l = grown(600, "saltpetre_grain", 0.05, false);
	run(*l, json{ { "do", "stir" }, { "vessel", "cup" }, { "on", true } });
	CHECK(goal(*l, "grown").progress < 0.05);
	double last = 0.0;
	int part_way = 0, falls = 0;
	for (int k = 0; k < 600 && !goal(*l, "grown").met; ++k) {
		run(*l, wait_s(1)); // (Stage 1816: a second a read, the way from 1 g to 1.4 is shorter)
		const double now = goal(*l, "grown").progress;
		falls += now < last - 1e-9 ? 1 : 0;
		part_way += now > 0.02 && now < 0.98 ? 1 : 0;
		last = now;
	}
	CHECK(goal(*l, "grown").met);
	CHECK_FALSE(goal(*l, "crystals").met);
	CHECK(falls == 0);
	CHECK(part_way >= 10);
	run(*l, wait_s(300));
	run(*l, json{ { "do", "stir" }, { "vessel", "cup" }, { "on", false } });
	filtered(*l, 1.0);
	CHECK(goal(*l, "grown").met);
	CHECK(goal(*l, "crystals").met);
}

TEST_CASE("puzzle Where a crystal starts forgives: cooled 5 or 10 minutes, stirred 10 to 20, a quarter of the crystals left in the cup, both goals are met with grams to spare (Stage 1783)") {
	for (const auto &[cool, stirred, share] : { std::tuple{ 300.0, 600.0, 1.0 }, std::tuple{ 300.0, 900.0, 1.0 }, std::tuple{ 600.0, 600.0, 0.75 }, std::tuple{ 600.0, 1200.0, 0.75 } }) {
		CAPTURE(cool);
		CAPTURE(stirred);
		auto l = grown(cool, "saltpetre_grain", stirred, true);
		const double came = solid(*l, "cup");
		filtered(*l, share);
		const std::optional<double> pure = lab::measure(l->view(), lab::Quantity{ "funnel", "potassium_nitrate", "purity" });
		REQUIRE(pure);
		MESSAGE("cooled " << cool << " s, stirred " << stirred << " s: " << came << " g in the cup, " << solid(*l, "funnel") << " g on the paper, " << *pure << " %");
		// (Stage 1816: goals of 1.4 g and 1.2 g, a third to spare over each; the three longer ways keep what Stage 1806 held them to)
		const bool shortest = cool + stirred < 1000.0;
		CHECK(came > (shortest ? 1.33 * 1.4 : 2.67));
		CHECK(solid(*l, "funnel") > (shortest ? 1.33 * 1.2 : 1.96));
		const lab::Goal asked = goal(*l, "crystals");
		REQUIRE(asked.terms.size() == 2);
		REQUIRE(asked.terms[1].quantity.measure == "purity");
		CHECK(*pure > 1.33 * asked.terms[1].comparison.a); // (Stage 1822: the share too, over what the goal asks: 32 %, 40 until then)
		CHECK(goal(*l, "grown").met);
		CHECK(goal(*l, "crystals").met);
	}
}

TEST_CASE("puzzle Where a crystal starts keeps its riddle: the cold alone, the cold stirred, or the salt's pinch stirred: nothing comes in 15 minutes, goal 1 at 0 % (Stage 1783)") {
	for (const auto &[spoon, stirred] : { std::pair<const char *, bool>{ nullptr, false }, { nullptr, true }, { "salt_grain", true } }) {
		auto l = grown(600, spoon, 900, stirred);
		CHECK(solid(*l, "cup") < 0.01);
		CHECK_FALSE(goal(*l, "grown").met);
		CHECK(goal(*l, "grown").progress < 0.01);
		CHECK_FALSE(goal(*l, "crystals").met);
	}
}

TEST_CASE("puzzle Where a crystal starts: the spoonful tipped straight on the paper meets neither goal (Stage 1816)") {
	auto l = open(pupil::read("data/puzzles/first_crystal.json"));
	run(*l, json{ { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
	run(*l, json{ { "do", "tip" }, { "from", "saltpetre_grain" }, { "to", "funnel" }, { "species", "potassium_nitrate" }, { "all", true } });
	run(*l, wait_s(60));
	CHECK(solid(*l, "funnel") > 0.9);
	CHECK_FALSE(goal(*l, "grown").met);
	CHECK_FALSE(goal(*l, "crystals").met);
}

TEST_CASE("puzzle Where a crystal starts: on the screen goal 1's row tells its percent and its card what the level holds now (Stage 1783)") {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/puzzles/first_crystal.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto frames = [&](int n) {
		for (int f = 0; f < n; ++f) {
			ui->frame(1.0 / 60.0);
		}
	};
	const auto value = [&](const std::string &name) {
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name == name) {
				return e.value;
			}
		}
		return std::string("none");
	};
	frames(30);
	CHECK(value("goals:grown") == "0 %");
	run(ui->lab(), json{ { "do", "stand" }, { "item", "cup" }, { "in", "bath" } });
	run(ui->lab(), wait_s(600));
	run(ui->lab(), json{ { "do", "tip" }, { "from", "saltpetre_grain" }, { "to", "cup" }, { "species", "potassium_nitrate" }, { "all", true } });
	run(ui->lab(), json{ { "do", "stir" }, { "vessel", "cup" }, { "on", true } });
	run(ui->lab(), wait_s(60));
	frames(60);
	const std::string now = value("goals:grown");
	MESSAGE("a minute stirred: " << now);
	CHECK_MESSAGE(std::atoi(now.c_str()) > 0, now); // (Stage 1816: the number, whatever words follow it)
	CHECK(now.find('%') != std::string::npos);
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("goals:grown", x, y));
	ui->pointer(x, y, false);
	frames(40);
	bool told = false;
	const lab::DrawList &d = ui->draw();
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text) {
			const std::string t = d.text.c_str() + c.first;
			told = told || (t.find("at least 1.4") != std::string::npos && t.find("now ") != std::string::npos);
		}
	}
	CHECK(told);
}

TEST_CASE("puzzle Where a crystal starts: a cup that stands in the ice bath is stirred by its own button, on and off, as one on the bench; no divider is offered there (Stage 1783)") {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/puzzles/first_crystal.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto frames = [&](int n) {
		for (int f = 0; f < n; ++f) {
			ui->frame(1.0 / 60.0);
		}
	};
	const auto press = [&](float x, float y, bool right) { // at a person's pace: there, down, up
		const unsigned key = right ? lab::Ui::ModRight : 0;
		ui->pointer(x, y, false, key);
		frames(12);
		ui->pointer(x, y, true, key);
		frames(6);
		ui->pointer(x, y, false, key);
		frames(30);
	};
	const auto stirred = [&] {
		const auto items = ui->lab().view().items;
		return std::any_of(items.begin(), items.end(), [](const lab::ItemView &i) { return i.id == "cup" && i.stirred; });
	};
	frames(30);
	run(ui->lab(), json{ { "do", "stand" }, { "item", "cup" }, { "in", "bath" } });
	frames(60);
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("item:cup", x, y));
	press(x, y, true);
	CHECK_FALSE(ui->locate("divider:cup", x, y));
	REQUIRE(ui->locate("stir:cup", x, y));
	press(x, y, false);
	CHECK(stirred());
	REQUIRE(ui->locate("stir:cup", x, y));
	press(x, y, false);
	CHECK_FALSE(stirred());
}
