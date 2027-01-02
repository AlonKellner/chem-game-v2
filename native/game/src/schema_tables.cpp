// The formats' descriptions (Stage 143, GAME_SPEC §13.8): every key a loader reads, once. A key added to a loader is
// added here, or every document that gives it is refused; a key declared here that no loader reads fails ctest
// `schema_keys_read`. Ranges only where the code holds the same constant; a value the data names (a glassware, a
// lamp's gas, a wall) is checked by its loader against the data, not listed here.
#include "schema_check.hpp"
#include "state_tables.hpp"
#include "lab/label_types.hpp"

#include <initializer_list>

namespace lab::schema {

namespace {

// A key, written in a line: K("volume_ml", NUMBER).req().u("mL").d("...")
struct K : Key {
	K(const char *n, uint16_t t) {
		name = n;
		types = t;
	}
	K &req() {
		required = true;
		return *this;
	}
	K &in(double l, double h) {
		lo = l;
		hi = h;
		return *this;
	}
	K &u(const char *s) {
		unit = s;
		return *this;
	}
	K &d(const char *s) {
		doc = s;
		return *this;
	}
	K &words(std::initializer_list<const char *> w) {
		for (const char *s : w) {
			one_of.emplace_back(s);
		}
		return *this;
	}
	K &words(const std::vector<std::string> &w) { // (Stage 1245) a list made from a table
		one_of = w;
		return *this;
	}
	K &of_(const Object &o) {
		of = &o;
		return *this;
	}
	K &el(uint16_t t) {
		items = t;
		return *this;
	}
	K &len(int n) {
		length = n;
		return *this;
	}
};

const char *const NOTE = "a note for the file's reader, read by nothing";
#define COMPARES "above", "below", "at_least", "at_most", "reaches", "between", "outside"

const Object &command();
const Object &screen_work();
const Object &bench();
const Object &tutorial();
const Object &model_named(); // (Stage 1225)

// ---- the bench (chem-bench/2, /1; Lab::open, lab.cpp) --------------------------------------------------------------

// (Stage 522, GAME_SPEC §9 Sizes)
const Object &grain_size() {
	static const Object o{ .name = "a size",
		.keys = {
			K("um", NUMBER).req().u("um").d("its grains' diameter"),
			K("share", NUMBER).req().d("its share of the solid, by weight (the shares as they come to one)"),
		} };
	return o;
}

const Object &amount() {
	static const Object o{ .name = "an amount",
		.keys = {
			K("mol", NUMBER | ARRAY).u("mol").el(NUMBER).len(2).d("moles, or (Stage 54: an unknown) a range [low, high] drawn once by the seed"),
			K("g", NUMBER | ARRAY).u("g").el(NUMBER).len(2).d("grams (by the species' molar mass), or a range [low, high] drawn once by the seed"),
			K("particles", INTEGER).d("how many particles (grains, crystals) a solid is in"),
			K("sizes", ARRAY).el(OBJECT).of_(grain_size()).d("a solid of several grain sizes, one to eight, in place of particles"),
		} };
	return o;
}

// (Stage 780) a vessel's own gas in place of the room's air
const Object &fill_shares() {
	static const Object o{ .name = "a fill", .free = NUMBER, .doc = "a gas's species by their mole fractions (any scale)" };
	return o;
}

const Object &contents() {
	static const Object o{ .name = "contents", .free = OBJECT, .free_of = &amount(), .doc = "what a vessel holds: a species' id, and how much of it" };
	return o;
}

const Object &coolant() {
	static const Object o{ .name = "a coolant",
		.keys = {
			K("celsius", NUMBER).req().u("C").d("the coolant's temperature (a reservoir)"),
			K("conductance", NUMBER).req().u("W/K").d("the vessel's edge to it"),
		} };
	return o;
}

const Object &sides() {
	static const Object o{ .name = "a vessel's sides",
		.keys = {
			K("share", NUMBER).d("the left side's share of the cross-section"),
			K("left", ARRAY).req().el(OBJECT).of_(contents()).d("what each layer of the left side holds, from the top down"),
			K("right", ARRAY).req().el(OBJECT).of_(contents()).d("what each layer of the right side holds, from the top down"),
			K("divider", BOOL).d("(Stage 112) a porous divider between them"),
			K("membrane", STRING).d("(Stage 785) a membrane between them, by its name (data/walls.json's membranes): held apart, water crossing by its potential"),
			K("held", BOOL).d("held apart (not one again once alike)"),
		} };
	return o;
}

// (Stage 269, GAME_SPEC §13.19) knobs set: each by its id (data/knobs.json), on or off
const Object &knob_settings() {
	static const Object o{ .name = "knobs", .free = BOOL, .doc = "a knob's id (data/knobs.json): false, off (its ideal limit); true, on" };
	return o;
}

// (Stage 386, GAME_SPEC §7 "Instant and inert reactions") each reaction's law where it is set, by its id
const Object &law_settings() {
	static const Object o{ .name = "laws", .free = STRING, .doc = "a reaction's id (the lab's tables): \"rated\" (at its rate, K1 or not), \"instant\" (a fast equilibrium) or \"inert\" (never run)" };
	return o;
}

// (Stage 360, GAME_SPEC §13.19) an area of a bench: a rectangle of its squares, its knobs over the bench's
const Object &area() {
	static const Object o{ .name = "an area",
		.keys = {
			K("at", ARRAY).req().el(INTEGER).len(2).d("its top-left square [column, row]"),
			K("size", ARRAY).req().el(INTEGER).len(2).d("its squares [columns, rows], at least one each way"),
			K("knobs", OBJECT).of_(knob_settings()).d("its knobs, over the bench's for what stands in it (an item's own over them)"),
		} };
	return o;
}

// (Stage 300, GAME_SPEC §13.20) how a pair's ideal lab is made: a preset's knobs off, and knobs of its own
const Object &shadow_made() {
	static const Object o{ .name = "shadow",
		.keys = {
			K("preset", STRING).d("(Stage 300, §13.20) the preset whose knobs are off in the ideal lab (data/knobs.json's presets' id)"),
			K("knobs", OBJECT).of_(knob_settings()).d("its knobs, after the preset's"),
			K("show", STRING).words({ "real", "ideal", "both" }).d("(Stage 302, §13.20) what the screen shows as the lab opens: the real lab (none), the ideal lab, or both side by side"),
		} };
	return o;
}

// (Stage 1245) a declared label: its types are the table's that an item may name (lab/label_types.hpp)
std::vector<std::string> declared_labels() {
	std::vector<std::string> out;
	for (const labels::Type &t : labels::TYPES) {
		if (t.declared) {
			out.emplace_back(t.name);
		}
	}
	return out;
}

const Object &vessel_label() {
	static const Object o{ .name = "a vessel's label",
		.keys = {
			K("type", STRING).req().words(declared_labels()).d("its type"),
			K("text", STRING).req().d("its text, 1 to 40 characters"),
			K("right", BOOL).d("a mystery's: whether its guess is right"),
		} };
	return o;
}

// What a vessel, a balloon and a stopper share: a wall, a loss, contents
std::vector<Key> matter(std::initializer_list<Key> own) {
	std::vector<Key> keys = {
		K("label", STRING).d("(Stage 50) what it is called on its glass"),
		K("labels", ARRAY).el(OBJECT).of_(vessel_label()).d("(Stage 1245) a vessel's typed labels, in order, each shown in the HUD"),
		K("clamped", BOOL).d("(Stage 1199) clamped to the bench: never lifted or moved; poured from, poured into, heated and stirred where it stands"),
		K("wall", STRING).req().d("its wall's species (one with a wall in data/species.json)"),
		K("wall_g", NUMBER).req().u("g").d("its wall's mass"),
		K("loss", NUMBER).u("W/K").d("its heat loss to the room (where its wall does not work out its own)"),
		K("wall_mm", NUMBER).u("mm").d("its wall's thickness (glassware gives its own)"),
		K("floor_mm", NUMBER).u("mm").d("its floor's thickness (glassware gives its own)"),
		K("contents", OBJECT).of_(contents()).d("what it holds; with sides, its top's own"),
		K("layers", ARRAY).el(OBJECT).of_(contents()).d("(Stage 47) what each layer holds, from the top down"),
		K("sides", OBJECT).of_(sides()).d("(Stage 112) set out split: a left and a right column under its top"),
		K("one_of", ARRAY).el(OBJECT).of_(contents()).d("(Stage 85) an unknown: one of these contents, chosen once by the bench's seed"),
		K("coolant", OBJECT).of_(coolant()).d("a reservoir it loses heat to (a condenser's jacket)"),
		K("boiled_out", BOOL).d("its water begins with none of the air's oxygen, as after boiling (it begins with what the air gives it otherwise)"),
	};
	keys.insert(keys.end(), own.begin(), own.end());
	return keys;
}

const Object &item() {
	static const Object vessel{ .name = "a vessel",
		.keys = matter({
			K("volume_ml", NUMBER).req().u("mL").d("its nominal volume: with glassware, which of its sizes"),
			K("glassware", STRING).d("(Stage 24) its glassware's kind (data/glassware.json); none: a plain rigid cell"),
			K("celsius", NUMBER).u("C").d("(Stage 71) brought at a temperature of its own"),
			K("plunger_ml", NUMBER).u("mL").d("(Stage 79) a gas syringe's plunger, on its scale"),
			K("capped", BOOL).d("(Stage 79) a syringe's nozzle capped; (Stage 101) a bell jar's stopcock shut"),
			K("pinhole", STRING).d("(Stage 780) a gas syringe's pinhole plate on its nozzle (data/glassware.json: pinholes)"),
			K("weight_g", NUMBER).u("g").d("(Stage 780) a weight on a gas syringe's plunger, pressing it in"),
			K("fill", OBJECT).of_(fill_shares()).d("(Stage 780) the gas that fills what its contents leave, its species by their mole fractions, where the room's air would (a syringe filled from a cylinder)"),
			K("membrane", STRING).d("(Stage 900) a membrane tied over its mouth, by its name (data/walls.json's membranes): stood in another's liquid, its mouth there"),
		}) };
	static const Object balloon{ .name = "a balloon", .keys = matter({ K("capacity_ml", NUMBER).u("mL").d("what it holds before it is taut") }) };
	static const Object stopper{ .name = "a stopper",
		.keys = matter({
			K("hold_n", NUMBER).u("N").d("the force that holds it in a mouth"),
			K("bore_mm", NUMBER).u("mm").d("(Stage 108) a bore through it"),
			K("bore_length_mm", NUMBER).u("mm").d("(Stage 108) the bore's length"),
			K("lid_mm", NUMBER).u("mm").d("(Stage 111) a lid's width"),
		}) };
	static const Object burner{ .name = "a burner",
		.keys = {
			K("celsius", NUMBER).req().u("C").d("its flame's temperature"),
			K("conductance", NUMBER).req().u("W/K").d("its conductance to what it heats, the valve open: with its gas's burning off (the knob burner.gas), its flame a body at `celsius`"),
			K("gas_ml_min", NUMBER).u("mL/min").d("(Stage 514) its gas, methane (Stage 565: a cartridge's, its fuel's vapour), its valve wide open; none: its make's (data/flame.json)"),
			K("collar", NUMBER).in(0, 1).d("(Stage 523) its air collar's opening; none: its air follows its valve"),
			K("make", STRING).d("(Stage 565) bunsen (on the bench's gas main) or cartridge (on its can of butane); (Stage 595) meker (on the main, its head a grid of small cones); none: bunsen"),
			K("fuel_g", NUMBER).u("g").d("(Stage 565) a cartridge's liquid fuel (data/flame.json's, unless given)"),
			K("safety", BOOL).d("(Stage 608) a flame-failure device fitted: its gas flows while its button is held or its flame's thermocouple holds its valve open"),
		} };
	static const Object spirit{ .name = "a spirit burner",
		.keys = {
			K("fuel_g", NUMBER).u("g").d("(Stage 124) its bottle's fuel"),
			K("fuel", STRING).d("(Stage 587) its fuel: ethanol, methanol or isopropanol; none: ethanol"),
			K("wick_mm", NUMBER).u("mm").d("(Stage 587) its wick out of its collar, 1 to 9; none: as it is made (data/flame.json)"),
			K("glass_g", NUMBER).u("g").d("its glass's mass (data/flame.json's, unless given)"),
			K("radiant_fraction", NUMBER).d("the share of its heat radiated away (data/flame.json's, unless given)"),
		} };
	static const Object oven{ .name = "an oven",
		.keys = {
			K("celsius", NUMBER).u("C").d("(Stage 85) its temperature"),
			K("conductance", NUMBER).u("W/K").d("its conductance to what stands in it"),
			K("on", BOOL).d("on at the start"),
		} };
	static const Object lamp{ .name = "a lamp",
		.keys = {
			K("gas", STRING).req().d("(Stage 85) its gas, one data/lamps.json has lines for"),
			K("on", BOOL).d("on at the start"),
		} };
	static const Object viewer{ .name = "a spectral viewer" };
	static const Object thermal{ .name = "a thermal camera" };
	static const Object balance{ .name = "a balance", .keys = { K("model", STRING).d("a model of data/instruments.json") } };
	static const Object spectro{ .name = "a spectrophotometer", .keys = { K("nm", NUMBER).u("nm").d("(Stage 55) its wavelength at the start") } };
	static const Object electrode{ .name = "an electrode", .keys = { K("material", STRING).req().d("(Stage 110) its metal, one of data/electrodes.json's") } };
	static const Object multimeter{ .name = "a multimeter" };
	static const Object led{ .name = "an LED" };
	static const Object resistor{ .name = "a resistor", .keys = { K("ohms", NUMBER).u("ohm").d("(Stage 140) its resistance") } };
	static const Object rack{ .name = "a test-tube rack" }; // (Stage 423)
	static const Object black_card{ .name = "a black card on a foot" }; // (Stage 945)
	static const Object centrifuge{ .name = "a bench centrifuge" }; // (Stage 468)
	static const Object ultracentrifuge{ .name = "a benchtop ultracentrifuge", .keys = { K("celsius", NUMBER).u("C").d("(Stage 508) its chamber's temperature, 0 to 40 (none: 20)") } };
	static const Object analytical{ .name = "an analytical ultracentrifuge",
		.keys = {
			K("celsius", NUMBER).u("C").d("(Stage 546) its chamber's temperature, 0 to 40 (none: 20)"),
			K("nm", NUMBER).u("nm").d("its scan's wavelength at the start, 380 to 780 (none: 542)"),
			K("mm", NUMBER).u("mm").d("the radius its scan's cursor reads at the start, 57.5 to 72 (none: 65)"),
		} };
	static const Object refractometer{ .name = "an Abbe refractometer" }; // (Stage 474)
	static const Object density_meter{ .name = "a portable density meter" }; // (Stage 474)
	static const Object water_tap{ .name = "a water tap on its main", // (Stage 1164)
		.keys = { K("hangs", BOOL).d("(Stage 1386) its \"at\" is where what hangs over its sink is, its nozzle at its middle; none: a bench from before, its \"at\" its foot's, its spout reach_squares past it, placed so its spout stays there") } };
	static const Object mark{ .name = "a mark: a square of yellow tape on the bench, its letter its label (Stage 1559, §13.24)",
		.keys = { K("label", STRING).req().d("(Stage 1559) its letter, the author's: shown as it is, whatever stands there") } };
	static const Object supply{ .name = "a bench supply",
		.keys = {
			K("volts", NUMBER).u("V").d("(Stage 151) its voltage at the start, 0 to 30"),
			K("amps", NUMBER).u("A").d("(Stage 151) its current's limit at the start, above 0 to 3"),
		} };
	static const Object o{ .name = "an item",
		.keys = {
			K("id", STRING).req().d("its name, unique among the items and goals, and among the supplies (Stage 220: an item may bear a supply's, as the first copy taken out of it does)"),
			K("at", ARRAY).el(INTEGER).len(2).d("the square [column, row] it stands on; none: a supply (Stage 61)"),
			K("size", ARRAY).el(INTEGER).len(2).d("its footprint [columns, rows] (chem-bench/2)"),
			K("stock", INTEGER).d("(Stage 1206) a supply: how many copies the cabinet gives (none: no end)"),
			K("knobs", OBJECT).of_(knob_settings()).d("(Stage 269, §13.19) its own knobs, over its bench's"),
		},
		.variant = "kind",
		.variants = {
			{ "vessel", &vessel },
			{ "balloon", &balloon },
			{ "stopper", &stopper },
			{ "burner", &burner },
			{ "spirit_burner", &spirit },
			{ "oven", &oven },
			{ "lamp", &lamp },
			{ "viewer", &viewer },
			{ "thermal", &thermal },
			{ "balance", &balance },
			{ "spectrophotometer", &spectro },
			{ "electrode", &electrode },
			{ "multimeter", &multimeter },
			{ "supply", &supply },
			{ "led", &led },
			{ "resistor", &resistor },
			{ "rack", &rack },
			{ "black_card", &black_card },
			{ "centrifuge", &centrifuge },
			{ "refractometer", &refractometer },
			{ "density_meter", &density_meter },
			{ "ultracentrifuge", &ultracentrifuge },
			{ "analytical_ultracentrifuge", &analytical },
			{ "water_tap", &water_tap },
			{ "mark", &mark },
		},
		.doc = "an item of equipment (GAME_SPEC §13), by its kind" };
	return o;
}

const Object &goal_quantity() {
	static const Object o{ .name = "a goal's quantity",
		.keys = {
			K("what", STRING).req().d("the quantity, or a species"),
			K("measure", STRING).d("how a species is measured (g, mol, ml, count, size, purity; (Stage 1802) solid_share, its percent of the solids there; sink_g and drain_g, of a water tap, and spent_g, the two together (Stage 1854): what its sink holds, what has gone down its drain)"),
			K("item", STRING).d("(Stage 1840) a spoil's term alone: the thing of the bench it reads, its spoil's own where none is named"),
		} };
	return o;
}

const Object &goal_term() {
	static const Object o{ .name = "a goal's term",
		.keys = {
			K("quantity", OBJECT).req().of_(goal_quantity()).d("what is handed in, measured how"),
			K("compare", STRING).req().words({ COMPARES }).d("how it compares (a goal refuses reaches)"),
			K("value", NUMBER).d("the bound (one-value comparisons)"),
			K("values", ARRAY).el(NUMBER).len(2).d("[low, high] (between, outside)"),
		} };
	return o;
}

// (Stage 404) what a run watches for (lab::Watch): it ends where they first all hold
const Object &watch() {
	static const Object o{ .name = "a run's watch",
		.keys = {
			K("item", STRING).req().d("the item read"),
			K("what", STRING).req().d("what of it: celsius, a volume, or a species' id"),
			K("measure", STRING).req().d("a species' measure: g, count, size, purity"),
			K("op", INTEGER).req().d("lab::Comparison::Op: 0 above, 1 below, 2 at least, 3 at most, 4 reaches, 5 between, 6 outside"),
			K("a", NUMBER).req().d("the value"),
			K("b", NUMBER).req().d("the second value (between, outside)"),
		} };
	return o;
}

// (Stage 1825, GAME_SPEC §13.5 "A sorting goal")
const Object &goal_sort() {
	static const Object o{ .name = "a sorting goal's vessels",
		.keys = {
			K("place", STRING).req().d("the rectangle they are put in: a mark of the bench with a \"size\""),
			K("of", ARRAY).req().el(STRING).d("the vessels it counts"),
			K("right", ARRAY).req().el(STRING).d("those of them that belong there; as many standing there are judged, once"),
			K("left", NUMBER).d("a vessel holding under this share of what it first held, by mass, is wrong there, whatever it was, 0 to 1 (none: no vessel is)"),
		} };
	return o;
}

const Object &goal() {
	static const Object o{ .name = "a goal",
		.keys = {
			K("id", STRING).req().d("its name, unique among goals and items"),
			K("name", STRING).req().d("what it is called"),
			K("label", STRING).d("(Stage 1722) the goal list's row: at most 40 characters, an amount first (in g or mL of what the player holds), then what must not be in it; none: its name"),
			K("slot", INTEGER).in(1, 6).d("its slot of the outbox; (Stage 1713) none, with no item, for a goal of the person (what they wear, their bars): it has no home in the outbox"),
			K("terms", ARRAY).el(OBJECT).of_(goal_term()).d("one to eight terms, all to be met; only a sorting goal has none"),
			K("sort", OBJECT).of_(goal_sort()).d("(Stage 1825) a sorting goal: vessels put in a rectangle by what they are, judged once"),
			K("item", STRING).d("(Stage 1169) a vessel of the bench judged where it stands (a jug), or (Stage 1682) a water tap, by its sink and drain; its slot shows the goal and takes no hand-in"),
			K("for_s", NUMBER).u("s").d("(Stage 1169) met once its terms have held this long without a break, on the lab's clock"),
			K("kept", BOOL).d("(Stage 1802) once met it stays met, though what met it changes after: a stage on the way"),
			K("after", STRING).d("(Stage 1829) the id of a kept goal listed before it: this one counts only once that one has been reached"),
			K("shown", STRING).d("(Stage 1513) how the goal strip shows its way: \"bar\" (its progress, the default) or \"box\" (open, not met or met: a hand-in judged whole)"),
		} };
	return o;
}

// (Stage 1209, GAME_SPEC §13.5 "A spoilt bench") a mistake the bench declares
const Object &spoil() {
	static const Object o{ .name = "a spoil",
		.keys = {
			K("id", STRING).req().d("its name, unique among goals, spoils and items"),
			K("name", STRING).req().d("what the mistake is called, said when it spoils the bench"),
			K("hint", STRING).req().d("the hint offered when it spoils the bench"),
			K("terms", ARRAY).req().el(OBJECT).of_(goal_term()).d("one to eight terms, all to be met: then the bench is spoilt"),
			K("item", STRING).d("a vessel of the bench judged where it stands, (Stage 1854) a water tap by what its sink and drain hold, or \"any\": some one vessel of which all its terms hold (Stage 1840); none: a term of a substance in g reads every vessel there is, Storage's too (Stage 1840)"),
			K("for_s", NUMBER).u("s").d("spoilt once its terms have held this long without a break, on the lab's clock"),
		} };
	return o;
}

const Object &room() {
	static const Object o{ .name = "the bench's room",
		.keys = {
			K("celsius", NUMBER).req().u("C").d("its temperature"),
			K("kpa", NUMBER).in(1, 1000).u("kPa").d("(Stage 101) its pressure, fixed (one atmosphere unless given)"),
			K("air_mol", NUMBER).u("mol").d("its air"),
			K("co2_ppm", NUMBER).in(0, 500000).u("ppm").d("(Stage 65) its carbon dioxide, a share of its air by moles (0: none)"),
			K("humidity_pct", NUMBER).in(0, 100).u("%").d("(Stage 256) its air's water vapour, % of water's saturation at its temperature (45 unless given; 0: dry)"),
		} };
	return o;
}

// (Stage 214, GAME_SPEC §13.10) a level's rules, what a file holds while it is open: a bench's, a tutorial's, an entry's
// (Stage 231: a seed per student or per group, and its names, retired)
const Object &limits() {
	static const Object withheld{ .name = "instruments withheld", .free = BOOL, .doc = "a quantity's name (ph, us_cm, celsius, ...): false, none of it shown or noted" };
	static const Object secret{ .name = "a secret rule",
		.keys = {
			K("items", ARRAY).el(STRING).d("(Stage 1402) the vessels it covers, by id; none named: all"),
			K("hides", ARRAY).el(STRING).words({ "contents", "mass", "volume", "ph", "pressure", "conductivity" }).d("(Stage 1402) what each keeps from its details; none named: contents, volume, ph, pressure and conductivity (Stage 1424)"),
		} };
	static const Object o{ .name = "a file's limits",
		.keys = {
			K("debug", BOOL).d("false: no debug panel, no export from it"),
			K("readings", STRING).words({ "truth", "instruments" }).d("readings true, or an instrument's (as a bench's readings)"),
			K("instruments", OBJECT).of_(withheld).d("quantities withheld: no readout line, no notebook entry"),
			K("card_values", BOOL).d("false: a tutorial's or a goal's card shows no live value"),
			K("sensing", STRING).words({ "truth", "instruments" }).d("what monitors, controllers and goals read"),
			K("report_truth", STRING).words({ "after_check", "never" }).d("a checked report's truth shown, or never"),
			K("speed_most", NUMBER).in(1e-6, 1e6).u("x").d("the clock no faster"),
			K("supplies", ARRAY).el(STRING).d("the cabinet only these, by id"),
			K("secret", BOOL | OBJECT | ARRAY).of_(secret).el(OBJECT).d("(Stage 1170) true: a vessel tells its label and what an eye sees, not what it holds, until the goals are met; no debug panel meanwhile. (Stage 1402) Or a rule, or a list of rules: what each covers and keeps"),
		},
		.doc = "the strictest of a bench's, its tutorial's and its entry's holds while they are open" };
	return o;
}

// (Stage 1433, §13.35) a reference table given with the rows it shows, each by its key (a species' id, a solution's name)
const Object &tool_rows() {
	static const Object o{ .name = "the reference rows",
		.keys = {
			K("reference:densities", ARRAY).el(STRING).d("the densities' rows it shows"),
			K("reference:solubility", ARRAY).el(STRING).d("the solubility's rows it shows"),
			K("reference:dyes", ARRAY).el(STRING).d("the dyes' rows it shows"),
			K("reference:metals", ARRAY).el(STRING).d("the metals' rows it shows"),
		},
		.doc = "(Stage 1433, §13.35) reference tables, each with the rows it shows (a puzzle's: only those, so a table gives no mystery away)" };
	return o;
}

const Object &bench() {
	static const Object o{ .name = "a bench",
		.keys = {
			K("format", STRING).req().words({ "chem-bench/2", "chem-bench/1" }).d("chem-bench/2: squares, an item on a footprint of them; /1: a grid of cells"),
			K("note", STRING).d(NOTE),
			K("room", OBJECT).req().of_(room()).d("the room"),
			K("readings", STRING).words({ "truth", "instruments" }).d("(Stage 50) readings true, or an instrument's"),
			K("seed", UNSIGNED).d("what draws its unknowns and a hand's misses"),
			K("grid", ARRAY).el(INTEGER).len(2).d("its squares [columns, rows]"),
			K("gear", ARRAY)
					.el(STRING)
					.d("(Stage 1550) the safety gear this bench offers, to be worn: goggles, lab_coat, gloves, gas_mask"),
			K("items", ARRAY).req().el(OBJECT).of_(item()).d("its equipment; one with no square is a supply"),
			K("goals", ARRAY).el(OBJECT).of_(goal()).d("(§13.5) the game's goals"),
			K("spoils", ARRAY).el(OBJECT).of_(spoil()).d("(Stage 1209, §13.5) the mistakes that spoil the bench, each with its hint"),
			K("setup", ARRAY).el(OBJECT).of_(command()).d("(Stage 79) commands run once it is set out"),
			K("limits", OBJECT).of_(limits()).d("(Stage 214) what it keeps from view while it is open"),
			K("knobs", OBJECT).of_(knob_settings()).d("(Stage 269, §13.19) its knobs: each phenomenon on, or off as its ideal limit"),
			K("areas", ARRAY).el(OBJECT).of_(area()).d("(Stage 360, §13.19) its areas: knobs over the bench's for what stands in each; the later over one it overlaps"),
			K("laws", OBJECT).of_(law_settings()).d("(Stage 386, §7) its reactions' laws where it sets them, over its tables' and K1's"),
			K("shadow", OBJECT).of_(shadow_made()).d("(Stage 300, §13.20) it begins as a pair: its ideal lab so made once its setup has run"),
			K("model", OBJECT).of_(model_named()).d("(Stage 1225, §4.1) the model it was made with, as the editor writes it (none: the official model, any version); on another it is warned of, and opens"),
			K("tools", ARRAY).el(STRING | OBJECT).words({ "calculator", "reference:densities", "reference:solubility", "reference:dyes", "reference:metals" }).of_(tool_rows()).d("(Stage 1391, §13.32) the study aids it offers (none said: every aid but in a puzzle, where none); (Stage 1433, §13.35) a reference table by its name, or with the rows it shows"),
			K("products_hidden", BOOL).d("(Stage 1367, §13.24) true: its reaction signs' panels name what each consumes, and \"?\" for what forms"),
		},
		.doc = "chem-bench/2 (GAME_SPEC §13): the room, the items and what they hold" };
	return o;
}

// ---- commands (Lab::command, lab_commands.cpp) --------------------------------------------------------------------

const Object &molal() {
	static const Object o{ .name = "molalities", .free = NUMBER, .doc = "mol/kg of the liquid, by species" };
	return o;
}

const Object &fill() {
	static const Object o{ .name = "a tubing's liquid",
		.keys = {
			K("species", STRING).req().d("the liquid's species"),
			K("from_cm", NUMBER).req().u("cm").d("where it starts along the tubing"),
			K("to_cm", NUMBER).req().u("cm").d("where it ends"),
			K("molal", OBJECT).of_(molal()).d("(Stage 110) what is dissolved in it, mol/kg by species"),
		} };
	return o;
}

const Object &command() {
	static const Object wait{ .name = "wait", .keys = { K("seconds", NUMBER).u("s").d("the lab's seconds run") } };
	static const Object wait_until{ .name = "wait_until",
		.keys = {
			K("rings", STRING).d("an alarm whose ringing ends the wait (this form when given)"),
			K("item", STRING).d("the vessel watched (the other form)"),
			K("species", STRING).d("the species whose mass is watched"),
			K("below_g", NUMBER).u("g").d("until the species' mass falls below this"),
			K("above_g", NUMBER).u("g").d("until it rises above this"),
			K("below_c", NUMBER).u("C").d("until the vessel is colder than this"),
			K("above_c", NUMBER).u("C").d("until it is hotter than this"),
			K("timeout", NUMBER).u("s").d("the most it waits"),
		} };
	static const Object take{ .name = "take",
		.keys = {
			K("supply", STRING).req().d("the supply a copy of which is taken"),
			K("at", ARRAY).el(INTEGER).len(2).d("the square [column, row]; none: into Storage"),
		} };
	static const Object place{ .name = "place",
		.keys = {
			K("item", STRING).req().d("an item, a supply or a signal part"),
			K("at", ARRAY).req().el(INTEGER).len(2).d("the square [column, row] of its top left"),
		} };
	static const Object move{ .name = "move",
		.keys = {
			K("items", ARRAY).req().el(STRING).d("what moves together"),
			K("by", ARRAY).req().el(INTEGER).len(2).d("by [columns, rows]"),
		} };
	static const Object stow{ .name = "stow", .keys = { K("item", STRING).req().d("to Storage") } };
	static const Object trash{ .name = "trash", .keys = { K("item", STRING).req().d("into the trash") } };
	static const Object empty_trash{ .name = "empty_trash" };
	static const Object restore{ .name = "restore", .keys = { K("item", STRING).d("out of the trash (none: the newest)") } };
	static const Object part{ .name = "part",
		.keys = {
			K("kind", STRING).req().words({ "timer", "monitor", "alarm", "notice", "writer", "controller" }).d("(§13.3) the signal part's kind"),
			K("at", ARRAY).req().el(INTEGER).len(2).d("its square [column, row]"),
			K("in", STRING).d("the circuit it is made in"),
			K("id", STRING).d("its name (none: its kind and a number)"),
		} };
	static const Object scrap{ .name = "scrap", .keys = { K("part", STRING).req().d("the signal part removed") } };
	static const Object sense{ .name = "sense",
		.keys = {
			K("part", STRING).req().d("a monitor or controller"),
			K("item", STRING).req().d("the item it senses"),
		} };
	static const Object unsense{ .name = "unsense", .keys = { K("part", STRING).req().d("a monitor or controller") } };
	static const Object set{ .name = "set",
		.keys = {
			K("part", STRING).req().d("the part set: which keys apply is by its kind"),
			K("seconds", NUMBER).u("s").d("a timer's preset; a notice's time"),
			K("level", STRING).words({ "detail", "event", "warning", "danger" }).d("a notice's or a writer's level"),
			K("item", STRING).d("what a notice or writer hears of; what a monitor or controller reads"),
			K("contains", STRING).d("words a notice must contain"),
			K("says", STRING).d("a writer's words"),
			K("writes", STRING).words({ "on", "off", "change" }).d("when a writer writes"),
			K("what", STRING).d("the quantity a monitor or controller reads"),
			K("measure", STRING).d("how a species is measured"),
			K("target", NUMBER).d("what a controller holds the quantity at"),
			K("speed", STRING).words({ "gentle", "normal", "fast" }).d("a controller's tuning"),
			K("compare", STRING).words({ COMPARES }).d("a monitor's comparison"),
			K("value", NUMBER).d("a monitor's value"),
			K("values", ARRAY).el(NUMBER).len(2).d("a monitor's [low, high]"),
		} };
	static const Object wire{ .name = "wire",
		.keys = {
			K("from", STRING).req().d("the part it starts at"),
			K("to", STRING).req().d("the part it ends at"),
		} };
	static const Object unwire{ .name = "unwire",
		.keys = {
			K("from", STRING).req().d("the part it starts at"),
			K("to", STRING).req().d("the part it ends at"),
		} };
	static const Object rig{ .name = "rig",
		.keys = {
			K("from", STRING).req().d("the part whose signal drives it"),
			K("item", STRING).req().d("the item (a timer, for reset) whose control it drives"),
			K("control", STRING).req().words({ "valve", "stir", "cap", "pump", "reset", "spin" }).d("the control (Stage 468: spin, a centrifuge's speed as a share of 4000 rpm, none stopped)"),
			K("on", ANY).d("its setting at the signal's on (null: as it is)"),
			K("off", ANY).d("its setting at the signal's off"),
			K("change", ANY).d("its setting at either change"),
		} };
	static const Object unrig{ .name = "unrig",
		.keys = {
			K("from", STRING).req().d("the rig's part"),
			K("item", STRING).req().d("the rig's item"),
			K("control", STRING).req().d("the rig's control"),
		} };
	static const Object circuit{ .name = "circuit",
		.keys = {
			K("parts", ARRAY).req().el(STRING).d("the parts it holds"),
			K("id", STRING).d("its name (none: circuit and a number)"),
		} };
	static const Object uncircuit{ .name = "uncircuit", .keys = { K("circuit", STRING).req().d("the circuit opened") } };
	static const Object reset{ .name = "reset", .keys = { K("timer", STRING).req().d("the timer reset") } };
	static const Object ack{ .name = "ack", .keys = { K("alarm", STRING).d("the alarm answered (none: every ringing one)") } };
	static const Object heat{ .name = "heat",
		.keys = {
			K("burner", STRING).req().d("a burner, spirit burner or oven"),
			K("vessel", STRING).req().d("the vessel over it"),
			K("onto", BOOL).d("(Stage 1863) the vessel put onto it where it stands, where there is room (else it goes under the vessel)"),
		} };
	static const Object unheat{ .name = "unheat", .keys = { K("burner", STRING).req().d("the burner taken away") } };
	static const Object weigh{ .name = "weigh",
		.keys = {
			K("balance", STRING).req().d("the balance"),
			K("vessel", STRING).req().d("what it weighs"),
			K("onto", BOOL).d("the vessel set on the balance where it stands"),
		} };
	static const Object insert{ .name = "insert",
		.keys = {
			K("spectrophotometer", STRING).req().d("the spectrophotometer"),
			K("cuvette", STRING).req().d("the cuvette in its well"),
			K("onto", BOOL).d("the cuvette set into the well from where it is"),
		} };
	static const Object unweigh{ .name = "unweigh", .keys = { K("balance", STRING).req().d("the balance") } };
	static const Object remove{ .name = "remove", .keys = { K("spectrophotometer", STRING).req().d("the spectrophotometer") } };
	static const Object load{ .name = "load", // (Stage 423)
		.keys = {
			K("rack", STRING).d("the rack (one of a rack and a centrifuge)"),
			K("black_card", STRING).d("(Stage 945) or the black card: a tube stood before it, as in a rack"),
			K("centrifuge", STRING).d("(Stage 468) or the centrifuge, its lid open: a centrifuge tube held in its rotor"),
			K("ultracentrifuge", STRING).d("(Stage 508) or the ultracentrifuge, its lid open: an ultracentrifuge tube in a bucket of its rotor"),
			K("analytical_ultracentrifuge", STRING).d("(Stage 546) or the analytical ultracentrifuge, its lid open: a sector cell in a hole of its rotor"),
			K("item", STRING).req().d("the vessel stood in it"),
			K("place", INTEGER).d("its place, from 1 (none: a rack's first free one; a centrifuge's free one that balances its load best, Stage 474)"),
		} };
	static const Object unload{ .name = "unload",
		.keys = {
			K("rack", STRING).d("the rack (one of a rack and a centrifuge)"),
			K("black_card", STRING).d("(Stage 945) or the black card"),
			K("centrifuge", STRING).d("(Stage 468) or the centrifuge, its lid open"),
			K("ultracentrifuge", STRING).d("(Stage 508) or the ultracentrifuge, its lid open"),
			K("analytical_ultracentrifuge", STRING).d("(Stage 546) or the analytical ultracentrifuge, its lid open"),
			K("place", INTEGER).d("the place whose vessel is set beside it, from 1"),
			K("item", STRING).d("or the vessel"),
		} };
	static const Object lid{ .name = "lid", // (Stage 468)
		.keys = {
			K("centrifuge", STRING).d("the centrifuge (one of a centrifuge and an ultracentrifuge)"),
			K("ultracentrifuge", STRING).d("(Stage 508) or the ultracentrifuge"),
			K("analytical_ultracentrifuge", STRING).d("(Stage 546) or the analytical ultracentrifuge"),
			K("open", BOOL).req().d("its lid opened (only while its rotor is still) or shut"),
		} };
	static const Object spin{ .name = "spin",
		.keys = {
			K("centrifuge", STRING).d("the centrifuge, its lid shut and its rotor still (one of a centrifuge and an ultracentrifuge)"),
			K("ultracentrifuge", STRING).d("(Stage 508) or the ultracentrifuge"),
			K("analytical_ultracentrifuge", STRING).d("(Stage 546) or the analytical ultracentrifuge"),
			K("rpm", NUMBER).req().u("rpm").d("its speed: a centrifuge's 500 to 4000 in steps of 100, an ultracentrifuge's 5000 to 50000 in steps of 1000, an analytical one's 3000 to 60000 (data/centrifuges.json)"),
			K("seconds", NUMBER | NUL).u("s").d("its timer from its start, 60 to 5940, an ultracentrifuge's to 359940 (none: continuous)"),
		} };
	static const Object stop{ .name = "stop", .keys = { K("centrifuge", STRING).d("the centrifuge: it runs down, braked (one of a centrifuge and an ultracentrifuge)"),
			K("ultracentrifuge", STRING).d("(Stage 508) or the ultracentrifuge"),
			K("analytical_ultracentrifuge", STRING).d("(Stage 546) or the analytical ultracentrifuge") } };
	static const Object scan{ .name = "scan", // (Stage 546)
		.keys = {
			K("analytical_ultracentrifuge", STRING).req().d("the analytical ultracentrifuge"),
			K("nm", NUMBER).u("nm").d("its scan's wavelength, 380 to 780 (none: as it is)"),
			K("mm", NUMBER).u("mm").d("the radius its cursor reads, 57.5 to 72 (none: as it is)"),
		} };
	static const Object sample{ .name = "sample", // (Stage 474)
		.keys = {
			K("refractometer", STRING).d("the refractometer: three drops on its prism (one of a refractometer and a density meter)"),
			K("density_meter", STRING).d("or the density meter: 2 mL by its pump, what it held pushed out onto the tray"),
			K("from", STRING).req().d("the vessel it is drawn from"),
			K("at_mm", NUMBER).u("mm").d("where it is drawn, over the vessel's inside floor (none: from its top)"),
		} };
	static const Object empty{ .name = "empty", // (Stage 474)
		.keys = {
			K("refractometer", STRING).d("the refractometer: its prism wiped (one of a refractometer and a density meter)"),
			K("density_meter", STRING).d("or the density meter: its U-tube pushed out"),
			K("into", STRING).d("the vessel it goes into (none: the bench's tray)"),
		} };
	static const Object tune{ .name = "tune",
		.keys = {
			K("spectrophotometer", STRING).req().d("the spectrophotometer"),
			K("nm", NUMBER).req().u("nm").d("its wavelength (its range: data/instruments.json)"),
		} };
	static const Object holder{ .name = "holder",
		.keys = {
			K("spectrophotometer", STRING).req().d("the spectrophotometer"),
			K("celsius", NUMBER | NUL).u("C").d("its cell holder's temperature (null: off)"),
		} };
	static const Object blank{ .name = "blank", .keys = { K("spectrophotometer", STRING).req().d("the spectrophotometer") } };
	static const Object tare{ .name = "tare", .keys = { K("balance", STRING).req().d("the balance") } };
	static const Object flame_test{ .name = "flame_test",
		.keys = {
			K("burner", STRING).req().d("(Stage 82) a lit gas burner"),
			K("from", STRING).req().d("the vessel the loop is dipped in"),
		} };
	static const Object valve{ .name = "valve",
		.keys = {
			K("burner", STRING).req().d("a gas burner"),
			K("to", NUMBER).req().in(0, 1).d("its opening"),
		} };
	static const Object button{ .name = "button", .keys = { K("burner", STRING).req().d("(Stage 608) a gas burner with a flame-failure device"), K("held", BOOL).req().d("true: pressed and held (its valve pushed open); false: let go") } };
	static const Object collar{ .name = "collar",
		.keys = {
			K("burner", STRING).req().d("(Stage 523) a Bunsen"),
			K("to", NUMBER | NUL).req().in(0, 1).d("its air's opening, its gas's apart; null: its air with its gas again, as it opens"),
		} };
	static const Object light{ .name = "light", .keys = { K("burner", STRING).req().d("(Stage 124) a spirit burner; (Stage 531) a Bunsen whose gas is on and whose flame is out") } };
	static const Object snuff{ .name = "snuff", .keys = { K("burner", STRING).req().d("a spirit burner: its cap put on; (Stage 531) a Bunsen: its flame blown out, its gas still on") } };
	static const Object stir{ .name = "stir",
		.keys = {
			K("vessel", STRING).req().d("the vessel"),
			K("on", BOOL).d("stirring on or off"),
		} };
	static const Object shake{ .name = "shake",
		.keys = {
			K("vessel", STRING).req().d("(Stage 560) a vessel moved by hand: shut, it is shaken; open, it is carried"),
			K("on", BOOL).d("shaken, or let be"),
			K("m_s", NUMBER).in(0, 5).u("m/s").d("how fast it moves at its fastest (1.6); a shut vessel's stirring"),
			K("per_s", NUMBER).in(0, 10).u("1/s").d("how many times a second it goes up and down (4)"),
			K("m_s2", NUMBER).in(0, 20).u("m/s2").d("(Stage 1637) how hard the hand accelerates it; an open one's liquid tilts by atan(a/g) and what rides over its lip is lost (0)"),
			K("for_s", NUMBER).in(0, 10).u("s").d("(Stage 1637) and for how long: the lab spends it a step at a time, so a bench saved in the middle of a shake ends it too (0)"),
		} };
	static const Object divider{ .name = "divider",
		.keys = {
			K("vessel", STRING).req().d("(Stage 112) the vessel"),
			K("on", BOOL).d("set down or lifted"),
			K("membrane", STRING).d("(Stage 785) a membrane in its place, by its name (data/walls.json's membranes)"),
		} };
	static const Object hold{ .name = "hold",
		.keys = {
			K("item", STRING).req().d("the vessel held to pour"),
			K("over", STRING).req().d("the vessel it is held over"),
		} };
	static const Object invert{ .name = "invert",
		.keys = {
			K("item", STRING).req().d("the vessel upside down, its cap shut"),
			K("over", STRING).req().d("the vessel it is held over"),
		} };
	static const Object unpour{ .name = "unpour", .keys = { K("item", STRING).req().d("the vessel set upright") } };
	static const Object cap{ .name = "cap",
		.keys = {
			K("item", STRING).req().d("the vessel"),
			K("to", NUMBER).req().in(0, 1).d("its cap's opening (0: shut)"),
		} };
	static const Object pump{ .name = "pump",
		.keys = {
			K("item", STRING).req().d("(Stage 101) a bell jar"),
			K("on", BOOL).req().d("its pump on or off"),
		} };
	static const Object pour{ .name = "pour",
		.keys = {
			K("from", STRING).req().d("the vessel poured"),
			K("to", STRING).d("the vessel poured into (none: the one it is held over)"),
			K("rate", NUMBER).in(0, 1).d("a held pour's tilt (this form when given)"),
			K("flow", NUMBER).u("mL/s").d("(Stage 1754) with a held pour's tilt: the flow the plan means over the frame, no more than stands over the lip (none: the lip's law)"),
			K("keep", NUMBER).u("mL").d("(Stage 1754) with a held pour's flow: the line, what is to stay in the vessel; a step of the lab moves no more than is above it (none: no line)"),
			K("ml", NUMBER).u("mL").d("how much"),
			K("all", BOOL).d("all its liquid"),
			K("about", BOOL).d("by hand: about that much, missed by the seed"),
			K("gentle", BOOL).d("(Stage 47) down the wall, laid as a layer of its own"),
		} };
	static const Object drop{ .name = "drop",
		.keys = {
			K("from", STRING).req().d("(Stage 1631) a dropper, a pipette or a burette: one press of its bulb"),
			K("to", STRING).d("the vessel the drop falls into (none: the one it is held over)"),
		} };
	static const Object tip{ .name = "tip",
		.keys = {
			K("from", STRING).req().d("(Stage 50) the vessel tipped"),
			K("to", STRING).req().d("the vessel tipped into"),
			K("species", STRING).d("one solid (none: every solid by its share)"),
			K("g", NUMBER).u("g").d("how much"),
			K("all", BOOL).d("all of it"),
			K("about", BOOL).d("by hand: about that much, missed by the seed"),
		} };
	static const Object fill_to{ .name = "fill",
		.keys = {
			K("item", STRING).d("(Stage 52) a vessel with a mark (with `from`; or `tap` and `to_ml`); (Stage 1398) with `tap`: a vessel held in hand under its spout, filled though its place on the bench is elsewhere"),
			K("from", STRING).d("the vessel it is filled from"),
			K("at_mm", NUMBER).u("mm").d("(Stage 474) where its tip stands, over the vessel's inside floor: drawn from there by height"),
			K("tap", STRING).d("(Stage 1378) a water tap: the vessel under its spout filled from it to `to_ml`, the tap shut as it is reached"),
			K("to_ml", NUMBER).u("mL").d("(Stage 1378) the volume the vessel under the tap is filled to"),
			K("rate", NUMBER).d("(Stage 1378) how far the tap opens at most, a share of full (1, 100 mL a second)"),
		} };
	static const Object under{ .name = "under",
		.keys = {
			K("item", STRING).req().d("the vessel set under an outlet"),
			K("of", STRING).req().d("the vessel with the outlet"),
		} };
	static const Object undrain{ .name = "undrain", .keys = { K("of", STRING).req().d("the vessel with the outlet") } };
	static const Object stand{ .name = "stand",
		.keys = {
			K("item", STRING).req().d("(Stage 71) the vessel stood in another; (Stage 110) or an electrode"),
			K("in", STRING).req().d("the vessel it stands in"),
			K("at_mm", NUMBER).u("mm").d("(Stage 900) held this far over the other's floor (a tied vessel 10 mm unless said; at most half a centimetre under its brim); (Stage 1752) none said, one put in a bath is held with its rim over the bath's surface and its foot off the floor"),
		} };
	static const Object tie{ .name = "tie",
		.keys = {
			K("item", STRING).req().d("(Stage 900) the vessel a membrane is tied over the mouth of, before it is stood in another"),
			K("membrane", STRING).req().d("the membrane, by its name (data/walls.json's membranes)"),
		} };
	static const Object untie{ .name = "untie", .keys = { K("item", STRING).req().d("(Stage 900) the vessel its membrane is taken off, standing in nothing") } };
	static const Object line{ .name = "line",
		.keys = {
			K("item", STRING).req().d("(Stage 1858) the filter paper, or a supply of them"),
			K("in", STRING).req().d("the funnel it is set in"),
		} };
	static const Object unline{ .name = "unline",
		.keys = {
			K("item", STRING).req().d("(Stage 1858) the funnel its paper is taken out of, with the solid on it"),
			K("at", ARRAY).el(INTEGER).len(2).d("the square [column, row] it is set on; none: into Storage"),
		} };
	// (Stage 1550, GAME_SPEC §13.24) the safety gear: worn on the person, not stood on a square, so it is named by its
	// kind and no square is given. The bench says which pieces it offers (`gear`).
	static const Object wear{ .name = "wear",
		.keys = { K("gear", STRING).req().words({ "goggles", "lab_coat", "gloves", "gas_mask" }).d("(Stage 1550) the piece put on") } };
	// (Stage 1559, GAME_SPEC §13.24) the person's hand: what the screen carries, lifted, and set down where it goes
	static const Object lift{ .name = "lift", .keys = { K("item", STRING).req().d("(Stage 1559) the thing on the bench taken into the hand (the screen's carry)"),
		K("led", BOOL).d("(Stage 1883) a lesson leads as it is lifted: a hot wall's word is not said, the hand burns all the same") } };
	static const Object set_down{ .name = "set_down", .keys = { K("item", STRING).req().d("(Stage 1559) the thing in the hand set down, where it now stands") } };
	static const Object take_off{ .name = "take_off",
		.keys = { K("gear", STRING).req().words({ "goggles", "lab_coat", "gloves", "gas_mask" }).d("(Stage 1550) the piece taken off") } };
	static const Object lead{ .name = "lead",
		.keys = {
			K("a", STRING).req().d("(Stage 110) one end: an electrode, a multimeter's terminal (meter.com, meter.v; Stage 151 meter.a, its mA input), a supply's (psu.pos, psu.neg), an LED's (led.anode, led.cathode; Stage 140) or a resistor's (r.a, r.b)"),
			K("b", STRING).req().d("the other end"),
		} };
	static const Object supply_set{ .name = "supply",
		.keys = {
			K("item", STRING).req().d("(Stage 151) the supply"),
			K("volts", NUMBER).u("V").d("its voltage, 0 to 30, to 10 mV"),
			K("amps", NUMBER).u("A").d("its current's limit, 0.001 to 3, to 1 mA"),
		} };
	static const Object bridge{ .name = "bridge",
		.keys = {
			K("item", STRING).req().d("(Stage 110) the salt bridge's id, a tubing of its own"),
			K("from", STRING).req().d("the vessel it starts in"),
			K("to", STRING).req().d("the vessel it ends in"),
		} };
	static const Object attach{ .name = "attach",
		.keys = {
			K("item", STRING).req().d("what goes on a mouth"),
			K("to", STRING).req().d("the vessel whose mouth"),
		} };
	static const Object detach{ .name = "detach", .keys = { K("item", STRING).req().d("what comes off a mouth") } };
	static const Object probe{ .name = "probe",
		.keys = {
			K("viewer", STRING).req().d("(Stage 42) a spectral viewer"),
			K("at", ARRAY).el(NUMBER).len(2).d("with on: across and down it (0 to 1); alone: the room's squares"),
			K("on", STRING).d("the item or part it rests on"),
		} };
	static const Object frame{ .name = "frame",
		.keys = {
			K("item", STRING).req().d("(Stage 48) a thermal camera"),
			K("home", BOOL).d("over its own screen again"),
			K("room", ARRAY).el(NUMBER).len(2).d("its top left on the room, in squares"),
		} };
	static const Object thermal{ .name = "thermal",
		.keys = {
			K("item", STRING).req().d("(Stage 48) a thermal camera"),
			K("palette", STRING).words({ "ironbow", "white_hot", "black_hot", "rainbow", "arctic" }).d("its palette"),
			K("emissivity", NUMBER).in(0.1, 1.0).d("the emissivity it assumes"),
			K("level_c", NUMBER).in(-50, 2000).u("C").d("its span's level"),
			K("span_c", NUMBER).in(1, 2000).u("C").d("its span"),
			K("gain", STRING).words({ "auto", "high", "low" }).d("its gain"),
			K("range", STRING).words({ "auto", "lock" }).d("its span found, or locked"),
			K("reflected_c", NUMBER | STRING).in(-50, 500).u("C").words({ "room" }).d("the temperature it takes reflected (room: the room's)"),
			K("markers", BOOL).d("its hottest and coldest marked"),
		} };
	static const Object plunger{ .name = "plunger",
		.keys = {
			K("item", STRING).req().d("(Stage 79) a gas syringe"),
			K("ml", NUMBER).u("mL").d("its plunger held at this on its scale"),
			K("free", BOOL).d("let go"),
			K("lock", BOOL).d("its lock on or off"),
		} };
	static const Object tube{ .name = "tube",
		.keys = {
			K("item", STRING).req().d("a gas syringe"),
			K("to", STRING).req().d("the gas syringe its hose joins"),
		} };
	static const Object untube{ .name = "untube",
		.keys = {
			K("tubing", STRING).d("a tubing taken up"),
			K("item", STRING).d("a syringe whose hose comes off"),
		} };
	static const Object tubing{ .name = "tubing",
		.keys = {
			K("id", STRING).req().d("(Stage 97) its name"),
			K("path", ARRAY).req().el(ARRAY).d("its centre line's points [x, z], cm in the bench's plane"),
			K("fill", ARRAY).el(OBJECT).of_(fill()).d("(Stage 102) the stretches a liquid fills"),
			K("closed", ARRAY).el(STRING).words({ "a", "b" }).d("(Stage 102) its closed ends"),
			K("bore_mm", NUMBER).u("mm").d("(Stage 98) its bore"),
			K("gel", BOOL).d("(Stage 110) its liquid set in a gel: it does not flow"),
		} };
	static const Object note{ .name = "note",
		.keys = {
			K("label", STRING).req().d("(Stage 55) its label"),
			K("value", NUMBER).req().d("the number"),
			K("unit", STRING).d("its unit"),
		} };
	static const Object relabel{ .name = "relabel",
		.keys = {
			K("item", STRING).req().d("(Stage 1170) a vessel"),
			K("text", STRING).req().d("the player's own label, at most 24 characters; empty clears it"),
		} };
	static const Object rules{ .name = "rules",
		.keys = {
			K("limits", OBJECT).req().of_(limits()).d("(Stage 238, §13.13) the lab's rules from the settings: a file's limits, but its supplies"),
		} };
	static const Object knob{ .name = "knob",
		.keys = {
			K("id", STRING).req().d("(Stage 269, §13.19) the knob (data/knobs.json's id)"),
			K("on", BOOL).req().d("on, or off: its ideal limit"),
			K("item", STRING).d("an item's own; none: the bench's"),
			K("area", INTEGER).d("(Stage 360) an area's own (its place in the bench's areas, from 0)"),
			K("lab", STRING).words({ "real", "ideal" }).d("(Stage 300, §13.20) a pair's lab it is given to alone (none: both)"),
		} };
	static const Object preset{ .name = "preset",
		.keys = {
			K("id", STRING).req().d("(Stage 271, §13.19) the preset (data/knobs.json's presets' id)"),
			K("on", BOOL).req().d("its knobs on again, or off"),
			K("item", STRING).d("an item's own; none: the bench's"),
			K("area", INTEGER).d("(Stage 360) an area's own (its place in the bench's areas, from 0)"),
			K("lab", STRING).words({ "real", "ideal" }).d("(Stage 300, §13.20) a pair's lab it is given to alone (none: both)"),
		} };
	static const Object area_made{ .name = "area",
		.keys = {
			K("at", ARRAY).req().el(INTEGER).len(2).d("(Stage 360, §13.19) its top-left square [column, row]"),
			K("size", ARRAY).req().el(INTEGER).len(2).d("its squares [columns, rows]"),
			K("knobs", OBJECT).of_(knob_settings()).d("its knobs, over the bench's"),
			K("lab", STRING).words({ "real", "ideal" }).d("(Stage 300, §13.20) a pair's lab it is given to alone (none: both)"),
		} };
	static const Object unarea{ .name = "unarea",
		.keys = {
			K("area", INTEGER).req().d("(Stage 360, §13.19) the area taken away (its place in the bench's areas, from 0)"),
			K("lab", STRING).words({ "real", "ideal" }).d("(Stage 300, §13.20) a pair's lab it is given to alone (none: both)"),
		} };
	static const Object law{ .name = "law",
		.keys = {
			K("reaction", STRING).req().d("(Stage 386, §7) the reaction (its id in the lab's tables)"),
			K("law", STRING).req().words({ "rated", "instant", "inert", "table" }).d("at its rate (K1 or not), a fast equilibrium, never run, or its table's again"),
			K("lab", STRING).words({ "real", "ideal" }).d("(Stage 300, §13.20) a pair's lab it is given to alone (none: both)"),
		} };
	static const Object shadow{ .name = "shadow",
		.keys = {
			K("preset", STRING).d("(Stage 300, §13.20) the ideal lab made from this one as it stands, this preset's knobs off"),
			K("knobs", OBJECT).of_(knob_settings()).d("its knobs, after the preset's"),
			K("show", STRING).words({ "real", "ideal", "both" }).d("(Stage 302) what the screen shows as a lab opens a pair: the real lab (none), the ideal lab, or both side by side"),
			K("off", BOOL).d("the pair ended: no ideal lab"),
		} };
	static const Object record{ .name = "record",
		.keys = {
			K("item", STRING).req().d("(Stage 54) the item read"),
			K("what", STRING).req().d("the quantity"),
			K("measure", STRING).d("how a species is measured"),
			K("label", STRING).d("the entry's label"),
		} };
	static const Object log{ .name = "log",
		.keys = {
			K("item", STRING).req().d("(Stage 54) the item read"),
			K("what", STRING).req().d("the quantity"),
			K("measure", STRING).d("how a species is measured"),
			K("label", STRING).d("the logger's label"),
			K("every", NUMBER).req().in(1, 3600).u("s").d("how often"),
		} };
	static const Object unlog{ .name = "unlog",
		.keys = {
			K("item", STRING).req().d("the item read"),
			K("what", STRING).req().d("the quantity"),
			K("measure", STRING).d("how a species is measured"),
			K("label", STRING).d("the logger's label"),
		} };
	static const Object erase{ .name = "erase", .keys = { K("entry", INTEGER).d("the entry erased (none: all)") } };
	static const Object goal_cmd{ .name = "goal",
		.keys = {
			K("slot", INTEGER).req().in(1, 6).d("(§13.5) its slot of the outbox"),
			K("name", STRING).req().d("what it is called"),
			K("terms", ARRAY).req().el(OBJECT).of_(goal_term()).d("one to eight terms"),
		} };
	static const Object ungoal{ .name = "ungoal", .keys = { K("slot", INTEGER).req().in(1, 6).d("its slot") } };
	static const Object submit{ .name = "submit",
		.keys = {
			K("item", STRING).req().d("what is handed in"),
			K("slot", INTEGER).in(1, 6).d("the slot (none: the first free one)"),
		} };
	static const Object o{ .name = "a command",
		.variant = "do",
		.variants = {
			{ "wait", &wait },
			{ "wait_until", &wait_until },
			{ "take", &take },
			{ "place", &place },
			{ "move", &move },
			{ "stow", &stow },
			{ "trash", &trash },
			{ "empty_trash", &empty_trash },
			{ "restore", &restore },
			{ "part", &part },
			{ "scrap", &scrap },
			{ "sense", &sense },
			{ "unsense", &unsense },
			{ "set", &set },
			{ "wire", &wire },
			{ "unwire", &unwire },
			{ "rig", &rig },
			{ "unrig", &unrig },
			{ "circuit", &circuit },
			{ "uncircuit", &uncircuit },
			{ "reset", &reset },
			{ "ack", &ack },
			{ "heat", &heat },
			{ "unheat", &unheat },
			{ "weigh", &weigh },
			{ "insert", &insert },
			{ "unweigh", &unweigh },
			{ "remove", &remove },
			{ "load", &load },
			{ "unload", &unload },
			{ "lid", &lid },
			{ "spin", &spin },
			{ "scan", &scan },
			{ "stop", &stop },
			{ "sample", &sample },
			{ "empty", &empty },
			{ "tune", &tune },
			{ "holder", &holder },
			{ "blank", &blank },
			{ "tare", &tare },
			{ "flame_test", &flame_test },
			{ "valve", &valve },
			{ "collar", &collar },
			{ "button", &button },
			{ "light", &light },
			{ "snuff", &snuff },
			{ "stir", &stir },
			{ "shake", &shake },
			{ "divider", &divider },
			{ "tie", &tie },
			{ "untie", &untie },
			{ "line", &line },
			{ "unline", &unline },
			{ "wear", &wear },
			{ "take_off", &take_off },
			{ "lift", &lift },
			{ "set_down", &set_down },
			{ "hold", &hold },
			{ "invert", &invert },
			{ "unpour", &unpour },
			{ "cap", &cap },
			{ "pump", &pump },
			{ "pour", &pour },
			{ "drop", &drop },
			{ "tip", &tip },
			{ "fill", &fill_to },
			{ "under", &under },
			{ "undrain", &undrain },
			{ "stand", &stand },
			{ "lead", &lead },
			{ "unlead", &lead },
			{ "bridge", &bridge },
			{ "supply", &supply_set },
			{ "attach", &attach },
			{ "detach", &detach },
			{ "probe", &probe },
			{ "frame", &frame },
			{ "thermal", &thermal },
			{ "plunger", &plunger },
			{ "tube", &tube },
			{ "untube", &untube },
			{ "tubing", &tubing },
			{ "note", &note },
			{ "relabel", &relabel },
			{ "rules", &rules },
			{ "knob", &knob },
			{ "preset", &preset },
			{ "area", &area_made }, // (Stage 360)
			{ "unarea", &unarea },
			{ "law", &law }, // (Stage 386)
			{ "shadow", &shadow },
			{ "record", &record },
			{ "log", &log },
			{ "unlog", &unlog },
			{ "erase", &erase },
			{ "goal", &goal_cmd },
			{ "ungoal", &ungoal },
			{ "submit", &submit },
		},
		.doc = "a lab command (GAME_SPEC §13), by its do" };
	return o;
}

// ---- the tutorial (chem-tutorial/1; Tutorial::open, tutorial.cpp; conditions_json.cpp) -----------------------------

const Object &condition();

const Object &quantity() {
	static const Object o{ .name = "a condition's quantity",
		.keys = {
			K("what", STRING).req().d("a quantity, or a species"),
			K("measure", STRING).d("how a species is measured (an element, for flame_umol)"),
			K("item", STRING).d("the item measured (none: the condition's)"),
		} };
	return o;
}

const Object &part_pattern() {
	static const Object o{ .name = "a part's pattern",
		.keys = {
			K("id", STRING).d("its name"),
			K("kind", STRING).d("its kind"),
			K("what", STRING).d("a monitor's quantity"),
			K("measure", STRING).d("its measure"),
			K("item", STRING).d("its item"),
			K("compare", STRING).words({ COMPARES }).d("a monitor's comparison"),
			K("value_at_least", NUMBER).d("a monitor's value at least this"),
			K("value_at_most", NUMBER).d("at most this"),
			K("watching", BOOL).d("it watches"),
			K("signals", BOOL).d("(Stage 43) its signal is on"),
			K("ringing", BOOL).d("an alarm rings"),
			K("rang", BOOL).d("an alarm has rung"),
		} };
	return o;
}

const Object &wire_pattern() {
	static const Object o{ .name = "a wire's pattern",
		.keys = {
			K("from", STRING).d("the part (a name or a kind) it starts at"),
			K("to", STRING).d("the part it ends at"),
		} };
	return o;
}

const Object &rig_pattern() {
	static const Object o{ .name = "a rig's pattern",
		.keys = {
			K("from", STRING).d("its part"),
			K("control", STRING).d("its control"),
			K("item", STRING).d("its item"),
			K("on_at_least", NUMBER).d("its setting at on, at least this"),
			K("on_at_most", NUMBER).d("at most this"),
			K("off_at_least", NUMBER).d("its setting at off, at least this"),
			K("off_at_most", NUMBER).d("at most this"),
			K("on_leaves", BOOL).d("at on, it leaves the control as it is"),
			K("off_leaves", BOOL).d("at off, it leaves it"),
			K("change", BOOL).d("it acts at either change"),
		} };
	return o;
}

const Object &editor_pattern() {
	static const Object o{ .name = "the part editor's pattern",
		.keys = {
			K("editing", STRING).d("what it edits (monitor, timer, rig, choose)"),
			K("item", STRING).d("the item"),
			K("what", STRING).d("the quantity"),
			K("measure", STRING).d("its measure"),
			K("control", STRING).d("the rig's control"),
			K("compare", STRING).words({ COMPARES }).d("the comparison"),
			K("value_at_least", NUMBER).d("the value typed, at least this"),
			K("value_at_most", NUMBER).d("at most this"),
		} };
	return o;
}

// A condition holds conditions (all, any, not): its object is made, then filled, so it can point at itself
Object &condition_made() {
	static Object o;
	return o;
}

const Object &condition() {
	static const bool filled = [] {
		Object &self = condition_made();
		self = Object{ .name = "a condition",
		.keys = {
			K("item", STRING).d("the item its keys test"),
			K("place", STRING).words({ "cabinet", "bench", "on", "under", "outbox", "in", "held", "trash" }).d("where the item is (Stage 468: held, in a centrifuge; Stage 1913: trash, thrown out)"),
			K("stands_in", STRING).d("(Stage 79) the vessel it stands in"),
			K("probe_on", STRING).d("(Stage 85) a viewer's probe rests on this"),
			K("probe_in_flame", STRING).d("(Stage 1027) a viewer's probe rests in this burner's flame, over its mouth"),
			K("on", STRING).d("it sits on this"),
			K("under", STRING).d("it is under this"),
			K("drains_to", STRING).d("it drains to this"),
			K("held_by", STRING).d("(Stage 1026) it stands in a place of this holder: a rack, a black card, a centrifuge"),
			K("logging", STRING).d("(Stage 54) this quantity of it is logged"),
			K("recorded", STRING).d("this quantity of it is recorded"),
			K("noted", STRING).d("(Stage 55) a label written in the notebook"),
			K("recorded_count", INTEGER).d("at least this many records"),
			K("recorded_of", STRING).d("(Stage 1027) only the records read of this item's sample: on the pan, in the well, or drawn from it"),
			K("noted_count", INTEGER).d("(Stage 56) at least this many numbers noted"),
			K("noted_value", NUMBER).d("the number noted"),
			K("submitted", BOOL).d("it is in the outbox"),
			K("stirred", BOOL).d("it is stirred"),
			K("spinning", BOOL).d("(Stage 468) a centrifuge's rotor turns"),
			K("shaken", BOOL).d("(Stage 560) a hand shakes it"),
			K("cloudy", BOOL).d("(Stage 560) one of its liquids is drops in another"),
			K("turning", BOOL).d("(Stage 522) its liquid turns: stirred, or not yet at rest since"),
			K("lit", BOOL).d("(Stage 124) a spirit burner is lit"),
			K("capped", BOOL).d("its cap is on; (Stage 101) a bell jar's stopcock shut"),
			K("pumping", BOOL).d("(Stage 101) a bell jar's pump runs"),
			K("caught_up", BOOL).d("(Stage 111) its thermometer has caught up with it"),
			K("drained", BOOL).d("(Stage 773) it holds no more liquid than its paper's and its residue's pores keep, a drop at its tip allowed"),
			K("divided", BOOL).d("(Stage 112) a porous divider stands in it"),
			K("burst", BOOL).d("it has burst"),
			K("conserved", BOOL).d("the world's conservation holds"),
			K("lead", ARRAY).el(STRING).len(2).d("(Stage 140) a lead joins these two terminals"),
			K("slot", INTEGER).in(1, 6).d("it is in this slot of the outbox"),
			K("goals_met", BOOL).d("every goal of the bench is met"),
			K("goal", STRING).d("this goal is met"),
			K("broken", BOOL).d("an invariant failed"),
			K("valve_at_least", NUMBER).d("a burner's valve at least this"),
			K("valve_at_most", NUMBER).d("at most this"),
			K("collar_at_least", NUMBER).d("(Stage 523) a Bunsen's air open at least this (its collar's, or its valve's while it follows)"),
			K("collar_at_most", NUMBER).d("at most this"),
			K("above_c", NUMBER).u("C").d("it is hotter than this"),
			K("below_c", NUMBER).u("C").d("it is colder than this"),
			K("liquid_above_ml", NUMBER).u("mL").d("it holds more liquid than this"),
			K("liquid_below_ml", NUMBER).u("mL").d("less than this"),
			K("above_g", NUMBER).u("g").d("more than this of the species"),
			K("below_g", NUMBER).u("g").d("less than this of it"),
			K("purity_above", NUMBER).d("the species' share above this"),
			K("speed_at_least", NUMBER).d("the screen's speed at least this"),
			K("species", STRING).d("the species of above_g, below_g, purity_above"),
			K("walls", BOOL).d("(Stage 441) above_g and below_g count what its walls hold too (dew, crystals): dry to its glass"),
			K("holds_only", ARRAY).el(STRING).d("(Stage 63) it holds only these species"),
			K("quantity", OBJECT).of_(quantity()).d("a quantity compared"),
			K("compare", STRING).words({ COMPARES }).d("how"),
			K("value", NUMBER).d("with what (one-value comparisons)"),
			K("values", ARRAY).el(NUMBER).len(2).d("[low, high] (between, outside)"),
			K("part", OBJECT).of_(part_pattern()).d("(§13.3) a signal part like this is out"),
			K("wire", OBJECT).of_(wire_pattern()).d("a wire like this"),
			K("rig", OBJECT).of_(rig_pattern()).d("a rig like this"),
			K("all", ARRAY).el(OBJECT).of_(self).d("every one holds"),
			K("any", ARRAY).el(OBJECT).of_(self).d("one holds"),
			K("not", OBJECT).of_(self).d("it does not hold"),
			K("selected", STRING).d("this item is chosen on the screen"),
			K("predicted", INTEGER).d("(Stage 55) at least this many predictions made"),
			K("calculated", STRING).d("(Stage 58) the calculator shows a result of this kind"),
			K("lights_at_most", NUMBER).in(0, 1).d("(Stage 90) the room's lights at most this"),
			K("step_s", NUMBER).u("s").d("(Stage 151) the step has run this long on the lab's clock"),
			K("lights_at_least", NUMBER).in(0, 1).d("at least this"),
			K("editor", OBJECT).of_(editor_pattern()).d("the part editor holds this"),
		} };
		return true;
	}();
	(void)filled;
	return condition_made();
}

const Object &check_() {
	static const Object o{ .name = "a check",
		.keys = {
			K("text", STRING).req().d("what the player reads (a fail's: what went wrong)"),
			K("when", OBJECT).req().of_(condition()).d("what holds"),
			K("wait", BOOL).d("it waits on the lab, not on a gesture"),
			K("kept", BOOL).d("it must hold to the end: lost once its step has passed, that step is followed again (Stage 1339)"),
		} };
	return o;
}

const Object &gesture() {
	static const Object o{ .name = "a gesture",
		.keys = {
			K("click", STRING).d("a click on a thing on the screen"),
			K("drag", ARRAY).el(STRING).len(2).d("[what, where]"),
			K("type", STRING).d("text typed"),
		} };
	return o;
}

const Object &step() {
	static const Object o{ .name = "a step",
		.keys = {
			K("part", STRING).d("its part's heading (kept for the steps after)"),
			K("title", STRING).req().d("its title"),
			K("text", STRING).req().d("what to do"),
			K("why", STRING).d("why"),
			K("checks", ARRAY).req().el(OBJECT).of_(check_()).d("all hold: the next step"),
			K("play", ARRAY | NUL).el(OBJECT).of_(gesture()).d("(Stage 132) the gestures that do it (none: its checks wait)"),
		} };
	return o;
}

const Object &choice() {
	static const Object o{ .name = "a choice",
		.keys = {
			K("label", STRING).req().d("its text"),
			K("truth", STRING).req().d("an expression: above 0, the choice holds"),
		} };
	return o;
}

const Object &report_item() {
	static const Object o{ .name = "a report's item",
		.keys = {
			K("label", STRING).req().d("what is asked"),
			K("truth", STRING).d("an expression of the lab, the answer (a number's)"),
			K("answer", STRING).d("(Stage 203) an expression of the notebook: what a student works out, within the tolerance of the truth"),
			K("tolerance", NUMBER).d("how far an answer may be off"),
			K("unit", STRING).d("its unit"),
			K("ideal", NUMBER).d("the textbook's value, beside the truth"),
			K("relative", BOOL).d("the tolerance a share of the truth"),
			K("choices", ARRAY).el(OBJECT).of_(choice()).d("(Stage 85) a choice's: two or more"),
			K("single", BOOL).d("one choice only"),
			K("why", STRING).d("why the truth is what it is"),
			K("predict", BOOL).d("(Stage 55) asked before the run"),
		},
		.doc = "a number asked (truth, tolerance) or a choice (choices)" };
	return o;
}

const Object &result_quantity() {
	static const Object o{ .name = "a result's quantity",
		.keys = {
			K("item", STRING).req().d("the item"),
			K("what", STRING).req().d("the quantity, or a species"),
			K("measure", STRING).d("how a species is measured"),
		} };
	return o;
}

const Object &result() {
	static const Object o{ .name = "a result",
		.keys = {
			K("label", STRING).req().d("its label"),
			K("quantity", OBJECT).of_(result_quantity()).d("a quantity followed"),
			K("item", STRING).d("a species' item"),
			K("species", STRING).d("the species"),
			K("show", ARRAY).el(STRING).words({ "start", "least", "most", "now", "recorded", "g", "purity", "gas_share", "crystals" }).d("which figures"),
			K("report", STRING).d("(Stage 1032) a report row's label: its truth shown"),
		},
		.doc = "a quantity's (quantity), a species' (item, species) or a report row's (report) line" };
	return o;
}

const Object &tutorial() {
	static const Object o{ .name = "a tutorial",
		.keys = {
			K("format", STRING).req().words({ "chem-tutorial/1" }).d("the format"),
			K("note", STRING).d(NOTE),
			K("bench", STRING).d("the bench it is played on, for the file's reader (the catalogue pairs them)"),
			K("title", STRING).d("its title"),
			K("steps", ARRAY).req().el(OBJECT).of_(step()).d("its steps, in order"),
			K("fails", ARRAY).el(OBJECT).of_(check_()).d("what fails the run when it holds"),
			K("goal", ARRAY).el(OBJECT).of_(check_()).d("what must hold once every step is done"),
			K("report", ARRAY).el(OBJECT).of_(report_item()).d("(Stage 54) its report"),
			K("results", ARRAY).el(OBJECT).of_(result()).d("(Stage 41) the lines shown at its end"),
			K("limits", OBJECT).of_(limits()).d("(Stage 214) what it keeps from view while it is open"),
		},
		.doc = "chem-tutorial/1 (GAME_SPEC §13.2)" };
	return o;
}

// ---- the catalogue, a play, a session ----------------------------------------------------------------------------

// (Stage 236, GAME_SPEC §13.12) a level by its id and identity
const Object &level_ref() {
	static const Object o{ .name = "a level",
		.keys = {
			K("id", STRING).req().d("its id"),
			K("sha256", STRING).req().d("its identity: SHA-256 over its bench as played and its tutorial (lab/level.hpp)"),
		} };
	return o;
}

const Object &experiments() {
	static const Object entry{ .name = "an experiment",
		.keys = {
			K("id", STRING).req().d("its name"),
			K("title", STRING).req().d("its title in the list"),
			K("summary", STRING).d("its line in the list, searched"),
			K("keywords", ARRAY).el(STRING).d("(Stage 78) more words its search finds"),
			K("bench", STRING | OBJECT).of_(bench()).d("its bench, or its file's path"),
			K("tutorial", STRING | OBJECT | NUL).of_(tutorial()).d("its tutorial, its file's path, or none"),
			K("scene", STRING).words({ "prism", "tubes" }).d("(Stage 47) an optics scene, with no bench"),
			K("limits", OBJECT).of_(limits()).d("(Stage 214) what it keeps from view while it is open"),
			K("from", OBJECT).of_(level_ref()).d("(Stage 236) a copy's: the level it was made from"),
			K("kind", STRING).words({ "I", "R", "T", "S" }).d("(Stage 1174) a puzzle's kind: introduction, riddle, test, show-off"),
			K("section", STRING).d("(Stage 1174) a puzzle's section, by its id"),
			K("hints", ARRAY).el(STRING).d("(Stage 1174) a puzzle's hints, asked for one at a time (session Puzzle's help layer)"),
			K("explain", STRING).d("(Stage 1174) a puzzle's optional walk-through of its solution"),
			K("number", INTEGER | STRING).d("(Stage 1365) a puzzle's walk-through label: its heading's number in docs/roadmap/PUZZLE_WALKTHROUGHS.md; (Stage 1470) or its digits and one lower-case letter, \"19a\"; (Stage 1648) not shown: the screen numbers a puzzle by its place in the list"),
		} };
	static const Object section{ .name = "a section of the puzzles",
		.keys = {
			K("id", STRING).req().d("its name"),
			K("title", STRING).req().d("its title: its lesson"),
			K("summary", STRING).d("the short summary at its end"),
			K("explain", STRING).d("the longer explanation, if wanted"),
		} };
	static const Object o{ .name = "the experiments' catalogue",
		.keys = {
			K("format", STRING).req().words({ "chem-experiments/1" }).d("the format"),
			K("note", STRING).d(NOTE),
			K("sections", ARRAY).el(OBJECT).of_(section).d("(Stage 1174) the puzzles' sections, in the journey's order"),
			K("experiments", ARRAY).req().el(OBJECT).of_(entry).d("the experiments, in the list's order"),
			K("models", ARRAY).el(STRING).d("(Stage 1207) the models installed beside the official, each its chem-model/1 manifest's path"),
		},
		.doc = "chem-experiments/1 (GAME_SPEC §13.7)" };
	return o;
}

// (Stage 223, GAME_SPEC §20) the declared simplifications, each with what it touches (lab::trust)
const Object &simplifications() {
	static const Object entry{ .name = "a simplification",
		.keys = {
			K("id", STRING).req().d("its name"),
			K("about", STRING).req().words({ "model", "picture", "instrument" }).d("what the lab computes, what the optical pass draws, or what an instrument reads"),
			K("touches", ARRAY).req().el(STRING | ARRAY).d("the facts of an experiment it touches, any of them (a list: all of those): all, species:<id>, reaction:<id>, kind:<kind>, glassware:<id>, phase:<phase>, tube, sides, scene:<name>"),
			K("text", STRING).req().d("the simplification, as GAME_SPEC §20 says it"),
			K("error", STRING).req().d("the size of its error, where it is known"),
		} };
	static const Object o{ .name = "the declared simplifications",
		.keys = {
			K("format", STRING).req().words({ "chem-simplifications/1" }).d("the format"),
			K("note", STRING).d(NOTE),
			K("simplifications", ARRAY).req().el(OBJECT).of_(entry).d("GAME_SPEC §20's rows, in its order"),
		},
		.doc = "chem-simplifications/1 (GAME_SPEC §20; Stage 223)" };
	return o;
}

// (Stage 246, GAME_SPEC §13.1 Supplies) what each thing in the cabinet is and how it is used (lab/about.hpp)
const Object &about() {
	static const Object entry{ .name = "a thing's description",
		.keys = {
			K("of", STRING).req().d("what it describes: kind:<kind> (an item's kind, a signal part's, tubing, condenser, lamp) or glassware:<id>"),
			K("text", STRING).req().d("what it is and how it is used, for a reader"),
		} };
	static const Object o{ .name = "the cabinet's descriptions",
		.keys = {
			K("format", STRING).req().words({ "chem-about/1" }).d("the format"),
			K("note", STRING).d(NOTE),
			K("about", ARRAY).req().el(OBJECT).of_(entry).d("each thing's description"),
		},
		.doc = "chem-about/1 (GAME_SPEC §13.1 Supplies; Stage 246)" };
	return o;
}

// (Stage 269, GAME_SPEC §13.19) the physics knobs' catalogue (lab/knobs.hpp)
const Object &knobs_catalogue() {
	static const Object entry{ .name = "a knob",
		.keys = {
			K("id", STRING).req().d("its id, as a bench's knobs name it"),
			K("code", STRING).req().d("its code in the design's catalogue (docs/roadmap/FEATURE_KNOBS.md)"),
			K("kind", STRING).req().words({ "process", "model", "observation" }).d("what it changes: a rate, what a state means, what is read"),
			K("when", STRING).req().words({ "anytime", "warns", "open", "build" }).d("when it may change: any time; any time, a warning naming each vessel whose temperature it moves (Stage 370); while no vessel is sealed; as a bench is built"),
			K("acts_on", STRING).req().d("the kind of item it acts on"),
			K("label", STRING).req().d("its name on the screen"),
			K("off", STRING).req().d("what off means: its ideal limit"),
		} };
	static const Object preset{ .name = "a preset",
		.keys = {
			K("id", STRING).req().d("(Stage 271) its id, as the command `preset` names it"),
			K("label", STRING).req().d("its name on the screen"),
			K("for", STRING).req().d("what it is for"),
			K("off", ARRAY).req().el(STRING).d("the knobs it sets off, by their ids"),
			K("note", STRING).d("what the design adds to it later (docs/roadmap/research/R5_knobs.md §5)"),
		} };
	static const Object o{ .name = "the physics knobs",
		.keys = {
			K("format", STRING).req().words({ "chem-knobs/1" }).d("the format"),
			K("note", STRING).d(NOTE),
			K("knobs", ARRAY).req().el(OBJECT).of_(entry).d("each knob, in the lab's order"),
			K("presets", ARRAY).el(OBJECT).of_(preset).d("(Stage 271) knobs set off together"),
		},
		.doc = "chem-knobs/1 (GAME_SPEC §13.19; Stage 269)" };
	return o;
}

// (Stage 273, GAME_SPEC §13.18) the colour names' reference colours (lab/colour_names.hpp; tools/colour_names.py writes it)
const Object &colour_names() {
	static const Object block{ .name = "an ISCC-NBS block",
		.keys = {
			K("n", INTEGER).req().d("its number in the system"),
			K("name", STRING).req().d("its Level 3 name (Kelly 1958)"),
			K("level2", STRING).req().d("its Level 2 name (NBS SP 440): what a colour nearest it is called"),
			K("xyz", ARRAY).req().el(NUMBER).len(3).d("its centroid as CIE XYZ under D65, the white's Y 1"),
		} };
	static const Object o{ .name = "the colour names",
		.keys = {
			K("format", STRING).req().words({ "chem-colour-names/1" }).d("the format"),
			K("note", STRING).d(NOTE),
			K("level2", ARRAY).req().el(STRING).d("the 29 Level 2 names, in SP 440's order"),
			K("blocks", ARRAY).req().el(OBJECT).of_(block).d("the 267 Level 3 blocks"),
		},
		.doc = "chem-colour-names/1 (GAME_SPEC §13.18; Stage 273)" };
	return o;
}

// (Stage 1152, GAME_SPEC §13.18) the lights' colour names' areas (lab/colour_names.hpp, `light_name`)
const Object &light_names() {
	static const Object boundary{ .name = "a hue boundary",
		.keys = {
			K("name", STRING).req().d("the hue of the area counterclockwise of it about the illuminant"),
			K("xy", ARRAY).req().el(ARRAY).d("its points from the central region out, each [x, y] of CIE 1931"),
		} };
	static const Object o{ .name = "the light names",
		.keys = {
			K("format", STRING).req().words({ "chem-light-names/1" }).d("the format"),
			K("note", STRING).d(NOTE),
			K("illuminant", ARRAY).req().el(NUMBER).len(2).d("CIE illuminant C's x and y, the boundaries' centre"),
			K("boundaries", ARRAY).req().el(OBJECT).of_(boundary).d("the 19 hues' boundaries"),
			K("neutral", ARRAY).req().el(ARRAY).d("the area with no name, [x, y] points"),
			K("pinks", ARRAY).req().el(ARRAY).d("the reddish hues of reduced saturation, [x, y] points"),
		},
		.doc = "chem-light-names/1 (GAME_SPEC §13.18; Stage 1152)" };
	return o;
}

// (Stage 1622, GAME_SPEC §13.27) the named mixtures (lab/mixtures.hpp: `read` refuses a row with no source, fewer than two components
// or a component the table lacks)
const Object &mixtures() {
	static const Object component{ .name = "a component of a mixture",
		.keys = {
			K("species", STRING).req().d("a species id of the table"),
			K("part", STRING).req().words({ "solvent", "solute", "gas" }).d("what it is in the blend"),
		} };
	static const Object fraction{ .name = "a stated fraction",
		.keys = {
			K("species", STRING).req().d("a component's species id"),
			K("x", NUMBER).req().d("its mole fraction as the source states it"),
			K("tolerance", NUMBER).req().d("how far a vessel's share of it may lie from the row's, relative to the row's (a stated choice)"),
		} };
	static const Object omitted{ .name = "a constituent left out",
		.keys = {
			K("constituent", STRING).req().d("the source's name for it"),
			K("x", NUMBER).req().d("its mole fraction as the source states it"),
		} };
	static const Object proportions{ .name = "a mixture's proportions",
		.keys = {
			K("solute", STRING).d("a solution's named solute, a component's species id"),
			K("basis", STRING).words({ "mass_fraction", "molality" }).d("a solution's range is of the solute's mass over the solution's, or of its mol per kg of solvent"),
			K("min", NUMBER).d("a solution's lower end, where the source states one"),
			K("max", NUMBER).d("a solution's upper end, where the source states one"),
			K("fractions", ARRAY).el(OBJECT).of_(fraction).d("a gas's components' mole fractions"),
			K("omitted", ARRAY).el(OBJECT).of_(omitted).d("the source's other constituents, left out of the components"),
			K("ignore", ARRAY).el(STRING).d("a gas's species not counted (the dry basis)"),
			K("ignored_at_most", NUMBER).d("the most of a gas's moles the ignored species may be: above it the gas is that species' (mostly steam is steam, not air), a stated choice"),
			K("foreign", NUMBER).d("the most of a gas, or of a solution's dissolved mass, that is none of the row's (a stated choice)"),
			K("total", NUMBER).d("a gas's, required of a gas row: the source's own sum of its fractions and the omitted, which they add to within 1e-6 (a row that does not is refused when the game starts)"),
		} };
	static const Object row{ .name = "a mixture",
		.keys = {
			K("id", STRING).req().d("its slug: no species' id, no other mixture's"),
			K("everyday", STRING).d("its everyday name"),
			K("scientific", STRING).req().d("its scientific name"),
			K("kind", STRING).req().words({ "solution", "gas" }).d("its recognizer's shape"),
			K("components", ARRAY).req().el(OBJECT).of_(component).d("two or more, each a species of the table"),
			K("proportions", OBJECT).req().of_(proportions).d("how the blend is made, by its kind"),
			K("source", ARRAY).req().el(STRING).d("the works of data/references.json it stands on"),
			K("rule", STRING).req().d("the definition in a line, as the source states it"),
		} };
	static const Object o{ .name = "the mixtures",
		.keys = {
			K("format", STRING).req().words({ "chem-mixtures/1" }).d("the format"),
			K("note", STRING).d(NOTE),
			K("mixtures", ARRAY).req().el(OBJECT).of_(row).d("the named blends"),
		},
		.doc = "chem-mixtures/1 (GAME_SPEC §13.27; Stage 1622)" };
	return o;
}

// (Stage 229, GAME_SPEC §13.7) each experiment's time at a person's pace (lab/times.hpp)
const Object &times() {
	static const Object time{ .name = "an experiment's time",
		.keys = {
			K("screen_s", NUMBER).req().in(0, 1e7).u("s").d("the screen's seconds a person-paced run passed (its gestures, its waits at its tutorial's speeds)"),
			K("reading_s", NUMBER).req().in(0, 1e7).u("s").d("its cards read at a slow reader's pace (lab::READING_WORDS_PER_MINUTE)"),
			K("minutes", INTEGER).req().in(1, 1e6).u("min").d("the whole, in minutes: what the list and the trust page say"),
		} };
	static const Object by_id{ .name = "times by experiment", .free = OBJECT, .free_of = &time, .doc = "an experiment's id: its time" };
	static const Object o{ .name = "each experiment's time",
		.keys = {
			K("format", STRING).req().words({ "chem-times/1" }).d("the format"),
			K("note", STRING).d(NOTE),
			K("experiments", OBJECT).req().of_(by_id).d("each experiment's, by its id (chem_tool verify --times)"),
		},
		.doc = "chem-times/1 (GAME_SPEC §13.7; Stage 229)" };
	return o;
}

// (Stage 526, GAME_SPEC §12.8 Nothing changes at once) what is declared to change at once (lab/smooth.hpp)
const Object &smooth() {
	static const Object cause{ .name = "a cause excluded",
		.keys = {
			K("id", STRING).req().words({ "room_lights", "displays", "indicator_lamps" }).d("the cause, as the game knows it (lab::smooth_known_causes)"),
			K("what", STRING).req().d("what it is"),
			K("why", STRING).req().d("why what it changes may change at once"),
		} };
	static const Object o{ .name = "what changes at once",
		.keys = {
			K("format", STRING).req().words({ "chem-smooth/1" }).d("the format"),
			K("note", STRING).d(NOTE),
			K("excluded", ARRAY).req().el(OBJECT).of_(cause).d("each cause excluded from SM1: rare, and by name"),
		},
		.doc = "chem-smooth/1 (GAME_SPEC §12.8; Stage 526)" };
	return o;
}

// (Stage 332, GAME_SPEC §13.7 Each reason's share) each reason's share of each experiment's report items (lab/shares.hpp)
const Object &shares() {
	static const Object player{ .name = "a player",
		.keys = {
			K("id", STRING).req().d("a knob's id, or a group's name (\"the rest\", \"heat\", ...)"),
			K("knobs", ARRAY).req().el(STRING).d("its knobs' ids (one, its own, for a knob alone)"),
		} };
	static const Object item{ .name = "an item measured",
		.keys = {
			K("label", STRING).req().d("the report item's label"),
			K("unit", STRING).req().d("its unit"),
			K("error", BOOL).req().d("its value the answer less the truth (false: the truth's value)"),
			K("relative", BOOL).req().d("its tolerance relative"),
			K("truth", NUMBER).req().in(-1e15, 1e15).d("the real lab's truth"),
			K("tolerance", NUMBER).req().in(0, 1e15).d("its tolerance, in its unit"),
			K("real", NUMBER).req().in(-1e15, 1e15).d("its value with every knob on, f(∅)"),
			K("ideal", NUMBER).req().in(-1e15, 1e15).d("its value with every reason off, f(P): the method's own"),
			K("shares", ARRAY).req().el(NUMBER).d("each player's share, in the players' order: real = ideal + their sum (D34)"),
		} };
	static const Object experiment{ .name = "an experiment's shares",
		.keys = {
			K("against", STRING).words({ "textbook", "pair" }).d("its reasons: the textbook preset's knobs, or its pair's own (none where it was not played)"),
			K("unmeasured", STRING).d("why it was not measured"),
			K("reasons", ARRAY).req().el(STRING).d("its reasons, knobs' ids"),
			K("subjects", ARRAY).req().el(STRING).d("left on: with one off alone, its tutorial does not play"),
			K("untouched", ARRAY).req().el(STRING).d("off alone, no item moved"),
			K("players", ARRAY).req().el(OBJECT).of_(player).d("the players, a knob or a group"),
			K("runs", INTEGER).req().in(0, 1e6).d("the strict runs it took"),
			K("items", ARRAY).req().el(OBJECT).of_(item).d("its items measured"),
		} };
	static const Object by_id{ .name = "shares by experiment", .free = OBJECT, .free_of = &experiment, .doc = "an experiment's id: its shares" };
	static const Object o{ .name = "each reason's share",
		.keys = {
			K("format", STRING).req().words({ "chem-shares/1" }).d("the format"),
			K("note", STRING).d(NOTE),
			K("experiments", OBJECT).req().of_(by_id).d("each experiment's, by its id (chem_tool shares --record)"),
		},
		.doc = "chem-shares/1 (GAME_SPEC §13.7; Stage 332)" };
	return o;
}

const Object &play() {
	static const Object step{ .name = "a play's step",
		.keys = {
			K("to", STRING | ARRAY).el(NUMBER).len(2).d("where the pointer goes: a thing on the screen, or [x, y]"),
			K("frames", INTEGER).d("the frames it takes"),
			K("button", STRING).words({ "click", "right", "down", "up" }).d("what the button does at its end"),
			K("mark", STRING).d("its frames' name"),
			K("do", OBJECT).of_(command()).d("(Stage 42) a lab command at its start"),
			K("zoom", NUMBER).d("the view zoomed by this each frame"),
			K("pan", ARRAY).el(NUMBER).len(2).d("(Stage 330) [dx, dy]: the view moved by these pixels of the screen each frame"),
			K("rest", BOOL).d("(Stage 187) its frames begin once the view is at rest, the frames before unmarked"),
			K("middle", BOOL).d("(Stage 537) with \"to\": the view moved until that thing is in its middle"),
			K("shot", STRING).d("a picture's name, at its end"),
			K("type", STRING).d("(Stage 58) text typed at its end"),
			K("key", STRING).words({ "tab", "backtab", "up", "down", "left", "right", "enter", "space", "menu", "escape", "backspace" }).d("(Stage 262) a key pressed at its end"),
			K("until", STRING).d("(Stage 262) the key pressed until the focus is on this name, in this group, or on a square it stands on"),
			K("arrows_to", STRING).d("(Stage 262) the arrows towards this name pressed until the focus is on it"),
			K("person", NUMBER).in(1, 1e6).u("s").d("(Stage 311) the tutorial open played as a person plays it, at most this many seconds of the screen"),
			K("to_wait", BOOL).d("(Stage 537) with \"person\": its seconds spent, the person goes on until they next wait on the lab"),
		} };
	static const Object o{ .name = "a play",
		.keys = {
			K("format", STRING).req().words({ "chem-play/1" }).d("the format"),
			K("note", STRING).d(NOTE),
			K("steps", ARRAY).req().el(OBJECT).of_(step).d("its steps"),
			K("whole_room", BOOL).d("(Stage 1769) the farthest zoom out is the room whole, not the level's bounds (Stage 1669): for a play whose records stand at the room's scales"),
		},
		.doc = "chem-play/1 (Stage 33): gestures as data, a frame at a time" };
	return o;
}

const Object &session() {
	// a script's command: a lab command, and a note printed before it
	static const Object scripted{ .name = "a session's command",
		.keys = { K("note", STRING).d("printed before it runs") },
		.variant = "do",
		.variants = command().variants };
	static const Object o{ .name = "a session",
		.keys = {
			K("format", STRING).req().words({ "chem-session/1" }).d("the format"),
			K("note", STRING).d(NOTE),
			K("bench", STRING).req().d("its bench's path, from the session's file"),
			K("script", ARRAY).req().el(OBJECT).of_(scripted).d("its commands, in order"),
		},
		.doc = "chem-session/1: a bench and the commands run on it" };
	return o;
}

// (Stage 1225, GAME_SPEC §4.1 "A model"; MODELS.md §6) the model a journal's labs are on, or a level was made with
const Object &model_named() {
	static const Object o{ .name = "a model",
		.keys = {
			K("id", STRING).req().d("its id (\"official\", \"dev\")"),
			K("version", STRING).req().d("its version: a date and a counter (\"2026.12.24.1\")"),
			K("hash", STRING).d("its identity: the SHA-256 of its files (none: any of that version)"),
		},
		.doc = "(Stage 1225) a model by its id, version and identity" };
	return o;
}

// (Stage 186, GAME_SPEC §13.9) the lab journal: its header, then a record a line (lab/journal.hpp)
const Object &journal() {
	static const Object o{ .name = "a journal's header",
		.keys = {
			K("format", STRING).req().words({ "chem-journal/1" }).d("the format"),
			K("build", STRING).req().d("the build that wrote it (a replay by another is advisory)"),
			K("tables", STRING).req().d("the hash of the tables its labs are on"),
			K("host", STRING).req().d("what recorded it: a host, chem_tool, a test"),
			K("arch", STRING).req().d("the machine's architecture"),
			K("player", STRING).d("(Stage 238) the player's name, as the settings give it (none: anonymous)"),
			K("engine", STRING).d("(Stage 1225) the engine that ran its labs, MAJOR.MINOR (none: an older journal, any)"),
			K("model", OBJECT).of_(model_named()).d("(Stage 1225) the model its labs are on (none: an older journal, the official model, any version)"),
		},
		.doc = "chem-journal/1 (Stage 186): everything done to a lab, a record a line after this header" };
	return o;
}

const Object &journal_record() {
	static const Object open{ .name = "open",
		.keys = {
			K("why", STRING).req().words({ "open", "load", "reset", "choose", "rollback" }).d("why the lab was placed"),
			K("ticks", UNSIGNED).req().d("its clock"),
			K("save", STRING).req().d("its save (chem-save/2), as text"),
			K("digest", STRING).req().d("its digest"),
		} };
	static const Object cmd{ .name = "cmd",
		.keys = {
			K("do", OBJECT).d("the command (any object: a refused one may be of no format)"),
			K("text", STRING).d("the command as given, where it was not JSON"),
			K("ok", BOOL).req().d("whether it ran"),
			K("reason", STRING).d("where refused, its reason's id"),
			K("digest", STRING).d("the digest after it (where written: Journal::set_digest_every)"),
		} };
	static const Object run{ .name = "run",
		.keys = {
			K("ticks", UNSIGNED).req().d("the ticks run"),
			K("longest", INTEGER).req().d("the longest step, in ticks"),
			K("asked", UNSIGNED).d("the ticks asked, where steps were cut to them (none: whole steps)"),
			K("most", UNSIGNED).d("the most steps asked"),
			K("ring", BOOL).d("whether a ring stopped it"),
			K("until", ARRAY).el(OBJECT).of_(watch()).d("(Stage 404) what it watched for: it ended where they first all held"),
		} };
	static const Object adv{ .name = "adv", .keys = { K("steps", UNSIGNED).req().d("the steps that ran") } };
	static const Object pace{ .name = "pace", .keys = { K("step_ticks", INTEGER).req().d("the step's length set") } };
	static const Object guide{ .name = "guide", .keys = { K("limits", ARRAY).req().el(NUMBER).len(10).d("the guide's limits set (Lab::set_guide_limits)"),
		K("gas", NUMBER).d("(Stage 195) the share a gas may change by a step, where it was set (none: as built)") } };
	static const Object fail{ .name = "fail", .keys = { K("why", STRING).req().d("the invariant that failed: the lab took nothing more") } };
	static const Object frame_debt{ .name = "the screen's frame",
		.keys = {
			K("clock", NUMBER).req().d("the screen's clock, in seconds"),
			K("checkpointed", NUMBER).req().d("the screen's clock at the last checkpoint"),
			K("every", NUMBER).req().d("the screen's clock between checkpoints, in seconds"),
			K("owed", NUMBER).req().d("the ticks its frames owe the lab"),
			K("owed_speed", NUMBER).req().d("the speed they were owed at"),
		} };
	static const Object checkpoint{ .name = "checkpoint",
		.keys = {
			K("ticks", UNSIGNED).req().d("its clock"),
			K("save", STRING).req().d("the lab's save, as text"),
			K("digest", STRING).req().d("its digest"),
			K("screen", OBJECT).of_(screen_work()).d("(Stage 196) the screen's work (chem-screen/1), where a screen takes the checkpoint"),
			K("frame", OBJECT).of_(frame_debt).d("(Stage 200) the screen's clock and what its frames owe, where a screen takes the checkpoint"),
		} };
	static const Object mark{ .name = "mark",
		.keys = {
			K("digest", STRING).req().d("the lab's digest"),
			K("save_sha256", STRING).req().d("its save's SHA-256"),
			K("by", STRING).d("(Stage 205) \"submit\": the notebook's press made it (a replaying screen makes it itself)"),
		} };
	// (Stage 200) the screen's layer: an input, frames, the screen's work where a screen replay begins
	static const Object in{ .name = "in",
		.keys = {
			K("p", ARRAY).el(NUMBER).len(4).d("the pointer: x, y, whether its button is down (1), the keys held with it (Ui::Mod), and bit 32 where the press came from the keys (Stage 1745: MOD_KEYS, beside MOD_SCREEN 16)"),
			K("k", ARRAY).el(NUMBER).len(2).d("a key (Ui::Key) and its code point"),
			K("z", ARRAY).el(NUMBER).len(3).d("the view zoomed: about x, y, by a factor"),
			K("v", ARRAY).el(NUMBER).len(2).d("the view moved by a hand: dx, dy"),
			K("o", ARRAY).el(NUMBER).d("the view back to the experiment's first view: what is placed, fitted (no numbers; Stage 290: until then, the room whole)"),
			K("w", ARRAY).el(NUMBER).d("(Stage 290) the view seen whole again (no numbers)"),
			K("h", ARRAY).el(NUMBER).len(1).u("s").d("(Stage 1326) a jump's hand rested where it is, the lab standing (Ui::hand_rests): a booknote rested on opens"),
		} };
	static const Object f{ .name = "f",
		.keys = { K("s", ARRAY).req().el(NUMBER).d("frames, three numbers a run of equal ones: the length in seconds, how many, the ticks a frame cut short ran (-1: not cut)") } };
	static const Object screen{ .name = "screen",
		.keys = {
			K("screen", OBJECT).req().of_(screen_work()).d("the screen's work as it stands (chem-screen/1)"),
			K("frame", OBJECT).of_(frame_debt).d("the screen's clock and what its frames owe"),
		} };
	static const Object o{ .name = "a journal's record",
		.variant = "r",
		.variants = {
			{ "open", &open },
			{ "cmd", &cmd },
			{ "run", &run },
			{ "adv", &adv },
			{ "pace", &pace },
			{ "guide", &guide },
			{ "fail", &fail },
			{ "checkpoint", &checkpoint },
			{ "mark", &mark },
			{ "in", &in },
			{ "f", &f },
			{ "screen", &screen },
		},
		.doc = "a record of chem-journal/1 (Stage 186; the screen's layer, Stage 200), its kind in r" };
	return o;
}

// (Stage 196, GAME_SPEC §13.9) the screen's work, and a resume point (ui_resume.cpp)
const Object &screen_work() {
	static const Object result{ .name = "a result's reading",
		.keys = {
			K("start", NUMBER).d("as the run began"),
			K("least", NUMBER).d("its least while it ran"),
			K("most", NUMBER).d("its most"),
		} };
	static const Object tutorial_state{ .name = "where the tutorial stands",
		.keys = {
			K("state", STRING).req().words({ "running", "complete", "failed" }).d("running, complete or failed"),
			K("step", UNSIGNED).req().d("its step, from 0"),
			K("steps", UNSIGNED).req().d("its steps (a state of another tutorial is refused)"),
			K("began", INTEGER).req().d("when its step began, on the lab's clock (below 0: not yet followed)"),
			K("results", ARRAY).req().el(OBJECT).of_(result).d("each result's readings"),
			K("failure", STRING).d("why it failed"),
		} };
	static const Object check{ .name = "a report item's check",
		.keys = {
			K("done", BOOL).req().d("checked"),
			K("within", BOOL).req().d("within its tolerance"),
			K("truth", NUMBER).req().d("the truth it was checked against"),
			K("yours", NUMBER).req().d("the answer as read"),
			K("why", STRING).d("why it was not within"),
			K("held", ARRAY).el(BOOL).d("a choice item's choices that hold"),
		} };
	static const Object report{ .name = "the report",
		.keys = {
			K("answers", ARRAY).req().el(STRING).d("each item's answer as typed"),
			K("guesses", ARRAY).req().el(STRING).d("each item's prediction as typed"),
			K("predictions", ARRAY).req().el(NUMBER | NUL).d("each prediction made (none: not made)"),
			K("checks", ARRAY).req().el(OBJECT).of_(check).d("each item as checked"),
		} };
	static const Object plot{ .name = "the plot",
		.keys = {
			K("x", STRING).req().d("its x: a label, or \"\" for the time"),
			K("y", STRING).req().d("its y: a label"),
			K("x_transform", STRING).req().words({ "plain", "log", "inverse" }).d("x's transform"),
			K("y_transform", STRING).req().words({ "plain", "log", "inverse" }).d("y's transform"),
			K("fit", BOOL).req().d("the fitted line shown"),
		} };
	static const Object note{ .name = "the notebook's write row",
		.keys = { K("label", STRING).req().d("its label as typed"), K("value", STRING).req().d("its value as typed") } };
	static const Object calculator{ .name = "the calculator",
		.keys = {
			K("kind", INTEGER).req().d("what it works out"),
			K("reaction", INTEGER).req().d("the reaction chosen"),
			K("fields", ARRAY).req().el(STRING).len(8).d("its fields as typed"),
		} };
	static const Object view{ .name = "the room's view",
		.keys = { K("scale", NUMBER).req().d("its zoom"), K("x", NUMBER).req().d("where the room's corner is"), K("y", NUMBER).req().d("and its y") } };
	static const Object panels{ .name = "the panels",
		.keys = {
			K("notebook", BOOL).req().d("the notebook's open"),
			K("tab", INTEGER).req().d("its tab"),
			K("notices", BOOL).req().d("the notices' open"),
			K("hear", ARRAY).req().el(BOOL).len(4).d("the notices' levels heard"),
			K("cabinet_tab", STRING).words({ "all", "glass", "materials", "acids", "bases", "heat", "instruments", "parts" }).d("(Stage 241) the cabinet's tab (none: all)"),
			K("cabinet_from", UNSIGNED).d("(Stage 200) the cabinet's first row shown, in its tab"),
			K("storage_from", UNSIGNED).d("(Stage 200) Storage's first slot shown"),
			K("supplies_query", STRING).d("(Stage 200) the cabinet's search, as typed"),
			K("storage_query", STRING).d("(Stage 200) Storage's search, as typed"),
		} };
	static const Object held{ .name = "a vessel a command named",
		.keys = {
			K("item", STRING).req().d("its id"),
			K("before_g", NUMBER).req().u("g").d("what it held before the command, its wall not counted"),
			K("after_g", NUMBER).req().u("g").d("and after"),
			K("before_ml", NUMBER).req().u("mL").d("its liquid before"),
			K("after_ml", NUMBER).req().u("mL").d("and after"),
			K("what", STRING).d("the species it held most of (not a gas), before"),
		} };
	static const Object step{ .name = "a step of the procedure",
		.keys = {
			K("ticks", INTEGER).req().d("the lab's clock as it ran"),
			K("until", INTEGER).d("the last's, where like commands in a row are kept as one"),
			K("count", UNSIGNED).d("how many, so kept"),
			K("command", OBJECT).req().d("the command as given (any object: a refused one may be of no format)"),
			K("ok", BOOL).req().d("whether it ran"),
			K("reason", STRING).d("why it was refused, in English"),
			K("held", ARRAY).el(OBJECT).of_(held).d("the vessels it named where matter moves, before and after"),
		} };
	static const Object level{ .name = "the level shown",
		.keys = {
			K("id", STRING).req().d("its id"),
			K("title", STRING).req().d("its title"),
			K("sha256", STRING).req().d("its identity, made from the bench and tutorial beside it (lab/level.hpp)"),
			K("from", OBJECT).of_(level_ref()).d("a copy's: the level it was made from"),
		} };
	static const Object o{ .name = "the screen's work",
		.keys = {
			K("format", STRING).req().words({ "chem-screen/1" }).d("the format"),
			K("bench", STRING).req().d("the bench a reset opens again, as text"),
			K("tutorial", STRING).d("its tutorial, as text (none: no tutorial)"),
			K("tutorial_state", OBJECT).of_(tutorial_state).d("where its tutorial stands"),
			K("strict", BOOL).d("the tutorial's switch"),
			K("report", OBJECT).req().of_(report).d("the report"),
			K("plot", OBJECT).req().of_(plot).d("the notebook's plot"),
			K("note", OBJECT).req().of_(note).d("the notebook's write row"),
			K("calculator", OBJECT).req().of_(calculator).d("the calculator"),
			K("speed", NUMBER).req().d("the clock's speed"),
			K("paused", BOOL).req().d("the clock paused"),
			K("check_every_step", BOOL).req().d("every step checked"),
			K("ideal_shown", BOOL).d("(Stage 300, §13.20) a pair's ideal lab drawn (none: the real lab)"),
			K("sides_shown", BOOL).d("(Stage 301, §13.20) a pair's two labs side by side (none: one, the lab drawn)"),
			K("view", OBJECT).req().of_(view).d("the room's view"),
			K("panels", OBJECT).req().of_(panels).d("the panels open"),
			K("selection", ARRAY).el(STRING).d("(Stage 200) the items chosen, by id, in order: the last is the one selected"),
			K("procedure", ARRAY).el(OBJECT).of_(step).d("(Stage 205) what was done to the lab, as the lab report's procedure is written from it"),
			K("level", OBJECT).of_(level).d("(Stage 236) the level these files are, where one is open"),
		},
		.doc = "chem-screen/1 (Stage 196): what a student did on the screen and nowhere in the lab" };
	return o;
}

const Object &lab_failure() {
	static const Object o{ .name = "an invariant's failure",
		.keys = {
			K("invariant", STRING).req().d("its id in GAME_SPEC §18's catalogue (\"C2\", \"WP1\"; \"\" where the text names none)"),
			K("message", STRING).req().d("the readout's message"),
			K("violation", STRING).req().d("the check's own text"),
			K("step", INTEGER).req().d("the step that failed, as the checks count it"),
			K("ticks", INTEGER).req().d("the lab's clock then, in ticks"),
			K("cell", INTEGER).d("the cell the text names"),
			K("cell_name", STRING).d("that cell's name"),
			K("vessel", STRING).d("the vessel: the check's own, or the one whose cell or wall the text names"),
			K("name", STRING).d("its name in the catalogue (GAME_SPEC §18's words)"),
			K("species", ARRAY).el(STRING).d("the species the text names, by id"),
			K("from_ticks", INTEGER).req().d("the lab's clock as the failing step began"),
			K("seconds", NUMBER).req().d("the lab's clock then, in seconds"),
			K("journal", STRING).d("the screen's journal (chem-journal/1) from the open or checkpoint before its last 200 records: every command, run and hand's input, replayed to the failure"),
			K("before", STRING).d("the lab's save (chem-save/2) as the failing step began: it loads and fails on its next step"),
			K("before_command", STRING).d("where the step's start was not reached: the lab as the command whose steps failed began"),
			K("before_why", STRING).d("why there is no `before`"),
		},
		.doc = "(Stage 822) what stopped the lab: kept in a resume point and logged by the host" };
	return o;
}

const Object &resume_point() {
	static const Object o{ .name = "a resume point",
		.keys = {
			K("format", STRING).req().words({ "chem-resume/1" }).d("the format"),
			K("save", STRING).req().d("the lab's save (chem-save/2), as text"),
			K("screen", OBJECT).req().of_(screen_work()).d("the screen's work"),
			K("failure", OBJECT).of_(lab_failure()).d("(Stage 822) what stopped the lab, where an invariant failed (none: it runs)"),
		},
		.doc = "chem-resume/1 (Stage 196): where the game stands, the lab and the screen's work" };
	return o;
}

#undef COMPARES

// (Stage 238, GAME_SPEC §13.13) the player's preferences, as the host keeps them (its settings.json)
const Object &settings() {
	static const Object o{ .name = "the settings",
		.keys = {
			K("format", STRING).req().words({ "chem-settings/1" }).d("the format"),
			K("player", STRING).d("the player's name, in each journal's header (none: anonymous)"),
			K("threaded", BOOL).d("the lab's steps on a thread of their own"),
			K("governor", BOOL).d("the frame's ray budget held to its time"),
			K("journals", STRING).words({ "ask", "always", "never" }).d("a session's journal as the game closes: asked, always kept, never kept"),
			K("speak", BOOL).d("(Stage 262) the game reads aloud where the keyboard's focus comes, through the platform's text-to-speech"),
			K("volume", NUMBER).d("(Stage 715) the sound's volume, 0 to 1 (its gain the square)"),
			K("mute", BOOL).d("(Stage 715) the sound muted (M on the keyboard)"),
			K("minimised", STRING).words({ "ask", "pause", "run" }).d("(Stage 1124) the game when its window is minimised: asked (paused, then asked once shown again), paused, running on"),
			K("sleep_min", NUMBER).d("(Stage 1079) the minutes with no input before the game sleeps (0: never; Z on the keyboard: now)"),
			K("gas_aid", BOOL).d("(Stage 706) an aid: each gas an open mouth sends tinted, by a colour named as an aid's, not its own"),
			K("export_formats_off", ARRAY).el(STRING).d("the export's formats turned off (a format added later is on)"),
			K("folder", STRING).d("the host's: the folder last saved to"),
			K("replay_folders", ARRAY).el(STRING).d("(Stage 243) the folders of others' replays the library lists"),
		},
		.doc = "chem-settings/1 (Stage 238): the player's preferences, kept between runs" };
	return o;
}

const std::vector<std::pair<std::string, const Object *(*)()>> &all() {
	static const std::vector<std::pair<std::string, const Object *(*)()>> named = {
		{ "chem-bench/2", [] { return &bench(); } },
		{ "chem-tutorial/1", [] { return &tutorial(); } },
		{ "chem-experiments/1", [] { return &experiments(); } },
		{ "chem-simplifications/1", [] { return &simplifications(); } }, // (Stage 223)
		{ "chem-times/1", [] { return &times(); } }, // (Stage 229)
		{ "chem-shares/1", [] { return &shares(); } }, // (Stage 332)
		{ "chem-smooth/1", [] { return &smooth(); } }, // (Stage 526)
		{ "chem-about/1", [] { return &about(); } }, // (Stage 246)
		{ "chem-colour-names/1", [] { return &colour_names(); } }, // (Stage 273)
		{ "chem-light-names/1", [] { return &light_names(); } }, // (Stage 1152)
		{ "chem-mixtures/1", [] { return &mixtures(); } }, // (Stage 1622)
		{ "chem-knobs/1", [] { return &knobs_catalogue(); } }, // (Stage 269)
		{ "chem-play/1", [] { return &play(); } },
		{ "chem-session/1", [] { return &session(); } },
		{ "command", [] { return &command(); } },
		{ "chem-journal/1", [] { return &journal(); } }, // (Stage 186)
		{ "chem-journal-record", [] { return &journal_record(); } },
		{ "chem-screen/1", [] { return &screen_work(); } }, // (Stage 196)
		{ "chem-resume/1", [] { return &resume_point(); } },
		{ "chem-settings/1", [] { return &settings(); } }, // (Stage 238)
		{ "chem-save/2", [] { return &state::save_format(); } }, // (Stage 177) made from the state's records
	};
	return named;
}

} // namespace

const Object *table(std::string_view name) {
	if (name == "chem-bench/1") {
		return &bench();
	}
	for (const auto &[n, f] : all()) {
		if (n == name) {
			return f();
		}
	}
	return nullptr;
}

std::vector<std::string> table_names() {
	std::vector<std::string> names;
	for (const auto &[n, f] : all()) {
		names.push_back(n);
	}
	return names;
}

} // namespace lab::schema
