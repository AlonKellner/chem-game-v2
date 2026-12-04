// (Stage 182, GAME_SPEC §13; docs/TDD_182_KINDS.md) The item kinds written as their components: each kind once
#include "kinds.hpp"

#include <cmath>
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
	const int32_t material = chem::material_of(x.material);
	if (material < 0) {
		why = "item \"" + x.id + "\": an electrode's material is one of data/electrodes.json's (zinc, copper, graphite)";
		return false;
	}
	const chem::Circuit::Electrode rod;
	const SpeciesId metal = chem::builtin_materials()[static_cast<size_t>(material)].metal;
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
	for (size_t s = 0; s < cell.amount.size(); ++s) {
		grams += static_cast<double>(cell.amount[s]) * MOL_PER_QUANTUM * static_cast<double>(m.table().molar_mass_ug(SpeciesId{ static_cast<int32_t>(s) })) * 1e-6;
	}
	j["metal_g"] = grams;
}

// ------------------------------------------------------------- a multimeter (Stage 110, 151)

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

std::optional<Stated> stated_supply(std::string_view what, double reading) {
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

// the kinds written as their components, in the enum's order
const KindDef KINDS[] = {
	{ .kind = Kind::Electrode, .name = "electrode", .w = 1, .h = 4, .cell = true, .rod = true, .build = build_electrode, .view = view_electrode, .report = report_electrode },
	{ .kind = Kind::Meter, .name = "multimeter", .w = 3, .h = 4, .cell = false, .ports = { "com", "v", "a" }, .reads = { "volts", "amps" }, .build = build_nothing,
		.circuit = circuit_meter, .view = view_meter, .report = report_meter },
	{ .kind = Kind::Supply, .name = "supply", .w = 4, .h = 3, .cell = false, .ports = { "pos", "neg" }, .reads = { "volts", "amps" }, .settings = { "set_volts", "set_amps" },
		.build = build_supply, .circuit = circuit_supply, .view = view_supply, .report = report_supply, .stated = stated_supply },
	{ .kind = Kind::Led, .name = "led", .w = 1, .h = 2, .cell = false, .ports = { "anode", "cathode" }, .reads = { "amps" }, .build = build_led, .circuit = circuit_led,
		.view = view_element, .report = report_led },
	{ .kind = Kind::Resistor, .name = "resistor", .w = 2, .h = 1, .cell = false, .ports = { "a", "b" }, .reads = { "amps" }, .build = build_resistor,
		.circuit = circuit_resistor, .view = view_element, .report = report_resistor },
};

} // namespace

const KindDef *kind_def(Kind kind) {
	for (const KindDef &k : KINDS) {
		if (k.kind == kind) {
			return &k;
		}
	}
	return nullptr;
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

inline namespace lab_impl {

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

} // namespace lab
