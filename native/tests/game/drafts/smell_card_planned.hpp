#pragma once

// Stage 1495 (T-SMELL-7, R-SMELL-5; docs/roadmap/SMELL.md §8 and decisions 4, 11, 12, 15, 18, 19, 24, 31, 33;
// docs/TDD_1495_SMELL_CURSOR.md): cursor mode's planned API. A DRAFT, out of every build: lab_tests globs
// native/tests/game/*.cpp (not this folder). When the stage builds it, this becomes native/game/include/lab/smell_card.hpp
// (named in docs/ARCHITECTURE.md's map, as ctest doc_test_names asks), the free Ui calls at its foot become Ui members,
// and test_smell_cursor.cpp moves up beside the other lab tests.
#include "lab/smell.hpp"
#include "lab/smells.hpp"

#include <array>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace lab {
class Ui;
}

namespace lab::smell_card {

// ---- the disc (R-SMELL-5: a radius of 1/20 to 1/25 of the screen's diagonal, scaled by the zoom)
inline constexpr float DIAGONAL_SHARE = 1.0f / 22.5f; // the middle of the user's range: 97.9 px on 1920 x 1080 at 1x
float disc_radius(float zoom); // the screen's pixels: DIAGONAL_SHARE of 2202.9 px, times the view's zoom (the same bench)

// ---- the card (design values, TDD 1495 §3)
inline constexpr float CARD_W = 300.0f, GLYPH = 96.0f, FACE = 26.0f, PAD = 10.0f;
inline constexpr float GAP = 12.0f; // from the disc's edge to the card, and from the card to anything it shares the space with
inline constexpr float MARGIN = 4.0f; // from the room's edge (as the name cards keep)
inline constexpr float WORDS_PX = 18.0f, LEVEL_PX = 14.0f;
inline constexpr double SHOWN_LEAST = 0.02; // the strength shown under which there is no card (a design value)
inline constexpr double FADE_S = 0.15; // in and out, as a name card and the focus outline (FOCUS_FADE_S)
inline constexpr float SPEED = 1500.0f; // px/s: the most the card eases a frame to a new place (as a HUD label)
inline constexpr uint32_t PLATE = 0x2b2f36ffu, EDGE = 0x5a6270ffu; // a name card's fill and edge: opaque
inline constexpr uint32_t WORDS_INK = 0xe6e6e6ffu, LEVEL_INK = 0x9a9a9affu; // the screen's INK and DIM
inline constexpr double WORDS_CONTRAST = 7.0, LEVEL_CONTRAST = 4.5; // WCAG 2.2: 1.4.6 (AAA) for the words, 1.4.3 for the level

// ---- the level in words: VDI 3882 Part 1's odour intensity categories (to confirm at the source) over the strength shown
enum class Level { None, VeryWeak, Weak, Distinct, Strong, VeryStrong, ExtremelyStrong };
inline constexpr double HOLD = 0.02; // a level is kept until the strength is this far past its bound (no flicker)
Level level_of(double shown, Level was = Level::None);
std::string_view words_of(Level level); // "", "very weak", "weak", "distinct", "strong", "very strong", "extremely strong"
// the bounds between the categories on the strength shown (decision 12: 1 at the standard room level 0.33 and over)
inline constexpr std::array<double, 6> BOUNDS{ SHOWN_LEAST, 0.10, 0.25, 0.50, 0.75, 0.95 };

// pleasantness in words too (decision 31: nothing said by colour alone): under -0.2 "unpleasant", over 0.2 "pleasant"
inline constexpr double PLEASANT_WORDS = 0.2;
std::string_view pleasantness_words(double pleasantness);

// ---- what the card says (decisions 31, 33): the strongest smelled part's words, its first TOP
inline constexpr size_t TOP = 3;
struct Said {
	std::vector<std::string> top; // drawn beside the glyph, most said first; empty: "no words for it" (decision 33)
	std::string like; // "like diethyl ether" where its words or its look are borrowed (Smell::like); "" none
	std::string level; // words_of(level_of(shown))
	std::string pleasant; // pleasantness_words
	bool guessed = false; // its threshold estimated from its structure (Smell::guessed): said, "threshold guessed"
	std::string line() const; // the words as drawn: "sharp, sweet, fruity"; "no words for it"
	std::string spoken() const; // the reader's, the drawn lines in their order: "smell: sharp, sweet, fruity. strong, unpleasant"
};
Said said_of(const smell::Point &p, std::span<const smell::Part> parts, double shown, Level was = Level::None);

// ---- placement (Screen's condition: the smell card, Stage 1254's name cards and Stage 1427's icon rows never stack or
// cover what they name). Screen pixels.
struct Box {
	float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
	bool meets(const Box &o, float gap = 0.0f) const; // overlaps o grown by gap
	bool within(const Box &o) const;
};
enum class Side { East, West, NorthEast, NorthWest, SouthEast, SouthWest, Docked };
struct Placed {
	Box at;
	Side side = Side::East;
};
// The first side, in the order East, West, NorthEast, NorthWest, SouthEast, SouthWest (the one it had first: `was`), on
// which the card lies in the room, clear of the disc by GAP and of every taken box by GAP; none: Docked (the room's
// bottom right corner, or the bottom left where the cursor is there). `taken`: whatever near the cursor names something:
// the HUD label stacks and icon rows (Stages 1245, 1427), open name cards (1254), the hovered item's drawn box, the focus.
Placed place(float cx, float cy, float disc_r, float w, float h, std::span<const Box> taken, const Box &room, Side was = Side::East);
// SC1 (GAME_SPEC §18, T-SMELL-7): the card lies in the room and meets no taken box, nor the disc (Docked: no taken box)
// ("": held; else what it met)
std::string check_apart(const Placed &card, float cx, float cy, float disc_r, std::span<const Box> taken, const Box &room);

// ---- contrast, WCAG 2.2's (relative luminance of sRGB; alpha composited first)
double contrast(uint32_t a_rgba, uint32_t b_rgba);
uint32_t over(uint32_t top_rgba, uint32_t under_rgba); // straight alpha, the result opaque

// ---- the card as the screen shows it
enum class Mode { Off, Cursor, Overlay };
struct View {
	bool shown = false; // drawn this frame (share > 0)
	float share = 0.0f; // faded in, 0 to 1
	Box card, glyph, face, words; // on the screen
	float disc_x = 0.0f, disc_y = 0.0f, disc_r = 0.0f;
	Side side = Side::East;
	Said said;
	double strength = 0.0; // the strength shown, eased by the host's seconds (decisions 12, 19): the glyph's opacity
	double pleasantness = 0.0;
	double tint = 0.0; // the pulse's level times its strength now (procedural.py: PERIOD 3 s, UP 1 s, PEAK 0.4)
	double face_share = 0.0; // the face's opacity: with the pulse's top (decision 15); 1 throughout when still
	std::array<double, 2> shift{}; // the bands' drift (SPEEDS 0.11, 0.07 a second); held where still
	bool still = false, docked = false;
	std::string spoken; // the tree's element "smell:card": said.spoken()
};

// ---- the planned Ui calls (Ui members when built)
void use(Ui &ui, std::shared_ptr<const Smells> table); // the table the host read beside the game (null: nothing smells)
void mode(Ui &ui, Mode m);
void still(Ui &ui, bool on); // the still version: no drift, no pulse, the face steady
View view(const Ui &ui);

} // namespace lab::smell_card
