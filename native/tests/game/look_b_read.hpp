// Every word of a panel in look B read against what it stands on (Stages 1865, 1875; lab/look_b.hpp).
#pragma once
#include "lab/look_b.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace look_b_read {

namespace b = lab::look_b;

inline double luminance(uint32_t c) {
	const auto channel = [&](int shift) {
		const double v = static_cast<double>((c >> shift) & 0xffu) / 255.0;
		return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
	};
	return 0.2126 * channel(24) + 0.7152 * channel(16) + 0.0722 * channel(8);
}

// each text of the open panel against what it stands on: at least 4.5 to 1; and no dark ground
// (the panel: the first white card painted at X, Y, W wide)
inline void readable(const lab::DrawList &d, float px, float py, float pw, const std::string &where) {
	size_t from = d.commands.size();
	lab::DrawCommand panel{};
	for (size_t k = 0; k < d.commands.size(); ++k) {
		const lab::DrawCommand &c = d.commands[k];
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.x - px) < 1.0f && std::fabs(c.y - py) < 1.0f && std::fabs(c.w - pw) < 1.0f && c.h > 60.0f && c.color == b::CARD) {
			from = from == d.commands.size() ? k : from;
			panel = d.commands[from];
		}
	}
	REQUIRE_MESSAGE(from < d.commands.size(), where);
	CHECK(panel.color == b::CARD);
	int read = 0;
	for (size_t k = from + 1; k < d.commands.size(); ++k) {
		const lab::DrawCommand &c = d.commands[k];
		if (c.type != lab::DrawCommand::Text || c.x < panel.x || c.x > panel.x + panel.w || c.y < panel.y || c.y > panel.y + panel.h) {
			continue;
		}
		uint32_t ground = panel.color;
		for (size_t g = from; g < k; ++g) {
			const lab::DrawCommand &r = d.commands[g];
			if (r.type == lab::DrawCommand::Rect && (r.color & 0xffu) == 0xffu && c.x >= r.x && c.x < r.x + r.w && c.y - 0.3f * c.h >= r.y && c.y - 0.3f * c.h < r.y + r.h) {
				ground = r.color;
			}
		}
		const double one = luminance(c.color), two = luminance(ground), ratio = (std::max(one, two) + 0.05) / (std::min(one, two) + 0.05);
		char said[64];
		std::snprintf(said, sizeof said, "%.2f: %08x on %08x", ratio, c.color, ground);
		const double least = ground == b::HEADING ? 4.0 : 4.5; // (the user's own blue under white, bold at 16 px: 4.2)
		CHECK_MESSAGE(ratio >= least, where << ": \"" << std::string(d.text.c_str() + c.first) << "\" " << said);
		CHECK_MESSAGE(luminance(ground) > 0.15, where << ": a dark ground under \"" << std::string(d.text.c_str() + c.first) << "\" " << said);
		++read;
	}
	CHECK_MESSAGE(read > 5, where);
}

} // namespace look_b_read
