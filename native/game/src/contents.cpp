// What lies in a vessel, at any turn (GAME_SPEC §13, §12.3, Stage 30).
#include "lab/contents.hpp"
#include "chem/math.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <map>
#include <memory>
#include <mutex>
#include <vector>

namespace lab::contents {

namespace {

constexpr double PI = 3.14159265358979323846;

// (Stage 312) How many answers each of this file's questions keeps on a thread: a bench's vessels, each asked of a
// frame (its liquid, its sediment, at its turn) and of a step. Kept fewer, a bench of more vessels than that asked in
// turn missed every one (ksp's composing spent a quarter of its time making again what it had made a frame before).
constexpr size_t KEPT = 32;

// the inside's radius at each height, sampled finely once for a vessel (a level cut reads it hundreds of times)
struct Section {
	double floor = 0.0, height = 0.0, step = 0.0;
	double widest = 0.0; // (Stage 528) the greatest of its radii
	std::vector<double> radius;
	double at(double y) const {
		if (y < floor || y > height) {
			return 0.0;
		}
		const double f = (y - floor) / step;
		const size_t i = std::min(static_cast<size_t>(f), radius.size() - 2);
		const double t = f - static_cast<double>(i);
		return radius[i] * (1.0 - t) + radius[i + 1] * t;
	}
};

const Section &section_of(const glass::Vessel &vessel) {
	static std::mutex lock;
	static std::map<const glass::Vessel *, std::pair<uint64_t, std::unique_ptr<Section>>> made;
	const std::lock_guard<std::mutex> hold(lock);
	auto &[serial, s] = made[&vessel];
	if (!s || serial != vessel.serial.id) { // (Stage 1623: another vessel made where one lay is not it)
		serial = vessel.serial.id;
		s = std::make_unique<Section>();
		constexpr int N = 1024;
		s->floor = vessel.floor;
		s->height = vessel.height;
		s->step = (vessel.height - vessel.floor) / N;
		s->radius.resize(N + 1);
		for (int i = 0; i <= N; ++i) {
			s->radius[static_cast<size_t>(i)] = vessel.radius_inside(std::min(vessel.floor + s->step * i, vessel.height - 1e-9));
			s->widest = std::max(s->widest, s->radius[static_cast<size_t>(i)]);
		}
	}
	return *s;
}

// (Stage 215, GAME_SPEC §11, One shape from a drop to a level) An upright vessel's inside as the path its liquid's edge
// slides along: from the floor's middle along the inside's outline to the brim, then over the brim's top. Each place:
// how far along the glass it is (a corner adds nothing: its slope turns where it stands), its radius and height, and
// the glass's slope through the liquid (0 a floor, pi / 2 an upright wall, more a wall leaning over the liquid). Made
// once for a vessel: a place every 0.02 cm of glass (a long path fewer), and every half degree of a corner's turn.
struct Rim {
	double s = 0.0, x = 0.0, y = 0.0, slope = 0.0;
};

const std::vector<Rim> &rims_of(const glass::Vessel &vessel) {
	static std::mutex lock;
	static std::map<const glass::Vessel *, std::pair<uint64_t, std::unique_ptr<std::vector<Rim>>>> made;
	const std::lock_guard<std::mutex> hold(lock);
	auto &[serial, out] = made[&vessel];
	if (out && serial == vessel.serial.id) { // (Stage 1623: another vessel made where one lay is not it)
		return *out;
	}
	serial = vessel.serial.id;
	out = std::make_unique<std::vector<Rim>>();
	std::vector<Rim> &rims = *out;
	const auto length_of = [](const glass::Piece &p) { return p.arc ? p.radius * std::fabs(p.t1 - p.t0) : chem::portable::hypot(p.b.r - p.a.r, p.b.y - p.a.y); };
	double whole = 0.0;
	for (const glass::Piece &p : vessel.inside) {
		whole += length_of(p);
	}
	const double step = std::max(0.02, whole / 3000.0);
	constexpr double TURN_STEP = PI / 360.0;
	const auto turn_to = [&](double slope) {
		if (rims.empty()) {
			return;
		}
		const Rim at = rims.back();
		const int n = static_cast<int>(std::ceil(std::fabs(slope - at.slope) / TURN_STEP));
		for (int k = 1; k <= n; ++k) {
			Rim turned = at;
			turned.slope = at.slope + (slope - at.slope) * k / n;
			rims.push_back(turned);
		}
	};
	double s = 0.0;
	for (const glass::Piece &p : vessel.inside) {
		const double length = length_of(p);
		if (!(length > 0.0)) {
			continue;
		}
		const auto slope_at = [&](double f) {
			if (!p.arc) {
				return chem::portable::atan2(p.b.y - p.a.y, p.b.r - p.a.r);
			}
			const double t = p.t0 + (p.t1 - p.t0) * f, way = p.t1 > p.t0 ? 1.0 : -1.0;
			return chem::portable::atan2(chem::portable::cos(t) * way, -chem::portable::sin(t) * way);
		};
		turn_to(slope_at(0.0));
		const int n = std::max(2, static_cast<int>(std::ceil(length / step)));
		for (int k = rims.empty() ? 0 : 1; k <= n; ++k) {
			const double f = static_cast<double>(k) / n;
			const glass::Point at = p.at(f);
			rims.push_back(Rim{ s + length * f, std::max(at.r, 0.0), at.y, slope_at(f) });
		}
		s += length;
	}
	// over the brim: its top a floor outward, the edge coming down over it as a puddle's does
	turn_to(0.0);
	return rims;
}

// the part of a disc of radius r on the side x >= xc
double disc_from(double r, double xc) {
	if (xc >= r) {
		return 0.0;
	}
	if (xc <= -r) {
		return PI * r * r;
	}
	return r * r * chem::portable::acos(xc / r) - xc * std::sqrt(r * r - xc * xc);
}

// Gauss-Legendre, 4 points on [-1, 1]
constexpr double GX[4] = { -0.8611363115940526, -0.3399810435848563, 0.3399810435848563, 0.8611363115940526 };
constexpr double GW[4] = { 0.3478548451374538, 0.6521451548625461, 0.6521451548625461, 0.3478548451374538 };

struct Frame {
	double s, c; // sin and cos of the turn
	double up_x() const { return -s; }
	double up_y() const { return c; }
	double level(double x, double y) const { return -s * x + c * y; }
};

Frame frame(double turn) {
	return Frame{ chem::portable::sin(turn), chem::portable::cos(turn) };
}

// the inside's lowest and highest levels: over its outline
void reach(const glass::Vessel &vessel, const Frame &f, double &lowest, double &highest) {
	const Section &sec = section_of(vessel);
	lowest = 1e300;
	highest = -1e300;
	for (size_t i = 0; i < sec.radius.size(); ++i) {
		const double y = sec.floor + sec.step * static_cast<double>(i);
		for (const double x : { -sec.radius[i], sec.radius[i] }) {
			lowest = std::min(lowest, f.level(x, y));
			highest = std::max(highest, f.level(x, y));
		}
	}
}

// (Stage 215, Stage 226, GAME_SPEC §11, One shape at any turn) A liquid's surface at any turn: its edge's two feet
// slide along the glass's outline (rims_of, mirrored for the side across the axis: one loop from the left brim round
// the floor to the right and back across the mouth), one each way from where the liquid starts to where the two meet,
// and its middle is level between them.
// At each place of the path an edge stands by Laplace's integral at the glass's slope there in the room, its angle
// the dry glass's on a floor and the wetted glass's on an upright wall, between by the slope's sine squared; in a
// room narrower than the edge is wide, a sphere's cap. The middle it holds is under the foot by the edge's height.
//
// The middle never falls as a foot goes on: where Laplace's would (a pool come to the corner of a wide floor: water
// in a beaker goes from a pool a millilitre big to a quarter of that, its edge wicking up the corner, a real liquid's
// jump; or a floor turned, falling away under the foot), it is held, and rises by half what the foot climbs
// (`MIDDLE_RISES`: none left what the liquid holds falling over the held stretch for water's edge as it turns up a
// wall, 0.5 none in any vessel and liquid tried); held, the edge is as high as that leaves it, and as wide as
// Laplace's from where it was held to where it is let go, by the length of glass between.
constexpr double MIDDLE_RISES = 0.5;
// (Stage 226) How far over Laplace's a held middle stands before its edge is as wide as the held stretch's (in
// capillary lengths): less held, its width between Laplace's and that by the share
constexpr double HELD_EASES = 0.1;

// (Stage 226) Where the liquid starts: the middle of the glass where it is lowest in the room, each length of it
// weighed by how near the lowest it stands, falling by e for each capillary length over it. Upright it is the floor's
// middle; on a round floor turned, its lowest place; on a level floor turned, it drifts from the middle to the low
// corner as the turn grows (a pool runs down a turned floor, here no faster than the turn: nothing jumps). Only the
// glass about the lowest place counts, within LOWEST_REACH lengths of its height (a flask's neck held lower than its
// body is a place of its own).
constexpr double LOWEST_REACH = 12.0;

// (Stage 226) How far on a foot has gone: the middle it holds, and PINNED for each centimetre of glass it is from
// where the liquid starts. The two feet are where they have gone as far; the middle is halfway between theirs, so
// each edge stands higher or lower than Laplace's by half their difference (as a real edge pinned to its glass may,
// between its angle advancing and its angle receding). It parts the feet where the middle would hold the same over a
// stretch (a floor turned under a pool: its low foot would run, its high one stay): upright the two go as far each
// way, and turned a little they part a little. Design: the most a foot's middle stands from Laplace's is half a
// millimetre for each 3.3 cm the feet are parted along the glass.
constexpr double PINNED = 0.03;
constexpr double CORNER_PINNED = 0.02; // cm of glass for each radian a corner turns

// (Stage 226) The mouth closes the outline into a loop: a vessel upside down holds its liquid in its mouth, and its feet
// go up the glass from there. A foot in the mouth stands where the surface meets it, level to it (no glass, no edge).
// Where the mouth leans over the liquid (a vessel short of lying on its side), its middle rises MOUTH_HOLDS times as
// far as the foot goes, by how far it leans (the cosine): a foot at the brim stays there and the liquid stands over it
// (Stage 172's lip); facing down, the mouth is a floor. A place every MOUTH_STEP cm across it.
constexpr double MOUTH_HOLDS = 1000.0, MOUTH_STEP = 0.02;

// A place of the path for a foot on one side of where the liquid starts: along the path (`s`), where (x, y in the
// vessel's frame), how high in the room, the room its edge has, the middle it holds, the edge, and how far on.
struct Hold {
	double s = 0.0, x = 0.0, y = 0.0, level = 0.0, slope = 0.0, room = 0.0, middle = 0.0, ask = 0.0, upright = 0.0;
	surface::Arc edge;
	bool open = false; // in the mouth
};

// For a vessel at a turn and a liquid: where the liquid starts (along the path, the place, and the glass's direction
// there) and the places each way from it, [0] back along the path (toward its left brim) and [1] on.
struct Footing {
	double s0 = 0.0, x0 = 0.0, y0 = 0.0, dir_x = 1.0, dir_y = 0.0;
	// the left brim and the right along the loop, and the loop's length (round the glass and across the mouth)
	double brim_lo = 0.0, brim_hi = 0.0, loop = 0.0;
	std::array<std::vector<Hold>, 2> side;
};

const Footing &footing_of(const glass::Vessel &vessel, double turn, const surface::Liquid &of) {
	struct Kept {
		glass::Known vessel; // (Stage 1623: and its serial)
		double turn = 0.0, length = 0.0, wall_cos = 0.0, dry_cos = 0.0;
		Footing footing;
	};
	// (the last few: a vessel held turned is asked at one turn a frame, its bands at the same; Stage 312: KEPT)
	thread_local std::array<Kept, KEPT> kept;
	thread_local size_t next = 0;
	for (const Kept &k : kept) {
		if (k.vessel == &vessel && k.turn == turn && k.length == of.length && k.wall_cos == of.wall_cos && k.dry_cos == of.dry_cos) {
			return k.footing;
		}
	}
	Kept &k = kept[next];
	next = (next + 1) % kept.size();
	k.vessel = &vessel;
	k.turn = turn;
	k.length = of.length;
	k.wall_cos = of.wall_cos;
	k.dry_cos = of.dry_cos;
	Footing &out = k.footing;
	const std::vector<Rim> &rims = rims_of(vessel);
	const Section &sec = section_of(vessel);
	const Frame f = frame(turn);
	// the whole outline as one loop: the left half mirrored (from its brim to the middle), then the right to its brim,
	// then across the mouth back to the left brim, its places open (no glass); each place with the loop's direction
	// there (an outline that leaves the axis short of it: straight across)
	struct Place {
		double s, x, y, a;
		bool open;
	};
	std::vector<Place> path;
	path.reserve(2 * rims.size() + 256);
	const double gap = std::max(rims.front().x, 0.0);
	for (size_t i = rims.size(); i-- > 0;) {
		if (i == 0 && !(gap > 0.0)) {
			break;
		}
		path.push_back(Place{ -rims[i].s - gap, -rims[i].x, rims[i].y, -rims[i].slope, false });
	}
	for (const Rim &r : rims) {
		path.push_back(Place{ r.s + gap, r.x, r.y, r.slope, false });
	}
	{
		const Place a = path.back(), b = path.front();
		const double across = chem::portable::hypot(b.x - a.x, b.y - a.y), way = chem::portable::atan2(b.y - a.y, b.x - a.x);
		const int count = std::max(2, static_cast<int>(std::ceil(across / MOUTH_STEP)));
		for (int c = 1; c < count; ++c) {
			const double t = static_cast<double>(c) / count;
			path.push_back(Place{ a.s + across * t, a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, way, true });
		}
		out.brim_lo = b.s;
		out.brim_hi = a.s;
		out.loop = a.s + across - b.s;
	}
	const size_t n = path.size();
	const double loop = out.loop;
	const auto level_at = [&](size_t i) { return f.level(path[i].x, path[i].y); };
	// a place's index, a step on or back round the loop, and how far along the loop it is (unwrapped: `round` times
	// round it)
	const auto on = [&](size_t i) { return i + 1 < n ? i + 1 : 0; };
	const auto back = [&](size_t i) { return i > 0 ? i - 1 : n - 1; };
	// where it starts: about the lowest place, over the glass within reach of its height (round the loop: a vessel
	// upside down starts in its mouth). Each place weighs less as the ridge between it and the lowest rises, to nothing
	// at the reach, and the reach is no higher than the loop's highest place: glass beyond a ridge comes in from
	// nothing as the ridge comes down, and the two ways from the lowest meet at the top, each place weighed once.
	size_t lowest_at = 0;
	double highest = level_at(0);
	for (size_t i = 1; i < n; ++i) {
		lowest_at = level_at(i) < level_at(lowest_at) ? i : lowest_at;
		highest = std::max(highest, level_at(i));
	}
	const double lowest = level_at(lowest_at), tau = of.length > 0.0 ? of.length : 1.0, reach = std::min(lowest + LOWEST_REACH * tau, highest);
	{
		// the basin's places in order along the loop: each, how far along it is from the lowest's own `s`, and the
		// highest between it and the lowest
		struct Basin {
			size_t i;
			double s, ridge;
		};
		std::vector<Basin> basin;
		{
			std::vector<Basin> behind;
			size_t i = lowest_at;
			double s = path[i].s, ridge = lowest;
			for (size_t c = 0; c + 1 < n; ++c) {
				const size_t p = back(i);
				const double ds = p < i ? path[i].s - path[p].s : path[i].s + loop - path[p].s;
				ridge = std::max(ridge, level_at(p));
				if (!(ridge < reach)) {
					break;
				}
				s -= ds;
				behind.push_back({ p, s, ridge });
				i = p;
			}
			basin.assign(behind.rbegin(), behind.rend());
			basin.push_back({ lowest_at, path[lowest_at].s, lowest });
			i = lowest_at;
			s = path[i].s;
			ridge = lowest;
			for (size_t c = 0; c + 1 + behind.size() < n; ++c) {
				const size_t q = on(i);
				const double ds = q > i ? path[q].s - path[i].s : path[q].s + loop - path[i].s;
				ridge = std::max(ridge, level_at(q));
				if (!(ridge < reach)) {
					break;
				}
				s += ds;
				basin.push_back({ q, s, ridge });
				i = q;
			}
		}
		double sum = 0.0, weight = 0.0;
		for (size_t b = 0; b + 1 < basin.size(); ++b) {
			const double ds = basin[b + 1].s - basin[b].s;
			if (!(ds > 0.0)) {
				continue;
			}
			const double u = reach > lowest ? std::clamp((reach - std::max(basin[b].ridge, basin[b + 1].ridge)) / (reach - lowest), 0.0, 1.0) : 1.0;
			const double w = ds * chem::portable::exp(-(0.5 * (level_at(basin[b].i) + level_at(basin[b + 1].i)) - lowest) / tau) * u * u * (3.0 - 2.0 * u);
			sum += w * 0.5 * (basin[b].s + basin[b + 1].s);
			weight += w;
		}
		out.s0 = weight > 0.0 ? sum / weight : path[lowest_at].s;
		while (out.s0 < out.brim_lo) {
			out.s0 += loop;
		}
		while (out.s0 >= out.brim_lo + loop) {
			out.s0 -= loop;
		}
	}
	if (std::fabs(f.s) < 1e-12 && f.c > 0.0) {
		out.s0 = 0.0; // (upright: the floor's middle, which the sums come to but for their rounding)
	}
	// its place: on the stretch of the loop it falls in (the last: from the mouth's last place to the left brim)
	size_t j = 0;
	while (j + 1 < n && path[j + 1].s <= out.s0) {
		++j;
	}
	{
		const Place &p = path[j], &q = path[on(j)];
		const double qs = j + 1 < n ? q.s : q.s + loop;
		const double t = qs > p.s ? std::clamp((out.s0 - p.s) / (qs - p.s), 0.0, 1.0) : 0.0;
		out.x0 = p.x + (q.x - p.x) * t;
		out.y0 = p.y + (q.y - p.y) * t;
		const double along = chem::portable::hypot(q.x - p.x, q.y - p.y);
		out.dir_x = along > 0.0 ? (q.x - p.x) / along : chem::portable::cos(p.a);
		out.dir_y = along > 0.0 ? (q.y - p.y) / along : chem::portable::sin(p.a);
	}
	const double line0 = out.x0 * f.c + out.y0 * f.s;
	// a place for a foot going `way` (-1 back, 1 on): the glass's slope through the liquid, in the room (0 a floor,
	// pi / 2 an upright wall, more a wall leaning over the liquid), and the room its edge has: no more than how far
	// along the level's line it is from where the liquid starts, nor than the half of the level's line across the
	// vessel there. In the mouth, no glass: the surface level to it.
	const auto hold_at = [&](double s, double x, double y, double tx, double ty, int way, bool open) {
		Hold h;
		h.s = s;
		h.x = x;
		h.y = y;
		h.open = open;
		h.level = f.level(x, y);
		const double up = -f.s * tx + f.c * ty, along = f.c * tx + f.s * ty;
		const double slope = way > 0 ? chem::portable::atan2(up, along) : chem::portable::atan2(-up, along);
		const double wet = chem::portable::pow(chem::portable::sin(std::clamp(slope, 0.0, 0.5 * PI)), 2.0);
		h.slope = slope;
		h.room = std::min(std::fabs(x * f.c + y * f.s - line0), std::max(std::fabs(x), sec.at(y)) / std::max(std::fabs(f.c), 1e-3));
		if (open) {
			h.edge = surface::Arc{ 0.0, std::min(2.0 * of.length, h.room) };
			h.middle = h.level;
			h.upright = y;
			return h;
		}
		h.edge = surface::arc(of.length, slope, of.dry_cos * (1.0 - wet) + of.wall_cos * wet, h.room);
		h.middle = h.level - h.edge.height;
		// and as it would stand upright (where its middle is held through a corner, not where a floor turned falls away)
		const double upright = way > 0 ? chem::portable::atan2(ty, tx) : chem::portable::atan2(-ty, tx), upright_wet = chem::portable::pow(chem::portable::sin(std::clamp(upright, 0.0, 0.5 * PI)), 2.0);
		h.upright = y - surface::arc(of.length, upright, of.dry_cos * (1.0 - upright_wet) + of.wall_cos * upright_wet, std::min(std::fabs(x - out.x0), std::max(std::fabs(x), sec.at(y)))).height;
		return h;
	};
	for (int w = 0; w < 2; ++w) {
		std::vector<Hold> &hs = out.side[static_cast<size_t>(w)];
		const int way = w == 0 ? -1 : 1;
		hs.clear();
		hs.push_back(hold_at(out.s0, out.x0, out.y0, out.dir_x, out.dir_y, way, path[j].open && path[on(j)].open));
		// every place round the loop from the start, each way (along it unwrapped: on, from s0 to s0 + loop; back, from
		// s0 to s0 - loop)
		size_t at = way > 0 ? j : on(j);
		double round = way > 0 ? 0.0 : (j + 1 < n ? 0.0 : loop);
		for (size_t c = 0; c < n; ++c) {
			if (way > 0) {
				at = on(at);
				round += at == 0 ? loop : 0.0;
			} else {
				round -= at == 0 ? loop : 0.0;
				at = back(at);
			}
			const double s = path[at].s + round;
			if (way > 0 ? s > out.s0 && s < out.s0 + loop : s < out.s0 && s > out.s0 - loop) {
				hs.push_back(hold_at(s, path[at].x, path[at].y, chem::portable::cos(path[at].a), chem::portable::sin(path[at].a), way, path[at].open));
			}
		}
		// the middle held where Laplace's would fall: in the room, for the middle and the edge's height; and as the
		// glass would stand upright, for the stretches over which a held edge's width goes from Laplace's where it was
		// held to Laplace's where it is let go (a corner; Stage 226: a floor turned a little holds its middle a little,
		// with Laplace's width, eased over HELD_EASES of a length, and its stretches are where they were upright). Over
		// a mouth that leans over the liquid, it rises as the foot goes MOUTH_HOLDS times as far (a lip's: the foot
		// stays at the lip and the liquid stands over it).
		const size_t m = hs.size();
		std::vector<char> held_upright(m, 0);
		std::vector<double> laplace(m, 0.0);
		laplace[0] = hs[0].middle;
		double kept_upright = hs[0].upright;
		for (size_t i = 1; i < m; ++i) {
			laplace[i] = hs[i].middle;
			double kept_up = hs[i - 1].middle + MIDDLE_RISES * std::max(hs[i].level - hs[i - 1].level, 0.0);
			if (hs[i].open) {
				kept_up += MOUTH_HOLDS * std::max(-chem::portable::cos(hs[i].slope), 0.0) * std::fabs(hs[i].s - hs[i - 1].s);
			}
			hs[i].middle = std::max(laplace[i], kept_up);
			const double upright_up = kept_upright + MIDDLE_RISES * std::max(hs[i].y - hs[i - 1].y, 0.0);
			held_upright[i] = !hs[i].open && upright_up > hs[i].upright + 1e-9 ? 1 : 0; // (a level floor's middle is not held by its rounding)
			kept_upright = std::max(hs[i].upright, upright_up);
		}
		std::vector<double> stretched(m, -1.0); // a held edge's width over its stretch (none: less than nothing)
		for (size_t i = 0; i < m;) {
			if (!held_upright[i]) {
				++i;
				continue;
			}
			size_t e = i;
			while (e < m && held_upright[e]) {
				++e;
			}
			const size_t a = i > 0 ? i - 1 : 0, b = std::min(e, m - 1);
			const double sa = std::fabs(hs[a].s - out.s0), sb = std::fabs(hs[b].s - out.s0), wa = hs[a].edge.width, wb = hs[b].edge.width;
			for (size_t q = i; q < e; ++q) {
				const double t = sb > sa ? (std::fabs(hs[q].s - out.s0) - sa) / (sb - sa) : 0.0;
				stretched[q] = std::min(wa + (wb - wa) * t, hs[q].room);
			}
			i = e;
		}
		for (size_t q = 1; q < m; ++q) {
			if (hs[q].middle > laplace[q]) {
				const double z = hs[q].level - hs[q].middle;
				const double by = stretched[q] >= 0.0 ? std::min((hs[q].middle - laplace[q]) / (HELD_EASES * of.length), 1.0) : 0.0;
				const double wide = hs[q].edge.width + (std::max(stretched[q], 0.0) - hs[q].edge.width) * by;
				hs[q].edge = surface::Arc{ z, std::max(wide, std::fabs(z)) };
			}
		}
		// (a corner's turn counts as CORNER_PINNED of glass for each radian: the foot goes through it as far on as the
		// edge turns, not at once where the middle is held through it)
		double gone = 0.0;
		for (size_t i = 0; i < m; ++i) {
			if (i > 0) {
				gone += std::fabs(hs[i].s - hs[i - 1].s) + CORNER_PINNED * std::fabs(hs[i].slope - hs[i - 1].slope);
			}
			hs[i].ask = hs[i].middle + PINNED * gone;
		}
	}
	// Where the two feet meet, were the vessel full: each way's places are the other's in turn, how far on each foot
	// has gone rises its own way, so the first place where the one on has gone as far as the one back is one
	{
		std::vector<Hold> &ahead = out.side[1], &behind = out.side[0];
		const size_t places = std::min(ahead.size(), behind.size()) - 1;
		size_t meet = 0;
		while (meet < places && ahead[meet + 1].ask <= behind[places - meet].ask) {
			++meet;
		}
		ahead.resize(meet + 1);
		behind.resize(places - meet + 1);
	}
	return out;
}

// A foot gone `ask` far along its side's places: between the two it falls between; past its side's last (where the
// two ways meet: the vessel full), at it, its middle risen by what is asked more.
struct Foot {
	double s = 0.0, x = 0.0, y = 0.0, level = 0.0, middle = 0.0;
	surface::Arc edge;
	bool end = false;
	size_t wet = 0; // the last of its side's places it has wetted
};

Foot foot_at(const std::vector<Hold> &hs, double ask) {
	Foot out;
	const size_t last = hs.size() - 1;
	const auto take = [&](const Hold &h) {
		out.s = h.s;
		out.x = h.x;
		out.y = h.y;
		out.level = h.level;
		out.middle = h.middle;
		out.edge = h.edge;
	};
	if (ask >= hs[last].ask) {
		take(hs[last]);
		out.middle += ask - hs[last].ask;
		out.end = true;
		out.wet = last;
		return out;
	}
	if (ask <= hs[0].ask) {
		take(hs[0]);
		return out;
	}
	size_t lo = 0, hi = last;
	while (hi - lo > 1) {
		const size_t mid = (lo + hi) / 2;
		(hs[mid].ask <= ask ? lo : hi) = mid;
	}
	out.wet = lo;
	const Hold &a = hs[lo], &b = hs[hi];
	const double t = b.ask > a.ask ? (ask - a.ask) / (b.ask - a.ask) : 0.0;
	out.s = a.s + (b.s - a.s) * t;
	out.x = a.x + (b.x - a.x) * t;
	out.y = a.y + (b.y - a.y) * t;
	out.level = a.level + (b.level - a.level) * t;
	out.middle = a.middle + (b.middle - a.middle) * t;
	out.edge = surface::between(a.edge, b.edge, t);
	return out;
}

} // namespace

double Cut::deep() const {
	return half > 0.0 ? area / (PI * half) : 0.0;
}

double Cone::base_area() const {
	return PI * across * deep;
}

double Cone::volume() const {
	return base_area() * height / 3.0;
}

namespace {
double below_made(const glass::Vessel &vessel, double turn, double level);
} // namespace

// (what was asked last is kept, on each thread, as lying's is: what a vessel holds below its lip is asked at
// every step of a pour by hand)
double below(const glass::Vessel &vessel, double turn, double level) {
	struct Asked {
		glass::Known vessel; // (Stage 1623: and its serial)
		double turn = 0.0, level = 0.0, answer = 0.0;
	};
	// (the last few: a pour asks for the lip's and the surface's in turn, Stage 36; Stage 312: KEPT)
	thread_local std::array<Asked, KEPT> kept;
	thread_local size_t next = 0;
	for (const Asked &a : kept) {
		if (a.vessel == &vessel && a.turn == turn && a.level == level) {
			return a.answer;
		}
	}
	kept[next] = Asked{ &vessel, turn, level, below_made(vessel, turn, level) };
	const double answer = kept[next].answer;
	next = (next + 1) % kept.size();
	return answer;
}

namespace {

double below_made(const glass::Vessel &vessel, double turn, double level) {
	const Frame f = frame(turn);
	if (std::fabs(f.s) < 1e-12) {
		// upright: what is under a height; or upside down: what is over one
		const double y = level / f.c;
		const double under = vessel.volume_below(std::min(std::max(y, vessel.floor), vessel.height));
		return f.c > 0.0 ? under : vessel.capacity() - under;
	}
	// At each height the inside is a disc, and the level cuts it along a line across: the part under the level is
	// a segment, in closed form; up the profile, piece by piece. The segment's area has a corner where the level
	// leaves the disc on either side: a piece is cut at those, and each stretch between them summed (8 stretches
	// of 4 points).
	double volume = 0.0;
	for (const glass::Piece &p : vessel.inside) {
		if (std::fabs(p.b.y - p.a.y) < 1e-15) {
			continue;
		}
		// where the level leaves the disc (xc = +r or -r), along the piece
		const auto leaves = [&](double sigma, double sign) {
			const glass::Point at = p.at(sigma);
			return (f.c * at.y - level) / f.s - sign * at.r;
		};
		double marks[8] = { 0.0 };
		int count = 1;
		constexpr int SCAN = 48;
		// (Stage 528: the line across and the piece's radius at each of its points, read once for both sides of the disc)
		double across[SCAN + 1], wide[SCAN + 1];
		for (int i = 0; i <= SCAN; ++i) {
			const glass::Point at = p.at(static_cast<double>(i) / SCAN);
			across[i] = (f.c * at.y - level) / f.s;
			wide[i] = at.r;
		}
		for (const double sign : { 1.0, -1.0 }) {
			double before = across[0] - sign * wide[0];
			for (int i = 1; i <= SCAN && count < 6; ++i) {
				const double now = across[i] - sign * wide[i];
				if ((before < 0.0) != (now < 0.0)) {
					double lo = static_cast<double>(i - 1) / SCAN, hi = static_cast<double>(i) / SCAN;
					const bool rising = now >= 0.0;
					for (int k = 0; k < 50; ++k) {
						const double mid = 0.5 * (lo + hi);
						((leaves(mid, sign) >= 0.0) == rising ? hi : lo) = mid;
					}
					marks[count++] = 0.5 * (lo + hi);
				}
				before = now;
			}
		}
		marks[count++] = 1.0;
		std::sort(marks, marks + count);
		for (int m = 0; m + 1 < count; ++m) {
			const double from = marks[m], to = marks[m + 1];
			if (!(to > from)) {
				continue;
			}
			constexpr int STRETCHES = 8;
			for (int k = 0; k < STRETCHES; ++k) {
				for (int g = 0; g < 4; ++g) {
					const double sigma = from + (to - from) * (k + 0.5 + 0.5 * GX[g]) / STRETCHES;
					const glass::Point at = p.at(sigma);
					// how fast the height goes with sigma
					const double dy = p.arc ? p.radius * chem::portable::cos(p.t0 + (p.t1 - p.t0) * sigma) * (p.t1 - p.t0) : p.b.y - p.a.y;
					const double xc = (f.c * at.y - level) / f.s;
					const double part = f.s > 0.0 ? disc_from(at.r, xc) : PI * at.r * at.r - disc_from(at.r, xc);
					volume += GW[g] * 0.5 * (to - from) / STRETCHES * part * dy;
				}
			}
		}
	}
	return volume;
}

} // namespace

double level_of(const glass::Vessel &vessel, double turn, double cm3) {
	const Frame f = frame(turn);
	double lo, hi;
	reach(vessel, f, lo, hi);
	if (cm3 <= 0.0) {
		return lo;
	}
	// The volume under a level rises with the level, smoothly. So it is known at 33 levels for a vessel at a turn
	// (kept for the last four asked: a pour by hand asks at every step of the lab's clock, 300 a frame at 600
	// times its speed), the level sought lies between two of them, and from there it is found by false position
	// with Illinois's guard, to a ten-million-millionth of the vessel's reach: some seven volumes, where halving
	// from the whole reach took sixty (Stage 33).
	constexpr int LEVELS = 32;
	struct Known {
		glass::Known vessel; // (Stage 1623: and its serial)
		double turn = 0.0;
		double under[LEVELS + 1] = {};
	};
	thread_local Known known[4];
	thread_local int next = 0;
	const Known *table = nullptr;
	for (const Known &k : known) {
		if (k.vessel == &vessel && k.turn == turn) {
			table = &k;
		}
	}
	if (table == nullptr) {
		Known &k = known[next];
		next = (next + 1) % 4;
		k.vessel = &vessel;
		k.turn = turn;
		for (int i = 0; i <= LEVELS; ++i) {
			k.under[i] = below(vessel, turn, lo + (hi - lo) * i / LEVELS);
		}
		table = &k;
	}
	if (table->under[LEVELS] <= cm3) {
		return hi;
	}
	int at = 0;
	while (at + 1 < LEVELS && table->under[at + 1] < cm3) {
		++at;
	}
	const double span = hi - lo;
	double a = lo + span * at / LEVELS, b = lo + span * (at + 1) / LEVELS, fa = table->under[at] - cm3, fb = table->under[at + 1] - cm3;
	int side = 0;
	for (int i = 0; i < 80 && b - a > 1e-13 * span; ++i) {
		double c = fb != fa ? b - fb * (b - a) / (fb - fa) : 0.5 * (a + b);
		if (!(c > a && c < b)) {
			c = 0.5 * (a + b);
		}
		const double fc = below(vessel, turn, c) - cm3;
		if (fc < 0.0) {
			a = c;
			fa = fc;
			fb = side == -1 ? 0.5 * fb : fb;
			side = -1;
		} else {
			b = c;
			fb = fc;
			fa = side == 1 ? 0.5 * fa : fa;
			side = 1;
		}
		if (fc == 0.0) {
			return c;
		}
	}
	return 0.5 * (a + b);
}

namespace {

// The cut, or (Stage 528) as much of it as its asker needs: `enough` is told the most its half width can be, once from
// the walk and once from its ends, and where it says so nothing more is found (`enough_said`; the cut is then none).
template <typename Enough>
Cut cut_until(const glass::Vessel &vessel, double turn, double level, bool walked, const Enough &enough, bool &enough_said) {
	enough_said = false;
	const Frame f = frame(turn);
	const Section &sec = section_of(vessel);
	Cut out;
	// along the level's line: from the point of it nearest the frame's origin, tau along (cos, sin)
	const auto place = [&](double tau, double &x, double &y) {
		x = level * f.up_x() + tau * f.c;
		y = level * f.up_y() + tau * f.s;
	};
	// (Stage 412) upright, the line is level across the section: every point of it is at the one height, whose radius
	// is read once (a sediment's search cuts some 750 times a frame, each 560 points; the same values, the same bits)
	const bool level_line = !walked && f.s == 0.0;
	const double y_line = level * f.up_y();
	const double r_line = level_line ? sec.at(y_line) : 0.0;
	const bool in_line = y_line >= sec.floor && y_line <= sec.height;
	const auto inside = [&](double tau) {
		double x, y;
		place(tau, x, y);
		if (level_line) {
			return in_line && std::fabs(x) <= r_line;
		}
		return y >= sec.floor && y <= sec.height && std::fabs(x) <= sec.at(y);
	};
	const double reach_of = chem::portable::hypot(vessel.diameter, vessel.height) + 1.0;
	constexpr int N = 384;
	// the longest stretch of the line inside the vessel
	double best0 = 0.0, best1 = -1.0;
	if (level_line) {
		// (Stage 412) upright, x goes one way along the line (cos is 1 or -1), so its inside is one stretch: the points
		// short of it, in it and past it come in that order, and the stretch's first and last are found by halving
		// among the same points the walk along them reads (its stretch, the same bits)
		const auto where = [&](int i) { // -1 short of the inside, 0 in it, 1 past it
			double x, y;
			place(-reach_of + 2.0 * reach_of * i / N, x, y);
			if (std::fabs(x) <= r_line) {
				return 0;
			}
			return (x < 0.0) == (f.c > 0.0) ? -1 : 1;
		};
		const auto first_from = [&](int least) { // the first point at `least` or beyond it along the order; N + 1: none
			int lo = 0, hi = N + 1;
			while (lo < hi) {
				const int mid = (lo + hi) / 2;
				if (where(mid) >= least) {
					hi = mid;
				} else {
					lo = mid + 1;
				}
			}
			return lo;
		};
		if (in_line) {
			const int first = first_from(0), past = first_from(1);
			if (first < past) {
				best0 = -reach_of + 2.0 * reach_of * first / N;
				best1 = -reach_of + 2.0 * reach_of * (past - 1) / N;
			}
		}
	}
	// (Stage 528) The walk keeps to the points that can be inside: those whose height is between the floor and the brim and
	// whose distance from the axis is no more than the inside's greatest, two points to spare either way. The rest are
	// out, as the walk along all of them finds (`walked`: all of them, the test's).
	int i0 = 0, i1 = N;
	if (!level_line && !walked) {
		double from = -reach_of, to = reach_of;
		const auto within = [&](double at, double along, double lo, double hi) {
			if (std::fabs(along) < 1e-9) {
				return; // (the line hardly moves that way: no bound of it)
			}
			const double a = (lo - at) / along, b = (hi - at) / along;
			from = std::max(from, std::min(a, b));
			to = std::min(to, std::max(a, b));
		};
		within(level * f.up_y(), f.s, sec.floor, sec.height);
		within(level * f.up_x(), f.c, -sec.widest, sec.widest);
		const double each = 2.0 * reach_of / N;
		i0 = std::max(static_cast<int>(std::floor((from + reach_of) / each)) - 2, 0);
		i1 = std::min(static_cast<int>(std::ceil((to + reach_of) / each)) + 2, N);
	}
	int run = -1;
	for (int i = i0; !level_line && i <= i1 + 1; ++i) {
		const double tau = -reach_of + 2.0 * reach_of * i / N;
		const bool in = i <= i1 && inside(tau);
		if (in && run < 0) {
			run = i;
		} else if (!in && run >= 0) {
			const double t0 = -reach_of + 2.0 * reach_of * run / N, t1 = -reach_of + 2.0 * reach_of * (i - 1) / N;
			if (t1 - t0 > best1 - best0 || best1 < best0) {
				best0 = t0;
				best1 = t1;
			}
			run = -1;
		}
	}
	if (best1 < best0) {
		return out;
	}
	// its ends, to where the inside ends
	const double pace = 2.0 * reach_of / N;
	double a = best0 - pace, b = best0;
	if (enough(0.5 * ((best1 + pace) - a))) { // (its ends lie within a pace of the walk's)
		enough_said = true;
		return out;
	}
	for (int i = 0; i < 40; ++i) {
		const double mid = 0.5 * (a + b);
		(inside(mid) ? b : a) = mid;
	}
	const double tau0 = b;
	a = best1;
	b = best1 + pace;
	for (int i = 0; i < 40; ++i) {
		const double mid = 0.5 * (a + b);
		(inside(mid) ? a : b) = mid;
	}
	const double tau1 = a;
	if (!(tau1 > tau0)) {
		return out;
	}
	out.any = true;
	place(tau0, out.x0, out.y0);
	place(tau1, out.x1, out.y1);
	place(0.5 * (tau0 + tau1), out.mid_x, out.mid_y);
	out.half = 0.5 * (tau1 - tau0);
	if (enough(out.half)) {
		enough_said = true;
		return Cut{};
	}
	// the level surface's area: along the line, as far into the depth as the vessel is round there (Simpson)
	constexpr int M = 96;
	double sum = 0.0;
	for (int i = 0; i <= M; ++i) {
		double x, y;
		place(tau0 + (tau1 - tau0) * i / M, x, y);
		const double r = level_line ? r_line : sec.at(y), chord = 2.0 * std::sqrt(std::max(r * r - x * x, 0.0));
		sum += chord * (i == 0 || i == M ? 1.0 : i % 2 == 1 ? 4.0 : 2.0);
	}
	out.area = sum * (tau1 - tau0) / (3.0 * M);
	return out;
}

} // namespace

Cut cut(const glass::Vessel &vessel, double turn, double level) {
	return cut(vessel, turn, level, false);
}

Cut cut(const glass::Vessel &vessel, double turn, double level, bool walked) {
	bool said = false;
	return cut_until(vessel, turn, level, walked, [](double) { return false; }, said);
}

namespace {

glass::Point brim_inner(const glass::Vessel &vessel) {
	return vessel.inside.empty() ? glass::Point{} : vessel.inside.back().b;
}

glass::Point brim_outer(const glass::Vessel &vessel) {
	return vessel.outside.empty() ? glass::Point{} : vessel.outside.back().b;
}

// the sediment's bulk under a level: the flat section, and the part of the pile under it
double bulk_under(const glass::Vessel &vessel, const Lying &l, double level) {
	if (!l.solid) {
		return 0.0;
	}
	double bulk = below(vessel, l.turn, std::min(level, l.solid_level));
	if (level > l.solid_level && l.pile.height > 0.0) {
		const double up = std::min((level - l.solid_level) / l.pile.height, 1.0);
		bulk += l.pile.volume() * (1.0 - (1.0 - up) * (1.0 - up) * (1.0 - up));
	}
	return bulk;
}

// how high the sediment stands on the room's upright through a place across (measured along the level's line
// from the pile's middle): its flat top, or the pile over it
double sediment_top(const Lying &l, double across_from_middle) {
	if (!l.solid) {
		return -1e300;
	}
	if (l.pile.height > 0.0 && l.pile.across > 0.0 && std::fabs(across_from_middle) < l.pile.across) {
		return l.solid_level + l.pile.height * (1.0 - std::fabs(across_from_middle) / l.pile.across);
	}
	return l.solid_level;
}

// the depth of liquid under the middle of a cut: down the room's upright to the glass, or to the sediment
double depth_under(const glass::Vessel &vessel, const Lying &l, const Cut &c, double level) {
	if (!c.any) {
		return 0.0;
	}
	const Section &sec = section_of(vessel);
	const Frame f = frame(l.turn);
	const auto inside = [&](double down) {
		const double x = c.mid_x - down * f.up_x(), y = c.mid_y - down * f.up_y();
		return y >= sec.floor && y <= sec.height && std::fabs(x) <= sec.at(y);
	};
	const double most = level - l.lowest;
	double lo = 0.0, hi = most;
	constexpr int N = 96;
	for (int i = 1; i <= N; ++i) {
		if (!inside(most * i / N)) {
			lo = most * (i - 1) / N;
			hi = most * i / N;
			for (int k = 0; k < 30; ++k) {
				const double mid = 0.5 * (lo + hi);
				(inside(mid) ? lo : hi) = mid;
			}
			hi = lo;
			break;
		}
	}
	// (how far across the cut's middle is from the pile's, along the level's line)
	const double across = (c.mid_x - l.pile.x) * f.c + (c.mid_y - l.pile.y) * f.s;
	return std::max(0.0, std::min(hi, level - sediment_top(l, across)));
}

} // namespace

Lip lip_of(const glass::Vessel &vessel, int side) {
	const glass::Point inner = brim_inner(vessel), outer = brim_outer(vessel);
	const double sense = side < 0 ? -1.0 : 1.0;
	return Lip{ sense * inner.r, inner.y, sense * outer.r, outer.y };
}

double held_at(const glass::Vessel &vessel, double turn, int side) {
	const Frame f = frame(turn);
	const glass::Point lip = brim_inner(vessel);
	return below(vessel, turn, f.level((side < 0 ? -1.0 : 1.0) * lip.r, lip.y));
}

double heap_least(double bulk_cm3, double slope, double cm) {
	if (!(bulk_cm3 > 0.0) || !(slope > 0.0) || !(cm > 0.0)) {
		return 0.0;
	}
	const double k = PI / (3.0 * slope * slope); // (V = k h^3)
	const double h = chem::portable::cbrt(bulk_cm3 / k) - cm;
	return h > 0.0 ? k * h * h * h : 0.0;
}

double heap_passes(double bulk_cm3, double slope, double from, double cm) {
	const double r = std::clamp(from, 0.0, 1.0);
	if (!(bulk_cm3 > 0.0) || !(slope > 0.0) || !(cm > 0.0)) {
		return 1.0 - r;
	}
	const double k = PI / (3.0 * slope * slope); // (V = k h^3)
	const auto height = [&](double share) { return chem::portable::cbrt(std::max(share, 0.0) * bulk_cm3 / k); };
	const auto cube = [](double h) { return h * h * h; };
	const double up = k * cube(height(r) + cm) / bulk_cm3 - r; // (the heap it goes to grows by `cm`)
	const double down = (1.0 - r) - k * cube(std::max(height(1.0 - r) - cm, 0.0)) / bulk_cm3; // (the heap it leaves falls by `cm`)
	return std::clamp(std::min(up, down), 0.0, 1.0 - r);
}

Stack stack_of(const glass::Vessel &vessel, const std::vector<Deposit> &deposits) {
	// (Stage 473, GAME_SPEC §11 A sediment as strata) upright: a level, and a pile at its slope on it (a free cone's
	// bulk pi h^3 / (3 s^2), the walls not counted where a level buries it)
	Stack st;
	double pile = 0.0, pile_slope = REPOSE;
	const Frame f = frame(0.0);
	double lowest = 0.0, highest = 0.0;
	reach(vessel, f, lowest, highest);
	const auto height_of = [&](double bulk) {
		double lo = lowest, hi = highest;
		for (int i = 0; i < 48 && hi - lo > 1e-12 * (highest - lowest); ++i) {
			const double mid = 0.5 * (lo + hi);
			(below(vessel, 0.0, mid) < bulk ? lo : hi) = mid;
		}
		return 0.5 * (lo + hi);
	};
	const auto cone_under = [](double bulk, double slope, double z) { // a free cone's bulk under z over its base
		if (!(bulk > 0.0) || !(slope > 0.0) || !(z > 0.0)) {
			return 0.0;
		}
		const double h = chem::portable::cbrt(3.0 * bulk * slope * slope / 3.14159265358979323846);
		if (z >= h) {
			return bulk;
		}
		const double over = h - z;
		return bulk - 3.14159265358979323846 * over * over * over / (3.0 * slope * slope);
	};
	st.covered.assign(deposits.size(), 0.0);
	for (size_t n = 0; n < deposits.size(); ++n) {
		const Deposit &d = deposits[n];
		if (!(d.cm3 > 0.0)) {
			continue;
		}
		st.solid_cm3 += d.cm3;
		if (!d.rain) {
			st.apex = pile > 0.0 ? (st.apex * pile + d.apex * d.cm3) / (pile + d.cm3) : d.apex;
			pile_slope = pile > 0.0 ? std::min(pile_slope, d.slope) : d.slope;
			pile += d.cm3;
		} else if (d.slope > 0.0 || !(pile > 0.0)) {
			st.level_cm3 += d.cm3; // (draped, or level on a level)
		} else {
			// buried: the level rises to where the floor round the pile holds it, and what of the pile is under it is level
			const double base = height_of(st.level_cm3 / PACKING);
			double lo = base, hi = highest;
			for (int i = 0; i < 48 && hi - lo > 1e-12 * (highest - lowest); ++i) {
				const double mid = 0.5 * (lo + hi);
				const double held = below(vessel, 0.0, mid) - cone_under(pile / PACKING, pile_slope, mid - base);
				(held < (st.level_cm3 + d.cm3) / PACKING ? lo : hi) = mid;
			}
			const double covered = std::min(cone_under(pile / PACKING, pile_slope, 0.5 * (lo + hi) - base) * PACKING, pile);
			pile -= covered;
			st.level_cm3 += d.cm3 + covered;
			st.covered[n] = covered;
		}
	}
	st.slope = pile > 0.0 ? pile_slope : 0.0;
	st.apex = pile > 0.0 ? st.apex : 0.0;
	return st;
}

double full_tilt(const glass::Vessel &vessel, int side) {
	// the least turn (toward the side poured from) at which nothing is held below the lip; found once for a
	// vessel (a pour asks every step)
	const double sense = side < 0 ? -1.0 : 1.0;
	if (std::getenv("PROBE_150") != nullptr) { return sense * 150.0 * PI / 180.0; } // PROBE
	static std::mutex lock;
	static std::map<const glass::Vessel *, std::pair<uint64_t, double>> found; // (Stage 1623: with its serial)
	{
		const std::lock_guard<std::mutex> hold(lock);
		if (const auto at = found.find(&vessel); at != found.end() && at->second.first == vessel.serial.id) {
			return sense * at->second.second;
		}
	}
	double lo = 0.0, hi = PI;
	for (int i = 0; i < 50; ++i) {
		const double mid = 0.5 * (lo + hi);
		(held_at(vessel, mid, 1) > 1e-9 * vessel.capacity() ? lo : hi) = mid;
	}
	const std::lock_guard<std::mutex> hold(lock);
	found[&vessel] = { vessel.serial.id, hi };
	return sense * hi;
}

namespace {
std::atomic<unsigned long long> tables_built{ 0 }, levels_filled{ 0 };
} // namespace

unsigned long long pour_tables_built() {
	return tables_built.load(std::memory_order_relaxed);
}

unsigned long long pour_levels_filled() {
	return levels_filled.load(std::memory_order_relaxed);
}

PlainPour plain_pour(const glass::Vessel &vessel, double turn, double liquid_cm3, int side, bool whole) {
	constexpr int N = 128;
	struct Table {
		glass::Known vessel; // (Stage 1623: and its serial)
		double turn = 0.0;
		int side = 0;
		double lo = 0.0, hi = 0.0, lip_level = 0.0, lip_holds = 0.0, brim = 0.0;
		// the volume under each level; (Stage 528) each found when it is first asked: a tilt asked once, as a hand's search
		// asks, reads some dozen of them
		double under[N + 1] = {};
		bool filled[N + 1] = {};
		double at(int i) {
			if (!filled[i]) {
				under[i] = below(*vessel, turn, lo + (hi - lo) * i / N);
				filled[i] = true;
				levels_filled.fetch_add(1, std::memory_order_relaxed);
			}
			return under[i];
		}
		// how fast it rises there (per level between two): slopes that keep the cubic rising (Fritsch and Carlson), the
		// harmonic mean of the rises on either side
		double slope(int i) {
			const double before = i > 0 ? at(i) - at(i - 1) : at(1) - at(0), after = i < N ? at(i + 1) - at(i) : before;
			return before > 0.0 && after > 0.0 ? 2.0 * before * after / (before + after) : 0.0;
		}
	};
	// (Stage 207: eight, so that a hand's search for its tilt, a few tilts a frame, leaves the step's own in place;
	// Stage 312: KEPT, a bench's vessels)
	thread_local Table tables[KEPT];
	thread_local size_t next = 0;
	Table *t = nullptr;
	for (Table &k : tables) {
		if (k.vessel == &vessel && k.turn == turn && k.side == side) {
			t = &k;
		}
	}
	if (t == nullptr) {
		Table &k = tables[next];
		next = (next + 1) % KEPT;
		tables_built.fetch_add(1, std::memory_order_relaxed);
		k.vessel = &vessel;
		k.turn = turn;
		k.side = side;
		const Frame f = frame(turn);
		reach(vessel, f, k.lo, k.hi);
		const glass::Point inner = brim_inner(vessel);
		const double lip_x = (side < 0 ? -1.0 : 1.0) * inner.r;
		k.lip_level = f.level(lip_x, inner.y);
		k.lip_holds = below(vessel, turn, k.lip_level);
		k.brim = std::fabs(lip_x);
		std::fill(k.filled, k.filled + N + 1, false);
		t = &k;
	}
	for (int i = 0; whole && i <= N; ++i) {
		t->at(i);
	}
	double level = t->lo;
	if (liquid_cm3 >= t->at(N)) {
		level = t->hi;
	} else if (liquid_cm3 > 0.0) {
		int a = 0, b = N;
		while (b - a > 1) {
			const int mid = (a + b) / 2;
			(t->at(mid) <= liquid_cm3 ? a : b) = mid;
		}
		// where between the two levels the cubic through them holds the volume (it rises: halved)
		const double v0 = t->at(a), v1 = t->at(a + 1), s0 = t->slope(a), s1 = t->slope(a + 1);
		double lo = 0.0, hi = 1.0;
		for (int i = 0; i < 48; ++i) {
			const double u = 0.5 * (lo + hi), u2 = u * u, u3 = u2 * u;
			const double v = (2.0 * u3 - 3.0 * u2 + 1.0) * v0 + (u3 - 2.0 * u2 + u) * s0 + (-2.0 * u3 + 3.0 * u2) * v1 + (u3 - u2) * s1;
			(v < liquid_cm3 ? lo : hi) = u;
		}
		level = t->lo + (t->hi - t->lo) * (a + 0.5 * (lo + hi)) / N;
	}
	return PlainPour{ level - t->lip_level, t->lip_holds, t->brim };
}

double over_brim(double brim, double turn, double head) {
	if (!(head > 0.0) || !(brim > 0.0)) {
		return 0.0;
	}
	// the mouth's opening, from the lip (s = 0) across to its far edge (s = 2 brim): each place of it stands
	// s |sin turn| over the lip, and is 2 sqrt(s (2 brim - s)) wide; it is wet as far as the head reaches
	const double rise = std::fabs(chem::portable::sin(turn));
	const double wet = rise * 2.0 * brim > head ? head / rise : 2.0 * brim;
	// short of lying on its side the liquid leaves level, over the lip: through the opening as seen from the side
	const double seen = chem::portable::cos(turn) > 0.0 ? rise : 1.0;
	// in a from 0 to pi / 2 with s = wet sin^2 a: the integrand's square roots (at the lip, at the far edge, where
	// the head runs out) are then smooth
	static constexpr double NODE[4] = { -0.8611363115940526, -0.3399810435848563, 0.3399810435848563, 0.8611363115940526 };
	static constexpr double WEIGHT[4] = { 0.3478548451374538, 0.6521451548625461, 0.6521451548625461, 0.3478548451374538 };
	constexpr int STRETCHES = 8;
	double sum = 0.0;
	for (int k = 0; k < STRETCHES; ++k) {
		for (int n = 0; n < 4; ++n) {
			const double a = 0.5 * PI * (k + 0.5 + 0.5 * NODE[n]) / STRETCHES;
			const double sin_a = chem::portable::sin(a), cos_a = chem::portable::cos(a), s = wet * sin_a * sin_a;
			const double depth = std::max(head - s * rise, 0.0), across = std::max(2.0 * brim - s, 0.0);
			// (sqrt(s) = sqrt(wet) sin a, and ds = 2 wet sin a cos a da)
			sum += WEIGHT[n] * 0.5 * (0.5 * PI / STRETCHES) * std::sqrt(2.0 * GRAVITY * depth) * 2.0 * std::sqrt(wet) * sin_a * std::sqrt(across) * 2.0 * wet * sin_a * cos_a;
		}
	}
	return WEIR_CD * seen * sum;
}

Swirl swirl(const glass::Vessel &vessel, double turn, double liquid_cm3, double solid_cm3, double mass_g, double energy) {
	Swirl out;
	if (!(liquid_cm3 > 0.0) || !(mass_g > 0.0)) {
		return out;
	}
	// (kg, m/s^2 and m: J)
	const double weight = mass_g * 1e-3 * GRAVITY * 1e-2;
	const Lying full = lying(vessel, turn, liquid_cm3, solid_cm3, 1.0, 1);
	out.depth = full.depth;
	out.most = weight * full.depth * 1e-2 / 3.0;
	if (!(energy > 0.0) || !(out.most > 0.0)) {
		return out;
	}
	// its share: with the depth the liquid has under that vortex (a smaller vortex lifts the surface less): the
	// share s with s = cbrt(3 E / (W depth(s))), found by the secant on their difference from the share the full
	// depth gives (Stage 36: three or four searches of how the contents lie, where the fixed point took a dozen)
	const auto asks = [&](double share, bool &ok) {
		const Lying l = lying(vessel, turn, liquid_cm3, solid_cm3, share, 1);
		ok = l.depth > 0.0;
		return ok ? std::min(1.0, chem::portable::cbrt(3.0 * energy / (weight * l.depth * 1e-2))) : share;
	};
	out.share = std::min(1.0, chem::portable::cbrt(energy / out.most));
	bool ok = true;
	double a = out.share, fa = asks(a, ok) - a;
	if (!ok || !(out.share < 1.0)) {
		return out;
	}
	double b = std::min(1.0, a + fa), fb = 0.0;
	for (int pass = 0; pass < 12; ++pass) {
		fb = asks(b, ok) - b;
		if (!ok) {
			break;
		}
		out.share = b;
		if (std::fabs(fb) < 1e-7 || fb == fa) {
			break;
		}
		const double next = std::clamp(b - fb * (b - a) / (fb - fa), 0.0, 1.0);
		a = b;
		fa = fb;
		b = next;
	}
	out.share = std::min(1.0, out.share + (ok ? fb : 0.0));
	return out;
}

// (Stage 1464) by halving: the vortex deepens as its share grows (11 halvings: a share to 5e-4, a few microns of rim)
double depth_share(const glass::Vessel &vessel, double turn, double liquid_cm3, double solid_cm3, double depth_cm) {
	if (!(liquid_cm3 > 0.0) || !(depth_cm > 0.0)) {
		return 0.0;
	}
	const auto over = [&](double share) { return lying(vessel, turn, liquid_cm3, solid_cm3, share, 1).vortex.height > depth_cm; };
	if (!over(1.0)) {
		return 1.0;
	}
	double lo = 0.0, hi = 1.0;
	for (int pass = 0; (1 << pass) < BRIM_HALVINGS; ++pass) {
		const double mid = 0.5 * (lo + hi);
		(over(mid) ? hi : lo) = mid;
	}
	return lo;
}

double rim_share(const glass::Vessel &vessel, double turn, double liquid_cm3, double solid_cm3, double margin_cm) {
	if (!(liquid_cm3 > 0.0)) {
		return 1.0;
	}
	const auto over = [&](double share) {
		const Lying l = lying(vessel, turn, liquid_cm3, solid_cm3, share, 1);
		return l.liquid && l.liquid_level - l.lip_level > -margin_cm;
	};
	if (!over(1.0)) {
		return 1.0;
	}
	if (over(0.0)) {
		return 0.0;
	}
	double lo = 0.0, hi = 1.0;
	for (int pass = 0; (1 << pass) < BRIM_HALVINGS; ++pass) {
		const double mid = 0.5 * (lo + hi);
		(over(mid) ? hi : lo) = mid;
	}
	return lo;
}

namespace {
Lying lying_made(const glass::Vessel &vessel, double turn, double liquid_cm3, double solid_cm3, double vortex, int side, const surface::Liquid &of, double slope, double apex, double level_cm3);
} // namespace

// (What was asked last is kept, on each thread: a vessel held turned over another is asked at every step of the
// lab's clock, 300 of them a frame at 600 times its speed, and each answer is a search of sixty volumes. While
// nothing in the vessel changes the question is the same to the bit, and so is the answer. Stage 33: a pour by
// hand at 600x ran at ten frames a second. Stage 312: the last KEPT, not the last one: the scene is composed a frame
// at a time and asks it of every vessel on the bench in turn, so the last alone was never the one asked, and the
// searches were 44 % of composing ksp's scene (TDD 312).)
Lying lying(const glass::Vessel &vessel, double turn, double liquid_cm3, double solid_cm3, double vortex, int side, const surface::Liquid &of, double slope, double apex, double level_cm3) {
	struct Asked {
		glass::Known vessel; // (Stage 1623: and its serial)
		double turn = 0.0, liquid = 0.0, solid = 0.0, vortex = 0.0, slope = REPOSE, apex = 0.0, level = 0.0;
		int side = 0;
		surface::Liquid of;
		Lying answer;
	};
	thread_local std::array<Asked, KEPT> kept;
	thread_local size_t next = 0;
	for (const Asked &a : kept) {
		if (a.vessel == &vessel && a.turn == turn && a.liquid == liquid_cm3 && a.solid == solid_cm3 && a.vortex == vortex && a.slope == slope && a.apex == apex && a.level == level_cm3 && a.side == side && a.of.length == of.length &&
				a.of.wall_cos == of.wall_cos && a.of.dry_cos == of.dry_cos && a.of.runs == of.runs) { // (Stage 312: and runs, which the answer reads)
			return a.answer;
		}
	}
	Asked &a = kept[next];
	next = (next + 1) % KEPT;
	a.answer = lying_made(vessel, turn, liquid_cm3, solid_cm3, vortex, side, of, slope, apex, level_cm3);
	a.of = of;
	a.slope = slope;
	a.apex = apex;
	a.level = level_cm3;
	a.vessel = &vessel;
	a.turn = turn;
	a.liquid = liquid_cm3;
	a.solid = solid_cm3;
	a.vortex = vortex;
	a.side = side;
	return a.answer;
}

namespace {

// The sediment's lie at a turn (GAME_SPEC §11): its flat section and its pile, from the vessel, its turn and the
// solids' volume alone, whatever liquid or vortex is over it. (Kept apart and the last few kept, Stage 36: a
// vortex's size is found by trying a dozen, each a search of the liquid over the same sediment, and the sediment's
// own search is a thousand sections. The answer is the same to the bit.)
struct Settled {
	bool solid = false;
	double level = 0.0;
	Cone pile;
};
// (Stage 473) `on_level`: `lowest` is a level its sediment's lowest deposits lie flat to (what lies under it is the bulk
// to there), the pile over it
Settled settled_made(const glass::Vessel &vessel, double turn, double solid_cm3, double lowest, double highest, double slope, bool on_level) {
	Settled out;
	const double span = highest - lowest;
	const double bulk = solid_cm3 > 0.0 ? solid_cm3 / PACKING : 0.0;
	if (bulk > 0.0) {
		out.solid = true;
		// for a peak at a level: the flat section under it (the lowest whose pile, at repose, reaches the peak),
		// the pile, and what the two hold
		const auto heap = [&](double peak, double &flat, Cone &pile) {
			const auto short_of = [&](double h) { // whether the steepest pile on the section at h falls short of the peak
				// (Stage 528: a pile no wider than the section falls short wherever one as wide as it does, whatever the
				// section's depth: most of the search's questions, answered before the depth is found)
				bool said = false;
				const Cut c = cut_until(vessel, turn, h, false, [&](double half) { return (peak - h) - slope * half > 0.0; }, said);
				return said || (peak - h) - slope * (c.any ? std::min(c.half, c.deep()) : 0.0) > 0.0;
			};
			const double first = lowest + 1e-6 * span;
			flat = slope > 0.0 ? first : peak; // (level: no pile)
			if (slope > 0.0 && short_of(first)) {
				double lo = first, hi = peak;
				constexpr int N = 24;
				for (int i = 1; i <= N; ++i) {
					const double h = first + (peak - first) * i / N;
					if (!short_of(h)) {
						hi = h;
						break;
					}
					lo = h;
				}
				for (int i = 0; i < 24; ++i) {
					const double mid = 0.5 * (lo + hi);
					(short_of(mid) ? lo : hi) = mid;
				}
				flat = hi;
			}
			const Cut c = cut(vessel, turn, flat);
			pile = Cone{};
			if (c.any && peak > flat) {
				pile.height = peak - flat;
				pile.x = c.mid_x;
				pile.y = c.mid_y;
				// (Stage 473) a pile at its slope, its base no wider than its height over it: a small dose a small steep
				// cone, as a spatula's lies, not one as wide as the floor; clipped by the walls (today's, once it reaches
				// them)
				const double free = slope > 0.0 ? pile.height / slope : 0.0;
				pile.across = slope > 0.0 ? std::min(c.half, free) : c.half;
				pile.deep = slope > 0.0 ? std::min(c.deep(), free) : c.deep();
			}
			return below(vessel, turn, flat) + pile.volume();
		};
		// (the bulk a peak holds, at 32 peaks from the lowest to the highest, kept for the turn: a sediment's peak
		// is then between two of them, and found there by false position with Illinois's guard, to the closeness
		// halving from the whole height came to in forty. Stage 36: while a stirred vessel pours, what lies as
		// sediment changes at every step.)
		constexpr int PEAKS = 32;
		struct Table {
			glass::Known vessel; // (Stage 1623: and its serial)
			double turn = 0.0;
			double slope = REPOSE, lowest = 0.0;
			// (Stage 528: each peak's found when it is first asked: a hand's search asks a tilt once, and a little sediment
			// reads the lowest few)
			std::array<double, PEAKS + 1> bulk{};
			std::array<bool, PEAKS + 1> filled{};
		};
		thread_local std::array<Table, KEPT> tables; // (Stage 312: KEPT)
		thread_local size_t next = 0;
		Table *t = nullptr;
		for (Table &k : tables) {
			if (k.vessel == &vessel && k.turn == turn && k.slope == slope && k.lowest == lowest) {
				t = &k;
			}
		}
		double flat = lowest;
		Cone pile;
		if (t == nullptr) {
			Table &k = tables[next];
			next = (next + 1) % tables.size();
			k.vessel = &vessel;
			k.turn = turn;
			k.slope = slope;
			k.lowest = lowest;
			k.filled.fill(false);
			t = &k;
		}
		const auto at_peak = [&](int i) {
			const size_t n = static_cast<size_t>(i);
			if (!t->filled[n]) {
				t->bulk[n] = i == 0 ? (on_level ? below(vessel, turn, lowest) : 0.0) : heap(lowest + span * i / PEAKS, flat, pile);
				t->filled[n] = true;
			}
			return t->bulk[n];
		};
		double lo = lowest, hi = highest;
		if (at_peak(PEAKS) <= bulk) {
			lo = hi; // more than the vessel holds: it is full of it
		} else {
			int i = 0;
			while (i < PEAKS - 1 && at_peak(i + 1) < bulk) {
				++i;
			}
			lo = lowest + span * i / PEAKS;
			hi = lowest + span * (i + 1) / PEAKS;
			double f_lo = at_peak(i) - bulk, f_hi = at_peak(i + 1) - bulk;
			int last = 0;
			for (int k = 0; k < 60 && hi - lo > 1e-9 * span; ++k) {
				double mid = f_hi != f_lo ? hi - f_hi * (hi - lo) / (f_hi - f_lo) : 0.5 * (lo + hi);
				if (!(mid > lo && mid < hi) || k % 8 == 7) {
					mid = 0.5 * (lo + hi);
				}
				const double f_mid = heap(mid, flat, pile) - bulk;
				if (f_mid < 0.0) {
					lo = mid;
					f_lo = f_mid;
					f_hi = last == -1 ? 0.5 * f_hi : f_hi;
					last = -1;
				} else {
					hi = mid;
					f_hi = f_mid;
					f_lo = last == 1 ? 0.5 * f_lo : f_lo;
					last = 1;
				}
			}
		}
		heap(0.5 * (lo + hi), flat, pile);
		out.level = flat;
		out.pile = pile;
	} else {
		out.level = lowest;
	}
	return out;
}
Settled settled(const glass::Vessel &vessel, double turn, double solid_cm3, double lowest, double highest, double slope, double level_cm3) {
	struct Asked {
		glass::Known vessel; // (Stage 1623: and its serial)
		double turn = 0.0, solid = 0.0, slope = REPOSE, level = 0.0;
		Settled answer;
	};
	thread_local std::array<Asked, KEPT> kept; // (Stage 312: KEPT)
	thread_local size_t next = 0;
	for (const Asked &a : kept) {
		if (a.vessel == &vessel && a.turn == turn && a.solid == solid_cm3 && a.slope == slope && a.level == level_cm3) {
			return a.answer;
		}
	}
	Asked &a = kept[next];
	next = (next + 1) % kept.size();
	a.vessel = &vessel;
	a.turn = turn;
	a.solid = solid_cm3;
	a.slope = slope;
	a.level = level_cm3;
	const double level = std::min(level_cm3, solid_cm3);
	if (level > 0.0 && slope > 0.0 && level < solid_cm3) {
		// (Stage 473) its lowest deposits level (a sludge's rain, a pile buried): the height the floor holds their bulk to,
		// then the rest a heap on it
		const double bulk = level / PACKING;
		double lo = lowest, hi = highest;
		for (int i = 0; i < 48 && hi - lo > 1e-12 * (highest - lowest); ++i) {
			const double mid = 0.5 * (lo + hi);
			(below(vessel, turn, mid) < bulk ? lo : hi) = mid;
		}
		a.answer = settled_made(vessel, turn, solid_cm3, 0.5 * (lo + hi), highest, slope, true);
	} else {
		a.answer = settled_made(vessel, turn, solid_cm3, lowest, highest, level >= solid_cm3 && level > 0.0 ? 0.0 : slope, false);
	}
	return a.answer;
}

Lying lying_made(const glass::Vessel &vessel, double turn, double liquid_cm3, double solid_cm3, double vortex, int side, const surface::Liquid &of, double slope, double apex, double level_cm3) {
	Lying l;
	const Frame f = frame(turn);
	l.turn = turn;
	l.up_x = f.up_x();
	l.up_y = f.up_y();
	reach(vessel, f, l.lowest, l.highest);
	const double span = l.highest - l.lowest;
	const glass::Point inner = brim_inner(vessel), outer = brim_outer(vessel);
	const double sense = side < 0 ? -1.0 : 1.0;
	l.lip_x = sense * inner.r;
	l.lip_y = inner.y;
	l.tip_x = sense * outer.r;
	l.tip_y = outer.y;
	l.lip_level = f.level(l.lip_x, l.lip_y);

	// ---- the sediment: as peaked as the angle of repose allows; its peak's height is what holds its bulk
	const Settled sediment = settled(vessel, turn, solid_cm3, l.lowest, l.highest, slope, level_cm3);
	l.solid = sediment.solid;
	l.solid_level = sediment.level;
	l.pile = sediment.pile;
	if (l.solid && apex != 0.0 && l.pile.height > 0.0) {
		// (Stage 473) its apex where its grains arrived: along the level's line, `apex` of the room its base leaves it
		// between the walls (-1 toward the line's start, 1 its end), so its base stays within them
		const Cut c = cut(vessel, turn, l.solid_level);
		const double room = std::max(c.half - l.pile.across, 0.0), u = std::clamp(apex, -1.0, 1.0);
		if (c.any && c.half > 0.0 && room > 0.0) {
			const double dx = (c.x1 - c.x0) / (2.0 * c.half), dy = (c.y1 - c.y0) / (2.0 * c.half);
			l.pile.x += u * room * dx;
			l.pile.y += u * room * dy;
		}
	}
	l.solid_head = l.solid ? l.solid_level - l.lip_level : -span;

	// ---- the liquid: its level is where the inside under it, less the powder under it and less the vortex,
	// holds it
	if (liquid_cm3 > 0.0) {
		l.liquid = true;
		const double share = std::min(std::max(vortex, 0.0), 1.0);
		Cut asked; // the level's cut last asked
		const auto vortex_at = [&](double level, Cone &cone, double &area, double &depth) {
			const Cut c = cut(vessel, turn, level);
			asked = c;
			area = c.area;
			depth = depth_under(vessel, l, c, level);
			cone = Cone{};
			if (c.any && share > 0.0) {
				cone.height = share * depth;
				cone.x = c.mid_x;
				cone.y = c.mid_y;
				cone.across = share * c.half;
				cone.deep = share * c.deep();
			}
			return cone.volume();
		};
		// (Stage 215, Stage 226, GAME_SPEC §11, One shape at any turn) A liquid with a length, nothing lying on the floor:
		// one shape at every amount and every turn. Its edge's two feet are gone as far along the glass each way from where
		// the liquid starts (footing_of), as far as the shape then holds the liquid; its middle is level, halfway between
		// the two feet's. A drop, a pool, the level surface with its meniscus and a tube's cap are places of the one path,
		// upright or turned; nothing switches.
		//
		// What it holds: the inside under the plane through its two feet (its sole), the footprint's prism from the sole up
		// to the middle (less than nothing where the sole stands over it), what the edge adds over the footprint, less the
		// vortex. The footprint: an ellipse on the level, as long as the feet are apart along the level's line, as deep
		// into the depth as the vessel is round about the feet's middle but no deeper than the feet are apart.
		if (of.length > 0.0 && !l.solid && rims_of(vessel).size() >= 2) {
			const Footing &footing = footing_of(vessel, turn, of);
			const Section &sec = section_of(vessel);
			const int lip_side = side < 0 ? 0 : 1;
			const double lip_most = std::max(surface::puddle(of), of.length);
			struct Lay {
				Foot foot[2];
				double middle = 0.0, half = 0.0, deep = 0.0, mid_x = 0.0, mid_y = 0.0, mid_level = 0.0, sole_turn = 0.0, sole_level = 0.0;
				surface::Arc lo, hi;
				Cone vortex;
				double area = 0.0, depth = 0.0, whirled = 0.0;
			};
			const auto lay_at = [&](double ask, Lay &lay) {
				for (int w = 0; w < 2; ++w) {
					lay.foot[w] = foot_at(footing.side[static_cast<size_t>(w)], ask);
				}
				const Foot &a = lay.foot[0], &b = lay.foot[1];
				lay.middle = 0.5 * (a.middle + b.middle);
				// each edge from the middle to its foot; at the brim (as it turns over it, and past the path's end), no deeper
				// than a lip lets it stand (Stage 172: deeper, it runs as deep as it stands), and at a lip a stream runs over,
				// not down to it. Short of the brim, the bound eases off by as far as the foot is from it along the glass, so
				// a foot sliding up to the brim meets it with no step (Stage 226)
				surface::Arc edge[2];
				// (how far along the loop a place is from a brim)
				const auto from_brim = [&](double s, double brim) {
					const double r = std::fmod(std::fmod(s - brim, footing.loop) + footing.loop, footing.loop);
					return std::min(r, footing.loop - r);
				};
				for (int w = 0; w < 2; ++w) {
					const Foot &ft = lay.foot[w];
					double z = ft.level - lay.middle;
					const double to_lip = from_brim(ft.s, lip_side == 1 ? footing.brim_hi : footing.brim_lo);
					const double short_of = std::min(to_lip, from_brim(ft.s, lip_side == 1 ? footing.brim_lo : footing.brim_hi));
					z = std::max(z, -lip_most - short_of);
					if (of.runs) {
						z = std::max(z, -to_lip);
					}
					edge[w] = surface::Arc{ z, std::max(ft.edge.width, std::fabs(z)) };
				}
				// the footprint, on the level's line from one foot to the other
				const double line_a = a.x * f.c + a.y * f.s, line_b = b.x * f.c + b.y * f.s;
				const bool turned_round = line_b < line_a;
				lay.lo = turned_round ? edge[1] : edge[0];
				lay.hi = turned_round ? edge[0] : edge[1];
				lay.half = 0.5 * std::fabs(line_b - line_a);
				lay.mid_x = 0.5 * (a.x + b.x);
				lay.mid_y = 0.5 * (a.y + b.y);
				lay.mid_level = 0.5 * (a.level + b.level);
				// (the feet's middle is on the loop, between the floor and the brim: at the brim, the system's trig may put it
				// a hair over the section's top, where the section has no radius)
				const double apart = chem::portable::hypot(b.x - a.x, b.y - a.y), round = sec.at(std::clamp(lay.mid_y, sec.floor, sec.height));
				lay.deep = std::min(0.5 * apart, std::sqrt(std::max(round * round - lay.mid_x * lay.mid_x, 0.0)));
				// the sole: the plane through the two feet's middle, level where they meet and turning to the line through
				// them as they part by a capillary length (Stage 226: where the liquid starts at a corner or a flared lip,
				// the glass's own line there cuts through the vessel), its under side the one the glass they have wetted
				// lies on (a vessel on its side, its feet at the two sides of its mouth: the inside, whichever way the mouth
				// faces); where that says nothing, the room's
				double dx = 0.0, dy = 0.0;
				{
					const double chord_x = apart > 1e-12 ? (b.x - a.x) / apart : footing.dir_x, chord_y = apart > 1e-12 ? (b.y - a.y) / apart : footing.dir_y;
					const double along = chord_x * f.c + chord_y * f.s >= 0.0 ? 1.0 : -1.0;
					const double parted = apart * apart / (apart * apart + of.length * of.length);
					dx = chord_x * parted + along * f.c * (1.0 - parted);
					dy = chord_y * parted + along * f.s * (1.0 - parted);
					const double norm = chem::portable::hypot(dx, dy);
					dx = norm > 0.0 ? dx / norm : chord_x;
					dy = norm > 0.0 ? dy / norm : chord_y;
				}
				double wetted = 0.0, reach = 0.0;
				for (int w = 0; w < 2; ++w) {
					const std::vector<Hold> &hs = footing.side[static_cast<size_t>(w)];
					for (size_t k = 0; k <= lay.foot[w].wet && k < hs.size(); ++k) {
						const double by = dx * (hs[k].y - lay.mid_y) - dy * (hs[k].x - lay.mid_x);
						wetted += by;
						reach = std::max(reach, std::fabs(by));
					}
				}
				// (the room's under side is the liquid's but where the sole stands nearly upright, its feet one over the other)
				const bool upright_sole = std::fabs(dy * f.s + dx * f.c) < 0.3 && apart > of.length;
				if (upright_sole && std::fabs(wetted) > 1e-9 * (reach + 1.0) ? wetted > 0.0 : dy * f.s + dx * f.c < 0.0) {
					dx = -dx;
					dy = -dy;
				}
				lay.sole_turn = chem::portable::atan2(dy, dx);
				lay.sole_level = frame(lay.sole_turn).level(lay.mid_x, lay.mid_y);
				lay.whirled = 0.0;
				lay.vortex = Cone{};
				if (share > 0.0) {
					// a vortex hangs from the middle as from a level surface's, no wider than the footprint
					vortex_at(lay.middle, lay.vortex, lay.area, lay.depth);
					lay.vortex.across = std::min(lay.vortex.across, share * lay.half);
					lay.vortex.deep = std::min(lay.vortex.deep, share * lay.deep);
					lay.whirled = lay.vortex.volume();
				}
				return below(vessel, lay.sole_turn, lay.sole_level) + PI * lay.half * lay.deep * (lay.middle - lay.mid_level) +
						surface::band(lay.lo, lay.hi, lay.half, lay.deep) - lay.whirled;
			};
			// how far the feet go: from where it starts (nothing held), on by twice as far each time until it holds more than
			// there is (over a mouth that leans over it, the middle rises a thousand times as fast as the feet go: past
			// where they meet, more than any vessel holds)
			Lay lay;
			double lo = std::max(footing.side[0].front().ask, footing.side[1].front().ask);
			const double most = std::max(footing.side[0].back().ask, footing.side[1].back().ask) + span + 1.0;
			// (what lies under the sole where it starts is not the liquid's: glass past it held lower, a flared brim under
			// a wall the vessel lies on; taken off at every amount, so a little is a little. Upright, nothing.)
			const double start = lay_at(lo, lay);
			const auto holds_at = [&](double ask) { return lay_at(ask, lay) - start; };
			const double origin = lo;
			double reach = span + 1.0, f_lo = -liquid_cm3;
			double hi = std::min(origin + reach, most);
			while (hi < most && !(holds_at(hi) > liquid_cm3)) {
				lo = hi;
				f_lo = holds_at(lo) - liquid_cm3;
				reach *= 2.0;
				hi = std::min(origin + reach, most);
			}
			if (holds_at(hi) > liquid_cm3) {
				// (by false position with Illinois's guard, a halving now and then)
				double f_hi = holds_at(hi) - liquid_cm3;
				int kept_side = 0;
				for (int i = 0; i < 100 && hi - lo > 1e-13 * (span + 1.0); ++i) {
					double m = f_hi != f_lo ? hi - f_hi * (hi - lo) / (f_hi - f_lo) : 0.5 * (lo + hi);
					if (!(m > lo && m < hi) || i % 8 == 7) {
						m = 0.5 * (lo + hi);
					}
					const double fm = holds_at(m) - liquid_cm3;
					if (fm < 0.0) {
						lo = m;
						f_lo = fm;
						f_hi = kept_side == -1 ? 0.5 * f_hi : f_hi;
						kept_side = -1;
					} else {
						hi = m;
						f_hi = fm;
						f_lo = kept_side == 1 ? 0.5 * f_lo : f_lo;
						kept_side = 1;
					}
				}
				lay_at(0.5 * (lo + hi), lay);
			}
			l.sliding = true;
			l.liquid_level = lay.middle;
			// (the footprint's middle, on the level)
			l.foot_x = lay.mid_x + (lay.middle - lay.mid_level) * f.up_x();
			l.foot_y = lay.mid_y + (lay.middle - lay.mid_level) * f.up_y();
			l.foot_across = lay.half;
			l.foot_deep = lay.deep;
			l.edge_lo = lay.lo;
			l.edge_hi = lay.hi;
			l.sole_turn = lay.sole_turn;
			l.sole_level = lay.sole_level;
			l.sole_middle = lay.mid_level;
			l.sole_less = start;
			l.pooled = std::max(lay.lo.height, lay.hi.height) < 0.0;
			l.vortex = lay.vortex;
			{
				Cone cone;
				vortex_at(lay.middle, cone, l.surface_area, l.depth);
			}
			if (l.pooled) {
				// (what it shows to the room is its footprint; under its middle it is as deep as the middle stands)
				l.surface_area = PI * lay.half * lay.deep;
				l.depth = std::max(lay.middle - l.lowest, 0.0);
			}
			l.head = l.liquid_level - l.lip_level;
			return l;
		}
		// (Stage 165) the surface's edge at a level: the wall's arcs at the two ends of its line, no higher than the
		// glass and no lower than half the liquid's depth, holding half the liquid at most. What it adds under the
		// surface.
		bool edged = false;
		surface::Arc wall_lo, wall_hi;
		// (Stage 172) At the end of the level's line that is the pouring lip's, a turned vessel's liquid stands over
		// the lip as over a floor's edge: its edge goes down to the lip from what it stands over it, in the
		// proportions of a puddle's (`lip_wide`: its width for a height of one), by no more than a puddle's
		// thickness or a capillary length (`lip_most`: over a lip it stands deeper than that it runs as deep as it
		// stands, and its surface does not come down to the lip); under the lip, it climbs no higher than the lip.
		bool lipped = false, lip_hi = true;
		double lip_wide = 1.0, lip_most = 0.0;
		const auto edge_at = [&](double level, double depth, const Cut &c, surface::Arc &e_lo, surface::Arc &e_hi) {
			e_lo = wall_lo;
			e_hi = wall_hi;
			if (lipped) {
				surface::Arc &at_lip = lip_hi ? e_hi : e_lo;
				const double over_lip = level - l.lip_level;
				if (over_lip > 0.0) {
					const double down_by = of.runs ? 0.0 : std::min(over_lip, lip_most);
					at_lip = surface::Arc{ -down_by, lip_wide * down_by };
				} else if (at_lip.height > -over_lip) {
					const double by = -over_lip / at_lip.height;
					at_lip.height *= by;
					at_lip.width *= by;
				}
			}
			const double up = std::max(l.highest - level, 0.0), down = 0.5 * depth;
			for (surface::Arc *a : { &e_lo, &e_hi }) {
				const double most = a->height > 0.0 ? up : down;
				if (std::fabs(a->height) > most) {
					const double by = most / std::fabs(a->height);
					a->height *= by;
					a->width *= by;
				}
			}
			if (!c.any) {
				return 0.0;
			}
			double adds = surface::band(e_lo, e_hi, c.half, c.deep());
			if (adds > 0.5 * liquid_cm3) {
				const double by = std::sqrt(0.5 * liquid_cm3 / adds);
				for (surface::Arc *a : { &e_lo, &e_hi }) {
					a->height *= by;
					a->width *= by;
				}
				adds = surface::band(e_lo, e_hi, c.half, c.deep());
			}
			return adds;
		};
		const auto holds = [&](double level) {
			Cone cone;
			double area, depth;
			double held = below(vessel, turn, level) - PACKING * bulk_under(vessel, l, level) - vortex_at(level, cone, area, depth);
			if (edged) {
				surface::Arc e_lo, e_hi;
				held += edge_at(level, depth, asked, e_lo, e_hi);
			}
			return held;
		};
		const auto settle = [&] {
		double lo = l.lowest, hi = l.highest;
		if (holds(hi) <= liquid_cm3) {
			lo = hi;
		}
		// (by false position with Illinois's guard, to the same closeness as halving came to: what it holds rises
		// smoothly with the level, and some ten volumes find it where halving took forty. Stage 33: a pour by
		// hand asks at every step of the lab's clock.)
		if (hi > lo) {
			double f_lo = holds(lo) - liquid_cm3, f_hi = holds(hi) - liquid_cm3;
			int last = 0;
			for (int i = 0; i < 80 && hi - lo > 1e-12 * span; ++i) {
				double mid = f_hi != f_lo ? hi - f_hi * (hi - lo) / (f_hi - f_lo) : 0.5 * (lo + hi);
				if (!(mid > lo && mid < hi) || i % 8 == 7) {
					mid = 0.5 * (lo + hi); // (and a halving now and then, where the curve has a corner)
				}
				const double f_mid = holds(mid) - liquid_cm3;
				if (f_mid < 0.0) {
					lo = mid;
					f_lo = f_mid;
					f_hi = last == -1 ? 0.5 * f_hi : f_hi;
					last = -1;
				} else {
					hi = mid;
					f_hi = f_mid;
					f_lo = last == 1 ? 0.5 * f_lo : f_lo;
					last = 1;
				}
			}
		}
		return 0.5 * (lo + hi);
		};
		l.liquid_level = settle();
		if (of.length > 0.0) {
			// the glass's slope at each end of the level's line, through the liquid: over the edge's reach up the
			// glass (down it, for a liquid that does not wet it)
			double slope_lo = 0.5 * PI, slope_hi = 0.5 * PI;
			const Cut here = cut(vessel, turn, l.liquid_level);
			if (here.any) {
				const double way = of.wall_cos >= 0.0 ? 1.0 : -1.0;
				const auto along = [&](double x, double y) { return x * f.c + y * f.s; };
				for (double reach = 1.5 * of.length; reach > 1e-3 * of.length; reach *= 0.5) {
					const Cut there = cut(vessel, turn, l.liquid_level + way * reach);
					if (!there.any) {
						continue;
					}
					slope_hi = chem::portable::atan2(reach, (along(there.x1, there.y1) - along(here.x1, here.y1)) * way);
					slope_lo = chem::portable::atan2(reach, -(along(there.x0, there.y0) - along(here.x0, here.y0)) * way);
					break;
				}
				wall_lo = surface::arc(of.length, slope_lo, of.wall_cos, here.half);
				wall_hi = surface::arc(of.length, slope_hi, of.wall_cos, here.half);
				if (std::fabs(f.s) >= 1e-12) { // (Stage 172) turned: which end is the lip's
					lipped = true;
					lip_hi = chem::portable::hypot(here.x1 - l.lip_x, here.y1 - l.lip_y) <= chem::portable::hypot(here.x0 - l.lip_x, here.y0 - l.lip_y);
					const surface::Arc floor_edge = surface::arc(of.length, 0.0, of.dry_cos, 1e9);
					lip_wide = floor_edge.height < 0.0 ? floor_edge.width / -floor_edge.height : 1.0;
					lip_most = std::max(surface::puddle(of), of.length);
				}
			}
			edged = true;
			l.liquid_level = settle();
		}
		vortex_at(l.liquid_level, l.vortex, l.surface_area, l.depth);
		if (edged) {
			edge_at(l.liquid_level, l.depth, asked, l.wall_lo, l.wall_hi);
			l.edge_lo = l.wall_lo;
			l.edge_hi = l.wall_hi;
			l.foot_x = asked.mid_x;
			l.foot_y = asked.mid_y;
			l.foot_across = asked.any ? asked.half : 0.0;
			l.foot_deep = asked.any ? asked.deep() : 0.0;
		}
	} else {
		l.liquid_level = l.lowest;
	}
	l.head = l.liquid ? l.liquid_level - l.lip_level : -span;
	return l;
}

} // namespace

std::string check_H1(const glass::Vessel &vessel, const Lying &l, double liquid_cm3, double solid_cm3) {
	char buffer[240];
	const double whole = vessel.capacity();
	if (l.solid) {
		const double holds = below(vessel, l.turn, l.solid_level) + l.pile.volume(), bulk = solid_cm3 / PACKING;
		if (std::fabs(holds - std::min(bulk, whole)) > 1e-4 * whole) {
			std::snprintf(buffer, sizeof buffer, "H1: the sediment's flat section and pile hold %.6f cm3, its bulk is %.6f", holds, bulk);
			return buffer;
		}
	}
	if (l.liquid && l.sliding) {
		// (Stage 215, Stage 226) its edge's feet on the glass: the inside under its sole, the footprint's prism from the
		// sole to the middle, what the edge adds over the footprint, less the vortex
		const double holds = below(vessel, l.sole_turn, l.sole_level) + PI * l.foot_across * l.foot_deep * (l.liquid_level - l.sole_middle) +
				surface::band(l.edge_lo, l.edge_hi, l.foot_across, l.foot_deep) - l.vortex.volume() - l.sole_less;
		// (more than the vessel holds, its edge over the brim at the path's end: what runs over is the spill's)
		if (std::fabs(holds - liquid_cm3) > 1e-4 * whole && !(liquid_cm3 >= whole && holds < liquid_cm3)) {
			std::snprintf(buffer, sizeof buffer, "H1: a surface slid to its foot holds %.6f cm3, and is %.6f", holds, liquid_cm3);
			return buffer;
		}
	} else if (l.liquid) {
		const double under = below(vessel, l.turn, l.liquid_level);
		const double holds = under - PACKING * bulk_under(vessel, l, l.liquid_level) - l.vortex.volume() + surface::band(l.edge_lo, l.edge_hi, l.foot_across, l.foot_deep);
		if (std::fabs(holds - liquid_cm3) > 1e-4 * whole && under < whole * (1.0 - 1e-9)) {
			std::snprintf(buffer, sizeof buffer, "H1: under its surface the liquid has room for %.6f cm3, and is %.6f", holds, liquid_cm3);
			return buffer;
		}
	}
	return "";
}

std::string check_H2(const Lying &l) {
	char buffer[240];
	if (l.solid && l.pile.height > REPOSE * std::min(l.pile.across, l.pile.deep) * (1.0 + 1e-6) + 1e-9) {
		std::snprintf(buffer, sizeof buffer, "H2: a pile %.6f cm high stands on a base %.6f by %.6f cm: steeper than the angle of repose", l.pile.height, l.pile.across, l.pile.deep);
		return buffer;
	}
	if (l.pile.height < 0.0 || l.vortex.height < 0.0) {
		return "H2: a cone of less than no height";
	}
	if (l.liquid && l.vortex.height > l.depth * (1.0 + 1e-9) + 1e-12) {
		std::snprintf(buffer, sizeof buffer, "H2: a vortex %.6f cm deep in %.6f cm of liquid", l.vortex.height, l.depth);
		return buffer;
	}
	if (l.liquid && l.surface_area > 0.0 && l.vortex.base_area() > l.surface_area * (1.0 + 1e-6)) {
		std::snprintf(buffer, sizeof buffer, "H2: a vortex %.6f cm2 wide in a surface of %.6f cm2", l.vortex.base_area(), l.surface_area);
		return buffer;
	}
	return "";
}

} // namespace lab::contents
