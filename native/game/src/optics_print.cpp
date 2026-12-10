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

} // namespace lab::print
