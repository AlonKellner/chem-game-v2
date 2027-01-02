// (Stage 1825, GAME_SPEC §13.5 "A sorting goal"; the user, 2027-01-01) vessels put in a rectangle by what they are, judged once: how many
// stand there is all it says until as many do as belong; then it passes for good, or fails for good and each wears its tick or cross.
#include "lab/a11y.hpp"
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace {

const std::string BENCH = "data/puzzles/hold_salt.json";

void must(lab::Lab &l, const nlohmann::json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
std::unique_ptr<lab::Lab> bench() {
	std::string why;
	auto l = lab::Lab::open(pupil::read(BENCH), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no " << id);
	return {};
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
// `cup` stood in the rectangle's place `n`, from its left
void put(lab::Lab &l, const std::string &cup, const std::string &place, int n) {
	const lab::ItemView c = item(l, cup), r = item(l, place);
	must(l, { { "do", "move" }, { "items", { cup } }, { "by", { r.col + 1 + 4 * n - c.col, r.row + 1 - c.row } } });
	must(l, { { "do", "wait" }, { "seconds", 0.5 } }); // (the lab looks each quarter of a second)
}

std::map<std::string, std::string> told(lab::Ui &ui) {
	std::map<std::string, std::string> out;
	for (const lab::a11y::Element &e : ui.elements()) {
		out[e.name] = e.value;
	}
	return out;
}

} // namespace

TEST_CASE("sorting goal: two cups in a rectangle say how many stand there and nothing of which; the third that belongs passes it, and it stays passed with the cups gone; both passed, the bench is solved (Stage 1825)") {
	auto l = bench();
	CHECK(goal(*l, "salt").progress == 0.0);
	put(*l, "cup_1", "place_salt", 0);
	put(*l, "cup_2", "place_salt", 1); // (wrong, and nothing says so)
	lab::Goal g = goal(*l, "salt");
	CHECK(g.sort.standing.size() == 2);
	CHECK_FALSE(g.sort.judged);
	CHECK_FALSE(g.lost);
	CHECK_FALSE(g.met);
	CHECK(g.lost_says.empty());
	put(*l, "cup_2", "place_water", 0); // taken out again in time: no harm
	put(*l, "cup_3", "place_salt", 1);
	put(*l, "cup_5", "place_salt", 2);
	g = goal(*l, "salt");
	CHECK(g.met);
	CHECK_FALSE(g.lost);
	CHECK_FALSE(l->view().solved);
	put(*l, "cup_1", "place_water", 1); // (moved over: the one passed stays passed)
	CHECK(goal(*l, "salt").met);
	put(*l, "cup_1", "place_salt", 0);
	put(*l, "cup_4", "place_water", 1);
	put(*l, "cup_6", "place_water", 2);
	CHECK(goal(*l, "water").met);
	CHECK(l->view().solved);
}

TEST_CASE("sorting goal: three cups not all of its kind fail it for good, saying how many belong; the right ones put there after change nothing; a save keeps it failed, and the bench opened again does not (Stage 1825)") {
	auto l = bench();
	put(*l, "cup_1", "place_salt", 0);
	put(*l, "cup_3", "place_salt", 1);
	put(*l, "cup_4", "place_salt", 2);
	lab::Goal g = goal(*l, "salt");
	CHECK(g.lost);
	CHECK_FALSE(g.met);
	CHECK(g.sort.good() == 2);
	CHECK(g.sort.belongs("cup_1"));
	CHECK_FALSE(g.sort.belongs("cup_4"));
	CHECK(g.lost_says == "2 of these belong here, 1 does not. Start the puzzle again.");
	int said = 0;
	for (const lab::Notice &n : l->view().notices) {
		said += n.says.find("1 does not") != std::string::npos ? 1 : 0;
	}
	CHECK(said == 1);
	put(*l, "cup_4", "place_water", 0);
	put(*l, "cup_5", "place_salt", 2);
	CHECK(goal(*l, "salt").lost);
	CHECK_FALSE(goal(*l, "salt").met);
	CHECK(goal(*l, "salt").sort.in == std::vector<std::string>{ "cup_1", "cup_3", "cup_4" }); // what it was judged by
	CHECK_FALSE(goal(*l, "water").lost); // (the other rectangle is judged by its own)
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(goal(*again, "salt").lost);
	CHECK(goal(*again, "salt").sort.in == goal(*l, "salt").sort.in);
	CHECK(again->save() == l->save());
	CHECK_FALSE(goal(*bench(), "salt").lost);
}

TEST_CASE("sorting goal: a cup is known by what it was, not by what it was mixed into; one with under half of its first water counts there, says so, and is wrong as the third is put down (Stage 1825; Stage 1837)") {
	auto l = bench();
	must(*l, { { "do", "pour" }, { "from", "cup_2" }, { "to", "cup_1" }, { "ml", 3 } }); // water in the salt water, and 22 of 25 mL left of cup 2
	must(*l, { { "do", "pour" }, { "from", "cup_5" }, { "to", "dish" }, { "ml", 26 } }); // under half of its 42 left: too little
	put(*l, "cup_1", "place_salt", 0);
	put(*l, "cup_5", "place_salt", 2);
	lab::Goal g = goal(*l, "salt");
	CHECK(g.sort.standing == std::vector<std::string>{ "cup_1", "cup_5" });
	CHECK(g.sort.low == std::vector<std::string>{ "cup_5" }); // (said before the third is there)
	CHECK_FALSE(g.sort.judged);
	must(*l, { { "do", "pour" }, { "from", "dish" }, { "to", "cup_5" }, { "ml", 20 } }); // poured back: nothing to say of it
	must(*l, { { "do", "wait" }, { "seconds", 1 } });
	CHECK(goal(*l, "salt").sort.low.empty());
	put(*l, "cup_3", "place_salt", 1);
	CHECK(goal(*l, "salt").met);
	put(*l, "cup_2", "place_water", 0);
	CHECK(goal(*l, "water").sort.standing == std::vector<std::string>{ "cup_2" });
}

TEST_CASE("sorting goal: before the third, nothing tells a right cup from a wrong one: the same goal, notices, goal rows and labels whether a cup of salt water or of water stands there (Stage 1825)") {
	const auto after = [](const std::vector<std::string> &cups) {
		std::string why;
		auto ui = lab::Ui::open(pupil::read(BENCH), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		nlohmann::json out;
		for (size_t k = 0; k < cups.size(); ++k) {
			put(ui->lab(), cups[k], "place_salt", static_cast<int>(k));
			for (int f = 0; f < 40; ++f) {
				ui->frame(1.0 / 60.0);
				ui->draw();
			}
			const lab::Goal g = goal(ui->lab(), "salt");
			out.push_back({ g.met, g.lost, g.lost_says, g.progress, g.sort.judged, g.sort.standing.size(), ui->message() });
			for (const lab::Notice &n : ui->lab().view().notices) { // (what the lab says of the goals: a cup's own air is its own)
				if (n.says.find("cup_") == std::string::npos) {
					out.push_back(n.says);
				}
			}
			for (const lab::a11y::Element &e : ui->elements()) {
				if (e.name.rfind("goals:", 0) == 0 || (e.name.rfind("label:", 0) == 0 && e.name.find(":goal") != std::string::npos) || e.name.rfind("sorted:", 0) == 0) {
					out.push_back({ e.name, e.label, e.value });
				}
				if (e.name.find(":mystery") != std::string::npos) {
					out.push_back(e.value);
				}
			}
		}
		return out.dump();
	};
	const std::string right = after({ "cup_1", "cup_3" });
	CHECK(after({ "cup_2", "cup_4" }) == right);
	CHECK(after({ "cup_1", "cup_2" }) == right);
	CHECK(right.find("cups of salt water: 2 of 3") != std::string::npos);
}

TEST_CASE("sorting goal: a bench with a sort that names no rectangle, a vessel that is not there, or terms beside it does not open, and says why (Stage 1825)") {
	const nlohmann::json whole = nlohmann::json::parse(pupil::read(BENCH));
	const auto refused = [&](const std::function<void(nlohmann::json &)> &spoil) {
		nlohmann::json b = whole;
		spoil(b.at("goals").at(0));
		std::string why;
		CHECK(lab::Lab::open(b.dump(), why) == nullptr);
		return why;
	};
	CHECK(refused([](nlohmann::json &g) { g["sort"]["place"] = "dish"; }).find("\"place\"") != std::string::npos);
	CHECK(refused([](nlohmann::json &g) { g["sort"]["right"] = { "cup_9" }; }).find("\"right\"") != std::string::npos);
	CHECK(refused([](nlohmann::json &g) { g["sort"]["right"] = { "dish" }; }).find("\"right\"") != std::string::npos); // (not one it counts)
	CHECK(refused([](nlohmann::json &g) { g["sort"]["left"] = 2; }).find("\"left\"") != std::string::npos);
	CHECK(refused([](nlohmann::json &g) { g["slot"] = 1; }).find("\"sort\"") != std::string::npos);
}

// what a person does, at a person's pace: each cup picked up, carried over in half a second and put down
TEST_CASE("sorting goal at a person's pace: two cups carried in, \"2 of 3\"; the third, wrong, is not judged while it is held over the rectangle; put down, each cup wears its tick or cross, the reason is said, and \"start again\" gives the bench fresh (Stage 1825)") {
	std::string why;
	auto ui = lab::Ui::open(pupil::read(BENCH), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	float px = 960.0f, py = 540.0f;
	const auto frames = [&](int n) {
		for (int f = 0; f < n; ++f) {
			ui->frame(1.0 / 60.0);
			ui->draw();
		}
	};
	const auto walk = [&](float x, float y) {
		const float x0 = px, y0 = py;
		for (int f = 1; f <= 30; ++f) {
			px = x0 + (x - x0) * static_cast<float>(f) / 30.0f;
			py = y0 + (y - y0) * static_cast<float>(f) / 30.0f;
			ui->pointer(px, py, false);
			frames(1);
		}
	};
	const auto click = [&] {
		ui->pointer(px, py, true);
		frames(1);
		ui->pointer(px, py, false);
		frames(10);
	};
	const auto over = [&](const std::string &cup, const std::string &place, int n) { // picked up, and carried over its place
		const lab::ItemView c = item(ui->lab(), cup), r = item(ui->lab(), place);
		float cx = 0, cy = 0, ax = 0, ay = 0, bx = 0, by = 0;
		REQUIRE(ui->locate("item:" + cup, cx, cy));
		REQUIRE(ui->locate("square:" + std::to_string(c.col) + "," + std::to_string(c.row), ax, ay));
		REQUIRE(ui->locate("square:" + std::to_string(r.col + 1 + 4 * n) + "," + std::to_string(r.row + 1), bx, by));
		walk(cx, cy);
		click();
		walk(px + bx - ax, py + by - ay);
	};
	const auto words = [&] { return ui->draw().text; };
	frames(30);
	CHECK(words().find("cups of salt water: 0 of 3") != std::string::npos);
	float x = 0, y = 0;
	over("cup_1", "place_salt", 0);
	click();
	over("cup_3", "place_salt", 1);
	click();
	frames(30);
	CHECK(words().find("cups of salt water: 2 of 3") != std::string::npos);
	CHECK(told(*ui)["item:cup_1"].find("right") == std::string::npos);
	CHECK_FALSE(ui->locate("sorted:again", x, y));
	over("cup_2", "place_salt", 2);
	frames(60); // held there a second: not judged
	CHECK_FALSE(goal(ui->lab(), "salt").sort.judged);
	click();
	frames(40);
	CHECK(goal(ui->lab(), "salt").lost);
	CHECK(words().find("cups of salt water: 2 of these belong here, 1") != std::string::npos); // (its next line: "does not.")
	CHECK(words().find("does not. Start the puzzle again.") != std::string::npos);
	auto seen = told(*ui);
	CHECK(seen["item:cup_1"].find("right") != std::string::npos);
	CHECK(seen["item:cup_3"].find("right") != std::string::npos);
	CHECK(seen["item:cup_2"].find("wrong") != std::string::npos);
	CHECK(seen["item:cup_4"].find("right") == std::string::npos);
	CHECK(seen["item:cup_4"].find("wrong") == std::string::npos);
	REQUIRE(ui->locate("sorted:again", x, y));
	CHECK(words().find("start again") != std::string::npos);
	walk(x, y);
	click();
	frames(30);
	CHECK_FALSE(goal(ui->lab(), "salt").lost);
	CHECK(goal(ui->lab(), "salt").sort.standing.empty());
	CHECK_FALSE(ui->locate("sorted:again", x, y));
	CHECK(item(ui->lab(), "cup_1").row == 23);
	CHECK(words().find("cups of salt water: 0 of 3") != std::string::npos);
}
