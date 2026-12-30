// The per-pixel source (native/game/shader/optics_pixel.glsl) compiled as C++: what the shading language has
// and C++ has not, the scene's buffers, the source itself, and the frames of a sample of pixels (GAME_SPEC
// §12.2, §12.3). Included inside a namespace of its own by each arithmetic it is compiled in: float64, the
// reference (optics_reference.cpp); single precision as the GPU's (optics_single.cpp, Stage 35). Before it the
// includer gives:
//   real                       the arithmetic's number, with min, max, abs, sqrt, exp, log, pow, sin, cos, acos,
//                              asin, atan, floor, fract and clamp on it, and to_double(real)
//   OPTICS_HOST_SHAPES(scene)  the shapes' numbers as that arithmetic reads them
//   OPTICS_HOST_BETWEEN        how far a ray between two nodes may be from their cubic before a stretch is halved
//   OPTICS_HOST_NAMESPACE      the namespace it is included in
//   TRACE_NEAR, TRACE_NUDGE, TRACE_SLACK, TRACE_FINE (and TRACE_ROUGH, if not the source's own)
using uint = std::uint32_t;
struct vec2 {
	real x = 0.0, y = 0.0;
	vec2() = default;
	vec2(real a, real b) :
			x(a), y(b) {}
};
struct vec3 {
	real x = 0.0, y = 0.0, z = 0.0;
	vec3() = default;
	explicit vec3(real a) :
			x(a), y(a), z(a) {}
	vec3(real a, real b, real c) :
			x(a), y(b), z(c) {}
};
struct vec4 {
	real x = 0.0, y = 0.0, z = 0.0, w = 0.0;
	real &operator[](int i) { return i == 0 ? x : i == 1 ? y : i == 2 ? z : w; }
	real operator[](int i) const { return i == 0 ? x : i == 1 ? y : i == 2 ? z : w; }
	vec4() = default;
	explicit vec4(real a) :
			x(a), y(a), z(a), w(a) {}
	vec4(real a, real b, real c, real d) :
			x(a), y(b), z(c), w(d) {}
};
inline vec3 operator+(const vec3 &a, const vec3 &b) {
	return vec3(a.x + b.x, a.y + b.y, a.z + b.z);
}
inline vec3 operator-(const vec3 &a, const vec3 &b) {
	return vec3(a.x - b.x, a.y - b.y, a.z - b.z);
}
inline vec3 operator*(const vec3 &a, real s) {
	return vec3(a.x * s, a.y * s, a.z * s);
}
inline vec3 operator/(const vec3 &a, real s) {
	return vec3(a.x / s, a.y / s, a.z / s);
}
inline bool operator==(const vec4 &a, const vec4 &b) { // (GLSL's: every component equal)
	return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
}
inline vec4 operator+(const vec4 &a, const vec4 &b) {
	return vec4(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
}
inline vec4 operator*(const vec4 &a, real s) {
	return vec4(a.x * s, a.y * s, a.z * s, a.w * s);
}
inline real dot(const vec4 &a, const vec4 &b) {
	return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}
inline real mix(real a, real b, real t) {
	return a * (1.0 - t) + b * t;
}
inline vec3 mix(const vec3 &a, const vec3 &b, real t) {
	return a * (1.0 - t) + b * t;
}
inline vec4 mix(const vec4 &a, const vec4 &b, real t) {
	return a * (1.0 - t) + b * t;
}

// the scene being drawn (one a thread: the comparison below runs on several)
thread_local const OpticsScene *current = nullptr;
inline vec4 scene_vec(int i) {
	const float *v = &current->table[static_cast<size_t>(i) * 4];
	return vec4(v[0], v[1], v[2], v[3]);
}
// (Stage 90) the display's exposure the scene is shown at (the host's: 1 for a scene that sets none)
inline real display_exposure() {
	return static_cast<real>(current->exposure);
}
// (Stage 1275) the room's lights' level the scene is shown at (its white 100 cd/m2 at 1)
inline real display_level() {
	return static_cast<real>(current->lights_level);
}
inline real row_value(int i) {
	return current->rows[static_cast<size_t>(i)];
}
inline vec4 line_vec(int i) {
	const float *v = &current->lines[static_cast<size_t>(i) * 4];
	return vec4(v[0], v[1], v[2], v[3]);
}
inline vec4 light_vec(int i) {
	const float *v = &current->lights[static_cast<size_t>(i) * 4];
	return vec4(v[0], v[1], v[2], v[3]);
}
inline vec4 wall_vec(int i) {
	const float *v = &current->wall[static_cast<size_t>(i) * 4];
	return vec4(v[0], v[1], v[2], v[3]);
}

// the images things emit by (Stage 42): none in a scene with no screen, and none is read there
inline vec4 image_vec(int i) {
	const float *v = &current->images[static_cast<size_t>(i) * 4];
	return vec4(v[0], v[1], v[2], v[3]);
}
inline vec4 shape_vec(int i) {
	const auto *v = &OPTICS_HOST_SHAPES(*current)[static_cast<size_t>(i) * 4];
	return vec4(v[0], v[1], v[2], v[3]);
}
inline vec3 operator*(real s, const vec3 &a) {
	return vec3(a.x * s, a.y * s, a.z * s);
}
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wkeyword-macro"
#endif
// how many rays the pass's tracer followed on this thread (a count for the reference alone)
thread_local int64_t rays_followed = 0;
#define OPTICS_RAY_HOOK() (++rays_followed)
// (Stage 201) and how many walls under a fixed estimate's steps it found, not read from a kept beam
thread_local int64_t walls_found = 0;
#define OPTICS_WALL_HOOK() (++walls_found)
// (Stage 169) a reflection's leg as ray_met colours it, for a study: which leg (1 the first surface's mirror, 2 a later
// branch), how many bodies it met, its light, and what it brought by its share; collected where `branches_seen` is set
struct BranchSeen {
	int leg = 0, count = 0;
	double light = 0.0, brought = 0.0;
	int first = -1, own = -2; // the first body the leg met, and the body whose surface turned it
};
thread_local std::vector<BranchSeen> *branches_seen = nullptr;
#define OPTICS_BRANCH_HOOK(leg, count, light, brought, first, own) \
	(branches_seen != nullptr ? (branches_seen->push_back(BranchSeen{ (leg), (count), to_double(light), to_double(brought), (first), (own) }), 0) : 0)
// what the tracer did on this thread (Stage 33; lab/optics_scene.hpp: optics_work)
thread_local int64_t work_done[8] = {};
#define OPTICS_WORK_HOOK(k) (++work_done[k])
#ifdef OPTICS_LIMITS_HOST
// (Stage 465, docs/TDD_465_ZOOM_MEASURED.md) The limits study's build (the headless host's pass_limits.cpp: the
// single-precision source again, in a namespace of its own): each of the source's study limits is what the environment
// asks, read once as the build begins, by the names the Godot host reads (optics_compute.cpp); one not asked is the
// source's own, and with none asked the build is the single-precision build's, bit for bit.
inline int limit_asked(const char *env, int otherwise, int least, int most) {
	const char *asked = std::getenv(env);
	if (asked == nullptr) {
		return otherwise;
	}
	char *end = nullptr;
	const long n = std::strtol(asked, &end, 10);
	return end == asked || *end != '\0' || n < least || n > most ? otherwise : static_cast<int>(n);
}
static int limit_trace_most = limit_asked("LAB_TRACE_MOST", 16, 1, 64);
static int limit_trace_turns = limit_asked("LAB_TRACE_TURNS", 4, 0, 64);
static const int limit_bent_most = limit_asked("LAB_BENT_MOST", 1 << 20, 1, 64);
static const int limit_members = limit_asked("LAB_MEMBERS_BENT", 4, 0, 4); // (0: what stands in a vessel as it lies; 1: each traced alone; more: the game's)
static int limit_legs = limit_asked("LAB_LEGS", 3, 1, 3);
static int limit_nodes = limit_asked("LAB_NODES", 4, 1, 4);
static int limit_one_way = limit_asked("LAB_ONE_WAY", 1, 0, 8);
#define OPTICS_TRACE_MOST_ASKED limit_trace_most
#define OPTICS_TRACE_TURNS_ASKED limit_trace_turns
#define OPTICS_BENT_MOST_ASKED limit_bent_most
#define OPTICS_MEMBERS_ASKED limit_members
#define OPTICS_LEGS_ASKED limit_legs
#define OPTICS_NODES_ASKED limit_nodes
#define OPTICS_ONE_WAY_ASKED limit_one_way
// (Stage 484) the five the picture's level sets are a frame's values: set between two frames (optics_limits_set), with the
// lifts' tag: what a pixel keeps of its rays is another lift's where the tag moved
static int limit_tag = 0;
#define OPTICS_LIMITS_TAG limit_tag
static real limit_share = 1.0; // (Stage 521) how much of the screen has taken the last lift up
#define OPTICS_LIFT_SHARE limit_share
#define OPTICS_LIMITS_LIVE 1 // (the meetings and the turnings back read where they are used, not once as the build begins)
// (Stage 622, docs/TDD_622_SECOND_COLOUR_BY_RATIO.md) the second colour by its first's change at most N - 1 changes after
// an exact read (LAB_SECOND_RATIO=N, 1 to 32: 1 always read; unasked, the game's 16)
static const int limit_second_ratio = limit_asked("LAB_SECOND_RATIO", 16, 1, 32);
#define OPTICS_SECOND_RATIO_ASKED limit_second_ratio
#endif
#define OPTICS_THREAD thread_local
// (Stage 622, GAME_SPEC §18 O51) the second colour by ratio held to the exact one: with `ratio_mode` 1 (OpticsFrames::ratio)
// the exact colour is read as well where a pixel's takes it by ratio, and each one's distance from it (the eye metric, as
// the pixel shows them with no bubbles in front) counted: a frame's in `ratio_frame` (taken, read, over 1, the worst in
// thousandths, the most changes since an exact read), the study's (`chem_tool study pass --limits`, LAB_RATIO_STUDY) in
// `ratio_bins` by quarters to 16 and by changes since; 2: the same with the ratio a quarter too bright (O51's self-test)
thread_local int ratio_mode = 0;
#define OPTICS_RATIO_STUDY ratio_mode
#define OPTICS_RATIO_SKEW (ratio_mode == 2 ? real(1.25) : real(1.0))
inline std::atomic<int64_t> ratio_frame[5] = {};
inline std::atomic<int64_t> ratio_bins[65] = {};
inline std::atomic<int64_t> ratio_by_since[33] = {};
inline std::atomic<int64_t> ratio_over_by_since[33] = {};
inline void atomic_most(std::atomic<int64_t> &at, int64_t v) {
	int64_t was = at.load(std::memory_order_relaxed);
	while (v > was && !at.compare_exchange_weak(was, v, std::memory_order_relaxed)) {
	}
}
inline void ratio_seen(double apart, int since) {
	if (apart < 0.0) {
		ratio_frame[1].fetch_add(1, std::memory_order_relaxed);
		return;
	}
	ratio_frame[0].fetch_add(1, std::memory_order_relaxed);
	const int k = std::min(std::max(since, 0), 32);
	ratio_bins[std::min(64, static_cast<int>(apart * 4.0))].fetch_add(1, std::memory_order_relaxed);
	ratio_by_since[k].fetch_add(1, std::memory_order_relaxed);
	if (apart > 1.0) {
		ratio_frame[2].fetch_add(1, std::memory_order_relaxed);
		ratio_over_by_since[k].fetch_add(1, std::memory_order_relaxed);
	}
	atomic_most(ratio_frame[3], static_cast<int64_t>(apart * 1000.0));
	atomic_most(ratio_frame[4], k);
}
#define OPTICS_RATIO_HOOK(apart, since) ratio_seen(to_double(apart), static_cast<int>(to_double(since)))
thread_local int lay_mode = 1; // (Stage 553: OpticsFrames::lay)
#define OPTICS_LAY lay_mode
thread_local int64_t lays_stood = 0;
#define OPTICS_LAY_HOOK() (++lays_stood)
// a pixel's kept beams (Stage 33): the record of the pixel being read, for the shared source's kept_vec and kept_put
thread_local real *kept_now = nullptr;
thread_local real *relay_now = nullptr; // a sensor display's pixel's record (Stage 46)
inline vec4 relay_vec(int i) {
	const real *v = &relay_now[static_cast<size_t>(i) * 4];
	return vec4(v[0], v[1], v[2], v[3]);
}
inline void relay_put(int i, const vec4 &v) {
	real *to = &relay_now[static_cast<size_t>(i) * 4];
	to[0] = v.x;
	to[1] = v.y;
	to[2] = v.z;
	to[3] = v.w;
}
inline vec4 kept_vec(int i) {
	const real *v = &kept_now[static_cast<size_t>(i) * 4];
	return vec4(v[0], v[1], v[2], v[3]);
}
// (Stage 201) a lean step met what only the full pass does: from then on its record's writes are held back, as the GPU's
thread_local bool lean_missed = false;
#define OPTICS_LEAN_ASKED 1
inline void kept_put(int i, const vec4 &v) {
	if (lean_missed) {
		return;
	}
	real *to = &kept_now[static_cast<size_t>(i) * 4];
	to[0] = v.x;
	to[1] = v.y;
	to[2] = v.z;
	to[3] = v.w;
}
// the lattice of pixel corners (Stage 33): each corner's record, by its row and its place across; a corner
// never traced reads as nothing, as the GPU's cleared buffer does
using Lattice = std::vector<std::unordered_map<int, std::array<real, 16>>>;
thread_local Lattice *lattice_now = nullptr;
inline vec4 corner_vec(int i) {
	const int corner = i / 4, k = i % 4;
	const auto &row = (*lattice_now)[static_cast<size_t>(corner / 1921)];
	const auto found = row.find(corner % 1921);
	if (found == row.end()) {
		return vec4(0.0);
	}
	const real *v = &found->second[static_cast<size_t>(k) * 4];
	return vec4(v[0], v[1], v[2], v[3]);
}
inline void corner_put(int i, const vec4 &v) {
	const int corner = i / 4, k = i % 4;
	real *to = &(*lattice_now)[static_cast<size_t>(corner / 1921)][corner % 1921][static_cast<size_t>(k) * 4];
	to[0] = v.x;
	to[1] = v.y;
	to[2] = v.z;
	to[3] = v.w;
}
#define float real
// (whether a stretch of the spectrum is halved where its nodes miss the ray between them: off for O10's own test)
thread_local real beam_between = OPTICS_HOST_BETWEEN;
#define BEAM_BETWEEN beam_between
// the stretches of the spectrum the last pixel read was read in (for O10)
thread_local std::vector<real> beam_stretches;
#define OPTICS_STRETCH_HOOK(lo, hi) (beam_stretches.push_back(lo), beam_stretches.push_back(hi))
// (Stage 248) a study's: why a pixel's kept record was not held (0 held, 1 its shape key, 2 what lies there not as it
// was, 3 changed on rows its rays pass, 4 a branch's body's colour, 5 none for the pixel, 6 none fit; 7 held at a
// change of what lies there), its rays' rows and the rows changed
thread_local int keep_why = -1;
thread_local double keep_span[4] = { 0.0, 0.0, 0.0, 0.0 };
// (Stage 431) a record found held by a step's later read (its second colour's, its batch's) leaves the reason the step's
// first read traced it for: fizz's beams traced for rows were told as held
#define OPTICS_KEEP_HOOK(why, lo, hi, zlo, zhi) (keep_why = (why) == 0 && keep_why > 0 ? keep_why : (why), keep_span[0] = to_double(lo), keep_span[1] = to_double(hi), keep_span[2] = to_double(zlo), keep_span[3] = to_double(zhi))
// the anchor a sample is carried from (Stage 42: a view's change; Frames::resample), its states read through it
thread_local const OpticsFramesCore *anchor_core = nullptr;
inline vec4 anchor_vec(int which, int x, int y) {
	if (anchor_core == nullptr) {
		return vec4(0.0);
	}
	double hist[4], prox[4], aux[4];
	anchor_core->state(x, y, hist, prox, aux);
	const double *v = which == 0 ? hist : which == 1 ? prox : aux;
	if (which == 3) {
		return vec4(real(prox[0] + hist[0]), real(prox[1] + hist[1]), real(prox[2] + hist[2]), real(1.0));
	}
	return vec4(real(v[0]), real(v[1]), real(v[2]), real(v[3]));
}
// (Stage 221) a kept beam's band parts read apart, as the GPU's parts pass reads them (OpticsFrames::apart, O37);
// (Stage 352) where they are, a part that cannot be put apart has no correction, as on the GPU's full pass
// (parts_frames: the pixel's step is the full pass's of frames that read parts apart, a sensor's display's too)
thread_local bool parts_apart = false, parts_blind = false, parts_frames = false;
// (Stage 1332) the glare's store and head (lab::optics_glare_drawn's: the GPU's are its buffer's)
thread_local std::vector<vec3> *glare_store = nullptr;
thread_local const real *glare_heads = nullptr;
inline vec3 glare_get(int i) {
	return (*glare_store)[static_cast<size_t>(i)];
}
inline void glare_set(int i, const vec3 &c) {
	(*glare_store)[static_cast<size_t>(i)] = c;
}
inline real glare_head(int i) {
	return glare_heads[i];
}
#define OPTICS_CORRECTIONS_APART 1
#define CORRECTIONS_IN_PLACE (!parts_frames)
#include "../shader/optics_pixel.glsl"
// (Stage 242) Every per-thread global of the source as it is declared: what a GPU's invocation begins with, where
// these builds keep what the last pixel left (the statements are written from the source's own declarations:
// native/cmake/optics_globals.cmake)
inline void globals_fresh() {
#include "lab/optics_globals_fresh.inc"
}
#undef float

// (Stage 221) Whether this pixel's step puts its parts apart (the full step of a pixel read by its own rays, not a
// sensor's display, as the GPU's); the parts it put, in order; whether its history waits for them, with the estimate
// without them and its points. O37's self-test (`parts_blind`): parts read without their corrections' rays.
struct PartApart {
	int beam;
	Path q;
	vec2 place;
	real nm0, nm1, nm, g_lo, g_hi, t, nm_share, stride;
	vec3 weight;
	int way;
};
thread_local std::vector<PartApart> parts_now;
thread_local bool parts_pending = false;
thread_local vec3 pending_est = vec3(0.0);
thread_local real pending_took = 0.0;
bool part_put(int beam, Path q, vec2 place, real nm0, real nm1, real nm, real g_lo, real g_hi, real t, real nm_share, real stride, vec3 weight) {
	if (!parts_apart || q.relay >= 0) {
		return false;
	}
	parts_now.push_back(PartApart{ beam, q, place, nm0, nm1, nm, g_lo, g_hi, t, nm_share, stride, weight, ray_way });
	return true;
}
bool corrections_pending(vec3 est, real took) {
	if (!parts_apart || parts_now.empty()) {
		return false;
	}
	parts_pending = true;
	pending_est = est;
	pending_took = took;
	return true;
}
// The parts the step put apart read, as the GPU's parts pass reads them (its pixel's record and lattice where they
// were), and its history taking them, as its finishing pass does (the GPU's chain: the last put first)
// (`begin`: what each part's invocation begins with, where the frames keep the GPU's fresh globals)
template <typename Begin> PixelState parts_finished(PixelState s, Begin begin) {
	vec3 brought = vec3(0.0);
	for (size_t k = parts_now.size(); k-- > 0;) {
		const PartApart &p = parts_now[k];
		begin();
		bubbles_for(p.q); // (Stage 1681: where its pixel reads its bubbles, as its step did and a part's fresh globals had lost)
		ray_way = p.way;
		const Beam b = kept_beam(p.beam);
		real light = beam_band(b, beam_flat(b), p.g_lo, p.g_hi, p.nm0, p.nm1, p.t, p.nm, p.nm_share);
		if (p.stride > 0.0 && !parts_blind) {
			correction_span = vec2(1.0e30, -1.0e30);
			flew_none();
			light = light + p.stride * beam_correction(b, p.q, p.place, p.nm0, p.nm1, p.nm, p.g_lo, p.g_hi);
			// (Stage 248) its ray's rows taken into its beam's record, as the GPU's finishing pass takes them
			if (correction_span.y >= correction_span.x) {
				const vec4 passed = kept_vec(p.beam + 22);
				kept_put(p.beam + 22, vec4(min(passed.x, correction_span.x), max(passed.y, correction_span.y), passed.z, passed.w));
			}
			flew_kept(p.beam, vec2(p.q.x, p.q.y)); // (Stage 518: and where it flew)
		}
		brought = brought + p.weight * light;
	}
	ray_way = 0;
	History h;
	h.d = vec3(s.hist.x, s.hist.y, s.hist.z);
	h.points = s.hist.w;
	h.noise = s.aux.x;
	h.frames = s.aux.y;
	h = history_take(h, vec3(s.prox.x, s.prox.y, s.prox.z), pending_est + to_linear_srgb(brought), pending_took);
	s.hist = vec4(h.d.x, h.d.y, h.d.z, h.points);
	s.aux = vec4(h.noise, h.frames, s.aux.z, s.aux.w);
	parts_now.clear();
	parts_pending = false;
	return s;
}
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static_assert(HEADER_VECS == optics_layout::HEADER_VECS && BODY_VECS == optics_layout::BODY_VECS && ROW == optics_layout::ROW && ROWS_PER_SET == optics_layout::ROWS_PER_SET &&
				LIGHT_ENTRIES == optics_layout::LIGHT_ENTRIES && TEMPS_ROW == optics_layout::TEMPS_ROW && TEMPS_CONTENTS == optics_layout::TEMPS_CONTENTS &&
				TEMPS_HOTTEST == optics_layout::TEMPS_HOTTEST && BANDS_ROW == optics_layout::BANDS_ROW && BAND_STRIDE == optics_layout::BAND_STRIDE && MAX_BANDS == optics_layout::MAX_BANDS,
		"the per-pixel source and lab/optics_scene.hpp lay the scene out alike");
static_assert(CARRY_BASE == optics_layout::CARRY_BASE && CARRY_MOST == optics_layout::CARRY_MOST, "the scene's carries (Stage 578)");
static_assert(1 + KEPT_MOST * KEPT_BEAM == optics_layout::KEPT_VECS, "a pixel's kept beams are a record of KEPT_VECS");
static_assert(RELAY_HEAD_VECS == optics_layout::RELAY_HEAD_VECS && RELAY_PALETTE == optics_layout::RELAY_PALETTE && RELAY_RECORD == optics_layout::RELAY_RECORD, "a sensor display's block and record");
#ifndef OPTICS_LIMITS_HOST // (Stage 465: the limits study's build asks its own)
static_assert(TRACE_MOST == trace::MEETINGS_MOST && TRACE_TURNS == trace::TURNS_MOST, "the pass's tracer and the truth's allow a ray the same meetings and turns");
#endif
static_assert(TRACE_BENDS == trace::BENDS_MOST && MAX_BANDS == trace::BANDS_MOST, "the pass's tracer and the truth's bend a ray alike (Stage 460; BEND_SAG too, by the test of the pass against the truth)");

struct Use {
	// (Stage 233) the bubbles drawn at the scene's phase (a frame's step, a truth it is held to); `mean`: an instrument's
	// probe, which reads the mean scene (R-SEED-1)
	explicit Use(const OpticsScene &s, bool mean = false) {
		current = &s;
		image_sampled = vec4(-1.0); // (what a sample of a screen took is the scene's: read anew in another)
		wall_base = 0; // (Stage 518: the scene's own wall until a pixel chooses: a ray asked alone read the last pixel's, another scene's)
		bubble_phase = mean ? -1.0 : s.phase;
		display_phase = mean ? -1.0 : s.phase;
		bubble_moved = !mean && s.phase >= 0.0f && s.phase_moved;
#ifdef OPTICS_SPAN
		bubble_span = mean ? 0.0 : s.phase_span; // (Stage 314)
#endif
		bubbles_forget();
		tap_on = false;
		force_body = -1;
		force_w = 1.0;
		bubble_sigma = -1.0;
		bubble_pixel = vec3(-1.0, -1.0, -1.0);
	}
	~Use() {
		current = nullptr;
		bubble_phase = -1.0;
#ifdef OPTICS_SPAN
		bubble_span = 0.0;
#endif
		display_phase = -1.0;
		bubble_moved = false;
	}
	Use(const Use &) = delete;
	Use &operator=(const Use &) = delete;
};

bool ready(const OpticsScene &s) {
	// (the visible rows, set after set, then their long-wave rows: Stage 46)
	const size_t base = s.table.size() > 3 ? static_cast<size_t>(s.table[3]) : 0, set_rows = static_cast<size_t>(optics_layout::ROWS_PER_SET * optics_layout::ROW);
	return s.table.size() == static_cast<size_t>(optics_layout::SIZE_VECS) * 4 && base % set_rows == 0 && s.rows.size() == base + base / set_rows * optics_layout::ROWS_PER_SET * optics_layout::LWIR_ROW && !s.wall.empty() &&
		   s.lines.size() == static_cast<size_t>(optics_layout::MAX_LINES) * 4 && s.lights.size() == static_cast<size_t>(optics_layout::LIGHTS * optics_layout::LIGHT_SIZE) * 4;
}

Path at(int x, int y) {
	return path_of(vec2(x + 0.5, y + 0.5), 1.0);
}

// How wide a point is, in pixels, as the pass's rays read the bodies they meet (ray_shade's layer_at).
constexpr double POINT_SIZE = 1.0e-3;

// One ray's light at one wavelength through the point p of the screen (Stage 42: the spectrum probe's sample;
// GAME_SPEC §12), by the pass's own source: where nothing bends it, the bodies as they lie at the point and the
// wall there; else the ray traced through every body to where it lands, through a grating each of its ways by
// its share. A factor of the room's light, as optics_through.
// (Stage 133: `draw`, a correction's number for its later branch, 0 to 1; -1: the beam's own ray, the strongest walked;
// below -1: one drawn from its place and wavelength, as a probe's sample is, whose mean over samples is the truth's)
real point_light(vec2 p, real nm, real draw) {
	const Path q = path_of(p, POINT_SIZE);
	if (!beamed(q)) {
		return flat_band(q, 0.0, 0.0, 0.0, nm);
	}
	real light = 0.0;
	int ways = 1;
	for (int way = 0; way < ways; ++way) {
		ray_way = way;
		ray_draw = draw < -1.5 ? hash01(static_cast<int>(p.x * 4096.0), static_cast<int>(p.y * 4096.0), static_cast<int>(nm * 64.0) + way) : draw;
		const RayMet m = ray_met(p, nm, true);
		ray_draw = -1.0;
		ways = way == 0 ? m.ways : ways;
		const vec2 t = ray_shade(m, nm);
		light = light + (ways > 1 ? way_share(way) : 1.0) * (t.x * wall_point(vec2(m.x, m.y)) + t.y);
	}
	ray_way = 0;
	return light;
}

// ---- the frames of a sample of pixels (optics_frames.hpp; lab/optics_scene.hpp: OpticsFrames)

struct Frames final : OpticsFramesCore {
	struct State {
		PixelState s;
		// its beams as they are kept (the shared source's record: Stage 33); nothing kept at first
		std::array<real, static_cast<size_t>(1 + KEPT_MOST * KEPT_BEAM) * 4> kept{};
		// and its record as a sensor display's pixel (Stage 46)
		std::array<real, static_cast<size_t>(optics_layout::RELAY_RECORD) * 4> relay{};
	};
	int x_, y_, w_, h_, step_;
	Lattice corners_ = Lattice(1082);
	std::vector<State> states_;
	std::vector<uint32_t> told_; // (Stage 550) what each pixel's tile's squares said where it was found with nothing to do (0: it was not)
	std::vector<uint8_t> went_on_; // (Stage 553) whether each pixel went on in the last frame where only what lies in its vessels moved
	std::vector<int> waited_; // (Stage 495) the frames on end each pixel has waited its turn to be coloured again

	Frames(int x, int y, int w, int h, int step) :
			x_(x), y_(y), w_(w), h_(h), step_(step), states_(static_cast<size_t>(w) * static_cast<size_t>(h)) {
		begin();
	}
	void begin() {
		for (State &st : states_) {
			st.s.hist = st.s.prox = st.s.aux = vec4(0.0);
			st.s.key = vec4(-1.0); // matches no content: the first frame starts every history
		}
	}
	void move(int x, int y) override {
		x_ = x;
		y_ = y;
		std::fill(states_.begin(), states_.end(), State{});
		begin();
		waited_.clear();
		told_.clear();
	}
	// the state of pixel (x, y) of the screen, if it is of the sample's rectangle
	const State *state_at(int x, int y) const {
		const int col = (x - x_) / step_, row = (y - y_) / step_;
		if (x < x_ || y < y_ || col >= w_ || row >= h_) {
			return nullptr;
		}
		return &states_[static_cast<size_t>(row) * static_cast<size_t>(w_) + static_cast<size_t>(col)];
	}

	// (Stage 578, GAME_SPEC §12.3 "What moves is shown where it is") Before a frame's steps, the scene's carries, where they
	// are from the scene these frames stepped last: over the part of the sample the carried bodies cover, as they are and as
	// they were, each pixel a carried body bends now takes the state of the pixel it came from (carried_state: none where
	// that was the wall's, or is not of the sample: it goes on as it would have), and each one such a body bent before, which
	// another bends now, starts again (its key no content's: stepped at once). As the GPU's carry pass.
	void carry(const OpticsScene &scene, Frame &f) {
		if (scene.carry_count <= 0 || scene.carry_from != f.carry_from) {
			return;
		}
		const double lo_x = scene.carry_box[0], lo_y = scene.carry_box[1], hi_x = scene.carry_box[2], hi_y = scene.carry_box[3];
		const auto cell = [](double v, int origin, int step, int most) { return std::clamp(static_cast<int>(std::floor((v - origin) / step)), 0, most); };
		const int c0 = cell(lo_x, x_, step_, w_), c1 = cell(hi_x + step_, x_, step_, w_), r0 = cell(lo_y, y_, step_, h_), r1 = cell(hi_y + step_, y_, step_, h_);
		if (c1 <= c0 || r1 <= r0) {
			return;
		}
		const int across = c1 - c0, down = r1 - r0;
		std::vector<PixelState> was(static_cast<size_t>(across) * static_cast<size_t>(down)); // as they were: what a carried pixel starts from
		for (int row = r0; row < r1; ++row) {
			for (int col = c0; col < c1; ++col) {
				was[static_cast<size_t>(row - r0) * static_cast<size_t>(across) + static_cast<size_t>(col - c0)] = states_[static_cast<size_t>(row) * static_cast<size_t>(w_) + static_cast<size_t>(col)].s;
			}
		}
		std::vector<int64_t> carried_of(static_cast<size_t>(down), 0), left_of(static_cast<size_t>(down), 0);
		in_pieces(down, [&](int piece) {
			const Use use(scene);
			const int row = r0 + piece;
			for (int col = c0; col < c1; ++col) {
				const int x = x_ + col * step_, y = y_ + row * step_;
				const vec3 takes = carry_at(vec2(x + 0.5, y + 0.5), 1.0, true);
				const size_t i = static_cast<size_t>(row) * static_cast<size_t>(w_) + static_cast<size_t>(col);
				if (to_double(takes.z) == 2.0) {
					states_[i].s.key = vec4(-1.0);
					if (i < told_.size()) {
						told_[i] = 0; // (its tile is not at rest)
					}
					++left_of[static_cast<size_t>(piece)];
				}
				if (to_double(takes.z) != 1.0) {
					continue;
				}
				// (a sample of every step-th pixel carries where the pixel it came from is one of its own)
				const int fx = static_cast<int>(std::floor(to_double(takes.x))) - x_, fy = static_cast<int>(std::floor(to_double(takes.y))) - y_;
				if (fx < c0 * step_ || fy < r0 * step_ || fx % step_ != 0 || fy % step_ != 0 || fx / step_ >= c1 || fy / step_ >= r1) {
					continue;
				}
				const PixelState &from = was[static_cast<size_t>(fy / step_ - r0) * static_cast<size_t>(across) + static_cast<size_t>(fx / step_ - c0)];
				if (!carried_from(from.key)) {
					continue; // (the wall's: nothing of the body's to carry)
				}
				if (to_double(carry_reshaped) > 0.0 && !carry_behind(real(i < waited_.size() ? static_cast<double>(waited_[i]) : 0.0))) {
					continue; // (Stage 1429: reshaped, and stepped since its outline stood a pixel away: it goes on as it is)
				}
				// (Stage 583) one over another body whose carried picture is not the one that stood here: marked (the wall's
				// stood here: so too); a free move's pixels are not (carry_over: carry_at's, this pixel's)
				const PixelState &here = was[static_cast<size_t>(row - r0) * static_cast<size_t>(across) + static_cast<size_t>(col - c0)];
				const bool apart = to_double(carry_reshaped) > 0.0 || (carry_over && (!carried_from(here.key) || seen_apart(seen_plain(from), seen_plain(here)))); // (Stage 1429: or reshaped)
				// (Stage 1759) one slipped from its turned body: by the runs the state it takes has waited (the GPU's stamp, which goes
				// with the state: here the pixel's it came from)
				const size_t came = static_cast<size_t>(fy / step_) * static_cast<size_t>(w_) + static_cast<size_t>(fx / step_);
				// (and only one whose picture differs from a neighbour's the way its part lies: an edge's, slip_edge; here the
				// neighbour is the next of the samples, and one outside the carries' reach counts as differing)
				const auto way = [](real v) { return to_double(v) > 0.0 ? 1 : to_double(v) < 0.0 ? -1 : 0; };
				const auto edge = [&](int bx, int by) {
					const int nr = fy / step_ - r0 + by, nc = fx / step_ - c0 + bx;
					if (nr < 0 || nc < 0 || nr >= down || nc >= across) {
						return true;
					}
					return seen_apart(seen_plain(from), seen_plain(was[static_cast<size_t>(nr) * static_cast<size_t>(across) + static_cast<size_t>(nc)]));
				};
				const bool slipped = f.slip && carry_slipped(real(came < waited_.size() ? static_cast<double>(waited_[came]) : 0.0)) && (edge(way(carry_slip_to.x), 0) || edge(0, way(carry_slip_to.y)));
				states_[i].s = carried_state(from, carry_key);
				if (x == 1443 && y == 927 && std::getenv("PROBE_PIXEL") != nullptr) { std::fprintf(stderr, "pixel frame %d: carried from (%d,%d), apart %d, slipped %d, waited here %d, came waited %d\n", f.number, fx + x_, fy + y_, apart ? 1 : 0, slipped ? 1 : 0, i < waited_.size() ? waited_[i] : -1, came < waited_.size() ? waited_[came] : -1); }
				if (apart) {
					states_[i].s.key.w = CARRIED_APART;
				}
				if (slipped) {
					states_[i].s.key.w = CARRIED_BEHIND;
				}
				if (i < told_.size()) {
					told_[i] = 0;
				}
				++carried_of[static_cast<size_t>(piece)];
			}
		});
		carried_box_ = { c0, r0, c1, r1 }; // (Stage 583: the fill's, after this frame's steps)
		carried_now_ = true;
		for (int piece = 0; piece < down; ++piece) {
			f.carried += carried_of[static_cast<size_t>(piece)];
			f.left += left_of[static_cast<size_t>(piece)];
		}
	}

	// (Stage 583, GAME_SPEC §12.3 "What moves is shown where it is": over another) After a frame's steps, over what its
	// carries reached: a carried pixel over another whose picture changed (CARRIED_APART) and whose turn it was not takes the
	// estimate and history of the nearest pixel of the sample stepped this frame that looks through what it does (its key's
	// content part the same), as the GPU's resample pass's mode 4: its picture until its turn
	std::array<int, 4> carried_box_{};
	bool carried_now_ = false;
	void fill() {
		const int c0 = carried_box_[0], r0 = carried_box_[1], c1 = carried_box_[2], r1 = carried_box_[3];
		const double carried = to_double(CARRIED), apart = to_double(CARRIED_APART);
		std::vector<std::pair<size_t, size_t>> takes;
		for (int row = r0; row < r1; ++row) {
			for (int col = c0; col < c1; ++col) {
				const size_t i = static_cast<size_t>(row) * static_cast<size_t>(w_) + static_cast<size_t>(col);
				const vec4 &k = states_[i].s.key;
				if (to_double(k.x) != carried || to_double(k.w) != apart) {
					continue;
				}
				for (int r = 1; r <= 2; ++r) {
					int best = -1;
					int near = 1 << 30;
					for (int dy = -r; dy <= r; ++dy) {
						for (int dx = -r; dx <= r; ++dx) {
							if (std::max(std::abs(dx), std::abs(dy)) != r) {
								continue;
							}
							const int mc = col + dx, mr = row + dy;
							if (mc < c0 || mr < r0 || mc >= c1 || mr >= r1) {
								continue;
							}
							const size_t m = static_cast<size_t>(mr) * static_cast<size_t>(w_) + static_cast<size_t>(mc);
							const vec4 &km = states_[m].s.key;
							const int d = dx * dx + dy * dy;
							if (to_double(km.x) >= 0.0 && to_double(km.z) == to_double(k.z) && d < near) {
								near = d;
								best = static_cast<int>(m);
							}
						}
					}
					if (best >= 0) {
						takes.emplace_back(i, static_cast<size_t>(best));
						break;
					}
				}
			}
		}
		for (const auto &[i, m] : takes) {
			states_[i].s.hist = states_[m].s.hist;
			states_[i].s.prox = states_[m].s.prox;
		}
	}

	bool frame(const OpticsScene &scene, Frame &f, std::vector<uint8_t> &restarted) override {
		if (!ready(scene)) {
			return false;
		}
		if (f.carry) {
			carry(scene, f);
		}
		// the screen's budget for the pixels no body bends, the rays' for those read by their own rays (of the
		// whole screen's, the sample's share)
		const real scale = budget_scale(real(f.asked - f.ray_asked), real(f.budget), real(static_cast<double>(w_) * h_));
		// (Stage 495) the colouring's part of the rays' budget, where changed pixels take turns: by the stride of the
		// count kept of them (the sample's, of the sample's share of the budget)
		const double ray_room = f.ray_points / (static_cast<double>(step_) * step_);
		const real colour_every = f.turns ? colour_stride(real(f.kept), real(ray_room)) : real(1.0);
		const double colouring = f.turns ? to_double(colour_points(real(f.kept), real(ray_room))) : 0.0;
		const real ray_scale = budget_scale(real(f.ray_asked), real(std::max(ray_room - to_double(RAY_POINTS_A_BEAM) * f.beams_traced - colouring, 0.0)), real(1.0));
		if (waited_.size() != states_.size()) {
			waited_.assign(states_.size(), 0);
		}
		if (told_.size() != states_.size()) {
			told_.assign(states_.size(), 0);
		}
		std::vector<int64_t> rested_of(static_cast<size_t>(h_), 0), laid_of(static_cast<size_t>(h_), 0);
		went_on_.assign(states_.size(), 0);
		std::vector<int64_t> idled_of(static_cast<size_t>(h_), 0), waiting_of(static_cast<size_t>(h_), 0), changed_of(static_cast<size_t>(h_), 0), moved_of(static_cast<size_t>(h_), 0), urgent_of(static_cast<size_t>(h_), 0), slipped_of(static_cast<size_t>(h_), 0), slipped_waiting_of(static_cast<size_t>(h_), 0), urgent_waiting_of(static_cast<size_t>(h_), 0), moved_waiting_of(static_cast<size_t>(h_), 0);
		// a row a piece: a pixel's step touches its own state alone
		std::vector<double> asked_of(static_cast<size_t>(h_), 0.0), points_of(static_cast<size_t>(h_), 0.0), ray_asked_of(static_cast<size_t>(h_), 0.0), traced_of(static_cast<size_t>(h_), 0.0);
		std::vector<int64_t> read_of(static_cast<size_t>(h_), 0), rays_of(static_cast<size_t>(h_), 0), most_of(static_cast<size_t>(h_), 0), corrections_of(static_cast<size_t>(h_), 0), walls_of(static_cast<size_t>(h_), 0), lean_of(static_cast<size_t>(h_), 0);
		// The corners first (Stage 33; as the GPU's pass over the lattice before the pixels'): those of every pixel
		// of the sample, a row of corners a piece (a corner's record is its row's)
		std::vector<int> corner_rows;
		if (f.sharing) {
			for (int row = 0; row < h_; ++row) {
				for (int below = 0; below < 2; ++below) {
					const int y = y_ + row * step_ + below;
					if (corner_rows.empty() || corner_rows.back() < y) {
						corner_rows.push_back(y);
					}
				}
			}
		}
		std::vector<int64_t> corner_rays(corner_rows.size(), 0);
		in_pieces(static_cast<int>(corner_rows.size()), [&](int piece) {
			const Use use(scene);
			bubble_phase = -1.0; // (Stage 233: a pixel is stepped in the mean scene; its bubbles are drawn when shown)
			lattice_now = &corners_;
			const int64_t before = rays_followed;
			const int y = corner_rows[static_cast<size_t>(piece)];
			int last = -1;
			for (int col = 0; col < w_; ++col) {
				for (int right = 0; right < 2; ++right) {
					const int x = x_ + col * step_ + right;
					if (x > last) {
						if (f.fresh) {
							globals_fresh(); // (a corner is an invocation of the corners' pass)
						}
						corner_step(vec2(x, y));
						last = x;
					}
				}
			}
			corner_rays[static_cast<size_t>(piece)] = rays_followed - before;
			lattice_now = nullptr;
		});
		std::vector<std::vector<OpticsPixelWork>> studied(f.study != nullptr ? static_cast<size_t>(h_) : 0);
		// (Stage 1759) the slipped ones in the rows above each row, so a slipped pixel's count is its place among the frame's in
		// order (the GPU's is the order its invocations come in: as exact, the bound the same)
		std::vector<int64_t> slipped_above(static_cast<size_t>(h_), 0);
		for (int row = 0, above = 0; row < h_ && f.carry; ++row) {
			slipped_above[static_cast<size_t>(row)] = above;
			for (int col = 0; col < w_; ++col) {
				above += to_double(states_[static_cast<size_t>(row) * static_cast<size_t>(w_) + static_cast<size_t>(col)].s.key.w) == to_double(CARRIED_BEHIND) ? 1 : 0;
			}
		}
		in_pieces(h_, [&](int row) {
			const Use use(scene);
			bubble_phase = -1.0; // (Stage 233: as the corners')
			double &asked = asked_of[static_cast<size_t>(row)], &points = points_of[static_cast<size_t>(row)];
			for (int col = 0; col < w_; ++col) {
				const size_t i = static_cast<size_t>(row) * static_cast<size_t>(w_) + static_cast<size_t>(col);
				const int x = x_ + col * step_, y = y_ + row * step_;
				if (f.stale) {
					// (the self-test of `fresh`) what a pixel before might have left: the range fixed on the long waves
					range_fixed = true;
					band_range = 1;
				}
				// (and put back as the pixel ends: this thread reads other pixels after the frame)
				struct Unstale {
					bool on;
					~Unstale() {
						if (on) {
							range_fixed = false;
							band_range = 0;
						}
					}
				} unstale{ f.stale };
				if (f.fresh) {
					globals_fresh(); // (Stage 242) a pixel is an invocation: its globals as declared, not as the last pixel left them
				}
				// (Stage 550) as the GPU's passes: a pixel found with nothing to do while its tile's squares said what they say
				// now is not looked at, but for what it asks and its turn
				uint32_t told = 0;
				if (f.rest) {
					const vec2 centre = vec2(x + 0.5, y + 0.5);
					told = static_cast<uint32_t>(tile_told(centre));
					PixelState &rests = states_[i].s;
					if (told != 0 && (f.rest_blind ? told_[i] != 0 : told_[i] == told) && (!(rests.aux.z > 0.0) || asks_wait(rests.aux.z, centre, f.number, ray_scale))) {
						if (x == 1443 && y == 927 && std::getenv("PROBE_PIXEL") != nullptr) { std::fprintf(stderr, "pixel frame %d: at rest (told), waited %d\n", f.number, waited_[i]); }
						restarted[i] = 0;
						waited_[i] = 0;
						rests.aux.w = 0.0;
						asked_of[static_cast<size_t>(row)] += to_double(rests.aux.z);
						ray_asked_of[static_cast<size_t>(row)] += to_double(rests.aux.z);
						idled_of[static_cast<size_t>(row)] += rests.aux.z > 0.0 ? 1 : 0;
						++rested_of[static_cast<size_t>(row)];
						continue;
					}
					told_[i] = 0;
				}
				const Path q = at(x, y);
				restarted[i] = 0;
				const int waited_was = waited_[i];
				waited_[i] = 0;
				if (q.cover <= 0.0) {
					if (f.bare) { // (Stage 578: as the GPU's screen pass, the wall's key)
						states_[i].s.key = wall_key();
						states_[i].s.aux = vec4(0.0);
					}
					continue; // nothing here: the pixel keeps what it had, and asks nothing
				}
				PixelState &st = states_[i].s;
				if (f.keeping && beamed(q)) {
					// (Stage 518) as the GPU's lean pass: what its rays may reach moved, and nowhere they flew
					kept_now = states_[i].kept.data();
					kept_slot = 0;
					lay_mode = f.lay;
					const int64_t stood_before_it = lays_stood;
					st.key = key_stood(q, st.key);
					lay_mode = 1;
					went_on_[i] = lays_stood > stood_before_it ? 1 : 0;
					laid_of[static_cast<size_t>(row)] += went_on_[i];
					kept_slot = -1;
				}
				if (x == 1443 && y == 927 && std::getenv("PROBE_PIXEL") != nullptr) { std::fprintf(stderr, "pixel frame %d: key.w %.3f, waited was %d, done %d, hist %.3f %.3f %.3f w %.1f, path key.w %.3f\n", f.number, to_double(st.key.w), waited_was, done(q, st.key, st.aux) ? 1 : 0, to_double(st.hist.x), to_double(st.hist.y), to_double(st.hist.z), to_double(st.hist.w), to_double(q.key.w)); }
				if (done(q, st.key, st.aux)) {
					st.aux.w = 0.0; // as the GPU, it does nothing; what it spent is nothing
					told_[i] = told;
					continue;
				}
				ratio_mode = f.ratio; // (Stage 622)
				const double before = to_double(st.hist.w);
				const int64_t rays_before = rays_followed, walls_before = walls_found;
				kept_now = states_[i].kept.data();
				kept_slot = 0;
				kept_read = f.keeping;
				lattice_now = &corners_;
				lattice_on = f.sharing;
				const bool by_rays = beamed(q);
				if (by_rays && q.relay < 0) {
					// (Stage 495) as the GPU's beams' passes: a step that would leave the pixel as it is, not taken (what it
					// asks still asked); and one whose content changed, its record its own, coloured again on its tile's turn
					const vec2 centre = vec2(x + 0.5, y + 0.5);
					const bool fresh_ask = f.idle_blind || to_double(st.aux.w) == 0.0; // (no batch since its last step)
					if (f.idle && fresh_ask && step_idle(q, st.key, st.aux, centre, f.number, ray_scale)) {
						st.aux.w = 0.0;
						asked += to_double(st.aux.z);
						ray_asked_of[static_cast<size_t>(row)] += to_double(st.aux.z);
						++idled_of[static_cast<size_t>(row)];
						told_[i] = told;
						lattice_on = false;
						kept_slot = -1;
						continue;
					}
					const int waits_for = f.turns && f.keeping ? record_waits(q, st.key) : 0;
					if (waits_for == 2) {
						// (Stage 537) its own record's rays moved: traced again on its tile's turn (of the whole screen's count, the
						// sample's as many times over; how many came before it as below)
						// (Stage 583) one that looks through a carried vessel and another that stood, its carried picture not the
						// one that stood at its place: among its own, by their count
						// (Stage 1759) and one slipped from its turned body (CARRIED_BEHIND), by its own count (no other's stride moves by
						// it): at once while the frame's slipped ones are within MOVED_A_FRAME, past it in turns (slipped_stride)
						const bool slipped = f.carry && to_double(st.key.w) == to_double(CARRIED_BEHIND);
						const bool urgent = slipped || (f.carry && to_double(st.key.w) == to_double(CARRIED_APART) && (carried_over_another(q) || carried_reshaped(q))); // (Stage 1429: or reshaped)
						const double whole = static_cast<double>(step_) * step_, before_it = slipped ? static_cast<double>(slipped_above[static_cast<size_t>(row)] + slipped_of[static_cast<size_t>(row)]++) : static_cast<double>((urgent ? urgent_of : moved_of)[static_cast<size_t>(row)]++) * h_;
						// (Stage 1759: the slipped ones' bound a case may set lower, as a share of MOVED_A_FRAME)
						const real found = real(f.turns_unforeseen ? 0.0 : before_it * whole * (slipped && f.slipped_a_frame > 0.0 ? to_double(MOVED_A_FRAME) / f.slipped_a_frame : 1.0));
						// (Stage 1429) one behind its reshaped body: traced at once, a neighbour's picture through a lens that grew being
						// what stood here before (the fill's, a pixel or two aside)
						const bool behind_reshaped = urgent && carried_reshaped(q);
						const real stride = behind_reshaped ? real(1.0) : slipped ? slipped_stride(found) : urgent ? urgent_stride(real(f.urgent_kept * whole), found) : moved_stride(real(f.moved_kept * whole), found);
						const int turn_frame = f.turns_blind ? 0 : f.number;
						// (Stage 1759) a slipped one on its tile's turn, as the moved one it was and may be again: the two strides' turns
						// agree, so it waits no longer than the longest whichever it is a frame
						if (!(urgent && !slipped && f.urgent_interleaved ? interleaved_turn(col, row, turn_frame, stride) : colour_turn(centre, turn_frame, stride))) {
							st.aux.w = 0.0;
							if (x == 1443 && y == 927 && std::getenv("PROBE_PIXEL") != nullptr) { std::fprintf(stderr, "pixel frame %d: waits (urgent %d, slipped %d, stride %.0f, before %.0f)\n", f.number, urgent ? 1 : 0, slipped ? 1 : 0, to_double(stride), before_it); }
							++(slipped ? slipped_waiting_of : urgent ? urgent_waiting_of : moved_waiting_of)[static_cast<size_t>(row)]; // (Stage 1759: the slipped by their own)
							waited_[i] = waited_was + 1;
							lattice_on = false;
							kept_slot = -1;
							continue;
						}
					}
					if (waits_for == 1) {
						// (Stage 534) how many came before it: the rows are stepped side by side, as the GPU's groups are, so as many
						// as its row has had, a row (the same whatever thread steps which)
						const real before_it = real(static_cast<double>(changed_of[static_cast<size_t>(row)]++) * h_);
						const real every = f.turns_unforeseen ? colour_every : colour_stride_past(real(f.kept), real(ray_room), before_it);
						if (!colour_turn(centre, f.turns_blind ? 0 : f.number, every)) {
							st.aux.w = 0.0;
							if (x == 1443 && y == 927 && std::getenv("PROBE_PIXEL") != nullptr) { std::fprintf(stderr, "pixel frame %d: waits its colour turn (every %.0f)\n", f.number, to_double(every)); }
							++waiting_of[static_cast<size_t>(row)];
							waited_[i] = waited_was + 1;
							lattice_on = false;
							kept_slot = -1;
							continue;
						}
					}
				}
				bool stepped = false;
				if (x == 1443 && y == 927 && std::getenv("PROBE_PIXEL") != nullptr) { std::fprintf(stderr, "pixel frame %d: stepped\n", f.number); }
				if (f.splitting && by_rays && q.relay < 0) {
					// (Stage 201) as the GPU's: the lean pass's step first, kept where it did not miss; else the full pass's
					lean_pass = true;
					lean_blind = f.lean_blind;
					lean_missed = false;
					// (Stage 407) its parts put apart, as the full step's: a lean step that missed leaves them (the GPU's
					// lean pass empties its pending record), and the full step puts its own
					parts_apart = f.apart;
					parts_blind = f.apart_blind;
					parts_now.clear();
					parts_pending = false;
					PixelState lean = step_pixel(q, st, vec2(x + 0.5, y + 0.5), f.number, ray_scale);
					lean_pass = false;
					lean_blind = false;
					stepped = !lean_missed;
					lean_missed = false;
					if (stepped && parts_pending) {
						// (the step's tallies, read after it, are the step's: the parts' fresh globals leave them)
						const int took_corrections = corrections_taken;
						const bool took_traced = beam_deferred;
						lean = parts_finished(lean, [&] {
							if (f.fresh) { // (a part is an invocation of the parts pass: its globals as declared)
								globals_fresh();
								at(x, y);
								kept_slot = 0;
								kept_read = f.keeping;
								lattice_on = f.sharing;
							}
						});
						corrections_taken = took_corrections;
						beam_deferred = took_traced;
					}
					parts_now.clear();
					parts_pending = false;
					parts_apart = false;
					parts_blind = false;
					if (stepped) {
						st = lean;
						++lean_of[static_cast<size_t>(row)];
					}
				}
				if (!stepped) {
					if (f.fresh && f.splitting && by_rays && q.relay < 0) {
						// the full pass's is another invocation than the lean pass's: its globals as declared, its
						// own look at the pixel (what that leaves in them), and what its main sets
						globals_fresh();
						at(x, y);
						kept_slot = 0;
						kept_read = f.keeping;
						lattice_on = f.sharing;
					}
					// (Stage 221) a study's record of the step: its time and what it did
					const bool studying = f.study != nullptr && by_rays && q.relay < 0;
					int64_t work_before[8] = {};
					std::copy(work_done, work_done + 8, work_before);
					const int64_t study_rays = rays_followed, study_walls = walls_found;
					const auto began = std::chrono::steady_clock::now();
					keep_why = -1;
					parts_apart = f.apart && by_rays && q.relay < 0;
					parts_frames = f.apart && by_rays;
					parts_blind = f.apart_blind;
					parts_now.clear();
					parts_pending = false;
					st = step_pixel(q, st, vec2(x + 0.5, y + 0.5), f.number, by_rays ? ray_scale : scale);
					if (parts_pending) {
						// (the step's tallies, read after it, are the step's: the parts' fresh globals leave them)
						const int took_corrections = corrections_taken;
						const bool took_traced = beam_deferred;
						st = parts_finished(st, [&] {
							if (f.fresh) { // (Stage 242) a part is an invocation of the parts pass: its globals as declared
								globals_fresh();
								at(x, y);
								kept_slot = 0;
								kept_read = f.keeping;
								lattice_on = f.sharing; // (as the GPU's parts pass, whose corners were traced before it)
							}
						});
						corrections_taken = took_corrections;
						beam_deferred = took_traced;
					}
					parts_now.clear();
					parts_apart = false;
					parts_frames = false;
					parts_blind = false;
					if (studying) {
						OpticsPixelWork w;
						w.x = x;
						w.y = y;
						w.lean_tried = f.splitting;
						w.us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - began).count();
						w.rays = rays_followed - study_rays;
						w.walls = walls_found - study_walls;
						w.corrections = corrections_taken;
						w.traced = beam_deferred;
						w.keep = keep_why;
						std::copy(keep_span, keep_span + 4, w.keep_span);
						for (int k = 0; k < 8; ++k) {
							w.work[k] = work_done[k] - work_before[k];
						}
						studied[static_cast<size_t>(row)].push_back(w);
					}
				}
				lattice_on = false;
				kept_slot = -1;
				if (q.relay >= 0) {
					// a sensor's display: its record's step (Stage 46), what it asks for added to the pixel's
					if (f.fresh && by_rays) {
						// (Stage 430) on the GPU a beamed display's record is stepped by a pass of its own after the beams'
						// (the relay pass): an invocation, its globals as declared, its own look at the pixel
						globals_fresh();
						at(x, y);
					}
					relay_now = states_[i].relay.data();
					relay_slot = 0;
					st.aux.z = st.aux.z + relay_step(q, vec2(x + 0.5, y + 0.5), f.number);
					relay_slot = -1;
				}
				const int64_t followed = rays_followed - rays_before;
				++read_of[static_cast<size_t>(row)];
				rays_of[static_cast<size_t>(row)] += followed;
				corrections_of[static_cast<size_t>(row)] += by_rays ? corrections_taken : 0;
				walls_of[static_cast<size_t>(row)] += walls_found - walls_before;
				most_of[static_cast<size_t>(row)] = std::max(most_of[static_cast<size_t>(row)], followed);
				// a history that had points and is now one frame old (or none) started again
				restarted[i] = before > 0.0 && to_double(st.aux.y) <= 1.0 ? 1 : 0;
				asked += to_double(st.aux.z);
				ray_asked_of[static_cast<size_t>(row)] += by_rays ? to_double(st.aux.z) : 0.0;
				traced_of[static_cast<size_t>(row)] += beam_deferred ? 1.0 : 0.0;
				points += to_double(st.aux.w);
			}
		});
		for (const std::vector<OpticsPixelWork> &r : studied) {
			f.study->insert(f.study->end(), r.begin(), r.end());
		}
		if (carried_now_ && f.urgent_fill) {
			fill();
		}
		carried_now_ = false;
		f.asked = f.points = f.ray_asked = f.beams_traced = 0.0;
		for (const double a : ray_asked_of) {
			f.ray_asked += a;
		}
		for (const double a : traced_of) {
			f.beams_traced += a;
		}
		f.read = f.rays = f.most_rays = f.corrections = f.walls = f.lean = 0;
		f.idled = f.waiting = f.moved_waiting = f.urgent_waiting = f.rested = f.laid = 0;
		// (Stage 622) the frame's second colours by ratio, where they were held to the exact one
		f.ratio_taken = ratio_frame[0].exchange(0);
		f.ratio_read = ratio_frame[1].exchange(0);
		f.ratio_over = ratio_frame[2].exchange(0);
		f.ratio_worst = static_cast<double>(ratio_frame[3].exchange(0)) / 1000.0;
		f.ratio_most_since = static_cast<int>(ratio_frame[4].exchange(0));
		f.changed = f.moved = f.urgent = f.slipped = 0.0;
		f.slipped_waiting = 0;
		f.most_waited = 0;
		for (const int w : waited_) {
			f.most_waited = std::max(f.most_waited, w);
		}
		for (int row = 0; row < h_; ++row) {
			f.idled += idled_of[static_cast<size_t>(row)];
			f.rested += rested_of[static_cast<size_t>(row)];
			f.laid += laid_of[static_cast<size_t>(row)];
			f.waiting += waiting_of[static_cast<size_t>(row)];
			f.changed += static_cast<double>(changed_of[static_cast<size_t>(row)]);
			f.moved += static_cast<double>(moved_of[static_cast<size_t>(row)]);
			f.moved_waiting += moved_waiting_of[static_cast<size_t>(row)];
			f.urgent += static_cast<double>(urgent_of[static_cast<size_t>(row)]);
			f.slipped += static_cast<double>(slipped_of[static_cast<size_t>(row)]);
			f.slipped_waiting += slipped_waiting_of[static_cast<size_t>(row)];
			f.urgent_waiting += urgent_waiting_of[static_cast<size_t>(row)];
			f.asked += asked_of[static_cast<size_t>(row)];
			f.points += points_of[static_cast<size_t>(row)];
			f.read += read_of[static_cast<size_t>(row)];
			f.rays += rays_of[static_cast<size_t>(row)];
			f.corrections += corrections_of[static_cast<size_t>(row)];
			f.walls += walls_of[static_cast<size_t>(row)];
			f.lean += lean_of[static_cast<size_t>(row)];
			f.most_rays = std::max(f.most_rays, most_of[static_cast<size_t>(row)]);
		}
		// (a corner is four pixels': in a sample each pixel has corners of its own, each counted as the quarter it is
		// of a pixel's cost where the pixels lie side by side)
		for (const int64_t r : corner_rays) {
			f.rays += step_ > 1 ? r / 4 : r;
		}
		return true;
	}

	void colour(const OpticsScene &scene, int x, int y, double rgb[3]) const override {
		rgb[0] = rgb[1] = rgb[2] = 0.0;
		const State *st = state_at(x, y);
		if (!ready(scene) || st == nullptr) {
			return;
		}
		const Use use(scene);
		bubble_phase = -1.0;
		const vec3 bubbles = bubbles_shown(st->s); // (Stage 233: at the display's phase)
		rgb[0] = to_double(st->s.prox.x + st->s.hist.x + bubbles.x);
		rgb[1] = to_double(st->s.prox.y + st->s.hist.y + bubbles.y);
		rgb[2] = to_double(st->s.prox.z + st->s.hist.z + bubbles.z);
	}

	void shown(const OpticsScene &scene, int x, int y, double rgba[4]) const override {
		rgba[0] = rgba[1] = rgba[2] = rgba[3] = 0.0;
		const State *st = state_at(x, y);
		if (!ready(scene) || st == nullptr) {
			return;
		}
		const Use use(scene);
		bubble_phase = -1.0; // (Stage 233: its bubbles at the display's phase, from its two colours)
		relay_now = const_cast<real *>(st->relay.data());
		relay_slot = 0;
		const vec4 c = lab::OPTICS_HOST_NAMESPACE::shown(at(x, y), st->s);
		relay_slot = -1;
		rgba[0] = to_double(c.x);
		rgba[1] = to_double(c.y);
		rgba[2] = to_double(c.z);
		rgba[3] = to_double(c.w);
	}

	void bend(const OpticsScene &scene, double x, double y, double out[2]) const override {
		out[0] = out[1] = 0.0;
		if (!ready(scene)) {
			return;
		}
		const Use use(scene);
		const vec2 b = shimmer_bend(vec2(static_cast<real>(x), static_cast<real>(y)));
		out[0] = to_double(b.x);
		out[1] = to_double(b.y);
	}

	void seen_box(const OpticsScene &scene, double x, double y, double size, double out[4]) const override {
		out[0] = x - 0.5 * size;
		out[1] = x + 0.5 * size;
		out[2] = y - 0.5 * size;
		out[3] = y + 0.5 * size;
		if (!ready(scene)) {
			return;
		}
		const Use use(scene);
		const vec4 r = shimmer_box(vec2(static_cast<real>(x), static_cast<real>(y)), static_cast<real>(size));
		out[0] = to_double(r.x);
		out[1] = to_double(r.y);
		out[2] = to_double(r.z);
		out[3] = to_double(r.w);
	}

	bool kept_fresh(const OpticsScene &scene, int x, int y, bool &holds) const override {
		holds = false;
		const State *st = state_at(x, y);
		if (!ready(scene) || st == nullptr || (x - x_) % step_ != 0 || (y - y_) % step_ != 0) {
			return true;
		}
		const Use use(scene);
		const Path q = at(x, y);
		bubble_phase = -1.0; // (Stage 233: traced as step_pixel traces, in the mean scene, its bubbles read where it reads them)
		bubbles_for(q);
		const auto &kept = st->kept;
		const real pixel = floor(q.x) + 1920.0 * floor(q.y);
		if (!(kept[0] == q.shape.x && kept[1] == q.shape.y && kept[2] == pixel && kept[3] > 0.5)) {
			return true; // nothing kept for what it looks through now: its next read traces
		}
		if (bent_waits(vec2(q.x, q.y))) {
			return true; // (Stage 564: its tile has still to take up a slight move of an index: its beams are as before it, O49's)
		}
		// (Stage 281) nor where a beam's guard says the light its legs brought has changed: its next read traces it
		for (int b = 0; b < KEPT_MOST && b < static_cast<int>(to_double(kept[3])); ++b) {
			const size_t at = static_cast<size_t>(1 + b * KEPT_BEAM) * 4;
			const vec4 guard = guard_unpack(kept[at + 22 * 4 + 3], kept[at + 20 * 4 + 1]);
			if (guard.x < -0.5 || (guard.x > 0.5 && guard_tag(guard) != kept[at + 21 * 4 + 3])) {
				return true;
			}
		}
		// (Stage 537) nor where what lies in the bodies it looks through has changed on rows its rays pass, or changed unmet:
		// its next read traces it (a pixel whose turn it is not yet waits so, record_waits). One whose record should have
		// been carried through the change, and was not, is held to it as ever
		if (kept[(1 + 22) * 4 + 2] != q.content.x) {
			real lo = 1.0e30, hi = -1.0e30;
			for (int b = 0; b < KEPT_MOST && b < static_cast<int>(to_double(kept[3])); ++b) {
				const size_t rows = static_cast<size_t>(1 + b * KEPT_BEAM + 22) * 4;
				lo = min(lo, kept[rows]);
				hi = max(hi, kept[rows + 1]);
			}
			const real beside = 1.0 + 0.25 * max(hi - lo, 0.0);
			if (kept[(1 + 22) * 4 + 2] != q.content.y || !(hi < lo || hi + beside < q.zone.x || lo - beside > q.zone.y)) {
				return true;
			}
		}
		holds = true;
		std::remove_const_t<std::remove_reference_t<decltype(kept)>> fresh{};
		kept_now = fresh.data();
		kept_slot = 0;
		beam_means(q, 0, 0.5, cuts_none(), 0.0, 1.0, false, 0, false); // traced, and kept: nothing read
		kept_slot = -1;
		kept_now = nullptr;
		// (Stage 201: the beams' geometry; the walls kept with them are O35's)
		for (int i = 0; i < 4; ++i) {
			if (fresh[static_cast<size_t>(i)] != kept[static_cast<size_t>(i)]) {
				return false;
			}
		}
		for (int b = 0; b < KEPT_MOST; ++b) {
			const size_t at = static_cast<size_t>(1 + b * KEPT_BEAM) * 4;
			for (size_t i = 0; i < static_cast<size_t>(KEPT_GEOMETRY) * 4; ++i) {
				if (i == 22 * 4 || i == 22 * 4 + 1 || i == 21 * 4 + 2 || i >= 48 * 4) {
					continue; // (Stage 248) the rows its rays passed, (Stage 518) and where they flew: below
				}
				if (fresh[at + i] != kept[at + i]) {
					return false;
				}
			}
			// (Stage 248) the rows kept are at least the rows its rays pass now: its corrections' rays' rows are taken in
			// as they are traced (an empty span, lo over hi, holds anything)
			const real lo = fresh[at + 22 * 4], hi = fresh[at + 22 * 4 + 1];
			if (lo <= hi && (kept[at + 22 * 4] > lo || kept[at + 22 * 4 + 1] < hi)) {
				return false;
			}
			// (Stage 518) and so where they flew: the box's reach to each side, and the cells they cross
			if (b < static_cast<int>(to_double(kept[3]))) {
				const vec2 from = vec2(q.x, q.y);
				const vec4 now = flew_box(fresh[at + 21 * 4 + 2], from), said = flew_box(kept[at + 21 * 4 + 2], from);
				bool within = said.x <= now.x && said.y <= now.y && said.z >= now.z && said.w >= now.w;
				for (size_t k = 0; k < 4; ++k) {
					within = within && (uint(fresh[at + 48 * 4 + k]) & ~uint(kept[at + 48 * 4 + k])) == 0u;
				}
				if (!within) {
					return false;
				}
			}
		}
		return true;
	}

	// O48's reading (Stage 553): whether a pixel that went on in the last frame, only what lies in its vessels having moved off
	// its rays' rows, shows the estimate it would were it read again now, from its record as it stands (a copy: the pixel is
	// left as it was), value for value. `holds`: it went on so.
	bool went_on_fresh(const OpticsScene &scene, int x, int y, bool &holds) const override {
		holds = false;
		const State *st = state_at(x, y);
		if (!ready(scene) || st == nullptr || (x - x_) % step_ != 0 || (y - y_) % step_ != 0) {
			return true;
		}
		const size_t i = static_cast<size_t>((y - y_) / step_) * static_cast<size_t>(w_) + static_cast<size_t>((x - x_) / step_);
		if (i >= went_on_.size() || went_on_[i] == 0) {
			return true;
		}
		holds = true;
		const Use use(scene);
		const Path q = at(x, y);
		bubble_phase = -1.0; // (as step_pixel reads)
		bubbles_for(q);
		auto copy = st->kept;
		kept_now = copy.data();
		kept_slot = 0;
		kept_read = true;
		const BeamPair pair = beam_means(q, 0, 0.5, cuts_of(q), 0.0, 1.0, false, 0, true);
		kept_slot = -1;
		kept_now = nullptr;
		const vec3 now = to_linear_srgb(pair.fixed_estimate);
		// (to a hundred-thousandth of the room's white: how far up a boiling liquid's steam reaches is in no pixel's key but by
		// what its own line crosses of it, Stage 43, so a ray that bends through its last haze may hold a millionth of the step before)
		constexpr double NONE = 1.0e-5;
		return std::abs(to_double(now.x - st->s.prox.x)) <= NONE && std::abs(to_double(now.y - st->s.prox.y)) <= NONE && std::abs(to_double(now.z - st->s.prox.z)) <= NONE;
	}

	// O35's reading (Stage 201): pixel (x, y)'s fixed estimate as a re-colouring reads it now (its kept walls, where they
	// were kept for these steps), and with every wall found afresh: the same, value for value. Read from copies of its
	// record: the pixel is left as it was. `holds`: its beams were kept for what it looks through and walls were read.
	bool walls_fresh(const OpticsScene &scene, int x, int y, bool &holds) const override {
		holds = false;
		const State *st = state_at(x, y);
		if (!ready(scene) || st == nullptr || (x - x_) % step_ != 0 || (y - y_) % step_ != 0) {
			return true;
		}
		const Use use(scene);
		const Path q = at(x, y);
		if (q.cover <= 0.0 || !beamed(q)) {
			return true;
		}
		bubble_phase = -1.0; // (Stage 233: read as step_pixel reads, in the mean scene, its bubbles where it reads them)
		bubbles_for(q);
		const Cuts cuts = cuts_of(q);
		const auto read = [&](bool kept_walls, int64_t &read_back) {
			auto copy = st->kept;
			kept_now = copy.data();
			kept_slot = 0;
			kept_read = true;
			walls_kept = kept_walls;
			walls_read = 0;
			const BeamPair pair = beam_means(q, 0, 0.5, cuts, 0.0, 1.0, false, 0, true);
			read_back = beam_held ? walls_read : -1;
			walls_kept = true;
			kept_slot = -1;
			kept_now = nullptr;
			return pair.fixed_estimate;
		};
		int64_t walls = 0, none = 0;
		const vec3 as_read = read(true, walls);
		if (walls <= 0) {
			return true; // traced (its record is not for what it looks through now), or no wall kept was read
		}
		holds = true;
		const vec3 afresh = read(false, none);
		return as_read.x == afresh.x && as_read.y == afresh.y && as_read.z == afresh.z;
	}

	// (O35's self-tests) the walls kept with pixel (x, y)'s first beam corrupted: `how` 0, its first wall a tenth more;
	// 1, its walls headed as kept for the steps the pixel reads now (stale walls taken for its own)
	void corrupt_walls(const OpticsScene &scene, int x, int y, int how) override {
		State *st = const_cast<State *>(state_at(x, y));
		if (!ready(scene) || st == nullptr) {
			return;
		}
		const size_t head = static_cast<size_t>(1 + KEPT_GEOMETRY) * 4;
		if (how == 2) {
			// (Stage 248) the rows its rays passed said to be none of theirs: a row past the last
			const size_t rows = static_cast<size_t>(1 + 22) * 4;
			st->kept[rows] = st->kept[rows + 1] + real(3.0);
			st->kept[rows + 1] = st->kept[rows];
			return;
		}
		if (how == 3) {
			// (Stage 518) its rays said to have flown nowhere but at its pixel
			const size_t flew_at = static_cast<size_t>(1 + 21) * 4 + 2, cells = static_cast<size_t>(1 + 48) * 4;
			st->kept[flew_at] = real(0.0);
			for (size_t k = 0; k < 4; ++k) {
				st->kept[cells + k] = real(0.0);
			}
			return;
		}
		if (how == 0) {
			st->kept[head + 4] = st->kept[head + 4] * real(1.1) + real(0.01);
			return;
		}
		const Use use(scene);
		const Path q = at(x, y);
		const vec2 now = wall_signature(cuts_of(q));
		st->kept[head] = now.x;
		st->kept[head + 1] = now.y;
	}

	double spent(int x, int y) const override {
		const State *st = state_at(x, y);
		return st != nullptr ? to_double(st->s.aux.w) : 0.0;
	}

	void state(int x, int y, double hist[4], double prox[4], double aux[4]) const override {
		// (the nearest of the sample's pixels: a place past its edge reads its edge's)
		const int col = std::clamp((x - x_) / step_, 0, std::max(w_ - 1, 0)), row = std::clamp((y - y_) / step_, 0, std::max(h_ - 1, 0));
		const PixelState &s = states_[static_cast<size_t>(row) * static_cast<size_t>(w_) + static_cast<size_t>(col)].s;
		const vec4 *from[3] = { &s.hist, &s.prox, &s.aux };
		double *to[3] = { hist, prox, aux };
		for (int k = 0; k < 3; ++k) {
			to[k][0] = to_double(from[k]->x);
			to[k][1] = to_double(from[k]->y);
			to[k][2] = to_double(from[k]->z);
			to[k][3] = to_double(from[k]->w);
		}
	}

	void bounds(double out[4]) const override {
		out[0] = x_;
		out[1] = y_;
		out[2] = x_ + w_ * step_;
		out[3] = y_ + h_ * step_;
	}

	void resample(const OpticsScene &scene, const OpticsFramesCore &anchor, const double now[4], const double from[4], bool full_key, const double *view) override {
		if (!ready(scene)) {
			return;
		}
		const vec4 v_now(real(now[0]), real(now[1]), real(now[2]), real(0.0)), v_from(real(from[0]), real(from[1]), real(from[2]), real(0.0));
		double held[4];
		anchor.bounds(held);
		const vec4 room = vec4(static_cast<real>(held[0]), static_cast<real>(held[1]), static_cast<real>(held[2]), static_cast<real>(held[3])); // (what the anchor holds)
		in_pieces(h_, [&](int row) {
			const Use use(scene);
			anchor_core = &anchor;
			for (int col = 0; col < w_; ++col) {
				State &st = states_[static_cast<size_t>(row) * static_cast<size_t>(w_) + static_cast<size_t>(col)];
				const int x = x_ + col * step_, y = y_ + row * step_;
				const Path q = at(x, y);
				st.kept = {};
				// (Stage 290) past the view's part of the screen a pixel stays where it is (the GPU's resample pass)
				const double px = x + 0.5, py = y + 0.5;
				const bool fixed = view != nullptr && !(px >= view[0] && px < view[2] && py >= view[1] && py < view[3]);
				const vec4 one(real(1.0), real(0.0), real(0.0), real(0.0));
				const vec4 n_at = fixed ? one : v_now, f_at = fixed ? one : v_from;
				if (q.cover <= 0.0 || !(fixed || anchor_covers(anchor_place(vec2(x + 0.5, y + 0.5), n_at, f_at), room))) {
					st.s.hist = st.s.prox = st.s.aux = vec4(0.0);
					st.s.key = vec4(-3.0); // (the wall: shown again from the wall's table)
					continue;
				}
				st.s = anchor_state(vec2(x + 0.5, y + 0.5), n_at, f_at, q.key.z);
				if (full_key) {
					st.s.key = q.key;
				}
			}
			anchor_core = nullptr;
		});
	}
};
