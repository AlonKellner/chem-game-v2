// A rivulet down a vessel's outside (GAME_SPEC §11 Over the brim, Stage 264): lab/rivulet.hpp.
#include "lab/rivulet.hpp"
#include "chem/math.hpp"
#include "chem/quantity.hpp"

#include <algorithm>
#include <cmath>

namespace lab::rivulet {

namespace {
constexpr double PI = 3.14159265358979323846;
constexpr double G = chem::STANDARD_GRAVITY; // m/s^2 (Stage 420: one constant)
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

namespace {

// the way from the brim to its foot (no stop), walked from the vessel's outside
std::vector<Place> down_now(const glass::Vessel &g) {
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
		out.push_back(Place{ b.r, b.y, len > 0.0 ? (a.y - b.y) / len : 1.0 });
	}
	return out;
}

// (GAME_SPEC §11 Over the brim, Stage 1375) the way to the foot, pure geometry: walked once for each of glass::find's
// shapes (they live as long as the program) and kept for the thread; another shape's walked again
const std::vector<Place> &down_kept(const glass::Vessel &g, std::vector<Place> &own) {
	if (!glass::kept(&g)) {
		own = down_now(g);
		return own;
	}
	thread_local std::vector<std::pair<const glass::Vessel *, std::vector<Place>>> ways;
	for (const auto &[v, way] : ways) {
		if (v == &g) {
			return way;
		}
	}
	ways.emplace_back(&g, down_now(g));
	return ways.back().second;
}

} // namespace

std::vector<Place> down(const glass::Vessel &g, double stop) {
	std::vector<Place> own;
	const std::vector<Place> &way = down_kept(g, own);
	if (!(stop >= 0.0) || way.empty()) {
		return way;
	}
	// (Stage 1375) the way to its foot cut where it meets `stop`: each place's sine is its piece's from the one above, as
	// the walk made it
	std::vector<Place> out{ way.front() };
	for (size_t i = 1; i < way.size(); ++i) {
		const Place &a = way[i - 1], &b = way[i];
		if (b.y <= stop) {
			const double t = a.y > b.y ? (a.y - stop) / (a.y - b.y) : 1.0;
			out.push_back(Place{ a.r + (b.r - a.r) * t, stop, b.sin_alpha });
			break;
		}
		out.push_back(b);
	}
	return out;
}

double foot(const glass::Vessel &g) {
	std::vector<Place> own;
	const std::vector<Place> &way = down_kept(g, own);
	return way.empty() ? 0.0 : way.back().r;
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

// ---- (Stage 265) the way's profile

double Way::held() const {
	double sum = coming;
	for (const double v : m3) {
		sum += v;
	}
	return sum;
}

Law law_of(const Liquid &liquid, const std::vector<Place> &way, double slowest) {
	Law out;
	out.liquid = liquid;
	const Along a = along(way);
	out.sin_alpha = a.sin_alpha;
	out.most = a.most;
	out.length = a.length;
	// (as run_speed: no faster than a fall from the brim down the way's height would bring it, on average)
	const double fall_s = (std::sqrt(COMES_OVER * COMES_OVER + 2.0 * G * a.height) - COMES_OVER) / G;
	out.fastest = fall_s > 0.0 ? a.length / fall_s : COMES_OVER;
	out.slowest = std::min(std::max(slowest, 0.0), out.fastest);
	return out;
}

double flux(const Law &law, double area) {
	const Liquid &l = law.liquid;
	if (!(area > 0.0) || !(l.density > 0.0) || !(l.viscosity > 0.0) || !(l.beta > 0.0)) {
		return 0.0;
	}
	const double s = std::max(law.sin_alpha, LEAST_SIN);
	const double c = 3.0 * l.density * G * s * l.beta / (35.0 * l.viscosity);
	const double widest = law.most > 0.0 ? 2.0 / 3.0 * l.beta * law.most * law.most : 0.0;
	double q = 0.0;
	if (widest > 0.0 && area > widest) {
		const double r = area / widest;
		q = c * widest * widest * r * r * r; // (as wide as its wall: a sheet, deeper as it carries more)
	} else {
		q = c * area * area;
	}
	if (law.fastest > 0.0) {
		q = std::min(q, law.fastest * area);
	}
	return std::max(q, law.slowest * area);
}

double area_for(const Law &law, double q) {
	if (!(q > 0.0)) {
		return 0.0;
	}
	double lo = 0.0, hi = 1.0e-9;
	for (int k = 0; k < 200 && flux(law, hi) < q; ++k) {
		hi *= 2.0;
	}
	for (int k = 0; k < 80; ++k) {
		const double mid = 0.5 * (lo + hi);
		(flux(law, mid) < q ? lo : hi) = mid;
	}
	return 0.5 * (lo + hi);
}

namespace {

// the cell its front is in (WAY_CELLS once it has come to the way's end), and what of that cell is wet (m)
int front_cell(const Way &way, double length, double &wet) {
	const double ds = length / WAY_CELLS;
	if (way.front >= 1.0) {
		wet = ds;
		return WAY_CELLS;
	}
	// (the cell it ends in: at a cell's end, that cell, all of it wet, not the next with none)
	int k = std::min(static_cast<int>(way.front * WAY_CELLS), WAY_CELLS - 1);
	wet = std::max(way.front * length - k * ds, 0.0);
	if (k > 0 && wet < 1.0e-9 * ds) {
		--k;
		wet += ds;
	}
	return k;
}

// `m3` laid from the front's cell's start (`k`) along `wet` metres of the way at one section, the front at its end
// (what passes the way's end returned)
double lay(Way &way, double length, int k, double m3, double wet) {
	const double ds = length / WAY_CELLS;
	double out = 0.0;
	if (!(wet > 0.0)) {
		way.m3[static_cast<size_t>(k)] += m3;
		return 0.0;
	}
	for (int i = k; i < WAY_CELLS && wet > 0.0; ++i) {
		const double here = std::min(wet, ds);
		way.m3[static_cast<size_t>(i)] += m3 * here / wet;
		m3 -= m3 * here / wet;
		wet -= here;
		way.front = std::min((i * ds + here) / length, 1.0);
	}
	if (wet > 0.0) {
		out = m3; // (past its end)
		way.front = 1.0;
	}
	return out;
}

} // namespace

void comes_over(Way &way, double m3) {
	if (!(m3 > 0.0)) {
		return;
	}
	if (way.dry()) {
		way.m3.assign(WAY_CELLS, 0.0);
		way.front = 1.0e-4; // (its front at its very start: a ten-thousandth of its way wet, so that it runs)
	}
	way.coming += m3;
}

double area_at(const Way &way, const Law &law, int cell) {
	if (way.dry() || cell < 0 || cell >= WAY_CELLS || !(law.length > 0.0)) {
		return 0.0;
	}
	const double ds = law.length / WAY_CELLS;
	double wet = 0.0;
	const int k = front_cell(way, law.length, wet);
	if (cell < k) {
		return way.m3[static_cast<size_t>(cell)] / ds;
	}
	if (cell == k) {
		return wet > 1.0e-12 ? way.m3[static_cast<size_t>(cell)] / wet : 0.0;
	}
	return 0.0;
}

void drawn_at(const Law &law, double area, double &half, double &deep) {
	half = deep = 0.0;
	if (!(area > 0.0) || !(law.liquid.beta > 0.0)) {
		return;
	}
	// (its width the law's for what it carries, as Stage 264's at a rate: where it runs no faster than a fall lets it, its
	// section is more than the law's, and the more is its depth, not its width; its depth what holds its section, a
	// parabola's: (4/3) half-width x its middle's depth)
	half = half_width(law.liquid, flux(law, area), law.sin_alpha, law.most);
	if (!(half > 0.0)) {
		half = std::sqrt(1.5 * area / law.liquid.beta);
		half = law.most > 0.0 ? std::min(half, law.most) : half;
	}
	deep = 0.75 * area / half;
}

double run(Way &way, const Law &law, double seconds, double gone) {
	if (way.dry() || !(seconds > 0.0)) {
		return 0.0;
	}
	if (!(law.length > 0.0)) {
		const double all = way.held();
		way = Way{};
		return all;
	}
	const double ds = law.length / WAY_CELLS;
	double out = 0.0, left = seconds;
	// (what stands over its brim lets onto it HOLD_S's share in the run, evenly through it; what is left stands there on)
	double letting = std::min(-chem::portable::expm1(-seconds / HOLD_S) * way.coming, way.coming);
	const double coming_m3_s = letting / seconds;
	std::vector<double> moved(WAY_CELLS, 0.0);
	for (int part = 0; left > 0.0; ++part) {
		double wet = 0.0;
		const int k = front_cell(way, law.length, wet);
		// the fastest of it: each part's move within a length (a sheet's wave runs at three times its speed)
		double fastest = 0.0;
		for (int i = 0; i <= std::min(k, WAY_CELLS - 1); ++i) {
			const double a = area_at(way, law, i);
			fastest = a > 0.0 ? std::max(fastest, flux(law, a) / a) : fastest;
		}
		// (nothing on it yet but what comes: as fast as anything on it runs)
		fastest = fastest > 0.0 ? fastest : way.coming > 0.0 ? law.fastest : 0.0;
		double h = fastest > 0.0 ? std::min(left, ds / (3.0 * fastest)) : left;
		if (part >= 4096) {
			h = left; // (a step far longer than its moves: the rest at once, each length's move no more than it holds)
		}
		// each full length's (behind the front) on to the next, by what its section carries; the last's, off the way
		std::fill(moved.begin(), moved.end(), 0.0);
		for (int i = 0; i < std::min(k, WAY_CELLS); ++i) {
			moved[static_cast<size_t>(i)] = std::min(flux(law, way.m3[static_cast<size_t>(i)] / ds) * h, way.m3[static_cast<size_t>(i)]);
		}
		for (int i = 0; i < std::min(k, WAY_CELLS); ++i) {
			const double m = moved[static_cast<size_t>(i)];
			way.m3[static_cast<size_t>(i)] -= m;
			if (i + 1 < WAY_CELLS) {
				way.m3[static_cast<size_t>(i + 1)] += m;
			} else {
				out += m;
			}
		}
		// what comes over in the part, onto its first length, after its moves (so that what a step leaves on it is as it
		// stands between parts: at a steady rate, one section all its way); the last part's, all it lets on in the run
		const double in = h >= left ? letting : std::min(coming_m3_s * h, letting);
		letting -= in;
		way.coming -= in;
		way.m3[0] += in;
		if (k < WAY_CELLS) {
			// its front: what its cell holds runs on into the dry way at its section's speed, laid at one section over
			// what of the way it then wets
			const double m = way.m3[static_cast<size_t>(k)];
			way.m3[static_cast<size_t>(k)] = 0.0;
			// (at its section as it stands with what came in the part: what first comes onto a dry way runs from the start)
			const double a = wet > 1.0e-12 ? m / wet : 0.0;
			const double front_u = a > 0.0 ? flux(law, a) / a : 0.0;
			const double grown = wet + front_u * h;
			const double was_front = way.front;
			out += lay(way, law.length, k, m, a > 0.0 ? grown : 0.0);
			if (!(a > 0.0)) {
				way.front = was_front;
			}
		}
		left -= h;
	}
	if (way.held() < gone) {
		out += way.held();
		way = Way{};
	}
	return out;
}

} // namespace lab::rivulet
