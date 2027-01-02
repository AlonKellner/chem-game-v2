// (Stage 182, GAME_SPEC §13; docs/TDD_182_KINDS.md) The item kinds written as their components: each kind once
#include "kinds.hpp"

#include "lab/draw.hpp"
#include "lab/refraction.hpp"
#include "lab/scan.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <limits>
#include <optional>

namespace lab {

namespace {

constexpr double ROD_AIR_W_M2K = 10.0; // (Stage 110) a rod's side to the room's air, still air's (a design value)

json maybe(const std::optional<double> &v) {
	return v ? json(*v) : json(nullptr);
}

// ------------------------------------------------------------- an electrode (Stage 110)

bool build_electrode(Lab::Impl &m, const json &j, Item &x, KindBuild &k, std::string &why) {
	// a rod of its material's metal (the core's size), a cell at the room's temperature, losing its heat to the room's
	// air from its side
	x.material = j.value("material", std::string());
	const int32_t material = k.table.electrodes().material_of(x.material); // (Stage 478: the lab's table's)
	if (material < 0) {
		why = "item \"" + x.id + "\": an electrode's material is one of data/electrodes.json's (zinc, copper, graphite)";
		return false;
	}
	const chem::Circuit::Electrode rod;
	const SpeciesId metal = k.table.electrodes().materials()[static_cast<size_t>(material)].metal;
	const double mol = 3.14159265358979323846 * rod.radius * rod.radius * rod.length / molar_volume_at(k.table, k.table.species(metal), k.room_kelvin);
	bool fits = false;
	const Amount metal_amount = amount_from_mol(mol, fits);
	if (!fits) {
		why = "item \"" + x.id + "\": its rod holds more than an amount can";
		return false;
	}
	x.cell = k.b.add_cell(x.id);
	k.b.set_amount(x.cell, metal, metal_amount).set_temperature(x.cell, k.room_kelvin);
	k.b.add_edge(x.cell, m.air, PHASES_NONE, ROD_AIR_W_M2K * 2.0 * 3.14159265358979323846 * rod.radius * rod.length);
	return true;
}

void view_electrode(const Lab::Impl &, const Item &x, ItemView &v) {
	v.material = x.material;
}

void report_electrode(const Lab::Impl &m, const Item &x, json &j) {
	// its metal, where it stands, its metal's grams
	j["material"] = x.material;
	j["in"] = x.place == Place::In && x.stands_in >= 0 ? json(m.items[static_cast<size_t>(x.stands_in)].id) : json(nullptr);
	double grams = 0.0;
	const CellState &cell = m.world().snapshot_cell(x.cell);
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		grams += static_cast<double>(cell.amount[s]) * MOL_PER_QUANTUM * static_cast<double>(m.table().molar_mass_ug(SpeciesId{ static_cast<int32_t>(s) })) * 1e-6;
	}
	j["metal_g"] = grams;
}

// ------------------------------------------------------------- a multimeter (Stage 110, 151)

// (Stage 1559) a mark: the bench's, clamped where it is put
bool build_mark(Lab::Impl &, const json &j, Item &x, KindBuild &, std::string &why) {
	if (!j.contains("label") || !j.at("label").is_string() || j.at("label").get<std::string>().empty()) {
		why = "item \"" + x.id + "\": a mark's label is its letter, some text";
		return false;
	}
	x.label = j.at("label").get<std::string>();
	x.clamped = true;
	return true;
}

bool build_nothing(Lab::Impl &, const json &, Item &, KindBuild &, std::string &) {
	return true; // no matter, no cell, no edge
}

void circuit_meter(const Lab::Impl &, const Item &, int32_t first, chem::Circuit &c) {
	// its input across com and v, and its mA input's burden to com (Stage 151)
	const instruments::Multimeter meter = instruments::multimeter();
	c.elements.push_back(chem::Circuit::Element{ chem::Circuit::Element::Kind::Meter, first + 1, first, meter.input_ohms });
	c.elements.push_back(chem::Circuit::Element{ chem::Circuit::Element::Kind::Meter, first + 2, first, meter.burden_ohms });
}

void view_meter(const Lab::Impl &m, const Item &x, ItemView &v) {
	v.volts = m.meter_reading(x);
	v.amps = m.meter_amps_reading(x);
}

void report_meter(const Lab::Impl &m, const Item &x, json &j) {
	// the truth across its terminals, what it shows
	j["volts"] = maybe(m.meter_volts(x));
	j["display_v"] = maybe(m.meter_reading(x));
	j["amps"] = maybe(m.meter_amps(x)); // (Stage 151)
	j["display_a"] = maybe(m.meter_amps_reading(x));
}

// ------------------------------------------------------------- an LED and a resistor (Stage 140)

bool build_led(Lab::Impl &, const json &, Item &x, KindBuild &, std::string &) {
	x.ohms = 0.0;
	return true;
}

bool build_resistor(Lab::Impl &, const json &j, Item &x, KindBuild &, std::string &why) {
	x.ohms = j.value("ohms", 10.0);
	if (!(x.ohms > 0.0 && x.ohms < 1e9)) {
		why = "item \"" + x.id + "\": a resistor's \"ohms\" is above nought";
		return false;
	}
	return true;
}

void circuit_led(const Lab::Impl &, const Item &, int32_t first, chem::Circuit &c) {
	// its junction from its anode to its cathode behind its series resistance
	const instruments::Led led = instruments::led();
	chem::Circuit::Element e{ chem::Circuit::Element::Kind::Diode, first, first + 1, led.series_ohms };
	e.saturation = led.saturation_a;
	e.ideality = led.ideality;
	c.elements.push_back(e);
}

void circuit_resistor(const Lab::Impl &, const Item &x, int32_t first, chem::Circuit &c) {
	c.elements.push_back(chem::Circuit::Element{ chem::Circuit::Element::Kind::Resistor, first, first + 1, x.ohms });
}

void view_element(const Lab::Impl &m, const Item &x, ItemView &v) {
	v.amps = m.element_amps(x); // the current through it
	v.ohms = x.ohms;
}

void report_led(const Lab::Impl &m, const Item &x, json &j) {
	j["amps"] = maybe(m.element_amps(x));
}

void report_resistor(const Lab::Impl &m, const Item &x, json &j) {
	j["amps"] = maybe(m.element_amps(x));
	j["ohms"] = x.ohms;
}

// ------------------------------------------------------------- a bench supply (Stage 151)

bool build_supply(Lab::Impl &, const json &j, Item &x, KindBuild &, std::string &why) {
	// no matter, no cell; its work the mains' (along an edge to each electrode)
	const instruments::Supply ps = instruments::supply();
	x.set_volts = j.value("volts", 0.0);
	x.set_amps = j.value("amps", 0.1);
	if (!(x.set_volts >= 0.0 && x.set_volts <= ps.range_v) || !(x.set_amps > 0.0 && x.set_amps <= ps.range_a)) {
		why = "item \"" + x.id + "\": a supply is set within its range (0 to 30 V, above 0 to 3 A)";
		return false;
	}
	return true;
}

void circuit_supply(const Lab::Impl &m, const Item &x, int32_t first, chem::Circuit &c) {
	// its positive and its negative, its output as it is
	chem::Circuit::Element e{ chem::Circuit::Element::Kind::Supply, first, first + 1, instruments::supply().output_ohms };
	m.supply_output(x, e.volts, e.amps);
	c.elements.push_back(e);
}

void view_supply(const Lab::Impl &m, const Item &x, ItemView &v) {
	double volts = 0.0, amps = 0.0; // what it reads back
	m.supply_reading(x, volts, amps);
	v.volts = volts;
	v.amps = amps;
	v.set_volts = x.set_volts;
	v.set_amps = x.set_amps;
}

void report_supply(const Lab::Impl &m, const Item &x, json &j) {
	// its settings, its output as it is, what it reads back
	double out_v = 0.0, limit = 0.0, now_v = 0.0, now_a = 0.0, read_v = 0.0, read_a = 0.0;
	m.supply_output(x, out_v, limit);
	m.supply_now(x, now_v, now_a);
	m.supply_reading(x, read_v, read_a);
	j["set_volts"] = x.set_volts;
	j["set_amps"] = x.set_amps;
	j["volts"] = now_v;
	j["amps"] = now_a;
	j["display_v"] = read_v;
	j["display_a"] = read_a;
	j["constant_current"] = now_a >= 0.99 * limit; // (its current at its limit: its CC lamp)
}

std::optional<Stated> stated_supply(const ItemView &, std::string_view what, double reading) {
	// a supply's read-back: within a share of it and an offset, to its step (an error a share of the truth, stated from
	// the reading: notebook.cpp's of_truth)
	if (what != "volts" && what != "amps") {
		return std::nullopt;
	}
	const instruments::Supply p = instruments::supply();
	const bool volts = what == "volts";
	const double step = volts ? p.step_v : p.step_a, offset = volts ? p.offset_v : p.offset_a, share = volts ? p.accuracy_v : p.accuracy_a;
	const double x = std::fabs(reading);
	return Stated{ "supply", share * (x + offset + 0.5 * step) / (1.0 - share) + offset, step };
}

// ------------------------------------------------------------- the spectral viewer (Stage 42), a thermal camera (Stage 48)

void report_thermal(const Lab::Impl &, const Item &item, json &j) {
	// a thermal camera (Stage 48): where its frame is, its settings
	const ThermalSettings &t = item.thermal;
	j["frame"] = t.frame_room ? json{ { "room", { t.frame_x, t.frame_y } } } : json("home");
	j["settings"] = { { "palette", t.palette }, { "emissivity", t.emissivity }, { "reflected_c", t.reflected_c ? json(*t.reflected_c) : json("room") }, { "markers", t.markers },
		{ "range", t.locked ? "lock" : "auto" }, { "level_c", t.level_c }, { "span_c", t.span_c }, { "gain", t.gain } };
}

void report_viewer(const Lab::Impl &, const Item &item, json &j) {
	// the spectral viewer (Stage 42): where its probe is fixed
	j["probe"] = !item.probe_on.empty() ? json{ { "on", item.probe_on }, { "at", { item.probe_u, item.probe_v } } }
				 : item.probe_room		? json{ { "at", { item.probe_u, item.probe_v } } }
										: json("holder");
}

void release_thermal(Lab::Impl &, Item &v) {
	if (v.place != Place::Bench) {
		v.thermal.frame_room = false; // a camera off the bench: its frame goes back over its screen (Stage 48)
	}
}

void release_viewer(Lab::Impl &m, Item &v) {
	if (v.probe_on.empty() && !v.probe_room) {
		return;
	}
	const bool gone = !v.probe_on.empty() && m.find(v.probe_on) < 0 && m.find_part(v.probe_on) < 0 && m.find_binned(v.probe_on) < 0;
	if (gone || v.place == Place::Cabinet || v.place == Place::Trash || v.place == Place::Outbox) {
		v.probe_on.clear();
		v.probe_room = false;
		v.probe_u = v.probe_v = 0.0;
	}
}

// ------------------------------------------------------------- a balance (Stage 50)

bool build_balance(Lab::Impl &, const json &j, Item &x, KindBuild &, std::string &why) {
	// no matter, no cell, no edge; of a model of data/instruments.json
	x.model = j.value("model", instruments::balances().front().name);
	if (instruments::balance(x.model) == nullptr) {
		why = "item \"" + x.id + "\": there is no balance of the model \"" + x.model + "\"";
		return false;
	}
	return true;
}

void view_balance(const Lab::Impl &m, const Item &item, ItemView &v) {
	// its model, its load's conventional mass, its display while it is on the bench
	const instruments::Balance &model = *instruments::balance(item.model);
	v.model = item.model;
	v.readability_g = model.readability_g;
	v.capacity_g = model.capacity_g;
	v.linearity_g = model.linearity_g;
	v.gross_g = m.gross_g(item);
	v.tare_g = item.tare;
	if (item.tare_under >= 0 && item.tare_under == item.under) { // (Stage 1460: what its vessel's level was as it was tared)
		v.tare_ml = item.tare_ml;
	}
	v.overload = v.gross_g > model.capacity_g;
	if (item.place == Place::Bench || item.place == Place::Under) {
		// (Stage 405: its linearity nought where I1a is off, every digit where I1b is)
		v.display_g = instruments::display_g(model, v.gross_g, item.tare, m.drawn(item, knobs::Knob::ReadingError, item.id + ":linearity"), !v.read_exact);
	}
}

void report_balance(const Lab::Impl &m, const Item &item, json &j) {
	// what it is under, its load's conventional mass, its tare, its display
	const ItemView v = m.item_view(item, false, false);
	j["model"] = item.model;
	j["under"] = item.under >= 0 ? json(m.items[static_cast<size_t>(item.under)].id) : json(nullptr);
	j["gross_g"] = v.gross_g;
	j["tare_g"] = item.tare;
	j["display_g"] = v.display_g ? json(*v.display_g) : json(nullptr);
}

std::optional<double> measure_balance(const ItemView &v, std::string_view what) {
	return what == "reads_g" && !v.overload ? v.display_g : std::nullopt; // its display: none while it is off
}

std::optional<Stated> stated_balance(const ItemView &v, std::string_view what, double reading) {
	if (what != "reads_g") {
		return std::nullopt;
	}
	// its linearity in proportion to the load less the tare, at most its linearity (OIML D 28)
	const double x = std::fabs(reading);
	const double r = v.readability_g;
	const double a = v.capacity_g > 0.0 ? v.linearity_g * std::clamp((x + 0.5 * r + v.linearity_g) / v.capacity_g, 0.0, 1.0) : 0.0;
	return Stated{ v.model.empty() ? std::string("balance") : "balance (" + v.model + ")", a, r };
}

// ------------------------------------------------------------- a spectrophotometer (Stage 55, 56)

bool build_spectro(Lab::Impl &, const json &j, Item &x, KindBuild &, std::string &why) {
	// no matter, no cell, no edge; set at a wavelength, not yet blanked
	x.nm = j.value("nm", 600.0);
	if (!(x.nm >= spectro::model().first_nm && x.nm <= spectro::model().last_nm)) {
		why = "item \"" + x.id + "\": its wavelength is within its range";
		return false;
	}
	return true;
}

void view_spectro(const Lab::Impl &m, const Item &item, ItemView &v) {
	// its wavelength, its blank's, what it reads while it is on the bench
	v.nm = item.nm;
	v.blank_nm = item.blank_nm;
	v.blanked = item.blank > 0.0;
	if (std::isfinite(item.holder_c)) {
		v.holder_c = item.holder_c; // (Stage 56)
	}
	if (v.blanked && (item.place == Place::Bench || item.place == Place::Under)) {
		spectro::Model model = spectro::model();
		model.resolution = v.read_exact ? 0.0 : model.resolution;
		v.absorbance = spectro::reading(model, m.spectro_signal(item), item.blank);
		v.overload = !v.absorbance;
	}
}

void report_spectro(const Lab::Impl &m, const Item &item, json &j) {
	// what is in its well, its wavelength, its blank's, what it reads
	const ItemView v = m.item_view(item, false, false);
	j["under"] = item.under >= 0 ? json(m.items[static_cast<size_t>(item.under)].id) : json(nullptr);
	j["nm"] = item.nm;
	j["blank_nm"] = v.blanked ? json(item.blank_nm) : json(nullptr);
	j["absorbance"] = v.absorbance ? json(*v.absorbance) : json(nullptr);
}

std::optional<double> measure_spectro(const ItemView &v, std::string_view what) {
	// what it reads, what it is set to (holder: Stage 56)
	return what == "nm" ? std::optional<double>(v.nm) : what == "absorbance" ? v.absorbance : what == "holder" ? v.holder_c : std::nullopt;
}

void step_spectro(Lab::Impl &m, Item &x) {
	// its cell holder (Stage 56): a heater along an edge from the mains to the cuvette in its well while it is set
	const bool wanted = std::isfinite(x.holder_c) && x.under >= 0 && (x.place == Place::Under) && m.items[static_cast<size_t>(x.under)].pours_into < 0 &&
			m.mains.index >= 0;
	if (!wanted) {
		if (x.heats.index >= 0) {
			m.world().disconnect(x.heats);
			x.heats = EdgeId{};
		}
		return;
	}
	const Item &cuvette = m.items[static_cast<size_t>(x.under)];
	// into its lowest layer (a column's, Stage 47): a holder warms the cell from its foot up, and warmth below
	// overturns through the column
	CellId lowest = cuvette.cell;
	for (const CellId c : m.layers_of(cuvette)) {
		if (m.layered_cell(c)) {
			lowest = c;
		}
	}
	if (x.heats.index >= 0 && m.world().edges()[static_cast<size_t>(x.heats.index)].b.index != lowest.index) {
		m.world().disconnect(x.heats); // another cuvette in its well, or another layer at its foot
		x.heats = EdgeId{};
	}
	if (x.heats.index < 0) {
		EdgeId edge;
		if (m.world().connect(m.mains, lowest, PHASES_NONE, &edge) != Refusal::None) {
			return;
		}
		x.heats = edge;
	}
	const spectro::Model &model = spectro::model();
	const double under = x.holder_c + 273.15 - m.kelvin(cuvette);
	m.world().set_power(x.heats, std::clamp(model.holder_gain_w_k * under, 0.0, model.holder_most_w));
}

// (Stage 591) its heater follows the cuvette's temperature as a step began: a step no longer than the loop's own time,
// the cuvette's heat capacity over the heater's gain (some 3 s for 3.5 mL), or it heats past its set point
int64_t longest_spectro(const Lab::Impl &m, const Item &x) {
	if (x.heats.index < 0) {
		return std::numeric_limits<int64_t>::max();
	}
	const CellId heated = m.world().edges()[static_cast<size_t>(x.heats.index)].b;
	const double capacity = chem::thermal_state(m.table(), m.world().snapshot_cell(heated), &m.world().meta(heated)).heat_capacity;
	const double loop_s = capacity / spectro::model().holder_gain_w_k;
	return loop_s > 0.0 && std::isfinite(loop_s) ? std::max<int64_t>(1, static_cast<int64_t>(loop_s * chem::TICKS_PER_SECOND)) : std::numeric_limits<int64_t>::max();
}

// ------------------------------------------------------------- a rack (Stage 423)

} // namespace

// (Stage 423, GAME_SPEC §13 rack) each of its places, what it holds there (an index; -1: none)
std::vector<int> places_of(const Lab::Impl &m, const Item &x) {
	const KindDef *k = kind_def(x.kind);
	std::vector<int> out(static_cast<size_t>(k != nullptr ? k->places : 0), -1);
	const ptrdiff_t at = &x - m.items.data();
	if (at < 0 || at >= static_cast<ptrdiff_t>(m.items.size())) {
		return out; // (not one of the lab's items: a copy)
	}
	for (size_t i = 0; i < m.items.size(); ++i) {
		const Item &o = m.items[i];
		if (o.held_by == at && o.held_at >= 1 && o.held_at <= static_cast<int>(out.size())) {
			out[static_cast<size_t>(o.held_at - 1)] = static_cast<int>(i);
		}
	}
	return out;
}

namespace {

void view_rack(const Lab::Impl &m, const Item &x, ItemView &v) {
	v.places = places_of(m, x);
}

void report_rack(const Lab::Impl &m, const Item &x, json &j) {
	// each place, what it holds
	json places = json::array();
	for (const int held : places_of(m, x)) {
		places.push_back(held >= 0 ? json(m.items[static_cast<size_t>(held)].id) : json(nullptr));
	}
	j["places"] = places;
}

// ------------------------------------------------------------- a centrifuge (Stage 468)

void view_centrifuge(const Lab::Impl &m, const Item &x, ItemView &v) {
	namespace cf = centrifuge;
	v.places = places_of(m, x);
	ItemView::Spin &s = v.spin;
	const double now = m.spun_s(x, m.world().ticks());
	s.lid_open = x.lid_open;
	const cf::Rotor &r = rotor_of(x.kind);
	s.rpm = x.run.running() ? cf::rpm_at(x.run, now, r) : 0.0;
	s.rcf = cf::rcf(cf::omega2_of(s.rpm), r);
	s.turning = m.turning(x); // (Stage 474: a run under way, from its start to its rest, as its lid's lock has it; at its first instant its speed is nought)
	s.set_rpm = x.run.rpm;
	s.timer_s = x.run.timer_s;
	s.tripped = x.run.coast && s.turning;
	s.imbalance_g = s.turning ? m.imbalance_g(x) : 0.0;
	s.shaking = s.turning && s.imbalance_g > r.shakes_g;
	if (s.turning && cf::stops_at(x.run) < cf::NEVER) {
		s.left_s = std::max(0.0, cf::stops_at(x.run) - now);
	}
}

void report_centrifuge(const Lab::Impl &m, const Item &x, json &j) {
	json places = json::array();
	for (const int held : places_of(m, x)) {
		places.push_back(held >= 0 ? json(m.items[static_cast<size_t>(held)].id) : json(nullptr));
	}
	j["places"] = places;
	j["lid"] = x.lid_open ? "open" : "shut";
	if (x.run.running()) {
		const double now = m.spun_s(x, m.world().ticks());
		j["rpm"] = centrifuge::rpm_at(x.run, now, rotor_of(x.kind));
		j["set_rpm"] = x.run.rpm;
		if (x.run.timer_s > 0.0) {
			j["timer_s"] = x.run.timer_s;
		}
		if (x.run.coast) {
			j["tripped"] = true;
		}
	}
}

// (Stage 508, GAME_SPEC §13 ultracentrifuge) its chamber: a reservoir at the temperature its bench sets it to (its
// refrigeration and heater hold it, as an oven's), with its tubes' heat links to it (Lab::Impl::set_fields)
bool build_ultracentrifuge(Lab::Impl &, const json &j, Item &x, KindBuild &k, std::string &why) {
	const centrifuge::Rotor &r = rotor_of(x.kind);
	const double celsius = j.value("celsius", 20.0);
	if (!(celsius >= r.least_c && celsius <= r.most_c)) {
		why = "item \"" + x.id + "\": an ultracentrifuge's chamber is set to a temperature from " + text_of("%.0f", r.least_c) + text_of(" to %.0f C", r.most_c);
		return false;
	}
	x.cell = k.b.add_reservoir(x.id, celsius + 273.15);
	return true;
}

void view_ultracentrifuge(const Lab::Impl &m, const Item &x, ItemView &v) {
	view_centrifuge(m, x, v);
	v.spin.chamber_c = m.world().meta(x.cell).reservoir_temperature - 273.15;
}

void report_ultracentrifuge(const Lab::Impl &m, const Item &x, json &j) {
	report_centrifuge(m, x, j);
	j["chamber_c"] = m.world().meta(x.cell).reservoir_temperature - 273.15;
}

// (Stage 546, GAME_SPEC §13 analytical ultracentrifuge) its scan: set at a wavelength and a radius; while its rotor turns at
// its least speed or more, the absorbance of the cell in its first place against radius
bool build_analytical(Lab::Impl &m, const json &j, Item &x, KindBuild &k, std::string &why) {
	x.nm = j.value("nm", 542.0);
	x.scan_mm = j.value("mm", 65.0);
	const scan::Model &s = scan::model();
	if (!(x.nm >= s.first_nm && x.nm <= s.last_nm) || !(x.scan_mm >= s.inner_mm && x.scan_mm <= s.outer_mm)) {
		why = "item \"" + x.id + "\": its scan's wavelength and radius are within its range";
		return false;
	}
	return build_ultracentrifuge(m, j, x, k, why);
}

void view_analytical(const Lab::Impl &m, const Item &x, ItemView &v) {
	view_ultracentrifuge(m, x, v);
	v.nm = x.nm;
	v.scan.mm = x.scan_mm;
	v.scan.a = m.scan_of(x, m.unlit ? nullptr : &v.scan.seen); // (Stage 1287: its colours drawn, never read)
	if (v.scan.a.empty()) {
		return;
	}
	const scan::Model &s = scan::model();
	const auto to = [&](double value, double step) { return v.read_exact ? value : std::round(value / step) * step; };
	const std::vector<double> &mm = scan::radii();
	const double along = std::clamp((x.scan_mm - s.inner_mm) / s.step_mm, 0.0, static_cast<double>(mm.size() - 1));
	const size_t i = std::min(static_cast<size_t>(along), mm.size() - 2);
	const double part = along - static_cast<double>(i), a = v.scan.a[i], b = v.scan.a[i + 1];
	if (a >= 0.0 && b >= 0.0) {
		const double at = a + (b - a) * part;
		v.overload = at > s.most;
		v.absorbance = v.overload ? std::nullopt : std::optional<double>(to(at, s.resolution));
	}
	if (const std::optional<scan::Boundary> front = scan::boundary(mm, v.scan.a)) {
		v.scan.front_mm = to(front->middle_mm, s.radius_mm);
		v.scan.spread_mm = to(front->spread_mm, s.radius_mm);
	}
}

void report_analytical(const Lab::Impl &m, const Item &x, json &j) {
	report_ultracentrifuge(m, x, j);
	const ItemView v = m.item_view(x, false, false);
	const auto maybe = [](const std::optional<double> &value) { return value ? json(*value) : json(nullptr); };
	j["nm"] = x.nm;
	j["scan_mm"] = x.scan_mm;
	j["absorbance"] = maybe(v.absorbance);
	j["front_mm"] = maybe(v.scan.front_mm);
	j["spread_mm"] = maybe(v.scan.spread_mm);
}

std::optional<double> measure_analytical(const ItemView &v, std::string_view what) {
	return what == "rpm"		 ? std::optional<double>(v.spin.rpm)
			: what == "rcf"		 ? std::optional<double>(v.spin.rcf)
			: what == "nm"		 ? std::optional<double>(v.nm)
			: what == "absorbance" ? v.absorbance
			: what == "scan_mm"	 ? std::optional<double>(v.scan.mm)
			: what == "front_mm" ? v.scan.front_mm
			: what == "spread_mm" ? v.scan.spread_mm
								  : std::nullopt;
}

std::optional<Stated> stated_analytical(const ItemView &, std::string_view what, double) {
	const scan::Model &s = scan::model();
	return what == "absorbance" ? std::optional<Stated>(Stated{ "analytical ultracentrifuge", 0.0, s.resolution })
			: what == "front_mm" || what == "spread_mm" ? std::optional<Stated>(Stated{ "analytical ultracentrifuge", 0.0, s.radius_mm })
														  : std::nullopt;
}

std::optional<double> measure_centrifuge(const ItemView &v, std::string_view what) {
	return what == "rpm" ? std::optional<double>(v.spin.rpm) : what == "rcf" ? std::optional<double>(v.spin.rcf) : std::nullopt;
}

// ------------------------------------------------------------- a refractometer, a density meter (Stage 474)

// (GAME_SPEC §13 refractometer, density meter) a cell of its own: its prisms' sample, or its U-tube's; sealed, its heat
// the room's air's (a refractometer's prisms a bath's, not drawn: little)
constexpr double PRISM_AIR_W_K = 0.05; // (design: a few drops between two glass prisms on their metal housing)

bool build_sampler(Lab::Impl &m, const json &, Item &x, KindBuild &k, std::string &) {
	x.cell = k.b.add_cell(x.id); // (empty: no temperature until a sample comes)
	k.b.add_edge(x.cell, m.air, PHASES_NONE, x.kind == Kind::DensityMeter ? instruments::density_meter().cell_w_k : PRISM_AIR_W_K);
	return true;
}

// (Stage 1027) whose sample: what stands on the pan or in the well, or the vessel a sample was last drawn from
std::string sample_standing(const Lab::Impl &m, const Item &x) {
	return x.under >= 0 ? m.items[static_cast<size_t>(x.under)].id : std::string();
}

std::string sample_drawn(const Lab::Impl &, const Item &x) {
	return x.sampled_from;
}

void view_refractometer(const Lab::Impl &m, const Item &x, ItemView &v) {
	// (its sample's index at its line, at its prisms' temperature, against the room's air; nothing under its least drops)
	const instruments::Refractometer r = instruments::refractometer();
	const CellState &state = m.world().snapshot_cell(x.cell);
	v.sample.ml = draw::solution_m3(m.table(), state, m.kelvin(x.cell)) * 1e6; // (as it was drawn)
	if (!(v.sample.ml >= r.least_drops * r.drop_ml * (1.0 - 1e-3)) || !(x.place == Place::Bench)) {
		return;
	}
	const double n = refraction::index_d(m.table(), state, r.prism_c + 273.15) / instruments::air_index(r, m.kelvin(m.air), m.world().room_pressure());
	const double read = instruments::rounded(n + r.accuracy * m.drawn(x, knobs::Knob::ReadingError, x.id + ":nd"), m.digits(x, r.resolution));
	if (read >= r.low && read <= r.high) {
		v.sample.nd = read;
	}
}

void view_density_meter(const Lab::Impl &m, const Item &x, ItemView &v) {
	// (what fills its U-tube at its own temperature: a suspension's solids with its liquid; nothing short of its sample)
	const instruments::DensityMeter d = instruments::density_meter();
	const CellState &state = m.world().snapshot_cell(x.cell);
	const double kelvin = m.kelvin(x.cell);
	const double liquid = draw::solution_m3(m.table(), state, kelvin), solid = m.solid_m3(state); // (as it was drawn)
	v.sample.ml = (liquid + solid) * 1e6;
	if (!(x.place == Place::Bench) || !(v.sample.ml > 0.0)) {
		return;
	}
	const double c = instruments::rounded(kelvin - 273.15 + d.accuracy_c * m.drawn(x, knobs::Knob::ReadingError, x.id + ":meter_c"), m.digits(x, d.resolution_c));
	v.sample.celsius = c;
	if (!(v.sample.ml >= d.sample_ml * (1.0 - 1e-3)) || c < d.low_c || c > d.high_c) { // (its U-tube full: to a thousandth, its sample warmed or cooled since it was drawn)
		return;
	}
	double grams = m.liquid_g(state);
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		const SpeciesDef &def = m.table().species(SpeciesId{ static_cast<int32_t>(s) });
		if (state.amount[s] > 0 && !def.wall && def.phase == Phase::Solid) {
			grams += static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * static_cast<double>(m.table().molar_mass_ug(SpeciesId{ static_cast<int32_t>(s) })) * 1e-6;
		}
	}
	const double rho = grams / ((liquid + solid) * 1e6);
	const double read = instruments::rounded(rho + d.accuracy * m.drawn(x, knobs::Knob::ReadingError, x.id + ":g_cm3"), m.digits(x, d.resolution));
	if (read >= d.low && read <= d.high) {
		v.sample.g_cm3 = read;
	}
}

void report_sampler(const Lab::Impl &m, const Item &x, json &j) {
	const ItemView v = m.item_view(x, false, false);
	j["sample_ml"] = v.sample.ml;
	if (x.kind == Kind::Refractometer) {
		j["nd"] = maybe(v.sample.nd);
	} else {
		j["g_cm3"] = maybe(v.sample.g_cm3);
		j["meter_c"] = maybe(v.sample.celsius);
	}
}

std::optional<double> measure_sampler(const ItemView &v, std::string_view what) {
	return what == "nd" ? v.sample.nd : what == "g_cm3" ? v.sample.g_cm3 : what == "meter_c" ? v.sample.celsius : what == "sample_ml" ? std::optional<double>(v.sample.ml) : std::nullopt;
}

std::optional<Stated> stated_sampler(const ItemView &v, std::string_view what, double) {
	if (what == "nd") {
		const instruments::Refractometer r = instruments::refractometer();
		return Stated{ "refractometer (ATAGO NAR-1T)", r.accuracy, v.read_exact ? 0.0 : r.resolution };
	}
	const instruments::DensityMeter d = instruments::density_meter();
	if (what == "g_cm3") {
		return Stated{ "density meter (Anton Paar DMA 35)", d.accuracy, v.read_exact ? 0.0 : d.resolution };
	}
	if (what == "meter_c") {
		return Stated{ "density meter (Anton Paar DMA 35)", d.accuracy_c, v.read_exact ? 0.0 : d.resolution_c };
	}
	return std::nullopt;
}

// the kinds written as their components, in the enum's order
// ------------------------------------------------------------- a water tap (Stage 1164)

// (GAME_SPEC §13 water tap) its cell is its main's: 90 L of water at the room's temperature, its
// own like any other cell's; what its handle lets out leaves through the air as an outlet's does (`aired`), into what
// stands under its spout or onto the floor there
bool build_tap(Lab::Impl &, const json &, Item &x, KindBuild &k, std::string &) {
	x.cell = k.b.add_cell(x.id);
	bool fits = true;
	k.b.set_amount(x.cell, k.table.find("water"), amount_from_mol(instruments::water_tap().main_mol, fits));
	k.b.set_temperature(x.cell, k.room_kelvin);
	return fits;
}

// (Stage 1373) its sink drains as an outlet does (Stage 52): Torricelli's through a sharp-edged orifice of its drain's
// bore, under its water's depth over its floor (what it holds over its floor's area)
void drain_sink(Lab::Impl &m, Item &x) {
	const instruments::WaterTap t = instruments::water_tap();
	const double floor_m2 = Lab::Impl::sink_floor_cm2() * 1e-4;
	if (x.sink.index < 0 && x.place == Place::Bench && !m.world().mid_step()) {
		// made as a puddle's cell is, with its first step on the bench: open to the room, its heat to the room's as a
		// puddle's to the plate under it, over the sink's floor; and where its drain goes
		Refusal why = Refusal::None;
		x.sink = m.world().add_cell(x.id + "~sink", m.world().open_meta(), &why);
		CHEM_ASSERT(why == Refusal::None, refusal_text(why));
		x.drain = m.world().add_cell(x.id + "~drain", m.world().open_meta(), &why);
		CHEM_ASSERT(why == Refusal::None, refusal_text(why));
		for (const CellId c : { x.sink, x.drain }) {
			why = m.world().connect(c, m.room, PHASES_NONE, nullptr, Lab::Impl::PUDDLE_W_M2K * floor_m2);
			CHEM_ASSERT(why == Refusal::None, refusal_text(why));
		}
		why = m.world().connect_drain(x.sink, x.drain);
		CHEM_ASSERT(why == Refusal::None, refusal_text(why));
	}
	if (x.sink.index < 0) {
		return;
	}
	EdgeId edge;
	const std::span<const Edge> edges = m.world().edges();
	for (size_t e = 0; e < edges.size(); ++e) {
		if (edges[e].drain && edges[e].a == x.sink && edges[e].b == x.drain) {
			edge = EdgeId{ static_cast<int32_t>(e) };
		}
	}
	if (edge.index < 0) {
		return;
	}
	// what stands over the film its floor keeps wet (which dries as a puddle does)
	const double over = std::max(m.liquid_m3(x.sink) - floor_m2 * 1e-3 * t.sink_film_mm, 0.0), bore_m = 1e-3 * t.drain_mm;
	const double rate = ORIFICE_CD * (PI * bore_m * bore_m / 4.0) * std::sqrt(2.0 * GRAVITY * over / floor_m2);
	drain_set(m.world().set_drain(edge, std::min(rate, over / m.sim->step_seconds()), 0.0, 0.0));
}

// (Stage 1378, GAME_SPEC §13 water tap: filling to a volume) as a hand does it: full open (or as far as asked) while far
// from it, eased over its last second, never more in a step than is still wanted, what is in the air from it counted;
// shut within FILL_WITHIN_ML. The vessel under it gone (moved, or another): shut, and said
constexpr double FILL_EASE_S = 1.0, FILL_LEAST = 0.01, FILL_WITHIN_ML = 0.05;

void step_fill(Lab::Impl &m, Item &x) {
	if (!(x.fill_to_ml > 0.0)) {
		return;
	}
	const int under = x.place == Place::Bench ? m.under_tap(x) : -1;
	if (under < 0 || under != x.fill_into) {
		x.cap = 0.0;
		x.fill_to_ml = 0.0;
		x.fill_into = -1;
		x.held_under = -1;
		m.note(Notice::Event, x.id, x.id + ": shut, nothing to fill under its spout");
		return;
	}
	// (what is in the air between: its cell's, the matter; `aloft` keeps what has landed a while, for the screen)
	const double aloft = x.owed_m3 + (x.aloft_cell.index >= 0 ? m.liquid_m3(x.aloft_cell) : 0.0);
	const Item &v = m.items[static_cast<size_t>(under)];
	const double left = x.fill_to_ml - (m.liquid_m3(v) + aloft) * 1e6, full = instruments::water_tap().full_ml_s;
	if (left <= FILL_WITHIN_ML) {
		x.cap = 0.0;
		m.note(Notice::Event, x.id, v.id + text_of(" filled to %.0f mL from ", x.fill_to_ml) + x.id);
		x.fill_to_ml = 0.0;
		x.fill_into = -1;
		x.held_under = -1;
		return;
	}
	x.cap = std::min({ x.fill_most, std::max(left / (full * FILL_EASE_S), FILL_LEAST), left / (full * m.sim->step_seconds()) });
}

void step_tap(Lab::Impl &m, Item &x) {
	drain_sink(m, x);
	step_fill(m, x);
	if (!(x.cap > 0.0) || x.place != Place::Bench || x.col < 0) {
		return; // (what is in the air still lands: air_lands)
	}
	const instruments::WaterTap t = instruments::water_tap();
	Lab::Impl::Outflow out;
	out.law = std::min(x.cap * t.full_ml_s * 1e-6, m.liquid_m3(x.cell) / m.sim->step_seconds());
	out.bore_cm = 0.1 * t.bore_mm;
	out.rim_cm = 0.1 * t.rim_mm;
	const int under = m.under_tap(x);
	m.aired(x, x.id, x.cell, out, x.cell, under >= 0 ? m.items[static_cast<size_t>(under)].cell : m.puddle_at(m.spout_x_cm(x)), under, -1.0);
}

// (Stage 1682) what a cell holds, by species, as a vessel's contents are read (mol, g, its phase; a solid apart from a solute)
std::vector<SubstanceView> contents_of(const Lab::Impl &m, CellId cell) {
	static const char PHASE[] = { 's', 'l', 'g', 'a' };
	std::vector<SubstanceView> out;
	if (cell.index < 0) {
		return out;
	}
	const SpeciesTable &table = m.table();
	const CellState &state = m.world().snapshot_cell(cell);
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		if (state.amount[s] == 0) {
			continue;
		}
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table.species(id);
		SubstanceView row;
		row.species = std::string(def.id);
		row.formula = chem::written(def.formula);
		row.phase = PHASE[static_cast<int>(def.phase)];
		row.wall = def.wall;
		row.mol = static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM;
		row.g = row.mol * static_cast<double>(table.molar_mass_ug(id)) * 1e-6;
		out.push_back(row);
	}
	return out;
}

void view_tap(const Lab::Impl &m, const Item &x, ItemView &v) {
	const int under = x.place == Place::Bench ? m.under_tap(x) : -1;
	v.runs_into = under >= 0 ? m.items[static_cast<size_t>(under)].id : std::string();
	v.sink_ml = x.sink.index >= 0 ? m.liquid_m3(x.sink) * 1e6 : 0.0;
	v.drained_ml = x.drain.index >= 0 ? m.liquid_m3(x.drain) * 1e6 : 0.0;
	v.sink_contents = contents_of(m, x.sink); // (Stage 1682)
	if (x.sink.index >= 0) {
		v.sink_holds = m.cell_layer(x.sink); // (Stage 1940)
		const CellState &state = m.world().snapshot_cell(x.sink);
		for (SubstanceView &row : v.sink_holds.contents) { // (a layer does not tell its solids' grains: without them a heap is clear)
			if (const SpeciesId id = m.table().find(row.species); row.phase == 's' && id.index >= 0) {
				row.particles = state.particles[static_cast<size_t>(id.index)];
				row.size_um = chem::particle_diameter(m.table(), state, id) * 1e6;
			}
		}
	}
	v.drain_contents = contents_of(m, x.drain);
}

void report_tap(const Lab::Impl &m, const Item &x, json &j) {
	j["open"] = x.cap;
	const int under = x.place == Place::Bench ? m.under_tap(x) : -1;
	j["under"] = under >= 0 ? json(m.items[static_cast<size_t>(under)].id) : json(nullptr);
	if (x.sink.index >= 0) { // (Stage 1373)
		j["sink_ml"] = m.liquid_m3(x.sink) * 1e6;
		j["drained_ml"] = m.liquid_m3(x.drain) * 1e6;
	}
}

std::optional<double> measure_tap(const ItemView &v, std::string_view what) {
	return what == "tap" ? std::optional<double>(100.0 * v.cap) : std::nullopt; // how far open, %, as a burette's (Stage 52)
}

const KindDef KINDS[] = {
	// (Stage 184) the spectral viewer: its screen, and its probe's holder beside it
	{ .kind = Kind::Viewer, .name = "viewer", .w = 7, .h = 4, .cell = false, .build = build_nothing, .report = report_viewer, .matter = false, .a = "a spectral viewer",
		.commands = { "probe" }, .words = { "viewer", "spectral" }, .release = release_viewer, .theme = "instruments" },
	// (Stage 184) a thermal camera: its case and screen
	{ .kind = Kind::Thermal, .name = "thermal", .w = 5, .h = 4, .cell = false, .build = build_nothing, .report = report_thermal, .matter = false, .a = "a thermal camera",
		.commands = { "frame", "thermal" }, .words = { "camera", "thermal", "infrared" }, .release = release_thermal, .theme = "instruments" },
	// (Stage 184) a balance: its pan and its display
	{ .kind = Kind::Balance, .name = "balance", .w = 4, .h = 2, .cell = false, .reads = { "reads_g" }, .build = build_balance, .view = view_balance, .report = report_balance,
		.stated = stated_balance, .under = true, .lift_cm = tubing::ON_BALANCE_CM, .matter = false, .a = "a balance", .commands = { "weigh", "unweigh", "tare" },
		.measure = measure_balance, .theme = "instruments", .sample_of = sample_standing },
	// (Stage 184) a spectrophotometer: its well and its displays
	{ .kind = Kind::Spectro, .name = "spectrophotometer", .w = 5, .h = 3, .cell = false, .reads = { "absorbance", "nm", "holder" }, .build = build_spectro, .view = view_spectro,
		.report = report_spectro, .under = true, .lift_cm = tubing::IN_SPECTRO_CM, .matter = false, .a = "a spectrophotometer",
		.commands = { "insert", "remove", "tune", "holder", "blank" }, .measure = measure_spectro, .step = step_spectro, .longest = longest_spectro, .theme = "instruments", .sample_of = sample_standing },
	{ .kind = Kind::Electrode, .name = "electrode", .w = 1, .h = 4, .cell = true, .rod = true, .build = build_electrode, .view = view_electrode, .report = report_electrode,
		.theme = "instruments" },
	{ .kind = Kind::Meter, .name = "multimeter", .w = 3, .h = 4, .cell = false, .ports = { "com", "v", "a" }, .reads = { "volts", "amps" }, .build = build_nothing,
		.circuit = circuit_meter, .view = view_meter, .report = report_meter, .theme = "instruments" },
	{ .kind = Kind::Supply, .name = "supply", .w = 4, .h = 3, .cell = false, .ports = { "pos", "neg" }, .reads = { "volts", "amps" }, .settings = { "set_volts", "set_amps" },
		.build = build_supply, .circuit = circuit_supply, .view = view_supply, .report = report_supply, .stated = stated_supply, .theme = "instruments" },
	{ .kind = Kind::Led, .name = "led", .w = 1, .h = 2, .cell = false, .ports = { "anode", "cathode" }, .reads = { "amps" }, .build = build_led, .circuit = circuit_led,
		.view = view_element, .report = report_led, .theme = "instruments" },
	{ .kind = Kind::Resistor, .name = "resistor", .w = 2, .h = 1, .cell = false, .ports = { "a", "b" }, .reads = { "amps" }, .build = build_resistor,
		.circuit = circuit_resistor, .view = view_element, .report = report_resistor, .theme = "instruments" },
	// (Stage 423) a test-tube rack: its six places along its foot; what it holds stands on the bench
	{ .kind = Kind::Rack, .name = "rack", .w = 6, .h = 2, .cell = false, .build = build_nothing, .view = view_rack, .report = report_rack, .matter = false, .a = "a rack",
		.commands = { "load", "unload" }, .words = { "rack", "tube", "holder", "stand" }, .theme = "glass", .places = 6 },
	// (Stage 945) a black matte card on a foot: a rack's six places before it, so faint precipitates show against black
	{ .kind = Kind::BlackCard, .name = "black_card", .w = 6, .h = 5, .cell = false, .build = build_nothing, .view = view_rack, .report = report_rack, .matter = false, .a = "a black card",
		.commands = { "load", "unload" }, .words = { "black", "card", "tile", "background", "precipitate", "tube" }, .theme = "glass", .places = 6 },
	// (Stage 468) a bench centrifuge: its housing and lid, six places in its swing-out rotor (data/centrifuges.json)
	{ .kind = Kind::Centrifuge, .name = "centrifuge", .w = 11, .h = 8, .cell = false, .reads = { "rpm", "rcf" }, .build = build_nothing, .view = view_centrifuge,
		.report = report_centrifuge, .matter = false, .a = "a centrifuge", .commands = { "load", "unload", "lid", "spin", "stop" },
		.words = { "centrifuge", "spin", "rotor", "separate", "sediment" }, .measure = measure_centrifuge, .theme = "instruments", .places = 6 },
	// (Stage 474) an Abbe refractometer (an ATAGO NAR-1T), its prisms' sample a cell of its own
	{ .kind = Kind::Refractometer, .name = "refractometer", .w = 4, .h = 8, .cell = true, .reads = { "nd" }, .build = build_sampler, .view = view_refractometer,
		.report = report_sampler, .stated = stated_sampler, .a = "a refractometer", .commands = { "sample", "empty" },
		.words = { "refractometer", "abbe", "index", "refraction", "concentration", "brix" }, .measure = measure_sampler, .theme = "instruments",
		.sample_of = sample_drawn },
	// (Stage 474) a portable density meter (an Anton Paar DMA 35), its U-tube's sample a cell of its own
	{ .kind = Kind::DensityMeter, .name = "density_meter", .w = 2, .h = 5, .cell = true, .reads = { "g_cm3", "meter_c" }, .build = build_sampler,
		.view = view_density_meter, .report = report_sampler, .stated = stated_sampler, .a = "a density meter", .commands = { "sample", "empty" },
		.words = { "density", "meter", "hydrometer", "u-tube", "specific gravity" }, .measure = measure_sampler, .theme = "instruments",
		.sample_of = sample_drawn },
	// (Stage 508) a benchtop ultracentrifuge (an Optima MAX-XP, its rotor MLS-50): four buckets, its chamber's vacuum at its
	// set temperature, a cell of its own (a reservoir)
	{ .kind = Kind::Ultracentrifuge, .name = "ultracentrifuge", .w = 22, .h = 11, .cell = true, .reads = { "rpm", "rcf" }, .build = build_ultracentrifuge, .view = view_ultracentrifuge,
		.report = report_ultracentrifuge, .matter = false, .a = "an ultracentrifuge", .commands = { "load", "unload", "lid", "spin", "stop" },
		.words = { "ultracentrifuge", "centrifuge", "spin", "rotor", "gradient", "isopycnic" }, .measure = measure_centrifuge, .theme = "instruments", .places = 4 },
	// (Stage 546) an analytical ultracentrifuge (an Optima XL-A, its rotor An-60 Ti): four holes, a cell's absorbance scanned
	// against radius while it turns
	{ .kind = Kind::Analytical, .name = "analytical_ultracentrifuge", .w = 22, .h = 11, .cell = true,
		.reads = { "absorbance", "front_mm", "spread_mm", "scan_mm", "nm", "rpm", "rcf" }, .build = build_analytical, .view = view_analytical, .report = report_analytical,
		.stated = stated_analytical, .matter = false, .a = "an analytical ultracentrifuge", .commands = { "load", "unload", "lid", "spin", "stop", "scan" },
		.words = { "ultracentrifuge", "analytical", "centrifuge", "spin", "rotor", "sedimentation", "svedberg", "protein", "scan" }, .measure = measure_analytical,
		.theme = "instruments", .places = 4 },
	// (Stage 1164, GAME_SPEC §13 water tap) a cold tap on the water main, its cell the main's
	{ .kind = Kind::WaterTap, .name = "water_tap", .w = 4, .h = 2, .cell = true, .reads = { "tap" }, .build = build_tap, .view = view_tap, .report = report_tap,
		.a = "a water tap", .commands = {}, .words = { "tap", "faucet", "water", "sink", "main", "rinse", "wash" }, .measure = measure_tap, .step = step_tap, .theme = "glass" },
	// (Stage 1559, GAME_SPEC §13.24 "A marked place on the bench") a square of tape on the bench, its letter the author's:
	// the bench's own, never lifted; what is set down on it stands on it (on_mark)
	{ .kind = Kind::Mark, .name = "mark", .w = 1, .h = 1, .cell = false, .build = build_mark, .matter = false, .a = "a mark", .commands = {},
		.words = { "mark", "spot", "tape", "place" } },
};

} // namespace

const KindDef *kind_def(Kind kind) {
	// (Stage 184) by the enum, at once: asked of every item each step (holds_matter, stands_under)
	static const std::array<const KindDef *, std::size(KIND_NAME)> by_kind = [] {
		std::array<const KindDef *, std::size(KIND_NAME)> out{};
		for (const KindDef &k : KINDS) {
			out[static_cast<size_t>(k.kind)] = &k;
		}
		return out;
	}();
	const auto i = static_cast<size_t>(kind);
	return i < by_kind.size() ? by_kind[i] : nullptr;
}

const KindDef *kind_def(std::string_view name) {
	for (const KindDef &k : KINDS) {
		if (name == k.name) {
			return &k;
		}
	}
	return nullptr;
}

std::span<const KindDef> kind_defs() {
	return KINDS;
}

const KindDef *kind_taking(std::string_view command) {
	for (const KindDef &k : KINDS) {
		if (std::any_of(k.commands.begin(), k.commands.end(), [&](const char *c) { return command == c; })) {
			return &k;
		}
	}
	return nullptr;
}

inline namespace lab_impl {

bool stands_under(Kind k) {
	const KindDef *d = kind_def(k);
	return d != nullptr && d->under;
}

double lift_on(Kind k, double otherwise) {
	const KindDef *d = kind_def(k);
	return d != nullptr && d->under ? d->lift_cm : otherwise;
}

bool holds_matter(const Item &x) {
	const KindDef *k = kind_def(x.kind);
	return x.kind != Kind::Burner && (k == nullptr || k->matter);
}

bool kind_size(std::string_view kind, int &w, int &h) {
	const KindDef *k = kind_def(kind);
	if (k == nullptr) {
		return false;
	}
	w = k->w;
	h = k->h;
	return true;
}

} // namespace lab_impl

// how far down from its top its spout's mouth is, squares: what stands under it is no taller (Stage 1386: its footprint's
// foot, what hangs over its sink)
constexpr int TAP_CLEARS_SQUARES = 2;

// (Stage 1164, GAME_SPEC §13 water tap) where its spout's mouth is along the bench, cm: (Stage 1386, the user's "facing
// the player") its footprint is what hangs over its sink, its nozzle at its middle
double Lab::Impl::spout_x_cm(const Item &tap) const {
	return (static_cast<double>(tap.col) + 0.5 * static_cast<double>(tap.w)) * glass::square_cm();
}

// (Stage 1386, the inbox's q1399) a bench or a save from before it: its tap's "at" its foot's, 3 squares wide, its spout
// reach_squares past it. Placed so its spout stays where it was: what stood under it stands under it still
int Lab::Impl::tap_shift_squares() {
	constexpr int OLD_FOOT_W = 3;
	return OLD_FOOT_W + static_cast<int>(instruments::water_tap().reach_squares) - 2; // (the new footprint's half, 4 / 2)
}

double Lab::Impl::sink_floor_cm2() {
	const instruments::WaterTap t = instruments::water_tap();
	return t.sink_squares * glass::square_cm() * t.sink_deep_cm;
}

bool Lab::Impl::fill_from_tap(const json &c, std::string &why) {
	int tap = -1;
	if (!item(c, "tap", Kind::WaterTap, tap, why)) {
		return false;
	}
	Item &t = items[static_cast<size_t>(tap)];
	const double to_ml = number(c, "to_ml", -1.0), most = number(c, "rate", 1.0);
	if (!(to_ml > 0.0) || !std::isfinite(to_ml)) {
		why = refuse("fill_to_ml_volume", "\"to_ml\" is the volume to fill to, mL, more than nought");
		return false;
	}
	if (!(most > 0.0 && most <= 1.0)) {
		why = refuse("fill_rate_share", "\"rate\" is how far the tap opens at most, a share of full: more than nought, at most 1");
		return false;
	}
	int held = -1; // (Stage 1398) a vessel held in hand under its spout: filled there, wherever it stands
	if (c.contains("item")) {
		if (!item(c, "item", Kind::Vessel, held, why)) {
			return false;
		}
		const Item &h = items[static_cast<size_t>(held)];
		if (h.screwed || h.burst || h.mouth.index < 0 || h.holds >= 0 || h.place != Place::Bench) {
			why = refuse("fill_held_shut", "\"{id}\" is not open on the bench to be held under a tap", { { "id", h.id } });
			return false;
		}
	}
	const int was = t.held_under;
	t.held_under = held;
	const int under = t.place == Place::Bench ? under_tap(t) : -1;
	t.held_under = was;
	if (under < 0) {
		why = refuse("tap_nothing_under_spout", "nothing open stands under the spout of \"{id}\"", { { "id", t.id } });
		return false;
	}
	const Item &v = items[static_cast<size_t>(under)];
	const CellMeta &meta = world().meta(v.cell);
	const double holds_ml = (meta.column_volume > 0.0 ? meta.column_volume : meta.volume) * 1e6, has_ml = liquid_m3(v) * 1e6;
	if (to_ml > holds_ml) {
		why = refuse("fill_over_brim", "\"{id}\" holds {ml} mL to its brim", { { "id", v.id }, { "ml", text_of("%.0f", holds_ml) } });
		return false;
	}
	if (to_ml <= has_ml) {
		why = refuse("fill_has_already", "\"{id}\" has {ml} mL already", { { "id", v.id }, { "ml", text_of("%.0f", has_ml) } });
		return false;
	}
	t.fill_to_ml = to_ml;
	t.fill_most = most;
	t.fill_into = under;
	t.held_under = held;
	return true;
}

CellId Lab::Impl::sink_at(double x_cm) const {
	const double half = 0.5 * instruments::water_tap().sink_squares * glass::square_cm();
	for (const Item &t : items) {
		if (t.kind == Kind::WaterTap && t.sink.index >= 0 && t.place == Place::Bench && t.col >= 0 && std::fabs(x_cm - spout_x_cm(t)) <= half) {
			return t.sink;
		}
	}
	return CellId{};
}

int Lab::Impl::under_tap(const Item &tap) const {
	if (tap.held_under >= 0 && tap.held_under < static_cast<int>(items.size())) { // (Stage 1398) held in hand under it
		const Item &h = items[static_cast<size_t>(tap.held_under)];
		if (h.kind == Kind::Vessel && h.place == Place::Bench && h.holds < 0 && !h.screwed && !h.burst && h.mouth.index >= 0) {
			return tap.held_under;
		}
	}
	const double at = spout_x_cm(tap) / glass::square_cm();
	int best = -1;
	for (size_t i = 0; i < items.size(); ++i) {
		const Item &v = items[i];
		if (v.kind != Kind::Vessel || v.place != Place::Bench || v.holds >= 0 || v.screwed || v.burst || v.mouth.index < 0 || v.row < tap.row + TAP_CLEARS_SQUARES || !(at > v.col && at < v.col + v.w)) {
			continue; // (shut, or not under it: its water runs down outside, onto the floor)
		}
		best = best < 0 || v.row < items[static_cast<size_t>(best)].row ? static_cast<int>(i) : best;
	}
	return best;
}

} // namespace lab
