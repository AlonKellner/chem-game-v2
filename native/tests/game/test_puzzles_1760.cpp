// (Stage 1760) Puzzles 62b, 63 and 63a, the metals (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 4):
// only the red, blue from red copper, who goes first. Each one's solution, how far past its goal it comes, and its wrong ways.
#include "lab/a11y.hpp"
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

using nlohmann::json;

std::unique_ptr<lab::Lab> bench(const char *id) {
	std::string why;
	auto l = lab::Lab::open(pupil::read(std::string("data/puzzles/") + id + ".json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void must(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
lab::ItemView item(const lab::Lab &l, const std::string &id) {
	const lab::LabView v = l.view();
	const auto it = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(it != v.items.end());
	return *it;
}
double grams_in(const lab::Lab &l, const std::string &id, const std::string &species) {
	return lab::grams(item(l, id), species);
}
bool all_met(const lab::Lab &l) {
	const auto &g = l.view().goals;
	return !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
}
void wait_s(lab::Lab &l, double s) {
	must(l, { { "do", "wait" }, { "seconds", s } });
}
void pour(lab::Lab &l, const char *from, const char *to) {
	must(l, { { "do", "pour" }, { "from", from }, { "to", to }, { "all", true } });
}
// a hand's: the solids together, as they lie
void tip(lab::Lab &l, const char *from, const char *to) {
	must(l, { { "do", "tip" }, { "from", from }, { "to", to }, { "all", true } });
}
void stir(lab::Lab &l, const char *vessel, bool on) {
	must(l, { { "do", "stir" }, { "vessel", vessel }, { "on", on } });
}
void heat(lab::Lab &l, const char *vessel, double valve) {
	must(l, { { "do", "heat" }, { "burner", "burner" }, { "vessel", vessel } });
	must(l, { { "do", "valve" }, { "burner", "burner" }, { "to", valve } });
}
void off(lab::Lab &l) {
	must(l, { { "do", "valve" }, { "burner", "burner" }, { "to", 0 } });
	must(l, { { "do", "unheat" }, { "burner", "burner" } });
}
void heat_to(lab::Lab &l, const char *vessel, double c) {
	heat(l, vessel, 0.15);
	must(l, { { "do", "wait_until" }, { "item", vessel }, { "above_c", c }, { "timeout", 1200 } });
}
void paper(lab::Lab &l) {
	must(l, { { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
}
// stirred up and poured by hand through the paper, the powder going with the liquid (Stage 1313's)
void filtered(lab::Lab &l, const char *from) {
	paper(l);
	stir(l, from, true);
	wait_s(l, 10);
	must(l, { { "do", "hold" }, { "item", from }, { "over", "funnel" } });
	must(l, { { "do", "pour" }, { "from", from }, { "rate", 1 } });
	wait_s(l, 10);
	must(l, { { "do", "pour" }, { "from", from }, { "rate", 0 } });
	must(l, { { "do", "unpour" }, { "item", from } });
	wait_s(l, 300);
}
void name_it(lab::Lab &l, const char *text) {
	must(l, { { "do", "relabel" }, { "item", "funnel" }, { "text", text } });
}

} // namespace

TEST_CASE("puzzles: 62b, only the red: warm acid takes the black and leaves the red, which the paper keeps (Stage 1760)") {
	auto l = bench("only_red");
	pour(*l, "acid", "dust");
	stir(*l, "dust", true);
	heat_to(*l, "dust", 88);
	off(*l);
	wait_s(*l, 600);
	CHECK(grams_in(*l, "dust", "copper_oxide") < 0.005);
	CHECK(grams_in(*l, "dust", "copper_ion") > 0.75); // (the black's copper, 0.80 g)
	CHECK_FALSE(all_met(*l));
	filtered(*l, "dust");
	MESSAGE("on the paper: " << grams_in(*l, "funnel", "copper") << " g red, " << grams_in(*l, "funnel", "copper_oxide") << " g black");
	CHECK(grams_in(*l, "funnel", "copper") > 0.95); // (the goal asks 0.8)
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 62b, only the red: the paper keeps both, dry or with water (Stage 1760)") {
	{
		auto l = bench("only_red");
		paper(*l);
		tip(*l, "dust", "funnel");
		wait_s(*l, 60);
		CHECK(grams_in(*l, "funnel", "copper_oxide") > 0.9);
		CHECK_FALSE(all_met(*l));
	}
	{
		auto l = bench("only_red");
		pour(*l, "water", "dust");
		filtered(*l, "dust");
		CHECK(grams_in(*l, "funnel", "copper") > 0.8);
		CHECK(grams_in(*l, "funnel", "copper_oxide") > 0.5);
		CHECK_FALSE(all_met(*l));
	}
}

TEST_CASE("puzzles: 62b, only the red: burnt dry first, most of the red turns black too, and too little is left (Stage 1760)") {
	auto l = bench("only_red");
	heat(*l, "dust", 1);
	wait_s(*l, 1800); // (Stage 1839: 900; its floor some 590 C, not 660)
	off(*l);
	wait_s(*l, 900);
	CHECK(grams_in(*l, "dust", "copper") < 0.5);
	pour(*l, "acid", "dust");
	stir(*l, "dust", true);
	heat_to(*l, "dust", 88);
	off(*l);
	wait_s(*l, 600);
	filtered(*l, "dust");
	CHECK(grams_in(*l, "funnel", "copper") < 0.5); // (the goal asks 0.8)
	CHECK_FALSE(all_met(*l));
}

TEST_CASE("puzzles: 63, blue from red copper: burnt black, into warm acid, cooled with a pinch of its own: several times the crystals asked (Stage 1760)") {
	auto l = bench("blue_from_red");
	heat(*l, "crucible", 1);
	wait_s(*l, 600);
	off(*l);
	CHECK(grams_in(*l, "crucible", "copper") < 0.2); // (of 4 g: ten minutes are enough)
	wait_s(*l, 300);
	stir(*l, "acid", true);
	tip(*l, "crucible", "acid");
	heat_to(*l, "acid", 95);
	wait_s(*l, 180);
	off(*l);
	CHECK(grams_in(*l, "acid", "copper_oxide") < 0.01);
	must(*l, { { "do", "wait_until" }, { "item", "acid" }, { "below_c", 30 }, { "timeout", 7200 } });
	tip(*l, "grain", "acid");
	wait_s(*l, 900);
	paper(*l);
	pour(*l, "acid", "funnel");
	tip(*l, "acid", "funnel");
	wait_s(*l, 300);
	MESSAGE(grams_in(*l, "funnel", "copper_sulfate_pentahydrate") << " g of blue crystals on the paper");
	CHECK(grams_in(*l, "funnel", "copper_sulfate_pentahydrate") > 4.0); // (twice the goal's 2 g at least)
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 63, blue from red copper: forgotten on the flame until it is dry and white, the bench's water brings the crystals back (Stage 1760)") {
	auto l = bench("blue_from_red");
	heat(*l, "crucible", 1);
	wait_s(*l, 600);
	off(*l);
	stir(*l, "acid", true);
	tip(*l, "crucible", "acid");
	heat_to(*l, "acid", 95);
	wait_s(*l, 1200);
	off(*l);
	CHECK(grams_in(*l, "acid", "water") < 2.0); // (dry, or all but)
	CHECK(grams_in(*l, "acid", "copper_sulfate_pentahydrate") < 0.1);
	must(*l, { { "do", "wait_until" }, { "item", "acid" }, { "below_c", 60 }, { "timeout", 7200 } });
	pour(*l, "water", "acid");
	must(*l, { { "do", "wait_until" }, { "item", "acid" }, { "below_c", 25 }, { "timeout", 7200 } });
	CHECK(grams_in(*l, "acid", "copper_sulfate_pentahydrate") > 4.0);
	stir(*l, "acid", false);
	paper(*l);
	pour(*l, "acid", "funnel");
	tip(*l, "acid", "funnel");
	wait_s(*l, 300);
	MESSAGE(grams_in(*l, "funnel", "copper_sulfate_pentahydrate") << " g of blue crystals on the paper");
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 63, blue from red copper: the acid, hot, takes none of the copper as it is, and the pinch alone is not the goal (Stage 1760)") {
	auto l = bench("blue_from_red");
	stir(*l, "acid", true);
	tip(*l, "crucible", "acid");
	heat_to(*l, "acid", 95);
	wait_s(*l, 180);
	off(*l);
	CHECK(grams_in(*l, "acid", "copper") > 3.95);
	CHECK(grams_in(*l, "acid", "copper_ion") < 0.05);
	paper(*l);
	tip(*l, "grain", "funnel");
	wait_s(*l, 60);
	CHECK_FALSE(all_met(*l));
}

TEST_CASE("puzzles: 63a, who goes first: alone, the black goes in warm acid as blue and the iron with a fizz, and nothing red is left (Stage 1760)") {
	auto l = bench("who_goes_first");
	tip(*l, "black", "cup_1");
	tip(*l, "grey", "cup_2");
	stir(*l, "cup_1", true);
	stir(*l, "cup_2", true);
	wait_s(*l, 1800);
	CHECK(grams_in(*l, "cup_1", "copper_oxide") < 0.005);
	CHECK(grams_in(*l, "cup_1", "copper_ion") > 0.07); // (0.1 g of the black holds 0.080 g of copper)
	CHECK(grams_in(*l, "cup_1", "copper") < 1e-4); // (none to see)
	CHECK(grams_in(*l, "cup_2", "iron") < 0.005);
	CHECK(grams_in(*l, "cup_2", "iron_ii_ion") > 0.09);
}

TEST_CASE("puzzles: 63a, who goes first: together the iron puts the copper back out, red; on the paper and named it is the goal, unnamed or misnamed it is not (Stage 1760)") {
	auto l = bench("who_goes_first");
	tip(*l, "dish", "cup_3");
	stir(*l, "cup_3", true);
	wait_s(*l, 900);
	const double red = grams_in(*l, "cup_3", "copper");
	CHECK(red > 2 * 0.14); // (twice the goal; the black holds 0.40)
	CHECK(grams_in(*l, "cup_3", "iron") < 0.005);
	CHECK(grams_in(*l, "cup_3", "copper_oxide") < 0.005);
	filtered(*l, "cup_3");
	MESSAGE(red << " g of red in the cup, " << grams_in(*l, "funnel", "copper") << " g on the paper");
	CHECK_FALSE(all_met(*l)); // (not named)
	name_it(*l, "black copper powder");
	CHECK_FALSE(all_met(*l));
	name_it(*l, "iron");
	CHECK_FALSE(all_met(*l));
	name_it(*l, "Copper");
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 63a, who goes first: the mixed powders on the paper as they are, called copper, are not it (Stage 1760)") {
	auto l = bench("who_goes_first");
	paper(*l);
	tip(*l, "dish", "funnel");
	name_it(*l, "copper");
	wait_s(*l, 60);
	CHECK_FALSE(all_met(*l));
}

TEST_CASE("puzzles: 63a, who goes first: the screen asks for a name and never says which (Stage 1760)") {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/puzzles/who_goes_first.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	for (int k = 0; k < 30; ++k) {
		ui->frame(1.0 / 60.0);
	}
	float x = 0, y = 0;
	bool asked = false;
	const auto look = [&](const std::string &where) {
		std::string all = ui->draw().text;
		for (const lab::a11y::Element &e : ui->elements()) {
			all += "\n" + e.name + " | " + e.label + " | " + e.value;
		}
		std::transform(all.begin(), all.end(), all.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
		asked = asked || all.find("named") != std::string::npos;
		for (const std::string answer : { "labelled \"", "not labelled", "copper metal", "red copper", "metallic copper" }) {
			CHECK_MESSAGE(all.find(answer) == std::string::npos, where << " says " << answer);
		}
	};
	look("the bench");
	// the pointer resting on each thing the goal draws, a second each
	std::vector<std::string> goals;
	for (const lab::a11y::Element &e : ui->elements()) {
		if (e.name.find("goal") != std::string::npos) {
			goals.push_back(e.name);
		}
	}
	REQUIRE(!goals.empty());
	for (const std::string &g : goals) {
		if (!ui->locate(g, x, y)) {
			continue;
		}
		for (int k = 0; k < 60; ++k) {
			ui->pointer(x, y, false);
			ui->frame(1.0 / 60.0);
		}
		look(g);
	}
	CHECK(asked);
	// the goal's own label on the funnel pressed, its ring open, and "what counts" pressed in it
	const auto press = [&](const std::string &what) {
		REQUIRE_MESSAGE(ui->locate(what, x, y), what);
		for (const bool down : { false, true, false }) {
			ui->pointer(x, y, down);
			ui->frame(1.0 / 60.0);
		}
		for (int k = 0; k < 20; ++k) {
			ui->frame(1.0 / 60.0);
		}
	};
	press("label:funnel:goal");
	std::string counts;
	for (const lab::a11y::Element &e : ui->elements()) {
		counts = e.name == "label:funnel:goal:counts" ? e.value : counts;
	}
	CHECK_MESSAGE(counts.find("named") != std::string::npos, "what counts: " << counts);
	look("the goal's ring");
	press("label:funnel:goal:counts");
	look("what counts, read");
	// a wrong name: the goal stays open, and nothing says which name is right
	ui->pointer(0, 0, false);
	for (const char *wrong : { "iron", "black copper powder" }) {
		name_it(ui->lab(), wrong);
		for (int k = 0; k < 90; ++k) {
			ui->frame(1.0 / 60.0);
		}
		CHECK_FALSE(all_met(ui->lab()));
		look(std::string("named ") + wrong + ", the bench");
	}
}

TEST_CASE("puzzles: 63a, who goes first: once the red is there, in the cup and on the paper, no line the screen adds names it, and a hand names it where the funnel stands (Stage 1760)") {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/puzzles/who_goes_first.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	ui->whole_view();
	for (int k = 0; k < 30; ++k) {
		ui->frame(1.0 / 60.0);
	}
	// every line painted and every element's words, with each of the three rested on and chosen, its details open
	std::set<std::string> details; // whose details were read, this time round
	bool sign = false; // the cup's reaction sign was among them
	const auto lines = [&]() {
		std::set<std::string> out;
		details.clear();
		sign = false;
		const auto take = [&](const std::string &chosen) {
			std::istringstream painted(ui->draw().text);
			for (std::string line; std::getline(painted, line);) {
				out.insert(line);
			}
			for (const lab::a11y::Element &e : ui->elements()) {
				if (e.name.rfind("suppl", 0) != 0) { // (the cabinet's own list of what it offers)
					out.insert(e.name + " | " + e.label + " | " + e.value);
				}
				sign = sign || e.name.rfind("sign:cup_3:", 0) == 0;
				if (e.name == "readout:rows" && !e.value.empty() && !chosen.empty()) {
					details.insert(chosen);
				}
			}
		};
		take("");
		for (const char *id : { "cup_3", "funnel", "flask" }) {
			float x = 0, y = 0;
			REQUIRE_MESSAGE(ui->locate(std::string("item:") + id, x, y), id);
			for (int k = 0; k < 60; ++k) {
				ui->pointer(x, y, false);
				ui->frame(1.0 / 60.0);
			}
			take("");
			for (const bool down : { false, true, false }) {
				ui->pointer(x, y, down, lab::Ui::ModRight);
				ui->frame(1.0 / 60.0);
			}
			for (int k = 0; k < 20; ++k) {
				ui->frame(1.0 / 60.0);
			}
			take(id);
			ui->key(lab::Ui::KeyEscape);
			ui->frame(1.0 / 60.0);
		}
		return out;
	};
	const std::set<std::string> each = { "cup_3", "funnel", "flask" };
	const std::set<std::string> before = lines();
	CHECK(details == each);
	const auto held_to = [&](const std::string &when) {
		const std::set<std::string> now = lines();
		CHECK_MESSAGE(details == each, when);
		for (std::string line : now) {
			if (before.count(line) > 0) {
				continue;
			}
			const std::string whole = line;
			for (const std::string given : { "black copper powder and iron dust", "black copper powder" }) { // (the bench's own labels)
				for (size_t at = line.find(given); at != std::string::npos; at = line.find(given)) {
					line.erase(at, given.size());
				}
			}
			CHECK_MESSAGE(!std::regex_search(line, std::regex("[Cc]opper|Cu([^a-z]|$)")), when << ": " << whole);
		}
	};
	lab::Lab &l = ui->lab();
	tip(l, "dish", "cup_3");
	stir(l, "cup_3", true);
	wait_s(l, 60); // (the reaction going: its sign is up)
	held_to("the copper coming out");
	CHECK(sign);
	wait_s(l, 840);
	REQUIRE(grams_in(l, "cup_3", "copper") > 0.14);
	held_to("the red in the cup");
	filtered(l, "cup_3");
	REQUIRE(grams_in(l, "funnel", "copper") > 0.14);
	held_to("the red on the paper");
	CHECK_FALSE(all_met(l)); // (not named yet)
	// named by hand where the funnel stands, on the flask: chosen, its "label" button pressed, typed, Enter
	float x = 0, y = 0;
	const auto press = [&](const std::string &what, int with) {
		REQUIRE_MESSAGE((ui->locate(what, x, y) || (lab::bring_into_sight(*ui, what) && ui->locate(what, x, y))), what); // (a shut panel opened by its booknote)
		for (const bool down : { false, true, false }) {
			ui->pointer(x, y, down, with);
			ui->frame(1.0 / 60.0);
		}
		for (int k = 0; k < 20; ++k) {
			ui->frame(1.0 / 60.0);
		}
	};
	press("item:funnel", lab::Ui::ModRight);
	press("relabel:funnel", 0);
	for (const char c : std::string("copper")) {
		ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
		ui->frame(1.0 / 60.0);
	}
	ui->key(lab::Ui::KeyEnter);
	for (int k = 0; k < 30; ++k) {
		ui->frame(1.0 / 60.0);
	}
	CHECK(all_met(l));
}
