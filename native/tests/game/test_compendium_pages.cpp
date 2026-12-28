// Stage 1295: a substance's page and an element's page (GAME_SPEC §13.28; docs/roadmap/COMPENDIUM.md row d;
// docs/TDD_1295_COMPENDIUM_PAGES.md). A page opens from a name's card ("open the page ›"), a list's row's "›" or a met
// substance on an element's page, in the list's place in the notebook; "‹ back" or Esc goes back to the list where it was.
// Each fact it shows has its source (PG1): an entry of data/sources.json that is a claim and names its source, each work
// it cites in data/references.json. Played at a person's pace: the pointer goes where a hand goes, a frame at a time, and
// finds a thing only where the screen shows it.
#include "chem/species.hpp"
#include "lab/a11y.hpp"
#include "lab/calculator.hpp"
#include "lab/compendium.hpp"
#include "lab/compendium_page.hpp"
#include "lab/export.hpp"
#include "lab/name_cards.hpp"
#include "lab/tables.hpp"
#include "lab/text_spans.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>
#include "pupil.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace {

std::shared_ptr<const chemdata::Sources> data_sources() {
	std::string why;
	auto s = chemdata::read_sources(pupil::read("data/sources.json"), chemdata::OFFICIAL, why);
	REQUIRE_MESSAGE(s != nullptr, why);
	return s;
}

const lab::page::Works &data_works() {
	static const lab::page::Works works = [] {
		lab::page::Works w;
		std::string why;
		REQUIRE_MESSAGE(lab::page::read_works(pupil::read("data/references.json"), w, why), why);
		return w;
	}();
	return works;
}

const lab::page::Fact *fact_of(const std::vector<lab::page::Fact> &facts, const std::string &id) {
	for (const lab::page::Fact &f : facts) {
		if (f.id == id) {
			return &f;
		}
	}
	return nullptr;
}

struct Hand {
	std::unique_ptr<lab::Ui> ui;
	float x = 960.0f, y = 300.0f;
	bool held = false;
	std::vector<lab::Ui::NameCardView> cards;
	// a bench opened in the free lab, given the data's sources and works as the game reads them beside its catalogue
	explicit Hand(const std::string &bench = "data/benches/fizz.json") {
		std::string why;
		ui = lab::Ui::open(pupil::read(bench), why);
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
	void remember(const std::vector<std::string> &met) {
		std::string why;
		REQUIRE_MESSAGE(ui->set_progress(nlohmann::json{ { "format", "chem-progress/1" }, { "done", nlohmann::json::array() }, { "met", met } }.dump(), why), why);
	}
	// a name rested on until its card opens, then a press on its "open the page"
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
	// a row's "›" pressed, the list scrolled down to it first by a person's wheel where it is below
	void open_row(const std::string &species) {
		float px = 0.0f, py = 0.0f;
		const std::vector<std::string> rows = ui->compendium_rows();
		for (int notch = 0; notch < 60 && !rows.empty() && !seen("compendium:open:" + species, px, py) && !seen("compendium:" + rows.front(), px, py); ++notch) {
			ui->zoom(1100.0f, 600.0f, 1.1f); // (up to the top first)
			pause(0.12);
		}
		for (int notch = 0; notch < 60 && !seen("compendium:open:" + species, px, py); ++notch) {
			ui->zoom(1100.0f, 600.0f, 1.0f / 1.1f);
			pause(0.12);
		}
		pause(0.3);
		press("compendium:open:" + species);
	}
	std::string notebook_csv() const {
		for (const lab::exports::File &f : ui->exports()) {
			if (f.name == "notebook.csv") {
				return f.text;
			}
		}
		return {};
	}
};

std::vector<std::string> many() {
	return { "sodium_chloride", "sodium_chloride_aq", "copper_sulfate_pentahydrate", "copper_sulfate", "malachite", "water", "hydrochloric_acid_aq", "sodium_hydroxide_aq",
		"calcium_carbonate", "copper_oxide", "carbon_dioxide", "oxygen", "nitrogen", "hydrogen", "copper", "zinc", "magnesium", "iron", "silver_chloride", "barium_sulfate",
		"acetic_acid_aq", "ammonia_aq", "ethanol", "iodine", "chlorine", "helium", "sodium_bicarbonate", "sodium_carbonate", "potassium_nitrate", "calcium_hydroxide" };
}

} // namespace

TEST_CASE("pages: every fact a page shows has its source (PG1), on every substance and element the build knows; the rest is left off (Stage 1295)") {
	const auto sources = data_sources();
	const lab::page::Works &works = data_works();
	const lab::Tables tables = lab::builtin_tables();
	const chem::SpeciesTable &table = *tables.species;
	size_t shown = 0, left = 0;
	std::set<std::string> left_ids;
	for (const chem::SpeciesDef &d : table.all_species()) {
		lab::page::SubstancePage page;
		REQUIRE(lab::page::substance_page(table, tables.reactions, sources.get(), works, d.id, page));
		const std::string pg1 = lab::page::check_PG1(page.facts, works);
		CHECK_MESSAGE(pg1.empty(), d.id << ": " << pg1);
		for (const lab::page::Fact &f : page.facts) {
			CHECK_FALSE(f.sources.empty());
			CHECK_FALSE(f.value.empty());
		}
		shown += page.facts.size();
		left += page.left_off.size();
		for (const std::string &l : page.left_off) {
			left_ids.insert(l.substr(0, l.find(':')));
		}
	}
	MESSAGE("facts shown " << shown << ", left off for want of a source " << left);
	CHECK(shown > 0);
	// copper: its enthalpy, entropy and heat capacity, NBS's, cited from the registry
	lab::page::SubstancePage copper;
	REQUIRE(lab::page::substance_page(table, tables.reactions, sources.get(), works, "copper", copper));
	const lab::page::Fact *s0 = fact_of(copper.facts, "s0");
	REQUIRE(s0 != nullptr);
	CHECK(s0->value == "33.15 J/(mol\xC2\xB7K)");
	CHECK(lab::page::cited(*s0->sources.front().entry, works).find("Wagman et al. (1982)") != std::string::npos);
	// water: its molar mass from its formula, each element's weight CIAAW's (Prohaska et al. 2022)
	lab::page::SubstancePage water;
	REQUIRE(lab::page::substance_page(table, tables.reactions, sources.get(), works, "water", water));
	const lab::page::Fact *m = fact_of(water.facts, "molar_mass");
	REQUIRE(m != nullptr);
	CHECK(m->value == "18.015 g/mol");
	CHECK(m->sources.size() == 2);
	CHECK(lab::page::cited(*m->sources.front().entry, works).find("Prohaska") != std::string::npos);
	// every element's page: its atomic number and weight, each sourced
	for (const lab::ElementFacts &e : lab::element_facts()) {
		lab::page::ElementPage page;
		REQUIRE(lab::page::element_page(table, sources.get(), works, e.symbol, {}, page));
		CHECK(page.facts.size() == 2);
		const std::string pg1 = lab::page::check_PG1(page.facts, works);
		CHECK_MESSAGE(pg1.empty(), e.symbol << ": " << pg1);
	}
	// with no sources given, nothing is shown as a fact: every one is left off
	lab::page::SubstancePage bare;
	REQUIRE(lab::page::substance_page(table, tables.reactions, nullptr, works, "copper", bare));
	CHECK(bare.facts.empty());
	CHECK_FALSE(bare.left_off.empty());
}

TEST_CASE("pages: PG1 fires on a fact whose source is missing, the game's own choice, cites no work or a work the registry has not (Stage 1295)") {
	const lab::page::Works &works = data_works();
	chemdata::SourceEntry good;
	good.kind = chemdata::ValueClass::Measured;
	good.said = "the NBS tables";
	good.cites = true;
	good.refs = { "wagman1982nbs" };
	const auto with = [&](const chemdata::SourceEntry *e) {
		return std::vector<lab::page::Fact>{ lab::page::Fact{ "hf", "heat of formation", "1 kJ/mol", "", { lab::page::Source{ "species.json/species/x/thermo/hf_kj", e } } } };
	};
	CHECK(lab::page::check_PG1(with(&good), works).empty());
	CHECK(lab::page::check_PG1(with(nullptr), works).starts_with("PG1"));
	chemdata::SourceEntry design = good;
	design.kind = chemdata::ValueClass::Design;
	CHECK(lab::page::check_PG1(with(&design), works).starts_with("PG1"));
	chemdata::SourceEntry none = good;
	none.refs.clear();
	CHECK(lab::page::check_PG1(with(&none), works).starts_with("PG1"));
	chemdata::SourceEntry unknown = good;
	unknown.refs = { "nobody1999nothing" };
	CHECK(lab::page::check_PG1(with(&unknown), works).find("not in data/references.json") != std::string::npos);
	chemdata::SourceEntry unmigrated = good; // (not yet in the registry: its own words name its source)
	unmigrated.cites = false;
	unmigrated.refs.clear();
	CHECK(lab::page::check_PG1(with(&unmigrated), works).empty());
	unmigrated.said.clear();
	CHECK(lab::page::check_PG1(with(&unmigrated), works).starts_with("PG1"));
	CHECK(lab::page::check_PG1(std::vector<lab::page::Fact>{ lab::page::Fact{ "x", "x", "1", "", {} } }, works).starts_with("PG1"));
}

TEST_CASE("pages: the model's own solubility, a sparing salt's too, and its solubility product from its terms' Gibbs energies (Stage 1295)") {
	const lab::Tables tables = lab::builtin_tables();
	const chem::SpeciesTable &table = *tables.species;
	const chem::SpeciesId barite = table.find("barium_sulfate");
	const chem::Reaction *r = lab::calc::crystallization_of(table, tables.reactions, barite);
	REQUIRE(r != nullptr);
	// MINTEQ v4's log K of barite, -9.97 (the entropy set to it, Stage 76): a solubility near its square root
	CHECK(lab::calc::log10_k_dissolving(table, *r, barite, 298.15) == doctest::Approx(-9.97).epsilon(0.01));
	const double s = lab::calc::solubility_of(table, *r, barite, 298.15);
	MESSAGE("barium sulfate dissolves to " << s << " mol/kg");
	CHECK(s > 0.7e-5);
	CHECK(s < 1.6e-5);
	// copper sulfate's pentahydrate: between the reference's 20 C and 60 C (1.23, 2.60 mol/kg)
	const chem::SpeciesId blue = table.find("copper_sulfate_pentahydrate");
	const chem::Reaction *rb = lab::calc::crystallization_of(table, tables.reactions, blue);
	REQUIRE(rb != nullptr);
	const double sb = lab::calc::solubility_of(table, *rb, blue, 298.15);
	CHECK(sb > 1.23);
	CHECK(sb < 2.6);
	// none for a gas or a dissolved species
	CHECK(lab::calc::crystallization_of(table, tables.reactions, table.find("carbon_dioxide")) == nullptr);
	CHECK(lab::calc::crystallization_of(table, tables.reactions, table.find("copper_ion")) == nullptr);
}

TEST_CASE("pages: at a person's pace, a name's card says \"open the page\", and a press on it opens the compendium on that substance's page (Stage 1295)") {
	Hand hand;
	const chem::SpeciesTable &table = lab::builtin_table();
	hand.ui->show_text(lab::typeset::markup("Some {name:calcium_carbonate|chalk} fizzes.", table), 600.0f, 300.0f, 18.0f, 400.0f);
	hand.pause(0.1);
	CHECK(hand.ui->compendium_page().empty());
	hand.open_by_card("name:calcium_carbonate", "calcium_carbonate");
	CHECK(hand.ui->compendium_page() == "calcium_carbonate");
	float px = 0.0f, py = 0.0f;
	CHECK(hand.seen("page:calcium_carbonate", px, py));
	CHECK(hand.seen("page:back", px, py));
	CHECK(hand.drawn("PROPERTIES"));
	CHECK(hand.drawn("molar mass"));
	CHECK(hand.drawn("100.086 g/mol"));
	CHECK(hand.drawn("CALCULATORS"));
	// its labels as chips; read, it is met
	CHECK(hand.seen("page:label:salt", px, py));
	const std::vector<std::string> met = hand.ui->met_substances();
	CHECK(std::find(met.begin(), met.end(), "calcium_carbonate") != met.end());
	// the page's name at a point of it with nothing else on it (the pointer gone to the bench, the card with it): the page
	float cx = 0.0f, cy = 0.0f;
	REQUIRE(hand.seen("page:calcium_carbonate", cx, cy));
	hand.glide(300.0f, 900.0f, 0.4);
	hand.pause(0.3);
	CHECK(hand.ui->name_at(cx + 225.0f, cy + 300.0f) == "page:calcium_carbonate"); // (beside the solution's box, at the page's right)
	// down the page, a person's wheel over it: the reactions' hook, then its sources (the works its facts cite)
	for (int notch = 0; notch < 40 && !hand.seen("page:reactions", px, py); ++notch) {
		hand.ui->zoom(cx, cy, 1.0f / 1.1f);
		hand.pause(0.15);
	}
	CHECK(hand.drawn("REACTIONS YOU HAVE SEEN"));
	for (int notch = 0; notch < 10; ++notch) {
		hand.ui->zoom(cx, cy, 1.0f / 1.1f);
		hand.pause(0.15);
	}
	hand.pause(0.4);
	CHECK(hand.drawn("SOURCES"));
	CHECK(hand.drawn("Prohaska et al. (2022)"));
}

TEST_CASE("pages: at a person's pace, a card opened at the screen's foot is moved up whole, a line taller, and its \"open the page\" is reached and pressed (Stage 1295)") {
	for (const std::string &which : { std::string("name:calcium_carbonate"), std::string("element:Cu") }) {
		CAPTURE(which);
		Hand hand;
		const chem::SpeciesTable &table = lab::builtin_table();
		const std::string words = which == "element:Cu" ? "A {element:Cu} wire." : "Some {name:calcium_carbonate|chalk} fizzes.";
		hand.ui->show_text(lab::typeset::markup(words, table), 600.0f, 1050.0f, 18.0f, 400.0f);
		hand.pause(0.1);
		float nx = 0.0f, ny = 0.0f;
		REQUIRE(hand.seen(which, nx, ny));
		hand.glide(nx, ny, 0.4);
		hand.pause(0.6);
		const lab::Ui::NameCardView *c = hand.card(which);
		REQUIRE(c != nullptr);
		CHECK(c->share == doctest::Approx(1.0f));
		CHECK(c->y >= 0.0f);
		CHECK(c->y + c->h <= 1080.0f); // (whole on the screen, its last line too)
		CHECK(c->y < ny); // (moved up from its word, not cut at the foot)
		const std::string page = which == "element:Cu" ? "element:Cu" : "calcium_carbonate";
		float ox = 0.0f, oy = 0.0f;
		if (which == "element:Cu") {
			REQUIRE(hand.seen("page:open:" + page, ox, oy));
			CHECK(oy < c->y + c->h);
			CHECK(oy > c->y);
		} else { // (Stage 1699: a compound's card has no "open the page" line: its name is the door)
			CHECK_FALSE(hand.seen("page:open:" + page, ox, oy));
		}
		hand.open_by_card(which, page);
		CHECK(hand.ui->compendium_page() == page);
	}
}

TEST_CASE("pages: at a person's pace, grams typed into a page's calculator give the substance's moles, as lab/calculator.hpp works them out, written to the notebook (Stage 1295)") {
	Hand hand;
	hand.remember(many());
	hand.open_compendium();
	hand.open_row("calcium_carbonate");
	REQUIRE(hand.ui->compendium_page() == "calcium_carbonate");
	// down to the calculators, a person's wheel
	float px = 0.0f, py = 0.0f;
	for (int notch = 0; notch < 30 && !hand.seen("page:calc:note:moles", px, py); ++notch) {
		hand.ui->zoom(1100.0f, 600.0f, 1.0f / 1.1f);
		hand.pause(0.2);
	}
	hand.press("page:calc:grams");
	hand.type("10");
	const double M = lab::calc::molar_mass(lab::builtin_table(), "CaCO3").g_per_mol;
	char want[32];
	std::snprintf(want, sizeof want, "%.4g", lab::calc::moles(10.0, M));
	CHECK(std::string(want) == "0.09991");
	CHECK(hand.drawn(want));
	// and back the other way: moles typed, its grams
	hand.press("page:calc:moles");
	hand.type("0.5");
	std::snprintf(want, sizeof want, "%.4g", lab::calc::grams(0.5, M));
	CHECK(hand.drawn(want));
	hand.ui->take_spoken(); // (what the moves said before)
	hand.press("page:calc:note:moles");
	CHECK(hand.notebook_csv().find("n CaCO3") != std::string::npos);
	// told once to the reader, the notes being out of sight on the reference tab; then nothing more
	const std::string told = hand.ui->take_spoken();
	CHECK(told == "written to the notebook: n CaCO3, 0.5 mol");
	hand.pause(0.3);
	CHECK(hand.ui->take_spoken().empty());
	// and by the keys: its button focused, Enter, told the same
	hand.ui->focus("page:calc:note:moles");
	hand.pause(0.1);
	REQUIRE(hand.ui->focused() == "page:calc:note:moles");
	hand.ui->take_spoken();
	hand.ui->key(lab::Ui::KeyEnter);
	hand.pause(0.1);
	CHECK(hand.ui->take_spoken() == "written to the notebook: n CaCO3, 0.5 mol");
	// the tree has its fields, their values typed
	bool field = false;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (e.name == "page:calc:moles") {
			field = e.role == lab::a11y::Role::TextField && e.value == "0.5";
		}
	}
	CHECK(field);
}

TEST_CASE("pages: at a person's pace, a fact's source marker opens its cited work, faded in, and the tree reads it unopened (Stage 1295)") {
	Hand hand;
	hand.remember(many());
	hand.open_compendium();
	hand.open_row("water");
	REQUIRE(hand.ui->compendium_page() == "water");
	std::string told;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (e.name == "page:source:molar_mass") {
			told = e.value;
		}
	}
	CHECK(told.find("Prohaska") != std::string::npos);
	CHECK_FALSE(hand.drawn("Prohaska et al. (2022). Standard atomic weights"));
	hand.press("page:source:molar_mass");
	float px = 0.0f, py = 0.0f;
	CHECK(hand.seen("page:cite:molar_mass", px, py));
	CHECK(hand.drawn("Prohaska"));
	// pressed again: shut
	hand.press("page:source:molar_mass");
	hand.pause(0.3);
	CHECK_FALSE(hand.seen("page:cite:molar_mass", px, py));
}

TEST_CASE("pages: at a person's pace, the solution calculator warns past what the water holds of a sparing salt, by the model's own solubility (Stage 1295)") {
	Hand hand;
	hand.remember(many());
	hand.open_compendium();
	hand.open_row("barium_sulfate");
	REQUIRE(hand.ui->compendium_page() == "barium_sulfate");
	float px = 0.0f, py = 0.0f;
	for (int notch = 0; notch < 30 && !hand.seen("page:calc:note:solution", px, py); ++notch) {
		hand.ui->zoom(1100.0f, 600.0f, 1.0f / 1.1f);
		hand.pause(0.2);
	}
	hand.press("page:calc:molarity");
	hand.type("0.1");
	hand.press("page:calc:volume");
	hand.type("250");
	const double M = lab::calc::molar_mass(lab::builtin_table(), "BaSO4").g_per_mol;
	char want[32];
	std::snprintf(want, sizeof want, "%.4g g", lab::calc::solution_grams(0.1, 250.0, M));
	CHECK(hand.drawn(want));
	CHECK(hand.drawn("this will not all go in"));
	// a soluble one, at a little: no warning
	hand.press("page:back");
	hand.open_row("copper_sulfate_pentahydrate");
	for (int notch = 0; notch < 30 && !hand.seen("page:calc:note:solution", px, py); ++notch) {
		hand.ui->zoom(1100.0f, 600.0f, 1.0f / 1.1f);
		hand.pause(0.2);
	}
	hand.press("page:calc:molarity");
	hand.type("0.1");
	hand.press("page:calc:volume");
	hand.type("250");
	CHECK_FALSE(hand.drawn("this will not all go in"));
}

TEST_CASE("pages: at a person's pace, an element's page lists the substances met with it, and one pressed opens its page; back goes back the way it came (Stage 1295)") {
	Hand hand;
	hand.remember({ "copper", "copper_sulfate_pentahydrate", "copper_oxide", "water", "malachite" });
	hand.open_compendium();
	hand.open_row("copper_oxide");
	REQUIRE(hand.ui->compendium_page() == "copper_oxide");
	// its "made of" copper: a name, its card's "open the page" the element's
	hand.open_by_card("element:Cu", "element:Cu");
	REQUIRE(hand.ui->compendium_page() == "element:Cu");
	CHECK(hand.drawn("atomic number"));
	CHECK(hand.drawn("63.546"));
	CHECK(hand.drawn("COMPOUNDS AND IONS YOU HAVE MET WITH COPPER"));
	float px = 0.0f, py = 0.0f;
	for (const char *s : { "copper", "copper_sulfate_pentahydrate", "copper_oxide", "malachite" }) {
		CHECK_MESSAGE(hand.seen(std::string("page:goto:") + s, px, py), s);
	}
	CHECK_FALSE(hand.seen("page:goto:water", px, py));
	CHECK(hand.seen("name:malachite", px, py)); // (each a name: its card)
	hand.press("page:goto:copper_sulfate_pentahydrate");
	CHECK(hand.ui->compendium_page() == "copper_sulfate_pentahydrate");
	hand.press("page:back");
	CHECK(hand.ui->compendium_page() == "element:Cu");
	hand.ui->key(lab::Ui::KeyEscape);
	hand.pause(0.2);
	CHECK(hand.ui->compendium_page() == "copper_oxide");
	hand.ui->key(lab::Ui::KeyEscape);
	hand.pause(0.2);
	CHECK(hand.ui->compendium_page().empty());
	CHECK(hand.seen("compendium:copper_oxide", px, py)); // (the list)
}

TEST_CASE("pages: at a person's pace, back returns to the list where it was scrolled, and the page scrolls with no frame's jump (SM1) (Stage 1295)") {
	Hand hand;
	hand.remember(many());
	hand.open_compendium();
	std::vector<std::string> rows = hand.ui->compendium_rows();
	float wx = 0.0f, wy = 0.0f;
	REQUIRE(hand.seen("compendium:" + rows[2], wx, wy));
	hand.glide(wx, wy, 0.4);
	for (int notch = 0; notch < 4; ++notch) {
		hand.ui->zoom(hand.x, hand.y, 1.0f / 1.1f);
		hand.pause(0.1);
	}
	hand.pause(0.6);
	// a row in sight now, and where it is
	std::string pick;
	float before_y = 0.0f;
	for (const std::string &s : rows) {
		float px = 0.0f, py = 0.0f;
		if (hand.seen("compendium:" + s, px, py) && hand.seen("compendium:open:" + s, px, py)) {
			pick = s;
			hand.seen("compendium:" + s, px, before_y);
			break;
		}
	}
	REQUIRE_FALSE(pick.empty());
	float first_x = 0.0f, first_y = 0.0f;
	CHECK_FALSE(hand.seen("compendium:" + rows[0], first_x, first_y)); // (scrolled past the first)
	hand.press("compendium:open:" + pick);
	REQUIRE(hand.ui->compendium_page() == pick);
	// the page scrolled by the wheel: a part watched each frame moves a little a frame, one way
	float sx = 0.0f, sy = 0.0f;
	std::vector<float> ys;
	std::string part;
	for (const char *p : { "page:source:molar_mass", "page:label:salt", "page:calc:grams" }) {
		if (hand.seen(p, sx, sy)) {
			part = p;
			break;
		}
	}
	REQUIRE_FALSE(part.empty());
	hand.glide(sx, sy + 30.0f, 0.3);
	ys.push_back(sy);
	hand.ui->zoom(hand.x, hand.y, 1.0f / 1.1f);
	for (int k = 0; k < 20; ++k) {
		hand.frame();
		float qx = 0.0f, qy = 0.0f;
		if (!hand.ui->locate(part, qx, qy)) {
			break;
		}
		ys.push_back(qy);
	}
	REQUIRE(ys.size() > 5);
	CHECK(ys.back() < ys.front());
	for (size_t k = 1; k < ys.size(); ++k) {
		CHECK_MESSAGE(std::fabs(ys[k] - ys[k - 1]) <= 10.0f, "a frame's jump of " << std::fabs(ys[k] - ys[k - 1]) << " px at frame " << k);
		CHECK(ys[k] <= ys[k - 1] + 0.01f);
	}
	// fast turns of the wheel, four notches three frames apart, all inside one ease: they add to it, never restart it, so
	// the part goes the four notches' way without a stop or a slowing as each comes (no stutter), a little a frame
	hand.pause(0.6);
	float at_x = 0.0f, at_y = 0.0f;
	REQUIRE(hand.ui->locate(part, at_x, at_y));
	std::vector<float> fast{ at_y };
	for (int k = 0; k < 90; ++k) {
		if (k % 3 == 0 && k < 12) {
			hand.ui->zoom(hand.x, hand.y, 1.0f / 1.1f);
		}
		hand.frame();
		float qx = 0.0f, qy = 0.0f;
		if (!hand.ui->locate(part, qx, qy)) {
			break;
		}
		fast.push_back(qy);
	}
	REQUIRE(fast.size() > 40);
	CHECK(fast.front() - fast.back() == doctest::Approx(4.0f * 40.0f).epsilon(0.02)); // (all four: added, not the last alone)
	std::vector<float> steps;
	for (size_t k = 1; k < fast.size(); ++k) {
		steps.push_back(fast[k - 1] - fast[k]);
	}
	for (size_t k = 0; k < steps.size(); ++k) {
		CHECK_MESSAGE(steps[k] <= 10.0f, "a frame's jump of " << steps[k] << " px at frame " << k);
		CHECK(steps[k] >= -0.01f);
	}
	// while it moves (the first frame to the last within a pixel of the end): every frame on, none slower than the one
	// before it by more than a hair (each notch while it eases adds its way at the ease's own pace or faster)
	size_t last = steps.size();
	while (last > 0 && fast[last] - fast.back() < 1.0f) {
		--last;
	}
	for (size_t k = 1; k < last; ++k) {
		CHECK_MESSAGE(steps[k] > 0.5f, "stopped at frame " << k);
		CHECK_MESSAGE(steps[k] >= steps[k - 1] - 0.05f, "slowed at frame " << k << ": " << steps[k - 1] << " then " << steps[k]);
	}
	hand.pause(0.3);
	hand.press("page:back");
	CHECK(hand.ui->compendium_page().empty());
	float ax = 0.0f, ay = 0.0f;
	REQUIRE(hand.seen("compendium:" + pick, ax, ay));
	CHECK(ay == doctest::Approx(before_y));
}

TEST_CASE("pages: at a person's pace, the page is in the element tree: Enter on a compound's name opens it, its parts one stop of Tab whose arrows go part to part (Stage 1295)") {
	Hand hand;
	const chem::SpeciesTable &table = lab::builtin_table();
	hand.ui->show_text(lab::typeset::markup("Some {name:sodium_chloride|table salt} dissolves.", table), 600.0f, 300.0f, 18.0f, 400.0f);
	hand.pause(0.1);
	float nx = 0.0f, ny = 0.0f;
	REQUIRE(hand.seen("name:sodium_chloride", nx, ny));
	hand.glide(nx, ny, 0.4);
	hand.pause(0.6); // (Stage 1699: rested on, not pressed: a press on a compound's name opens its page)
	REQUIRE(hand.card("name:sodium_chloride") != nullptr);
	bool listed = false;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		listed = listed || e.name == "page:open:sodium_chloride";
	}
	CHECK_FALSE(listed); // (its card has no "open the page" line: the name in the tree, in its group, is the door)
	hand.ui->focus("name:sodium_chloride");
	hand.pause(0.1);
	CHECK(hand.ui->focused() == "name:sodium_chloride");
	hand.ui->key(lab::Ui::KeyEnter);
	hand.pause(0.4);
	REQUIRE(hand.ui->compendium_page() == "sodium_chloride");
	const std::vector<lab::a11y::Element> tree = hand.ui->elements();
	const auto find = [&](const std::string &name) -> const lab::a11y::Element * {
		for (const lab::a11y::Element &e : tree) {
			if (e.name == name) {
				return &e;
			}
		}
		return nullptr;
	};
	REQUIRE(find("page:back") != nullptr);
	CHECK(find("page:back")->group == "page");
	REQUIRE(find("page:source:molar_mass") != nullptr);
	CHECK(find("page:source:molar_mass")->role == lab::a11y::Role::Button);
	CHECK_FALSE(find("page:source:molar_mass")->value.empty());
	// Tab to the page's stop, then Down through its parts
	std::string reached;
	for (int k = 0; k < 400 && reached.rfind("page:", 0) != 0; ++k) {
		hand.ui->key(lab::Ui::KeyTab);
		hand.pause(0.05);
		reached = hand.ui->focused();
	}
	REQUIRE_MESSAGE(reached.rfind("page:", 0) == 0, "Tab never came to the page: " << reached);
	std::set<std::string> visited{ reached };
	for (int k = 0; k < 12; ++k) {
		hand.ui->key(lab::Ui::KeyDown);
		hand.pause(0.3);
		visited.insert(hand.ui->focused());
	}
	CHECK(visited.size() > 4);
}

// (Stage 1480, Year1's find beside 1423's card) the page's own "made of" line, as the card's: a comma after each name but
// the last, glued to it, on its line; none read as part of a name
TEST_CASE("pages: at a person's pace, a substance's page puts commas between the names on its \"made of\" line (Stage 1480)") {
	Hand hand;
	hand.remember({ "copper", "copper_oxide" });
	hand.open_compendium();
	hand.open_row("copper_oxide");
	REQUIRE(hand.ui->compendium_page() == "copper_oxide");
	hand.pause(0.5);
	const lab::DrawList &d = hand.ui->draw();
	const auto lower = [](std::string s) { for (char &c : s) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); } return s; };
	const lab::DrawCommand *cu = nullptr, *o = nullptr;
	for (const lab::DrawCommand &c : d.commands) {
		const std::string t = c.type == lab::DrawCommand::Text ? lower(std::string(d.text.c_str() + c.first)) : std::string();
		cu = t == "copper" && cu == nullptr ? &c : cu;
		o = t == "oxygen" && cu != nullptr && std::fabs(c.y - cu->y) < 1.0f ? &c : o;
	}
	REQUIRE_MESSAGE(cu != nullptr, "no copper on the page");
	REQUIRE_MESSAGE(o != nullptr, "no oxygen beside copper on its line");
	int commas = 0;
	for (const lab::DrawCommand &c : d.commands) {
		commas += c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first) == "," && std::fabs(c.y - cu->y) < 1.0f && c.x > cu->x && c.x < o->x ? 1 : 0;
	}
	CHECK(commas == 1);
	float px = 0.0f, py = 0.0f;
	REQUIRE(hand.seen("element:Cu", px, py));
	CHECK(hand.ui->name_at(px, py) == "element:Cu"); // (the names still lead to their cards)
}
