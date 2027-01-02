#pragma once
// (Stage 1905, GAME_SPEC §13.3) how a signal part looks, in one place: a grey lab case, a display of its own figure where it
// has one (a timer's time left, a monitor's value, what a controller holds, how many parts a circuit has), its kind's sign, and a strip of its kind's
// colour along its foot. The supplies, the hand, the bench and an open circuit all draw this.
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
constexpr float STRIP = 0.112f; // its kind's strip, the whole of its foot: one edge of its own, not four (view: O20, a zoom reads edges again)
constexpr float PEN = 0.022f; // half a fine stroke, of its side: what lies inside a ring
constexpr float BOLD = 0.046f; // half a bold one: outlines and rings. A thin ring has two edges near one length, a bold one's inner is short (O20)
constexpr int DISPLAY_PX = 40; // as wide as five digits (instruments::plot_display)
constexpr int DISPLAY_FINE = 12; // each of its pixels so many across: the screen's three primaries, side by side in a pixel, are never seen apart

inline bool has_figure(std::string_view kind) { return kind == "timer" || kind == "monitor" || kind == "controller" || kind == "circuit"; }

// its sign's strokes, each x0, y0, x1, y1 in a box of -1 to 1, y down, and half its width, of the part's side
inline std::vector<std::array<float, 5>> sign(std::string_view kind) {
	std::vector<std::array<float, 5>> s;
	float pen = BOLD;
	const auto run = [&](std::initializer_list<std::array<float, 2>> p) {
		for (auto at = p.begin(); at + 1 != p.end(); ++at) {
			s.push_back({ (*at)[0], (*at)[1], (*(at + 1))[0], (*(at + 1))[1], pen });
		}
	};
	const auto ring = [&](float r) {
		// twenty-four sides: the cosines of fifteen degrees' steps (a sine is the cosine eighteen steps on)
		constexpr float C[24] = { 1.0f, 0.9659f, 0.866f, 0.7071f, 0.5f, 0.2588f, 0.0f, -0.2588f, -0.5f, -0.7071f, -0.866f, -0.9659f,
			-1.0f, -0.9659f, -0.866f, -0.7071f, -0.5f, -0.2588f, 0.0f, 0.2588f, 0.5f, 0.7071f, 0.866f, 0.9659f };
		for (size_t k = 0; k < 24; ++k) {
			const size_t n = (k + 1) % 24;
			s.push_back({ r * C[k], r * C[(k + 18) % 24], r * C[n], r * C[(n + 18) % 24], pen });
		}
	};
	if (kind == "timer") { // a clock's face
		ring(0.85f);
		pen = PEN;
		run({ { 0.0f, -0.36f }, { 0.0f, 0.0f }, { 0.26f, 0.15f } });
	} else if (kind == "monitor") { // an eye
		pen = PEN;
		run({ { -1.0f, 0.0f }, { -0.5f, -0.42f }, { 0.0f, -0.56f }, { 0.5f, -0.42f }, { 1.0f, 0.0f }, { 0.5f, 0.42f }, { 0.0f, 0.56f }, { -0.5f, 0.42f }, { -1.0f, 0.0f } });
		pen = BOLD;
		run({ { -0.01f, 0.0f }, { 0.01f, 0.0f } }); // its pupil, a dot
	} else if (kind == "alarm") { // a bell
		run({ { -0.8f, 0.5f }, { -0.5f, 0.2f }, { -0.5f, -0.3f }, { -0.3f, -0.7f }, { 0.0f, -0.85f }, { 0.3f, -0.7f }, { 0.5f, -0.3f }, { 0.5f, 0.2f }, { 0.8f, 0.5f }, { -0.8f, 0.5f } });
		run({ { -0.12f, 0.8f }, { 0.12f, 0.8f } });
	} else if (kind == "notice") { // a speech balloon
		run({ { -0.9f, -0.7f }, { 0.9f, -0.7f }, { 0.9f, 0.4f }, { -0.2f, 0.4f }, { -0.5f, 0.8f }, { -0.5f, 0.4f }, { -0.9f, 0.4f }, { -0.9f, -0.7f } });
	} else if (kind == "writer") { // a pencil on its line
		run({ { -0.8f, 0.7f }, { -0.65f, 0.2f }, { 0.3f, -0.8f }, { 0.7f, -0.4f }, { -0.25f, 0.55f }, { -0.8f, 0.7f } });
		run({ { 0.1f, 0.75f }, { 0.85f, 0.75f } });
	} else if (kind == "controller") { // a dial between its stops
		ring(0.78f);
		pen = PEN;
		run({ { 0.0f, 0.0f }, { 0.3f, -0.3f } });
		run({ { -1.1f, 0.95f }, { -0.95f, 0.8f } });
		run({ { 1.1f, 0.95f }, { 0.95f, 0.8f } });
	} else { // a circuit: two parts, wired
		pen = PEN;
		run({ { -0.9f, -0.6f }, { -0.3f, -0.6f }, { -0.3f, 0.0f }, { -0.9f, 0.0f }, { -0.9f, -0.6f } });
		run({ { 0.3f, 0.0f }, { 0.9f, 0.0f }, { 0.9f, 0.6f }, { 0.3f, 0.6f }, { 0.3f, 0.0f } });
		run({ { -0.3f, -0.3f }, { 0.0f, -0.3f }, { 0.0f, 0.3f }, { 0.3f, 0.3f } });
	}
	return s;
}

// a sign's middle and half its size, of the part's side: under the display, or large where there is none
inline std::array<float, 3> sign_at(std::string_view kind) { return has_figure(kind) ? std::array<float, 3>{ 0.5f, 0.65f, 0.19f } : std::array<float, 3>{ 0.5f, 0.47f, 0.32f }; }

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
	std::snprintf(text, sizeof text, "%s %g %g %g %g %g %d %d", CASE, static_cast<double>(DISPLAY_X), static_cast<double>(DISPLAY_Y), static_cast<double>(DISPLAY_W), static_cast<double>(DISPLAY_H),
			static_cast<double>(STRIP), DISPLAY_PX, DISPLAY_FINE);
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
