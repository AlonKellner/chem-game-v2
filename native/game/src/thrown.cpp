// (Stage 839, GAME_SPEC §11 Bumping, The throw) a thrown drop's flight: dv/dt = -g - (g / v_t^2) |v| v, integrated at a
// fixed step (its midpoint's: second order), the same on every machine
#include "lab/thrown.hpp"

#include "chem/quantity.hpp"

#include <algorithm>
#include <cmath>

namespace lab::thrown {

namespace {
constexpr double G_CM = 100.0 * chem::STANDARD_GRAVITY;
constexpr double STEP_S = 1.0e-3;
constexpr double MOST_S = 10.0;

struct State {
	double x = 0.0, z = 0.0, u = 0.0, w = 0.0;
};

State next(const Launch &l, const State &s, double h) {
	const double k = l.terminal_cm_s > 0.0 ? G_CM / (l.terminal_cm_s * l.terminal_cm_s) : 0.0;
	const auto pull = [&](double u, double w, double &du, double &dw) {
		const double v = std::sqrt(u * u + w * w);
		du = -k * v * u;
		dw = -G_CM - k * v * w;
	};
	double du = 0.0, dw = 0.0;
	pull(s.u, s.w, du, dw);
	const double um = s.u + 0.5 * h * du, wm = s.w + 0.5 * h * dw;
	pull(um, wm, du, dw);
	return State{ s.x + h * um, s.z + h * wm, s.u + h * du, s.w + h * dw };
}
} // namespace

auto at(const Launch &launch, double seconds) -> At {
	State s{ 0.0, 0.0, launch.side_cm_s, launch.up_cm_s };
	const double until = std::min(std::max(seconds, 0.0), MOST_S);
	double t = 0.0;
	while (t < until && s.z > -launch.from_cm) {
		const double h = std::min(STEP_S, until - t);
		const State n = next(launch, s, h);
		if (n.z <= -launch.from_cm) { // (on the floor: where it came down, along its last step)
			const double f = (s.z + launch.from_cm) / std::max(s.z - n.z, 1e-12);
			return At{ s.x + f * (n.x - s.x), -launch.from_cm };
		}
		s = n;
		t += h;
	}
	return At{ s.x, s.z };
}

auto lands_s(const Launch &launch) -> double {
	State s{ 0.0, 0.0, launch.side_cm_s, launch.up_cm_s };
	double t = 0.0;
	while (t < MOST_S) {
		const State n = next(launch, s, STEP_S);
		if (n.z <= -launch.from_cm) {
			return t + STEP_S * (s.z + launch.from_cm) / std::max(s.z - n.z, 1e-12);
		}
		s = n;
		t += STEP_S;
	}
	return MOST_S;
}

} // namespace lab::thrown
