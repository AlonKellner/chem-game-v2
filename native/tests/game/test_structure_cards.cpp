// Stage 1423: a substance's structure picture on its name's card and on its page (GAME_SPEC §13.26, §13.28;
// docs/roadmap/COMPENDIUM.md row e; docs/TDD_1423_STRUCTURE_PICTURES.md; Screen's review of 2026-12-25). The card shows
// its names and its picture in a 272 x 120 box, the formula on its own line under it; a substance with no picture, or a
// big dye whose bonds would be under 16 px there, shows its formula alone, and its page shows the picture at full size.
// The picture fades with its card (SM1). Played at a person's pace: the pointer goes where a hand goes, a frame at a
// time, and finds a thing only where the screen shows it.
#include "chem/species.hpp"
#include "lab/look_b.hpp"
#include "lab/a11y.hpp"
#include "lab/name_cards.hpp"
#include "lab/structures.hpp"
#include "lab/tables.hpp"
#include "lab/text_spans.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>
#include "pupil.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

constexpr uint32_t CARD_FILL_RGB = 0x2b2f36u, BOND_RGB = 0xe6e6e6u; // (the card's fill; a bond's ink, the card's text's)

struct Box {
	float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
	bool has(float px, float py) const { return px >= x - 0.5f && px <= x + w + 0.5f && py >= y - 0.5f && py <= y + h + 0.5f; }
};

bool overlaps(const Box &a, const Box &b) {
	return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}

struct Hand {
	std::unique_ptr<lab::Ui> ui;
	float x = 960.0f, y = 300.0f;
	bool held = false;
	std::vector<lab::Ui::NameCardView> cards;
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
	void glide(float tx, float ty, double seconds, const std::function<void()> &each = {}) {
		const float ax = x, ay = y;
		const int n = std::max(1, static_cast<int>(std::lround(seconds * 60.0)));
		for (int k = 1; k <= n; ++k) {
			const double t = static_cast<double>(k) / n;
			const float s = static_cast<float>(t * t * t * (10.0 - 15.0 * t + 6.0 * t * t));
			x = ax + (tx - ax) * s;
			y = ay + (ty - ay) * s;
			frame();
			if (each) {
				each();
			}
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
	const lab::Ui::NameCardView *card(const std::string &name) const {
		for (const lab::Ui::NameCardView &c : cards) {
			if (c.name == name) {
				return &c;
			}
		}
		return nullptr;
	}
	std::optional<lab::a11y::Element> element(const std::string &name) {
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name == name) {
				return e;
			}
		}
		return std::nullopt;
	}
	// a lesson's line naming `species`, shown at (lx, ly), as a panel's text would be
	void show(const std::string &species, const std::string &words, float lx, float ly) {
		ui->show_text(lab::typeset::markup("Some {name:" + species + "|" + words + "} here.", lab::builtin_table()), lx, ly, 18.0f, 400.0f);
		pause(0.1);
	}
	// a name rested on, at a person's pace, until its card is open and shown whole
	const lab::Ui::NameCardView &rest_on(const std::string &name) {
		float nx = 0.0f, ny = 0.0f;
		REQUIRE_MESSAGE(seen(name, nx, ny), name << " not on the screen");
		glide(nx, ny, 0.4);
		pause(0.6);
		const lab::Ui::NameCardView *c = card(name);
		REQUIRE_MESSAGE(c != nullptr, "no card for " << name);
		REQUIRE(c->share == doctest::Approx(1.0f));
		return *c;
	}
	// the press on a card's "open the page", the pointer gone into the card from its word
	void open_page(const std::string &species) {
		const std::string open = "name:" + species; // (Stage 1699: the card has no "open the page" line; its name, under the pointer, opens the page)
		float ox = 0.0f, oy = 0.0f;
		REQUIRE_MESSAGE(seen(open, ox, oy), open << " not on the screen");
		glide(ox, oy, 0.4);
		pause(0.1);
		REQUIRE_MESSAGE(ui->name_at(x, y) == open, "at " << open << ": " << ui->name_at(x, y));
		click();
		pause(0.4);
		REQUIRE(ui->compendium_page() == species);
	}
};

// a picture's bonds as painted inside `in` after the card's fill at (card_x, card_y) (any fill where card_x < 0): how many,
// and the most alpha of any
struct Bonds {
	int lines = 0;
	uint32_t alpha = 0;
	float longest = 0.0f;
};
Bonds bonds_in(const lab::DrawList &d, const Box &in, float card_x = -1.0f, float card_y = -1.0f, uint32_t bond = BOND_RGB) {
	Bonds out;
	size_t from = 0;
	if (card_x >= 0.0f) {
		from = d.commands.size();
		for (size_t i = 0; i < d.commands.size(); ++i) {
			const lab::DrawCommand &c = d.commands[i];
			if (c.type == lab::DrawCommand::Rect && (c.color >> 8) == CARD_FILL_RGB && std::fabs(c.x - card_x) < 0.5f && std::fabs(c.y - card_y) < 0.5f) {
				from = i + 1;
			}
		}
	}
	for (size_t i = from; i < d.commands.size(); ++i) {
		const lab::DrawCommand &c = d.commands[i];
		if (c.type == lab::DrawCommand::Line && (c.color >> 8) == bond && in.has(c.x, c.y) && in.has(c.w, c.h)) {
			++out.lines;
			out.alpha = std::max(out.alpha, c.color & 0xffu);
			out.longest = std::max(out.longest, std::hypot(c.w - c.x, c.h - c.y));
		}
	}
	return out;
}

// the first text painted in `in` that reads `text`: its baseline's start, or none
std::optional<std::pair<float, float>> text_at(const lab::DrawList &d, const std::string &text, const Box &in) {
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && in.has(c.x, c.y) && c.first >= 0 && static_cast<size_t>(c.first) < d.text.size() && d.text.c_str() + c.first == text) {
			return std::pair{ c.x, c.y };
		}
	}
	return std::nullopt;
}

Box box_of(const lab::a11y::Element &e) {
	return Box{ e.x, e.y, e.w, e.h };
}
Box box_of(const lab::Ui::NameCardView &c) {
	return Box{ c.x, c.y, c.w, c.h };
}

} // namespace

TEST_CASE("structure cards: at a person's pace, resting on a substance's name opens its card with its structure picture, named in the tree, its formula above it, the box as tall as its drawing needs (Stage 1423)") {
	Hand hand;
	hand.show("acetic_acid_aq", "vinegar", 600.0f, 300.0f);
	const lab::Ui::NameCardView c = hand.rest_on("name:acetic_acid_aq");
	// the picture, found where the screen shows it, in the card
	float px = 0.0f, py = 0.0f;
	REQUIRE_MESSAGE(hand.seen("card:structure:acetic_acid_aq", px, py), "the card shows no structure picture");
	CHECK(box_of(c).has(px, py));
	const std::optional<lab::a11y::Element> e = hand.element("card:structure:acetic_acid_aq");
	REQUIRE(e.has_value());
	CHECK(e->role == lab::a11y::Role::Region);
	CHECK(e->label == "structure of acetic acid");
	CHECK(e->w == doctest::Approx(lab::structures::CARD_BOX_W));
	{ // (Stage 1699, the user: the box no taller than its drawing needs with its margin, never above main's CARD_BOX_H): exactly what the drawing needs, the one pixel being the outline
		const lab::structures::Picture *pic = lab::structures::picture_of("acetic_acid_aq");
		REQUIRE(pic != nullptr);
		const float bond = lab::structures::bond_px(*pic, lab::structures::CARD_BOX_W, lab::structures::CARD_BOX_H);
		const float need = std::min(lab::structures::CARD_BOX_H, static_cast<float>(pic->h) * bond + 2.0f * lab::structures::BOX_MARGIN_PX + 1.0f);
		CHECK(e->h == doctest::Approx(need).epsilon(0.001));
		CHECK(e->h < lab::structures::CARD_BOX_H); // (acetic acid's drawing needs less than the 120 px main drew it in)
	}
	// its bonds painted in its box, over the card: acetic acid's four (a double bond two lines), at the largest bond, 28 px
	const Box pic = box_of(*e);
	const Bonds b = bonds_in(hand.ui->draw(), pic, c.x, c.y);
	CHECK(b.lines >= 4);
	CHECK(b.alpha == 0xffu);
	CHECK(b.longest <= lab::structures::MAX_BOND_PX + 0.5f);
	CHECK(b.longest >= 0.6f * lab::structures::MAX_BOND_PX); // (a bond's line, shortened only at a label)
	// its labels: the hydroxyl's and the carbonyl's oxygens, in the box
	const std::optional<std::pair<float, float>> oh = text_at(hand.ui->draw(), "O", box_of(c));
	REQUIRE(oh.has_value());
	CHECK(pic.has(oh->first, oh->second));
	// the formula on its own line, never over the box (Screen's review: over its corner it crowded a label); Stage 1699: above it, as the page's head has it
	const std::optional<std::pair<float, float>> formula = text_at(hand.ui->draw(), "CH", box_of(c));
	REQUIRE(formula.has_value());
	CHECK(formula->second < pic.y);
	CHECK(box_of(c).has(formula->first, formula->second));
}

TEST_CASE("structure cards: at a person's pace, a substance with no picture, and a big dye whose bonds would be under 16 px, show the formula alone on the card (Stage 1423)") {
	Hand hand;
	hand.show("acetic_acid_aq", "vinegar", 600.0f, 300.0f);
	const float with_picture = hand.rest_on("name:acetic_acid_aq").h;
	hand.glide(300.0f, 900.0f, 0.5);
	hand.pause(0.5);
	for (const std::string &species : { std::string("copper"), std::string("phenolphthalein_aq") }) {
		CAPTURE(species);
		const lab::structures::Picture *p = lab::structures::picture_of(species);
		if (species == "copper") {
			CHECK(p == nullptr); // (an atom alone)
		} else {
			REQUIRE(p != nullptr); // (a picture, too small for a card: its page's)
			CHECK(lab::structures::bond_px(*p, lab::structures::CARD_BOX_W, lab::structures::CARD_BOX_H) < lab::structures::MIN_CARD_BOND_PX);
		}
		hand.show(species, "this", 600.0f, 300.0f);
		const lab::Ui::NameCardView c = hand.rest_on("name:" + species);
		float px = 0.0f, py = 0.0f;
		CHECK_FALSE(hand.seen("card:structure:" + species, px, py));
		CHECK_FALSE(hand.element("card:structure:" + species).has_value());
		CHECK(bonds_in(hand.ui->draw(), box_of(c), c.x, c.y).lines == 0);
		CHECK(c.h < with_picture); // (the formula's box as before: no picture's)
		hand.glide(300.0f, 900.0f, 0.5);
		hand.pause(0.5);
	}
}

TEST_CASE("structure cards: at a person's pace, a substance's page shows its picture, a big dye's at full size (Stage 1423)") {
	for (const std::string &species : { std::string("acetic_acid_aq"), std::string("phenolphthalein_aq") }) {
		CAPTURE(species);
		Hand hand;
		hand.show(species, "this", 600.0f, 300.0f);
		hand.rest_on("name:" + species);
		hand.open_page(species);
		float px = 0.0f, py = 0.0f;
		REQUIRE_MESSAGE(hand.seen("page:structure:" + species, px, py), "the page shows no structure picture");
		const std::optional<lab::a11y::Element> e = hand.element("page:structure:" + species);
		REQUIRE(e.has_value());
		CHECK(e->role == lab::a11y::Role::Region);
		CHECK(e->label.rfind("structure of ", 0) == 0);
		hand.glide(300.0f, 900.0f, 0.5); // (the pointer gone: the card with it)
		hand.pause(0.5);
		const Bonds b = bonds_in(hand.ui->draw(), box_of(*e), -1.0f, -1.0f, lab::look_b::INK >> 8); // (Stage 1948: the page is the tables' panel's, its box white, its bonds dark)
		CHECK(b.lines >= 4);
		CHECK(b.alpha == 0xffu);
		const lab::structures::Picture *p = lab::structures::picture_of(species);
		REQUIRE(p != nullptr);
		// full size: as large as its box lets it, at least the card's least
		CHECK(lab::structures::bond_px(*p, e->w, e->h) >= lab::structures::MIN_CARD_BOND_PX);
		CHECK(b.longest <= lab::structures::bond_px(*p, e->w, e->h) + 0.5f);
	}
}

TEST_CASE("structure cards: at a person's pace, the picture fades in and out with its card, every frame from the rest, no frame's jump (SM1) (Stage 1423)") {
	Hand hand;
	hand.show("ethanol", "alcohol", 600.0f, 300.0f);
	float nx = 0.0f, ny = 0.0f;
	REQUIRE(hand.seen("name:ethanol", nx, ny));
	hand.glide(nx, ny + 40.0f, 0.4);
	hand.glide(nx, ny, 0.2);
	// every frame from the rest: the card's share and the picture's alpha, its box where the card puts it
	std::vector<float> shares{ 0.0f }, alphas{ 0.0f };
	std::optional<Box> pic;
	bool counted = false;
	int lines = 0;
	const auto look = [&] {
		const lab::Ui::NameCardView *c = hand.card("name:ethanol");
		const float share = c == nullptr ? 0.0f : c->share;
		if (c != nullptr && c->open && !pic) {
			if (const std::optional<lab::a11y::Element> e = hand.element("card:structure:ethanol")) {
				pic = box_of(*e);
			}
		}
		Bonds b;
		if (c != nullptr && pic) {
			b = bonds_in(hand.ui->draw(), *pic, c->x, c->y);
		}
		if (share > 0.0f && pic) {
			CHECK_MESSAGE(b.lines > 0, "a frame of the card with no picture, at share " << share);
			if (counted) {
				CHECK(b.lines == lines); // (all of it, every frame: none comes or goes on its own)
			}
			lines = b.lines;
			counted = true;
		}
		shares.push_back(share);
		alphas.push_back(static_cast<float>(b.alpha) / 255.0f);
	};
	for (int k = 0; k < 60; ++k) { // (the rest and the fade in)
		hand.frame();
		look();
	}
	REQUIRE_MESSAGE(pic.has_value(), "the card's picture never named");
	CHECK(shares.back() == doctest::Approx(1.0f));
	hand.glide(300.0f, 900.0f, 0.3, look); // (away: the card fades out)
	for (int k = 0; k < 40; ++k) {
		hand.frame();
		look();
	}
	CHECK(shares.back() == doctest::Approx(0.0f));
	// the picture's alpha is its card's share, frame by frame (within a 255th), and moves by no more than a card does
	for (size_t k = 0; k < shares.size(); ++k) {
		if (pic && shares[k] > 0.0f && shares[k] < 1.0f) {
			CHECK_MESSAGE(std::fabs(alphas[k] - shares[k]) <= 1.0f / 255.0f + 1e-4f, "frame " << k << ": alpha " << alphas[k] << ", share " << shares[k]);
		}
	}
	const std::string sm1 = lab::cards::check_NC1(alphas, 1.0 / 60.0);
	CHECK_MESSAGE(sm1.empty(), sm1);
	int fading = 0;
	for (const float a : alphas) {
		fading += a > 0.0f && a < 1.0f ? 1 : 0;
	}
	CHECK(fading >= 14); // (some nine frames in, nine out)
}

TEST_CASE("structure cards: at a person's pace, a card with a picture opened by a name low on the screen, beside a vessel, stays whole in view, off its name and off the vessel (Stage 1423)") {
	Hand hand;
	// the bench's lowest vessel on the screen, its drawn rectangle as the tree has it before any card covers it
	std::optional<lab::a11y::Element> vessel;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (e.role == lab::a11y::Role::Item && e.name.rfind("item:", 0) == 0 && e.w > 0.0f && (!vessel || e.y + e.h > vessel->y + vessel->h)) {
			vessel = e;
		}
	}
	REQUIRE(vessel.has_value());
	float vx = 0.0f, vy = 0.0f;
	REQUIRE(hand.ui->locate(vessel->name, vx, vy)); // (where the screen draws it)
	const Box drawn = box_of(*vessel);
	REQUIRE(drawn.has(vx, vy));
	const lab::typeset::Box word = [&] {
		for (const lab::typeset::Laid &l : lab::typeset::lay_block(lab::typeset::markup("Some {name:calcium_carbonate|chalk} here.", lab::builtin_table()), 0.0f, 0.0f, 18.0f, 400.0f)) {
			if (l.run.hover == "name:calcium_carbonate") {
				return lab::typeset::box_of(l.run, l.at);
			}
		}
		return lab::typeset::Box{};
	}();
	REQUIRE(word.w > 0.0f);
	// the line beside the vessel, its name just right of it and just left of it, at its middle's height and at its foot
	for (const bool right : { true, false }) {
		for (const float ly : { drawn.y + drawn.h / 2.0f, std::min(drawn.y + drawn.h - 4.0f, 1060.0f) }) {
			CAPTURE(right);
			CAPTURE(ly);
			const float lx = right ? drawn.x + drawn.w + 12.0f - word.x : drawn.x - 12.0f - word.x - word.w;
			hand.show("calcium_carbonate", "chalk", lx, ly);
			const lab::Ui::NameCardView c = hand.rest_on("name:calcium_carbonate");
			float px = 0.0f, py = 0.0f;
			REQUIRE(hand.seen("card:structure:calcium_carbonate", px, py));
			CHECK(c.y >= 0.0f);
			CHECK(c.y + c.h <= 1080.0f); // (whole on the screen, its last line too)
			CHECK(c.x >= 0.0f);
			CHECK(c.x + c.w <= 1920.0f);
			const std::optional<lab::a11y::Element> name = hand.element("name:calcium_carbonate");
			REQUIRE(name.has_value());
			CHECK_FALSE(overlaps(box_of(c), box_of(*name))); // (never over the name it is the card of)
			CHECK_FALSE_MESSAGE(overlaps(box_of(c), drawn), "the card at " << c.x << ", " << c.y << " (" << c.w << " x " << c.h << ") over " << vessel->name << " at " << drawn.x << ", " << drawn.y << " (" << drawn.w << " x " << drawn.h << ")");
			hand.glide(960.0f, 200.0f, 0.5);
			hand.pause(0.5);
		}
	}
}

TEST_CASE("structure cards: at a person's pace, a card's \"made of\" line puts commas between the element names, none in a name's box (Stage 1423)") {
	lab::cards::Content content;
	REQUIRE(lab::cards::content_of("name:aluminium_sulfate_aq", lab::builtin_table(), content));
	REQUIRE_FALSE(content.under.empty());
	std::string line;
	for (const lab::typeset::Run &r : content.under.front().runs) {
		if (r.text == " ") { // (Stage 1699: the space after a comma, where the line may break; no word)
			continue;
		}
		line += (r.glued || line.empty() ? "" : " ") + r.text;
		if (!r.hover.empty()) {
			CHECK(r.text.find(',') == std::string::npos);
		}
	}
	CHECK(line == "made of aluminium, sulfur, oxygen");
	Hand hand;
	hand.show("aluminium_sulfate_aq", "this", 600.0f, 300.0f);
	const lab::Ui::NameCardView c = hand.rest_on("name:aluminium_sulfate_aq");
	int commas = 0;
	const lab::DrawList &d = hand.ui->draw();
	for (const lab::DrawCommand &k : d.commands) {
		commas += k.type == lab::DrawCommand::Text && box_of(c).has(k.x, k.y) && std::string(d.text.c_str() + k.first) == "," ? 1 : 0;
	}
	CHECK(commas == 2);
}
