// Stage 1488: a substance's page lists the reactions the player has seen it in (GAME_SPEC §13.28, §13.29;
// docs/roadmap/COMPENDIUM.md row d, "the reactions the player has seen"; docs/TDD_1488_REACTIONS_SEEN.md). Each row of
// the reaction log (Stage 1173) that takes or makes the substance: its equation in runs (§13.25), what it takes and makes
// as names (§13.26: each other substance's name opens its card), its heat, where and when it was first seen. A row seen
// on a secret bench not yet solved is on no page; one seen on a bench hiding what forms is on the pages of what it takes
// only, "?" for what it makes, until its bench is solved (Stage 1367's rule, R-LESSON-2). PG2 (§18) holds a page's list to
// the log. Played at a person's pace: the pointer goes where a hand goes, a frame at a time, and finds a thing only where
// the screen shows it.
#include "chem/species.hpp"
#include "lab/a11y.hpp"
#include "lab/reaction_log.hpp"
#include "lab/sign_cards.hpp"
#include "lab/tables.hpp"
#include "lab/text_spans.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>
#include "pupil.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace {

// chalk tipped into hydrochloric acid as the bench is set out (Stage 1367's bench): a process that runs for minutes;
// `hidden` a puzzle's bench hiding what forms, `secret` a bench whose vessels are secret (Stage 1170; no goals, so never
// solved)
std::string chalk_bench(bool hidden, bool secret) {
	return std::string(R"({"format": "chem-bench/2", "grid": [30, 16], "room": {"celsius": 20}, )") + (hidden ? R"("products_hidden": true, )" : "") +
		(secret ? R"("limits": {"secret": true}, )" : "") + R"("items": [
		{"id": "flask", "at": [12, 7], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100,
			"contents": {"water": {"g": 100}, "hydrochloric_acid_aq": {"mol": 0.1}}},
		{"id": "jar", "at": [22, 7], "kind": "vessel", "volume_ml": 100, "wall": "glass", "wall_g": 60, "loss": 0.9,
			"contents": {"calcium_carbonate": {"g": 20, "particles": 20000}}}],
		"setup": [{"do": "tip", "from": "jar", "to": "flask", "species": "calcium_carbonate", "g": 6}]})";
}

// the same bench, the acid standing alone: nothing runs
const char *const ACID_ALONE = R"({"format": "chem-bench/2", "grid": [30, 16], "room": {"celsius": 20}, "items": [
	{"id": "flask", "at": [12, 7], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100,
		"contents": {"water": {"g": 100}, "hydrochloric_acid_aq": {"mol": 0.1}}}]})";

// the acid and the jar of chalk beside it, nothing tipped yet (Stage 1173's bench, on the screen's grid)
const char *const CHALK_UNTIPPED = R"({"format": "chem-bench/2", "grid": [30, 16], "room": {"celsius": 20}, "items": [
	{"id": "flask", "at": [12, 7], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100,
		"contents": {"water": {"g": 100}, "hydrochloric_acid_aq": {"mol": 0.1}}},
	{"id": "jar", "at": [22, 7], "kind": "vessel", "volume_ml": 100, "wall": "glass", "wall_g": 60, "loss": 0.9,
		"contents": {"calcium_carbonate": {"g": 20, "particles": 20000}}}]})";

// what a bench hiding its products must not name (Stage 1367's list)
const std::vector<std::string> PRODUCTS = { "CO2", "CaCl", "H2O", "Ca2+", "HCO3" };
const std::vector<std::string> TOLD = { "CaCO3", "HCl", "CO2", "CaCl", "H2O", "Ca2+", "HCO3", "Cl-", "H+" };

bool has(const std::string &text, const std::string &part) {
	return text.find(part) != std::string::npos;
}

size_t count(const std::string &text, const std::string &part) {
	size_t n = 0;
	for (size_t at = text.find(part); at != std::string::npos; at = text.find(part, at + 1)) {
		++n;
	}
	return n;
}

bool starts(const std::string &s, const std::string &p) {
	return s.rfind(p, 0) == 0;
}

struct Hand {
	std::unique_ptr<lab::Ui> ui;
	float x = 960.0f, y = 300.0f;
	bool held = false;
	std::vector<lab::Ui::NameCardView> cards;
	// a bench opened in the free lab, the catalogue read beside it (the data's sources and works, as the game reads them)
	explicit Hand(const std::string &bench) {
		std::string why;
		ui = lab::Ui::open(bench, why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
		pause(0.5);
	}
	void frame() {
		ui->pointer(x, y, held);
		ui->frame(1.0 / 60.0);
		ui->draw();
		cards = ui->name_cards();
	}
	void glide(float tx, float ty, double seconds) {
		const float ax = x, ay = y;
		const int n = std::max(1, static_cast<int>(std::lround(seconds * 60.0)));
		for (int k = 1; k <= n; ++k) {
			const double t = static_cast<double>(k) / n;
			const float s = static_cast<float>(t * t * t * (10.0 - 15.0 * t + 6.0 * t * t));
			x = ax + (tx - ax) * s;
			y = ay + (ty - ay) * s;
			frame();
		}
	}
	void pause(double seconds) {
		for (int k = 0; k < static_cast<int>(std::lround(seconds * 60.0)); ++k) {
			frame();
		}
	}
	void click() {
		held = true;
		frame();
		held = false;
		frame();
	}
	bool seen(const std::string &what, float &px, float &py) const {
		return ui->locate(what, px, py) && px >= 0.0f && px < 1920.0f && py >= 0.0f && py < 1080.0f;
	}
	void press(const std::string &what) {
		float px = 0.0f, py = 0.0f;
		REQUIRE_MESSAGE(seen(what, px, py), what << " not on the screen");
		glide(px, py, 0.4);
		pause(0.1);
		REQUIRE_MESSAGE(ui->name_at(x, y) == what, "at " << what << ": " << ui->name_at(x, y));
		click();
		pause(0.2);
	}
	const lab::Ui::NameCardView *card(const std::string &name) const {
		for (const lab::Ui::NameCardView &c : cards) {
			if (c.name == name) {
				return &c;
			}
		}
		return nullptr;
	}
	// a name rested on until its card opens, then a press on its "open the page" (Stage 1295's way to a page)
	void open_by_card(const std::string &name, const std::string &page) {
		float nx = 0.0f, ny = 0.0f;
		REQUIRE_MESSAGE(seen(name, nx, ny), name << " not on the screen");
		glide(nx, ny, 0.4);
		pause(0.6);
		REQUIRE_MESSAGE(card(name) != nullptr, "no card for " << name);
		if (name.rfind("name:", 0) == 0) { // (Stage 1699, the user 2026-12-27: "a click on a compound name should open the compendium page, always") the word itself is the door: its card has no "open the page" line
			click();
			pause(0.3);
			return;
		}
		const std::string open = "page:open:" + page;
		float ox = 0.0f, oy = 0.0f;
		REQUIRE_MESSAGE(seen(open, ox, oy), open << " not on the screen");
		glide(ox, oy, 0.4); // (from the word into its card: held all the way)
		pause(0.1);
		REQUIRE_MESSAGE(ui->name_at(x, y) == open, "at " << open << ": " << ui->name_at(x, y));
		click();
		pause(0.3);
	}
	// a substance's page opened from a line of words naming it (a card's way: Stage 1295)
	void open_page(const std::string &species) {
		const chem::SpeciesTable &table = lab::builtin_table();
		ui->show_text(lab::typeset::markup("Some {name:" + species + "} here.", table), 600.0f, 300.0f, 18.0f, 400.0f);
		pause(0.1);
		open_by_card("name:" + species, species);
		REQUIRE(ui->compendium_page() == species);
	}
	// down the page by a person's wheel over it until its reactions' section is wholly in view (SM1: eased, no jump)
	void scroll_to_reactions() {
		float cx = 0.0f, cy = 0.0f, px = 0.0f, py = 0.0f;
		REQUIRE(seen("page:" + ui->compendium_page(), cx, cy));
		for (int notch = 0; notch < 60 && !seen("page:reactions", px, py); ++notch) {
			ui->zoom(cx, cy, 1.0f / 1.1f);
			pause(0.15);
		}
		for (int notch = 0; notch < 6; ++notch) { // (a few notches more: its rows under the heading)
			ui->zoom(cx, cy, 1.0f / 1.1f);
			pause(0.15);
		}
		pause(0.5);
		REQUIRE_MESSAGE(seen("page:reactions", px, py), "the page's reactions not reached");
	}
	// the page's reaction rows in the element tree, wholly shown
	std::vector<lab::a11y::Element> reaction_rows() const {
		std::vector<lab::a11y::Element> out;
		for (const lab::a11y::Element &e : ui->elements()) {
			if (starts(e.name, "page:reaction:")) {
				out.push_back(e);
			}
		}
		return out;
	}
	// the names (§13.26) standing within an element's box
	std::vector<std::string> names_in(const lab::a11y::Element &row) const {
		std::vector<std::string> out;
		for (const lab::a11y::Element &e : ui->elements()) {
			const float mx = e.x + e.w / 2.0f, my = e.y + e.h / 2.0f;
			if (starts(e.name, "name:") && mx >= row.x && mx <= row.x + row.w && my >= row.y && my <= row.y + row.h) {
				out.push_back(e.name.substr(5));
			}
		}
		return out;
	}
	nlohmann::json logged() const {
		const nlohmann::json p = nlohmann::json::parse(ui->progress());
		return p.contains("reactions") ? p.at("reactions") : nlohmann::json::array();
	}
	// the chalk's row of the log, once the process has run long enough to be seen (frames at the game's pace)
	nlohmann::json chalk_row() {
		for (int f = 0; f < 600; ++f) {
			for (const nlohmann::json &r : logged()) {
				const auto takes = r.value("takes", std::vector<std::string>{});
				if (std::find(takes.begin(), takes.end(), "calcium_carbonate") != takes.end()) {
					return r;
				}
			}
			frame();
		}
		return nlohmann::json();
	}
};

// a bench kept with a run's log (progress's "reactions"), nothing done yet
void keep(Hand &hand, const nlohmann::json &rows) {
	std::string why;
	REQUIRE_MESSAGE(hand.ui->set_progress(nlohmann::json{ { "format", "chem-progress/1" }, { "done", nlohmann::json::array() }, { "reactions", rows } }.dump(), why), why);
}

// a log for progress: chalk in acid, seen on bench `bench`, its products hidden or not; and a row that holds no chalk
std::string progress_of(const std::string &hidden, const std::string &bench, const std::vector<std::string> &done) {
	nlohmann::json chalk{ { "equation", "CaCO3(s) + 2 HCl(aq) -> CO2(g) + CaCl2(aq) + H2O(l)" }, { "heat_kj_mol", -17.8 }, { "vessel", "flask" }, { "bench", bench },
		{ "ticks", 42000000 }, { "takes", { "calcium_carbonate", "hydrogen_ion" } }, { "makes", { "carbon_dioxide", "calcium_ion", "water" } } };
	if (!hidden.empty()) {
		chalk["hidden"] = hidden;
	}
	nlohmann::json salt{ { "equation", "Ag+(aq) + Cl-(aq) -> AgCl(s)" }, { "heat_kj_mol", -65.5 }, { "vessel", "tube" }, { "bench", "" }, { "ticks", 9000000 },
		{ "takes", { "silver_ion", "chloride_ion" } }, { "makes", { "silver_chloride" } } };
	return nlohmann::json{ { "format", "chem-progress/1" }, { "done", done }, { "reactions", { salt, chalk } } }.dump();
}

lab::ReactionLog log_of(lab::Hidden hidden, const std::string &bench) {
	lab::ReactionLog log;
	log.rows.push_back(lab::LoggedReaction{ "Ag+(aq) + Cl-(aq) -> AgCl(s)", -65500.0, "tube", "", 9000000, { "silver_ion", "chloride_ion" }, { "silver_chloride" }, lab::Hidden::None });
	log.rows.push_back(lab::LoggedReaction{ "CaCO3(s) + 2 HCl(aq) -> CO2(g) + CaCl2(aq) + H2O(l)", -17800.0, "flask", bench, 42000000, { "calcium_carbonate", "hydrogen_ion" },
		{ "carbon_dioxide", "calcium_ion", "water" }, hidden });
	log.rows.push_back(lab::LoggedReaction{ "Zn(s) + 2 H+(aq) -> Zn2+(aq) + H2(g)", -153900.0, "tube", "", 60000000, { "zinc", "hydrogen_ion" }, { "zinc_ion", "hydrogen" }, lab::Hidden::None });
	return log;
}

} // namespace

TEST_CASE("reactions seen: a page lists each row of the log that takes or makes its substance, newest first, and none other (Stage 1488)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	const lab::ReactionLog log = log_of(lab::Hidden::None, "");
	const std::set<std::string> done;
	CHECK(lab::seen_with(log, "calcium_carbonate", done, table) == std::vector<size_t>{ 1 });
	CHECK(lab::seen_with(log, "carbon_dioxide", done, table) == std::vector<size_t>{ 1 }); // (what it makes: on its page too)
	CHECK(lab::seen_with(log, "hydrogen_ion", done, table) == std::vector<size_t>{ 2, 1 }); // (the newest first)
	CHECK(lab::seen_with(log, "silver_chloride", done, table) == std::vector<size_t>{ 0 });
	CHECK(lab::seen_with(log, "sodium_chloride", done, table).empty()); // (never seen: none)
	CHECK(lab::seen_with(lab::ReactionLog{}, "calcium_carbonate", done, table).empty());
	// a row of an older file (no "takes", "makes"): read from its terms' formulas and phases
	lab::ReactionLog old = log;
	old.rows[1].takes.clear();
	old.rows[1].makes.clear();
	std::vector<std::string> takes, makes;
	lab::species_in(old.rows[1], table, takes, makes);
	CHECK(std::find(takes.begin(), takes.end(), "calcium_carbonate") != takes.end());
	CHECK(std::find(makes.begin(), makes.end(), "carbon_dioxide") != makes.end());
	CHECK(lab::seen_with(old, "calcium_carbonate", done, table) == std::vector<size_t>{ 1 });
}

TEST_CASE("reactions seen: a row of a secret bench is on no page and one hiding its products on what it takes only, until its bench is solved (Stage 1488)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	const std::set<std::string> none, solved{ "puzzle_chalk" };
	const lab::ReactionLog secret = log_of(lab::Hidden::All, "puzzle_chalk"), hiding = log_of(lab::Hidden::Products, "puzzle_chalk");
	CHECK(lab::shown_as(secret.rows[1], none) == lab::Hidden::All);
	CHECK(lab::shown_as(secret.rows[1], solved) == lab::Hidden::None);
	CHECK(lab::seen_with(secret, "calcium_carbonate", none, table).empty());
	CHECK(lab::seen_with(secret, "carbon_dioxide", none, table).empty());
	CHECK(lab::seen_with(secret, "hydrogen_ion", none, table) == std::vector<size_t>{ 2 });
	CHECK(lab::seen_with(hiding, "calcium_carbonate", none, table) == std::vector<size_t>{ 1 });
	CHECK(lab::seen_with(hiding, "carbon_dioxide", none, table).empty()); // (a product's page would name it)
	CHECK(lab::seen_with(hiding, "carbon_dioxide", solved, table) == std::vector<size_t>{ 1 });
	CHECK(lab::seen_with(secret, "carbon_dioxide", solved, table) == std::vector<size_t>{ 1 });
	// the free lab's bench is never solved: its secret row stays so
	const lab::ReactionLog free_secret = log_of(lab::Hidden::All, "");
	CHECK(lab::shown_as(free_secret.rows[1], std::set<std::string>{ "" }) == lab::Hidden::All);
}

TEST_CASE("reactions seen: kept with progress, \"takes\", \"makes\" and \"hidden\" written only where a row has them; an older file is written back as it was (Stage 1488)") {
	const lab::ReactionLog log = log_of(lab::Hidden::Products, "puzzle_chalk");
	const nlohmann::json rows = lab::log_json(log);
	REQUIRE(rows.size() == 3);
	CHECK(rows[1].at("takes") == nlohmann::json{ "calcium_carbonate", "hydrogen_ion" });
	CHECK(rows[1].at("makes") == nlohmann::json{ "carbon_dioxide", "calcium_ion", "water" });
	CHECK(rows[1].at("hidden") == "products");
	CHECK_FALSE(rows[0].contains("hidden"));
	lab::ReactionLog back;
	std::string why;
	REQUIRE_MESSAGE(lab::log_from_json(rows, back, why), why);
	CHECK(back == log);
	// an older file's row: no lists, no "hidden": read with none, and written back as it was
	const nlohmann::json old = nlohmann::json::array({ { { "equation", "A(aq) + B(aq) -> C(s)" }, { "heat_kj_mol", -10.0 }, { "vessel", "cup" }, { "bench", "" }, { "ticks", 0 } } });
	REQUIRE(lab::log_from_json(old, back, why));
	CHECK(back.rows[0].takes.empty());
	CHECK(back.rows[0].hidden == lab::Hidden::None);
	CHECK(lab::log_json(back) == old);
	// "hidden" is "products" or "all"; any other refused
	nlohmann::json bad = rows;
	bad[1]["hidden"] = "some";
	CHECK_FALSE(lab::log_from_json(bad, back, why));
}

TEST_CASE("reactions seen: PG2 fires on a page that lists a row without its substance, misses one, lists one twice or out of order, a secret row, or a hidden row on a product's page (Stage 1488)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	const std::set<std::string> none;
	const lab::ReactionLog log = log_of(lab::Hidden::None, "");
	const auto pg2 = [&](const lab::ReactionLog &l, const char *species, std::vector<size_t> listed) { return lab::check_PG2(l, species, listed, none, table); };
	CHECK(pg2(log, "hydrogen_ion", { 2, 1 }).empty());
	CHECK(pg2(log, "sodium_chloride", {}).empty());
	CHECK(starts(pg2(log, "calcium_carbonate", { 1, 0 }), "PG2")); // (silver's holds no chalk)
	CHECK(starts(pg2(log, "hydrogen_ion", { 2 }), "PG2")); // (one missed)
	CHECK(starts(pg2(log, "hydrogen_ion", { 2, 1, 1 }), "PG2")); // (twice)
	CHECK(starts(pg2(log, "hydrogen_ion", { 1, 2 }), "PG2")); // (the oldest first)
	CHECK(starts(pg2(log, "calcium_carbonate", { 7 }), "PG2")); // (no such row)
	CHECK(starts(pg2(log_of(lab::Hidden::All, "p"), "calcium_carbonate", { 1 }), "PG2")); // (a secret row shown)
	CHECK(starts(pg2(log_of(lab::Hidden::Products, "p"), "carbon_dioxide", { 1 }), "PG2")); // (its product's page)
	CHECK(pg2(log_of(lab::Hidden::Products, "p"), "calcium_carbonate", { 1 }).empty());
}

TEST_CASE("reactions seen: at a person's pace, chalk seen fizzing in acid is then on the page of each substance it takes or makes, and a name in it opens that substance's card and page (Stage 1488)") {
	Hand run(chalk_bench(false, false));
	const nlohmann::json row = run.chalk_row();
	REQUIRE_MESSAGE(row.is_object(), "the chalk's process not logged with what it takes: " << run.logged().dump());
	Hand hand(ACID_ALONE); // (the run's log kept on a quiet bench: the pages as that run's signs logged it)
	keep(hand, run.logged());
	REQUIRE(row.at("makes").is_array());
	REQUIRE_FALSE(row.at("makes").empty());
	CHECK_FALSE(row.contains("hidden"));
	// chalk's page: its reactions' section, the row there, its equation in runs, its heat and where it was first seen
	hand.open_page("calcium_carbonate");
	hand.scroll_to_reactions();
	const std::vector<lab::a11y::Element> rows = hand.reaction_rows();
	REQUIRE(rows.size() == 1);
	const lab::a11y::Element chalk = rows[0];
	CHECK(has(chalk.value, "CaCO3(s) + 2 HCl(aq) -> "));
	CHECK(has(chalk.value, "kJ/mol"));
	CHECK(has(chalk.value, "first seen in flask"));
	const std::string drawn = hand.ui->draw().text;
	CHECK(has(drawn, "REACTIONS YOU HAVE SEEN"));
	CHECK(has(drawn, "CaCO")); // (the formula's runs: "CaCO" and its lowered "3")
	CHECK_FALSE(has(drawn, "none seen yet"));
	CHECK_FALSE(has(drawn, "not kept yet"));
	// what it takes and makes, each other substance a name; the page's own substance not one (it is this page)
	const std::vector<std::string> names = hand.names_in(chalk);
	CHECK(std::find(names.begin(), names.end(), "calcium_carbonate") == names.end());
	for (const nlohmann::json &m : row.at("makes")) {
		CHECK_MESSAGE(std::find(names.begin(), names.end(), m.get<std::string>()) != names.end(), m.get<std::string>());
	}
	// a product's name rested on: its card; "open the page" on it: that substance's page lists the same row
	const std::string product = row.at("makes")[0].get<std::string>();
	hand.open_by_card("name:" + product, product);
	CHECK(hand.ui->compendium_page() == product);
	hand.scroll_to_reactions();
	const std::vector<lab::a11y::Element> theirs = hand.reaction_rows();
	REQUIRE(theirs.size() == 1);
	CHECK(theirs[0].name == chalk.name); // (one row of the log, the same name on each page)
	CHECK(has(theirs[0].value, "CaCO3(s) + 2 HCl(aq) -> "));
	// (chalk's name is the row's words; its element is the one name:calcium_carbonate of the line that opened this page,
	// the tree keeping one element a name)
	CHECK(has(theirs[0].value, "chalk"));
	CHECK(has(theirs[0].value, "hydrogen ion"));
	// back: chalk's page again, its row where it was
	hand.press("page:back");
	CHECK(hand.ui->compendium_page() == "calcium_carbonate");
}

TEST_CASE("reactions seen: at a person's pace, a substance in no reaction seen says so, and the process not seen is on no page (Stage 1488)") {
	// the acid standing alone: nothing runs, nothing logged
	Hand hand(ACID_ALONE);
	hand.pause(3.0);
	CHECK(hand.logged().empty());
	for (const char *species : { "calcium_carbonate", "hydrogen_ion", "water" }) {
		hand.open_page(species);
		hand.scroll_to_reactions();
		CHECK_MESSAGE(hand.reaction_rows().empty(), species);
		CHECK_MESSAGE(hand.ui->draw().text.find("none seen yet") != std::string::npos, species);
		hand.press("page:back");
	}
	// and on the chalk bench, a substance the process neither takes nor makes: none seen yet
	Hand chalk(chalk_bench(false, false));
	REQUIRE(chalk.chalk_row().is_object());
	chalk.open_page("sodium_chloride");
	chalk.scroll_to_reactions();
	CHECK(chalk.reaction_rows().empty());
	CHECK(has(chalk.ui->draw().text, "none seen yet"));
}

TEST_CASE("reactions seen: at a person's pace, a secret bench's process is on no page and its log row names nothing; a bench hiding what forms shows \"?\" on what it takes and nothing on what it makes (Stage 1488)") {
	SUBCASE("secret") {
		Hand hand(chalk_bench(false, true));
		const nlohmann::json row = hand.chalk_row();
		REQUIRE_MESSAGE(row.is_object(), hand.logged().dump());
		CHECK(row.value("hidden", "") == "all");
		const std::string before = hand.ui->draw().text;
		for (const std::string &species : { std::string("calcium_carbonate"), row.at("makes")[0].get<std::string>() }) {
			hand.open_page(species);
			hand.scroll_to_reactions();
			CHECK_MESSAGE(hand.reaction_rows().empty(), species);
			CHECK_MESSAGE(has(hand.ui->draw().text, "none seen yet"), species);
			hand.press("page:back");
		}
		// the notebook's reactions tab: the row says a process ran, and its heat; no formula of it
		hand.press("booknote:clock"); hand.press("notebook"); // (Stage 1712: a page opens in the tables' panel, no longer the notebook: it is opened here, as a person does)
		hand.press("notebook:tab:reactions");
		bool said = false;
		for (const lab::a11y::Element &e : hand.ui->elements()) {
			if (starts(e.name, "notebook:reaction:")) {
				said = true;
				CHECK(starts(e.value, std::string(lab::signs::SECRET_WORDS)));
				for (const std::string &f : TOLD) {
					CHECK_MESSAGE(!has(e.value, f), e.value);
					CHECK_MESSAGE(!has(e.label, f), e.label);
				}
			}
		}
		CHECK(said);
		const std::string after = hand.ui->draw().text;
		for (const std::string &f : TOLD) {
			CHECK_MESSAGE(count(after, f) <= count(before, f), f);
		}
	}
	SUBCASE("products hidden") {
		Hand run(chalk_bench(true, false));
		const nlohmann::json row = run.chalk_row();
		REQUIRE_MESSAGE(row.is_object(), run.logged().dump());
		CHECK(row.value("hidden", "") == "products");
		Hand hand(ACID_ALONE);
		keep(hand, run.logged());
		hand.open_page("calcium_carbonate");
		hand.scroll_to_reactions();
		const std::vector<lab::a11y::Element> rows = hand.reaction_rows();
		REQUIRE(rows.size() == 1);
		CHECK(has(rows[0].value, "CaCO3(s) + 2 HCl(aq) -> ?"));
		for (const std::string &f : PRODUCTS) {
			CHECK_MESSAGE(!has(rows[0].value, f), rows[0].value);
		}
		for (const nlohmann::json &m : row.at("makes")) {
			const std::vector<std::string> names = hand.names_in(rows[0]);
			CHECK_MESSAGE(std::find(names.begin(), names.end(), m.get<std::string>()) == names.end(), m.get<std::string>());
		}
		hand.press("page:back");
		const std::string product = row.at("makes")[0].get<std::string>();
		hand.open_page(product);
		hand.scroll_to_reactions();
		CHECK(hand.reaction_rows().empty());
		CHECK(has(hand.ui->draw().text, "none seen yet"));
	}
}

TEST_CASE("reactions seen: at a person's pace, a row kept from a puzzle hiding what forms is named whole on every page once that puzzle is in progress's done (Stage 1488)") {
	Hand hand(ACID_ALONE);
	std::string why;
	REQUIRE_MESSAGE(hand.ui->set_progress(progress_of("products", "puzzle_chalk", {}), why), why);
	hand.open_page("carbon_dioxide");
	hand.scroll_to_reactions();
	CHECK(hand.reaction_rows().empty()); // (not solved: a product's page names none)
	hand.press("page:back");
	// solved (a save that has it done): the product's page lists it whole, chalk a name in it
	REQUIRE_MESSAGE(hand.ui->set_progress(progress_of("products", "puzzle_chalk", { "puzzle_chalk" }), why), why);
	hand.open_page("carbon_dioxide");
	hand.scroll_to_reactions();
	const std::vector<lab::a11y::Element> rows = hand.reaction_rows();
	REQUIRE(rows.size() == 1);
	CHECK(rows[0].name == "page:reaction:1"); // (the log's second row, by its index: the silver's holds no carbon dioxide)
	CHECK(has(rows[0].value, "-> CO2(g) + CaCl2(aq) + H2O(l)"));
	CHECK(has(rows[0].value, "\u221217.8 kJ/mol"));
	const std::vector<std::string> names = hand.names_in(rows[0]);
	CHECK(std::find(names.begin(), names.end(), "calcium_carbonate") != names.end());
	hand.open_by_card("name:calcium_carbonate", "calcium_carbonate");
	CHECK(hand.ui->compendium_page() == "calcium_carbonate");
}

TEST_CASE("reactions seen: at a person's pace, a reaction seen while its substance's page is open comes in at the section's top and the rows under it ease down, no frame's jump (SM1) (Stage 1488)") {
	Hand hand(CHALK_UNTIPPED);
	// an older row with chalk in it, from progress: chalk's page lists it alone
	std::string why;
	const nlohmann::json older{ { "equation", "CaCO3(s) + CO2(aq) + H2O(l) -> Ca2+(aq) + 2 HCO3-(aq)" }, { "heat_kj_mol", -40.0 }, { "vessel", "jar" }, { "bench", "" },
		{ "ticks", 1000000 }, { "takes", { "calcium_carbonate", "carbon_dioxide_aq", "water" } }, { "makes", { "calcium_ion", "bicarbonate_ion" } } };
	REQUIRE_MESSAGE(hand.ui->set_progress(nlohmann::json{ { "format", "chem-progress/1" }, { "done", nlohmann::json::array() }, { "reactions", { older } } }.dump(), why), why);
	hand.open_page("calcium_carbonate");
	hand.scroll_to_reactions();
	// the older row is followed by what it says (the rows' names are their places: the new one is "reaction:0")
	const auto older_y = [&](float &y) {
		for (const lab::a11y::Element &e : hand.reaction_rows()) {
			if (has(e.value, "CaCO3(s) + CO2(aq) + H2O(l) -> ")) {
				y = e.y;
				return true;
			}
		}
		return false;
	};
	float ry = 0.0f;
	REQUIRE(older_y(ry));
	// the chalk tipped into the acid as the page stays open: the fizz logged, and listed at the top
	REQUIRE_MESSAGE(hand.ui->lab().command(R"({"do": "tip", "from": "jar", "to": "flask", "species": "calcium_carbonate", "g": 2})", why), why);
	std::vector<float> ys{ ry };
	bool listed = false;
	for (int f = 0; f < 240; ++f) {
		hand.frame();
		for (const lab::a11y::Element &e : hand.reaction_rows()) {
			listed = listed || has(e.value, "CaCO3(s) + 2 HCl(aq) -> ");
		}
		float qy = 0.0f;
		if (!older_y(qy)) {
			if (listed) {
				break; // (eased down out of the view's foot: watched while wholly shown)
			}
			continue;
		}
		ys.push_back(qy);
	}
	MESSAGE("older row's y: ", nlohmann::json(ys).dump());
	CHECK(listed);
	REQUIRE(ys.size() > 5);
	CHECK(ys.back() > ys.front() + 20.0f); // (moved down to make room)
	for (size_t k = 1; k < ys.size(); ++k) {
		CHECK_MESSAGE(std::fabs(ys[k] - ys[k - 1]) <= 10.0f, "a frame's jump of " << std::fabs(ys[k] - ys[k - 1]) << " px at frame " << k);
		CHECK(ys[k] >= ys[k - 1] - 0.01f);
	}
}
