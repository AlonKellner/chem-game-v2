#pragma once
// (Stage 1905, GAME_SPEC §13.3) how a signal part looks, in one place: a grey lab case, a display of its own figure where it
// has one (a timer's time left, a monitor's value, what a controller holds, how many parts a circuit has), its kind's sign, and a strip of its kind's
// colour along its foot. The supplies, the hand, the bench and an open circuit all draw this.
#include "chem/math.hpp"

#include <array>
#include <cmath>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace lab::part_look {

constexpr const char *CASE = "part_case"; // data/optics/media.json surfaces
constexpr float DISPLAY_X = 0.10f, DISPLAY_Y = 0.10f, DISPLAY_W = 0.80f, DISPLAY_H = 0.30f; // of its side
constexpr float STRIP = 0.08f; // its kind's strip, along its foot inside the edge
constexpr float EDGE = 0.0156f; // its case's edge, a dark line round it: 2 of the sketch's 128 (the user's look C, inbox/pictures/p1905/parts.png)
constexpr float CORNER = 0.07f; // its case's corners' radius
constexpr float PEN = 0.0156f, PEN_LARGE = 0.0195f; // half a stroke of its sign: under a display, and where the sign has the case to itself (the sketch's 4 and 5 of 128)
constexpr float SIGN = 24.0f; // the sketch's units in half a sign's box
constexpr int DISPLAY_PX = 40; // as wide as five digits (instruments::segments)
constexpr int DISPLAY_FINE = 6; // so many pixels to each of its units: its segments' edges soft at the closest view

inline bool has_figure(std::string_view kind) { return kind == "timer" || kind == "monitor" || kind == "controller" || kind == "circuit"; }

inline bool hears_wire(std::string_view kind) { return kind == "timer" || kind == "alarm" || kind == "writer"; } // a plug at its left

// its sign's strokes, each x0, y0, x1, y1 in a box of -1 to 1, y down, and half its width, of the part's side. Curves are curves: an arc and a
// quadratic curve are cut into strokes with round ends, short enough that none lies CURVE_OFF_PX from the curve at the closest view (test_parts_1905)
inline constexpr double CURVE_OFF_PX = 0.1;
inline constexpr int RING_CUTS = 72, ARC_CUTS = 36, EYE_CUTS = 24, BELL_CUTS = 12; // (a sign's strokes all together under the pass's PRINT_TRIED, 96)
inline std::vector<std::array<float, 5>> sign(std::string_view kind) {
	using At = std::array<double, 2>;
	std::vector<std::array<float, 5>> s;
	const bool large = !has_figure(kind);
	const float pen = large ? PEN_LARGE : PEN;
	const auto snug = [](double v) { return static_cast<float>(std::round(v / static_cast<double>(SIGN) * 1e5) / 1e5); }; // (the same number on every machine)
	const auto run = [&](const std::vector<At> &p) {
		for (size_t k = 0; k + 1 < p.size(); ++k) {
			s.push_back({ snug(p[k][0]), snug(p[k][1]), snug(p[k + 1][0]), snug(p[k + 1][1]), pen });
		}
	};
	const auto arc = [&](std::vector<At> &p, double x, double y, double r, double from, double to, int cuts) { // (in turns, clockwise as seen from the right)
		for (int k = 0; k <= cuts; ++k) {
			const double a = 6.283185307179586 * (from + (to - from) * k / cuts);
			p.push_back({ x + r * static_cast<float>(chem::portable::cos(a)), y + r * static_cast<float>(chem::portable::sin(a)) });
		}
	};
	const auto quad = [&](std::vector<At> &p, At c, At to, int cuts) { // (from the last place, by its control place)
		const At a = p.back();
		for (int k = 1; k <= cuts; ++k) {
			const double u = static_cast<double>(k) / cuts, v = 1.0 - u;
			p.push_back({ v * v * a[0] + 2.0 * u * v * c[0] + u * u * to[0], v * v * a[1] + 2.0 * u * v * c[1] + u * u * to[1] });
		}
	};
	const auto dot = [&](double x, double y, double r) { // (a stroke of no length to see, as wide as the dot)
		s.push_back({ snug(x - 0.01), snug(y), snug(x + 0.01), snug(y), static_cast<float>(r * (large ? 1.5 : 1.0) / 128.0) });
	};
	std::vector<At> p;
	if (kind == "timer") { // a stop clock's face
		arc(p, 0.0, 0.0, 20.0, 0.0, 1.0, RING_CUTS);
		run(p);
		run({ { 0.0, -13.0 }, { 0.0, 0.0 }, { 9.0, 5.0 } });
		run({ { -5.0, -26.0 }, { 5.0, -26.0 } });
	} else if (kind == "monitor") { // an eye
		p = { { -26.0, 0.0 } };
		quad(p, { 0.0, -26.0 }, { 26.0, 0.0 }, EYE_CUTS);
		quad(p, { 0.0, 26.0 }, { -26.0, 0.0 }, EYE_CUTS);
		run(p);
		dot(0.0, 0.0, 7.0);
	} else if (kind == "alarm") { // a bell
		p = { { -20.0, 12.0 }, { 20.0, 12.0 } };
		quad(p, { 13.0, 4.0 }, { 13.0, -6.0 }, BELL_CUTS);
		arc(p, 0.0, -6.0, 13.0, 1.0, 0.5, ARC_CUTS);
		quad(p, { -13.0, 4.0 }, { -20.0, 12.0 }, BELL_CUTS);
		run(p);
		dot(0.0, 19.0, 4.0);
	} else if (kind == "notice") { // a speech balloon
		run({ { -24.0, -18.0 }, { 24.0, -18.0 }, { 24.0, 10.0 }, { -6.0, 10.0 }, { -14.0, 20.0 }, { -14.0, 10.0 }, { -24.0, 10.0 }, { -24.0, -18.0 } });
	} else if (kind == "writer") { // a pencil on its line
		run({ { -20.0, 18.0 }, { -16.0, 4.0 }, { 10.0, -20.0 }, { 20.0, -10.0 }, { -6.0, 14.0 }, { -20.0, 18.0 } });
		run({ { 2.0, 20.0 }, { 22.0, 20.0 } });
	} else if (kind == "controller") { // a dial between its stops
		arc(p, 0.0, 0.0, 18.0, 0.0, 1.0, RING_CUTS);
		run(p);
		run({ { 0.0, 0.0 }, { 11.0, -11.0 } });
		run({ { -24.0, 18.0 }, { -20.0, 14.0 } });
		run({ { 24.0, 18.0 }, { 20.0, 14.0 } });
	} else { // a circuit: two parts, wired
		run({ { -22.0, -15.0 }, { -7.0, -15.0 }, { -7.0, 0.0 }, { -22.0, 0.0 }, { -22.0, -15.0 } });
		run({ { 7.0, 0.0 }, { 22.0, 0.0 }, { 22.0, 15.0 }, { 7.0, 15.0 }, { 7.0, 0.0 } });
		run({ { -7.0, -7.5 }, { 0.0, -7.5 }, { 0.0, 7.5 }, { 7.0, 7.5 } });
	}
	return s;
}

// a sign's middle and half its size, of the part's side: under the display, or large where there is none (the sketch's)
inline std::array<float, 3> sign_at(std::string_view kind) { return has_figure(kind) ? std::array<float, 3>{ 0.5f, 0.66f, SIGN / 128.0f } : std::array<float, 3>{ 0.5f, 0.453f, 1.5f * SIGN / 128.0f }; }

// a value in the display's five places ("----" where there is none to show), a time as minutes and seconds
inline std::string figure(std::optional<double> value) {
	char text[24] = "----";
	if (value && std::isfinite(*value)) {
		const double size = std::fabs(*value);
		const int places = size < 9.9995 ? 3 : size < 99.995 ? 2 : size < 999.95 ? 1 : 0;
		if (size < 99999.5) {
			std::snprintf(text, sizeof text, "%.*f", *value < 0.0 && places > 0 ? places - 1 : places, *value);
		} else {
			std::snprintf(text, sizeof text, "OL");
		}
	}
	return text;
}
inline std::string clock_figure(double seconds) {
	const auto s = static_cast<long long>(std::ceil(std::max(seconds, 0.0)));
	char text[24];
	std::snprintf(text, sizeof text, "%lld:%02lld", std::min(s / 60, 999LL), s % 60);
	return text;
}

// how the parts look, told in numbers: a stored picture of one is made again when any of it changes (part_picture_key)
inline std::string look() {
	char text[160];
	std::snprintf(text, sizeof text, "%s %g %g %g %g %g %g %g %d %d", CASE, static_cast<double>(DISPLAY_X), static_cast<double>(DISPLAY_Y), static_cast<double>(DISPLAY_W), static_cast<double>(DISPLAY_H),
			static_cast<double>(STRIP), static_cast<double>(EDGE), static_cast<double>(CORNER), DISPLAY_PX, DISPLAY_FINE);
	std::string all = text;
	for (const char *kind : { "timer", "monitor", "alarm", "notice", "writer", "controller", "circuit" }) {
		const std::array<float, 3> at = sign_at(kind);
		std::snprintf(text, sizeof text, " %s %g %g %g", kind, static_cast<double>(at[0]), static_cast<double>(at[1]), static_cast<double>(at[2]));
		all += text;
		for (const std::array<float, 5> &s : sign(kind)) {
			std::snprintf(text, sizeof text, " %g,%g,%g,%g,%g", static_cast<double>(s[0]), static_cast<double>(s[1]), static_cast<double>(s[2]), static_cast<double>(s[3]), static_cast<double>(s[4]));
			all += text;
		}
	}
	return all;
}

} // namespace lab::part_look
