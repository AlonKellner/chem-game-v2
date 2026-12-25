// Stage 1495: cursor mode (T-SMELL-7, R-SMELL-5; docs/roadmap/SMELL.md §8 and §9, decisions 4, 11, 12, 15, 19, 24, 31, 33;
// docs/TDD_1495_SMELL_CURSOR.md). The smell in a disc under the cursor, on a card beside it: the bands' glyph under its
// pleasantness' tint with the face over it, its top words written beside the glyph, its level in words; the same words
// to the screen reader and by the keyboard; a still version; the card sharing the space near the cursor with the name
// cards (Stage 1254) and the HUD's icon rows (Stage 1427), stacked with none of them.
//
// A DRAFT, written before the code (the stage's plan): out of every build until the stage builds its API. lab_tests globs
// native/tests/game/*.cpp, so a file there is built and each TEST_CASE made a ctest entry at once; this one waits in
// drafts/ and moves up with smell_card_planned.hpp turned into lab/smell_card.hpp.
#include "lab/a11y.hpp"
#include "lab/smell.hpp"
#include "lab/smells.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>

#include "smell_card_planned.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

namespace sc = lab::smell_card;

std::shared_ptr<const lab::Smells> table() {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/smell/table.json");
	std::stringstream text;
	text << in.rdbuf();
	std::string why;
	auto out = lab::Smells::read(text.str(), why);
	REQUIRE_MESSAGE(out != nullptr, why);
	return out;
}

// an open beaker of acetone and one of water on the bench (Stage 813's), the whole room in view, two seconds settled
constexpr const char *BENCH = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "solvent", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [26, 22],
		"contents": {"acetone": {"g": 40}}},
	{"id": "water", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [40, 22],
		"contents": {"water": {"g": 100}}}]})";
constexpr const char *ODOURLESS = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "water", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [26, 22],
		"contents": {"water": {"g": 100}}}]})";

struct Hand {
	std::unique_ptr<lab::Ui> ui;
	float x = 200.0f, y = 400.0f;
	sc::View card;
	explicit Hand(const char *bench, std::shared_ptr<const lab::Smells> smells, sc::Mode m = sc::Mode::Cursor) {
		std::string why;
		ui = lab::Ui::open(bench, why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->whole_view();
		sc::use(*ui, std::move(smells));
		sc::mode(*ui, m);
		for (int k = 0; k < 120; ++k) {
			frame();
		}
	}
	// a frame at a person's pace: the pointer where the hand is, the screen's frame and its picture, the card as shown
	const lab::DrawList &frame() {
		ui->pointer(x, y, false);
		ui->frame(1.0 / 60.0);
		const lab::DrawList &out = ui->draw();
		card = sc::view(*ui);
		return out;
	}
};

bool drawn(const lab::DrawList &list, const std::string &words) {
	return list.text.find(words) != std::string::npos;
}

// the acetone row's first TOP words, as the card should say them
std::vector<std::string> acetone_top(const lab::Smells &smells) {
	const lab::Smell *row = smells.of_species("acetone_vapour");
	REQUIRE(row != nullptr);
	std::vector<std::string> out(row->words.begin(), row->words.begin() + static_cast<std::ptrdiff_t>(std::min(row->words.size(), sc::TOP)));
	return out;
}

} // namespace

TEST_CASE("smell cursor: at a person's pace, the pointer glides over an open beaker of acetone and away: the card fades in and out with no frame's jump, says acetone's words beside its glyph, and stacks with nothing (SM1, SC1) (Stage 1495)") {
	const auto smells = table();
	Hand h(BENCH, smells);
	float bx = 0, by = 0;
	REQUIRE(h.ui->locate("item:solvent", bx, by));
	const std::vector<std::string> top = acetone_top(*smells);
	// from bare bench left of it, over its mouth's plume (120 px above its located point), on past the water: 8 px a
	// frame (480 px/s, a hand's glide), a frame at a time
	h.y = by - 120.0f;
	sc::View last = h.card;
	bool seen = false, gone_after = false;
	const float most_share = static_cast<float>(1.0 / (sc::FADE_S * 60.0)) + 1e-4f; // a fade's step a frame
	const float most_move = sc::SPEED / 60.0f + 1e-3f;
	for (h.x = bx - 600.0f; h.x <= bx + 900.0f; h.x += 8.0f) {
		const lab::DrawList &list = h.frame();
		const sc::View &c = h.card;
		CHECK_MESSAGE(std::abs(c.share - last.share) <= most_share, "x " << h.x << ": share " << last.share << " -> " << c.share);
		if (c.shown && last.shown) {
			CHECK_MESSAGE(std::abs(c.card.x - last.card.x) <= most_move, "x " << h.x << ": the card jumped across");
			CHECK_MESSAGE(std::abs(c.card.y - last.card.y) <= most_move, "x " << h.x << ": the card jumped up or down");
			CHECK(std::abs(c.strength - last.strength) <= 0.02); // (813's SM-M2 most, eased)
		}
		if (c.shown && c.share >= 1.0f) {
			seen = true;
			CHECK(c.said.top == top); // its words, most said first
			CHECK(drawn(list, c.said.line())); // written, beside the glyph: to its right, on the same plate
			CHECK(c.words.x >= c.glyph.x + c.glyph.w);
			CHECK(c.words.within(c.card));
			CHECK(c.glyph.within(c.card));
			CHECK(!c.said.level.empty()); // its level in words
			// SC1: in the room, clear of the disc and of whatever it shares the space with
			const sc::Box room{ 0.0f, 64.0f, 1920.0f, 1016.0f };
			CHECK(sc::check_apart(sc::Placed{ c.card, c.side }, c.disc_x, c.disc_y, c.disc_r, {}, room).empty());
		}
		gone_after = gone_after || (seen && !c.shown);
		last = c;
	}
	CHECK(seen); // shown over the acetone
	CHECK(gone_after); // and gone once the pointer has left it
}

TEST_CASE("smell cursor: an odourless room shows nothing: no card, no disc, the screen's commands the same as with cursor mode off, anywhere over the room (decision 11, SM-N1) (Stage 1495)") {
	const auto smells = table();
	Hand on(ODOURLESS, smells, sc::Mode::Cursor), off(ODOURLESS, smells, sc::Mode::Off);
	for (float x = 100.0f; x < 1900.0f; x += 150.0f) {
		for (float y = 120.0f; y < 1000.0f; y += 150.0f) {
			on.x = off.x = x;
			on.y = off.y = y;
			const lab::DrawList &a = on.frame();
			const size_t commands = a.commands.size();
			const std::string text = a.text;
			const lab::DrawList &b = off.frame();
			CHECK(!on.card.shown);
			CHECK(on.card.share == 0.0f);
			CHECK(commands == b.commands.size());
			CHECK(text == b.text);
		}
	}
	// no table (a copy without data/smell/): nothing smells over the acetone either
	Hand none(BENCH, nullptr);
	float bx = 0, by = 0;
	REQUIRE(none.ui->locate("item:solvent", bx, by));
	none.x = bx;
	none.y = by - 120.0f;
	for (int k = 0; k < 30; ++k) {
		none.frame();
		CHECK(!none.card.shown);
	}
}

TEST_CASE("smell cursor: the words are read over the darkest and the lightest backgrounds: their contrast with the plate at least 7, the level's at least 4.5; a plate let through is caught (WCAG 2.2) (Stage 1495)") {
	for (const uint32_t under : { 0x000000ffu, 0xffffffffu, 0x7f7f7fffu }) {
		const uint32_t plate = sc::over(sc::PLATE, under);
		CHECK(sc::contrast(sc::over(sc::WORDS_INK, plate), plate) >= sc::WORDS_CONTRAST);
		CHECK(sc::contrast(sc::over(sc::LEVEL_INK, plate), plate) >= sc::LEVEL_CONTRAST);
	}
	// the self-test: a plate a quarter opaque over white lets the background through, and the words fail
	const uint32_t thin = sc::over(0x2b2f3640u, 0xffffffffu);
	CHECK(sc::contrast(sc::over(sc::WORDS_INK, thin), thin) < sc::WORDS_CONTRAST);
	// what the screen draws is what is measured: the card's plate and inks as painted
	const auto smells = table();
	Hand h(BENCH, smells);
	float bx = 0, by = 0;
	REQUIRE(h.ui->locate("item:solvent", bx, by));
	h.x = bx;
	h.y = by - 120.0f;
	const lab::DrawList *list = nullptr;
	for (int k = 0; k < 30; ++k) {
		list = &h.frame();
	}
	REQUIRE(h.card.shown);
	bool plate_drawn = false, words_drawn = false;
	for (const lab::DrawCommand &c : list->commands) {
		plate_drawn = plate_drawn || (c.type == lab::DrawCommand::Rect && c.color == sc::PLATE && std::abs(c.x - h.card.card.x) < 0.5f && std::abs(c.y - h.card.card.y) < 0.5f);
		if (c.type == lab::DrawCommand::Text && std::string(list->text.c_str() + c.first) == h.card.said.line()) {
			words_drawn = true;
			CHECK(c.color == sc::WORDS_INK);
			CHECK(c.h >= sc::WORDS_PX);
		}
	}
	CHECK(plate_drawn);
	CHECK(words_drawn);
}

TEST_CASE("smell cursor: the screen reader's words are the drawn words: the tree's smell:card says the card's lines in their order, and only while it is shown (decision 31) (Stage 1495)") {
	const auto smells = table();
	Hand h(BENCH, smells);
	float bx = 0, by = 0;
	REQUIRE(h.ui->locate("item:solvent", bx, by));
	h.x = bx;
	h.y = by - 120.0f;
	const lab::DrawList *list = nullptr;
	for (int k = 0; k < 30; ++k) {
		list = &h.frame();
	}
	REQUIRE(h.card.shown);
	const auto tree = h.ui->elements();
	const auto it = std::find_if(tree.begin(), tree.end(), [](const lab::a11y::Element &e) { return e.name == "smell:card"; });
	REQUIRE(it != tree.end());
	CHECK(it->label == h.card.said.line());
	CHECK(it->value.find(h.card.said.level) != std::string::npos);
	CHECK(h.card.spoken == h.card.said.spoken());
	CHECK(lab::a11y::spoken(*it).find(h.card.said.line()) != std::string::npos);
	for (const std::string &w : h.card.said.top) {
		CHECK(drawn(*list, w)); // every word said is drawn
	}
	// a smell borrowed says so, in the words and to the reader (decision 31: "like X")
	sc::Said borrowed;
	borrowed.top = { "ethereal", "sweet", "pungent" };
	borrowed.like = "like diethyl ether";
	borrowed.level = "weak";
	CHECK(borrowed.spoken().find("like diethyl ether") != std::string::npos);
	// gone with the card
	h.x = bx - 700.0f;
	for (int k = 0; k < 60; ++k) {
		h.frame();
	}
	CHECK(!h.card.shown);
	const auto after = h.ui->elements();
	CHECK(std::none_of(after.begin(), after.end(), [](const lab::a11y::Element &e) { return e.name == "smell:card"; }));
}

TEST_CASE("smell cursor: by the keyboard, Tab's focus on a vessel puts the disc over its mouth and docks the card, saying what the pointer's would there (decision 31) (Stage 1495)") {
	const auto smells = table();
	Hand h(BENCH, smells);
	float bx = 0, by = 0;
	REQUIRE(h.ui->locate("item:solvent", bx, by));
	h.ui->focus("item:solvent");
	for (int k = 0; k < 30; ++k) {
		h.ui->frame(1.0 / 60.0);
		(void)h.ui->draw();
	}
	const sc::View keys = sc::view(*h.ui);
	REQUIRE(keys.shown);
	CHECK(keys.docked);
	CHECK(std::abs(keys.disc_x - bx) <= 1.0f);
	CHECK(keys.disc_y < by); // over its mouth
	CHECK(keys.said.top == acetone_top(*smells));
	CHECK(h.ui->take_spoken().find(keys.said.line()) != std::string::npos); // said as the focus comes to it
}

TEST_CASE("smell cursor: the still version holds the bands and the tint, shows the face throughout, and says the same words; moving, the motion goes by the host's seconds whatever the lab's speed (decisions 19, 31) (Stage 1495)") {
	const auto smells = table();
	Hand h(BENCH, smells);
	float bx = 0, by = 0;
	REQUIRE(h.ui->locate("item:solvent", bx, by));
	h.x = bx;
	h.y = by - 120.0f;
	for (int k = 0; k < 30; ++k) {
		h.frame();
	}
	REQUIRE(h.card.shown);
	const sc::View moving = h.card;
	h.frame();
	CHECK(h.card.shift != moving.shift); // the bands drift
	sc::still(*h.ui, true);
	h.frame();
	const sc::View held = h.card;
	double tint_most = 0.0, tint_least = 1.0;
	for (int k = 0; k < 4 * 60; ++k) { // past a pulse's period (3 s) and more
		h.frame();
		CHECK(h.card.shift == held.shift);
		CHECK(h.card.face_share == doctest::Approx(1.0));
		tint_most = std::max(tint_most, h.card.tint);
		tint_least = std::min(tint_least, h.card.tint);
	}
	CHECK(tint_most - tint_least < 1e-9); // no pulse
	CHECK(h.card.said.line() == moving.said.line());
	CHECK(h.card.still);
	// moving again: a lab run fast drifts the bands no faster (the host's seconds, not the lab's)
	sc::still(*h.ui, false);
	h.frame();
	const auto a = h.card.shift;
	h.frame();
	const auto b = h.card.shift;
	REQUIRE(h.ui->press("speed:60")); // (the clock sixty times as fast, as its button makes it)
	h.frame();
	const auto c = h.card.shift;
	h.frame();
	const auto d = h.card.shift;
	CHECK(b[0] - a[0] == doctest::Approx(d[0] - c[0]).epsilon(1e-6));
}

TEST_CASE("smell cursor: the level in words, VDI 3882's categories over the strength shown, held within its band (no flicker) and its words for every level; pleasantness said in words (Stage 1495)") {
	CHECK(sc::level_of(0.0) == sc::Level::None);
	CHECK(sc::words_of(sc::Level::None).empty());
	CHECK(sc::level_of(1.0) == sc::Level::ExtremelyStrong);
	sc::Level was = sc::Level::None;
	int changes = 0;
	for (int k = 0; k <= 1000; ++k) { // up and down across a bound, small wobbles: one change each way
		const double s = 0.25 + 0.005 * std::sin(0.3 * k) + (k < 500 ? -0.03 : 0.03);
		const sc::Level now = sc::level_of(s, was);
		changes += now != was && k > 0 ? 1 : 0;
		was = now;
	}
	CHECK(changes <= 2);
	for (int l = 1; l <= 6; ++l) {
		CHECK(!sc::words_of(static_cast<sc::Level>(l)).empty());
	}
	CHECK(sc::pleasantness_words(-0.8) == "unpleasant");
	CHECK(sc::pleasantness_words(0.8) == "pleasant");
	CHECK(sc::pleasantness_words(0.05).empty());
}

TEST_CASE("smell cursor: placed beside the cursor clear of the HUD's label stacks and icon rows, an open name card and the vessel it names; flipped near an edge; docked where no side is free; SC1 fires on a card laid over one (Stage 1495)") {
	const sc::Box room{ 0.0f, 64.0f, 1920.0f, 1016.0f };
	const float r = sc::disc_radius(1.0f), w = sc::CARD_W, h = 120.0f;
	CHECK(r == doctest::Approx(2202.907f / 22.5f).epsilon(1e-3));
	CHECK(sc::disc_radius(2.0f) == doctest::Approx(2.0f * r));
	// nothing near: east of the disc
	const sc::Placed free = sc::place(800.0f, 500.0f, r, w, h, {}, room);
	CHECK(free.side == sc::Side::East);
	CHECK(sc::check_apart(free, 800.0f, 500.0f, r, {}, room).empty());
	// a HUD stack (a vessel's labels and its icon row, Stages 1245 and 1427) east of the cursor: another side
	const std::vector<sc::Box> stack{ sc::Box{ 920.0f, 380.0f, 220.0f, 260.0f } };
	const sc::Placed beside = sc::place(800.0f, 500.0f, r, w, h, stack, room);
	CHECK(beside.side != sc::Side::East);
	CHECK(sc::check_apart(beside, 800.0f, 500.0f, r, stack, room).empty());
	// at the right edge: flipped west
	const sc::Placed edge = sc::place(1850.0f, 500.0f, r, w, h, {}, room);
	CHECK(edge.side == sc::Side::West);
	CHECK(edge.at.within(room));
	// kept on its side while it is free (no flipping back and forth as the cursor moves)
	CHECK(sc::place(1500.0f, 500.0f, r, w, h, {}, room, sc::Side::West).side == sc::Side::West);
	// boxed in on every side: docked, and still over none of them
	const std::vector<sc::Box> boxed{ sc::Box{ 0.0f, 64.0f, 1920.0f, 300.0f }, sc::Box{ 0.0f, 650.0f, 1500.0f, 430.0f },
		sc::Box{ 0.0f, 364.0f, 500.0f, 286.0f }, sc::Box{ 1100.0f, 364.0f, 820.0f, 286.0f } };
	const sc::Placed docked = sc::place(800.0f, 500.0f, r, w, h, boxed, room);
	CHECK(docked.side == sc::Side::Docked);
	CHECK(sc::check_apart(docked, 800.0f, 500.0f, r, boxed, room).empty());
	// the self-test: a card laid over the stack, over the disc, or out of the room is caught
	CHECK(!sc::check_apart(sc::Placed{ sc::Box{ 930.0f, 400.0f, w, h }, sc::Side::East }, 800.0f, 500.0f, r, stack, room).empty());
	CHECK(!sc::check_apart(sc::Placed{ sc::Box{ 780.0f, 480.0f, w, h }, sc::Side::East }, 800.0f, 500.0f, r, {}, room).empty());
	CHECK(!sc::check_apart(sc::Placed{ sc::Box{ 1800.0f, 480.0f, w, h }, sc::Side::West }, 1600.0f, 500.0f, r, {}, room).empty());
}
