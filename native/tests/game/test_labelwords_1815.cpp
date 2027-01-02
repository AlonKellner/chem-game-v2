// (Stage 1815, the inbox's rule of 2027-01-01 for the user's 12-31 words: "puzzle labels should point the attention to the critical constituents
// of each vessel") Over all puzzle benches: a vessel's label fits uncut (40 characters), says no figure the tags show by themselves (mL, pH,
// degrees: the given ones of ten_times, ten_thousand_times, the density jars and the dyes' hints stay), and no formula in brackets;
// and the words a 1815 edit took out of a label are said nowhere in the puzzles' hints (the same word for the same vessel).
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {
nlohmann::json load(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	return nlohmann::json::parse(in);
}
size_t characters(const std::string &s) {
	size_t n = 0;
	for (unsigned char c : s) {
		n += (c & 0xc0) != 0x80;
	}
	return n;
}
} // namespace

TEST_CASE("puzzle labels: every vessel's label fits uncut, says no figure the tags show, no formula in brackets (Stage 1815)") {
	const std::set<std::string> figures_given{ "ten_times", "ten_thousand_times", "heavier_for_size", "heavier_water", "same_room", "same_weight", "carry_safely", "count_the_acid", "water_three_ways" };
	size_t seen = 0;
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/puzzles")) {
		const std::string id = f.path().stem().string();
		const nlohmann::json bench_json = load("data/puzzles/" + id + ".json");
		for (const auto &i : bench_json.at("items")) {
			if (i.contains("labels") && i.at("labels").is_array()) { // (Stage 1945, F15: a vessel's declared plates, which are what the screen shows where it has them)
				for (const auto &pl : i.at("labels")) {
					const std::string t = pl.value("text", std::string());
					if (t.empty()) {
						continue;
					}
					++seen;
					CHECK_MESSAGE(characters(t) <= 40, id << ": " << t);
					if (figures_given.count(id) == 0) {
						CHECK_MESSAGE((t.find(" mL") == std::string::npos && t.find("pH ") == std::string::npos && t.find("°C") == std::string::npos), id << ": " << t);
					}
					CHECK_MESSAGE((t.find("(sodium") == std::string::npos && t.find("(potassium") == std::string::npos), id << ": " << t);
				}
			}
			if (!i.contains("label") || !i.at("label").is_string()) {
				continue;
			}
			const std::string l = i.at("label").get<std::string>();
			++seen;
			CHECK_MESSAGE(characters(l) <= 40, id << ": " << l);
			if (figures_given.count(id) == 0) {
				CHECK_MESSAGE((l.find(" mL") == std::string::npos && l.find("pH ") == std::string::npos && l.find("°C") == std::string::npos), id << ": " << l);
			}
			CHECK_MESSAGE((l.find("(sodium") == std::string::npos && l.find("(potassium") == std::string::npos), id << ": " << l);
		}
	}
	CHECK(seen > 300);
}

TEST_CASE("puzzle hints call a vessel by the label's words, not the ones taken out (Stage 1815)") {
	const char *gone[] = { "by the drop", "(sodium acetate)", "(sodium nitrate)", "(potassium chloride)", "(potassium nitrate)", "full salt water", "caustic soda, 5 mL", "label says blue is above 7.6", "dye water: yellow", "(bromothymol blue)", "The label says blue is above" };
	const nlohmann::json all = load("data/puzzles.json");
	size_t bench = 0;
	for (const auto &e : all.at("experiments")) {
		const std::string text = e.dump();
		for (const char *g : gone) {
			if (std::string(g) == "full salt water" && e.at("id") == "full_or_not") {
				continue; // (its mystery answer: the bench's own word)
			}
			CHECK_MESSAGE(text.find(g) == std::string::npos, e.at("id").get<std::string>() << ": " << g);
		}
		++bench;
	}
	CHECK(bench >= 82); // (Stage 1864: a floor, as in test_goal_labels_seen.cpp)
	// and the bench's own labels are the new words (on base they are the old ones)
	const std::pair<const char *, const char *> now[] = { { "chalk_with_acid", "caustic soda" }, { "bead_hangs", "salt water" }, { "spend_the_acid", "salt and chalk" } };
	for (const auto &[id, label] : now) {
		const nlohmann::json b = load(std::string("data/puzzles/") + id + ".json");
		bool found = false;
		for (const auto &i : b.at("items")) {
			found = found || (i.contains("label") && i.at("label") == label);
		}
		CHECK_MESSAGE(found, id << ": " << label);
	}
}

// (the Judge, request 2202: "forty characters is not fits uncut") the drawn text of every puzzle at its opening view and at the whole view:
// no plate of a vessel's label is cut to "..." by the crowding rule
TEST_CASE("puzzle labels: no vessel's plate is cut at the opening view or the whole view (Stage 1815)") {
	// the room's whole view draws every vessel small and near, and the plates keep their size: these puzzles' plates are cut there. The list is a
	// CEILING (the Judge, request 2211): a puzzle cut and not on it fails; one on it no longer cut is only printed, to be taken off.
	// (The opening view, the one a player starts from, has two plates cut since Stage 1826 (ten before it): cut_at_open below.)
	const std::set<std::string> crowded = {
		"acid_or_water", "ammonia_keeps_copper", "base_leaves", "bead_hangs", "blue_from_red",
		"blue_into_brown", "blue_no_acid", "blue_no_base", "blue_out", "both_alone",
		"chalk_off_rust", "clean_chalk", "copper_from_blue", "copper_from_dust", "copper_round", "count_the_acid",
		"everything_back", "four_clear_cups", "full_or_not", "green",
		"heavier_for_size", "heavier_water", "hold_salt", "hot_without_fire", "make_solids", "not_that_one",
		"nothing_takes", "one_dye_a_little_base", "only_red", "own_helper", "pink_saved",
		"pour_apart", "pure_water", "rust_clean", "salt_fire",
		"saltpetre_from_two", "same_room", "same_weight", "small_jug", "spend_the_acid", "ten_thousand_times",
		"ten_times", "three_metals", "too_much", "two_dyes", "two_in_one", "two_small_cups",
		"wait_pour", "water_three_ways", "weak_base", "white_vanishes", "who_goes_first" };
	// the plates cut at the opening view itself, named: the layout (ui_labels) has no tier left for them; each a place for a stage of the
	// screen's, and the test fails when one leaves or another joins
	const std::set<std::string> cut_at_open = {}; // (Stage 1945, F17: water_three_ways' plate says "ice" whole, it was never cut)
	std::set<std::string> cut_at_open_now;
	std::set<std::string> cut_at_whole;
	size_t plates = 0;
	const nlohmann::json list = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	for (const auto &e : list.at("experiments")) {
		const std::string id = e.at("id").get<std::string>();
		if (!std::filesystem::exists(std::string(CHEM_REPO_ROOT) + "/data/puzzles/" + id + ".json")) {
			continue;
		}
		std::string why;
		auto ui = lab::Ui::open(pupil::read("data/benches/fizz.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, [](const std::string &q) -> std::optional<std::string> { return pupil::read("data/" + q); }), why);
		REQUIRE_MESSAGE(ui->choose(id, why), why);
		for (int view = 0; view < 2; ++view) {
			if (view == 1) {
				ui->whole_view();
			}
			for (int k = 0; k < 120; ++k) {
				ui->frame(1.0 / 60.0);
			}
			const lab::DrawList &d = ui->draw();
			std::set<std::string> drawn;
			for (const lab::DrawCommand &c : d.commands) {
				if (c.type == lab::DrawCommand::Text) {
					drawn.insert(std::string(&d.text[static_cast<size_t>(c.first)]));
				}
			}
			for (const lab::ItemView &iv : ui->lab().view().items) {
				if (iv.label.empty()) {
					continue;
				}
				++plates;
				const std::string plate = iv.labels.empty() ? iv.label : iv.labels.front().text; // (Stage 1945, F15: the plate's own text, the declared one where a vessel has them: the drawn "ice" is whole)
				bool cut = false; // (a plate cut to its head before ":" or ",", or to whole words and "...": what is drawn is the label's own start)
				for (const std::string &w : drawn) {
					const std::string start = w.size() > 3 && w.compare(w.size() - 3, 3, "...") == 0 ? w.substr(0, w.size() - 3) : w;
					cut = cut || (start.size() >= 3 && start.size() < plate.size() && plate.compare(0, start.size(), start) == 0 && (w != start || plate[start.size()] == ':' || plate[start.size()] == ','));
				}
				if (drawn.count(plate) == 0 && cut) {
					if (view == 1) {
						cut_at_whole.insert(id);
					} else {
						cut_at_open_now.insert(id + ": " + plate);
					}
				}
			}
		}
	}
	CHECK(plates > 300);
	// a ceiling: what is cut and not listed fails; what is listed and no longer cut is only told (take it off the list)
	std::string new_whole, new_open;
	for (const std::string &g : cut_at_whole) {
		if (!crowded.count(g)) {
			new_whole += "\"" + g + "\", ";
		}
	}
	for (const std::string &g : cut_at_open_now) {
		if (!cut_at_open.count(g)) {
			new_open += "\"" + g + "\", ";
		}
	}
	for (const std::string &g : crowded) {
		if (!cut_at_whole.count(g)) {
			MESSAGE("no longer cut at the whole view, take off the list: ", g);
		}
	}
	for (const std::string &g : cut_at_open) {
		if (!cut_at_open_now.count(g)) {
			MESSAGE("no longer cut at the opening view, take off the list: ", g);
		}
	}
	CHECK_MESSAGE(new_whole.empty(), "cut at the whole view, not on the list: ", new_whole);
	CHECK_MESSAGE(new_open.empty(), "cut at the opening view, not on the list: ", new_open);
}

// (Stage 1826) a plate wider than any place it can stand is set in lines, before it is cut: the dyes' plates of the three puzzles that
// show one, and make_solids' iron plate, say every one of their words at the opening view
TEST_CASE("puzzle labels: a plate too wide for its place is set in lines and keeps every word (Stage 1826)") {
	const std::vector<std::pair<std::string, std::string>> set_in_lines = { { "two_dyes", "dye: yellow in acid, blue in base" },
		{ "three_metals", "dye: yellow in acid, blue in base" }, { "one_dye_a_little_base", "dye: yellow in acid, blue in base" },
		{ "make_solids", "brown water with iron" } };
	for (const auto &[id, label] : set_in_lines) {
		std::string why;
		auto ui = lab::Ui::open(pupil::read("data/benches/fizz.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, [](const std::string &q) -> std::optional<std::string> { return pupil::read("data/" + q); }), why);
		REQUIRE_MESSAGE(ui->choose(id, why), why);
		for (int k = 0; k < 120; ++k) {
			ui->frame(1.0 / 60.0);
		}
		const lab::DrawList &d = ui->draw();
		std::vector<std::string> drawn;
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text) {
				drawn.push_back(std::string(&d.text[static_cast<size_t>(c.first)]));
			}
		}
		// the label's words, taken in order from the drawn texts (the lines of a plate follow one another)
		std::istringstream words(label);
		std::string word;
		size_t at = 0;
		size_t found = 0;
		size_t total = 0;
		while (words >> word) {
			++total;
			for (size_t k = at; k < drawn.size(); ++k) {
				std::istringstream line(drawn[k]);
				std::string w;
				bool has = false;
				while (line >> w) {
					has = has || w == word;
				}
				if (has) {
					at = k;
					++found;
					break;
				}
			}
		}
		CHECK_MESSAGE(found == total, id << ": " << label << " is drawn with " << found << " of its " << total << " words");
	}
}
