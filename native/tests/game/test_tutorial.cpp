// The tutorial (GAME_SPEC §13.2): the demo as steps with checks read from the
// lab, played here with the pointer and nothing but its own gestures.
#include "lab/conditions.hpp"
#include "lab/recorder.hpp"
#include "lab/tutorial.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"
#include "reach.hpp"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

using lab::ItemView;
using lab::LabView;
using lab::TutorialView;

namespace {

using pupil::Pupil;
using pupil::read;

// a lab view by hand, for the conditions alone
LabView view_of(std::initializer_list<ItemView> items) {
	LabView v;
	v.items = items;
	return v;
}

std::unique_ptr<lab::Tutorial> tutorial_of(const std::string &steps_and_more, const LabView &bench, std::string &why) {
	return lab::Tutorial::open("{\"format\": \"chem-tutorial/1\", " + steps_and_more + "}", bench, why);
}

} // namespace

TEST_CASE("tutorial: followed with its own gestures, step by step, it completes the demo (Stage 12)") {
	Pupil p;
	const int steps = p.tutorial().steps;
	REQUIRE(steps > 20);
	CHECK(p.drawn(p.tutorial().title));
	int played = 0;
	while (p.tutorial().state == TutorialView::Running && p.tutorial().step < steps) {
		const int step = p.tutorial().step;
		const std::vector<lab::TutorialGesture> gestures = p.ui->tutorial()->gestures();
		for (const lab::TutorialGesture &g : gestures) {
			p.play(g);
			CHECK_MESSAGE(p.ui->message().empty(), "step " << step + 1 << ": " << p.ui->message());
		}
		played += static_cast<int>(gestures.size());
		// then the lab is waited on, as a player would
		p.watch([&] { return p.tutorial().step != step || p.tutorial().state != TutorialView::Running; }, 3 * 3600); // the crystals take two hours
		CHECK(p.tutorial().state != TutorialView::Failed);
		if (p.tutorial().state == TutorialView::Failed) {
			FAIL(p.tutorial().failure);
		}
	}
	CHECK(played > 25);
	REQUIRE(p.tutorial().state == TutorialView::Complete);
	CHECK(p.tutorial().step == steps);
	for (const lab::TutorialCheck &c : p.tutorial().checks) {
		CHECK_MESSAGE(c.done, c.text);
	}
	// GAME_SPEC §17: done when
	CHECK(p.item("balloon").submitted);
	CHECK(p.item("beaker").submitted);
	CHECK(p.item("crucible").submitted); // (Stage 773: the crystals handed in on their filter crucible)
	// (Stage 591, the user 2026-12-20: 0.75 g. The wall's profile reads its neck colder than a 1 cm ring's mean did, as the
	// half-millimetre reference has it: more of the malachite's steam lies there as dew, and more CO2 stays in the flask in its
	// place, 0.218 g of 0.994 g, the total as it was: 0.776 g in the balloon)
	CHECK(p.grams("balloon", "carbon_dioxide") > 0.75);
	// (Stage 53: its hot distillate cools slower through its glass, and evaporates more; Stage 63: the oxide's dissolving
	// slows at its end, the sulfate made holding the last of the acid as bisulfate, and the flask is warm meanwhile;
	// Stage 321: the mixing terms lower the copper-laden acid's free hydrogen ions, the oxide's rate's driver: 24.9 g)
	CHECK(p.grams("beaker", "water") > 24.0);
	CHECK(p.grams("crucible", "copper_sulfate_pentahydrate") > 8.9);
	CHECK(p.ui->lab().view().conserved);
	REQUIRE(p.tutorial().results.size() == 4);
	CHECK(p.drawn("Tutorial complete"));
	CHECK(p.drawn("crystals in the crucible: "));
	CHECK(p.ui->tutorial()->gestures().empty());
	for (const std::string &r : p.tutorial().results) {
		MESSAGE(r);
	}
	MESSAGE("the tutorial: " << steps << " steps, " << played << " gestures, " << p.ui->lab().step() / 60 << " s of the lab");
	// and reset begins it again
	p.click("reset");
	CHECK(p.tutorial().state == TutorialView::Running);
	CHECK(p.tutorial().step == 0);
	CHECK(p.drawn("Set out the flask"));
}

TEST_CASE("tutorial: played as a person plays it, slowly, at the speed it asks for, it completes (Stage 12)") {
	Pupil p;
	const int steps = p.tutorial().steps;
	int64_t step_limit = 0;
	while (p.tutorial().state == TutorialView::Running && p.tutorial().step < steps) {
		const int step = p.tutorial().step;
		const std::string title = p.tutorial().title;
		for (const lab::TutorialGesture &g : std::vector<lab::TutorialGesture>(p.ui->tutorial()->gestures())) {
			p.person(g);
			INFO("step " << step + 1 << ": " << title);
			REQUIRE_MESSAGE(!p.ui->lab().failed(), "step " << step + 1 << " (" << title << "): " << p.ui->message());
			CHECK_MESSAGE(p.ui->message().empty(), p.ui->message());
			if (p.tutorial().state != TutorialView::Running) {
				break;
			}
		}
		// then waits, looking at the card every half second
		step_limit = p.ui->lab().step() + 3 * 3600 * 60; // the longest step: the crystals, two hours
		while (p.tutorial().step == step && p.tutorial().state == TutorialView::Running) {
			REQUIRE_MESSAGE(p.ui->lab().step() < step_limit, "waited too long on step " << step + 1 << ": " << title);
			p.frames(45); // reading the card
			p.resume();
			const int64_t before = p.ui->lab().step();
			if (const char *keep = std::getenv("CHEM_TUTORIAL_SAVE")) { // the state before each half second, for a failure's diagnosis
				std::ofstream(keep) << p.ui->lab().save();
			}
			p.frames(30);
			REQUIRE_MESSAGE(!p.ui->lab().failed(), "step " << step + 1 << " (" << title << "): " << p.ui->message());
			if (p.ui->lab().step() == before && p.tutorial().step == step) {
				FAIL("step " << step + 1 << " (" << title << "): the clock stands, waiting for a gesture its gestures did not make; " << p.ui->message());
			}
		}
		if (p.tutorial().state == TutorialView::Failed) {
			FAIL("step " << step + 1 << " (" << title << "): " << p.tutorial().failure);
		}
	}
	REQUIRE(p.tutorial().state == TutorialView::Complete);
	CHECK(p.grams("crucible", "copper_sulfate_pentahydrate") > 8.0);
	for (const std::string &r : p.tutorial().results) {
		MESSAGE(r);
	}
}

TEST_CASE("tutorial: the screen points at what the step asks for, and stops once it is done (Stage 12)") {
	Pupil p;
	CHECK(p.tutorial().step == 0);
	const auto guides = [&] {
		int n = 0;
		for (const lab::DrawCommand &c : p.ui->draw().commands) {
			n += (c.color & 0xffffff00u) == 0xffc83c00u ? 1 : 0;
		}
		return n;
	};
	CHECK(guides() >= 4); // the flask, the cell, the arrow's line and its head
	p.drag("item:flask", "square:11,12");
	CHECK(p.tutorial().step == 1);
	CHECK(p.drawn("A burner under the flask"));
	p.drag("item:burner", "item:flask");
	p.drag("item:jar", "square:4,13");
	p.drag("item:jar", "item:flask"); // the panel: now it points at the tip button
	CHECK(p.tutorial().step == 3);
	CHECK(guides() == 1);
	p.click("panel:tip:malachite");
	CHECK(p.tutorial().step == 4);
	// a later step done early is passed when it is reached
	p.drag("item:balloon", "item:flask");
	p.click("valve:burner@1");
	p.click("speed:600");
	CHECK(p.tutorial().step == 7); // waiting on the malachite: nothing to point at
	CHECK(p.ui->tutorial()->gestures().empty());
	CHECK(guides() == 0);
	REQUIRE(p.tutorial().checks.size() == 1);
	CHECK(p.tutorial().checks[0].now == "5.000 g");
	CHECK(p.drawn("(now 5.000 g)"));
}

TEST_CASE("tutorial: only the step's own gestures are taken, and nothing else changes the lab (Stage 12)") {
	Pupil p;
	const auto refused = [&](const std::string &digest) {
		CHECK(p.ui->message().find("Not now") != std::string::npos);
		CHECK(p.ui->lab().digest() == digest);
	};
	std::string before = p.ui->lab().digest();
	p.drag("item:burner", "square:11,12"); // the flask comes first
	refused(before);
	CHECK(p.supplied("burner")); // (Stage 61: the cabinet is Supplies: refused, no copy is taken out)
	p.drag("item:jar", "outbox");
	refused(before);
	p.drag("item:flask", "cabinet"); // the right item, the wrong place
	refused(before);
	p.drag("item:flask", "square:11,12");
	CHECK(p.tutorial().step == 1);
	CHECK(p.ui->message().empty());
	before = p.ui->lab().digest();
	p.drag("item:burner", "square:19,12"); // onto the bench, not under the flask
	refused(before);
	p.drag("item:burner", "item:flask");
	p.drag("item:jar", "square:4,13");
	before = p.ui->lab().digest();
	p.click("valve:burner@1"); // the malachite first
	refused(before);
	p.drag("item:jar", "item:flask");
	p.click("panel:tip:malachite");
	p.drag("item:acid", "square:7,12"); // the acid's time is the second stage
	refused(p.ui->lab().digest());
	CHECK(p.supplied("acid")); // (Stage 61: refused, no copy is taken out of Supplies)
	p.drag("item:balloon", "item:flask");
	p.click("valve:burner@1");
	CHECK(p.tutorial().step == 6);
	// the clock waits while a gesture is asked for
	const int64_t at = p.ui->lab().step();
	p.ui->frame(5.0);
	CHECK(p.ui->lab().step() == at);
	CHECK(p.drawn("The clock waits for you."));
	p.click("speed:600"); // the clock is always the player's
	CHECK(p.tutorial().step == 7);
	CHECK(p.ui->tutorial()->waiting());
	const int64_t at_ticks = p.ui->lab().ticks();
	p.ui->frame(1.0 / 60.0);
	CHECK(p.ui->lab().ticks() - at_ticks >= 600 * lab::STEP_TICKS); // (Stage 117) ten seconds of the clock, in whole guided steps
	CHECK(p.ui->lab().step() > at);
	CHECK(p.drawn("The clock runs"));
	// while the lab is waited on, nothing but the clock
	before = p.ui->lab().digest();
	p.drag("item:balloon", "outbox");
	refused(before);
	CHECK(p.ui->message().find("wait for the lab") != std::string::npos);
	// and when the wait ends the clock stops within a second of the lab, for the next gesture
	p.watch([&] { return p.tutorial().step == 8; }, 1800);
	CHECK(p.grams("flask", "malachite") < 0.005);
	const int64_t stood = p.ui->lab().step();
	p.ui->frame(1.0);
	CHECK(p.ui->lab().step() == stood);
	p.drag("item:balloon", "outbox"); // the first free slot without a goal: not the one the step asks for
	CHECK_FALSE(p.item("balloon").submitted);
	p.drag("item:balloon", "slot:1");
	CHECK(p.item("balloon").submitted);
	CHECK(p.item("balloon").slot == 1);
	// reset is the player's too
	p.click("reset");
	CHECK(p.tutorial().step == 0);
	CHECK(p.supplied("balloon")); // (Stage 61: reset, the bench as it began: the balloon a supply again)
}

TEST_CASE("tutorial: a failure ends the run until a restart (Stage 12)") {
	// the lab driven by its commands, past the screen's guard: what the failures say
	std::string why;
	const auto played = [&](std::initializer_list<const char *> commands) {
		std::unique_ptr<lab::Lab> l = lab::Lab::open(read("data/benches/lab.json"), why);
		REQUIRE(l != nullptr);
		std::unique_ptr<lab::Tutorial> t = lab::Tutorial::open(read("data/tutorials/demo.json"), l->view(), why);
		REQUIRE_MESSAGE(t != nullptr, why);
		for (const char *c : commands) {
			REQUIRE_MESSAGE(l->command(c, why), c << ": " << why);
			t->follow(l->view(), 1.0, l->failed());
		}
		return std::make_pair(std::move(l), std::move(t));
	};
	{
		auto [l, t] = played({ R"({"do": "place", "item": "jar", "at": [3, 9]})", R"({"do": "submit", "item": "jar"})" });
		CHECK(t->view().state == TutorialView::Failed);
		CHECK(t->view().failure.find("Only the balloon") != std::string::npos);
		CHECK(t->gestures().empty());
		t->follow(l->view(), 1.0, false); // it stays failed
		CHECK(t->view().state == TutorialView::Failed);
		t->restart();
		CHECK(t->view().state == TutorialView::Running);
		CHECK(t->view().step == 0);
	}
	{
		auto [l, t] = played({ R"({"do": "place", "item": "flask", "at": [10, 8]})", R"({"do": "place", "item": "jar", "at": [3, 9]})",
				R"({"do": "tip", "from": "jar", "to": "flask", "species": "malachite", "all": true})", R"({"do": "place", "item": "acid", "at": [6, 8]})",
				R"({"do": "pour", "from": "acid", "to": "flask", "ml": 50})" });
		CHECK(t->view().state == TutorialView::Failed);
		CHECK(t->view().failure.find("never gets hot enough") != std::string::npos);
	}
	{
		auto [l, t] = played({ R"({"do": "place", "item": "beaker", "at": [18, 8]})", R"({"do": "place", "item": "acid", "at": [6, 8]})",
				R"({"do": "pour", "from": "acid", "to": "beaker", "ml": 50})", R"({"do": "submit", "item": "beaker"})" });
		CHECK(t->view().state == TutorialView::Failed);
		CHECK(t->view().failure.find("more than water") != std::string::npos);
	}
}

TEST_CASE("tutorial: the demo's crystals are handed in in the crucible: the flask, the suction flask, a wet crucible and an empty one each fail with their own line (Stage 773)") {
	std::string why;
	const auto failure = [&](std::initializer_list<const char *> commands) {
		std::unique_ptr<lab::Lab> l = lab::Lab::open(read("data/benches/lab.json"), why);
		REQUIRE(l != nullptr);
		std::unique_ptr<lab::Tutorial> t = lab::Tutorial::open(read("data/tutorials/demo.json"), l->view(), why);
		REQUIRE_MESSAGE(t != nullptr, why);
		for (const char *c : commands) {
			REQUIRE_MESSAGE(l->command(c, why), c << ": " << why);
			t->follow(l->view(), 1.0, l->failed());
		}
		REQUIRE(t->view().state == TutorialView::Failed);
		return t->view().failure;
	};
	CHECK(failure({ R"({"do": "place", "item": "flask", "at": [10, 8]})", R"({"do": "submit", "item": "flask"})" }).find("the crucible of crystals go in") != std::string::npos);
	CHECK(failure({ R"({"do": "place", "item": "suction", "at": [10, 8]})", R"({"do": "submit", "item": "suction"})" }).find("the crucible of crystals go in") != std::string::npos);
	CHECK(failure({ R"({"do": "place", "item": "crucible", "at": [10, 8]})", R"({"do": "place", "item": "water_bottle", "at": [18, 8]})",
				  R"({"do": "pour", "from": "water_bottle", "to": "crucible", "ml": 2})", R"({"do": "submit", "item": "crucible"})" })
				  .find("before its crystals were dry") != std::string::npos);
	CHECK(failure({ R"({"do": "place", "item": "crucible", "at": [10, 8]})", R"({"do": "submit", "item": "crucible"})" }).find("crucible was handed in without its crystals") !=
		  std::string::npos);
}

TEST_CASE("tutorial: a report whose answer the notebook is too short for yet opens, as a game kept half way does; one that names what is not there does not (Stage 529)") {
	ItemView beaker;
	beaker.id = "beaker";
	beaker.kind = "vessel";
	LabView v = view_of({ beaker });
	const auto note = [&](const char *what, double value, int64_t second) {
		lab::NoteEntry e;
		e.quantity.item = "beaker";
		e.quantity.what = what;
		e.value = value;
		e.ticks = second * 60000000;
		e.step = second;
		v.notebook.push_back(e);
	};
	const auto opened = [&](const std::string &answer, std::string &why) {
		return tutorial_of(R"("steps": [{"title": "t", "text": "", "checks": [{"text": "c", "when": {"item": "beaker", "place": "bench"}}]}],
			"report": [{"label": "r", "unit": "C", "truth": "1", "tolerance": 1, "answer": ")" +
								   answer + R"("}])",
					   v, why) != nullptr;
	};
	const std::vector<std::string> answers{ "held(beaker.celsius, 0.005)", "last(beaker.celsius) - first(beaker.celsius)", "x_above(beaker.celsius, beaker.ph, 90)", "at(beaker.celsius, beaker.ph, 7)" };
	for (int entries = 0; entries <= 3; ++entries) {
		for (const std::string &a : answers) {
			std::string why;
			CHECK_MESSAGE(opened(a, why), entries << " entries, " << a << ": " << why);
		}
		note("celsius", 20.0 + 10.0 * entries, entries);
		if (entries > 0) {
			note("ph", 3.0 + entries, entries);
		}
	}
	std::string why;
	CHECK_FALSE(opened("last(jug.celsius)", why));
	CHECK_FALSE(opened("held(beaker.celsius", why));
	CHECK_FALSE(opened("no_such(beaker.celsius)", why));
}

// (Stage 1646) A step's gestures are played while one of its checks asks something of the player (Tutorial::gestures): beside
// waits alone they never are. copper_ore's "Until it is dry" clicked 60x so, and its lesson was played at 1x: 42 min for 14.
static std::string dead_steps(const nlohmann::json &tutorial) {
	std::string dead;
	int n = 0;
	for (const nlohmann::json &s : tutorial.value("steps", nlohmann::json::array())) {
		++n;
		const bool plays = s.contains("play") && !s["play"].empty();
		const nlohmann::json checks = s.value("checks", nlohmann::json::array());
		if (plays && std::all_of(checks.begin(), checks.end(), [](const nlohmann::json &c) { return c.value("wait", false); })) {
			dead += (dead.empty() ? "" : ",") + std::to_string(n);
		}
	}
	return dead;
}

TEST_CASE("tutorial: no step has gestures that are never played, its checks all waits, but the eight owed (Stage 1646)") {
	// it fires: a click beside a wait alone; not beside a check that asks, nor in a step without gestures
	CHECK(dead_steps(nlohmann::json::parse(R"({"steps": [{"checks": [{"wait": true}], "play": [{"click": "speed:60"}]},
		{"checks": [{"wait": true}, {"text": "the clock at 10x or more"}], "play": [{"click": "speed:60"}]}, {"checks": [{"wait": true}]}]})")) == "1");
	// owed (the Chem group): each clicks a speed. The first five are played slower than their words say, and mending one makes its
	// records again; the last three stand at 60x already. One mended comes out of this list; none goes in.
	const std::map<std::string, std::string> owed{ { "alum", "19" }, { "ammine", "22" }, { "dumas", "13" }, { "gravimetric", "21" }, { "sulfate", "21" },
		{ "copper_cycle", "20" }, { "separate", "13" }, { "yield", "21" } };
	std::map<std::string, std::string> found;
	int read_files = 0;
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/tutorials")) {
		if (f.path().extension() != ".json") {
			continue;
		}
		++read_files;
		const std::string dead = dead_steps(nlohmann::json::parse(read("data/tutorials/" + f.path().filename().string())));
		if (!dead.empty()) {
			found[f.path().stem().string()] = dead;
		}
	}
	CHECK(read_files > 50);
	for (const auto &[id, steps] : found) {
		CHECK_MESSAGE((owed.count(id) != 0 && owed.at(id) == steps), id << " step " << steps << ": its gestures are never played: give it a check that asks (\"the clock at 10x or more\")");
	}
	for (const auto &[id, steps] : owed) {
		CHECK_MESSAGE(found.count(id) != 0, id << " is mended: take it out of the list");
	}
}

TEST_CASE("tutorial: conditions read the lab's view (Stage 12)") {
	ItemView flask, burner, balloon;
	flask.id = "flask";
	flask.kind = "vessel";
	flask.place = "bench";
	flask.celsius = 25.0;
	flask.liquid_ml = 50.0;
	flask.contents = { { "malachite", "Cu2CO3(OH)2", 's', false, 0.01, 2.0, 1000, 10.0 },
		{ "copper_sulfate_pentahydrate", "CuSO4.5H2O", 's', false, 0.03, 8.0, 5000, 200.0 },
		{ "nitrogen", "N2", 'g', false, 0.003, 0.084, 0, 0.0 },
		{ "carbon_dioxide", "CO2", 'g', false, 0.001, 0.044, 0, 0.0 },
		{ "glass", "SiO2", 's', true, 1.0, 100.0, 0, 0.0 } };
	burner.id = "burner";
	burner.kind = "burner";
	burner.place = "under";
	burner.under = 0;
	burner.valve = 0.5;
	balloon.id = "balloon";
	balloon.kind = "balloon";
	balloon.place = "on";
	balloon.on = 0;
	const LabView bench = view_of({ flask, burner, balloon });
	const auto passes = [&](const std::string &when) {
		std::string why;
		auto t = tutorial_of("\"steps\": [{\"title\": \"t\", \"text\": \"x\", \"checks\": [{\"text\": \"c\", \"when\": " + when + "}]}]", bench, why);
		REQUIRE_MESSAGE(t != nullptr, why << " in " << when);
		t->follow(bench, 60.0, false);
		return t->view().state == TutorialView::Complete;
	};
	CHECK(passes(R"({"item": "flask", "place": "bench"})"));
	CHECK_FALSE(passes(R"({"item": "flask", "place": "cabinet"})"));
	CHECK(passes(R"({"item": "burner", "under": "flask"})"));
	CHECK(passes(R"({"item": "balloon", "on": "flask"})"));
	CHECK_FALSE(passes(R"({"item": "balloon", "on": "burner"})"));
	CHECK(passes(R"({"item": "burner", "valve_at_least": 0.5, "valve_at_most": 0.5})"));
	CHECK_FALSE(passes(R"({"item": "burner", "valve_at_least": 0.6})"));
	CHECK(passes(R"({"item": "flask", "above_c": 24, "below_c": 26})"));
	CHECK(passes(R"({"item": "flask", "liquid_above_ml": 45, "liquid_below_ml": 55})"));
	CHECK(passes(R"({"item": "flask", "species": "malachite", "above_g": 1.9, "below_g": 2.1})"));
	CHECK(passes(R"({"item": "flask", "species": "copper_oxide", "below_g": 0.001})")); // absent is none
	CHECK(passes(R"({"item": "flask", "species": "copper_sulfate_pentahydrate", "purity_above": 0.79})")); // 8 of 10 g; the walls and the gas not counted
	CHECK_FALSE(passes(R"({"item": "flask", "species": "copper_sulfate_pentahydrate", "purity_above": 0.81})"));
	CHECK(passes(R"({"item": "flask", "holds_only": ["malachite", "copper_sulfate_pentahydrate", "nitrogen", "carbon_dioxide"]})"));
	CHECK_FALSE(passes(R"({"item": "flask", "holds_only": ["malachite", "copper_sulfate_pentahydrate", "nitrogen"]})"));
	CHECK(passes(R"({"speed_at_least": 60})"));
	CHECK_FALSE(passes(R"({"speed_at_least": 600})"));
	CHECK(passes(R"({"conserved": true})"));
	CHECK(passes(R"({"not": {"item": "flask", "stirred": true}})"));
	CHECK(passes(R"({"any": [{"item": "flask", "stirred": true}, {"item": "flask", "submitted": false}]})"));
	CHECK_FALSE(passes(R"({"all": [{"item": "flask", "stirred": false}, {"item": "flask", "burst": true}]})"));
}

TEST_CASE("tutorial: a check on a wire, and the results shown once complete: grams, purity, a gas's share, crystals (Stage 123)") {
	// (what only the long plays ran before, so the sanitizers' cover need not run them: tools/impact.py)
	ItemView flask, meter;
	flask.id = "flask";
	flask.kind = "vessel";
	flask.place = "bench";
	flask.contents = { { "copper_sulfate_pentahydrate", "CuSO4.5H2O", 's', false, 0.03, 8.0, 1234567, 1500.0 },
		{ "malachite", "Cu2CO3(OH)2", 's', false, 0.01, 2.0, 1000, 10.0 },
		{ "nitrogen", "N2", 'g', false, 0.003, 0.084, 0, 0.0 },
		{ "carbon_dioxide", "CO2", 'g', false, 0.001, 0.044, 0, 0.0 },
		{ "glass", "SiO2", 's', true, 1.0, 100.0, 0, 0.0 } };
	meter.id = "meter";
	meter.kind = "thermometer";
	meter.place = "bench";
	LabView bench = view_of({ flask, meter });
	bench.conserved = true;
	const std::string results = R"("results": [{"label": "blue", "item": "flask", "species": "copper_sulfate_pentahydrate", "show": ["g", "purity", "crystals"]},)"
								R"( {"label": "gas", "item": "flask", "species": "carbon_dioxide", "show": ["gas_share"]},)"
								R"( {"label": "none", "item": "flask", "species": "copper_oxide", "show": ["crystals"]}])";
	const auto run = [&](const LabView &v, const std::string &wire) {
		std::string why;
		auto t = tutorial_of(R"("steps": [{"title": "t", "text": "x", "checks": [{"text": "c", "when": {"wire": )" + wire + "}}]}], " + results, v, why);
		REQUIRE_MESSAGE(t != nullptr, why);
		t->follow(v, 60.0, false);
		return t;
	};
	// no wire: the step waits
	CHECK(run(bench, R"({"from": "meter", "to": "flask"})")->view().state != TutorialView::Complete);
	bench.wires.push_back(lab::Wire{ "meter", "flask" });
	CHECK(run(bench, R"({"from": "flask", "to": "meter"})")->view().state != TutorialView::Complete); // (its direction counts)
	auto t = run(bench, R"({"from": "thermometer", "to": "flask"})"); // (a part by its kind)
	REQUIRE(t->view().state == TutorialView::Complete);
	const std::vector<std::string> &shown = t->view().results;
	REQUIRE(shown.size() == 4);
	CHECK(shown[0] == "blue: 8.000 g, 80.000% pure, 1,234,567 crystals of 1.50 mm"); // (of 10 g not the wall's or the gas's)
	CHECK(shown[1] == "gas: 25.0% of its gas");
	CHECK(shown[2] == "none: 0 crystals of 0.00 mm");
	CHECK(shown[3] == "every element, mass and energy: unchanged");
}

TEST_CASE("tutorial: one the bench cannot follow is refused, with the reason (Stage 12)") {
	ItemView flask;
	flask.id = "flask";
	const LabView bench = view_of({ flask });
	const auto refused = [&](const std::string &body, const std::string &reason) {
		std::string why;
		const bool none = tutorial_of(body, bench, why) == nullptr;
		CHECK_MESSAGE(none, body);
		CHECK_MESSAGE(why.find(reason) != std::string::npos, why);
	};
	const std::string step = R"("steps": [{"title": "t", "text": "x", "checks": [{"text": "c", "when": )";
	refused(R"("steps": [])", "no steps");
	refused(step + R"({"item": "beaker", "place": "bench"}}]}])", "no item \"beaker\"");
	refused(step + R"({"item": "flask", "colour": "blue"}}]}])", "when.colour: not a key of a condition");
	refused(step + R"({"item": "flask", "place": "shelf"}}]}])", "when.place: \"shelf\" is not one of");
	refused(step + R"({"item": "flask", "species": "gold"}}]}])", "no species");
	refused(step + R"({"item": "flask", "species": "water"}}]}])", "no \"above_g\"");
	refused(step + R"({"place": "bench"}}]}])", "names no \"item\"");
	refused(step + R"({"item": "flask", "above_g": 1}}]}])", "names no \"species\"");
	refused(R"("steps": [{"title": "t", "text": "x", "checks": []}])", "has no checks");
	refused(R"("steps": [{"title": "t", "text": "x", "checks": [{"text": "c", "when": {"item": "flask", "place": "bench"}}], "play": [{"tap": "x"}]}])", "a gesture");
	std::string why;
	CHECK(lab::Tutorial::open("{\"format\": \"chem-tutorial/2\"}", bench, why) == nullptr);
	CHECK(why.find("chem-tutorial/1") != std::string::npos);
	// the game's own tutorial on its own bench
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE(ui != nullptr);
	CHECK_MESSAGE(ui->tutor(read("data/tutorials/demo.json"), why), why);
	// and not on a bench without its items
	CHECK_FALSE(lab::Tutorial::open(read("data/tutorials/demo.json"), bench, why));
}

TEST_CASE("conditions: purity and a balloon's fill are quantities, and any quantity compares (Stage 13)") {
	ItemView flask, balloon;
	flask.id = "flask";
	flask.kind = "vessel";
	flask.place = "bench";
	flask.contents = { { "malachite", "Cu2CO3(OH)2", 's', false, 0.01, 2.0, 1000, 10.0 },
		{ "copper_sulfate_pentahydrate", "CuSO4.5H2O", 's', false, 0.03, 8.0, 5000, 200.0 },
		{ "nitrogen", "N2", 'g', false, 0.003, 0.084, 0, 0.0 },
		{ "carbon_dioxide", "CO2", 'g', false, 0.001, 0.044, 0, 0.0 },
		{ "glass", "SiO2", 's', true, 1.0, 100.0, 0, 0.0 } };
	balloon.id = "balloon";
	balloon.kind = "balloon";
	balloon.place = "bench";
	balloon.capacity_ml = 3000.0;
	balloon.gas_ml = 750.0;
	const LabView bench = view_of({ flask, balloon });
	using lab::Quantity;
	// a solid's share of the solids and liquids by mass, the walls and the gas not counted
	CHECK(*lab::measure(bench, Quantity{ "flask", "copper_sulfate_pentahydrate", "purity" }) == doctest::Approx(80.0));
	// a gas's share of the gas by amount
	CHECK(*lab::measure(bench, Quantity{ "flask", "carbon_dioxide", "purity" }) == doctest::Approx(25.0));
	CHECK(*lab::measure(bench, Quantity{ "flask", "copper_oxide", "purity" }) == 0.0);
	CHECK(*lab::measure(bench, Quantity{ "balloon", "fill", "g" }) == doctest::Approx(25.0));
	CHECK_FALSE(lab::measure(bench, Quantity{ "flask", "fill", "g" })); // a vessel has no capacity
	CHECK(lab::label(bench, Quantity{ "flask", "copper_sulfate_pentahydrate", "purity" }) == "flask: CuSO4.5H2O(s) purity (%)");
	CHECK(lab::shown(Quantity{ "flask", "copper_sulfate_pentahydrate", "purity" }, 99.95) == "99.950 %");
	CHECK(lab::quantities_of(bench.items[1]).back() == Quantity{ "balloon", "fill", "g" });

	const auto passes = [&](const std::string &when) {
		std::string why;
		auto t = tutorial_of("\"steps\": [{\"title\": \"t\", \"text\": \"x\", \"checks\": [{\"text\": \"c\", \"when\": " + when + "}]}]", bench, why);
		REQUIRE_MESSAGE(t != nullptr, why << " in " << when);
		t->follow(bench, 60.0, false);
		return t->view().state == TutorialView::Complete;
	};
	CHECK(passes(R"({"item": "flask", "quantity": {"what": "copper_sulfate_pentahydrate", "measure": "purity"}, "compare": "at_least", "value": 80})"));
	CHECK_FALSE(passes(R"({"item": "flask", "quantity": {"what": "copper_sulfate_pentahydrate", "measure": "purity"}, "compare": "above", "value": 80.5})"));
	CHECK(passes(R"({"quantity": {"item": "balloon", "what": "fill"}, "compare": "between", "values": [20, 30]})"));
	CHECK(passes(R"({"item": "flask", "quantity": {"what": "copper_sulfate_pentahydrate", "measure": "count"}, "compare": "outside", "values": [0, 4999]})"));
	CHECK_FALSE(passes(R"({"quantity": {"item": "flask", "what": "fill"}, "compare": "below", "value": 100})")); // not a quantity of a vessel: never holds

	const auto refused = [&](const std::string &when, const std::string &reason) {
		std::string why;
		const bool none = tutorial_of("\"steps\": [{\"title\": \"t\", \"text\": \"x\", \"checks\": [{\"text\": \"c\", \"when\": " + when + "}]}]", bench, why) == nullptr;
		CHECK_MESSAGE(none, when);
		CHECK_MESSAGE(why.find(reason) != std::string::npos, why);
	};
	refused(R"({"item": "flask", "quantity": {"what": "water"}, "value": 1})", "a comparison is");
	refused(R"({"item": "flask", "quantity": {"what": "water"}, "compare": "nearly", "value": 1})", "when.compare: \"nearly\" is not one of");
	refused(R"({"item": "flask", "quantity": {"what": "water"}, "compare": "between", "value": 1})", "values");
	refused(R"({"item": "flask", "quantity": {"what": "water"}, "compare": "between", "values": [3, 1]})", "low end");
	refused(R"({"item": "flask", "quantity": {"what": "water", "measure": "taste"}, "compare": "above", "value": 1})", "\"purity\"");
	refused(R"({"quantity": {"what": "water"}, "compare": "above", "value": 1})", "names no \"item\"");
}

namespace {

// (Stage 1773, the review) the guide's frame stands over everything painted after it: no fill over the outline it draws last
bool guide_on_top(lab::Ui &ui, int &frames) {
	const lab::DrawList &d = ui.draw();
	long last = -1;
	frames = 0;
	for (size_t i = 0; i < d.commands.size(); ++i) {
		const lab::DrawCommand &c = d.commands[i];
		if (c.type == lab::DrawCommand::Outline && c.width == 3.0f && (c.color & 0xffffff00u) == 0xffc83c00u) {
			last = static_cast<long>(i);
			++frames;
		}
	}
	for (size_t i = static_cast<size_t>(last + 1); last >= 0 && i < d.commands.size(); ++i) {
		const lab::DrawCommand &c = d.commands[i];
		const lab::DrawCommand &g = d.commands[static_cast<size_t>(last)];
		if (c.type == lab::DrawCommand::Rect && c.w > 0.0f && c.x < g.x + g.w && c.x + c.w > g.x && c.y < g.y + g.h && c.y + c.h > g.y && (c.color & 0xff) > 0) {
			return false;
		}
	}
	return last >= 0;
}

// a pointer walked to a vessel, as a person's, until its card stands
void walk_to_card(lab::Ui &ui, const std::string &item) {
	float tx = 0.0f, ty = 0.0f;
	REQUIRE(ui.locate(item, tx, ty));
	for (int k = 1; k <= 120; ++k) {
		const float s = static_cast<float>(std::min(k, 40)) / 40.0f;
		ui.pointer(960.0f + (tx - 960.0f) * s, 300.0f + (ty - 300.0f) * s, false);
		ui.frame(1.0 / 60.0);
		ui.draw();
	}
}

} // namespace

TEST_CASE("tutorial: with the notebook open, a vessel's card stands under the guide's frame on its page (Stage 1773)") {
	Pupil p("data/benches/prepare.json", "data/tutorials/prepare.json");
	const std::vector<lab::TutorialGesture> gestures(p.ui->tutorial()->gestures());
	REQUIRE(!gestures.empty());
	p.play(gestures.front()); // the notebook opened; the guide goes on to a tab of its page
	for (int k = 0; k < 60; ++k) {
		p.ui->frame(1.0 / 60.0);
	}
	walk_to_card(*p.ui, "item:flask");
	float cx = 0.0f, cy = 0.0f;
	CHECK_MESSAGE(p.ui->locate("card-bar:flask@0.1", cx, cy), "no card stands for the flask");
	int frames = 0;
	CHECK_MESSAGE(guide_on_top(*p.ui, frames), "a fill is painted over the guide's frame (frames: " << frames << ")");
}

TEST_CASE("tutorial: with a part's editor open, a vessel's card stands under the guide's frame on its button (Stage 1773)") {
	Pupil p;
	const auto editing = [&] {
		float x = 0, y = 0;
		return p.ui->locate("edit:set", x, y);
	};
	while (p.tutorial().title != "Watch the flask's water") {
		REQUIRE(p.tutorial().state == TutorialView::Running);
		const int step = p.tutorial().step;
		for (const lab::TutorialGesture &g : std::vector<lab::TutorialGesture>(p.ui->tutorial()->gestures())) {
			p.play(g);
		}
		p.watch([&] { return p.tutorial().step != step; }, 3600);
	}
	REQUIRE(editing());
	walk_to_card(*p.ui, "item:flask");
	float cx = 0.0f, cy = 0.0f;
	CHECK_MESSAGE(p.ui->locate("card-bar:flask@0.1", cx, cy), "no card stands for the flask");
	int frames = 0;
	CHECK_MESSAGE(guide_on_top(*p.ui, frames), "a fill is painted over the guide's frame (frames: " << frames << ")");
}

TEST_CASE("tutorial: in the part editor only the step's own settings are taken, and a wrong one cannot be set (Stage 13)") {
	Pupil p;
	// played as the tutorial asks, up to the step titled `title`
	const auto play_to = [&](const std::string &title) {
		while (p.tutorial().title != title) {
			REQUIRE(p.tutorial().state == TutorialView::Running);
			const int step = p.tutorial().step;
			for (const lab::TutorialGesture &g : std::vector<lab::TutorialGesture>(p.ui->tutorial()->gestures())) {
				p.play(g);
			}
			p.watch([&] { return p.tutorial().step != step; }, 3600);
		}
	};
	const auto editing = [&] {
		float x = 0, y = 0;
		return p.ui->locate("edit:set", x, y);
	};
	const auto monitor = [&] { return p.item("monitor1").part; };
	// what the tutorial's pointer outlines: is `what` inside it
	const auto pointed = [&](const std::string &what) {
		float x = 0, y = 0;
		REQUIRE(reach::locate(*p.ui, what, x, y));
		int outlines = 0;
		bool inside = false;
		for (const lab::DrawCommand &c : p.ui->draw().commands) {
			if (c.type == lab::DrawCommand::Outline && c.width == 3.0f && (c.color & 0xffffff00u) == 0xffc83c00u) {
				++outlines;
				inside = inside || (x >= c.x && x <= c.x + c.w && y >= c.y && y <= c.y + c.h);
			}
		}
		return outlines == 1 && inside;
	};
	play_to("Watch the flask's water");
	CHECK(pointed("edit:kind:material")); // the flask is sensed: then the kind, the material, its measure (Stage 26)
	float hidden_x = 0, hidden_y = 0;
	CHECK_FALSE(p.ui->locate("edit:material:water", hidden_x, hidden_y)); // not shown yet: no kind is chosen
	p.click("edit:kind:material");
	CHECK(pointed("edit:material:water"));
	p.click("edit:material:water");
	CHECK(pointed("edit:measure:g"));
	p.click("edit:measure:g");
	REQUIRE(p.tutorial().title == "Below 12 g");
	REQUIRE(editing());
	CHECK(pointed("edit:value:0")); // "below" is already chosen: the value, until it reads 12
	p.click("edit:value:0");
	p.type("1");
	CHECK(pointed("edit:value:0"));
	p.type("2");
	CHECK(pointed("edit:set")); // only now the button
	p.ui->key(lab::Ui::KeyBackspace);
	CHECK(pointed("edit:value:0"));
	p.click("edit:compare:above"); // not what the step asks: refused, below stays chosen
	CHECK(p.ui->message().find("Not now") != std::string::npos);
	p.click("edit:nudge:1");
	p.click("edit:cancel");
	p.ui->key(lab::Ui::KeyEscape);
	CHECK(editing()); // it cannot be closed half set
	p.click("edit:value:0");
	p.type("15"); // the 5 is not the step's 12
	CHECK(p.ui->message().find("Not that") != std::string::npos);
	p.click("edit:set"); // 1 g: the step's check would not hold
	CHECK(p.ui->message().find("the monitor signals below 12 g of water") != std::string::npos);
	CHECK(editing());
	CHECK_FALSE(monitor().watching);
	p.type("2");
	p.click("edit:set");
	CHECK(p.ui->message().empty());
	CHECK(monitor().watching);
	CHECK(monitor().comparison.a == 12.0);
	CHECK(p.tutorial().title == "Rig it to the burner");
	play_to("Close the valve when it signals");
	REQUIRE(editing());
	CHECK(pointed("edit:on:value")); // its row's value, until it is set to 0 %
	p.click("edit:set"); // "when on" left as it is: the valve would never close
	CHECK(p.ui->message().find("the burner closes when the monitor signals") != std::string::npos);
	CHECK(p.ui->lab().view().rigs.empty());
	p.click("edit:off:value"); // the other row
	p.click("edit:form:change");
	CHECK(p.ui->message().find("Not now") != std::string::npos);
	p.click("edit:on:value");
	p.type("5");
	p.type("0");
	CHECK(pointed("edit:set"));
	p.click("edit:set");
	REQUIRE(p.ui->lab().view().rigs.size() == 1);
	const lab::Rig rig = p.ui->lab().view().rigs[0];
	CHECK(*rig.on == 0.0);
	CHECK_FALSE(rig.off.has_value());
	CHECK(p.tutorial().title == "An alarm");
}

TEST_CASE("condition recorded_of: a reading of the named sample alone counts, one that says none counts for any (Stage 1027)") {
	ItemView spec, s1, s2;
	spec.id = "spec";
	s1.id = "s1";
	s2.id = "s2";
	LabView v = view_of({ spec, s1, s2 });
	const auto read_of = [&](std::optional<std::string> of) {
		lab::NoteEntry e;
		e.quantity.item = "spec";
		e.quantity.what = "absorbance";
		e.of = std::move(of);
		v.notebook.push_back(e);
	};
	const auto holds = [&](const char *when) {
		std::string why;
		const bool met = lab::holds_when(nlohmann::json::parse(when), lab::StepEnd{ v, 1.0 }, why);
		CHECK(why == "");
		return met;
	};
	const char *of_s2 = R"({"item": "spec", "recorded": "absorbance", "recorded_of": "s2"})";
	const char *twice_s1 = R"({"item": "spec", "recorded": "absorbance", "recorded_of": "s1", "recorded_count": 2})";
	const char *any_twice = R"({"item": "spec", "recorded": "absorbance", "recorded_count": 2})";
	read_of("s1");
	read_of(""); // (nothing in the well)
	CHECK_FALSE(holds(of_s2));
	CHECK_FALSE(holds(twice_s1));
	CHECK(holds(any_twice)); // (no sample named: every entry, as before)
	read_of("s2");
	CHECK(holds(of_s2));
	CHECK_FALSE(holds(twice_s1));
	read_of(std::nullopt); // (a save before the stage)
	CHECK(holds(twice_s1));
	for (const char *wrong : { R"({"item": "spec", "recorded_of": "s1"})", R"({"item": "spec", "recorded": "absorbance", "recorded_of": "s9"})" }) {
		std::string why;
		CHECK_FALSE(lab::holds_when(nlohmann::json::parse(wrong), lab::StepEnd{ v, 1.0 }, why));
		CHECK_MESSAGE(!why.empty(), wrong);
	}
}

TEST_CASE("tutorial flames: the probe on the burner's body is not in its flame, on the flame it is (Stage 1027)") {
	Pupil p("data/benches/flames.json", "data/tutorials/flames.json");
	p.last_step = 1;
	pupil::follow_through(p, 600);
	REQUIRE(p.tutorial().step == 2);
	p.drag("probe:viewer", "item:burner");
	p.frames(30);
	REQUIRE(p.item("viewer").probe_on == "burner");
	CHECK(p.tutorial().step == 2);
	REQUIRE(p.tutorial().checks.size() == 1);
	CHECK_FALSE(p.tutorial().checks[0].done);
	p.drag("probe:viewer", "flame:burner");
	p.frames(30);
	CHECK(p.item("viewer").probe_v < 0.0);
	CHECK(p.tutorial().step == 3);
}

TEST_CASE("tutorial: a condition on a water tap reads what its sink holds, or what has gone down its drain, of a species (Stage 1682)") {
	ItemView tap;
	tap.id = "tap";
	tap.kind = "water_tap";
	tap.place = "bench";
	tap.sink_contents = { { "water", "H2O", 'l', false, 0.5, 9.0, 0, 0.0 }, { "sodium_chloride", "NaCl", 's', false, 0.01, 0.58, 10, 100.0 } };
	tap.drain_contents = { { "water", "H2O", 'l', false, 5.0, 90.0, 0, 0.0 }, { "sodium_ion", "Na+", 'a', false, 0.05, 1.15, 0, 0.0 }, { "chloride_ion", "Cl-", 'a', false, 0.05, 1.77, 0, 0.0 } };
	ItemView dish;
	dish.id = "dish";
	dish.kind = "vessel";
	dish.place = "bench";
	const LabView bench = view_of({ tap, dish });
	const auto passes = [&](const std::string &when) {
		std::string why;
		auto t = tutorial_of("\"steps\": [{\"title\": \"t\", \"text\": \"x\", \"checks\": [{\"text\": \"c\", \"when\": " + when + "}]}]", bench, why);
		REQUIRE_MESSAGE(t != nullptr, why << " in " << when);
		t->follow(bench, 60.0, false);
		return t->view().state == TutorialView::Complete;
	};
	const auto read = [](const std::string &item, const std::string &what, const std::string &measure, const std::string &compare, double value) {
		return R"({"item": ")" + item + R"(", "quantity": {"what": ")" + what + R"(", "measure": ")" + measure + R"("}, "compare": ")" + compare + R"(", "value": )" + std::to_string(value) + "}";
	};
	CHECK(passes(read("tap", "sodium_ion", "drain_g", "above", 1.1)));
	CHECK_FALSE(passes(read("tap", "sodium_ion", "drain_g", "above", 1.2)));
	CHECK(passes(read("tap", "sodium_chloride", "sink_g", "above", 0.5)));
	CHECK_FALSE(passes(read("tap", "sodium_chloride", "drain_g", "above", 0.1))); // dissolved is its ions, not the solid
	CHECK(passes(read("tap", "sodium_ion", "sink_g", "below", 0.001)));
	CHECK_FALSE(passes(read("dish", "sodium_ion", "drain_g", "below", 1.0))); // a vessel has no drain: it reads nothing, never met
	// the words a goal strip shows: the two terms of a goal are told apart (a plain mass is not)
	CHECK(lab::label(bench, lab::Quantity{ "tap", "sodium_ion", "sink_g" }).find(" in its sink") != std::string::npos);
	CHECK(lab::label(bench, lab::Quantity{ "tap", "sodium_ion", "drain_g" }).find(" down its drain") != std::string::npos);
	CHECK(lab::label(bench, lab::Quantity{ "tap", "sodium_ion", "g" }).find("its") == std::string::npos);
}
