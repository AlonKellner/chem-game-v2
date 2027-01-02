// Stage 1411: the periodic table (GAME_SPEC §13.33; docs/roadmap/COMPENDIUM.md row d2, its answers q1211;
// docs/TDD_1411_PERIODIC_TABLE.md). Another view of the element pages in the compendium, chosen by the reference's "elements" entry (Stage 1487; its switch retired): the standard
// eighteen columns and the two f-block rows below, every slot hidden ("?" and its outline) until its element is looked
// at (a card of a substance whose formula has it, or the element's own), then open with a fade, its "new" dot until the
// pointer rests on it; a press or Enter on an open slot opens its element's page, a rest its element's card. A hidden
// slot never names its element (PT1). Played at a person's pace: the pointer goes where a hand goes, a frame at a time,
// and finds a thing only where the screen shows it.
#include "chemdata/provenance.hpp"
#include "lab/a11y.hpp"
#include "lab/compendium.hpp"
#include "lab/compendium_page.hpp"
#include "lab/name_cards.hpp"
#include "lab/periodic_table.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>
#include "pupil.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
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

struct Hand {
	std::unique_ptr<lab::Ui> ui;
	float x = 960.0f, y = 300.0f;
	bool held = false;
	std::vector<lab::Ui::NameCardView> cards;
	// a bench opened in the free lab (the fizz bench: a flask of acid, a jar of malachite), given the catalogue and with it
	// the data's sources, as the game reads them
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
	// to a thing where the screen shows it (a person's reach), and a click on it
	void press(const std::string &what) {
		float px = 0.0f, py = 0.0f;
		if (!seen(what, px, py) && seen("booknote:clock", px, py)) {
			glide(px, py, 0.4); // (Stage 779) the notebook in the clock's menu: the hand rests on its pill, as a person's does
			pause(0.4);
		}
		REQUIRE_MESSAGE(seen(what, px, py), what << " not on the screen");
		glide(px, py, 0.4);
		pause(0.1);
		REQUIRE_MESSAGE(ui->name_at(x, y) == what, "at " << what << ": " << ui->name_at(x, y));
		click();
		pause(0.2);
	}
	void open_compendium() {
		press("notebook");
		press("notebook:tab:reference");
		press("notebook:ref:compendium");
	}
	void remember(const std::string &progress) {
		std::string why;
		REQUIRE_MESSAGE(ui->set_progress(progress, why), why);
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
};

const lab::a11y::Element *find(const std::vector<lab::a11y::Element> &tree, const std::string &name) {
	for (const lab::a11y::Element &e : tree) {
		if (e.name == name) {
			return &e;
		}
	}
	return nullptr;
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

} // namespace

TEST_CASE("periodic table: all 118 slots have their places, the standard eighteen columns with the lanthanides and actinides in two rows below (Stage 1411)") {
	using lab::ptable::Place;
	using lab::ptable::place_of;
	CHECK(place_of(1) == Place{ 1, 0 });
	CHECK(place_of(2) == Place{ 18, 0 });
	CHECK(place_of(5) == Place{ 13, 1 });
	CHECK(place_of(11) == Place{ 1, 2 });
	CHECK(place_of(17) == Place{ 17, 2 });
	CHECK(place_of(29) == Place{ 11, 3 });
	CHECK(place_of(54) == Place{ 18, 4 });
	CHECK(place_of(56) == Place{ 2, 5 });
	CHECK(place_of(57) == Place{ 3, 7 });
	CHECK(place_of(71) == Place{ 17, 7 });
	CHECK(place_of(72) == Place{ 4, 5 });
	CHECK(place_of(89) == Place{ 3, 8 });
	CHECK(place_of(103) == Place{ 17, 8 });
	CHECK(place_of(104) == Place{ 4, 6 });
	CHECK(place_of(118) == Place{ 18, 6 });
	CHECK(place_of(0) == Place{});
	CHECK(place_of(119) == Place{});
	std::set<std::pair<int, int>> places;
	for (int z = 1; z <= lab::ptable::SLOTS; ++z) {
		const Place p = place_of(z);
		CHECK(p.column >= 1);
		CHECK(p.column <= 18);
		CHECK(p.row >= 0);
		CHECK(p.row < lab::ptable::ROWS);
		places.emplace(p.column, p.row);
		CHECK_FALSE((p.column == 3 && (p.row == 5 || p.row == 6))); // (group 3 of periods 6 and 7: the rows below' place)
	}
	CHECK(places.size() == 118);
}

TEST_CASE("periodic table: a slot opens for an element looked at whose atomic number has its source, and for no other (Stage 1411)") {
	const std::shared_ptr<const chemdata::Sources> sources = data_sources();
	lab::compendium::Memory memory;
	memory.looked = { { "Cu", true }, { "Na", false }, { "Xx", true } };
	const std::vector<lab::ptable::Slot> slots = lab::ptable::slots(memory, sources.get(), data_works());
	REQUIRE(slots.size() == 118);
	int open = 0;
	for (const lab::ptable::Slot &s : slots) {
		open += s.open ? 1 : 0;
		CHECK((s.element != nullptr) == s.open);
	}
	CHECK(open == 2); // (Xx: no element of the file)
	CHECK(slots[28].open);
	CHECK(slots[28].fresh);
	CHECK(slots[28].element->symbol == "Cu");
	CHECK(slots[10].open);
	CHECK_FALSE(slots[10].fresh);
	CHECK(lab::ptable::label_of(slots[28]) == "copper");
	CHECK(lab::ptable::said(slots[28]).find("atomic number 29") != std::string::npos);
	CHECK(lab::ptable::said(slots[28]).find("new") != std::string::npos);
	CHECK(lab::ptable::label_of(slots[1]) == "hidden element");
	// no sources given: no fact shown, no slot open (q1211, 5)
	for (const lab::ptable::Slot &s : lab::ptable::slots(memory, nullptr, data_works())) {
		CHECK_FALSE(s.open);
	}
	// an element's number with no entry: left hidden
	const lab::page::Works none;
	CHECK_FALSE(lab::ptable::openable(*lab::element_of("Cu"), sources.get(), none)); // (its works not had: unsourced)
	// seen: its "new" cleared, once
	CHECK(memory.seen("Cu"));
	CHECK_FALSE(memory.seen("Cu"));
	CHECK_FALSE(memory.seen("Na"));
	CHECK_FALSE(memory.looked.at("Cu"));
}

TEST_CASE("periodic table: PT1 holds for hidden slots told without their element, and fires on a hidden slot that names it, shows its symbol or its weight (Stage 1411)") {
	const std::shared_ptr<const chemdata::Sources> sources = data_sources();
	lab::compendium::Memory memory;
	memory.looked = { { "Cu", true } };
	const std::vector<lab::ptable::Slot> slots = lab::ptable::slots(memory, sources.get(), data_works());
	std::vector<std::pair<int, std::string>> shown;
	for (const lab::ptable::Slot &s : slots) {
		shown.emplace_back(s.z, lab::ptable::label_of(s) + "; " + lab::ptable::said(s));
		shown.emplace_back(s.z, s.open ? s.element->symbol : std::string("?"));
	}
	CHECK(lab::ptable::check_PT1(slots, shown) == "");
	// corrupted: a hidden slot (sodium's, 11) told as its element, its symbol drawn, its weight drawn
	for (const std::string &bad : { std::string("hidden element; Sodium"), std::string("Na"), std::string("? 22.990") }) {
		std::vector<std::pair<int, std::string>> worse = shown;
		worse.emplace_back(11, bad);
		const std::string why = lab::ptable::check_PT1(slots, worse);
		CHECK_MESSAGE(why.rfind("PT1", 0) == 0, bad);
	}
	// an open slot's own words are no failure
	shown.emplace_back(29, "copper Cu 63.546");
	CHECK(lab::ptable::check_PT1(slots, shown) == "");
}

TEST_CASE("periodic table: at a person's pace, the hand rests on a name holding copper, Cu's slot opens with its new dot, the elements entry shows the table, and a press on the slot opens copper's page (Stage 1411)") {
	Hand hand;
	hand.remember(progress_of({ "malachite" }, {}, {}));
	hand.open_compendium();
	CHECK(hand.ui->compendium_view() == "substances");
	CHECK_FALSE(hand.slot(29).open);
	// the hand rests on malachite's name in the list (Cu2CO3(OH)2): its card opens, its elements looked at
	float nx = 0.0f, ny = 0.0f;
	REQUIRE(hand.seen("name:malachite", nx, ny));
	hand.glide(nx, ny, 0.5);
	hand.pause(0.6);
	REQUIRE(hand.card("name:malachite") != nullptr);
	CHECK(hand.looked_new("Cu"));
	// away, then the reference's elements entry: the table
	hand.glide(nx, ny - 200.0f, 0.4);
	hand.pause(0.3);
	hand.press("notebook:ref:elements");
	hand.pause(0.6);
	CHECK(hand.ui->compendium_view() == "periodic table");
	CHECK(hand.drawn_in(0, 0, 1920, 1080).find("Compendium: periodic table") != std::string::npos);
	const lab::Ui::PtableSlotView cu = hand.slot(29);
	CHECK(cu.open);
	CHECK(cu.fresh);
	CHECK(cu.symbol == "Cu");
	CHECK(cu.share == doctest::Approx(1.0f));
	CHECK(cu.dot == doctest::Approx(1.0f));
	const std::string in_cu = hand.drawn_in(cu.x, cu.y, cu.w, cu.h);
	CHECK(in_cu.find("Cu") != std::string::npos);
	CHECK(in_cu.find("29") != std::string::npos);
	for (const int z : { 1, 6, 8 }) { // (malachite's other elements: hydrogen, carbon, oxygen)
		CHECK(hand.slot(z).open);
	}
	CHECK_FALSE(hand.slot(11).open); // (sodium: not looked at)
	CHECK(hand.slot(11).symbol.empty());
	// the slot pressed: copper's page
	hand.press("ptable:29");
	hand.pause(0.4);
	CHECK(hand.ui->compendium_page() == "element:Cu");
	CHECK_FALSE(hand.looked_new("Cu")); // (seen: its page read)
	// back: the table again, as it was left
	hand.press("page:back");
	hand.pause(0.4);
	CHECK(hand.ui->compendium_page() == "");
	CHECK(hand.ui->compendium_view() == "periodic table");
}

TEST_CASE("periodic table: at a person's pace, resting on a found slot opens its element's card, and a new slot loses its dot by a fade once the pointer has rested on it (Stage 1411)") {
	Hand hand;
	hand.remember(progress_of({}, { "Cl", "Cu", "H", "Na", "O", "C" }, { "Cu" }));
	hand.open_compendium();
	hand.press("notebook:ref:elements");
	hand.pause(0.8);
	REQUIRE(hand.slot(29).fresh);
	float sx = 0.0f, sy = 0.0f;
	REQUIRE(hand.seen("ptable:29", sx, sy));
	hand.glide(sx, sy, 0.5);
	std::vector<float> dots{ hand.slot(29).dot };
	for (int k = 0; k < 40; ++k) {
		hand.frame();
		dots.push_back(hand.slot(29).dot);
	}
	REQUIRE(hand.card("element:Cu") != nullptr); // (its element's card, beside the notebook)
	CHECK(hand.card("element:Cu")->x + hand.card("element:Cu")->w <= sx); // (to the notebook's left, over no slot)
	CHECK_FALSE(hand.looked_new("Cu"));
	CHECK(dots.front() == doctest::Approx(1.0f));
	CHECK(dots.back() == doctest::Approx(0.0f));
	const float step = static_cast<float>((1.0 / 60.0) / lab::cards::FADE_S) + 0.01f;
	for (size_t k = 1; k < dots.size(); ++k) {
		CHECK_MESSAGE(std::fabs(dots[k] - dots[k - 1]) <= step, "frame " << k << ": " << dots[k - 1] << " to " << dots[k]);
	}
	// a hidden slot: no card
	REQUIRE(hand.seen("ptable:2", sx, sy));
	hand.glide(sx, sy, 0.5);
	hand.pause(0.6);
	for (const lab::Ui::NameCardView &c : hand.cards) {
		CHECK_FALSE((c.open && c.name == "element:He"));
	}
}

TEST_CASE("periodic table: at a person's pace, Tab then the arrows go slot to slot; a hidden slot is told without its name, group 3's places tell the rows below, and Enter opens a found slot's page (Stage 1411)") {
	Hand hand;
	hand.remember(progress_of({}, { "Cl", "Cu", "H", "Na", "O", "C" }, {}));
	hand.open_compendium();
	hand.press("notebook:ref:elements");
	hand.pause(0.5);
	std::vector<lab::a11y::Element> tree = hand.ui->elements();
	for (int z = 1; z <= 118; ++z) {
		const lab::a11y::Element *e = find(tree, "ptable:" + std::to_string(z));
		REQUIRE_MESSAGE(e != nullptr, "ptable:" << z);
		CHECK(e->group == "periodic table");
	}
	CHECK(find(tree, "ptable:29")->label == "copper");
	CHECK(find(tree, "ptable:29")->value.find("atomic number 29") != std::string::npos);
	CHECK(find(tree, "ptable:2")->label == "hidden element");
	REQUIRE(find(tree, "ptable:lanthanides") != nullptr);
	CHECK(find(tree, "ptable:lanthanides")->label == "lanthanides, 57 to 71: the rows below");
	REQUIRE(find(tree, "ptable:actinides") != nullptr);
	CHECK(find(tree, "ptable:actinides")->label == "actinides, 89 to 103: the rows below");
	REQUIRE(find(tree, "notebook:ref:elements") != nullptr);
	CHECK((find(tree, "notebook:ref:elements")->state & lab::a11y::On) != 0);
	// Tab to the table's stop
	std::string reached, heads; // (Stage 1944: its heads and its two buttons are a stop of their own, just before it)
	for (int k = 0; k < 400 && reached != "ptable:1"; ++k) {
		hand.ui->key(lab::Ui::KeyTab);
		hand.pause(0.05);
		heads = reached;
		reached = hand.ui->focused();
	}
	CHECK_MESSAGE((heads.rfind("ptable:show:", 0) == 0 || heads.rfind("ptable:group:", 0) == 0), "the stop before the slots is " << heads);
	REQUIRE_MESSAGE(reached == "ptable:1", "Tab came to " << reached);
	// Down to lithium's slot (hidden): told without its name; Down to sodium's, Down to potassium's, then Right to copper's
	hand.ui->key(lab::Ui::KeyDown);
	hand.pause(0.3);
	CHECK(hand.ui->focused() == "ptable:3");
	tree = hand.ui->elements();
	const lab::a11y::Element *li = find(tree, "ptable:3");
	REQUIRE(li != nullptr);
	CHECK(li->label == "hidden element");
	CHECK((li->state & lab::a11y::Focused) != 0);
	CHECK(li->label.find("lithium") == std::string::npos);
	CHECK(li->value.find("lithium") == std::string::npos);
	CHECK(li->value.find("Li") == std::string::npos);
	for (int k = 0; k < 2; ++k) {
		hand.ui->key(lab::Ui::KeyDown);
		hand.pause(0.3);
	}
	CHECK(hand.ui->focused() == "ptable:19");
	for (int k = 0; k < 10; ++k) {
		hand.ui->key(lab::Ui::KeyRight);
		hand.pause(0.3);
	}
	REQUIRE(hand.ui->focused() == "ptable:29");
	hand.ui->key(lab::Ui::KeyEnter);
	hand.pause(0.4);
	CHECK(hand.ui->compendium_page() == "element:Cu");
}

TEST_CASE("periodic table: a hidden slot never names its element in the tree or the drawing, PT1 on the screen (Stage 1411)") {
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
	hand.open_compendium();
	hand.press("notebook:ref:elements");
	hand.pause(0.8);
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
		REQUIRE(e != nullptr);
		shown.emplace_back(v.z, e->label + "; " + e->value);
		shown.emplace_back(v.z, hand.drawn_in(v.x, v.y, v.w, v.h));
		if (!v.open) {
			++hidden_count;
			CHECK(v.symbol.empty());
			CHECK(hand.drawn_in(v.x, v.y, v.w, v.h) == "? ");
		}
	}
	CHECK(hidden_count == 118 - static_cast<int>(looked.size()));
	CHECK(lab::ptable::check_PT1(slots, shown) == "");
	for (const int z : { 2, 11, 26, 55 }) {
		CHECK_FALSE(hand.slot(z).open);
	}
}

TEST_CASE("periodic table: progress round-trips byte for byte, an older file still loads with every slot hidden, and a slot seen is kept seen (Stage 1411)") {
	Hand hand;
	std::string why;
	REQUIRE_MESSAGE(hand.ui->set_progress(R"({"format": "chem-progress/1", "done": ["demo"]})", why), why); // (an older file)
	CHECK(hand.ui->progress() == R"({"done":["demo"],"format":"chem-progress/1"})");
	for (const lab::Ui::PtableSlotView &v : hand.ui->periodic_table()) {
		CHECK_FALSE(v.open);
	}
	const std::string kept = R"({"done":["demo"],"format":"chem-progress/1","looked":["Cl","Cu"],"looked_new":["Cu"],"met":["malachite"]})";
	REQUIRE_MESSAGE(hand.ui->set_progress(kept, why), why);
	CHECK(hand.ui->progress() == kept);
	CHECK(hand.slot(29).open);
	CHECK(hand.slot(29).fresh);
	CHECK(hand.slot(17).open);
	CHECK_FALSE(hand.slot(17).fresh);
	// (Stage 1487) the reference's elements entry shows the table and clears nothing: a slot is seen by a rest on it
	hand.open_compendium();
	hand.press("notebook:ref:elements");
	hand.pause(0.3);
	CHECK(hand.ui->progress() == kept);
	hand.press("notebook:ref:compendium");
	hand.press("notebook:ref:elements");
	hand.pause(0.8);
	float sx = 0.0f, sy = 0.0f;
	REQUIRE(hand.seen("ptable:29", sx, sy));
	hand.glide(sx, sy, 0.4);
	hand.pause(0.6);
	const std::string seen = R"({"done":["demo"],"format":"chem-progress/1","looked":["Cl","Cu"],"met":["malachite"]})";
	CHECK(hand.ui->progress() == seen);
	Hand other;
	REQUIRE_MESSAGE(other.ui->set_progress(hand.ui->progress(), why), why);
	CHECK(other.ui->progress() == seen);
	CHECK_FALSE(other.slot(29).fresh);
}

TEST_CASE("periodic table: a slot newly open fades in, its dot fades out, and the tab eases between the views, no frame's jump (SM1) (Stage 1411)") {
	Hand hand;
	hand.remember(progress_of({ "malachite" }, { "Cu" }, { "Cu" }));
	hand.open_compendium();
	float sx = 0.0f, sy = 0.0f;
	REQUIRE(hand.seen("notebook:ref:elements", sx, sy));
	hand.glide(sx, sy, 0.4);
	hand.pause(0.1);
	std::vector<int> title{ hand.alpha_of("Compendium: periodic table") }, list{ hand.alpha_of("Compounds you have met (1)") };
	std::vector<float> shares{ hand.slot(29).share };
	for (int k = 0; k < 60; ++k) { // (the press in the first frame, let go in the next: each frame looked at)
		hand.held = k == 0;
		hand.frame();
		title.push_back(hand.alpha_of("Compendium: periodic table"));
		list.push_back(hand.alpha_of("Compounds you have met (1)"));
		shares.push_back(hand.slot(29).share);
	}
	CHECK(hand.ui->compendium_view() == "periodic table");
	CHECK(title.front() <= 0); // (not drawn, or drawn unseen)
	CHECK(title.back() == 255);
	CHECK(list.front() == 255);
	CHECK(list.back() <= 0);
	CHECK(shares.front() == doctest::Approx(0.0f));
	CHECK(shares.back() == doctest::Approx(1.0f));
	const int view_step = static_cast<int>(std::ceil(255.0 * (1.0 / 60.0) / lab::cards::FADE_S)) + 3;
	const float open_step = static_cast<float>((1.0 / 60.0) / lab::ptable::OPEN_FADE_S) + 0.01f;
	for (size_t k = 1; k < title.size(); ++k) {
		CHECK_MESSAGE(std::abs(std::max(title[k], 0) - std::max(title[k - 1], 0)) <= view_step, "the table's title, frame " << k << ": " << title[k - 1] << " to " << title[k]);
		CHECK_MESSAGE(std::abs(std::max(list[k], 0) - std::max(list[k - 1], 0)) <= view_step, "the list's title, frame " << k << ": " << list[k - 1] << " to " << list[k]);
		CHECK_MESSAGE(std::fabs(shares[k] - shares[k - 1]) <= open_step, "Cu's slot, frame " << k << ": " << shares[k - 1] << " to " << shares[k]);
	}
}
