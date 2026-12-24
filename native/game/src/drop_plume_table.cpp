// A drop's plume's runs as built (GAME_SPEC §13.4; Stage 716, lab/drop_plume.hpp): chem_plumegen's table, read once.
#include "lab/drop_plume.hpp"
#include "lab/drop_plume_table.hpp"
#include "chem/math.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>

namespace lab::drop_plume {

namespace {

#include "lab/drop_plume_built.inc"

int digit(char c) {
	if (c >= 'A' && c <= 'Z') {
		return c - 'A';
	}
	if (c >= 'a' && c <= 'z') {
		return c - 'a' + 26;
	}
	if (c >= '0' && c <= '9') {
		return c - '0' + 52;
	}
	return c == '+' ? 62 : c == '/' ? 63 : -1;
}

std::vector<uint8_t> bytes_of(const char *const *pieces) {
	std::string s;
	for (; *pieces != nullptr; ++pieces) {
		s += *pieces;
	}
	std::vector<uint8_t> out;
	out.reserve(s.size() / 4 * 3);
	for (size_t i = 0; i + 3 < s.size(); i += 4) {
		const int a = digit(s[i]), b = digit(s[i + 1]), c = digit(s[i + 2]), d = digit(s[i + 3]);
		const uint32_t v = (static_cast<uint32_t>(a) << 18) | (static_cast<uint32_t>(b) << 12) | (static_cast<uint32_t>(std::max(c, 0)) << 6) | static_cast<uint32_t>(std::max(d, 0));
		out.push_back(static_cast<uint8_t>(v >> 16));
		if (c >= 0) {
			out.push_back(static_cast<uint8_t>((v >> 8) & 255u));
		}
		if (d >= 0) {
			out.push_back(static_cast<uint8_t>(v & 255u));
		}
	}
	return out;
}

} // namespace

const std::vector<Run> &runs() {
	static const std::vector<Run> all = [] {
		std::vector<Run> r;
		for (const char *const *const *p = RUNS; *p != nullptr; ++p) {
			const std::vector<uint8_t> b = bytes_of(*p);
			Run one;
			if (unpack(b.data(), b.size(), one)) {
				r.push_back(std::move(one));
			}
		}
		return r;
	}();
	return all;
}

double ring_of_landing() { return RING_OF_LANDING; }

const Run &nearest(double reynolds, double ring, double floor_radii) {
	namespace pm = chem::portable;
	const std::vector<Run> &all = runs();
	static const Run none;
	if (all.empty()) {
		return none; // (no table built: no plume)
	}
	// (Stage 1146) a buoyant Reynolds number under nought: a lighter drop's, taken among the runs under nought alone, by
	// its size
	const bool light = reynolds < 0.0;
	// each axis's span of its logs (one where the runs have one value)
	double lo[3] = { 1e300, 1e300, 1e300 }, hi[3] = { -1e300, -1e300, -1e300 };
	for (const Run &r : all) {
		const double v[3] = { pm::log(std::fabs(r.reynolds)), pm::log(r.ring), pm::log(r.floor_radii) };
		for (int k = 0; k < 3; ++k) {
			lo[k] = std::min(lo[k], v[k]);
			hi[k] = std::max(hi[k], v[k]);
		}
	}
	const double want[3] = { pm::log(std::max(std::fabs(reynolds), 1e-9)), pm::log(std::max(ring, 1e-9)), pm::log(std::max(floor_radii, 1e-9)) };
	size_t best = 0;
	double best_d = 1e300;
	for (size_t i = 0; i < all.size(); ++i) {
		if ((all[i].reynolds < 0.0) != light) {
			continue;
		}
		const double v[3] = { pm::log(std::fabs(all[i].reynolds)), pm::log(all[i].ring), pm::log(all[i].floor_radii) };
		double d = 0.0;
		for (int k = 0; k < 3; ++k) {
			const double span = hi[k] > lo[k] ? hi[k] - lo[k] : 1.0;
			const double x = (std::clamp(want[k], lo[k], hi[k]) - v[k]) / span;
			d += x * x;
		}
		if (d < best_d) {
			best_d = d;
			best = i;
		}
	}
	return all[best];
}

} // namespace lab::drop_plume
