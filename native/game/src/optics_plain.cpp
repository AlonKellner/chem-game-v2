// (Stage 114) The per-pixel source compiled without OPTICS_GROUPS, in float64: the walk of a ray the GPU runs where no body
// stands in another (nested, as before Stage 83), held ray by ray to the reference's (in phases, OPTICS_GROUPS) on
// scenes without groups (native/tests/game/test_walks.cpp). Only what that comparison needs is taken from it.
// The reference renderer: the per-pixel source compiled as C++, in float64 (GAME_SPEC §12, §12.2).
#include "lab/optics_scene.hpp"
#include "lab/optics_trace.hpp"
#include "chem/optics.hpp"

#include "lab/colour.hpp"
#include "optics_frames.hpp"

#include <algorithm>
#include <tuple>
#include <map>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <array>
#include <atomic>
#include <thread>
#include <unordered_map>
#include <vector>

namespace lab {

namespace shader_plain {

// what the shading language has and C++ has not, in float64
using real = double;
inline double to_double(double a) {
	return a;
}
inline double min(double a, double b) {
	return a < b ? a : b;
}
inline double max(double a, double b) {
	return a > b ? a : b;
}
inline int min(int a, int b) {
	return a < b ? a : b;
}
inline int max(int a, int b) {
	return a > b ? a : b;
}
inline int clamp(int v, int lo, int hi) {
	return v < lo ? lo : v > hi ? hi : v;
}
inline double abs(double a) {
	return std::fabs(a);
}
inline double sqrt(double a) {
	return std::sqrt(a);
}
inline double exp(double a) {
	return std::exp(a);
}
inline double log(double a) {
	return std::log(a);
}
inline double pow(double a, double b) {
	return std::pow(a, b);
}
inline double sin(double a) {
	return std::sin(a);
}
inline double cos(double a) {
	return std::cos(a);
}
inline double acos(double a) {
	return std::acos(a);
}
inline double asin(double a) {
	return std::asin(a);
}
inline double atan(double y, double x) {
	return std::atan2(y, x);
}
inline double floor(double a) {
	return std::floor(a);
}
inline double fract(double a) {
	return a - std::floor(a);
}
inline double clamp(double v, double lo, double hi) {
	return v < lo ? lo : v > hi ? hi : v;
}
#define OPTICS_HOST_NAMESPACE shader_plain
#define OPTICS_HOST_SHAPES(scene) (scene).shapes_exact
#define OPTICS_HOST_BETWEEN 0.02
#define TRACE_NEAR 1.0e-9
#define TRACE_NUDGE 1.0e-7
#define TRACE_SLACK 1.0e-9
#define TRACE_FINE 1.0e-13
#define TRACE_ROUGH 1.0e-9
#define STREAM_HALVES 46 // (Stage 172: a stream's crossing, halved to the double's last digits)
// (without groups some of the source's parameters go unused: as on the GPU, whose compiler says nothing of them)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-parameter"
#pragma clang diagnostic ignored "-Wunused-variable"
#pragma clang diagnostic ignored "-Wunused-function"
#include "optics_pixel_host.inc"
#pragma clang diagnostic pop

} // namespace shader_plain

OpticsRay optics_ray_plain(const OpticsScene &scene, double x, double y, double nm) {
	const int way = 0;
	OpticsRay out;
	if (!shader_plain::ready(scene) || scene.shapes.empty()) {
		return out;
	}
	const shader_plain::Use use(scene);
	shader_plain::ray_way = way;
	const shader_plain::RayMet m = shader_plain::ray_met(shader_plain::vec2(x, y), nm, true);
	shader_plain::ray_way = 0;
	out.ways = m.ways;
	out.x = m.x;
	out.y = m.y;
	out.lands = std::fabs(m.x) < 5.0e4;
	// (a long route's count runs past 31 bits: the two tracers' are held to each other below that, as the truth's is kept)
	out.route[0] = m.t0 & 0x7fffffffu;
	out.route[1] = m.t1 & 0x7fffffffu;
	for (int k = 0; k < m.count; ++k) {
		const shader_plain::vec4 slot = shader_plain::met_slot(m, k);
		out.solid = out.solid || slot.y > 2.5;
		if (slot.y > 0.5 && (slot.y < 1.5 || slot.y > 2.5) && out.bent < 3) {
			out.body[out.bent] = static_cast<int>(slot.x);
			out.pass[out.bent] = slot.z;
			out.chord[out.bent] = slot.w;
			++out.bent;
		}
	}
	return out;
}

} // namespace lab
