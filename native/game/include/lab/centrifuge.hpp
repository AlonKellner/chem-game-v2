#pragma once
// A bench centrifuge (GAME_SPEC §13 centrifuge; Stage 468, T-SEP-3): its rotor from data/centrifuges.json, its run's
// speed as a closed form of the time since it started, the mean of its square over a step, its events, and the field
// a tube it holds feels (§6 Its field: a swing-out rotor's, exactly linear in depth).
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace lab::centrifuge {

// the machine (a Hettich ROTOFIX 32 A, its swing-out rotor 1619: docs/DATA_SOURCES.md 'A bench centrifuge (Stage 468)')
struct Rotor {
	std::string name, rotor;
	int places = 6;
	double tip_m = 0.151; // a tube's tip from the axis, swung out
	double rcf_at_tip = 2701.0;
	double most_rpm = 4000.0, least_rpm = 500.0, step_rpm = 100.0;
	double run_up_s = 22.0, run_up_share = 0.97, run_down_s = 25.0, coast_s = 120.0;
	double timer_least_s = 60.0, timer_most_s = 5940.0;
	double warmed_k = 10.0, warmed_after_s = 3600.0;
	double width_mm = 366.0, depth_mm = 430.0, height_mm = 257.0;
	double shakes_g = 2.0, trips_g = 10.0;
	double windage_w = 0.0; // a held tube's windage at its most speed, W (calibrated: Hettich's 10 K in an hour)
	double dial_rpm = 500.0; // its panel's steps of speed, and its timer's settings (s)
	std::vector<double> dial_s;
	// (Stage 508) an ultracentrifuge: the density of its tubes' contents its most speed is rated for, g/mL (0: none given),
	// the temperatures its chamber is set to, C, and a held tube's heat link to it, W/K (0: none, the room's air's)
	double rated_g_ml = 0.0, least_c = 0.0, most_c = 0.0, chamber_w_k = 0.0;
	// the speed it may turn at with contents that dense: past its rating, less by sqrt(rating / density)
	double rated_rpm(double g_ml) const;
	double run_up_rpm_s() const { return run_up_share * most_rpm / run_up_s; } // its constant acceleration, rpm/s
	double run_down_rpm_s() const { return most_rpm / run_down_s; }
	double coast_rpm_s() const { return most_rpm / coast_s; }
};
const Rotor &rotor();
// (Stage 508) an ultracentrifuge (an Optima MAX-XP, its rotor MLS-50: "An ultracentrifuge (Stage 508)"), and a machine by its kind's name
const Rotor &ultra();
const Rotor &analytical(); // (Stage 546) an analytical one (an Optima XL-A, its rotor An-60 Ti)
const Rotor &rotor_of(std::string_view kind);

// a run, its times counted in seconds from its start: the speed set (rpm; none: still), when it began to run down (a
// stop; below 0: none yet), its timer (none: continuous) and whether it coasts unbraked (its drive tripped)
struct Run {
	double rpm = 0.0;
	double timer_s = 0.0, stop_s = -1.0;
	bool coast = false;
	bool running() const { return rpm > 0.0; }
};

inline constexpr double NEVER = 1e300;
// when it begins to run down (its timer's end or its stop, the earlier; none: NEVER)
double stops_at(const Run &run);
// its speed `t` s from its start (rpm): up at a constant rate to its setting, then at it, then down to rest
double rpm_at(const Run &run, double t, const Rotor &r = rotor());
// when it comes to rest (none: NEVER)
double rests_at(const Run &run, const Rotor &r = rotor());
// the mean of omega^2 over [t0, t1] (rad^2/s^2), exact: the integral of its piecewise linear speed's square
double mean_omega2(const Run &run, double t0, double t1, const Rotor &r = rotor());
// its next event after `t` (its run-up's end, its timer's, its rest; none: NEVER)
double next_event(const Run &run, double t, const Rotor &r = rotor());
// whether it is still running up at `t`
bool running_up(const Run &run, double t, const Rotor &r = rotor());
// omega^2 at a speed (rad^2/s^2)
double omega2_of(double rpm);

// the field along a tube it holds at omega^2 (§6 Its field): the bucket hung along the resultant of g and omega^2 r at
// its middle (`middle_m` from the tube's tip along it), the surface of its liquid `liquid_m` from its tip:
// a0 = g cos theta + omega^2 R sin theta, w2 = omega^2 sin^2 theta. Still: g and none, exactly
struct Field {
	double surface = 0.0, gradient = 0.0;
};
Field field(double omega2, double liquid_m, double middle_m, const Rotor &r = rotor());
// (GAME_SPEC §18 CF1, Stage 468) a held tube's field is its rotor's at omega^2, to a relative `tolerance`: "" where it
// is, else what is wrong
std::string check_CF1(double omega2, const Field &f, double liquid_m, double middle_m, double tolerance, const Rotor &r = rotor());
// the relative centrifugal force at its tips (omega^2 r / g)
double rcf(double omega2, const Rotor &r = rotor());

} // namespace lab::centrifuge
