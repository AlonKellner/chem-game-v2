// Electrodes, leads, a multimeter and a salt bridge (GAME_SPEC §9 "Cells and circuits", §13; Stage 110): the lab's
// side of a circuit. An electrode is a rod of its metal, a cell, standing in a vessel's liquid; a lead joins two
// terminals (an electrode's clip, a multimeter's com or v); before each step the world's circuit is made of them as
// they stand; a multimeter reads the potentials the step solved across its terminals.
#include "lab_impl.hpp"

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
		if (at >= 0 && items[static_cast<size_t>(at)].kind == Kind::Meter && (end == "com" || end == "v")) {
			return on_bench(items[static_cast<size_t>(at)], why);
		}
	}
	const int at = find(name);
	if (at >= 0 && items[static_cast<size_t>(at)].kind == Kind::Electrode) {
		const Item &x = items[static_cast<size_t>(at)];
		if (x.retired || (x.place != Place::Bench && x.place != Place::In)) {
			why = "\"" + name + "\" is not in the room";
			return false;
		}
		return true;
	}
	why = "a lead joins two terminals: an electrode (its id) or a multimeter's \"com\" or \"v\" (\"meter.com\")";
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
			names.push_back(x.id + ".com");
			names.push_back(x.id + ".v");
			c.elements.push_back(Circuit::Element{ Circuit::Element::Kind::Meter, static_cast<int32_t>(names.size() - 1), static_cast<int32_t>(names.size() - 2), meter.input_ohms });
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

void Lab::Impl::set_circuit() {
	Circuit c = circuit_now();
	if (!(c == world().circuit())) {
		const Refusal r = sim->set_circuit(std::move(c));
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
			why = why.empty() ? "\"" + o.id + "\" cannot take an electrode standing in it now" : why;
			return false;
		}
		if (x.place != Place::Bench && !(x.place == Place::In && x.stands_in >= 0)) {
			why = "\"" + x.id + "\" is not on the bench";
			return false;
		}
		if (!boundary(why)) {
			return false;
		}
		if (x.place == Place::In && x.stands_in >= 0) {
			leave_bath(rod);
		}
		x.stands_in = outer;
		x.place = Place::In;
		return reshape_bath(outer, why);
	}
	if (what == "lead" || what == "unlead") {
		if (!c.contains("a") || !c.at("a").is_string() || !c.contains("b") || !c.at("b").is_string()) {
			why = "a lead joins \"a\" and \"b\", two terminals";
			return false;
		}
		Lead l{ c.at("a").get<std::string>(), c.at("b").get<std::string>() };
		const auto same = [&](const Lead &x) { return (x.a == l.a && x.b == l.b) || (x.a == l.b && x.b == l.a); };
		if (what == "unlead") {
			const auto it = std::find_if(leads.begin(), leads.end(), same);
			if (it == leads.end()) {
				why = "no lead joins \"" + l.a + "\" and \"" + l.b + "\"";
				return false;
			}
			leads.erase(it);
			return true;
		}
		if (!terminal(l.a, why) || !terminal(l.b, why)) {
			return false;
		}
		if (l.a == l.b || std::find_if(leads.begin(), leads.end(), same) != leads.end()) {
			why = "a lead joins two terminals, once";
			return false;
		}
		leads.push_back(std::move(l));
		return true;
	}
	if (what == "bridge") {
		// a salt bridge (§13): an inverted U of glass tubing, potassium nitrate set in agar, from one vessel into another
		if (!c.contains("item") || !c.at("item").is_string() || find_tubing(c.at("item").get<std::string>()) >= 0) {
			why = "a bridge is laid as a new tubing: its \"item\", an id of its own";
			return false;
		}
		int from = -1, to = -1;
		if (!item(c, "from", Kind::Vessel, from, why) || !item(c, "to", Kind::Vessel, to, why)) {
			return false;
		}
		if (from == to) {
			why = "a bridge joins two vessels";
			return false;
		}
		const tubing::Standing *a = nullptr, *b = nullptr;
		const std::vector<tubing::Standing> stand = standing();
		for (const tubing::Standing &s : stand) {
			a = s.item == from ? &s : a;
			b = s.item == to ? &s : b;
		}
		if (a == nullptr || b == nullptr || a->glass == nullptr || b->glass == nullptr) {
			why = "a bridge's two vessels stand upright on the bench";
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
	why = "no such command";
	return false;
}

} // namespace lab
