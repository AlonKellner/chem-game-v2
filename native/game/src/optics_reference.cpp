// The reference renderer: the per-pixel source compiled as C++, in float64 (GAME_SPEC §12, §12.2).
#include "lab/optics_scene.hpp"
#include "lab/optics_trace.hpp"
#include "lab/flame_field.hpp"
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

namespace shader {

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
#define OPTICS_HOST_NAMESPACE shader
#define OPTICS_HOST_SHAPES(scene) (scene).shapes_exact
#define OPTICS_HOST_BETWEEN 0.02
#define OPTICS_GROUPS 1 // (Stage 114: the reference reads every scene, groups and all)
#define TRACE_NEAR 1.0e-9
#define TRACE_NUDGE 1.0e-7
#define TRACE_SLACK 1.0e-9
#define TRACE_FINE 1.0e-13
#define TRACE_ROUGH 1.0e-9
#define STREAM_HALVES 46 // (Stage 172: a stream's crossing, halved to the double's last digits)
#include "optics_pixel_host.inc"
#include "optics_recolour.inc"

} // namespace shader

// (Stage 485) the source's own numbers of the scene's layout, the lab's
static_assert(shader::SHAPE_BLOCK == optics_layout::SHAPE_BLOCK && shader::SEDIMENT_AT == optics_layout::SEDIMENT_AT && shader::SEDIMENT_SLABS == optics_layout::SEDIMENT_SLABS);
// (Stage 1332) and the glare's head
static_assert(shader::GLARE_HEAD == OpticsGlare::HEAD && shader::GLARE_MOST == OpticsGlare::MOST && shader::GLARE_REACH == OpticsGlare::REACH && shader::GLARE_FINE_REACH == OpticsGlare::FINE_REACH);

double optics_through(const OpticsScene &scene, int x, int y, double nm) {
	if (!shader::ready(scene)) {
		return 0.0;
	}
	const shader::Use use(scene);
	return shader::band_light(shader::at(x, y), 0.0, 0.0, 0.0, nm);
}

double optics_point(const OpticsScene &scene, double x, double y, double nm) {
	if (!shader::ready(scene)) {
		return 0.0;
	}
	const shader::Use use(scene, true); // (Stage 233: an instrument's sample reads the mean scene)
	return shader::point_light(shader::vec2(x, y), nm, -2.0);
}

double optics_through_corrected(const OpticsScene &scene, int x, int y, double nm, int n) {
	if (!shader::ready(scene) || n < 1) {
		return 0.0;
	}
	double corrections = 0.0;
	for (int j = 0; j < n; ++j) {
		for (int i = 0; i < n; ++i) {
			const double px = x + (i + 0.5) / n, py = y + (j + 0.5) / n;
			corrections += optics_point_drawn(scene, px, py, nm, (j * n + i + 0.5) / (n * n)) - optics_point_drawn(scene, px, py, nm, -1.0);
		}
	}
	return optics_through(scene, x, y, nm) + corrections / (n * n);
}

double optics_point_drawn(const OpticsScene &scene, double x, double y, double nm, double seed) {
	if (!shader::ready(scene)) {
		return 0.0;
	}
	const shader::Use use(scene);
	return shader::point_light(shader::vec2(x, y), nm, seed);
}

int64_t optics_dropped(const OpticsScene &scene, int step, int *x, int *y) {
	if (x != nullptr) {
		*x = -1;
	}
	if (y != nullptr) {
		*y = -1;
	}
	if (!shader::ready(scene)) {
		return 0;
	}
	const shader::Use use(scene, true);
	const int w = 1920, h = 1080; // (the screen, as check_O46 walks it)
	step = std::max(step, 1);
	int64_t count = 0;
	for (int py = step / 2; py < h; py += step) {
		for (int px = step / 2; px < w; px += step) {
			shader::dropped_bodies = 0;
			(void)shader::path_of(shader::vec2(px + 0.5, py + 0.5), 1.0);
			if (shader::dropped_bodies > 0) {
				if (count == 0 && x != nullptr && y != nullptr) {
					*x = px;
					*y = py;
				}
				++count;
			}
		}
	}
	return count;
}

void optics_point_key(const OpticsScene &scene, double x, double y, double size, double key[4]) {
	key[0] = key[1] = key[2] = key[3] = 0.0;
	if (!shader::ready(scene)) {
		return;
	}
	const shader::Use use(scene);
	const shader::Path q = shader::path_of(shader::vec2(x, y), size);
	key[0] = q.key.x;
	key[1] = q.key.y;
	key[2] = q.key.z;
	key[3] = q.key.w + 0.31 * q.shape.x + 0.37 * q.shape.y + 0.41 * q.content.x + 0.43 * q.content.y + 0.47 * q.back + 0.53 * shader::wall_vec(0).z;
}

int optics_refractor(const OpticsScene &scene, double x, double y) {
	if (!shader::ready(scene)) {
		return -1;
	}
	const shader::Use use(scene);
	return shader::path_of(shader::vec2(x, y), 1.0).refractor;
}

double optics_band(const OpticsScene &scene, int x, int y, double u0, double u1, double t) {
	if (!shader::ready(scene)) {
		return 0.0;
	}
	const shader::Use use(scene);
	return shader::band_light(shader::at(x, y), u0, u1, t, 0.0);
}

double optics_share_nm(const OpticsScene &scene, double u) {
	if (!shader::ready(scene)) {
		return 0.0;
	}
	const shader::Use use(scene);
	return shader::share(u).x + 380.0;
}

double optics_bubble_weight(double x_cm, double z_cm, double t, double n, double chord_cm, double r0, double u, double end_cm, double shrink, double sigma, int seed, double section_cm) {
	return shader::bubble_weight(x_cm, z_cm, t, n, chord_cm, r0, u, end_cm, shrink, sigma, section_cm, seed);
}

void optics_coat(const std::vector<float> &block, double x, double y, double fine, double out[4]) {
	OpticsScene alone; // (the block is all coat_seen reads)
	alone.images = block;
	const shader::Use use(alone);
	const shader::CoatSeen o = shader::coat_seen(0, shader::vec2(x, y), fine);
	out[0] = o.cover;
	out[1] = o.stopped;
	out[2] = o.tx;
	out[3] = o.ty;
}

double optics_cover(const OpticsScene &scene, int x, int y) {
	if (!shader::ready(scene)) {
		return 0.0;
	}
	const shader::Use use(scene);
	return shader::at(x, y).cover;
}

int optics_unbeamed(const OpticsScene &scene, int x, int y, int w, int h, int *first_x, int *first_y) {
	if (!shader::ready(scene)) {
		return 0;
	}
	const shader::Use use(scene);
	int n = 0;
	for (int py = std::max(y, 0); py < std::min(y + h, 1080); ++py) {
		for (int px = std::max(x, 0); px < std::min(x + w, 1920); ++px) {
			if (!shader::beamed(shader::at(px, py))) {
				continue;
			}
			bool in = false;
			for (size_t r = 0; r + 3 < scene.rectangles.size() && !in; r += 4) {
				// (as a host clips its dispatches: whole pixels, left and top in, right and bottom out)
				in = px >= std::max(0, static_cast<int>(scene.rectangles[r])) && py >= std::max(0, static_cast<int>(scene.rectangles[r + 1])) &&
						px < static_cast<int>(scene.rectangles[r + 2]) && py < static_cast<int>(scene.rectangles[r + 3]);
			}
			if (!in) {
				if (n == 0 && first_x != nullptr && first_y != nullptr) {
					*first_x = px;
					*first_y = py;
				}
				++n;
			}
		}
	}
	return n;
}

namespace {

// the shares of the light the truth is read at: all of them where narrow lines are, else a quarter (the
// room's light and every continuum vary over nanometres, not over the table's tenths of one)
int truth_shares(const OpticsScene &scene) {
	for (size_t i = 1; i < scene.lines.size(); i += 4) {
		if (scene.lines[i] > 0.0f) {
			return 4096;
		}
	}
	return 1024;
}

} // namespace

double optics_diffused(double haze, double r) {
	return shader::diffused(haze, r); // (Stage 457: the per-pixel source's own, in double)
}

OpticsBend optics_bend(const OpticsScene &scene, int x, int y, double nm) {
	if (!shader::ready(scene)) {
		return OpticsBend{};
	}
	const shader::Use use(scene);
	const shader::Path q = shader::at(x, y);
	if (q.refractor < 0) {
		return OpticsBend{ q.x, 1.0, 0.0 };
	}
	// its own ray, traced (Stage 29)
	const shader::RayMet m = shader::ray_met(shader::vec2(q.x, q.y), nm, true);
	OpticsBend traced{ m.x, 1.0, 0.0 };
	bool first = true;
	for (int k = 0; k < m.count; ++k) {
		const shader::vec4 slot = shader::met_slot(m, k);
		if (slot.y > 0.5) {
			traced.pass *= slot.z;
			traced.chord = first ? slot.w : traced.chord; // its chord in the nearest body that bent it
			first = false;
		}
	}
	return traced;
}


// ---- the truth of a pixel's area (GAME_SPEC §12.3, Stage 20): its own tracer, not the renderer's

namespace {

// A ray on its way, in the one world of the screen's pixels: x across the screen, y down it, z away from the
// eye (0: the bench's plane), and its direction (Stage 24: rays bend up and down as well as across).
struct Line {
	double x = 0.0, y = 0.0, z = 0.0, ux = 0.0, uy = 0.0, uz = 1.0;
};

// (Stage 133) a later clear surface's branch: its share, where it starts on the screen and which way (`line`), and the
// complex's tracer's state there (its frame's place and way, each member's medium, the row its cores were read at)
struct Branch {
	double share = 0.0;
	Line line;
	trace::Vec3 at, toward;
	std::array<int, trace::GROUP_MOST> here{};
	double row = 0.0;
	int root = -1; // its complex's first body, and whether it was traced alone
	bool alone = false;
	bool first = false; // the complex's first clear surface (the ray's mirror, if the complex is the first it met)
	int order = 0; // which of the complex's clear surfaces it was, in the order the ray crossed them
};

// What one body does to a ray, traced exactly in three dimensions by the general tracer (vector Snell,
// Fresnel at every crossing, turned back where it cannot pass), through the body's own surfaces: its
// glassware's whole profile, or a glass cylinder, or the prism's faces. Independent of the renderer's beams
// and footprints: it takes a ray from anywhere.
struct Exact {
	bool met = false; // the ray met the body
	double entry = 0.0; // how far along the line, from where it was given (pixels)
	double pass = 1.0, chord = 0.0; // what its surfaces passed; its path in the liquid (cm)
	double absorbed = 0.0, turned = 0.0; // what its glass took in, and its surfaces turned away (Stage 46)
	int meetings = 0;
	bool out = true; // it left the body (not still inside after every meeting allowed)
	uint32_t route = 0; // the surfaces it crossed
	bool solid = false; // it ended in the body's sediment (Stage 30)
	double stratum = 0.0; // (Stage 476) and in which of its strata (the per-pixel source's stratum_of; 0: its own colour)
	// (Stage 109) its mirror: its first clear surface's share of what was turned away, and the line it turned back along
	// (the screen's frame): a ray of its own, walked after the ray's (exact_through)
	double m_share = 0.0;
	Line m_line;
	std::vector<Branch> branches; // (Stage 133) the later clear surfaces' branches on its own surfaces
	double gas = -1.0; // (Stage 382) a member standing in another: the gas its traced way crossed (cm; -1: its layer's)
};

// A body's frame (Stage 30): cm from its axis, y up from its foot, turned about its pivot (upside down is half a turn;
// a scene laid out by hand may say upside down by its own mark), at the depth z_axis.
struct Frame {
	double pivot_x = 0.0, pivot_y = 0.0, c = 1.0, s = 0.0, axis = 0.0, base = 0.0, sense = 1.0, cm = 1.0, z_axis = 0.0;
	// a place of the screen's world in it, and back; a way in it, and back
	trace::Vec3 place(double x, double y, double z) const {
		const double lx = pivot_x + (x - pivot_x) * c + (y - pivot_y) * s, ly = pivot_y - (x - pivot_x) * s + (y - pivot_y) * c;
		return trace::Vec3{ (lx - axis) * cm, sense * (base - ly) * cm, (z - z_axis) * cm };
	}
	trace::Vec3 way(double ux, double uy, double uz) const {
		return trace::Vec3{ ux * c + uy * s, -sense * (-ux * s + uy * c), uz };
	}
	void back(const trace::Vec3 &at, const trace::Vec3 &toward, Line &line) const {
		const double ex = axis + at.x / cm, ey = base - sense * at.y / cm, eux = toward.x, euy = -sense * toward.y;
		line = Line{ pivot_x + (ex - pivot_x) * c - (ey - pivot_y) * s, pivot_y + (ex - pivot_x) * s + (ey - pivot_y) * c, z_axis + at.z / cm, eux * c - euy * s, eux * s + euy * c, toward.z };
	}
};

// A body as the truth's tracer takes it: its surfaces, its media and what lies in it, in its frame. Its core is its
// liquid (0), the air over it (1) or glass all through (2: a cylinder's floor; glassware's floor is in its shape).
struct Built {
	int body = -1;
	bool liquid = false, prism = false, lies = false; // (Stage 382: lies, what lies in it traced)
	int core = 0;
	trace::Shape own;
	trace::Inside inside;
	trace::Member member;
	Frame frame;
};

void build(Built &out, int body, int core, double nm, double z_axis) {
	using shader::row_at;
	using shader::scene_vec;
	out.body = body;
	const int at = optics_layout::HEADER_VECS + body * optics_layout::BODY_VECS;
	const shader::vec4 form = scene_vec(at + 1);
	// where it stands upright, how it is turned and what lies in it (Stage 30: the shapes' head)
	const double *block = shader::current->shapes_exact.size() >= static_cast<size_t>(body + 1) * optics_layout::SHAPE_BLOCK * 4 ? &shader::current->shapes_exact[static_cast<size_t>(body) * optics_layout::SHAPE_BLOCK * 4] : nullptr;
	const shader::vec4 held = scene_vec(at);
	const double rect_x = block ? block[8] : held.x, rect_y = block ? block[9] : held.y, rect_w = block ? block[10] : held.z, rect_h = block ? block[11] : held.w;
	// (what lies in it is traced where the scene gives it: its liquid's surface, its sediment)
	const bool turned = block != nullptr && block[3] != 0.0, lies = block != nullptr && block[2] > 0.5;
	out.liquid = core == 0 || lies;
	out.lies = lies;
	out.core = core;
	out.prism = form.x > 1.5;
	const double cm = form.y, rr = rect_w * 0.5 * cm, rt = scene_vec(at + 5).x;
	const double axis = rect_x + rect_w * 0.5 + (out.prism ? scene_vec(at + 3).z : 0.0), foot = rect_y + rect_h;
	const int start = shader::set_of(body) * optics_layout::ROWS_PER_SET * optics_layout::ROW;
	const double n_glass = row_at(start + 4 * optics_layout::ROW, nm);
	const double n_in = out.liquid ? row_at(start + 3 * optics_layout::ROW, nm) : core == 2 ? n_glass : 1.0;
	const std::vector<const glass::Vessel *> &vessels = shader::current->vessels;
	const glass::Vessel *made = static_cast<size_t>(body) < vessels.size() ? vessels[static_cast<size_t>(body)] : nullptr;
	out.member.shape = &out.own;
	if (made) {
		out.member.shape = &trace::revolved_of(*made);
	} else if (out.prism) {
		const shader::vec4 m = scene_vec(at + 2), g = scene_vec(at + 3);
		const double corners[3][2] = { { m.x, m.y }, { m.z, m.w }, { g.x, g.y } };
		out.own = trace::prism(corners);
	} else {
		out.own = trace::cylinder(rr, rt);
	}
	// (Stage 96) a tube's section: its shape from its path's stretch (its frame the body's: its box as seen stands on
	// the rectangle's foot about its middle)
	const OpticsSection *section = nullptr;
	for (const OpticsSection &each : shader::current->sections) {
		section = each.body == body ? &each : section;
	}
	// (Stage 172: or a stream's, from its path and its form)
	if (section != nullptr && !(section->stream.a0 > 0.0 ? trace::stream(section->path, section->stream, out.own, nullptr, section->to, section->from) : trace::tube(section->path, section->bore, section->wall, out.own, nullptr, section->from, section->to))) {
		section = nullptr;
		out.own = trace::cylinder(rr, rt);
	}
	// prism: 0 air, 1 glass; a vessel: 0 air, 1 glass, 2 its core (its liquid, where what lies in it is given), 3 the
	// air over its liquid
	out.member.index = { 1.0, n_glass, out.prism ? n_glass : n_in, 1.0 };
	if (lies) {
		trace::Inside &inside = out.inside;
		inside.up_x = block[12];
		inside.up_y = block[13];
		inside.liquid = block[14] > 0.5;
		inside.liquid_level = block[15];
		inside.vortex = block[16];
		inside.vortex_across = block[17];
		inside.vortex_deep = block[18];
		inside.solid = block[19] > 0.5;
		inside.block = block[19] > 1.5;
		inside.open = block[19] > 1.0 && !(block[19] > 1.5) ? (block[19] - 1.0) / 0.49 : 0.0; // (Stage 891: the pass's COVER_SPAN)
		inside.vortex_x = block[20];
		inside.vortex_y = block[21];
		inside.solid_level = block[22];
		inside.pile = block[23];
		inside.pile_across = block[24];
		inside.pile_deep = block[25];
		inside.pile_x = block[26];
		inside.pile_y = block[27];
		// (Stage 165) its liquid's surface's shape
		const double *surface = block + optics_layout::SURFACE_LIE;
		inside.edge = static_cast<int>(surface[0]);
		inside.foot_x = surface[10];
		inside.foot_y = surface[11];
		inside.foot_across = surface[4];
		inside.foot_deep = surface[5];
		inside.lo_height = surface[6];
		inside.lo_width = surface[7];
		inside.hi_height = surface[8];
		inside.hi_width = surface[9];
		for (size_t k = 0; k < inside.slab_to.size(); ++k) { // (Stage 485) what lies off its floor
			inside.slab_from[k] = block[optics_layout::SLABS_LIE + 2 * static_cast<int>(k)];
			inside.slab_to[k] = block[optics_layout::SLABS_LIE + 2 * static_cast<int>(k) + 1];
		}
		inside.raft = block[optics_layout::RAFT_LIE]; // (Stage 645) the heap of what floats
		inside.raft_across = block[optics_layout::RAFT_LIE + 1];
		inside.raft_deep = block[optics_layout::RAFT_LIE + 2];
		inside.raft_level = block[optics_layout::RAFT_LIE + 3];
		inside.raft_x = block[optics_layout::RAFT_LIE + 4];
		inside.raft_y = block[optics_layout::RAFT_LIE + 5];
		inside.slabs_over = block[optics_layout::RAFT_LIE + 7] > 0.5;
		// (Stage 127) its liquid's strata, from the bottom: each to the boundary over it (the last to the liquid's top),
		// with its own index and k at this wavelength (its set's rows)
		inside.tube = nullptr;
		inside.slug_count = std::min(static_cast<int>(block[optics_layout::STRATA_LIE]), trace::STRATA_MOST);
		inside.slug_count = inside.slug_count < 2 ? 0 : inside.slug_count;
		for (int j = 0; j < inside.slug_count; ++j) {
			const int its = static_cast<int>(block[optics_layout::STRATA_SETS + j]) * optics_layout::ROWS_PER_SET * optics_layout::ROW;
			inside.slugs[static_cast<size_t>(j)] = trace::Slug{ j + 1 < inside.slug_count ? block[optics_layout::STRATA_LIE + 1 + j] : block[15], true, row_at(its + optics_layout::LIQUID_INDEX_ROW * optics_layout::ROW, nm), 0.0,
				row_at(its + optics_layout::LIQUID_K_ROW * optics_layout::ROW, nm) };
		}
		// (Stage 460) its liquid's index graded by its bands (its surface's spare number: its band table's set and one)
		inside.band_count = 0;
		const int graded = static_cast<int>(block[optics_layout::SURFACE_LIE + 3] + 0.5);
		if (graded > 0) {
			const int table = (graded - 1) * optics_layout::ROWS_PER_SET * optics_layout::ROW + optics_layout::BANDS_ROW * optics_layout::ROW;
			inside.band_count = std::min(static_cast<int>(shader::row_value(table)), trace::BANDS_MOST);
			for (int j = 0; j < inside.band_count; ++j) {
				const int e = table + 1 + optics_layout::BAND_STRIDE * j;
				const size_t k = static_cast<size_t>(j);
				const double n = row_at(static_cast<int>(shader::row_value(e)) * optics_layout::ROWS_PER_SET * optics_layout::ROW + optics_layout::LIQUID_INDEX_ROW * optics_layout::ROW, nm);
				inside.band_from[k] = shader::row_value(e + 1);
				inside.band_to[k] = shader::row_value(e + 2);
				inside.band_middle[k] = shader::row_value(e + 3);
				inside.band_down[k] = shader::row_value(e + optics_layout::BAND_INDEX_RUNS);
				inside.band_up[k] = shader::row_value(e + optics_layout::BAND_INDEX_RUNS + 1);
				inside.band_n2[k] = n * n;
			}
		}
		out.member.inside = &out.inside;
	}
	// the body's frame: turned (Stage 30; upside down is half a turn), the line is turned back about the pivot first, and
	// the line it leaves on turned forward again
	Frame &f = out.frame;
	f.pivot_x = turned ? block[4] : 0.0;
	f.pivot_y = turned ? block[5] : 0.0;
	f.c = turned ? block[6] : 1.0;
	f.s = turned ? block[7] : 0.0;
	// upside down by the scene's own mark, where no head says how it is turned (a scene laid out by hand)
	const bool flip = !turned && block == nullptr && scene_vec(at + 7).w > 0.5;
	f.base = flip ? rect_y : foot;
	f.sense = flip ? -1.0 : 1.0;
	f.axis = axis;
	f.cm = cm;
	f.z_axis = z_axis;
	out.member.top = rect_h * cm; // (Stage 114) its rim, in its frame
	// what its glass takes in per cm (Stage 46: nothing in the visible); a prism's core is its glass, and so is a
	// cylinder's floor
	const double alpha = row_at(start + 2 * optics_layout::ROW, nm);
	out.member.absorb = { 0.0, alpha, out.prism || core == 2 ? alpha : 0.0, 0.0 };
	// its liquid's k (Stage 78): a metal turns back what comes to it
	const double k_in = out.liquid && !out.prism ? row_at(start + optics_layout::LIQUID_K_ROW * optics_layout::ROW, nm) : 0.0;
	out.member.extinction = { 0.0, 0.0, k_in, 0.0 };
	if (section != nullptr) {
		// what lies in it, along its path: its slugs, a liquid one with the body's liquid's index and k (one liquid a
		// section: its item's), another as air
		trace::Inside &inside = out.inside;
		inside = trace::Inside{};
		inside.tube = &out.own;
		inside.slug_count = static_cast<int>(std::min(section->slugs.size(), static_cast<size_t>(trace::SLUGS_MOST)));
		const double n_liquid = row_at(start + 3 * optics_layout::ROW, nm);
		for (int j = 0; j < inside.slug_count; ++j) {
			const auto &[to, liquid] = section->slugs[static_cast<size_t>(j)];
			inside.slugs[static_cast<size_t>(j)] = trace::Slug{ to, liquid, liquid ? n_liquid : 1.0, 0.0, liquid ? k_in : 0.0 };
		}
		out.member.inside = &out.inside;
	}
}

// (Stage 83) a body's depth from its layer's plane, and the body it stands in (-1: none), from the shapes' head
double depth_of(int body) {
	const std::vector<double> &head = shader::current->shapes_exact;
	const size_t at = static_cast<size_t>(body) * optics_layout::SHAPE_BLOCK * 4;
	return head.size() >= at + optics_layout::SHAPE_BLOCK * 4 ? head[at + optics_layout::DEPTH_LIE] : 0.0;
}

// (Stage 114) the head's word of a body's complex: on one of a complex not its first, 1 + that first + 1024 how deep it
// stands; on a complex's first, -(n + 8 mirror); 0 alone
double complex_word(int body) {
	const std::vector<double> &head = shader::current->shapes_exact;
	const size_t at = static_cast<size_t>(body) * optics_layout::SHAPE_BLOCK * 4;
	return head.size() >= at + optics_layout::SHAPE_BLOCK * 4 ? head[at + optics_layout::WITHIN_LIE] : 0.0;
}

// whether it is of a complex and not its first
bool in_complex(int body) {
	return complex_word(body) > 0.5;
}

// how deep it stands in its complex (the first and one that only overlaps another: 0)
int level_of(int body) {
	const double v = complex_word(body);
	return v > 0.5 ? static_cast<int>(v - 1.0 + 0.5) / 1024 : 0;
}

// (Stage 96, the user's rule for a tubing's bridge) a body that is a member of several layers is one vessel: its
// bit among those a ray has met (0: no such body), from its head (a path-made body's own word)
int span_bit(int body) {
	const std::vector<double> &head = shader::current->shapes_exact;
	const size_t at = static_cast<size_t>(body) * optics_layout::SHAPE_BLOCK * 4;
	if (head.size() < at + optics_layout::SHAPE_BLOCK * 4 || !(head[at + 1] > 1.5)) {
		return 0;
	}
	const int span = static_cast<int>(head[at + 20] + 0.5);
	return span >= 1 && span <= 30 ? 1 << (span - 1) : 0;
}

// A complex (Stage 114): its first and the bodies after it that the head says follow it (four at most)
std::vector<int> group_of(int root) {
	std::vector<int> members{ root };
	const double v = complex_word(root);
	int n = v < -0.5 ? static_cast<int>(-v + 0.5) : 0;
	n = n >= 8 ? n - 8 : n;
	for (int k = 1; k <= n && members.size() < static_cast<size_t>(trace::GROUP_MOST); ++k) {
		members.push_back(root + k);
	}
	return members;
}

// what a body is in a row: its floor (a cylinder's: glass all through), its liquid, or the air over it
int core_at(int body, double row) {
	using shader::scene_vec;
	const auto vec_of = [](int b, int which) { return scene_vec(optics_layout::HEADER_VECS + b * optics_layout::BODY_VECS + which); };
	const std::vector<const glass::Vessel *> &vessels = shader::current->vessels;
	const bool made = static_cast<size_t>(body) < vessels.size() && vessels[static_cast<size_t>(body)] != nullptr;
	const double foot = static_cast<double>(vec_of(body, 0).y) + vec_of(body, 0).w, floor_px = static_cast<double>(vec_of(body, 5).z) / vec_of(body, 1).y;
	return !made && floor_px > 0.0 && row >= foot - floor_px ? 2 : row >= vec_of(body, 1).z ? 0 : 1;
}

// What a group does to a ray (Stage 83), each body of it the ray met, in the order it first met them; the line it
// leaves on replaces `line`. `alone`: the body itself, none standing in it (what its own surfaces do).
struct ExactGroup {
	std::vector<Exact> met; // (each one's entry is the group's)
	std::vector<int> bodies;
	std::vector<double> cross_x, cross_y; // where the line as it came crosses each one's plane
	bool out = true, solid = false;
};

// (Stage 1690, 1743) the pass's stands_apart: how much a flat thing is met by its depth against the bodies the ray met
double stands_apart_of(int k, const ExactGroup &g) {
	double off = 0.0, from_k = shader::APART_PX;
	for (size_t j = 0; j < g.bodies.size() && j < 4; ++j) {
		off = std::max(off, std::abs(depth_of(g.bodies[j])));
		from_k = std::min(from_k, std::abs(depth_of(k) - depth_of(g.bodies[j])));
	}
	return std::clamp((std::min(off, from_k) - 1.0e-3) / shader::APART_PX, 0.0, 1.0);
}

ExactGroup exact_group(int root, double row, double nm, Line &line, bool alone = false, int spans_met = 0, const Branch *start = nullptr) {
	ExactGroup out;
	const double gap = shader::scene_vec(3).x;
	const std::vector<int> bodies = alone ? std::vector<int>{ root } : group_of(root);
	std::vector<Built> built(bodies.size());
	for (size_t i = 0; i < bodies.size(); ++i) {
		const int b = bodies[i];
		const double z = -static_cast<double>(shader::scene_vec(optics_layout::HEADER_VECS + b * optics_layout::BODY_VECS + 5).y) * gap + depth_of(b);
		build(built[i], b, core_at(b, row), nm, z);
	}
	// each member's frame from the outermost's: a place of the outermost's frame put back on the screen and then in its own
	const Frame &f0 = built[0].frame;
	const auto world_of = [&](const trace::Vec3 &p) {
		// the inverse of Frame::place for the outermost one
		const double lx = f0.axis + p.x / f0.cm, ly = f0.base - f0.sense * p.y / f0.cm;
		return trace::Vec3{ f0.pivot_x + (lx - f0.pivot_x) * f0.c - (ly - f0.pivot_y) * f0.s, f0.pivot_y + (lx - f0.pivot_x) * f0.s + (ly - f0.pivot_y) * f0.c, f0.z_axis + p.z / f0.cm };
	};
	std::vector<trace::Member> members;
	for (size_t i = 0; i < built.size(); ++i) {
		trace::Member m = built[i].member;
		if (i > 0) {
			const Frame &f = built[i].frame;
			m.scale = f.cm / f0.cm;
			// p' = scale R (p - offset): R from where the outermost's x goes in its frame, the offset from where its
			// origin goes (p' at p = 0 is -scale R offset)
			const trace::Vec3 w0 = world_of(trace::Vec3{ 0.0, 0.0, 0.0 }), wx = world_of(trace::Vec3{ 1.0, 0.0, 0.0 });
			const trace::Vec3 p0 = f.place(w0.x, w0.y, w0.z), px = f.place(wx.x, wx.y, wx.z);
			m.c = (px.x - p0.x) / m.scale;
			m.s = -(px.y - p0.y) / m.scale;
			m.offset = trace::Vec3{ -(m.c * p0.x - m.s * p0.y) / m.scale, -(m.s * p0.x + m.c * p0.y) / m.scale, -p0.z / m.scale };
		}
		m.level = level_of(bodies[i]) - level_of(bodies[0]);
		m.gone = (span_bit(bodies[i]) & spans_met) != 0; // (Stage 96: a bridge met in another layer is not met again)
		members.push_back(m);
	}
	// from well before the group, on the line, in the outermost's frame
	// (Stage 133: a branch, from where it was turned away, in the media it was held in there)
	const double back = start != nullptr ? 0.0 : 1000.0;
	const trace::Vec3 u = f0.way(line.ux, line.uy, line.uz), p = f0.place(line.x, line.y, line.z);
	const trace::Vec3 o{ p.x - back * u.x, p.y - back * u.y, p.z - back * u.z };
	const trace::GroupLanding l = start != nullptr ? trace::trace_group(members, start->at, start->toward, &start->here) : trace::trace_group(members, o, u);
	if (l.met == 0) {
		return out;
	}
	for (int k = 0; k < l.met; ++k) {
		const size_t m = static_cast<size_t>(l.order[static_cast<size_t>(k)]);
		Exact e;
		e.met = true;
		e.entry = (l.first - back) / f0.cm;
		e.pass = l.pass[m];
		e.absorbed = l.absorbed[m];
		e.turned = l.turned[m];
		e.chord = built[m].liquid && !built[m].prism ? l.chord[m] : 0.0;
		// (Stage 382) a member standing in another: the gas its traced way crossed (what lies in it, the gas over that; a
		// plain core of air at the ray's row, all of it); the outermost read where the ray met the group, as the pass does
		e.gas = m == 0 ? -1.0 : (built[m].lies ? l.gas[m] : (built[m].core == 1 && !built[m].prism ? l.chord[m] : 0.0));
		e.out = l.left;
		e.route = l.route[m];
		e.solid = l.solid == static_cast<int>(m);
		e.meetings = l.meetings[m];
		if (static_cast<int>(m) == l.m_member && l.m_share > 0.0) {
			// (Stage 109) its mirror, put on the screen as the line it leaves on is
			f0.back(l.m_at, l.m_toward, e.m_line);
			e.m_share = l.m_share;
		}
		for (size_t j = 0; j < l.forks.size(); ++j) {
			// (Stage 133) the clear surfaces' branches on its surfaces (the complex's first is the ray's mirror if the
			// complex is the first the ray met: exact_ray says)
			const trace::GroupLanding::Fork &f = l.forks[j];
			if (f.member == static_cast<int>(m) && f.share > 0.0) {
				Branch b;
				b.share = f.share;
				f0.back(f.at, f.toward, b.line);
				b.at = f.at;
				b.toward = f.toward;
				b.here = f.here;
				b.row = row;
				b.root = root;
				b.alone = alone;
				b.first = j == 0;
				b.order = static_cast<int>(j);
				e.branches.push_back(b);
			}
		}
		out.met.push_back(e);
		out.bodies.push_back(bodies[m]);
		const double z = built[m].frame.z_axis;
		const bool along = std::fabs(line.uz) > 1e-6;
		out.cross_x.push_back(along ? line.x + (z - line.z) * line.ux / line.uz : line.x);
		out.cross_y.push_back(along ? line.y + (z - line.z) * line.uy / line.uz : line.y);
	}
	out.out = l.left;
	out.solid = l.solid >= 0;
	f0.back(l.at, l.toward, line);
	for (size_t k = 0; k < out.met.size(); ++k) {
		if (out.met[k].solid) { // (Stage 476) where it ended, on the screen: which of its strata, as the pass finds it
			out.met[k].stratum = shader::stratum_of(out.bodies[k], shader::vec3(line.x, line.y, line.z));
		}
	}
	return out;
}

// `line` through body `body` alone (none standing in it), whose axis stands at the depth z_axis; the line it leaves on
// replaces `line`.
Exact exact_body(int body, double nm, double z_axis, Line &line) {
	const double row = std::fabs(line.uz) > 1e-6 ? line.y + (z_axis - line.z) * line.uy / line.uz : line.y;
	ExactGroup g = exact_group(body, row, nm, line, true);
	return g.met.empty() ? Exact{} : g.met[0];
}

// One ray of the room's light, from the eye straight in at (x, y), followed exactly through the one world
// (GAME_SPEC §12.3): layer by layer, the nearest first; every body of a layer where the ray's line, as it
// arrives, crosses the layer's plane; the layer's body that bends, the first the line meets, traced by
// exact_body. What it met, in the order it met it, and where it lands on the wall (across and up).
struct Met {
	int body = 0;
	double cross = 0.0, cross_y = 0.0;
	bool bent = false;
	double pass = 1.0, chord = 0.0;
	uint32_t route = 0;
	int core = 0;
	bool solid = false; // it ended in this body's sediment (Stage 30)
	double absorbed = 0.0; // what its glass took in (Stage 46)
	double m_share = 0.0, m_light = 0.0; // (Stage 109) its mirror (Exact's): its share, and its own ray's light
	std::vector<Branch> branches = {}; // (Stage 133) its later clear surfaces' branches (Exact's)
	int first = 0, hi = 0; // (Stage 133) its layer's bodies, where a branch's walk goes on from
	bool through_hand = false; // (and whether it was seen through what is in hand)
	double gas = -1.0; // (Stage 382) Exact's
	double stratum = 0.0; // (Stage 476) Exact's
};
// (Stage 109) where a mirror's own ray starts its walk: the line the first clear surface turned it back along, that
// body's layer (its bodies first to hi), and the walk's state there
inline bool stands_off(int body) {
	return shader::trace_bends(body) && std::abs(depth_of(body)) > 1.0e-3;
}
struct MirrorStart {
	Line line;
	int first = 0, hi = 0;
	bool through_hand = false; // (Stage 61: seen through what is in hand, a reflection of it is too)
	// (Stage 133) a later surface's branch: its state in the complex it starts in (none: the first surface's mirror,
	// which starts outside every body)
	const Branch *branch = nullptr;
	bool apart = false; // (Stage 1690) the body it started from is glassware standing off its layer's plane (shader::stands_off)
};
struct ExactRay {
	double x = 0.0, y = 0.0;
	std::vector<Met> met;
	int ways = 1; // in how many ways it could go on from a grating it met
	int m_index = -1; // (Stage 109) which of the met had the first clear surface
	MirrorStart mirror;
	// (Stage 584) each crystal's face it met: which of the met, and where its mirror's own ray starts
	std::vector<std::pair<int, MirrorStart>> faces;
};

// (a grating, Stage 29: the ray goes on in the order of `way`, turned across the ruling by that order times the
// wavelength over the pitch; the shader's own account of it is in native/game/shader/optics_pixel.glsl)
ExactRay exact_ray(double x, double y, double nm, int way = 0, const MirrorStart *from = nullptr) {
	using shader::scene_vec;
	ExactRay out;
	const int count = static_cast<int>(scene_vec(0).x);
	const shader::vec2 depths = shader::depths_at(shader::vec2(x, y)); // (Stage 290: a panel's pixel's, as at 1x; the pass's ray_met)
	const double wall = depths.x, gap = depths.y;
	const auto vec_of = [](int body, int which) { return scene_vec(optics_layout::HEADER_VECS + body * optics_layout::BODY_VECS + which); };
	const auto bends = [&](int body) { return vec_of(body, 5).w > 0.5 && (vec_of(body, 1).x < 0.5 || vec_of(body, 1).x > 1.5); };
	// (Stage 83) where a body's axis stands: its layer's plane, and its own depth from it
	const auto z_of = [&](int body) { return -static_cast<double>(vec_of(body, 5).y) * gap + depth_of(body); };
	// whether a line reaches a group ahead (Stage 83): the box of any of its bodies, its rectangle on the screen (which
	// holds it at any turn) and as deep as half its largest side either way of its axis
	const auto ahead = [&](int root, const Line &l) {
		for (const int b : group_of(root)) {
			const shader::vec4 rect = vec_of(b, 0);
			const double d = 0.5 * std::max(static_cast<double>(rect.z), static_cast<double>(rect.w)) + 2.0, zb = z_of(b);
			const double lo[3] = { rect.x - 2.0, rect.y - 2.0, zb - d }, hi[3] = { static_cast<double>(rect.x) + rect.z + 2.0, static_cast<double>(rect.y) + rect.w + 2.0, zb + d };
			const double o[3] = { l.x, l.y, l.z }, v[3] = { l.ux, l.uy, l.uz };
			double t0 = -1e300, t1 = 1e300;
			bool misses = false;
			for (int i = 0; i < 3; ++i) {
				if (std::fabs(v[i]) < 1e-12) {
					misses = misses || o[i] < lo[i] || o[i] > hi[i];
					continue;
				}
				const double ta = (lo[i] - o[i]) / v[i], tb = (hi[i] - o[i]) / v[i];
				t0 = std::max(t0, std::min(ta, tb));
				t1 = std::min(t1, std::max(ta, tb));
			}
			if (!misses && t0 <= t1 && t1 > 0.0) {
				return true;
			}
		}
		return false;
	};
	// whether a line can meet a group (Stage 83): glassware, by its box; a body made to no standard (a cylinder with no
	// end, bounded by its rows alone), where the line crosses its plane within its rows
	const std::vector<const glass::Vessel *> &made = shader::current->vessels;
	// (Stage 96: and a body made from a path, a tube's section: closed at its ends, found by its box as glassware is,
	// as the pass finds it: the head's mark)
	const auto glassware = [&](int b) {
		const std::vector<double> &head = shader::current->shapes_exact;
		const size_t at = static_cast<size_t>(b) * optics_layout::SHAPE_BLOCK * 4;
		return (static_cast<size_t>(b) < made.size() && made[static_cast<size_t>(b)] != nullptr) || (head.size() >= at + optics_layout::SHAPE_BLOCK * 4 && head[at + 1] > 1.5);
	};
	const auto reaches = [&](int root, const Line &l) {
		if (glassware(root)) {
			return ahead(root, l);
		}
		if (!(l.uz > 1e-6)) {
			return false;
		}
		const shader::vec4 rect = vec_of(root, 0);
		const double row = l.y + (z_of(root) - l.z) * l.uy / l.uz;
		return row >= rect.y && row <= static_cast<double>(rect.y) + rect.w;
	};
	const auto loose_box = [&](int k, const Line &l) {
		const shader::vec4 rect = vec_of(k, 0);
		const double grow = 0.5 * std::max(static_cast<double>(rect.z), static_cast<double>(rect.w)) + 2.0, zk = z_of(k);
		const double lo[3] = { rect.x - grow, rect.y - grow, zk - grow }, hi[3] = { static_cast<double>(rect.x) + rect.z + grow, static_cast<double>(rect.y) + rect.w + grow, zk + grow };
		const double o[3] = { l.x, l.y, l.z }, v[3] = { l.ux, l.uy, l.uz };
		double t0 = -1e300, t1 = 1e300;
		for (int i = 0; i < 3; ++i) {
			if (std::fabs(v[i]) < 1e-12) {
				if (o[i] < lo[i] || o[i] > hi[i]) {
					return false;
				}
				continue;
			}
			const double ta = (lo[i] - o[i]) / v[i], tb = (hi[i] - o[i]) / v[i];
			t0 = std::max(t0, std::min(ta, tb));
			t1 = std::min(t1, std::max(ta, tb));
		}
		return t0 <= t1 && t1 > 0.0;
	};
	Line line{ x, y, -1.0e5, 0.0, 0.0, 1.0 };
	bool lands = true, cut_off = false;
	// (Stage 61) whether the ray has met something in hand: from there on the panels are not in its way, as the
	// pass's own (ray_met)
	bool through_hand = shader::hand_over(shader::vec2(x, y)); // (its pixel within what is in hand's outline)
	const auto panel = [&](int body) { return (static_cast<int>(vec_of(body, 3).w) & shader::PANEL_BIT) != 0; };
	// (Stage 290) at a pixel past the view's part of the screen, the bench's bodies out of its way (the pass's ray_met)
	const bool beyond = shader::beyond_view(shader::vec2(x, y));
	const auto past = [&](int body) { return beyond && shader::of_view(body); };
	// each body of a complex the ray met, where the line `from` crosses its plane
	int spans_met = 0; // (Stage 96) the bridges it has met: each one vessel, in whichever of its layers
	// (Stage 109) the first clear surface's mirror (a mirror's own ray has none of its own)
	const auto note_mirror = [&](const Exact &e, int first, int hi, int body) {
		if (from == nullptr && out.m_index < 0 && e.m_share > 0.0) {
			out.m_index = static_cast<int>(out.met.size());
			out.mirror = MirrorStart{ e.m_line, first, hi, through_hand };
			out.mirror.apart = stands_off(body);
		}
	};
	const auto put_group = [&](const ExactGroup &g, bool gone, const Line &arrive, int first, int hi) {
		for (size_t i = 0; i < g.met.size(); ++i) {
			const Exact &e = g.met[i];
			const int b = g.bodies[i];
			spans_met |= span_bit(b);
			const double zb = z_of(b), cx = arrive.x + (zb - arrive.z) * arrive.ux / arrive.uz, cy = arrive.y + (zb - arrive.z) * arrive.uy / arrive.uz;
			note_mirror(e, first, hi, b);
			out.met.push_back(Met{ b, cx, cy, true, e.pass, e.chord, e.route + (gone ? 0x80000000u : 0u), core_at(b, cy), e.solid, e.absorbed, from == nullptr ? e.m_share : 0.0, 0.0, from == nullptr ? e.branches : std::vector<Branch>{}, first, hi, through_hand });
			out.met.back().gas = e.gas;
			out.met.back().stratum = e.stratum;
		}
	};
	// (Stage 114, the user's rules) from the eye in, a layer at a time and each layer once: in a layer the complex the line
	// meets first and the layer's flat things where the line as it arrives crosses their planes, then the layers behind;
	// turned back toward the eye or sideways, the layers in front of the one that turned it, the nearest thing of each,
	// while it comes on toward the eye; then the room. Nothing meets another thing of its own layer.
	bool back = false, done = false, own_flats = false;
	int last = count - 1, next_up = count;
	if (from != nullptr) {
		// (Stage 109) a mirror's own ray: from its surface, to the layers in front of its body's (turned back toward the eye
		// or sideways) or behind it
		// (Stage 133, the user: after a reflection the accounting starts again: no bridge met, nothing seen through what
		// is in hand; a layer it passed may be met again, the same body too)
		line = from->line;
		through_hand = from->through_hand;
		spans_met = 0;
		last = from->first - 1;
		// (Stage 1616, inbox q1736: a layer only a depth) heading away, its own layer's flat things behind where it starts
		// first, by their depth (the pass's own_flats)
		own_flats = from->branch == nullptr && line.uz > 0.05 && from->apart;
		if (own_flats) {
			last = from->hi;
		}
		next_up = from->hi + 1;
		if (from->branch != nullptr) {
			// (Stage 133) a later surface's branch: out of its own complex first, from its state there, its bodies met
			// where it starts
			const Line start = line;
			const ExactGroup g = exact_group(from->branch->root, from->branch->row, nm, line, from->branch->alone, 0, from->branch);
			for (size_t i = 0; i < g.met.size(); ++i) {
				const Exact &e = g.met[i];
				spans_met |= span_bit(g.bodies[i]);
				out.met.push_back(Met{ g.bodies[i], start.x, start.y, true, e.pass, e.chord, e.route, core_at(g.bodies[i], start.y), e.solid, e.absorbed });
				out.met.back().gas = e.gas;
				out.met.back().stratum = e.stratum;
			}
			done = !g.out;
			// (Stage 1616) leaving heading away: its own layer's flat things behind where it left first (the pass's own_flats)
			own_flats = !done && !g.solid && line.uz > 0.05 && from->apart;
			if (own_flats) {
				last = from->hi;
			}
		}
		back = line.uz <= 0.05;
		if (back || done) {
			lands = false;
			out.x = 100000.0;
			out.y = line.y;
		}
	}
	for (int walk = 0; walk < 16 && !done; ++walk) {
		if ((!back && last < 0) || (back && next_up >= count)) {
			break;
		}
		int first = back ? next_up : last, hi = first;
		const double layer = vec_of(first, 5).y, z = -layer * gap;
		while (!back && first > 0 && vec_of(first - 1, 5).y == layer) {
			--first;
		}
		while (back && hi + 1 < count && vec_of(hi + 1, 5).y == layer) {
			++hi;
		}
		if (back) {
			// the nearest thing of this layer in front: a complex by its surfaces, a flat thing as a box as deep as it is wide
			next_up = hi + 1;
			double best = 1e30, where_x = 0.0, where_y = 0.0;
			int which = -1;
			ExactGroup g_best;
			Line line_best = line;
			for (int k = first; k <= hi; ++k) {
				if (in_complex(k) || shader::hidden(k) || panel(k) || past(k)) {
					continue;
				}
				const double zk = z_of(k);
				const shader::vec4 rect = vec_of(k, 0);
				if (bends(k)) {
					if (glassware(k) ? !ahead(k, line) : !loose_box(k, line)) {
						continue;
					}
					Line trial = line;
					const ExactGroup g = exact_group(k, std::fabs(line.uz) > 1e-6 ? line.y + (zk - line.z) * line.uy / line.uz : line.y, nm, trial, false, spans_met);
					if (!g.met.empty() && g.met[0].entry > 1e-3 && g.met[0].entry < best) {
						best = g.met[0].entry;
						which = k;
						g_best = g;
						line_best = trial;
						where_x = line.x + g.met[0].entry * line.ux;
						where_y = line.y + g.met[0].entry * line.uy;
					}
					continue;
				}
				const double d = 0.5 * rect.z;
				const double lo[3] = { rect.x, rect.y, zk - d }, top[3] = { static_cast<double>(rect.x) + rect.z, static_cast<double>(rect.y) + rect.w, zk + d };
				const double o[3] = { line.x, line.y, line.z }, v[3] = { line.ux, line.uy, line.uz };
				double t0 = -1e300, t1 = 1e300;
				int axis = -1;
				bool misses = false;
				for (int i = 0; i < 3; ++i) {
					if (std::fabs(v[i]) < 1e-12) {
						misses = misses || o[i] < lo[i] || o[i] > top[i];
						continue;
					}
					const double ta = (lo[i] - o[i]) / v[i], tb = (top[i] - o[i]) / v[i];
					if (std::min(ta, tb) > t0) {
						t0 = std::min(ta, tb);
						axis = i;
					}
					t1 = std::min(t1, std::max(ta, tb));
				}
				if (misses || !(t0 <= t1) || !(t1 > 0.0) || !(t0 > 1e-3) || !(t0 < best)) {
					continue;
				}
				const double hx = line.x + t0 * line.ux, hy = line.y + t0 * line.uy, hz = line.z + t0 * line.uz;
				double px = std::clamp(hx, rect.x + 1e-3, static_cast<double>(rect.x) + rect.z - 1e-3), py = std::clamp(hy, rect.y + 1e-3, static_cast<double>(rect.y) + rect.w - 1e-3);
				if (axis == 0) {
					px = rect.x + std::clamp((hz - lo[2]) / std::max(2.0 * d, 1e-6), 1e-4, 1.0 - 1e-4) * rect.z; // a side: its width along its depth
				} else if (axis == 1) {
					py = line.uy > 0.0 ? rect.y + 1e-3 : static_cast<double>(rect.y) + rect.w - 1e-3; // its top or its bottom
				}
				if (shader::layer_at(k, shader::vec2(px, py), 1.0e-3, 1.0e-3).cover > 0.5) {
					best = t0;
					which = k;
					where_x = px;
					where_y = py;
				}
			}
			if (which < 0) {
				continue;
			}
			if (bends(which)) {
				// (where it met the first of them: as the pass's own puts it)
				for (size_t i = 0; i < g_best.met.size(); ++i) {
					const Exact &e = g_best.met[i];
					spans_met |= span_bit(g_best.bodies[i]);
					note_mirror(e, first, hi, g_best.bodies[i]);
					out.met.push_back(Met{ g_best.bodies[i], where_x, where_y, true, e.pass, e.chord, e.route, core_at(g_best.bodies[i], where_y), e.solid, e.absorbed, from == nullptr ? e.m_share : 0.0, 0.0, from == nullptr ? e.branches : std::vector<Branch>{}, first, hi, through_hand });
					out.met.back().gas = e.gas;
					out.met.back().stratum = e.stratum;
				}
				line = line_best;
				// it ended in it, or heads away again (the layers behind were all walked): the room
				done = !g_best.out || g_best.solid || line.uz > 0.05;
			} else {
				out.met.push_back(Met{ which, where_x, where_y, false, 1.0, 0.0, 0u, 0 });
				line.x += (best + 1e-3) * line.ux;
				line.y += (best + 1e-3) * line.uy;
				line.z += (best + 1e-3) * line.uz;
			}
			continue;
		}
		// heading away: the layer's complex its line meets first, a complex by its first
		const Line arrive = line;
		int hit = -1;
		double nearest = 1e30;
		for (int k = first; k <= last && !own_flats; ++k) {
			if (bends(k) && !in_complex(k) && !(through_hand && panel(k)) && !past(k) && reaches(k, line)) {
				Line trial = line;
				const ExactGroup g = exact_group(k, line.y + (z_of(k) - line.z) * line.uy / line.uz, nm, trial, false, spans_met);
				if (!g.met.empty() && g.met[0].entry < nearest) {
					nearest = g.met[0].entry;
					hit = k;
				}
			}
		}
		const bool hand_layer = layer > 0.5;
		bool gone = false;
		// (Stage 1616, inbox q1736: a layer only a depth) the complex met, ahead of the layer's flat things: each is met by
		// its depth against it (the pass's own: in front of where the ray went in, on the line as it arrives; within it, on
		// the line inside it; behind where it came out, on the line it left by, or not at all where it did not come out so)
		Line hit_line = arrive;
		ExactGroup hit_group;
		double in_x = 0.0, in_y = 0.0, in_z = 0.0;
		if (hit >= 0) {
			hit_group = exact_group(hit, arrive.y + (z_of(hit) - arrive.z) * arrive.uy / arrive.uz, nm, hit_line, false, spans_met);
			const double entry = hit_group.met.empty() ? 0.0 : hit_group.met[0].entry;
			in_x = arrive.x + entry * arrive.ux;
			in_y = arrive.y + entry * arrive.uy;
			in_z = arrive.z + entry * arrive.uz;
		}
		for (int k = last; k >= first && !gone; --k) {
			if ((through_hand && panel(k)) || past(k)) {
				continue;
			}
			const double zk = z + depth_of(k);
			if (own_flats && (bends(k) || !(zk > arrive.z + 1.0e-3))) {
				continue;
			}
			double cross_k = arrive.x + (zk - arrive.z) * arrive.ux / arrive.uz, cross_ky = arrive.y + (zk - arrive.z) * arrive.uy / arrive.uz;
			if (const double apart_k = hit >= 0 && k != hit && !bends(k) ? stands_apart_of(k, hit_group) : 0.0; apart_k > 0.0) { // (the pass's own)
				const double rests_x = cross_k, rests_y = cross_ky;
				if (zk > in_z && zk < hit_line.z) {
					const double along_it = std::clamp((zk - in_z) / std::max(hit_line.z - in_z, 1.0e-6), 0.0, 1.0);
					cross_k = in_x + (hit_line.x - in_x) * along_it;
					cross_ky = in_y + (hit_line.y - in_y) * along_it;
				} else if (zk >= hit_line.z && zk > in_z) {
					if (!hit_group.out || hit_group.solid || hit_line.uz <= 0.05) {
						if (apart_k > 0.5) {
							continue;
						}
					} else {
						cross_k = hit_line.x + (zk - hit_line.z) * hit_line.ux / hit_line.uz;
						cross_ky = hit_line.y + (zk - hit_line.z) * hit_line.uy / hit_line.uz;
					}
				}
				cross_k = rests_x + (cross_k - rests_x) * apart_k;
				cross_ky = rests_y + (cross_ky - rests_y) * apart_k;
			}
			if (hand_layer && (k == hit || (!bends(k) && shader::layer_at(k, shader::vec2(cross_k, cross_ky), 1.0e-3, 1.0e-3).cover > 0.5))) {
				through_hand = true; // (after this layer)
			}
			if (k == hit) {
				const ExactGroup &g = hit_group;
				line = hit_line;
				gone = !g.out || line.uz <= 0.05;
				put_group(g, gone, arrive, first, last);
				if (gone) {
					lands = false;
					out.x = 100000.0;
					out.y = line.y;
					// turned back toward the eye or sideways: on to the layers in front
					back = g.out && !g.solid;
					done = !back;
					next_up = last + 1;
				}
			} else if (!bends(k)) {
				const shader::vec4 rect = vec_of(k, 0);
				if (vec_of(k, 1).x > 5.5 && cross_k >= rect.x && cross_k <= static_cast<double>(rect.x) + rect.z && cross_ky >= rect.y && cross_ky <= static_cast<double>(rect.y) + rect.w) {
					out.ways = shader::GRATING_WAYS;
					const double across = line.ux + shader::way_order(way) * nm / std::max(static_cast<double>(vec_of(k, 2).x), 1.0), sine2 = across * across + line.uy * line.uy;
					line.x = cross_k;
					line.y = cross_ky;
					line.z = zk;
					if (sine2 >= 0.9975) {
						// an order that does not leave the grating
						out.met.push_back(Met{ k, cross_k, cross_ky, false, 0.0, 0.0, 0u, 0 });
						lands = false;
						cut_off = true;
						done = true;
						out.x = 100000.0;
						out.y = line.y;
						break;
					}
					line.ux = across;
					line.uz = std::sqrt(1.0 - sine2);
					out.met.push_back(Met{ k, cross_k, cross_ky, false, shader::GRATING_PASS, 0.0, 0u, 0 });
				} else {
					out.met.push_back(Met{ k, cross_k, cross_ky, false, 1.0, 0.0, 0u, 0 });
					// (Stage 584, GAME_SPEC §12.3 "A crystal's face is a mirror") a crystal's face turns its share away, a ray of its
					// own (as the pass's ray_met: where the ray's line covers it)
					const shader::vec4 form = vec_of(k, 1);
					if (from == nullptr && form.x > 3.5 && form.x < 4.5 && form.w > -1.5 && form.w < -0.5) {
						const int faces = shader::set_of(k) * optics_layout::ROWS_PER_SET * optics_layout::ROW;
						const double k_face = shader::row_at(faces + optics_layout::LIQUID_K_ROW * optics_layout::ROW, nm);
						const shader::Layer l = shader::layer_at(k, shader::vec2(cross_k, cross_ky), 1.0e-3, 1.0e-3);
						const shader::vec4 face = k_face > 0.0 && l.cover > 0.5 && l.solid > 0.0 ? shader::print_face(vec_of(k, 2), shader::vec2(cross_k, cross_ky)) : shader::vec4(0.0, 0.0, 0.0, 0.0);
						const double cos_face = -(arrive.ux * face.x + arrive.uy * face.y + arrive.uz * face.z);
						if (face.w > 0.5 && cos_face > 0.0) {
							Met &m = out.met.back();
							m.m_share = l.solid * chem::optics::fresnel_reflectance(1.0, 0.0, shader::row_at(faces + optics_layout::LIQUID_INDEX_ROW * optics_layout::ROW, nm), k_face, cos_face);
							const Line turned{ cross_k, cross_ky, zk, arrive.ux + 2.0 * cos_face * face.x, arrive.uy + 2.0 * cos_face * face.y, arrive.uz + 2.0 * cos_face * face.z };
							out.faces.emplace_back(static_cast<int>(out.met.size()) - 1, MirrorStart{ turned, first, last, through_hand, nullptr, std::abs(depth_of(k)) > 1.0e-3 });
						}
					}
				}
			}
		}
		last = first - 1;
		own_flats = false;
	}
	if (const double side = shader::scene_vec(3).z; side > 0.0 && !cut_off) {
		// in a room (Stage 33): to whichever face it comes to, as the pass's own ray does
		const shader::vec3 comes = shader::room_exit(shader::vec3(line.x, line.y, line.z), shader::vec3(line.ux, line.uy, line.uz), wall, side, shader::scene_vec(3).w);
		if (comes.x < 0.5) {
			out.x = comes.y;
			out.y = comes.z;
		} else if (const shader::vec3 face = shader::scene_vec(8).w > 0.0 ? shader::room_face(shader::vec3(line.x, line.y, line.z), shader::vec3(line.ux, line.uy, line.uz), wall, side) : shader::vec3(-1.0, 0.0, 0.0); face.x >= 0.0) {
			// (Stage 78) a face, ruled, its edge cells with it: where on it, put as the pass puts it
			out.x = optics_layout::FACE_X + face.x * optics_layout::FACE_STRIDE + face.y;
			out.y = optics_layout::FACE_Y + face.z;
		} else {
			out.x = comes.x > 1.5 ? -100000.0 : 100000.0;
			out.y = line.y;
		}
	} else if (lands) {
		out.x = line.x + (wall - line.z) * line.ux / line.uz;
		out.y = line.y + (wall - line.z) * line.uy / line.uz;
	}
	for (size_t i = 0; i < out.met.size(); ++i) {
		Met &m = out.met[i];
		if (std::any_of(out.faces.begin(), out.faces.end(), [&](const auto &f) { return f.first == static_cast<int>(i); })) {
			continue; // (Stage 584: a crystal's face, its own mirror)
		}
		if (static_cast<int>(i) != out.m_index) {
			m.m_share = 0.0; // (a later complex's first clear surface: a branch, Stage 133)
		} else {
			// (its mirror: the first of its branches)
			m.branches.erase(std::remove_if(m.branches.begin(), m.branches.end(), [](const Branch &b) { return b.first; }), m.branches.end());
		}
	}
	return out;
}

// (Stage 294) the wall the ray being read reads, by the table the shared source chose for its pixel (shader::wall_base):
// the room's (at the view) or, from past the view while zoomed, the screen's own; as drawn, and behind glass or not
struct WallRead {
	const std::vector<float> *drawn, *glass;
	shader::vec4 bench;
};
WallRead wall_read() {
	const OpticsScene &scene = *shader::current;
	const int base = shader::wall_base;
	if (scene.screen_wall_base > 0 && base >= scene.screen_wall_base) {
		const bool behind = base == scene.screen_glass_base && scene.screen_glass_base != scene.screen_wall_base;
		return { &scene.screen_drawn, behind ? &scene.screen_drawn_glass : nullptr, shader::vec4(scene.screen_bench[0], scene.screen_bench[1], scene.screen_bench[2], scene.screen_bench[3]) };
	}
	return { &scene.drawn, base != 0 ? &scene.drawn_glass : nullptr, shader::scene_vec(1) };
}

// the wall at a point, from what is drawn on it (not from the renderer's table): the bench or the room,
// then each shape in painting order
double drawn_at(double x, double y) {
	if (shader::band_range == 1) {
		return 1.0; // the long-wave room is one black body (Stage 46)
	}
	// (as the wall's table has it: far off to either side, where a ray that never reaches the wall is put; and
	// beyond the screen's edges, the wall's plane as the room says. Stage 33: the truth read the darkness beside
	// the bench at both, where the pass read the room.)
	const OpticsScene &scene = *shader::current;
	if (const shader::vec4 f = shader::scene_vec(8); x >= 0.5 * optics_layout::FACE_X && f.w > 0.0) {
		// (Stage 78) a face of the room, ruled: on a line each way, or off them (the truth's own reading of its place)
		const double k = std::floor((x - optics_layout::FACE_X) / optics_layout::FACE_STRIDE);
		const double u = x - optics_layout::FACE_X - k * optics_layout::FACE_STRIDE, v = y - optics_layout::FACE_Y;
		const auto on = [&](double a) { return a - std::floor(a / f.w) * f.w < f.z; };
		const double side = shader::scene_vec(3).z, cell = shader::scene_vec(3).w;
		const auto edge = [&](double a) { return a < cell || a > side - cell; };
		return edge(u) || edge(v) ? scene.far_left : on(u) || on(v) ? f.y : f.x; // (the black of the edge cells: the table's far left)
	}
	if (std::fabs(x) >= 5.0e4) {
		return x < 0.0 ? scene.far_left : scene.far_right;
	}
	if (scene.wall_beyond >= 0.0 && (x < 0.0 || x >= optics_layout::WALL_COLUMNS || y < 0.0 || y >= optics_layout::WALL_ROWS)) {
		return scene.wall_beyond;
	}
	const WallRead wall = wall_read(); // (Stage 294)
	const shader::vec4 head = shader::scene_vec(0), bench = wall.bench;
	double seen = x >= bench.x && x < bench.x + bench.z && y >= bench.y && y < bench.y + bench.w ? head.y : head.z;
	const std::vector<float> &d = *wall.drawn;
	for (size_t k = 0; k + 4 < d.size(); k += 5) {
		if (x >= d[k] && x < static_cast<double>(d[k]) + d[k + 2] && y >= d[k + 1] && y < static_cast<double>(d[k + 1]) + d[k + 3]) {
			seen = d[k + 4];
		}
	}
	if (wall.glass != nullptr) { // (Stage 61) behind glass: what is drawn there only, over it
		const std::vector<float> &g = *wall.glass;
		for (size_t k = 0; k + 4 < g.size(); k += 5) {
			if (x >= g[k] && x < static_cast<double>(g[k]) + g[k + 2] && y >= g[k + 1] && y < static_cast<double>(g[k + 1]) + g[k + 3]) {
				seen = g[k + 4];
			}
		}
	}
	return seen;
}

// the wall over a small square of the screen, exactly: what is drawn is rectangles, so the square is cut at
// their edges into cells, each one radiance, read by drawn_at at its middle (Stage 22: a line thinner than
// the truth's own samples was counted by how many of them it caught)
double drawn_over(double x0, double x1, double y0, double y1) {
	if (shader::band_range == 1) {
		return 1.0; // the long-wave room is one black body (Stage 46)
	}
	const WallRead wall = wall_read(); // (Stage 294)
	const shader::vec4 bench = wall.bench;
	std::vector<double> xs{ x0, x1 }, ys{ y0, y1 };
	const auto cut = [](std::vector<double> &at, double lo, double hi, double v) {
		if (v > lo && v < hi) {
			at.push_back(v);
		}
	};
	cut(xs, x0, x1, bench.x);
	cut(xs, x0, x1, bench.x + bench.z);
	cut(ys, y0, y1, bench.y);
	cut(ys, y0, y1, bench.y + bench.w);
	for (const double edge : { 0.0, static_cast<double>(optics_layout::WALL_COLUMNS) }) {
		cut(xs, x0, x1, edge); // (the screen's own edges: beyond them is the room's plane)
	}
	for (const double edge : { 0.0, static_cast<double>(optics_layout::WALL_ROWS) }) {
		cut(ys, y0, y1, edge);
	}
	const std::vector<float> &d = *wall.drawn;
	for (size_t k = 0; k + 4 < d.size(); k += 5) {
		if (d[k] < x1 && d[k] + d[k + 2] > x0 && d[k + 1] < y1 && d[k + 1] + d[k + 3] > y0) {
			cut(xs, x0, x1, d[k]);
			cut(xs, x0, x1, static_cast<double>(d[k]) + d[k + 2]);
			cut(ys, y0, y1, d[k + 1]);
			cut(ys, y0, y1, static_cast<double>(d[k + 1]) + d[k + 3]);
		}
	}
	std::sort(xs.begin(), xs.end());
	std::sort(ys.begin(), ys.end());
	double sum = 0.0;
	for (size_t i = 0; i + 1 < xs.size(); ++i) {
		for (size_t j = 0; j + 1 < ys.size(); ++j) {
			const double w = (xs[i + 1] - xs[i]) * (ys[j + 1] - ys[j]);
			if (w > 0.0) {
				sum += w * drawn_at(0.5 * (xs[i] + xs[i + 1]), 0.5 * (ys[j] + ys[j + 1]));
			}
		}
	}
	return sum / ((x1 - x0) * (y1 - y0));
}

// A screen's light over a sample (Stage 42; GAME_SPEC §12.1: image weights), by the truth's own reading: each of
// its pixels' subpixels in turn, its weight as the screen drives it (the scene's image_weights) times how much of
// the sample it covers, times its primary's light; as a multiple of the room's light over the part of the sample
// the screen covers (`cover`), as a layer's glow is.
double truth_image_glow(const OpticsScene &scene, int body, double px, double py, double across, double up, double nm, double cover) {
	using namespace optics_layout;
	if (!(cover > 0.0)) {
		return 0.0;
	}
	const float *rect = &scene.table[static_cast<size_t>(HEADER_VECS + body * BODY_VECS + RECT) * 4];
	const int img = static_cast<int>(scene.table[static_cast<size_t>(HEADER_VECS + body * BODY_VECS + MORE) * 4]);
	const float *head = &scene.images[static_cast<size_t>(img) * 4];
	const int w = static_cast<int>(head[0]), h = static_cast<int>(head[1]);
	const double fill_x = head[2], fill_y = head[3];
	const size_t weights = static_cast<size_t>(head[6]);
	const std::array<std::array<double, 401>, 3> &light = optics_screen_primaries();
	const int k = std::clamp(static_cast<int>(std::floor(nm - 380.0)), 0, 399);
	const double t = std::clamp(nm - 380.0 - k, 0.0, 1.0);
	// the sample in the image's pixels
	const double pw = static_cast<double>(rect[2]) / w, ph = static_cast<double>(rect[3]) / h;
	const double x0 = (px - 0.5 * across - rect[0]) / pw, x1 = (px + 0.5 * across - rect[0]) / pw;
	const double y0 = (py - 0.5 * up - rect[1]) / ph, y1 = (py + 0.5 * up - rect[1]) / ph;
	const auto overlap = [](double a0, double a1, double b0, double b1) { return std::max(0.0, std::min(a1, b1) - std::max(a0, b0)); };
	double sum = 0.0;
	for (int j = std::max(0, static_cast<int>(std::floor(y0))); j < h && j <= static_cast<int>(std::floor(y1)); ++j) {
		const double down = overlap(y0, y1, j + 0.5 * (1.0 - fill_y), j + 0.5 * (1.0 + fill_y));
		if (down <= 0.0) {
			continue;
		}
		for (int i = std::max(0, static_cast<int>(std::floor(x0))); i < w && i <= static_cast<int>(std::floor(x1)); ++i) {
			for (int c = 0; c < 3; ++c) {
				// subpixel c: the c-th third of the pixel across, fill of it lit, its gaps evenly on each side
				const double third = 1.0 / 3.0, gap = 0.5 * third * (1.0 - fill_x);
				const double across_lit = overlap(x0, x1, i + c * third + gap, i + (c + 1) * third - gap);
				const double weight = scene.image_weights[weights + (static_cast<size_t>(j) * static_cast<size_t>(w) + static_cast<size_t>(i)) * 3 + static_cast<size_t>(c)];
				const double primary = light[static_cast<size_t>(c)][static_cast<size_t>(k)] * (1.0 - t) + light[static_cast<size_t>(c)][static_cast<size_t>(k + 1)] * t;
				sum += weight * across_lit * down * primary;
			}
		}
	}
	return sum / ((x1 - x0) * (y1 - y0) * cover);
}

// what one ray of the room's light brings at nm, at the point p of the screen (`size` across, for the
// bodies' outlines): the truth's own tracing through every body, and its own reading of the wall; each body
// read where the ray met it, gathered from the eye inward
// (`every`: every branch, the truth; else the pass's beam's own: the first surface's mirror and, of the later branches,
// the one the beam walks, the strongest by its share times what the bodies met before its own passed, chosen as the pass
// chooses; the rest the room's mean, as the beam shows them (Stage 133: the corrections bring them, O27))
double exact_through(const shader::vec2 &p, double size, double nm, bool every = true) {
	const shader::Path q = shader::path_of(p, size);
	// beside every body, and behind what bends nothing, the wall itself as the screen has it, over the sample
	const double half = 0.5 * size;
	if (q.layers == 0 || (q.refractor < 0 && !q.ways)) {
		return shader::along(q, nm, 1.0, 0.0, 0.0, false, size > 1.0e-3 ? drawn_over(p.x - half, p.x + half, p.y - half, p.y + half) : drawn_at(p.x, p.y));
	}
	const double room = shader::room_front();
	// what a ray brings: what it met, from the eye inward, times the wall where it lands, and what they put in
	const auto shade = [&](const ExactRay &ray) {
		double a = 1.0, b = 0.0;
		for (const Met &m : ray.met) {
			shader::Layer l = shader::layer_at(m.body, shader::vec2(m.cross, m.cross_y), size, size);
			double chord = m.chord;
			if (m.bent) {
				l.haze = shader::haze_along(m.body, m.chord, m.cross, m.cross_y, shader::held_at(shader::HEADER_VECS + m.body * shader::BODY_VECS, m.cross_y)); // along its own path through the liquid (Stage 26)
				if (m.gas >= 0.0) {
					l.gas_cm = m.gas; // (Stage 382: a member's gas along its traced way)
				}
				if (shader::lies_in(m.body)) {
					// what lies in it is traced (Stage 30): its sediment is where the ray ended, lit by the room
					// through the liquid there and back
					l.solid = m.solid ? 1.0 : 0.0;
					chord = m.solid ? 2.0 * m.chord : m.chord;
				}
			}
			// (Stage 476) where it ended in its sediment, its stratum's colour; (Stage 487) none of it its sediment, what it
			// holds up's
			const double how = m.bent ? (m.solid && shader::lies_in(m.body) ? 3.0 + m.stratum : 1.0) : (l.solid > 0.0 ? 3.0 : 1.0);
			const int start = shader::sediment_set(m.body, how) * optics_layout::ROWS_PER_SET * optics_layout::ROW;
			const double per_cm = shader::liquid_at(m.body, start, nm, shader::vec2(m.cross, m.cross_y));
			double glow = shader::row_at(start + optics_layout::GLOW_ROW * optics_layout::ROW, nm);
			if (glow < 0.0) {
				glow = truth_image_glow(*shader::current, m.body, m.cross, m.cross_y, size, size, nm, l.solid); // a screen's: its image's (Stage 42)
			}
			double depth = per_cm * (m.bent ? chord : l.depth_cm + l.glowing) + shader::gas_depth(l, start, nm);
			if (!m.bent && shader::flame_parted(l)) {
				const shader::vec2 f = shader::flame_parts(l, glow, per_cm, nm); // (Stage 648: a flame's parts)
				glow = f.x;
				depth = f.y;
			}
			const shader::vec2 does = shader::body_does(l, shader::row_at(start + optics_layout::ROW, nm), shader::haze_colour(m.body, start, m.cross, m.cross_y, m.chord, nm), glow, shader::row_at(start + 2 * optics_layout::ROW, nm),
					depth, m.pass, m.absorbed, room, shader::vec2(m.m_share, m.m_share * m.m_light), shader::heat_of(m.body, start, shader::vec2(m.cross, m.cross_y), nm));
			b += a * does.y;
			a *= does.x;
		}
		return a * drawn_at(ray.x, ray.y) + b;
	};
	// (through a grating: every way the ray goes on in, each by its share)
	double total = 0.0;
	int ways = 1;
	for (int way = 0; way < ways; ++way) {
		ExactRay ray = exact_ray(p.x, p.y, nm, way);
		ways = way == 0 ? ray.ways : ways;
		if (ray.m_index >= 0) {
			// (Stage 109) the first clear surface's mirror: a ray of its own, walked from it as a ray a mercury mirror turns
			// back is; what it brings, to that body
			const ExactRay mirror = exact_ray(p.x, p.y, nm, way, &ray.mirror);
			ray.met[static_cast<size_t>(ray.m_index)].m_light = shade(mirror);
		}
		// (Stage 584) each crystal's face it met: its mirror's own ray, walked
		for (const auto &[i, start] : ray.faces) {
			ray.met[static_cast<size_t>(i)].m_light = shade(exact_ray(p.x, p.y, nm, way, &start));
		}
		if (!every && !ray.faces.empty()) {
			// the pass's one mirror (ray_met): in the order met, a face whose share passes the mirror's before it takes the walk,
			// that one's share showing the wall's light at the pixel; a face whose share does not, none
			int walked = -1;
			for (size_t i = 0; i < ray.met.size(); ++i) {
				Met &m = ray.met[i];
				const bool face = std::any_of(ray.faces.begin(), ray.faces.end(), [&](const auto &f) { return f.first == static_cast<int>(i); });
				if (static_cast<int>(i) == ray.m_index && walked < 0) {
					walked = static_cast<int>(i);
				} else if (face && m.m_share > (walked >= 0 ? ray.met[static_cast<size_t>(walked)].m_share : 0.0)) {
					if (walked >= 0) {
						ray.met[static_cast<size_t>(walked)].m_light = shader::wall_point(p);
					}
					walked = static_cast<int>(i);
				} else if (face) {
					m.m_share = 0.0;
				}
			}
		}
		if (!every) {
			// the beam's choice: in the order met, a later complex's first surface, then its strongest later one (the
			// first of the most, in the order crossed), each weighed by what the bodies met before passed
			size_t chosen_met = ray.met.size();
			const Branch *chosen = nullptr;
			double weighed_best = 0.0, a_hat = 1.0;
			for (size_t i = 0; i < ray.met.size(); ++i) {
				const Met &m = ray.met[i];
				if (!m.bent) {
					continue;
				}
				for (const Branch &b : m.branches) {
					if (b.first && b.share * a_hat > weighed_best) {
						weighed_best = b.share * a_hat;
						chosen = &b;
						chosen_met = i;
					}
				}
				// its complex's strongest later surface, if it is on this body (the complex's surfaces over all its bodies)
				const Branch *strongest = nullptr;
				for (const Met &o : ray.met) {
					for (const Branch &b : o.branches) {
						if (!b.first && b.root == (m.branches.empty() ? -2 : m.branches.front().root) && (strongest == nullptr || b.share > strongest->share || (b.share == strongest->share && b.order < strongest->order))) {
							strongest = &b;
						}
					}
				}
				for (const Branch &b : m.branches) {
					if (&b == strongest && b.share * a_hat > weighed_best) {
						weighed_best = b.share * a_hat;
						chosen = &b;
						chosen_met = i;
					}
				}
				a_hat *= m.pass;
			}
			for (size_t i = 0; i < ray.met.size(); ++i) {
				Met &m = ray.met[i];
				std::vector<Branch> kept;
				if (i == chosen_met && chosen != nullptr) {
					kept.push_back(*chosen);
				}
				m.branches = kept;
			}
		}
		for (Met &m : ray.met) {
			// (Stage 133) each later clear surface's branch: out of its complex from its state, then walked; its share
			// times its light, to the body whose surface it was, with the mirror's
			double share = m.m_share, lit = m.m_share * m.m_light;
			for (const Branch &b : m.branches) {
				MirrorStart start{ b.line, m.first, m.hi, m.through_hand, b.first ? nullptr : &b, stands_off(m.body) }; // (a later complex's first surface starts outside it: walked from there)
				const ExactRay branch = exact_ray(p.x, p.y, nm, way, &start);
				share += b.share;
				lit += b.share * shade(branch);
			}
			m.m_share = share;
			m.m_light = share > 0.0 ? lit / share : 0.0;
		}
		total += (ways > 1 ? shader::way_share(way) : 1.0) * shade(ray);
	}
	return total;
}

} // namespace

double optics_area_through(const OpticsScene &scene, int x, int y, double nm, int grid) {
	if (!shader::ready(scene) || grid < 1) {
		return 0.0;
	}
	// a row of the grid a piece
	std::vector<double> rows(static_cast<size_t>(grid), 0.0);
	in_pieces(grid, [&](int j) {
		const shader::Use use(scene);
		for (int i = 0; i < grid; ++i) {
			rows[static_cast<size_t>(j)] += exact_through(shader::vec2(x + (i + 0.5) / grid, y + (j + 0.5) / grid), 1.0 / grid, nm);
		}
	});
	double sum = 0.0;
	for (const double r : rows) {
		sum += r;
	}
	return sum / (grid * grid);
}

double optics_point_truth(const OpticsScene &scene, double x, double y, double nm) {
	if (!shader::ready(scene)) {
		return 0.0;
	}
	const shader::Use use(scene, true); // (Stage 233: the spectrometer's sample, the mean scene)
	return exact_through(shader::vec2(x, y), shader::POINT_SIZE, nm);
}

double optics_point_truth_beam(const OpticsScene &scene, double x, double y, double nm) {
	if (!shader::ready(scene)) {
		return 0.0;
	}
	const shader::Use use(scene);
	return exact_through(shader::vec2(x, y), shader::POINT_SIZE, nm, false);
}

double optics_image_glow(const OpticsScene &scene, int body, double x, double y, double across, double up, double nm) {
	if (!shader::ready(scene) || scene.images.empty()) {
		return 0.0;
	}
	const shader::Use use(scene);
	const shader::Layer l = shader::layer_at(body, shader::vec2(x, y), across, up);
	const int start = shader::set_of(body) * optics_layout::ROWS_PER_SET * optics_layout::ROW;
	return shader::glow_of(body, start, shader::vec2(x, y), across, up, nm, l.solid) * l.solid;
}

double optics_image_glow_truth(const OpticsScene &scene, int body, double x, double y, double across, double up, double nm) {
	if (!shader::ready(scene) || scene.images.empty()) {
		return 0.0;
	}
	const shader::Use use(scene);
	const shader::Layer l = shader::layer_at(body, shader::vec2(x, y), across, up);
	return truth_image_glow(scene, body, x, y, across, up, nm, l.solid) * l.solid;
}

std::string check_O17(const OpticsScene &scene, int samples) {
	using namespace optics_layout;
	if (!shader::ready(scene)) {
		return "O17: no scene";
	}
	uint64_t seed = 88172645463325252ull;
	const auto next = [&] {
		seed ^= seed << 13;
		seed ^= seed >> 7;
		seed ^= seed << 17;
		return static_cast<double>(seed >> 11) / 9007199254740992.0;
	};
	const int count = static_cast<int>(scene.table[0]);
	for (int b = 0; b < count; ++b) {
		const size_t at = static_cast<size_t>(HEADER_VECS + b * BODY_VECS) * 4;
		if (!(scene.table[at + MORE * 4 + 1] > 0.5f) || !(scene.table[at + FORM * 4] > 2.5f && scene.table[at + FORM * 4] < 3.5f)) {
			continue;
		}
		const double x = scene.table[at], y = scene.table[at + 1], w = scene.table[at + 2], h = scene.table[at + 3];
		for (int i = 0; i < samples; ++i) {
			// a sample anywhere on it or over its edge, from a ray's point to many of its pixels across
			const double size = std::pow(10.0, -3.0 + 5.0 * next());
			const double across = std::min(size, 0.5 * w), up = std::min(size * (0.5 + next()), 0.5 * h);
			const double px = x - 0.25 * across + next() * (w + 0.5 * across), py = y - 0.25 * up + next() * (h + 0.5 * up);
			for (const double nm : { 451.0, 532.5, 618.0 }) {
				const double pass = optics_image_glow(scene, b, px, py, across, up, nm), truth = optics_image_glow_truth(scene, b, px, py, across, up, nm);
				if (!(std::fabs(pass - truth) <= 1e-4 * std::max(1.0, std::fabs(truth)))) { // (the buffer's sums are a float's, as the GPU's)
					char text[220];
					std::snprintf(text, sizeof text, "O17: a screen (body %d) over %.4g by %.4g at (%.3f, %.3f), %g nm: the pass reads %.9g, its pixels say %.9g", b, across, up, px, py, nm, pass, truth);
					return text;
				}
			}
		}
	}
	return "";
}

std::string check_O18(const OpticsScene &whole, const OpticsScene &zoomed, double scale, double ox, double oy, double rx, double ry, double x0, double y0, double x1, double y1, double step) {
	if (!shader::ready(whole) || !shader::ready(zoomed)) {
		return "O18: no scene";
	}
	int compared = 0, apart = 0;
	double worst = 0.0, worst_x = 0.0, worst_y = 0.0;
	if (scale < 1.0) {
		// (Stage 255) a pass at fewer pixels (a side screen's, at half each way): a pixel of it is n x n of the
		// layout's. Where those all bring one light (each 0.47 of the way into its own pixel), the pass's pixel (0.47
		// into it) brings it; an edge finer than the pass's pixels, which its pixel takes whole, is left out
		const int n = static_cast<int>(std::lround(1.0 / scale));
		const int stride = std::max(1, static_cast<int>(std::lround(step * scale)));
		int uniform = 0, blocks = 0;
		for (double v = std::floor(ry + (y0 - oy) * scale); v < ry + (y1 - oy) * scale; v += stride) {
			for (double u = std::floor(rx + (x0 - ox) * scale); u < rx + (x1 - ox) * scale; u += stride) {
				if (u < 0.0 || v < 0.0 || u >= 1920.0 * scale || v >= 1080.0 * scale) {
					continue;
				}
				const double bx = std::floor(ox + (u - rx) / scale + 0.5 * scale), by = std::floor(oy + (v - ry) / scale + 0.5 * scale);
				++blocks;
				bool counted = false;
				for (const double nm : { 447.0, 553.0, 641.0 }) {
					shader::mirror_span = shader::vec4(1.0e30, 1.0e30, -1.0e30, -1.0e30);
					const OpticsRay ray = optics_ray(zoomed, u + 0.47, v + 0.47, nm);
					if (ray.bent > 0 && (!ray.lands || ray.x < 0.0 || ray.y < 0.0 || ray.x >= 1920.0 * scale || ray.y >= 1080.0 * scale)) {
						continue;
					}
					double least = 1.0e30, most = -1.0e30, sum = 0.0;
					for (int j = 0; j < n; ++j) {
						for (int i = 0; i < n; ++i) {
							const double a = optics_point_drawn(whole, bx + i + 0.47, by + j + 0.47, nm, -1.0);
							least = std::min(least, a);
							most = std::max(most, a);
							sum += a;
						}
					}
					const double mean = sum / (n * n);
					// (Stage 319) and at the point the pass's pixel itself is read at: through a lens (a jar's glass) a
					// layout's pixels' rays may all miss a line on the wall that the pass's, between them, meets
					const double own = optics_point_drawn(whole, ox + (u + 0.47 - rx) / scale, oy + (v + 0.47 - ry) / scale, nm, -1.0);
					least = std::min(least, own);
					most = std::max(most, own);
					if (most - least > 2e-3 * std::max(1.0, std::fabs(mean))) {
						continue; // (an edge within the pass's pixel)
					}
					counted = true;
					const double b = optics_point_drawn(zoomed, u + 0.47, v + 0.47, nm, -1.0);
					const double off = std::fabs(mean - b) / std::max(1.0, std::fabs(mean));
					++compared;
					if (off > 2e-3) {
						++apart;
						if (off > worst) {
							worst = off;
							worst_x = bx + 0.47;
							worst_y = by + 0.47;
						}
					}
				}
				uniform += counted ? 1 : 0;
			}
		}
		// (and not vacuous: most of the pass's pixels are whole)
		if (compared == 0 || apart > compared / 100 || uniform * 2 < blocks) {
			char text[260];
			std::snprintf(text, sizeof text, "O18: %d of %d rays bring another light at %gx than its pixels laid out bring (the worst %.3g apart, at (%.2f, %.2f) of the layout); %d of %d pixels whole", apart, compared, scale, worst, worst_x, worst_y, uniform, blocks);
			return text;
		}
		return "";
	}
	// (each point 0.47 of a pixel into its pixel of the layout: what is drawn on the wall is painted on whole pixels,
	// of the layout at 1x and of the screen at the view, which may stand a quarter of a layout's pixel apart)
	for (double y = std::floor(y0) + 0.47; y < y1; y += std::max(1.0, std::round(step))) {
		for (double x = std::floor(x0) + 0.47; x < x1; x += std::max(1.0, std::round(step))) {
			const double zx = rx + (x - ox) * scale, zy = ry + (y - oy) * scale;
			if (zx < 0.0 || zy < 0.0 || zx >= 1920.0 || zy >= 1080.0) {
				continue;
			}
			for (const double nm : { 447.0, 553.0, 641.0 }) {
				// (a ray the view lands past its own screen reads the far wall's mean there, not the wall drawn:
				// the view's wall is what is on its screen; GAME_SPEC §20)
				shader::mirror_span = shader::vec4(1.0e30, 1.0e30, -1.0e30, -1.0e30);
				const OpticsRay ray = optics_ray(zoomed, zx, zy, nm);
				if (ray.bent > 0 && (!ray.lands || ray.x < 0.0 || ray.y < 0.0 || ray.x >= 1920.0 || ray.y >= 1080.0)) {
					continue;
				}
				// (Stage 109) and where its mirror reads the wall past the view's screen, as a ray it lands there
				const shader::vec4 m = shader::mirror_span;
				if (m.x <= m.z && (m.x < 0.0 || m.y < 0.0 || m.z >= 1920.0 || m.w >= 1080.0)) {
					continue;
				}
				const double a = optics_point_drawn(whole, x, y, nm, -1.0), b = optics_point_drawn(zoomed, zx, zy, nm, -1.0); // (Stage 133: the beam's own rays: a sample's draw is from its place on the screen, O27's)
				const double off = std::fabs(a - b) / std::max(1.0, std::fabs(a));
				++compared;
				if (off > 2e-3) {
					++apart;
					if (off > worst) {
						worst = off;
						worst_x = x;
						worst_y = y;
					}
				}
			}
		}
	}
	if (compared == 0 || apart > compared / 100) {
		char text[220];
		std::snprintf(text, sizeof text, "O18: %d of %d rays bring another light seen at %gx than laid out (the worst %.3g apart, at (%.2f, %.2f) of the layout)", apart, compared, scale, worst, worst_x, worst_y);
		return text;
	}
	return "";
}

double optics_exact_bend(const OpticsScene &scene, int x, int y, double nm) {
	if (!shader::ready(scene)) {
		return 0.0;
	}
	const shader::Use use(scene);
	const shader::Path q = shader::at(x, y);
	return q.refractor < 0 ? q.x : exact_ray(q.x, q.y, nm).x;
}

void optics_area_truth(const OpticsScene &scene, int x, int y, int grid, double rgb[3]) {
	rgb[0] = rgb[1] = rgb[2] = 0.0;
	if (!shader::ready(scene) || grid < 1) {
		return;
	}
	const shader::Use use(scene);
	std::vector<shader::vec2> places;
	for (int j = 0; j < grid; ++j) {
		for (int i = 0; i < grid; ++i) {
			places.push_back(shader::vec2(x + (i + 0.5) / grid, y + (j + 0.5) / grid));
		}
	}
	// the light's shares, sixty-four to a piece
	const int shares = truth_shares(scene), pieces = (shares + 63) / 64;
	std::vector<shader::vec3> parts(static_cast<size_t>(pieces));
	in_pieces(pieces, [&](int piece) {
		const shader::Use mine(scene);
		shader::vec3 part;
		for (int j = piece * 64; j < std::min(shares, piece * 64 + 64); ++j) {
			const shader::vec4 a = shader::share(static_cast<double>(j) / shares), b = shader::share(static_cast<double>(j + 1) / shares);
			const double nm = shader::share((j + 0.5) / shares).x + 380.0;
			double seen = 0.0;
			for (const shader::vec2 &place : places) {
				seen += exact_through(place, 1.0 / grid, nm);
			}
			part = part + shader::vec3(b.y - a.y, b.z - a.z, b.w - a.w) * (seen / static_cast<double>(places.size()));
		}
		parts[static_cast<size_t>(piece)] = part;
	});
	shader::vec3 sum;
	for (const shader::vec3 &part : parts) {
		sum = sum + part;
	}
	const shader::vec3 c = shader::to_linear_srgb(sum);
	rgb[0] = c.x;
	rgb[1] = c.y;
	rgb[2] = c.z;
}

std::string check_O7(const OpticsScene &scene, int x0, int y0, int x1, int y1, double radiance, OpticsThrough through) {
	if (!shader::ready(scene)) {
		return "O7: the scene is not ready";
	}
	namespace L = optics_layout;
	OpticsScene even = scene;
	even.table[0 * 4 + 1] = even.table[0 * 4 + 2] = static_cast<float>(radiance); // the wall, on the bench and off it
	even.table[2 * 4 + 1] = static_cast<float>(radiance); // the room in front, which the glass reflects
	even.table[8 * 4 + 3] = 0.0f; // (Stage 133) its faces plain, its far wall's (what a later surface's branch may come to)
	{
		// nothing drawn: one radiance everywhere
		OpticsRoom room;
		room.x = scene.table[4];
		room.y = scene.table[5];
		room.w = scene.table[6];
		room.h = scene.table[7];
		room.bench = room.elsewhere = room.front = radiance; // (the room in front is what a ray that never reaches the wall shows)
		optics_wall(even, room);
	}
	for (int b = 0; b < static_cast<int>(even.rows.size()) / (L::ROWS_PER_SET * L::ROW); ++b) {
		for (const int row : { L::LIQUID_ROW, L::WALL_ROW }) {
			for (int i = 0; i < L::ROW; ++i) {
				even.rows[static_cast<size_t>((b * L::ROWS_PER_SET + row) * L::ROW + i)] = 0.0f; // nothing absorbs
			}
		}
	}
	for (size_t i = 2; i < even.lines.size(); i += 4) {
		even.lines[i] = 0.0f;
	}
	const OpticsThrough read = through != nullptr ? through : optics_through;
	for (int y = y0; y < y1; ++y) {
		for (int x = x0; x < x1; ++x) {
			if (optics_cover(even, x, y) <= 0.0) {
				continue;
			}
			for (const double nm : { 430.0, 550.0, 670.0 }) {
				const double seen = read(even, x, y, nm);
				if (std::fabs(seen - radiance) > 1e-6 * radiance) {
					char buffer[200];
					std::snprintf(buffer, sizeof buffer, "O7: pixel (%d, %d) at %.0f nm shows %.9g of a uniform wall of %.9g", x, y, nm, seen, radiance);
					return buffer;
				}
			}
			// and over bands of the light, read as the pass reads them (the renderer's own reading alone)
			if (through == nullptr) {
				for (const double from : { 0.0, 0.31, 0.9 }) {
					const double seen = optics_band(even, x, y, from, from + 0.1, 0.3);
					if (std::fabs(seen - radiance) > 1e-6 * radiance) {
						char buffer[200];
						std::snprintf(buffer, sizeof buffer, "O7: pixel (%d, %d) over the band from %.2f shows %.9g of a uniform wall of %.9g", x, y, from, seen, radiance);
						return buffer;
					}
				}
			}
		}
	}
	return "";
}

std::string check_O8(const OpticsScene &with_line, const OpticsScene &without, int row, int x0, int x1, double nm, OpticsThrough through, bool beam_branches) {
	if (!shader::ready(with_line) || !shader::ready(without)) {
		return "O8: a scene is not ready";
	}
	const OpticsThrough read = through != nullptr ? through : optics_through;
	std::vector<double> of_pixel(static_cast<size_t>(std::max(0, x1 - x0)), 0.0);
	in_pieces(x1 - x0, [&](int i) { of_pixel[static_cast<size_t>(i)] = read(with_line, x0 + i, row, nm) - read(without, x0 + i, row, nm); });
	double shown = 0.0;
	for (const double v : of_pixel) {
		shown += v;
	}
	// The truth: what the line adds to one ray, with the line and without, traced exactly at the row's middle.
	// It is nothing but where rays land on the line: those places' ends are found by halving (a line's image
	// can be a tenth of a pixel wide: counting rays would count it by whole steps), and between two ends it
	// is summed by Simpson's rule.
	const auto adds = [&](double x) {
		double with = 0.0, bare = 0.0;
		{
			const shader::Use use(with_line);
			with = exact_through(shader::vec2(x, row + 0.5), 1.0e-6, nm, !beam_branches);
		}
		{
			const shader::Use use(without);
			bare = exact_through(shader::vec2(x, row + 0.5), 1.0e-6, nm, !beam_branches);
		}
		return with - bare;
	};
	// Where the rays land: an image can be far thinner than any even step (through two vessels a landing may
	// cross the whole wall within a hundredth of a pixel), so between two places whose rays land more than a
	// twentieth of a pixel apart the screen is halved again, down to where a landing jumps (the rays part ways).
	const auto lands = [&](double x) {
		const shader::Use use(without);
		return exact_ray(x, row + 0.5, nm).x;
	};
	constexpr int STEPS = 256; // a pixel, to begin with
	struct Place {
		double x, lands;
		bool on;
	};
	// a pixel a piece: each begins where the one before it ends, on the same ray
	std::vector<std::vector<double>> ends_of(static_cast<size_t>(std::max(0, x1 - x0)));
	in_pieces(x1 - x0, [&](int pixel) {
		std::vector<double> &ends = ends_of[static_cast<size_t>(pixel)];
		const auto end_between = [&](double lo, double hi, bool on_lo) {
			for (int it = 0; it < 40; ++it) {
				const double mid = 0.5 * (lo + hi);
				((adds(mid) != 0.0) == on_lo ? lo : hi) = mid;
			}
			ends.push_back(0.5 * (lo + hi));
		};
		std::vector<Place> todo; // the right ends of the pieces still to look at, the nearest last
		const double from = x0 + pixel;
		Place before{ from, lands(from), adds(from) != 0.0 };
		for (int i = 1; i <= STEPS; ++i) {
			const double x = from + static_cast<double>(i) / STEPS;
			todo.push_back(Place{ x, lands(x), adds(x) != 0.0 });
			while (!todo.empty()) {
				const Place here = todo.back();
				if (std::fabs(here.lands - before.lands) > 0.05 && here.x - before.x > 1e-11) {
					const double mid = 0.5 * (before.x + here.x);
					todo.push_back(Place{ mid, lands(mid), adds(mid) != 0.0 });
					continue;
				}
				todo.pop_back();
				if (before.on != here.on) {
					end_between(before.x, here.x, before.on);
				}
				before = here;
			}
		}
	});
	std::vector<double> ends;
	for (const std::vector<double> &some : ends_of) {
		ends.insert(ends.end(), some.begin(), some.end());
	}
	// each stretch between two ends a piece
	const int stretches = ends.size() > 1 ? static_cast<int>(ends.size()) - 1 : 0;
	std::vector<double> of_stretch(static_cast<size_t>(stretches), 0.0);
	in_pieces(stretches, [&](int e) {
		const double a = ends[static_cast<size_t>(e)] + 1e-9, b = ends[static_cast<size_t>(e) + 1] - 1e-9;
		if (adds(0.5 * (a + b)) == 0.0) {
			return; // between two images
		}
		constexpr int N = 32;
		double sum = adds(a) + adds(b);
		for (int k = 1; k < N; ++k) {
			sum += (k % 2 == 1 ? 4.0 : 2.0) * adds(a + (b - a) * k / N);
		}
		of_stretch[static_cast<size_t>(e)] = sum * (b - a) / (3.0 * N);
	});
	double truth = 0.0;
	for (const double v : of_stretch) {
		truth += v;
	}
	if (std::fabs(shown - truth) > 0.01 * std::fabs(truth) + 1e-6) {
		char buffer[200];
		std::snprintf(buffer, sizeof buffer, "O8: the line brings %.6g summed over the pixels of row %d, its rays %.6g", shown, row, truth);
		return buffer;
	}
	return "";
}

// ---- a pixel's own rays (GAME_SPEC §12.3, Stage 29): the pass's tracer held to the truth's

OpticsRay optics_ray_way(const OpticsScene &scene, double x, double y, double nm, int way) {
	OpticsRay out;
	if (!shader::ready(scene) || scene.shapes.empty()) {
		return out;
	}
	const shader::Use use(scene);
	shader::ray_way = way;
	const shader::RayMet m = shader::ray_met(shader::vec2(x, y), nm, true);
	shader::ray_way = 0;
	out.ways = m.ways;
	out.x = m.x;
	out.y = m.y;
	out.lands = std::fabs(m.x) < 5.0e4;
	// (a long route's count runs past 31 bits: the two tracers' are held to each other below that, as the truth's is kept)
	out.route[0] = m.t0 & 0x7fffffffu;
	out.route[1] = m.t1 & 0x7fffffffu;
	for (int k = 0; k < m.count; ++k) {
		const shader::vec4 slot = shader::met_slot(m, k);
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

OpticsRay optics_ray(const OpticsScene &scene, double x, double y, double nm) {
	return optics_ray_way(scene, x, y, nm, 0);
}

OpticsRay optics_exact_ray(const OpticsScene &scene, double x, double y, double nm) {
	OpticsRay out;
	if (!shader::ready(scene)) {
		return out;
	}
	const shader::Use use(scene);
	const ExactRay ray = exact_ray(x, y, nm);
	out.x = ray.x;
	out.y = ray.y;
	out.lands = std::fabs(ray.x) < 5.0e4;
	for (const Met &m : ray.met) {
		out.solid = out.solid || m.solid;
		if (m.bent && out.bent < 3) {
			out.body[out.bent] = m.body;
			out.pass[out.bent] = m.pass;
			out.chord[out.bent] = m.solid ? 2.0 * m.chord : m.chord; // (to the sediment and back, as the pass's ray has it)
			if (out.bent < 2) {
				out.route[out.bent] = m.route & 0x7fffffffu;
			}
			++out.bent;
		}
	}
	return out;
}

// (Stage 652) O53: a vessel before the eye is met by the rays aimed at it. A complex's body the pass could not find (given
// before what it stands in, its complex's bodies apart in the scene) was met by none, by the truth's rays neither
std::string check_O53(const OpticsScene &scene, int *asked) {
	using namespace optics_layout;
	if (asked != nullptr) {
		*asked = 0;
	}
	if (!shader::ready(scene) || scene.table.empty()) {
		return "";
	}
	const int count = static_cast<int>(scene.table[0]);
	const auto at = [&](int b, int vec) { return &scene.table[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + vec) * 4]; };
	const auto bends = [&](int b) { return at(b, REFRACT)[3] > 0.5f; };
	const auto lie = [&](int b, int k) { return scene.shapes_exact[static_cast<size_t>(b * SHAPE_BLOCK * 4 + k)]; };
	// the first of a body's complex, as its own place says it (1 + first + 1024 level; one alone or a first: itself)
	const auto first_of = [&](int b) { return lie(b, WITHIN_LIE) > 0.5 ? static_cast<int>(lie(b, WITHIN_LIE) - 0.5) % 1024 : b; };
	constexpr float PRINT = 4.0f; // (FORM x: a vessel's own print, on it)
	for (int b = 0; b < count; ++b) {
		if (!bends(b) || at(b, FORM)[0] > 1.5f || lie(b, 3) != 0.0) {
			continue; // (vessels alone, standing upright)
		}
		const float *r = at(b, RECT);
		int judged[2] = {}, met[2] = {};
		for (int k = 0; k < 9; ++k) {
			const double x = r[0] + 0.45 * r[2], y = r[1] + (0.1 * k + 0.1) * r[3];
			bool free = optics_cover(scene, static_cast<int>(x), static_cast<int>(y)) >= 1.0;
			for (int o = 0; o < count && free; ++o) {
				const float *q = at(o, RECT);
				const float more = lie(o, 3) != 0.0 ? q[2] + q[3] : 1.0f; // (one turned: wherever it may reach)
				const bool over = x > q[0] - more && x < q[0] + q[2] + more && y > q[1] - more && y < q[1] + q[3] + more;
				free = o == b || !over || std::fabs(at(o, FORM)[0] - PRINT) < 0.5f || (bends(o) && first_of(o) == first_of(b));
			}
			if (!free) {
				continue;
			}
			for (int truth = 0; truth < 2; ++truth) {
				const OpticsRay ray = truth == 1 ? optics_exact_ray(scene, x, y, 550.0) : optics_ray(scene, x, y, 550.0);
				bool found = std::find(ray.body, ray.body + 3, b) != ray.body + 3;
				// (seen through what it stands in it is not where it is: its light is bent there; so by any ray of the row)
				for (int o = 0; o < count && !found && !ray.solid; ++o) {
					const float *q = at(o, RECT);
					if (o == b || !bends(o) || first_of(o) != first_of(b) || x < q[0] || x > q[0] + q[2] || y < q[1] || y > q[1] + q[3]) {
						continue;
					}
					for (double across = q[0] + 0.5; across < q[0] + q[2] && !found; across += 1.0) {
						const OpticsRay other = truth == 1 ? optics_exact_ray(scene, across, y, 550.0) : optics_ray(scene, across, y, 550.0);
						found = std::find(other.body, other.body + 3, b) != other.body + 3;
					}
				}
				if (found || (!ray.solid && ray.bent < 3)) { // (one that ends in what the outer holds, or is told no further, says nothing)
					++judged[truth];
					met[truth] += found ? 1 : 0;
				}
			}
		}
		if (asked != nullptr && judged[0] >= 2) {
			++*asked;
		}
		for (int truth = 0; truth < 2; ++truth) {
			if (judged[truth] >= 2 && 2 * met[truth] < judged[truth]) {
				return "O53: of " + std::to_string(judged[truth]) + " rays aimed at body " + std::to_string(b) + (truth == 1 ? " the truth's" : " the pass's") + " met it " + std::to_string(met[truth]) + " times";
			}
		}
	}
	return "";
}

namespace {

// How fast a ray's landing moves as the eye's place does, at a place and a wavelength: pixels of the wall a
// pixel of the screen, at least 1 (a tolerance on the wall is a tolerance on the screen times this: near a
// rim one pixel of the screen sees hundreds of the wall's)
double landing_slope(const OpticsScene &scene, double x, double y, double nm) {
	const OpticsRay left = optics_ray(scene, x - 0.5, y, nm), right = optics_ray(scene, x + 0.5, y, nm), up = optics_ray(scene, x, y - 0.5, nm), down = optics_ray(scene, x, y + 0.5, nm);
	double slope = 1.0;
	if (left.lands && right.lands) {
		slope = std::max({ slope, std::fabs(right.x - left.x), std::fabs(right.y - left.y) });
	}
	if (up.lands && down.lands) {
		slope = std::max({ slope, std::fabs(down.x - up.x), std::fabs(down.y - up.y) });
	}
	return slope;
}

// (Stage 530) How far the truth's landing moves where its ray starts `by` of a pixel to one side or another, the furthest of
// the four that go its own way: the slope where the ray is. Over a whole pixel (landing_slope) its neighbours go other ways,
// or never land, and a ray guided round a vessel's glass and ice (Stage 490: a bed seen through lets it) is magnified a
// million times and more between them.
double landing_moves(const OpticsScene &scene, double x, double y, double nm, const OpticsRay &exact, double by) {
	double most = 0.0;
	for (const double side : { -by, by }) {
		for (const bool across : { true, false }) {
			const OpticsRay near = optics_exact_ray(scene, across ? x + side : x, across ? y : y + side, nm);
			if (near.lands && near.bent == exact.bent && near.route[0] == exact.route[0] && near.route[1] == exact.route[1]) {
				most = std::max({ most, std::fabs(near.x - exact.x), std::fabs(near.y - exact.y) });
			}
		}
	}
	return most;
}

// (Stage 1100, the user's q1062) Stage 530's rule for what passes and a chord: how far the truth's ray, started `by` of a
// pixel to one side or another and going its own way, passes otherwise and meets each body along another chord (the
// furthest of the four), each body's own
struct Moves {
	double pass[3] = { 0.0, 0.0, 0.0 }, chord[3] = { 0.0, 0.0, 0.0 };
};
Moves ray_moves(const OpticsScene &scene, double x, double y, double nm, const OpticsRay &exact, double by) {
	Moves most;
	for (const double side : { -by, by }) {
		for (const bool across : { true, false }) {
			const OpticsRay near = optics_exact_ray(scene, across ? x + side : x, across ? y : y + side, nm);
			if (near.bent == exact.bent && near.route[0] == exact.route[0] && near.route[1] == exact.route[1]) {
				for (int k = 0; k < exact.bent && k < 3; ++k) {
					most.pass[k] = std::max(most.pass[k], std::fabs(near.pass[k] - exact.pass[k]));
					most.chord[k] = std::max(most.chord[k], std::fabs(near.chord[k] - exact.chord[k]));
				}
			}
		}
	}
	return most;
}

} // namespace

std::string check_O9(const OpticsScene &scene, int x0, int y0, int x1, int y1, int step, OpticsRayOf ray, int64_t *excused) {
	if (!shader::ready(scene)) {
		return "O9: the scene is not ready";
	}
	const OpticsRayOf read = ray != nullptr ? ray : optics_ray;
	// a millionth of a pixel of the screen (on the wall, that times how fast the landing moves there), and a
	// hundred-millionth of how far the ray is sent (a ray thrown across the screen by a rim); a hundred-millionth
	// of what passes, and of a centimetre of liquid. The two tracers are one method written twice, on the same
	// surfaces in double precision: they differ by where a ray starts, and by rounding.
	constexpr double PLACE = 1.0e-6, FAR = 5.0e-8, PASS = 1.0e-7, CHORD = 1.0e-7;
	// (what passes, and a chord, of a ray thrown about a rim: to a thousandth; Stage 226: a chord to a thousandth of
	// itself where it is longer than a centimetre, as where it lands is held to how far it is thrown: a ray thrown off a
	// bottle's mouth along 7.4 cm of its acid came 14 um longer by the one tracer, landing 0.11 px apart in 365)
	constexpr double THROWN = 1.0e-3;
	// Almost every ray is within those. A ray that grazes a rim is thrown about by its surfaces, and the last
	// digit of where it met one moves it: such rays, one in fifty at most, may be a thousand times further out
	// (a thousandth of a pixel of the screen, and a twenty-thousandth of how far the ray is sent).
	constexpr double LOOSE = 1000.0;
	// (Stage 1100) a row of rays a piece, on the reference's threads (in_pieces), joined in the rows' order: the first ray
	// that fails is the one a single thread meets first, and the counts are the same sums
	struct Row {
		int64_t rays = 0, astray = 0, loose = 0, excused = 0;
		std::string failed;
	};
	const int by = step > 0 ? step : 1, rows_of = y1 > y0 ? (y1 - y0 + by - 1) / by : 0;
	std::vector<Row> rows(static_cast<size_t>(rows_of));
	in_pieces(rows_of, [&](int row_k) {
		const shader::Use mine_scene(scene);
		Row &out = rows[static_cast<size_t>(row_k)];
		int64_t &rays = out.rays, &astray = out.astray, &loose = out.loose;
		char buffer[320];
		const int y = y0 + row_k * by;
		for (int x = x0; x < x1 && out.failed.empty(); x += by) {
			for (const double at : { 0.5, 0.0 }) {
				for (const double nm : { 400.0, 550.0, 700.0 }) {
					const double px = x + at, py = y + at;
					const OpticsRay mine = read(scene, px, py, nm), exact = optics_exact_ray(scene, px, py, nm);
					++rays;
					bool same = mine.lands == exact.lands && mine.bent == exact.bent;
					for (int k = 0; same && k < mine.bent; ++k) {
						same = mine.body[k] == exact.body[k];
					}
					// one way through each one's surfaces, or another (the two tracers number a shape's surfaces alike)
					same = same && mine.route[0] == exact.route[0] && mine.route[1] == exact.route[1];
					if (!same) {
						++astray;
						if (std::getenv("LAB_O9_PRINT") != nullptr) { // (a measurement: each ray that goes another way)
							std::fprintf(stderr, "O9 astray (%.1f, %.1f) %.0f nm: lands %d/%d at (%.4f, %.4f)/(%.4f, %.4f), bent %d/%d, route %u.%u/%u.%u, bodies", px, py, nm, mine.lands ? 1 : 0, exact.lands ? 1 : 0,
									mine.x, mine.y, exact.x, exact.y, mine.bent, exact.bent, static_cast<unsigned>(mine.route[0]), static_cast<unsigned>(mine.route[1]), static_cast<unsigned>(exact.route[0]),
									static_cast<unsigned>(exact.route[1]));
							for (int k = 0; k < std::max(mine.bent, exact.bent); ++k) {
								std::fprintf(stderr, " %d/%d", k < mine.bent ? mine.body[k] : -1, k < exact.bent ? exact.body[k] : -1);
							}
							std::fprintf(stderr, "\n");
						}
						continue;
					}
					const double reach = PLACE * landing_slope(scene, px, py, nm) + FAR * std::hypot(exact.x - px, exact.y - py);
					double worst = mine.lands ? std::max(std::fabs(mine.x - exact.x), std::fabs(mine.y - exact.y)) / reach : 0.0;
					double thrown = 0.0;
					for (int k = 0; k < mine.bent; ++k) {
						worst = std::max({ worst, std::fabs(mine.pass[k] - exact.pass[k]) / PASS, std::fabs(mine.chord[k] - exact.chord[k]) / CHORD });
						thrown = std::max({ thrown, std::fabs(mine.pass[k] - exact.pass[k]), std::fabs(mine.chord[k] - exact.chord[k]) / std::max(std::fabs(exact.chord[k]), 1.0) });
					}
					loose += worst > 1.0 ? 1 : 0;
					const double place = mine.lands ? std::max(std::fabs(mine.x - exact.x), std::fabs(mine.y - exact.y)) / reach : 0.0;
					// (Stage 530) past that too, it is the truth's ray still where the truth's own, started a millionth of a pixel of the
					// screen to one side, lands as far off
					const bool magnified = place > LOOSE && std::max(std::fabs(mine.x - exact.x), std::fabs(mine.y - exact.y)) <= landing_moves(scene, px, py, nm, exact, PLACE);
					// (Stage 1100, the user's q1062) and its passing and chords the same: thrown further than a thousandth, it is the
					// truth's ray still where each is no further off than the truth's own moves, started a millionth of a pixel aside
					bool thrown_magnified = false;
					if (thrown > THROWN) {
						const Moves moves = ray_moves(scene, px, py, nm, exact, PLACE);
						thrown_magnified = true;
						for (int k = 0; k < mine.bent && k < 3; ++k) {
							thrown_magnified = thrown_magnified && std::fabs(mine.pass[k] - exact.pass[k]) <= moves.pass[k] && std::fabs(mine.chord[k] - exact.chord[k]) <= moves.chord[k];
						}
					}
					out.excused += (magnified || thrown_magnified) ? 1 : 0;
					if ((place > LOOSE && !magnified) || (thrown > THROWN && !thrown_magnified)) {
						std::snprintf(buffer, sizeof buffer, "O9: the ray at (%.1f, %.1f), %.0f nm lands at (%.6f, %.6f), the truth's at (%.6f, %.6f); it passes %.8f, the truth's %.8f; its chord %.7f cm, the truth's %.7f", px,
								py, nm, mine.x, mine.y, exact.x, exact.y, mine.bent > 0 ? mine.pass[0] : 1.0, exact.bent > 0 ? exact.pass[0] : 1.0, mine.bent > 0 ? mine.chord[0] : 0.0,
								exact.bent > 0 ? exact.chord[0] : 0.0);
						out.failed = buffer;
						return;
					}
				}
			}
		}
	});
	int64_t rays = 0, astray = 0, loose = 0;
	for (const Row &r : rows) {
		if (!r.failed.empty()) {
			return r.failed;
		}
		rays += r.rays;
		astray += r.astray;
		loose += r.loose;
		if (excused != nullptr) {
			*excused += r.excused;
		}
	}
	char buffer[320];
	if (astray * 100 > rays || loose * 50 > rays) {
		std::snprintf(buffer, sizeof buffer, "O9: of %lld rays, %lld go another way than the truth's and %lld are not where the truth's are", static_cast<long long>(rays), static_cast<long long>(astray),
				static_cast<long long>(loose));
		return buffer;
	}
	return "";
}

std::vector<double> optics_stretches(const OpticsScene &scene, int x, int y) {
	if (!shader::ready(scene) || scene.shapes.empty()) {
		return {};
	}
	const shader::Use use(scene);
	const shader::Path q = shader::at(x, y);
	if (q.refractor < 0 && !q.ways) {
		return {};
	}
	// the stretches the average over time reads its beam in (those whose rays go one way: the others' beams are
	// their middle rays alone)
	shader::beam_stretches.clear();
	shader::beam_means(q, 16, 0.5, shader::cuts_none(), 0.0, 1.0, false, 0, false);
	return shader::beam_stretches;
}

std::vector<double> optics_stretches_unhalved(const OpticsScene &scene, int x, int y) {
	const double kept = shader::beam_between;
	shader::beam_between = 0.0;
	std::vector<double> out = optics_stretches(scene, x, y);
	shader::beam_between = kept;
	return out;
}

std::string check_O10(const OpticsScene &scene, int x0, int y0, int x1, int y1, int step, OpticsStretches stretches) {
	if (!shader::ready(scene) || scene.shapes.empty()) {
		return "O10: the scene is not ready";
	}
	const OpticsStretches read = stretches != nullptr ? stretches : optics_stretches;
	// the sweep's tolerance on the wall (0.02 of a pixel); a hundredth of what passes; a hundredth of the chord
	constexpr double PLACE = 0.02, PASS = 0.01, CHORD = 0.01;
	// Almost every ray is within those; where a rim or a floor's corner throws the light about, a ray may be
	// up to twenty times further out, and one in fifty at most.
	constexpr double LOOSE = 20.0;
	int64_t probes = 0, astray = 0, pixels = 0, loose = 0, stretches_all = 0, shortest = 0;
	char buffer[360];
	for (int y = y0; y < y1; y += step > 0 ? step : 1) {
		for (int x = x0; x < x1; x += step > 0 ? step : 1) {
			const std::vector<double> ranges = read(scene, x, y);
			const shader::Use use(scene);
			const shader::vec2 p(x + 0.5, y + 0.5);
			bool counted = false;
			for (size_t r = 0; r + 1 < ranges.size(); r += 2) {
				const double g_lo = ranges[r], g_hi = ranges[r + 1];
				++stretches_all;
				if (g_hi - g_lo <= 1.0 / 16.0) {
					++shortest;
					continue; // as short as a stretch is made: read as it is
				}
				shader::RayMet node[4];
				bool one = true;
				for (int w = 0; w < 4; ++w) {
					node[w] = shader::ray_met(p, shader::place_nm(g_lo + (g_hi - g_lo) * w / 3.0), true);
					one = one && node[w].route == node[0].route;
				}
				if (!one || node[0].count == 0) {
					continue; // its way changes along the stretch (the reading cuts it there); or nothing is in its way
				}
				pixels += counted ? 0 : 1;
				counted = true;
				const auto bent_of = [](const shader::RayMet &m, int which) {
					int seen = 0;
					for (int k = 0; k < m.count; ++k) {
						const shader::vec4 slot = shader::met_slot(m, k);
						if (slot.y > 0.5 && seen++ == which) {
							return slot;
						}
					}
					return shader::vec4(-1.0, 0.0, 1.0, 0.0);
				};
				for (const double g : { 1.0 / 6.0, 0.5, 5.0 / 6.0 }) {
					const double nm = shader::place_nm(g_lo + (g_hi - g_lo) * g);
					const shader::RayMet traced = shader::ray_met(p, nm, true);
					++probes;
					if (traced.route != node[0].route) {
						++astray;
						continue;
					}
					const shader::vec4 w = shader::thirds_weights(g);
					const double cx = w.x * node[0].x + w.y * node[1].x + w.z * node[2].x + w.w * node[3].x, cy = w.x * node[0].y + w.y * node[1].y + w.z * node[2].y + w.w * node[3].y;
					// (on the wall, the sweep's tolerance times how fast the landing moves across the pixel)
					double slope = 1.0;
					{
						const shader::RayMet l = shader::ray_met(shader::vec2(p.x - 0.5, p.y), nm, true), rr = shader::ray_met(shader::vec2(p.x + 0.5, p.y), nm, true), u = shader::ray_met(shader::vec2(p.x, p.y - 0.5), nm, true),
											 d = shader::ray_met(shader::vec2(p.x, p.y + 0.5), nm, true);
						if (l.route == traced.route && rr.route == traced.route) {
							slope = std::max({ slope, std::fabs(rr.x - l.x), std::fabs(rr.y - l.y) });
						}
						if (u.route == traced.route && d.route == traced.route) {
							slope = std::max({ slope, std::fabs(d.x - u.x), std::fabs(d.y - u.y) });
						}
					}
					// and a hundredth of how far the landing sweeps along the stretch: a rim that spreads the
					// light over hundreds of pixels is read to a pixel
					const double sweep = std::hypot(node[3].x - node[0].x, node[3].y - node[0].y);
					double worst = std::max(std::fabs(cx - traced.x), std::fabs(cy - traced.y)) / (PLACE * slope + 0.01 * sweep);
					for (int which = 0; which < 2; ++which) {
						const shader::vec4 t = bent_of(traced, which);
						if (t.x < 0.0) {
							break;
						}
						double pass = 0.0, chord2 = 0.0;
						for (int k = 0; k < 4; ++k) {
							const shader::vec4 n = bent_of(node[k], which);
							pass += w[k] * n.z;
							chord2 += w[k] * n.w * n.w;
						}
						worst = std::max({ worst, std::fabs(pass - t.z) / PASS, std::fabs(std::sqrt(std::max(chord2, 0.0)) - t.w) / (CHORD * std::max(t.w, 0.1)) });
					}
					loose += worst > 1.0 ? 1 : 0;
					if (worst > LOOSE) {
						std::snprintf(buffer, sizeof buffer, "O10: at pixel (%d, %d), %.0f nm, the nodes of the stretch from %.4f to %.4f put the ray at (%.4f, %.4f); traced there it lands at (%.4f, %.4f) (%.2f of what is allowed)", x, y,
								nm, g_lo, g_hi, cx, cy, traced.x, traced.y, worst);
						return buffer;
					}
				}
			}
		}
	}
	if (pixels == 0) {
		return "O10: no pixel there looks through anything";
	}
	if (astray * 100 > probes || loose * 50 > probes) {
		std::snprintf(buffer, sizeof buffer, "O10: of %lld rays between nodes that agree, %lld go another way and %lld are not where the nodes put them", static_cast<long long>(probes), static_cast<long long>(astray),
				static_cast<long long>(loose));
		return buffer;
	}
	// (and few stretches are as short as they are made, where nothing is checked: a tenth at most)
	if (shortest * 10 > stretches_all) {
		std::snprintf(buffer, sizeof buffer, "O10: %lld of %lld stretches are as short as they are made", static_cast<long long>(shortest), static_cast<long long>(stretches_all));
		return buffer;
	}
	return "";
}

OpticsPassage optics_passage_single(const OpticsScene &scene, int body, const double from[3], const double heading[3], double n_glass, double n_core, double k_core);

OpticsPassage optics_passage(const OpticsScene &scene, int body, const double from[3], const double heading[3], double n_glass, double n_core, bool single, double k_core) {
	if (single) {
		return optics_passage_single(scene, body, from, heading, n_glass, n_core, k_core);
	}
	OpticsPassage out;
	if (!shader::ready(scene) || body < 0 || body >= optics_layout::MAX_BODIES || scene.shapes_exact.size() < static_cast<size_t>(optics_layout::MAX_BODIES) * optics_layout::SHAPE_BLOCK * 4) {
		return out;
	}
	const shader::Use use(scene);
	const int block = body * shader::SHAPE_BLOCK;
	const shader::vec4 head = shader::shape_vec(block);
	const int s = static_cast<int>(head.x);
	if (s < 0) {
		return out;
	}
	const shader::Traced t = shader::trace_passage(body, shader::vec3(from[0], from[1], from[2]), shader::vec3(heading[0], heading[1], heading[2]), n_glass, n_core, k_core);
	out.at[0] = t.at.x;
	out.at[1] = t.at.y;
	out.at[2] = t.at.z;
	out.toward[0] = t.toward.x;
	out.toward[1] = t.toward.y;
	out.toward[2] = t.toward.z;
	out.pass = t.pass;
	out.chord = t.chord;
	out.first = t.first;
	out.route = t.route;
	out.meetings = t.meetings;
	out.left = t.left;
	out.solid = t.solid;
	return out;
}

namespace {
OpticsPassage passage_single(const OpticsScene &scene, int body, const double from[3], const double heading[3], double n_glass, double n_core) {
	return optics_passage_single(scene, body, from, heading, n_glass, n_core, 0.0);
}
} // namespace

std::string check_O15(const OpticsScene &scene, OpticsPassageOf single) {
	if (!shader::ready(scene) || scene.shapes_exact.size() < static_cast<size_t>(optics_layout::MAX_BODIES) * optics_layout::SHAPE_BLOCK * 4) {
		return "O15: the scene is not ready";
	}
	const OpticsPassageOf held = single != nullptr ? single : passage_single;
	constexpr double CLOSE = 1.0e-3;
	int64_t rays = 0, astray = 0, loose = 0;
	// (Stage 165: LAB_O15_PRINT=1) each body's own count, where one body carries the scene's
	const bool print = std::getenv("LAB_O15_PRINT") != nullptr;
	for (int body = 0; body < optics_layout::MAX_BODIES; ++body) {
		const double *head = &scene.shapes_exact[static_cast<size_t>(body) * optics_layout::SHAPE_BLOCK * 4];
		if (head[0] < 0.0) {
			continue;
		}
		const int64_t rays_before = rays, astray_before = astray, loose_before = loose;
		const double *shape = &scene.shapes_exact[static_cast<size_t>(head[0]) * 4];
		const int patches = static_cast<int>(shape[0]);
		const double reach = shape[1];
		double low = 1.0e30, high = -1.0e30;
		for (int i = 0; i < patches; ++i) {
			const double *bounds = shape + 4 + static_cast<size_t>(i) * 24 + 8;
			if (bounds[0] > -1.0e29 && bounds[1] < 1.0e29) {
				low = std::min(low, bounds[0]);
				high = std::max(high, bounds[1]);
			}
		}
		// (Stage 96) a shape made from a path lies any way in its box: the rays over its box (about its frame's axis
		// across, about the box's middle up and into the depth, half its diagonal each way), and of them those that
		// meet it in either arithmetic (a tube is a twentieth of its box as seen)
		const bool pathed = shape[3] < -0.5;
		double half = 0.0, middle_y = 0.0, middle_z = 0.0;
		if (pathed) {
			const double *box = shape + 4 * (1 + static_cast<size_t>(patches) * 6 + 8 + 1);
			half = box[0];
			middle_y = box[2];
			middle_z = box[3];
		}
		if (!pathed && (!(reach < 1.0e29) || !(high > low))) {
			continue; // a shape with no end (a test's cylinder): nothing to lay rays across
		}
		// straight in, and aslant as a ray bent by a body in front comes
		const double headings[3][2] = { { 0.0, 0.0 }, { 0.06, 0.02 }, { -0.03, -0.05 } };
		for (const auto &h : headings) {
			const double u[3] = { h[0], h[1], std::sqrt(1.0 - h[0] * h[0] - h[1] * h[1]) };
			const double beside[3] = { 4.0 * half + 100.0, middle_y, middle_z - (half + 1.0) };
			const uint32_t past = pathed ? optics_passage(scene, body, beside, u, 1.47, 1.333, false).route : 0u; // (a ray that meets nothing)
			for (int j = 0; j <= 240; ++j) {
				for (int i = 0; i <= 120; ++i) {
					const double across = pathed ? -half * 1.02 + 2.04 * half * (i + 0.37) / 121.0 : -reach * 1.02 + 2.04 * reach * (i + 0.37) / 121.0;
					const double up = pathed ? middle_y - half * 1.02 + 2.04 * half * (j + 0.61) / 241.0 : low - 0.05 + (high - low + 0.1) * (j + 0.61) / 241.0;
					const double back = pathed ? half + 1.0 : reach + 1.0;
					const double from[3] = { across - u[0] * back, up - u[1] * back, (pathed ? middle_z : 0.0) - back * u[2] };
					const OpticsPassage d = optics_passage(scene, body, from, u, 1.47, 1.333, false);
					const OpticsPassage s = held(scene, body, from, u, 1.47, 1.333);
					if (pathed && d.route == past && s.route == past) {
						continue;
					}
					++rays;
					if (s.route != d.route || s.left != d.left || s.solid != d.solid) {
						++astray;
					} else if (d.left && (std::hypot(s.at[0] - d.at[0], s.at[1] - d.at[1], s.at[2] - d.at[2]) > CLOSE || std::hypot(s.toward[0] - d.toward[0], s.toward[1] - d.toward[1], s.toward[2] - d.toward[2]) > CLOSE)) {
						++loose;
					}
				}
			}
		}
		if (print) {
			std::fprintf(stderr, "O15 body %d (turned %.3f, its surface %.0f): of %lld rays, %lld go another way and %lld leave elsewhere\n", body, head[3], head[optics_layout::SURFACE_LIE],
					static_cast<long long>(rays - rays_before), static_cast<long long>(astray - astray_before), static_cast<long long>(loose - loose_before));
		}
	}
	if (rays == 0) {
		return "O15: no body of the scene bends";
	}
	if (astray * 200 > rays || loose * 100 > rays) {
		char buffer[240];
		std::snprintf(buffer, sizeof buffer, "O15: of %lld rays, %lld go another way in single precision and %lld leave elsewhere than in double", static_cast<long long>(rays), static_cast<long long>(astray),
				static_cast<long long>(loose));
		return buffer;
	}
	return "";
}

int optics_room_exit(const OpticsScene &scene, const double p[3], const double u[3], double landing[2]) {
	if (!shader::ready(scene) || !(scene.table[3 * 4 + 2] > 0.0f)) {
		return -1;
	}
	const shader::Use use(scene);
	const shader::vec3 comes = shader::room_exit(shader::vec3(p[0], p[1], p[2]), shader::vec3(u[0], u[1], u[2]), shader::scene_vec(2).x, shader::scene_vec(3).z, shader::scene_vec(3).w);
	landing[0] = comes.y;
	landing[1] = comes.z;
	return static_cast<int>(comes.x);
}

void optics_work(int64_t work[9], bool reset) {
	work[0] = shader::rays_followed;
	for (int i = 0; i < 8; ++i) {
		work[i + 1] = shader::work_done[i];
		if (reset) {
			shader::work_done[i] = 0;
		}
	}
	if (reset) {
		shader::rays_followed = 0;
	}
}

int64_t optics_rays_for(const OpticsScene &scene, int x, int y) {
	if (!shader::ready(scene) || scene.shapes.empty()) {
		return 0;
	}
	const shader::Use use(scene);
	const shader::Path q = shader::at(x, y);
	if (q.refractor < 0 && !q.ways) {
		return 0;
	}
	// a frame in which its content has just changed: its beam, the fixed estimate and the least batch
	const int64_t before = shader::rays_followed;
	shader::beam_means(q, shader::LEAST_BATCH, 0.5, shader::cuts_none(), 0.0, 1.0, false, 1, true);
	return shader::rays_followed - before;
}

double optics_made(const OpticsScene &scene, int x, int y) {
	if (!shader::ready(scene) || scene.shapes.empty()) {
		return 1.0;
	}
	const shader::Use use(scene);
	const shader::Path q = shader::at(x, y);
	if (q.refractor < 0) {
		return 1.0;
	}
	// of the exact reading at one wavelength: each part followed to where its rays part
	return shader::beam_sum(q, 1, 0.5, shader::cuts_none(), 0.0, 1.0, true, 550.0).w;
}

std::string check_O11(const OpticsScene &scene, int x0, int y0, int x1, int y1, OpticsMade made) {
	if (!shader::ready(scene)) {
		return "O11: the scene is not ready";
	}
	const OpticsMade read = made != nullptr ? made : optics_made;
	for (int y = y0; y < y1; ++y) {
		for (int x = x0; x < x1; ++x) {
			const double whole = read(scene, x, y);
			if (std::fabs(whole - 1.0) > 1.0e-9) {
				char buffer[200];
				std::snprintf(buffer, sizeof buffer, "O11: pixel (%d, %d) is read from %.12f of itself", x, y, whole);
				return buffer;
			}
		}
	}
	return "";
}

void optics_truth(const OpticsScene &scene, int x, int y, double rgb[3]) {
	rgb[0] = rgb[1] = rgb[2] = 0.0;
	if (!shader::ready(scene)) {
		return;
	}
	const shader::Use use(scene);
	const shader::Path q = shader::at(x, y);
	const shader::vec3 c = shader::truth(q, truth_shares(scene));
	rgb[0] = c.x;
	rgb[1] = c.y;
	rgb[2] = c.z;
}

// What a pixel's colour is shown as (Stage 46): itself; in the debug infrared view (the scene read in the long-wave
// range), its band signal's temperature's colour, as the pass shows it (linear sRGB)
static void displayed(const OpticsScene &scene, double rgb[3]) {
	if (!(scene.table.size() > 4 * 4 + 3 && scene.table[4 * 4 + 3] > 0.5f)) {
		for (int k = 0; k < 3; ++k) {
			rgb[k] *= scene.exposure; // (Stage 90) at the display's exposure, as the pass shows it
		}
		optics_display_light(rgb, scene.lights_level, scene.exposure); // (Stage 1275) the eye's hue shift past the display's reach, its shoulder
		return;
	}
	const shader::Use use(scene);
	const shader::vec4 c = shader::infrared_shown((rgb[0] + rgb[1] + rgb[2]) / 3.0);
	const double code[3] = { c.x, c.y, c.z };
	for (int k = 0; k < 3; ++k) {
		rgb[k] = code[k] <= 0.04045 ? code[k] / 12.92 : std::pow((code[k] + 0.055) / 1.055, 2.4);
	}
}

double optics_pupil_mm2(double adapting_cd_m2) {
	return shader::to_double(shader::pupil_mm2(adapting_cd_m2));
}

void optics_bezold_bruecke(double rgb[3], double cd_m2, double adapting_cd_m2) {
	const shader::vec3 c = shader::bezold_bruecke(shader::vec3(rgb[0], rgb[1], rgb[2]), cd_m2, adapting_cd_m2);
	rgb[0] = shader::to_double(c.x), rgb[1] = shader::to_double(c.y), rgb[2] = shader::to_double(c.z);
}

void optics_shoulder(double rgb[3]) {
	const shader::vec3 c = shader::shoulder(shader::vec3(rgb[0], rgb[1], rgb[2]));
	rgb[0] = shader::to_double(c.x), rgb[1] = shader::to_double(c.y), rgb[2] = shader::to_double(c.z);
}

void optics_whiten(double rgb[3]) {
	const shader::vec3 c = shader::whiten(shader::vec3(rgb[0], rgb[1], rgb[2]));
	rgb[0] = shader::to_double(c.x), rgb[1] = shader::to_double(c.y), rgb[2] = shader::to_double(c.z);
}

void optics_display_light(double rgb[3], double level, double exposure) {
	optics_bezold_bruecke(rgb, 100.0 * level / std::max(exposure, 1e-6), 100.0 * level);
	optics_whiten(rgb);
	optics_shoulder(rgb);
}

double optics_exposure_target(double level) {
	return shader::exposure_target(level);
}

double optics_exposure_step(double exposure, double target, double dt) {
	return shader::exposure_step(exposure, target, dt);
}

double optics_meter(const std::vector<double> &linear_rgb, int w, int h) {
	// each block's mean light, as the host's meter sums it (a pixel's luminance), the brightest
	const int bx = shader::METER_X, by = shader::METER_Y;
	std::vector<double> sum(static_cast<size_t>(bx * by), 0.0);
	std::vector<int> count(static_cast<size_t>(bx * by), 0);
	for (int y = 0; y < h; ++y) {
		for (int x = 0; x < w; ++x) {
			const size_t at = (static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)) * 3;
			const size_t block = static_cast<size_t>(y * by / h * bx + x * bx / w);
			sum[block] += shader::meter_luminance(shader::vec3(linear_rgb[at], linear_rgb[at + 1], linear_rgb[at + 2]));
			++count[block];
		}
	}
	double best = 0.0;
	for (size_t k = 0; k < sum.size(); ++k) {
		best = count[k] > 0 ? std::max(best, sum[k] / count[k]) : best;
	}
	return best;
}

void optics_pixel(const OpticsScene &scene, int x, int y, double rgba[4]) {
	double rgb[3];
	optics_truth(scene, x, y, rgb);
	displayed(scene, rgb);
	gamut_map(rgb);
	for (int c = 0; c < 3; ++c) {
		rgba[c] = srgb_encode(rgb[c]);
	}
	rgba[3] = 1.0; // the wall where no body is (GAME_SPEC §12.3: the room and the bodies one picture)
}

// (Stage 1747) the fast frame's picture: the bodies as they lie, read straight (truth's own loop where nothing bends the
// view) at `bands` shares. A vessel is read in its own frame, as it stands upright and turned back: the pixel's chord through
// its outline at the pixel's height, all of it liquid where the room's level along its up lies over the place, else gas
// (one liquid, no heap, nothing layered); its glass by its two surfaces' reflection (Schlick's, n = 1.5) of what is behind them all (the wall: a white room's light read brighter, 3.89 to 2.76 mean eye on the upright pour).
// `chord` bit 1: the chord its mean over the vessel's width at that height (pi/4 of it), the same across it; bit 2 (the
// Judge, 18:20Z): its glass outlined as the flat frame outlines it (FLAT_GLASS, 0x6f8aa3, 2 pixels), inside its outline's sides
// and its bottom edge (a stand-in, not a law: what shows a straight read's glass is the bending it lacks)
void optics_straight(const OpticsScene &scene, int x, int y, int bands, int chord, double rgba[4]) {
	rgba[0] = rgba[1] = rgba[2] = 0.0;
	rgba[3] = 1.0;
	if (!shader::ready(scene) || bands < 1) {
		return;
	}
	double rgb[3] = { 0.0, 0.0, 0.0 };
	{
		const shader::Use use(scene);
		shader::Path q = shader::at(x, y);
		q.refractor = -1;
		q.ways = false;
		double edge = 0.0; // (bit 2) the outline's share
		double reflect = 0.0; // the vessels' surfaces' share of what is behind them, turned back to the eye
		const double px = x + 0.5, py = y + 0.5;
		for (int k = 0; k < 4 && k < q.layers; ++k) {
			shader::Layer &l = k == 0 ? q.l0 : (k == 1 ? q.l1 : (k == 2 ? q.l2 : q.l3));
			const int i = shader::body_of(l.body), at = shader::HEADER_VECS + i * shader::BODY_VECS, block = i * shader::SHAPE_BLOCK;
			const shader::vec4 form = shader::scene_vec(at + 1), more = shader::scene_vec(at + 2), head = shader::shape_vec(block);
			if (!(form.x < 0.5) || head.x < 0.0) {
				continue;
			}
			const int s = static_cast<int>(head.x);
			const shader::vec4 shape = shader::shape_vec(s);
			if (!(shape.w > shape.z) || shape.w < -0.5) {
				continue; // (no outline, or made from a path: read as the pass's straight read)
			}
			const shader::vec4 turn = shader::shape_vec(block + 1), rect = shader::shape_vec(block + 2), b3 = shader::shape_vec(block + 3);
			const bool turned = head.w != 0.0;
			const double c = turned ? turn.z : 1.0, sn = turned ? turn.w : 0.0, ox = turned ? turn.x : 0.0, oy = turned ? turn.y : 0.0;
			const double bx = ox + (px - ox) * c + (py - oy) * sn, by = oy - (px - ox) * sn + (py - oy) * c;
			const double cm = form.y, along = (bx - (rect.x + 0.5 * rect.z)) * cm, height = (rect.y + rect.w - by) * cm;
			const double band = (height - shape.z) * 32.0 / (shape.w - shape.z);
			double reach = 0.0;
			if (band >= 0.0 && band < 32.0) {
				const int o = (s + 1 + static_cast<int>(shape.x) * 6) * 4 + static_cast<int>(band);
				reach = shader::shape_vec(o / 4)[o % 4];
			}
			const double r2 = reach * reach - along * along;
			if (!(r2 > 0.0)) {
				l.depth_cm = 0.0;
				l.gas_cm = 0.0;
				continue;
			}
			const double across = (chord & 1) != 0 ? 0.7853981633974483 * 2.0 * reach : 2.0 * std::sqrt(r2);
			const double floor_cm = shader::scene_vec(at + 5).z;
			if ((chord & 2) != 0 && (reach - std::abs(along) < 2.0 * cm || height - shape.z < 2.0 * cm)) {
				edge = edge + (1.0 - edge) * l.cover;
			}
			const double level = b3.x * along + b3.y * height;
			const bool wet = height >= floor_cm && b3.z > 0.5 && level <= b3.w;
			l.depth_cm = wet ? across : 0.0;
			l.gas_cm = height >= floor_cm && !wet ? across : 0.0;
			l.haze = wet ? 1.0 - std::exp(-more.x * across) : 0.0;
			l.solid = 0.0;
			const double cosine = std::sqrt(std::max(r2, 0.0)) / reach, schlick = 0.04 + 0.96 * std::pow(1.0 - cosine, 5.0);
			reflect = reflect + (1.0 - reflect) * std::min(2.0 * schlick, 1.0) * l.cover;
		}
		const auto read = [&](const shader::Path &path) {
			shader::Path r = path;
			shader::bubbles_for(r);
			const shader::Spots sp = shader::path_spots(r, false);
			const double wall = shader::flat_wall(r);
			shader::vec3 sum(0.0);
			for (int j = 0; j < bands; ++j) {
				const double lo = static_cast<double>(j) / bands, hi = static_cast<double>(j + 1) / bands;
				const shader::vec4 a = shader::share(lo), b = shader::share(hi);
				sum = sum + shader::vec3(b.y - a.y, b.z - a.z, b.w - a.w) * shader::flat_band_by(r, sp, wall, lo, hi, 0.5, 0.0);
			}
			return shader::to_linear_srgb(sum);
		};
		shader::vec3 seen = read(q);
		if (reflect > 0.0) {
			shader::Path room = q;
			room.layers = 0; // what is behind them all: the wall
			const shader::vec3 behind = read(room);
			seen = seen * (1.0 - reflect) + behind * reflect;
		}
		if (edge > 0.0) {
			seen = seen * (1.0 - edge) + shader::vec3(0.159, 0.254, 0.366) * edge; // (0x6f8aa3 in linear sRGB)
		}
		rgb[0] = seen.x;
		rgb[1] = seen.y;
		rgb[2] = seen.z;
	}
	displayed(scene, rgb);
	gamut_map(rgb);
	for (int c = 0; c < 3; ++c) {
		rgba[c] = srgb_encode(rgb[c]);
	}
}

// (Stage 1332) the eye's glare as the pass draws it: its steps in the order the GPU's host dispatches them
std::vector<double> optics_glare_drawn(const std::vector<double> &rgb, int w, int h, const OpticsGlare &glare) {
	const size_t n = static_cast<size_t>(w > 0 ? w : 0) * static_cast<size_t>(h > 0 ? h : 0);
	std::vector<double> veil(n * 3, 0.0);
	if (glare.levels <= 0 || n == 0 || rgb.size() != n * 3) {
		return veil;
	}
	float head32[OpticsGlare::HEAD];
	optics_glare_head(glare, w, h, head32);
	std::array<double, OpticsGlare::HEAD> head{};
	std::copy(head32, head32 + OpticsGlare::HEAD, head.begin());
	shader::glare_heads = head.data();
	std::vector<shader::vec3> store;
	shader::glare_store = &store;
	const int levels = glare.levels;
	store.assign(static_cast<size_t>(shader::glare_u(levels)), shader::vec3(0.0));
	for (size_t i = 0; i < n; ++i) {
		store[i] = shader::glare_excess(shader::vec3(rgb[3 * i], rgb[3 * i + 1], rgb[3 * i + 2]));
	}
	for (int l = 1; l < levels; ++l) {
		for (int y = 0; y < shader::glare_h(l); ++y) {
			for (int x = 0; x < shader::glare_w(l); ++x) {
				shader::glare_down(l, x, y);
			}
		}
	}
	for (int l = levels - 1; l >= 0; --l) {
		for (int y = 0; y < shader::glare_h(l); ++y) {
			for (int x = 0; x < shader::glare_w(l); ++x) {
				shader::glare_across(l, x, y);
			}
		}
		if (l == 0) {
			break;
		}
		for (int y = 0; y < shader::glare_h(l); ++y) {
			for (int x = 0; x < shader::glare_w(l); ++x) {
				shader::glare_upward(l, x, y);
			}
		}
	}
	for (int y = 0; y < h; ++y) {
		for (int x = 0; x < w; ++x) {
			const shader::vec3 v = shader::glare_veil(x, y);
			const size_t at = (static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)) * 3;
			veil[at] = v.x, veil[at + 1] = v.y, veil[at + 2] = v.z;
		}
	}
	shader::glare_store = nullptr;
	shader::glare_heads = nullptr;
	return veil;
}

void optics_glare_shown(uint8_t rgba[4], const double rgb[3], const double veil[3], double level, double exposure) {
	// (the display's level and exposure, as a scene shown at them gives them to the source)
	static thread_local OpticsScene at;
	at.lights_level = level;
	at.exposure = static_cast<float>(exposure);
	const OpticsScene *was = shader::current;
	shader::current = &at;
	const shader::vec4 seen(rgba[0] / 255.0, rgba[1] / 255.0, rgba[2] / 255.0, rgba[3] / 255.0);
	const shader::vec4 c = shader::glare_shown(seen, shader::glare_excess(shader::vec3(rgb[0], rgb[1], rgb[2])), shader::vec3(veil[0], veil[1], veil[2]));
	shader::current = was;
	if (c == seen) {
		return; // (as it was, to the byte)
	}
	rgba[0] = static_cast<uint8_t>(std::lround(std::clamp(c.x, 0.0, 1.0) * 255.0));
	rgba[1] = static_cast<uint8_t>(std::lround(std::clamp(c.y, 0.0, 1.0) * 255.0));
	rgba[2] = static_cast<uint8_t>(std::lround(std::clamp(c.z, 0.0, 1.0) * 255.0));
}

std::vector<uint8_t> optics_picture(const OpticsScene &scene, int x, int y, int w, int h) {
	std::vector<uint8_t> out(static_cast<size_t>(w > 0 ? w : 0) * static_cast<size_t>(h > 0 ? h : 0) * 4);
	size_t at = 0;
	for (int row = 0; row < h; ++row) {
		for (int col = 0; col < w; ++col) {
			double rgba[4];
			optics_pixel(scene, x + col, y + row, rgba);
			for (const double v : rgba) {
				out[at++] = static_cast<uint8_t>(std::lround(v * 255.0));
			}
		}
	}
	return out;
}

// ---- the renderer's own frames (their pixels and histories: optics_pixel_host.inc, in the arithmetic asked for)

OpticsFramesCore *optics_frames_exact(int x, int y, int w, int h, int step) {
	return new shader::Frames(x, y, w, h, step);
}

// (Stage 465) a study's build in place of the single-precision one, where one was given
static OpticsFramesCore *(*single_made_by)(int, int, int, int, int) = nullptr;

void OpticsFrames::single_from(OpticsFramesCore *(*make)(int x, int y, int w, int h, int step)) {
	single_made_by = make;
}

OpticsFrames::OpticsFrames(int x, int y, int w, int h, double budget, int step, bool single) :
		x_(x), y_(y), w_(w > 0 ? w : 0), h_(h > 0 ? h : 0), step_(step > 0 ? step : 1), budget_(budget), restarted_(static_cast<size_t>(w_) * static_cast<size_t>(h_), 0) {
	core_ = single ? (single_made_by != nullptr ? single_made_by(x_, y_, w_, h_, step_) : optics_frames_single(x_, y_, w_, h_, step_)) : optics_frames_exact(x_, y_, w_, h_, step_);
}

OpticsFrames::~OpticsFrames() {
	delete core_;
}

void OpticsFrames::frame(const OpticsScene &scene) {
	OpticsFramesCore::Frame f;
	f.number = frame_;
	f.budget = budget_;
	f.keeping = keeping_;
	f.sharing = sharing_;
	f.splitting = splitting_;
	f.apart = aparting_;
	f.apart_blind = apart_blind_;
	f.lean_blind = lean_blind_;
	f.study = study_;
	f.ray_points = ray_points_;
	if (study_ != nullptr) {
		study_->clear();
	}
	f.fresh = fresh_;
	f.stale = stale_;
	f.idle = idle_;
	f.idle_blind = idle_blind_;
	f.turns = turns_;
	f.turns_blind = turns_blind_;
	f.turns_unforeseen = turns_unforeseen_;
	f.rest = rest_;
	f.rest_blind = rest_blind_;
	f.lay = lay_;
	f.ratio = ratio_mode_;
	f.bare = bare_ || carry_; // (what is carried is a body's: a pixel of the wall holds nothing of one)
	f.carry = carry_;
	f.urgent_interleaved = urgent_interleaved_;
	f.urgent_fill = urgent_fill_;
	f.carry_from = seen_revision_;
	f.kept = static_cast<double>(changed_kept_);
	f.moved_kept = static_cast<double>(moved_kept_);
	f.urgent_kept = static_cast<double>(urgent_kept_);
	f.asked = asked_;
	f.ray_asked = ray_asked_;
	f.beams_traced = beams_traced_;
	f.points = points_;
	f.read = read_;
	f.rays = rays_;
	f.most_rays = most_rays_;
	if (!core_->frame(scene, f, restarted_)) {
		return;
	}
	seen_revision_ = scene.revision;
	carried_ = f.carried;
	left_ = f.left;
	asked_ = f.asked;
	ray_asked_ = f.ray_asked;
	beams_traced_ = f.beams_traced;
	points_ = f.points;
	read_ = f.read;
	rays_ = f.rays;
	most_rays_ = f.most_rays;
	corrections_ = f.corrections;
	walls_ = f.walls;
	lean_ = f.lean;
	changed_ = f.changed;
	// (as the GPU's exposure pass keeps it, in whole numbers)
	changed_kept_ = std::max(static_cast<int64_t>(changed_), changed_kept_ - changed_kept_ / 8);
	ratio_held_.taken += f.ratio_taken;
	ratio_held_.read += f.ratio_read;
	ratio_held_.over += f.ratio_over;
	ratio_held_.worst = std::max(ratio_held_.worst, f.ratio_worst);
	ratio_held_.most_since = std::max(ratio_held_.most_since, f.ratio_most_since);
	idled_ = f.idled;
	waiting_ = f.waiting;
	most_waited_ = f.most_waited;
	moved_ = f.moved;
	moved_kept_ = std::max(static_cast<int64_t>(moved_), moved_kept_ - moved_kept_ / 8);
	moved_waiting_ = f.moved_waiting;
	urgent_ = f.urgent;
	urgent_kept_ = std::max(static_cast<int64_t>(urgent_), urgent_kept_ - urgent_kept_ / 8);
	urgent_waiting_ = f.urgent_waiting;
	rested_ = f.rested;
	laid_ = f.laid;
	++frame_;
}

void OpticsFrames::move(int x, int y) {
	x_ = x;
	y_ = y;
	core_->move(x, y);
	std::fill(restarted_.begin(), restarted_.end(), static_cast<uint8_t>(0));
	frame_ = 0;
	asked_ = points_ = ray_asked_ = beams_traced_ = changed_ = 0.0;
	changed_kept_ = 0;
}

void OpticsFrames::state(int x, int y, double hist[4], double prox[4], double aux[4]) const {
	core_->state(x, y, hist, prox, aux);
}

void OpticsFrames::colour(const OpticsScene &scene, int x, int y, double rgb[3]) const {
	core_->colour(scene, x, y, rgb);
}

void OpticsFrames::shown(const OpticsScene &scene, int x, int y, double rgba[4]) const {
	core_->shown(scene, x, y, rgba);
}

void OpticsFrames::bend(const OpticsScene &scene, double x, double y, double out[2]) const {
	core_->bend(scene, x, y, out);
}

void OpticsFrames::seen_box(const OpticsScene &scene, double x, double y, double size, double out[4]) const {
	core_->seen_box(scene, x, y, size, out);
}

void OpticsFrames::resample(const OpticsFrames &anchor, const OpticsScene &scene, const double now[3], const double from[3], bool full_key, const double *view) {
	const double n[4] = { now[0], now[1], now[2], 0.0 }, f[4] = { from[0], from[1], from[2], 0.0 };
	core_->resample(scene, *anchor.core_, n, f, full_key, view);
	asked_ = ray_asked_ = 0.0;
}

bool OpticsFrames::kept_fresh(const OpticsScene &scene, int x, int y, bool &holds) const {
	return core_->kept_fresh(scene, x, y, holds);
}

bool OpticsFrames::walls_fresh(const OpticsScene &scene, int x, int y, bool &holds) const {
	return core_->walls_fresh(scene, x, y, holds);
}

bool OpticsFrames::went_on_fresh(const OpticsScene &scene, int x, int y, bool &holds) const {
	return core_->went_on_fresh(scene, x, y, holds);
}

void OpticsFrames::corrupt_walls(const OpticsScene &scene, int x, int y, int how) {
	core_->corrupt_walls(scene, x, y, how);
}

std::string check_O16(const OpticsFrames &exact, const OpticsFrames &single, const OpticsScene &scene, int x0, int y0, int x1, int y1, int step, double stats[4]) {
	if (!shader::ready(scene) || step < 1) {
		return "O16: the scene is not ready";
	}
	const auto seen = [](const double c[3]) {
		return shown(chem::optics::Xyz{ 0.4124564 * c[0] + 0.3575761 * c[1] + 0.1804375 * c[2], 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2], 0.0193339 * c[0] + 0.1191920 * c[1] + 0.9503041 * c[2] });
	};
	int64_t covered = 0, apart = 0;
	double worst = 0.0, sum = 0.0;
	for (int y = y0; y < y1; y += step) {
		for (int x = x0; x < x1; x += step) {
			if (optics_cover(scene, x, y) < OPTICS_PARITY_COVER) {
				continue;
			}
			double a[3], b[3];
			exact.colour(scene, x, y, a);
			single.colour(scene, x, y, b);
			const double d = eye_difference(seen(a), seen(b));
			++covered;
			sum += d;
			worst = std::max(worst, d);
			apart += d > EYE_VISIBLE ? 1 : 0;
		}
	}
	const double mean = covered > 0 ? sum / static_cast<double>(covered) : 0.0;
	if (stats != nullptr) {
		stats[0] = static_cast<double>(covered);
		stats[1] = static_cast<double>(apart);
		stats[2] = worst;
		stats[3] = mean;
	}
	if (covered == 0) {
		return "O16: no pixel of a body was compared";
	}
	if (mean > 1.0 || apart * 200 > covered) {
		char buffer[240];
		std::snprintf(buffer, sizeof buffer, "O16: in single precision %lld of %lld pixels are visibly not what they are in double (the worst %.1f on the eye metric, the mean %.2f)", static_cast<long long>(apart), static_cast<long long>(covered), worst,
				mean);
		return buffer;
	}
	return "";
}

std::string check_O13(const OpticsFrames &frames, int64_t most) {
	if (frames.most_rays() > most) {
		char buffer[200];
		std::snprintf(buffer, sizeof buffer, "O13: a pixel followed %lld rays in a frame (%lld at most)", static_cast<long long>(frames.most_rays()), static_cast<long long>(most));
		return buffer;
	}
	return "";
}

std::string check_O12(const OpticsFrames &frames, const OpticsScene &scene, int x0, int y0, int x1, int y1, int step, int64_t *held) {
	if (!shader::ready(scene)) {
		return "O12: the scene is not ready";
	}
	int64_t count = 0;
	for (int y = y0; y < y1; y += step) {
		for (int x = x0; x < x1; x += step) {
			bool holds = false;
			if (!frames.kept_fresh(scene, x, y, holds)) {
				char buffer[200];
				std::snprintf(buffer, sizeof buffer, "O12: pixel (%d, %d) keeps beams that are not those of what it looks through now", x, y);
				return buffer;
			}
			count += holds ? 1 : 0;
		}
	}
	if (held != nullptr) {
		*held = count;
	}
	return "";
}

std::string check_O36(const OpticsFrames &whole, const OpticsFrames &split, const OpticsScene &scene, int x0, int y0, int x1, int y1, int step) {
	if (!shader::ready(scene)) {
		return "O36: the scene is not ready";
	}
	for (int y = y0; y < y1; y += step) {
		for (int x = x0; x < x1; x += step) {
			double h0[4], p0[4], a0[4], h1[4], p1[4], a1[4], c0[3], c1[3];
			whole.state(x, y, h0, p0, a0);
			split.state(x, y, h1, p1, a1);
			whole.colour(scene, x, y, c0);
			split.colour(scene, x, y, c1);
			bool same = true;
			for (int k = 0; k < 4; ++k) {
				same = same && h0[k] == h1[k] && p0[k] == p1[k] && a0[k] == a1[k];
			}
			for (int k = 0; k < 3; ++k) {
				same = same && c0[k] == c1[k];
			}
			if (!same) {
				char buffer[200];
				std::snprintf(buffer, sizeof buffer, "O36: pixel (%d, %d) stepped by the lean pass is not as the full pass alone steps it", x, y);
				return buffer;
			}
		}
	}
	return "";
}

int optics_colour_stride(double changed, double points) {
	return static_cast<int>(shader::to_double(shader::colour_stride(shader::real(changed), shader::real(points))));
}

int optics_colour_stride_past(double changed, double points, double before) {
	return static_cast<int>(shader::to_double(shader::colour_stride_past(shader::real(changed), shader::real(points), shader::real(before))));
}

int optics_moved_stride(double moved, double before) {
	return static_cast<int>(shader::to_double(shader::moved_stride(shader::real(moved), shader::real(before))));
}

double optics_moved_a_frame() {
	return shader::to_double(shader::MOVED_A_FRAME);
}

double optics_colour_points(double changed, double points) {
	return shader::to_double(shader::colour_points(shader::real(changed), shader::real(points)));
}

bool optics_colour_turn(int x, int y, int frame, int stride) {
	return shader::colour_turn(shader::vec2(x + 0.5, y + 0.5), frame, shader::real(static_cast<double>(stride)));
}

int optics_colour_stride_most() {
	return static_cast<int>(shader::to_double(shader::COLOUR_STRIDE_MOST));
}

std::string check_O41(const OpticsFrames &whole, const OpticsFrames &idle, const OpticsScene &scene, int x0, int y0, int x1, int y1, int step) {
	if (!shader::ready(scene)) {
		return "O41: the scene is not ready";
	}
	for (int y = y0; y < y1; y += step) {
		for (int x = x0; x < x1; x += step) {
			double h0[4], p0[4], a0[4], h1[4], p1[4], a1[4], c0[3], c1[3];
			whole.state(x, y, h0, p0, a0);
			idle.state(x, y, h1, p1, a1);
			whole.colour(scene, x, y, c0);
			idle.colour(scene, x, y, c1);
			bool same = true;
			for (int k = 0; k < 4; ++k) {
				same = same && h0[k] == h1[k] && p0[k] == p1[k] && a0[k] == a1[k];
			}
			for (int k = 0; k < 3; ++k) {
				same = same && c0[k] == c1[k];
			}
			if (!same) {
				char buffer[200];
				std::snprintf(buffer, sizeof buffer, "O41: pixel (%d, %d) with its idle steps not taken is not as it is with every step taken", x, y);
				return buffer;
			}
		}
	}
	return "";
}

double optics_shimmer_most(const OpticsScene &scene) {
	const shader::Use use(scene);
	return shader::to_double(shader::shimmer_most());
}

bool optics_wall_even(const OpticsScene &scene, int x, int y) {
	const shader::Use use(scene);
	shader::wall_base = 0;
	const int reach = static_cast<int>(std::ceil(shader::to_double(shader::shimmer_most()))) + 1, left = x - x % 2; // (its tile, two pixels wide)
	const double light = shader::to_double(shader::wall_even(y - reach, shader::real(static_cast<double>(left - reach)), shader::real(static_cast<double>(left + 2 + reach))));
	for (int row = y - reach; row <= y + reach; ++row) {
		const double there = shader::to_double(shader::wall_even(row, shader::real(static_cast<double>(left - reach)), shader::real(static_cast<double>(left + 2 + reach))));
		if (there < 0.0 || there != light) {
			return false;
		}
	}
	return true;
}

std::string check_O46(const OpticsScene &before, const OpticsScene &now, int step, int64_t *same) {
	if (!shader::ready(before) || !shader::ready(now)) {
		return "O46: the scene is not ready";
	}
	struct Looked {
		uint32_t told;
		double is[7];
	};
	const auto row_of = [&](const OpticsScene &scene, int y) {
		const shader::Use use(scene, true);
		std::vector<Looked> row;
		for (int x = step / 2; x < 1920; x += step) {
			const shader::vec2 p(x + 0.5, y + 0.5);
			const shader::Path q = shader::path_of(p, 1.0);
			row.push_back({ static_cast<uint32_t>(shader::tile_told(p)), { shader::to_double(q.key.x), shader::to_double(q.key.y), shader::to_double(q.key.z), shader::to_double(q.key.w), shader::to_double(q.cover), static_cast<double>(q.refractor), static_cast<double>(q.relay) } });
		}
		return row;
	};
	int64_t count = 0;
	for (int y = step / 2; y < 1080; y += step) {
		const std::vector<Looked> was = row_of(before, y), is = row_of(now, y);
		for (size_t k = 0; k < is.size(); ++k) {
			if (is[k].told == 0 || is[k].told != was[k].told) {
				continue;
			}
			++count;
			if (!std::equal(is[k].is, is[k].is + 7, was[k].is)) {
				char buffer[240];
				std::snprintf(buffer, sizeof buffer, "O46: pixel (%d, %d) looks through something else, and its tile's squares say what they said", static_cast<int>(k) * step + step / 2, y);
				return buffer;
			}
		}
	}
	if (same != nullptr) {
		*same = count;
	}
	return "";
}

std::string check_O49(const OpticsScene &before, const OpticsScene &now, int step, int64_t *turned) {
	if (!shader::ready(before) || !shader::ready(now)) {
		return "O49: the scene is not ready";
	}
	struct Looked {
		bool waits;
		double x, y;
	};
	const auto row_of = [&](const OpticsScene &scene, int y) {
		const shader::Use use(scene, true);
		std::vector<Looked> row;
		for (int x = step / 2; x < 1920; x += step) {
			const shader::vec2 p(x + 0.5, y + 0.5);
			const shader::Path q = shader::path_of(p, 1.0);
			row.push_back({ shader::bent_waits(p), shader::to_double(q.shape.x), shader::to_double(q.shape.y) });
		}
		return row;
	};
	const bool begun = now.bent_waits >= 1.0;
	int64_t count = 0;
	char buffer[240];
	for (int y = step / 2; y < 1080; y += step) {
		const std::vector<Looked> was = row_of(before, y), is = row_of(now, y);
		for (size_t k = 0; k < is.size(); ++k) {
			const int x = static_cast<int>(k) * step + step / 2;
			const bool same = is[k].x == was[k].x && is[k].y == was[k].y, turn = was[k].waits && !is[k].waits;
			if (is[k].waits && !was[k].waits && !begun) {
				std::snprintf(buffer, sizeof buffer, "O49: pixel (%d, %d) had taken the move up and waits for it again", x, y);
				return buffer;
			}
			if (!same && !turn) {
				std::snprintf(buffer, sizeof buffer, "O49: pixel (%d, %d) is told of a slight move of the rays and it is not its tile's turn", x, y);
				return buffer;
			}
			count += same ? 0 : 1;
		}
	}
	// (a tile's pixels of the sample: the turns are the tiles')
	const double whole = static_cast<double>(step) * step, tile = std::max(1.0, static_cast<double>(BATCH_TILE_X) / step) * std::max(1.0, static_cast<double>(BATCH_TILE_Y) / step);
	if (static_cast<double>(count) > 1.5 * OPTICS_BENT_A_FRAME / whole + 8.0 * tile) {
		std::snprintf(buffer, sizeof buffer, "O49: %lld pixels of the sample told of a slight move in a frame that has room for %.0f", static_cast<long long>(count), OPTICS_BENT_A_FRAME / whole);
		return buffer;
	}
	if (turned != nullptr) {
		*turned = count;
	}
	return "";
}

std::string check_O42(const OpticsFrames &frames, int64_t kept_before, int64_t moved_before, int64_t urgent_before) {
	char buffer[240];
	const int most = optics_colour_stride_most();
	if (frames.most_waited() >= most) {
		std::snprintf(buffer, sizeof buffer, "O42: a pixel has waited %d frames to be coloured again (the longest stride is %d)", frames.most_waited(), most);
		return buffer;
	}
	const double points = frames.ray_points() / (static_cast<double>(frames.step()) * frames.step());
	const int stride = optics_colour_stride(static_cast<double>(kept_before), points);
	const double room = std::max(points * shader::to_double(shader::COLOUR_SHARE) / shader::to_double(shader::RAY_POINTS_A_COLOUR), 1.0);
	const int64_t coloured = frames.changed() - frames.waiting();
	// (a tile's pixels of the sample: the turns are the tiles')
	const double tile = std::max(1.0, static_cast<double>(BATCH_TILE_X) / frames.step()) * std::max(1.0, static_cast<double>(BATCH_TILE_Y) / frames.step());
	// (Stage 534: a frame that finds more changed than were known of colours them at the stride it has as far as the room
	// goes, and the rest by the longest)
	const double past = std::max(static_cast<double>(frames.changed()) - stride * room, 0.0) / most;
	if (stride < most && static_cast<double>(coloured) > 1.5 * (room + past) + 4.0 * tile) {
		std::snprintf(buffer, sizeof buffer, "O42: %lld pixels of %lld changed coloured again in a frame whose budget has room for %.0f (%lld counted before it: a stride of %d)", static_cast<long long>(coloured),
				static_cast<long long>(frames.changed()), room, static_cast<long long>(kept_before), stride);
		return buffer;
	}
	if (moved_before >= 0) {
		const double whole = static_cast<double>(frames.step()) * frames.step(), a_frame = optics_moved_a_frame() / whole;
		const int moves = optics_moved_stride(static_cast<double>(moved_before) * whole, 0.0);
		const int64_t traced = frames.moved() - frames.moved_waiting();
		const double over = std::max(static_cast<double>(frames.moved()) - moves * a_frame, 0.0) / most;
		if (moves < most && static_cast<double>(traced) > 1.5 * (a_frame + over) + 4.0 * tile) {
			std::snprintf(buffer, sizeof buffer, "O42: %lld pixels of %lld whose rays moved traced again in a frame that has room for %.0f (%lld counted before it: a stride of %d)", static_cast<long long>(traced),
					static_cast<long long>(frames.moved()), a_frame, static_cast<long long>(moved_before), moves);
			return buffer;
		}
	}
	if (urgent_before >= 0) {
		// (Stage 583) and so those that look through a carried vessel and another that stood, by their own count
		const double whole = static_cast<double>(frames.step()) * frames.step(), a_frame = optics_moved_a_frame() / whole;
		const int moves = static_cast<int>(shader::to_double(shader::urgent_stride(shader::real(static_cast<double>(urgent_before) * whole), shader::real(0.0))));
		const int64_t traced = frames.urgent() - frames.urgent_waiting();
		const double over = std::max(static_cast<double>(frames.urgent()) - moves * a_frame, 0.0) / most;
		if (moves < most && static_cast<double>(traced) > 1.5 * (a_frame + over) + 4.0 * tile) {
			std::snprintf(buffer, sizeof buffer, "O42: %lld pixels of %lld that look through a carried vessel and another traced again in a frame that has room for %.0f (%lld counted before it: a stride of %d)",
					static_cast<long long>(traced), static_cast<long long>(frames.urgent()), a_frame, static_cast<long long>(urgent_before), moves);
			return buffer;
		}
	}
	return "";
}

std::string check_O37(const OpticsFrames &whole, const OpticsFrames &apart, const OpticsScene &scene, int x0, int y0, int x1, int y1, int step) {
	if (!shader::ready(scene)) {
		return "O37: the scene is not ready";
	}
	const auto near = [](double a, double b) { return std::abs(a - b) <= 1.0e-12 * std::max({ 1.0, std::abs(a), std::abs(b) }); };
	for (int y = y0; y < y1; y += step) {
		for (int x = x0; x < x1; x += step) {
			double h0[4], p0[4], a0[4], h1[4], p1[4], a1[4], c0[3], c1[3];
			whole.state(x, y, h0, p0, a0);
			apart.state(x, y, h1, p1, a1);
			whole.colour(scene, x, y, c0);
			apart.colour(scene, x, y, c1);
			bool same = true;
			for (int k = 0; k < 4; ++k) {
				same = same && near(h0[k], h1[k]) && near(p0[k], p1[k]) && (k == 0 || near(a0[k], a1[k]));
			}
			// (Stage 345) its noise, the square of the eye's distance between two estimates near each other (history_take):
			// the estimates' rounding divided by that distance, held to it (a print's thin strokes: 1.1e-12 of 1.5)
			same = same && std::abs(a0[0] - a1[0]) <= 1.0e-10 * std::max({ 1.0, std::abs(a0[0]), std::abs(a1[0]) });
			// (Stage 473) its colour shown: its history and proximity (held above) and its bubbles at the display's phase, whose
			// lattice turns a tap's rounding at a bubble's edge into more (a flask fizzing over malachite: 1.7e-13 of its
			// history, 8e-9 of its colour): held to a millionth, far under what a screen shows
			for (int k = 0; k < 3; ++k) {
				same = same && std::abs(c0[k] - c1[k]) <= 1.0e-6 * std::max({ 1.0, std::abs(c0[k]), std::abs(c1[k]) });
			}
			if (!same) {
				// (Stage 473) and what of it differs: its history, points, ages and colour, in place and apart
				char buffer[1200];
				std::snprintf(buffer, sizeof buffer,
						"O37: pixel (%d, %d) with its parts read apart is not as it is read with them in place (h %.17g %.17g %.17g %.17g / %.17g %.17g %.17g %.17g; p %.17g %.17g / %.17g %.17g; a %.17g %.17g / %.17g %.17g; c %.17g %.17g %.17g / %.17g %.17g %.17g)",
						x, y, h0[0], h0[1], h0[2], h0[3], h1[0], h1[1], h1[2], h1[3], p0[0], p0[1], p1[0], p1[1], a0[0], a0[1], a1[0], a1[1], c0[0], c0[1], c0[2], c1[0], c1[1], c1[2]);
				return buffer;
			}
		}
	}
	return "";
}

std::string check_O48(const OpticsFrames &frames, const OpticsScene &scene, int x0, int y0, int x1, int y1, int step, int64_t *held) {
	if (!shader::ready(scene)) {
		return "O48: the scene is not ready";
	}
	int64_t count = 0;
	for (int y = y0; y < y1; y += step) {
		for (int x = x0; x < x1; x += step) {
			bool holds = false;
			if (!frames.went_on_fresh(scene, x, y, holds)) {
				char buffer[200];
				std::snprintf(buffer, sizeof buffer, "O48: pixel (%d, %d) went on as it was and does not show what it would were it read again", x, y);
				return buffer;
			}
			count += holds ? 1 : 0;
		}
	}
	if (held != nullptr) {
		*held = count;
	}
	return "";
}

std::string check_O35(const OpticsFrames &frames, const OpticsScene &scene, int x0, int y0, int x1, int y1, int step, int64_t *held) {
	if (!shader::ready(scene)) {
		return "O35: the scene is not ready";
	}
	int64_t count = 0;
	for (int y = y0; y < y1; y += step) {
		for (int x = x0; x < x1; x += step) {
			bool holds = false;
			if (!frames.walls_fresh(scene, x, y, holds)) {
				char buffer[200];
				std::snprintf(buffer, sizeof buffer, "O35: pixel (%d, %d) reads walls kept with its beams that are not those its steps find", x, y);
				return buffer;
			}
			count += holds ? 1 : 0;
		}
	}
	if (held != nullptr) {
		*held = count;
	}
	return "";
}

double OpticsFrames::points() const {
	return points_;
}

double OpticsFrames::asked() const {
	return asked_;
}

int OpticsFrames::frames() const {
	return frame_;
}

double OpticsFrames::spent(int x, int y) const {
	return core_->spent(x, y);
}

bool OpticsFrames::restarted(int x, int y) const {
	const int col = (x - x_) / step_, row = (y - y_) / step_;
	return x >= x_ && y >= y_ && col < w_ && row < h_ && restarted_[static_cast<size_t>(row) * static_cast<size_t>(w_) + static_cast<size_t>(col)] != 0;
}

// ---- the GPU's picture against the truth (O4)

namespace {

// O4 over every `stride`th row of the picture, from row `from`
OpticsParity compare_rows(const OpticsScene &scene, const uint8_t *picture, int w, int h, int from, int stride) {
	OpticsParity out;
	for (int row = from; row < h; row += stride) {
		const uint8_t *rgba = picture + static_cast<size_t>(row) * static_cast<size_t>(w) * 4;
		for (int col = 0; col < w; ++col, rgba += 4) {
			const float cx = static_cast<float>(col), cy = static_cast<float>(row);
			bool hidden = false; // (Stage 549) under an open panel: the host steps nothing there
			for (size_t k = 0; k + 3 < scene.covers.size(); k += 4) {
				hidden = hidden || (cx >= scene.covers[k] && cx < scene.covers[k + 2] && cy >= scene.covers[k + 1] && cy < scene.covers[k + 3]);
			}
			if (hidden) {
				continue;
			}
			// Where a body covers less than a fiftieth of a pixel it is not held to account: whether such a
			// pixel is in the body at all turns on the last bit of a sum, and float32 and float64 need not agree.
			if (optics_cover(scene, col, row) < OPTICS_PARITY_COVER) {
				continue;
			}
			double rgb[3];
			optics_truth(scene, col, row, rgb);
			displayed(scene, rgb);
			const CieLab truth = shown(chem::optics::Xyz{ 0.4124564 * rgb[0] + 0.3575761 * rgb[1] + 0.1804375 * rgb[2], 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2],
					0.0193339 * rgb[0] + 0.1191920 * rgb[1] + 0.9503041 * rgb[2] });
			double lin[3];
			for (int c = 0; c < 3; ++c) {
				const double e = rgba[c] / 255.0;
				lin[c] = e <= 0.04045 ? e / 12.92 : std::pow((e + 0.055) / 1.055, 2.4);
			}
			const CieLab seen = to_lab(chem::optics::Xyz{ 0.4124564 * lin[0] + 0.3575761 * lin[1] + 0.1804375 * lin[2], 0.2126729 * lin[0] + 0.7151522 * lin[1] + 0.0721750 * lin[2],
					0.0193339 * lin[0] + 0.1191920 * lin[1] + 0.9503041 * lin[2] });
			const double d = eye_difference(truth, seen);
			++out.covered;
			if (d > out.worst) {
				out.worst = d;
				out.worst_x = col;
				out.worst_y = row;
			}
			out.over += d > EYE_VISIBLE ? 1 : 0;
			if (d > EYE_VISIBLE && std::getenv("LAB_O4_PRINT") != nullptr) { // (a measurement: what the two are, where they part)
				double area[3];
				optics_area_truth(scene, col, row, 8, area);
				// and what the pixel's own frames come to, in double and in single precision (Stage 35): the source
				// as the GPU runs it, where no GPU runs
				double settled[2][3];
				for (int single = 0; single < 2; ++single) {
					OpticsFrames frames(col, row, 1, 1, 16.0, 1, single == 1);
					for (int f = 0; f < 240; ++f) {
						frames.frame(scene);
					}
					frames.colour(scene, col, row, settled[single]);
				}
				std::fprintf(stderr,
						"O4 (%d, %d): %.1f apart; the picture %.3f %.3f %.3f, the reference's reading %.3f %.3f %.3f, the truth of its area %.3f %.3f %.3f, its frames in double %.3f %.3f %.3f, in single precision %.3f %.3f %.3f\n", col,
						row, d, lin[0], lin[1], lin[2], rgb[0], rgb[1], rgb[2], area[0], area[1], area[2], settled[0][0], settled[0][1], settled[0][2], settled[1][0], settled[1][1], settled[1][2]);
			}
		}
	}
	return out;
}

} // namespace

OpticsParity optics_compare(const OpticsScene &scene, const uint8_t *rgba, int w, int h) {
	if (!shader::ready(scene) || w <= 0 || h <= 0) {
		return OpticsParity{};
	}
	// the truth costs a pixel thousands of rays: the rows are dealt among the machine's threads, one each in
	// turn (the bodies are in a few rows of the screen, and a thread given a band of rows would have them all)
	const int threads = static_cast<int>(std::max(1u, std::min(16u, std::thread::hardware_concurrency())));
	std::vector<OpticsParity> parts(static_cast<size_t>(threads));
	std::vector<std::thread> workers;
	for (int t = 0; t < threads; ++t) {
		workers.emplace_back([&, t] { parts[static_cast<size_t>(t)] = compare_rows(scene, rgba, w, h, t, threads); });
	}
	OpticsParity out;
	for (size_t t = 0; t < workers.size(); ++t) {
		workers[t].join();
		const OpticsParity &p = parts[t];
		out.covered += p.covered;
		out.over += p.over;
		if (p.worst > out.worst) {
			out.worst = p.worst;
			out.worst_x = p.worst_x;
			out.worst_y = p.worst_y;
		}
	}
	return out;
}

// ---- invariants

// ---- the long-wave range (GAME_SPEC §12.4, Stage 46)

std::string check_O21(const OpticsScene &scene, int x0, int y0, int x1, int y1, int step, int points, double tolerance) {
	using namespace optics_layout;
	if (!shader::ready(scene)) {
		return "O21: the scene is not the size the renderer reads";
	}
	if (!(scene.table[4 * 4 + 3] > 0.5f)) {
		return "O21: the scene is not read in the long-wave range";
	}
	char text[240];
	int read = 0;
	for (int y = y0; y < y1; y += step) {
		for (int x = x0; x < x1; x += step) {
			if (optics_cover(scene, x, y) <= 0.0) {
				continue;
			}
			for (int k = 0; k < points; ++k) {
				const double nm = chem::optics::LWIR_FIRST_NM + (chem::optics::LWIR_COUNT - 1.0) * chem::optics::LWIR_STEP_NM * (k + 0.5) / points;
				const double v = optics_through(scene, x, y, nm);
				++read;
				if (!(std::fabs(v - 1.0) <= tolerance)) {
					std::snprintf(text, sizeof text, "O21: pixel (%d, %d) at %g nm reads %.15g of the room's long-wave light, not 1", x, y, nm, v);
					return text;
				}
			}
		}
	}
	if (read == 0) {
		return "O21: no pixel of the region is a body's";
	}
	return "";
}

std::string check_O22(double pass, double absorbed, double turned, double tolerance) {
	char text[200];
	if (!(pass >= -tolerance && absorbed >= -tolerance && turned >= -tolerance) || !(std::fabs(pass + absorbed + turned - 1.0) <= tolerance)) {
		std::snprintf(text, sizeof text, "O22: a ray's shares are passed %.15g, taken in %.15g, turned away %.15g: not all of it", pass, absorbed, turned);
		return text;
	}
	return "";
}

std::string check_O23(const chem::optics::EnergyTable &light, double room_kelvin) {
	char text[200];
	const double closed = chem::optics::band_signal(room_kelvin);
	if (!(std::fabs(light.signal - closed) <= 1e-7 * closed)) {
		std::snprintf(text, sizeof text, "O23: the long-wave light's whole is %.12g W/m2/sr; the band's integral at %g K is %.12g", light.signal, room_kelvin, closed);
		return text;
	}
	for (double kelvin = 230.0; kelvin <= 2500.0; kelvin *= 1.21) {
		for (const double e : { 0.1, 0.3, 0.95, 1.0 }) {
			const double signal = e * chem::optics::band_signal(kelvin) + (1.0 - e) * chem::optics::band_signal(room_kelvin);
			const double back = chem::optics::brightness_kelvin(signal, e, room_kelvin);
			if (!(std::fabs(back - kelvin) <= 1e-3)) {
				std::snprintf(text, sizeof text, "O23: %g K at an emissivity of %g comes back as %.6f K", kelvin, e, back);
				return text;
			}
		}
	}
	return "";
}

std::string check_O24(const OpticsScene &with, const OpticsScene &without, int x0, int y0, int x1, int y1, int step) {
	char text[240];
	for (int y = y0; y < y1; y += step) {
		for (int x = x0; x < x1; x += step) {
			double a[3], b[3];
			optics_truth(with, x, y, a);
			optics_truth(without, x, y, b);
			for (int c = 0; c < 3; ++c) {
				if (a[c] != b[c]) {
					std::snprintf(text, sizeof text, "O24: pixel (%d, %d): %.17g with the long-wave range, %.17g without (channel %d)", x, y, a[c], b[c], c);
					return text;
				}
			}
		}
	}
	return "";
}

bool optics_ray_shares(const OpticsScene &scene, int body, double x, double y, double nm, bool truth, double out[3]) {
	using namespace optics_layout;
	if (!shader::ready(scene) || body < 0 || body >= static_cast<int>(scene.table[0])) {
		return false;
	}
	const shader::Use use(scene);
	shader::band_range = nm > 7000.0 ? 1 : 0;
	if (!shader::trace_bends(body)) {
		return false;
	}
	const double gap = shader::scene_vec(3).x, z = -shader::scene_vec(HEADER_VECS + body * BODY_VECS + 5).y * gap;
	const double from_z = -(shader::scene_vec(3).y + 1.0) * gap - 400.0;
	const int core = shader::trace_core(body, y);
	if (truth) {
		Line line{ x, y, from_z, 0.0, 0.0, 1.0 };
		const Exact e = exact_body(body, nm, z, line);
		if (!e.met || e.meetings == 0) {
			return false;
		}
		out[0] = e.pass;
		out[1] = e.absorbed;
		out[2] = e.turned;
		return true;
	}
	const shader::BodyMet e = shader::trace_body(body, core, nm, z, shader::vec3(x, y, from_z), shader::vec3(0.0, 0.0, 1.0), true, shader::vec4(-1.0), 0.0);
	if (!e.met) {
		return false;
	}
	out[0] = e.pass;
	out[1] = e.absorbed;
	out[2] = e.turned;
	return true;
}

double optics_lwir_signal(const OpticsScene &scene, double x, double y, double size, int bands, uint32_t hide) {
	if (!shader::ready(scene) || bands < 1) {
		return 1.0;
	}
	const shader::Use use(scene, true); // (Stage 233: the thermal camera's, the mean scene)
	shader::range_fixed = true;
	shader::band_range = 1;
	shader::ray_hide = static_cast<int>(hide);
	const shader::vec2 p(x, y);
	const shader::Path q = shader::path_of(p, size);
	double sum = 0.0;
	for (int j = 0; j < bands; ++j) {
		const double nm = shader::share((j + 0.5) / bands).x + 380.0;
		if (q.layers == 0) {
			sum += 1.0;
		} else if (q.refractor >= 0 || q.ways) {
			const shader::RayMet m = shader::ray_met(p, nm, true);
			const shader::vec2 t = shader::ray_shade(m, nm);
			sum += t.x + t.y;
		} else {
			sum += shader::along(q, nm, 1.0, 0.0, 0.0, false, 1.0);
		}
	}
	shader::range_fixed = false;
	shader::ray_hide = 0;
	shader::band_range = 0;
	return sum / bands;
}

bool optics_relay_truth(const OpticsScene &scene, int x, int y, double rgb[3]) {
	using namespace optics_layout;
	optics_truth(scene, x, y, rgb); // what is in front of the display, and its face, in the visible
	if (!shader::ready(scene)) {
		return false;
	}
	const shader::Use use(scene);
	const shader::vec2 p(x + 0.5, y + 0.5);
	const shader::Path q = shader::path_of(p, 1.0);
	if (q.relay < 0) {
		return false;
	}
	const int b = shader::relay_block(q.relay);
	const shader::vec4 h0 = shader::image_vec(b), h1 = shader::image_vec(b + 1);
	// its primaries through its front, every share of the visible light its own band
	double a[3][3] = {};
	shader::band_range = 0;
	const int bands = 1024;
	for (int j = 0; j < bands; ++j) {
		const shader::vec4 lo = shader::share(static_cast<double>(j) / bands), hi = shader::share(static_cast<double>(j + 1) / bands);
		const double nm = shader::share((j + 0.5) / bands).x + 380.0, through = shader::relay_through(q, nm);
		for (int c = 0; c < 3; ++c) {
			const double light = through * shader::relay_primary(b, c, nm);
			const shader::vec3 lin = shader::to_linear_srgb(shader::vec3((hi.y - lo.y) * light, (hi.z - lo.z) * light, (hi.w - lo.w) * light));
			a[c][0] += lin.x;
			a[c][1] += lin.y;
			a[c][2] += lin.z;
		}
	}
	// its sensor pixel's mean long-wave light, by the truth's own tracer: a grid over the pixel, every share its band
	const shader::vec3 sensor = shader::relay_sensor(q.relay, p);
	shader::range_fixed = true;
	shader::band_range = 1;
	shader::ray_hide = static_cast<int>(h1.z);
	const int grid = 6, shares = 96;
	double sum = 0.0;
	for (int i = 0; i < grid; ++i) {
		for (int k = 0; k < grid; ++k) {
			const shader::vec2 at(sensor.x + ((i + 0.5) / grid - 0.5) * sensor.z, sensor.y + ((k + 0.5) / grid - 0.5) * sensor.z);
			for (int j = 0; j < shares; ++j) {
				sum += exact_through(at, 1.0e-3, shader::share((j + 0.5) / shares).x + 380.0);
			}
		}
	}
	shader::range_fixed = false;
	shader::ray_hide = 0;
	shader::band_range = 0;
	const double signal = sum / (grid * grid * shares);
	// as the camera reads it, and shows it
	const double own = (signal - (1.0 - h0.z) * h0.w) / std::max(static_cast<double>(h0.z), 1e-6);
	const double t = std::clamp((shader::infrared_kelvin(own) - h1.x) / std::max(static_cast<double>(h1.y - h1.x), 1e-6), 0.0, 1.0) * (RELAY_PALETTE - 1);
	const shader::vec4 w = shader::relay_drive(q.relay, t, p);
	const shader::vec3 st = shader::relay_stripes(q.relay, p, 1.0);
	const double drive[3] = { w.x * st.x, w.y * st.y, w.z * st.z };
	for (int c = 0; c < 3; ++c) {
		for (int ch = 0; ch < 3; ++ch) {
			rgb[ch] += a[c][ch] * drive[c];
		}
	}
	return true;
}

std::string check_O25(const OpticsScene &scene, const OpticsFrames &frames, int x0, int y0, int x1, int y1, int step) {
	char text[240];
	int read = 0;
	for (int y = y0; y < y1; y += step) {
		for (int x = x0; x < x1; x += step) {
			double truth[3], rgba[4];
			if (!optics_relay_truth(scene, x, y, truth)) {
				continue;
			}
			frames.shown(scene, x, y, rgba);
			const shader::Use use(scene);
			const auto decode = [](double v) { return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
			const shader::vec3 seen(decode(rgba[0]), decode(rgba[1]), decode(rgba[2]));
			const double off = shader::eye(shader::lab_of(seen), shader::lab_of(shader::gamut(shader::vec3(truth[0], truth[1], truth[2]))));
			++read;
			if (!(off <= 8.0)) {
				std::snprintf(text, sizeof text, "O25: the display's pixel (%d, %d) is %.2f from its truth on the eye metric (shows %.4f %.4f %.4f, truth %.4f %.4f %.4f)", x, y, off, seen.x,
						seen.y, seen.z, truth[0], truth[1], truth[2]);
				return text;
			}
		}
	}
	if (read == 0) {
		return "O25: no pixel of the region is a sensor display's";
	}
	return "";
}

std::string check_O1(const OpticsScene &scene) {
	using namespace optics_layout;
	if (!shader::ready(scene)) {
		return "O1: the scene is not the size the renderer reads";
	}
	const int count = static_cast<int>(scene.table[0]);
	if (count < 0 || count > MAX_BODIES) {
		return "O1: more bodies than the scene holds";
	}
	char text[200];
	const int sets = static_cast<int>(scene.table[3]) / (ROWS_PER_SET * ROW); // (then their long-wave rows: Stage 46)
	for (int i = 0; i < count; ++i) {
		const float set = scene.table[static_cast<size_t>(HEADER_VECS + i * BODY_VECS + SET) * 4];
		if (!(set >= 0.0f) || set >= static_cast<float>(sets) || set != std::floor(set)) {
			std::snprintf(text, sizeof text, "O1: body %d is made of set %g of spectra; there are %d", i, static_cast<double>(set), sets);
			return text;
		}
		for (int k = 0; k < ROW; ++k) {
			const size_t base = static_cast<size_t>(static_cast<int>(scene.table[static_cast<size_t>(HEADER_VECS + i * BODY_VECS + SET) * 4]) * ROWS_PER_SET * ROW + k);
			const double liquid = scene.rows[base + LIQUID_ROW * ROW], solid = scene.rows[base + SOLID_ROW * ROW], wall = scene.rows[base + WALL_ROW * ROW];
			// (a screen's glow is its image's: its row is -1, Stage 42)
			const bool imaged = scene.table[static_cast<size_t>(HEADER_VECS + i * BODY_VECS + MORE) * 4 + 1] > 0.5f && scene.table[static_cast<size_t>(HEADER_VECS + i * BODY_VECS + MORE) * 4 + 1] < 1.5f && scene.table[static_cast<size_t>(HEADER_VECS + i * BODY_VECS + FORM) * 4] == 3.0f;
			const double glow = scene.rows[base + GLOW_ROW * ROW], bubble = scene.rows[base + BUBBLE_ROW * ROW];
			if (!(bubble >= 0.0 && bubble <= 1.0)) {
				std::snprintf(text, sizeof text, "O1: body %d at %d nm: its bubbles' albedo %g outside [0, 1]", i, 380 + k, bubble);
				return text;
			}
			if (!(liquid >= 0.0) || !(wall >= 0.0) || !(solid >= 0.0 && solid <= 1.0) || !(glow >= 0.0 || (imaged && glow == -1.0))) {
				std::snprintf(text, sizeof text, "O1: body %d at %d nm: a transmittance outside [0, 1] (depth %g, wall %g, reflectance %g)", i, 380 + k, liquid, wall, solid);
				return text;
			}
		}
		for (int k = 0; k < LWIR_ROW; ++k) {
			// its long-wave rows (Stage 46): absorptions no less than nothing, a reflectance within [0, 1], indices at
			// least 1, no light of its own
			const size_t base = static_cast<size_t>(scene.table[3]) + static_cast<size_t>(static_cast<int>(set) * ROWS_PER_SET * LWIR_ROW + k);
			const double liquid = scene.rows[base + LIQUID_ROW * LWIR_ROW], solid = scene.rows[base + SOLID_ROW * LWIR_ROW], wall = scene.rows[base + WALL_ROW * LWIR_ROW];
			const double n_liquid = scene.rows[base + LIQUID_INDEX_ROW * LWIR_ROW], n_wall = scene.rows[base + WALL_INDEX_ROW * LWIR_ROW], glow = scene.rows[base + GLOW_ROW * LWIR_ROW];
			if (!(liquid >= 0.0) || !(wall >= 0.0) || !(solid >= 0.0 && solid <= 1.0) || !(n_liquid >= 1.0) || !(n_wall >= 1.0) || glow != 0.0) {
				std::snprintf(text, sizeof text, "O1: body %d at %g nm: a long-wave row out of its range (depth %g, wall %g, reflectance %g, n %g, %g, light %g)", i,
						chem::optics::lwir_nm(k), liquid, wall, solid, n_liquid, n_wall, glow);
				return text;
			}
		}
		{
			// a layered vessel's bands (Stage 47): no more than MAX_BANDS, each a set there is, rising; (Stage 112) a split
			// vessel's right's as well, in a set there is, its partition's offset across within the vessel
			const size_t own = static_cast<size_t>(static_cast<int>(scene.table[static_cast<size_t>(HEADER_VECS + i * BODY_VECS + SET) * 4]) * ROWS_PER_SET + BANDS_ROW) * ROW;
			const double right = scene.rows[own + ROW - 1];
			std::vector<size_t> tables{ own };
			if (right < 0.0) {
				// (Stage 716) its drops' plumes' grid's first set, under nought: a set there is, its grid's size a whole one
				const double grid = -right;
				const size_t head = static_cast<size_t>(static_cast<int>(grid) * ROWS_PER_SET + LIQUID_ROW) * ROW;
				if (grid >= sets || grid != std::floor(grid) || !(scene.rows[head] >= 1.0 && scene.rows[head + 1] >= 1.0)) {
					std::snprintf(text, sizeof text, "O1: body %d: its plumes' grid is in no set there is (%g)", i, right);
					return text;
				}
			} else if (right != 0.0) {
				if (!(right > 0.0) || right >= sets || right != std::floor(right)) {
					std::snprintf(text, sizeof text, "O1: body %d: its right side's bands are in no set there is (%g)", i, right);
					return text;
				}
				tables.push_back(static_cast<size_t>(static_cast<int>(right) * ROWS_PER_SET + BANDS_ROW) * ROW);
				const double offset = scene.rows[tables.back() + ROW - 1];
				if (!(offset > -1.0 && offset < 1.0)) {
					std::snprintf(text, sizeof text, "O1: body %d: its partition is %g of its half-width across", i, offset);
					return text;
				}
				// its gradient across (its set's liquid row): a scale no less than nothing, each side's share of the
				// difference within the whole
				const size_t profile = static_cast<size_t>(static_cast<int>(right) * ROWS_PER_SET + LIQUID_ROW) * ROW;
				const double scale = scene.rows[profile], a = scene.rows[profile + 1], b = scene.rows[profile + 2];
				if (!(scale >= 0.0) || !(a >= 0.0 && b >= 0.0 && a + b <= 1.0 + 1e-6)) {
					std::snprintf(text, sizeof text, "O1: body %d: its gradient across is out of its range (scale %g cm, shares %g and %g)", i, scale, a, b);
					return text;
				}
			}
			const double hottest = scene.rows[own + static_cast<size_t>(TEMPS_ROW - BANDS_ROW) * ROW + TEMPS_HOTTEST];
			for (const size_t table : tables) {
				const int bands = static_cast<int>(scene.rows[table]);
				double lo = -1e30;
				for (int k = 0; k < bands && k <= MAX_BANDS; ++k) {
					const size_t e = table + 1 + BAND_STRIDE * static_cast<size_t>(k);
					const double band_set = scene.rows[e], from = scene.rows[e + 1], to = scene.rows[e + 2], middle = scene.rows[e + 3], down = scene.rows[e + 4],
								 up = scene.rows[e + 5];
					if (!(band_set >= 0.0) || band_set >= sets || !(to >= from) || from < lo) {
						std::snprintf(text, sizeof text, "O1: body %d: its band %d is no set there is, or does not rise (%g, %g to %g)", i, k, band_set, from, to);
						return text;
					}
					// (Stage 455) its middle within it; the shares it runs on into its neighbours by within 0 to 1, none past the
					// column's ends, and only toward a neighbour whose middle lies beyond its own
					const auto beyond = [&](int at, double sign) {
						return at >= 0 && at < bands && sign * (scene.rows[table + 1 + BAND_STRIDE * static_cast<size_t>(at) + 3] - middle) > 0.0;
					};
					const auto runs = [&](double under_it, double over_it) {
						return under_it >= 0.0 && under_it <= 1.0 && over_it >= 0.0 && over_it <= 1.0 && !(under_it > 0.0 && !beyond(k - 1, -1.0)) && !(over_it > 0.0 && !beyond(k + 1, 1.0));
					};
					// (Stage 955) a colour's run below 0 a front's scale (-l, cm) at its boundary: the band's on its other side the same
					// front, finite; read as no run of a share
					const auto front = [&](double run, int at, size_t facing) {
						return run < 0.0 && at >= 0 && at < bands && std::isfinite(run) && scene.rows[table + 1 + BAND_STRIDE * static_cast<size_t>(at) + facing] == run;
					};
					if ((down < 0.0 && !front(down, k - 1, 5)) || (up < 0.0 && !front(up, k + 1, 4))) {
						std::snprintf(text, sizeof text, "O1: body %d: its band %d's front (%g under it, %g over it) is not its neighbour's", i, k, down, up);
						return text;
					}
					if (!(middle >= from && middle <= to) || !runs(std::max(down, 0.0), std::max(up, 0.0)) || !runs(scene.rows[e + BAND_INDEX_RUNS], scene.rows[e + BAND_INDEX_RUNS + 1])) { // (Stage 537: its index's too)
						std::snprintf(text, sizeof text, "O1: body %d: its band %d's middle %g is not within %g to %g, or it runs on by %g and %g", i, k, middle, from, to, down, up);
						return text;
					}
					lo = to;
				}
				if (bands < 0 || bands > MAX_BANDS) {
					std::snprintf(text, sizeof text, "O1: body %d: %d bands", i, bands);
					return text;
				}
				// (Stage 316) its held-up solids by height: each a share of their mean, none below nothing
				if (table == own && scene.table[static_cast<size_t>(HEADER_VECS + i * BODY_VECS + FLOCS_DRAWN) * 4 + 3] > 0.0f) {
					for (int k = 0; k < HELD_SAMPLES; ++k) {
						const double share = scene.rows[table + HELD_AT + static_cast<size_t>(k)];
						if (!(share >= 0.0) || !std::isfinite(share)) {
							std::snprintf(text, sizeof text, "O1: body %d: its held-up solids at sample %d are %g of their mean", i, k, share);
							return text;
						}
					}
				}
				// its parts' temperatures by height (Stage 53): within their counts, rising, each a temperature, none over
				// the hottest (a right side's: its contents' alone)
				const size_t temps = table + static_cast<size_t>(TEMPS_ROW - BANDS_ROW) * ROW;
				for (const auto [from, most] : { std::pair<size_t, int>{ temps, table == own ? MAX_RINGS + 1 : 0 }, std::pair<size_t, int>{ temps + TEMPS_CONTENTS, MAX_BANDS } }) {
					const int n = static_cast<int>(scene.rows[from]);
					if (n < 0 || n > most) {
						std::snprintf(text, sizeof text, "O1: body %d: %d temperatures by height", i, n);
						return text;
					}
					for (int k = 0; k < n; ++k) {
						const double z = scene.rows[from + 1 + 2 * static_cast<size_t>(k)], kelvin = scene.rows[from + 2 + 2 * static_cast<size_t>(k)];
						if (!(kelvin > 0.0) || kelvin > hottest || (k > 0 && !(z >= scene.rows[from - 1 + 2 * static_cast<size_t>(k)]))) {
							std::snprintf(text, sizeof text, "O1: body %d: its temperature %d (%g K at %g cm) is none, over the hottest (%g K), or does not rise", i, k, kelvin, z, hottest);
							return text;
						}
					}
				}
			}
		}
		const size_t body = static_cast<size_t>(HEADER_VECS + i * BODY_VECS) * 4;
		const bool prism = scene.table[body + static_cast<size_t>(FORM) * 4] > 1.5f; // its MORE holds its corners (a thing of the lab's, its ends)
		const double extinction = scene.table[body + static_cast<size_t>(MORE) * 4], thickness = scene.table[body + static_cast<size_t>(MORE) * 4 + 1];
		const float *bubbles = &scene.table[body + 6 * 4]; // a vessel's bubbles (Stage 45): none less than nothing
		if (!prism && (!(bubbles[0] >= 0.0f) || !(bubbles[1] >= 0.0f) || !(bubbles[2] >= 0.0f) || !(bubbles[3] >= 0.0f))) {
			std::snprintf(text, sizeof text, "O1: body %d: bubbles less than nothing (%g, %g, %g, %g)", i, static_cast<double>(bubbles[0]), static_cast<double>(bubbles[1]),
					static_cast<double>(bubbles[2]), static_cast<double>(bubbles[3]));
			return text;
		}
		if (!prism && (!(extinction >= 0.0) || !(thickness >= 0.0))) {
			std::snprintf(text, sizeof text, "O1: body %d: a negative extinction or wall (%g, %g)", i, extinction, thickness);
			return text;
		}
		if (scene.table[body + static_cast<size_t>(MORE) * 4 + 1] > 0.5f && scene.table[body + static_cast<size_t>(MORE) * 4 + 1] < 1.5f && scene.table[body + static_cast<size_t>(FORM) * 4] == 3.0f) {
			// a screen (Stage 42): its image's channels no less than nothing, its weights within [0, 1], its rows'
			// sums its weights'
			const int img = static_cast<int>(scene.table[body + static_cast<size_t>(MORE) * 4]);
			if (img < 0 || static_cast<size_t>(img + IMAGE_HEAD_VECS) * 4 > scene.images.size()) {
				std::snprintf(text, sizeof text, "O1: body %d: its image is not in the scene", i);
				return text;
			}
			const float *head = &scene.images[static_cast<size_t>(img) * 4];
			const int w = static_cast<int>(head[0]), h = static_cast<int>(head[1]), channels = static_cast<int>(head[4]), sums = static_cast<int>(head[5]);
			const size_t weights = static_cast<size_t>(head[6]);
			if (w < 1 || h < 1 || static_cast<size_t>(sums + h * (w + 1)) * 4 > scene.images.size() || weights + static_cast<size_t>(w * h * 3) > scene.image_weights.size()) {
				std::snprintf(text, sizeof text, "O1: body %d: its image's %d by %d pixels are not all in the scene", i, w, h);
				return text;
			}
			for (int k = 0; k < 3 * ROW; ++k) {
				if (!(scene.images[static_cast<size_t>(channels) * 4 + static_cast<size_t>(k)] >= 0.0f)) {
					std::snprintf(text, sizeof text, "O1: body %d: its screen's channel %d is less than nothing at %d nm", i, k / ROW, 380 + k % ROW);
					return text;
				}
			}
			for (int y = 0; y < h; ++y) {
				double run[3] = { 0.0, 0.0, 0.0 };
				for (int x = 0; x < w; ++x) {
					for (int c = 0; c < 3; ++c) {
						const double v = scene.image_weights[weights + (static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)) * 3 + static_cast<size_t>(c)];
						run[c] += v;
						const double held = scene.images[static_cast<size_t>(sums + y * (w + 1) + x + 1) * 4 + static_cast<size_t>(c)];
						if (!(v >= 0.0 && v <= 1.0) || !(std::fabs(held - run[c]) <= 1e-4 * std::max(1.0, run[c]))) {
							std::snprintf(text, sizeof text, "O1: body %d: its image's pixel (%d, %d) has a weight %g outside [0, 1] or its row's sum is not its pixels' (%g, %g)", i, x, y, v, held, run[c]);
							return text;
						}
					}
				}
			}
		}
		const int first = static_cast<int>(scene.table[body + static_cast<size_t>(IDS) * 4 + 2]), lines = static_cast<int>(scene.table[body + static_cast<size_t>(IDS) * 4 + 3]);
		for (int j = first; j < first + lines; ++j) {
			if (j < 0 || j >= MAX_LINES || !(scene.lines[static_cast<size_t>(j) * 4 + 1] > 0.0) || !(scene.lines[static_cast<size_t>(j) * 4 + 2] >= 0.0)) {
				std::snprintf(text, sizeof text, "O1: body %d: line %d has no width or a negative depth", i, j);
				return text;
			}
		}
	}
	return "";
}

std::string check_O2(const OpticsScene &scene, int x, int y) {
	if (!shader::ready(scene)) {
		return "O2: no scene";
	}
	// the brightest of the wall, the room's white, the room in front and what is drawn on the wall
	double most = std::max({ 1.0, static_cast<double>(scene.table[1]), static_cast<double>(scene.table[2]), static_cast<double>(scene.table[2 * 4 + 1]) });
	for (const std::vector<float> *d : { &scene.drawn, &scene.screen_drawn, &scene.drawn_glass, &scene.screen_drawn_glass }) { // (Stage 294: the screen's own wall too)
		for (size_t k = 4; k < d->size(); k += 5) {
			most = std::max(most, static_cast<double>((*d)[k]));
		}
	}
	// and what the bodies emit at that wavelength (Stage 22): a glowing solid or a lamp its light where it is
	// seen, glowing gas its light for each pixel of the longest path through it
	const auto emitted = [&](double nm) {
		const shader::Use use(scene);
		double sum = 0.0;
		for (int b = 0; b < static_cast<int>(scene.table[0]); ++b) {
			const size_t at = static_cast<size_t>(optics_layout::HEADER_VECS + b * optics_layout::BODY_VECS);
			double path = scene.table[(at + optics_layout::FORM) * 4] > 4.5f ? static_cast<double>(scene.table[(at + optics_layout::RECT) * 4 + 2]) : 0.0;
			if (scene.table[(at + optics_layout::MORE) * 4 + 1] > 2.5f && scene.table[(at + optics_layout::FORM) * 4] > 4.5f) {
				// (Stage 313) a flame's field (a cone's: the pass's `field`; Stage 335: another body's MORE is its own, a
				// bar's its ends): its longest path its visible channel's most over its grid times its
				// scale (its columns' 95th percentile is the cone's chord, the most may pass its width)
				const int start = static_cast<int>(scene.table[(at + optics_layout::MORE) * 4] + 0.5f), channel = static_cast<int>(scene.table[(at + optics_layout::MORE) * 4 + 2] + 0.5f) % 4;
				double most_column = 0.0;
				for (int c = 0; c < flame_field::GRID_X * flame_field::GRID_Z; ++c) {
					most_column = std::max(most_column, static_cast<double>(scene.images[static_cast<size_t>(start + c) * 4 + static_cast<size_t>(channel)]));
				}
				path = std::max(path, most_column * static_cast<double>(scene.table[(at + optics_layout::MORE) * 4 + 3]));
			}
			const double glow = shader::row_at(shader::set_of(b) * optics_layout::ROWS_PER_SET * optics_layout::ROW + optics_layout::GLOW_ROW * optics_layout::ROW, nm);
			if (glow < 0.0) {
				// a screen (Stage 42): no more than all three of its channels full
				const int img = static_cast<int>(scene.table[(at + optics_layout::MORE) * 4]);
				for (int c = 0; c < 3; ++c) {
					sum += shader::image_channel(img, c, nm);
				}
				continue;
			}
			sum += glow * (1.0 + path);
			// (Stage 648) a flame's parts: each one's light its own way, its most column times its scale
			for (int k = 0; scene.table[(at + optics_layout::MORE) * 4 + 1] > 2.5f && k < static_cast<int>(scene.table[(at + optics_layout::FLAME_CYCLE) * 4 + 2] + 0.5f) && k < optics_layout::FIELD_PARTS_MOST; ++k) {
				const int code = static_cast<int>(scene.table[(at + optics_layout::FLAME_PARTS) * 4 + static_cast<size_t>(2 * k)] + 0.5f);
				const int start = static_cast<int>(scene.table[(at + optics_layout::MORE) * 4] + 0.5f), channel = code % optics_layout::FIELD_PART_SETS % 4;
				double most_column = 0.0;
				for (int c = 0; c < flame_field::GRID_X * flame_field::GRID_Z; ++c) {
					most_column = std::max(most_column, static_cast<double>(scene.images[static_cast<size_t>(start + c) * 4 + static_cast<size_t>(channel)]));
				}
				const int part = code / optics_layout::FIELD_PART_SETS;
				sum += shader::row_at(part * optics_layout::ROWS_PER_SET * optics_layout::ROW + optics_layout::GLOW_ROW * optics_layout::ROW, nm) * (1.0 + most_column * static_cast<double>(scene.table[(at + optics_layout::FLAME_PARTS) * 4 + static_cast<size_t>(2 * k + 1)]));
			}
			// (Stage 313) and what it gives off by heat (the pass's heat_place, heat_read): no more than Planck's law at
			// its one temperature, or its parts' hottest (1 - e^(-a L) no more than 1); nothing under 500 K
			const int temps = shader::set_of(b) * optics_layout::ROWS_PER_SET * optics_layout::ROW + optics_layout::TEMPS_ROW * optics_layout::ROW;
			double kelvin = shader::body_kelvin(b);
			if (shader::row_value(temps) > 0.5f || shader::row_value(temps + optics_layout::TEMPS_CONTENTS) > 0.5f) {
				kelvin = std::max(kelvin, static_cast<double>(shader::row_value(temps + optics_layout::TEMPS_HOTTEST)));
			}
			sum += shader::theta_of(static_cast<float>(nm), static_cast<float>(kelvin));
		}
		return sum;
	};
	// at each nanometre, the spectra's own points (Stage 40: it was each half, the halves the tables' interpolation)
	for (int k = 0; k <= 400; ++k) {
		const double nm = 380.0 + k, t = optics_through(scene, x, y, nm);
		if (!(t >= 0.0 && t <= (most + emitted(nm)) * (1.0 + 1e-12))) {
			char text[160];
			std::snprintf(text, sizeof text, "O2: at (%d, %d), %g nm carries %g: more than came in or was emitted", x, y, nm, t);
			return text;
		}
	}
	return "";
}

// ---- (Stage 167) the re-colouring study (optics_recolour.inc)

RecolourStudy optics_recolour_study(const OpticsScene &geometry, const std::vector<const OpticsScene *> &colours, int step, int bands, int per_band) {
	RecolourStudy out;
	for (const auto &v : shader::study_variants()) {
		out.names.emplace_back(v.name);
	}
	if (!shader::ready(geometry) || step < 1 || bands < 1 || per_band < 1) {
		return out;
	}
	for (const OpticsScene *c : colours) {
		if (c == nullptr || !shader::ready(*c)) {
			return out;
		}
	}
	// the pixels, every `step`th of the screen
	std::vector<std::pair<int, int>> places;
	for (int y = step / 2; y < 1080; y += step) {
		for (int x = step / 2; x < 1920; x += step) {
			places.emplace_back(x, y);
		}
	}
	const size_t variants = shader::study_variants().size(), n_colours = colours.size();
	struct PixelResult {
		bool studied = false, grating = false;
		int64_t rays = 0, chained = 0;
		int routes = 0;
		double mirror = 0.0, light = 0.0, spread = 0.0;
		int spread_n = 0;
		double leg_light[2][2] = { { 0.0, 0.0 }, { 0.0, 0.0 } }, legs[2][2] = { { 0.0, 0.0 }, { 0.0, 0.0 } };
		std::vector<double> d, floats; // [colour * variants + variant]
	};
	std::vector<PixelResult> results(places.size());
	in_pieces(static_cast<int>(places.size()), [&](int i) {
		PixelResult &r = results[static_cast<size_t>(i)];
		const auto [x, y] = places[static_cast<size_t>(i)];
		std::vector<shader::StudyRay> rays;
		{
			const shader::Use use(geometry);
			const shader::Path q = shader::at(x, y);
			if (q.cover <= 0.0 || !shader::beamed(q)) {
				return;
			}
			if (q.ways) {
				r.grating = true;
				return;
			}
			int chained = 0;
			if (!shader::study_trace(x, y, bands, per_band, rays, chained)) {
				return;
			}
			r.chained = chained;
			r.rays = static_cast<int64_t>(rays.size());
			std::map<uint64_t, std::vector<double>> chords;
			for (const shader::StudyRay &ray : rays) {
				chords[shader::study_route(ray.m)].push_back(shader::study_chord(ray.m));
				const double all = shader::study_light(ray.m, ray.nm, ray.wall);
				shader::RayMet none = ray.m;
				none.mlit = shader::vec4(0.0);
				r.mirror += all - shader::study_light(none, ray.nm, ray.wall);
				r.light += all;
				for (int l = 0; l < 2; ++l) {
					for (int m = 0; m < 2; ++m) {
						r.leg_light[l][m] += ray.brought[l][m];
						r.legs[l][m] += ray.legs[l][m];
					}
				}
			}
			r.routes = static_cast<int>(chords.size());
			for (const auto &[route, list] : chords) {
				double m = 0.0, m2 = 0.0;
				for (const double c : list) {
					m += c;
					m2 += c * c;
				}
				m /= static_cast<double>(list.size());
				const double var = std::max(m2 / static_cast<double>(list.size()) - m * m, 0.0);
				if (m > 1.0e-9) {
					r.spread += std::sqrt(var) / m;
					++r.spread_n;
				}
			}
		}
		r.studied = true;
		{
			const char *dbg = std::getenv("LAB_RECOLOUR_DEBUG");
			int dx = -1, dy = -1;
			shader::study_debug = dbg != nullptr && std::sscanf(dbg, "%d,%d", &dx, &dy) == 2 && dx == x && dy == y;
		}
		CieLab before;
		{
			const shader::Use use(geometry);
			shader::real xyz[3];
			double floats = 0.0;
			shader::study_colour(rays, bands, shader::StudyVariant{ "exact", 0, 0, 0 }, xyz, floats);
			before = shader::study_seen(xyz);
		}
		r.d.assign(n_colours * variants, 0.0);
		r.floats.assign(n_colours * variants, 0.0);
		for (size_t c = 0; c < n_colours; ++c) {
			const shader::Use use(*colours[c]);
			double exact[3];
			{
				shader::real xyz[3];
				double floats = 0.0;
				shader::study_colour(rays, bands, shader::StudyVariant{ "exact", 0, 0, 0 }, xyz, floats);
				for (int k = 0; k < 3; ++k) {
					exact[k] = shader::to_double(xyz[k]);
				}
			}
			const shader::real e[3] = { exact[0], exact[1], exact[2] };
			const CieLab truth = shader::study_seen(e);
			for (size_t v = 0; v < variants; ++v) {
				if (shader::study_variants()[v].kind == 3) {
					r.d[c * variants + v] = eye_difference(truth, before);
					continue;
				}
				shader::real xyz[3];
				double floats = 0.0;
				shader::study_colour(rays, bands, shader::study_variants()[v], xyz, floats);
				r.d[c * variants + v] = eye_difference(truth, shader::study_seen(xyz));
				r.floats[c * variants + v] = floats;
			}
		}
	});
	out.colours.assign(n_colours, std::vector<RecolourVariant>(variants));
	std::vector<std::vector<double>> all(n_colours * variants);
	double mirror = 0.0, light = 0.0, spread = 0.0;
	int spread_n = 0;
	double leg_light[2][2] = { { 0.0, 0.0 }, { 0.0, 0.0 } }, legs[2][2] = { { 0.0, 0.0 }, { 0.0, 0.0 } };
	for (size_t i = 0; i < results.size(); ++i) {
		const PixelResult &r = results[i];
		out.gratings += r.grating ? 1 : 0;
		if (!r.studied) {
			continue;
		}
		++out.pixels;
		out.rays += r.rays;
		out.chained += r.chained;
		out.routes += r.routes;
		++out.routes_of[static_cast<size_t>(std::min(std::max(r.routes, 1), 9) - 1)];
		mirror += r.mirror;
		light += r.light;
		for (int l = 0; l < 2; ++l) {
			for (int m = 0; m < 2; ++m) {
				leg_light[l][m] += r.leg_light[l][m];
				legs[l][m] += r.legs[l][m];
			}
		}
		spread += r.spread;
		spread_n += r.spread_n;
		for (size_t k = 0; k < n_colours * variants; ++k) {
			RecolourVariant &v = out.colours[k / variants][k % variants];
			const double d = r.d[k];
			all[k].push_back(d);
			++v.pixels;
			v.mean += d;
			v.floats += r.floats[k];
			v.over_1 += d > 1.0 ? 1 : 0;
			v.over_2 += d > 2.0 ? 1 : 0;
			v.visible += d > EYE_VISIBLE ? 1 : 0;
			if (d > v.worst) {
				v.worst = d;
				v.worst_x = places[i].first;
				v.worst_y = places[i].second;
			}
		}
	}
	if (out.pixels > 0) {
		out.routes /= out.pixels;
	}
	out.mirror_share = light > 0.0 ? mirror / light : 0.0;
	if (std::getenv("LAB_RECOLOUR_LEGS") != nullptr) {
		std::printf("   a later branch's legs by the bodies they met: 0 %lld, 1 %lld, 2 %lld, 3 %lld, 4 %lld\n", static_cast<long long>(shader::study_leg_counts[0].exchange(0)), static_cast<long long>(shader::study_leg_counts[1].exchange(0)),
				static_cast<long long>(shader::study_leg_counts[2].exchange(0)), static_cast<long long>(shader::study_leg_counts[3].exchange(0)), static_cast<long long>(shader::study_leg_counts[4].exchange(0)));
		std::printf("   of them, first meeting the body whose surface turned them: %lld, another (or none) %lld; meeting their own body again past that %lld\n", static_cast<long long>(shader::study_leg_own[1].exchange(0)), static_cast<long long>(shader::study_leg_own[0].exchange(0)), static_cast<long long>(shader::study_leg_own_later.exchange(0)));
	}
	for (int l = 0; l < 2; ++l) {
		for (int m = 0; m < 2; ++m) {
			out.leg_share[l][m] = light > 0.0 ? leg_light[l][m] / light : 0.0;
			out.legs_a_ray[l][m] = out.rays > 0 ? legs[l][m] / static_cast<double>(out.rays) : 0.0;
		}
	}
	out.chord_spread = spread_n > 0 ? spread / spread_n : 0.0;
	for (size_t k = 0; k < n_colours * variants; ++k) {
		RecolourVariant &v = out.colours[k / variants][k % variants];
		if (v.pixels > 0) {
			v.mean /= v.pixels;
			v.floats /= v.pixels;
			std::sort(all[k].begin(), all[k].end());
			v.p99 = all[k][std::min(all[k].size() - 1, static_cast<size_t>(0.99 * static_cast<double>(all[k].size())))];
		}
	}
	return out;
}

} // namespace lab


namespace lab {

// (Stage 349, GAME_SPEC §18 O38) every body is seen while the pass compiles
std::string check_O38(const OpticsScene &scene, bool rays, bool groups, int32_t rays_flat, const std::vector<int32_t> &painted) {
	bool plain = false;
	for (size_t i = 0; i < scene.rectangle_bodies.size(); ++i) {
		const bool grouped = scene.groups && i < scene.rectangle_groups.size() && scene.rectangle_groups[i] != 0;
		plain = plain || !(grouped ? groups : rays);
	}
	if (!plain) {
		return rays_flat == 0 ? "" : "O38: painted flat over passes that are ready";
	}
	if (rays_flat <= 0) {
		return "O38: the rectangles left to the screen's pass, and nothing painted over them";
	}
	// (a rectangle's body is the table's slot; each body given has its own, body_slot)
	for (const int slot : scene.rectangle_bodies) {
		bool seen = false;
		for (size_t b = 0; b < scene.body_slot.size() && !seen; ++b) {
			seen = scene.body_slot[b] == slot && b < painted.size() && painted[b] > 0;
		}
		if (!seen) {
			return "O38: the body in slot " + std::to_string(slot) + " has a rectangle, its passes not ready, and is not painted";
		}
	}
	return "";
}

} // namespace lab
