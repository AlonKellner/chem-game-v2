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
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

// the puzzle's bench, opened on the screen (its limits are its bench's own)
std::unique_ptr<lab::Ui> open_puzzle(const std::string &id) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/puzzles/" + id + ".json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	ui->whole_view();
	ui->frame(1.0 / 60.0);
	return ui;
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

// (Stage 1416) a line with each of the bench's mystery labels' guesses taken out: a guess is the puzzle's question, written by its
// author, the same on every cup; everything else on the line is still held to the answer words
std::string without_guesses(std::string line, const std::set<std::string> &guesses) {
	for (const std::string &g : guesses) {
		for (size_t at = line.find(g); at != std::string::npos; at = line.find(g)) {
			line.erase(at, g.size());
		}
	}
	return line;
}

std::string lower(std::string s) {
	std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	return s;
}

struct Mystery {
	const char *puzzle;
	std::vector<std::string> items;
	std::vector<std::string> words; // lower case: any of them, in what a mystery adds, gives the answer away
};

const std::vector<Mystery> &mysteries() {
	static const std::vector<std::string> acid_base = { "hydrochloric", "chloride", "hcl", "sodium", "hydroxide", "naoh", "acid", "caustic" };
	static const std::vector<Mystery> all = {
		{ "hold_salt", { "cup_1", "cup_2", "cup_3", "cup_4", "cup_5", "cup_6" }, { "sodium", "chloride", "nacl", "salt" } }, // (its salt water reads pH 5.59 to 5.65 as told, its water 5.69 to 5.74)
		{ "pinch_of_each", { "jar_1", "jar_2", "jar_3" }, { "sodium", "chloride", "nacl", "potassium", "nitrate", "kno3", "calcium", "carbonate", "caco3" } }, // (Stage 1864)
		{ "full_or_not", { "cup_1", "cup_2", "cup_3", "cup_4" }, { "saturat", "thin", "dilute", "nacl" } }, // (Stage 1609: "salt" is no answer word here, every cup holds salt)
		{ "same_room", { "lump_1", "lump_2", "lump_3" }, { "aluminium", "iron", "lead", "al(s)", "fe(s)", "pb(s)" } },
		{ "same_weight", { "lump_1", "lump_2", "lump_3" }, { "aluminium", "iron", "lead", "al(s)", "fe(s)", "pb(s)" } },
		{ "heavier_for_size", { "lump_1", "lump_2", "lump_3", "lump_4", "lump_5" }, { "aluminium", "iron", "lead", "al(s)", "fe(s)", "pb(s)" } },
		{ "acid_or_water", { "c1", "c2", "c3", "c4", "c5", "c6" }, acid_base },
		{ "acid_water_base", { "c1", "c2", "c3", "c4", "c5", "c6" }, acid_base },
		{ "four_clear_cups", { "cup_a", "cup_b", "cup_c", "cup_d", "cup_e" }, { "hydrochloric", "chloride", "hcl", "sodium", "hydroxide", "naoh", "acid", "caustic", "salt", "potassium", "nitrate", "kno3", "nitre", "saltpeter" } },
		{ "two_dyes", { "c1", "c2", "c3", "c4", "c5", "c6" }, acid_base },
		{ "one_dye_a_little_base", { "cup_1", "cup_2", "cup_3", "cup_4" }, acid_base },
		{ "other_half", { "cup_1", "cup_2", "cup_3" }, { "sodium", "carbonate", "sulfate", "chloride", "nacl", "soda", "na2", "table" } },
		{ "rust_tells", { "cup_1", "cup_2", "cup_3", "cup_4" }, { "hydrochloric", "chloride", "hcl", "acetic", "acetate", "vinegar", "strong", "weak", "acid" } }, // ("strong acid" is the guess all four wear: taken off before it is looked for)
		{ "who_goes_first", { "black", "grey", "dish" }, { "oxide", "cuo", "fe(s)", "cu(s)" } }, // (their labels name the powders; what is left of them is test_puzzles_1760.cpp's)
		{ "sharp_and_deep", { "cup_1", "cup_2", "cup_3", "cup_4" }, { "hydrochloric", "chloride", "hcl", "acetic", "acetate", "vinegar", "strong", "weak", "thick", "thin" } },
		{ "white_and_white", { "cloudy" }, { "quartz", "sio2", "potassium", "nitrate", "kno3", "saltpet", "calcium", "carbonate", "caco3", "chalk" } }, // (Stage 1900; the goal asks for the sand by name)
		{ "sharp_or_deep", { "cup_a", "cup_b" }, { "hydrochloric", "chloride", "hcl", "acetic", "acetate", "vinegar", "strong", "weak" } },
		{ "sooner_or_later", { "cup_1", "cup_2", "cup_3" }, { "aluminium", "zinc", "magnesium", "hydroxide", "chloride", "nitrate" } }, // (Stage 1916)
		{ "what_a_balloon_weighs", { "full", "empty", "flask" }, { "carbon", "dioxide", "co2", "nitrogen", "oxygen" } }, // (Stage 1895: the flask too, which a balloon on it breathes into)
	};
	return all;
}

} // namespace

TEST_CASE("puzzle mysteries: the guesses taken out leave an answer word outside them standing, so a real leak still fails (Stage 1439, q1478)") {
	const std::set<std::string> guesses = { "salt water" };
	const std::string leak = without_guesses("cup_2: \"salt water\" (a guess); sodium chloride 0.10 g", guesses);
	CHECK(lower(leak).find("salt water") == std::string::npos); // the question, taken out
	CHECK(lower(leak).find("sodium") != std::string::npos); // the answer beside it, left
	CHECK(lower(leak).find("chloride") != std::string::npos);
	CHECK(without_guesses("salt water; salt", guesses).find("salt") != std::string::npos); // a word of the guess, alone, stays
}

TEST_CASE("puzzle mysteries: a which-is-which puzzle's cup or lump, chosen, tells nothing of what it holds, nor do its actions (Stage 1362)") {
	for (const Mystery &m : mysteries()) {
		CAPTURE(m.puzzle);
		std::unique_ptr<lab::Ui> ui = open_puzzle(m.puzzle);
		const std::set<std::string> before = said(*ui);
		const lab::LabView view = ui->lab().view();
		std::set<std::string> guesses; // (Stage 1416) the bench's mystery labels' words, as their author wrote them
		for (const lab::ItemView &v : view.items) {
			for (const lab::VesselLabel &l : v.labels) {
				if (l.type == "mystery") {
					guesses.insert(l.text);
				}
			}
		}
		// (Stage 1439, q1478) one guess a bench: a guess a cup would erase another cup's answer word from its own lines
		CHECK_MESSAGE(guesses.size() <= 1, m.puzzle << " writes " << guesses.size() << " different guesses: give each cup the same question");
		for (const std::string &item : m.items) {
			CAPTURE(item);
			choose(*ui, "item:" + item);
			for (const std::string &line : said(*ui)) {
				if (before.count(line) > 0 || line.rfind("supplies", 0) == 0) {
					continue; // (on the screen before: a jug's, a tray's or the goal's words; the cabinet's list of what it offers)
				}
				const std::string rest = without_guesses(line, guesses);
				for (const std::string &w : m.words) {
					CHECK_MESSAGE(lower(rest).find(w) == std::string::npos, "\"" << w << "\" in: " << line);
				}
				CHECK_MESSAGE(!std::regex_search(line, std::regex("pH -?[0-9]")), "a pH as told in: " << line); // (a meter's reads "pH meter")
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
						if (a.name == "bridge") {
							continue; // ("salt bridge": offered between any two cups)
						}
						for (const std::string &w : m.words) {
							CHECK_MESSAGE(lower(a.name + " " + a.label).find(w) == std::string::npos, carried.id << " onto " << placed.id << ": " << a.label);
						}
					}
				}
			}
		}
	}
}

TEST_CASE("puzzle mysteries: each which-is-which puzzle's bench is secret (Stage 1362)") {
	for (const Mystery &m : mysteries()) {
		CAPTURE(m.puzzle);
		std::unique_ptr<lab::Ui> ui = open_puzzle(m.puzzle);
		CHECK(ui->lab().view().secret);
	}
}

TEST_CASE("puzzle mysteries: at a person's pace: puzzle 37's acid cup, the hand gliding to it and right-clicking, shows no pH and no name in its details (Stage 1362)") {
	std::unique_ptr<lab::Ui> ui = open_puzzle("acid_or_water");
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("item:c2", x, y)); // (c2 holds the acid)
	const float from_x = 960.0f, from_y = 700.0f;
	for (int f = 1; f <= 30; ++f) {
		const float s = static_cast<float>(f) / 30.0f;
		ui->pointer(from_x + (x - from_x) * s, from_y + (y - from_y) * s, false);
		ui->frame(1.0 / 60.0);
	}
	ui->pointer(x, y, true, lab::Ui::ModRight);
	ui->frame(1.0 / 60.0);
	ui->pointer(x, y, false, lab::Ui::ModRight);
	for (int f = 0; f < 20; ++f) {
		ui->frame(1.0 / 60.0);
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name.rfind("supplies", 0) == 0 || e.name.rfind("tab:", 0) == 0 || e.name.rfind("supply:", 0) == 0) {
				continue; // (the cabinet's own list of what it offers)
			}
			const std::string words = lower(e.label + " " + e.value);
			CHECK_MESSAGE(words.find("hydrochloric") == std::string::npos, e.name << ": " << e.value);
			CHECK_MESSAGE(words.find("chloride") == std::string::npos, e.name << ": " << e.value);
			CHECK_MESSAGE(!std::regex_search(e.value, std::regex("pH -?[0-9]")), e.name << ": " << e.value);
		}
	}
	bool details = false;
	for (const lab::a11y::Element &e : ui->elements()) {
		details = details || (e.name == "readout:rows" && e.value.find("c2") != std::string::npos);
	}
	CHECK(details); // its details are up: what they tell is its label, colour and temperature
}
