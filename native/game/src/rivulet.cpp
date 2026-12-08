// A rivulet down a vessel's outside (GAME_SPEC §11 Over the brim, Stage 264): lab/rivulet.hpp.
#include "lab/rivulet.hpp"
#include "chem/math.hpp"

#include <algorithm>
#include <cmath>

namespace lab::rivulet {

namespace {
constexpr double PI = 3.14159265358979323846;
constexpr double G = 9.80665; // m/s^2
constexpr double LEAST_SIN = 0.05; // a wall no nearer level than this is taken at it
constexpr int SAMPLES = 24; // points a piece of the profile is walked by
} // namespace

Liquid of(double density, double viscosity, double dry_cos) {
	Liquid out;
	out.density = density;
	out.viscosity = viscosity;
	out.beta = std::clamp(chem::portable::acos(std::clamp(dry_cos, -1.0, 1.0)), LEAST_BETA, 0.5 * PI);
	return out;
}

double half_width(const Liquid &liquid, double q, double sin_alpha, double most) {
	if (!(q > 0.0) || !(liquid.density > 0.0) || !(liquid.viscosity > 0.0) || !(liquid.beta > 0.0)) {
		return 0.0;
	}
	const double s = std::max(sin_alpha, LEAST_SIN), b = liquid.beta;
	const double a4 = 105.0 * liquid.viscosity * q / (4.0 * liquid.density * G * s * b * b * b);
	const double a = std::sqrt(std::sqrt(a4));
	return most > 0.0 ? std::min(a, most) : a;
}

double section(const Liquid &liquid, double a) {
	return 2.0 / 3.0 * liquid.beta * a * a;
}

double speed(const Liquid &liquid, double q, double sin_alpha, double most) {
	const double a = half_width(liquid, q, sin_alpha, most);
	if (!(a > 0.0)) {
		return 0.0;
	}
	const double s = std::max(sin_alpha, LEAST_SIN);
	const double free = q / section(liquid, a);
	if (most > 0.0 && a >= most) {
		// as wide as its wall: a sheet, no wider, so thicker; its depth's then a falling film's: q / (2 most) a metre of
		// its width, Nusselt's mean speed g sin(alpha) h^2 / 3 nu at h = (3 nu q' / g sin(alpha))^(1/3)
		const double per = q / (2.0 * most), nu = liquid.viscosity / liquid.density;
		const double h = chem::portable::cbrt(3.0 * nu * per / (G * s));
		return per / h;
	}
	return free;
}

double flux_full(const Liquid &liquid, double tension, double a, double alpha) {
	const double m = std::sqrt(liquid.density * G * chem::portable::cos(alpha) / tension), ma = m * a;
	const double coth = 1.0 / chem::portable::tanh(ma);
	const double f = 15.0 * ma * coth * coth * coth - 15.0 * coth * coth - 9.0 * ma * coth + 4.0;
	const double b = liquid.beta;
	return b * b * b * liquid.density * G * chem::portable::sin(alpha) * f / (9.0 * liquid.viscosity * m * m * m * m);
}

std::vector<Place> down(const glass::Vessel &g, double stop) {
	std::vector<glass::Point> up; // the outside from the axis at the base to the brim
	for (const glass::Piece &p : g.outside) {
		for (int k = up.empty() ? 0 : 1; k <= SAMPLES; ++k) {
			up.push_back(p.at(static_cast<double>(k) / SAMPLES));
		}
	}
	std::vector<Place> out;
	if (up.size() < 2) {
		return out;
	}
	// (the lowest the outside comes to from each place down to the axis: where the way reaches it, it is at its foot, and
	// it leaves the glass there: a flat base's edge, not across under it)
	std::vector<double> lowest(up.size());
	for (size_t i = 0; i < up.size(); ++i) {
		lowest[i] = i > 0 ? std::min(lowest[i - 1], up[i].y) : up[i].y;
	}
	out.push_back(Place{ up.back().r, up.back().y, 1.0 });
	for (size_t i = up.size() - 1; i-- > 0;) {
		const glass::Point &a = up[i + 1], &b = up[i];
		if (b.y > a.y + 1e-9 || a.y <= lowest[i] + 1e-9) {
			break; // the outside rises again, or goes no lower: its foot was the last
		}
		const double len = chem::portable::hypot(b.r - a.r, b.y - a.y);
		const double sine = len > 0.0 ? (a.y - b.y) / len : 1.0;
		if (stop >= 0.0 && b.y <= stop) {
			const double t = a.y > b.y ? (a.y - stop) / (a.y - b.y) : 1.0;
			out.push_back(Place{ a.r + (b.r - a.r) * t, stop, sine });
			break;
		}
		out.push_back(Place{ b.r, b.y, sine });
	}
	return out;
}

Along along(const std::vector<Place> &way) {
	Along out;
	double r = 0.0, s = 0.0;
	for (size_t i = 1; i < way.size(); ++i) {
		const double len = 0.01 * chem::portable::hypot(way[i].r - way[i - 1].r, way[i].y - way[i - 1].y);
		out.length += len;
		s += len * way[i].sin_alpha;
		r += len * 0.01 * 0.5 * (way[i].r + way[i - 1].r);
	}
	if (out.length > 0.0) {
		out.sin_alpha = s / out.length;
		out.most = PI * r / out.length; // half its wall's round, its mean
	}
	out.height = way.size() >= 2 ? 0.01 * std::max(way.front().y - way.back().y, 0.0) : 0.0;
	return out;
}

double run_speed(const Liquid &liquid, const std::vector<Place> &way, double q) {
	const Along a = along(way);
	if (!(a.length > 0.0)) {
		return 0.0;
	}
	// no faster than it could have fallen that far from the brim, over which it came at COMES_OVER, on average over its
	// way (the law has no inertia: a great flow would run down faster than a fall)
	const double fall_s = (std::sqrt(COMES_OVER * COMES_OVER + 2.0 * G * a.height) - COMES_OVER) / G;
	const double fastest = fall_s > 0.0 ? a.length / fall_s : COMES_OVER;
	return std::min(speed(liquid, q, a.sin_alpha, a.most), fastest);
}

double seconds(const Liquid &liquid, const std::vector<Place> &way, double q) {
	const double v = run_speed(liquid, way, q);
	return v > 0.0 ? along(way).length / v : 0.0;
}

} // namespace lab::rivulet
