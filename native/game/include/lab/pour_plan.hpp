#pragma once
// A hand's pour plan (Stage 1754, GAME_SPEC §13 "A pour's plan"): one smooth bell over the plan's seconds, whatever the vessel,
// that ends at the line (or empty) at its last instant. The flow is what is left times the bell's share of what is left of the
// bell, so a pour that fell behind catches up smoothly and one that ran ahead eases off; never a step, never longer.
#include <algorithm>

namespace lab {

// The bell's height at `u` (0 to 1 of the plan): a smoothstep up over its first quarter, flat, a smoothstep down over its last.
inline double pour_bell(double u) {
	constexpr double EDGE = 0.25;
	if (u <= 0.0 || u >= 1.0) {
		return 0.0;
	}
	const double x = u < EDGE ? u / EDGE : (u > 1.0 - EDGE ? (1.0 - u) / EDGE : 1.0);
	return x * x * (3.0 - 2.0 * x);
}

// The flow, mL/s, for the step of `dt` seconds at `elapsed` of `plan_s` seconds with `left_ml` still to pour.
inline double pour_plan_flow(double left_ml, double elapsed, double plan_s, double dt) {
	if (left_ml <= 1e-9 || dt <= 0.0) {
		return 0.0;
	}
	const double tau = plan_s - elapsed;
	constexpr double SHORT = 1e-6; // (the last step takes what is left to the line and no more: a remainder stays short, never over: the user's rule)
	if (tau <= 1e-6 * dt) {
		return 0.0; // (the plan is over: the command ends with its last frame; what the lab has not yet taken out of the vessel is not asked again)
	}
	if (tau <= dt * (1.0 + 1e-6)) {
		return left_ml * (1.0 - SHORT) / dt;
	}
	constexpr int SLICES = 96;
	const double u0 = std::max(elapsed / plan_s, 0.0), width = (1.0 - u0) / SLICES;
	double area = 0.0; // (the bell's integral from here to the end, in plan-seconds)
	for (int i = 0; i < SLICES; ++i) {
		area += pour_bell(u0 + (i + 0.5) * width) * width * plan_s;
	}
	if (area <= 1e-12) {
		return left_ml * (1.0 - SHORT) / dt;
	}
	const double now = pour_bell(u0 + 0.5 * dt / plan_s);
	return std::min(left_ml * now / area, left_ml * (1.0 - SHORT) / dt);
}

} // namespace lab
