// Every puzzle can be solved (Stage 1439, GAME_SPEC §13.7 Puzzles, §18 PZ1; the user's R-PUZ-SEQ, stage B): each puzzle's
// walk-through as the lab's commands (native/tests/data/puzzle_solutions.json), played on the very bench the game opens
// for it (its catalogue entry, chosen on the screen), each command followed by a frame; at the end the screen has it
// solved. A puzzle the game lists without a solution here fails, so a new puzzle comes with its solution. So Playtest's
// players' failures are about teaching, never about a puzzle that cannot be finished.
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"
#include "part.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <chrono>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace {

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

std::unique_ptr<lab::Ui> screen() {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, data_file), why);
	ui->frame(1.0 / 60.0);
	return ui;
}

bool solved(lab::Ui &ui, const std::string &id) {
	for (const lab::PuzzleView &p : ui.puzzle_list()) {
		if (p.id == id) {
			return p.solved;
		}
	}
	return false;
}

// what a vessel holds, its glass not counted (its weight as the screen tells it, g)
double held_g(const lab::Lab &l, const std::string &id) {
	double g = 0.0;
	for (const lab::ItemView &it : l.view().items) {
		for (const lab::SubstanceView &c : it.contents) {
			g += it.id == id && !c.wall ? c.g : 0.0;
		}
	}
	return g;
}

// what the goals and the vessels came to, where a solution falls short
std::string told(const lab::Lab &l) {
	std::string out;
	for (const lab::Goal &g : l.view().goals) {
		out += (g.game ? "goal " : "player's goal ") + g.id + (g.met ? " met\n" : " not met\n");
	}
	for (const lab::ItemView &it : l.view().items) {
		std::string said;
		for (const lab::SubstanceView &c : it.contents) {
			if (!c.wall && c.g > 1e-4) {
				said += " " + c.species + " " + std::to_string(c.g) + " g;";
			}
		}
		out += it.id + ":" + said + "\n";
	}
	return out;
}

// (Stage 1785, PZ2) MARGINS: a goal that asks for at least so many grams leaves its written solution this share over, for a
// hand loses more than a script. Left out, by name: goal, and why.
constexpr double SPARE = 0.08;
const std::map<std::string, std::string> EXACT = {
	{ "lighter/lighter", "nothing poured away is the lesson: a looser weight of water would let some be poured off" },
	{ "same_room/al", "a lump is handed over whole: none of it can be lost" },
	{ "same_room/fe", "a lump" },
	{ "same_room/pb", "a lump" },
	{ "same_weight/al", "a lump" },
	{ "same_weight/fe", "a lump" },
	{ "same_weight/pb", "a lump" },
	{ "heavier_for_size/al", "a lump" },
	{ "heavier_for_size/fe", "two lumps, both asked" },
	{ "heavier_for_size/pb", "two lumps, both asked" },
	{ "water_three_ways/frozen", "all of a tube's water is to freeze, and none leaves the tube; what may stay liquid is told" },
	{ "no_cold_bath/frozen", "all of a tube's water is to freeze, and none leaves the tube; what may stay liquid is told" },
};

struct Margin {
	std::string goal; // "puzzle/goal"
	double asks = 0.0, has = 0.0;
	double spare() const { return has / asks - 1.0; }
};
// every "at least" of grams of the game's goals, and what the vessel it is judged on holds now
std::vector<Margin> margins(const lab::Lab &l, const std::string &puzzle) {
	std::vector<Margin> out;
	const lab::LabView v = l.view();
	for (const lab::Goal &g : v.goals) {
		std::string of = g.item;
		for (const lab::ItemView &i : v.items) {
			of = g.item.empty() && g.slot > 0 && i.place == "outbox" && i.slot == g.slot ? i.id : of;
		}
		for (const lab::GoalTerm &t : g.terms) {
			if (!g.game || t.quantity.measure != "g" || t.quantity.what.find("_g") != std::string::npos || t.comparison.op != lab::Comparison::AtLeast || !(t.comparison.a > 0.0)) {
				continue;
			}
			const chem::SpeciesTable &table = lab::table_of(v.table);
			if (table.has(table.find(t.quantity.what))) {
				out.push_back({ puzzle + "/" + g.id, t.comparison.a, lab::measure(v, lab::Quantity{ of, t.quantity.what, "g" }).value_or(0.0) });
			}
		}
	}
	return out;
}
// (Stage 1802) a kept goal is weighed at the most its solution ever had of it, for what met it goes on and is used up; the others as they end
void keep_most(const lab::Lab &l, const std::string &puzzle, std::map<std::string, double> &most) {
	const std::vector<lab::Goal> goals = l.view().goals;
	if (std::none_of(goals.begin(), goals.end(), [](const lab::Goal &g) { return g.kept; })) {
		return;
	}
	for (const Margin &m : margins(l, puzzle)) {
		if (std::any_of(goals.begin(), goals.end(), [&](const lab::Goal &g) { return g.kept && puzzle + "/" + g.id == m.goal; })) {
			most[m.goal] = std::max(most[m.goal], m.has);
		}
	}
}
bool tight(const Margin &m) {
	return m.spare() < SPARE && EXACT.count(m.goal) == 0;
}

} // namespace

// ctest: threads 2
TEST_CASE("puzzles: every puzzle the game lists has a solution, and it plays on the game's own bench to the puzzle solved (Stage 1439, PZ1)") {
	const nlohmann::json solutions = nlohmann::json::parse(pupil::read("native/tests/data/puzzle_solutions.json"));
	REQUIRE(solutions.value("format", "") == "chem-puzzle-solutions/1");
	const nlohmann::json &all = solutions.at("solutions");
	std::unique_ptr<lab::Ui> listed = screen();
	std::set<std::string> ids;
	for (const lab::PuzzleView &p : listed->puzzle_list()) {
		ids.insert(p.id);
		CHECK_MESSAGE(all.contains(p.id), p.title << " (" << p.id << ") has no solution");
	}
	for (const auto &[id, steps] : all.items()) {
		CHECK_MESSAGE(ids.count(id) == 1, id << ": a solution for no puzzle the game lists");
	}
	// (Stage 1676) every way of every puzzle, dealt between the case's threads: each is played on a screen of its own
	struct Play {
		lab::PuzzleView p;
		std::string way;
		nlohmann::json steps;
	};
	std::vector<Play> plays;
	for (const lab::PuzzleView &p : listed->puzzle_list()) {
		if (!all.contains(p.id)) {
			continue;
		}
		// (a puzzle may be solved more than one way: {"ways": {name: steps}}; each is held)
		const nlohmann::json &given = all.at(p.id);
		if (given.is_object()) {
			for (const auto &[name, steps] : given.at("ways").items()) {
				plays.push_back({ p, name, steps });
			}
		} else {
			plays.push_back({ p, "", given });
		}
	}
	dealt(plays.size(), [&](size_t n) {
		const auto began = std::chrono::steady_clock::now();
		const lab::PuzzleView &p = plays[n].p;
		const std::string &way = plays[n].way;
		const std::string called = p.title + (way.empty() ? std::string() : " (" + way + ")");
		std::unique_ptr<lab::Ui> ui = screen();
		std::string why;
		REQUIRE_MESSAGE(ui->choose(p.id, why), p.id << ": " << why);
		ui->frame(1.0 / 60.0);
		REQUIRE_FALSE_MESSAGE(solved(*ui, p.id), called << " solved before it is played");
		bool played = true;
		std::map<std::string, double> most; // (Stage 1802) of each kept goal
		std::map<std::string, double> weighed; // (a "weigh" step: what a vessel holds, as its weight tells it)
		for (nlohmann::json step : plays[n].steps) {
			if (step.contains("weigh")) {
				weighed[step.at("as").get<std::string>()] = held_g(ui->lab(), step.at("weigh").get<std::string>());
				continue;
			}
			if (step.contains("expect")) { // (what the player reads off the weights: one heavier than another by so much)
				const nlohmann::json &e = step.at("expect");
				const double a = weighed[e.at("heavier").get<std::string>()], b = weighed[e.at("than").get<std::string>()];
				CHECK_MESSAGE(a - b >= e.at("by_g").get<double>(), called << ": " << e.dump() << " but " << a << " g against " << b << " g");
				continue;
			}
			// (a step marked "optional": one a hand takes only where it can, a solid tipped after only if some is left)
			const bool optional = step.value("optional", false);
			step.erase("optional");
			if (!ui->lab().command(step.dump(), why) && !optional) {
				played = false;
				FAIL_CHECK(called << ": " << step.dump() << " refused: " << why);
				break;
			}
			ui->frame(1.0 / 60.0);
			keep_most(ui->lab(), p.id, most);
		}
		for (int f = 0; f < 10; ++f) {
			ui->frame(1.0 / 60.0);
		}
		CHECK_MESSAGE((!played || solved(*ui, p.id)), called << " (" << p.id << ") not solved by its solution:\n" << told(ui->lab()));
		for (Margin m : played ? margins(ui->lab(), p.id) : std::vector<Margin>{}) { // (Stage 1785, PZ2)
			m.has = most.count(m.goal) > 0 ? most[m.goal] : m.has;
			MESSAGE("margin " << m.goal << (way.empty() ? std::string() : " (" + way + ")") << ": asks " << m.asks << " g, has " << m.has << " g, " << 100.0 * m.spare() << " % to spare");
			CHECK_MESSAGE(!tight(m), m.goal << ": asks " << m.asks << " g of the " << m.has << " its solution gives: under " << 100.0 * SPARE << " % to spare (more on the bench, or less asked with a true label)");
		}
		MESSAGE(called << ": " << std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count() << " s");
	});
}

TEST_CASE("puzzles: PZ1 fires: a solution cut short, or a step the bench refuses, does not solve its puzzle (Stage 1439)") {
	const nlohmann::json solutions = nlohmann::json::parse(pupil::read("native/tests/data/puzzle_solutions.json"));
	nlohmann::json cut = solutions.at("solutions").at("pour_apart");
	REQUIRE(cut.size() >= 2);
	cut.erase(cut.end() - 2, cut.end()); // (the last pour and its wait gone)
	std::unique_ptr<lab::Ui> ui = screen();
	std::string why;
	REQUIRE(ui->choose("pour_apart", why));
	for (const nlohmann::json &step : cut) {
		REQUIRE_MESSAGE(ui->lab().command(step.dump(), why), why);
		ui->frame(1.0 / 60.0);
	}
	for (int f = 0; f < 10; ++f) {
		ui->frame(1.0 / 60.0);
	}
	CHECK_FALSE(solved(*ui, "pour_apart"));
	CHECK_FALSE(ui->lab().command(R"({"do": "pour", "from": "no_such_cup", "to": "cup_a", "all": true})", why)); // (refused: the check fails it)
}

TEST_CASE("puzzles: PZ2 fires: a goal its solution barely meets is told as tight, and each one left out is a goal the game has (Stage 1785)") {
	CHECK(tight({ "no_such/goal", 1.0, 1.079 }));
	CHECK_FALSE(tight({ "no_such/goal", 1.0, 1.081 }));
	CHECK_FALSE(tight({ "lighter/lighter", 49.0, 49.5 }));
	std::unique_ptr<lab::Ui> ui = screen();
	for (const auto &[goal, reason] : EXACT) {
		CHECK_FALSE(reason.empty());
		const std::string puzzle = goal.substr(0, goal.find('/'));
		std::string why;
		REQUIRE_MESSAGE(ui->choose(puzzle, why), puzzle << ": " << why);
		const std::vector<Margin> all = margins(ui->lab(), puzzle);
		CHECK_MESSAGE(std::any_of(all.begin(), all.end(), [&](const Margin &m) { return m.goal == goal; }), goal << " is left out, and asks for no grams");
	}
}
