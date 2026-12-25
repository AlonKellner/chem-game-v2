// What a flame's solver reads of data/flame.json (GAME_SPEC §12.5; Stage 481: given to it, lab/flame_solve.hpp).
#include "lab/flame_solve.hpp"
#include "lab/flame_sides.hpp"
#include "chem/math.hpp"
#include "chem/quantity.hpp"

#include <nlohmann/json.hpp>

#include <cstdio>

namespace lab::flame_field {

namespace {

namespace pm = chem::portable;
constexpr double PI = 3.14159265358979323846;

// a fuel's row ("field" "fuels"), read by `at`, `has` and `num` (each saying what it read)
template <class At, class Has, class Num> Fuel fuel_row(const At &at, const Has &has, const Num &num, const std::string &x) {
	Fuel u;
	u.molar_mass = num(x + "/molar_mass");
	u.diffusivity = num(x + "/diffusivity_m2_s");
	u.oxygen_per_fuel = num(x + "/oxygen_per_fuel");
	u.air_mol_per_mol = has(x + "/air_mol_per_mol") ? num(x + "/air_mol_per_mol") : 0.0;
	u.adiabatic_k = num(x + "/adiabatic_k");
	u.soot_rate = num(x + "/soot_kg_m3_s");
	u.boils_k = has(x + "/boils_k") ? num(x + "/boils_k") : 0.0;
	if (has(x + "/flame_speed")) {
		u.speed_phi = at(x + "/flame_speed/phi").template get<std::vector<double>>();
		u.speed_cm_s = at(x + "/flame_speed/cm_s").template get<std::vector<double>>();
		u.rich_limit = num(x + "/rich_limit_phi");
		u.cone_fade = num(x + "/cone_fade");
	}
	return u;
}

// what reads data/flame.json, saying each value it read (Stage 481: what a rung is keyed by, nothing else)
struct Reader {
	const nlohmann::json &j;
	Read *read;
	const nlohmann::json &at(const std::string &pointer) const {
		const nlohmann::json &v = j.at(nlohmann::json::json_pointer(pointer));
		if (read != nullptr) {
			read->emplace_back(pointer, v.dump());
		}
		return v;
	}
	bool has(const std::string &pointer) const {
		const bool there = j.contains(nlohmann::json::json_pointer(pointer));
		if (read != nullptr && !there) {
			read->emplace_back(pointer, std::string()); // (its absence read too)
		}
		return there;
	}
	double num(const std::string &pointer) const { return at(pointer).get<double>(); }
};

} // namespace

Data data_of(const std::string &flame_json, Read *read) {
	const nlohmann::json j = nlohmann::json::parse(flame_json);
	// every value read is said by its JSON pointer and its text (Stage 481: what a rung is keyed by, nothing else)
	const auto at = [&j, read](const std::string &pointer) -> const nlohmann::json & {
		const nlohmann::json &v = j.at(nlohmann::json::json_pointer(pointer));
		if (read != nullptr) {
			read->emplace_back(pointer, v.dump());
		}
		return v;
	};
	const auto has = [&j, read](const std::string &pointer) {
		const bool there = j.contains(nlohmann::json::json_pointer(pointer));
		if (read != nullptr && !there) {
			read->emplace_back(pointer, std::string()); // (its absence read too)
		}
		return there;
	};
	const auto num = [&at](const std::string &pointer) { return at(pointer).get<double>(); };
	Data o;
	o.cells = at("/field/cells").get<int>();
	o.across = num("/field/across");
	o.least_high = num("/field/least_high");
	o.most_high = num("/field/most_high");
	o.corner = num("/field/corner");
	o.coflow = num("/field/coflow_m_s");
	o.sponge = num("/field/sponge");
	o.settle = num("/field/settle_s");
	o.average = num("/field/average_s");
	o.puff_hz_sqrt_m = num("/field/puff_hz_sqrt_m");
	o.salt_edge_per_m = num("/field/salt_edge/decades_mm") * 1e3; // (Stage 1293) measured on photographs
	o.floor_across = num("/field/floor_across");
	o.quench_m = 0.5 * num("/field/quench_mm") * 1e-3; // (one wall's layer: half the gap two walls quench)
	o.air_k = num("/field/air/kelvin");
	o.air_m = num("/field/air/molar_mass");
	o.air_o = num("/field/air/oxygen");
	o.nu = num("/field/air/nu_m2_s");
	o.exponent = num("/field/air/exponent");
	o.courant = num("/field/courant");
	o.sheet = num("/field/sheet");
	const auto three = [&at](const std::string &pointer) { return at(pointer).get<std::array<double, 3>>(); };
	o.soot_form_phi = three("/field/soot/form_phi");
	o.soot_form_k = three("/field/soot/form_k");
	o.soot_burn_phi = three("/field/soot/burn_phi");
	o.soot_burn = num("/field/soot/burn_kg_m3_s");
	o.soot_burn_from = num("/field/soot/burn_from_k");
	o.soot_burn_per_k = num("/field/soot/burn_per_k");
	o.soot_strain = num("/field/soot/strain_per_s");
	o.soot_density = num("/field/soot/density_kg_m3");
	o.state_phi = at("/field/soot/state/phi").get<std::vector<double>>();
	o.state_k = at("/field/soot/state/kelvin").get<std::vector<double>>();
	const auto fuel = [&](const std::string &x) { return fuel_row(at, has, num, x); };
	o.methane = fuel("/field/fuels/methane");
	o.ethanol = fuel("/field/fuels/ethanol");
	// (Stage 535) the soot's checks, read into no rung's key: a change to them solves no burner's flame again (the checks'
	// own are in their keys)
	if (j.at("field").contains("soot_checks")) {
		const nlohmann::json &c = j.at("field").at("soot_checks");
		o.soot_check_bore_mm = c.at("bore_mm").get<double>();
		o.steady_damp = c.at("damp_per_s").get<double>();
		o.steady_mean = c.at("mean_per_s").get<double>();
		for (const nlohmann::json &f : c.at("flames")) {
			o.soot_checks.push_back(SootCheck{ f.at("ml_s").get<double>(), f.at("coflow_m_s").get<double>() });
		}
	}
	o.bore_mm = num("/field/bunsen/bore_mm");
	o.gas_ml_min = num("/field/bunsen/gas_ml_min");
	o.least = num("/field/bunsen/least");
	o.primary_air = num("/field/bunsen/primary_air");
	o.cone_mm = num("/field/bunsen/cone_mm");
	// the spirit burner's wick (Stage 124: flame::wick_kg_s, Spalding's 4 pi r (k/cp) ln(1 + B); test_flame_field.cpp
	// holds the two the same)
	o.wick_radius = num("/spirit/wick_radius_mm") * 1e-3;
	o.wick_kg_s = 4.0 * PI * o.wick_radius * num("/spirit/film_k_over_cp_kg_m_s") * pm::log(1.0 + num("/spirit/b_number"));
	o.gravity = chem::STANDARD_GRAVITY; // (Stage 420: one constant)
	{
		// (Stage 1014) a spirit burner's own, kept apart from `read`: no other rung's key holds them
		const Reader own{ j, &o.spirit_reads };
		if (own.has("/field/spirit/steady")) {
			o.spirit_steady = own.at("/field/spirit/steady").get<bool>();
		}
		if (own.has("/field/spirit/least_high")) {
			o.spirit_least_high = own.num("/field/spirit/least_high");
		}
		if (o.spirit_steady && own.has("/field/soot_checks")) { // (its damping, the checks')
			o.steady_damp = own.num("/field/soot_checks/damp_per_s");
			o.steady_mean = own.num("/field/soot_checks/mean_per_s");
		}
	}
	if (read != nullptr) {
		char bits[40];
		std::snprintf(bits, sizeof bits, "%a", o.gravity);
		read->emplace_back("chem::STANDARD_GRAVITY", bits); // (not of the file, but given as its data is)
	}
	// (Stage 565) the other makes of gas burner ("field" objects with a "fuel"), each its fuel's row, read after all the
	// rest: a Bunsen's and a spirit burner's rungs are keyed by what came before (`shared_reads`), so they stand as they were,
	// and each other make's by that and its own reads alone, so one added solves none of another's again
	o.shared_reads = read != nullptr ? read->size() : 0;
	for (const auto &[name, k] : j.at("field").items()) {
		if (!k.is_object() || !k.contains("fuel")) {
			continue;
		}
		Data::Burner b;
		b.name = name;
		const std::string x = "/field/" + name;
		b.fuel_name = at(x + "/fuel").get<std::string>();
		b.fuel = fuel("/field/fuels/" + b.fuel_name);
		b.bore_mm = num(x + "/bore_mm");
		b.gas_ml_min = num(x + "/gas_ml_min");
		b.least = num(x + "/least");
		b.primary_air = num(x + "/primary_air");
		o.burners.push_back(b);
	}
	return o;
}

// (Stage 587) the spirit burner's other fuels: "field" objects with a "spirit_fuel", each that fuel's row and its wick's
// rate by its own film ("spirit" "fuels"), read after the rest (data_of's), so no other rung's key moves
Bench bench_of(const std::string &flame_json) {
	Bench o;
	const nlohmann::json field = nlohmann::json::parse(flame_json).at("field");
	if (!field.contains("bench")) {
		return o;
	}
	const nlohmann::json &b = field.at("bench");
	for (const char *name : { "gauze", "crucible" }) { // (GAUZE, CRUCIBLE)
		if (!b.contains(name)) {
			break;
		}
		const auto n = static_cast<size_t>(o.overs++);
		o.half_m[n] = 0.5e-3 * b.at(name).at("bottom_mm").get<double>();
		o.rim_m[n] = 0.5e-3 * b.at(name).value("rim_mm", 0.0); // (inbox question 116: as drawn)
		o.tall_m[n] = 1e-3 * b.at(name).value("height_mm", 0.0);
		if (b.at(name).value("gauze", false)) { // (the bench's one gauze)
			const nlohmann::json &g = b.at("wire_gauze");
			const std::vector<double> law = g.at("law").get<std::vector<double>>();
			o.gauze[n] = Gauze{ 1e-3 * g.at("mesh_mm").get<double>(), 1e-3 * g.at("wire_mm").get<double>(), law.at(0), law.at(1), law.at(2) };
		}
	}
	o.above_m = 1e-3 * b.at("above_mm").get<double>();
	o.side = b.at("side").get<double>();
	o.over = b.at("over").get<double>();
	o.tip_m = 1e-3 * b.value("tip_mm", 0.0);
	return o;
}

double Body::half_at(double over_bottom_m) const {
	if (!(over_bottom_m > 0.0) || (tall_m > 0.0 && over_bottom_m > tall_m)) {
		return 0.0;
	}
	const double rim = rim_m > 0.0 ? rim_m : half_m;
	return tall_m > 0.0 ? half_m + (rim - half_m) * over_bottom_m / tall_m : half_m;
}

bool Bench::capped(const Body &body, double box_height_m) {
	// (its box is its domain's height where its light reaches it: the solver's domain within half a cell of top_m)
	return body.gap_m > 0.0 && body.top_m > 0.0 && box_height_m >= 0.985 * body.top_m;
}

Body Bench::body(int o, double gap_m, double free_height_m, bool open) const {
	Body b;
	if (o < 0 || o >= overs || !(gap_m > 0.0) || !(free_height_m > gap_m)) {
		return b;
	}
	b.gap_m = gap_m;
	b.half_m = half_m[static_cast<size_t>(o)];
	b.rim_m = rim_m[static_cast<size_t>(o)];
	b.tall_m = tall_m[static_cast<size_t>(o)];
	b.gauze = gauze[static_cast<size_t>(o)];
	// (inbox question 116) opened: a quarter over its free box, a flame turned up the body's side standing taller than free
	b.top_m = open ? 1.25 * free_height_m : std::min(free_height_m, gap_m + above_m);
	b.side = side;
	b.over = over;
	return b;
}

std::vector<SpiritMake> spirit_makes(const std::string &flame_json, Read *read) {
	const nlohmann::json j = nlohmann::json::parse(flame_json);
	const Reader r{ j, read };
	const auto at = [&r](const std::string &p) -> const nlohmann::json & { return r.at(p); };
	const auto has = [&r](const std::string &p) { return r.has(p); };
	const auto num = [&r](const std::string &p) { return r.num(p); };
	std::vector<SpiritMake> out;
	for (const auto &[name, k] : j.at("field").items()) {
		if (!k.is_object() || !k.contains("spirit_fuel")) {
			continue;
		}
		SpiritMake m;
		m.name = name;
		m.fuel_name = at("/field/" + name + "/spirit_fuel").get<std::string>();
		m.fuel = fuel_row(at, has, num, "/field/fuels/" + m.fuel_name);
		const std::string own = "/spirit/fuels/" + m.fuel_name;
		const double radius = num("/spirit/wick_radius_mm") * 1e-3; // (as data_of's, to the bit)
		m.wick_kg_s = 4.0 * PI * radius * num(own + "/film_k_over_cp_kg_m_s") * pm::log(1.0 + num(own + "/b_number"));
		out.push_back(std::move(m));
	}
	return out;
}

} // namespace lab::flame_field
