// Stage 1277: the compendium's list (GAME_SPEC §13.27; docs/roadmap/COMPENDIUM.md row c; docs/TDD_1277_COMPENDIUM_LIST.md).
// What the player has met (a substance on the bench in a vessel they handled, or named on a card they read; an element
// looked at) is kept with progress; the notebook reference tab's compendium lists it alone, searched by names, formulas
// and labels, filtered by chips, scrolled with no frame's jump, a row pressed pinning its card. Each substance's labels
// follow from stated rules over the species table's facts (LB1). Played at a person's pace: the pointer goes where a hand
// goes, a frame at a time, and finds a thing only where the screen shows it.
#include "chem/species.hpp"
#include "lab/a11y.hpp"
#include "lab/compendium.hpp"
#include "lab/name_cards.hpp"
#include "lab/names.hpp"
#include "lab/tables.hpp"
#include "lab/text_spans.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>
#include "pupil.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace {

using lab::compendium::labels_of;

struct Hand {
	std::unique_ptr<lab::Ui> ui;
	float x = 960.0f, y = 300.0f;
	bool held = false;
	std::vector<lab::Ui::NameCardView> cards;
	std::string watched; // a card whose share each frame records, from the first
	std::vector<float> shares;
	// a bench opened in the free lab (no tutorial): the fizz bench's flask of acid and jar of malachite
	explicit Hand(const std::string &bench = "data/benches/fizz.json") {
		std::string why;
		ui = lab::Ui::open(pupil::read(bench), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		pause(0.5);
	}
	void frame() {
		ui->pointer(x, y, held);
		ui->frame(1.0 / 60.0);
		ui->draw();
		cards = ui->name_cards();
		if (!watched.empty()) {
			const lab::Ui::NameCardView *c = card(watched);
			shares.push_back(c == nullptr ? 0.0f : c->share);
		}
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
	void click() { // (each frame of it a frame of the hand's: a card watched is watched through it)
		held = true;
		frame();
		held = false;
		frame();
	}
	bool seen(const std::string &what, float &px, float &py) const {
		return ui->locate(what, px, py) && px >= 0.0f && px < 1920.0f && py >= 0.0f && py < 1080.0f;
	}
	// to a thing where the screen shows it, and a click on it (a person's reach, a moment's rest)
	void press(const std::string &what) {
		float px = 0.0f, py = 0.0f;
		if (!seen(what, px, py) && seen("booknote:clock", px, py)) { // (Stage 779) the notebook's button in the clock's menu: the hand by its pill first
			glide(px, py, 0.4);
			pause(0.2);
		}
		REQUIRE_MESSAGE(seen(what, px, py), what << " not on the screen");
		glide(px, py, 0.4);
		pause(0.1);
		REQUIRE_MESSAGE(ui->name_at(x, y) == what, "at " << what << ": " << ui->name_at(x, y));
		click();
		pause(0.2);
	}
	void type(const std::string &text) {
		for (const char c : text) {
			ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
			pause(0.15); // (a person's typing: some seven keys a second)
		}
	}
	bool drawn(const std::string &text) {
		const lab::DrawList &list = ui->draw();
		return list.text.find(text) != std::string::npos;
	}
	void open_compendium() {
		press("notebook");
		press("notebook:tab:reference");
		press("notebook:ref:compendium");
	}
	const lab::Ui::NameCardView *card(const std::string &name) const {
		for (const lab::Ui::NameCardView &c : cards) {
			if (c.name == name) {
				return &c;
			}
		}
		return nullptr;
	}
	// the rows on the screen now (all of each within the list)
	std::vector<std::string> rows_seen() const {
		std::vector<std::string> out;
		for (const std::string &s : ui->compendium_rows()) {
			float px = 0.0f, py = 0.0f;
			if (seen("compendium:" + s, px, py)) {
				out.push_back(s);
			}
		}
		return out;
	}
	void remember(const std::vector<std::string> &met) {
		std::string why;
		REQUIRE_MESSAGE(ui->set_progress(nlohmann::json{ { "format", "chem-progress/1" }, { "done", nlohmann::json::array() }, { "met", met } }.dump(), why), why);
	}
};

// many substances met, for a list that scrolls
std::vector<std::string> many() {
	return { "sodium_chloride", "sodium_chloride_aq", "copper_sulfate_pentahydrate", "copper_sulfate", "malachite", "water", "hydrochloric_acid_aq", "sodium_hydroxide_aq",
		"calcium_carbonate", "copper_oxide", "carbon_dioxide", "oxygen", "nitrogen", "hydrogen", "copper", "zinc", "magnesium", "iron", "silver_chloride", "barium_sulfate",
		"acetic_acid_aq", "ammonia_aq", "ethanol", "iodine", "chlorine", "helium", "sodium_bicarbonate", "sodium_carbonate", "potassium_nitrate", "calcium_hydroxide",
		"hydroxide_ion", "hydrogen_ion", "sulfate_ion", "chloride_ion", "sodium_ion", "copper_ion" };
}

} // namespace

TEST_CASE("compendium: each label is a stated rule's over the table's own facts, as the chemistry has it (Stage 1277)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	const auto has = [&](const char *species, std::vector<std::string> want) {
		const std::vector<std::string> got = labels_of(table, species);
		for (const std::string &w : want) {
			CHECK_MESSAGE(std::find(got.begin(), got.end(), w) != got.end(), species << " lacks " << w);
		}
	};
	const auto lacks = [&](const char *species, std::vector<std::string> not_want) {
		const std::vector<std::string> got = labels_of(table, species);
		for (const std::string &w : not_want) {
			CHECK_MESSAGE(std::find(got.begin(), got.end(), w) == got.end(), species << " has " << w);
		}
	};
	has("sulfuric_acid_aq", { "acid" });
	has("hydrochloric_acid_aq", { "acid" });
	has("acetic_acid_aq", { "acid" });
	has("acetate_ion", { "base", "ion", "anion" });
	has("ammonia_aq", { "base" });
	has("ammonium_ion", { "acid", "ion", "cation" });
	has("hydroxide_ion", { "base", "ion", "anion" });
	has("sodium_hydroxide_aq", { "base", "hydroxide" });
	has("sodium_chloride", { "salt" });
	has("sodium_chloride_aq", { "salt" });
	has("calcium_carbonate", { "salt" });
	has("silver_chloride", { "salt" });
	has("copper_sulfate_pentahydrate", { "salt", "hydrate" });
	has("potassium_alum", { "salt", "hydrate" });
	has("calcium_hydroxide", { "hydroxide" });
	has("copper_oxide", { "oxide" });
	has("carbon_dioxide", { "oxide" });
	has("copper", { "element" });
	has("magnesium", { "element", "alkaline earth metal" });
	has("chlorine", { "element", "halogen" });
	has("helium", { "element", "noble gas" });
	lacks("sodium_chloride", { "acid", "base", "hydroxide", "ion", "element" });
	lacks("sodium_chloride_aq", { "acid", "base" });
	lacks("calcium_hydroxide", { "salt" });
	lacks("water", { "oxide", "acid", "base", "salt" });
	lacks("hydrochloric_acid_aq", { "salt" });
	lacks("copper", { "alkali metal", "halogen" });
	lacks("chloride_ion", { "halogen", "element" });
	lacks("sodium_ion", { "acid", "base" }); // (NaOH(aq) is its ions together: no conjugate pair of Na+)
	CHECK(labels_of(table, "no_such_species").empty());
	// every label is one of the file's rules, in its order
	std::vector<std::string> order;
	for (const lab::compendium::LabelRule &r : lab::compendium::label_rules()) {
		CHECK_FALSE(r.rule.empty());
		order.push_back(r.id);
	}
	for (int s = 0; s < table.species_count(); ++s) {
		const std::vector<std::string> got = labels_of(table, table.species(chem::SpeciesId{ s }).id);
		size_t at = 0;
		for (const std::string &l : got) {
			const auto it = std::find(order.begin(), order.end(), l);
			REQUIRE(it != order.end());
			CHECK(static_cast<size_t>(it - order.begin()) >= at);
			at = static_cast<size_t>(it - order.begin());
		}
	}
}

TEST_CASE("compendium: the labels' gate: every substance's labels follow from the rules read again from data/species.json, and every substance of a puzzle or an experiment has one, but a listed few (Stage 1277)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	const nlohmann::json species = nlohmann::json::parse(pupil::read("data/species.json"));
	// the rules that read the formula alone, read again here from the file, not the table: ion (a charge), element (one
	// element, none), oxide (oxygen and one other, not hydrogen), hydrate (water after a dot)
	std::vector<std::pair<std::string, std::vector<std::string>>> shown;
	for (const nlohmann::json &s : species.at("species")) {
		const std::string id = s.at("id").get<std::string>(), formula = s.at("formula").get<std::string>();
		const std::vector<std::string> got = labels_of(table, id);
		const auto in = [&](const char *l) { return std::find(got.begin(), got.end(), l) != got.end(); };
		const size_t sign = formula.find_last_of("+-");
		const bool charged = sign != std::string::npos && sign + 1 < formula.size() && std::isdigit(static_cast<unsigned char>(formula[sign + 1])) != 0;
		const std::vector<std::string> elements = lab::elements_in(formula);
		CHECK_MESSAGE(in("ion") == charged, id);
		CHECK_MESSAGE(in("element") == (!charged && elements.size() == 1), id);
		const bool oxygen = std::find(elements.begin(), elements.end(), "O") != elements.end(), hydrogen = std::find(elements.begin(), elements.end(), "H") != elements.end();
		CHECK_MESSAGE(in("oxide") == (!charged && elements.size() == 2 && oxygen && !hydrogen), id);
		const size_t dot = formula.rfind('.');
		CHECK_MESSAGE(in("hydrate") == (dot != std::string::npos && formula.ends_with("H2O")), id);
		const bool pair = in("acid") || in("base");
		CHECK_MESSAGE((!pair || s.at("phase") == "aq"), id); // (a Brønsted pair is the solution's)
		shown.emplace_back(id, got);
	}
	CHECK(lab::compendium::check_LB1(table, shown).empty());
	// every substance a puzzle's or an experiment's bench holds has a label, but these, for which no rule can be stated from
	// the table's facts: water and ice, hydrogen peroxide, and the compounds of carbon that only a structure would call
	// organic (row e's, docs/TDD_1277_COMPENDIUM_LIST.md); and three main brought in whose anion is none of the solution
	// model's ions, so no rule states their salt: potassium chlorate, kaolinite (a silicate) and pink rock salt (one solid
	// standing for salt with a trace of iron oxide)
	const std::set<std::string> none{ "water", "ice", "hydrogen_peroxide_aq", "potassium_chlorate", "kaolinite", "pink_rock_salt", "acetone", "cyclohexane", "dodecane", "ethanol", "haemoglobin", "nylon_66", "pet", "pmma", "polyethylene",
		"polypropylene", "polystyrene", "starch_aq", "sucrose_aq" };
	std::set<std::string> used;
	const auto walk = [&](auto &&self, const nlohmann::json &j) -> void {
		if (j.is_object()) {
			if (j.contains("contents") && j.at("contents").is_object()) {
				for (const auto &[k, v] : j.at("contents").items()) {
					used.insert(k);
				}
			}
			for (const auto &[k, v] : j.items()) {
				self(self, v);
			}
		} else if (j.is_array()) {
			for (const nlohmann::json &v : j) {
				self(self, v);
			}
		}
	};
	for (const char *catalogue : { "data/experiments.json", "data/puzzles.json" }) {
		const nlohmann::json list = nlohmann::json::parse(pupil::read(catalogue)); // (named: a range over a temporary's member dangles)
		for (const nlohmann::json &e : list.at("experiments")) {
			if (e.contains("bench") && e.at("bench").is_string() && e.at("bench").get<std::string>().ends_with(".json")) {
				walk(walk, nlohmann::json::parse(pupil::read("data/" + e.at("bench").get<std::string>())));
			}
		}
	}
	CHECK(used.size() > 50);
	std::vector<std::string> unlabelled;
	for (const std::string &s : used) {
		if (labels_of(table, s).empty() != (none.count(s) != 0)) {
			unlabelled.push_back(s);
		}
	}
	CHECK_MESSAGE(unlabelled.empty(), "labelled but listed, or listed but unlabelled: " << nlohmann::json(unlabelled).dump());
}

TEST_CASE("compendium: LB1 fires on a label no rule gives and on one a rule gives that is missing (Stage 1277)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	using Shown = std::vector<std::pair<std::string, std::vector<std::string>>>;
	CHECK(lab::compendium::check_LB1(table, Shown{ { "sodium_chloride", labels_of(table, "sodium_chloride") } }).empty());
	const Shown wrong{ { "sodium_chloride", { "salt", "acid" } } };
	CHECK(lab::compendium::check_LB1(table, wrong).rfind("LB1", 0) == 0);
	const Shown missing{ { "copper_sulfate_pentahydrate", { "salt" } } };
	CHECK(lab::compendium::check_LB1(table, missing).rfind("LB1", 0) == 0);
	// and the list's own rows show the rules' labels
	std::set<std::string> met;
	for (const std::string &s : many()) {
		met.insert(s);
	}
	Shown rows;
	for (const lab::compendium::Row &r : lab::compendium::rows(table, met)) {
		rows.emplace_back(r.species, r.labels);
	}
	CHECK(rows.size() == met.size());
	CHECK(lab::compendium::check_LB1(table, rows).empty());
	// (Stage 1581, review) and the compounds' list's rows, as it shows them: a row has the labels of any species of its substance
	std::set<std::string> more = met;
	for (const char *s : { "ammonia", "ammonia_aq", "hydrogen_chloride", "hydrochloric_acid_aq", "water", "ice", "steam", "copper_ion" }) {
		more.insert(s);
	}
	std::vector<lab::compendium::Row> shown = lab::compendium::compound_rows(table, more, {}, 0, {}, true);
	CHECK(shown.size() > 8);
	CHECK(lab::compendium::check_LB1_rows(table, shown).empty());
	// it fires on a label no rule gives any of the substance's species, and on one they give that is missing
	const auto ammonia = std::find_if(shown.begin(), shown.end(), [](const lab::compendium::Row &r) { return r.species == "ammonia"; });
	REQUIRE(ammonia != shown.end());
	CHECK(std::find(ammonia->labels.begin(), ammonia->labels.end(), "base") != ammonia->labels.end()); // (the gas, a base for its solution's sake)
	std::vector<lab::compendium::Row> bad = shown;
	bad[0].labels.push_back("no such label");
	CHECK(lab::compendium::check_LB1_rows(table, bad).rfind("LB1", 0) == 0);
	bad = shown;
	bad[static_cast<size_t>(ammonia - shown.begin())].labels.clear();
	CHECK(lab::compendium::check_LB1_rows(table, bad).rfind("LB1", 0) == 0);
}

TEST_CASE("compendium: progress keeps what was met and looked at, and an older file, without them, still loads as nothing met (Stage 1277)") {
	Hand hand;
	std::string why;
	// an older file: as it was, nothing met
	REQUIRE_MESSAGE(hand.ui->set_progress(R"({"format": "chem-progress/1", "done": ["demo"]})", why), why);
	CHECK(hand.ui->met_substances().empty());
	CHECK(hand.ui->progress() == R"({"done":["demo"],"format":"chem-progress/1"})");
	// a newer one, read back as it was written
	const std::string kept = R"({"done":["demo"],"format":"chem-progress/1","looked":["Cl","Cu"],"looked_new":["Cu"],"met":["malachite","sodium_chloride","unobtainium"]})";
	REQUIRE_MESSAGE(hand.ui->set_progress(kept, why), why);
	CHECK(hand.ui->progress() == kept); // (an id the table has not is kept, as a done one is)
	CHECK(hand.ui->met_substances() == std::vector<std::string>{ "malachite", "sodium_chloride", "unobtainium" });
	CHECK(hand.ui->looked_elements() == std::vector<std::pair<std::string, bool>>{ { "Cl", false }, { "Cu", true } });
	CHECK(hand.ui->compendium_rows() == std::vector<std::string>{ "malachite", "sodium_chloride" }); // (unobtainium: no row)
	// another screen given it: the same
	Hand other;
	REQUIRE_MESSAGE(other.ui->set_progress(hand.ui->progress(), why), why);
	CHECK(other.ui->progress() == kept);
	// one refused changes nothing
	CHECK_FALSE(hand.ui->set_progress(R"({"format": "chem-progress/1", "done": [], "met": [3]})", why));
	CHECK_FALSE(hand.ui->set_progress(R"({"format": "chem-progress/1", "done": [], "looked": "Cu"})", why));
	CHECK(hand.ui->progress() == kept);
	// (Stage 1411, §13.33) a slot is new until it is seen in the periodic table (test_periodic_table.cpp): (Stage 1487) the
	// reference's elements entry shows the table, and opening it sees no slot: a slot is seen by a rest on it
	hand.open_compendium();
	hand.press("notebook:ref:elements");
	hand.pause(0.2);
	CHECK(hand.ui->looked_elements() == std::vector<std::pair<std::string, bool>>{ { "Cl", false }, { "Cu", true } });
	CHECK(hand.ui->progress() == kept);
}

TEST_CASE("compendium: at a person's pace, a substance is met by handling its vessel on the bench and appears in the list; one not met stays hidden (Stage 1277)") {
	Hand hand;
	hand.open_compendium();
	CHECK(hand.drawn("Compounds you have met (0)"));
	CHECK(hand.drawn("substances not yet met stay hidden"));
	CHECK(hand.ui->compendium_rows().empty());
	float px = 0.0f, py = 0.0f;
	CHECK_FALSE(hand.seen("compendium:malachite", px, py)); // (not met: hidden)
	hand.press("notebook:close");
	// the jar handled: picked out by a click on it
	hand.press("item:jar");
	hand.pause(0.3);
	const std::vector<std::string> met = hand.ui->met_substances();
	CHECK(std::find(met.begin(), met.end(), "malachite") != met.end());
	CHECK(std::find(met.begin(), met.end(), "water") == met.end()); // (the flask, not handled: nothing of it met)
	hand.press("notebook");
	hand.pause(0.3);
	REQUIRE_MESSAGE(hand.seen("compendium:malachite", px, py), "malachite's row in the list");
	// (the jar's air is met with it, as its readout tells it: its gases' rows too)
	MESSAGE("met by the jar: " << nlohmann::json(met).dump());
	CHECK(hand.drawn("Compounds you have met (" + std::to_string(hand.ui->compendium_rows().size()) + ")"));
	// (Stage 1581: the list is over substances: an element's simple substance (the jar's air) and an ion are none of its rows)
	CHECK(hand.ui->compendium_rows() == [&] {
		std::vector<std::string> rows;
		for (const lab::compendium::Row &r : lab::compendium::compound_rows(lab::builtin_table(), { met.begin(), met.end() })) {
			rows.push_back(r.species);
		}
		return rows;
	}());
	CHECK(hand.ui->compendium_rows().size() <= met.size());
	CHECK(hand.drawn("malachite"));
	CHECK(hand.drawn("copper(II) carbonate hydroxide"));
	const std::vector<std::string> rows = hand.rows_seen();
	CHECK(std::find(rows.begin(), rows.end(), "malachite") != rows.end());
	CHECK(std::find(rows.begin(), rows.end(), "sulfuric_acid_aq") == rows.end());
	// its name is a name of the screen: resting on it opens its card, beside the notebook, over none of it
	float nx = 0.0f, ny = 0.0f;
	REQUIRE(hand.seen("name:malachite", nx, ny));
	hand.glide(nx, ny, 0.4);
	hand.pause(0.8);
	const lab::Ui::NameCardView *c = hand.card("name:malachite");
	REQUIRE(c != nullptr);
	CHECK(c->share == doctest::Approx(1.0f));
	CHECK(c->x + c->w <= 800.0f + 1.0f); // (the notebook's left edge: the card beside it; Stage 779: the booknotes narrower, the notebook at 800)
	// the elements of its formula looked at by that: new
	const std::vector<std::pair<std::string, bool>> looked = hand.ui->looked_elements();
	CHECK(looked == std::vector<std::pair<std::string, bool>>{ { "C", true }, { "Cu", true }, { "H", true }, { "O", true } });
}

TEST_CASE("compendium: at a person's pace, a name shown on a card opens its card though not met, and reading it meets it (Stage 1277)") {
	Hand hand;
	const chem::SpeciesTable &table = lab::builtin_table();
	hand.ui->show_text(lab::typeset::markup("Some {name:barium_sulfate|barium sulfate} settles.", table), 600.0f, 300.0f, 18.0f, 400.0f);
	hand.pause(0.1);
	CHECK(hand.ui->met_substances().empty());
	float nx = 0.0f, ny = 0.0f;
	REQUIRE(hand.seen("name:barium_sulfate", nx, ny));
	hand.glide(nx, ny, 0.4);
	hand.pause(0.6);
	REQUIRE(hand.card("name:barium_sulfate") != nullptr);
	CHECK(hand.ui->met_substances() == std::vector<std::string>{ "barium_sulfate" });
}

TEST_CASE("compendium: at a person's pace, typing in the search narrows the rows, by name, formula or label, and a chip filters them (Stage 1277)") {
	Hand hand;
	const std::vector<std::string> met = many(); // (one vector: its two iterators are of the same)
	hand.remember(met);
	hand.open_compendium();
	const size_t all = hand.ui->compendium_rows().size();
	CHECK(all == lab::compendium::compound_rows(lab::builtin_table(), { met.begin(), met.end() }).size()); // (Stage 1581: substances; no element's, no ion)
	CHECK(all < met.size());
	hand.press("compendium:search");
	hand.type("salt");
	std::vector<std::string> rows = hand.ui->compendium_rows();
	CHECK(rows.size() < all);
	CHECK(std::find(rows.begin(), rows.end(), "sodium_chloride") != rows.end()); // (table salt, by its name; a salt, by its label)
	CHECK(std::find(rows.begin(), rows.end(), "calcium_carbonate") != rows.end()); // (by its label alone)
	CHECK(std::find(rows.begin(), rows.end(), "water") == rows.end());
	CHECK(hand.rows_seen() == rows); // (each on the screen)
	for (int k = 0; k < 4; ++k) {
		hand.ui->key(lab::Ui::KeyBackspace);
		hand.pause(0.12);
	}
	CHECK(hand.ui->compendium_rows().size() == all);
	hand.type("CuSO4");
	rows = hand.ui->compendium_rows();
	CHECK(std::find(rows.begin(), rows.end(), "copper_sulfate_pentahydrate") != rows.end());
	CHECK(std::find(rows.begin(), rows.end(), "copper_sulfate") != rows.end());
	CHECK(std::find(rows.begin(), rows.end(), "malachite") == rows.end());
	hand.ui->key(lab::Ui::KeyEscape); // (the field emptied)
	hand.pause(0.2);
	CHECK(hand.ui->compendium_rows().size() == all);
	// a chip: the dissolved alone; then a label's chip with it
	hand.press("compendium:filter:only in solution");
	rows = hand.ui->compendium_rows();
	CHECK_FALSE(rows.empty());
	const chem::SpeciesTable &table = lab::builtin_table();
	for (const std::string &s : rows) {
		CHECK_MESSAGE(table.species(table.find(s)).phase == chem::Phase::Aqueous, s);
	}
	hand.press("compendium:label:acid");
	for (const std::string &s : hand.ui->compendium_rows()) {
		const std::vector<std::string> l = labels_of(table, s);
		CHECK_MESSAGE(std::find(l.begin(), l.end(), "acid") != l.end(), s);
	}
	CHECK(hand.ui->compendium_rows().size() < rows.size());
	hand.press("compendium:label:acid"); // (let go)
	hand.press("compendium:filter:all");
	CHECK(hand.ui->compendium_rows().size() == all);
	// (Stage 1581) the "elements" chip is gone (an element's simple substance is the table's); ions are hidden until their chip
	float cx = 0.0f, cy = 0.0f;
	CHECK_FALSE(hand.seen("compendium:filter:elements", cx, cy));
	hand.press("compendium:filter:ions");
	CHECK(hand.ui->compendium_rows().size() > all);
	hand.press("compendium:filter:ions"); // (pressed again, let go)
	CHECK(hand.ui->compendium_rows().size() == all);
}

TEST_CASE("compendium: at a person's pace, the wheel scrolls the rows from where they are, with no frame's jump (SM1), never past either end (Stage 1277)") {
	Hand hand;
	hand.remember(many());
	hand.open_compendium();
	std::vector<std::string> before = hand.rows_seen();
	REQUIRE(before.size() >= 8);
	REQUIRE(before.size() < many().size()); // (more than the list holds: it scrolls)
	CHECK(hand.drawn("more below"));
	const std::string watched = before[before.size() / 2];
	float wx = 0.0f, wy = 0.0f;
	REQUIRE(hand.seen("compendium:" + watched, wx, wy));
	hand.glide(wx + 80.0f, wy, 0.4); // (the pointer over the list, still)
	const float start = wy;
	const lab::View bench = hand.ui->view(); // (Screen's review) the wheel over the page is the page's: the bench's view never moves
	// three notches down, a person's wheel (a notch every tenth of a second): each frame it moves a little
	std::vector<float> ys{ start };
	for (int notch = 0; notch < 3; ++notch) {
		hand.ui->zoom(hand.x, hand.y, 1.0f / 1.1f);
		for (int k = 0; k < 6; ++k) {
			hand.frame();
			float px = 0.0f, py = 0.0f;
			REQUIRE_MESSAGE(hand.seen("compendium:" + watched, px, py), "the watched row left the list");
			ys.push_back(py);
		}
	}
	float px = 0.0f, py = 0.0f;
	for (int k = 0; k < 36; ++k) { // (it settles, still watched each frame)
		hand.frame();
		REQUIRE(hand.seen("compendium:" + watched, px, py));
		ys.push_back(py);
	}
	CHECK(py == doctest::Approx(start - 3.0f * 44.0f)); // (three rows)
	CHECK(hand.ui->view() == bench);
	int moving = 0;
	for (size_t k = 1; k < ys.size(); ++k) {
		CHECK_MESSAGE(std::fabs(ys[k] - ys[k - 1]) <= 10.0f, "a frame's jump of " << std::fabs(ys[k] - ys[k - 1]) << " px at frame " << k);
		CHECK(ys[k] <= ys[k - 1] + 0.01f); // (one way only)
		moving += std::fabs(ys[k] - ys[k - 1]) > 0.01f ? 1 : 0;
	}
	CHECK(moving >= 9);
	// up past the top: it stops at the first row
	for (int notch = 0; notch < 10; ++notch) {
		hand.ui->zoom(hand.x, hand.y, 1.1f);
		hand.pause(0.1);
	}
	hand.pause(0.6);
	CHECK(hand.rows_seen() == before);
	// down past the end: the last row in sight, and none further
	for (int notch = 0; notch < 60; ++notch) {
		hand.ui->zoom(hand.x, hand.y, 1.0f / 1.1f);
		hand.pause(0.05);
	}
	hand.pause(0.8);
	const std::vector<std::string> end = hand.rows_seen();
	REQUIRE_FALSE(end.empty());
	CHECK(end.back() == hand.ui->compendium_rows().back());
	CHECK_FALSE(hand.drawn("more below"));
}

TEST_CASE("compendium: at a person's pace, a press on a row pins its substance's card, faded in (Stage 1277)") {
	Hand hand;
	hand.remember(many());
	hand.open_compendium();
	const std::vector<std::string> seen = hand.rows_seen();
	REQUIRE(seen.size() > 3);
	const std::string pick = seen[2];
	hand.watched = "name:" + pick; // (its share from before the hand comes to the row)
	hand.press("compendium:" + pick);
	hand.pause(0.25);
	const std::vector<float> shares = hand.shares;
	hand.watched.clear();
	const lab::Ui::NameCardView *c = hand.card("name:" + pick);
	REQUIRE_MESSAGE(c != nullptr, "no card for " << pick);
	CHECK(c->pinned);
	CHECK(c->share == doctest::Approx(1.0f));
	const std::string nc1 = lab::cards::check_NC1(shares, 1.0 / 60.0);
	CHECK_MESSAGE(nc1.empty(), nc1);
	// the pointer away to the bench: pinned, it stays
	hand.glide(500.0f, 900.0f, 0.5);
	hand.pause(0.4);
	REQUIRE(hand.card("name:" + pick) != nullptr);
	CHECK(hand.card("name:" + pick)->open);
}

TEST_CASE("compendium: at a person's pace, the page is in the element tree: its search a field, its chips buttons, its rows one stop of Tab whose arrows go row to row and scroll, and Enter pins a row's card (Stage 1277)") {
	Hand hand;
	hand.remember(many());
	hand.open_compendium();
	const std::vector<lab::a11y::Element> tree = hand.ui->elements();
	const auto find = [&](const std::string &name) -> const lab::a11y::Element * {
		for (const lab::a11y::Element &e : tree) {
			if (e.name == name) {
				return &e;
			}
		}
		return nullptr;
	};
	REQUIRE(find("compendium:search") != nullptr);
	CHECK(find("compendium:search")->role == lab::a11y::Role::TextField);
	REQUIRE(find("compendium:filter:all") != nullptr);
	CHECK(find("compendium:filter:all")->role == lab::a11y::Role::Button);
	CHECK((find("compendium:filter:all")->state & lab::a11y::On) != 0);
	const std::vector<std::string> seen = hand.rows_seen();
	REQUIRE_FALSE(seen.empty());
	const lab::a11y::Element *row = find("compendium:" + seen.front());
	REQUIRE(row != nullptr);
	CHECK(row->role == lab::a11y::Role::Row);
	CHECK(row->group == "compendium rows");
	CHECK_FALSE(row->label.empty());
	CHECK(row->value.find(';') != std::string::npos);
	// Tab to the rows
	std::string reached;
	for (int k = 0; k < 400 && !(reached.rfind("compendium:", 0) == 0 && find(reached) != nullptr && find(reached)->role == lab::a11y::Role::Row); ++k) {
		hand.ui->key(lab::Ui::KeyTab);
		hand.pause(0.05);
		reached = hand.ui->focused();
	}
	REQUIRE_MESSAGE(reached.rfind("compendium:", 0) == 0, "Tab never came to a row: " << reached);
	// Down, a key at a time, past the last row in sight: the list scrolls and the focus goes on to the rows it brings
	std::set<std::string> visited{ reached };
	for (int k = 0; k < static_cast<int>(seen.size()) + 6; ++k) {
		hand.ui->key(lab::Ui::KeyDown);
		hand.pause(0.3);
		hand.ui->key(lab::Ui::KeyDown);
		hand.pause(0.3);
		visited.insert(hand.ui->focused());
	}
	CHECK(visited.size() > seen.size()); // (rows that were out of sight were reached)
	const std::string on = hand.ui->focused();
	REQUIRE(on.rfind("compendium:", 0) == 0);
	hand.ui->key(lab::Ui::KeyEnter);
	hand.pause(0.4);
	const std::string name = "name:" + on.substr(11);
	REQUIRE_MESSAGE(hand.card(name) != nullptr, "no card for " << name);
	CHECK(hand.card(name)->pinned);
}
