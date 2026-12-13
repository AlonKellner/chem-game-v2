// A vessel's print as strokes (GAME_SPEC §12.3, "A vessel's print"; Stage 345): lab/optics_print.hpp.
#include "lab/optics_print.hpp"

#include "chem/math.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <string>

namespace lab::print {

namespace {

// The digits as polylines in a box 0.6 wide and 1 tall, y up (a plain sans of strokes, as an enamel print's numbers
// are): each a list of points, a break (-1, -1) between lines
constexpr double BREAK = -1.0;
struct Point {
	double x, y;
};
const std::vector<Point> &glyph(int digit) {
	static const std::vector<Point> glyphs[10] = {
		{ { 0.15, 0.0 }, { 0.45, 0.0 }, { 0.6, 0.15 }, { 0.6, 0.85 }, { 0.45, 1.0 }, { 0.15, 1.0 }, { 0.0, 0.85 }, { 0.0, 0.15 }, { 0.15, 0.0 } },
		{ { 0.1, 0.8 }, { 0.32, 1.0 }, { 0.32, 0.0 }, { BREAK, BREAK }, { 0.1, 0.0 }, { 0.54, 0.0 } },
		{ { 0.0, 0.82 }, { 0.15, 1.0 }, { 0.45, 1.0 }, { 0.6, 0.82 }, { 0.6, 0.62 }, { 0.0, 0.0 }, { 0.6, 0.0 } },
		{ { 0.0, 0.85 }, { 0.15, 1.0 }, { 0.45, 1.0 }, { 0.6, 0.85 }, { 0.6, 0.66 }, { 0.45, 0.53 }, { 0.2, 0.53 }, { BREAK, BREAK }, { 0.45, 0.53 }, { 0.6, 0.4 }, { 0.6, 0.15 }, { 0.45, 0.0 }, { 0.15, 0.0 }, { 0.0, 0.15 } },
		{ { 0.46, 0.0 }, { 0.46, 1.0 }, { 0.0, 0.32 }, { 0.6, 0.32 } },
		{ { 0.58, 1.0 }, { 0.06, 1.0 }, { 0.02, 0.56 }, { 0.42, 0.6 }, { 0.6, 0.42 }, { 0.6, 0.15 }, { 0.45, 0.0 }, { 0.12, 0.0 }, { 0.0, 0.12 } },
		{ { 0.55, 1.0 }, { 0.28, 1.0 }, { 0.0, 0.7 }, { 0.0, 0.15 }, { 0.15, 0.0 }, { 0.45, 0.0 }, { 0.6, 0.15 }, { 0.6, 0.42 }, { 0.45, 0.57 }, { 0.12, 0.57 }, { 0.0, 0.45 } },
		{ { 0.0, 1.0 }, { 0.6, 1.0 }, { 0.2, 0.0 } },
		{ { 0.14, 0.55 }, { 0.04, 0.66 }, { 0.04, 0.88 }, { 0.16, 1.0 }, { 0.44, 1.0 }, { 0.56, 0.88 }, { 0.56, 0.66 }, { 0.46, 0.55 }, { 0.14, 0.55 }, { 0.0, 0.41 }, { 0.0, 0.13 }, { 0.13, 0.0 }, { 0.47, 0.0 }, { 0.6, 0.13 }, { 0.6, 0.41 }, { 0.46, 0.55 } },
		{ { 0.05, 0.0 }, { 0.32, 0.0 }, { 0.6, 0.3 }, { 0.6, 0.85 }, { 0.45, 1.0 }, { 0.15, 1.0 }, { 0.0, 0.85 }, { 0.0, 0.58 }, { 0.15, 0.43 }, { 0.48, 0.43 }, { 0.6, 0.55 } },
	};
	return glyphs[std::clamp(digit, 0, 9)];
}

constexpr double ADVANCE = 0.8, GAP = 0.35; // (a digit's step, and the gap after its line, in digit heights: a digit is 0.6 wide)

} // namespace

void number(std::vector<Stroke> &out, double value, double x, double y, double height, double half) {
	const std::string digits = std::to_string(static_cast<long long>(std::floor(value + 0.5)));
	for (size_t k = 0; k < digits.size(); ++k) {
		const std::vector<Point> &g = glyph(digits[k] - '0');
		const double left = x + static_cast<double>(k) * ADVANCE * height;
		for (size_t i = 1; i < g.size(); ++i) {
			if (g[i - 1].x == BREAK || g[i].x == BREAK) {
				continue;
			}
			out.push_back(Stroke{ left + g[i - 1].x * height, y + g[i - 1].y * height, left + g[i].x * height, y + g[i].y * height, half });
		}
	}
}

namespace {
std::atomic<int64_t> made{ 0 };
} // namespace

int64_t strokes_made() {
	return made.load(std::memory_order_relaxed);
}

std::vector<Stroke> strokes(const glass::Vessel &g, double scale) {
	made.fetch_add(1, std::memory_order_relaxed);
	std::vector<Stroke> out;
	const glass::Vessel::Print &p = g.print;
	if (g.marks.empty() || p.ink.empty() || !(scale > 0.0)) {
		return out;
	}
	const double half = 0.5 * p.line, off = 1.0 / scale - 1.0;
	// a place on the outside's arc, `s` cm round from the middle facing the eye, at height y: where the eye sees it
	// across (a stroke past a quarter turn round is not seen: its end is drawn at the edge)
	const auto across = [&](double s, double y) {
		const double r = std::max(g.radius_outside(y), 1e-6);
		return r * chem::portable::sin(std::clamp(s / r, -0.5 * M_PI, 0.5 * M_PI));
	};
	const auto put = [&](double s0, double y0, double s1, double y1, double h) {
		out.push_back(Stroke{ across(s0, y0), y0, across(s1, y1), y1, h });
	};
	const double left = -0.5 * (p.ring ? 0.0 : p.label);
	for (const glass::Vessel::Mark &m : g.marks) {
		const double y = m.y + m.slope * off;
		if (p.ring) {
			// a ring round it at its mark: seen as a line across its whole width
			const double r = g.radius_outside(y);
			out.push_back(Stroke{ -r, y, r, y, half });
			continue;
		}
		const double length = m.rank >= 2 ? p.label : m.rank == 1 ? p.major : p.minor;
		put(left, y, left + length, y, half);
		if (m.label >= 0.0 && p.digit > 0.0) {
			// its number after its line, as tall as the print's digits, its middle on the line (each stroke's ends on the arc)
			std::vector<Stroke> flat;
			number(flat, m.label, left + length + GAP * p.digit, y - 0.5 * p.digit, p.digit, 0.5 * p.line);
			for (const Stroke &s : flat) {
				put(s.x0, s.y0, s.x1, s.y1, s.half);
			}
		}
	}
	return out;
}

namespace {
// a site's numbers in [0, 1): its piece's seed, the ring's and the site's index hashed (splitmix64), `n` the number asked for
double unit(uint64_t seed, uint64_t ring, uint64_t site, uint64_t n) {
	uint64_t z = seed ^ (ring * 0x9E3779B97F4A7C15ull) ^ (site * 0xBF58476D1CE4E5B9ull) ^ (n * 0x94D049BB133111EBull);
	z += 0x9E3779B97F4A7C15ull;
	z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
	z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
	z ^= z >> 31;
	return static_cast<double>(z >> 11) * 0x1.0p-53;
}
} // namespace

uint64_t seed_of(std::string_view id) {
	uint64_t h = 14695981039346656037ull;
	for (const char c : id) {
		h = (h ^ static_cast<unsigned char>(c)) * 1099511628211ull;
	}
	return h;
}

std::vector<Stroke> deposit(const glass::Vessel &g, const std::vector<walls::Ring> &rings, const std::vector<Coat> &coats, uint64_t seed) {
	std::vector<Stroke> out;
	for (const Coat &c : coats) {
		if (c.ring >= rings.size() || !(c.cm3 > 0.0)) {
			continue;
		}
		const walls::Ring &r = rings[c.ring];
		// its share covered
		const double area = std::max(c.outside ? r.outside_cm2 : r.inside_cm2, 1e-6);
		const double share = 1.0 - chem::portable::exp(-c.cm3 / (area * COAT_CM));
		const double from = r.floor ? 0.0 : r.from, to = std::max(r.to, from + 1e-6), tall = to - from;
		const auto radius = [&](double y) { return std::max(c.outside ? g.radius_outside(y) : g.radius_inside(y), 0.0); };
		const double wide = 2.0 * radius(0.5 * (from + to));
		// the ring's sites: as many as its face as seen holds (its geometry's alone: fixed as it is covered), each in its
		// own slice of the ring's height (no slice of the height holds more than its share)
		const size_t n = static_cast<size_t>(std::ceil(std::min(SITES_CM2 * wide, SITES_CM) * tall));
		if (c.liquid) {
			// (Stage 441) its drops: a patch of mist at each site, then fewer, larger beads
			const double h = c.cm3 / area, eps = walls::dew_coverage(c.cos_theta);
			const double covered = eps * (1.0 - chem::portable::exp(-h / DEW_FILM_CM));
			if (!(eps > 0.0) || !(covered > 0.0) || n == 0) {
				continue;
			}
			const double mean = walls::dew_radius_m(h * 0.01, c.cos_theta) * 100.0 * eps / covered; // R, cm
			const double sites = static_cast<double>(n) / (M_PI * std::max(0.5 * wide, 1e-6) * tall); // S: on the half facing the eye
			const double rho0 = std::sqrt(eps / (M_PI * sites));
			const double stop = (DEW_STOP_BEAD + (DEW_STOP_MIST - DEW_STOP_BEAD) * DEW_MIST_CM / (DEW_MIST_CM + mean)) * covered / eps;
			const double kept = mean > rho0 ? (rho0 / mean) * (rho0 / mean) : 1.0;
			for (size_t j = 0; j < n; ++j) {
				const double grown = std::clamp((kept - (1.0 - DEW_FADE) * unit(seed, c.ring, j, 0)) / (DEW_FADE * kept), 0.0, 1.0);
				const double y = from + (static_cast<double>(j) + unit(seed, c.ring, j, 1)) / static_cast<double>(n) * tall;
				const double rad = radius(y), drop = std::min(std::max(mean, rho0) * grown, rad); // (none wider than its glass there)
				if (!(drop > 0.0)) {
					continue;
				}
				const double x = std::clamp(rad * chem::portable::sin((unit(seed, c.ring, j, 2) - 0.5) * M_PI), drop - rad, rad - drop);
				out.push_back(Stroke{ x, y, x, y, drop, 1.0 - stop * grown });
			}
			continue;
		}
		for (size_t j = 0; j < n; ++j) {
			const double s = (1.0 - GROWN) * unit(seed, c.ring, j, 0); // its share to come at: each full grown at a share of 1
			if (s >= share) {
				continue;
			}
			const double y = from + (static_cast<double>(j) + unit(seed, c.ring, j, 1)) / static_cast<double>(n) * tall;
			const double rad = radius(y);
			if (!(rad > 0.0)) {
				continue;
			}
			// where on the half facing the eye (a place round the arc, seen foreshortened), its needle's way; it grows from
			// nothing, as long and as wide as the share past its own
			const double x = rad * chem::portable::sin((unit(seed, c.ring, j, 2) - 0.5) * M_PI);
			const double way = unit(seed, c.ring, j, 3) * M_PI;
			const double grown = std::min(1.0, (share - s) / GROWN);
			const double dx = 0.5 * NEEDLE_CM * grown * chem::portable::cos(way), dy = 0.5 * NEEDLE_CM * grown * chem::portable::sin(way);
			out.push_back(Stroke{ std::clamp(x - dx, -rad, rad), y - dy, std::clamp(x + dx, -rad, rad), y + dy, NEEDLE_HALF_CM * grown });
		}
	}
	return out;
}

} // namespace lab::print
