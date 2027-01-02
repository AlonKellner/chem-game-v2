#pragma once
// Reaction signs on the screen (Stage 1367, GAME_SPEC §13.24 Reaction signs; Stage 1165 the lab's side, ItemView::reactions):
// what a sign's badge shows (the mark of its heat in its ring) and what its panel says (its equation as runs, what it
// takes and what it makes as names whose cards open, its heat), the fades it keeps to, and RS2, the check that a sign
// never comes or goes in one frame. Where the badges stand, what holds the panel and the press that pins it are Ui's
// (ui_signs.cpp; the panel is a card of Stage 1254's, lab/name_cards.hpp).
#include "lab/lab.hpp"
#include "lab/name_cards.hpp"
#include "lab/text_spans.hpp"

#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace chem {
class SpeciesTable;
}

namespace lab::signs {

inline constexpr double FADE_S = 2.0; // (§13.24) a sign's whole fade as it starts or stops running (SM1)
inline constexpr double HAND_FADE_S = 0.25; // a sign's whole fade as its vessel is taken up or set down, or leaves the view
inline constexpr double NAME_HOLD_S = 2.0; // (Stage 1867) a name shown stands at least so long before another of the same sign's takes its place
inline constexpr float BADGE_PX = 24.0f; // a badge across, the screen's pixels at every zoom (WCAG 2.5.8's least target)
inline constexpr float BADGE_GAP = 4.0f; // between two badges of a row
inline constexpr int SHOWN_MOST = 3; // badges in a vessel's row; the rest counted in a "+n" after them
inline constexpr float PANEL_W = 440.0f; // its panel across

// the ring's inks by its heat, and the mark in it (colour is never alone: a colour-blind player reads the mark)
enum class Heat : int32_t { Gives = 0, Takes = 1, Unknown = 2 };
inline constexpr uint32_t GIVES = 0xe39a52ffu, TAKES = 0x6f8fe8ffu, UNKNOWN = 0x8d96a0ffu, FILL = 0x23272dffu;
Heat heat_of(const ReactionSign &s); // by its heat per mole as written (negative: it gives heat); none: not known

// a sign as the screen keeps it from frame to frame: the kernel's reactions it is made of, in order ("a,b,c")
std::string key_of(const ReactionSign &s);

// (Stage 1867) the reaction a shown sign is named by: the sign's own, taken up at once where none was, else no sooner than
// NAME_HOLD_S after the last was. Two reactions turning alike never flicker
struct Named {
	std::string main;
	bool backward = false;
	double since = 0.0; // the screen's clock, s
	void follow(const ReactionSign &s, double now);
};

// a share moved from `share` toward 1 (`up`) or 0 by `dt` seconds, `fade_s` for the whole way
float toward(float share, bool up, double dt, double fade_s);

// RS2 (§18): a sign's shares frame by frame, `frame_s` apart: each within [0, 1] and none more than a frame's part of
// the quicker fade from the one before (frame_s / HAND_FADE_S, and a hundredth for rounding); "" where it holds, else
// what fails (starting "RS2")
std::string check_RS2(std::span<const float> shares, double frame_s);

// (Stage 1367, R-LESSON-2) what a sign says on a secret bench not yet solved, in its panel and the tree: no substance named,
// neither what it takes nor what it makes
inline constexpr std::string_view SECRET_WORDS = "a process runs here: to find out";

// what the tree says of a sign: its label the equation as written (`products_hidden`: what it takes, then "products to
// find out", what it makes never named; `secret`: SECRET_WORDS); its value "gives heat, 105 W now", "takes heat, 3.2 W
// now" or "not known"
std::string label_of(const ReactionSign &s, bool products_hidden, bool secret = false);
std::string value_of(const ReactionSign &s);
// its heat as the panel says it: "−17.8 kJ/mol, gives heat · 105 W now" (U+2212 for the minus), or "not known"
std::string heat_said(const ReactionSign &s);

// (Stage 1873, the user 2027-01-01) how fast it goes now: the mass of all it takes up, g a second; and a mass a second in the unit that
// gives it 1 to 999: "2.4 mg/s", "35 \u00b5g/s", "1.2 kg/s"
double used_g_s(const ReactionSign &s, const chem::SpeciesTable &table);
std::string rate_said(double g_s);

// an equation as §13.24 writes it ("CaCO3(s) + 2 HCl(aq) -> CO2(g) + CaCl2(aq) + H2O(l)"; an ion's charge as chem::written
// puts it, "Ca2+", "SO4 2-") as runs at the line's level: each formula's counts lowered and its charge raised
// (typeset::formula_runs, the formula as the table spells it), its phase after it, a coefficient glued to its formula,
// the arrow "->" (Stage 1173's drawn arrow once it is on main); `products_hidden`: its right side one "?" in the accent
std::vector<typeset::Run> equation_runs(std::string_view equation, bool products_hidden, uint32_t color, const chem::SpeciesTable &table);
// a term's formula as chem::written writes it, back in the table's spelling ("Ca2+": "Ca+2", "SO4 2-": "SO4-2", "H+":
// "H+1"): a table species' own where one is written so, else read from it (the digits before the sign its size)
std::string table_formula(std::string_view written, const chem::SpeciesTable &table);

// the species a sign takes up and those it makes, each over a fiftieth (ReactionSign::SHOWN_SHARE) of its largest change,
// the largest first (the names of its panel's "from" and "makes")
void species_of(const ReactionSign &s, std::vector<int32_t> &consumed, std::vector<int32_t> &formed);

// what its panel says, as a card's lines: where it is and whether it runs; (Stage 1867) its name (lab/reaction_names.hpp; its
// kind's alone where the bench hides what it makes) and the textbook's word, small; its equation; "from" and what it takes as
// names ("name:<species>", their cards open over it); "makes" and what it makes, or "?" where the bench hides them; its
// heat. No picture. `label` and `said` the tree's (label_of, value_of). `secret` (a secret bench not yet solved): where it
// is, SECRET_WORDS and its heat, no equation and no names
bool content_of(const ReactionSign &s, std::string_view where, bool running, bool products_hidden, const chem::SpeciesTable &table, cards::Content &out,
	bool secret = false);

} // namespace lab::signs
