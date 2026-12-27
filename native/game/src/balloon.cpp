// A balloon's shape (GAME_SPEC §13 "A balloon's shape", Stage 1429; lab/balloon.hpp): the simulated shapes' few numbers
// (chem_balloongen's, from data/balloon.json) read back, interpolated by volume and mouth, drawn, and made a vessel's glass.
#include "lab/balloon.hpp"

#include "chem/math.hpp"
#include "lab/balloon_solve.hpp"

#include "lab/balloon_built.inc"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <mutex>
#include <tuple>

namespace lab::balloon {

namespace {

namespace pm = chem::portable;
namespace b = built;

// where x lies between a table's places (ascending): the place under it and the share past it, held within the table
void between(const double *at, int n, double x, int &i, double &share) {
	if (x <= at[0]) {
		i = 0;
		share = 0.0;
		return;
	}
	if (x >= at[n - 1]) {
		i = n - 2;
		share = 1.0;
		return;
	}
	i = 0;
	while (i + 2 < n && at[i + 1] <= x) {
		++i;
	}
	share = (x - at[i]) / (at[i + 1] - at[i]);
}

// the shape's numbers at a volume and a mouth: straight between the mouths, and between the volumes by their logarithm
solve::Shape shape_at(double ml, double mouth) {
	int im = 0, iv = 0;
	double tm = 0.0, tv = 0.0;
	between(b::MOUTH_CM, b::MOUTHS, mouth, im, tm);
	static const std::array<double, b::VOLUMES> logs = [] {
		std::array<double, b::VOLUMES> l{};
		for (int k = 0; k < b::VOLUMES; ++k) {
			l[static_cast<size_t>(k)] = pm::log(b::VOLUME_ML[k]);
		}
		return l;
	}();
	between(logs.data(), b::VOLUMES, pm::log(std::max(ml, b::VOLUME_ML[0])), iv, tv);
	solve::Shape s{};
	for (int k = 0; k < solve::SHAPE_NUMBERS; ++k) {
		const double a = b::SHAPES[im][iv][k] + (b::SHAPES[im][iv + 1][k] - b::SHAPES[im][iv][k]) * tv;
		const double c = b::SHAPES[im + 1][iv][k] + (b::SHAPES[im + 1][iv + 1][k] - b::SHAPES[im + 1][iv][k]) * tv;
		s[static_cast<size_t>(k)] = a + (c - a) * tm;
	}
	return s;
}

constexpr int FINE = 96; // (its volume measured on this many pieces)

} // namespace

double neck_cm() {
	return b::NECK_CM;
}

double rest_cm() {
	return b::REST_CM;
}

double rest_ml(double mouth_cm) {
	int i = 0;
	double t = 0.0;
	between(b::MOUTH_CM, b::MOUTHS, mouth_cm, i, t);
	return b::REST_ML[i] + (b::REST_ML[i + 1] - b::REST_ML[i]) * t;
}

double rest_thickness_cm(double wall_g) {
	return wall_g / b::LATEX_G_CM3 / b::REST_AREA_CM2;
}

double curve_cm() {
	return b::CURVE_CM;
}

std::vector<Stored> stored() {
	std::vector<Stored> out;
	for (int m = 0; m < b::MOUTHS; ++m) {
		for (int k = 0; k < b::VOLUMES; ++k) {
			out.push_back({ b::MOUTH_CM[m], b::VOLUME_ML[k], b::WORST_CM[m][k], b::PRESSURE_PA[m][k], static_cast<int>(b::KIND[m][k]) });
		}
	}
	return out;
}

double burst_ml(double mouth_cm) {
	int i = 0;
	double t = 0.0;
	between(b::MOUTH_CM, b::MOUTHS, mouth_cm, i, t);
	return b::BURST_ML[i] + (b::BURST_ML[i + 1] - b::BURST_ML[i]) * t;
}

std::vector<Burst> bursts() {
	std::vector<Burst> out;
	for (int m = 0; m < b::MOUTHS; ++m) {
		out.push_back({ b::MOUTH_CM[m], b::BURST_ML[m], b::MOST_ML[m], b::REACHED_I1[m] });
	}
	return out;
}

double fail_kelvin() {
	return b::FAIL_K;
}

double rubber_cm3(double wall_g) {
	return wall_g / b::LATEX_G_CM3;
}

double torn_ml() {
	return b::VOLUME_ML[0];
}

double between_ml(double from_ml, double to_ml, double share) {
	const double a = pm::cbrt(std::max(from_ml, 0.0)), c = pm::cbrt(std::max(to_ml, 0.0)), s = std::clamp(share, 0.0, 1.0);
	const double r = a + (c - a) * s;
	return r * r * r;
}

std::string check_BB1(const std::vector<BurstRow> &rows) {
	for (const BurstRow &r : rows) {
		if (r.burst_before && r.gas_quanta > 0) {
			return "BB1: " + r.id + " burst in an earlier step and holds " + std::to_string(r.gas_quanta) + " quanta of gas";
		}
	}
	return {};
}

double least_ml() {
	return b::VOLUME_ML[0];
}

Profile profile(double ml, double mouth_cm) {
	const double mouth = std::clamp(mouth_cm, b::MOUTH_CM[0], b::MOUTH_CM[b::MOUTHS - 1]);
	const double held = std::max(ml, b::VOLUME_ML[0]);
	const solve::Shape s = shape_at(held, mouth);
	std::vector<double> r, y, thin;
	solve::profile_of(s, mouth_cm, FINE, r, y, thin, 4); // (the volume by the midpoint rule, 4 to a piece of 1/96)
	// its height drawn out or in till it holds what it holds (its numbers between two volumes hold between them)
	const double stretch = held / std::max(solve::volume_of(r, y), 1e-12);
	Profile p;
	for (const double x : r) {
		p.widest = std::max(p.widest, x);
	}
	solve::profile_of(s, mouth_cm, CORNERS, r, y, thin);
	for (size_t i = 0; i < r.size(); ++i) {
		p.points.push_back({ r[i], y[i] * stretch });
		p.thinned.push_back(std::max(thin[i], 1e-3));
	}
	p.height = p.points.back().y;
	return p;
}

Profile step_profile(double ml, double mouth_cm) {
	struct Entry {
		long long key = 0;
		double mouth = -1.0;
		Profile p;
	};
	thread_local Entry memo[8];
	thread_local unsigned next = 0;
	const double held = std::max(ml, b::VOLUME_ML[0]);
	const long long key = static_cast<long long>(pm::log(held) * 1000.0 + 0.5);
	for (const Entry &e : memo) {
		if (e.mouth == mouth_cm && e.key == key) {
			return e.p;
		}
	}
	Entry &e = memo[next++ % 8];
	e.key = key;
	e.mouth = mouth_cm;
	e.p = profile(pm::exp(static_cast<double>(key) / 1000.0), mouth_cm);
	return e.p;
}

namespace {

// its glass, with what it was made of (a scene written to a file names it by these: `made_of`)
struct Made : glass::Vessel {
	double ml = 0.0, mouth_cm = 0.0, wall_g = 0.0;
};

// a polyline's corners each rounded by the arc that reaches halfway along the shorter of its two pieces: a curve whose
// direction turns smoothly (its arcs meeting its pieces' middles), its first and last points kept
std::vector<glass::Corner> smooth(const std::vector<glass::Point> &at) {
	const size_t n = at.size();
	std::vector<glass::Corner> corners(n);
	for (size_t k = 0; k < n; ++k) {
		corners[k].p = at[k];
		if (k == 0 || k + 1 == n) {
			continue;
		}
		const double ar = at[k].r - at[k - 1].r, ay = at[k].y - at[k - 1].y, br = at[k + 1].r - at[k].r, by = at[k + 1].y - at[k].y;
		const double la = pm::hypot(ar, ay), lb = pm::hypot(br, by);
		if (la < 1e-12 || lb < 1e-12) {
			continue;
		}
		const double turn = pm::acos(std::clamp((ar * br + ay * by) / (la * lb), -1.0, 1.0));
		if (turn > 1e-9) {
			corners[k].fillet = 0.5 * std::min(la, lb) / pm::tan(0.5 * turn);
		}
	}
	return corners;
}

// its rubber as glass from a profile whose heights are drawn out by `stretch`
// (no paths' table: a balloon's gas leaves by no path of its own, and the table is the most of a vessel's making)
std::shared_ptr<Made> made(const Profile &p, double stretch, double ml, double h0) {
	const size_t n = p.points.size();
	std::vector<glass::Point> in(n), out(n);
	std::vector<double> thick(n);
	for (size_t i = 0; i < n; ++i) {
		thick[i] = h0 * p.thinned[i];
	}
	// the profile is its rubber's inside (what the gas fills), under its top's thickness; its outside each point's
	// thickness out from it, along the profile's normal away from the gas (a vessel's: its base the balloon's top, its
	// brim the neck, where both end at its height)
	for (size_t i = 0; i < n; ++i) {
		in[i] = { p.points[i].r, p.points[i].y * stretch + thick[0] };
	}
	for (size_t i = 0; i < n; ++i) {
		const glass::Point a = in[i == 0 ? 0 : i - 1], c = in[i + 1 < n ? i + 1 : n - 1];
		const double dr = c.r - a.r, dy = c.y - a.y, len = std::max(pm::hypot(dr, dy), 1e-12);
		out[i] = { i == 0 ? 0.0 : in[i].r + thick[i] * dy / len, i + 1 == n ? in[i].y : in[i].y - thick[i] * dr / len };
	}
	out[0].y = 0.0;
	auto v = std::make_shared<Made>();
	v->kind = "balloon";
	v->nominal_ml = ml;
	v->height = in.back().y;
	v->diameter = 2.0 * std::max_element(out.begin(), out.end(), [](const glass::Point &x, const glass::Point &y) { return x.r < y.r; })->r;
	v->wall = *std::min_element(thick.begin(), thick.end());
	v->floor = thick.front();
	v->outside = glass::rounded(smooth(out));
	v->inside = glass::rounded(smooth(in));
	return v;
}

} // namespace

std::shared_ptr<const glass::Vessel> vessel(double ml, double mouth_cm, double wall_g) {
	static std::mutex lock;
	static std::map<std::tuple<int64_t, double, double>, std::shared_ptr<const glass::Vessel>> kept;
	// its volume taken to the nearest of steps of a twentieth of a per cent (a balloon filling frame by frame is made once
	// a step, not once a frame: its size moves by a sixtieth of a per cent a step)
	constexpr double STEP = 1.0005;
	const double held = std::max(ml, least_ml());
	const int64_t at = static_cast<int64_t>(std::llround(pm::log(held) / pm::log(STEP)));
	const auto key = std::make_tuple(at, mouth_cm, wall_g);
	const std::lock_guard<std::mutex> hold(lock);
	if (const auto found = kept.find(key); found != kept.end()) {
		return found->second;
	}
	const double stepped = pm::exp(static_cast<double>(at) * pm::log(STEP));
	const Profile p = profile(stepped, mouth_cm);
	const double h0 = rest_thickness_cm(wall_g);
	// its glass's inside made to hold what the gas does: its heights drawn out by what the drawn inside (its corners rounded
	// and its rubber's thickness taken in) lacks, twice (drawing out the heights draws out the volume nearly alike)
	double stretch = 1.0;
	std::shared_ptr<Made> v = made(p, stretch, stepped, h0);
	for (int round = 0; round < 2; ++round) {
		stretch *= stepped / std::max(v->capacity(), 1e-12);
		v = made(p, stretch, stepped, h0);
	}
	v->ml = ml;
	v->mouth_cm = mouth_cm;
	v->wall_g = wall_g;
	if (kept.size() > 256) {
		kept.clear();
	}
	kept[key] = v;
	return v;
}

bool made_of(const glass::Vessel &v, double &ml, double &mouth_cm, double &wall_g) {
	if (v.kind != "balloon") {
		return false;
	}
	const Made &m = static_cast<const Made &>(v); // (a balloon's glass is made here alone)
	ml = m.ml;
	mouth_cm = m.mouth_cm;
	wall_g = m.wall_g;
	return true;
}

} // namespace lab::balloon
