// Notices (GAME_SPEC §13.4): what the lab says happened, at a level the player
// may silence; and the notice part, which hears them.
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>

using lab::Notice;

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

std::unique_ptr<lab::Lab> open(const char *file = "data/benches/demo.json") {
	std::string why;
	auto made = lab::Lab::open(read(file), why);
	REQUIRE_MESSAGE(made != nullptr, why);
	return made;
}

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

int count(const lab::Lab &l, Notice::Level level, const std::string &part) {
	int n = 0;
	for (const Notice &x : l.view().notices) {
		n += x.level == level && x.says.find(part) != std::string::npos ? 1 : 0;
	}
	return n;
}

std::string all(const lab::Lab &l) {
	std::string out;
	for (const Notice &x : l.view().notices) {
		out += std::to_string(x.step) + " " + lab::level_name(x.level) + " " + x.says + "\n";
	}
	return out;
}

} // namespace

// (the demo, as the lab tells it, Stage 16: test_demo_record.cpp, on the one play of the session that holds its record;
// Stage 68)

TEST_CASE("notices: warnings and dangers: a balloon nearly full, then bursting; a flask boiled dry; a spill into the tray (Stage 16)") {
	// the balloon: malachite heated hard under it, a small balloon
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "flask", "at": [0, 0], "kind": "vessel", "volume_ml": 250, "wall": "glass", "wall_g": 100, "loss": 0.9, "contents": {"malachite": {"g": 5, "particles": 2500000}}},
		{"id": "bag", "kind": "balloon", "wall": "latex", "wall_g": 2, "loss": 0.5, "capacity_ml": 450},
		{"id": "flame", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})",
			why);
	REQUIRE_MESSAGE(l != nullptr, why);
	l->set_checking(false);
	for (const char *c : { R"({"do": "heat", "burner": "flame", "vessel": "flask"})", R"({"do": "attach", "item": "bag", "to": "flask"})",
				 R"({"do": "valve", "burner": "flame", "to": 1})" }) {
		must(*l, c);
	}
	for (int i = 0; i < 400 && count(*l, Notice::Danger, "burst") == 0; ++i) {
		REQUIRE(l->advance(60, why));
	}
	INFO(all(*l));
	CHECK(count(*l, Notice::Warning, "bag is 8") == 1); // 80% and more: once
	CHECK(count(*l, Notice::Danger, "bag burst") == 1);
	// a flask with a little water, boiled until it is dry (water: the acid's
	// would never go, held by the acid, concentrated: Stage 19)
	auto d = lab::Lab::open(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "flask", "at": [0, 0], "kind": "vessel", "volume_ml": 250, "wall": "glass", "wall_g": 100, "loss": 0.9, "contents": {"water": {"g": 5}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})",
			why);
	REQUIRE_MESSAGE(d != nullptr, why);
	d->set_checking(false);
	for (const char *c : { R"({"do": "heat", "burner": "burner", "vessel": "flask"})", R"({"do": "valve", "burner": "burner", "to": 1})" }) {
		must(*d, c);
	}
	for (int i = 0; i < 600 && count(*d, Notice::Warning, "boiled dry") == 0; ++i) {
		REQUIRE(d->advance(60, why));
	}
	INFO(all(*d));
	CHECK(count(*d, Notice::Event, "flask boils") == 1);
	CHECK(count(*d, Notice::Warning, "flask boiled dry") == 1);
	// a cup nearly full under a condenser that holds water: what drips in spills over
	auto s = lab::Lab::open(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "tube", "at": [0, 0], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 50, "loss": 0.1, "coolant": {"celsius": 15, "conductance": 10}, "contents": {"water": {"g": 20}}},
		{"id": "cup", "at": [3, 0], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "loss": 0.3, "contents": {"water": {"g": 45}}}]})",
			why);
	REQUIRE_MESSAGE(s != nullptr, why);
	s->set_checking(false);
	must(*s, R"({"do": "under", "item": "cup", "of": "tube"})");
	REQUIRE(s->advance(600, why));
	INFO(all(*s));
	CHECK(count(*s, Notice::Warning, "spilled onto the floor") >= 1); // (Stage 265: into a puddle)
}

TEST_CASE("notices: what the signals did, and a notice part that hears warnings rings an alarm (Stage 16)") {
	auto l = open();
	l->set_checking(false);
	for (const char *c : { R"({"do": "heat", "burner": "burner", "vessel": "flask"})", R"({"do": "part", "kind": "timer", "at": [0, 0]})",
				 R"({"do": "set", "part": "timer1", "seconds": 1})", R"({"do": "rig", "from": "timer1", "item": "burner", "control": "valve", "on": 0.5})",
				 R"({"do": "part", "kind": "notice", "at": [1, 0]})", R"({"do": "set", "part": "notice1", "level": "warning"})",
				 R"({"do": "part", "kind": "alarm", "at": [2, 0]})", R"({"do": "wire", "from": "notice1", "to": "alarm1"})" }) {
		must(*l, c);
	}
	std::string why;
	REQUIRE(l->advance(62, why));
	INFO(all(*l));
	CHECK(count(*l, Notice::Detail, "timer1 reached zero") == 1);
	CHECK(count(*l, Notice::Detail, "timer1 set the valve of burner to 50%") == 1);
	CHECK(l->view().ringing.empty()); // details are below a warning
	CHECK_FALSE(l->command(R"({"do": "set", "part": "notice1", "level": "loud"})", why));
	CHECK(why.find("\"loud\" is not one of \"detail\", \"event\", \"warning\", \"danger\"") != std::string::npos);
	CHECK_FALSE(l->command(R"({"do": "set", "part": "notice1", "level": "event", "item": "kettle"})", why));
	// a notice part that hears events about the flask: the malachite, tipped in and heated, breaking down
	must(*l, R"({"do": "set", "part": "notice1", "level": "event", "item": "flask"})");
	must(*l, R"({"do": "tip", "from": "jar", "to": "flask", "species": "malachite", "all": true})");
	must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	for (int i = 0; i < 300 && l->view().ringing.empty(); ++i) {
		REQUIRE(l->advance(60, why, true));
	}
	REQUIRE(l->view().ringing == std::vector<std::string>{ "alarm1" });
	CHECK(count(*l, Notice::Event, "alarm1 rang") == 1); // in the step it rang
	// (Stage 1839: the flask, heated dry for six minutes, is warned of as strained first, and that rings it; the malachite comes after)
	for (int i = 0; i < 300 && count(*l, Notice::Event, "the malachite is breaking down") == 0; ++i) {
		REQUIRE(l->advance(60, why, true));
	}
	CHECK(count(*l, Notice::Event, "the malachite is breaking down") == 1);
}

TEST_CASE("notices: a reaction that makes a solid is news at the milligram a solid's appearing is: under it nothing is said, over it its own warning (Stage 1839)") {
	// blue crystals tipped into a hot dry beaker lose their water, 0.9 mg of them and 5 mg: under a milligram of the pale solid comes of the one
	for (const auto &[mg, told] : { std::pair<double, int>{ 0.9, 0 }, { 5.0, 1 } }) {
		INFO(mg);
		const nlohmann::json bench = { { "format", "chem-bench/2" }, { "grid", { 28, 15 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } },
			{ "items", { { { "id", "jar" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 50 }, { "wall", "glass" }, { "wall_g", 40 }, { "at", { 4, 7 } }, { "contents", { { "copper_sulfate_pentahydrate", { { "g", mg * 1e-3 } } } } } },
							   { { "id", "hot" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 100 }, { "at", { 14, 7 } }, { "celsius", 150 } } } } };
		std::string why;
		auto l = lab::Lab::open(bench.dump(), why);
		REQUIRE_MESSAGE(l != nullptr, why);
		must(*l, R"({"do": "wait", "seconds": 1})");
		must(*l, R"({"do": "tip", "from": "jar", "to": "hot", "species": "copper_sulfate_pentahydrate", "all": true})");
		must(*l, R"({"do": "wait", "seconds": 60})");
		INFO(all(*l));
		const lab::LabView v = l->view();
		for (const lab::ItemView &i : v.items) {
			if (i.id == "hot") {
				double blue_g = 0.0;
				for (const auto &c : i.contents) {
					blue_g += c.species == "copper_sulfate_pentahydrate" ? c.g : 0.0;
				}
				CHECK(blue_g < 0.5e-3 * mg); // (most of it did lose its water, told or not)
				MESSAGE(mg << " mg tipped in: " << i.celsius << " C after a minute\n" << all(*l));
			}
		}
		CHECK(count(*l, Notice::Detail, "hydrate dehydration stopped") <= 2 * told); // (what was not told of is not said to have stopped)
		CHECK(count(*l, Notice::Warning, "the blue crystals are losing water") == told);
	}
}

TEST_CASE("notices: a reaction that gives off a gas that harms is told of from its first trace, however little solid it makes (Stage 1839)") {
	// a gram of magnesium nitride in hot water, slow: ammonia from the first second, when there is none yet of the hydroxide (by the
	// milligram alone it would be told of some ten seconds later; some milligrams of it go slower than any reaction is told of, on main too)
	const nlohmann::json bench = { { "format", "chem-bench/2" }, { "grid", { 28, 15 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } },
		{ "items", { { { "id", "jar" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 50 }, { "wall", "glass" }, { "wall_g", 40 }, { "at", { 4, 7 } }, { "contents", { { "magnesium_nitride", { { "g", 1.0 } } } } } },
						   { { "id", "hot" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 100 }, { "at", { 14, 7 } }, { "celsius", 90 }, { "contents", { { "water", { { "g", 100 } } } } } } } } };
	std::string why;
	auto l = lab::Lab::open(bench.dump(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	must(*l, R"({"do": "wait", "seconds": 1})");
	must(*l, R"({"do": "tip", "from": "jar", "to": "hot", "species": "magnesium_nitride", "all": true})");
	int s = 0;
	for (; s < 60 && count(*l, Notice::Event, "gives off ammonia") == 0; ++s) {
		must(*l, R"({"do": "wait", "seconds": 1})");
	}
	double hydroxide_g = 0.0;
	const lab::LabView v = l->view();
	for (const lab::ItemView &i : v.items) {
		for (const auto &c : i.contents) {
			hydroxide_g += i.id == "hot" && c.species == "magnesium_hydroxide" ? c.g : 0.0;
		}
	}
	MESSAGE("told of after " << s << " s, with " << 1e3 * hydroxide_g << " mg of the hydroxide there\n" << all(*l));
	CHECK(count(*l, Notice::Event, "gives off ammonia") == 1);
	CHECK(s <= 2);
	CHECK(hydroxide_g < 1e-3); // (it was told of for the gas, not for the solid)
}

TEST_CASE("notices: a lab saved and loaded writes the same notices as one that was not (Stage 16)") {
	auto l = open();
	l->set_checking(false);
	for (const char *c : { R"({"do": "heat", "burner": "burner", "vessel": "flask"})", R"({"do": "tip", "from": "jar", "to": "flask", "species": "malachite", "all": true})",
				 R"({"do": "valve", "burner": "burner", "to": 1})" }) {
		must(*l, c);
	}
	std::string why;
	REQUIRE(l->advance(60 * 50 + 7, why)); // mid-reading
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	again->set_checking(false);
	CHECK(again->view().notices == l->view().notices);
	for (int i = 0; i < 30; ++i) {
		REQUIRE(l->advance(60 * 10, why));
		REQUIRE(again->advance(60 * 10, why));
	}
	CHECK(again->view().notices == l->view().notices);
	CHECK(again->digest() == l->digest());
	CHECK(count(*l, Notice::Detail, "malachite decomposition stopped") == 1);
}

TEST_CASE("notices: on the screen: the newest heard by the clock, the panel with a switch for each level, a notice part set out of the drawer (Stage 16)") {
	std::string why;
	auto ui = lab::Ui::open(read("data/benches/demo.json"), why);
	REQUIRE(ui != nullptr);
	ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
	const auto at = [&](const std::string &what, float &x, float &y) { REQUIRE_MESSAGE(reach::locate(*ui, what, x, y), what); };
	const auto click = [&](const std::string &what) {
		float x = 0, y = 0;
		at(what, x, y);
		ui->pointer(x, y, true);
		ui->pointer(x, y, false);
	};
	const auto drag = [&](const std::string &a, const std::string &b) {
		float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		at(a, x0, y0);
		at(b, x1, y1);
		ui->pointer(x0, y0, true);
		ui->pointer(x1, y1, true);
		ui->pointer(x1, y1, false);
	};
	const auto drawn = [&](const std::string &text) { return ui->draw().text.find(text) != std::string::npos; };
	for (const char *c : { R"({"do": "heat", "burner": "burner", "vessel": "flask"})", R"({"do": "tip", "from": "jar", "to": "flask", "species": "malachite", "all": true})",
				 R"({"do": "valve", "burner": "burner", "to": 1})" }) {
		REQUIRE(ui->lab().command(c, why));
	}
	click("speed:600");
	for (int i = 0; i < 600 && count(ui->lab(), Notice::Event, "the malachite is breaking down") == 0; ++i) {
		ui->frame(1.0 / 60.0);
	}
	click("pause");
	const std::vector<Notice> heard = ui->lab().view().notices;
	REQUIRE_FALSE(heard.empty());
	std::string newest; // the newest at a level shown (details are not, at first)
	for (const Notice &n : heard) {
		newest = n.level != Notice::Detail ? n.says : newest;
	}
	CHECK_MESSAGE(drawn(newest.substr(0, 40)), newest); // by the clock
	float x = 0, y = 0;
	CHECK_FALSE(ui->locate("notices:event", x, y));
	click("notices");
	REQUIRE(reach::locate(*ui, "notices:event", x, y));
	CHECK(drawn("event (off)") == false);
	CHECK(drawn("detail (off)")); // details start silenced
	click("notices:event"); // silenced: still kept
	CHECK(drawn("event (off)"));
	CHECK_FALSE(drawn("the malachite is breaking down"));
	CHECK(count(ui->lab(), Notice::Event, "the malachite is breaking down") == 1);
	click("notices:event");
	CHECK(drawn("the malachite is breaking down"));
	click("notices:close");
	CHECK_FALSE(ui->locate("notices:close", x, y));
	// a notice part out of the drawer: its level and its item
	drag("drawer:notice", "square:10,0"); // (Stage 779: right of the Supplies card, 512 px wide)
	click("edit:level:danger");
	click("edit:item:flask");
	click("edit:set");
	const lab::LabView v = ui->lab().view();
	const auto part = std::find_if(v.items.begin(), v.items.end(), [](const lab::ItemView &i) { return i.id == "notice1"; });
	REQUIRE(part != v.items.end());
	CHECK(part->part.notice_level == 3);
	CHECK(part->part.quantity.item == "flask");
}

TEST_CASE("notices: a writer writes its own notice once each time its input turns on, and notice parts hear it like the lab's own (Stage 16)") {
	auto l = open();
	l->set_checking(true);
	for (const char *c : { R"({"do": "part", "kind": "timer", "at": [0, 0]})", R"({"do": "set", "part": "timer1", "seconds": 1})",
				 R"({"do": "part", "kind": "writer", "at": [1, 0]})", R"({"do": "set", "part": "writer1", "level": "warning", "says": "the timer ran out"})",
				 R"({"do": "wire", "from": "timer1", "to": "writer1"})", R"({"do": "part", "kind": "writer", "at": [2, 0]})",
				 R"({"do": "part", "kind": "notice", "at": [3, 0]})", R"({"do": "set", "part": "notice1", "level": "warning", "item": "writer1"})",
				 R"({"do": "part", "kind": "alarm", "at": [4, 0]})", R"({"do": "wire", "from": "notice1", "to": "alarm1"})" }) {
		must(*l, c);
	}
	std::string why;
	// the timer at zero on step 60; the writer reads it a step later, writes; the notice part hears it the step after; the alarm the step after that
	REQUIRE(l->advance(600, why, true));
	INFO(all(*l));
	CHECK(l->view().step == 63);
	CHECK(l->view().ringing == std::vector<std::string>{ "alarm1" });
	const auto written = [&] {
		std::vector<Notice> out;
		for (const Notice &n : l->view().notices) {
			if (lab::notice_kind(n.says) == "the timer ran out") { // (Stage 1029: told again, folded, with how often)
				out.push_back(n);
			}
		}
		return out;
	};
	REQUIRE(written().size() == 1);
	CHECK(written()[0].level == Notice::Warning);
	CHECK(written()[0].item == "writer1"); // about itself: what notice parts can listen for
	CHECK(written()[0].step == 61);
	REQUIRE(l->advance(600, why));
	CHECK(written().size() == 1); // on while the timer stays at zero: written once
	CHECK(count(*l, Notice::Event, "writer2 was signalled") == 0); // with no input, never
	// reset: off, then on again a second later, written again
	must(*l, R"({"do": "reset", "timer": "timer1"})");
	REQUIRE(l->advance(120, why));
	REQUIRE(written().size() == 1); // (Stage 1029) the second folds into the first: one line, the latest, twice
	CHECK(written()[0].says == "the timer ran out (2 times)");
	CHECK(written()[0].step > 61);
	// about an item, and in its own words by default
	must(*l, R"({"do": "set", "part": "writer2", "level": "event", "item": "flask"})");
	must(*l, R"({"do": "wire", "from": "timer1", "to": "writer2"})");
	REQUIRE(l->advance(2, why));
	CHECK(count(*l, Notice::Event, "writer2 was signalled") == 1);
	CHECK(l->view().notices.back().item == "flask");
	// it sends no signal; its words have a length; its level is one of four
	CHECK_FALSE(l->command(R"({"do": "wire", "from": "writer1", "to": "alarm1"})", why));
	CHECK(why.find("a writer sends no signal") != std::string::npos);
	CHECK_FALSE(l->command(R"({"do": "rig", "from": "writer1", "item": "burner", "control": "valve", "on": 1})", why));
	CHECK(why.find("a writer sends no signal") != std::string::npos);
	CHECK_FALSE(l->command(nlohmann::json{ { "do", "set" }, { "part", "writer1" }, { "level", "event" }, { "says", std::string(lab::MAX_SAYS + 1, 'x') } }.dump(), why));
	CHECK_FALSE(l->command(R"({"do": "set", "part": "writer1", "level": "shout"})", why));
	CHECK_FALSE(l->command(R"({"do": "set", "part": "writer1", "level": "event", "item": "kettle"})", why));
	// saved and loaded, it is the same writer
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	const lab::LabView before = l->view(), after = again->view();
	REQUIRE(after.items.size() == before.items.size());
	for (size_t i = 0; i < before.items.size(); ++i) {
		CHECK(after.items[i].part == before.items[i].part);
	}
	CHECK(again->digest() == l->digest());
}

TEST_CASE("notices: a writer and a notice part on the screen: parts like the others, the writer's words typed (Stage 16)") {
	std::string why;
	auto ui = lab::Ui::open(read("data/benches/demo.json"), why);
	REQUIRE(ui != nullptr);
	ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
	const auto at = [&](const std::string &what, float &x, float &y) { REQUIRE_MESSAGE(reach::locate(*ui, what, x, y), what); };
	const auto click = [&](const std::string &what) {
		float x = 0, y = 0;
		at(what, x, y);
		ui->pointer(x, y, true);
		ui->pointer(x, y, false);
	};
	const auto drag = [&](const std::string &a, const std::string &b) {
		float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		at(a, x0, y0);
		at(b, x1, y1);
		ui->pointer(x0, y0, true);
		ui->pointer(x1, y1, true);
		ui->pointer(x1, y1, false);
	};
	const auto part = [&](const std::string &id) {
		const lab::LabView v = ui->lab().view();
		const auto i = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
		REQUIRE(i != v.items.end());
		return i->part;
	};
	drag("drawer:writer", "square:10,0"); // (Stage 779: right of the Supplies card, 512 px wide)
	click("edit:level:warning");
	click("edit:says");
	for (const char32_t ch : std::u32string(U"low water ✓!")) {
		ui->key(lab::Ui::KeyText, static_cast<uint32_t>(ch));
	}
	ui->key(lab::Ui::KeyBackspace);
	ui->key(lab::Ui::KeyBackspace); // the tick: three bytes, one character
	click("edit:set");
	CHECK(part("writer1").says == "low water ");
	CHECK(part("writer1").notice_level == 2);
	float x = 0, y = 0;
	CHECK_FALSE(ui->locate("port:writer1", x, y)); // it sends nothing
	// a notice part that hears the writer, out of the drawer: a part, with a port
	drag("drawer:notice", "square:12,0"); // (Stage 779: right of the Supplies card, 512 px wide)
	click("edit:item:writer1");
	click("edit:set");
	CHECK(part("notice1").quantity.item == "writer1");
	REQUIRE(reach::locate(*ui, "port:notice1", x, y));
	// a timer wired into the writer from its port
	drag("drawer:timer", "square:14,0"); // (Stage 779: right of the Supplies card, 512 px wide)
	click("edit:set");
	drag("port:timer1", "item:writer1");
	CHECK(ui->lab().view().wires == std::vector<lab::Wire>{ { "timer1", "writer1" } });
	// selected, it is edited again
	click("item:writer1");
	click("part:edit");
	CHECK(reach::locate(*ui, "edit:says", x, y));
	CHECK(ui->draw().text.find("low water") != std::string::npos);
}

TEST_CASE("notices: a writer writes when its input turns on, or off, or on either change (Stage 28)") {
	auto l = open();
	l->set_checking(true);
	for (const char *c : { R"({"do": "part", "kind": "timer", "at": [0, 0]})", R"({"do": "set", "part": "timer1", "seconds": 1})",
				 R"({"do": "part", "kind": "writer", "at": [1, 0]})", R"({"do": "set", "part": "writer1", "level": "event", "says": "off now", "writes": "off"})",
				 R"({"do": "part", "kind": "writer", "at": [2, 0]})", R"({"do": "set", "part": "writer2", "level": "event", "says": "changed", "writes": "change"})",
				 R"({"do": "wire", "from": "timer1", "to": "writer1"})", R"({"do": "wire", "from": "timer1", "to": "writer2"})" }) {
		must(*l, c);
	}
	std::string why;
	REQUIRE(l->advance(120, why)); // the timer on at a second
	CHECK(count(*l, Notice::Event, "off now") == 0);
	CHECK(count(*l, Notice::Event, "changed") == 1);
	must(*l, R"({"do": "reset", "timer": "timer1"})"); // off
	REQUIRE(l->advance(3, why));
	CHECK(count(*l, Notice::Event, "off now") == 1);
	CHECK(count(*l, Notice::Event, "changed") == 1); // (Stage 1029) written twice, folded into one line
	CHECK(count(*l, Notice::Event, "changed (2 times)") == 1);
	CHECK_FALSE(l->command(R"({"do": "set", "part": "writer1", "level": "event", "writes": "sometimes"})", why));
	CHECK(why.find("\"off\"") != std::string::npos);
	// saved and loaded, it writes as it did
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	const lab::LabView v = again->view();
	const auto w = std::find_if(v.items.begin(), v.items.end(), [](const lab::ItemView &i) { return i.id == "writer1"; });
	REQUIRE(w != v.items.end());
	CHECK(w->part.writes == 1);
}

TEST_CASE("notices: a notice part hears only notices whose words contain its text, whatever their case, and signals for its seconds after one, another restarting them (Stage 28)") {
	auto l = open();
	l->set_checking(true);
	for (const char *c : { R"({"do": "part", "kind": "timer", "at": [0, 0]})", R"({"do": "set", "part": "timer1", "seconds": 1})",
				 R"({"do": "part", "kind": "writer", "at": [1, 0]})", R"({"do": "set", "part": "writer1", "level": "event", "says": "The Kettle sings", "writes": "change"})",
				 R"({"do": "part", "kind": "writer", "at": [2, 0]})", R"({"do": "set", "part": "writer2", "level": "event", "says": "something else"})",
				 R"({"do": "wire", "from": "timer1", "to": "writer1"})", R"({"do": "wire", "from": "timer1", "to": "writer2"})",
				 R"({"do": "part", "kind": "notice", "at": [3, 0]})", R"({"do": "set", "part": "notice1", "level": "event", "contains": "kettle sings", "seconds": 2})" }) {
		must(*l, c);
	}
	const auto on = [&] {
		const lab::LabView v = l->view();
		return std::find_if(v.items.begin(), v.items.end(), [](const lab::ItemView &i) { return i.id == "notice1"; })->part.out;
	};
	std::string why;
	REQUIRE(l->advance(62, why)); // the timer at zero on step 60, the writers write on 61, heard on 62
	CHECK(on());
	REQUIRE(l->advance(60, why));
	CHECK(on()); // a second later, still: its two seconds
	REQUIRE(l->advance(62, why));
	CHECK_FALSE(on()); // past them
	// another notice that contains it restarts them; one that does not, nothing
	must(*l, R"({"do": "reset", "timer": "timer1"})");
	REQUIRE(l->advance(3, why));
	CHECK(on()); // writer1 wrote again on the change, off; writer2, writing on turning on, did not
	REQUIRE(l->advance(122, why)); // the timer at zero again a second after the reset: writer1 on the change, heard, restarting them
	CHECK(on());
	REQUIRE(l->advance(60, why)); // two seconds after that second notice
	CHECK_FALSE(on());
	CHECK_FALSE(l->command(R"({"do": "set", "part": "notice1", "level": "event", "seconds": 0})", why));
	CHECK_FALSE(l->command(nlohmann::json{ { "do", "set" }, { "part", "notice1" }, { "level", "event" }, { "contains", std::string(lab::MAX_CONTAINS + 1, 'x') } }.dump(), why));
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
}

TEST_CASE("notices: on the screen, a notice part's text and seconds typed, and a writer set to write on its input turning off (Stage 28)") {
	std::string why;
	auto ui = lab::Ui::open(read("data/benches/demo.json"), why);
	REQUIRE(ui != nullptr);
	ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
	const auto at = [&](const std::string &what, float &x, float &y) { REQUIRE_MESSAGE(reach::locate(*ui, what, x, y), what); };
	const auto click = [&](const std::string &what) {
		float x = 0, y = 0;
		at(what, x, y);
		ui->pointer(x, y, true);
		ui->pointer(x, y, false);
	};
	const auto drag = [&](const std::string &a, const std::string &b) {
		float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		at(a, x0, y0);
		at(b, x1, y1);
		ui->pointer(x0, y0, true);
		ui->pointer(x1, y1, true);
		ui->pointer(x1, y1, false);
	};
	const auto part = [&](const std::string &id) {
		const lab::LabView v = ui->lab().view();
		const auto i = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
		REQUIRE(i != v.items.end());
		return i->part;
	};
	const auto typed = [&](const std::string &text) {
		for (const char ch : text) {
			ui->key(lab::Ui::KeyText, static_cast<uint32_t>(static_cast<unsigned char>(ch)));
		}
	};
	drag("drawer:notice", "square:10,0"); // (Stage 779: right of the Supplies card, 512 px wide)
	click("edit:level:event");
	click("edit:contains");
	typed("boils");
	click("edit:seconds");
	typed("2.5");
	click("edit:set");
	CHECK(part("notice1").contains == "boils");
	CHECK(part("notice1").hold == 150 * lab::STEP_TICKS);
	drag("drawer:writer", "square:12,0"); // (Stage 779: right of the Supplies card, 512 px wide)
	click("edit:writes:off");
	click("edit:set");
	CHECK(part("writer1").writes == 1);
}

TEST_CASE("notices: a reaction that goes on is not said to stop where a command's end cuts a step short (Stage 514)") {
	std::string why;
	// one large blue crystal dissolving slowly, the steps long past a quarter of a second (a reading of the detectors):
	// a command's end just short of a reading, then one ten ticks on, a reading of those ten ticks alone
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000},
		"items": [{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [12, 7],
			"contents": {"water": {"g": 100}, "copper_sulfate_pentahydrate": {"g": 5, "particles": 1}}}]})", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	constexpr int64_t READING = 15'000'000; // a quarter of a second, in ticks
	REQUIRE_MESSAGE(l->run(2400 * READING, why), why);
	REQUIRE(count(*l, Notice::Event, "blue copper sulfate crystals are growing (or dissolving)") == 1);
	for (int k = 0; k < 4; ++k) {
		const int64_t from = l->step();
		REQUIRE_MESSAGE(l->run(400 * READING - 5 - l->ticks() % READING, why), why);
		REQUIRE(l->step() - from < 100); // (a hundred seconds: steps longer than a reading, or this tests nothing)
		REQUIRE_MESSAGE(l->run(10, why), why);
	}
	INFO(all(*l));
	CHECK(count(*l, Notice::Detail, "pentahydrate crystallization stopped") == 0);
	CHECK(count(*l, Notice::Event, "blue copper sulfate crystals are growing (or dissolving)") == 1);
}

TEST_CASE("notices: a bath heated to its brim runs over as one spill, told once, not a drop at a time (Stage 633)") {
	// a beaker filled near its brim, heated: what it expands by comes over a drop at a time, each run off its wall before
	// the next; it is one spill as long as it keeps coming (Stage 633: dumas's bath said so 480 times, and the floor 420)
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "bath", "at": [0, 0], "kind": "vessel", "glassware": "beaker", "volume_ml": 1000, "wall": "glass", "wall_g": 350, "contents": {"water": {"g": 1145}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})",
			why);
	REQUIRE_MESSAGE(l != nullptr, why);
	l->set_checking(false);
	for (const char *c : { R"({"do": "heat", "burner": "burner", "vessel": "bath"})", R"({"do": "valve", "burner": "burner", "to": 1})" }) {
		must(*l, c);
	}
	REQUIRE_MESSAGE(l->run(static_cast<int64_t>(1200 * lab::TICKS_PER_SECOND), why), why); // (twenty minutes, by the guide's steps)
	INFO(all(*l));
	double water = 0.0;
	for (const lab::ItemView &v : l->view().items) {
		for (const lab::SubstanceView &s : v.id == "bath" ? v.contents : std::vector<lab::SubstanceView>{}) {
			water += s.species == "water" && !s.wall ? s.g : 0.0;
		}
	}
	REQUIRE(water < 1140.0); // it ran over, more than a drop
	CHECK(count(*l, Notice::Warning, "bath ran over its brim") == 1);
	CHECK(count(*l, Notice::Warning, "spilled onto the floor") == 0); // (told as it ran over)
}

TEST_CASE("notices: one told again of one item at one level in the same words, its figures aside, folds into one line, the latest, with how often; others stay their own, and a notice part hears each (Stage 1029)") {
	// the words' kind: each figure one '#', the count left off
	CHECK(lab::notice_kind("the beaker bumped at 812.3 s: 7.0 K over its boiling point") == "the beaker bumped at # s: # K over its boiling point");
	CHECK(lab::notice_kind("the beaker bumped at 9 s: 6.5 K over its boiling point (12 times)") == lab::notice_kind("the beaker bumped at 812.3 s: 7.0 K over its boiling point"));
	CHECK(lab::notice_kind("the flask bumped at 9 s") != lab::notice_kind("the beaker bumped at 9 s"));
	CHECK(lab::notice_times("the beaker bumped at 9 s") == 1);
	CHECK(lab::notice_times("the beaker bumped at 9 s (12 times)") == 12);
	CHECK(lab::notice_times("it holds (12 mL)") == 1);
	CHECK(lab::notice_kind("it holds (12 times") == "it holds (# times");
	// a writer signalled a hundred times (its timer reset): one line, a hundred times, and the notice part hears the last
	auto l = open();
	l->set_checking(true);
	for (const char *c : { R"({"do": "part", "kind": "timer", "at": [0, 0]})", R"({"do": "set", "part": "timer1", "seconds": 1})",
				 R"({"do": "part", "kind": "writer", "at": [1, 0]})", R"({"do": "set", "part": "writer1", "level": "warning", "says": "the timer ran out"})",
				 R"({"do": "wire", "from": "timer1", "to": "writer1"})", R"({"do": "part", "kind": "writer", "at": [2, 0]})",
				 R"({"do": "set", "part": "writer2", "level": "warning", "says": "the timer ran out"})",
				 R"({"do": "part", "kind": "notice", "at": [3, 0]})", R"({"do": "set", "part": "notice1", "level": "warning", "item": "writer1"})",
				 R"({"do": "part", "kind": "alarm", "at": [4, 0]})", R"({"do": "wire", "from": "notice1", "to": "alarm1"})" }) {
		must(*l, c);
	}
	std::string why;
	REQUIRE(l->advance(120, why));
	must(*l, R"({"do": "wire", "from": "timer1", "to": "writer2"})"); // (the same words of another item: its own line)
	for (int k = 1; k < 100; ++k) {
		must(*l, R"({"do": "reset", "timer": "timer1"})");
		REQUIRE(l->advance(120, why));
	}
	INFO(all(*l));
	CHECK(count(*l, Notice::Warning, "the timer ran out") == 2);
	const auto of = [](const lab::Lab &lab, const char *item) {
		for (const Notice &n : lab.view().notices) {
			if (n.item == item && n.level == Notice::Warning) {
				return n.says;
			}
		}
		return std::string();
	};
	CHECK(of(*l, "writer1") == "the timer ran out (100 times)");
	CHECK(count(*l, Notice::Event, "alarm1 rang (100 times)") == 1); // (the lab's own notices fold the same way)
	CHECK(count(*l, Notice::Warning, "the timer ran out (99 times)") == 1); // writer2's, from its first
	must(*l, R"({"do": "reset", "timer": "timer1"})");
	REQUIRE(l->advance(63, why));
	CHECK(l->view().ringing == std::vector<std::string>{ "alarm1" }); // (heard: the folded notice comes last, as new)
	// saved and loaded, the count goes on from where it was
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	must(*again, R"({"do": "reset", "timer": "timer1"})");
	REQUIRE(again->advance(120, why));
	CHECK(of(*again, "writer1") == "the timer ran out (102 times)");
}
