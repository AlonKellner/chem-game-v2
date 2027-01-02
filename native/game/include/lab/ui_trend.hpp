// (Stage 1836, GAME_SPEC §13.1; the user, 2027-01-01, look B) A reading's trend as a level 0 to 3 and a sign: the change of the reading over the last
// WINDOW_S seconds as a share of the property's scale S, a second; a level rises at once and falls only after HOLD_S below its threshold (no flicker,
// SM1). Pure: the clock and the value in, the level out (tested against scripted traces, `test_icons_1836.cpp`).
#pragma once

#include <cmath>
#include <deque>
#include <utility>

namespace lab::trend {

inline constexpr double WINDOW_S = 2.0; // the change is read over this
inline constexpr double HOLD_S = 0.5; // a level falls only after being below its threshold this long
inline constexpr double SAMPLE_S = 0.1; // one sample this often
inline constexpr double LEAST_SPAN_S = 0.4; // a change is not read from samples closer than this

// a level's thresholds, in scales a second: volume, mass, pH; temperature's
inline constexpr double STEPS[3] = { 0.5, 2.0, 8.0 };
inline constexpr double STEPS_TEMPERATURE[3] = { 0.25, 1.0, 4.0 };

struct State {
	std::deque<std::pair<double, double>> samples; // (clock, value), the last WINDOW_S seconds
	int level = 0; // 0 steady, 1 to 3 triangles
	int sign = 0; // 1 rising, -1 falling, 0 steady
	double below = -1.0; // since when the change has been under the level's threshold (-1: it has not)
};

// one reading at `clock` (seconds): `scale` is one step of the property (a hundredth of the vessel's volume, a hundredth of the mass, a kelvin, 0.05 pH)
inline void update(State &s, double clock, double value, double scale, const double (&steps)[3] = STEPS) {
	if (s.samples.empty() || clock - s.samples.back().first >= SAMPLE_S) {
		s.samples.emplace_back(clock, value);
	} else {
		s.samples.back().second = value;
	}
	while (s.samples.size() > 2 && clock - s.samples[1].first >= WINDOW_S) {
		s.samples.pop_front();
	}
	const auto &[t0, v0] = s.samples.front();
	if (clock - t0 < LEAST_SPAN_S || scale <= 0.0) {
		return;
	}
	const double per_s = (value - v0) / (clock - t0) / scale; // scales a second
	const double mag = std::fabs(per_s);
	int raw = 0;
	for (int k = 0; k < 3; ++k) {
		raw += mag >= steps[k] ? 1 : 0;
	}
	if (raw >= s.level && raw > 0) {
		s.level = raw;
		s.sign = per_s > 0.0 ? 1 : -1;
		s.below = -1.0;
	} else if (raw < s.level) {
		if (s.below < 0.0) {
			s.below = clock;
		}
		if (clock - s.below >= HOLD_S) {
			s.level = raw;
			s.below = -1.0;
			s.sign = raw > 0 ? (per_s > 0.0 ? 1 : -1) : 0;
		}
	}
}

// the signed level as the row shows it: +2 two triangles up, -1 one down, 0 none
inline int signed_level(const State &s) { return s.level * s.sign; }

} // namespace lab::trend
