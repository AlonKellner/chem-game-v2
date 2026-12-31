// DL1: every polygon drawn can be cut into triangles (GAME_SPEC §18; Stage 1778)
#include "lab/drawable.hpp"

#include "chem/error.hpp"
#include "lab/ui.hpp"

#include <array>
#include <cmath>
#include <cstdio>
#include <utility>
#include <vector>

namespace lab {

namespace {

// (Triangulate::is_inside_triangle: its `include_edges` asks strictly)
bool in_triangle(const float *a, const float *b, const float *c, const float *p, bool strictly) {
	const float ax = c[0] - b[0], ay = c[1] - b[1], bx = a[0] - c[0], by = a[1] - c[1], cx = b[0] - a[0], cy = b[1] - a[1];
	const float of_a = ax * (p[1] - b[1]) - ay * (p[0] - b[0]);
	const float of_c = cx * (p[1] - a[1]) - cy * (p[0] - a[0]);
	const float of_b = bx * (p[1] - c[1]) - by * (p[0] - c[0]);
	return strictly ? of_a > 0.0f && of_b > 0.0f && of_c > 0.0f : of_a >= 0.0f && of_b >= 0.0f && of_c >= 0.0f;
}

bool ears_cut(const float *xy, int n, int *left) {
	constexpr float EPSILON = 0.00001f; // (CMP_EPSILON)
	float area = 0.0f;
	for (int p = n - 1, q = 0; q < n; p = q++) {
		area += xy[2 * p] * xy[2 * q + 1] - xy[2 * p + 1] * xy[2 * q];
	}
	for (int v = 0; v < n; ++v) {
		left[v] = 0.0f < area * 0.5f ? v : n - 1 - v;
	}
	bool relaxed = false;
	int count = 2 * n;
	for (int v = n - 1; n > 2;) {
		if (0 >= count--) {
			if (relaxed) {
				return false;
			}
			count = 2 * n;
			relaxed = true;
		}
		const int u = n <= v ? 0 : v;
		v = n <= u + 1 ? 0 : u + 1;
		const int w = n <= v + 1 ? 0 : v + 1;
		const float *a = xy + 2 * left[u], *b = xy + 2 * left[v], *c = xy + 2 * left[w];
		if ((relaxed ? -EPSILON : EPSILON) > (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])) {
			continue;
		}
		bool ear = true;
		for (int p = 0; p < n && ear; ++p) {
			ear = p == u || p == v || p == w || !in_triangle(a, b, c, xy + 2 * left[p], relaxed);
		}
		if (!ear) {
			continue;
		}
		for (int s = v; s + 1 < n; ++s) {
			left[s] = left[s + 1];
		}
		--n;
		count = 2 * n;
	}
	return true;
}

DrawableFault &fault_sink() {
	static DrawableFault sink;
	return sink;
}

} // namespace

bool triangulates(const float *xy, int n) {
	if (n < 3) {
		return false;
	}
	if (std::array<int, 32> few{}; n <= static_cast<int>(few.size())) { // (nearly all: nothing allocated)
		return ears_cut(xy, n, few.data());
	}
	std::vector<int> many(static_cast<size_t>(n));
	return ears_cut(xy, n, many.data());
}

bool cut_is_drawn(const float *xy, int n) {
	double area = 0.0; // (from its first point, in doubles: a sliver's own, not the rounding of its place)
	for (int k = 1; k + 1 < n; ++k) {
		const double ax = static_cast<double>(xy[2 * k]) - xy[0], ay = static_cast<double>(xy[2 * k + 1]) - xy[1];
		const double bx = static_cast<double>(xy[2 * k + 2]) - xy[0], by = static_cast<double>(xy[2 * k + 3]) - xy[1];
		area += 0.5 * (ax * by - ay * bx);
	}
	return n >= 3 && std::fabs(area) >= CUT_LEAST_PX2 * n;
}

std::string check_DL1(const DrawList &list) {
	for (size_t i = 0; i < list.commands.size(); ++i) {
		const DrawCommand &c = list.commands[i];
		if (c.type != DrawCommand::Polygon) {
			continue;
		}
		const float *xy = list.points.data() + 2 * static_cast<size_t>(c.first);
		if (triangulates(xy, c.count)) {
			continue;
		}
		char said[160];
		std::snprintf(said, sizeof(said), "DL1: polygon %zu of the list's %zu commands, colour %08x, cannot be cut into triangles:", i, list.commands.size(), static_cast<unsigned>(c.color));
		std::string out = said;
		for (int32_t k = 0; k < c.count && k < 8; ++k) {
			std::snprintf(said, sizeof(said), " (%.4f, %.4f)", static_cast<double>(xy[2 * k]), static_cast<double>(xy[2 * k + 1]));
			out += said;
		}
		return out;
	}
	return "";
}

void set_drawable_fault(DrawableFault told) {
	fault_sink() = std::move(told);
}

void tell_drawable_fault(const std::string &fault) {
	if (fault_sink()) {
		fault_sink()(fault);
	} else {
		chem::report_error(fault.c_str());
	}
}

} // namespace lab
