// Goals (GAME_SPEC §13.5): the outbox's six slots, and what should be handed in
// to them; met live, noticed, read by monitors and conditions, saved, not digested.
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"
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

// two cups of water and a burner; with `goals`, a game goal of warm water in slot 1
std::string warm_bench(bool goals) {
	nlohmann::json b = nlohmann::json::parse(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "cup", "at": [0, 0], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "loss": 0.3, "contents": {"water": {"g": 20}}},
		{"id": "cold", "at": [3, 0], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "loss": 0.3, "contents": {"water": {"g": 20}}},
		{"id": "burner", "at": [6, 0], "kind": "burner", "celsius": 1927, "conductance": 0.25}]})");
	if (goals) {
		b["goals"] = nlohmann::json::parse(R"([{"id": "warm", "name": "warm water", "slot": 1, "terms": [
			{"quantity": {"what": "water", "measure": "g"}, "compare": "at_least", "value": 10},
			{"quantity": {"what": "celsius"}, "compare": "above", "value": 40}]}])");
	}
	return b.dump();
}

std::unique_ptr<lab::Lab> open_text(const std::string &text) {
	std::string why;
	auto made = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(made != nullptr, why);
	return made;
}

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

std::string refused(lab::Lab &l, const std::string &command) {
	std::string why;
	const std::string before = l.digest();
	CHECK_FALSE_MESSAGE(l.command(command, why), command);
	CHECK(l.digest() == before);
	return why;
}

int count(const lab::Lab &l, Notice::Level level, const std::string &says) {
	int n = 0;
	for (const Notice &x : l.view().notices) {
		n += x.level == level && x.says == says ? 1 : 0;
	}
	return n;
}

const lab::ItemView &item(const lab::LabView &v, const std::string &id) {
	const auto i = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(i != v.items.end());
	return *i;
}

bool holding(const lab::Cond &c, const lab::LabView &v) {
	return lab::holds(c, lab::CondContext{ v, 1.0, false, "", nullptr });
}

const lab::Goal *goal(const lab::LabView &v, int slot) {
	for (const lab::Goal &g : v.goals) {
		if (g.slot == slot) {
			return &g;
		}
	}
	return nullptr;
}

} // namespace

TEST_CASE("goals: the bench's goal is met live while what is handed in meets every term; becoming met and no longer met are notices (Stage 17)") {
	auto l = open_text(warm_bench(true));
	REQUIRE(l->view().goals.size() == 1);
	CHECK(l->view().goals[0].game);
	CHECK_FALSE(l->view().goals[0].met);
	must(*l, R"({"do": "heat", "burner": "burner", "vessel": "cup"})");
	must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	must(*l, R"({"do": "wait_until", "item": "cup", "above_c": 60, "timeout": 600})");
	CHECK_FALSE(l->view().goals[0].met); // nothing handed in
	// with no slot, the first free one without a goal
	must(*l, R"({"do": "submit", "item": "cold"})");
	CHECK(item(l->view(), "cold").slot == 2);
	CHECK_FALSE(l->view().goals[0].met);
	must(*l, R"({"do": "submit", "item": "cup", "slot": 1})");
	CHECK(item(l->view(), "cup").slot == 1);
	CHECK(l->view().goals[0].met);
	CHECK(count(*l, Notice::Event, "goal met: warm water") == 1); // at once
	CHECK(l->view().notices.back().item == "warm");
	lab::Cond c;
	c.goal = "warm";
	CHECK(holding(c, l->view()));
	lab::Cond all;
	all.goals_met = true;
	CHECK(holding(all, l->view()));
	// what is handed in still changes: it cools below the term
	std::string why;
	REQUIRE(l->advance(60 * 600, why));
	CHECK(item(l->view(), "cup").celsius < 40.0);
	CHECK_FALSE(l->view().goals[0].met);
	CHECK(count(*l, Notice::Warning, "goal no longer met: warm water") == 1);
	CHECK_FALSE(holding(c, l->view()));
	CHECK_FALSE(holding(all, l->view()));
}

TEST_CASE("goals: the player's goals are made, changed and taken off; the game's are locked; refusals with the reason (Stage 17)") {
	auto l = open_text(read("data/benches/lab.json"));
	const lab::LabView v = l->view();
	REQUIRE(v.goals.size() == 3);
	CHECK(goal(v, 1)->id == "co2");
	CHECK(goal(v, 2)->id == "water");
	CHECK(goal(v, 3)->id == "crystals");
	const std::string term = R"([{"quantity": {"what": "water", "measure": "g"}, "compare": "at_least", "value": 1}])";
	CHECK(refused(*l, R"({"do": "goal", "slot": 1, "name": "mine", "terms": )" + term + "}").find("game's goal") != std::string::npos);
	CHECK(refused(*l, R"({"do": "ungoal", "slot": 2})").find("cannot be changed") != std::string::npos);
	must(*l, R"({"do": "goal", "slot": 4, "name": "some water", "terms": )" + term + "}");
	REQUIRE(goal(l->view(), 4) != nullptr);
	CHECK(goal(l->view(), 4)->id == "goal1");
	CHECK_FALSE(goal(l->view(), 4)->game);
	must(*l, R"({"do": "goal", "slot": 4, "name": "more water", "terms": )" + term + "}");
	CHECK(goal(l->view(), 4)->id == "goal1"); // changed, the same goal
	CHECK(goal(l->view(), 4)->name == "more water");
	must(*l, R"({"do": "ungoal", "slot": 4})");
	CHECK(goal(l->view(), 4) == nullptr);
	must(*l, R"({"do": "goal", "slot": 5, "name": "again", "terms": )" + term + "}");
	CHECK(goal(l->view(), 5)->id == "goal2"); // never used again
	CHECK(refused(*l, R"({"do": "ungoal", "slot": 6})").find("no goal") != std::string::npos);
	CHECK(refused(*l, R"({"do": "goal", "slot": 7, "name": "x", "terms": )" + term + "}").find("1 to 6") != std::string::npos);
	CHECK(refused(*l, R"({"do": "goal", "slot": 6, "terms": )" + term + "}").find("name: required") != std::string::npos);
	CHECK(refused(*l, R"({"do": "goal", "slot": 6, "name": "x", "terms": []})").find("\"terms\"") != std::string::npos);
	CHECK_FALSE(refused(*l, R"({"do": "goal", "slot": 6, "name": "x", "terms": [{"quantity": {"what": "water"}, "compare": "reaches", "value": 1}]})").empty());
	CHECK(refused(*l, R"({"do": "goal", "slot": 6, "name": "x", "terms": [{"quantity": {"what": "kettle"}, "compare": "above", "value": 1}]})").find("kettle") != std::string::npos);
	CHECK_FALSE(refused(*l, R"({"do": "goal", "slot": 6, "name": "x", "terms": [{"quantity": {"what": "met"}, "compare": "above", "value": 0}]})").empty());
	CHECK_FALSE(refused(*l, R"({"do": "goal", "slot": 6, "name": "x", "terms": [{"quantity": {"what": "water", "measure": "furlongs"}, "compare": "above", "value": 0}]})").empty());
	CHECK(refused(*l, R"({"do": "goal", "slot": 6, "name": "x", "terms": [{"quantity": {"what": "water"}, "compare": "between", "value": 1}]})").find("\"values\"") != std::string::npos);
	// a bench whose goal is not one
	std::string why;
	nlohmann::json bad = nlohmann::json::parse(warm_bench(true));
	bad["goals"][0]["slot"] = 0;
	CHECK(lab::Lab::open(bad.dump(), why) == nullptr);
	CHECK(why.find("goals[0].slot: 0 is outside 1 to 6") != std::string::npos);
}

TEST_CASE("goals: handing in to a slot: one item to a slot; with no slot, the free ones without a goal first; a full outbox refuses (Stage 17)") {
	nlohmann::json b = nlohmann::json::parse(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": []})");
	for (int k = 0; k < 7; ++k) {
		b["items"].push_back({ { "id", "cup" + std::to_string(k) }, { "at", { 2 * k, 0 } }, { "kind", "vessel" }, { "volume_ml", 50 }, { "wall", "glass" }, { "wall_g", 20 }, { "loss", 0.3 } });
	}
	b["goals"] = nlohmann::json::parse(R"([{"id": "a", "name": "a", "slot": 2, "terms": [{"quantity": {"what": "water"}, "compare": "above", "value": 1}]},
		{"id": "b", "name": "b", "slot": 5, "terms": [{"quantity": {"what": "water"}, "compare": "above", "value": 1}]}])");
	auto l = open_text(b.dump());
	must(*l, R"({"do": "submit", "item": "cup0", "slot": 5})");
	CHECK(refused(*l, R"({"do": "submit", "item": "cup1", "slot": 5})").find("slot 5 holds \"cup0\"") != std::string::npos);
	for (const int expected : { 1, 3, 4, 6, 2 }) { // without a goal first, then the rest
		const std::string cup = "cup" + std::to_string(expected == 1 ? 1 : expected == 3 ? 2 : expected == 4 ? 3 : expected == 6 ? 4 : 5);
		must(*l, R"({"do": "submit", "item": ")" + cup + "\"}");
		CHECK(item(l->view(), cup).slot == expected);
	}
	CHECK(refused(*l, R"({"do": "submit", "item": "cup6"})").find("outbox is full") != std::string::npos);
	CHECK(refused(*l, R"({"do": "submit", "item": "cup6", "slot": 0})").find("1 to 6") != std::string::npos);
}

TEST_CASE("goals: a monitor reads a goal's met, a notice part hears one goal; saved and loaded the same, and not in the digest (Stage 17)") {
	auto l = open_text(warm_bench(true));
	for (const char *c : { R"({"do": "part", "kind": "monitor", "at": [10, 0]})", R"({"do": "set", "part": "monitor1", "item": "warm", "what": "met", "compare": "at_least", "value": 1})",
				 R"({"do": "part", "kind": "alarm", "at": [11, 0]})", R"({"do": "wire", "from": "monitor1", "to": "alarm1"})", R"({"do": "part", "kind": "notice", "at": [12, 0]})",
				 R"({"do": "set", "part": "notice1", "level": "event", "item": "warm"})", R"({"do": "part", "kind": "alarm", "at": [13, 0]})",
				 R"({"do": "wire", "from": "notice1", "to": "alarm2"})", R"({"do": "heat", "burner": "burner", "vessel": "cup"})", R"({"do": "valve", "burner": "burner", "to": 1})",
				 R"({"do": "wait_until", "item": "cup", "above_c": 60, "timeout": 600})" }) {
		must(*l, c);
	}
	CHECK(refused(*l, R"({"do": "set", "part": "monitor1", "item": "nothing", "what": "met", "compare": "at_least", "value": 1})").find("no goal") != std::string::npos);
	CHECK(l->view().ringing.empty());
	must(*l, R"({"do": "submit", "item": "cup", "slot": 1})");
	std::string why;
	REQUIRE(l->advance(10, why));
	std::vector<std::string> ringing = l->view().ringing;
	std::sort(ringing.begin(), ringing.end());
	CHECK(ringing == std::vector<std::string>{ "alarm1", "alarm2" });
	// saved and loaded: the same goals, slots and notices, and digests on
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->view().goals == l->view().goals);
	CHECK(item(again->view(), "cup").slot == 1);
	REQUIRE(l->advance(60 * 400, why));
	REQUIRE(again->advance(60 * 400, why));
	CHECK(again->digest() == l->digest());
	CHECK(again->view().notices == l->view().notices);
	CHECK(again->view().goals == l->view().goals);
	// goals are not state: the same play on the same bench without them digests the same
	auto with = open_text(warm_bench(true)), without = open_text(warm_bench(false));
	for (const char *c : { R"({"do": "heat", "burner": "burner", "vessel": "cup"})", R"({"do": "valve", "burner": "burner", "to": 1})", R"({"do": "wait", "seconds": 30})",
				 R"({"do": "submit", "item": "cup", "slot": 1})", R"({"do": "submit", "item": "cold"})", R"({"do": "wait", "seconds": 30})" }) {
		must(*with, c);
		must(*without, c);
		CHECK(with->digest() == without->digest());
	}
}

TEST_CASE("goals: on the screen: a slot for each, a drop onto a slot, the player's goal made, changed and taken off in the editor (Stage 17)") {
	std::string why;
	auto ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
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
		if (a.rfind("item:", 0) == 0) { // carried: a click to pick it up, a click to put it down (Stage 27)
			ui->pointer(x0, y0, true);
			ui->pointer(x0, y0, false);
			at(b, x1, y1);
			ui->pointer(x1, y1, true);
			ui->pointer(x1, y1, false);
			return;
		}
		at(b, x1, y1);
		ui->pointer(x0, y0, true);
		ui->pointer(x1, y1, true);
		ui->pointer(x1, y1, false);
	};
	const auto type = [&](const std::u32string &text) {
		for (const char32_t ch : text) {
			ui->key(lab::Ui::KeyText, static_cast<uint32_t>(ch));
		}
	};
	const auto drawn = [&](const std::string &text) { return ui->draw().text.find(text) != std::string::npos; };
	CHECK(drawn("carbon dioxide")); // the game goal's name, in its slot
	CHECK(drawn("open"));
	CHECK_FALSE(drawn("not met"));
	float x = 0, y = 0;
	CHECK_FALSE(ui->locate("goal:1", x, y)); // the game's: locked
	// a goal of the player's, in slot 4: two terms
	click("goal:4");
	click("edit:name");
	type(U"salty");
	click("edit:term:0:what");
	click("edit:pick:copper_sulfate_aq");
	click("edit:term:0:measure"); // g, then purity
	click("edit:term:0:compare"); // at least, then at most
	click("edit:term:0:value");
	type(U"50");
	click("edit:term:add");
	click("edit:term:1:value");
	type(U"3");
	click("edit:set");
	const lab::LabView made = ui->lab().view();
	const lab::Goal *g = goal(made, 4);
	REQUIRE(g != nullptr);
	CHECK(g->name == "salty");
	REQUIRE(g->terms.size() == 2);
	CHECK(g->terms[0].quantity == lab::Quantity{ "", "copper_sulfate_aq", "purity" });
	CHECK(g->terms[0].comparison == lab::Comparison{ lab::Comparison::AtMost, 50.0, 0.0 });
	CHECK(g->terms[1].quantity == lab::Quantity{ "", "water", "g" });
	CHECK(g->terms[1].comparison.a == 3.0);
	CHECK(drawn("salty"));
	// changed: a term taken off
	click("goal:4");
	click("edit:term:1:remove");
	click("edit:set");
	CHECK(goal(ui->lab().view(), 4)->terms.size() == 1);
	// taken off
	click("goal:4");
	click("edit:remove");
	CHECK(goal(ui->lab().view(), 4) == nullptr);
	// a drop onto a slot hands in there; onto the outbox, the first free slot without a goal
	// (Stage 61: taken out of Supplies on the screen, a copy of each dropped on its square, so the screen sees it)
	drag("item:beaker", "square:2,2");
	drag("item:waste", "square:8,2");
	REQUIRE(item(ui->lab().view(), "beaker").place == "bench");
	REQUIRE(item(ui->lab().view(), "waste").place == "bench");
	drag("item:beaker", "slot:5");
	CHECK(item(ui->lab().view(), "beaker").slot == 5);
	drag("item:waste", "outbox");
	CHECK(item(ui->lab().view(), "waste").slot == 4);
	// what falls short of a goal is shown so: the jar is not pure water
	drag("item:jar", "square:14,2"); // (Stage 61: a copy out of Supplies, as above)
	REQUIRE(item(ui->lab().view(), "jar").place == "bench");
	drag("item:jar", "slot:2");
	CHECK(item(ui->lab().view(), "jar").slot == 2);
	CHECK(drawn("not met"));
	CHECK(ui->draw().text.find(std::string("\0met\0", 5)) == std::string::npos); // nothing met yet
	// a notice part hears one goal, by its id
	click("tab:parts"); // (Stage 241: the parts, the cabinet's, in their tab)
	drag("drawer:notice", "square:10,0"); // (Stage 779: right of the Supplies card, 512 px wide)
	click("edit:level:event");
	click("edit:item:crystals");
	click("edit:set");
	CHECK(item(ui->lab().view(), "notice1").part.quantity.item == "crystals");
}

// (Stage 1169) the warm bench with a game goal judged on the bench's own cup where it stands, held for a minute
std::string held_bench() {
	nlohmann::json b = nlohmann::json::parse(warm_bench(false));
	b["goals"] = nlohmann::json::parse(R"([{"id": "kept", "name": "the cup kept warm", "slot": 1, "item": "cup", "for_s": 60, "terms": [
		{"quantity": {"what": "celsius"}, "compare": "above", "value": 40}]}])");
	return b.dump();
}

TEST_CASE("goals: a goal on a bench vessel is judged where it stands, met once its terms have held for its time on the lab's clock; its slot takes no hand-in (Stage 1169)") {
	auto l = open_text(held_bench());
	REQUIRE(l->view().goals.size() == 1);
	CHECK(l->view().goals[0].item == "cup");
	CHECK(refused(*l, R"({"do": "submit", "item": "cold", "slot": 1})").find("judged on the bench") != std::string::npos);
	must(*l, R"({"do": "submit", "item": "cold"})"); // with no slot: never the bench vessel's goal's slot
	CHECK(item(l->view(), "cold").slot == 2);
	must(*l, R"({"do": "heat", "burner": "burner", "vessel": "cup"})");
	must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	must(*l, R"({"do": "wait_until", "item": "cup", "above_c": 45, "timeout": 600})");
	CHECK_FALSE(l->view().goals[0].met); // held, not yet for a minute
	CHECK(l->view().goals[0].since >= 0);
	must(*l, R"({"do": "wait", "seconds": 30})");
	CHECK_FALSE(l->view().goals[0].met);
	// saved and loaded mid-hold: the same since, and the same moment it is met
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->view().goals == l->view().goals);
	must(*l, R"({"do": "wait", "seconds": 35})");
	must(*again, R"({"do": "wait", "seconds": 35})");
	CHECK(l->view().goals[0].met);
	CHECK(again->view().goals == l->view().goals);
	CHECK(count(*l, Notice::Event, "goal met: the cup kept warm") == 1);
	// a break starts its time again
	must(*l, R"({"do": "valve", "burner": "burner", "to": 0})");
	REQUIRE(l->advance(60 * 600, why));
	CHECK(item(l->view(), "cup").celsius < 40.0);
	CHECK_FALSE(l->view().goals[0].met);
	CHECK(l->view().goals[0].since == -1);
}

TEST_CASE("goals: a bench's goal naming no vessel of it, or a time that is not one, is refused (Stage 1169)") {
	for (const char *bad : { R"({"item": "nothing"})", R"({"item": "burner"})", R"({"item": 3})", R"({"for_s": -1})", R"({"for_s": "a minute"})" }) {
		nlohmann::json b = nlohmann::json::parse(held_bench());
		b["goals"][0].erase("item");
		b["goals"][0].erase("for_s");
		b["goals"][0].update(nlohmann::json::parse(bad));
		std::string why;
		CHECK_MESSAGE(lab::Lab::open(b.dump(), why) == nullptr, bad);
		// a value of the wrong form the schema refuses first, by its key's name; one of the right form, the bench's goal
		CHECK_MESSAGE((why.find("the bench's goal \"kept\"") != std::string::npos || why.find("item") != std::string::npos ||
							  why.find("for_s") != std::string::npos),
				bad << ": " << why);
	}
}

// (Stage 1223, GAME_SPEC §13.5; puzzle system 2) a goal term by a colour's name: the complexes' beakers, each named as the
// readout names daylight through it (ISCC-NBS, Stage 273)
TEST_CASE("goals: a term by colour name is met where the vessel's liquid is named so, and not where it is named otherwise; an unknown name is refused (Stage 1223)") {
	nlohmann::json b = nlohmann::json::parse(read("data/benches/complexes.json"));
	std::string why;
	auto probe = lab::Lab::open(b.dump(), why);
	REQUIRE_MESSAGE(probe != nullptr, why);
	const auto named = [&](const std::string &id) {
		for (const lab::ItemView &v : probe->view().items) {
			if (v.id == id) {
				return lab::colour_named(v);
			}
		}
		return std::string();
	};
	const std::string tetrammine = named("tetrammine"), copper = named("copper"), pink = named("cobalt_pink");
	MESSAGE("tetrammine " << tetrammine << ", copper " << copper << ", cobalt_pink " << pink);
	REQUIRE_FALSE(tetrammine.empty());
	REQUIRE(tetrammine != pink);
	const auto term = [](const std::string &name, bool is) {
		return nlohmann::json{ { "quantity", { { "what", "colour" }, { "measure", name } } }, { "compare", is ? "at_least" : "below" }, { "value", 1 } };
	};
	b["goals"] = nlohmann::json::array({
		{ { "id", "deep" }, { "name", "the ammine's colour" }, { "slot", 1 }, { "item", "tetrammine" }, { "terms", { term(tetrammine, true) } } },
		{ { "id", "wrong" }, { "name", "the ammine as the pink" }, { "slot", 2 }, { "item", "tetrammine" }, { "terms", { term(pink, true) } } },
		{ { "id", "not_pink" }, { "name", "the ammine not pink" }, { "slot", 3 }, { "item", "tetrammine" }, { "terms", { term(pink, false) } } },
	});
	auto l = lab::Lab::open(b.dump(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE(l->command(R"({"do": "wait", "seconds": 1})", why));
	const auto met = [&](const std::string &id) {
		for (const lab::Goal &g : l->view().goals) {
			if (g.id == id) {
				return g.met;
			}
		}
		return false;
	};
	CHECK(met("deep"));
	CHECK_FALSE(met("wrong"));
	CHECK(met("not_pink"));
	// read as a quantity, in words
	const lab::Quantity q{ "tetrammine", "colour", tetrammine };
	CHECK(lab::shown(q, 1.0) == tetrammine);
	CHECK(lab::shown(q, 0.0) == "not " + tetrammine);
	// the goal's slot says it in plain words
	auto ui = lab::Ui::open(b.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int f = 0; f < 3; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const std::string text = ui->draw().text;
	const std::string nul(1, '\0');
	CHECK(text.find(nul + "is " + tetrammine + nul) != std::string::npos);
	std::string read_on = text; // (Stage 1968: a name wider than the slot goes on in its next line)
	std::replace(read_on.begin(), read_on.end(), '\0', ' ');
	CHECK(read_on.find(" is not " + pink + " ") != std::string::npos);
	CHECK(text.find("at least " + tetrammine) == std::string::npos);
	// a name not of the 29, refused with the reason
	b["goals"][0]["terms"][0]["quantity"]["measure"] = "sky";
	CHECK(lab::Lab::open(b.dump(), why) == nullptr);
	CHECK(why.find("ISCC-NBS") != std::string::npos);
}

// (the inbox's rule since 779: played at a person's pace, frame by frame through Ui::locate) a slot's goal by a colour's
// name: the ammine's beaker carried to it by hand, the slot then saying the colour it is now, and the goal met
TEST_CASE("goals: a colour goal at a person's pace: the beaker carried by hand to its slot, the slot says the colour it is now, met (Stage 1223)") {
	nlohmann::json b = nlohmann::json::parse(read("data/benches/complexes.json"));
	std::string why;
	auto probe = lab::Lab::open(b.dump(), why);
	REQUIRE_MESSAGE(probe != nullptr, why);
	std::string named;
	for (const lab::ItemView &v : probe->view().items) {
		named = v.id == "tetrammine" ? lab::colour_named(v) : named;
	}
	REQUIRE_FALSE(named.empty());
	b["goals"] = nlohmann::json::parse(R"([{"id": "deep", "name": "a deep blue", "slot": 1, "terms": [
		{"quantity": {"what": "colour", "measure": ")" + named + R"("}, "compare": "at_least", "value": 1}]}])");
	lab::Pupil p;
	p.ui = lab::Ui::open(b.dump(), why);
	REQUIRE_MESSAGE(p.ui != nullptr, why);
	p.frames(2);
	CHECK(p.drawn("is " + named));
	CHECK_FALSE(p.drawn("now " + named));
	lab::TutorialGesture g;
	g.drag = true;
	g.what = "item:tetrammine";
	g.to = "slot:1";
	REQUIRE_MESSAGE(p.person(g, why), why);
	p.frames(120);
	const auto slot = [&] {
		for (const lab::ItemView &v : p.ui->lab().view().items) {
			if (v.id == "tetrammine") {
				return v.slot;
			}
		}
		return -1;
	};
	REQUIRE(slot() == 1);
	p.frames(60);
	CHECK(p.drawn("now " + named));
	CHECK(p.ui->lab().view().goals.at(0).met);
}

// (Stage 1249, GAME_SPEC §13.5; puzzle system 2 and 3) a goal term by the player's own label (Stage 1170): a secret cup to
// be named for what it holds
std::string labelled_bench() {
	return R"({"format": "chem-bench/2", "room": {"celsius": 20}, "limits": {"secret": true}, "items": [
		{"id": "cup", "at": [20, 20], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "label": "unknown A",
			"contents": {"water": {"g": 20}, "hydrochloric_acid_aq": {"mol": 0.01}}}],
		"goals": [{"id": "named", "name": "the acid named", "slot": 1, "item": "cup", "terms": [
			{"quantity": {"what": "labelled", "measure": "acid|hydrochloric acid"}, "compare": "at_least", "value": 1}]}]})";
}

TEST_CASE("goals: a term by the player's own label is met where it is one of the words asked, case and spaces aside; an empty word is refused (Stage 1249)") {
	auto l = open_text(labelled_bench());
	CHECK_FALSE(l->view().goals[0].met); // no label of the player's
	for (const auto &[text, met] : std::vector<std::pair<std::string, bool>>{ { "water", false }, { " Acid ", true }, { "hydrochloric ACID", true }, { "acid?", false }, { "", false } }) {
		must(*l, nlohmann::json{ { "do", "relabel" }, { "item", "cup" }, { "text", text } }.dump());
		must(*l, R"({"do": "wait", "seconds": 1})");
		CHECK_MESSAGE(l->view().goals[0].met == met, '"' << text << '"');
	}
	CHECK(lab::labelled_as("Acid", "acid"));
	CHECK_FALSE(lab::labelled_as("", "acid"));
	const lab::Quantity q{ "cup", "labelled", "acid|hydrochloric acid" };
	CHECK(lab::shown(q, 1.0) == "labelled \"acid\"");
	CHECK(lab::shown(q, 0.0) == "not labelled \"acid\"");
	for (const char *bad : { "acid||hcl", "|acid", " ", "acid| " }) {
		nlohmann::json b = nlohmann::json::parse(labelled_bench());
		b["goals"][0]["terms"][0]["quantity"]["measure"] = bad;
		std::string why;
		CHECK_MESSAGE(lab::Lab::open(b.dump(), why) == nullptr, bad);
		CHECK(why.find("by its words") != std::string::npos);
	}
}

// (Stage 1760) the bench made plain says it, so the check below would see it were it drawn
TEST_CASE("goals: a plain bench's slot says the label it asks for (Stage 1249, Stage 1760)") {
	nlohmann::json b = nlohmann::json::parse(labelled_bench());
	b.erase("limits");
	std::string why;
	lab::Pupil p;
	p.ui = lab::Ui::open(b.dump(), why);
	REQUIRE_MESSAGE(p.ui != nullptr, why);
	p.frames(2);
	CHECK(p.drawn("is labelled \"acid\""));
}

// (the inbox's rule since 779: played at a person's pace, frame by frame through Ui::locate) the cup named by its label,
// typed key by key on its readout's "label" button: the goal met, its slot saying so
TEST_CASE("goals: a label goal at a person's pace: the cup chosen, its label button pressed, Acid typed key by key and Enter: met, the slot says it (Stage 1249)") {
	std::string why;
	lab::Pupil p;
	p.ui = lab::Ui::open(labelled_bench(), why);
	REQUIRE_MESSAGE(p.ui != nullptr, why);
	p.frames(2);
	CHECK(p.drawn("the acid named"));
	CHECK_FALSE(p.drawn("is labelled")); // (Stage 1760: a secret bench's slot does not say the name it asks for)
	lab::TutorialGesture g;
	g.what = "item:cup";
	g.button = lab::TutorialGesture::Right; // (chosen, not carried)
	REQUIRE_MESSAGE(p.person(g, why), why);
	p.frames(10);
	g = lab::TutorialGesture{};
	g.what = "relabel:cup";
	REQUIRE_MESSAGE(p.person(g, why), why);
	p.frames(10);
	for (const char c : std::string("Acid")) {
		p.ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
		p.frames(7); // eight keys a second
	}
	CHECK_FALSE(p.ui->lab().view().goals[0].met); // (not yet kept)
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(30);
	CHECK(p.item("cup")->second_label == "Acid");
	CHECK(p.ui->lab().view().goals[0].met);
	CHECK(p.drawn("met"));
}

// (Stage 1227, GAME_SPEC §13.5 "A goal's progress"; R-UI-4's lab half) how near a goal is, from where its terms were
// first read: the warm bench's cup heated toward 40 C, then held there for its minute
TEST_CASE("goals: a goal's progress runs from where its terms were first read to 1 when met, never back over a hold's start; a held goal's half its time; saved (Stage 1227)") {
	auto l = open_text(warm_bench(true));
	REQUIRE(l->view().goals.size() == 1);
	CHECK(l->view().goals[0].progress == 0.0); // nothing in its slot: no reading
	must(*l, R"({"do": "submit", "item": "cup", "slot": 1})");
	must(*l, R"({"do": "wait", "seconds": 1})");
	const lab::Goal first = l->view().goals[0];
	REQUIRE(first.terms.size() == 2);
	CHECK(first.terms[1].started);
	CHECK(first.terms[1].from == doctest::Approx(20.0).epsilon(0.02)); // the room's 20 C
	CHECK(first.progress < 0.05); // 20 C of the way to 40: none yet
	// back to the bench, heated, handed in again
	must(*l, R"({"do": "place", "item": "cup", "at": [0, 0]})"); // taken out again, as from Storage
	must(*l, R"({"do": "heat", "burner": "burner", "vessel": "cup"})");
	must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	must(*l, R"({"do": "wait_until", "item": "cup", "above_c": 30, "timeout": 600})");
	must(*l, R"({"do": "valve", "burner": "burner", "to": 0})");
	must(*l, R"({"do": "submit", "item": "cup", "slot": 1})");
	must(*l, R"({"do": "wait", "seconds": 1})");
	const double half = l->view().goals[0].progress;
	CHECK(half > 0.3);
	CHECK(half < 0.75);
	CHECK(l->view().goals[0].terms[1].from == first.terms[1].from); // from where it was first read, kept
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->view().goals[0].terms == l->view().goals[0].terms);
	CHECK(again->view().goals[0].progress == doctest::Approx(half));
	// a held goal: its terms met, half; its minute, the other half; 1 once met
	auto h = open_text(held_bench());
	must(*h, R"({"do": "heat", "burner": "burner", "vessel": "cup"})");
	must(*h, R"({"do": "valve", "burner": "burner", "to": 1})");
	must(*h, R"({"do": "wait_until", "item": "cup", "above_c": 45, "timeout": 600})");
	const double held0 = h->view().goals[0].progress;
	CHECK(held0 >= 0.5);
	CHECK(held0 < 0.6);
	must(*h, R"({"do": "wait", "seconds": 30})");
	CHECK(h->view().goals[0].progress == doctest::Approx(0.75).epsilon(0.05));
	CHECK(h->view().goals[0].progress < 1.0);
	must(*h, R"({"do": "wait", "seconds": 35})");
	REQUIRE(h->view().goals[0].met);
	CHECK(h->view().goals[0].progress == 1.0);
}

// (Stage 1517, GAME_SPEC §13.10; Screen's find for Stage 1513) a slot tells no live value its bench keeps: puzzle 52's
// cup carried by hand to its slot, the slot saying its words and "not met", and no "now" of the calcium it holds
TEST_CASE("goals: at a person's pace, a secret bench's slot tells no live value of what it keeps: 52's cup handed in by hand says no calcium (Stage 1517)") {
	const std::string bench = read("data/puzzles/sharp_or_deep.json");
	std::string why;
	lab::Pupil p;
	p.ui = lab::Ui::open(bench, why);
	REQUIRE_MESSAGE(p.ui != nullptr, why);
	REQUIRE(p.ui->lab().view().secret);
	p.frames(2);
	lab::TutorialGesture g;
	g.drag = true;
	g.what = "item:cup_b";
	g.to = "slot:1";
	REQUIRE_MESSAGE(p.person(g, why), why);
	p.frames(120);
	int slot = -1;
	for (const lab::ItemView &v : p.ui->lab().view().items) {
		slot = v.id == "cup_b" ? v.slot : slot;
	}
	REQUIRE(slot == 1);
	p.frames(60);
	CHECK(p.drawn("not met"));
	CHECK_FALSE(p.drawn(std::string(1, '\0') + "now ")); // (the slot's live line, "now 0 mol", is not drawn)
	CHECK(p.ui->lab().view().secret);
}

// (Stage 1517) PZ-like self-test: the same bench with its secret taken off tells the slot's live value again, so the
// check above would see a "now" were it drawn
TEST_CASE("goals: at a person's pace, the same slot on the bench made plain tells its live value, so the check sees one when it is drawn (Stage 1517)") {
	nlohmann::json bench = nlohmann::json::parse(read("data/puzzles/sharp_or_deep.json"));
	bench.erase("limits");
	std::string why;
	lab::Pupil p;
	p.ui = lab::Ui::open(bench.dump(), why);
	REQUIRE_MESSAGE(p.ui != nullptr, why);
	REQUIRE_FALSE(p.ui->lab().view().secret);
	p.frames(2);
	lab::TutorialGesture g;
	g.drag = true;
	g.what = "item:cup_b";
	g.to = "slot:1";
	REQUIRE_MESSAGE(p.person(g, why), why);
	p.frames(180);
	CHECK(p.drawn(std::string(1, '\0') + "now "));
}
