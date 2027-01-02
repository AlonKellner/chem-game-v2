#include "chem/thermo.hpp"
#include "lab/conditions.hpp"
#include "lab/colour_names.hpp"
#include "chem/math.hpp"
#include "lab/flame.hpp"
#include "kinds.hpp"

#include "chem/optics.hpp"
#include "chem/species.hpp"
#include "lab/glassware.hpp"
#include "lab/tables.hpp"

#include <algorithm>
#include <cctype>
#include <string_view>
#include <cmath>
#include <cstdio>

namespace lab {

namespace {

// (Stage 302, GAME_SPEC §13.20 Where the heat went) a spirit burner's account of its heat, kJ
bool heat_account(const std::string &what) {
	return what == "released_kj" || what == "vessel_kj" || what == "plume_kj" || what == "light_kj";
}

// (Stage 546, GAME_SPEC §13 analytical ultracentrifuge) what is read of its scan, mm: its cursor's radius, a boundary's
// middle and its spread
bool scanned(const std::string &what) {
	return what == "scan_mm" || what == "front_mm" || what == "spread_mm";
}

// (Stage 558) what a device shows on its display: how it is named, its unit and how it is written
struct Display {
	const char *what, *name, *unit, *format;
};
const Display *display(const std::string &what) {
	static const Display ALL[] = {
		{ "nd", "refractive index", "", "nD %.4f" }, // (Stage 474)
		{ "g_cm3", "density", "g/cm3", "%.4f g/cm3" },
		{ "meter_c", "sample's temperature", "C", "%.1f C" },
		{ "sample_ml", "sample", "mL", "%.2f mL" },
		{ "rpm", "speed", "rpm", "%.0f rpm" }, // (Stage 468)
		{ "rcf", "pull, in gravities", "x g", "%.0f x g" },
	};
	const auto *d = std::find_if(std::begin(ALL), std::end(ALL), [&what](const Display &x) { return what == x.what; });
	return d != std::end(ALL) ? d : nullptr;
}

bool fixed(const std::string &what) {
	return what == "celsius" || what == "gas_ml" || what == "condensed_ml" || what == "liquid_ml" || what == "free_ml" || what == "solid_ml" || what == "mass_g" || what == "kpa" || what == "valve" || what == "collar" ||
			what == "lungs" || what == "eyes" || what == "body" || what == "hands" || what == "caution" || // (Stage 1550, 1874) the person's bars
			what == "square_x" || what == "square_y" || // (Stage 1550) where a vessel stands
			what == "on_mark" || what == "in_hand" || what == "worn_throughout" || what == "worn" || // (Stage 1559) a vessel stands on a mark; a thing in the hand
			what == "fill" || what == "met" || what == "ph" || what == "us_cm" || what == "bubbles_cm" || what == "reads_g" || what == "mark_off_ml" || what == "scale_ml" || what == "tap" ||
			what == "absorbance" || what == "nm" || what == "holder" || what == "suspended" || what == "cloud_ml" || what == "boundary_ml" || what == "drops_mm" || what == "plunger_ml" || what == "reading_c" || what == "hand_n" || what == "locked" ||
			what == "flame_umol" || what == "tubes" || what == "liquids" || what == "rise_mm" || what == "column_mm" || what == "head_mm" || what == "volts" || what == "amps" || what == "set_volts" || what == "set_amps" || what == "lightness" || what == "absorbance_at" || what == "colour" || what == "labelled" ||
			heat_account(what) || scanned(what);
}

bool is_gas(const chem::SpeciesTable &table, const std::string &species) {
	const chem::SpeciesId s = table.find(species);
	return table.has(s) && table.species(s).phase == chem::Phase::Gas;
}

// the species' share of the item's gas, by amount
double gas_share(const ItemView &v, const std::string &species) {
	double all = 0.0, mine = 0.0;
	for (const SubstanceView &s : v.contents) {
		if (s.phase == 'g' && !s.wall) {
			all += s.mol;
			mine += s.species == species ? s.mol : 0.0;
		}
	}
	return all > 0.0 ? mine / all : 0.0;
}

std::string fmt(const char *format, double v) {
	char buffer[64];
	std::snprintf(buffer, sizeof buffer, format, v);
	return buffer;
}

std::string grouped(double v) {
	const auto n = static_cast<int64_t>(std::llround(v));
	std::string digits = std::to_string(n < 0 ? -n : n), out;
	for (size_t i = 0; i < digits.size(); ++i) {
		if (i > 0 && (digits.size() - i) % 3 == 0) {
			out += ',';
		}
		out += digits[i];
	}
	return n < 0 ? "-" + out : out;
}

// "H2O(l)": as the readout names a species
std::string species_name(const chem::SpeciesTable &table, const std::string &id) {
	const chem::SpeciesId s = table.find(id);
	if (!table.has(s)) {
		return id;
	}
	const chem::SpeciesDef &def = table.species(s);
	const char *phase = def.phase == chem::Phase::Gas ? "g" : def.phase == chem::Phase::Liquid ? "l" : def.phase == chem::Phase::Aqueous ? "aq" : "s";
	return chem::written(def.formula) + "(" + phase + ")";
}

// (Stage 63) a retired formula unit (copper sulfate, the acid, ...) read from what an item holds, which is its ions:
// as many of it as the item's dissolved matter makes (chem::formula_units: each element's, and the hydrogen ions').
// false for any other species.
bool unit_mol(const chem::SpeciesTable &table, const std::vector<SubstanceView> &contents, const std::string &species, double &mol) {
	const chem::SpeciesId id = table.find(species);
	if (!table.has(id) || !table.species(id).retired) {
		return false;
	}
	std::vector<std::pair<chem::SpeciesId, double>> dissolved;
	for (const SubstanceView &s : contents) {
		if (s.phase == 'a') {
			dissolved.emplace_back(table.find(s.species), s.mol);
		}
	}
	mol = chem::formula_units(table, dissolved, id);
	return true;
}

// (Stage 148) the table an item of a view is read by: the one it names, else its view's (lab/tables.hpp)
const chem::SpeciesTable &table_of_item(const LabView &view, const ItemView &v) {
	return table_of(v.table != nullptr ? v.table : view.table);
}

// (Stage 773, GAME_SPEC §11 A wet solid holds its liquid) the liquid V's paper, its residue's pores or a settled bed keep
// when drained: a frit's cake its pores as far as the pump leaves them full (pores_ml, cake_saturation); a paper's all of
// them; a cup with no paper its bed's (pores_ml). `drained` and `free_ml` (Stage 1345) read this one figure
double kept_ml(const ItemView &v) {
	const glass::Vessel *g = v.kind == "vessel" && !v.glassware.empty() ? glass::find(v.glassware, v.nominal_ml) : nullptr;
	const double sucked = (g != nullptr ? g->holds_ml : 0.0) + v.pores_ml;
	return g != nullptr && g->frit_area > 0.0 ? sucked : std::max(g != nullptr ? g->drained_ml(v.solid_ml) : 0.0, sucked);
}
// (Stage 773) a drop at a drained funnel's tip, over what it keeps
constexpr double DRAINED_DROP_ML = 0.1;

} // namespace

double mol_of(const std::vector<SubstanceView> &contents, const std::string &species, const chem::SpeciesTable *table) {
	if (double mol = 0.0; unit_mol(table_of(table), contents, species, mol)) {
		return mol;
	}
	double mol = 0.0;
	for (const SubstanceView &s : contents) {
		mol += s.species == species && !s.wall ? s.mol : 0.0; // (Stage 441: what its walls hold, dew or crystals, is not in it)
	}
	return mol;
}

const ItemView *item_of(const LabView &view, const std::string &id) {
	for (const ItemView &v : view.items) {
		if (v.id == id) {
			return &v;
		}
	}
	return nullptr;
}

double grams(const ItemView &v, const std::string &species) {
	const chem::SpeciesTable &table = table_of(v.table); // (Stage 148)
	if (double mol = 0.0; unit_mol(table, v.contents, species, mol)) {
		return mol * static_cast<double>(table.molar_mass_ug(table.find(species))) * 1e-6;
	}
	double g = 0.0;
	for (const SubstanceView &s : v.contents) {
		if (s.species == species && !s.wall) { // (Stage 441: what its walls hold is not in it)
			g += s.g;
		}
	}
	return g;
}

double grams_in(const ItemView &v, const std::string &part, const std::string &species) {
	if (part.empty()) {
		return grams(v, species);
	}
	ItemView of; // (a tap's sink or drain read as a vessel's contents are: its species by name, a dissolved one as a unit's)
	of.table = v.table;
	of.contents = part == "sink" ? v.sink_contents : v.drain_contents;
	return grams(of, species);
}

double grams_on_walls(const ItemView &v, const std::string &species) {
	double g = 0.0;
	for (const SubstanceView &s : v.contents) {
		g += s.species == species && s.wall ? s.g : 0.0;
	}
	return g;
}

const SubstanceView *substance(const ItemView &v, const std::string &species) {
	for (const SubstanceView &s : v.contents) {
		if (s.species == species && !s.wall) { // (Stage 441)
			return &s;
		}
	}
	return nullptr;
}

double purity(const ItemView &v, const std::string &species) {
	if (is_gas(table_of(v.table), species)) {
		return gas_share(v, species);
	}
	double all = 0.0; // the solids and liquids, by mass, the walls not counted
	for (const SubstanceView &s : v.contents) {
		if (!s.wall && s.phase != 'g') {
			all += s.g;
		}
	}
	return all > 0.0 ? grams(v, species) / all : 0.0;
}

double solid_share(const ItemView &v, const std::string &species) {
	double all = 0.0, own = 0.0; // (Stage 1802) the walls not counted
	for (const SubstanceView &s : v.contents) {
		if (!s.wall && s.phase == 's') {
			all += s.g;
			own += s.species == species ? s.g : 0.0;
		}
	}
	return all > 0.0 ? own / all : 0.0;
}

std::optional<double> measure(const LabView &view, const Quantity &q) {
	// (Stage 1550, GAME_SPEC §13.24) the person's four bars. They are the PERSON's, not any item's, so the quantity
	// names no item and whatever item a goal is judged on is ignored here. Each is 1 whole and 0 gone.
	if (q.what == "lungs") {
		return view.lungs;
	}
	if (q.what == "eyes") {
		return view.eyes;
	}
	if (q.what == "body") {
		return view.body;
	}
	if (q.what == "hands") {
		return view.hands;
	}
	if (q.what == "caution") { // (Stage 1874)
		return view.caution;
	}
	// (Stage 1550) where a vessel STANDS, so a goal can ask for it at a marked place. Nothing is read unless it stands
	// on the bench: not in the cabinet, the outbox or the trash, not on another's mouth, and not standing in one.
	// (Stage 1559) nor in the hand: the screen tells the lab of a carry (`lift`, `set_down`), so a vessel carried reads
	// nothing, never the square it is held over. A goal asking for a mark is therefore not met by carrying a cup across
	// it, and is met once it is put down; a goal's for_s then times the standing.
	if (q.what == "square_x" || q.what == "square_y") {
		for (const ItemView &i : view.items) {
			if (i.id == q.item) {
				if (i.place != "bench" || i.col < 0 || i.row < 0 || i.in_hand) { // (Stage 1559: nor what is in the hand)
					return std::nullopt;
				}
				return static_cast<double>(q.what == "square_x" ? i.col : i.row);
			}
		}
		return std::nullopt;
	}
	// (Stage 1559, GAME_SPEC §13.24) a thing in the person's hand, as the screen tells the lab (lift, set_down): 1 or 0
	if (q.what == "in_hand") {
		for (const ItemView &i : view.items) {
			if (i.id == q.item) {
				return i.in_hand ? 1.0 : 0.0;
			}
		}
		return std::nullopt;
	}
	// (Stage 1713) the piece `measure` names is on the person now: 1 or 0 (a goal that reads what is worn)
	if (q.what == "worn") {
		return std::find(view.worn.begin(), view.worn.end(), q.measure) != view.worn.end() ? 1.0 : 0.0;
	}
	// (Stage 1708) the piece `measure` names worn through the item's last hazardous hold (lab_items.cpp's, from the view)
	if (q.what == "worn_throughout") {
		for (const ItemView &i : view.items) {
			if (i.id == q.item) {
				return i.hazard_hold && std::find(i.hold_unguarded.begin(), i.hold_unguarded.end(), q.measure) == i.hold_unguarded.end() ? 1.0 : 0.0;
			}
		}
		return std::nullopt;
	}
	// (Stage 1559) 1 while the item STANDS on the bench (Stage 1550's square read) with its foot over the mark named by
	// `measure`; 0 otherwise. Nothing is read of a mark the bench does not hold.
	if (q.what == "on_mark") {
		const ItemView *mark = nullptr, *thing = nullptr;
		for (const ItemView &i : view.items) {
			mark = i.id == q.measure && i.kind == "mark" ? &i : mark;
			thing = i.id == q.item ? &i : thing;
		}
		if (mark == nullptr || thing == nullptr) {
			return std::nullopt;
		}
		const bool stands = thing->place == "bench" && thing->col >= 0 && thing->row >= 0 && !thing->in_hand;
		if (mark->w > 1 || mark->h > 1) { // (Stage 1799) a mark of a rectangle: the thing stands whole inside it
			return stands && thing->col >= mark->col && thing->row >= mark->row && thing->col + thing->w <= mark->col + mark->w && thing->row + thing->h <= mark->row + mark->h ? 1.0 : 0.0;
		}
		return stands && stands_on_square(thing->col, thing->row, thing->w, thing->h, mark->col, mark->row) ? 1.0 : 0.0;
	}
	if (q.what == "met") { // a goal (§13.5): 1 while it is met
		for (const Goal &g : view.goals) {
			if (g.id == q.item) {
				return g.met ? 1.0 : 0.0;
			}
		}
		return std::nullopt;
	}
	if (q.what == "rise_mm" || q.what == "column_mm" || q.what == "head_mm") { // (Stage 100) a tubing's, by its name: how its liquid stands; (Stage 102) its head
		for (const TubingView &t : view.tubings) {
			if (t.id == q.item) {
				if (q.what == "head_mm") {
					return t.headed ? std::optional<double>(10.0 * t.head_cm) : std::nullopt;
				}
				return q.what == "column_mm" ? std::optional<double>(10.0 * t.column_cm) : t.dips ? std::optional<double>(10.0 * t.rise_cm) : std::nullopt;
			}
		}
		return std::nullopt;
	}
	if (q.item.empty() && of_level(table_of(view.table), q)) { // (Stage 1783) (a vessel named: its own table reads it, the view's is not asked)
		double g = 0.0;
		for (const ItemView &i : view.items) {
			g += i.kind == "vessel" && i.place != "cabinet" && i.place != "trash" ? grams(i, q.what) : 0.0;
		}
		return g;
	}
	const ItemView *v = item_of(view, q.item);
	if (v == nullptr) {
		return std::nullopt;
	}
	if (q.what == "collar") { // (Stage 523)
		return v->gas ? std::optional<double>(100.0 * v->air) : std::nullopt;
	}
	if (q.what == "valve") {
		return v->kind == "burner" ? std::optional<double>(100.0 * v->valve) : std::nullopt;
	}
	if (heat_account(q.what)) { // (Stage 302) a spirit burner's account of its heat
		if (!v->spirit && !v->gas) { // (Stage 514: a Bunsen's)
			return std::nullopt;
		}
		return q.what == "released_kj" ? v->released_kj : q.what == "vessel_kj" ? v->vessel_kj : q.what == "plume_kj" ? v->plume_kj : v->light_kj;
	}
	if (q.what == "flame_umol") { // (Stage 85) what a burner's flame holds of a flame test's drop, umol of every element in it
		if (v->kind != "burner") {
			return std::nullopt;
		}
		double all = 0.0;
		for (const auto *held : { &v->flame_load, &v->flame_bead }) { // (Stage 1575: and what its dipped loop holds in it)
			for (const auto &[element, mol] : *held) {
				// (Stage 90) with an element for its measure ({"what": "flame_umol", "measure": "Na"}), that element's alone
				if ((q.measure == "g" && !flame::binds(element)) || q.measure == element) { // (Stage 498: the metals; a chloride by its name)
					all += mol * 1e6;
				}
			}
		}
		return all;
	}
	if (q.measure == "sink_g" || q.measure == "drain_g") { // (Stage 1682) a water tap's sink or drain: what it holds of the species, g
		return v->kind == "water_tap" ? std::optional<double>(grams_in(*v, q.measure == "sink_g" ? "sink" : "drain", q.what)) : std::nullopt;
	}
	if (q.measure == "spent_g") { // (Stage 1854) all that has gone down it, what still stands in its sink with it: what a player has used
		return v->kind == "water_tap" ? std::optional<double>(grams_in(*v, "sink", q.what) + grams_in(*v, "drain", q.what)) : std::nullopt;
	}
	const KindDef *k = kind_def(v->kind); // (Stage 182) what a kind written as its components reads, and is set to
	if (k != nullptr && k->measure != nullptr) {
		return k->measure(*v, q.what); // (Stage 184) its own: a balance's display (Stage 50), a spectrophotometer's (Stage 55)
	}
	const auto has = [&q](const std::vector<const char *> &list) { return std::any_of(list.begin(), list.end(), [&q](const char *w) { return q.what == w; }); };
	if (k != nullptr && !k->reads.empty()) {
		if (q.what == "set_volts" || q.what == "set_amps") { // (Stage 151) what a supply is set to
			return !has(k->settings) ? std::nullopt : std::optional<double>(q.what == "set_volts" ? v->set_volts : v->set_amps);
		}
		// (Stage 110) a multimeter's display: none with a lead off; (Stage 151) its mA input's, a supply's two; (Stage
		// 140) the current through an LED or a resistor
		return !has(k->reads) ? std::nullopt : q.what == "volts" ? v->volts : q.what == "amps" ? v->amps : std::nullopt;
	}
	for (const KindDef &other : kind_defs()) { // (Stage 184) what another kind reads, or is set to: none of this one
		if ((has(other.reads) || has(other.settings)) && !(v->kind == "vessel" && q.what == "tap")) { // (Stage 1164: a vessel's own too)
			return std::nullopt;
		}
	}
	PartKind part = PartKind::Timer;
	if ((v->kind == "burner" && !v->spirit) || v->kind == "tray" || part_kind_of(v->kind, part)) {
		return std::nullopt; // a signal part holds no matter (Stage 199: a spirit burner holds its bottle's and its wick's)
	}
	if (q.what == "fill") {
		return v->kind == "balloon" && v->capacity_ml > 0.0 ? std::optional<double>(100.0 * v->gas_ml / v->capacity_ml) : std::nullopt;
	}
	if (q.what == "suspended") { // the share of its solids its stirring holds up (Stage 56; Stage 32's)
		return v->kind == "vessel" ? std::optional<double>(100.0 * v->suspended) : std::nullopt;
	}
	if (q.what == "boundary_ml") { // (Stage 560) the mark its lowest liquid stands clear up to
		return v->boundary_ml >= 0.0 ? std::optional<double>(v->boundary_ml) : std::nullopt;
	}
	if (q.what == "drops_mm") { // (Stage 560) how wide the drops of one of its liquids in another are, as they were shaken
		return v->drops ? std::optional<double>(v->drops->drop_mm) : std::nullopt;
	}
	if (q.what == "cloud_ml") { // (Stage 522) the mark its settling cloud's top stands at
		return v->cloud_ml >= 0.0 ? std::optional<double>(v->cloud_ml) : std::nullopt;
	}
	if (q.what == "celsius") {
		return v->celsius;
	}
	if (q.what == "gas_ml") {
		return v->gas_ml;
	}
	if (q.what == "condensed_ml") {
		return v->condensed_ml;
	}
	if (q.what == "liquid_ml") {
		return v->liquid_ml;
	}
	if (q.what == "free_ml") { // (Stage 1345, GAME_SPEC §13.3) its liquid over what `drained` lets it keep: 0 once drained
		return v->kind == "vessel" ? std::optional<double>(std::max(v->liquid_ml - kept_ml(*v) - DRAINED_DROP_ML, 0.0)) : std::nullopt;
	}
	if (q.what == "solid_ml") { // its solids, not its wall (§13.3, Stage 26)
		return v->solid_ml;
	}
	if (q.what == "kpa") { // its pressure (Stage 28): an open vessel's is the room's
		return v->pressure_kpa;
	}
	if (q.what == "bubbles_cm") { // how high bubbles reach over its floor (Stage 45): none without a liquid
		return v->liquid_ml > 0.0 ? std::optional<double>(v->bubbles_cm) : std::nullopt;
	}
	if (q.what == "lightness") { // (Stage 288, GAME_SPEC §13.18) daylight through its liquid, L*: none without one
		return v->spectrum.empty() ? std::nullopt : std::optional<double>(v->lightness);
	}
	if (q.what == "labelled") { // (Stage 1249) 1 where the player's own label (Stage 1170) is one the measure names, 0 where not
		return labelled_as(v->second_label, q.measure) ? 1.0 : 0.0;
	}
	if (q.what == "colour") { // (Stage 1223) 1 where its liquid's colour is named as the measure names it, 0 where not
		return v->spectrum.empty() ? std::nullopt : std::optional<double>(colour_named(*v) == q.measure ? 1.0 : 0.0);
	}
	if (q.what == "absorbance_at") { // (Stage 288) its liquid's absorbance at the wavelength its measure names
		const int nm = wavelength_of(q);
		return v->spectrum.empty() || nm < 0 ? std::nullopt : std::optional<double>(v->spectrum[static_cast<size_t>(nm - chem::optics::FIRST_NM)]);
	}
	if (q.what == "ph") { // its liquid's (Stage 43): none without one
		return v->ph;
	}
	if (q.what == "us_cm") { // its liquid's conductivity (Stage 65): none without one
		return v->us_cm;
	}
	if (q.what == "mark_off_ml") { // (Stage 52) how its liquid stands to its mark: over it above 0, under it below
		return v->mark_ml ? std::optional<double>(v->condensed_ml - *v->mark_ml) : std::nullopt;
	}
	if (q.what == "scale_ml") { // (Stage 52) a burette's reading from its zero line
		return v->scale_ml;
	}
	if (q.what == "reading_c") { // (Stage 100) a mercury thermometer's own reading: its thread on its scale
		return v->thermometer ? std::optional<double>(v->reads_c) : std::nullopt;
	}
	if (q.what == "plunger_ml") { // (Stage 79) a syringe's scale at its plunger
		return v->syringe ? std::optional<double>(v->plunger_ml) : std::nullopt;
	}
	if (q.what == "hand_n") { // (Stage 79) how hard a hand pushes or pulls its plunger, N (none on it: 0)
		return v->syringe ? std::optional<double>(v->plunger_hand ? std::fabs(v->plunger_force_n) : 0.0) : std::nullopt;
	}
	if (q.what == "locked") { // (Stage 79) its plunger's lock: 1 on, 0 off
		return v->syringe ? std::optional<double>(v->plunger_locked ? 1.0 : 0.0) : std::nullopt;
	}
	if (q.what == "liquids") { // (Stage 99) how many liquids that do not mix stand in it, one over another
		const chem::SpeciesTable &table = table_of_item(view, *v);
		const auto add = [&](chem::CellState &state, const std::vector<SubstanceView> &contents) {
			state.amount.resize(static_cast<size_t>(table.species_count()), 0);
			for (const SubstanceView &s : contents) {
				const chem::SpeciesId id = s.wall || s.phase != 'l' ? chem::SpeciesId{ -1 } : table.find(s.species);
				if (id.index >= 0) {
					state.amount[static_cast<size_t>(id.index)] += std::llround(s.mol / chem::MOL_PER_QUANTUM);
				}
			}
		};
		// how many liquids a layer stands as: one of which it holds less than a ten-thousandth is a trace past what the other
		// dissolves, no liquid over or under it (Stage 560: an oil cleared of its drops)
		const auto stand = [&](const chem::CellState &state) {
			const chem::Liquids l = chem::liquids_of(table, state);
			std::array<double, chem::LIQUID_KINDS> mol{};
			double whole = 0.0;
			for (int j = 0; j < l.count; ++j) {
				for (int k = 0; k < l.kinds; ++k) {
					mol[static_cast<size_t>(j)] += l.share[static_cast<size_t>(j)][static_cast<size_t>(k)] * static_cast<double>(state.amount[static_cast<size_t>(l.species[static_cast<size_t>(k)])]);
				}
				whole += mol[static_cast<size_t>(j)];
			}
			return static_cast<int>(std::count_if(mol.begin(), mol.end(), [&](double m) { return m > 1e-4 * whole; }));
		};
		if (v->layers.size() < 2 || v->drops) { // (Stage 560: drops in one another, the liquids are the vessel's)
			chem::CellState all;
			add(all, v->contents);
			return static_cast<double>(chem::liquids_of(table, all).count);
		}
		// its layers from the top: one more for each that meets the liquid over it at a boundary (GAME_SPEC §6; Stage
		// 127: the layer's own `apart`, the column's word)
		double count = 0.0;
		const LayerView *over = nullptr;
		for (const LayerView &layer : v->layers) {
			if (!(layer.liquid_ml > 0.0)) {
				continue;
			}
			if (over == nullptr) {
				chem::CellState top;
				add(top, layer.contents);
				count = static_cast<double>(std::max(stand(top), 1));
			} else {
				count += over->apart ? 1.0 : 0.0;
			}
			over = &layer;
		}
		return count;
	}
	if (q.what == "tubes") { // (Stage 97) how many ends of glass tubing are in it
		const int index = static_cast<int>(v - view.items.data());
		double ends = 0.0;
		for (const TubingView &t : view.tubings) {
			ends += (t.a.item == index ? 1.0 : 0.0) + (t.b.item == index ? 1.0 : 0.0);
		}
		return ends;
	}
	if (q.what == "tap") { // (Stage 52) a burette's or a pipette's stopcock, how far open, %
		const glass::Vessel *g = v->kind == "vessel" && !v->glassware.empty() ? glass::find(v->glassware, v->nominal_ml) : nullptr;
		return g != nullptr && g->outlet ? std::optional<double>(100.0 * v->cap) : std::nullopt;
	}
	if (q.what == "mass_g") { // all it holds, its wall not
		double all = 0.0;
		for (const SubstanceView &s : v->contents) {
			all += s.wall ? 0.0 : s.g;
		}
		return all;
	}
	double g = 0.0, mol = 0.0, count = 0.0, size = 0.0, ml = 0.0;
	if (q.measure == "rests_ml") { // (Stage 485) where a solid rests: the mark, mL from its vessel's floor
		for (const SubstanceView &s : v->contents) {
			if (s.species == q.what && s.phase == 's' && !s.wall && s.rests_ml >= 0.0) {
				return s.rests_ml;
			}
		}
		return std::nullopt;
	}
	const chem::SpeciesTable &table = table_of_item(view, *v); // (Stage 148)
	if (unit_mol(table, v->contents, q.what, mol)) { // (Stage 63) a retired formula unit: what its ions make
		const chem::SpeciesId id = table.find(q.what);
		g = mol * static_cast<double>(table.molar_mass_ug(id)) * 1e-6;
		ml = mol * chem::molar_volume_at(table, table.species(id), v->celsius + 273.15) * 1e6; // at its temperature (Stage 67)
	}
	for (const SubstanceView &s : v->contents) {
		if (s.species == q.what && !s.wall) { // (Stage 441: a vessel's water is its contents', not its walls' dew)
			g += s.g;
			mol += s.mol;
			ml += s.ml;
			count += static_cast<double>(s.particles);
			size = s.size_um;
		}
	}
	if (q.measure == "purity") {
		return 100.0 * purity(*v, q.what);
	}
	if (q.measure == "solid_share") { // (Stage 1802)
		return 100.0 * solid_share(*v, q.what);
	}
	return q.measure == "count" ? count : q.measure == "size" ? size : q.measure == "mol" ? mol : q.measure == "ml" ? ml : g;
}

int wavelength_of(const Quantity &q) {
	if (q.measure.empty() || q.measure.size() > 3 || q.measure.find_first_not_of("0123456789") != std::string::npos) {
		return -1;
	}
	const int nm = std::stoi(q.measure);
	return nm >= chem::optics::FIRST_NM && nm < chem::optics::FIRST_NM + chem::optics::COUNT ? nm : -1;
}

// (Stage 1249, GAME_SPEC §13.5) whether a player's label is one of the words "a|b" names: their case and the spaces round
// them aside ("Acid " is "acid")
bool labelled_as(const std::string &label, const std::string &words) {
	const auto plain = [](std::string_view s) {
		const size_t a = s.find_first_not_of(' '), b = s.find_last_not_of(' ');
		std::string out(a == std::string_view::npos ? std::string_view() : s.substr(a, b - a + 1));
		std::transform(out.begin(), out.end(), out.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
		return out;
	};
	const std::string mine = plain(label);
	if (mine.empty()) {
		return false;
	}
	for (size_t a = 0; a <= words.size();) {
		const size_t b = std::min(words.find('|', a), words.size());
		if (plain(std::string_view(words).substr(a, b - a)) == mine) {
			return true;
		}
		a = b + 1;
	}
	return false;
}

// (Stage 1223, GAME_SPEC §13.5; puzzle system 2) the name of daylight through its liquid, as the readout names it
// (Stage 273: ISCC-NBS Level 2); "" without a liquid's spectrum
std::string colour_named(const ItemView &v) {
	if (v.spectrum.empty()) {
		return {};
	}
	chem::optics::Spectrum through{};
	for (int i = 0; i < chem::optics::COUNT && i < static_cast<int>(v.spectrum.size()); ++i) {
		through[static_cast<size_t>(i)] = chem::portable::pow(10.0, -v.spectrum[static_cast<size_t>(i)]);
	}
	return colour_name(to_lab(chem::optics::colour(through))).name;
}

bool coloured(const Quantity &q) {
	return q.what == "lightness" || q.what == "absorbance_at" || q.what == "colour";
}

std::vector<Quantity> quantities_of(const ItemView &item) {
	std::vector<Quantity> out;
	PartKind part = PartKind::Timer;
	if (item.kind == "tray" || part_kind_of(item.kind, part)) {
		return out;
	}
	if (item.kind == "burner") {
		out.push_back(Quantity{ item.id, "valve", "g" });
		if (item.gas) {
			out.push_back(Quantity{ item.id, "collar", "g" });
		}
		if (item.spirit || item.gas) { // (Stage 302, 514) its account of its heat
			for (const char *what : { "released_kj", "vessel_kj", "plume_kj", "light_kj" }) {
				out.push_back(Quantity{ item.id, what, "g" });
			}
		}
		return out;
	}
	if (const KindDef *k = kind_def(item.kind); k != nullptr && !k->reads.empty()) {
		// (Stage 182) what a kind written as its components reads (Stage 184: a balance's display, Stage 50; a
		// spectrophotometer's, its wavelength and its holder, Stage 55, 56); one that reads none reads as any item
		for (const char *what : k->reads) {
			out.push_back(Quantity{ item.id, what, "g" });
		}
		return out;
	}
	for (const char *what : { "celsius", "gas_ml", "condensed_ml", "liquid_ml", "solid_ml", "mass_g" }) {
		out.push_back(Quantity{ item.id, what, "g" });
	}
	if (item.kind == "vessel") {
		out.push_back(Quantity{ item.id, "kpa", "g" }); // Stage 28
		if (item.ph) {
			out.push_back(Quantity{ item.id, "ph", "g" }); // Stage 43: while it holds a liquid
		}
		if (item.us_cm) {
			out.push_back(Quantity{ item.id, "us_cm", "g" }); // Stage 65
		}
		if (item.liquid_ml > 0.0) {
			out.push_back(Quantity{ item.id, "bubbles_cm", "g" }); // Stage 45
		}
		if (!item.spectrum.empty()) { // (Stage 288) its liquid's colour: its lightness, its absorbance (at its peak, as chosen first)
			out.push_back(Quantity{ item.id, "lightness", "g" });
			out.push_back(Quantity{ item.id, "absorbance_at", std::to_string(item.peak_nm) });
		}
		if (item.mark_ml) {
			out.push_back(Quantity{ item.id, "mark_off_ml", "g" }); // Stage 52
		}
		if (item.scale_ml) {
			out.push_back(Quantity{ item.id, "scale_ml", "g" });
		}
		if (item.syringe) {
			out.push_back(Quantity{ item.id, "plunger_ml", "g" }); // Stage 79
		}
		if (item.thermometer) {
			out.push_back(Quantity{ item.id, "reading_c", "g" }); // Stage 100
		}
		if (item.solid_ml > 0.0) {
			out.push_back(Quantity{ item.id, "suspended", "g" }); // (Stage 474) the share of its solids held up
			if (item.cloud_ml >= 0.0) {
				out.push_back(Quantity{ item.id, "cloud_ml", "g" }); // (Stage 522)
			}
		}
		if (item.boundary_ml >= 0.0) { // (Stage 560; Stage 581: two liquids hold a boundary with no solid in them)
			out.push_back(Quantity{ item.id, "boundary_ml", "g" });
		}
	}
	if (item.kind == "balloon") {
		out.push_back(Quantity{ item.id, "fill", "g" });
	}
	for (const SubstanceView &s : item.contents) {
		if (!s.wall) {
			out.push_back(Quantity{ item.id, s.species, "g" });
		}
	}
	return out;
}

QuantityKind kind_of(const Quantity &q) {
	if (display(q.what) != nullptr) {
		return QuantityKind::Other;
	}
	if (q.what == "fill" || q.what == "valve" || q.what == "collar" || q.what == "met" || q.what == "reads_g" || q.what == "tap" || q.what == "absorbance" || q.what == "nm" || q.what == "holder" || q.what == "hand_n" ||
			q.what == "locked" || q.what == "flame_umol" || q.what == "tubes" || q.what == "liquids" || q.what == "rise_mm" || q.what == "column_mm" || q.what == "head_mm" || q.what == "volts" || q.what == "amps" || q.what == "set_volts" || q.what == "set_amps" || heat_account(q.what) || scanned(q.what)) {
		return QuantityKind::Other;
	}
	return fixed(q.what) ? QuantityKind::Vessel : QuantityKind::Material;
}

std::vector<std::string> materials_of(const ItemView &item) {
	std::vector<std::string> out;
	for (const SubstanceView &s : item.contents) {
		if (!s.wall && s.g > 0.0 && std::find(out.begin(), out.end(), s.species) == out.end()) {
			out.push_back(s.species);
		}
	}
	return out;
}

std::vector<std::string> measures_of(const ItemView &item, const std::string &species) {
	std::vector<std::string> out{ "g", "mol", "ml", "purity" }; // its volume (Stage 28)
	for (const SubstanceView &s : item.contents) {
		if (s.species == species && s.phase == 's' && !s.wall) {
			out.insert(out.end(), { "count", "size" });
			if (item.kind == "vessel" && item.liquid_ml > 0.0) {
				out.emplace_back("rests_ml"); // (Stage 485) the mark it rests at
			}
			break;
		}
	}
	return out;
}

std::vector<std::string> quantities_of_kind(const ItemView &item, QuantityKind kind) {
	std::vector<std::string> out;
	if (kind == QuantityKind::Material) {
		return item.kind == "vessel" || item.kind == "balloon" ? materials_of(item) : out;
	}
	for (const Quantity &q : quantities_of(item)) {
		if ((fixed(q.what) || display(q.what) != nullptr) && kind_of(q) == kind) { // (Stage 558: a device's display too)
			out.push_back(q.what);
		}
	}
	if (kind == QuantityKind::Vessel) { // in the editor's order: the temperature, what it holds, then by phase
		static const char *const ORDER[] = { "celsius", "reading_c", "kpa", "plunger_ml", "ph", "us_cm", "bubbles_cm", "lightness", "absorbance_at", "scale_ml", "mark_off_ml", "mass_g", "liquid_ml", "solid_ml", "suspended", "cloud_ml", "boundary_ml", "drops_mm", "condensed_ml", "gas_ml" };
		std::vector<std::string> ordered;
		for (const char *w : ORDER) {
			if (std::find(out.begin(), out.end(), w) != out.end()) {
				ordered.emplace_back(w);
			}
		}
		return ordered;
	}
	return out;
}

std::vector<QuantityKind> kinds_of(const ItemView &item) {
	std::vector<QuantityKind> out;
	for (const QuantityKind k : { QuantityKind::Material, QuantityKind::Vessel, QuantityKind::Other }) {
		if (!quantities_of_kind(item, k).empty()) {
			out.push_back(k);
		}
	}
	return out;
}

const char *kind_name(QuantityKind kind) {
	return kind == QuantityKind::Material ? "material" : kind == QuantityKind::Vessel ? "vessel" : "other";
}

// (Stage 1559) what stands over a square: the footprint's foot row (its body is drawn standing there; the rows above
// are its height's room), in its columns
bool middle_in(int col, int row, int w, int h, int c, int r, int cw, int ch) {
	return 2 * col + w >= 2 * c && 2 * col + w < 2 * (c + cw) && 2 * row + h >= 2 * r && 2 * row + h < 2 * (r + ch);
}

bool stands_on_square(int col, int row, int w, int h, int c, int r) {
	return c >= col && c < col + w && r == row + h - 1;
}

static bool bar_of_person(const std::string &what) { // (Stage 1722) the person's bars, each 0 to 1
	return what == "lungs" || what == "eyes" || what == "body" || what == "hands" || what == "caution";
}

std::string unit(const Quantity &q) {
	if (const Display *d = display(q.what)) {
		return d->unit;
	}
	if (q.what == "celsius" || q.what == "reading_c") {
		return "C";
	}
	if (q.what == "volts" || q.what == "set_volts") { // (Stage 110; Stage 151 a supply's setting)
		return "V";
	}
	if (q.what == "amps" || q.what == "set_amps") { // (Stage 151)
		return "A";
	}
	if (q.what == "valve" || q.what == "collar" || q.what == "fill" || q.what == "tap" || q.what == "suspended") {
		return "%";
	}
	if (q.what == "met" || q.what == "ph" || q.what == "absorbance" || bar_of_person(q.what)) { // (Stage 1722) a bar is a share, said in % by shown()
		return "";
	}
	if (q.what == "nm") {
		return "nm";
	}
	if (q.what == "flame_umol") {
		return "umol";
	}
	if (heat_account(q.what)) { // (Stage 302)
		return "kJ";
	}
	if (q.what == "us_cm") {
		return "uS/cm";
	}
	if (q.what == "holder") {
		return "C";
	}
	if (q.what == "mass_g" || q.what == "reads_g") {
		return "g";
	}
	if (q.what == "kpa") {
		return "kPa";
	}
	if (q.what == "hand_n") {
		return "N";
	}
	if (q.what == "locked" || q.what == "tubes" || q.what == "liquids") {
		return "";
	}
	if (q.what == "rise_mm" || q.what == "column_mm" || q.what == "head_mm" || q.what == "drops_mm" || scanned(q.what)) { // (Stage 100; Stage 102)
		return "mm";
	}
	if (q.what == "bubbles_cm") {
		return "cm";
	}
	if (q.what == "lightness" || q.what == "absorbance_at" || q.what == "colour" || q.what == "labelled" || q.what == "on_mark" || q.what == "in_hand" || q.what == "worn_throughout" || q.what == "worn") { // (Stage 288) numbers without a unit (Stage 1559: a mark, the hand)
		return "";
	}
	if (fixed(q.what)) {
		return "mL";
	}
	return q.measure == "count" ? "" : q.measure == "size" ? "um" : q.measure == "purity" || q.measure == "solid_share" ? "%" : q.measure == "mol" ? "mol" : q.measure == "ml" || q.measure == "rests_ml" ? "mL" : "g";
}

std::string label(const LabView &view, const Quantity &q) {
	std::string what;
	if (const Display *d = display(q.what)) {
		what = d->name;
	} else if (q.what == "celsius") {
		what = "temperature";
	} else if (q.what == "gas_ml") {
		what = "gas";
	} else if (q.what == "condensed_ml") {
		what = "solids and liquids";
	} else if (q.what == "liquid_ml") {
		what = "liquid";
	} else if (q.what == "free_ml") {
		what = "liquid a filter does not keep";
	} else if (q.what == "solid_ml") {
		what = "solids";
	} else if (q.what == "mass_g") {
		what = "total mass";
	} else if (q.what == "reads_g") {
		what = "reading";
	} else if (q.what == "volts") {
		what = "voltage";
	} else if (q.what == "amps") {
		what = "current"; // (Stage 151)
	} else if (q.what == "set_volts") {
		what = "voltage set";
	} else if (q.what == "set_amps") {
		what = "current's limit";
	} else if (q.what == "absorbance") {
		what = "absorbance";
	} else if (q.what == "nm") {
		what = "wavelength";
	} else if (q.what == "scan_mm") { // (Stage 546)
		what = "scan's radius";
	} else if (q.what == "front_mm") {
		what = "boundary's radius";
	} else if (q.what == "spread_mm") {
		what = "boundary's spread";
	} else if (q.what == "holder") {
		what = "cell holder";
	} else if (q.what == "suspended") {
		what = "solids held up";
	} else if (q.what == "cloud_ml") {
		what = "cloud's top";
	} else if (q.what == "boundary_ml") { // (Stage 560)
		what = "boundary between liquids";
	} else if (q.what == "drops_mm") {
		what = "drops' width";
	} else if (q.what == "scale_ml") {
		what = "burette reading";
	} else if (q.what == "reading_c") {
		what = "its reading";
	} else if (q.what == "plunger_ml") {
		what = "plunger";
	} else if (q.what == "hand_n") {
		what = "hand's force";
	} else if (q.what == "locked") {
		what = "plunger's lock";
	} else if (q.what == "tubes") {
		what = "tubing ends";
	} else if (q.what == "liquids") {
		what = "liquids, one over another";
	} else if (q.what == "rise_mm") { // (Stage 100)
		what = "liquid's end over the liquid around it";
	} else if (q.what == "column_mm") {
		what = "length of liquid";
	} else if (q.what == "tap") {
		what = "tap";
	} else if (q.what == "flame_umol") {
		what = "in its flame";
	} else if (q.what == "released_kj") { // (Stage 302)
		what = "heat its burning released";
	} else if (q.what == "vessel_kj") {
		what = "heat into the vessel over it";
	} else if (q.what == "plume_kj") {
		what = "heat its plume took to the air";
	} else if (q.what == "light_kj") {
		what = "heat its light took to the room";
	} else if (q.what == "mark_off_ml") {
		what = "from its mark";
	} else if (q.what == "kpa") {
		what = "pressure";
	} else if (q.what == "ph") {
		what = "pH";
	} else if (q.what == "us_cm") {
		what = "conductivity";
	} else if (q.what == "bubbles_cm") {
		what = "bubbles' height";
	} else if (q.what == "lightness") { // (Stage 288)
		what = "lightness through it";
	} else if (q.what == "colour") { // (Stage 1223)
		what = "colour";
	} else if (q.what == "labelled") { // (Stage 1249)
		what = "your label";
	} else if (q.what == "on_mark") { // (Stage 1559) a mark by its id, as the author named it
		what = "on mark " + q.measure;
	} else if (q.what == "in_hand") {
		what = "in the hand";
	} else if (q.what == "worn") { // (Stage 1713)
		std::string piece = q.measure;
		std::replace(piece.begin(), piece.end(), '_', ' ');
		what = piece + " on";
	} else if (q.what == "worn_throughout") { // (Stage 1708)
		std::string piece = q.measure;
		std::replace(piece.begin(), piece.end(), '_', ' ');
		what = piece + " worn while you carried it";
	} else if (q.what == "absorbance_at") {
		what = wavelength_of(q) < 0 ? std::string("absorbance") : "absorbance at " + q.measure + " nm";
	} else if (q.what == "valve") {
		what = "valve";
	} else if (q.what == "collar") {
		what = "air collar";
	} else if (q.what == "fill") {
		what = "fill";
	} else if (q.what == "met") {
		what = "met";
	} else {
		what = species_name(table_of(view.table), q.what) + (q.measure == "count" ? " particles" : q.measure == "size" ? " particle size" : q.measure == "purity" ? " purity" : q.measure == "solid_share" ? " of the solids" : q.measure == "mol" ? " amount" : q.measure == "ml" ? " volume" : q.measure == "rests_ml" ? " rests at" : q.measure == "sink_g" ? " in its sink" : q.measure == "drain_g" ? " down its drain" : q.measure == "spent_g" ? " used" : ""); // (Stage 1682)
	}
	const std::string u = unit(q);
	return q.item + ": " + what + (u.empty() ? "" : " (" + u + ")");
}

std::string shown(const Quantity &q, double value) {
	if (const Display *d = display(q.what)) {
		return fmt(d->format, value);
	}
	if (q.what == "met") {
		return value > 0.5 ? "met" : "not met";
	}
	if (bar_of_person(q.what)) { // (Stage 1722) 0.99 of a bar is "99 %", not millilitres
		const double pct = 100.0 * value; // a whole percent where it is one, else a tenth rounded down: 98.95 % is not "99 %" beside "at least 99 %"
		return std::fabs(pct - std::round(pct)) < 1e-6 ? fmt("%.0f %%", pct) : fmt("%.1f %%", std::floor(pct * 10.0 + 1e-6) / 10.0);
	}
	if (q.what == "celsius" || q.what == "reading_c" || q.what == "valve" || q.what == "collar" || q.what == "fill" || q.what == "tap") { // (Stage 1033) a tap in %, as its panel
		return fmt("%.1f ", value) + unit(q);
	}
	if (q.measure == "purity" || q.measure == "solid_share") {
		return fmt("%.3f %%", value);
	}
	if (q.what == "mass_g") {
		return fmt("%.3f g", value);
	}
	if (q.what == "absorbance") { // (Stage 55)
		return fmt("A %.3f", value);
	}
	if (heat_account(q.what)) { // (Stage 302)
		return fmt("%.2f kJ", value);
	}
	if (q.what == "nm") {
		return fmt("%.0f nm", value);
	}
	if (scanned(q.what)) { // (Stage 546)
		return fmt("%.2f mm", value);
	}
	if (q.what == "holder") {
		return fmt("holder %.0f C", value);
	}
	if (q.what == "volts") { // (Stage 110) to a multimeter's last digit
		return fmt("%.3f V", value);
	}
	if (q.what == "amps") { // (Stage 151) in mA, to its 60 mA range's last digit
		return fmt("%.2f mA", 1000.0 * value);
	}
	if (q.what == "set_volts") { // (Stage 151) a supply's settings, to their steps
		return fmt("set to %.2f V", value);
	}
	if (q.what == "set_amps") {
		return fmt("set to %.3f A", value);
	}
	if (q.what == "reads_g") { // to an analytical balance's 0.1 mg (Stage 50)
		return fmt("%.4f g", value);
	}
	if (q.what == "scale_ml" || q.what == "mark_off_ml") { // (Stage 52)
		return fmt("%.2f mL", value);
	}
	if (q.what == "kpa") {
		return fmt("%.1f kPa", value);
	}
	if (q.what == "hand_n") { // (Stage 79)
		return fmt("%.1f N", value);
	}
	if (q.what == "locked") {
		return value > 0.5 ? std::string("locked") : std::string("free");
	}
	if (q.what == "tubes" || q.what == "liquids") {
		return fmt("%.0f", value);
	}
	if (q.what == "rise_mm" || q.what == "column_mm") { // (Stage 100)
		return fmt("%.1f mm", value);
	}
	if (q.what == "drops_mm") { // (Stage 560)
		return fmt("%.2f mm", value);
	}
	if (q.what == "ph") {
		return fmt("pH %.2f", value);
	}
	if (q.what == "us_cm") { // (Stage 65) as a meter shows it: uS/cm below 2000, mS/cm from it
		return value < 2000.0 ? fmt(value < 20.0 ? "%.2f uS/cm" : value < 200.0 ? "%.1f uS/cm" : "%.0f uS/cm", value)
							  : fmt(value < 20000.0 ? "%.2f mS/cm" : value < 200000.0 ? "%.1f mS/cm" : "%.0f mS/cm", value * 1e-3);
	}
	if (q.what == "bubbles_cm") {
		return fmt("%.2f cm", value);
	}
	if (q.what == "worn" || q.what == "worn_throughout") { // (Stage 1708) worn through the hold, or not (Stage 1713: or on now)
		return value >= 0.5 ? "worn" : "not worn";
	}
	if (q.what == "labelled") { // (Stage 1249) the label it asks for (the first of its words), or not it
		const std::string first = q.measure.substr(0, q.measure.find('|'));
		return (value >= 0.5 ? "labelled \"" : "not labelled \"") + first + "\"";
	}
	if (q.what == "colour") { // (Stage 1223) the name, or not it
		return value >= 0.5 ? q.measure : "not " + q.measure;
	}
	if (q.what == "lightness") { // (Stage 288) a whole, as the colour's name gives it (Stage 273)
		return fmt("L* %.0f", value);
	}
	if (q.what == "absorbance_at") {
		return fmt("A %.3f", value);
	}
	if (q.measure == "ml" && !fixed(q.what)) {
		return fmt("%.2f mL", value);
	}
	if (q.measure == "rests_ml" && !fixed(q.what)) { // (Stage 485) a cylinder's graduations, read to half a millilitre
		return fmt("%.1f mL", value);
	}
	if (q.measure == "mol" && !fixed(q.what)) { // (Stage 1722) a small limit keeps its digits: 4.5e-06 mol is not "0.00000"
		return value != 0.0 && std::fabs(value) < 1e-4 ? fmt("%.2e mol", value) : fmt("%.5f mol", value);
	}
	if (fixed(q.what)) { // (Stage 1158) in its own unit: a flame's load in umol, a head in mm, a share suspended in % (not all mL)
		const std::string u = unit(q);
		return fmt("%.2f", value) + (u.empty() ? "" : " " + u);
	}
	if (q.measure == "count") {
		return grouped(value);
	}
	if (q.measure == "size") {
		return fmt("%.1f um", value);
	}
	return fmt("%.3f g", value);
}

void scales(const Quantity &q, double out[3]) {
	const double g[3] = { 1.0, 0.1, 0.01 }, c[3] = { 10.0, 1.0, 0.1 }, n[3] = { 10000.0, 1000.0, 100.0 }, m[3] = { 0.01, 0.001, 0.0001 };
	const double a[3] = { 0.1, 0.01, 0.001 };
	const double *pick = q.what == "absorbance_at"            ? a // (Stage 288)
			: q.what == "mass_g" || q.what == "ph" ? g
			: fixed(q.what) || q.measure == "size" || q.measure == "ml" || q.measure == "rests_ml" ? c
			: q.measure == "count"                ? n
			: q.measure == "mol"                  ? m
												  : g; // purity nudges as grams do
	for (int i = 0; i < 3; ++i) {
		out[i] = pick[i];
	}
}

std::vector<std::string> goal_quantities(const chem::SpeciesTable &table) {
	std::vector<std::string> out{ "celsius", "liquid_ml", "gas_ml", "ph" };
	for (const chem::SpeciesDef &s : table.all_species()) {
		if (!s.wall) {
			out.emplace_back(s.id);
		}
	}
	return out;
}

bool of_level(const chem::SpeciesTable &table, const Quantity &q) {
	return q.item.empty() && q.measure == "g" && table.has(table.find(q.what));
}

bool of_level(const chem::SpeciesTable &table, const Goal &g) {
	return g.item.empty() && g.slot <= 0 && !g.terms.empty() && std::all_of(g.terms.begin(), g.terms.end(), [&table](const GoalTerm &t) { return of_level(table, t.quantity); });
}

bool valid(const chem::SpeciesTable &table, const Quantity &q, std::string &why) {
	if (q.what == "flame_umol" && q.measure != "g") {
		// (Stage 90) one element of a flame's load, by its symbol
		for (int e = 0; e < table.element_count(); ++e) {
			if (q.measure == table.element(e).symbol) {
				return true;
			}
		}
		why = "a flame's load is measured whole, or as one element's by its symbol (\"Na\")";
		return false;
	}
	if (q.what == "worn" || q.what == "worn_throughout") { // (Stage 1708) a piece of the gear the lab knows
		if (q.measure != "gloves" && q.measure != "lab_coat" && q.measure != "goggles" && q.measure != "gas_mask") {
			why = "worn and worn_throughout name a piece of gear: gloves, lab_coat, goggles or gas_mask";
			return false;
		}
		return true;
	}
	if (q.what == "labelled") { // (Stage 1249) the words a label may be, "|" between them: none empty
		bool ok = !q.measure.empty();
		for (size_t a = 0; ok && a <= q.measure.size();) {
			const size_t b = std::min(q.measure.find('|', a), q.measure.size());
			ok = q.measure.find_first_not_of(' ', a) < b;
			a = b + 1;
		}
		if (!ok) {
			why = "a label is asked for by its words, \"|\" between the ones it may be (\"acid|hydrochloric acid\"), none empty";
		}
		return ok;
	}
	if (q.what == "colour") { // (Stage 1223) one of ISCC-NBS's 29 names, as the readout spells them
		const std::vector<std::string> &names = colour_names();
		if (std::find(names.begin(), names.end(), q.measure) == names.end()) {
			why = "a colour is measured by its name, one of ISCC-NBS's 29 (\"blue\", \"greenish blue\", \"grey\")";
			return false;
		}
		return true;
	}
	if (q.what == "absorbance_at" && wavelength_of(q) < 0) { // (Stage 288)
		why = "an absorbance is read at a whole nanometre from 380 to 780 (\"510\")";
		return false;
	}
	if (fixed(q.what)) {
		return true;
	}
	for (const KindDef &k : kind_defs()) { // (Stage 474) what any kind reads, or is set to: its own name for it
		for (const auto *list : { &k.reads, &k.settings }) {
			if (std::any_of(list->begin(), list->end(), [&q](const char *w) { return q.what == w; })) {
				return true;
			}
		}
	}
	if (!table.has(table.find(q.what))) {
		why = "no quantity or species \"" + q.what + "\"";
		return false;
	}
	if (q.measure != "g" && q.measure != "mol" && q.measure != "ml" && q.measure != "count" && q.measure != "size" && q.measure != "purity" && q.measure != "solid_share" && q.measure != "rests_ml" && q.measure != "sink_g" && q.measure != "drain_g" && q.measure != "spent_g") {
		why = "a species is measured as \"g\", \"mol\", \"ml\", \"count\", \"size\", \"purity\", \"solid_share\", \"rests_ml\", or at a water tap \"sink_g\", \"drain_g\" or \"spent_g\"";
		return false;
	}
	return true;
}

const char *op_name(Comparison::Op op) {
	switch (op) {
		case Comparison::Above:
			return "above";
		case Comparison::Below:
			return "below";
		case Comparison::AtLeast:
			return "at least";
		case Comparison::AtMost:
			return "at most";
		case Comparison::Reaches:
			return "reaches";
		case Comparison::Between:
			return "between";
		case Comparison::Outside:
			return "outside";
	}
	return "?";
}

bool op_of(std::string_view name, Comparison::Op &op) {
	static constexpr std::pair<std::string_view, Comparison::Op> NAMES[] = { { "above", Comparison::Above }, { "below", Comparison::Below }, { "at_least", Comparison::AtLeast },
		{ "at_most", Comparison::AtMost }, { "reaches", Comparison::Reaches }, { "between", Comparison::Between }, { "outside", Comparison::Outside } };
	for (const auto &[n, o] : NAMES) {
		if (n == name) {
			op = o;
			return true;
		}
	}
	return false;
}

bool two_values(Comparison::Op op) {
	return op == Comparison::Between || op == Comparison::Outside;
}

bool valid(const Comparison &c, std::string &why) {
	if (!std::isfinite(c.a) || (two_values(c.op) && !std::isfinite(c.b))) {
		why = "a value is not a number";
		return false;
	}
	if (two_values(c.op) && c.a > c.b) {
		why = std::string(op_name(c.op)) + ": the low end is above the high end";
		return false;
	}
	return true;
}

bool meets(const Comparison &c, double now, std::optional<double> before) {
	switch (c.op) {
		case Comparison::Above:
			return now > c.a;
		case Comparison::Below:
			return now < c.a;
		case Comparison::AtLeast:
			return now >= c.a;
		case Comparison::AtMost:
			return now <= c.a;
		case Comparison::Reaches: {
			const double from = before ? *before : now;
			return (from <= c.a && c.a <= now) || (now <= c.a && c.a <= from);
		}
		case Comparison::Between:
			return now >= c.a && now <= c.b;
		case Comparison::Outside:
			return now < c.a || now > c.b;
	}
	return false;
}

// ------------------------------------------------------------- conditions

namespace {

const std::string &id_at(const LabView &view, int index) {
	static const std::string none;
	return index >= 0 && index < static_cast<int>(view.items.size()) ? view.items[static_cast<size_t>(index)].id : none;
}

bool is_part(const ItemView &v) {
	return v.kind == "timer" || v.kind == "monitor" || v.kind == "alarm";
}

// a part named by its id or its kind
bool names(const LabView &view, const std::string &pattern, const std::string &id) {
	if (pattern.empty() || pattern == id) {
		return true;
	}
	const ItemView *v = item_of(view, id);
	return v != nullptr && v->kind == pattern;
}

bool range(const std::optional<double> &value, const std::optional<double> &at_least, const std::optional<double> &at_most) {
	return (!at_least && !at_most) || (value && (!at_least || *value >= *at_least) && (!at_most || *value <= *at_most));
}

bool part_holds(const PartPattern &p, const LabView &view) {
	for (const ItemView &v : view.items) {
		if (!is_part(v) || (!p.id.empty() && v.id != p.id) || (!p.kind.empty() && v.kind != p.kind)) {
			continue;
		}
		const Part &x = v.part;
		if ((!p.item.empty() && x.quantity.item != p.item) || (!p.what.empty() && x.quantity.what != p.what) || (!p.measure.empty() && x.quantity.measure != p.measure) ||
				(p.op && x.comparison.op != *p.op) || (p.watching && x.watching != *p.watching) || (p.signals && x.out != *p.signals) || (p.ringing && x.ringing != *p.ringing) || (p.rang && (x.rang_at >= 0) != *p.rang)) {
			continue;
		}
		if (!range(x.comparison.a, p.value_at_least, p.value_at_most)) {
			continue;
		}
		return true;
	}
	return false;
}

bool rig_holds(const RigPattern &p, const LabView &view) {
	for (const Rig &r : view.rigs) {
		if (!names(view, p.from, r.from) || (!p.item.empty() && r.item != p.item) || (!p.control.empty() && r.control != p.control) || (p.change && r.change != *p.change)) {
			continue;
		}
		if (!range(r.on, p.on_at_least, p.on_at_most) || !range(r.off, p.off_at_least, p.off_at_most) || (p.on_leaves && r.on.has_value() == *p.on_leaves) ||
				(p.off_leaves && r.off.has_value() == *p.off_leaves)) {
			continue;
		}
		return true;
	}
	return false;
}

Quantity quantity_of(const Cond &c) {
	Quantity q = *c.quantity;
	q.item = q.item.empty() ? c.item : q.item;
	return q;
}

} // namespace

bool holds(const Cond &c, const CondContext &x) {
	for (const Cond &a : c.all) {
		if (!holds(a, x)) {
			return false;
		}
	}
	if (!c.any.empty()) {
		bool one = false;
		for (const Cond &a : c.any) {
			one = one || holds(a, x);
		}
		if (!one) {
			return false;
		}
	}
	for (const Cond &n : c.nots) {
		if (holds(n, x)) {
			return false;
		}
	}
	for (const auto &test : c.extra) {
		if (!test(x)) {
			return false;
		}
	}
	if (c.lead) { // (Stage 140)
		const auto &[a, b] = *c.lead;
		const bool joined = std::any_of(x.view.leads.begin(), x.view.leads.end(), [&](const auto &l) { return (l.first == a && l.second == b) || (l.first == b && l.second == a); });
		if (!joined) {
			return false;
		}
	}
	if (c.goal) {
		const auto g = std::find_if(x.view.goals.begin(), x.view.goals.end(), [&](const Goal &o) { return o.id == *c.goal; });
		if (g == x.view.goals.end() || !g->met) {
			return false;
		}
	}
	if (c.goals_met) {
		bool every = true, any = false;
		for (const Goal &g : x.view.goals) {
			every = every && (!g.game || g.met);
			any = any || g.game;
		}
		if ((every && any) != *c.goals_met) {
			return false;
		}
	}
	if (c.conserved && *c.conserved != x.view.conserved) {
		return false;
	}
	if (c.broken && *c.broken != x.broken) {
		return false;
	}
	if (c.speed_at_least && !(x.speed >= *c.speed_at_least)) {
		return false;
	}
	if (c.selected && x.selected != *c.selected) {
		return false;
	}
	if (c.quantity) {
		const std::optional<double> v = measure(x.view, quantity_of(c));
		if (!v || !meets(c.comparison, *v, std::nullopt)) {
			return false;
		}
	}
	if ((c.part && !part_holds(*c.part, x.view)) || (c.rig && !rig_holds(*c.rig, x.view))) {
		return false;
	}
	if (c.wire) {
		bool any = false;
		for (const Wire &w : x.view.wires) {
			any = any || (names(x.view, c.wire->from, w.from) && names(x.view, c.wire->to, w.to));
		}
		if (!any) {
			return false;
		}
	}
	if (c.noted) { // (Stage 55) written by the student, a number under a label
		int count = 0;
		for (const NoteEntry &e : x.view.notebook) {
			count += e.quantity.item.empty() && e.label == *c.noted && (!c.noted_value || std::fabs(e.value - *c.noted_value) <= 1e-9 + 1e-6 * std::fabs(*c.noted_value)) ? 1 : 0;
		}
		if (count < c.noted_count.value_or(1)) {
			return false;
		}
	}
	if (c.item.empty()) {
		return true;
	}
	const ItemView *found = item_of(x.view, c.item);
	if (found == nullptr) {
		return false;
	}
	const ItemView &v = *found;
	if (c.logging || c.recorded) { // (Stage 54)
		bool logged = !c.logging, written = !c.recorded;
		for (const NoteLogger &l : x.view.loggers) {
			logged = logged || (l.quantity.item == c.item && l.quantity.what == *c.logging);
		}
		int count = 0;
		for (const NoteEntry &e : x.view.notebook) {
			// (Stage 1027) of the named sample alone; an entry that says none (a save before the stage) is any's
			count += c.recorded && e.quantity.item == c.item && e.quantity.what == *c.recorded && (!c.recorded_of || !e.of || *e.of == *c.recorded_of) ? 1 : 0;
		}
		written = written || count >= c.recorded_count.value_or(1);
		if (!logged || !written) {
			return false;
		}
	}
	// (Stage 1803) lifted out of a vessel and not put down yet: for a step it is where it was. Judged at the lift, "out of its ice" was
	// met with the vessel still in the hand, the tutorial went on, and putting it down was refused as not the next step's
	const bool lifted = !v.lifted_from.empty();
	const std::string &stands_in = lifted ? v.lifted_from : v.stands_in;
	if ((c.place && (lifted ? std::string("in") : v.place) != *c.place) || (c.on && (v.place != "on" || id_at(x.view, v.on) != *c.on)) || (c.under && (v.place != "under" || id_at(x.view, v.under) != *c.under)) ||
		(c.drains_to && id_at(x.view, v.drains_to) != *c.drains_to) || (c.held_by && id_at(x.view, v.held_by) != *c.held_by) || (c.stands_in && stands_in != *c.stands_in) || (c.probe_on && v.probe_on != *c.probe_on)) {
		return false;
	}
	if (c.probe_in_flame) { // (Stage 1027)
		const ItemView *burner = item_of(x.view, *c.probe_in_flame);
		if (burner == nullptr || !probe_in_flame(v, *burner)) {
			return false;
		}
	}
	if ((c.submitted && v.submitted != *c.submitted) || (c.stirred && v.stirred != *c.stirred) || (c.spinning && v.spin.turning != *c.spinning) || (c.turning && (v.stirred || v.swirl_j > 0.0) != *c.turning) || (c.shaken && (v.shaken_w_kg > 0.0) != *c.shaken) || (c.cloudy && v.drops.has_value() != *c.cloudy) || (c.divided && (v.divider_mm > 0.0) != *c.divided) || (c.lit && v.lit != *c.lit) || (c.caught_up && (std::fabs(v.read_lag_k) < 0.05) != *c.caught_up) || (c.burst && v.burst != *c.burst) || (c.slot && v.slot != *c.slot)) {
		return false;
	}
	if ((c.valve_at_least && !(v.valve >= *c.valve_at_least)) || (c.valve_at_most && !(v.valve <= *c.valve_at_most))) {
		return false;
	}
	if ((c.collar_at_least && !(v.air >= *c.collar_at_least)) || (c.collar_at_most && !(v.air <= *c.collar_at_most))) { // (Stage 523)
		return false;
	}
	if ((c.capped && v.screwed != *c.capped) || (c.pumping && v.pumping != *c.pumping)) { // (Stage 101)
		return false;
	}
	if ((c.above_c && !(v.celsius > *c.above_c)) || (c.below_c && !(v.celsius < *c.below_c))) {
		return false;
	}
	if ((c.liquid_above_ml && !(v.liquid_ml > *c.liquid_above_ml)) || (c.liquid_below_ml && !(v.liquid_ml < *c.liquid_below_ml))) {
		return false;
	}
	if (c.drained) { // (Stage 773) what its paper and its residue keep, and a drop at its tip
		if (!(v.liquid_ml < kept_ml(v) + DRAINED_DROP_ML) != !*c.drained) {
			return false;
		}
	}
	if (!c.species.empty()) {
		const double g = grams(v, c.species) + (c.walls.value_or(false) ? grams_on_walls(v, c.species) : 0.0);
		if ((c.above_g && !(g > *c.above_g)) || (c.below_g && !(g < *c.below_g)) || (c.purity_above && !(purity(v, c.species) > *c.purity_above))) {
			return false;
		}
	}
	if (c.holds_only) {
		for (const SubstanceView &s : v.contents) {
			if (s.wall || !(s.mol > 0.0)) {
				continue;
			}
			bool listed = false, water = false;
			for (const std::string &name : *c.holds_only) {
				listed = listed || name == s.species;
				water = water || name == "water";
			}
			// (Stage 63) where water may be, so may its own ions: what is dissolved of hydrogen and oxygen alone; (Stage 64)
			// and what a listed substance is in water (carbon dioxide dissolved, and the hydrogen carbonate it makes): a
			// dissolved species whose every element but hydrogen and oxygen is a listed substance's
			if (!listed && water && s.phase == 'a') {
				const chem::SpeciesTable &table = table_of_item(x.view, v); // (Stage 148)
				const chem::SpeciesId id = table.find(s.species);
				bool own = table.has(id);
				for (int e = 0; own && e < table.element_count(); ++e) {
					const std::string_view symbol = table.element(e).symbol;
					if (table.species(id).atoms[static_cast<size_t>(e)] == 0 || symbol == "H" || symbol == "O") {
						continue;
					}
					bool given = false;
					for (const std::string &name : *c.holds_only) {
						const chem::SpeciesId other = table.find(name);
						given = given || (table.has(other) && table.species(other).atoms[static_cast<size_t>(e)] > 0);
					}
					own = given;
				}
				listed = own;
			}
			if (!listed) {
				return false;
			}
		}
	}
	return true;
}

std::string now_of(const Cond &c, const CondContext &x) {
	if (c.quantity) {
		const Quantity q = quantity_of(c);
		if (const std::optional<double> v = measure(x.view, q)) {
			if (q.what == "mark_off_ml") { // (Stage 1342) "5.01 mL short of the mark", not "-5.01 mL"; thousandths within 0.01
				const std::string off = fmt(std::fabs(*v) >= 0.01 ? "%.2f" : "%.3f", std::fabs(*v));
				return off == "0.000" ? std::string("at the mark") : off + (*v < 0.0 ? " mL short of the mark" : " mL over the mark");
			}
			return shown(q, *v);
		}
	}
	if (!c.item.empty()) {
		if (const ItemView *v = item_of(x.view, c.item)) {
			if (!c.species.empty() && c.purity_above) {
				return fmt("%.3f%%", 100.0 * purity(*v, c.species));
			}
			if (!c.species.empty() && (c.above_g || c.below_g)) {
				return fmt("%.3f g", grams(*v, c.species) + (c.walls.value_or(false) ? grams_on_walls(*v, c.species) : 0.0));
			}
			if (c.above_c || c.below_c) {
				return fmt("%.1f C", v->celsius);
			}
			if (c.liquid_above_ml || c.liquid_below_ml) {
				return fmt("%.1f mL", v->liquid_ml);
			}
			if (c.valve_at_least || c.valve_at_most) {
				return fmt("valve %.0f%%", 100.0 * v->valve);
			}
			if (c.collar_at_least || c.collar_at_most) {
				return fmt("air %.0f%%", 100.0 * v->air);
			}
		}
	}
	if (c.speed_at_least) {
		return fmt("%.0fx", x.speed);
	}
	for (const Cond &a : c.all) {
		const std::string s = now_of(a, x);
		if (!s.empty()) {
			return s;
		}
	}
	return {};
}

} // namespace lab
