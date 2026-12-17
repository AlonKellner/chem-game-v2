// A bench centrifuge's laws (GAME_SPEC §13 centrifuge, §6 Its field; Stage 468): its rotor, its run's closed form, the
// field on a tube it holds.
#include "lab/centrifuge.hpp"

#include "chem/math.hpp"
#include "chem/quantity.hpp"
#include "lab/centrifuges_data.hpp"
#include "nlohmann/json.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

namespace lab::centrifuge {

namespace pm = chem::portable;

namespace {
constexpr double PI = 3.14159265358979323846;
constexpr double RAD_PER_RPM = 2.0 * PI / 60.0;
} // namespace

namespace {
Rotor machine(const char *which) {
	Rotor o;
	const nlohmann::json j = nlohmann::json::parse(CENTRIFUGES_JSON).at(which);
	o.name = j.at("name").get<std::string>();
	o.rotor = j.at("rotor").get<std::string>();
	o.places = j.at("places").get<int>();
	o.tip_m = j.at("tip_mm").get<double>() * 1e-3;
	o.rcf_at_tip = j.at("rcf_at_tip").get<double>();
	o.most_rpm = j.at("most_rpm").get<double>();
	o.least_rpm = j.at("least_rpm").get<double>();
	o.step_rpm = j.at("step_rpm").get<double>();
	o.run_up_s = j.at("run_up_s").get<double>();
	o.run_up_share = j.at("run_up_share").get<double>();
	o.run_down_s = j.at("run_down_s").get<double>();
	o.coast_s = j.at("coast_s").get<double>();
	o.timer_least_s = j.at("timer_least_s").get<double>();
	o.timer_most_s = j.at("timer_most_s").get<double>();
	o.warmed_k = j.at("warmed_k").get<double>();
	o.warmed_after_s = j.at("warmed_after_s").get<double>();
	const nlohmann::json &size = j.at("size_mm");
	o.width_mm = size.at(0).get<double>();
	o.depth_mm = size.at(1).get<double>();
	o.height_mm = size.at(2).get<double>();
	o.shakes_g = j.at("shakes_g").get<double>();
	o.trips_g = j.at("trips_g").get<double>();
	o.windage_w = j.at("windage_w").get<double>();
	o.dial_rpm = j.at("dial_rpm").get<double>();
	o.dial_s = j.at("dial_s").get<std::vector<double>>();
	o.rated_g_ml = j.value("rated_g_ml", 0.0);
	o.least_c = j.value("least_c", 0.0);
	o.most_c = j.value("most_c", 0.0);
	o.chamber_w_k = j.value("chamber_w_k", 0.0);
	return o;
}
} // namespace

const Rotor &rotor() {
	static const Rotor r = machine("centrifuge");
	return r;
}

const Rotor &ultra() {
	static const Rotor r = machine("ultracentrifuge");
	return r;
}

const Rotor &analytical() {
	static const Rotor r = machine("analytical_ultracentrifuge");
	return r;
}

const Rotor &rotor_of(std::string_view kind) {
	return kind == "analytical_ultracentrifuge" ? analytical() : kind == "ultracentrifuge" ? ultra() : rotor();
}

double Rotor::rated_rpm(double g_ml) const {
	return rated_g_ml > 0.0 && g_ml > rated_g_ml ? most_rpm * std::sqrt(rated_g_ml / g_ml) : most_rpm;
}

double omega2_of(double rpm) {
	const double w = rpm * RAD_PER_RPM;
	return w * w;
}

double stops_at(const Run &run) {
	if (!run.running()) {
		return 0.0;
	}
	double at = run.timer_s > 0.0 ? run.timer_s : NEVER;
	if (run.stop_s >= 0.0) {
		at = std::min(at, run.stop_s);
	}
	return at;
}

namespace {
// its speed while it runs up or at speed (before it stops)
double driven(const Run &run, double t, const Rotor &r) {
	return std::min(r.run_up_rpm_s() * t, run.rpm);
}
double falls(const Run &run, const Rotor &r) {
	return run.coast ? r.coast_rpm_s() : r.run_down_rpm_s();
}
} // namespace

double rpm_at(const Run &run, double t, const Rotor &r) {
	if (!run.running() || t <= 0.0) {
		return 0.0;
	}
	const double stop = stops_at(run);
	if (t <= stop) {
		return driven(run, t, r);
	}
	return std::max(0.0, driven(run, stop, r) - falls(run, r) * (t - stop));
}

double rests_at(const Run &run, const Rotor &r) {
	const double stop = stops_at(run);
	if (stop >= NEVER) {
		return NEVER;
	}
	return stop + driven(run, stop, r) / falls(run, r);
}

bool running_up(const Run &run, double t, const Rotor &r) {
	return run.running() && t >= 0.0 && t < stops_at(run) && r.run_up_rpm_s() * t < run.rpm;
}

double mean_omega2(const Run &run, double t0, double t1, const Rotor &r) {
	if (!run.running() || !(t1 > t0)) {
		return omega2_of(rpm_at(run, t0, r));
	}
	// its speed is linear between these: the integral of its square over each piece, (b - a)(r_a^2 + r_a r_b + r_b^2)/3
	const double stop = stops_at(run);
	const double up = std::min(run.rpm / r.run_up_rpm_s(), stop);
	const std::array<double, 4> knees = { 0.0, up, stop, rests_at(run, r) };
	double a = t0, sum = 0.0;
	for (size_t k = 0; k <= knees.size(); ++k) {
		const double b = k < knees.size() ? std::min(knees[k], t1) : t1;
		if (b > a) {
			const double ra = rpm_at(run, a, r), rb = rpm_at(run, b, r);
			sum += (b - a) * (ra * ra + ra * rb + rb * rb) / 3.0;
			a = b;
		}
	}
	return sum / (t1 - t0) * RAD_PER_RPM * RAD_PER_RPM;
}

double next_event(const Run &run, double t, const Rotor &r) {
	if (!run.running()) {
		return NEVER;
	}
	const double stop = stops_at(run);
	const double up = std::min(run.rpm / r.run_up_rpm_s(), stop);
	for (const double at : { up, stop, rests_at(run, r) }) {
		if (at > t && at < NEVER) {
			return at;
		}
	}
	return NEVER;
}

Field field(double omega2, double liquid_m, double middle_m, const Rotor &r) {
	const double g = chem::STANDARD_GRAVITY;
	if (!(omega2 > 0.0)) {
		return Field{ g, 0.0 };
	}
	const double tip = r.tip_m;
	// the bucket hangs along the resultant at the tube's middle, whose radius its own angle sets: the fixed point
	// r_c = tip - middle sin theta, to the last bit (each round's change at most a quarter of the last's, where omega^2
	// r_c is near g; a fixed most of rounds)
	double sin_t = 1.0, cos_t = 0.0;
	for (int round = 0; round < 64; ++round) {
		const double out = omega2 * (tip - middle_m * sin_t);
		const double h = pm::hypot(out, g);
		const double was = sin_t;
		sin_t = out / h;
		cos_t = g / h;
		if (sin_t == was) {
			break;
		}
	}
	const double surface_r = tip - liquid_m * sin_t;
	return Field{ g * cos_t + omega2 * surface_r * sin_t, omega2 * sin_t * sin_t };
}

std::string check_CF1(double omega2, const Field &f, double liquid_m, double middle_m, double tolerance, const Rotor &r) {
	// (GAME_SPEC §18 CF1) a held tube's field is its rotor's: still, g and none; turning, its bucket's angle the fixed
	// point of g sin theta = omega^2 (tip - middle sin theta) cos theta, its gradient omega^2 sin^2 theta, its surface's
	// g cos theta + omega^2 R sin theta at its liquid's radius
	const double g = chem::STANDARD_GRAVITY;
	if (!(omega2 > 0.0)) {
		return f.surface == g && f.gradient == 0.0 ? std::string() : "CF1: a still rotor's tube is not at g";
	}
	if (!(f.gradient > 0.0) || !(f.gradient <= omega2 * (1.0 + tolerance))) {
		return "CF1: its gradient is not omega^2 sin^2 theta of any angle";
	}
	const double sin_t = std::sqrt(std::min(1.0, f.gradient / omega2)), cos_t = std::sqrt(std::max(0.0, 1.0 - sin_t * sin_t));
	const double tip = r.tip_m;
	const double lhs = g * sin_t, rhs = omega2 * (tip - middle_m * sin_t) * cos_t;
	// (Stage 508) its cosine read off 1 - sin^2 carries that difference's rounding over itself: at 1e5 x g a part in 1e6
	const double rounding = omega2 * tip * 4.5e-16 / std::max(cos_t, 1e-8);
	if (std::abs(lhs - rhs) > tolerance * std::max(lhs, g) + 1e-9 * g + rounding) {
		return "CF1: its bucket does not hang along the resultant at its middle";
	}
	const double surface = g * cos_t + omega2 * (tip - liquid_m * sin_t) * sin_t;
	if (std::abs(f.surface - surface) > tolerance * surface) {
		return "CF1: its surface's field is not its rotor's at its liquid's radius";
	}
	return std::string();
}

double rcf(double omega2, const Rotor &r) {
	return omega2 * r.tip_m / chem::STANDARD_GRAVITY;
}

} // namespace lab::centrifuge
