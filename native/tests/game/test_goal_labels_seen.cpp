// (Stage 1781, GAME_SPEC §13.5, the user's invariant, catalogue GL1) every goal has a goal label that can be seen on the
// screen: told, inside it, and under nothing (the checklist, the help tab or card). A goal with no item is owed (below)
#include "lab/a11y.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

struct Box {
	float x, y, w, h;
};

bool meets(const Box &a, const Box &b) {
	return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}

// GL1: what is wrong with the goal labels of a bench as the screen shows it. `tree` is the UI's element list.
std::vector<std::string> goal_label_faults(const nlohmann::json &bench, const std::vector<lab::a11y::Element> &tree) {
	std::vector<std::string> out;
	std::vector<Box> over; // what a label may not lie under: the checklist's rows, the help tab
	for (const lab::a11y::Element &e : tree) {
		if (e.name.rfind("goals:", 0) == 0 || e.name == "booknote:help") {
			over.push_back(Box{ e.x, e.y, e.w, e.h });
		}
	}
	std::map<std::string, int> wanted; // (a vessel with several goals wears a label for each)
	for (const nlohmann::json &g : bench["goals"]) {
		if (g.contains("item")) {
			++wanted[g["item"].get<std::string>()];
		}
	}
	std::map<std::string, int> seen; // goal labels told, by item
	for (const lab::a11y::Element &e : tree) {
		if (e.name.rfind("label:", 0) == 0 && !e.label.empty()) {
			const size_t c = e.name.find(':', 6);
			if (c != std::string::npos && e.name.compare(c, 5, ":goal") == 0) {
				++seen[e.name.substr(6, c - 6)];
			}
		}
	}
	for (const nlohmann::json &g : bench["goals"]) {
		const std::string id = g["id"].get<std::string>();
		if (!g.contains("item")) {
			continue; // (owed: a goal handed in to a slot, or checked anywhere on the bench: the next parts of Stage 1781)
		}
		const std::string item = g["item"].get<std::string>();
		bool told = false;
		for (const lab::a11y::Element &e : tree) {
			if (e.name.rfind("label:" + item + ":goal", 0) != 0 || e.label.empty()) {
				continue;
			}
			told = true;
			const Box b{ e.x, e.y, e.w, e.h };
			if (b.x < 0 || b.y < 0 || b.x + b.w > 1920 || b.y + b.h > 1080) {
				out.push_back(id + ": its label " + e.name + " is off the screen");
			}
			for (const Box &o : over) {
				if (meets(b, o)) {
					out.push_back(id + ": its label " + e.name + " lies under the checklist or the help tab");
					break;
				}
			}
		}
		if (!told) {
			out.push_back(id + ": no goal label of " + item + " is told");
		}
	}
	for (const auto &[item, n] : wanted) {
		if (seen[item] < n) {
			out.push_back(item + ": " + std::to_string(wanted[item]) + " goals but fewer goal labels are told");
		}
	}
	return out;
}

std::unique_ptr<lab::Ui> opened(const std::string &puzzle) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/fizz.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, [](const std::string &q) -> std::optional<std::string> { return pupil::read("data/" + q); }), why);
	REQUIRE_MESSAGE(ui->choose(puzzle, why), why);
	for (int i = 0; i < 90; ++i) {
		ui->frame(1.0 / 60.0);
	}
	return ui;
}

} // namespace

TEST_CASE("goal labels: every shipped puzzle's opening view shows each vessel goal's label whole, on the screen and under nothing (Stage 1781, GL1)") {
	const nlohmann::json all = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	int goals = 0;
	for (const nlohmann::json &p : all["experiments"]) {
		const nlohmann::json bench = nlohmann::json::parse(pupil::read("data/" + p["bench"].get<std::string>()));
		const std::unique_ptr<lab::Ui> ui = opened(p["id"].get<std::string>());
		for (const std::string &f : goal_label_faults(bench, ui->elements())) {
			FAIL_CHECK(p["id"].get<std::string>() << ": " << f);
		}
		goals += static_cast<int>(bench["goals"].size());
	}
	CHECK(goals == 135);
}

TEST_CASE("goal labels: the check fires on a label taken away, and on one set under the checklist (Stage 1781, GL1 self-test)") {
	const nlohmann::json bench = nlohmann::json::parse(pupil::read("data/puzzles/four_clear_cups.json"));
	const std::unique_ptr<lab::Ui> ui = opened("four_clear_cups");
	std::vector<lab::a11y::Element> tree = ui->elements();
	CHECK(goal_label_faults(bench, tree).empty());
	std::vector<lab::a11y::Element> hidden = tree;
	std::erase_if(hidden, [](const lab::a11y::Element &e) { return e.name.rfind("label:jug_soda:goal", 0) == 0; });
	CHECK_MESSAGE(!goal_label_faults(bench, hidden).empty(), "a hidden label is not found");
	std::vector<lab::a11y::Element> under = tree;
	for (lab::a11y::Element &e : under) {
		if (e.name.rfind("label:jug_water:goal", 0) == 0) {
			e.x = 20.0f;
			e.y = 80.0f;
		}
	}
	CHECK_MESSAGE(!goal_label_faults(bench, under).empty(), "a label under the checklist is not found");
}

TEST_CASE("goal labels: with the Supplies cabinet open every goal label is still told, clear of the cabinet, the checklist and each other (Stage 1781, GL1)") {
	for (const char *pz : { "carry_safely", "four_clear_cups" }) {
		const nlohmann::json bench = nlohmann::json::parse(pupil::read(std::string("data/puzzles/") + pz + ".json"));
		const std::unique_ptr<lab::Ui> ui = opened(pz);
		size_t closed = 0;
		for (const lab::a11y::Element &e : ui->elements()) {
			closed += e.name.rfind("label:", 0) == 0 && e.name.find(":goal") != std::string::npos ? 1 : 0;
		}
		REQUIRE(ui->press("booknote:supplies"));
		for (int i = 0; i < 90; ++i) {
			ui->frame(1.0 / 60.0);
		}
		const std::vector<lab::a11y::Element> tree = ui->elements();
		std::vector<Box> labels;
		Box cabinet{ 0, 0, 0, 0 };
		for (const lab::a11y::Element &e : tree) {
			if (e.name == "cabinet") {
				cabinet = Box{ e.x, e.y, e.w, e.h };
			} else if (e.name.rfind("label:", 0) == 0 && !e.label.empty()) {
				labels.push_back(Box{ e.x, e.y, e.w, e.h });
			}
		}
		REQUIRE(cabinet.w > 0);
		size_t goal_labels = 0;
		for (const lab::a11y::Element &e : tree) {
			goal_labels += e.name.rfind("label:", 0) == 0 && e.name.find(":goal") != std::string::npos ? 1 : 0;
		}
		CHECK_MESSAGE(goal_labels == closed, pz << ": " << goal_labels << " goal labels told with the cabinet open, " << closed << " without");
		for (size_t a = 0; a < labels.size(); ++a) {
			CHECK_MESSAGE(!meets(labels[a], cabinet), pz << ": a label lies under the cabinet");
			for (size_t b = a + 1; b < labels.size(); ++b) {
				CHECK_MESSAGE(!meets(labels[a], labels[b]), pz << ": two labels lie on each other");
			}
		}
		CHECK(goal_label_faults(bench, tree).empty());
	}
}
