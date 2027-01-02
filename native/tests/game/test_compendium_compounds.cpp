// Stage 1581: the compendium's compounds view (GAME_SPEC §13.27, docs/roadmap/COMPENDIUM_VIEWS.md stage B,
// docs/TDD_1581_COMPENDIUM_COMPOUNDS.md): the compendium's tab is "compounds" (its id stays "compendium"), its list is over
// SUBSTANCES (water, ice and steam one row; an element's simple substance none; ions only behind their chip), its facet is the
// state at 25 C, a "periodic table" button atop the list opens the view the reference's "elements" entry opens, an element's
// page links its slot on the table; the strip's seven words fit; a change of rows eases (SM1). Played at a person's pace:
// the hand glides a frame at a time and finds a thing only where Ui::locate says the screen shows it.
#include "chem/species.hpp"
#include "lab/a11y.hpp"
#include "lab/compendium.hpp"
#include "lab/compendium_page.hpp"
#include "lab/tables.hpp"
#include "lab/text_metrics.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>
#include "pupil.hpp"
#include "reach.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <map>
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
	// a substance met in one state alone is a row of that species, filed under its state at 25 C: ice met, ice shown, under liquids
	const std::vector<cp::Row> only_ice = cp::compound_rows(table, { "ice" });
	REQUIRE(only_ice.size() == 1);
	CHECK(only_ice[0].species == "ice"); // (the species met stands for it: its name, its mark and its words are its own)
	CHECK(only_ice[0].phase == 's');
	CHECK(only_ice[0].state == 'l'); // (the facet's: water's state at 25 C)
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
	bad[0].state = bad[0].state == 's' ? 'g' : 's';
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
	CHECK(hand.has_row("carbon_dioxide")); // (a gas compound: a lone gas row is told by its declared phase)
	for (const std::string &s : hand.ui->compendium_rows()) {
		CHECK_MESSAGE(state_of(s) == 'g', s);
	}
	hand.press("compendium:filter:in solution"); // (a solution's rows: no state of matter)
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
			const std::vector<std::string> l = cp::substance_labels(table, *cp::substance_of(table, s)); // (the labels of any of its species)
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
	// copper oxide's page, its element's name rested on until its card opens, then clicked: copper's page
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
	// the screen's own hit test is held to the tree where it can be: Ui::name_at names the bench's square under the notebook's empty parts
	// (measured: 2 px in and 2 px out of each edge both name "square:c,r"), so the box's edges cannot be told by it; a word's own box, 1 px
	// in and 1 px out of each of its edges, is, and each word is the notebook's group in the tree
	for (const lab::a11y::Element &e : words) {
		CHECK_MESSAGE(e.group == "notebook", e.name << " is in the group \"" << e.group << "\"");
		const float mx = e.x + e.w / 2.0f, my = e.y + e.h / 2.0f;
		CHECK_MESSAGE(hand.ui->name_at(mx, my) == e.name, e.name << " is named \"" << hand.ui->name_at(mx, my) << "\" at its middle");
		CHECK_MESSAGE(hand.ui->name_at(e.x + 1.0f, my) == e.name, e.name << " is not named 1 px inside its left edge");
		CHECK_MESSAGE(hand.ui->name_at(e.x + e.w - 1.0f, my) == e.name, e.name << " is not named 1 px inside its right edge");
		CHECK_MESSAGE(hand.ui->name_at(e.x - 3.0f, my) != e.name, e.name << " is named 3 px outside its left edge");
		CHECK_MESSAGE(hand.ui->name_at(e.x + e.w + 3.0f, my) != e.name, e.name << " is named 3 px outside its right edge");
	}
	// the check fires: a word widened past the notebook's right edge, or pushed left of its left edge, is not inside
	lab::a11y::Element spill = words.back();
	spill.w += book.x1 - spill.x; // (a copy of the data: the product is not touched)
	CHECK_FALSE(inside(spill));
	lab::a11y::Element left = words.front();
	left.x = book.x0 - 1.0f;
	CHECK_FALSE(inside(left));
}

// ---- (Stage 1581, the review's mends)

namespace {

// a hand at an element's page: copper's, by a compound's page, its element's name rested on and clicked (as a person goes)
void to_copper_page(Hand &hand, bool open = true) {
	if (open) {
		hand.open_compounds();
	}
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
}

const std::vector<std::string> COPPER_MET{ "copper_oxide", "copper", "copper_ion", "water" };

} // namespace

TEST_CASE("compounds: a state at 25 C is told only where the table can tell it: not a lone vapour, not a gap, an element only in its standard state (Stage 1581, review 2)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	const auto state = [&](const char *species) { return cp::substance_of(table, species)->state; };
	CHECK(state("bromine_vapour") == 'n'); // (no liquid bromine in the table: its vapour can exist at 25 C, it is not the stable phase there)
	CHECK(state("oxygen") == 'g'); // (hf 0: its standard state)
	CHECK(state("carbon_dioxide") == 'g'); // (a compound's lone gas row is told by its declared phase, as a lone solid's is)
	CHECK(state("ammonia") == 'g');
	CHECK(state("methane") == 'g');
	CHECK(state("sulfur_dioxide") == 'g');
	CHECK(state("hydrogen_chloride") == 'g');
	// the counts (the TDD's): each substance's state, of the table's own (Stage 1932: calcium chloride's monohydrate and dry salt are
	// solids, and the dry one is the dissolved one's substance, which was told in solution alone)
	std::map<char, int> counts;
	for (const cp::Substance &s : cp::substances(table)) {
		++counts[s.state];
	}
	CHECK_MESSAGE(counts['n'] == 1, "none told: " << counts['n'] << " (bromine alone)");
	CHECK_MESSAGE((counts['s'] == 140 && counts['l'] == 8 && counts['g'] == 12 && counts['a'] == 155), "s " << counts['s'] << ", l " << counts['l'] << ", g " << counts['g'] << ", a " << counts['a']);
	CHECK(state("sodium_hydroxide_aq") == 'a'); // (a solid in the lab only in solution: no state of matter)
	CHECK(state("sulfuric_acid_aq") == 'a');
	CHECK(state("acetic_acid_aq") == 'a');
	CHECK(state("sucrose_aq") == 'a');
	CHECK(state("water") == 'l');
	CHECK(state("mercury") == 'l');
	CHECK(state("sodium_chloride") == 's');
	CHECK(cp::check_CV5(table, cp::substances(table)).empty());
	// the list: none "dissolved" as a state; a solution's alone is a facet of its own (bromine, an element's simple substance, is no row of it)
	const std::set<std::string> met{ "sodium_hydroxide_aq", "bromine_vapour", "bromine_aq", "water", "sucrose_aq" };
	const std::vector<cp::Row> in_solution = cp::compound_rows(table, met, {}, 4);
	CHECK(std::all_of(in_solution.begin(), in_solution.end(), [&](const cp::Row &r) { return cp::substance_of(table, r.species)->state == 'a'; }));
	CHECK(std::any_of(in_solution.begin(), in_solution.end(), [](const cp::Row &r) { return r.species == "sodium_hydroxide_aq"; }));
	CHECK(cp::compound_rows(table, met, "bromine", 0).empty()); // (an element's simple substance is no row: its page is the element's)
	// its page: no chip of a state, never "gas"
	const lab::Tables tables = lab::builtin_tables();
	lab::page::Works works;
	lab::page::SubstancePage page;
	REQUIRE(lab::page::substance_page(table, tables.reactions, nullptr, works, "bromine_vapour", page));
	CHECK(page.state == 'n');
	REQUIRE(lab::page::substance_page(table, tables.reactions, nullptr, works, "oxygen", page));
	CHECK(page.state == 'g');
	REQUIRE(lab::page::substance_page(table, tables.reactions, nullptr, works, "sodium_hydroxide_aq", page));
	CHECK(page.state == 'a');
	// CV5 fires on a state the table cannot tell, and on one it can tell left off
	std::vector<cp::Substance> pages = cp::substances(table);
	const auto at = std::find_if(pages.begin(), pages.end(), [](const cp::Substance &s) { return s.state_species == "bromine_vapour"; });
	REQUIRE(at != pages.end());
	at->state = 'g';
	CHECK(cp::check_CV5(table, pages).rfind("CV5", 0) == 0);
	at->state = 'n';
	pages = cp::substances(table);
	std::find_if(pages.begin(), pages.end(), [](const cp::Substance &s) { return s.state_species == "water"; })->state = 'n';
	CHECK(cp::check_CV5(table, pages).rfind("CV5", 0) == 0);
}

TEST_CASE("compounds: a gas compound met stands under the gases facet, bromine alone has no state, none lies about it (Stage 1581, review: the gases)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	for (const char *gas : { "carbon_dioxide", "ammonia", "methane", "sulfur_dioxide", "hydrogen_chloride" }) {
		const std::vector<cp::Row> rows = cp::compound_rows(table, { gas }, {}, 3);
		REQUIRE_MESSAGE(rows.size() == 1, gas);
		CHECK_MESSAGE(rows[0].species == gas, gas);
		CHECK_MESSAGE(rows[0].state == 'g', gas);
		CHECK_MESSAGE(cp::compound_rows(table, { gas }, {}, 1).empty(), gas << " under solids");
	}
	// ammonia gas beside its solution: still under gases, still a base
	const std::vector<cp::Row> both = cp::compound_rows(table, { "ammonia", "ammonia_aq" }, {}, 3, "base");
	CHECK(both.size() == 1);
	CHECK(cp::substance_of(table, "bromine_vapour")->state == 'n');
	Hand hand;
	hand.remember({ "carbon_dioxide", "ammonia", "bromine_vapour" });
	hand.open_compounds();
	hand.press("compendium:filter:gases");
	CHECK(hand.has_row("carbon_dioxide"));
	CHECK(hand.has_row("ammonia"));
	CHECK_FALSE(hand.has_row("bromine_vapour"));
}

TEST_CASE("compounds: the page of a substance the table tells no state of shows no state chip, a solution's only says so (Stage 1581, review 2)") {
	Hand hand;
	hand.remember({ "sodium_hydroxide_aq", "water" });
	hand.open_compounds();
	hand.press("compendium:open:sodium_hydroxide_aq");
	REQUIRE(hand.ui->compendium_page() == "sodium_hydroxide_aq");
	const std::string text = hand.ui->draw().text;
	CHECK(text.find("this lab keeps it only in solution") != std::string::npos);
	CHECK(text.find("at 25 \xC2\xB0" "C: dissolved") == std::string::npos);
}

TEST_CASE("compounds: a row's name, mark and words are its species' own and its facet its substance's: steam met alone is a gas filed under liquids, and a search finds it by any species met (Stage 1581, review 3)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	const std::vector<cp::Row> only_steam = cp::compound_rows(table, { "steam" });
	REQUIRE(only_steam.size() == 1);
	CHECK(only_steam[0].species == "steam");
	CHECK(only_steam[0].first == "water vapour");
	CHECK(only_steam[0].phase == 'g'); // (its mark and its words are the species' own: a gas, as its name says)
	CHECK(only_steam[0].state == 'l'); // (the facet: water is a liquid at 25 C)
	const std::string said = cp::said(only_steam[0]);
	CHECK(said.find("gas") != std::string::npos);
	CHECK(said.find("liquid") == std::string::npos);
	CHECK(cp::compound_rows(table, { "steam" }, {}, 2).size() == 1); // (under liquids, by its substance)
	CHECK(cp::compound_rows(table, { "steam" }, {}, 3).empty());
	// the search runs over a folded row: any name of any species met finds it ("ice" where water is met too)
	CHECK(cp::compound_rows(table, { "water", "ice" }, "ice").size() == 1);
	CHECK(cp::compound_rows(table, { "water", "steam" }, "vapour").size() == 1); // (steam's own name: "water vapour")
	CHECK(cp::compound_rows(table, { "water" }, "ice").empty()); // (ice not met: no row by it)
}

TEST_CASE("compounds: a substance has the labels of any of its species, ammonia gas is a base beside its solution and hydrogen chloride an acid (Stage 1581, review 4)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	const auto labels = [&](const std::set<std::string> &met) {
		const std::vector<cp::Row> rows = cp::compound_rows(table, met);
		REQUIRE(rows.size() == 1);
		return rows[0].labels;
	};
	const auto has = [](const std::vector<std::string> &l, const char *w) { return std::find(l.begin(), l.end(), w) != l.end(); };
	CHECK(has(labels({ "ammonia", "ammonia_aq" }), "base"));
	CHECK(has(labels({ "ammonia" }), "base"));
	CHECK(has(labels({ "hydrogen_chloride", "hydrochloric_acid_aq" }), "acid"));
	CHECK(has(labels({ "hydrogen_chloride" }), "acid"));
	// the chip stays, and the label's filter finds the row
	CHECK(cp::compound_rows(table, { "ammonia", "ammonia_aq" }, {}, 0, "base").size() == 1);
	// the page too
	const lab::Tables tables = lab::builtin_tables();
	lab::page::Works works;
	lab::page::SubstancePage page;
	REQUIRE(lab::page::substance_page(table, tables.reactions, nullptr, works, "ammonia", page));
	CHECK(has(page.labels, "base"));
}

TEST_CASE("compounds: at a person's pace, every label chip of a compound's, an element's and an ion's page opens a list or the table that holds its substance (Stage 1581, review 1)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	// a compound's page: each label, the list filtered by it holds the compound
	for (const std::string &label : cp::labels_of(table, "copper_oxide")) {
		Hand hand;
		hand.remember(COPPER_MET);
		hand.open_compounds();
		hand.press("compendium:open:copper_oxide");
		hand.press("page:label:" + label);
		CHECK_MESSAGE(hand.ui->compendium_page().empty(), label);
		CHECK_MESSAGE(hand.ui->compendium_view() == "substances", label);
		CHECK_MESSAGE(hand.has_row("copper_oxide"), "the list of " << label << " lacks copper oxide");
	}
	// an element's simple substance (copper's page, "as a substance"): its labels go to the periodic table
	const std::vector<std::string> copper_labels = cp::labels_of(table, "copper");
	CHECK_FALSE(copper_labels.empty());
	for (const std::string &label : copper_labels) {
		Hand hand;
		hand.remember(COPPER_MET);
		to_copper_page(hand);
		hand.press("page:goto:copper");
		REQUIRE(hand.ui->compendium_page() == "copper");
		hand.press("page:label:" + label);
		hand.pause(0.5);
		CHECK_MESSAGE(hand.ui->compendium_page().empty(), label);
		CHECK_MESSAGE(hand.ui->compendium_view() == "periodic table", label);
		CHECK_MESSAGE(hand.seen("ptable:29"), "copper's slot, by " << label);
	}
	// an ion's page, the ions chip off: its labels turn the chip on, and the list holds the ion
	for (const std::string &label : cp::labels_of(table, "copper_ion")) {
		Hand hand;
		hand.remember(COPPER_MET);
		to_copper_page(hand);
		hand.press("page:goto:copper_ion");
		REQUIRE(hand.ui->compendium_page() == "copper_ion");
		hand.press("page:label:" + label);
		hand.pause(0.3);
		CHECK_MESSAGE(hand.ui->compendium_view() == "substances", label);
		CHECK_MESSAGE(hand.has_row("copper_ion"), "the list of " << label << " lacks the copper ion");
	}
}

TEST_CASE("compounds: an element's page names ions in its heading, and the page's header counts what the list counts (Stage 1581, review 6, 8)") {
	Hand hand;
	hand.remember(COPPER_MET);
	to_copper_page(hand);
	const std::string text = hand.ui->draw().text;
	CHECK(text.find("COMPOUNDS AND IONS YOU HAVE MET WITH COPPER") != std::string::npos);
	CHECK(text.find("COMPOUNDS YOU HAVE MET WITH") == std::string::npos);
	hand.press("page:goto:copper_oxide");
	REQUIRE(hand.ui->compendium_page() == "copper_oxide");
	CHECK(hand.ui->draw().text.find("Compendium: compounds you have met (") == std::string::npos); // (Stage 1730: back goes to copper's page, and is said to)
	hand.press("page:back");
	hand.press("page:back");
	REQUIRE(hand.ui->compendium_page() == "copper_oxide"); // (the first one, opened from the list)
	// the list's words and count: substances, not species (water met in three states is one; an element or an ion is none)
	const size_t substances = cp::compound_rows(lab::builtin_table(), { COPPER_MET.begin(), COPPER_MET.end() }).size();
	CHECK(hand.ui->draw().text.find("Compendium: compounds you have met (" + std::to_string(substances) + ")") != std::string::npos);
	CHECK(hand.ui->draw().text.find("substances you have met") == std::string::npos);
}

TEST_CASE("compounds: at a person's pace, the periodic table button of an element's page, opened from the list, shows no frame's jump (SM1) (Stage 1581, review 7)") {
	Hand hand;
	hand.remember(COPPER_MET);
	hand.open_compounds();
	// the list's title, with its real count (the compounds met: copper oxide and water), is drawn at full strength before the page opens
	const std::string title = "Compounds you have met (" + std::to_string(cp::compound_rows(lab::builtin_table(), { COPPER_MET.begin(), COPPER_MET.end() }).size()) + ")";
	REQUIRE(hand.alpha_of(title) == 255);
	to_copper_page(hand, false);
	float bx = 0.0f, by = 0.0f;
	REQUIRE(hand.seen("page:slot:Cu", bx, by));
	hand.glide(bx, by, 0.4);
	hand.pause(0.1);
	REQUIRE(hand.ui->name_at(hand.x, hand.y) == "page:slot:Cu");
	// what the list shows: its title, at its alpha, must never come up at once, nor stand at full strength on the way to the table
	std::vector<int> shown;
	for (int k = 0; k < 40; ++k) {
		hand.held = k == 0;
		hand.frame();
		shown.push_back(std::max(hand.alpha_of(title), 0));
	}
	hand.held = false;
	CHECK(hand.ui->compendium_view() == "periodic table");
	const int step = static_cast<int>(std::ceil(255.0 * (1.0 / 60.0) / 0.15)) + 3;
	for (size_t k = 1; k < shown.size(); ++k) {
		CHECK_MESSAGE(std::abs(shown[k] - shown[k - 1]) <= step, "the list's title, frame " << k << ": " << shown[k - 1] << " to " << shown[k]);
	}
	CHECK(*std::max_element(shown.begin(), shown.end()) <= step); // (the table at once: the list never shows)
}

TEST_CASE("compounds: at a person's pace, an empty list speaks of compounds and points to the periodic table or the ions chip where what matches is one (Stage 1581, review)") {
	{
		Hand hand;
		hand.remember({ "copper" }); // (an element alone)
		hand.open_compounds();
		REQUIRE(hand.ui->compendium_rows().empty());
		CHECK(hand.alpha_of("no compound met yet") == 255);
		CHECK(hand.alpha_of("elements: the periodic table") > 0);
		CHECK(hand.alpha_of("nothing met yet: handle a vessel on the bench, or read a name's card") == -1);
	}
	{
		Hand hand;
		hand.remember({ "copper_ion" }); // (an ion alone)
		hand.open_compounds();
		CHECK(hand.alpha_of("no compound met yet") == 255);
		CHECK(hand.alpha_of("ions: the ions chip") > 0);
		hand.press("compendium:filter:ions");
		CHECK(hand.has_row("copper_ion"));
	}
	{
		Hand hand;
		hand.open_compounds(); // (nothing met)
		CHECK(hand.alpha_of("nothing met yet: handle a vessel on the bench, or read a name's card") == 255);
	}
	{
		Hand hand; // (a search finding an element, an ion, nothing)
		hand.remember({ "water", "copper", "copper_ion" });
		hand.open_compounds();
		float sx = 0.0f, sy = 0.0f;
		REQUIRE(hand.seen("compendium:search", sx, sy));
		hand.glide(sx, sy, 0.4);
		hand.pause(0.1);
		hand.click();
		hand.pause(0.2);
		const auto type = [&](const std::string &word) {
			for (const char c : word) {
				hand.ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
				hand.pause(0.05);
			}
			hand.pause(0.4);
		};
		type("copper");
		CHECK(hand.alpha_of("no compound you have met matches") == 255);
		const std::string hint = "elements: the periodic table; ions: the ions chip"; // (the longest, on a line of its own: inside the notebook)
		CHECK(hand.alpha_of(hint) == 255);
		const std::vector<lab::a11y::Element> tree = hand.ui->elements();
		const lab::a11y::Element *first_tab = find(tree, "notebook:tab:notebook");
		const lab::a11y::Element *close = find(tree, "notebook:close");
		REQUIRE(first_tab != nullptr);
		REQUIRE(close != nullptr);
		const float right = close->x + close->w + 6.0f; // (the notebook's right edge, as the strip test builds it)
		for (const std::string &line : { hint, std::string("no compound you have met matches"), std::string("nothing met yet: handle a vessel on the bench, or read a name's card") }) {
			CHECK_MESSAGE(first_tab->x + static_cast<float>(lab::typeset::width(line, 14.0f)) <= right - 20.0f, "\"" << line << "\" runs past the notebook's right edge");
		}
		for (int k = 0; k < 6; ++k) {
			hand.ui->key(lab::Ui::KeyBackspace);
			hand.pause(0.05);
		}
		type("zzq");
		CHECK(hand.alpha_of("no compound you have met matches") == 255);
	}
}

TEST_CASE("compounds: at a person's pace, two changes of rows inside 0.15 s ease on from what is shown, and an empty list's line does not restart (SM1) (Stage 1581, review 5)") {
	Hand hand;
	hand.remember(met_things());
	hand.open_compounds();
	const auto press_key = [&](uint32_t codepoint) {
		hand.ui->key(lab::Ui::KeyText, codepoint);
		hand.frame();
	};
	float sx = 0.0f, sy = 0.0f;
	REQUIRE(hand.seen("compendium:search", sx, sy));
	hand.glide(sx, sy, 0.4);
	hand.pause(0.1);
	hand.click();
	hand.pause(0.2);
	// fast typing: "s" then (5 frames later, inside 0.15 s) "a": the alphas of every text move a step a frame at most
	const int step = static_cast<int>(std::ceil(255.0 * (1.0 / 60.0) / 0.15)) + 3;
	// (mend) a watched text not drawn is alpha 0, as the other SM1 cases take it: a row that vanishes at once is a jump too (the kept rows
	// of `comp_changed` are what stop it: water and carbon dioxide are half faded out when "a" is typed)
	const std::vector<std::string> watched{ "water", "sodium chloride", "calcium carbonate", "acetic acid", "carbon dioxide" };
	std::map<std::string, std::vector<int>> trace;
	const auto look = [&] {
		for (const std::string &text : watched) {
			trace[text].push_back(std::max(hand.alpha_of(text), 0));
		}
	};
	// the largest step of a trace, and the first sample after which it falls to nothing from above a step ("vanished at once"), -1 none
	const auto worst = [](const std::vector<int> &t) {
		int most = 0;
		for (size_t k = 1; k < t.size(); ++k) {
			most = std::max(most, std::abs(t[k] - t[k - 1]));
		}
		return most;
	};
	look();
	hand.ui->key(lab::Ui::KeyText, 's'); // (a key and then each frame looked at: the clock moves a frame between two looks)
	for (int k = 0; k < 5; ++k) {
		look();
		hand.frame();
	}
	hand.ui->key(lab::Ui::KeyText, 'a'); // (the second change, mid-ease)
	for (int k = 0; k < 40; ++k) {
		look();
		hand.frame();
	}
	std::string ghost;
	for (const std::string &text : watched) {
		CHECK_MESSAGE(worst(trace[text]) <= step, text << " moved " << worst(trace[text]) << " in a frame");
		if (trace[text].back() == 0 && *std::max_element(trace[text].begin() + 6, trace[text].end()) > step) {
			ghost = text; // (a row that was still shown after the second key and is gone at the end: one that went out)
		}
	}
	// the check fires on a corrupted trace: that row dropped at once where the second key came (the kept rows left out)
	REQUIRE_MESSAGE(!ghost.empty(), "no watched row goes out after the second key: the check watches nothing");
	std::vector<int> dropped = trace[ghost];
	for (size_t k = 6; k < dropped.size(); ++k) {
		dropped[k] = 0;
	}
	CHECK_MESSAGE(worst(dropped) > step, ghost << " dropped at once is not seen as a jump");
	// nothing matches: the line comes in; typing on keeps it where it is (no restart from 0)
	for (const char c : std::string("zzq")) {
		press_key(static_cast<uint32_t>(c));
		hand.pause(0.05);
	}
	hand.pause(0.5);
	REQUIRE(hand.ui->compendium_rows().empty());
	REQUIRE(hand.alpha_of("no compound you have met matches") == 255);
	int lowest = 255;
	for (int k = 0; k < 6; ++k) {
		press_key('q');
		for (int f = 0; f < 4; ++f) {
			hand.frame();
			lowest = std::min(lowest, hand.alpha_of("no compound you have met matches"));
		}
	}
	CHECK_MESSAGE(lowest == 255, "the line fell to " << lowest << " as keys were typed into an empty list");
	// and on the way out: the field cleared (rows come, the line fades out), a key 4 frames on (the second change, mid-fade): the line
	// goes on fading from where it is, a step a frame at most, and does not vanish at once
	std::vector<int> out{ hand.alpha_of("no compound you have met matches") };
	hand.ui->key(lab::Ui::KeyEscape);
	for (int k = 0; k < 4; ++k) {
		out.push_back(std::max(hand.alpha_of("no compound you have met matches"), 0));
		hand.frame();
	}
	hand.ui->key(lab::Ui::KeyText, 's');
	for (int k = 0; k < 30; ++k) {
		out.push_back(std::max(hand.alpha_of("no compound you have met matches"), 0));
		hand.frame();
	}
	for (size_t k = 1; k < out.size(); ++k) {
		CHECK_MESSAGE(std::abs(out[k] - out[k - 1]) <= step, "the line going out, sample " << k << ": " << out[k - 1] << " to " << out[k]);
	}
	CHECK(out[4] > 0); // (half faded when the second change came)
	CHECK(out.back() == 0);
}

TEST_CASE("compounds: a gas's or a solid's solution is no gas or solid: its row stands under \"in solution\", its page names the substance whose state it is (Stage 1581, review 3)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	// each pair class the table folds (a gas and its solution: carbon dioxide, ammonia, hydrogen chloride, sulfur dioxide; a solid and its
	// solution: 22 salts, sodium chloride first; no liquid and its solution), by what is met of it
	for (const auto &[dry, wet] : std::vector<std::pair<const char *, const char *>>{ { "hydrogen_chloride", "hydrochloric_acid_aq" }, { "ammonia", "ammonia_aq" }, { "carbon_dioxide", "carbon_dioxide_aq" }, { "sulfur_dioxide", "sulfur_dioxide_aq" }, { "sodium_chloride", "sodium_chloride_aq" } }) {
		const char dry_state = cp::substance_of(table, dry)->state;
		REQUIRE_MESSAGE((dry_state == 'g' || dry_state == 's'), dry);
		const int facet = dry_state == 'g' ? 3 : 1;
		// the solution alone: in solution, under no other facet
		const std::vector<cp::Row> alone = cp::compound_rows(table, { wet });
		REQUIRE_MESSAGE(alone.size() == 1, wet);
		CHECK_MESSAGE(alone[0].species == wet, wet);
		CHECK_MESSAGE(alone[0].state == 'a', wet);
		CHECK_MESSAGE(cp::compound_rows(table, { wet }, {}, facet).empty(), wet << " under " << cp::STATE_FILTERS[facet]);
		CHECK_MESSAGE(cp::compound_rows(table, { wet }, {}, 4).size() == 1, wet << " not in solution");
		CHECK_MESSAGE(cp::check_CV1_rows(table, alone, false).empty(), wet);
		// both met: the row is the dry species', under its state
		const std::vector<cp::Row> both = cp::compound_rows(table, { dry, wet });
		REQUIRE_MESSAGE(both.size() == 1, dry);
		CHECK_MESSAGE(both[0].species == dry, dry);
		CHECK_MESSAGE(both[0].state == dry_state, dry);
		CHECK_MESSAGE(cp::compound_rows(table, { dry, wet }, {}, facet).size() == 1, dry);
		// the corruption the clause holds: a solution's row filed under the gas's state fails CV1r
		std::vector<cp::Row> bad = alone;
		bad[0].state = dry_state;
		CHECK_MESSAGE(cp::check_CV1_rows(table, bad, false).rfind("CV1", 0) == 0, wet);
	}
	// the page of hydrochloric acid, the solution: its own phase, and the gas named as the one at 25 C; the facets at a person's pace
	for (const auto &[wet, gas_name] : std::vector<std::pair<const char *, const char *>>{ { "hydrochloric_acid_aq", "hydrogen chloride at 25 \xC2\xB0" "C: gas" }, { "ammonia_aq", "ammonia at 25 \xC2\xB0" "C: gas" } }) {
		Hand hand;
		hand.remember({ wet });
		hand.open_compounds();
		hand.press("compendium:filter:gases");
		CHECK_MESSAGE(hand.ui->compendium_rows().empty(), wet << " listed under gases");
		hand.press("compendium:filter:in solution");
		CHECK_MESSAGE(hand.has_row(wet), wet);
		hand.press(std::string("compendium:open:") + wet);
		REQUIRE(hand.ui->compendium_page() == wet);
		CHECK_MESSAGE(hand.alpha_of(gas_name) == 255, wet << ": no \"" << gas_name << "\" chip");
		CHECK_MESSAGE(hand.alpha_of("at 25 \xC2\xB0" "C: gas") == -1, wet << " claims to be a gas");
		CHECK_MESSAGE(hand.alpha_of("dissolved") == 255, wet);
	}
}

// ---- the mend after the third review (Stage 1581, "After the pass")

namespace {
// a page's text after a row's "›" is pressed (the ions chip first where the substance is an ion)
std::string page_text_of(const std::vector<std::string> &met, const std::string &species, bool ions = false) {
	Hand hand;
	hand.remember(met);
	hand.open_compounds();
	if (ions) {
		hand.press("compendium:filter:ions");
	}
	hand.press("compendium:open:" + species);
	REQUIRE(hand.ui->compendium_page() == species);
	return hand.ui->draw().text;
}
const char *const ONLY = "this lab keeps it only in solution";
} // namespace

TEST_CASE("compounds: \"only in solution\" is said where the table holds no dry species of the formula or a hydrate of it, and of no ion (Stage 1581, mend 1)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	const auto only = [&](const char *species) { return cp::kept_only_dissolved(table, *cp::substance_of(table, species)); };
	CHECK(only("sodium_hydroxide_aq")); // (no NaOH solid in the table)
	CHECK_FALSE(only("lead_dichloro")); // (lead(II) chloride, PbCl2, is a solid there)
	CHECK_FALSE(only("iron_ii_sulfate_aq")); // (FeSO4.7H2O, .4H2O, .H2O)
	CHECK_FALSE(only("magnesium_chloride_aq"));
	CHECK_FALSE(only("barium_chloride_aq"));
	CHECK_FALSE(only("sodium_thiosulfate_aq"));
	CHECK_FALSE(only("sulfate_ion")); // (an ion)
	CHECK_FALSE(only("water"));
	// the rule held over the whole table, by a replica: a substance said so has no dry species with its formula or its formula and water
	for (const cp::Substance &s : cp::substances(table)) {
		bool dry = false;
		for (const chem::SpeciesDef &d : table.all_species()) {
			const std::string f(d.formula);
			dry = dry || (!d.wall && d.phase != chem::Phase::Aqueous && (f == s.formula || (f.rfind(s.formula + ".", 0) == 0 && f.size() >= 3 && f.compare(f.size() - 3, 3, "H2O") == 0)));
		}
		CHECK_MESSAGE(cp::kept_only_dissolved(table, s) == (s.state == 'a' && s.kind != cp::Kind::Ion && !dry), s.key);
	}
}

TEST_CASE("compounds: the page of a dissolved substance whose formula has a solid or a hydrate, and an ion's, does not say it is kept only in solution; sodium hydroxide's still does (Stage 1581, mend 1)") {
	CHECK(page_text_of({ "sodium_hydroxide_aq" }, "sodium_hydroxide_aq").find(ONLY) != std::string::npos);
	CHECK(page_text_of({ "lead_dichloro" }, "lead_dichloro").find(ONLY) == std::string::npos);
	CHECK(page_text_of({ "iron_ii_sulfate_aq" }, "iron_ii_sulfate_aq").find(ONLY) == std::string::npos);
	CHECK(page_text_of({ "sulfate_ion" }, "sulfate_ion", true).find(ONLY) == std::string::npos);
}

TEST_CASE("compounds: at a person's pace, the ions chip changes none of the label chips (SM1): each stays in its place at its strength, frame by frame (Stage 1581, mend 2)") {
	Hand hand;
	hand.remember(met_things());
	hand.open_compounds();
	const std::vector<std::string> labels = cp::labels_of(lab::builtin_table(), "sulfate_ion");
	REQUIRE_FALSE(labels.empty());
	std::vector<std::string> names{ "compendium:label:salt", "compendium:label:acid", "compendium:label:base" };
	for (const std::string &l : labels) {
		names.push_back("compendium:label:" + l);
	}
	float wx = 0.0f, wy = 0.0f;
	REQUIRE(hand.seen("compendium:filter:ions", wx, wy));
	hand.glide(wx, wy, 0.4);
	hand.pause(0.1);
	REQUIRE(hand.ui->name_at(hand.x, hand.y) == "compendium:filter:ions");
	struct Mark {
		bool seen;
		float x, y;
		int alpha;
	};
	const auto look = [&] {
		std::vector<Mark> v;
		for (const std::string &n : names) {
			Mark m{ false, 0.0f, 0.0f, hand.alpha_of(n.substr(n.rfind(':') + 1)) };
			m.seen = hand.ui->locate(n, m.x, m.y);
			v.push_back(m);
		}
		return v;
	};
	for (int round = 0; round < 2; ++round) { // (on, then off)
		std::vector<Mark> was = look();
		for (int k = 0; k < 40; ++k) {
			hand.held = k == 0;
			hand.frame();
			const std::vector<Mark> now = look();
			for (size_t i = 0; i < now.size(); ++i) {
				CHECK_MESSAGE(now[i].seen == was[i].seen, names[i] << " appeared or vanished in frame " << k << ", round " << round);
				if (now[i].seen && was[i].seen) {
					CHECK_MESSAGE((std::fabs(now[i].x - was[i].x) <= 1.0f && std::fabs(now[i].y - was[i].y) <= 1.0f), names[i] << " moved in frame " << k);
					CHECK_MESSAGE(std::abs(now[i].alpha - was[i].alpha) <= 5, names[i] << " changed strength in frame " << k);
				}
			}
			was = now;
		}
	}
	// a label only ions have, pressed with the chip off, turns the chip on (the list would be empty else)
	hand.press("compendium:label:anion");
	CHECK(hand.has_row("sulfate_ion"));
}

TEST_CASE("compounds: a folded substance's page links each other state met, so every species of it is reached by presses from the list (Stage 1581, mend 3)") {
	for (const std::vector<std::string> &met : { std::vector<std::string>{ "water", "ice", "steam" }, std::vector<std::string>{ "ammonia", "ammonia_aq" }, std::vector<std::string>{ "carbon_dioxide", "carbon_dioxide_aq" } }) {
		Hand hand;
		hand.remember(met);
		hand.open_compounds();
		const std::vector<std::string> rows = hand.ui->compendium_rows();
		REQUIRE(rows.size() == 1);
		hand.press("compendium:open:" + rows[0]);
		std::set<std::string> reached{ hand.ui->compendium_page() };
		for (const std::string &other : met) {
			if (other == rows[0]) {
				continue;
			}
			CHECK_MESSAGE(hand.seen("page:goto:" + other), other << " not linked from " << rows[0]);
			hand.press("page:goto:" + other);
			reached.insert(hand.ui->compendium_page());
			CHECK(hand.ui->compendium_page() == other);
			CHECK(hand.seen("page:goto:" + rows[0]) == true); // (and back to the row's species)
			hand.press("page:goto:" + rows[0]);
			CHECK(hand.ui->compendium_page() == rows[0]);
		}
		CHECK(reached.size() == met.size());
	}
}

// ---- the third pass (Stage 1581)

TEST_CASE("compounds: at a person's pace, the gas hydrogen chloride is a row named hydrogen chloride, a gas under the gases, and no gas is called hydrochloric acid, the flask of the acid handled or the gas met (Stage 1581, the third pass)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	// the flask of the acid, handled on the bench as the game meets species (meet_frame): whatever it holds is met, and no row of a gas
	// carries the solution's name. (The flask holds ions and, where it gives any off, a trace of the gas; the test holds the rule for whichever is met.)
	{
		Hand hand("data/benches/buffer.json");
		hand.press("item:hcl");
		hand.pause(0.3);
		const std::vector<std::string> met = hand.ui->met_substances();
		CHECK(std::find(met.begin(), met.end(), "hydrochloric_acid_aq") == met.end()); // (retired: never held)
		for (const cp::Row &r : cp::compound_rows(table, std::set<std::string>(met.begin(), met.end()), {}, 0, {}, true)) {
			CHECK_MESSAGE((r.first != "hydrochloric acid" || r.phase == 'a'), r.species << " is called hydrochloric acid and is no solution");
		}
	}
	// the gas met (a trace the flask gives off, a card read): its row on the screen, its name, mark and facet
	Hand hand;
	hand.remember({ "hydrogen_chloride" });
	hand.open_compounds();
	const std::vector<cp::Row> rows = cp::compound_rows(table, { "hydrogen_chloride" });
	REQUIRE(rows.size() == 1);
	CHECK(rows[0].first == "hydrogen chloride");
	CHECK(rows[0].phase == 'g');
	CHECK(rows[0].state == 'g');
	CHECK(hand.alpha_of("hydrogen chloride") > 0);
	CHECK(hand.alpha_of("hydrochloric acid") < 0);
	hand.press("compendium:filter:gases");
	CHECK(hand.has_row("hydrogen_chloride"));
	hand.press("compendium:filter:in solution");
	CHECK_FALSE(hand.has_row("hydrogen_chloride"));
	// both met: one row, the dry species' (the design: the gas stands for the substance, under its state), named for the gas, never the acid's name
	const std::vector<cp::Row> both = cp::compound_rows(table, { "hydrogen_chloride", "hydrochloric_acid_aq" });
	REQUIRE(both.size() == 1);
	CHECK(both[0].species == "hydrogen_chloride");
	CHECK(both[0].first == "hydrogen chloride");
	CHECK(cp::compound_rows(table, { "hydrogen_chloride", "hydrochloric_acid_aq" }, "hydrochloric").size() == 1); // (the search still finds it by the acid's name)
	// the solution met alone: the acid, under "in solution"
	const std::vector<cp::Row> acid = cp::compound_rows(table, { "hydrochloric_acid_aq" }, {}, 4);
	REQUIRE(acid.size() == 1);
	CHECK(acid[0].first == "hydrochloric acid");
}

TEST_CASE("compounds: at a person's pace, an other state's row says its phase, in the row and in the link's words (Stage 1581, the third pass)") {
	Hand hand;
	hand.remember({ "ammonia", "ammonia_aq" });
	hand.open_compounds();
	hand.press("compendium:open:ammonia");
	const std::vector<lab::a11y::Element> tree = hand.ui->elements();
	const lab::a11y::Element *link = find(tree, "page:goto:ammonia_aq");
	REQUIRE(link != nullptr);
	CHECK(link->label.find("dissolved") != std::string::npos);
	CHECK(hand.alpha_of("dissolved") > 0);
}

TEST_CASE("compounds: at a person's pace, a label only ions have, pressed while a state filter is held, lists the ion (Stage 1581, the third pass)") {
	Hand hand;
	hand.remember(met_things());
	hand.open_compounds();
	hand.press("compendium:filter:solids");
	hand.press("compendium:label:anion");
	CHECK(hand.has_row("sulfate_ion"));
	CHECK_FALSE(hand.ui->compendium_rows().empty());
}

TEST_CASE("compounds: at a person's pace, an empty list's hint and message ease by their own words when the list stays empty across a change: none comes or goes in a frame (SM1) (Stage 1581, the withdrawn sign-off)") {
	Hand hand;
	hand.remember({ "copper" }); // (an element alone: the list is empty, its hint names the periodic table)
	hand.open_compounds();
	const int step = static_cast<int>(std::ceil(255.0 * (1.0 / 60.0) / 0.15)) + 3;
	const std::string hint = "elements: the periodic table", message = "no compound you have met matches";
	float sx = 0.0f, sy = 0.0f;
	REQUIRE(hand.seen("compendium:search", sx, sy));
	hand.glide(sx, sy, 0.4);
	hand.pause(0.1);
	hand.click();
	hand.pause(0.2);
	for (const char c : std::string("copper")) {
		hand.ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
		hand.pause(0.05);
	}
	hand.pause(0.5);
	REQUIRE(hand.ui->compendium_rows().empty());
	REQUIRE(hand.alpha_of(hint) == 255);
	REQUIRE(hand.alpha_of(message) == 255);
	// the hint's trace after a key (frame by frame), the message's beside it
	const auto trace = [&](const std::function<void()> &change, int frames) {
		std::vector<int> h{ std::max(hand.alpha_of(hint), 0) }, m{ std::max(hand.alpha_of(message), 0) };
		change();
		for (int k = 0; k < frames; ++k) {
			h.push_back(std::max(hand.alpha_of(hint), 0));
			m.push_back(std::max(hand.alpha_of(message), 0));
			hand.frame();
		}
		return std::make_pair(h, m);
	};
	const auto worst = [](const std::vector<int> &t) {
		int most = 0;
		for (size_t k = 1; k < t.size(); ++k) {
			most = std::max(most, std::abs(t[k] - t[k - 1]));
		}
		return most;
	};
	// "copper " to "copper z" (the search forgives a slip, so a second word: one nothing is near): nothing now matches but the list stays empty:
	// the hint goes out, the message stays
	hand.ui->key(lab::Ui::KeyText, ' ');
	hand.pause(0.5);
	REQUIRE(hand.alpha_of(hint) == 255);
	auto [out_h, out_m] = trace([&] { hand.ui->key(lab::Ui::KeyText, 'z'); }, 30);
	CHECK_MESSAGE(worst(out_h) <= step, "the hint going out moved " << worst(out_h) << " in a frame");
	CHECK_MESSAGE(worst(out_m) <= step, "the message moved " << worst(out_m) << " in a frame");
	CHECK(out_h.back() == 0);
	CHECK(out_m.back() == 255);
	CHECK(*std::max_element(out_h.begin() + 2, out_h.begin() + 6) > 0); // (still shown a few frames on: it fades, it does not vanish)
	// and back: the hint comes in by steps
	auto [in_h, in_m] = trace([&] { hand.ui->key(lab::Ui::KeyBackspace); }, 30);
	CHECK_MESSAGE(worst(in_h) <= step, "the hint coming in moved " << worst(in_h) << " in a frame");
	CHECK_MESSAGE(worst(in_m) <= step, "the message moved " << worst(in_m) << " in a frame");
	CHECK(in_h.back() == 255);
	// a state chip on the empty list: the hint is not given where a state is held, and goes out by steps
	float cx = 0.0f, cy = 0.0f;
	REQUIRE(hand.seen("compendium:filter:solids", cx, cy));
	hand.glide(cx, cy, 0.4);
	hand.pause(0.1);
	REQUIRE(hand.ui->name_at(hand.x, hand.y) == "compendium:filter:solids");
	auto [chip_h, chip_m] = trace([&] { hand.held = true; hand.frame(); hand.held = false; }, 30);
	CHECK_MESSAGE(worst(chip_h) <= step, "the hint going out by a chip moved " << worst(chip_h) << " in a frame");
	CHECK_MESSAGE(worst(chip_m) <= step, "the message moved " << worst(chip_m) << " in a frame");
	CHECK(chip_h.back() == 0);
}

// ---- Stage 1613 (SM1): a species met while the list is open lays it anew as a search's change does: the new rows ease in, the rows below
// glide, an empty line fades, the scroll stays where it is. The species is met as the game meets them: the jar handled on the bench
// (a press on "item:jar" is the lab's meet_frame), the notebook open beside it.
namespace {

struct Trace {
	std::map<std::string, std::vector<float>> y; // a row's top each frame it is on the screen (-1000 where it is not)
	std::map<std::string, std::vector<int>> alpha; // a text's alpha each frame (0 where it is not drawn)
	std::vector<float> card; // (Stage 1613) the share of the card named CARD each frame (0 where there is none)
	std::vector<std::map<std::string, std::array<float, 3>>> chips; // (Stage 1613) each frame, each text drawn on the label chips' lines: x, y, alpha
};

// the texts drawn on the label chips' two lines (the notebook's top 64 + 176 + 34 on, above the list at 64 + 280)
std::map<std::string, std::array<float, 3>> chip_texts(Hand &hand) {
	std::map<std::string, std::array<float, 3>> out;
	const lab::DrawList &list = hand.ui->draw();
	for (const lab::DrawCommand &c : list.commands) {
		if (c.type == lab::DrawCommand::Text && c.y > 270.0f && c.y < 335.0f && c.x > 800.0f) {
			out[list.text.c_str() + c.first] = { c.x, c.y, static_cast<float>(c.color & 0xffu) };
		}
	}
	return out;
}

float card_share(const lab::Ui &ui, const std::string &name) {
	for (const lab::Ui::NameCardView &c : ui.name_cards()) {
		if (c.name == name) {
			return c.share;
		}
	}
	return 0.0f;
}

// the hand to the jar and a press on it, every frame from the first of the glide to FRAMES after the press looked at (the lab
// meets what it handles in whichever frame it does: the trace holds them all)
Trace handle_jar(Hand &hand, const std::vector<std::string> &rows, const std::vector<std::string> &texts, int frames, const std::string &card = {}) {
	float jx = 0.0f, jy = 0.0f;
	REQUIRE_MESSAGE(hand.seen("item:jar", jx, jy), "the jar is not on the screen");
	Trace t;
	const auto look = [&] {
		hand.frame();
		for (const std::string &r : rows) {
			float px = 0.0f, py = 0.0f;
			t.y[r].push_back(hand.seen("compendium:" + r, px, py) ? py : -1000.0f);
		}
		for (const std::string &s : texts) {
			t.alpha[s].push_back(std::max(hand.alpha_of(s), 0));
		}
		if (!card.empty()) {
			t.card.push_back(card_share(*hand.ui, card));
		}
		t.chips.push_back(chip_texts(hand));
	};
	const float ax = hand.x, ay = hand.y;
	for (int k = 1; k <= 24; ++k) { // (the glide, 0.4 s)
		const double u = k / 24.0;
		const float e = static_cast<float>(u * u * u * (10.0 - 15.0 * u + 6.0 * u * u));
		hand.x = ax + (jx - ax) * e;
		hand.y = ay + (jy - ay) * e;
		look();
	}
	for (int k = 0; k < 6; ++k) {
		look();
	}
	REQUIRE_MESSAGE(hand.ui->name_at(hand.x, hand.y) == "item:jar", "at the jar: " << hand.ui->name_at(hand.x, hand.y));
	for (int k = 0; k < frames; ++k) {
		hand.held = k == 0;
		look();
	}
	hand.held = false;
	return t;
}

const int STEP_1613 = static_cast<int>(std::ceil(255.0 * (1.0 / 60.0) / 0.15)) + 3; // (the views' own limit: a card's fade)

// the label chips frame by frame: none comes, goes or jumps at once (its strength by the views' step, its place by a step of the glide)
void check_chips(const Trace &t) {
	for (size_t k = 1; k < t.chips.size(); ++k) {
		std::set<std::string> names;
		for (const auto &[n, v] : t.chips[k]) {
			names.insert(n);
		}
		for (const auto &[n, v] : t.chips[k - 1]) {
			names.insert(n);
		}
		for (const std::string &n : names) {
			const auto now = t.chips[k].find(n), was = t.chips[k - 1].find(n);
			const float a1 = now == t.chips[k].end() ? 0.0f : now->second[2], a0 = was == t.chips[k - 1].end() ? 0.0f : was->second[2];
			CHECK_MESSAGE(std::fabs(a1 - a0) <= static_cast<float>(STEP_1613), "chip \"" << n << "\", frame " << k << ": alpha " << a0 << " to " << a1);
			if (now != t.chips[k].end() && was != t.chips[k - 1].end()) {
				CHECK_MESSAGE((std::fabs(now->second[0] - was->second[0]) <= 30.0f && std::fabs(now->second[1] - was->second[1]) <= 30.0f), "chip \"" << n << "\", frame " << k << " moved at once");
			}
		}
	}
}

bool chips_changed(const Trace &t) { // the chips drawn at the end are not the ones drawn at the start
	std::set<std::string> a, b;
	for (const auto &[n, v] : t.chips.front()) {
		a.insert(n);
	}
	for (const auto &[n, v] : t.chips.back()) {
		b.insert(n);
	}
	return a != b;
}

void check_eased(const Trace &t) {
	for (const auto &[text, a] : t.alpha) {
		for (size_t k = 1; k < a.size(); ++k) {
			CHECK_MESSAGE(std::abs(a[k] - a[k - 1]) <= STEP_1613, text << ", frame " << k << ": " << a[k - 1] << " to " << a[k]);
		}
	}
	for (const auto &[row, ys] : t.y) {
		for (size_t k = 1; k < ys.size(); ++k) {
			if (ys[k] > -999.0f && ys[k - 1] > -999.0f) {
				CHECK_MESSAGE(std::fabs(ys[k] - ys[k - 1]) <= 44.0f * 6.0f / 9.0f, row << " jumped " << std::fabs(ys[k] - ys[k - 1]) << " px in frame " << k);
			}
		}
	}
}

} // namespace

TEST_CASE("compounds: at a person's pace, a species met with the list open eases in: the new row fades in, the rows below glide down, none changes at once (SM1) (Stage 1613)") {
	Hand hand;
	hand.remember({ "water" });
	hand.open_compounds();
	REQUIRE(hand.has_row("water"));
	REQUIRE_FALSE(hand.has_row("malachite"));
	float wx = 0.0f, wy0 = 0.0f;
	REQUIRE(hand.seen("compendium:water", wx, wy0));
	const Trace t = handle_jar(hand, { "water", "malachite" }, { "water", "malachite" }, 40);
	REQUIRE(hand.has_row("malachite"));
	check_eased(t);
	// the new row came in over frames (not at full strength in one), and the row below went down by the new rows' room, over frames
	const std::vector<int> &m = t.alpha.at("malachite");
	CHECK(m.back() == 255);
	CHECK(std::count_if(m.begin(), m.end(), [](int a) { return a > 0 && a < 255; }) >= 4);
	const std::vector<float> &w = t.y.at("water");
	REQUIRE(w.back() > -999.0f);
	CHECK(w.back() >= wy0 + 44.0f); // (malachite's row, and its letter's head, above it)
	CHECK(std::count_if(w.begin() + 1, w.end(), [&](float y) { return y > wy0 + 0.5f && y < w.back() - 0.5f; }) >= 4);
	const std::vector<int> &wa = t.alpha.at("water");
	CHECK(*std::min_element(wa.begin(), wa.end()) == 255); // (it stays)
}

TEST_CASE("compounds: at a person's pace, a species met into an empty list fades the empty line out as the row fades in (SM1) (Stage 1613)") {
	Hand hand;
	hand.remember({});
	hand.open_compounds();
	const std::string line = "nothing met yet: handle a vessel on the bench, or read a name's card";
	REQUIRE(hand.alpha_of(line) == 255);
	const Trace t = handle_jar(hand, { "malachite" }, { line, "malachite" }, 40);
	REQUIRE(hand.has_row("malachite"));
	check_eased(t);
	const std::vector<int> &l = t.alpha.at(line);
	CHECK(l.back() == 0);
	CHECK(std::count_if(l.begin(), l.end(), [](int a) { return a > 0 && a < 255; }) >= 4); // (faded, not cut)
	CHECK(t.alpha.at("malachite").back() == 255);
}

TEST_CASE("compounds: at a person's pace, a species met with the list scrolled keeps the scroll: no row is sent to the top (SM1) (Stage 1613)") {
	Hand hand;
	std::vector<std::string> met{ "sodium_chloride", "sodium_chloride_aq", "copper_sulfate_pentahydrate", "copper_sulfate", "water", "hydrochloric_acid_aq", "sodium_hydroxide_aq", "calcium_carbonate",
		"copper_oxide", "carbon_dioxide", "silver_chloride", "barium_sulfate", "acetic_acid_aq", "ammonia_aq", "ethanol", "sodium_bicarbonate", "sodium_carbonate", "potassium_nitrate", "calcium_hydroxide" };
	hand.remember(met);
	hand.open_compounds();
	std::vector<std::string> in_sight;
	for (const std::string &r : hand.ui->compendium_rows()) {
		in_sight.push_back(r);
	}
	REQUIRE(in_sight.size() >= 14); // (more than the list holds: it scrolls)
	float lx = 0.0f, ly = 0.0f;
	REQUIRE(hand.seen("compendium:" + in_sight.front(), lx, ly));
	hand.glide(lx + 80.0f, ly, 0.4);
	for (int notch = 0; notch < 6; ++notch) { // (a person's wheel: a notch a tenth of a second)
		hand.ui->zoom(hand.x, hand.y, 1.0f / 1.1f);
		hand.pause(0.1);
	}
	hand.pause(0.8);
	std::string watched;
	float start = 0.0f;
	for (const std::string &r : in_sight) { // the last of the rows wholly in sight: the one the scroll took the most
		float px = 0.0f, py = 0.0f;
		if (hand.seen("compendium:" + r, px, py) && py > 200.0f && py < 800.0f) {
			watched = r;
			start = py;
		}
	}
	REQUIRE_FALSE(watched.empty());
	REQUIRE_FALSE(hand.seen("compendium:" + in_sight.front())); // (the first rows are scrolled out of sight)
	const Trace t = handle_jar(hand, { watched }, { watched }, 40);
	REQUIRE(hand.has_row("malachite"));
	check_eased(t);
	const std::vector<float> &ys = t.y.at(watched);
	REQUIRE_MESSAGE(ys.back() > -999.0f, watched << " left the list: sent to the top");
	CHECK_MESSAGE(std::fabs(ys.back() - start) <= 80.0f, watched << " moved " << ys.back() - start << " px: the list was not left where it was"); // (at most the new row and its head: 70 px; sent to the top, it would be most of the six notches, 264)
}

TEST_CASE("compounds: at a person's pace, the keyboard reaches the periodic table button, and Enter on it opens the table as the press does (Stage 1613)") {
	Hand hand;
	hand.remember(met_things());
	hand.open_compounds();
	std::string reached;
	for (int k = 0; k < 400 && reached != "compendium:ptable"; ++k) {
		hand.ui->key(lab::Ui::KeyTab);
		hand.pause(0.05);
		reached = hand.ui->focused();
	}
	REQUIRE_MESSAGE(reached == "compendium:ptable", "Tab never came to the button: " << reached);
	hand.ui->key(lab::Ui::KeyEnter);
	hand.pause(0.4);
	CHECK(hand.ui->compendium_view() == "periodic table");
	CHECK(hand.seen("ptable:29"));
	// and the table's slots are reached by Tab on from there
	std::string on;
	for (int k = 0; k < 400 && on.rfind("ptable:", 0) != 0; ++k) {
		hand.ui->key(lab::Ui::KeyTab);
		hand.pause(0.05);
		on = hand.ui->focused();
	}
	CHECK_MESSAGE(on.rfind("ptable:", 0) == 0, "Tab never came to a slot of the table: " << on);
}

TEST_CASE("compounds: at a person's pace, a label only ions have, pressed with the ions chip already on and a state filter held, lists the ion (Stage 1613)") {
	Hand hand;
	hand.remember(met_things());
	hand.open_compounds();
	hand.press("compendium:filter:ions");
	hand.press("compendium:filter:solids");
	hand.press("compendium:label:anion");
	CHECK(hand.has_row("sulfate_ion"));
	CHECK_FALSE(hand.ui->compendium_rows().empty());
	CHECK(hand.alpha_of("no compound you have met matches") < 0);
}

// ---- Stage 1613 (review): a species met lays the list anew only where its rows or lines really change; a card open on a row that stays stays
namespace {

// a row's card opened by the pointer resting on its name (a press elsewhere would let go of a card, so the jar is handled by the keyboard:
// focus on it, Enter), the rows and the card traced from the Enter on
Trace handle_jar_with_card(Hand &hand, const std::string &species, const std::vector<std::string> &rows, const std::vector<std::string> &texts) {
	float nx = 0.0f, ny = 0.0f;
	REQUIRE(hand.seen("name:" + species, nx, ny));
	hand.glide(nx, ny, 0.4);
	hand.pause(0.8);
	REQUIRE_MESSAGE(card_share(*hand.ui, "name:" + species) == doctest::Approx(1.0f), "the row's card is open");
	hand.ui->focus("item:jar"); // (the keyboard's focus goes to the jar; the pointer stays on the row)
	hand.pause(0.1);
	REQUIRE(hand.ui->focused() == "item:jar");
	REQUIRE(card_share(*hand.ui, "name:" + species) == doctest::Approx(1.0f)); // (the focus lets go of nothing)
	Trace t;
	hand.ui->key(lab::Ui::KeyEnter);
	for (int k = 0; k < 40; ++k) {
		hand.frame();
		for (const std::string &r : rows) {
			float px = 0.0f, py = 0.0f;
			t.y[r].push_back(hand.seen("compendium:" + r, px, py) ? py : -1000.0f);
		}
		for (const std::string &s : texts) {
			t.alpha[s].push_back(std::max(hand.alpha_of(s), 0));
		}
		t.card.push_back(card_share(*hand.ui, "name:" + species));
	}
	return t;
}

} // namespace

TEST_CASE("compounds: at a person's pace, a species that adds no row met with a row's card open changes nothing: the card stays, no row eases (SM1) (Stage 1613)") {
	Hand hand;
	hand.remember({ "malachite", "carbon_dioxide", "steam" }); // (the jar then meets its air's nitrogen and oxygen alone: elements' simple substances, no row)
	hand.open_compounds();
	const std::vector<std::string> before = hand.ui->compendium_rows();
	const Trace t = handle_jar_with_card(hand, "malachite", { "malachite" }, { "malachite" });
	const std::vector<std::string> met = hand.ui->met_substances();
	REQUIRE(std::find(met.begin(), met.end(), "nitrogen") != met.end()); // (it was met: the stamp moved)
	CHECK(hand.ui->compendium_rows() == before);
	for (size_t k = 0; k < t.card.size(); ++k) {
		CHECK_MESSAGE(t.card[k] == doctest::Approx(1.0f), "the card, frame " << k << ": " << t.card[k]);
	}
	for (const int a : t.alpha.at("malachite")) {
		CHECK(a == 255);
	}
	for (const float y : t.y.at("malachite")) {
		CHECK(y == doctest::Approx(t.y.at("malachite").front()));
	}
}

TEST_CASE("compounds: at a person's pace, a compound met that adds rows under a row whose card is open: the card stays with its row, the new rows ease (SM1) (Stage 1613)") {
	Hand hand;
	hand.remember({ "ethanol" }); // ("alcohol": first of the list; the jar's malachite, carbon dioxide and water vapour come in under it)
	hand.open_compounds();
	const Trace t = handle_jar_with_card(hand, "ethanol", { "ethanol", "malachite" }, { "alcohol", "malachite" });
	REQUIRE(hand.has_row("malachite"));
	check_eased(t);
	for (size_t k = 0; k < t.card.size(); ++k) {
		CHECK_MESSAGE(t.card[k] == doctest::Approx(1.0f), "the card, frame " << k << ": " << t.card[k]);
	}
	CHECK(t.alpha.at("malachite").back() == 255);
}

TEST_CASE("compounds: at a person's pace, with a state chip held, species met in one frame that add no row come before one that does: the row still eases in (SM1) (Stage 1613, review)") {
	for (const char *chip : { "gases", "liquids" }) {
		CAPTURE(chip);
		const bool gases = std::string(chip) == "gases";
		Hand hand;
		hand.remember({ gases ? "ammonia" : "ethanol" });
		hand.open_compounds();
		hand.press(std::string("compendium:filter:") + chip);
		const std::string added = gases ? "carbon_dioxide" : "steam"; // (the jar's malachite, a solid, adds no row under either chip: the next species of its frame does)
		REQUIRE_FALSE(hand.has_row(added));
		const Trace t = handle_jar(hand, { gases ? "ammonia" : "ethanol", added }, { gases ? "carbon dioxide" : "water vapour" }, 40);
		REQUIRE(hand.has_row(added));
		check_eased(t);
		const std::vector<int> &a = t.alpha.at(gases ? "carbon dioxide" : "water vapour");
		CHECK(a.back() == 255);
		CHECK(std::count_if(a.begin(), a.end(), [](int v) { return v > 0 && v < 255; }) >= 4); // (faded in, not at full strength at once)
	}
}

TEST_CASE("compounds: at a person's pace, a second vessel that adds a row, handled a few frames into the first one's ease: the swap goes on, no row jumps (SM1) (Stage 1613, review)") {
	Hand hand("data/benches/demo.json"); // (the demo bench: the jar's malachite, then the acid's water and sulfuric acid: each a row of its own; both left of the notebook)
	hand.ui->set_card_facts(true); // (Stage 1773: the older card's rows, which this reads; the player's default is the bar alone)
	hand.remember({ "ethanol" });
	hand.open_compounds();
	Trace t;
	const std::vector<std::string> rows{ "ethanol", "malachite", "water", "sulfuric_acid_aq" };
	const std::vector<std::string> texts{ "alcohol", "malachite" }; // (the rows' positions are watched for all; "water" and "sulfuric acid" are also words of the selected vessel's readout, so their text alone says nothing of the list)
	const auto look = [&] {
		hand.frame();
		for (const std::string &r : rows) {
			float px = 0.0f, py = 0.0f;
			t.y[r].push_back(hand.seen("compendium:" + r, px, py) ? py : -1000.0f);
		}
		for (const std::string &s : texts) {
			t.alpha[s].push_back(std::max(hand.alpha_of(s), 0));
		}
	};
	hand.ui->focus("item:jar");
	hand.pause(0.1);
	hand.ui->key(lab::Ui::KeyEnter);
	for (int k = 0; k < 30 && !hand.has_row("malachite"); ++k) { // (until the jar's species are met: its row is there, the swap under way)
		look();
	}
	REQUIRE(hand.has_row("malachite"));
	const size_t met_first = hand.ui->met_substances().size();
	hand.ui->key(lab::Ui::KeyEscape); // (the jar let go, as a person puts it down)
	look();
	hand.ui->focus("item:acid");
	look();
	hand.ui->key(lab::Ui::KeyEnter);
	for (int k = 0; k < 40; ++k) {
		look();
	}
	CAPTURE(met_first);
	REQUIRE_MESSAGE(hand.ui->met_substances().size() > met_first, "the second vessel met nothing new");
	REQUIRE(hand.has_row("water"));
	check_eased(t);
}

// ---- Stage 1613 (review): the label chips ease as the rows do
TEST_CASE("compounds: at a person's pace, a species met that brings a new label chip eases it in, the others gliding, none at once (SM1) (Stage 1613, chips)") {
	Hand hand("data/benches/demo.json");
	hand.remember({ "water" });
	hand.open_compounds();
	const Trace t = handle_jar(hand, { "water", "malachite" }, { "malachite" }, 40);
	REQUIRE(hand.has_row("malachite"));
	REQUIRE(chips_changed(t)); // (malachite, a salt and a carbonate, brings chips water lacks)
	check_chips(t);
}

TEST_CASE("compounds: at a person's pace, the first ion met with the ions chip off eases in the ion chips, the ions' own adding no row (SM1) (Stage 1613, chips)") {
	Hand hand("data/benches/demo.json");
	hand.remember({ "water", "sulfuric_acid_aq" }); // (the acid's vessel then meets its ions alone: no row, but the chips "ion", "cation", "anion")
	hand.open_compounds();
	const std::vector<std::string> before = hand.ui->compendium_rows();
	Trace t;
	const auto look = [&] {
		hand.frame();
		t.chips.push_back(chip_texts(hand));
	};
	hand.ui->focus("item:acid");
	hand.pause(0.1);
	look();
	hand.ui->key(lab::Ui::KeyEnter);
	for (int k = 0; k < 40; ++k) {
		look();
	}
	MESSAGE("rows before " << before.size() << ", after " << hand.ui->compendium_rows().size()); // (the acid vessel's air may add a row too: the chips are what this test traces)
	REQUIRE(chips_changed(t));
	check_chips(t);
}

TEST_CASE("compounds: at a person's pace, with ions on, a label only ions have keeps the search and the state filter where they already match the ion (Stage 1613, review)") {
	Hand hand;
	hand.remember(met_things());
	hand.open_compounds();
	hand.press("compendium:filter:ions");
	hand.press("compendium:filter:in solution");
	hand.press("compendium:search");
	for (const char c : std::string("sul")) {
		hand.ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
		hand.pause(0.1);
	}
	hand.ui->key(lab::Ui::KeyEnter);
	hand.pause(0.4);
	REQUIRE(hand.has_row("sulfate_ion"));
	hand.press("compendium:label:anion");
	CHECK(hand.has_row("sulfate_ion"));
	CHECK(hand.alpha_of("sul") > 0); // (the search stays typed)
	CHECK(hand.ui->compendium_rows().size() <= 2); // (and the filter held: only what "sul" and "in solution" leave)
}

// ---- Stage 1613 (the Inbox's rejection of 1740): ONLY the chips change. Everything the acid vessel meets but its ions is met first, so the
// vessel's next species are ions alone: no row is added, a label chip is ("ion", "cation", "anion"). meet()'s chip comparison is what starts the ease.
TEST_CASE("compounds: at a person's pace, a species met that adds label chips and no row eases the chips in, the rows untouched (SM1) (Stage 1613, chips only)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	std::vector<std::string> before_met; // (what the acid vessel meets on a bench of its own)
	{
		Hand first("data/benches/demo.json");
		first.ui->focus("item:acid");
		first.pause(0.1);
		first.ui->key(lab::Ui::KeyEnter);
		first.pause(1.0);
		before_met = first.ui->met_substances();
	}
	std::vector<std::string> remembered, ions;
	for (const std::string &s : before_met) {
		(cp::kind_of(table, s) == cp::Kind::Ion ? ions : remembered).push_back(s);
	}
	REQUIRE_FALSE(ions.empty()); // (the vessel does meet an ion)
	Hand hand("data/benches/demo.json");
	hand.remember(remembered);
	hand.open_compounds();
	const std::vector<std::string> rows = hand.ui->compendium_rows();
	Trace t;
	const auto look = [&] {
		hand.frame();
		t.chips.push_back(chip_texts(hand));
	};
	hand.ui->focus("item:acid");
	hand.pause(0.1);
	look();
	hand.ui->key(lab::Ui::KeyEnter);
	for (int k = 0; k < 40; ++k) {
		look();
	}
	const std::vector<std::string> met = hand.ui->met_substances();
	REQUIRE(met.size() > remembered.size()); // (the ions were met)
	CHECK(hand.ui->compendium_rows() == rows); // (no row changed: only the chips)
	REQUIRE(chips_changed(t));
	check_chips(t);
}
