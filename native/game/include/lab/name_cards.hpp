#pragma once
// Names and their cards (Stage 1254, GAME_SPEC §13.26 Names and their cards; the compendium's design,
// docs/roadmap/COMPENDIUM.md row b): what a substance's hover card and an element's say, the elements' facts
// (data/elements.json, embedded: symbol, name, atomic number, standard atomic weight), the rest and the fade a card keeps
// to, and NC1, the check that a card never comes or goes in one frame. The screen's side (where a card opens, what holds
// it, the press that pins it) is Ui's (ui_name_cards.cpp).
#include "lab/text_spans.hpp"

#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace chem {
class SpeciesTable;
}

namespace lab {

// an element as data/elements.json gives it: its symbol, IUPAC's name, its atomic number and its standard atomic weight
// (as written, g/mol)
struct ElementFacts {
	std::string symbol, name, mass;
	int z = 0;
};
const std::vector<ElementFacts> &element_facts();
const ElementFacts *element_of(std::string_view symbol); // null for a symbol the file has not
// the elements a formula is made of, each once, in the order it first comes ("Cu2CO3(OH)2": Cu, C, O, H); an ion's
// charge and a hydrate's dot are no element
std::vector<std::string> elements_in(std::string_view formula);

namespace cards {

inline constexpr double REST_S = 0.3; // (§13.26) the pointer's rest on a name before its card opens
inline constexpr double FADE_S = 0.15; // a card's whole fade, in or out: the focus outline's (Ui's FOCUS_FADE_S)
inline constexpr float NAME_PAD_Y = 3.0f; // a name's box for the pointer: its run's, this much more above and under
inline constexpr float FOLLOW_PX = 2.0f; // a card follows its word: moved further from where it opened, the card shuts
// whether a word now at (x, y) is still where its card opened, at (ax, ay): within FOLLOW_PX each way
inline bool follows(float ax, float ay, float x, float y) {
	return x - ax <= FOLLOW_PX && ax - x <= FOLLOW_PX && y - ay <= FOLLOW_PX && ay - y <= FOLLOW_PX;
}
// a card's share shown at `now`, turned at `since` from the share `from` toward 1 (open) or 0: FADE_S for the whole way,
// so a turn halfway goes back in half of it (SM1: from where it is)
float share(float from, bool open, double since, double now);
// NC1 (§18): a card's shares frame by frame, `frame_s` apart: each within [0, 1] and none more than a frame's part of the
// fade from the one before (frame_s / FADE_S, and a hundredth for rounding); "" where it holds, else what fails
std::string check_NC1(std::span<const float> shares, double frame_s);

// the inks of a card: its names the accent (lab::typeset::Inks' name ink), its text and the dimmer lines'
inline constexpr uint32_t INK = 0xe6e6e6ffu, DIM = 0x9a9a9affu, ACCENT = 0x38bcd8ffu, FORMULA = 0x9aa2abffu;
// (Stage 1691) a name not yet met, as the predictor's calculator draws it: grey and plain, in place of the accent's bold
inline constexpr uint32_t UNMET = 0xa8aeb5ffu;

// a card's line: its runs at its size
struct Line {
	std::vector<typeset::Run> runs;
	float size = 15.0f;
};
// what a card says: lines over its picture and lines under it. A substance's: its everyday name (where one is in use)
// and its scientific name over its picture, the formula large (row e's structure later, docs/roadmap/COMPENDIUM.md);
// under it "made of" and each element of its formula by name, each a name of its own ("element:<symbol>"). An
// element's: its name over its tile (atomic number, symbol, weight), its facts under it. No property table: that is
// the compendium's page (the user, q1179).
struct Content {
	std::vector<Line> over, under;
	std::vector<typeset::Run> formula; // a substance's picture: its formula, at level 0
	const ElementFacts *element = nullptr; // an element's tile
	std::string label; // the name in words, as the tree says it
	std::string scientific; // (Stage 1423) its scientific name: "acetic acid" (an element's: its name)
	std::string said; // its facts in words, as the tree tells them ("chalk; calcium carbonate; CaCO3; made of calcium, carbon and oxygen")
	bool head = false; // (Stage 1699) a compound's: the card's head (names, formula, picture) is the page's, laid and drawn by the page's own code (Ui), over `under`
	std::string page; // (Stage 1295, §13.28) the compendium's page it leads to: "<species>" or "element:<symbol>"
};
// NAME "name:<species>" (a species the table has, with a row in data/names.json, else its id's words) or
// "element:<symbol>"; false for any other, or a species or symbol not had
bool content_of(std::string_view name, const chem::SpeciesTable &table, Content &out);

} // namespace cards

} // namespace lab
