// Stage 1581: the compendium's compounds view (GAME_SPEC §13.27, docs/roadmap/COMPENDIUM_VIEWS.md stage B,
// docs/TDD_1581_COMPENDIUM_COMPOUNDS.md): the compendium's tab is "compounds" (its id stays "compendium"), its list is over
// SUBSTANCES (water, ice and steam one row; an element's simple substance none; ions only behind their chip), its facet is the
// state at 25 C, a "periodic table" button atop the list opens the view the reference's "elements" entry opens, an element's
// page links its slot on the table; the strip's seven words fit; a change of rows eases (SM1). Played at a person's pace:
// the hand glides a frame at a time and finds a thing only where Ui::locate says the screen shows it.
#include "chem/species.hpp"
#include "lab/a11y.hpp"
#include "lab/compendium.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>
#include "pupil.hpp"
#include "reach.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace {

namespace cp = lab::compendium;

struct Hand {
	std::unique_ptr<lab::Ui> ui;
	float x = 960.0f, y = 300.0f;
	bool held = false;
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
	// to a thing where the screen shows it (the clock's menu first for the notebook: reach::rest_on_pill), and a click on it
	void press(const std::string &what) {
		float px = 0.0f, py = 0.0f;
		reach::rest_on_pill(*ui, what, x, y); // (the notebook's button in the clock's menu: the hand by its pill first)
		REQUIRE_MESSAGE(seen(what, px, py), what << " not on the screen");
		glide(px, py, 0.4);
		pause(0.1);
		REQUIRE_MESSAGE(ui->name_at(x, y) == what, "at " << what << ": " << ui->name_at(x, y));
		click();
		pause(0.2);
	}
	void open_compounds() {
		press("notebook");
		press("notebook:tab:reference");
		press("notebook:ref:compendium");
	}
	void remember(const std::vector<std::string> &met) {
		std::string why;
		REQUIRE_MESSAGE(ui->set_progress(nlohmann::json{ { "format", "chem-progress/1" }, { "done", nlohmann::json::array() }, { "met", met } }.dump(), why), why);
	}
	// the alpha a text is drawn with now (-1 where it is not drawn)
	int alpha_of(const std::string &text) {
		const lab::DrawList &list = ui->draw();
		for (const lab::DrawCommand &c : list.commands) {
			if (c.type == lab::DrawCommand::Text && text == list.text.c_str() + c.first) {
				return static_cast<int>(c.color & 0xffu);
			}
		}
		return -1;
	}
	bool has_row(const std::string &species) const {
		const std::vector<std::string> rows = ui->compendium_rows();
		return std::find(rows.begin(), rows.end(), species) != rows.end();
	}
};

const lab::a11y::Element *find(const std::vector<lab::a11y::Element> &tree, const std::string &name) {
	for (const lab::a11y::Element &e : tree) {
		if (e.name == name) {
			return &e;
		}
	}
	return nullptr;
}

// what a person has met of a bench's worth of chemistry: water in its three states, an element's simple substance (iron, oxygen),
// salts, an acid, a base, an ion
std::vector<std::string> met_things() {
	return { "water", "ice", "steam", "iron", "oxygen", "sodium_chloride", "calcium_carbonate", "copper_oxide", "acetic_acid_aq", "sodium_hydroxide_aq", "carbon_dioxide", "sulfate_ion" };
}

std::set<std::string> met_set() {
	const std::vector<std::string> v = met_things();
	return { v.begin(), v.end() };
}

} // namespace

TEST_CASE("compounds: the list is over substances, water, ice and steam one row, an element's simple substance none, an ion none until its chip (Stage 1581)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	const std::vector<cp::Row> rows = cp::compound_rows(table, met_set());
	std::set<std::string> species;
	for (const cp::Row &r : rows) {
		species.insert(r.species);
	}
	// water once: the species of its state at 25 C (water), its ice and steam folded into it
	CHECK(species.count("water") == 1);
	CHECK(species.count("ice") == 0);
	CHECK(species.count("steam") == 0);
	// an element's simple substance: on the table only
	CHECK(species.count("iron") == 0);
	CHECK(species.count("oxygen") == 0);
	// an ion: hidden by default
	CHECK(species.count("sulfate_ion") == 0);
	CHECK(species.count("sodium_chloride") == 1);
	CHECK(species.count("carbon_dioxide") == 1);
	CHECK(cp::check_CV1_rows(table, rows, false).empty());
	// with the chip: the ion is a row too, and still no element's
	const std::vector<cp::Row> with_ions = cp::compound_rows(table, met_set(), {}, 0, {}, true);
	CHECK(with_ions.size() == rows.size() + 1);
	CHECK(std::any_of(with_ions.begin(), with_ions.end(), [](const cp::Row &r) { return r.species == "sulfate_ion"; }));
	CHECK(cp::check_CV1_rows(table, with_ions, true).empty());
	// a substance met in one state alone is a row of that state, at the substance's state at 25 C: ice met, water's liquid shown
	const std::vector<cp::Row> only_ice = cp::compound_rows(table, { "ice" });
	REQUIRE(only_ice.size() == 1);
	CHECK(only_ice[0].species == "ice");
	CHECK(only_ice[0].phase == 'l');
	// the elements of the table: iron met alone is no row, its simple substances are the element page's
	CHECK(cp::compound_rows(table, { "iron", "oxygen" }).empty());
	CHECK(cp::simple_met(table, { "iron", "oxygen", "water" }, "Fe") == std::vector<std::string>{ "iron" });
	CHECK(cp::simple_met(table, { "iron", "oxygen", "water" }, "O") == std::vector<std::string>{ "oxygen" });
}

TEST_CASE("compounds: CV1's list clause holds and fires on a corrupted list (Stage 1581)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	const std::vector<cp::Row> rows = cp::compound_rows(table, met_set());
	REQUIRE_FALSE(rows.empty());
	CHECK(cp::check_CV1_rows(table, rows, false).empty());
	// an element's simple substance among the rows
	std::vector<cp::Row> bad = rows;
	bad[0].species = "iron";
	CHECK(cp::check_CV1_rows(table, bad, false).rfind("CV1", 0) == 0);
	// an ion where the chip is off
	bad = rows;
	bad[0].species = "sulfate_ion";
	CHECK(cp::check_CV1_rows(table, bad, false).rfind("CV1", 0) == 0);
	CHECK(cp::check_CV1_rows(table, bad, true).rfind("CV1", 0) == 0); // (its state is not the row's phase: the corruption by hand)
	// one substance twice (ice and water)
	bad = rows;
	cp::Row ice = *std::find_if(rows.begin(), rows.end(), [](const cp::Row &r) { return r.species == "water"; });
	ice.species = "ice";
	bad.push_back(ice);
	CHECK(cp::check_CV1_rows(table, bad, false).rfind("CV1", 0) == 0);
	// a state that is not its substance's at 25 C
	bad = rows;
	bad[0].phase = bad[0].phase == 's' ? 'g' : 's';
	CHECK(cp::check_CV1_rows(table, bad, false).rfind("CV1", 0) == 0);
	// a species the table has not
	bad = rows;
	bad[0].species = "no_such_species";
	CHECK(cp::check_CV1_rows(table, bad, false).rfind("CV1", 0) == 0);
}

TEST_CASE("compounds: at a person's pace, the tab says compounds, the list is over substances, ions come with their chip and go with it (Stage 1581)") {
	Hand hand;
	hand.remember(met_things());
	hand.open_compounds();
	float px = 0.0f, py = 0.0f;
	// the strip's word, the id kept
	REQUIRE(hand.seen("notebook:ref:compendium", px, py));
	const std::vector<lab::a11y::Element> tree = hand.ui->elements();
	REQUIRE(find(tree, "notebook:ref:compendium") != nullptr);
	CHECK(find(tree, "notebook:ref:compendium")->label == "compounds");
	CHECK(hand.ui->reference_pages().size() >= 3);
	CHECK(hand.ui->reference_pages()[1] == "compendium");
	// water once, no element's, no ion
	CHECK(hand.has_row("water"));
	CHECK_FALSE(hand.has_row("ice"));
	CHECK_FALSE(hand.has_row("steam"));
	CHECK_FALSE(hand.has_row("iron"));
	CHECK_FALSE(hand.has_row("oxygen"));
	CHECK_FALSE(hand.has_row("sulfate_ion"));
	const size_t shown = hand.ui->compendium_rows().size();
	CHECK(hand.seen("compendium:water", px, py));
	CHECK(hand.seen("compendium:filter:ions", px, py));
	CHECK_FALSE(hand.seen("compendium:filter:elements", px, py));
	hand.press("compendium:filter:ions");
	CHECK(hand.has_row("sulfate_ion"));
	CHECK(hand.ui->compendium_rows().size() == shown + 1);
	hand.press("compendium:filter:ions");
	CHECK_FALSE(hand.has_row("sulfate_ion"));
	CHECK(hand.ui->compendium_rows().size() == shown);
}

TEST_CASE("compounds: at a person's pace, the state at 25 C and the acid, base and salt chips filter the list, each on the substance's own facts (Stage 1581)") {
	Hand hand;
	hand.remember(met_things());
	hand.open_compounds();
	const chem::SpeciesTable &table = lab::builtin_table();
	const std::vector<std::string> all = hand.ui->compendium_rows();
	const auto state_of = [&](const std::string &species) { return cp::substance_of(table, species)->state; };
	// the state facet: water is a liquid, though its ice and steam are met too
	hand.press("compendium:filter:liquids");
	CHECK(hand.has_row("water"));
	for (const std::string &s : hand.ui->compendium_rows()) {
		CHECK_MESSAGE(state_of(s) == 'l', s);
	}
	hand.press("compendium:filter:solids");
	CHECK_FALSE(hand.has_row("water"));
	CHECK(hand.has_row("sodium_chloride"));
	for (const std::string &s : hand.ui->compendium_rows()) {
		CHECK_MESSAGE(state_of(s) == 's', s);
	}
	hand.press("compendium:filter:gases");
	CHECK(hand.has_row("carbon_dioxide"));
	for (const std::string &s : hand.ui->compendium_rows()) {
		CHECK_MESSAGE(state_of(s) == 'g', s);
	}
	hand.press("compendium:filter:dissolved");
	CHECK(hand.has_row("acetic_acid_aq"));
	for (const std::string &s : hand.ui->compendium_rows()) {
		CHECK_MESSAGE(state_of(s) == 'a', s);
	}
	hand.press("compendium:filter:all");
	CHECK(hand.ui->compendium_rows() == all);
	// the sourced labels, as chips: acid, base, salt
	for (const char *label : { "acid", "base", "salt" }) {
		const std::string chip = std::string("compendium:label:") + label;
		hand.press(chip);
		const std::vector<std::string> rows = hand.ui->compendium_rows();
		CHECK_MESSAGE(!rows.empty(), label);
		for (const std::string &s : rows) {
			const std::vector<std::string> l = cp::labels_of(table, s);
			CHECK_MESSAGE(std::find(l.begin(), l.end(), label) != l.end(), s << " is no " << label);
		}
		hand.press(chip); // (let go)
		CHECK(hand.ui->compendium_rows() == all);
	}
}

TEST_CASE("compounds: at a person's pace, the periodic table button opens the very view the reference's elements entry opens (Stage 1581)") {
	Hand hand;
	hand.remember(met_things());
	hand.open_compounds();
	REQUIRE(hand.ui->compendium_view() == "substances");
	const std::vector<lab::a11y::Element> tree = hand.ui->elements();
	const lab::a11y::Element *button = find(tree, "compendium:ptable");
	REQUIRE(button != nullptr);
	CHECK(button->role == lab::a11y::Role::Button);
	CHECK(button->label == "periodic table");
	float bx = 0.0f, by = 0.0f, sx = 0.0f, sy = 0.0f;
	REQUIRE(hand.seen("compendium:ptable", bx, by));
	REQUIRE(hand.seen("notebook:ref:elements", sx, sy));
	CHECK(by > sy + 12.0f); // (under the strip, not over its words)
	hand.press("compendium:ptable");
	hand.pause(0.3);
	CHECK(hand.ui->compendium_view() == "periodic table");
	CHECK(hand.ui->reference_page() == "elements");
	CHECK_FALSE(hand.seen("compendium:ptable")); // (the list's own: gone with it)
	CHECK(hand.seen("ptable:29"));
	const std::vector<lab::Ui::PtableSlotView> by_button = hand.ui->periodic_table();
	// the same view through the strip's entry, on a screen of the same progress
	Hand other;
	other.remember(met_things());
	other.open_compounds();
	other.press("notebook:ref:elements");
	other.pause(0.3);
	CHECK(other.ui->compendium_view() == "periodic table");
	CHECK(other.ui->reference_page() == hand.ui->reference_page());
	const std::vector<lab::Ui::PtableSlotView> by_entry = other.ui->periodic_table();
	REQUIRE(by_entry.size() == by_button.size());
	for (size_t k = 0; k < by_entry.size(); ++k) {
		CHECK(by_entry[k].open == by_button[k].open);
	}
	// and back by the strip's "compounds"
	hand.press("notebook:ref:compendium");
	hand.pause(0.3);
	CHECK(hand.ui->compendium_view() == "substances");
	CHECK(hand.seen("compendium:ptable"));
}

TEST_CASE("compounds: at a person's pace, a compound's page tells its state at 25 C and its element's page goes to the element's slot on the table (Stage 1581)") {
	Hand hand;
	hand.remember({ "ice", "steam", "water", "copper_oxide", "copper", "iron" });
	hand.open_compounds();
	// the "›" of water's row: its page tells the substance's state, though the species of the row is water's liquid
	hand.press("compendium:open:water");
	REQUIRE(hand.ui->compendium_page() == "water");
	const lab::DrawList &list = hand.ui->draw();
	CHECK(list.text.find("at 25 \xC2\xB0" "C: liquid") != std::string::npos);
	hand.ui->key(lab::Ui::KeyEscape);
	hand.pause(0.3);
	// copper oxide's page, its element's name rested on until its card opens, the card's "open the page": copper's page
	hand.press("compendium:open:copper_oxide");
	REQUIRE(hand.ui->compendium_page() == "copper_oxide");
	float nx = 0.0f, ny = 0.0f;
	REQUIRE(hand.seen("element:Cu", nx, ny));
	hand.glide(nx, ny, 0.4);
	hand.pause(0.6);
	float ox = 0.0f, oy = 0.0f;
	REQUIRE(hand.seen("page:open:element:Cu", ox, oy));
	hand.glide(ox, oy, 0.4);
	hand.pause(0.1);
	REQUIRE(hand.ui->name_at(hand.x, hand.y) == "page:open:element:Cu");
	hand.click();
	hand.pause(0.3);
	REQUIRE(hand.ui->compendium_page() == "element:Cu");
	// copper's own simple substance is a section of its page, iron's is not there
	CHECK(hand.seen("page:goto:copper"));
	CHECK(hand.seen("page:goto:copper_oxide"));
	CHECK_FALSE(hand.seen("page:goto:iron"));
	CHECK(hand.ui->draw().text.find("AS A SUBSTANCE") != std::string::npos);
	// the new link: its slot on the periodic table
	hand.press("page:slot:Cu");
	hand.pause(0.4);
	CHECK(hand.ui->compendium_page().empty());
	CHECK(hand.ui->compendium_view() == "periodic table");
	CHECK(hand.seen("ptable:29"));
}

TEST_CASE("compounds: at a person's pace, a change of rows eases: a row that goes fades out, a row that stays moves by a step a frame, none changes at once (SM1) (Stage 1581)") {
	Hand hand;
	hand.remember(met_things());
	hand.open_compounds();
	float wx = 0.0f, wy = 0.0f;
	REQUIRE(hand.seen("compendium:filter:solids", wx, wy));
	hand.glide(wx, wy, 0.4);
	hand.pause(0.1);
	REQUIRE(hand.ui->name_at(hand.x, hand.y) == "compendium:filter:solids");
	float sx = 0.0f, sy = 0.0f;
	REQUIRE(hand.seen("compendium:sodium_chloride", sx, sy));
	std::vector<int> water{ hand.alpha_of("water") };
	std::vector<int> salt{ hand.alpha_of("sodium chloride") };
	std::vector<float> salt_y{ sy };
	REQUIRE(water.front() == 255);
	for (int k = 0; k < 40; ++k) { // (pressed in the first frame, let go in the next, each frame looked at)
		hand.held = k == 0;
		hand.frame();
		water.push_back(hand.alpha_of("water"));
		salt.push_back(hand.alpha_of("sodium chloride"));
		float py = 0.0f;
		if (hand.seen("compendium:sodium_chloride", sx, py)) {
			salt_y.push_back(py);
		}
	}
	CHECK_FALSE(hand.has_row("water"));
	CHECK(water.back() <= 0); // (gone)
	CHECK(salt.back() == 255);
	CHECK(salt_y.size() >= 30);
	const int step = static_cast<int>(std::ceil(255.0 * (1.0 / 60.0) / 0.15)) + 3; // (the views' own limit: a card's fade)
	for (size_t k = 1; k < water.size(); ++k) {
		CHECK_MESSAGE(std::abs(std::max(water[k], 0) - std::max(water[k - 1], 0)) <= step, "water, frame " << k << ": " << water[k - 1] << " to " << water[k]);
		CHECK_MESSAGE(std::abs(std::max(salt[k], 0) - std::max(salt[k - 1], 0)) <= step, "salt, frame " << k << ": " << salt[k - 1] << " to " << salt[k]);
	}
	// a row that stays moves (the list's rows are 44 px apart): never by more than a step of its ease a frame
	float most = 0.0f;
	for (size_t k = 1; k < salt_y.size(); ++k) {
		most = std::max(most, std::fabs(salt_y[k] - salt_y[k - 1]));
	}
	CHECK_MESSAGE(most <= 44.0f * 6.0f / 9.0f, "a row jumped " << most << " px in a frame"); // (a row of the old list at most six rows from its place, over 9 frames)
	CHECK(std::fabs(salt_y.back() - salt_y.front()) > 0.0f); // (it did move: the list is shorter)
	// the view's own switch: the list and the button fade out as the table fades in, no frame's jump
	float bx = 0.0f, by = 0.0f;
	REQUIRE(hand.seen("compendium:ptable", bx, by));
	hand.glide(bx, by, 0.4);
	hand.pause(0.1);
	std::vector<int> button{ hand.alpha_of("periodic table") };
	for (int k = 0; k < 40; ++k) {
		hand.held = k == 0;
		hand.frame();
		button.push_back(hand.alpha_of("periodic table"));
	}
	CHECK(hand.ui->compendium_view() == "periodic table");
	CHECK(button.front() == 255);
	CHECK(button.back() <= 0);
	for (size_t k = 1; k < button.size(); ++k) {
		CHECK_MESSAGE(std::abs(std::max(button[k], 0) - std::max(button[k - 1], 0)) <= step, "the button, frame " << k << ": " << button[k - 1] << " to " << button[k]);
	}
}

TEST_CASE("compounds: at a person's pace, the tab opens with no frame's jump (SM1): the list's rows and the button fade in, a step a frame (Stage 1581)") {
	Hand hand;
	hand.remember(met_things());
	hand.open_compounds();
	hand.press("notebook:ref:elements");
	hand.pause(0.5);
	REQUIRE(hand.ui->compendium_view() == "periodic table");
	REQUIRE_FALSE(hand.seen("compendium:ptable"));
	float tx = 0.0f, ty = 0.0f;
	REQUIRE(hand.seen("notebook:ref:compendium", tx, ty));
	hand.glide(tx, ty, 0.4);
	hand.pause(0.1);
	REQUIRE(hand.ui->name_at(hand.x, hand.y) == "notebook:ref:compendium");
	std::vector<int> water, button;
	std::vector<float> water_y;
	for (int k = 0; k < 40; ++k) { // (pressed in the first frame, let go in the next, each frame looked at)
		hand.held = k == 0;
		hand.frame();
		water.push_back(hand.alpha_of("water"));
		button.push_back(hand.alpha_of("periodic table"));
		float py = 0.0f;
		if (hand.seen("compendium:water", tx, py)) {
			water_y.push_back(py);
		}
	}
	hand.held = false;
	CHECK(hand.ui->compendium_view() == "substances");
	CHECK(water.back() == 255);
	CHECK(button.back() == 255);
	const int step = static_cast<int>(std::ceil(255.0 * (1.0 / 60.0) / 0.15)) + 3; // (the views' own limit: a card's fade)
	for (size_t k = 1; k < water.size(); ++k) {
		CHECK_MESSAGE(std::abs(std::max(water[k], 0) - std::max(water[k - 1], 0)) <= step, "water, frame " << k << ": " << water[k - 1] << " to " << water[k]);
		CHECK_MESSAGE(std::abs(std::max(button[k], 0) - std::max(button[k - 1], 0)) <= step, "the button, frame " << k << ": " << button[k - 1] << " to " << button[k]);
	}
	for (size_t k = 1; k < water_y.size(); ++k) {
		CHECK_MESSAGE(std::fabs(water_y[k] - water_y[k - 1]) <= 8.0f, "a row jumped " << std::fabs(water_y[k] - water_y[k - 1]) << " px in frame " << k);
	}
}

TEST_CASE("compounds: at a person's pace, the strip's seven words fit, apart, inside the notebook, at both window widths (Stage 1581)") {
	Hand hand;
	hand.remember(met_things());
	hand.open_compounds();
	const std::vector<lab::a11y::Element> tree = hand.ui->elements();
	std::vector<lab::a11y::Element> words;
	for (const char *w : { "elements", "compendium", "reactions", "densities", "solubility", "dyes", "metals" }) {
		const lab::a11y::Element *e = find(tree, std::string("notebook:ref:") + w);
		if (e != nullptr) {
			words.push_back(*e);
		}
	}
	REQUIRE(words.size() == 7); // (the free lab gives every page: the strip's seven words, "elements" to "metals"; the design's "eight" counted the button)
	// the screen's layout is one logical 1920 x 1080 plane, scaled to the window: at 1280 wide, every gap is two thirds of its width
	for (const float window : { 1920.0f, 1280.0f }) {
		const float scale = window / 1920.0f;
		for (size_t a = 0; a < words.size(); ++a) {
			const lab::a11y::Element &e = words[a];
			MESSAGE(window << ": " << e.name << " x " << e.x * scale << " w " << e.w * scale << " y " << e.y * scale << " h " << e.h * scale);
			CHECK(e.x * scale >= 0.0f);
			CHECK((e.x + e.w) * scale <= window);
			for (size_t b = a + 1; b < words.size(); ++b) {
				const lab::a11y::Element &o = words[b];
				const float gap_x = std::max(o.x - (e.x + e.w), e.x - (o.x + o.w)) * scale;
				const float gap_y = std::max(o.y - (e.y + e.h), e.y - (o.y + o.h)) * scale;
				CHECK_MESSAGE(std::max(gap_x, gap_y) >= 4.0f, window << ": " << e.name << " and " << o.name << " are " << std::max(gap_x, gap_y) << " px apart");
			}
		}
	}
	// the words are inside the notebook's own rectangle, which the tree gives by its edges: the first tab sits 20 px in from its left edge
	// and the close button 6 px in from its right, 12 px under its top (ui_notebook.cpp: `notebook_rect`); it is 1010 high
	const lab::a11y::Element *first_tab = find(tree, "notebook:tab:notebook");
	const lab::a11y::Element *close = find(tree, "notebook:close");
	REQUIRE(first_tab != nullptr);
	REQUIRE(close != nullptr);
	struct Box {
		float x0, y0, x1, y1;
	};
	const Box book{ first_tab->x - 20.0f, close->y - 12.0f, close->x + close->w + 6.0f, close->y - 12.0f + 1010.0f };
	float bx = 0.0f, by = 0.0f;
	REQUIRE(hand.seen("compendium:ptable", bx, by)); // (the periodic table button, under the words, is inside too)
	const auto inside = [&](const lab::a11y::Element &e) { return e.x >= book.x0 && e.y >= book.y0 && e.x + e.w <= book.x1 && e.y + e.h <= book.y1; };
	for (const lab::a11y::Element &e : words) {
		CHECK_MESSAGE(inside(e), e.name << " (x " << e.x << " to " << e.x + e.w << ") is not inside the notebook (x " << book.x0 << " to " << book.x1 << ")");
		CHECK(e.y + e.h <= by - 4.0f);
	}
	CHECK(bx >= book.x0);
	CHECK(bx <= book.x1);
	// the rebuilt box is the real one (Ui::name_at, the screen's own hit test): 2 px inside each edge is the notebook's (a name of
	// "notebook:" or the blank its panel gives where nothing is named), 2 px outside it is not. The blank is read in the panel's
	// own empty foot; a drift of NOTEBOOK in ui_impl.hpp fails here, not silently in `book`
	const float mid_x = (book.x0 + book.x1) / 2.0f, mid_y = (book.y0 + book.y1) / 2.0f;
	const std::string blank = hand.ui->name_at(mid_x, book.y1 - 4.0f);
	MESSAGE("the notebook's blank (4 px above its foot): \"" << blank << "\"");
	const auto of_notebook = [&](const std::string &n) { return n.rfind("notebook:", 0) == 0 || n == blank; };
	const std::pair<const char *, std::pair<float, float>> ins[] = { { "left", { book.x0 + 2.0f, mid_y } }, { "right", { book.x1 - 2.0f, mid_y } }, { "top", { mid_x, book.y0 + 2.0f } }, { "bottom", { mid_x, book.y1 - 2.0f } } };
	const std::pair<const char *, std::pair<float, float>> outs[] = { { "left", { book.x0 - 2.0f, mid_y } }, { "right", { book.x1 + 2.0f, mid_y } }, { "top", { mid_x, book.y0 - 2.0f } }, { "bottom", { mid_x, book.y1 + 2.0f } } };
	for (const auto &[edge, at] : ins) {
		const std::string n = hand.ui->name_at(at.first, at.second);
		MESSAGE("2 px inside the " << edge << " edge (" << at.first << ", " << at.second << "): \"" << n << "\"");
		CHECK_MESSAGE(of_notebook(n), "2 px inside the " << edge << " edge names \"" << n << "\", not the notebook's");
	}
	for (const auto &[edge, at] : outs) {
		const std::string n = hand.ui->name_at(at.first, at.second);
		MESSAGE("2 px outside the " << edge << " edge (" << at.first << ", " << at.second << "): \"" << n << "\"");
		CHECK_MESSAGE(!of_notebook(n), "2 px outside the " << edge << " edge names \"" << n << "\", the notebook's");
	}
	// the check fires: a word widened past the notebook's right edge, or pushed left of its left edge, is not inside
	lab::a11y::Element spill = words.back();
	spill.w += book.x1 - spill.x; // (a copy of the data: the product is not touched)
	CHECK_FALSE(inside(spill));
	lab::a11y::Element left = words.front();
	left.x = book.x0 - 1.0f;
	CHECK_FALSE(inside(left));
}
