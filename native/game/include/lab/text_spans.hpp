#pragma once
// A line of text in runs (Stage 1240, GAME_SPEC §13.25 Text in runs; the compendium's design, docs/roadmap/COMPENDIUM.md
// row a): each run its text, face, colour, script level and an optional hover name; laid out by the font's own advances
// (lab/text_metrics.hpp), each run one Text command at its measured x; wrapped by measured width, never between a word
// and the runs glued to it (a name and its formula). The markup `{name:species}` makes a name's runs.
#include "lab/text_metrics.hpp"

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace chem {
class SpeciesTable;
}

namespace lab::typeset {

// (Stage 1173, §13.29) a mark drawn as lines in place of text, a fixed width in ems of its run's size: the reaction arrow,
// which the bundled face has not (a Line, its shaft, and a Polygon, its head)
enum class Mark : int32_t { None = 0, Arrow = 1 };
inline constexpr float ARROW_EM = 1.25f; // its width
inline constexpr float ARROW_AXIS_EM = 0.32f; // its shaft over the baseline: the middle of the face's "+"
inline constexpr float ARROW_HEAD_EM = 0.32f; // its head's length; half as high on each side of the shaft
inline constexpr float ARROW_PAD_EM = 0.12f; // room at each end

// (Stage 1846, §13.24) a part of a run's text that may take other colours (lab/atom_tints.hpp): in each of two colourings
// one, or one an upright strip; none: the run's own
struct Tint {
	size_t at = 0, size = 0; // bytes of the run's text
	std::vector<uint32_t> first, second;
	bool operator==(const Tint &) const = default;
};

struct Run {
	std::string text;
	Face face = Face::Regular;
	uint32_t color = 0xffffffffu; // 0xRRGGBBAA
	// 0 at the line's size; each level SUB_SCALE of the one before, its baseline lowered SUB_DROP of that one's size, or
	// (`raised`, a superscript) the last level lifted SUPER_RISE of it instead
	int level = 0;
	bool raised = false;
	std::string hover; // "" none; else the name Ui::locate and Ui::name_at know its box by (a name's "name:<species>")
	bool glued = false; // on the line of the run before it, always (a word's subscript, a name's formula)
	float gap_em = 0.0f; // room before it, in ems of the line's size
	Mark mark = Mark::None; // (Stage 1173) a mark in place of its text (its text then "")
	std::vector<Tint> tints{}; // (Stage 1846) none, or the whole text's in its order; the layout never reads them
	bool operator==(const Run &) const = default;
};

// a run's size and its baseline's drop below the line's (negative: lifted), at a line of `size` pixels
float size_of(const Run &r, float size);
float drop_of(const Run &r, float size);
// TX1: a run's width, its text's advances at its size (its gap apart); a mark's, its fixed ems at its size
double width_of(const Run &r, float size);
// a line's width: each run's gap and width
double width_of(std::span<const Run> line, float size);

// a run laid out: its index in the line, x of its start and y of its baseline, its size and width
struct Placed {
	size_t run = 0;
	float x = 0.0f, y = 0.0f, size = 0.0f, w = 0.0f;
};
// a line of runs from (x, y), y its baseline: each run where it is drawn, one after another
std::vector<Placed> lay(std::span<const Run> line, float x, float y, float size);
// TX1 (§18): a line laid from x is its advances: each run's size its level's, its width its text's advances at that
// size (a mark's, its fixed ems: Stage 1173), its x where the one before ends and its gap; "" when it holds, else what fails (starting "TX1")
std::string check_TX1(std::span<const Run> line, std::span<const Placed> laid, float x, float size);
// the box a laid run covers on the screen: its face's ascender over its baseline to its descender under
struct Box {
	float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
};
Box box_of(const Run &r, const Placed &p);
// (Stage 1173) an arrow mark laid at `p`: its shaft from (x0, y) to (x1, y), its head the triangle (x1, y), (hx, y - hh),
// (hx, y + hh), its lines `stroke` wide
struct ArrowShape {
	float x0 = 0.0f, x1 = 0.0f, y = 0.0f, hx = 0.0f, hh = 0.0f, stroke = 1.0f;
};
ArrowShape arrow_of(const Placed &p);

// runs wrapped into lines no wider than `width` at `size` (a word wider alone has a line of its own): a run is broken only
// at its spaces, a run with a hover name never (nor a mark), a glued run never from the one before; the spaces at a break dropped
std::vector<std::vector<Run>> wrap(std::span<const Run> runs, float size, float width);

// a block of runs: wrapped to `width` (wrap) and each line laid from x, its first baseline y, the next LINE_EM of the size
// under it; each run as drawn, with where
inline constexpr float LINE_EM = 1.5f;
struct Laid {
	Run run;
	Placed at;
};
std::vector<Laid> lay_block(std::span<const Run> runs, float x, float y, float size, float width);

// the colours a name's runs take
struct Inks {
	uint32_t text = 0xffffffffu; // the line's own words
	uint32_t name = 0x38bcd8ffu; // a name: the accent, bold
	uint32_t formula = 0x9aa2abffu; // its formula after it: grey, a subscript
};
// the gap between a name and its formula, ems of the line's size
inline constexpr float FORMULA_GAP_EM = 0.15f;
// a formula as runs at `level`: its letters there, each count (a digit after an element or a bracket) a level under
// it, an ion's charge (as data/species.json writes it: "Cu+2", "SO4-2") raised as "²⁺", a hydrate's '.' a middle dot
std::vector<Run> formula_runs(std::string_view formula, uint32_t color, int level);
// text with names marked as `{name:<species>}` or `{name:<species>|<shown words>}` as runs: the line's words in
// `inks.text`; each name bold in `inks.name` (its words the shown ones, else the species' id with spaces), hovered as
// "name:<species>", then glued to it its formula (the species table's) at level 1 in `inks.formula`. A species the table
// does not have is its words alone; a brace not a name's is text. (Stage 1254) `{element:<symbol>}` or
// `{element:<symbol>|<words>}`: the element's name (data/elements.json) or the words, bold in `inks.name`, hovered as
// "element:<symbol>", no formula after it.
std::vector<Run> markup(std::string_view text, const chem::SpeciesTable &table, const Inks &inks = {});

} // namespace lab::typeset
