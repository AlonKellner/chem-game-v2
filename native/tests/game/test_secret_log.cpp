// Stage 1514: the notebook's reactions tab keeps a bench's secret (GAME_SPEC §13.29, R-LESSON-2;
// docs/TDD_1514_SECRET_LOG.md). Stage 1173's log logged every running reaction on any bench and its tab wrote the
// equation, so a secret puzzle's substances were named the moment they ran (Stage 1367 hid only the sign). Each row keeps
// what its bench kept from view ("hidden" in progress); until that bench is in progress's "done" the tab shows a secret
// bench's row as SECRET_WORDS and its heat, and a row of a bench hiding its products with "?" for what it makes. Played
// at a person's pace: the notebook and its tab opened by the hand a frame at a time, the rows read from the tree and the
// picture.
#include "lab/a11y.hpp"
#include "lab/lab.hpp"
#include "lab/names.hpp"
#include "lab/reaction_log.hpp"
#include "lab/sign_cards.hpp"
#include "lab/tables.hpp"
#include "lab/text_spans.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace {

const std::string SECRET(lab::signs::SECRET_WORDS);

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

// the lab with the experiments and the puzzles (Stage 1174), as the game opens it
std::unique_ptr<lab::Ui> catalogue_screen() {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [30, 16], "room": {"celsius": 20}, "items": []})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, data_file), why);
	ui->frame(1.0 / 60.0);
	return ui;
}

// Stage 1367's chalk bench: hydrochloric acid with chalk tipped in as it is set out; `hidden` hiding what forms, `secret`
// its vessels secret (no goals: never solved)
std::string chalk_bench(bool hidden, bool secret) {
	return std::string(R"({"format": "chem-bench/2", "grid": [30, 16], "room": {"celsius": 20}, )") + (hidden ? R"("products_hidden": true, )" : "") +
		(secret ? R"("limits": {"secret": true}, )" : "") + R"("items": [
		{"id": "flask", "at": [12, 7], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100,
			"contents": {"water": {"g": 100}, "hydrochloric_acid_aq": {"mol": 0.1}}},
		{"id": "jar", "at": [22, 7], "kind": "vessel", "volume_ml": 100, "wall": "glass", "wall_g": 60, "loss": 0.9,
			"contents": {"calcium_carbonate": {"g": 20, "particles": 20000}}}],
		"setup": [{"do": "tip", "from": "jar", "to": "flask", "species": "calcium_carbonate", "g": 6}]})";
}

std::unique_ptr<lab::Ui> chalk_screen(bool hidden, bool secret) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(chalk_bench(hidden, secret), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	return ui;
}

void must(lab::Ui &ui, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(ui.lab().command(command, why), command << ": " << why);
}

void frames(lab::Ui &ui, int n) {
	for (int f = 0; f < n; ++f) {
		ui.frame(1.0 / 60.0);
	}
}

nlohmann::json logged(lab::Ui &ui) {
	const nlohmann::json p = nlohmann::json::parse(ui.progress());
	return p.contains("reactions") ? p.at("reactions") : nlohmann::json::array();
}

// the cursor carried a frame at a time to a name, then a click (Stage 1173's hand)
struct Hand {
	lab::Ui &ui;
	float x = 960.0f, y = 540.0f;
	void to(const std::string &what) {
		float tx = 0.0f, ty = 0.0f;
		reach::rest_on_pill(ui, what, x, y); // (Stage 779) a control in the clock's menu: its pill first
		REQUIRE_MESSAGE(ui.locate(what, tx, ty), "not on the screen: " << what);
		for (int f = 1; f <= 30; ++f) {
			const float s = static_cast<float>(f) / 30.0f;
			ui.pointer(x + (tx - x) * s, y + (ty - y) * s, false);
			ui.frame(1.0 / 60.0);
		}
		x = tx;
		y = ty;
	}
	void click(const std::string &what) {
		to(what);
		ui.pointer(x, y, true);
		ui.frame(1.0 / 60.0);
		ui.pointer(x, y, false);
		ui.frame(1.0 / 60.0);
	}
	void open_tab() {
		click("notebook");
		click("notebook:tab:reactions");
		frames(ui, 30);
	}
};

// the tab's rows as the tree has them
std::vector<lab::a11y::Element> rows_of(lab::Ui &ui) {
	std::vector<lab::a11y::Element> out;
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name.rfind("notebook:reaction:", 0) == 0) {
			out.push_back(e);
		}
	}
	return out;
}

// the text drawn within a row's box
std::vector<std::string> drawn_in(lab::Ui &ui, const lab::a11y::Element &row) {
	const lab::DrawList &d = ui.draw();
	std::vector<std::string> out;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && c.x >= row.x - 1.0f && c.x <= row.x + row.w + 1.0f && c.y >= row.y - 4.0f && c.y <= row.y + row.h + 4.0f) {
			out.emplace_back(d.text.c_str() + c.first);
		}
	}
	return out;
}

std::string joined(const std::vector<std::string> &parts) {
	std::string out;
	for (const std::string &p : parts) {
		out += (out.empty() ? "" : " ") + p;
	}
	return out;
}

// WORD in TEXT as a word of its own (a puzzle's id, "acid_or_water", is not the word "water")
bool word_in(const std::string &text, const std::string &word) {
	const auto part = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_'; };
	for (size_t at = text.find(word); at != std::string::npos; at = text.find(word, at + 1)) {
		const size_t end = at + word.size();
		if ((at == 0 || !part(text[at - 1])) && (end >= text.size() || !part(text[end]))) {
			return true;
		}
	}
	return false;
}

// the formula pieces an equation's runs draw (each run with a letter: "CaCO", "HCl", "(aq)"); `right_only`: those of
// what it makes that what it takes does not draw too
std::set<std::string> formula_pieces(const std::string &equation, bool right_only, const chem::SpeciesTable &table) {
	const auto pieces = [&](const std::string &side) {
		std::set<std::string> out;
		for (const lab::typeset::Run &r : lab::equation_runs(side, 0xffffffffu, table)) {
			if (std::any_of(r.text.begin(), r.text.end(), [](char c) { return std::isalpha(static_cast<unsigned char>(c)) != 0; })) {
				out.insert(r.text);
			}
		}
		return out;
	};
	const size_t arrow = equation.find(" -> ");
	REQUIRE(arrow != std::string::npos);
	if (!right_only) {
		return pieces(equation);
	}
	std::set<std::string> out;
	const std::set<std::string> left = pieces(equation.substr(0, arrow));
	for (const std::string &p : pieces(equation.substr(arrow + 4))) {
		if (left.count(p) == 0) {
			out.insert(p);
		}
	}
	return out;
}

// the names of species (both, where a substance has both)
std::vector<std::string> names_of(const std::vector<std::string> &species) {
	std::vector<std::string> out;
	for (const std::string &s : species) {
		if (const lab::SubstanceName *n = lab::name_of(s)) {
			for (const std::string *w : { &n->everyday, &n->scientific }) {
				if (!w->empty()) {
					out.push_back(*w);
				}
			}
		}
	}
	return out;
}

// the species a running sign of the lab's takes and makes, by id (as its panel names them)
bool species_running(lab::Ui &ui, const std::string &equation, std::vector<std::string> &takes, std::vector<std::string> &makes) {
	const lab::LabView v = ui.lab().view();
	const chem::SpeciesTable &table = lab::table_of(v.table);
	for (const lab::ItemView &i : v.items) {
		for (const lab::ReactionSign &s : i.reactions) {
			if (s.equation != equation) {
				continue;
			}
			std::vector<int32_t> consumed, formed;
			lab::signs::species_of(s, consumed, formed);
			for (const int32_t sp : consumed) {
				takes.emplace_back(table.species(chem::SpeciesId{ sp }).id);
			}
			for (const int32_t sp : formed) {
				makes.emplace_back(table.species(chem::SpeciesId{ sp }).id);
			}
			return true;
		}
	}
	return false;
}

// frames, and the species each reaction takes and makes as its sign names them in the frame it is logged (a sign's
// equation moves with its rates: read later it may be written otherwise, or have stopped)
struct Seen {
	std::map<std::string, std::pair<std::vector<std::string>, std::vector<std::string>>> of; // by equation: takes, makes
	void frames(lab::Ui &ui, int n) {
		for (int f = 0; f < n; ++f) {
			ui.frame(1.0 / 60.0);
			for (const nlohmann::json &r : logged(ui)) {
				const std::string e = r.at("equation").get<std::string>();
				std::vector<std::string> takes, makes;
				if (of.count(e) == 0 && species_running(ui, e, takes, makes)) {
					of[e] = { takes, makes };
				}
			}
		}
	}
};

// the names a secret tab must not say: those of the species of each logged reaction, but a name the bench's own labels
// already say ("caustic soda, by the drop", "crumbs of chalk": the puzzle tells them)
std::vector<std::string> secret_names(lab::Ui &ui, const Seen &seen) {
	std::vector<std::string> species, out;
	for (const auto &[e, lists] : seen.of) {
		species.insert(species.end(), lists.first.begin(), lists.first.end());
		species.insert(species.end(), lists.second.begin(), lists.second.end());
	}
	const lab::LabView v = ui.lab().view();
	for (const std::string &n : names_of(species)) {
		if (std::none_of(v.items.begin(), v.items.end(), [&](const lab::ItemView &i) { return i.label.find(n) != std::string::npos; })) {
			out.push_back(n);
		}
	}
	return out;
}

// the logged row whose equation begins so
std::string equation_starting(const nlohmann::json &rows, const std::string &start) {
	for (const nlohmann::json &r : rows) {
		if (r.at("equation").get<std::string>().rfind(start, 0) == 0) {
			return r.at("equation").get<std::string>();
		}
	}
	FAIL("no row begins " << start << ": " << rows.dump());
	return {};
}

// every row of the tab: none says an equation of EQUATIONS, draws a formula piece of one, or says or draws one of NAMES;
// one of them says SECRET_WORDS and its heat
void tab_keeps_secret(lab::Ui &ui, const std::vector<std::string> &equations, const std::vector<std::string> &names) {
	const chem::SpeciesTable &table = lab::table_of(ui.lab().view().table);
	std::set<std::string> pieces;
	for (const std::string &e : equations) {
		const std::set<std::string> p = formula_pieces(e, false, table);
		pieces.insert(p.begin(), p.end());
	}
	bool secret = false;
	for (const lab::a11y::Element &row : rows_of(ui)) {
		CAPTURE(row.value);
		for (const std::string &e : equations) {
			CHECK(row.value.find(e) == std::string::npos);
		}
		for (const std::string &n : names) {
			CHECK_MESSAGE(!word_in(row.value, n), "the tree names " << n);
		}
		const std::vector<std::string> drawn = drawn_in(ui, row);
		for (const std::string &t : drawn) {
			CHECK_MESSAGE(pieces.count(t) == 0, "drawn: " << t);
			for (const std::string &n : names) {
				CHECK_MESSAGE(!word_in(t, n), "drawn: " << t);
			}
		}
		if (row.value.rfind(SECRET + "; heat ", 0) == 0 && joined(drawn).find("process runs here") != std::string::npos) {
			secret = true;
		}
	}
	CHECK_MESSAGE(secret, "no row says \"" << SECRET << "\" and its heat");
}

// (Stage 1833) the puzzles that keep only what forms; every other one that hides anything is wholly secret
const std::set<std::string> PRODUCTS_ALONE = { "four_salts" };

// (Stage 1828) a bench that keeps only what forms (products_hidden, not secret): a row of EQUATION says what it takes, "?" for
// what it makes and its heat; nothing of what it makes is said or drawn, by formula or by one of NAMES
void tab_keeps_products(lab::Ui &ui, const std::string &equation, const std::vector<std::string> &names) {
	const chem::SpeciesTable &table = lab::table_of(ui.lab().view().table);
	const std::set<std::string> made = formula_pieces(equation, true, table);
	REQUIRE(!made.empty());
	const std::string kept = equation.substr(0, equation.find(" -> ")) + " -> ?";
	bool found = false;
	for (const lab::a11y::Element &row : rows_of(ui)) {
		CAPTURE(row.value);
		CHECK(row.value.find(equation) == std::string::npos);
		const std::vector<std::string> drawn = drawn_in(ui, row);
		for (const std::string &n : names) {
			CHECK_MESSAGE(!word_in(row.value, n), "the tree names " << n);
		}
		for (const std::string &t : drawn) {
			CHECK_MESSAGE(made.count(t) == 0, "drawn: " << t);
			for (const std::string &n : names) {
				CHECK_MESSAGE(!word_in(t, n), "drawn: " << t);
			}
		}
		found = found || (row.value.rfind(kept + "; heat ", 0) == 0 && joined(drawn).find("?") != std::string::npos);
	}
	CHECK_MESSAGE(found, "no row says \"" << kept << "\" and its heat");
}

// the tab's row of EQUATION, said whole and drawn in its formula runs
void tab_shows(lab::Ui &ui, const std::string &equation) {
	const chem::SpeciesTable &table = lab::table_of(ui.lab().view().table);
	const std::set<std::string> pieces = formula_pieces(equation, false, table);
	bool found = false;
	for (const lab::a11y::Element &row : rows_of(ui)) {
		if (row.value.rfind(equation + "; heat ", 0) != 0) {
			continue;
		}
		found = true;
		const std::vector<std::string> drawn = drawn_in(ui, row);
		CHECK(std::any_of(drawn.begin(), drawn.end(), [&](const std::string &t) { return pieces.count(t) > 0; }));
		CHECK(joined(drawn).find("process runs here") == std::string::npos);
	}
	CHECK_MESSAGE(found, "no row says " << equation);
}

// progress with each of ROWS, and DONE
std::string progress_of(const nlohmann::json &rows, const std::vector<std::string> &done) {
	return nlohmann::json{ { "format", "chem-progress/1" }, { "done", done }, { "reactions", rows } }.dump();
}

void set_progress(lab::Ui &ui, const std::string &progress) {
	std::string why;
	REQUIRE_MESSAGE(ui.set_progress(progress, why), why);
	frames(ui, 2);
}

// the puzzles whose bench hides anything: secret (Stage 1170, 1402) or hiding what forms (Stage 1367)
std::vector<std::string> secret_puzzles() {
	std::vector<std::string> out;
	const nlohmann::json catalogue = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	for (const nlohmann::json &e : catalogue.at("experiments")) {
		const nlohmann::json bench = nlohmann::json::parse(pupil::read("data/" + e.at("bench").get<std::string>()));
		const bool secret = bench.contains("limits") && bench.at("limits").contains("secret") && bench.at("limits").at("secret") != false;
		if (secret || bench.value("products_hidden", false)) {
			out.push_back(e.at("id").get<std::string>());
		}
	}
	return out;
}

const char *const CHALK = "CaCO3(s) + 2 HCl(aq) -> CO2(g) + CaCl2(aq) + H2O(l)";
const char *const SALTPETRE = "KNO3(s) -> K+(aq) + NO3-(aq)"; // (Stage 1900)

} // namespace

TEST_CASE("secret log: a row's \"hidden\" is kept with progress only where it applies, an older file is written back as it was, and another word is refused (Stage 1514)") {
	lab::ReactionLog log;
	log.rows.push_back(lab::LoggedReaction{ "A(s) -> B(g)", -1000.0, "cup", "", 5, {}, {}, lab::Hidden::None });
	log.rows.push_back(lab::LoggedReaction{ "C(s) -> D(g)", std::nullopt, "tube", "sharp_or_deep", 6, {}, {}, lab::Hidden::All });
	log.rows.push_back(lab::LoggedReaction{ "E(s) -> F(g)", -2000.0, "flask", "a_puzzle", 7, {}, {}, lab::Hidden::Products });
	const nlohmann::json j = lab::log_json(log);
	CHECK_FALSE(j[0].contains("hidden"));
	CHECK(j[1].at("hidden") == "all");
	CHECK(j[2].at("hidden") == "products");
	lab::ReactionLog back;
	std::string why;
	REQUIRE_MESSAGE(lab::log_from_json(j, back, why), why);
	CHECK(back == log);
	// an older file: no "hidden", read as none and written back as it was
	const nlohmann::json old = nlohmann::json::parse(R"j([{"equation": "A(s) -> B(g)", "heat_kj_mol": -1.0, "vessel": "cup", "bench": "acid_or_water", "ticks": 5}])j");
	lab::ReactionLog older;
	REQUIRE_MESSAGE(lab::log_from_json(old, older, why), why);
	CHECK(older.rows.at(0).hidden == lab::Hidden::None);
	CHECK(lab::log_json(older) == old);
	// through the screen (a bare bench: nothing running), an older progress file is given back as it was
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const std::string older_progress = progress_of(old, {});
	set_progress(*ui, older_progress);
	CHECK(nlohmann::json::parse(ui->progress()).at("reactions") == old);
	// another word refused, naming the field
	nlohmann::json bad = j;
	bad[1]["hidden"] = "some";
	CHECK_FALSE(lab::log_from_json(bad, back, why));
	CHECK(why.find("hidden") != std::string::npos);
	// what a row shows: its own, until its bench is done; the free lab ("") never is
	const std::set<std::string> none, solved{ "sharp_or_deep", "a_puzzle", "" };
	CHECK(lab::shown_as(log.rows[1], none) == lab::Hidden::All);
	CHECK(lab::shown_as(log.rows[1], solved) == lab::Hidden::None);
	CHECK(lab::shown_as(log.rows[2], solved) == lab::Hidden::None);
	lab::LoggedReaction free_lab = log.rows[1];
	free_lab.bench = "";
	CHECK(lab::shown_as(free_lab, solved) == lab::Hidden::All);
}

TEST_CASE("secret log: at a person's pace: on each puzzle that hides anything, the reactions tab names nothing of a reaction run there until the puzzle is done, then names it whole (Stage 1514)") {
	const std::vector<std::string> puzzles = secret_puzzles();
	MESSAGE("puzzles that hide: ", nlohmann::json(puzzles).dump());
	CHECK(puzzles.size() >= 8); // (2026-12-25: 18, 27, 37, 38, 41, 44, 45, 52)
	for (const std::string &id : puzzles) {
		CAPTURE(id);
		std::unique_ptr<lab::Ui> ui = catalogue_screen();
		std::string why;
		REQUIRE_MESSAGE(ui->choose(id, why), why);
		frames(*ui, 2);
		const bool whole = ui->lab().view().secret; // (Stage 1828) else what forms alone is kept: 58, four_salts, the first of its kind
		REQUIRE((whole || ui->lab().view().products_hidden));
		// (Stage 1833) which ones keep what forms alone is written here: a wholly secret one that turns to that fails, and takes no milder branch
		REQUIRE_MESSAGE(whole == (PRODUCTS_ALONE.count(id) == 0), id);
		// a row of this puzzle's in progress, as an earlier visit logged it
		set_progress(*ui, progress_of(nlohmann::json::array({ { { "equation", CHALK }, { "heat_kj_mol", -17.8 }, { "vessel", "cup" }, { "bench", id }, { "ticks", 60000000 }, { "hidden", whole ? "all" : "products" } } }), {}));
		Hand hand{ *ui };
		hand.open_tab();
		// one row, the seeded chalk one; 41's bench (Stage 1528) stands an ice bath that logs its own two rows besides
		MESSAGE(id, ": rows ", logged(*ui).dump());
		if (id == "four_clear_cups") {
			const lab::LabView lv = ui->lab().view();
			for (const lab::ItemView &it : lv.items) {
				if (it.id != "ice bath" && it.label != "ice bath") {
					continue;
				}
				std::string said = it.id + ":";
				for (const lab::ReactionSign &r : it.reactions) {
					said += " [" + r.equation + (r.running ? " RUN" : "") + "]";
				}
				said += " untold:";
				for (const lab::ReactionSign::Change &c : it.untold) {
					said += " " + std::string(lab::builtin_table().species(chem::SpeciesId{ c.species }).id) + "=" + ([&] { char t[32]; std::snprintf(t, sizeof t, "%.3g", c.mol_s); return std::string(t); })();
				}
				MESSAGE(said);
			}
		}
		// one row, the seeded chalk one; 41's bench (Stage 1528) stands an ice bath that logs its water freezing beside it.
		// Stage 1531: the bath's other row (its steam condensing, half a micromole a second, under a fiftieth of the freezing
		// in both amount and heat) is not told: two rows, not
		// three
		// (Stage 779) the hand's rest on the clock's pill before the notebook (0.8 s) reads the log later, by when the
		// bath may have logged its steam's row too (Watch: whether it should is asked of Year1): exactly one row the
		// chalk's, every other row the ice bath's own, its freezing among them; the no-name checks as they were
		// (Stage 1755) 41's bath holds as much water as ice since Stage 1752 (the inbox, q1988): it melts from the
		// first moment, where before (600 g of ice in 200 g) its log said water froze in it. Its row is that melting, once
		{
			const nlohmann::json rows = logged(*ui);
			// (Stage 1900) 23a's cloudy water opens a little short of full of saltpetre, so some dissolves from the first
			// moment: that row, once, is its bench's own, and is as secret as the chalk's (below)
			// (Stage 1975) 30a's jug of ice: its steam condenses and freezes on the ice from the first moment, as 41's bath's
			// did: rows of water alone, in the jug, the bench's own, and as secret as the chalk's (below)
			const std::set<std::string> of_water{ "H2O(l) -> H2O(s)", "H2O(s) -> H2O(l)", "H2O(g) -> H2O(l)" };
			int chalk = 0, bath = 0, freezing = 0, melting = 0, saltpetre = 0, jug = 0;
			for (const nlohmann::json &r : rows) {
				chalk += r.at("equation") == CHALK ? 1 : 0;
				bath += r.at("vessel") == "ice bath" ? 1 : 0;
				freezing += r.at("vessel") == "ice bath" && r.at("equation") == "H2O(l) -> H2O(s)" ? 1 : 0;
				melting += r.at("vessel") == "ice bath" && r.at("equation") == "H2O(s) -> H2O(l)" ? 1 : 0;
				jug += r.at("vessel") == "ice" && of_water.count(r.at("equation").get<std::string>()) != 0 ? 1 : 0;
				saltpetre += r.at("vessel") == "cloudy water" && r.at("equation") == SALTPETRE ? 1 : 0;
			}
			REQUIRE(chalk == 1);
			CHECK(saltpetre == (id == "white_and_white" ? 1 : 0));
			REQUIRE(static_cast<size_t>(chalk + bath + saltpetre + jug) == rows.size());
			REQUIRE(rows_of(*ui).size() == rows.size());
			CHECK(melting == (id == "four_clear_cups" ? 1 : 0));
			CHECK(freezing == 0);
			CHECK((id == "ice_can_tell" || jug == 0));
			CHECK((id == "four_clear_cups" || bath == 0));
		}
		if (whole) {
			tab_keeps_secret(*ui, { CHALK }, names_of({ "calcium_carbonate", "carbon_dioxide", "calcium_chloride_aq", "calcium_ion", "hydrogen_ion" }));
			if (id == "white_and_white") {
				tab_keeps_secret(*ui, { SALTPETRE }, names_of({ "potassium_nitrate", "potassium_ion", "nitrate_ion" }));
			}
			if (id == "ice_can_tell") {
				tab_keeps_secret(*ui, { "H2O(l) -> H2O(s)", "H2O(g) -> H2O(l)" }, {}); // (the jug is named "ice" on its label: its rows' equations are kept)
			}
		} else {
			tab_keeps_products(*ui, CHALK, names_of({ "carbon_dioxide", "calcium_chloride_aq", "calcium_ion" }));
		}
		for (const lab::a11y::Element &row : rows_of(*ui)) {
			CHECK(row.value.find("kJ/mol") != std::string::npos); // (its heat told)
		}
		// the puzzle done: the same row named whole
		set_progress(*ui, progress_of(logged(*ui), { id }));
		frames(*ui, 30);
		tab_shows(*ui, CHALK);
		CHECK(logged(*ui).at(0).at("hidden") == (whole ? "all" : "products")); // (kept as it was seen: only what it shows has changed)
	}
}

TEST_CASE("secret log: at a person's pace: chalk tipped into acid on a secret puzzle is logged as hidden, the tab names none of its substances, and once the puzzle is done it names them (Stage 1514)") {
	// the puzzles with chalk and an acid cup (37, 38, 41, 52); the others' moves log what they log, each checked the same
	struct Move {
		const char *puzzle, *command, *vessel;
	};
	const Move moves[] = {
		{ "acid_or_water", R"({"do": "tip", "from": "chalk", "to": "c2", "species": "calcium_carbonate", "g": 0.3})", "c2" },
		{ "acid_water_base", R"({"do": "tip", "from": "chalk", "to": "c3", "species": "calcium_carbonate", "g": 0.3})", "c3" },
		{ "four_clear_cups", R"({"do": "tip", "from": "chalk", "to": "cup_a", "species": "calcium_carbonate", "g": 0.3})", "cup_a" },
		{ "sharp_or_deep", R"({"do": "tip", "from": "chalk", "to": "cup_a", "species": "calcium_carbonate", "g": 0.5})", "cup_a" },
		{ "one_dye_a_little_base", R"({"do": "pour", "from": "dropper", "to": "cup_2", "ml": 2})", "" },
		{ "two_dyes", R"({"do": "pour", "from": "c2", "to": "c3", "ml": 10})", "" },
		{ "sooner_or_later", R"({"do": "pour", "from": "soda", "to": "cup_2", "ml": 2})", "" },
		{ "hold_salt", R"({"do": "pour", "from": "cup_1", "to": "cup_2", "ml": 5})", "" },
		{ "heavier_for_size", R"({"do": "tip", "from": "lump_3", "to": "cylinder", "species": "aluminium", "all": true})", "" },
	};
	for (const Move &m : moves) {
		const std::string id = m.puzzle;
		CAPTURE(id);
		std::unique_ptr<lab::Ui> ui = catalogue_screen();
		std::string why;
		REQUIRE_MESSAGE(ui->choose(id, why), why);
		frames(*ui, 2);
		must(*ui, m.command);
		Seen seen;
		seen.frames(*ui, 90);
		const nlohmann::json rows = logged(*ui);
		MESSAGE(id, ": logged ", rows.dump());
		if (std::string(m.vessel).empty() && rows.empty()) {
			continue; // (nothing runs there: nothing to keep)
		}
		REQUIRE_FALSE(rows.empty());
		for (const nlohmann::json &r : rows) {
			CHECK(r.at("bench") == id);
			CHECK(r.at("hidden") == "all");
		}
		std::vector<std::string> equations;
		for (const nlohmann::json &r : rows) {
			equations.push_back(r.at("equation").get<std::string>());
		}
		const std::string equation = std::string(m.vessel).empty() ? equations.front() : equation_starting(rows, "CaCO3(s) + ");
		const std::vector<std::string> names = secret_names(*ui, seen);
		MESSAGE(id, ": names kept: ", nlohmann::json(names).dump());
		if (!std::string(m.vessel).empty()) {
			CHECK_FALSE(names.empty()); // (the chalk still fizzing: its substances named by its sign)
		}
		Hand hand{ *ui };
		hand.open_tab();
		tab_keeps_secret(*ui, equations, names);
		set_progress(*ui, progress_of(logged(*ui), { id }));
		frames(*ui, 30);
		tab_shows(*ui, equation);
	}
}

TEST_CASE("secret log: at a person's pace: the free lab's secret bench is never done, so its row stays secret, and the same reaction seen on an open bench names it (Stage 1514)") {
	std::unique_ptr<lab::Ui> ui = chalk_screen(false, true);
	Seen seen;
	seen.frames(*ui, 90);
	nlohmann::json rows = logged(*ui);
	REQUIRE(rows.size() >= 1);
	const std::string equation = equation_starting(rows, "CaCO3(s) + ");
	for (const nlohmann::json &r : rows) {
		CHECK(r.at("bench") == "");
		CHECK(r.at("hidden") == "all");
	}
	const std::vector<std::string> names = secret_names(*ui, seen);
	REQUIRE_FALSE(names.empty());
	// every puzzle done, and "" too: the free lab's bench is never solved
	std::vector<std::string> done = secret_puzzles();
	done.push_back("");
	set_progress(*ui, progress_of(rows, done));
	Hand hand{ *ui };
	hand.open_tab();
	tab_keeps_secret(*ui, { equation }, names);
	// the same progress on an open bench where the chalk runs: the row lowered, named whole, its "hidden" gone
	const std::string kept = ui->progress();
	std::unique_ptr<lab::Ui> open = chalk_screen(false, false);
	set_progress(*open, kept);
	frames(*open, 90);
	rows = logged(*open);
	const auto row = std::find_if(rows.begin(), rows.end(), [&](const nlohmann::json &r) { return r.at("equation") == equation; });
	REQUIRE(row != rows.end());
	CHECK_FALSE(row->contains("hidden"));
	CHECK(row->at("bench") == ""); // (first seen where it was)
	Hand other{ *open };
	other.open_tab();
	tab_shows(*open, equation);
}

TEST_CASE("secret log: at a person's pace: a bench hiding its products shows what a reaction takes and \"?\" for what it makes, until it is seen where they are shown (Stage 1514)") {
	std::unique_ptr<lab::Ui> ui = chalk_screen(true, false);
	Seen seen;
	seen.frames(*ui, 90);
	nlohmann::json rows = logged(*ui);
	REQUIRE(rows.size() >= 1);
	const std::string equation = equation_starting(rows, "CaCO3(s) + ");
	for (const nlohmann::json &r : rows) {
		CHECK(r.at("hidden") == "products");
	}
	REQUIRE_MESSAGE(seen.of.count(equation) > 0, "the chalk's sign not read as it was logged");
	const std::vector<std::string> &takes = seen.of.at(equation).first, &makes = seen.of.at(equation).second;
	REQUIRE_FALSE(takes.empty());
	REQUIRE_FALSE(makes.empty());
	Hand hand{ *ui };
	hand.open_tab();
	const std::string left = equation.substr(0, equation.find(" -> "));
	const std::set<std::string> products = formula_pieces(equation, true, lab::table_of(ui->lab().view().table));
	REQUIRE_FALSE(products.empty());
	std::vector<std::string> taken_names = names_of(takes), made_names = names_of(makes);
	bool row_seen = false;
	for (const lab::a11y::Element &row : rows_of(*ui)) {
		if (row.value.rfind(left + " -> ?; heat ", 0) != 0) {
			continue;
		}
		row_seen = true;
		for (const std::string &n : made_names) {
			if (std::find(taken_names.begin(), taken_names.end(), n) == taken_names.end()) {
				CHECK_MESSAGE(!word_in(row.value, n), "the tree names " << n);
			}
		}
		const std::vector<std::string> drawn = drawn_in(*ui, row);
		CHECK(std::find(drawn.begin(), drawn.end(), "?") != drawn.end());
		for (const std::string &t : drawn) {
			CHECK_MESSAGE(products.count(t) == 0, "drawn: " << t);
		}
		CHECK_MESSAGE(std::any_of(drawn.begin(), drawn.end(), [](const std::string &t) { return t == "CaCO"; }), "drawn: " << joined(drawn)); // (what it takes is shown)
	}
	CHECK_MESSAGE(row_seen, "no row says \"" << left << " -> ?\"");
	// the free lab is never done: the products stay "?"; seen on a bench that shows them, the row is whole
	const std::string kept = ui->progress();
	std::unique_ptr<lab::Ui> open = chalk_screen(false, false);
	set_progress(*open, kept);
	frames(*open, 90);
	rows = logged(*open);
	const auto row = std::find_if(rows.begin(), rows.end(), [&](const nlohmann::json &r) { return r.at("equation") == equation; });
	REQUIRE(row != rows.end());
	CHECK_FALSE(row->contains("hidden"));
	Hand other{ *open };
	other.open_tab();
	tab_shows(*open, equation);
}

TEST_CASE("secret log: LG1 holds a row's height and top, and fires on a row that jumps (Stage 1488)") {
	const double frame = 1.0 / 60.0;
	CHECK(lab::check_LG1(std::vector<float>{ 40.0f, 43.0f, 47.0f, 52.0f, 52.0f }, frame).empty());
	CHECK(lab::check_LG1(std::vector<float>{ 40.0f, 40.0f, 62.0f }, frame).rfind("LG1", 0) == 0); // (at once)
	CHECK(lab::check_LG1(std::vector<float>{ 62.0f, 62.0f, 40.0f }, frame).rfind("LG1", 0) == 0); // (and back at once)
	CHECK(lab::check_LG1(std::vector<float>{ 40.0f, std::nanf("") }, frame).rfind("LG1", 0) == 0);
}

TEST_CASE("secret log: at a person's pace: a puzzle solved with the reactions tab open: each row's height and top ease to what its words need, no frame's jump (LG1) (Stage 1488)") {
	// a row's words become its equation as its puzzle is solved: a long one (two lines) for the one line of the secret words
	const std::string longer = "Ca2+(aq) + 2 HCO3-(aq) + 46 CO2(aq) + 2 H+(aq) + 3 Cl-(aq) -> 48 CO2(g) + CaCO3(s) + H2O(l) + CaCl2(aq)";
	for (const std::string id : { "sharp_or_deep", "acid_water_base" }) {
		CAPTURE(id);
		std::unique_ptr<lab::Ui> ui = catalogue_screen();
		std::string why;
		REQUIRE_MESSAGE(ui->choose(id, why), why);
		frames(*ui, 2);
		nlohmann::json rows = nlohmann::json::array();
		for (const char *vessel : { "cup", "tube" }) {
			rows.push_back({ { "equation", longer }, { "heat_kj_mol", -17.8 }, { "vessel", vessel }, { "bench", id }, { "ticks", 60000000 }, { "hidden", "all" } });
		}
		set_progress(*ui, progress_of(rows, {}));
		Hand hand{ *ui };
		hand.open_tab();
		const std::vector<lab::a11y::Element> before = rows_of(*ui);
		REQUIRE_FALSE(before.empty());
		// solved, with the tab open (the same rows kept: their words now the equation's)
		set_progress(*ui, progress_of(logged(*ui), { id }));
		// each row's height and top frame by frame, a stretch of frames it is in the tree (a row not wholly in the list is not)
		std::vector<std::vector<std::vector<float>>> heights(2), tops(2); // [row][stretch][frame]
		std::vector<bool> was(2, false);
		const auto note = [&](const std::vector<lab::a11y::Element> &now) {
			for (size_t k = 0; k < 2; ++k) {
				const bool in = k < now.size();
				if (in && !was[k]) {
					heights[k].emplace_back();
					tops[k].emplace_back();
				}
				if (in) {
					heights[k].back().push_back(now[k].h);
					tops[k].back().push_back(now[k].y);
				}
				was[k] = in;
			}
		};
		note(before);
		for (int f = 0; f < 120; ++f) {
			ui->frame(1.0 / 60.0);
			note(rows_of(*ui));
		}
		for (size_t k = 0; k < 2; ++k) {
			CAPTURE(k);
			for (size_t t = 0; t < heights[k].size(); ++t) {
				CHECK_MESSAGE(lab::check_LG1(heights[k][t], 1.0 / 60.0).empty(), lab::check_LG1(heights[k][t], 1.0 / 60.0));
				CHECK_MESSAGE(lab::check_LG1(tops[k][t], 1.0 / 60.0).empty(), lab::check_LG1(tops[k][t], 1.0 / 60.0));
			}
		}
		REQUIRE_FALSE(heights[0].empty());
		MESSAGE(id, ": row 0's height ", heights[0].front().front(), " -> ", heights[0].back().back(), "; stretches ", heights[0].size(), " and ", heights[1].size());
		CHECK(heights[0].front().size() > 20u); // (the ease takes frames, in the tree all the while)
		CHECK(heights[0].back().back() > heights[0].front().front() + 10.0f); // (it did change: the test is of an ease, not of nothing)
		for (const lab::a11y::Element &row : rows_of(*ui)) {
			CHECK_MESSAGE(row.value.find(longer) != std::string::npos, row.value);
		}
	}
}

TEST_CASE("secret log: puzzle 41's log holds the chalk's row and the bath's freezing and melting, never its steam, at every second from 1 to 20 (Stage 1542)") {
	// (the ice bath's steam condensing was told from 3 s to 6 s as its freezing turned to melting: a row for those seconds only;
	// read from the log, no hand and no tab, so no moment is the test's. The melting row comes when the melting is told, 15 s)
	std::unique_ptr<lab::Ui> ui = catalogue_screen();
	std::string why;
	REQUIRE_MESSAGE(ui->choose("four_clear_cups", why), why);
	frames(*ui, 2);
	set_progress(*ui, progress_of(nlohmann::json::array({ { { "equation", CHALK }, { "heat_kj_mol", -17.8 }, { "vessel", "cup" }, { "bench", "four_clear_cups" }, { "ticks", 60000000 }, { "hidden", "all" } } }), {}));
	for (int t = 1; t <= 20; ++t) {
		frames(*ui, 60);
		const nlohmann::json rows = logged(*ui);
		MESSAGE("t=", t, ": ", rows.dump());
		CHECK_MESSAGE(rows.dump().find("H2O(g)") == std::string::npos, "t=" << t << ": the steam is told");
		CHECK_MESSAGE((rows.size() >= 2 && rows.size() <= 3), "t=" << t << ": " << rows.size() << " rows");
		if (t <= 10) {
			CHECK_MESSAGE(rows.size() == 2, "t=" << t << ": " << rows.size() << " rows");
		}
	}
}
