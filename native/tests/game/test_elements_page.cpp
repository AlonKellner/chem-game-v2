// Stage 1487: the reference's "elements" page is the periodic table (GAME_SPEC §13.33; docs/TDD_1487_ELEMENTS_PAGE_IS_THE_TABLE.md;
// the inbox's answer to q1473). The notebook's reference tab's first entry, "elements", no longer draws Stage 58's page
// (periods 1 to 4, every element the tables hold, lit, with its weight): it opens the compendium's periodic table of
// Stage 1411, the same view (the same slots, the same memory, the same PT1) that the compendium's switch opens. A slot
// hidden there is "?" and its outline; an element looked at anywhere opens there; nothing of a hidden element is drawn
// on the page or told by its tree. Played at a person's pace: the pointer goes where a hand goes, a frame at a time, and
// finds a thing only where the screen shows it.
#include "chemdata/provenance.hpp"
#include "lab/a11y.hpp"
#include "lab/compendium.hpp"
#include "lab/compendium_page.hpp"
#include "lab/name_cards.hpp"
#include "lab/periodic_table.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"
#include <doctest/doctest.h>
#include "pupil.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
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

// a person's hand on the screen (as test_periodic_table.cpp's): the fizz bench in the free lab, given the catalogue and
// with it the data's sources, as the game reads them
struct Hand {
	std::unique_ptr<lab::Ui> ui;
	float x = 960.0f, y = 300.0f;
	bool held = false;
	std::vector<lab::Ui::NameCardView> cards;
	Hand() {
		std::string why;
		ui = lab::Ui::open(pupil::read("data/benches/fizz.json"), why);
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
	// to a thing where the screen shows it (a person's reach), and a click on it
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
	void remember(const std::string &progress) {
		std::string why;
		REQUIRE_MESSAGE(ui->set_progress(progress, why), why);
	}
	// the notebook's reference tab, then its "elements" entry
	void open_elements() {
		press("notebook");
		press("notebook:tab:reference");
		press("notebook:ref:elements");
	}
	const lab::Ui::NameCardView *card(const std::string &name) const {
		for (const lab::Ui::NameCardView &c : cards) {
			if (c.name == name && c.open) {
				return &c;
			}
		}
		return nullptr;
	}
	lab::Ui::PtableSlotView slot(int z) const {
		const std::vector<lab::Ui::PtableSlotView> all = ui->periodic_table();
		REQUIRE(all.size() == 118);
		return all[static_cast<size_t>(z - 1)];
	}
	bool looked_new(const std::string &symbol) const {
		for (const auto &[s, fresh] : ui->looked_elements()) {
			if (s == symbol) {
				return fresh;
			}
		}
		return false;
	}
	// the text drawn now within a rectangle (each Text command's baseline start in it)
	std::string drawn_in(float rx, float ry, float rw, float rh) {
		const lab::DrawList &list = ui->draw();
		std::string out;
		for (const lab::DrawCommand &c : list.commands) {
			if (c.type == lab::DrawCommand::Text && c.x >= rx && c.x <= rx + rw && c.y >= ry && c.y <= ry + rh) {
				out += std::string(list.text.c_str() + c.first) + " ";
			}
		}
		return out;
	}
	bool drawn(const std::string &text) { return drawn_in(0.0f, 0.0f, 1920.0f, 1080.0f).find(text) != std::string::npos; }
	// the notebook's text: its left edge is the table's first column's less 23 px (ui_impl.hpp: PT_X), 530 px across
	std::string notebook_text() {
		const float left = slot(1).x - 23.0f;
		return drawn_in(left, 0.0f, 530.0f, 1080.0f);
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

bool tree_lacks(const std::vector<lab::a11y::Element> &tree, const std::string &name) {
	for (const lab::a11y::Element &e : tree) {
		if (e.name == name) {
			return false;
		}
	}
	return true;
}

bool on(const std::vector<lab::a11y::Element> &tree, const std::string &name) {
	const lab::a11y::Element *e = find(tree, name);
	return e != nullptr && (e->state & lab::a11y::On) != 0;
}

// a progress file: nothing done, MET met, LOOKED looked at (those in FRESH new)
std::string progress_of(const std::vector<std::string> &met, const std::vector<std::string> &looked, const std::vector<std::string> &fresh) {
	nlohmann::json j{ { "format", "chem-progress/1" }, { "done", nlohmann::json::array() } };
	if (!met.empty()) {
		j["met"] = met;
	}
	if (!looked.empty()) {
		j["looked"] = looked;
	}
	if (!fresh.empty()) {
		j["looked_new"] = fresh;
	}
	return j.dump();
}

// the words of a text: runs of letters, digits and points (a weight is one word; "Na+" is "Na"; a trailing point dropped)
std::vector<std::string> words_of(const std::string &text) {
	std::vector<std::string> out;
	std::string w;
	const auto flush = [&] {
		while (!w.empty() && w.back() == '.') {
			w.pop_back();
		}
		if (!w.empty()) {
			out.push_back(w);
		}
		w.clear();
	};
	for (const char c : text) {
		if (std::isalnum(static_cast<unsigned char>(c)) || c == '.') {
			w += c;
		} else {
			flush();
		}
	}
	flush();
	return out;
}

std::string lower(std::string s) {
	std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	return s;
}

// the first word of TEXT that tells E: its symbol (as written), its name (any case), its weight (as the file has it, or
// to three places as Stage 58's page drew it); "" where none does
std::string telling(const std::string &text, const lab::ElementFacts &e) {
	char three[32];
	std::snprintf(three, sizeof three, "%.3f", std::stod(e.mass));
	for (const std::string &w : words_of(text)) {
		if (w == e.symbol || lower(w) == lower(e.name) || w == e.mass || w == three) {
			return w;
		}
	}
	return "";
}

} // namespace

TEST_CASE("elements page: at a person's pace, the reference's elements entry is the periodic table: a hidden slot is \"?\", a found one open, and Stage 58's list of weights is gone (Stage 1487)") {
	Hand hand;
	hand.remember(progress_of({}, { "Cl", "Cu" }, {}));
	hand.press("notebook");
	hand.press("notebook:tab:reference");
	// (the reference opens on the compendium's list, its "compendium" chosen: Stage 58's page is no more)
	CHECK(hand.ui->compendium_view() == "substances");
	CHECK(on(hand.ui->elements(), "notebook:ref:compendium"));
	CHECK_FALSE(on(hand.ui->elements(), "notebook:ref:elements"));
	hand.press("notebook:ref:elements");
	hand.pause(0.5);
	CHECK(hand.ui->compendium_view() == "periodic table");
	CHECK(hand.ui->compendium_page() == "");
	CHECK(hand.drawn("Compendium: periodic table"));
	CHECK(hand.drawn("2 of 118 found"));
	// the tab's entry is chosen, the compendium's not: one state, told by both
	const std::vector<lab::a11y::Element> tree = hand.ui->elements();
	CHECK(on(tree, "notebook:ref:elements"));
	CHECK_FALSE(on(tree, "notebook:ref:compendium"));
	CHECK(tree_lacks(tree, "compendium:view:table")); // (Screen 12-25: the switch is retired, each tab one view)
	CHECK(tree_lacks(tree, "compendium:view:substances"));
	// its slots on the screen, as the compendium's table has them
	float px = 0.0f, py = 0.0f;
	CHECK(hand.seen("ptable:29", px, py));
	CHECK(hand.seen("ptable:11", px, py));
	CHECK(hand.seen("ptable:lanthanides", px, py));
	const lab::Ui::PtableSlotView cu = hand.slot(29), na = hand.slot(11);
	CHECK(cu.open);
	CHECK(cu.share == doctest::Approx(1.0f));
	CHECK(hand.drawn_in(cu.x, cu.y, cu.w, cu.h).find("Cu") != std::string::npos);
	CHECK_FALSE(na.open);
	CHECK(na.symbol.empty());
	CHECK(hand.drawn_in(na.x, na.y, na.w, na.h) == "? ");
	// Stage 58's page is drawn no more: its line over the weights, a weight of the tables
	CHECK_FALSE(hand.drawn("in the simulation's tables (standard atomic weights):"));
	CHECK_FALSE(hand.drawn("Cu  63.546 g/mol"));
	CHECK_FALSE(hand.drawn("Na  22.990 g/mol"));
}

TEST_CASE("elements page: at a person's pace, an element looked at in the compendium opens on the elements page too, the same slot with its new dot, seen by a rest, its page by a press, and back to the table (Stage 1487)") {
	Hand hand;
	hand.remember(progress_of({ "malachite" }, {}, {}));
	hand.press("notebook");
	hand.press("notebook:tab:reference");
	hand.press("notebook:ref:compendium");
	CHECK(hand.ui->compendium_view() == "substances");
	CHECK_FALSE(hand.slot(29).open);
	// the hand rests on malachite's name in the list (Cu2CO3(OH)2): its card opens, its elements looked at
	float nx = 0.0f, ny = 0.0f;
	REQUIRE(hand.seen("name:malachite", nx, ny));
	hand.glide(nx, ny, 0.5);
	hand.pause(0.6);
	REQUIRE(hand.card("name:malachite") != nullptr);
	CHECK(hand.looked_new("Cu"));
	hand.glide(nx, ny - 200.0f, 0.4);
	hand.pause(0.3);
	// the reference's elements entry: the table, copper's slot open and new
	hand.press("notebook:ref:elements");
	hand.pause(0.8);
	CHECK(hand.ui->compendium_view() == "periodic table");
	const lab::Ui::PtableSlotView cu = hand.slot(29);
	CHECK(cu.open);
	CHECK(cu.fresh);
	CHECK(cu.symbol == "Cu");
	CHECK(cu.share == doctest::Approx(1.0f));
	CHECK(cu.dot == doctest::Approx(1.0f));
	for (const int z : { 1, 6, 8 }) { // (malachite's other elements: hydrogen, carbon, oxygen)
		CHECK(hand.slot(z).open);
	}
	CHECK_FALSE(hand.slot(11).open);
	// each tab one view: "compendium" the list, "elements" the table again, the same slots as before
	const std::vector<lab::Ui::PtableSlotView> from_elements = hand.ui->periodic_table();
	hand.press("notebook:ref:compendium");
	hand.pause(0.3);
	CHECK(hand.ui->compendium_view() == "substances");
	hand.press("notebook:ref:elements");
	hand.pause(0.5);
	CHECK(on(hand.ui->elements(), "notebook:ref:elements"));
	const std::vector<lab::Ui::PtableSlotView> again = hand.ui->periodic_table();
	REQUIRE(again.size() == from_elements.size());
	for (size_t k = 0; k < again.size(); ++k) {
		const lab::Ui::PtableSlotView &a = from_elements[k], &b = again[k];
		CHECK_MESSAGE((a.open == b.open && a.fresh == b.fresh && a.symbol == b.symbol && a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h), "slot " << a.z);
	}
	// a rest on copper's slot sees it: its card beside the notebook, its dot gone
	float sx = 0.0f, sy = 0.0f;
	REQUIRE(hand.seen("ptable:29", sx, sy));
	hand.glide(sx, sy, 0.5);
	hand.pause(0.7);
	CHECK(hand.card("element:Cu") != nullptr);
	CHECK_FALSE(hand.looked_new("Cu"));
	CHECK(hand.slot(29).dot == doctest::Approx(0.0f));
	// pressed: copper's page; back: the table again, the elements entry still chosen
	hand.press("ptable:29");
	hand.pause(0.4);
	CHECK(hand.ui->compendium_page() == "element:Cu");
	hand.press("page:back");
	hand.pause(0.4);
	CHECK(hand.ui->compendium_page() == "");
	CHECK(hand.ui->compendium_view() == "periodic table");
	CHECK(on(hand.ui->elements(), "notebook:ref:elements"));
}

TEST_CASE("elements page: a hidden element's name, symbol and weight are drawn nowhere on the elements page and told by none of its tree, PT1 on the screen (Stage 1487)") {
	Hand hand;
	// every element the file has looked at but four; those four's slots hidden
	std::vector<std::string> looked;
	const std::set<std::string> hidden{ "Na", "Fe", "He", "Cs" };
	for (const lab::ElementFacts &e : lab::element_facts()) {
		if (hidden.count(e.symbol) == 0) {
			looked.push_back(e.symbol);
		}
	}
	hand.remember(progress_of({}, looked, {}));
	hand.open_elements();
	hand.pause(0.8);
	CHECK(hand.ui->compendium_view() == "periodic table");
	// PT1 slot by slot: each slot's drawn words and its tree's
	const std::shared_ptr<const chemdata::Sources> sources = data_sources();
	lab::compendium::Memory memory;
	for (const std::string &s : looked) {
		memory.looked[s] = false;
	}
	const std::vector<lab::ptable::Slot> slots = lab::ptable::slots(memory, sources.get(), data_works());
	const std::vector<lab::a11y::Element> tree = hand.ui->elements();
	std::vector<std::pair<int, std::string>> shown;
	int hidden_count = 0;
	for (const lab::Ui::PtableSlotView &v : hand.ui->periodic_table()) {
		CHECK(v.open == slots[static_cast<size_t>(v.z - 1)].open);
		const lab::a11y::Element *e = find(tree, "ptable:" + std::to_string(v.z));
		REQUIRE_MESSAGE(e != nullptr, "ptable:" << v.z);
		shown.emplace_back(v.z, e->label + "; " + e->value);
		shown.emplace_back(v.z, hand.drawn_in(v.x, v.y, v.w, v.h));
		if (!v.open) {
			++hidden_count;
			CHECK(hand.drawn_in(v.x, v.y, v.w, v.h) == "? ");
		}
	}
	CHECK(hidden_count == 118 - static_cast<int>(looked.size()));
	CHECK(lab::ptable::check_PT1(slots, shown) == "");
	// and the whole page: no word drawn in the notebook, no word of its tree (the notebook's, the compendium's, the
	// table's) tells a hidden element, as Stage 58's page told every element the tables hold
	const std::string page = hand.notebook_text();
	for (const std::string &symbol : hidden) {
		const lab::ElementFacts *e = lab::element_of(symbol);
		REQUIRE(e != nullptr);
		CHECK_FALSE(hand.slot(e->z).open);
		CHECK_MESSAGE(telling(page, *e) == "", symbol << " told on the page by \"" << telling(page, *e) << "\"");
		for (const lab::a11y::Element &t : tree) {
			if (t.name.rfind("ptable:", 0) != 0 && t.name.rfind("notebook:", 0) != 0 && t.name.rfind("compendium:", 0) != 0) {
				continue;
			}
			const std::string said = t.label + " " + t.value;
			CHECK_MESSAGE(telling(said, *e) == "", symbol << " told by " << t.name << ": \"" << said << "\"");
		}
	}
}

TEST_CASE("elements page: at a person's pace, the elements entry is reached by the hand's glide and by the keyboard, its tab is the table, and a click on an open slot opens its card (Stage 1487)") {
	Hand hand;
	hand.remember(progress_of({}, { "Cl", "Cu" }, {}));
	hand.press("notebook");
	hand.press("notebook:tab:reference");
	// the keyboard: Tab to the entry, Enter presses it
	std::string reached;
	for (int k = 0; k < 400 && reached != "notebook:ref:elements"; ++k) {
		hand.ui->key(lab::Ui::KeyTab);
		hand.pause(0.05);
		reached = hand.ui->focused();
	}
	REQUIRE_MESSAGE(reached == "notebook:ref:elements", "Tab came to " << reached);
	hand.ui->key(lab::Ui::KeyEnter);
	// (SM1: the list and the table ease one into the other over FOCUS_FADE_S: no frame jumps the whole way)
	float last = hand.slot(29).share, widest = 0.0f;
	for (int k = 0; k < 40; ++k) {
		hand.frame();
		const float now = hand.slot(29).share;
		widest = std::max(widest, std::fabs(now - last));
		last = now;
	}
	CHECK(widest < 0.5f);
	CHECK(hand.ui->compendium_view() == "periodic table");
	CHECK(on(hand.ui->elements(), "notebook:ref:elements"));
	CHECK(hand.drawn("Compendium: periodic table"));
	// the hand: a click on copper's open slot, its card beside the notebook
	float sx = 0.0f, sy = 0.0f;
	REQUIRE(hand.seen("ptable:29", sx, sy));
	hand.glide(sx, sy, 0.5);
	hand.pause(0.7);
	CHECK(hand.card("element:Cu") != nullptr);
	hand.click();
	hand.pause(0.4);
	CHECK(hand.ui->compendium_page() == "element:Cu");
}
