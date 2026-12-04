// Electrodes, leads, a multimeter and a salt bridge (GAME_SPEC §9 "Cells and circuits", §13; Stage 110): the lab's
// side of a circuit. An electrode is a rod of its metal, a cell, standing in a vessel's liquid; a lead joins two
// terminals (an electrode's clip, a multimeter's com or v); before each step the world's circuit is made of them as
// they stand; a multimeter reads the potentials the step solved across its terminals.
#include "lab_impl.hpp"
#include "lab/reasons.hpp"

#include "chem/circuit.hpp"

#include <algorithm>
#include <cmath>

namespace lab {

using namespace chem;

namespace {

// a bridge's tubing (§13): a 6 mm bore of potassium nitrate, 1 mol/kg, set in agar; its ends 1.5 cm over each floor,
// its top 3 cm over the higher rim
constexpr double BRIDGE_BORE_CM = 0.6;
constexpr double BRIDGE_MOLAL = 1.0;
constexpr double BRIDGE_END_CM = 1.5;
constexpr double BRIDGE_OVER_CM = 3.0;

} // namespace

double Lab::Impl::rod_mol(const std::string &material) const {
	const int32_t m = material_of(material);
	if (m < 0) {
		return 0.0;
	}
	const Circuit::Electrode rod; // (its size: the core's, §9)
	const SpeciesDef &metal = table().species(builtin_materials()[static_cast<size_t>(m)].metal);
	const double v = molar_volume_at(table(), metal, T0);
	return v > 0.0 ? 3.14159265358979323846 * rod.radius * rod.radius * rod.length / v : 0.0;
}

bool Lab::Impl::terminal(const std::string &name, std::string &why) const {
	const size_t dot = name.rfind('.');
	if (dot != std::string::npos) {
		const int at = find(name.substr(0, dot));
		const std::string end = name.substr(dot + 1);
		if (at >= 0 && items[static_cast<size_t>(at)].kind == Kind::Meter && (end == "com" || end == "v" || end == "a")) {
			return on_bench(items[static_cast<size_t>(at)], why);
		}
		if (at >= 0 && items[static_cast<size_t>(at)].kind == Kind::Supply && (end == "pos" || end == "neg")) { // (Stage 151)
			return on_bench(items[static_cast<size_t>(at)], why);
		}
		if (at >= 0 && ((items[static_cast<size_t>(at)].kind == Kind::Led && (end == "anode" || end == "cathode")) ||
						   (items[static_cast<size_t>(at)].kind == Kind::Resistor && (end == "a" || end == "b")))) { // (Stage 140)
			return on_bench(items[static_cast<size_t>(at)], why);
		}
	}
	const int at = find(name);
	if (at >= 0 && items[static_cast<size_t>(at)].kind == Kind::Electrode) {
		const Item &x = items[static_cast<size_t>(at)];
		if (x.retired || (x.place != Place::Bench && x.place != Place::In)) {
			why = refuse("not_room_2", "\"{name}\" is not in the room", { { "name", name } });
			return false;
		}
		return true;
	}
	why = refuse("lead_joins_two_terminals_electrode_id", "a lead joins two terminals: an electrode (its id), a multimeter's \"com\", \"v\" or \"a\" (\"meter.com\"), a supply's \"pos\" or \"neg\", an LED's \"anode\" or \"cathode\", a resistor's \"a\" or \"b\"");
	return false;
}

Circuit Lab::Impl::circuit_now(std::vector<std::string> *terminals) const {
	Circuit c;
	std::vector<std::string> names;
	for (const Item &x : items) {
		if (x.kind != Kind::Electrode || x.retired || (x.place != Place::Bench && x.place != Place::In)) {
			continue;
		}
		Circuit::Electrode rod;
		rod.cell = x.cell;
		rod.material = material_of(x.material);
		if (x.place == Place::In && x.stands_in >= 0) {
			rod.top = items[static_cast<size_t>(x.stands_in)].cell;
			rod.side = stand_side(static_cast<int>(&x - items.data())); // (Stage 139: its side, if the vessel is split)
		}
		c.electrodes.push_back(rod);
		names.push_back(x.id);
	}
	if (c.electrodes.empty()) {
		if (terminals != nullptr) {
			terminals->clear();
		}
		return Circuit{};
	}
	const instruments::Multimeter meter = instruments::multimeter();
	for (const Item &x : items) {
		if (x.kind == Kind::Meter && !x.retired && x.place == Place::Bench) {
			const auto com = static_cast<int32_t>(names.size());
			names.push_back(x.id + ".com");
			names.push_back(x.id + ".v");
			names.push_back(x.id + ".a"); // (Stage 151) its mA input: its burden to com
			c.elements.push_back(Circuit::Element{ Circuit::Element::Kind::Meter, com + 1, com, meter.input_ohms });
			c.elements.push_back(Circuit::Element{ Circuit::Element::Kind::Meter, com + 2, com, meter.burden_ohms });
		}
		if ((x.kind == Kind::Led || x.kind == Kind::Resistor) && !x.retired && x.place == Place::Bench) {
			// (Stage 140) an LED: its junction from its anode to its cathode behind its series resistance; a resistor
			const auto a = static_cast<int32_t>(names.size());
			names.push_back(x.id + (x.kind == Kind::Led ? ".anode" : ".a"));
			names.push_back(x.id + (x.kind == Kind::Led ? ".cathode" : ".b"));
			if (x.kind == Kind::Led) {
				const instruments::Led led = instruments::led();
				Circuit::Element e{ Circuit::Element::Kind::Diode, a, a + 1, led.series_ohms };
				e.saturation = led.saturation_a;
				e.ideality = led.ideality;
				c.elements.push_back(e);
			} else {
				c.elements.push_back(Circuit::Element{ Circuit::Element::Kind::Resistor, a, a + 1, x.ohms });
			}
		}
		if (x.kind == Kind::Supply && !x.retired && x.place == Place::Bench) {
			// (Stage 151) a supply: its positive and its negative, its output as it is
			const auto pos = static_cast<int32_t>(names.size());
			names.push_back(x.id + ".pos");
			names.push_back(x.id + ".neg");
			Circuit::Element e{ Circuit::Element::Kind::Supply, pos, pos + 1, instruments::supply().output_ohms };
			supply_output(x, e.volts, e.amps);
			c.elements.push_back(e);
		}
	}
	c.terminals = static_cast<int32_t>(names.size());
	const auto index = [&](const std::string &n) {
		const auto it = std::find(names.begin(), names.end(), n);
		return it == names.end() ? -1 : static_cast<int32_t>(it - names.begin());
	};
	for (const Lead &l : leads) {
		const int32_t a = index(l.a), b = index(l.b);
		if (a >= 0 && b >= 0 && a != b) {
			c.elements.push_back(Circuit::Element{ Circuit::Element::Kind::Lead, a, b, instruments::lead_ohms() });
		}
	}
	c.room = room;
	if (terminals != nullptr) {
		*terminals = std::move(names);
	}
	return c;
}

uint8_t Lab::Impl::stand_side(int index) const {
	const Item &x = items[static_cast<size_t>(index)];
	int before = 0;
	for (int k = 0; k < index; ++k) {
		const Item &o = items[static_cast<size_t>(k)];
		before += o.stands_in == x.stands_in && o.place == Place::In && !o.retired ? 1 : 0;
	}
	return before == 0 ? 0 : 1;
}

void Lab::Impl::split_for_rods(int vessel) {
	if (vessel < 0) {
		return;
	}
	const Item &v = items[static_cast<size_t>(vessel)];
	int rods = 0;
	for (const Item &x : items) {
		rods += x.kind == Kind::Electrode && !x.retired && x.place == Place::In && x.stands_in == vessel ? 1 : 0;
	}
	const bool split = split_share(v) > 0.0;
	const bool divided = split && !chains_of(v).empty() && world().meta(chains_of(v).front().front()).divider.thickness > 0.0;
	if (divided) {
		return; // (held by its divider)
	}
	if (rods >= 2 && !split) {
		set_circuit(); // (the rods' sides set while the step has not begun: the split divides each layer)
		if (sim->split_vessel(v.cell, 0.5, true) == Refusal::None) {
			mid_step = true;
		}
	} else if (split) {
		sim->hold_sides(v.cell, rods >= 2);
	}
}

void Lab::Impl::set_circuit() {
	if (world().mid_step()) {
		return; // (moved before the step: a command set it already, or the next boundary will)
	}
	Circuit c = circuit_now();
	c.mains = mains;
	if (!(c == world().circuit())) {
		const Refusal r = sim->set_circuit(std::move(c));
		CHEM_ASSERT(r == Refusal::None, refusal_text(r));
	}
	// (Stage 139) each tube's ends' sides: an end left of its vessel's middle on its left, right of it on its right, at
	// it on the side facing the tube's other end
	const std::vector<tubing::Standing> stand = standing();
	for (const Tubing &t : tubings) {
		if (t.off || t.tube < 0 || t.points.size() < 2) {
			continue;
		}
		uint8_t sides[2] = { 0, 0 };
		for (const bool end_b : { false, true }) {
			const tubing::End &e = end_b ? t.b : t.a;
			const tubing::Point &at = end_b ? t.points.back() : t.points.front();
			const tubing::Point &other = end_b ? t.points.front() : t.points.back();
			for (const tubing::Standing &s : stand) {
				if (s.item == e.item) {
					const double off = at.x - s.x;
					sides[end_b ? 1 : 0] = off < -1e-6 ? 0 : off > 1e-6 ? 1 : other.x < s.x ? 0 : 1;
				}
			}
		}
		const Refusal r = world().set_tube_sides(t.tube, sides[0], sides[1]);
		CHEM_ASSERT(r == Refusal::None, refusal_text(r));
	}
}

std::optional<double> Lab::Impl::meter_volts(const Item &meter) const {
	if (meter.kind != Kind::Meter) {
		return std::nullopt;
	}
	bool com = false, v = false;
	for (const Lead &l : leads) {
		for (const std::string *end : { &l.a, &l.b }) {
			com = com || *end == meter.id + ".com";
			v = v || *end == meter.id + ".v";
		}
	}
	if (!com || !v) {
		return std::nullopt; // (a lead off: it reads nothing)
	}
	std::vector<std::string> names;
	const Circuit c = circuit_now(&names);
	const auto at = [&](const std::string &n) {
		const auto it = std::find(names.begin(), names.end(), n);
		return it == names.end() ? std::string::npos : static_cast<size_t>(it - names.begin());
	};
	const size_t a = at(meter.id + ".v"), b = at(meter.id + ".com");
	if (c.empty() || sim->conducted().empty() || a == std::string::npos || b == std::string::npos) {
		return 0.0; // (no circuit solved: nothing across it)
	}
	const std::vector<double> &volts = sim->conducted().front().volts;
	return a < volts.size() && b < volts.size() ? volts[a] - volts[b] : 0.0;
}

std::optional<double> Lab::Impl::meter_amps(const Item &meter) const {
	if (meter.kind != Kind::Meter) {
		return std::nullopt;
	}
	bool com = false, a = false;
	for (const Lead &l : leads) {
		for (const std::string *end : { &l.a, &l.b }) {
			com = com || *end == meter.id + ".com";
			a = a || *end == meter.id + ".a";
		}
	}
	if (!com || !a) {
		return std::nullopt; // (not on its mA input)
	}
	std::vector<std::string> names;
	const Circuit c = circuit_now(&names);
	const auto at = [&](const std::string &n) {
		const auto it = std::find(names.begin(), names.end(), n);
		return it == names.end() ? std::string::npos : static_cast<size_t>(it - names.begin());
	};
	const size_t ai = at(meter.id + ".a"), b = at(meter.id + ".com");
	if (c.empty() || sim->conducted().empty() || ai == std::string::npos || b == std::string::npos) {
		return 0.0;
	}
	const std::vector<double> &volts = sim->conducted().front().volts;
	// the current into its mA input, out of its com: its burden's drop over its resistance
	return ai < volts.size() && b < volts.size() ? (volts[ai] - volts[b]) / instruments::multimeter().burden_ohms : 0.0;
}

std::optional<double> Lab::Impl::meter_amps_reading(const Item &meter) const {
	const std::optional<double> truth = meter_amps(meter);
	if (!truth) {
		return std::nullopt;
	}
	return instruments::amps_reading(instruments::multimeter(), *truth, instruments::share(seed, meter.id + ":amps"));
}

void Lab::Impl::supply_output(const Item &x, double &volts, double &amps) const {
	const instruments::Supply ps = instruments::supply();
	volts = std::max(0.0, x.set_volts + (ps.accuracy_v * x.set_volts + ps.offset_v) * instruments::share(seed, x.id + ":set_v"));
	amps = std::max(ps.step_a, x.set_amps + (ps.accuracy_a * x.set_amps + ps.offset_a) * instruments::share(seed, x.id + ":set_a"));
}

void Lab::Impl::supply_now(const Item &x, double &volts, double &amps) const {
	double out_v = 0.0, limit = 0.0;
	supply_output(x, out_v, limit);
	volts = out_v;
	amps = 0.0;
	std::vector<std::string> names;
	const Circuit c = circuit_now(&names);
	const auto at = [&](const std::string &n) {
		const auto it = std::find(names.begin(), names.end(), n);
		return it == names.end() ? std::string::npos : static_cast<size_t>(it - names.begin());
	};
	const size_t p = at(x.id + ".pos"), n = at(x.id + ".neg");
	if (c.empty() || sim->conducted().empty() || p == std::string::npos || n == std::string::npos) {
		return; // (no circuit: open, at its voltage)
	}
	const std::vector<double> &v = sim->conducted().front().volts;
	if (p >= v.size() || n >= v.size()) {
		return;
	}
	volts = v[p] - v[n];
	// its current out of its positive, its law's at that voltage (§9)
	const double r = instruments::supply().output_ohms, x_ = std::clamp((out_v - volts) / (r * limit), -40.0, 40.0);
	amps = limit * std::tanh(x_);
}

std::optional<double> Lab::Impl::element_amps(const Item &x) const {
	if ((x.kind != Kind::Led && x.kind != Kind::Resistor) || x.retired || x.place != Place::Bench) {
		return std::nullopt;
	}
	std::vector<std::string> names;
	const Circuit c = circuit_now(&names);
	const auto at = [&](const std::string &n) {
		const auto it = std::find(names.begin(), names.end(), n);
		return it == names.end() ? std::string::npos : static_cast<size_t>(it - names.begin());
	};
	const bool led = x.kind == Kind::Led;
	const size_t a = at(x.id + (led ? ".anode" : ".a")), b = at(x.id + (led ? ".cathode" : ".b"));
	if (c.empty() || sim->conducted().empty() || a == std::string::npos || b == std::string::npos || a >= sim->conducted().front().volts.size() || b >= sim->conducted().front().volts.size()) {
		return 0.0;
	}
	const double across = sim->conducted().front().volts[a] - sim->conducted().front().volts[b];
	return led ? instruments::led_amps(instruments::led(), across, world().meta(room).reservoir_temperature) : across / x.ohms;
}

void Lab::Impl::supply_reading(const Item &x, double &volts, double &amps) const {
	const instruments::Supply ps = instruments::supply();
	double v = 0.0, a = 0.0;
	supply_now(x, v, a);
	volts = instruments::rounded(v + (ps.accuracy_v * std::abs(v) + ps.offset_v) * instruments::share(seed, x.id + ":read_v"), ps.step_v);
	amps = instruments::rounded(a + (ps.accuracy_a * std::abs(a) + ps.offset_a) * instruments::share(seed, x.id + ":read_a"), ps.step_a);
	amps = std::abs(a) < 0.5 * ps.step_a ? 0.0 : amps; // (open: it shows nought)
	volts = std::max(volts, 0.0);
}

std::optional<double> Lab::Impl::meter_reading(const Item &meter) const {
	const std::optional<double> truth = meter_volts(meter);
	if (!truth) {
		return std::nullopt;
	}
	return instruments::volts_reading(instruments::multimeter(), *truth, instruments::share(seed, meter.id + ":volts"));
}

bool Lab::Impl::circuit_command(const std::string &what, const json &c, std::string &why) {
	if (what == "stand") {
		// an electrode stood upright in a vessel: its foot on the floor, what it displaces raising the vessel's liquid
		int rod = -1, outer = -1;
		if (!item(c, "item", Kind::Electrode, rod, why) || !item(c, "in", Kind::Vessel, outer, why)) {
			return false;
		}
		Item &x = items[static_cast<size_t>(rod)];
		Item &o = items[static_cast<size_t>(outer)];
		if (!on_bench(o, why) || o.glassware.empty() || o.stands_in >= 0 || o.pours_into >= 0 || o.inverted || o.place == Place::On || o.burst) {
			why = why.empty() ? refuse("cannot_take_electrode_standing_now", "\"{id}\" cannot take an electrode standing in it now", { { "id", o.id } }) : why;
			return false;
		}
		if (x.place != Place::Bench && !(x.place == Place::In && x.stands_in >= 0)) {
			why = refuse("not_bench", "\"{id}\" is not on the bench", { { "id", x.id } });
			return false;
		}
		if (!boundary(why)) {
			return false;
		}
		for (size_t k = 0; k < items.size(); ++k) {
			Item &scale = items[k];
			if (scale.kind == Kind::Balance && scale.under == rod) {
				// (Stage 151) lifted off a balance's pan: the balance set beside where it stood, as unweighed
				to_storage(scale);
				scale.col = scale.row = -1;
				set_beside(static_cast<int>(k), x);
				scale.under = -1;
			}
		}
		const int was = x.place == Place::In ? x.stands_in : -1;
		if (was >= 0) {
			leave_bath(rod); // (Stage 139: its sides let go there)
		}
		x.stands_in = outer;
		x.place = Place::In;
		if (!reshape_bath(outer, why)) {
			return false;
		}
		split_for_rods(outer); // (Stage 139: two rods split it)
		return true;
	}
	if (what == "lead" || what == "unlead") {
		if (!c.contains("a") || !c.at("a").is_string() || !c.contains("b") || !c.at("b").is_string()) {
			why = refuse("lead_joins_b_two_terminals", "a lead joins \"a\" and \"b\", two terminals");
			return false;
		}
		Lead l{ c.at("a").get<std::string>(), c.at("b").get<std::string>() };
		const auto same = [&](const Lead &x) { return (x.a == l.a && x.b == l.b) || (x.a == l.b && x.b == l.a); };
		if (what == "unlead") {
			const auto it = std::find_if(leads.begin(), leads.end(), same);
			if (it == leads.end()) {
				why = refuse("no_lead_joins", "no lead joins \"{value}\" and \"{value2}\"", { { "value", l.a }, { "value2", l.b } });
				return false;
			}
			leads.erase(it);
			return true;
		}
		if (!terminal(l.a, why) || !terminal(l.b, why)) {
			return false;
		}
		if (l.a == l.b || std::find_if(leads.begin(), leads.end(), same) != leads.end()) {
			why = refuse("lead_joins_two_terminals_once", "a lead joins two terminals, once");
			return false;
		}
		leads.push_back(std::move(l));
		return true;
	}
	if (what == "supply") {
		// (Stage 151) a supply set: its voltage, its current's limit, or both, each to its step and within its range
		int at = -1;
		if (!item(c, "item", Kind::Supply, at, why)) {
			return false;
		}
		Item &x = items[static_cast<size_t>(at)];
		const instruments::Supply ps = instruments::supply();
		double volts = x.set_volts, amps = x.set_amps;
		if (c.contains("volts")) {
			volts = number(c, "volts", -1.0);
		}
		if (c.contains("amps")) {
			amps = number(c, "amps", -1.0);
		}
		volts = instruments::rounded(volts, ps.step_v);
		amps = instruments::rounded(amps, ps.step_a);
		if (!(volts >= 0.0 && volts <= ps.range_v) || !(amps >= ps.step_a && amps <= ps.range_a) || (!c.contains("volts") && !c.contains("amps"))) {
			why = refuse("supply_set_volts_0_30_amps", "a supply is set its \"volts\" (0 to 30) or its \"amps\" (0.001 to 3), or both");
			return false;
		}
		if (!boundary(why)) {
			return false;
		}
		x.set_volts = volts;
		x.set_amps = amps;
		record(x.id, "volts", volts, "player");
		record(x.id, "amps", amps, "player");
		set_circuit();
		return true;
	}
	if (what == "bridge") {
		// a salt bridge (§13): an inverted U of glass tubing, potassium nitrate set in agar, from one vessel into another
		if (!c.contains("item") || !c.at("item").is_string() || find_tubing(c.at("item").get<std::string>()) >= 0) {
			why = refuse("bridge_laid_new_tubing_item_id", "a bridge is laid as a new tubing: its \"item\", an id of its own");
			return false;
		}
		int from = -1, to = -1;
		if (!item(c, "from", Kind::Vessel, from, why) || !item(c, "to", Kind::Vessel, to, why)) {
			return false;
		}
		if (from == to) {
			why = refuse("bridge_joins_two_vessels", "a bridge joins two vessels");
			return false;
		}
		const tubing::Standing *a = nullptr, *b = nullptr;
		const std::vector<tubing::Standing> stand = standing();
		for (const tubing::Standing &s : stand) {
			a = s.item == from ? &s : a;
			b = s.item == to ? &s : b;
		}
		if (a == nullptr || b == nullptr || a->glass == nullptr || b->glass == nullptr) {
			why = refuse("bridge_s_two_vessels_stand_upright", "a bridge's two vessels stand upright on the bench");
			return false;
		}
		const double top = std::max(a->base + a->glass->height, b->base + b->glass->height) + BRIDGE_OVER_CM;
		std::vector<tubing::Point> points{ { a->x, a->base + a->glass->floor + BRIDGE_END_CM }, { a->x, top }, { b->x, top }, { b->x, b->base + b->glass->floor + BRIDGE_END_CM } };
		double length = 0.0;
		for (size_t k = 1; k < points.size(); ++k) {
			length += std::hypot(points[k].x - points[k - 1].x, points[k].z - points[k - 1].z);
		}
		TubingFill fill{ builtin::water, 0.0, length + 1.0 };
		fill.molal.push_back({ builtin::potassium_nitrate_aq, BRIDGE_MOLAL });
		const std::string id = c.at("item").get<std::string>();
		const TubingFill fills[1] = { fill };
		if (!lay_tubing(id, std::move(points), BRIDGE_BORE_CM, why, fills)) {
			return false;
		}
		const int at = find_tubing(id);
		return at >= 0 && world().set_tube_gel(tubings[static_cast<size_t>(at)].tube, true) == Refusal::None;
	}
	why = refuse("no_such_command", "no such command");
	return false;
}

} // namespace lab
