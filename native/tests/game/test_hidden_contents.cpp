// Secret vessels (GAME_SPEC §13.10, R-LESSON-2): a vessel tells its label, what an eye sees and its temperature, not
// what it holds, until the bench's goals are met; the player's own label on any vessel.
#include "lab/lab.hpp"
#include "lab/limits.hpp"
#include "lab/search.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <string>

using nlohmann::json;

namespace {

// a cup of salt water, some of its salt undissolved; a goal of it handed in to slot 1
std::string salt_bench(bool secret) {
	json b = json::parse(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "cup", "at": [2, 2], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "loss": 0.3, "label": "unknown A",
			"contents": {"water": {"g": 20}, "sodium_chloride": {"g": 10}}}],
		"goals": [{"id": "wet", "name": "hand it in", "slot": 1, "terms": [{"quantity": {"what": "water", "measure": "g"}, "compare": "at_least", "value": 10}]}]})");
	if (secret) {
		b["limits"] = { { "secret", true } };
	}
	return b.dump();
}

std::unique_ptr<lab::Lab> opened(const std::string &text) {
	std::string why;
	auto made = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(made != nullptr, why);
	return made;
}

std::unique_ptr<lab::Ui> screen(const std::string &text) {
	std::string why;
	auto made = lab::Ui::open(text, why);
	REQUIRE_MESSAGE(made != nullptr, why);
	made->whole_view();
	return made;
}

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

void choose(lab::Ui &ui, const std::string &what) {
	float x = 0, y = 0;
	REQUIRE_MESSAGE(ui.locate(what, x, y), what);
	ui.pointer(x, y, false, lab::Ui::ModRight);
	ui.pointer(x, y, true, lab::Ui::ModRight);
	ui.pointer(x, y, false, lab::Ui::ModRight);
}

// what the screen paints and what its element tree says of the cup, chosen
std::string told(lab::Ui &ui) {
	ui.frame(1.0 / 60.0);
	ui.draw();
	std::string out = ui.draw().text;
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name == "item:cup") {
			out += "\n" + e.label + " | " + e.value;
		}
	}
	return out;
}

bool says(const std::string &text, const char *part) {
	return text.find(part) != std::string::npos;
}

} // namespace

TEST_CASE("secret: the limit is read, written only when true, the strictest holds it (Stage 1170)") {
	lab::Limits l;
	std::string why;
	REQUIRE(lab::limits_from({ { "secret", true } }, l, why));
	CHECK(l.secret);
	CHECK(lab::limits_json(l) == json{ { "secret", true } });
	CHECK(lab::limits_json(lab::Limits{}) == json::object());
	CHECK(lab::strictest(l, lab::Limits{}).secret);
	CHECK(lab::strictest(lab::Limits{}, l).secret);
	CHECK_FALSE(lab::strictest(lab::Limits{}, lab::Limits{}).secret);
	CHECK_FALSE(lab::limits_from({ { "secret", "yes" } }, l, why));
	auto lab_ = opened(salt_bench(true)); // (the bench's schema accepts it)
	CHECK(lab_->view().secret);
	CHECK_FALSE(lab_->view().debug_allowed());
	CHECK_FALSE(opened(salt_bench(false))->view().secret);
	must(*lab_, R"({"do": "rules", "limits": {}})"); // (no rule the panel sets lifts it)
	CHECK(lab_->view().secret);
}

TEST_CASE("secret: a vessel tells its label, colour and temperature, not what it holds (Stage 1170)") {
	auto open = screen(salt_bench(false));
	choose(*open, "item:cup");
	const std::string all = told(*open);
	CHECK(says(all, "NaCl(s)"));
	CHECK(says(all, "kPa"));
	auto ui = screen(salt_bench(true));
	choose(*ui, "item:cup");
	const std::string some = told(*ui);
	CHECK(says(some, "\"unknown A\""));
	CHECK(says(some, " C"));
	CHECK(says(some, "colour: "));
	CHECK_FALSE(says(some, "mL solids and liquids")); // (Stage 1424, q1472: its room kept, so no density is read off)
	CHECK(says(some, "g in it")); // (Stage 1424: its weight told, R-LESSON-2)
	CHECK_FALSE(says(some, "NaCl"));
	CHECK_FALSE(says(some, "H2O(l)  ")); // (a substance's line: the goal's term, "H2O(l) (g)", is the puzzle's to say)
	CHECK_FALSE(says(some, "Na+"));
	CHECK_FALSE(says(some, "kPa"));
}

TEST_CASE("secret: opened once the goals are met, and it stays opened, saved and loaded (Stage 1170)") {
	auto l = opened(salt_bench(true));
	std::string why;
	REQUIRE(l->advance(30, why));
	CHECK(l->view().secret);
	must(*l, R"({"do": "submit", "item": "cup", "slot": 1})");
	REQUIRE(l->advance(1, why));
	CHECK_FALSE(l->view().secret);
	must(*l, R"({"do": "place", "item": "cup", "at": [2, 2]})"); // taken back: the goal no longer met
	REQUIRE(l->advance(30, why));
	CHECK_FALSE(l->view().goals[0].met);
	CHECK_FALSE(l->view().secret);
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK_FALSE(again->view().secret);
	CHECK(again->view().limits.secret);
	CHECK(again->save() == l->save());
	auto shut = lab::Lab::load(opened(salt_bench(true))->save(), why);
	REQUIRE_MESSAGE(shut != nullptr, why);
	CHECK(shut->view().secret);
}

TEST_CASE("secret: the player's own label is set, cleared, held to 24 characters, saved and told (Stage 1170)") {
	auto ui = screen(salt_bench(true));
	lab::Lab &l = ui->lab();
	const std::string digest = l.digest();
	must(l, R"({"do": "relabel", "item": "cup", "text": "acid?"})");
	CHECK(l.view().items[0].second_label == "acid?");
	CHECK(l.digest() == digest); // (a label is no matter's)
	std::string why;
	CHECK_FALSE(l.command(R"({"do": "relabel", "item": "cup", "text": "abcdefghijklmnopqrstuvwxy"})", why));
	CHECK(why.find("24") != std::string::npos);
	CHECK(l.view().items[0].second_label == "acid?");
	auto again = lab::Lab::load(l.save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->view().items[0].second_label == "acid?");
	choose(*ui, "item:cup");
	CHECK(says(told(*ui), "your label: \"acid?\""));
	must(l, R"({"do": "relabel", "item": "cup", "text": ""})");
	CHECK(l.view().items[0].second_label.empty());
	CHECK_FALSE(says(told(*ui), "your label: \"acid?\""));
}

TEST_CASE("secret: a search finds a secret vessel by its labels, not by what it holds (Stage 1170)") {
	auto l = opened(salt_bench(true));
	must(*l, R"({"do": "relabel", "item": "cup", "text": "brine?"})");
	const lab::LabView v = l->view();
	const auto keys = lab::search::keywords(v.items[0], {}, v.secret);
	CHECK(lab::search::matches("unknown", keys));
	CHECK(lab::search::matches("brine", keys));
	CHECK_FALSE(lab::search::matches("sodium", keys));
	CHECK(lab::search::matches("sodium", lab::search::keywords(v.items[0])));
}

TEST_CASE("secret: what is noticed of a secret vessel names nothing it holds (Stage 1170)") {
	for (const bool secret : { false, true }) {
		json b = json::parse(salt_bench(secret));
		b["items"][0]["contents"] = { { "water", { { "g", 20 } } }, { "sodium_chloride", { { "g", 0.2 } } } };
		auto l = opened(b.dump());
		must(*l, R"({"do": "stir", "vessel": "cup", "on": true})");
		std::string why;
		REQUIRE(l->advance(60 * 600, why));
		bool named = false, seen = false;
		for (const lab::Notice &n : l->view().notices) {
			named = named || n.says.find("sodium") != std::string::npos;
			seen = seen || n.says == "a solid is gone from cup";
		}
		for (const lab::Notice &n : l->view().notices) {
			MESSAGE("NOTE " << n.says);
		}
		CHECK(named == !secret);
		CHECK(seen == secret);
	}
}

TEST_CASE("secret: a goal of the player's own names no substance until the bench is solved (Stage 1170)") {
	const std::string salty = R"({"do": "goal", "slot": 2, "name": "probe", "terms": [{"quantity": {"what": "sodium_chloride", "measure": "g"}, "compare": "at_least", "value": 1}]})";
	const std::string warm = R"({"do": "goal", "slot": 3, "name": "warm", "terms": [{"quantity": {"what": "celsius"}, "compare": "at_least", "value": 30}]})";
	auto l = opened(salt_bench(true));
	std::string why;
	CHECK_FALSE(l->command(salty, why)); // it would tell what a vessel holds
	CHECK(why.find("names no substance") != std::string::npos);
	must(*l, warm); // what a thermometer reads may be a goal
	auto open_bench = opened(salt_bench(false));
	must(*open_bench, salty);
	must(*l, R"({"do": "submit", "item": "cup", "slot": 1})");
	REQUIRE(l->advance(1, why));
	REQUIRE_FALSE(l->view().secret);
	must(*l, salty); // solved: it tells all, and a goal may name what it likes
}
