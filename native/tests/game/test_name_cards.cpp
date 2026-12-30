// Stage 1254: names and their cards (GAME_SPEC §13.26; docs/roadmap/COMPENDIUM.md row b; docs/TDD_1254_NAME_CARDS.md).
// A tutorial card's names in the accent with their formulas after them; the pointer's rest on one opens its card beside
// it, faded in; held while the pointer travels to it, pinned by a press, gone with a fade once the pointer has left both;
// an element named in it opens its own card over it. Played at a person's pace: the pointer goes where a hand goes, a
// frame at a time, and finds a name only where the screen shows it.
#include "chem/species.hpp"
#include "lab/a11y.hpp"
#include "lab/name_cards.hpp"
#include "lab/screen_replay.hpp"
#include "lab/compendium_page.hpp"
#include "lab/names.hpp"
#include "lab/play.hpp"
#include "lab/tables.hpp"
#include "lab/text_spans.hpp"
#include "lab/times.hpp"
#include "lab/tutorial.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>
#include "pupil.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace {

struct Hand {
	std::unique_ptr<lab::Ui> ui;
	float x = 960.0f, y = 140.0f;
	bool held = false;
	// the game's first bench, the experiment chosen from the menu as a person opens it, its tutorial running, strict
	explicit Hand(const std::string &experiment) {
		std::string why;
		ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
		play(R"({"to": "menu:experiments", "button": "click"}, {"to": "experiment:)" + experiment + R"(", "button": "click"}, {"to": [960, 140], "frames": 120})");
	}
	void play(const std::string &steps) {
		lab::Play p;
		std::string why;
		REQUIRE_MESSAGE(lab::Play::read(R"({"format": "chem-play/1", "steps": [)" + steps + "]}", p, why), why);
		while (p.next(*ui)) {
			ui->frame(1.0 / 60.0);
			ui->draw();
			REQUIRE_MESSAGE(p.missed().empty(), p.missed());
		}
	}
	// a frame: the pointer where the hand is, the screen's frame and its picture; the card's share, if it is there
	std::vector<lab::Ui::NameCardView> cards;
	void frame() {
		ui->pointer(x, y, held);
		ui->frame(1.0 / 60.0);
		ui->draw();
		cards = ui->name_cards();
	}
	// to (tx, ty) in `seconds`, eased as a reach is (minimum jerk)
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
		ui->pointer(x, y, true);
		ui->frame(1.0 / 60.0);
		ui->pointer(x, y, false);
		frame();
	}
	bool seen(const std::string &what, float &px, float &py) const {
		return ui->locate(what, px, py) && px >= 0.0f && px < 1920.0f && py >= 0.0f && py < 1080.0f;
	}
	const lab::Ui::NameCardView *card(const std::string &name) const {
		for (const lab::Ui::NameCardView &c : cards) {
			if (c.name == name) {
				return &c;
			}
		}
		return nullptr;
	}
	float share(const std::string &name) const {
		const lab::Ui::NameCardView *c = card(name);
		return c == nullptr ? 0.0f : c->share;
	}
	// the details panel opened as a hand opens it: over its booknote, then into the panel beside it
	void open_details() {
		float bx = 0.0f, by = 0.0f;
		REQUIRE(seen("booknote:details", bx, by));
		glide(bx, by, 0.6);
		pause(0.2);
		glide(bx - 140.0f, by, 0.3);
	}
	const lab::a11y::Element *element(const std::vector<lab::a11y::Element> &tree, const std::string &name) const {
		for (const lab::a11y::Element &e : tree) {
			if (e.name == name) {
				return &e;
			}
		}
		return nullptr;
	}
};

bool overlaps(float ax, float ay, float aw, float ah, float bx, float by, float bw, float bh) {
	return ax < bx + bw && bx < ax + aw && ay < by + bh && by < ay + ah;
}

} // namespace

TEST_CASE("sources: atomic numbers are IUPAC's periodic table's (Stage 1254)") {
	// IUPAC's Periodic Table of the Elements (4 May 2022), each element of data/elements.json: its number and its name
	const std::map<std::string, std::pair<int, std::string>> iupac{ { "H", { 1, "hydrogen" } }, { "He", { 2, "helium" } }, { "Li", { 3, "lithium" } }, { "C", { 6, "carbon" } },
		{ "N", { 7, "nitrogen" } }, { "O", { 8, "oxygen" } }, { "Na", { 11, "sodium" } }, { "Mg", { 12, "magnesium" } }, { "Al", { 13, "aluminium" } }, { "Si", { 14, "silicon" } },
		{ "P", { 15, "phosphorus" } }, { "S", { 16, "sulfur" } }, { "Cl", { 17, "chlorine" } }, { "K", { 19, "potassium" } }, { "Ca", { 20, "calcium" } }, { "Cr", { 24, "chromium" } },
		{ "Mn", { 25, "manganese" } }, { "Fe", { 26, "iron" } }, { "Co", { 27, "cobalt" } }, { "Ni", { 28, "nickel" } }, { "Cu", { 29, "copper" } }, { "Zn", { 30, "zinc" } },
		{ "Br", { 35, "bromine" } }, { "Sr", { 38, "strontium" } }, { "Ag", { 47, "silver" } }, { "I", { 53, "iodine" } }, { "Cs", { 55, "caesium" } }, { "Ba", { 56, "barium" } },
		{ "Hg", { 80, "mercury" } }, { "Pb", { 82, "lead" } } };
	REQUIRE(lab::element_facts().size() == iupac.size());
	for (const lab::ElementFacts &e : lab::element_facts()) {
		const auto it = iupac.find(e.symbol);
		REQUIRE_MESSAGE(it != iupac.end(), e.symbol);
		CHECK_MESSAGE(e.z == it->second.first, e.symbol);
		CHECK_MESSAGE(e.name == it->second.second, e.symbol);
	}
	const nlohmann::json file = nlohmann::json::parse(pupil::read("data/elements.json")); // (the file the game embeds, as it stands)
	CHECK(file.at("elements").size() == iupac.size());
}

TEST_CASE("name cards: a substance's card says its names, its formula and its elements by name, each an element's name; an element's card its number and weight; no table of properties (Stage 1254)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	CHECK(lab::elements_in("Cu2CO3(OH)2") == std::vector<std::string>{ "Cu", "C", "O", "H" });
	CHECK(lab::elements_in("SO4-2") == std::vector<std::string>{ "S", "O" });
	CHECK(lab::elements_in("CuSO4.5H2O") == std::vector<std::string>{ "Cu", "S", "O", "H" });
	lab::cards::Content c;
	REQUIRE(lab::cards::content_of("name:sodium_chloride", table, c));
	CHECK(c.label == "table salt");
	CHECK(c.said == "table salt; sodium chloride; NaCl; made of sodium and chlorine");
	REQUIRE(c.under.size() == 1);
	std::vector<std::string> hovers;
	for (const lab::typeset::Run &r : c.under.front().runs) {
		if (!r.hover.empty()) {
			hovers.push_back(r.hover);
		}
	}
	CHECK(hovers == std::vector<std::string>{ "element:Na", "element:Cl" });
	CHECK_FALSE(c.formula.empty());
	REQUIRE(lab::cards::content_of("name:malachite", table, c));
	CHECK(c.said == "malachite; copper(II) carbonate hydroxide; Cu2CO3(OH)2; made of copper, carbon, oxygen and hydrogen");
	REQUIRE(lab::cards::content_of("element:Cu", table, c));
	CHECK(c.said == "copper; symbol Cu; atomic number 29; standard atomic weight 63.546");
	REQUIRE(c.element != nullptr);
	CHECK(c.element->z == 29);
	CHECK_FALSE(lab::cards::content_of("element:Xx", table, c));
	CHECK_FALSE(lab::cards::content_of("name:unobtainium", table, c));
	CHECK_FALSE(lab::cards::content_of("item:flask", table, c));
	// a charge's minus is U+2212, which the face draws (not the superscript minus it lacks)
	const std::vector<lab::typeset::Run> sulfate = lab::typeset::formula_runs("SO4-2", 0xffffffffu, 0);
	REQUIRE_FALSE(sulfate.empty());
	CHECK(sulfate.back().text == "2\u2212");
	CHECK(lab::typeset::holds(U'\u2212', lab::typeset::Face::Regular));
	CHECK(lab::typeset::holds(U'\u2212', lab::typeset::Face::Bold));
}

TEST_CASE("name cards: NC1 holds a fade and fires on a card come at once, gone at once and a share past 1 (Stage 1254)") {
	const double frame = 1.0 / 60.0;
	std::vector<float> fade;
	for (int k = 0; k <= 12; ++k) {
		fade.push_back(lab::cards::share(0.0f, true, 0.0, k * frame));
	}
	for (int k = 1; k <= 12; ++k) {
		fade.push_back(lab::cards::share(1.0f, false, 0.0, k * frame));
	}
	CHECK(lab::cards::check_NC1(fade, frame).empty());
	CHECK(fade[9] == doctest::Approx(1.0f)); // (in over FADE_S: nine frames)
	// turned halfway back: from where it is, never a jump
	std::vector<float> turned{ 0.0f, lab::cards::share(0.0f, true, 0.0, frame), lab::cards::share(0.0f, true, 0.0, 2 * frame) };
	turned.push_back(lab::cards::share(turned.back(), false, 2 * frame, 3 * frame));
	CHECK(lab::cards::check_NC1(turned, frame).empty());
	const std::vector<float> at_once{ 0.0f, 1.0f, 1.0f };
	CHECK(lab::cards::check_NC1(at_once, frame).rfind("NC1", 0) == 0);
	const std::vector<float> gone{ 0.6f, 0.7f, 0.0f };
	CHECK(lab::cards::check_NC1(gone, frame).rfind("NC1", 0) == 0);
	const std::vector<float> past{ 0.1f, 1.05f };
	CHECK(lab::cards::check_NC1(past, frame).rfind("NC1", 0) == 0);
}

TEST_CASE("names: a {name:...|words} is written as its words, word for word, and kept marked for the card's runs; an {element:...} is its name (Stage 1254)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	std::set<const lab::SubstanceName *> told;
	std::string why, marked, text = "Tip the {name:sodium_chloride|salt} in, then {name:sodium_chloride} and {name:sodium_chloride_aq}.";
	REQUIRE_MESSAGE(lab::names_written(text, table, told, why, &marked), why);
	CHECK(text == "Tip the salt in, then table salt (sodium chloride, NaCl) and table salt.");
	CHECK(marked == "Tip the {name:sodium_chloride|salt} in, then {name:sodium_chloride|table salt (sodium chloride)} and {name:sodium_chloride_aq|table salt}.");
	// the runs' words are the text's, but for the formulas they set after the names
	std::string runs;
	for (const lab::typeset::Run &r : lab::typeset::markup(marked, table)) {
		runs += r.level == 0 ? r.text : "";
	}
	CHECK(runs == "Tip the salt in, then table salt (sodium chloride) and table salt.");
	// an element by its symbol: its name, or the words shown; a name of its own, with no formula
	std::string metal = "A {element:Cu} wire in {element:Ag|silver's} salt.", metal_marked;
	REQUIRE_MESSAGE(lab::names_written(metal, table, told, why, &metal_marked), why);
	CHECK(metal == "A copper wire in silver's salt.");
	CHECK(metal_marked == "A {element:Cu|copper} wire in {element:Ag|silver's} salt.");
	std::vector<std::string> hovers;
	std::string drawn;
	for (const lab::typeset::Run &r : lab::typeset::markup(metal_marked, table)) {
		drawn += r.text;
		if (!r.hover.empty()) {
			hovers.push_back(r.hover);
		}
	}
	CHECK(drawn == metal);
	CHECK(hovers == std::vector<std::string>{ "element:Cu", "element:Ag" });
	std::string unknown = "{element:Xx}";
	CHECK_FALSE(lab::names_written(unknown, table, told, why));
	CHECK(why == "no element \"Xx\"");
}

TEST_CASE("name cards: fizz's cards, their names marked, read word for word as before, and their reading time is the same (Stage 1254)") {
	const std::string json_text = pupil::read("data/tutorials/fizz.json");
	CHECK(json_text.find("{name:") != std::string::npos); // (its names marked)
	std::string why;
	const auto bench = pupil::read("data/benches/fizz.json");
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->tutor(json_text, why), why);
	const std::vector<std::string> before{ "Pick up the jar, then right-click the flask. In the menu that opens, click \"tip in the malachite\".",
		"The flask holds 50 mL of 1 M sulfuric acid. The jar holds 2 g of malachite, a green mineral of copper carbonate and hydroxide, Cu2CO3(OH)2, as a powder." };
	const lab::TutorialView &v = ui->tutorial()->view();
	CHECK(v.text == before[0]);
	CHECK(v.why == before[1]);
	CHECK_FALSE(v.why_marked.empty());
	// every lesson of it, written, is its words before the marks (a mark's words are as they stood)
	const nlohmann::json doc = nlohmann::json::parse(json_text);
	std::set<const lab::SubstanceName *> told;
	size_t unmarked_words = 0, written_words = 0;
	const auto words = [](const std::string &s) {
		size_t n = 0;
		bool in = false;
		for (const char c : s) {
			n += c != ' ' && !in ? 1 : 0;
			in = c != ' ';
		}
		return n;
	};
	for (const nlohmann::json &s : doc.at("steps")) {
		for (const char *key : { "text", "why" }) {
			std::string text = s.value(key, std::string()), plain = text;
			for (size_t open = plain.find("{name:"); open != std::string::npos; open = plain.find("{name:")) { // (the marks taken off by hand)
				const size_t bar = plain.find('|', open), close = plain.find('}', open);
				REQUIRE(bar < close);
				plain = plain.substr(0, open) + plain.substr(bar + 1, close - bar - 1) + plain.substr(close + 1);
			}
			REQUIRE_MESSAGE(lab::names_written(text, lab::builtin_table(), told, why), why);
			CHECK(text == plain);
			unmarked_words += words(plain);
			written_words += words(text);
		}
	}
	CHECK(unmarked_words == written_words);
	nlohmann::json bare = doc;
	for (nlohmann::json &s : bare.at("steps")) {
		for (const char *key : { "text", "why" }) {
			std::string t = s.value(key, std::string());
			std::set<const lab::SubstanceName *> none;
			REQUIRE(lab::names_written(t, lab::builtin_table(), none, why));
			s[key] = t;
		}
	}
	CHECK(lab::reading_seconds(json_text) == doctest::Approx(lab::reading_seconds(bare.dump())));
}

TEST_CASE("name cards: at a person's pace, resting on a name opens its card after 0.3 s and not before, fading in with no frame's jump; beside the tutorial's card, over none of it (Stage 1254)") {
	Hand hand("fizz");
	REQUIRE(hand.ui->tutorial() != nullptr);
	hand.open_details();
	float nx = 0.0f, ny = 0.0f;
	REQUIRE_MESSAGE(hand.seen("name:malachite", nx, ny), "malachite named on the tutorial's card, in sight");
	hand.glide(nx, ny + 40.0f, 0.5); // (beside it, then onto it: the rest counts from the frame it is on the word)
	CHECK(hand.card("name:malachite") == nullptr);
	// onto it over a fifth of a second, eased: the frames from the first the pointer is on the word
	int frames_on = -1;
	std::vector<float> shares{ 0.0f };
	const float from_y = hand.y;
	for (int k = 1; k <= 60 && hand.card("name:malachite") == nullptr; ++k) {
		const double t = std::min(1.0, k / 12.0);
		hand.y = from_y + (ny - from_y) * static_cast<float>(t * t * t * (10.0 - 15.0 * t + 6.0 * t * t));
		hand.frame();
		if (frames_on < 0 && hand.ui->name_at(hand.x, hand.y) == "name:malachite") {
			frames_on = 0;
		} else if (frames_on >= 0) {
			++frames_on;
		}
		shares.push_back(hand.share("name:malachite"));
	}
	REQUIRE(hand.ui->name_at(nx, ny) == "name:malachite");
	REQUIRE(hand.card("name:malachite") != nullptr);
	// (0.3 s of rest is 18 frames: not one before)
	CHECK(frames_on >= 17);
	CHECK(frames_on <= 19);
	for (int k = 0; k < 15; ++k) {
		hand.frame();
		shares.push_back(hand.share("name:malachite"));
	}
	CHECK(shares.back() == doctest::Approx(1.0f));
	const std::string nc1 = lab::cards::check_NC1(shares, 1.0 / 60.0);
	CHECK_MESSAGE(nc1.empty(), nc1);
	int fading = 0;
	for (const float s : shares) {
		fading += s > 0.0f && s < 1.0f ? 1 : 0;
	}
	CHECK(fading >= 7); // (over FOCUS_FADE_S: some nine frames between none and all)
	// beside its word, on the side away from the panel it is read in: never over the tutorial's card, its header or its buttons
	const lab::Ui::NameCardView *c = hand.card("name:malachite");
	REQUIRE(c != nullptr);
	const std::vector<lab::a11y::Element> tree = hand.ui->elements();
	const lab::a11y::Element *card = hand.element(tree, "tutorial:card");
	REQUIRE(card != nullptr);
	CHECK_FALSE(overlaps(c->x, c->y, c->w, c->h, card->x, card->y, card->w, card->h));
	CHECK(c->x + c->w <= card->x);
	CHECK(c->x >= 0.0f);
	CHECK(c->y >= 64.0f);
	CHECK(c->y + c->h <= 1080.0f);
	for (const char *button : { "tutorial:strict", "booknote:details" }) {
		if (const lab::a11y::Element *b = hand.element(tree, button)) {
			CHECK_FALSE_MESSAGE(overlaps(c->x, c->y, c->w, c->h, b->x, b->y, b->w, b->h), button);
		}
	}
	// the name in the tree, told with its card's facts
	const lab::a11y::Element *name = hand.element(tree, "name:malachite");
	REQUIRE(name != nullptr);
	CHECK(name->value == "malachite; copper(II) carbonate hydroxide; Cu2CO3(OH)2; made of copper, carbon, oxygen and hydrogen");
	CHECK(name->group == "names");
	// and a name glided across, never rested on, opens nothing
	float sx = 0.0f, sy = 0.0f;
	REQUIRE(hand.seen("name:sulfuric_acid_aq", sx, sy));
	hand.glide(sx, sy, 0.12);
	hand.glide(sx, sy + 60.0f, 0.12);
	CHECK(hand.card("name:sulfuric_acid_aq") == nullptr);
}

TEST_CASE("name cards: at a person's pace, the card is held while the pointer travels to it, pinned by a press, and once let go and left fades out with no frame's jump (Stage 1254)") {
	Hand hand("fizz");
	hand.open_details();
	float nx = 0.0f, ny = 0.0f;
	REQUIRE(hand.seen("name:malachite", nx, ny));
	hand.glide(nx, ny, 0.5);
	hand.pause(0.6);
	const lab::Ui::NameCardView *c = hand.card("name:malachite");
	REQUIRE(c != nullptr);
	const float cx = c->x + c->w / 2.0f, cy = c->y + c->h / 2.0f; // (its picture: no name there)
	// to the card, at a person's pace: open all the way, and its word with it (the panel held open)
	std::vector<float> shares;
	const float ax = hand.x, ay = hand.y;
	for (int k = 1; k <= 24; ++k) {
		const double t = k / 24.0;
		const float s = static_cast<float>(t * t * t * (10.0 - 15.0 * t + 6.0 * t * t));
		hand.x = ax + (cx - ax) * s;
		hand.y = ay + (cy - ay) * s;
		hand.frame();
		REQUIRE_MESSAGE(hand.card("name:malachite") != nullptr, "frame " << k);
		CHECK_MESSAGE(hand.card("name:malachite")->open, "frame " << k);
		shares.push_back(hand.share("name:malachite"));
	}
	CHECK(*std::min_element(shares.begin(), shares.end()) == doctest::Approx(1.0f));
	float wx = 0.0f, wy = 0.0f;
	CHECK_MESSAGE(hand.seen("name:malachite", wx, wy), "its word still on the screen");
	CHECK(hand.ui->name_at(cx, cy).rfind("card:name:malachite", 0) == 0);
	// pinned by a press on it; then the pointer away to the bench, and it stays
	hand.click();
	REQUIRE(hand.card("name:malachite") != nullptr);
	CHECK(hand.card("name:malachite")->pinned);
	hand.glide(700.0f, 300.0f, 0.6);
	hand.pause(0.5);
	REQUIRE(hand.card("name:malachite") != nullptr);
	CHECK(hand.card("name:malachite")->open);
	CHECK(hand.card("name:malachite")->share == doctest::Approx(1.0f));
	// a press elsewhere lets it go: the pointer is on neither, so it fades out, a little a frame
	hand.click();
	std::vector<float> out{ hand.share("name:malachite") };
	CHECK(out.front() > 0.7f); // (the click's two frames into the fade)
	for (int k = 0; k < 20; ++k) {
		hand.frame();
		out.push_back(hand.share("name:malachite"));
	}
	CHECK(out.back() == 0.0f);
	CHECK(hand.card("name:malachite") == nullptr);
	int between = 0;
	for (const float s : out) {
		between += s > 0.0f && s < 1.0f ? 1 : 0;
	}
	CHECK(between >= 7);
	for (size_t k = 1; k < out.size(); ++k) {
		CHECK(std::fabs(out[k] - out[k - 1]) <= 1.0f / 9.0f + 0.01f);
	}
	// left without a press: the pointer back on the word, its card open, then away: it goes
	hand.open_details();
	REQUIRE(hand.seen("name:malachite", nx, ny));
	hand.glide(nx, ny, 0.5);
	hand.pause(0.6);
	REQUIRE(hand.card("name:malachite") != nullptr);
	{ // (Stage 1295) down the panel, past the span of word and card whatever the card's height (the panel kept open)
		const lab::Ui::NameCardView *laid = hand.card("name:malachite");
		hand.glide(nx, std::max(ny + 200.0f, laid->y + laid->h + 40.0f), 0.4);
	}
	hand.pause(0.4);
	CHECK(hand.card("name:malachite") == nullptr);
	// and Esc lets a pinned one go (Stage 1699: pinned by a press on the card, its word's press opens its page and pins nothing)
	hand.glide(nx, ny, 0.5);
	hand.pause(0.6);
	REQUIRE(hand.card("name:malachite") != nullptr);
	{
		const lab::Ui::NameCardView *held = hand.card("name:malachite");
		hand.glide(held->x + held->w / 2.0f, held->y + held->h / 2.0f, 0.4);
	}
	hand.click();
	REQUIRE(hand.card("name:malachite") != nullptr);
	CHECK(hand.card("name:malachite")->pinned);
	{ // (the tree: the name is On while its card is pinned, Stage 1254's state, watched here since a press on the word no longer pins)
		const std::vector<lab::a11y::Element> tree = hand.ui->elements();
		const lab::a11y::Element *e = hand.element(tree, "name:malachite");
		REQUIRE(e != nullptr);
		CHECK((e->state & lab::a11y::On) != 0);
	}
	hand.ui->key(lab::Ui::KeyEscape);
	hand.frame();
	REQUIRE(hand.card("name:malachite") != nullptr);
	CHECK_FALSE(hand.card("name:malachite")->pinned);
	{
		const std::vector<lab::a11y::Element> tree = hand.ui->elements();
		const lab::a11y::Element *e = hand.element(tree, "name:malachite");
		REQUIRE(e != nullptr);
		CHECK((e->state & lab::a11y::On) == 0);
	}
}

TEST_CASE("name cards: at a person's pace, an element named in a substance's card opens its own card over it, with its atomic number, and the substance's stays (Stage 1254)") {
	Hand hand("fizz");
	hand.open_details();
	float nx = 0.0f, ny = 0.0f;
	REQUIRE(hand.seen("name:malachite", nx, ny));
	hand.glide(nx, ny, 0.5);
	hand.pause(0.6);
	REQUIRE(hand.card("name:malachite") != nullptr);
	float ex = 0.0f, ey = 0.0f;
	REQUIRE_MESSAGE(hand.seen("element:Cu", ex, ey), "copper named in malachite's card");
	REQUIRE(hand.ui->name_at(ex, ey) == "element:Cu");
	hand.glide(ex, ey, 0.5);
	REQUIRE(hand.card("name:malachite") != nullptr);
	CHECK(hand.card("element:Cu") == nullptr);
	std::vector<float> shares{ 0.0f };
	for (int k = 0; k < 40; ++k) {
		hand.frame();
		shares.push_back(hand.share("element:Cu"));
		REQUIRE_MESSAGE(hand.card("name:malachite") != nullptr, "the substance's card stays, frame " << k);
		CHECK(hand.card("name:malachite")->open);
	}
	const lab::Ui::NameCardView *cu = hand.card("element:Cu");
	REQUIRE(cu != nullptr);
	CHECK(cu->level == 1);
	CHECK(cu->share == doctest::Approx(1.0f));
	const std::string nc1 = lab::cards::check_NC1(shares, 1.0 / 60.0);
	CHECK_MESSAGE(nc1.empty(), nc1);
	const std::vector<lab::a11y::Element> tree = hand.ui->elements();
	const lab::a11y::Element *e = hand.element(tree, "element:Cu");
	REQUIRE(e != nullptr);
	CHECK(e->value.find("atomic number 29") != std::string::npos);
	// into the element's card: both stay
	const float kx = cu->x + cu->w / 2.0f, ky = cu->y + cu->h / 2.0f;
	hand.glide(kx, ky, 0.5);
	hand.pause(0.3);
	REQUIRE(hand.card("element:Cu") != nullptr);
	REQUIRE(hand.card("name:malachite") != nullptr);
	CHECK(hand.card("element:Cu")->open);
	CHECK(hand.card("name:malachite")->open);
	// off both, onto the bench: both go
	hand.glide(500.0f, 900.0f, 0.6);
	hand.pause(0.5);
	CHECK(hand.card("element:Cu") == nullptr);
	CHECK(hand.card("name:malachite") == nullptr);
}

TEST_CASE("name cards: at a person's pace, Tab reaches a name and Enter opens its page, pinning nothing (Stage 1254, Stage 1699)") {
	Hand hand("fizz");
	hand.open_details();
	std::string reached;
	for (int k = 0; k < 400 && reached.rfind("name:", 0) != 0; ++k) {
		hand.ui->key(lab::Ui::KeyTab);
		hand.ui->frame(1.0 / 60.0);
		hand.ui->draw();
		reached = hand.ui->focused();
	}
	REQUIRE_MESSAGE(reached.rfind("name:", 0) == 0, "Tab never came to a name: " << reached);
	for (int k = 0; k < 6; ++k) { // (a person's moment on it)
		hand.ui->frame(1.0 / 60.0);
		hand.ui->draw();
	}
	hand.ui->key(lab::Ui::KeyEnter);
	for (int k = 0; k < 20; ++k) {
		hand.ui->frame(1.0 / 60.0);
		hand.ui->draw();
	}
	// (Stage 1699) Enter on a compound's name is a click on it: its page opens at once, and its card pins nothing; the tree's On state of a PINNED card
	// (set while pinned, off after Esc) is watched in the case above that pins malachite's card by a press on its body ("pinned by a press", Stage 1254)
	CHECK(hand.ui->compendium_page() == reached.substr(5));
	const std::vector<lab::Ui::NameCardView> cards = hand.ui->name_cards();
	for (const lab::Ui::NameCardView &c : cards) {
		CHECK_FALSE_MESSAGE(c.pinned, c.name);
	}
}

namespace {

// a line of text in runs, malachite named first, shown where (x, y) puts it (Ui::show_text, as a panel's text would be)
std::vector<lab::typeset::Run> malachite_line() {
	return lab::typeset::markup("{name:malachite|malachite} is green.", chem::builtin_species());
}

} // namespace

TEST_CASE("name cards: at a person's pace, a card follows its word or shuts, and one fading out covers nothing: a press there goes through (Stage 1254)") {
	Hand hand("fizz");
	hand.ui->show_text(malachite_line(), 300.0f, 400.0f, 20.0f, 600.0f);
	hand.frame();
	float nx = 0.0f, ny = 0.0f;
	REQUIRE(hand.seen("name:malachite", nx, ny));
	REQUIRE(hand.ui->name_at(nx, ny) == "name:malachite");
	hand.glide(nx, ny, 0.5);
	hand.pause(0.6);
	const lab::Ui::NameCardView *c = hand.card("name:malachite");
	REQUIRE(c != nullptr);
	CHECK(c->x >= nx); // (beside its word, on the side away from the screen's middle)
	const float cx = c->x + c->w / 2.0f, cy = c->y + c->h / 2.0f;
	hand.glide(cx, cy, 0.4);
	REQUIRE(hand.card("name:malachite") != nullptr);
	REQUIRE(hand.card("name:malachite")->open);
	CHECK(hand.ui->name_at(cx, cy) == "card:name:malachite");
	// its word a pixel over (within FOLLOW_PX): the card stays, held
	hand.ui->show_text(malachite_line(), 301.0f, 401.0f, 20.0f, 600.0f);
	hand.pause(0.3);
	REQUIRE(hand.card("name:malachite") != nullptr);
	CHECK(hand.card("name:malachite")->open);
	CHECK(hand.card("name:malachite")->share == doctest::Approx(1.0f));
	// its word slid 30 px (a panel scrolled under it): the card shuts though the pointer is in it, a little a frame
	hand.ui->show_text(malachite_line(), 301.0f, 431.0f, 20.0f, 600.0f);
	std::vector<float> out{ 1.0f };
	hand.frame();
	out.push_back(hand.share("name:malachite"));
	REQUIRE(hand.card("name:malachite") != nullptr);
	CHECK_FALSE(hand.card("name:malachite")->open);
	CHECK(out.back() == doctest::Approx(1.0f)); // (turned this frame: its fade from here, a little a frame after)
	// fading out, it covers nothing: what the screen names at the pointer is not the card, and a press there is not the card's
	const std::string under = hand.ui->name_at(hand.x, hand.y);
	CHECK_MESSAGE(under.rfind("card:", 0) != 0, under);
	hand.click();
	out.push_back(hand.share("name:malachite"));
	CHECK((hand.card("name:malachite") == nullptr || (!hand.card("name:malachite")->open && !hand.card("name:malachite")->pinned)));
	for (int k = 0; k < 15; ++k) {
		hand.frame();
		out.push_back(hand.share("name:malachite"));
		const std::string at = hand.ui->name_at(hand.x, hand.y);
		CHECK_MESSAGE(at.rfind("card:", 0) != 0, at);
	}
	CHECK(hand.card("name:malachite") == nullptr);
	int between = 0; // (NC1's steps: a frame's ninth at most, the click's two frames two)
	for (size_t k = 1; k < out.size(); ++k) {
		CHECK(std::fabs(out[k] - out[k - 1]) <= (k == 2 ? 2.0f : 1.0f) / 9.0f + 0.01f);
		between += out[k] > 0.0f && out[k] < 1.0f ? 1 : 0;
	}
	CHECK(between >= 6);
	CHECK(lab::cards::follows(10.0f, 10.0f, 12.0f, 8.0f));
	CHECK_FALSE(lab::cards::follows(10.0f, 10.0f, 12.5f, 10.0f));
	CHECK_FALSE(lab::cards::follows(10.0f, 10.0f, 10.0f, 7.0f));
}

TEST_CASE("name cards: at a person's pace, an item under an open card is located at a part of it the card leaves seen, and one wholly under it is not on the screen (Stage 1254)") {
	Hand hand("fizz");
	float jx = 0.0f, jy = 0.0f;
	REQUIRE(hand.ui->locate("item:jar", jx, jy));
	REQUIRE(hand.ui->name_at(jx, jy) == "item:jar");
	// the bench's squares on the screen, before any card
	std::map<std::string, std::pair<float, float>> squares;
	for (int i = 0; i < 56; ++i) {
		for (int j = 0; j < 30; ++j) {
			const std::string s = "square:" + std::to_string(i) + "," + std::to_string(j);
			float sx = 0.0f, sy = 0.0f;
			if (hand.ui->locate(s, sx, sy)) {
				squares[s] = { sx, sy };
			}
		}
	}
	// a name whose card, beside it, opens over the jar's middle: (Stage 1423) a card opened from a word on the screen meets
	// no vessel where it has a free place, so the name stands where none is (the other side past the screen's left edge,
	// over and under it the jar), and the card opens on its side, over the jar but for the jar's top
	std::optional<lab::a11y::Element> jar;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (e.name == "item:jar") {
			jar = e;
		}
	}
	REQUIRE(jar.has_value());
	const float x0 = jar->x - 253.0f, y0 = jar->y + 0.45f * jar->h;
	hand.ui->show_text(malachite_line(), x0, y0, 20.0f, 600.0f);
	hand.frame();
	float nx = 0.0f, ny = 0.0f;
	REQUIRE(hand.seen("name:malachite", nx, ny));
	hand.glide(nx, ny, 0.5);
	hand.pause(0.6);
	const lab::Ui::NameCardView *c = hand.card("name:malachite");
	REQUIRE(c != nullptr);
	REQUIRE(c->open);
	const auto in_card = [&](float x, float y) { return x >= c->x && x < c->x + c->w && y >= c->y && y < c->y + c->h; };
	REQUIRE_MESSAGE(in_card(jx, jy), "the card over the jar's middle");
	CHECK(hand.ui->name_at(jx, jy) == "card:name:malachite");
	// the jar where the card leaves it seen: a press there is the jar's
	float lx = 0.0f, ly = 0.0f;
	REQUIRE_MESSAGE(hand.ui->locate("item:jar", lx, ly), "the jar's part beside the card: the card at " << c->x << ", " << c->y << " (" << c->w << " x " << c->h << "), the jar at "
															   << jar->x << ", " << jar->y << " (" << jar->w << " x " << jar->h << ")");
	CHECK_FALSE(in_card(lx, ly));
	CHECK(hand.ui->name_at(lx, ly) == "item:jar");
	// a square wholly under the card: not on the screen
	std::string hidden;
	float best = 1e9f;
	for (const auto &[s, p] : squares) {
		const float inset = 60.0f;
		if (p.first < c->x + inset || p.first > c->x + c->w - inset || p.second < c->y + inset || p.second > c->y + c->h - inset) {
			continue;
		}
		const float d = std::fabs(p.first - (c->x + c->w / 2.0f)) + std::fabs(p.second - (c->y + c->h / 2.0f));
		if (d < best) {
			best = d;
			hidden = s;
		}
	}
	REQUIRE_MESSAGE(!hidden.empty(), "a square well inside the card");
	float hx = 0.0f, hy = 0.0f;
	CHECK_FALSE_MESSAGE(hand.ui->locate(hidden, hx, hy), hidden << " at " << hx << ", " << hy);
	// to the jar's seen part at a person's pace and pressed: the card is not pinned by it
	hand.glide(lx, ly, 0.5);
	CHECK(hand.ui->name_at(hand.x, hand.y) == "item:jar");
	hand.click();
	CHECK((hand.card("name:malachite") == nullptr || !hand.card("name:malachite")->pinned));
}

// ---- (Stage 1699, GAME_SPEC §13.26, §18 HV1; the user 2026-12-24 "it should just say names and have the diagram", 2026-12-27 "a click on a compound name should open the
// compendium page, always; a hover should bring the page preview") a compound's card is its page's head by the page's own code; its click opens its page

namespace {

struct Said {
	std::string text;
	uint32_t color = 0;
};

// the texts the card at `c` draws (its own rectangle's: a text whose start lies in it, after the card's own rectangle in the list)
std::vector<Said> card_texts(const lab::DrawList &list, float cx, float cy, float cw, float ch) {
	size_t from = list.commands.size();
	for (size_t k = list.commands.size(); k-- > 0;) {
		const lab::DrawCommand &d = list.commands[k];
		if (d.type == lab::DrawCommand::Rect && std::fabs(d.x - cx) < 0.01f && std::fabs(d.y - cy) < 0.01f && std::fabs(d.w - cw) < 0.01f && d.count == 0 && d.width >= 2.0f) {
			from = k;
			break;
		}
	}
	std::vector<Said> out;
	for (size_t k = from; k < list.commands.size(); ++k) {
		const lab::DrawCommand &d = list.commands[k];
		if (d.type == lab::DrawCommand::Text && d.x >= cx && d.x <= cx + cw && d.y >= cy && d.y <= cy + ch) {
			out.push_back(Said{ list.text.c_str() + d.first, d.color });
		}
	}
	return out;
}

// HV1 (§18): a hovered compound name's card shows its own species' head and never another's: its first text is the species' title; each text in the accent
// (a name) is the title or one of its elements' names (ELEMENTS); a text is its string and its colour (the face of a chip or a name is told by the colour); none is a chip (a phase or a state), a property's label or the "open the page" line (the name
// itself opens it); and a click on the name opened the page of the same species (OPENED); "" where it holds
std::string check_HV1(const std::vector<Said> &texts, const std::string &title, const std::set<std::string> &elements, const std::string &opened, const std::string &species) {
	if (texts.empty() || texts.front().text != title) {
		return "HV1: the card's first text is not the species' title \"" + title + "\"";
	}
	static const char *const NOT_IN_A_HOVER[] = { "solid", "liquid", "gas", "dissolved", "molar mass", "density", "open the page \xE2\x80\xBA", "PROPERTIES" };
	for (const Said &t : texts) {
		for (const char *no : NOT_IN_A_HOVER) {
			if (t.text == no) {
				return "HV1: the card draws \"" + t.text + "\", which is not in a hover";
			}
		}
		if (t.color == lab::cards::ACCENT && t.text != title && elements.count(t.text) == 0) {
			return "HV1: the card names \"" + t.text + "\", which is no name of the species";
		}
	}
	if (opened != species) {
		return "HV1: a click on the name opened \"" + opened + "\", not the page of " + species;
	}
	return {};
}

} // namespace

TEST_CASE("name cards: at a person's pace, a compound's card is its page's head (names, formula, picture) drawn by the page's own code, then what it is made of; a click on the name opens its page at once and pins nothing (HV1) (Stage 1699)") {
	Hand hand("fizz");
	hand.ui->show_text(malachite_line(), 300.0f, 400.0f, 20.0f, 600.0f);
	hand.frame();
	float nx = 0.0f, ny = 0.0f;
	REQUIRE(hand.seen("name:malachite", nx, ny));
	hand.glide(nx, ny, 0.5);
	hand.pause(0.6);
	const lab::Ui::NameCardView *c = hand.card("name:malachite");
	REQUIRE(c != nullptr);
	CHECK(c->w == doctest::Approx(300.0f)); // (main's card width: the card is no larger than it was)
	const lab::DrawList list = hand.ui->draw();
	const std::vector<Said> texts = card_texts(list, c->x, c->y, c->w, c->h);
	// its page's head: the title, then the scientific name and the formula, the same texts the preview of the species draws
	lab::page::SubstancePage sub;
	REQUIRE(lab::page::substance_page(lab::builtin_table(), {}, nullptr, lab::page::Works{}, "malachite", sub));
	std::set<std::string> elements;
	for (const std::string &symbol : lab::elements_in("Cu2CO3(OH)2")) {
		elements.insert(lab::element_of(symbol)->name);
	}
	// one drawing path: the preview of the species, shown elsewhere, draws the same texts, each in the same colour, as the head of the card
	hand.ui->show_preview("malachite", 1000.0f, 100.0f);
	hand.pause(0.6);
	float px = 0.0f, py = 0.0f, pw = 0.0f, ph = 0.0f;
	REQUIRE(hand.ui->preview_rect(px, py, pw, ph));
	const std::vector<Said> preview = card_texts(hand.ui->draw(), px, py, pw, ph);
	REQUIRE_FALSE(preview.empty());
	size_t head_texts = 0; // (the card's head: the texts before its "made of" line; the preview's picture box repeats the formula large, the card writes it once)
	while (head_texts < texts.size() && texts[head_texts].text != "made") {
		++head_texts;
	}
	REQUIRE(head_texts > 0);
	REQUIRE(preview.size() >= head_texts);
	for (size_t k = 0; k < head_texts; ++k) {
		CHECK_MESSAGE((texts[k].text == preview[k].text && texts[k].color == preview[k].color), "text " << k << ": \"" << texts[k].text << "\" and \"" << preview[k].text << "\"");
	}
	hand.ui->show_preview("", 0.0f, 0.0f);
	// the "made of" line is kept, its element names the nested cards' words; no "open the page" line
	bool made_of = false, open_line = false;
	for (size_t k = 0; k < texts.size(); ++k) { // ("made" and "of" are drawn as two words)
		made_of = made_of || (texts[k].text == "made" && k + 1 < texts.size() && texts[k + 1].text == "of");
		open_line = open_line || texts[k].text == "open" || texts[k].text.rfind("open the page", 0) == 0;
	}
	CHECK(made_of);
	CHECK_FALSE(open_line);
	float ex = 0.0f, ey = 0.0f;
	CHECK(hand.seen("element:Cu", ex, ey));
	// a click on the name: its page, at once (the second frame), the card pinned by nothing; HV1 is held to the page the click really opened
	hand.glide(nx, ny, 0.3);
	hand.click();
	CHECK(hand.ui->compendium_page() == "malachite");
	CHECK(check_HV1(texts, sub.first, elements, hand.ui->compendium_page(), "malachite") == "");
	for (const lab::Ui::NameCardView &card : hand.ui->name_cards()) {
		CHECK_FALSE_MESSAGE(card.pinned, card.name);
	}
}

TEST_CASE("name cards: HV1 fires on another species' name, a phase chip, a property's label, the \"open the page\" line, a title missing and a click that opened another page (Stage 1699)") {
	const std::set<std::string> elements{ "copper", "carbon", "oxygen", "hydrogen" };
	const std::vector<Said> good{ { "malachite", lab::cards::ACCENT }, { "copper(II) carbonate hydroxide", lab::cards::INK }, { "made of", lab::cards::DIM }, { "copper", lab::cards::ACCENT } };
	CHECK(check_HV1(good, "malachite", elements, "malachite", "malachite") == "");
	for (const char *bad : { "solid", "molar mass", "density", "open the page \xE2\x80\xBA" }) {
		std::vector<Said> t = good;
		t.push_back(Said{ bad, lab::cards::DIM });
		CHECK_FALSE_MESSAGE(check_HV1(t, "malachite", elements, "malachite", "malachite").empty(), bad);
	}
	std::vector<Said> other = good;
	other.push_back(Said{ "azurite", lab::cards::ACCENT }); // (another species' name)
	CHECK_FALSE(check_HV1(other, "malachite", elements, "malachite", "malachite").empty());
	std::vector<Said> wrong = good;
	wrong.front().text = "azurite";
	CHECK_FALSE(check_HV1(wrong, "malachite", elements, "malachite", "malachite").empty());
	CHECK_FALSE(check_HV1({}, "malachite", elements, "malachite", "malachite").empty());
	CHECK_FALSE(check_HV1(good, "malachite", elements, "azurite", "malachite").empty());
}

// ---- (Stage 1714, the user 2026-12-28: "If clicking on a compound's name always opens their compendium page, then I want the same for element names. Also the hover should open the element card.")

namespace {

// copper named in a line of text at (300, 400), the pointer rested on it until its card is open
std::string copper_line_rested(Hand &hand, float &nx, float &ny) {
	hand.ui->show_text(lab::typeset::markup("A {element:Cu} wire.", chem::builtin_species()), 300.0f, 400.0f, 20.0f, 600.0f);
	hand.frame();
	REQUIRE(hand.seen("element:Cu", nx, ny));
	hand.glide(nx, ny, 0.5);
	hand.pause(0.45); // (the rest of 0.3 s and the card's fade)
	return "element:Cu";
}

} // namespace

TEST_CASE("name cards: at a person's pace, a hover on an element's name opens its card as before and a click on the name opens its page at once and pins nothing (HV1) (Stage 1714)") {
	Hand hand("fizz");
	float nx = 0.0f, ny = 0.0f;
	const std::string name = copper_line_rested(hand, nx, ny);
	const lab::Ui::NameCardView *c = hand.card(name);
	REQUIRE(c != nullptr);
	CHECK(c->share == doctest::Approx(1.0f));
	CHECK(c->w == doctest::Approx(250.0f));
	const std::vector<Said> texts = card_texts(hand.ui->draw(), c->x, c->y, c->w, c->h);
	REQUIRE_FALSE(texts.empty());
	CHECK(texts.front().text == "copper");
	for (const Said &t : texts) {
		CHECK_MESSAGE(t.text.rfind("open the page", 0) != 0, "an \"open the page\" line is drawn");
	}
	{ float ox = 0.0f, oy = 0.0f; CHECK_FALSE(hand.seen("page:open:element:Cu", ox, oy)); }
	CHECK(hand.ui->compendium_page().empty()); // (a hover opens no page)
	hand.click(); // (the pointer is still on the word)
	CHECK(hand.ui->compendium_page() == "element:Cu");
	CHECK(check_HV1(texts, "copper", { "Cu" }, hand.ui->compendium_page(), "element:Cu") == "");
	for (const lab::Ui::NameCardView &card : hand.ui->name_cards()) {
		CHECK_FALSE_MESSAGE(card.pinned, card.name);
	}
}

TEST_CASE("name cards: at a person's pace, a click on an element's name in a compound's \"made of\" line opens the element's page and pins no card (Stage 1714)") {
	Hand hand("fizz");
	hand.open_details();
	float nx = 0.0f, ny = 0.0f;
	REQUIRE(hand.seen("name:malachite", nx, ny));
	hand.glide(nx, ny, 0.5);
	hand.pause(0.6);
	REQUIRE(hand.card("name:malachite") != nullptr);
	float ex = 0.0f, ey = 0.0f;
	REQUIRE(hand.seen("element:Cu", ex, ey));
	hand.glide(ex, ey, 0.4);
	hand.frame();
	REQUIRE(hand.ui->name_at(hand.x, hand.y) == "element:Cu");
	hand.click();
	hand.frame();
	CHECK(hand.ui->compendium_page() == "element:Cu");
	for (const lab::Ui::NameCardView &card : hand.ui->name_cards()) {
		CHECK_FALSE_MESSAGE(card.pinned, card.name);
	}
}

TEST_CASE("name cards: at a person's pace, Enter on a focused element name opens its page and pins nothing (Stage 1714)") {
	Hand hand("fizz");
	hand.ui->show_text(lab::typeset::markup("A {element:Cu} wire.", chem::builtin_species()), 300.0f, 400.0f, 20.0f, 600.0f);
	hand.pause(0.2);
	hand.ui->focus("element:Cu");
	hand.pause(0.2);
	REQUIRE(hand.ui->focused() == "element:Cu");
	hand.ui->key(lab::Ui::KeyEnter);
	hand.pause(0.3);
	CHECK(hand.ui->compendium_page() == "element:Cu");
	for (const lab::Ui::NameCardView &card : hand.ui->name_cards()) {
		CHECK_FALSE_MESSAGE(card.pinned, card.name);
	}
}

TEST_CASE("name cards: at a person's pace, a press on an element card's body pins it, and Escape lets it go (Stage 1714)") {
	Hand hand("fizz");
	float nx = 0.0f, ny = 0.0f;
	const std::string name = copper_line_rested(hand, nx, ny);
	const lab::Ui::NameCardView *c = hand.card(name);
	REQUIRE(c != nullptr);
	hand.glide(c->x + c->w / 2.0f, c->y + c->h / 2.0f, 0.4);
	hand.pause(0.2);
	hand.click();
	hand.frame();
	REQUIRE(hand.card(name) != nullptr);
	CHECK(hand.card(name)->pinned);
	CHECK(hand.ui->compendium_page().empty());
	hand.ui->key(lab::Ui::KeyEscape);
	hand.frame();
	REQUIRE(hand.card(name) != nullptr);
	CHECK_FALSE(hand.card(name)->pinned);
}

TEST_CASE("name cards: HV1 fires on an element card's \"open the page\" line and on a click that opened another element's page (Stage 1714)") {
	const std::vector<Said> good{ { "copper", lab::cards::ACCENT }, { "symbol Cu", lab::cards::INK } };
	CHECK(check_HV1(good, "copper", {}, "element:Cu", "element:Cu") == "");
	std::vector<Said> line = good;
	line.push_back(Said{ "open the page \xE2\x80\xBA", lab::cards::DIM });
	CHECK_FALSE(check_HV1(line, "copper", {}, "element:Cu", "element:Cu").empty());
	CHECK_FALSE(check_HV1(good, "copper", {}, "element:Ag", "element:Cu").empty());
	CHECK_FALSE(check_HV1(good, "silver", {}, "element:Cu", "element:Cu").empty());
}

// ---- (Stage 1699, §18 HV1's second clause) nothing the card draws is outside its rectangle, and its "made of" line wraps by the card's inner width

namespace {

struct Placed1 {
	std::string text;
	float x = 0.0f, y = 0.0f, right = 0.0f, size = 0.0f;
};

// every text the card draws (a text whose start lies in the card's rectangle), with its start and its right end (its advances at its size and face)
std::vector<Placed1> card_placed(const lab::DrawList &list, float cx, float cy, float cw, float ch) {
	size_t from = list.commands.size();
	for (size_t k = list.commands.size(); k-- > 0;) {
		const lab::DrawCommand &d = list.commands[k];
		if (d.type == lab::DrawCommand::Rect && std::fabs(d.x - cx) < 0.01f && std::fabs(d.y - cy) < 0.01f && std::fabs(d.w - cw) < 0.01f && d.count == 0 && d.width >= 2.0f) {
			from = k;
			break;
		}
	}
	std::vector<Placed1> out;
	for (size_t k = from; k < list.commands.size(); ++k) {
		const lab::DrawCommand &d = list.commands[k];
		if (d.type == lab::DrawCommand::Text && d.x >= cx && d.x <= cx + cw && d.y >= cy && d.y <= cy + ch) {
			lab::typeset::Run r;
			r.text = list.text.c_str() + d.first;
			r.face = d.width == 2.0f || d.width == 4.0f ? lab::typeset::Face::Bold : lab::typeset::Face::Regular;
			out.push_back(Placed1{ r.text, d.x, d.y, d.x + static_cast<float>(lab::typeset::width_of(r, d.h)), d.h });
		}
	}
	return out;
}

// HV1 (second clause): no text ends past the card's right edge (less its pad) or lies under its bottom edge; "made" and "of" and the first name stand on one line
std::string check_HV1_inside(const std::vector<Placed1> &texts, float cx, float cy, float cw, float ch) {
	for (const Placed1 &t : texts) {
		if (t.right > cx + cw + 0.01f) {
			return "HV1: \"" + t.text + "\" ends at " + std::to_string(t.right) + ", past the card's right edge " + std::to_string(cx + cw);
		}
		if (t.y > cy + ch) {
			return "HV1: \"" + t.text + "\" lies below the card";
		}
	}
	for (size_t k = 0; k + 2 < texts.size(); ++k) {
		if (texts[k].text == "made") {
			if (texts[k + 1].text != "of" || std::fabs(texts[k + 1].y - texts[k].y) > 0.5f || std::fabs(texts[k + 2].y - texts[k].y) > 0.5f) {
				return "HV1: \"made\" is not on one line with \"of\" and a name";
			}
			return {};
		}
	}
	return "HV1: no \"made of\" line";
}

} // namespace

TEST_CASE("name cards: at a person's pace, a compound of five elements has every text of its card inside the card, its \"made of\" on one line with its first name (HV1) (Stage 1699)") {
	Hand hand("fizz");
	for (const char *species : { "methyl_orange_aq", "nickel_sulfate_tetrahydrate", "malachite" }) {
		CAPTURE(std::string(species));
		hand.ui->show_text(lab::typeset::markup(std::string("{name:") + species + "|this} is it.", chem::builtin_species()), 300.0f, 400.0f, 20.0f, 600.0f);
		hand.frame();
		float nx = 0.0f, ny = 0.0f;
		REQUIRE(hand.seen(std::string("name:") + species, nx, ny));
		hand.glide(nx, ny, 0.5);
		hand.pause(0.6);
		const lab::Ui::NameCardView *c = hand.card(std::string("name:") + species);
		REQUIRE(c != nullptr);
		const std::vector<Placed1> texts = card_placed(hand.ui->draw(), c->x, c->y, c->w, c->h);
		REQUIRE_FALSE(texts.empty());
		const std::string said = check_HV1_inside(texts, c->x, c->y, c->w, c->h);
		CHECK_MESSAGE(said.empty(), said);
		hand.glide(900.0f, 900.0f, 0.5);
		hand.pause(0.8);
	}
}

TEST_CASE("name cards: HV1's second clause fires on a text past the card's edge, a text below it and a \"made\" alone on its line (Stage 1699)") {
	const std::vector<Placed1> good{ { "made", 10.0f, 50.0f, 40.0f }, { "of", 44.0f, 50.0f, 56.0f }, { "carbon", 60.0f, 50.0f, 100.0f } };
	CHECK(check_HV1_inside(good, 0.0f, 0.0f, 120.0f, 80.0f) == "");
	std::vector<Placed1> past = good;
	past.push_back(Placed1{ "sulfur", 100.0f, 50.0f, 140.0f });
	CHECK_FALSE(check_HV1_inside(past, 0.0f, 0.0f, 120.0f, 80.0f).empty());
	std::vector<Placed1> below = good;
	below.push_back(Placed1{ "x", 10.0f, 90.0f, 20.0f });
	CHECK_FALSE(check_HV1_inside(below, 0.0f, 0.0f, 120.0f, 80.0f).empty());
	std::vector<Placed1> alone = good;
	alone[1].y = 70.0f;
	alone[2].y = 70.0f;
	CHECK_FALSE(check_HV1_inside(alone, 0.0f, 0.0f, 120.0f, 80.0f).empty());
	CHECK_FALSE(check_HV1_inside({}, 0.0f, 0.0f, 120.0f, 80.0f).empty());
}

// ---- (Stage 1699, the user 2026-12-28: "How did the card get bigger? Didn't I ask you to have less information in it?") no card larger than main's

TEST_CASE("name cards: at a person's pace, every compound's card is no wider and no taller than the card main drew for it, and its formula is written once (Stage 1699)") {
	const nlohmann::json main = nlohmann::json::parse(pupil::read("native/tests/data/name_card_sizes_main.json"));
	const chem::SpeciesTable &table = lab::builtin_table();
	REQUIRE(main.at("sizes").size() >= 370); // (the measured: 374)
	Hand hand("fizz");
	int measured = 0;
	float worst_w = 0.0f, worst_h = 0.0f;
	int titles_at_20 = 0;
	std::string worst;
	for (const auto &[id, size] : main.at("sizes").items()) {
		REQUIRE(table.has(table.find(id)));
		hand.ui->show_text(lab::typeset::markup("{name:" + id + "|it}", table), 600.0f, 300.0f, 18.0f, 400.0f);
		hand.pause(0.05);
		float nx = 0.0f, ny = 0.0f;
		REQUIRE_MESSAGE(hand.seen("name:" + id, nx, ny), id);
		hand.glide(nx, ny, 0.2);
		hand.pause(0.7);
		const lab::Ui::NameCardView *c = hand.card("name:" + id);
		REQUIRE_MESSAGE(c != nullptr, "no card for " << id);
		const float mw = size[0].get<float>(), mh = size[1].get<float>();
		CHECK_MESSAGE(c->w <= mw + 0.01f, id << ": width " << c->w << " over main's " << mw);
		CHECK_MESSAGE(c->h <= mh + 0.01f, id << ": height " << c->h << " over main's " << mh);
		if (c->h / mh > worst_h) {
			worst_h = c->h / mh;
			worst = id;
		}
		worst_w = std::max(worst_w, c->w / mw);
		// the formula once, and no text larger than the card's title (20 px): the formula was repeated large (30 px) in a box where there is no diagram
		const std::vector<Placed1> texts = card_placed(hand.ui->draw(), c->x, c->y, c->w, c->h);
		const std::string inside = check_HV1_inside(texts, c->x, c->y, c->w, c->h);
		CHECK_MESSAGE(inside.empty(), id << ": " << inside);
		for (const Placed1 &t : texts) {
			CHECK_MESSAGE(t.size <= 20.01f, id << ": \"" << t.text << "\" is drawn at " << t.size << " px");
		}
		// the title at the card's 20 px (a long one shrunk to fit its line) and the formula at 18 (its subscripts smaller): the first text is the title, the formula's first piece follows the names
		if (texts[0].text.size() <= 20) { // (a short title fits its line at the card's 20 px: it is drawn at 20, not shrunk)
			CHECK_MESSAGE(std::fabs(texts[0].size - 20.0f) < 0.01f, id << ": the title \"" << texts[0].text << "\" at " << texts[0].size);
			++titles_at_20;
		}
		float formula_size = 0.0f;
		for (const Placed1 &t : texts) {
			if (t.size > 17.0f && t.size < 18.01f) {
				formula_size = std::max(formula_size, t.size);
			}
		}
		CHECK_MESSAGE(std::fabs(formula_size - 18.0f) < 0.01f, id << ": no text is drawn at the formula's 18 px");
		++measured;
		hand.glide(1500.0f, 900.0f, 0.1);
		hand.pause(0.8);
	}
	CHECK_MESSAGE(titles_at_20 >= 100, "only " << titles_at_20 << " short titles were held at 20 px");
	MESSAGE("compounds compared: " << measured << "; the largest height against main's " << worst_h << " (" << worst << "), the largest width " << worst_w);
}

TEST_CASE("name cards: at a person's pace, carbon dioxide's card has its title no lower than main's (35 px from the card's top to its baseline) and a gap between its formula and its structure's box (Stage 1699)") {
	Hand hand("fizz");
	hand.ui->show_text(lab::typeset::markup("{name:carbon_dioxide|this} is it.", chem::builtin_species()), 600.0f, 300.0f, 20.0f, 600.0f);
	hand.frame();
	float nx = 0.0f, ny = 0.0f;
	REQUIRE(hand.seen("name:carbon_dioxide", nx, ny));
	hand.glide(nx, ny, 0.5);
	hand.pause(0.8);
	const lab::Ui::NameCardView *c = hand.card("name:carbon_dioxide");
	REQUIRE(c != nullptr);
	const std::vector<Placed1> texts = card_placed(hand.ui->draw(), c->x, c->y, c->w, c->h);
	REQUIRE(texts.size() >= 3);
	CHECK_MESSAGE(texts[0].y - c->y <= 35.0f + 0.5f, "the title's baseline is " << texts[0].y - c->y << " px under the card's top; main's is 35");
	float formula_y = 0.0f;
	for (const Placed1 &t : texts) {
		formula_y = t.text == "CO" ? t.y : formula_y; // (the formula's first piece)
	}
	const std::optional<lab::a11y::Element> box = [&]() -> std::optional<lab::a11y::Element> {
		for (const lab::a11y::Element &e : hand.ui->elements()) {
			if (e.name == "card:structure:carbon_dioxide") {
				return e;
			}
		}
		return std::nullopt;
	}();
	REQUIRE(box.has_value());
	REQUIRE(formula_y > 0.0f);
	CHECK_MESSAGE(box->y - formula_y >= 4.0f, "the formula's baseline " << formula_y << ", the box's top " << box->y);
}

// (Stage 1745) Enter on a focused element name, played and replayed: the same page open (a guard: it passes on main)
TEST_CASE("name cards: Enter on a focused element name opens its page, and a journal of it replays to the same page (Stage 1745)") {
	Hand hand("fizz");
	hand.ui->record("test");
	hand.ui->show_text(lab::typeset::markup("A {element:Cu} wire.", chem::builtin_species()), 300.0f, 400.0f, 20.0f, 600.0f);
	hand.pause(0.2);
	hand.ui->focus("element:Cu");
	hand.pause(0.2);
	REQUIRE(hand.ui->focused() == "element:Cu");
	hand.ui->key(lab::Ui::KeyEnter);
	hand.pause(0.3);
	REQUIRE(hand.ui->compendium_page() == "element:Cu");
	hand.ui->mark_journal();
	const std::string journal = hand.ui->take_journal();
	std::string why;
	std::unique_ptr<lab::ScreenReplay> rep = lab::ScreenReplay::open(journal, why, [](lab::Ui &ui) {
		std::string w;
		(void)ui.experiments(pupil::read("data/experiments.json"), w, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); });
		ui.show_text(lab::typeset::markup("A {element:Cu} wire.", chem::builtin_species()), 300.0f, 400.0f, 20.0f, 600.0f);
	});
	REQUIRE_MESSAGE(rep != nullptr, why);
	CHECK_MESSAGE(rep->verify(), rep->difference());
	CHECK(rep->ui().compendium_page() == "element:Cu");
}
