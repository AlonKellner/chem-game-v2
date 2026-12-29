// Stage 1486: the reference tables as pages of the notebook's reference tab (GAME_SPEC §13.35; docs/roadmap/
// REFERENCE_TABLES.md stage RT-B; docs/TDD_1486_REFERENCE_PAGES.md). RT-A's four tables (lab/reference_tables.hpp: the
// densities, the solubility, the dyes' colours, the metals' willingness) drawn in the compendium's look: a page a table,
// its title and the heading that says what its numbers are, its columns with their units, its rows each a kind of
// substance whose name opens its card (§13.26), each row's source marker; the metals' "why" opened by a press. The tab
// lists the pages a bench gives (in a puzzle: the compendium and the tables its "tools" give, and no other), a page
// changes by a fade (SM1), and the keys reach every row. Played at a person's pace: the pointer goes where a hand goes,
// a frame at a time, and finds a thing only where the screen shows it.
//
// Written first, against stubs (Ui::reference_pages, Ui::reference_page): each case fails until the pages are built.
#include "chem/species.hpp"
#include "chemdata/provenance.hpp"
#include "lab/a11y.hpp"
#include "lab/compendium.hpp"
#include "lab/compendium_page.hpp"
#include "lab/name_cards.hpp"
#include "lab/reference_tables.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"
#include <doctest/doctest.h>
#include "pupil.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace {

using lab::reftab::RefTable;
using lab::reftab::Table;

// the pages the tab lists in the free lab, in their order: Stage 58's three, then RT-A's four (Stage 58's solubility page
// is the solubility table now: its copper sulfate one row of it)
const std::vector<std::string> ALL_PAGES = { "elements", "compendium", "reactions", "densities", "solubility", "dyes", "metals" };

// puzzle 18's rows (docs/roadmap/REFERENCE_TABLES.md): what a puzzle's densities page shows, and no other
const std::vector<std::string> PUZZLE_ROWS = { "aluminium", "iron", "lead", "water", "salt water" };

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

// RT-A's tables as the lab makes them, with the data's sources: the screen draws these, never numbers of its own
const RefTable &made(Table t) {
	static std::vector<std::unique_ptr<RefTable>> tables(lab::reftab::TABLE_NAMES.size());
	std::unique_ptr<RefTable> &at = tables[static_cast<size_t>(t)];
	if (at == nullptr) {
		static const std::shared_ptr<const chemdata::Sources> sources = [] {
			std::string why;
			auto r = chemdata::read_sources(pupil::read("data/sources.json"), chemdata::OFFICIAL, why);
			REQUIRE_MESSAGE(r != nullptr, why);
			return r;
		}();
		static const lab::page::Works works = [] {
			lab::page::Works w;
			std::string why;
			REQUIRE_MESSAGE(lab::page::read_works(pupil::read("data/references.json"), w, why), why);
			return w;
		}();
		at = std::make_unique<RefTable>(lab::reftab::make(t, lab::builtin_tables(), sources.get(), works));
	}
	return *at;
}

struct Hand {
	std::unique_ptr<lab::Ui> ui;
	float x = 960.0f, y = 300.0f;
	bool held = false;
	std::vector<lab::Ui::NameCardView> cards;
	// a bench opened in the free lab (no tutorial)
	explicit Hand(const std::string &bench = "data/benches/lab.json") {
		std::string why;
		ui = lab::Ui::open(pupil::read(bench), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		// (given the data's sources and works as the game reads them beside its catalogue, as test_compendium_pages.cpp's bench is)
		REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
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
	bool seen(const std::string &what) const {
		float px = 0.0f, py = 0.0f;
		return seen(what, px, py);
	}
	// to a thing where the screen shows it, and a click on it (a person's reach, a moment's rest)
	void press(const std::string &what) {
		float px = 0.0f, py = 0.0f;
		reach::rest_on_pill(*ui, what, x, y); // (Stage 779) a control in the clock's menu: its pill first
		REQUIRE_MESSAGE(seen(what, px, py), what << " not on the screen");
		glide(px, py, 0.4);
		pause(0.1);
		REQUIRE_MESSAGE(ui->name_at(x, y) == what, "at " << what << ": " << ui->name_at(x, y));
		click();
		pause(0.2);
	}
	bool drawn(const std::string &text) {
		const lab::DrawList &list = ui->draw();
		return list.text.find(text) != std::string::npos;
	}
	// a text drawn whole as one command: its alpha (-1 where it is not drawn)
	int alpha_of(const std::string &text) {
		const lab::DrawList &list = ui->draw();
		for (const lab::DrawCommand &c : list.commands) {
			if (c.type == lab::DrawCommand::Text && text == list.text.c_str() + c.first) {
				return static_cast<int>(c.color & 0xffu);
			}
		}
		return -1;
	}
	void open_reference() {
		press("notebook");
		press("notebook:tab:reference");
	}
	const lab::Ui::NameCardView *card(const std::string &name) const {
		for (const lab::Ui::NameCardView &c : cards) {
			if (c.name == name) {
				return &c;
			}
		}
		return nullptr;
	}
	const lab::a11y::Element *element(const std::vector<lab::a11y::Element> &tree, const std::string &name) const {
		for (const lab::a11y::Element &e : tree) {
			if (e.name == name) {
				return &e;
			}
		}
		return nullptr;
	}
	// the rows of a table's page in the element tree, in order
	std::vector<lab::a11y::Element> rows_of(const std::string &table) {
		std::vector<lab::a11y::Element> out;
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.role == lab::a11y::Role::Row && e.group == table + " rows") {
				out.push_back(e);
			}
		}
		return out;
	}
	// pour_apart opened as a puzzle, its bench given TOOLS (the bench's "tools", Stage 1391's field, RT-A's words)
	void open_puzzle(const nlohmann::json &tools) {
		std::string why;
		const auto read = [&](const std::string &path) -> std::optional<std::string> {
			std::optional<std::string> text = data_file(path);
			if (text && path.rfind("puzzles/", 0) == 0) {
				nlohmann::json b = nlohmann::json::parse(*text, nullptr, false);
				if (b.is_object() && b.contains("items")) {
					b["tools"] = tools;
					return b.dump();
				}
			}
			return text;
		};
		REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
		REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, read), why);
		pause(0.1);
		ui->press("menu:experiments");
		pause(0.1);
		if (!seen("experiment:pour_apart")) {
			REQUIRE(ui->press("menu:puzzles"));
			pause(0.1);
		}
		REQUIRE(ui->press("experiment:pour_apart"));
		pause(0.5);
	}
};

nlohmann::json puzzle_densities() {
	return nlohmann::json::array({ nlohmann::json{ { "reference:densities", PUZZLE_ROWS } } });
}

} // namespace

TEST_CASE("reference pages: at a person's pace, a puzzle's reference tab lists the compendium and the pages its bench gives, and no other; the free lab lists every page (Stage 1486)") {
	{ // the free lab: every page, in the strip's order, each on the screen
		Hand hand;
		hand.open_reference();
		CHECK(hand.ui->reference_pages() == ALL_PAGES);
		for (const std::string &p : ALL_PAGES) {
			CHECK_MESSAGE(hand.seen("notebook:ref:" + p), p << " not on the screen");
		}
		// the strip within the panel: its last page's button ends inside the notebook (a stage that adds one keeps to it)
		float lx = 0.0f, ly = 0.0f, ex = 0.0f, ey = 0.0f;
		REQUIRE(hand.seen("notebook:ref:metals", lx, ly));
		REQUIRE(hand.seen("notebook:close", ex, ey));
		CHECK(lx < ex);
	}
	{ // a puzzle given the densities, its own rows: the compendium and that page alone
		Hand hand;
		hand.open_puzzle(puzzle_densities());
		hand.open_reference();
		CHECK(hand.ui->reference_pages() == std::vector<std::string>{ "compendium", "densities" });
		CHECK(hand.seen("notebook:ref:compendium"));
		CHECK(hand.seen("notebook:ref:densities"));
		for (const std::string &p : { "elements", "reactions", "solubility", "dyes", "metals" }) {
			CHECK_FALSE_MESSAGE(hand.seen("notebook:ref:" + std::string(p)), p << " shown in a puzzle that does not give it");
		}
		hand.press("notebook:ref:densities");
		CHECK(hand.ui->reference_page() == "densities");
		// only the rows it names: puzzle 18's five, salt water's three strengths among them (RT1 on the screen)
		const RefTable given = lab::reftab::given_rows(made(Table::densities), PUZZLE_ROWS);
		const std::vector<lab::a11y::Element> rows = hand.rows_of("densities");
		REQUIRE(rows.size() == given.rows.size());
		for (size_t k = 0; k < rows.size(); ++k) {
			CHECK(rows[k].label.find(given.rows[k].name) != std::string::npos);
		}
	}
	{ // a puzzle that gives no tools: the compendium alone
		Hand hand;
		hand.open_puzzle(nlohmann::json::array());
		hand.open_reference();
		CHECK(hand.ui->reference_pages() == std::vector<std::string>{ "compendium" });
	}
}

TEST_CASE("reference pages: at a person's pace, each page heads its table with what its numbers are, its columns with their units (Stage 1486)") {
	Hand hand;
	hand.open_reference();
	for (const Table t : { Table::densities, Table::solubility, Table::dyes, Table::metals }) {
		const RefTable &table = made(t);
		CAPTURE(table.title);
		hand.press("notebook:ref:" + std::string(lab::reftab::name_of(t)));
		hand.pause(0.4); // (the fade done)
		CHECK(hand.alpha_of(table.title) == 255);
		CHECK(hand.alpha_of(table.heading) == 255); // (the table's own words, drawn as they are)
		for (const lab::reftab::Column &c : table.columns) {
			if (t == Table::metals) {
				continue; // (its columns are the "why"'s: the next case)
			}
			CHECK_MESSAGE(hand.alpha_of(c.label) == 255, "no column head " << c.label); // (its label, its unit under it)
			CHECK_MESSAGE((c.unit.empty() || hand.alpha_of(c.unit) == 255), "no unit " << c.unit << " under " << c.label);
		}
	}
}

TEST_CASE("reference pages: at a person's pace, resting on a row's name opens its substance's card, and its source marker opens its source (Stage 1486)") {
	Hand hand;
	hand.open_puzzle(puzzle_densities());
	hand.open_reference();
	hand.press("notebook:ref:densities");
	// iron's name, a name of the screen (§13.26): a rest on it, a card faded in
	float nx = 0.0f, ny = 0.0f;
	REQUIRE_MESSAGE(hand.seen("name:iron", nx, ny), "iron's row's name is not a name on the screen");
	hand.glide(nx, ny, 0.4);
	hand.pause(1.0);
	const lab::Ui::NameCardView *c = hand.card("name:iron");
	REQUIRE_MESSAGE(c != nullptr, "no card for iron");
	CHECK(c->open);
	CHECK(c->share == doctest::Approx(1.0f));
	// its marker: a press opens the box naming the work its density stands on
	const RefTable given = lab::reftab::given_rows(made(Table::densities), PUZZLE_ROWS);
	int iron = -1;
	for (size_t k = 0; k < given.rows.size(); ++k) {
		iron = given.rows[k].key == "iron" ? static_cast<int>(k) : iron;
	}
	REQUIRE(iron >= 0);
	hand.press("reference:densities:cite:" + std::to_string(iron));
	hand.pause(0.4);
	CHECK(hand.drawn(given.rows[static_cast<size_t>(iron)].cells[0].value));
	CHECK(hand.seen("reference:cite"));
}

TEST_CASE("reference pages: at a person's pace, the metals' order shows first in plain words, and a press on \"why\" opens the electrons each gives up and its potential, eased in (Stage 1486)") {
	Hand hand;
	hand.open_reference();
	hand.press("notebook:ref:metals");
	hand.pause(0.4);
	const RefTable &metals = made(Table::metals);
	REQUIRE_FALSE(metals.rows.empty());
	const std::string ion = metals.rows[0].cells[0].value, potential = metals.rows[0].cells[1].value; // ("Mg2+, ...", "-2.36")
	CHECK(hand.drawn("gives up its electrons most readily"));
	CHECK(hand.alpha_of(ion) <= 0); // (not drawn, or drawn unseen: the "why" is shut)
	// the button is in the tree, off
	const std::vector<lab::a11y::Element> tree = hand.ui->elements();
	const lab::a11y::Element *why = hand.element(tree, "reference:metals:why");
	REQUIRE(why != nullptr);
	CHECK(why->role == lab::a11y::Role::Button);
	CHECK((why->state & lab::a11y::On) == 0);
	// pressed: the columns fade in, a frame at a time (SM1)
	float wx = 0.0f, wy = 0.0f;
	REQUIRE(hand.seen("reference:metals:why", wx, wy));
	hand.glide(wx, wy, 0.4);
	hand.pause(0.1);
	std::vector<int> alphas{ std::max(hand.alpha_of(potential), 0) };
	for (int k = 0; k < 45; ++k) {
		hand.held = k == 0;
		hand.frame();
		alphas.push_back(std::max(hand.alpha_of(potential), 0));
	}
	CHECK(alphas.front() == 0);
	CHECK(alphas.back() == 255);
	CHECK(hand.alpha_of(ion) == 255);
	const int step = static_cast<int>(std::ceil(255.0 * (1.0 / 60.0) / lab::cards::FADE_S)) + 3;
	for (size_t k = 1; k < alphas.size(); ++k) {
		CHECK_MESSAGE(std::abs(alphas[k] - alphas[k - 1]) <= step, "the potential, frame " << k << ": " << alphas[k - 1] << " to " << alphas[k]);
	}
	const auto pressed = hand.ui->elements(); // (Stage 1579: kept while ON points into it)
	const lab::a11y::Element *on = hand.element(pressed, "reference:metals:why");
	REQUIRE(on != nullptr);
	CHECK((on->state & lab::a11y::On) != 0);
	// pressed again: shut
	hand.click();
	hand.pause(0.5);
	CHECK(hand.alpha_of(potential) <= 0);
}

TEST_CASE("reference pages: at a person's pace, a page changes by a fade, every frame looked at, the strip never moving (SM1) (Stage 1486)") {
	Hand hand;
	hand.open_reference();
	hand.press("notebook:ref:densities");
	hand.pause(0.4);
	const std::string from = made(Table::densities).title, to = made(Table::metals).title;
	float sx = 0.0f, sy = 0.0f, mx = 0.0f, my = 0.0f;
	REQUIRE(hand.seen("notebook:ref:densities", sx, sy));
	REQUIRE(hand.seen("notebook:ref:metals", mx, my));
	hand.glide(mx, my, 0.4);
	hand.pause(0.1);
	std::vector<int> a{ hand.alpha_of(from) }, b{ hand.alpha_of(to) };
	for (int k = 0; k < 60; ++k) { // (the press in the first frame, let go in the next: each frame looked at)
		hand.held = k == 0;
		hand.frame();
		a.push_back(hand.alpha_of(from));
		b.push_back(hand.alpha_of(to));
		float px = 0.0f, py = 0.0f;
		REQUIRE(hand.seen("notebook:ref:densities", px, py));
		CHECK(px == sx); // (the strip is the tab's, not the page's: it stays)
		CHECK(py == sy);
	}
	CHECK(hand.ui->reference_page() == "metals");
	CHECK(a.front() == 255);
	CHECK(a.back() <= 0);
	CHECK(b.front() <= 0);
	CHECK(b.back() == 255);
	const int step = static_cast<int>(std::ceil(255.0 * (1.0 / 60.0) / lab::cards::FADE_S)) + 3;
	int moving = 0;
	for (size_t k = 1; k < a.size(); ++k) {
		CHECK_MESSAGE(std::abs(std::max(a[k], 0) - std::max(a[k - 1], 0)) <= step, "the page left, frame " << k << ": " << a[k - 1] << " to " << a[k]);
		CHECK_MESSAGE(std::abs(std::max(b[k], 0) - std::max(b[k - 1], 0)) <= step, "the page come, frame " << k << ": " << b[k - 1] << " to " << b[k]);
		moving += std::max(b[k], 0) != std::max(b[k - 1], 0) ? 1 : 0;
	}
	CHECK(moving >= 4); // (a fade over frames, not a cut)
}

TEST_CASE("reference pages: at a person's pace, the keys reach the rows: the strip's pages buttons, the rows one stop of Tab whose arrows go row to row and scroll, Enter opens a row's page (Stage 1486, Stage 1699)") {
	Hand hand;
	hand.open_reference();
	hand.press("notebook:ref:solubility"); // (107 rows: more than the page holds, so the arrows scroll)
	hand.pause(0.4);
	const std::vector<lab::a11y::Element> tree = hand.ui->elements();
	for (const std::string &p : ALL_PAGES) {
		const lab::a11y::Element *e = hand.element(tree, "notebook:ref:" + p);
		REQUIRE_MESSAGE(e != nullptr, p);
		CHECK(e->role == lab::a11y::Role::Button);
		CHECK(((e->state & lab::a11y::On) != 0) == (p == "solubility"));
	}
	const std::vector<lab::a11y::Element> rows = hand.rows_of("solubility");
	REQUIRE(rows.size() >= 8);
	CHECK(rows.front().name == "reference:solubility:0");
	CHECK_FALSE(rows.front().label.empty()); // (its name)
	CHECK(rows.front().value.find(';') != std::string::npos); // (its cells, each with its column: "0 °C 2.94 g/100 g; ...")
	// Tab to the rows
	std::string reached;
	for (int k = 0; k < 400 && reached.rfind("reference:solubility:", 0) != 0; ++k) {
		hand.ui->key(lab::Ui::KeyTab);
		hand.pause(0.05);
		reached = hand.ui->focused();
	}
	REQUIRE_MESSAGE(reached == "reference:solubility:0", "Tab never came to the first row: " << reached);
	// Down, a key at a time, past the last row in sight: the page scrolls and the focus goes on to the rows it brings
	std::set<std::string> visited{ reached };
	for (int k = 0; k < 40; ++k) {
		hand.ui->key(lab::Ui::KeyDown);
		hand.pause(0.25);
		const std::string on = hand.ui->focused();
		visited.insert(on);
		CHECK_MESSAGE(hand.seen(on), on << " focused out of sight");
	}
	CHECK(visited.size() == 41);
	CHECK(hand.ui->focused() == "reference:solubility:40");
	// Enter: the focused row's page (Stage 1699, the user 2026-12-27: "a click on a compound name should open the compendium page, always"; its card, pinned, before)
	const std::string species = made(Table::solubility).rows[40].species;
	hand.ui->key(lab::Ui::KeyEnter);
	hand.pause(0.4);
	CHECK(hand.ui->compendium_page() == species);
	for (const lab::Ui::NameCardView &c : hand.ui->name_cards()) {
		CHECK_FALSE_MESSAGE(c.pinned, c.name);
	}
}

TEST_CASE("reference pages: a puzzle that gives a table says so where the puzzle is told, and one that gives none says nothing of tables (Stage 1486)") {
	{
		Hand hand;
		hand.open_puzzle(puzzle_densities());
		hand.pause(0.3);
		CHECK(reach::rest_on_help(*hand.ui, "", hand.x, hand.y)); // (Stage 1382) the card, folded to its tab: the tab first
		CHECK(hand.drawn("given: a table of densities"));
	}
	{
		Hand hand;
		hand.open_puzzle(nlohmann::json::array({ "reference:densities", "reference:metals" }));
		hand.pause(0.3);
		CHECK(reach::rest_on_help(*hand.ui, "", hand.x, hand.y)); // (Stage 1382) the card, folded to its tab: the tab first
		CHECK(hand.drawn("given: a table of densities and the metals' willingness"));
	}
	{
		Hand hand;
		hand.open_puzzle(nlohmann::json::array());
		hand.pause(0.3);
		CHECK(reach::rest_on_help(*hand.ui, "", hand.x, hand.y)); // (Stage 1382) the card, folded to its tab: the tab first
		CHECK_FALSE(hand.drawn("given: a table"));
	}
}

TEST_CASE("reference pages: at a person's pace, the dyes' page says at which strength each colour is named, and shows each form at a few drops and strong (Stage 1486)") {
	// (Chem, 2026-12-25) a colour's name depends on strength: methyl orange's and methyl red's acid forms read pink at a
	// few drops in a flask (strongest absorbance about 1) and red or crimson strong (about 4)
	Hand hand;
	hand.open_reference();
	hand.press("notebook:ref:dyes");
	hand.pause(0.4);
	const RefTable &dyes = made(Table::dyes);
	REQUIRE_FALSE(dyes.note.empty()); // (the table's own words, not the screen's)
	char strong[32], dilute[32];
	std::snprintf(dilute, sizeof dilute, "%g", lab::reftab::DYE_PEAK_ABSORBANCE);
	std::snprintf(strong, sizeof strong, "%g", lab::reftab::DYE_STRONG_ABSORBANCE);
	CHECK(dyes.note.find("a few drops") != std::string::npos);
	CHECK(dyes.note.find("strong") != std::string::npos);
	CHECK(dyes.note.find(dilute) != std::string::npos);
	CHECK(dyes.note.find(strong) != std::string::npos);
	CHECK(hand.alpha_of(dyes.note) == 255);
	// each column of colours says its two strengths under its label
	CHECK(hand.drawn("a few drops / strong"));
	// methyl orange's acid form, both names drawn: the model's own at each strength
	const lab::reftab::Row *orange = dyes.row("methyl_orange_aq");
	REQUIRE_MESSAGE(orange != nullptr, "no methyl orange row");
	const chem::SpeciesTable &table = *lab::builtin_tables().species;
	const std::string few = lab::reftab::dye_colour(table, orange->species), deep = lab::reftab::dye_colour(table, orange->species, lab::reftab::DYE_STRONG_ABSORBANCE);
	CAPTURE(few);
	CAPTURE(deep);
	CHECK(hand.alpha_of(few) == 255);
	CHECK(hand.alpha_of(deep) == 255);
	// (Stage 1546) each dye's cell says which strength each swatch is, and each swatch is a colour a person can see: at least 24 px
	// high, a few drops' over the strong's, the words drawn beside it; every row on the page the same way
	CHECK(hand.alpha_of("a few drops") == 255);
	CHECK(hand.alpha_of("strong") == 255);
	size_t rows_seen = 0;
	for (size_t k = 0; k < dyes.rows.size(); ++k) {
		if (!hand.seen("reference:dyes:" + std::to_string(k))) {
			continue; // (a row scrolled off the list has no swatches on the screen)
		}
		++rows_seen;
		for (size_t col = 0; col < dyes.rows[k].deep.size(); ++col) {
			if (dyes.rows[k].deep[col].value.empty()) {
				continue;
			}
			const std::string base = "reference:dyes:swatch:" + std::to_string(k) + ":" + std::to_string(col) + ":";
			const std::vector<lab::a11y::Element> tree = hand.ui->elements();
			const lab::a11y::Element *few_e = hand.element(tree, base + "few"), *strong_e = hand.element(tree, base + "strong");
			REQUIRE_MESSAGE(few_e != nullptr, base << "few not in the tree");
			REQUIRE_MESSAGE(strong_e != nullptr, base << "strong not in the tree");
			CHECK(few_e->label == "a few drops");
			CHECK(strong_e->label == "strong");
			CHECK(few_e->value == dyes.rows[k].cells[col].value);
			CHECK(strong_e->value == dyes.rows[k].deep[col].value);
			CHECK(few_e->h >= 24.0f);
			CHECK(strong_e->h >= 24.0f);
			CHECK(few_e->w >= 24.0f);
			CHECK(few_e->y + few_e->h <= strong_e->y); // (one over the other, not overlapping)
		}
	}
	CHECK(rows_seen >= 3);
	// a hand reaches a swatch where the screen shows it and rests on it
	float sx = 0.0f, sy = 0.0f;
	REQUIRE(hand.seen("reference:dyes:swatch:0:0:strong", sx, sy));
	hand.glide(sx, sy, 0.4);
	hand.pause(0.1);
	CHECK(hand.alpha_of("strong") == 255);
}

TEST_CASE("reference pages: a bench set again into the same buffer at the same length gives its own pages, not the one before it (Stage 1546)") {
	// two puzzles whose benches differ in one given row (iron, lead) and so in length not at all; a third opened between
	// them frees the first's buffer for the next to take, the address and the size the old key was made of
	Hand hand;
	const auto first_row = [&](const char *row) {
		hand.open_puzzle(nlohmann::json::array({ nlohmann::json{ { "reference:densities", nlohmann::json::array({ row }) } } }));
		if (!hand.seen("notebook:tab:reference")) {
			hand.press("notebook");
		}
		hand.press("notebook:tab:reference");
		hand.press("notebook:ref:densities");
		const std::vector<lab::a11y::Element> rows = hand.rows_of("densities");
		REQUIRE(rows.size() == 1);
		return rows[0].label;
	};
	const RefTable &all = made(Table::densities);
	const lab::reftab::Row *iron = all.row("iron"), *lead = all.row("lead");
	REQUIRE(iron != nullptr);
	REQUIRE(lead != nullptr);
	CHECK(first_row("iron").find(iron->name) != std::string::npos);
	hand.open_puzzle(nlohmann::json::array()); // (another bench between, its pages not asked)
	const std::string second = first_row("lead");
	CHECK(second.find(lead->name) != std::string::npos);
	CHECK(second.find(iron->name) == std::string::npos);
}

TEST_CASE("reference pages: at a person's pace, the notebook's reference to a dye's row and a metal's \"why\" eased open, by the hand and by the keys (Stage 1486)") {
	// the whole path, twice: a hand that reaches and presses each thing where the screen shows it, and the keys that focus
	// it and press Enter; each frame of the "why" opening looked at (SM1)
	for (const bool keys : { false, true }) {
		CAPTURE(keys);
		Hand hand;
		const auto go = [&](const std::string &name) {
			if (!keys) {
				hand.press(name);
				return;
			}
			if (!hand.seen(name)) { // (Stage 779) a control of the clock's menu, shut: by the keyboard, as Tab's focus on it opens it
				REQUIRE_MESSAGE(hand.ui->press(name), name << " not on the screen");
				CHECK(hand.ui->focused() == name);
				hand.pause(0.3);
				return;
			}
			hand.ui->focus(name);
			hand.pause(0.1);
			CHECK(hand.ui->focused() == name);
			hand.ui->key(lab::Ui::KeyEnter);
			hand.pause(0.3);
		};
		go("notebook");
		go("notebook:tab:reference");
		go("notebook:ref:dyes");
		hand.pause(0.4);
		CHECK(hand.ui->reference_page() == "dyes");
		// a row read: methyl orange's, told with each column and at both strengths, its colours drawn
		const RefTable &dyes = made(Table::dyes);
		const lab::reftab::Row *orange = dyes.row("methyl_orange_aq");
		REQUIRE(orange != nullptr);
		const chem::SpeciesTable &table = *lab::builtin_tables().species;
		const std::string few = lab::reftab::dye_colour(table, orange->species), deep = lab::reftab::dye_colour(table, orange->species, lab::reftab::DYE_STRONG_ABSORBANCE);
		bool read = false;
		for (const lab::a11y::Element &row : hand.rows_of("dyes")) {
			if (row.label == orange->name) {
				read = row.value.find(few) != std::string::npos && row.value.find(deep) != std::string::npos && row.value.find("in acid") != std::string::npos;
			}
		}
		CHECK_MESSAGE(read, "methyl orange's row says not its colours at both strengths");
		CHECK(hand.alpha_of(few) == 255);
		CHECK(hand.alpha_of(deep) == 255);
		// the metals, and a "why" pressed: the potentials come in over frames
		go("notebook:ref:metals");
		hand.pause(0.4);
		const std::string potential = made(Table::metals).rows[0].cells[1].value;
		CHECK(hand.alpha_of(potential) <= 0);
		float wx = 0.0f, wy = 0.0f;
		REQUIRE(hand.seen("reference:metals:why", wx, wy));
		std::vector<int> alphas{ 0 };
		if (keys) {
			hand.ui->focus("reference:metals:why");
			hand.pause(0.1);
			hand.ui->key(lab::Ui::KeyEnter);
		} else {
			hand.glide(wx, wy, 0.4);
			hand.pause(0.1);
		}
		for (int k = 0; k < 45; ++k) {
			hand.held = !keys && k == 0;
			hand.frame();
			alphas.push_back(std::max(hand.alpha_of(potential), 0));
		}
		const int step = static_cast<int>(std::ceil(255.0 * (1.0 / 60.0) / lab::cards::FADE_S)) + 3;
		int moving = 0;
		for (size_t k = 1; k < alphas.size(); ++k) {
			CHECK_MESSAGE(std::abs(alphas[k] - alphas[k - 1]) <= step, "the potential, frame " << k << ": " << alphas[k - 1] << " to " << alphas[k]);
			moving += alphas[k] != alphas[k - 1] ? 1 : 0;
		}
		CHECK(moving >= 4); // (eased over frames, not cut)
		CHECK(alphas.back() == 255);
		const auto pressed = hand.ui->elements(); // (Stage 1579: kept while WHY points into it)
		const lab::a11y::Element *why = hand.element(pressed, "reference:metals:why");
		REQUIRE(why != nullptr);
		CHECK((why->state & lab::a11y::On) != 0);
	}
}

// (Stage 1581, review) the compendium's doors to the periodic table (its button, an element's slot link, an element's label chips) are the strip's
// "elements" entry's: a bench that does not give that page has none of them
TEST_CASE("reference pages: at a person's pace, the compendium's doors to the periodic table open only where the strip has \"elements\": the free lab has them, a puzzle none (Stage 1581)") {
	const std::string met = R"({"format":"chem-progress/1","done":[],"met":["copper_oxide","copper","water"]})";
	const std::vector<std::string> labels = lab::compendium::labels_of(lab::builtin_table(), "copper");
	REQUIRE_FALSE(labels.empty());
	for (const bool puzzle : { false, true }) {
		Hand hand;
		if (puzzle) {
			hand.open_puzzle(puzzle_densities());
		}
		std::string why;
		REQUIRE_MESSAGE(hand.ui->set_progress(met, why), why);
		hand.open_reference();
		hand.press("notebook:ref:compendium");
		CHECK(hand.seen("compendium:ptable") == !puzzle);
		CHECK(hand.ui->reference_pages().front() == (puzzle ? "compendium" : "elements"));
		// copper's page, by copper oxide's: its slot link
		hand.press("compendium:open:copper_oxide");
		REQUIRE(hand.ui->compendium_page() == "copper_oxide");
		float nx = 0.0f, ny = 0.0f;
		REQUIRE(hand.seen("element:Cu", nx, ny));
		hand.glide(nx, ny, 0.4);
		hand.pause(0.6);
		float ox = 0.0f, oy = 0.0f;
		CHECK_FALSE(hand.seen("page:open:element:Cu", ox, oy)); // (Stage 1714: an element's card has no "open the page" line either)
		REQUIRE(hand.ui->name_at(hand.x, hand.y) == "element:Cu"); // (the name, still under the pointer, is the door)
		hand.click();
		hand.pause(0.3);
		REQUIRE(hand.ui->compendium_page() == "element:Cu");
		CHECK(hand.seen("page:slot:Cu") == !puzzle);
		// its simple substance's page: each label chip of an element's opens the table, or is plain text
		hand.press("page:goto:copper");
		REQUIRE(hand.ui->compendium_page() == "copper");
		for (const std::string &label : labels) {
			CHECK_MESSAGE(hand.seen("page:label:" + label) == !puzzle, label << (puzzle ? " is a door in a puzzle" : " is no door in the free lab"));
		}
		if (puzzle) {
			CHECK(hand.ui->compendium_view() == "substances");
		}
	}
}

// (Stage 1581, the withdrawn sign-off) the empty list's hint names the periodic table only where the bench gives that door: the list is kept by
// what is met and the table, so the door is in its key: nothing new met between the free lab and a puzzle, and the hint is gone
TEST_CASE("reference pages: at a person's pace, the empty list's hint names the periodic table in the free lab and not in a puzzle that does not give it, nothing new met between (Stage 1581)") {
	Hand hand;
	std::string why;
	REQUIRE_MESSAGE(hand.ui->set_progress(R"({"format":"chem-progress/1","done":[],"met":["copper"]})", why), why);
	hand.open_reference();
	hand.press("notebook:ref:compendium");
	CHECK(hand.alpha_of("elements: the periodic table") > 0);
	CHECK(hand.seen("compendium:ptable"));
	hand.press("notebook:close");
	hand.open_puzzle(puzzle_densities());
	hand.open_reference();
	hand.press("notebook:ref:compendium");
	CHECK_FALSE(hand.seen("compendium:ptable"));
	CHECK_MESSAGE(hand.alpha_of("elements: the periodic table") < 0, "the hint names a door the puzzle does not give");
	CHECK(hand.alpha_of("no compound met yet") > 0);
}

// (Stage 1613, review 2) a page left open from the free lab into a puzzle that gives the calculator (so the prediction's key does not move) but not
// "elements": the page's key holds the door, so the slot link is gone, and a press on it (by its name) does nothing: never a label's press
TEST_CASE("reference pages: at a person's pace, an element's page left open into a puzzle that withholds the periodic table loses its slot link, and a press on its name does nothing (Stage 1613)") {
	Hand hand;
	std::string why;
	REQUIRE_MESSAGE(hand.ui->set_progress(R"({"format":"chem-progress/1","done":[],"met":["copper_oxide","copper","water"]})", why), why);
	hand.open_reference();
	hand.press("notebook:ref:compendium");
	hand.press("compendium:open:copper_oxide");
	REQUIRE(hand.ui->compendium_page() == "copper_oxide");
	float nx = 0.0f, ny = 0.0f;
	REQUIRE(hand.seen("element:Cu", nx, ny));
	hand.glide(nx, ny, 0.4);
	hand.pause(0.6);
	float ox = 0.0f, oy = 0.0f;
	CHECK_FALSE(hand.seen("page:open:element:Cu", ox, oy)); // (Stage 1714: an element's card has no "open the page" line either)
	REQUIRE(hand.ui->name_at(hand.x, hand.y) == "element:Cu"); // (the name, still under the pointer, is the door)
	hand.click();
	hand.pause(0.3);
	REQUIRE(hand.ui->compendium_page() == "element:Cu");
	REQUIRE(hand.seen("page:slot:Cu")); // (the free lab's door, on the page as it is built)
	hand.press("notebook:close");
	hand.open_puzzle(nlohmann::json::array({ "calculator" }));
	hand.open_reference();
	hand.pause(0.5);
	REQUIRE_MESSAGE(hand.ui->compendium_page() == "element:Cu", "the page was not left open: " << hand.ui->compendium_page());
	CHECK_FALSE(hand.seen("page:slot:Cu"));
	hand.ui->press("page:slot:Cu");
	hand.pause(0.5);
	CHECK(hand.ui->compendium_page() == "element:Cu"); // (nothing happened: the page stays, no label's list)
	CHECK(hand.ui->compendium_view() == "substances");
}
