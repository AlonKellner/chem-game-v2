#pragma once
// (Stage 523, GAME_SPEC §12.5 "Gas and air apart") A Bunsen's gas and its air set apart: its ladder (data/flame.json
// "field" "bunsen" "ladder") is the line where one opening sets both; its `sides` are ladders of the same airs, each its
// gas that share of the way from the line to the least gas a rung has (`toward` under 0) or to it wide open (over 0).
// Apart from the solver (lab/flame_solve.hpp), whose revision is in every rung's key: a side solves no rung of the line.
#include "lab/flame_solve.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace lab::flame_field {

// the gas's opening of a side's rung of an air's, `least` the ladder's first
inline double side_gas(double air, double toward, double least) {
	return air + toward * (toward < 0.0 ? air - least : 1.0 - air);
}

// a Bunsen's stream, its gas and its air's openings (0 to 1) apart: its mixture is its air's alone (a jet draws in air
// in proportion to its gas, so its collar sets their ratio), its flow its gas's
inline Stream sided(Stream s, double least, double gas, double air) {
	if (gas != air) { // (on the line, the line's own to the last bit)
		const auto flow = [least](double open) { return least + (1.0 - least) * std::clamp(open, 0.0, 1.0); };
		const double more = flow(gas) / flow(air);
		s.cold_speed_m_s *= more;
		s.speed_m_s *= more;
	}
	return s;
}

inline Stream bunsen(const Data &d, double gas, double air) {
	return sided(bunsen(d, air), d.least, gas, air);
}

// (Stage 587) a spirit burner of another fuel (data/flame.json "field" objects with a "spirit_fuel"): its fuel's row and
// its wick's rate, Spalding's by its own film. Apart from the solver: a fuel added solves none of the others' rungs again
struct SpiritMake {
	std::string name, fuel_name;
	Fuel fuel;
	double wick_kg_s = 0.0;
};
// what data_of leaves: `read` gets what was read, after its own (a make's key: the reads before the makes, and those of
// its own field, its fuel's row and its film)
std::vector<SpiritMake> spirit_makes(const std::string &flame_json, Read *read = nullptr);
// a spirit make's data: the spirit burner's, its fuel and its wick its own
inline Data spirit_data(const Data &d, const SpiritMake &m) {
	Data o = d;
	o.ethanol = m.fuel;
	o.wick_kg_s = m.wick_kg_s;
	return o;
}
inline const SpiritMake *spirit_make(const std::vector<SpiritMake> &all, const std::string &name) {
	for (const SpiritMake &m : all) {
		if (m.name == name) {
			return &m;
		}
	}
	return nullptr;
}

// (Stage 565) another make's gas burner, its gas and air apart as a Bunsen's
inline Stream gas_burner(const Data &d, const Data::Burner &b, double gas, double air) {
	return sided(gas_burner(d, b, air), b.least, gas, air);
}

// (Stage 635) a ladder's rung as chem_flamegen solves it (and lab_tests' flame_revision, its sample): its data (a spirit
// make's fuel and wick; a side's box) and its stream. `base` its burner (a side's, its line's), `kind` its ladder's name,
// a side's `gas` side_gas's
inline Data rung_data(const Data &d, const std::vector<SpiritMake> &spirits, const std::string &base, double most_high) {
	const SpiritMake *lamp = spirit_make(spirits, base);
	Data own = lamp != nullptr ? spirit_data(d, *lamp) : d;
	if (most_high > 0.0) {
		own.most_high = most_high;
	}
	// (Stage 1014) a spirit burner's domain its own least height
	if (d.spirit_least_high > 0.0 && (base == "spirit" || lamp != nullptr)) {
		own.least_high = d.spirit_least_high;
		own.most_high = std::max(own.most_high, own.least_high);
	}
	return own;
}
inline Stream rung_stream(const Data &d, const std::vector<SpiritMake> &spirits, const std::string &kind, const std::string &base, bool side, double gas, double param) {
	const Data::Burner *make = d.burner(base);
	const SpiritMake *lamp = spirit_make(spirits, base);
	return make != nullptr ? (side ? gas_burner(d, *make, gas, param) : gas_burner(d, *make, param)) :
		   side			   ? bunsen(d, gas, param) :
		   kind == "bunsen" ? bunsen(d, param) :
							  spirit(lamp != nullptr ? spirit_data(d, *lamp) : d, param);
}

} // namespace lab::flame_field
