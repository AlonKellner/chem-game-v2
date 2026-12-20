#pragma once
// (Stage 523, GAME_SPEC §12.5 "Gas and air apart") A Bunsen's gas and its air set apart: its ladder (data/flame.json
// "field" "bunsen" "ladder") is the line where one opening sets both; its `sides` are ladders of the same airs, each its
// gas that share of the way from the line to the least gas a rung has (`toward` under 0) or to it wide open (over 0).
// Apart from the solver (lab/flame_solve.hpp), whose source is in every rung's key: a side solves no rung of the line.
#include "lab/flame_solve.hpp"

#include <algorithm>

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

// (Stage 565) another make's gas burner, its gas and air apart as a Bunsen's
inline Stream gas_burner(const Data &d, const Data::Burner &b, double gas, double air) {
	return sided(gas_burner(d, b, air), b.least, gas, air);
}

} // namespace lab::flame_field
