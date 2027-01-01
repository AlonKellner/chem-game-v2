#pragma once

#include "lab/lab.hpp"
#include "lab/quantity.hpp"

#include <functional>
#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// What can be watched in the lab, and how (GAME_SPEC §13.3): a quantity of an
// item measured from the lab's view, a comparison of it with one or two
// values, and conditions built of them. Signals, the tutorial and goals read
// the lab through these.
namespace lab {

// The quantity now; none when the item is not in the view, or the quantity is
// not one of the item's. A species the item does not hold measures 0.
std::optional<double> measure(const LabView &view, const Quantity &q);
// The quantities an item offers a monitor, in the editor's order: its
// temperature, gas, solids and liquids, liquid (a balloon then its fill);
// then each species it holds (the masses); a burner its valve alone.
std::vector<Quantity> quantities_of(const ItemView &item);
// The guided choice of what a part senses (§13.3, Stage 26), each step a closed
// list of what the item has now: the kinds with something in them; a kind's
// quantities (a material: the species it holds, not its wall; the vessel:
// its temperature, total mass, liquid, solids, solids and liquids, gas;
// other: a balloon's fill, a burner's valve); a material's measures (g, mol,
// purity; count and size for a solid).
enum class QuantityKind { Material, Vessel, Other };
QuantityKind kind_of(const Quantity &q);
const char *kind_name(QuantityKind kind); // "material", "vessel", "other"
std::vector<QuantityKind> kinds_of(const ItemView &item);
std::vector<std::string> quantities_of_kind(const ItemView &item, QuantityKind kind);
std::vector<std::string> materials_of(const ItemView &item);
std::vector<std::string> measures_of(const ItemView &item, const std::string &species);
// "flask: temperature (C)", "flask: H2O(l) (g)"
std::string label(const LabView &view, const Quantity &q);
std::string unit(const Quantity &q);
// (Stage 1559, GAME_SPEC §13.24) whether a footprint (top-left col, row; w by h squares) stands over a square: its foot row
bool stands_on_square(int col, int row, int w, int h, int c, int r);
// (Stage 1837, GAME_SPEC §13.5 "A sorting goal") the middle of a thing's footprint is in a rectangle of squares: in one of two that touch, never both
bool middle_in(int col, int row, int w, int h, int c, int r, int cw, int ch);
// (Stage 288, GAME_SPEC §13.18) a liquid's colour as a quantity: "lightness" (L* of daylight through it) and
// "absorbance_at" (at the whole nanometre its measure names, "510"); its wavelength (-1: none, or past 380 to 780)
bool coloured(const Quantity &q);
// (Stage 1223) "colour", with a name for its measure ("blue"): 1 where daylight through its liquid is named so, 0 where not;
// the name itself, "" without a liquid
std::string colour_named(const ItemView &v);
// (Stage 1249) "labelled", with words for its measure ("acid|hydrochloric acid"): 1 where the player's own label (Stage
// 1170) is one of them, their case and spaces aside; 0 where not, or none
bool labelled_as(const std::string &label, const std::string &words);
int wavelength_of(const Quantity &q);
// a value as the quantity shows it: "9.874 g", "101.2 C", "447,472"
std::string shown(const Quantity &q, double value);
// the three nudge steps for the editor, largest first
void scales(const Quantity &q, double out[3]);
// what a goal's term can measure of what is handed in (§13.5): the temperature,
// the liquid, the gas, then every species of the table that is not a wall (Stage 148: the lab's, lab/tables.hpp)
std::vector<std::string> goal_quantities(const chem::SpeciesTable &table);
// a known quantity name (one of the five, or a species of the table) and measure
bool valid(const chem::SpeciesTable &table, const Quantity &q, std::string &why);
// (Stage 1783, GAME_SPEC §13.5 "A goal of the level") a quantity of no item: a substance's grams in every vessel out of
// the cabinet and the trash; and a goal of such terms, that names no item and no slot
bool of_level(const chem::SpeciesTable &table, const Quantity &q);
bool of_level(const chem::SpeciesTable &table, const Goal &g);

const char *op_name(Comparison::Op op); // "above", "below", "at least", ...
bool op_of(std::string_view name, Comparison::Op &op); // "above", "below", "at_least", "at_most", "reaches", "between", "outside"
bool two_values(Comparison::Op op);
// finite values, and a <= b for between and outside
bool valid(const Comparison &c, std::string &why);
// Whether `now` meets it. Reaches needs the reading before: it holds when the
// value lies between the two readings, ends included.
bool meets(const Comparison &c, double now, std::optional<double> before);

// A species in an item: its grams, and its share as `purity` measures it (a fraction). A retired formula unit (Stage
// 63: copper sulfate, sulfuric acid, sodium hydroxide, sodium sulfate, nickel sulfate, held as their ions) measures
// as many of it as the item's dissolved matter could make, element by element.
double grams(const ItemView &v, const std::string &species);
// (Stage 441) what its walls hold of a species, g (its dew, its crystals: none of it in grams')
double grams_on_walls(const ItemView &v, const std::string &species);
// (Stage 1682) what a water tap's sink or drain (`part`: "sink", "drain", or "" for the item itself) holds of a species, g
double grams_in(const ItemView &v, const std::string &part, const std::string &species);
// the moles of a species in what an item (or a layer of it) holds, a retired formula unit's as above
// (Stage 148: `table`, the one its item names, ItemView::table; none: the built-in one)
double mol_of(const std::vector<SubstanceView> &contents, const std::string &species, const chem::SpeciesTable *table = nullptr);
double purity(const ItemView &v, const std::string &species);
// (Stage 1802) its share of the solids there alone, 0 to 1, by mass: what wets them not counted, whatever else is solid counted; 0 with no solid
double solid_share(const ItemView &v, const std::string &species);
const SubstanceView *substance(const ItemView &v, const std::string &species);
const ItemView *item_of(const LabView &view, const std::string &id);

// What a condition reads: the lab's view, and what only the screen knows.
struct CondContext {
	const LabView &view;
	double speed = 1.0;
	bool broken = false; // the lab stopped on an invariant
	std::string selected; // the item selected, "" for none
	const void *host = nullptr; // what a reader's own keys read (Cond::extra)
};

// A signal part, a wire or a rig in the view (§13.3), as a condition names
// them: one that every key given matches. A part of a wire or a rig is named
// by its id or its kind ("monitor1", "monitor").
struct PartPattern {
	std::string id, kind, item, what, measure; // item, what, measure: a monitor's quantity
	std::optional<Comparison::Op> op;
	std::optional<double> value_at_least, value_at_most;
	std::optional<bool> watching, ringing, rang;
	std::optional<bool> signals; // its signal is on now (Stage 43)
};
struct WirePattern {
	std::string from, to;
};
struct RigPattern {
	std::string from, item, control;
	std::optional<double> on_at_least, on_at_most, off_at_least, off_at_most;
	std::optional<bool> on_leaves, off_leaves, change;
};

// A condition on the lab (GAME_SPEC §13.2): every key it gives holds. Written
// as JSON in tutorials and benches; read by `read_cond` (src/conditions_json.hpp).
struct Cond {
	std::string item;
	std::optional<std::string> place, on, under, drains_to, held_by, selected;
	std::optional<std::string> probe_on; // (Stage 85) a spectral viewer's probe rests on this item
	std::optional<std::string> probe_in_flame; // (Stage 1027) a spectral viewer's probe rests in this burner's flame
	std::optional<std::string> stands_in; // (Stage 79) the vessel it stands in
	// (Stage 54) the notebook: a quantity of the item (`what`) is logged, or has been recorded
	std::optional<std::string> logging, recorded;
	// (Stage 55) a number written in the notebook under that label (and, with `noted_value`, that number)
	std::optional<std::string> noted;
	std::optional<double> noted_value;
	std::optional<int> noted_count; // with `noted`: at least that many such numbers (Stage 56)
	std::optional<int> recorded_count; // with `recorded`: at least that many entries of it (Stage 55)
	std::optional<std::string> recorded_of; // with `recorded`: only the entries read of that item's sample (Stage 1027)
	std::optional<std::string> goal; // that goal is met (§13.5)
	std::optional<std::array<std::string, 2>> lead; // (Stage 140) a lead joins these two terminals (either way round)
	std::optional<bool> goals_met; // every game goal is met (and there is one)
	std::optional<int> slot; // the item is in that slot of the outbox
	std::optional<bool> submitted, stirred, burst, conserved, broken;
	std::optional<bool> divided; // (Stage 112) a porous divider stands in it
	std::optional<bool> spinning; // (Stage 468) a centrifuge: its rotor turns
	std::optional<bool> shaken, cloudy; // (Stage 560) a hand shakes it; one of its liquids is drops in another
	std::optional<bool> turning; // (Stage 522) its liquid turns: stirred, or not yet at rest since
	std::optional<bool> lit; // (Stage 124) a spirit burner: its flame lit (a match struck at it, or its zone burning)
	std::optional<bool> capped, pumping; // (Stage 101) its cap on (a bell jar's stopcock shut); a bell jar's pump running
	std::optional<bool> caught_up; // (Stage 111) a vessel's thermometer has caught up with it: within 0.05 K
	// (Stage 773) it holds no more liquid than its paper and its solids' pores keep, and a drop: a filter drained, or
	// crystals with their liquor poured off
	std::optional<bool> drained;
	std::optional<double> valve_at_least, valve_at_most, collar_at_least, collar_at_most, above_c, below_c, liquid_above_ml, liquid_below_ml, above_g, below_g, purity_above, speed_at_least;
	std::string species;
	// (Stage 441) above_g and below_g count what its walls hold too (dew, crystals): a vessel dry to its glass; else its
	// contents alone (what its walls hold cannot be poured out or boiled down)
	std::optional<bool> walls;
	std::optional<std::vector<std::string>> holds_only; // (Stage 63: with water listed, its own ions, H+ and OH-, are water's)
	// any quantity of the item, compared: {"quantity": {"what", "measure"}, "compare", "value" | "values"}
	std::optional<Quantity> quantity;
	Comparison comparison;
	// signals (§13.3)
	std::optional<PartPattern> part;
	std::optional<WirePattern> wire;
	std::optional<RigPattern> rig;
	std::vector<Cond> all, any, nots;
	// a reader's own keys, each a test of the context
	std::vector<std::function<bool(const CondContext &)>> extra;
};

// (Stage 1027) a viewer's probe stands on `burner` within the box of its flame, over its mouth: not on its body. The
// flame's place is the screen's (`src/ui_geometry.cpp`), in the burner's own frame
bool probe_in_flame(const ItemView &viewer, const ItemView &burner);

bool holds(const Cond &c, const CondContext &x);
// the measured value a condition waits on, for the player to watch: "3.214 g"; "" for none
std::string now_of(const Cond &c, const CondContext &x);

} // namespace lab
