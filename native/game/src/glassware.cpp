// A vessel in its whole shape (GAME_SPEC §12.3, Stage 24): profiles of straight pieces and arcs.
#include "lab/glassware.hpp"
#include "chem/math.hpp"
#include "chem/quantity.hpp"

#include "lab/contents.hpp"
#include "lab/glassware_data.hpp"

#include <bit>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cmath>
#include <memory>
#include <mutex>
#include <numbers>

namespace lab::glass {

namespace {

using std::numbers::pi;

Point add(Point a, Point b) { return { a.r + b.r, a.y + b.y }; }
Point sub(Point a, Point b) { return { a.r - b.r, a.y - b.y }; }
Point mul(Point a, double k) { return { a.r * k, a.y * k }; }
double dot(Point a, Point b) { return a.r * b.r + a.y * b.y; }
double cross(Point a, Point b) { return a.r * b.y - a.y * b.r; }
double length(Point a) { return std::sqrt(dot(a, a)); }
Point unit(Point a) { return mul(a, 1.0 / length(a)); }
Point left(Point d) { return { -d.y, d.r }; } // the normal to the left of a direction: into the glass

// where two lines (a point and a direction each) meet
Point meet(Point p, Point d, Point q, Point e) {
	const double den = cross(d, e);
	if (std::abs(den) < 1e-15) {
		return q;
	}
	return add(p, mul(d, cross(sub(q, p), e) / den));
}

const nlohmann::json &table() {
	static const nlohmann::json t = nlohmann::json::parse(GLASSWARE_JSON);
	return t;
}

// the piece's height at s, and a piece's s where its height is y (it runs up or down, never both)
double s_at(const Piece &p, double y) {
	double lo = 0.0, hi = 1.0;
	const bool up = p.at(1.0).y > p.at(0.0).y;
	for (int i = 0; i < 80; ++i) {
		const double mid = 0.5 * (lo + hi);
		const bool still = mid == lo || mid == hi; // (as level's own search: from here every turn is the same)
		((p.at(mid).y < y) == up ? lo : hi) = mid;
		if (still) {
			break;
		}
	}
	return 0.5 * (lo + hi);
}

// pi r^2 dy along a piece, from s = 0 to s1
double swept(const Piece &p, double s1) {
	if (!p.arc) {
		const Point b = p.at(s1);
		return pi / 3.0 * (b.y - p.a.y) * (p.a.r * p.a.r + p.a.r * b.r + b.r * b.r);
	}
	// Gauss-Legendre, 20 points: the integrand is smooth in the arc's angle
	static const double x[10] = { 0.0765265211334973, 0.2277858511416451, 0.3737060887154195, 0.5108670019508271, 0.6360536807265150, 0.7463319064601508,
		0.8391169718222188, 0.9122344282513259, 0.9639719272779138, 0.9931285991850949 };
	static const double w[10] = { 0.1527533871307258, 0.1491729864726037, 0.1420961093183820, 0.1316886384491766, 0.1181945319615184, 0.1019301198172404,
		0.0832767415767048, 0.0626720483341091, 0.0406014298003869, 0.0176140071391521 };
	double sum = 0.0;
	const double dt = (p.t1 - p.t0) * s1;
	for (int i = 0; i < 20; ++i) {
		const double u = 0.5 * s1 * (1.0 + (i < 10 ? -x[i] : x[i - 10]));
		const double t = p.t0 + (p.t1 - p.t0) * u;
		const double r = p.centre.r + p.radius * chem::portable::cos(t);
		sum += w[i % 10] * r * r * p.radius * chem::portable::cos(t);
	}
	return pi * sum * 0.5 * dt;
}

// A chain's volume under heights, as Vessel::volume_below sums it, for the many heights of one search (Stage 68).
// volume_below adds, piece by piece in order, each piece's whole volume once it lies wholly below y and a part of the
// one y cuts; where every piece lies over the ones before it (a vessel's inside from its floor up), those wholly
// below are the first k, and their sum is the running sum here, made with the same additions in the same order: the
// same number, bit for bit. A chain that turns back down is summed as volume_below sums it.
class VolumeBelow {
public:
	explicit VolumeBelow(const Chain &chain) : chain_(chain) {
		run_.push_back(0.0);
		double v = 0.0, top = -INFINITY;
		for (size_t i = 0; i < chain.size(); ++i) {
			const Piece &p = chain[i];
			const double y0 = std::min(p.a.y, p.b.y), y1 = std::max(p.a.y, p.b.y);
			if (y1 - y0 < 1e-15) {
				continue; // volume_below passes it by at every height
			}
			if (y0 < top) {
				ordered_ = false;
				return;
			}
			top = y1;
			pieces_.push_back(i);
			tops_.push_back(y1);
			v += swept(p, 1.0);
			run_.push_back(v);
		}
	}
	double operator()(double y) const {
		if (!ordered_) {
			return slow(y);
		}
		// the pieces wholly below: those whose top is at most y (tops_ rises)
		const size_t k = static_cast<size_t>(std::upper_bound(tops_.begin(), tops_.end(), y) - tops_.begin());
		double v = run_[k];
		if (k < pieces_.size()) {
			const Piece &p = chain_[pieces_[k]];
			if (std::min(p.a.y, p.b.y) < y) {
				v += swept(p, s_along(k, p, y)); // the one y cuts; every later piece starts over it
			}
		}
		return v;
	}

private:
	// s_at's search, its points along the piece kept from the last search on the same piece: a search for a nearby
	// height takes the same first turns, at the same midpoints, so it reads the same points again (each the piece's
	// own at(mid), a function of mid alone) and computes only where it turns otherwise. The same turns, the same s.
	double s_along(size_t k, const Piece &p, double y) const {
		if (path_piece_ != k) {
			path_piece_ = k;
			path_depth_ = 0;
			path_up_ = p.at(1.0).y > p.at(0.0).y;
		}
		double lo = 0.0, hi = 1.0;
		for (int i = 0; i < 80; ++i) {
			const double mid = 0.5 * (lo + hi);
			const auto d = static_cast<size_t>(i);
			double at_mid = 0.0;
			if (d < path_depth_ && path_mid_[d] == mid) {
				at_mid = path_y_[d];
			} else {
				at_mid = p.at(mid).y;
				path_mid_[d] = mid;
				path_y_[d] = at_mid;
				path_depth_ = d + 1;
			}
			const bool still = mid == lo || mid == hi; // (as level's own search: from here every turn is the same)
			((at_mid < y) == path_up_ ? lo : hi) = mid;
			if (still) {
				break;
			}
		}
		return 0.5 * (lo + hi);
	}
	mutable size_t path_piece_ = SIZE_MAX, path_depth_ = 0;
	mutable bool path_up_ = false;
	mutable std::array<double, 80> path_mid_{}, path_y_{};

	double slow(double y) const {
		double v = 0.0;
		for (const Piece &p : chain_) {
			const double y0 = std::min(p.a.y, p.b.y), y1 = std::max(p.a.y, p.b.y);
			if (y1 - y0 < 1e-15 || y0 >= y) {
				continue;
			}
			v += swept(p, y1 <= y ? 1.0 : s_at(p, y));
		}
		return v;
	}
	const Chain &chain_;
	bool ordered_ = true;
	std::vector<size_t> pieces_; // the pieces volume_below can add, in order
	std::vector<double> tops_; // their tops
	std::vector<double> run_; // run_[k]: the first k of them summed, as volume_below sums them
};

double radius_on(const Chain &chain, double y) {
	double r = 0.0;
	bool any = false;
	for (const Piece &p : chain) {
		const double y0 = std::min(p.a.y, p.b.y), y1 = std::max(p.a.y, p.b.y);
		if (y < y0 - 1e-12 || y > y1 + 1e-12) {
			continue;
		}
		any = true;
		if (y1 - y0 < 1e-15) {
			r = std::max(r, std::max(p.a.r, p.b.r));
		} else {
			r = std::max(r, p.at(s_at(p, y)).r);
		}
	}
	return any ? r : 0.0;
}

// the vertex where a widest-at-R fillet of radius `fillet` turns a flat base up a line to `toward`
double base_corner(double R, double fillet, Point toward) {
	double v = R;
	for (int i = 0; i < 60; ++i) {
		const Point d2 = unit(sub(toward, Point{ v, 0.0 }));
		const double turn = chem::portable::acos(std::clamp(d2.r, -1.0, 1.0));
		v = R - fillet + fillet * chem::portable::tan(0.5 * turn);
	}
	return v;
}

// the polyline's last segment carried on to height y
void reach(std::vector<Corner> &corners, double y) {
	const size_t n = corners.size();
	const Point d = sub(corners[n - 1].p, corners[n - 2].p);
	if (std::abs(d.y) > 1e-15) {
		corners[n - 1].p = add(corners[n - 2].p, mul(d, (y - corners[n - 2].p.y) / d.y));
	}
}

} // namespace

Point Piece::at(double s) const {
	if (!arc) {
		return add(a, mul(sub(b, a), s));
	}
	const double t = t0 + (t1 - t0) * s;
	return { centre.r + radius * chem::portable::cos(t), centre.y + radius * chem::portable::sin(t) };
}

Chain rounded(const std::vector<Corner> &corners) {
	const size_t n = corners.size();
	Chain chain;
	if (n < 2) {
		return chain;
	}
	// how far each corner's arc reaches along its two segments, scaled down where two would overlap
	std::vector<double> reach_of(n, 0.0), turn(n, 0.0), side(n, 0.0);
	for (size_t k = 1; k + 1 < n; ++k) {
		const Point d1 = unit(sub(corners[k].p, corners[k - 1].p)), d2 = unit(sub(corners[k + 1].p, corners[k].p));
		turn[k] = chem::portable::acos(std::clamp(dot(d1, d2), -1.0, 1.0));
		side[k] = cross(d1, d2) >= 0.0 ? 1.0 : -1.0;
		if (corners[k].fillet > 0.0 && turn[k] > 1e-12) {
			reach_of[k] = corners[k].fillet * chem::portable::tan(0.5 * turn[k]);
		}
	}
	for (size_t i = 0; i + 1 < n; ++i) {
		const double len = length(sub(corners[i + 1].p, corners[i].p));
		const double want = reach_of[i] + reach_of[i + 1];
		if (want > len) {
			reach_of[i] *= len / want;
			reach_of[i + 1] *= len / want;
		}
	}
	Point from = corners[0].p;
	for (size_t k = 1; k < n; ++k) {
		const Point d1 = unit(sub(corners[k].p, corners[k - 1].p));
		const Point to = sub(corners[k].p, mul(d1, reach_of[k]));
		if (length(sub(to, from)) > 1e-12) {
			Piece line;
			line.a = from;
			line.b = to;
			chain.push_back(line);
		}
		from = to;
		if (k + 1 < n && reach_of[k] > 0.0) {
			const Point d2 = unit(sub(corners[k + 1].p, corners[k].p));
			const double radius = reach_of[k] / chem::portable::tan(0.5 * turn[k]);
			Piece arc;
			arc.arc = true;
			arc.a = to;
			arc.b = add(corners[k].p, mul(d2, reach_of[k]));
			arc.centre = add(to, mul(left(d1), side[k] * radius));
			arc.radius = radius;
			arc.t0 = chem::portable::atan2(arc.a.y - arc.centre.y, arc.a.r - arc.centre.r);
			arc.t1 = chem::portable::atan2(arc.b.y - arc.centre.y, arc.b.r - arc.centre.r);
			while (side[k] > 0.0 && arc.t1 < arc.t0) {
				arc.t1 += 2.0 * pi;
			}
			while (side[k] < 0.0 && arc.t1 > arc.t0) {
				arc.t1 -= 2.0 * pi;
			}
			chain.push_back(arc);
			from = arc.b;
		}
	}
	return chain;
}

std::vector<Corner> inward(const std::vector<Corner> &corners) {
	const size_t n = corners.size();
	std::vector<Corner> out = corners;
	if (n < 2) {
		return out;
	}
	std::vector<Point> p(n - 1), d(n - 1);
	for (size_t i = 0; i + 1 < n; ++i) {
		d[i] = unit(sub(corners[i + 1].p, corners[i].p));
		p[i] = add(corners[i].p, mul(left(d[i]), corners[i].thickness));
	}
	// the first corner on the axis, the last where its segment ends, moved; each between where two meet
	out[0].p = std::abs(d[0].r) > 1e-15 ? add(p[0], mul(d[0], -p[0].r / d[0].r)) : p[0];
	out[n - 1].p = add(corners[n - 1].p, mul(left(d[n - 2]), corners[n - 2].thickness));
	for (size_t k = 1; k + 1 < n; ++k) {
		out[k].p = meet(p[k - 1], d[k - 1], p[k], d[k]);
		const double moved = 0.5 * (corners[k - 1].thickness + corners[k].thickness);
		out[k].fillet = cross(d[k - 1], d[k]) >= 0.0 ? std::max(0.0, corners[k].fillet - moved) : corners[k].fillet + moved;
	}
	return out;
}

Chain below(const Chain &chain, double y) {
	Chain out;
	for (const Piece &p : chain) {
		if (std::max(p.a.y, p.b.y) <= y + 1e-12) {
			out.push_back(p);
			continue;
		}
		if (std::min(p.a.y, p.b.y) < y) {
			const double s = s_at(p, y);
			Piece cut = p;
			cut.b = p.at(s);
			cut.b.y = y;
			if (p.arc) {
				cut.t1 = p.t0 + (p.t1 - p.t0) * s;
			}
			out.push_back(cut);
		}
		break;
	}
	return out;
}

double Vessel::volume_below(double y) const {
	double v = 0.0;
	for (const Piece &p : inside) {
		const double y0 = std::min(p.a.y, p.b.y), y1 = std::max(p.a.y, p.b.y);
		if (y1 - y0 < 1e-15 || y0 >= y) {
			continue;
		}
		v += swept(p, y1 <= y ? 1.0 : s_at(p, y));
	}
	return v;
}

double Vessel::outside_below(double y) const {
	double v = 0.0;
	for (const Piece &p : outside) {
		const double y0 = std::min(p.a.y, p.b.y), y1 = std::max(p.a.y, p.b.y);
		if (y1 - y0 < 1e-15 || y0 >= y) {
			continue;
		}
		v += swept(p, y1 <= y ? 1.0 : s_at(p, y));
	}
	return v;
}

double Vessel::capacity() const {
	return volume_below(height);
}

double Vessel::level(double cm3) const {
	if (cm3 <= 0.0) {
		return floor;
	}
	// (Stage 312) The last search kept, on each thread, for each of the last few insides asked (by the inside itself,
	// its floor and its height: a vessel made in a loop may stand where the last one stood): its capacity, and each
	// step's midpoint with the volume under it. A search for a volume near the last (a liquid evaporating, asked at
	// every step and every frame) takes the same first turns at the same midpoints: their volumes are read back, and
	// from where it turns otherwise they are computed. The same turns, the same level, to the bit (composing ksp's
	// scene spent 5 % of its time here, a quarter once the rest was kept).
	// (Stage 412) Several searches kept for an inside, and the last answers: test tubes of one shape asked in turn
	// (activity series' rack: the scene, the drawn item, its light and its bubbles each ask each tube) each took up
	// the search the tube before left, which parted from theirs within a few turns, and computed the rest again. A
	// search is taken up where it goes furthest with this one's turns; one that parts early is another vessel's, kept,
	// and an empty or the longest unasked one is taken in its place. The same turns, the same level.
	constexpr size_t SEARCHES = 8, ANSWERS = 16, SAME_FROM = 12; // (a search parted after SAME_FROM turns: the same vessel's)
	struct Path {
		std::vector<std::pair<double, double>> steps; // (each step's midpoint, and the volume under it)
		uint64_t asked = 0;
	};
	struct Search {
		Chain inside;
		double floor = 0.0, height = 0.0, capacity = 0.0;
		std::array<Path, SEARCHES> paths;
		std::array<std::pair<double, double>, ANSWERS> answers{}; // (a volume and its level; volume 0: none)
		size_t answer_next = 0;
	};
	thread_local std::array<Search, 32> kept;
	thread_local size_t next = 0;
	thread_local uint64_t clock = 0;
	++clock;
	Search *s = nullptr;
	for (Search &k : kept) {
		if (!k.inside.empty() && k.floor == floor && k.height == height && k.inside == inside) {
			s = &k;
			break;
		}
	}
	if (s == nullptr) {
		s = &kept[next];
		next = (next + 1) % kept.size();
		s->inside = inside;
		s->floor = floor;
		s->height = height;
		s->capacity = capacity();
		for (Path &p : s->paths) {
			p.steps.clear();
			p.asked = 0;
		}
		s->answers.fill({ 0.0, 0.0 });
		s->answer_next = 0;
	}
	if (cm3 >= s->capacity) {
		return height;
	}
	for (const auto &[asked, answer] : s->answers) {
		if (asked == cm3) {
			return answer;
		}
	}
	// the search that goes furthest with this one's turns
	const auto along = [&](const Path &p) {
		double lo = floor, hi = height;
		size_t i = 0;
		for (; i < p.steps.size(); ++i) {
			const double mid = 0.5 * (lo + hi);
			if (p.steps[i].first != mid) {
				break;
			}
			(p.steps[i].second < cm3 ? lo : hi) = mid;
		}
		return i;
	};
	Path *path = &s->paths[0];
	size_t furthest = 0;
	for (Path &p : s->paths) {
		const size_t n = along(p);
		if (n > furthest || (n == furthest && p.asked > path->asked)) {
			path = &p;
			furthest = n;
		}
	}
	if (furthest < path->steps.size() && furthest < SAME_FROM) {
		// another vessel's search: kept, and its first turns taken into an empty one or the longest unasked
		Path *spare = &s->paths[0];
		for (Path &p : s->paths) {
			if (p.asked < spare->asked) {
				spare = &p;
			}
		}
		if (spare != path) {
			spare->steps.assign(path->steps.begin(), path->steps.begin() + static_cast<std::ptrdiff_t>(furthest));
			path = spare;
		}
	}
	path->asked = clock;
	// (Stage 68) the volume under each height from one table of the pieces' running sum, the same numbers as
	// volume_below's; and once the midpoint is an end, the search stands still: that step's choice is made and every
	// later one would make it again, so it stops there, at the same answer
	std::optional<VolumeBelow> below;
	double lo = floor, hi = height;
	for (size_t i = 0; i < 70; ++i) {
		const double mid = 0.5 * (lo + hi);
		const bool still = mid == lo || mid == hi;
		double v = 0.0;
		if (i < path->steps.size() && path->steps[i].first == mid) {
			v = path->steps[i].second;
		} else {
			if (!below) {
				below.emplace(inside);
			}
			v = (*below)(mid);
			path->steps.resize(i);
			path->steps.emplace_back(mid, v);
		}
		(v < cm3 ? lo : hi) = mid;
		if (still) {
			break;
		}
	}
	const double answer = 0.5 * (lo + hi);
	s->answers[s->answer_next] = { cm3, answer };
	s->answer_next = (s->answer_next + 1) % ANSWERS;
	return answer;
}

void Vessel::make_paths() {
	constexpr double PI_ = 3.14159265358979323846;
	constexpr double least_cm = 0.3; // a vessel full to its brim keeps its gas a few mm under it
	const double all = capacity(), r_mouth = mouth();
	capacity_cached = all;
	// (Stage 1110) the swell's slices, each asked as swell_walk asked it
	swell_below.assign(SWELL_SLICES, 0.0);
	swell_radius.assign(SWELL_SLICES, 0.0);
	for (int i = 0; i < SWELL_SLICES; ++i) {
		const double y0 = floor + (height - floor) * i / SWELL_SLICES, y1 = floor + (height - floor) * (i + 1) / SWELL_SLICES;
		swell_below[static_cast<size_t>(i)] = volume_below(y1);
		swell_radius[static_cast<size_t>(i)] = radius_inside(0.5 * (y0 + y1));
	}
	paths.assign(PATHS + 1, 0.0);
	for (size_t k = 0; k <= PATHS; ++k) {
		const double from = std::min(level(all * static_cast<double>(k) / PATHS), height);
		constexpr int SLICES = 1000; // (made once: a slender tube's 1/A(z) changes fast)
		const double dz = (height - from) / SLICES;
		double path = 0.0;
		for (int i = 0; i < SLICES; ++i) {
			const double r = std::max(radius_inside(from + (i + 0.5) * dz), 0.1 * r_mouth);
			path += dz / (PI_ * r * r);
		}
		paths[k] = std::max(path, least_cm / (PI_ * r_mouth * r_mouth));
	}
}

double Vessel::mouth_path(double held_cm3) const {
	if (paths.size() != PATHS + 1) {
		return 0.0;
	}
	const double f = std::clamp(held_cm3 / capacity_cached * PATHS, 0.0, static_cast<double>(PATHS));
	const auto k = std::min(static_cast<size_t>(f), size_t{ PATHS - 1 });
	return paths[k] + (paths[k + 1] - paths[k]) * (f - static_cast<double>(k));
}

double Vessel::mouth() const {
	return radius_inside(height - 1e-6);
}

double Vessel::head_inverted(double cm3) const {
	// upside down, what it holds lies from its mouth: the depth over the mouth that holds cm3
	if (cm3 <= 0.0) {
		return 0.0;
	}
	const double all = capacity();
	if (cm3 >= all) {
		return height - floor;
	}
	double lo = 0.0, hi = height - floor;
	for (int i = 0; i < 70; ++i) {
		const double mid = 0.5 * (lo + hi);
		((all - volume_below(height - mid)) < cm3 ? lo : hi) = mid;
	}
	return 0.5 * (lo + hi);
}

double square_cm() {
	return table().at("square_mm").get<double>() / 10.0;
}

double stir_bar_cm() {
	return table().at("stir_bar").at("length_mm").get<double>() / 10.0;
}

double stir_bar_most_of_width() {
	return table().at("stir_bar").at("most_of_width").get<double>();
}

double tubing_bore() {
	return table().at("tubing").at("bore_mm").get<double>() / 10.0;
}

double tubing_length() {
	return table().at("tubing").at("length_mm").get<double>() / 10.0;
}

double seals() {
	return table().at("seals_mm").get<double>() / 10.0;
}

double rests_at(const Vessel &v, double mouth_cm) {
	if (!(mouth_cm > 0.0) || !(v.height > 0.0)) {
		return -1.0;
	}
	// the first step up its outside where it reaches the mouth, then that step halved down to a micrometre
	const int steps = static_cast<int>(v.height / 0.05) + 1;
	double below = 0.0;
	for (int k = 0; k <= steps; ++k) {
		const double y = std::min(v.height, v.height * k / steps);
		if (v.radius_outside(std::clamp(y, 1e-6, v.height - 1e-6)) >= mouth_cm) {
			if (k == 0) {
				return 0.0;
			}
			double lo = below, hi = y;
			for (int i = 0; i < 40 && hi - lo > 1e-6; ++i) {
				const double mid = 0.5 * (lo + hi);
				(v.radius_outside(mid) >= mouth_cm ? hi : lo) = mid;
			}
			return hi;
		}
		below = y;
	}
	return -1.0;
}

const CakeDewatering &cake_dewatering() {
	static const CakeDewatering read = [] {
		const nlohmann::json &c = table().at("cake_dewatering");
		CakeDewatering out;
		out.breakthrough = c.at("breakthrough").get<double>();
		out.pore_index = c.at("pore_index").get<double>();
		out.irreducible = c.at("irreducible").get<double>();
		out.irreducible_coefficient = c.at("irreducible_coefficient").get<double>();
		out.irreducible_power = c.at("irreducible_power").get<double>();
		out.capillary_least = c.at("capillary_least").get<double>();
		out.capillary_most = c.at("capillary_most").get<double>();
		return out;
	}();
	return read;
}

double breakthrough_pa(double alpha, double porosity, double sigma, double cos_theta, double grain_m) {
	return alpha * (1.0 - porosity) * sigma * cos_theta / (porosity * grain_m);
}

double capillary_number(double porosity, double grain_m, double depth_m, double pa, double sigma, double cos_theta) {
	return porosity * porosity * porosity * grain_m * grain_m * pa / ((1.0 - porosity) * (1.0 - porosity) * depth_m * sigma * cos_theta);
}

double cake_saturation(double grain_m, double depth_m, double porosity, double pa, double sigma, double alpha, double cos_theta) {
	if (!(grain_m > 0.0 && depth_m > 0.0 && porosity > 0.0 && porosity < 1.0 && sigma > 0.0 && cos_theta > 0.0 && pa > 0.0)) {
		return 1.0;
	}
	const double breakthrough = breakthrough_pa(alpha, porosity, sigma, cos_theta, grain_m);
	if (!(pa > breakthrough)) {
		return 1.0;
	}
	// (its fit's capillary numbers are 1e-5 to 0.14: past them, as the correlation goes, data/simplifications.json
	// cake_capillary_range)
	const CakeDewatering &w = cake_dewatering();
	const double capillary = capillary_number(porosity, grain_m, depth_m, pa, sigma, cos_theta);
	const double irreducible = std::min(w.irreducible * (1.0 + w.irreducible_coefficient * chem::portable::pow(capillary, w.irreducible_power)), 1.0);
	return irreducible + (1.0 - irreducible) * chem::portable::pow(breakthrough / pa, w.pore_index);
}

double rest_gap() {
	return table().at("rest_gap_mm").get<double>() / 10.0;
}

GlassTubing tubing_of(double bore) {
	const GlassTubing &stock = glass_tubing();
	if (bore == stock.bore) {
		return stock;
	}
	const auto &sizes = table().at("glass_tubing").at("sizes");
	const double wall = std::max(sizes.at("wall_least_mm").get<double>() / 10.0, sizes.at("wall_bores").get<double>() * bore);
	// (Stage 100: capillary tubing, whose wall is thicker than its bore, bends no tighter than its own outer diameter)
	return GlassTubing{ bore, wall, std::max(sizes.at("bend_bores").get<double>() * bore, bore + 2.0 * wall), stock.bridge };
}

std::vector<double> tubing_bores_offered() {
	std::vector<double> out;
	for (const auto &mm : table().at("glass_tubing").at("sizes").at("offered_mm")) {
		out.push_back(mm.get<double>() / 10.0);
	}
	return out;
}

double tubing_bore_least() {
	return table().at("glass_tubing").at("sizes").at("bore_least_mm").get<double>() / 10.0;
}

double tubing_bore_most() {
	return table().at("glass_tubing").at("sizes").at("bore_most_mm").get<double>() / 10.0;
}

double tubing_bore_wide() {
	return table().at("glass_tubing").at("sizes").at("wide_mm").get<double>() / 10.0;
}

const GlassTubing &glass_tubing() {
	static const GlassTubing made = [] {
		const auto &row = table().at("glass_tubing");
		return GlassTubing{ row.at("bore_mm").get<double>() / 10.0, row.at("wall_mm").get<double>() / 10.0, row.at("bend_mm").get<double>() / 10.0, row.at("bridge_mm").get<double>() / 10.0 };
	}();
	return made;
}

const Pinhole *pinhole(std::string_view name) {
	static const std::vector<Pinhole> rows = [] {
		std::vector<Pinhole> out;
		if (table().contains("pinholes")) {
			for (const auto &row : table().at("pinholes").at("rows")) {
				out.push_back(Pinhole{ row.at("name").get<std::string>(), row.at("bore_mm").get<double>() / 10.0, row.at("plate_mm").get<double>() / 10.0 });
			}
		}
		return out;
	}();
	for (const Pinhole &p : rows) {
		if (p.name == name) {
			return &p;
		}
	}
	return nullptr;
}

std::vector<std::string> pinhole_names() {
	std::vector<std::string> out;
	if (table().contains("pinholes")) {
		for (const auto &row : table().at("pinholes").at("rows")) {
			out.push_back(row.at("name").get<std::string>());
		}
	}
	return out;
}

double burst_default() {
	return table().at("burst_kpa").get<double>() * 1000.0;
}

// (Stage 680) a kept vessel's radius at a height, a pure function of its shape (each a search along its outline): the
// lab asks it at the same heights every step (its walls' cuts, its rings' middles, a flame's reach), so each thread keeps
// the last answer of each slot. The same numbers, worked out once
double radius_kept(const Vessel &v, const Chain &chain, bool out, double y) {
	if (!kept(&v)) {
		return radius_on(chain, y);
	}
	struct Slot {
		uintptr_t of = 0; // (the vessel's address, its low bit its side; nought: empty)
		double y = 0.0, r = 0.0;
	};
	thread_local std::vector<Slot> slots(4096);
	const uintptr_t of = reinterpret_cast<uintptr_t>(&v) | (out ? 1u : 0u);
	const uint64_t mixed = (std::bit_cast<uint64_t>(y) ^ (static_cast<uint64_t>(of) * 0x9e3779b97f4a7c15ull)) * 0xff51afd7ed558ccdull;
	Slot &slot = slots[static_cast<size_t>(mixed >> 52)];
	if (slot.of != of || slot.y != y) {
		slot = Slot{ of, y, radius_on(chain, y) };
	}
	return slot.r;
}

double Vessel::radius_outside(double y) const {
	return radius_kept(*this, outside, true, y);
}

double Vessel::radius_inside(double y) const {
	return y < floor ? 0.0 : radius_kept(*this, inside, false, y);
}

// (Stage 312) The answer kept, on each thread, for the last few outlines asked (by the outline itself, piece for piece:
// a vessel made in a loop may stand where the last one stood): the screen asks it of every vessel a frame, several
// times each, and each answer is some sixty-five places along each piece of its outline (composing ksp's scene spent
// 6 % of its time on it).
double Vessel::widest() const {
	struct Asked {
		Chain outside;
		double answer = 0.0;
	};
	thread_local std::array<Asked, 32> kept;
	thread_local size_t next = 0;
	for (const Asked &a : kept) {
		if (!a.outside.empty() && a.outside == outside) {
			return a.answer;
		}
	}
	kept[next] = Asked{ outside, widest_made() };
	const double answer = kept[next].answer;
	next = (next + 1) % kept.size();
	return answer;
}

double Vessel::widest_made() const {
	double r = 0.0;
	for (const Piece &p : outside) {
		for (int i = 0; i <= 64; ++i) {
			r = std::max(r, p.at(i / 64.0).r);
		}
		if (p.arc) {
			// the circle's own extreme, if the arc reaches it
			const double lo = std::min(p.t0, p.t1), hi = std::max(p.t0, p.t1);
			for (int k = -2; k <= 2; ++k) {
				if (k * 2.0 * pi >= lo && k * 2.0 * pi <= hi) {
					r = std::max(r, p.centre.r + p.radius);
				}
			}
		}
	}
	return r;
}

#ifndef CHEM_GLASSGEN
// every shape of the table as glass::make makes it, made at build time (Stage 68: chem_glassgen)
#include "lab/glassware_built.inc"
#endif

namespace {

// what find has made and keeps, and its lock
std::mutex &kept_lock() {
	static std::mutex lock;
	return lock;
}
std::vector<std::unique_ptr<Vessel>> &kept_made() {
	static std::vector<std::unique_ptr<Vessel>> made;
	return made;
}

} // namespace

// (Stage 1623) each vessel made or copied numbered anew
namespace {
std::atomic<uint64_t> serials{ 0 };
}
Vessel::Serial::Serial() : id(serials.fetch_add(1, std::memory_order_relaxed) + 1) {}
Vessel::Serial::Serial(const Serial &) : Serial() {}
Vessel::Serial &Vessel::Serial::operator=(const Serial &) {
	id = serials.fetch_add(1, std::memory_order_relaxed) + 1;
	return *this;
}

uint64_t shape_key(const Vessel &v) {
	uint64_t h = 1469598103934665603ull;
	const auto add = [&h](uint64_t w) {
		h = (h ^ w) * 1099511628211ull;
		h ^= h >> 32; // (a word at a time: its high bits brought down to where the next one's are)
	};
	for (const char c : v.kind) {
		add(static_cast<unsigned char>(c));
	}
	for (const double x : { v.height, v.diameter, v.wall, v.floor }) {
		add(std::bit_cast<uint64_t>(x));
	}
	for (const Chain *chain : { &v.outside, &v.inside }) {
		add(chain->size());
		for (const Piece &p : *chain) { // (by its fields: the bytes between them are nobody's)
			add(p.arc ? 1u : 0u);
			for (const double x : { p.a.r, p.a.y, p.b.r, p.b.y, p.centre.r, p.centre.y, p.radius, p.t0, p.t1 }) {
				add(std::bit_cast<uint64_t>(x));
			}
		}
	}
	return h;
}

uint64_t shape_key_kept(const Vessel &v) {
	struct Answer {
		Known vessel;
		uint64_t key = 0;
	};
	thread_local std::array<Answer, 128> answers{};
	Answer &a = answers[(reinterpret_cast<uintptr_t>(&v) >> 4) % answers.size()]; // (where it is looked for alone: never in the key)
	if (!(a.vessel == &v)) {
		a = { Known(&v), shape_key(v) };
	}
	return a.key;
}

bool kept(const Vessel *v) {
	// (Stage 680) once kept, kept as long as the program: each thread remembers those it has asked, no lock and no search
	thread_local std::array<const Vessel *, 64> known{};
	const Vessel *&slot = known[(reinterpret_cast<uintptr_t>(v) >> 4) % known.size()];
	if (v != nullptr && slot == v) {
		return true;
	}
	const std::lock_guard<std::mutex> hold(kept_lock());
	const std::vector<std::unique_ptr<Vessel>> &made = kept_made();
	const bool found = std::any_of(made.begin(), made.end(), [&](const std::unique_ptr<Vessel> &m) { return m.get() == v; });
	if (found) {
		slot = v;
	}
	return found;
}

const Vessel *find(std::string_view kind, double nominal_ml) {
	std::vector<std::unique_ptr<Vessel>> &made = kept_made();
	const std::lock_guard<std::mutex> hold(kept_lock());
#ifndef CHEM_GLASSGEN
	static const bool built = [] {
		std::vector<Vessel> shapes;
		built_shapes(shapes);
		for (Vessel &v : shapes) {
			kept_made().push_back(std::make_unique<Vessel>(std::move(v)));
		}
		return true;
	}();
	(void)built;
#endif
	for (const auto &v : made) {
		if (v->kind == kind && v->nominal_ml == nominal_ml) {
			return v.get();
		}
	}
	std::string why;
	std::optional<Vessel> v = make(kind, nominal_ml, why);
	if (!v) {
		return nullptr;
	}
	made.push_back(std::make_unique<Vessel>(std::move(*v)));
	return made.back().get();
}

const Vessel *drawing(std::string_view kind, double nominal_ml) {
	const Vessel *v = find(kind, nominal_ml);
	return v != nullptr && v->outlet && v->mark ? v : nullptr;
}

namespace {

// its kind's row and its size's in data/glassware.json; null where there is none
std::pair<const nlohmann::json *, const nlohmann::json *> rows_of(std::string_view kind, double nominal_ml) {
	for (const nlohmann::json &k : table().at("kinds")) {
		if (k.at("name").get<std::string>() == kind) {
			for (const nlohmann::json &size : k.at("sizes")) {
				if (size.at("ml").get<double>() == nominal_ml) {
					return { &k, &size };
				}
			}
			return { &k, nullptr };
		}
	}
	return { nullptr, nullptr };
}

// (Stage 59; Stage 1858: a paper on its own as in its funnel) what a folded paper of `paper`'s sheet gives the cone it lines:
// its Herzberg time, how high it stands in it, and what it and a residue on it keep wet
void set_paper(Vessel &v, const nlohmann::json &paper) {
	v.paper_herzberg_s = paper.at("herzberg_s").get<double>();
	v.paper_height = paper.at("diameter_mm").get<double>() / 20.0 * chem::portable::cos(v.cone_half_angle); // a quarter-folded circle: its radius the cone's slant
	// (Stage 773, GAME_SPEC §11 A wet solid holds its liquid) drained, its paper's pores hold their water: its sheet's
	// volume less its fibres' (its basis weight over cellulose's density), and a residue on it its own pores' at a
	// heap's packing
	const double radius = paper.at("diameter_mm").get<double>() / 20.0, thick = paper.at("thickness_um").get<double>() * 1e-4; // cm
	const double fibres = paper.at("basis_g_m2").get<double>() * 1e-4 / paper.at("cellulose_g_cm3").get<double>(); // cm of fibre
	v.holds_ml = 3.14159265358979323846 * radius * radius * std::max(thick - fibres, 0.0);
	v.cake_porosity = 1.0 - contents::PACKING;
}

std::optional<Vessel> shaped(std::string_view kind, double nominal_ml, std::string &why);

} // namespace

std::optional<Vessel> make(std::string_view kind, double nominal_ml, std::string &why) {
	std::optional<Vessel> v = shaped(kind, nominal_ml, why);
	if (!v) {
		return v;
	}
	// (Stage 345, GAME_SPEC §12.3, A vessel's print) what is printed on it, once its shape is made
	const auto [k, row] = rows_of(kind, nominal_ml);
	if (k != nullptr && row != nullptr && k->contains("print")) {
		const nlohmann::json &p = k->at("print");
		v->print.ink = p.at("ink").get<std::string>();
		v->print.ring = p.value("ring", false);
		v->print.minor = p.value("minor_mm", 0.0) / 10.0;
		v->print.major = p.value("major_mm", 0.0) / 10.0;
		v->print.label = p.value("label_mm", 0.0) / 10.0;
		v->print.line = p.at("line_mm").get<double>() / 10.0;
		v->print.digit = p.value("digit_mm", 0.0) / 10.0;
		v->make_marks(row->value("label_ml", v->marks_ml), row->value("major_ml", 0.0));
	}
	return v;
}

namespace {

std::optional<Vessel> shaped(std::string_view kind, double nominal_ml, std::string &why) {
	const nlohmann::json *k = nullptr;
	for (const nlohmann::json &each : table().at("kinds")) {
		if (each.at("name").get<std::string>() == kind) {
			k = &each;
		}
	}
	if (!k) {
		why = "no glassware of kind '" + std::string(kind) + "'";
		return std::nullopt;
	}
	const nlohmann::json *row = nullptr;
	for (const nlohmann::json &size : k->at("sizes")) {
		if (size.at("ml").get<double>() == nominal_ml) {
			row = &size;
		}
	}
	if (!row) {
		why = "no " + std::string(kind) + " of " + std::to_string(nominal_ml) + " mL in its standard's table";
		return std::nullopt;
	}
	const auto mm = [&](const char *key) { return row->at(key).get<double>() / 10.0; };
	Vessel v;
	v.kind = kind;
	v.nominal_ml = nominal_ml;
	v.diameter = mm("diameter_mm");
	v.height = mm("height_mm");
	// (Stage 52) a burette's and a cylinder's wall follow from their scales: the bore that holds the nominal volume
	// over the scale's length, in the standard's outside diameter
	if (kind == "burette" || kind == "gas_syringe") {
		v.wall = 0.5 * v.diameter - std::sqrt(nominal_ml / (pi * mm("scale_mm")));
	} else if (kind == "measuring_cylinder") {
		const double line = v.height - mm("top_mm"), floor_top = k->at("foot_height_mm").get<double>() / 10.0;
		v.wall = 0.5 * v.diameter - std::sqrt(nominal_ml / (pi * (line - floor_top)));
	} else if (row->contains("mark_mm")) { // (Stage 508) a micropipette: a straight bore that holds its volume to its ring
		v.wall = 0.5 * v.diameter - std::sqrt(nominal_ml / (pi * mm("mark_mm")));
	} else {
		v.wall = mm("wall_mm");
	}
	v.tolerance_ml = row->value("tolerance_ml", 0.0);
	v.graduation_ml = row->value("graduation_ml", 0.0);
	v.delivery_s = row->value("delivery_s", 0.0);
	v.empty_ml = row->value("empty_ml", v.tolerance_ml);
	v.classed = row->value("classed", true);
	v.outlet = k->value("outlet", false);
	v.mark = k->value("mark", false);
	v.floor = v.wall * k->at("floor_per_wall").get<double>();
	v.pour_ml_s = k->at("pour_ml_s").get<double>();
	v.cap_bore = k->at("cap_bore_mm").get<double>() / 10.0;
	v.burst = k->at("burst_kpa").get<double>() * 1000.0;
	v.screw_cap = k->value("screw_cap", false);
	v.marks_ml = row->value("marks_ml", 0.0); // (Stage 50)
	v.marks_error = k->value("marks_error", 0.0);
	const double R = 0.5 * v.diameter, H = v.height, t = v.wall, f = v.floor;
	std::vector<Corner> c;
	std::vector<Piece> top; // what follows the polyline outside: a neck's bead
	if (kind == "beaker") {
		// ISO 3819 §7.2: a brim wider than the body, flared in one arc tangent to the side, ending at the brim
		const double widening = 0.5 * k->at("brim").get<double>() * v.diameter;
		const double rise = k->at("flare_rise").get<double>() * widening;
		const double under = (rise * rise - widening * widening) / (2.0 * rise); // the polyline's corner under the brim
		const double run = std::sqrt(widening * widening + under * under);
		const double turn = chem::portable::atan2(widening, under);
		c = { { { 0.0, 0.0 }, 0.0, f }, { { R, 0.0 }, row->at("corner").get<double>() * v.diameter, t }, { { R, H - under }, run / chem::portable::tan(0.5 * turn), t },
			{ { R + widening, H }, 0.0, t } };
	} else if (kind == "conical_flask") {
		// ISO 1773: widest at the base's corner, a cone to the neck, the neck with a bead on its top
		const double rn = mm("neck_mm") / 2.0, corner = k->at("corner").get<double>() * v.diameter;
		const double shoulder = H - k->at("neck_length").get<double>() * 2.0 * rn;
		const double vx = base_corner(R, corner, { rn, shoulder });
		c = { { { 0.0, 0.0 }, 0.0, f }, { { vx, 0.0 }, corner, t }, { { rn, shoulder }, k->at("shoulder").get<double>() * 2.0 * rn, t },
			{ { rn, H - 2.0 * t }, 0.0, t } };
		Piece bead;
		bead.arc = true;
		bead.centre = { rn, H - t };
		bead.radius = t;
		bead.t0 = -0.5 * pi;
		bead.t1 = 0.5 * pi;
		bead.a = bead.at(0.0);
		bead.b = bead.at(1.0);
		top.push_back(bead);
	} else if (kind == "round_flask") {
		// (Stage 215) ISO 1773, a round-bottomed boiling flask (DURAN's narrow neck with a beaded rim): its body a sphere
		// the outside diameter across, standing on its lowest point; the sphere up to where it meets the neck, the neck
		// straight to the top with a bead on it. Inside, the sphere a wall's thickness smaller about the same centre, its
		// floor its lowest point
		const double rn = mm("neck_mm") / 2.0, rn_in = rn - t, ri = R - t;
		const auto sphere = [&](double radius, double r_to) {
			// about (0, R), from its lowest point up to where it is r_to from the axis
			Piece p;
			p.arc = true;
			p.centre = { 0.0, R };
			p.radius = radius;
			p.t0 = -0.5 * pi;
			p.t1 = chem::portable::acos(std::clamp(r_to / radius, -1.0, 1.0));
			p.a = { 0.0, R - radius }; // (on the axis exactly: cos(-pi/2) is not quite 0)
			p.b = p.at(1.0);
			return p;
		};
		const auto line = [](Point a, Point b) {
			Piece p;
			p.a = a;
			p.b = b;
			return p;
		};
		const Piece body_out = sphere(R, rn), body_in = sphere(ri, rn_in);
		Piece bead;
		bead.arc = true;
		bead.centre = { rn, H - t };
		bead.radius = t;
		bead.t0 = -0.5 * pi;
		bead.t1 = 0.5 * pi;
		bead.a = bead.at(0.0);
		bead.b = bead.at(1.0);
		v.outside = { body_out, line(body_out.b, bead.a), bead };
		v.inside = { body_in, line(body_in.b, { rn_in, H }) };
		v.floor = body_in.a.y;
		v.make_paths();
		return v;
	} else if (kind == "bottle" || kind == "bell_jar") {
		// ISO 4796-1 §5.2: a radius at the base and at the shoulder, a cone to the neck, a strengthening lip; (Stage 101) a
		// bell jar's the same lines: its wall to a dome, its tubulated neck (its foot its ground plate)
		const double rn = mm("neck_mm") / 2.0, rin = mm("neck_inside_mm") / 2.0, neck = rn - rin;
		const double shoulder = mm("shoulder_mm"), base_of_neck = H - mm("neck_height_mm");
		c = { { { 0.0, 0.0 }, 0.0, f }, { { R, 0.0 }, k->at("corner").get<double>() * v.diameter, t },
			{ { R, shoulder }, k->at("shoulder").get<double>() * v.diameter, t }, { { rn, base_of_neck }, k->at("neck_radius_mm").get<double>() / 10.0, neck },
			{ { rn, H - 2.0 * t }, 0.0, neck } };
		Piece bead;
		bead.arc = true;
		bead.centre = { rn, H - t };
		bead.radius = t;
		bead.t0 = -0.5 * pi;
		bead.t1 = 0.5 * pi;
		bead.a = bead.at(0.0);
		bead.b = bead.at(1.0);
		top.push_back(bead);
	} else if (kind == "burette") {
		// ISO 385 (Stage 52): a jet under a stopcock, a cone to the tube, the tube of a uniform bore to the top; its zero
		// line under the top, its scale down to its lowest line, uniform 50 mm below that to the stopcock
		const double jet = mm("jet_mm"), cock = mm("stopcock_mm"), rj = mm("jet_diameter_mm") / 2.0;
		v.floor = 0.05;
		c = { { { 0.0, 0.0 }, 0.0, v.floor }, { { rj, 0.0 }, 0.0, std::min(t, 0.8 * rj) }, { { rj, jet }, 0.2, std::min(t, 0.8 * rj) }, { { R, jet + 0.6 * cock }, 0.3, t },
			{ { R, H }, 0.0, t } };
		v.zero = H - mm("zero_mm");
	} else if ((kind == "pipette" || kind == "dropper") && row->contains("mark_mm")) {
		// (Stage 508) ISO 7550: a micropipette, a straight glass capillary
		v.floor = 0.02;
		c = { { { 0.0, 0.0 }, 0.0, v.floor }, { { R, 0.0 }, 0.0, t }, { { R, H }, 0.0, t } };
	} else if (kind == "pipette") {
		// ISO 648 (Stage 52): a jet, the delivery tube, a bulb, the suction tube to the top; the bulb as long as puts
		// the mark `mark_over_bulb_mm` up the suction tube (made below, once the shape is known)
		const double rj = mm("jet_diameter_mm") / 2.0, rd = mm("delivery_diameter_mm") / 2.0, rs = mm("suction_diameter_mm") / 2.0;
		const double tube = mm("delivery_mm");
		v.floor = 0.05;
		const auto shape = [&](double bulb) {
			return std::vector<Corner>{ { { 0.0, 0.0 }, 0.0, v.floor }, { { rj, 0.0 }, 0.0, std::min(t, 0.8 * rj) }, { { rd, 2.0 }, 0.3, t }, { { rd, tube }, 0.8, t },
				{ { R, tube + 2.0 }, 0.8, t }, { { R, tube + 2.0 + bulb }, 0.8, t }, { { rs, tube + 4.0 + bulb }, 0.5, t }, { { rs, H }, 0.0, t } };
		};
		// the bulb's length by bisection: the nominal volume stands `mark_over_bulb_mm` up the suction tube
		double lo = 0.5, hi = H - tube - 6.0;
		for (int i = 0; i < 60; ++i) {
			const double mid = 0.5 * (lo + hi);
			Vessel trial = v;
			std::vector<Corner> in = inward(shape(mid));
			reach(in, H);
			trial.inside = below(rounded(in), H);
			(trial.volume_below(tube + 4.0 + mid + mm("mark_over_bulb_mm")) < nominal_ml ? lo : hi) = mid;
		}
		c = shape(0.5 * (lo + hi));
	} else if (kind == "volumetric_flask") {
		// ISO 1042 (Stage 52): a flat base cut from a round bulb, the bulb up to the neck, a long neck. The bulb's radius
		// (the standard's diameter is approximate) is the one that puts the nominal volume a third up the neck, in its
		// lower two thirds as §8.6 asks
		const double rb = mm("base_mm") / 2.0, rn_in = mm("neck_inside_mm") / 2.0, rn = rn_in + t;
		const auto build = [&](double radius, Vessel &into) {
			const double yc = std::sqrt(std::max(radius * radius - rb * rb, 1e-9)), ri = radius - t;
			const auto arc = [&](double rr, double y_from_r, double r_to) {
				// the circle about (0, yc) from the point at radius y_from_r under its centre up to radius r_to over it
				Piece p;
				p.arc = true;
				p.centre = { 0.0, yc };
				p.radius = rr;
				p.t0 = -chem::portable::acos(std::clamp(y_from_r / rr, -1.0, 1.0));
				p.t1 = chem::portable::acos(std::clamp(r_to / rr, -1.0, 1.0));
				p.a = p.at(0.0);
				p.b = p.at(1.0);
				return p;
			};
			const auto line = [](Point a, Point b) {
				Piece p;
				p.a = a;
				p.b = b;
				return p;
			};
			const Piece base_out = line({ 0.0, 0.0 }, { rb, 0.0 });
			const Piece bulb_out = arc(radius, rb, rn);
			const Piece neck_out = line(bulb_out.b, { rn, H });
			into.outside = { base_out, bulb_out, neck_out };
			const double rbi = std::sqrt(std::max(ri * ri - (yc - f) * (yc - f), 1e-9));
			const Piece base_in = line({ 0.0, f }, { rbi, f });
			const Piece bulb_in = arc(ri, rbi, rn_in);
			const Piece neck_in = line(bulb_in.b, { rn_in, H });
			into.inside = { base_in, bulb_in, neck_in };
			return bulb_in.b.y; // the shoulder, where the neck starts inside
		};
		double lo = 0.6 * R, hi = 1.6 * R;
		for (int i = 0; i < 60; ++i) {
			const double mid = 0.5 * (lo + hi);
			Vessel trial = v;
			const double shoulder = build(mid, trial);
			(trial.volume_below(shoulder + (H - shoulder) / 3.0) < nominal_ml ? lo : hi) = mid;
		}
		build(0.5 * (lo + hi), v);
		v.diameter = (lo + hi);
		v.make_paths();
		return v;
	} else if (kind == "separating_funnel") {
		// (Stage 569) ISO 4800's pear: a stem under a stopcock, a cone from it tangent to the sphere its body is the top of, a
		// short neck. Inside, its liquid stands over the stopcock (its floor); the stem under it is the stream's way down. The
		// sphere's centre stands where the nominal volume comes up to the neck's foot
		const double rs = mm("stem_diameter_mm") / 2.0, rn_in = mm("neck_inside_mm") / 2.0, rn = rn_in + t, throat = mm("throat_mm") / 2.0;
		v.stem = mm("stem_mm");
		v.floor = v.stem + mm("stopcock_mm");
		v.tip_bore = mm("bore_mm");
		v.tap = v.floor;
		const auto line = [](Point a, Point b) {
			Piece p;
			p.a = a;
			p.b = b;
			return p;
		};
		// from (r, y) along the tangent to the circle of radius `rr` about (0, yc), round it up to the neck's radius `to`
		const auto pear = [&](double r, double y, double yc, double rr, double to, Chain &into) {
			const double down = yc - y, far = std::sqrt(r * r + down * down), reach_to = std::sqrt(std::max(far * far - rr * rr, 0.0));
			// the angle of the tangent's touching point about the centre: the point's own, turned by acos(rr / far)
			const double own = chem::portable::atan2(-down, r), touch = own + chem::portable::acos(std::min(rr / far, 1.0));
			Piece p;
			p.arc = true;
			p.centre = { 0.0, yc };
			p.radius = rr;
			p.t0 = touch;
			p.t1 = chem::portable::acos(std::clamp(to / rr, -1.0, 1.0));
			p.a = p.at(0.0);
			p.b = p.at(1.0);
			if (reach_to > 0.0) {
				into.push_back(line({ r, y }, p.a));
			}
			into.push_back(p);
		};
		const auto build = [&](double yc, Vessel &into) {
			into.outside = { line({ 0.0, 0.0 }, { rs, 0.0 }), line({ rs, 0.0 }, { rs, v.floor }) };
			pear(rs, v.floor, yc, R, rn, into.outside);
			into.outside.push_back(line(into.outside.back().b, { rn, H }));
			into.inside = { line({ 0.0, v.floor }, { throat, v.floor }) };
			pear(throat, v.floor, yc, R - t, rn_in, into.inside);
			const double foot = into.inside.back().b.y;
			into.inside.push_back(line(into.inside.back().b, { rn_in, H }));
			return foot;
		};
		double lo = v.floor + R, hi = H - R;
		for (int i = 0; i < 60; ++i) {
			const double mid = 0.5 * (lo + hi);
			Vessel trial = v;
			const double foot = build(mid, trial);
			(trial.volume_below(foot) < nominal_ml ? lo : hi) = mid;
		}
		build(0.5 * (lo + hi), v);
		v.make_paths();
		return v;
	} else if (kind == "measuring_cylinder") {
		// ISO 4788 (Stage 52): a foot, the tube on it; inside, the tube from the foot's top (worked out below)
		const double foot = mm("foot_mm") / 2.0, fh = k->at("foot_height_mm").get<double>() / 10.0;
		c = { { { 0.0, 0.0 }, 0.0, fh }, { { foot, 0.0 }, 0.05, 0.5 * fh }, { { foot, 0.5 * fh }, 0.05, 0.5 * fh }, { { R, fh }, 0.05, t }, { { R, H }, 0.0, t } };
		v.floor = fh;
	} else if (kind == "foam_cup") {
		// a cup (Stage 52): a cone from its base to its rim, a rolled lip
		c = { { { 0.0, 0.0 }, 0.0, f }, { { mm("base_mm") / 2.0, 0.0 }, 0.3, t }, { { R, H - t }, 0.0, t } };
		Piece bead;
		bead.arc = true;
		bead.centre = { R, H - t };
		bead.radius = t;
		bead.t0 = -0.5 * pi;
		bead.t1 = 0.5 * pi;
		bead.a = bead.at(0.0);
		bead.b = bead.at(1.0);
		top.push_back(bead);
	} else if (kind == "filter_paper") {
		// (Stage 1858, GAME_SPEC §13 The filter paper) a circle folded in quarters, opened to a cone on its tip: its slant the
		// circle's radius, its half-angle the funnel's it is folded for; its wall its sheet (one layer: the fold's three on a
		// side are taken as one), its tip the fold's. Its flow and what it keeps wet are the funnel's with this paper in it
		v.cone_half_angle = k->at("cone_degrees").get<double>() / 2.0 * pi / 180.0;
		v.floor = f;
		c = { { { 0.0, 0.0 }, 0.0, f }, { { 0.5 * f, 0.0 }, 0.0, t }, { { R, H }, 0.0, t } };
		set_paper(v, rows_of(k->at("paper_of").get<std::string>(), 0.0).first->at("paper"));
	} else if (kind == "filter_funnel" || kind == "funnel") {
		// (Stage 59) a stem, open at its foot, then a 60 degree cone to its rim; a folded paper in the cone (Stage 1858: or, a
		// plain "funnel", none: its liquid and its grains run out of its stem)
		const double rs = mm("stem_diameter_mm") / 2.0, stem = mm("stem_mm");
		v.floor = 0.05;
		v.stem = stem;
		v.cone_half_angle = k->at("cone_degrees").get<double>() / 2.0 * pi / 180.0;
		c = { { { 0.0, 0.0 }, 0.0, v.floor }, { { rs, 0.0 }, 0.0, std::min(t, 0.8 * rs) }, { { rs, stem }, 0.2, std::min(t, 0.8 * rs) }, { { R, H }, 0.0, t } };
		if (k->contains("paper")) {
			set_paper(v, k->at("paper"));
		}
		v.tip_bore = 2.0 * (rs - std::min(t, 0.8 * rs));
	} else if (kind == "filter_crucible") {
		// (Stage 85) a sintered glass filter crucible: a flat floor of frit, a straight wall to a plain rim; on a suction
		// flask, what it holds drawn through its frit
		c = { { { 0.0, 0.0 }, 0.0, f }, { { R, 0.0 }, row->at("corner").get<double>() * v.diameter, t }, { { R, H }, 0.0, t } };
		const nlohmann::json &frit = k->at("frit");
		v.frit_area = pi * (R - t) * (R - t);
		v.frit_ml_min_cm2_bar = frit.at("ml_min_cm2_bar").get<double>();
		v.suction_bar = frit.at("suction_bar").get<double>();
		v.holds_ml = frit.at("holds_ml").get<double>();
		v.cake_porosity = k->at("cake_porosity").get<double>();
		v.frit_air_l_min_cm2_bar = k->at("frit_air").at("l_min_cm2_bar").get<double>(); // (Stage 773)
		v.pump_l_min = k->at("pump").at("l_min").get<double>();
		v.paper_herzberg_s = 1.0; // (a filter: what it keeps of its residue it keeps; its flow its frit's, below)
		v.tip_bore = 0.4;
	} else if (kind == "gas_syringe") {
		// (Stage 79) a nozzle at its foot, a short cone to the barrel, the barrel of a uniform bore to its open top; its
		// plunger's face from the cone's top (fully in) to its last mark, the nominal volume over it
		const double rn = mm("nozzle_diameter_mm") / 2.0, nozzle = mm("nozzle_mm"), cone = mm("cone_mm");
		v.floor = 0.05;
		c = { { { 0.0, 0.0 }, 0.0, v.floor }, { { rn, 0.0 }, 0.0, std::min(t, 0.6 * rn) }, { { rn, nozzle }, 0.05, std::min(t, 0.6 * rn) }, { { R, nozzle + cone }, 0.05, t },
			{ { R, H }, 0.0, t } };
		v.syringe = true;
		v.nozzle_bore = mm("nozzle_bore_mm");
		v.nozzle_length = nozzle;
		const nlohmann::json &plunger = k->at("plunger");
		v.plunger_friction = plunger.at("friction_n").get<double>();
		v.plunger_drag = plunger.at("drag_n_s_m").get<double>();
		v.plunger_length = plunger.at("length_mm").get<double>() / 10.0;
		v.handle = plunger.at("handle_mm").get<double>() / 10.0;
		v.clamp = plunger.at("clamp_n").get<double>();
	} else if (kind == "thermometer") {
		// (Stage 100) its bulb: a round floor and a straight wall to where the stem is sealed on (the lab gives it no
		// mouth); its stem and what it is made to
		c = { { { 0.0, 0.0 }, 0.0, f }, { { R, 0.0 }, row->at("corner").get<double>() * v.diameter, t }, { { R, H }, 0.0, t } };
		const nlohmann::json &stem = k->at("thermometer");
		v.thermometer = true;
		v.stem_tall = stem.at("stem_mm").get<double>() / 10.0;
		v.stem_across = stem.at("stem_diameter_mm").get<double>() / 10.0;
		v.stem_bore = stem.at("bore_mm").get<double>() / 10.0;
		v.ice_mark = stem.at("ice_mm").get<double>() / 10.0;
		v.glass_grows = stem.at("expansion_per_k").get<double>();
		v.glass_conducts = stem.at("conductivity_w_m_k").get<double>();
		if (!(v.stem_tall > 0.0 && v.stem_bore > 0.0 && v.stem_across > v.stem_bore && v.ice_mark > 0.0 && v.ice_mark < v.stem_tall && v.glass_grows >= 0.0 && v.glass_conducts > 0.0)) {
			why = "a thermometer's stem has a length, a bore within its glass, and an ice point along it";
			return std::nullopt;
		}
	} else if (kind == "crucible") {
		// (Stage 111) a porcelain crucible, wide form: a cone from its flat base to a plain rim
		c = { { { 0.0, 0.0 }, 0.0, f }, { { mm("base_mm") / 2.0, 0.0 }, row->at("corner").get<double>() * v.diameter, t }, { { R, H }, 0.0, t } };
	} else if (kind == "thistle_funnel") {
		// (Stage 900) a thistle funnel stood stem up: its bell at its foot, open there (its floor a token lip, the membrane tied
		// over its mouth), straight a little way and then a cone to its stem, the stem of a uniform bore to its open top
		const double rs = mm("stem_diameter_mm") / 2.0, bell = mm("bell_mm");
		c = { { { 0.0, 0.0 }, 0.0, f }, { { R, 0.0 }, 0.0, t }, { { R, 0.4 * bell }, 0.3, t }, { { rs, bell }, 0.3, std::min(t, 0.8 * rs) }, { { rs, H }, 0.0, std::min(t, 0.8 * rs) } };
	} else if (kind == "test_tube" || kind == "ultracentrifuge_tube") { // (Stage 508) the latter small and thin
		// (Stage 71) ISO 4142: a round floor, its corner the tube's own radius, a straight tube to a plain rim
		c = { { { 0.0, 0.0 }, 0.0, f }, { { R, 0.0 }, row->at("corner").get<double>() * v.diameter, t }, { { R, H }, 0.0, t } };
	} else if (kind == "sector_cell") {
		// (Stage 546) an analytical cell's sector as a round cell of its cross-section: widest at its foot, farthest from the axis
		c = { { { 0.0, 0.0 }, 0.0, f }, { { R, 0.0 }, 0.0, t }, { { mm("top_diameter_mm") / 2.0, H }, 0.0, t } };
	} else if (kind == "centrifuge_tube") {
		// (Stage 423) a conical centrifuge tube: a round tip `tip_mm` across, a cone up to its bore `cone_mm` over its foot,
		// a straight tube to its threaded rim
		const double tip = mm("tip_mm") / 2.0, cone = mm("cone_mm");
		c = { { { 0.0, 0.0 }, 0.0, f }, { { tip, 0.0 }, tip, t }, { { R, cone }, 0.5 * R, t }, { { R, H }, 0.0, t } };
	} else if (kind == "cuvette") {
		// a round cell (Stage 55): a flat floor, a straight tube to an open top; its inside across is its path
		c = { { { 0.0, 0.0 }, 0.0, f }, { { R, 0.0 }, row->at("corner").get<double>() * v.diameter, t }, { { R, H }, 0.0, t } };
	} else {
		why = "no profile for glassware of kind '" + std::string(kind) + "'";
		return std::nullopt;
	}
	if (k->contains("chamber")) { // (Stage 101) a bell jar: its stopcock, its pump
		const nlohmann::json &ch = k->at("chamber"), &pump = ch.at("pump");
		v.chamber = true;
		v.stopcock_bore = ch.at("stopcock_bore_mm").get<double>() / 10.0;
		v.stopcock_length = ch.at("stopcock_mm").get<double>() / 10.0;
		v.pump_sweep = pump.at("sweep_l_s").get<double>() * 1e-3;
		v.pump_least = pump.at("least_pa").get<double>();
		v.pump_efficiency = pump.at("efficiency").get<double>();
		if (!(v.stopcock_bore > 0.0 && v.stopcock_length > 0.0 && v.pump_sweep > 0.0 && v.pump_least > 0.0 && v.pump_efficiency > 0.0 && v.pump_efficiency <= 1.0)) {
			why = "a chamber's stopcock has a bore and a length, its pump a sweep, a least pressure and an efficiency within 1";
			return std::nullopt;
		}
	}
	v.outside = rounded(c);
	for (const Piece &p : top) {
		v.outside.push_back(p);
	}
	std::vector<Corner> in = inward(c);
	if (kind == "measuring_cylinder") {
		// its inside is the tube's alone, its floor the foot's top: the foot is solid glass
		in = inward(std::vector<Corner>{ { { 0.0, v.floor }, 0.0, 0.0 }, { { R, v.floor }, 0.05, t }, { { R, H }, 0.0, t } });
	} else if (kind == "filter_funnel" || kind == "funnel") {
		// (Stage 59) its inside is its cone's, from the apex up, its paper there its floor (what it keeps rests on it);
		// its stem a fine bore under it that runs full while it drains
		v.floor = v.stem;
		in = inward(std::vector<Corner>{ { { 0.0, v.stem }, 0.0, 0.0 }, { { R, H }, 0.0, t } });
	}
	reach(in, H);
	v.inside = below(rounded(in), H);
	v.make_paths(); // (Stage 50)
	if (v.syringe) {
		// fully in where the bore is whole (the cone's top, its fillet past), its last mark the nominal volume over that
		const double bore = 0.5 * v.diameter - v.wall;
		double y = v.floor;
		while (y < H && v.radius_inside(y) < bore * (1.0 - 1e-9)) {
			y += 1e-4;
		}
		v.plunger_least = y;
		v.plunger_most = v.level(v.volume_below(y) + nominal_ml);
	}
	if (v.outlet && v.delivery_s > 0.0) {
		// the tip's bore (Stage 52): what drains from the zero line (a burette) or the brim's volume's mark (a pipette, its
		// nominal volume) to empty in the delivery time, Torricelli's through a sharp-edged orifice
		const double from = kind == "burette" ? v.zero : v.level(nominal_ml), to = kind == "burette" ? v.level(v.volume_below(v.zero) - nominal_ml) : v.floor;
		constexpr int SLICES = 4000;
		double integral = 0.0; // the integral of A(y) dy / sqrt(2 g y), s * cm^2
		for (int i = 0; i < SLICES; ++i) {
			const double y = to + (from - to) * (i + 0.5) / SLICES, r = v.radius_inside(y);
			integral += pi * r * r * (from - to) / SLICES / std::sqrt(2.0 * (100.0 * chem::STANDARD_GRAVITY) * y);
		}
		const double area = integral / (0.61 * v.delivery_s); // cm^2 (the orifice's Cd, as the lab's)
		v.tip_bore = 2.0 * std::sqrt(area / pi);
	}
	return v;
}

} // namespace

void Vessel::make_marks(double label_ml, double major_ml) {
	marks.clear();
	const double spacing = graduation_ml > 0.0 ? graduation_ml : marks_ml;
	// the height a value printed on it stands at, cm: a burette's reading counted down from its zero line, a syringe's
	// volume from its plunger fully in, any other's volume in it from its floor
	const auto at_height = [&](double value) {
		if (zero > 0.0) {
			return level(volume_below(zero) - value);
		}
		if (syringe) {
			return plunger_y(volume_below(plunger_least) + value);
		}
		return level(value);
	};
	const auto add = [&](double value, int rank, double label) {
		Mark m;
		m.ml = value;
		m.y = at_height(value);
		m.slope = (at_height(value * 1.0001) - at_height(value * 0.9999)) / 0.0002; // (value times dy/dvalue)
		m.rank = rank;
		m.label = label;
		marks.push_back(m);
	};
	if (print.ink.empty()) {
		return;
	}
	if (print.ring) {
		add(nominal_ml, 2, -1.0); // (a pipette's, a volumetric flask's: one mark, at its nominal volume)
		return;
	}
	if (!(spacing > 0.0)) {
		return;
	}
	const auto multiple = [](double value, double of) { return of > 0.0 && std::fabs(value / of - std::round(value / of)) < 1e-6; };
	const int last = static_cast<int>(std::floor(nominal_ml / spacing + 1e-9));
	// a scale read from its zero (a burette's, a syringe's) has its zero line; a vessel's volume has none at its floor
	for (int i = zero > 0.0 || syringe ? 0 : 1; i <= last; ++i) {
		const double value = i * spacing;
		const bool numbered = multiple(value, label_ml);
		add(value, numbered ? 2 : multiple(value, major_ml) ? 1 : 0, numbered ? value : -1.0);
	}
	if (zero > 0.0) {
		std::reverse(marks.begin(), marks.end()); // (from the lowest up: a burette's last reading is lowest)
	}
}

double Vessel::plunger_area() const {
	const double bore = 0.5 * diameter - wall;
	return pi * bore * bore;
}

double Vessel::plunger_y(double cm3) const {
	return plunger_least + (cm3 - volume_below(plunger_least)) / plunger_area();
}

std::vector<Offer> offered() {
	std::vector<Offer> out;
	for (const nlohmann::json &k : table().at("kinds")) {
		Offer o;
		o.kind = k.at("name").get<std::string>();
		o.standard = k.at("standard").get<std::string>();
		for (const nlohmann::json &size : k.at("sizes")) {
			o.ml.push_back(size.at("ml").get<double>());
		}
		out.push_back(o);
	}
	return out;
}

} // namespace lab::glass
