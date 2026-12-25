#pragma once

#include "chem/species.hpp"

#include <string>
#include <string_view>
#include <vector>

// A substance's structure picture (Stage 1423, GAME_SPEC §13.26; docs/roadmap/COMPENDIUM.md row e, point 4 as the user
// accepted it): drawn at build from its SMILES with a 2D layout of the game's own, never placed by hand. Its SMILES is
// data/species.json's ("smiles") or PubChem's (data/structures.json, tools/structures_fetch.py); a substance with neither
// has no picture, and its card shows the formula alone. The layout (`layout`) is made by `chem_tool structures --write`
// into data/structure_pictures.json, which the game embeds and only draws; ST1 holds every picture to its species, and
// the ctest `structures_drift` holds the file to a fresh making.
//
// The layout, one rule for every molecule (no molecule of its own): rings regular polygons, a fused ring built on its
// shared edge outward and a spiro one on its shared atom; chains zigzag at 120 degrees; an atom's other bonds spread in
// the widest gap its placed bonds leave (a ring's substituent on its outer bisector); a linear atom (a triple bond, or
// two doubles) straight on; a crowded pair untangled by flipping the smaller side of a chain bond over it; each part
// turned to its widest axis, snapped to 30 degrees. Hydrogens on carbon are implied (skeletal); every other element,
// and a carbon alone, charged or linear, is labelled with its hydrogens. The parts of a salt or a hydrate (its SMILES'
// '.') are drawn apart, cations, anions, then the rest, like parts once with their count ("5 H2O").
namespace lab::structures {

// where an atom's hydrogens are written beside its symbol
enum class Side : int { Right = 0, Left = 1 };

struct Atom {
	std::string symbol; // "C", "Cl", "Cu"
	int charge = 0;
	int hydrogens = 0; // those it carries (written by its label where shown, "OH", "H2O"; a hydrogen's own: "H2"; implied on a hidden carbon)
	bool shown = true; // its label drawn (a carbon in a skeleton: false, its bonds meet at its place)
	Side h_side = Side::Right;
	int times = 1; // the count of its part ("5 H2O": each of its atoms 5)
	double x = 0.0, y = 0.0; // in bond lengths from the picture's top left, y down
};

struct Bond {
	int a = 0, b = 0;
	int order = 1; // 1, 2 or 3
	int side = 0; // a double bond's second line: 0 centred on the bond; +1 left of a->b, -1 right (into its ring)
};

// a part's count, written before it ("5" of "5 H2O"), its centre
struct Count {
	int n = 1;
	double x = 0.0, y = 0.0;
};

// (Screen's review, 2026-12-25) a counted polyatomic ion in brackets, as textbooks write it ("3 [SO4]2-"): its atoms
// first..last (their own charges not drawn), the brackets' box, its charge written outside the closing one
struct Bracket {
	int first = 0, last = 0;
	double x0 = 0.0, y0 = 0.0, x1 = 0.0, y1 = 0.0;
	int charge = 0;
};

struct Picture {
	std::vector<std::string> species; // every species it draws (a substance in each phase)
	std::string smiles;
	std::string source; // "species" (data/species.json) or "pubchem" (data/structures.json)
	double w = 0.0, h = 0.0; // its box, in bond lengths, with its labels
	std::vector<Atom> atoms;
	std::vector<Bond> bonds;
	std::vector<Count> counts;
	std::vector<Bracket> brackets;
};

// (Screen's review, 2026-12-25) the box a card draws a picture in, its bonds at most MAX_BOND_PX; one whose bonds would be
// under MIN_CARD_BOND_PX there is left to its page (a big dye's card shows its formula alone)
inline constexpr float CARD_BOX_W = 272.0f, CARD_BOX_H = 120.0f, MAX_BOND_PX = 28.0f, MIN_CARD_BOND_PX = 16.0f, BOX_MARGIN_PX = 4.0f;
// a bond's length in pixels where the picture is drawn in a box w x h: as large as fits inside its margin, at most MAX_BOND_PX
float bond_px(const Picture &picture, float w, float h);

// one SMILES laid out (its species and source left empty); false, with why, where it does not parse
bool layout(std::string_view smiles, Picture &out, std::string &why);

// every picture: data/species.json's smiles (species of one smiles drawn once), then data/structures.json's rows, each
// laid out and held to its species by ST1; false, with why, on a smiles that does not parse, a species the table does
// not have, or ST1 failing
bool make_pictures(std::string_view species_json, std::string_view structures_json, const chem::SpeciesTable &table,
		std::vector<Picture> &out, std::string &why);

// the pictures as data/structure_pictures.json holds them (every number to a thousandth of a bond; ASCII alone, as it is
// embedded in pieces), and back
std::string pictures_json(const std::vector<Picture> &pictures);
bool parse_pictures(std::string_view text, std::vector<Picture> &out, std::string &why);

// the build's own (data/structure_pictures.json, embedded), and a species' picture among them, or null
const std::vector<Picture> &builtin_pictures();
const Picture *picture_of(std::string_view species);

// ST1 (§18): a picture is its species' structure: its atoms (each its part's count times) with their hydrogens are the
// species' formula's atoms, their charges its charge, every bond joins two of its atoms, and no two atoms lie closer
// than MIN_APART bond lengths. "" where it holds, else what fails
inline constexpr double MIN_APART = 0.5;
std::string check_ST1(const Picture &picture, const chem::SpeciesTable &table);

} // namespace lab::structures
