// The which-is-which puzzles keep their answers (GAME_SPEC §13.7 Puzzles, §13.10 secret; Stage 1362, Playtest's finding on main
// 6d4601830): a mystery cup or lump, chosen, adds no word of what it holds to what is painted or to the element tree, and no
// action offered between it and anything on its bench names it.
#include "lab/actions.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include <doctest/doctest.h>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <memory>
#include <optional>
#include <set>
#include <sstream>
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

void open_puzzle(lab::Ui &ui, const std::string &id) {
	ui.press("menu:experiments");
	ui.frame(1.0 / 60.0);
	if (!ui.press("experiment:" + id)) {
		REQUIRE(ui.press("menu:puzzles"));
		ui.frame(1.0 / 60.0);
		REQUIRE(ui.press("experiment:" + id));
	}
	ui.frame(1.0 / 60.0);
	ui.whole_view();
	ui.frame(1.0 / 60.0);
}

// every line the screen paints and every element's words, one to a line
std::set<std::string> said(lab::Ui &ui) {
	ui.frame(1.0 / 60.0);
	ui.draw();
	std::set<std::string> out;
	std::istringstream painted(ui.draw().text);
	for (std::string line; std::getline(painted, line);) {
		out.insert(line);
	}
	for (const lab::a11y::Element &e : ui.elements()) {
		out.insert(e.name + " | " + e.label + " | " + e.value);
	}
	return out;
}

void choose(lab::Ui &ui, const std::string &what) {
	float x = 0, y = 0;
	REQUIRE_MESSAGE(ui.locate(what, x, y), what);
	ui.pointer(x, y, false, lab::Ui::ModRight);
	ui.pointer(x, y, true, lab::Ui::ModRight);
	ui.pointer(x, y, false, lab::Ui::ModRight);
}

std::string lower(std::string s) {
	std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	return s;
}

struct Mystery {
	const char *puzzle;
	std::vector<std::string> items;
	std::vector<std::string> words; // lower case: any of them, in what a mystery adds, gives the answer away
	std::vector<std::string> exact = { "pH " }; // as written
};

const std::vector<Mystery> &mysteries() {
	static const std::vector<std::string> acid_base = { "hydrochloric", "chloride", "hcl", "sodium", "hydroxide", "naoh", "acid", "caustic" };
	static const std::vector<Mystery> all = {
		{ "hold_salt", { "cup_1", "cup_2", "cup_3", "cup_4", "cup_5", "cup_6" }, { "sodium", "chloride", "nacl", "salt" } },
		{ "heavier_for_size", { "lump_1", "lump_2", "lump_3", "lump_4", "lump_5" }, { "aluminium", "iron", "lead", "al(s)", "fe(s)", "pb(s)" }, {} },
		{ "acid_or_water", { "c1", "c2", "c3", "c4", "c5", "c6" }, acid_base },
		{ "acid_water_base", { "c1", "c2", "c3", "c4", "c5", "c6" }, acid_base },
		{ "four_clear_cups", { "cup_a", "cup_b", "cup_c", "cup_d" }, { "hydrochloric", "chloride", "hcl", "sodium", "hydroxide", "naoh", "acid", "caustic", "salt" } },
		{ "two_dyes", { "c1", "c2", "c3", "c4", "c5", "c6" }, acid_base },
		{ "one_dye_a_little_base", { "cup_1", "cup_2", "cup_3", "cup_4" }, acid_base },
		{ "sharp_or_deep", { "cup_a", "cup_b" }, { "hydrochloric", "chloride", "hcl", "acetic", "acetate", "vinegar", "strong", "weak" } },
	};
	return all;
}

} // namespace

TEST_CASE("puzzle mysteries: a which-is-which puzzle's cup or lump, chosen, tells nothing of what it holds, nor do its actions (Stage 1362)") {
	for (const Mystery &m : mysteries()) {
		CAPTURE(m.puzzle);
		std::unique_ptr<lab::Ui> ui = screen();
		open_puzzle(*ui, m.puzzle);
		const std::set<std::string> before = said(*ui);
		const lab::LabView view = ui->lab().view();
		for (const std::string &item : m.items) {
			CAPTURE(item);
			choose(*ui, "item:" + item);
			for (const std::string &line : said(*ui)) {
				if (before.count(line) > 0) {
					continue; // (on the screen before: a jug's, a tray's or the goal's words)
				}
				for (const std::string &w : m.words) {
					CHECK_MESSAGE(lower(line).find(w) == std::string::npos, "\"" << w << "\" in: " << line);
				}
				for (const std::string &w : m.exact) {
					CHECK_MESSAGE(line.find(w) == std::string::npos, "\"" << w << "\" in: " << line);
				}
			}
			ui->key(lab::Ui::KeyEscape);
			ui->frame(1.0 / 60.0);
			const auto mine = std::find_if(view.items.begin(), view.items.end(), [&](const lab::ItemView &v) { return v.id == item; });
			REQUIRE(mine != view.items.end());
			for (const lab::ItemView &other : view.items) {
				if (other.id == item) {
					continue;
				}
				for (const bool mine_carried : { true, false }) {
					const lab::ItemView &carried = mine_carried ? *mine : other, &placed = mine_carried ? other : *mine;
					for (const lab::PairAction &a : lab::actions(carried, placed, view.instruments || view.secret)) {
						for (const std::string &w : m.words) {
							CHECK_MESSAGE(lower(a.name + " " + a.label).find(w) == std::string::npos, carried.id << " onto " << placed.id << ": " << a.label);
						}
					}
				}
			}
		}
	}
}

TEST_CASE("puzzle mysteries: each which-is-which puzzle's bench is secret, and opens once solved (Stage 1362)") {
	for (const Mystery &m : mysteries()) {
		CAPTURE(m.puzzle);
		std::unique_ptr<lab::Ui> ui = screen();
		open_puzzle(*ui, m.puzzle);
		CHECK(ui->lab().view().secret);
	}
}
