#include "optics_compute.hpp"
#include "msl_unforced.hpp"

#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/hashing_context.hpp>
#include <godot_cpp/classes/rd_shader_source.hpp>
#include <godot_cpp/classes/rd_shader_spirv.hpp>
#include <godot_cpp/classes/rd_texture_format.hpp>
#include <godot_cpp/classes/rd_texture_view.hpp>
#include <godot_cpp/classes/rd_uniform.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <chrono>
#include <cstring>
#include <climits>
#include <cstdint>
#include <utility>
#include <optional>
#include <vector>

namespace chem_godot {

namespace {

using godot::RenderingDevice;

// What the per-pixel source is given, and what it writes (lab/optics_scene.hpp lays the buffers out).
const char *const WRAPPER_HEAD = R"(#version 450
layout(set = 0, binding = 0, std430) restrict readonly buffer SceneBuffer { vec4 v[]; } scene_buffer;
layout(set = 0, binding = 1, std430) restrict readonly buffer RowBuffer { float v[]; } row_buffer;
layout(set = 0, binding = 2, std430) restrict readonly buffer LineBuffer { vec4 v[]; } line_buffer;
layout(set = 0, binding = 3, std430) restrict readonly buffer LightBuffer { vec4 v[]; } light_buffer;
layout(set = 0, binding = 4, rgba32f) uniform restrict image2D hist_image;
layout(set = 0, binding = 5, rgba32f) uniform restrict image2D key_image;
layout(set = 0, binding = 6, rgba32f) uniform restrict image2D prox_image;
layout(set = 0, binding = 7, rgba32f) uniform restrict image2D aux_image;
layout(set = 0, binding = 8, rgba8) uniform restrict image2D shown_image;
layout(set = 0, binding = 9, std430) restrict buffer AskBuffer { uint total[18]; } ask_buffer;
layout(set = 0, binding = 10, rgba32f) uniform restrict image2D anim_image; // (Stage 233: PixelState's anim)
layout(set = 0, binding = 12, rgba32f) uniform restrict image2D tap_image; // (and its tap)
layout(set = 0, binding = 11, std430) restrict readonly buffer WallBuffer { vec4 v[]; } wall_buffer;
layout(set = 0, binding = 13, std430) restrict readonly buffer ShapeBuffer { vec4 v[]; } shape_buffer;
layout(set = 0, binding = 14, std430) restrict buffer CornerBuffer { vec4 v[]; } corner_buffer;
layout(set = 0, binding = 15, std430) restrict buffer KeptBuffer { vec4 v[]; } kept_buffer;
layout(set = 0, binding = 16, std430) restrict readonly buffer ImageBuffer { vec4 v[]; } image_buffer;
layout(set = 0, binding = 17, rgba32f) uniform restrict readonly image2D anchor_hist;
layout(set = 0, binding = 18, rgba32f) uniform restrict readonly image2D anchor_prox;
layout(set = 0, binding = 19, rgba32f) uniform restrict readonly image2D anchor_aux;
layout(set = 0, binding = 20, rgba8) uniform restrict readonly image2D anchor_seen;
layout(set = 0, binding = 21, rgba8) uniform restrict image2D whole_seen; // (Stage 330: the resample's mode 2 writes it)
layout(set = 0, binding = 22, std430) restrict buffer RelayBuffer { vec4 v[]; } relay_buffer;
// (Stage 1332) the eye's glare: its head (the per-pixel source's GLARE_HEAD numbers), then its pyramid, a colour two
// pairs of halves (red and green, blue); and the picture with it, what the screen shows
layout(set = 0, binding = 28, std430) restrict buffer GlareBuffer { float head[24]; uvec2 v[]; } glare_buffer;
layout(set = 0, binding = 29, rgba8) uniform restrict writeonly image2D seen_image;
// whether a pixel was past the white this frame (`any`, the meter's or the light's step's), what the steps took of it
// (`on`), and each level's groups for the steps' indirect dispatches: none when nothing is past the white
layout(set = 0, binding = 30, std430) restrict buffer GlareArgs { uint any; uint on; uint spare0; uint spare1; uvec4 groups[12]; } glare_args;
layout(push_constant, std430) uniform Params { int frame; int parity; float budget; float pixels; int left; int top; int right; int bottom; int kept; int stamp; float rays; float dt; vec4 view_now; vec4 view_from; vec4 room; int mode; float level; int rect; int listed; int plain; int apart; float phase; float phase_step; } params;
// (Stage 90) the display's exposure: what it is, what the pixels are shown at, whether they are shown again this frame,
// its target; and the meter's 16 x 9 blocks' summed light (a 256th of the room's white a unit)
layout(set = 0, binding = 23, std430) restrict buffer ExposureBuffer { float e; float shown_e; uint reshow; float target; uint sums[144]; float hidden_e; } exposure_buffer;
// (Stage 96) the frame's rectangles of pixels read by their own rays, in the order of their passes: left, top, right,
// bottom (on the screen)
layout(set = 0, binding = 24, std430) restrict readonly buffer RectBuffer { ivec4 v[]; } rect_buffer;
const int RECTS_MOST = 1024;
// (Stage 511) and after them each tile of the screen's slot in the pool of kept beams, four a vector, row by row: a tile
// of KEPT_TILE x KEPT_TILE pixels has a record for each (KeptTiles, kept_tiles.hpp); -1: none, the pool is full
const int KEPT_TILE = 8;
int kept_record(ivec2 at) {
	ivec2 tile = at / KEPT_TILE;
	int i = tile.y * ((int(imageSize(hist_image).x) + KEPT_TILE - 1) / KEPT_TILE) + tile.x;
	int slot = rect_buffer.v[RECTS_MOST + i / 4][i % 4];
	ivec2 within = at - tile * KEPT_TILE;
	return slot < 0 ? -1 : slot * KEPT_TILE * KEPT_TILE + within.y * KEPT_TILE + within.x;
}
// (Stage 201) the pixels the lean pass left to the full pass: for each list (0: the passes without groups, its entries
// from the front; 1: with them, from the back) its dispatch's arguments (groups of the pass's size, 1, 1, how many);
// an entry a pixel, its rectangle's record slot (plus one) and which rectangle it is
layout(set = 0, binding = 25, std430) restrict buffer LeftBuffer { uvec4 args[2]; uvec4 e[]; } left_buffer;
const uint LEFT_MOST = 1920u * 1080u; // (which list a pass's is: LEFT_LIST, in the tail, after the pass's defines)
// (Stage 221) the bands' parts read apart (OPTICS_CORRECTIONS_APART): each list's parts pass's arguments (groups, 1, 1,
// how many jobs), then the finishing pass's (over the pixels pending); then JOBS_MOST jobs a list, JOB_VECS each (its
// correction's place in the pixel, the band; the band's point, the beam's stretch, the grating's way; the weight and the
// kept beam's place, its high part; the pixel's centre and size, its pending record; what it brought, the pixel's job before it; the band's
// point of the way, its share's place, its correction's stride or 0, the kept beam's place, its low part), then
// PENDING_MOST pixels pending, two each (the estimate without the jobs, its points; where it is, its last job)
layout(set = 0, binding = 26, std430) restrict buffer JobBuffer { uvec4 args[4]; vec4 v[]; } job_buffer;
// (Stage 550, GAME_SPEC §12.3 "A tile at rest") the screen's tiles (BATCH_TILE: a group of the screen's pass, and of the
// beams'), four numbers each: what the tile's squares said (squares_told) where every pixel of it was found with nothing
// the screen's pass has to do, and 0 where it was not; the most any of its pixels asks (a float's bits); what they ask
// together, with three bits over it: the beams' lean pass leaves the tile alone this frame, its corners are to be looked
// at this frame, some of its pixels are bare wall that the air's shimmer may move; and what its squares said when its corners were last looked at. Written
// by the screen's pass alone, read by the corners' and the lean pass after it. params.plain's second bit: whether they are
// asked at all.
layout(set = 0, binding = 27, std430) restrict buffer RestBuffer { uint v[]; } rest_buffer;
const uint REST_LEAN = 0x80000000u;
const uint REST_CORNERS = 0x40000000u;
const uint REST_BARE = 0x20000000u;
const uint REST_ASKS = 0x1fffffffu;
uint rest_at(ivec2 at) {
	ivec2 size = imageSize(shown_image);
	ivec2 tile = min(at, size - ivec2(1)) / ivec2(2, 32); // (BATCH_TILE: the per-pixel source, after this, holds it to a group's size)
	return 4u * uint(tile.y * ((size.x + 1) / 2) + tile.x);
}
// (Stage 287) A list's room: a part past it is read in place, in its pixel's lane of the full pass, and with bodies
// close together that pass alone took 80 ms of a frame at 131,072 (the stood tubes: a list is asked for up to 310,000
// parts a frame at the rays' budget of 300,000, docs/TDD_287_PLACE_ONCE.md §4); three times that holds every frame of
// the plays but a laid tubing's first after a restart (the buffer 76 MB, from 25)
const uint JOBS_MOST = 393216u;
const uint JOB_VECS = 6u;
const uint PENDING_MOST = 65536u;
float display_exposure() { return exposure_buffer.shown_e; }
float display_level() { return params.level; } // (Stage 1275: the room's lights' level, its white 100 cd/m2 at 1)
vec4 scene_vec(int i) { return scene_buffer.v[i]; }
float row_value(int i) { return row_buffer.v[i]; }
vec4 line_vec(int i) { return line_buffer.v[i]; }
vec4 light_vec(int i) { return light_buffer.v[i]; }
vec4 wall_vec(int i) { return wall_buffer.v[i]; }
vec4 shape_vec(int i) { return shape_buffer.v[i]; }
vec4 corner_vec(int i) { return corner_buffer.v[i]; }
void corner_put(int i, vec4 v) { corner_buffer.v[i] = v; }
vec4 kept_vec(int i) { return kept_buffer.v[i]; }
// (Stage 201) a lean step that met what only the full pass does writes nothing more of its record. (Not under
// OPTICS_LEAN_PASS: this head comes before the pass's defines, so the test is every pass's; the full pass's never misses.)
bool lean_missed = false;
void kept_put(int i, vec4 v) {
	if (lean_missed) {
		return;
	}
	kept_buffer.v[i] = v;
}
vec4 image_vec(int i) { return image_buffer.v[i]; }
vec4 relay_vec(int i) { return relay_buffer.v[i]; }
void relay_put(int i, vec4 v) { relay_buffer.v[i] = v; }
float glare_head(int i) { return glare_buffer.head[i]; }
vec3 glare_get(int i) {
	uvec2 p = glare_buffer.v[i];
	vec2 a = unpackHalf2x16(p.x);
	return vec3(a.x, a.y, unpackHalf2x16(p.y).x);
}
void glare_set(int i, vec3 c) { glare_buffer.v[i] = uvec2(packHalf2x16(vec2(c.x, c.y)), packHalf2x16(vec2(c.z, 0.0))); }
// the pixels as they were at the view before it moved (Stage 42): hist, prox, aux, and what they showed (linear)
float anchor_linear(float v) { return v <= 0.04045 ? v / 12.92 : pow((v + 0.055) / 1.055, 2.4); }
vec4 anchor_vec(int which, int x, int y) {
	ivec2 at = clamp(ivec2(x, y), ivec2(0), imageSize(anchor_hist) - ivec2(1)); // (Stage 255: a pass's own size)
	if (which == 0) { return imageLoad(anchor_hist, at); }
	if (which == 1) { return imageLoad(anchor_prox, at); }
	if (which == 2) { return imageLoad(anchor_aux, at); }
	vec4 c = which == 3 ? imageLoad(anchor_seen, at) : imageLoad(whole_seen, at);
	return vec4(anchor_linear(c.x), anchor_linear(c.y), anchor_linear(c.z), c.w);
}
// ---- the per-pixel source (native/game/shader/optics_pixel.glsl)
)";

// A pixel's own rays are traced in the pass (Stage 29): the tracer's tolerances in single precision
const char *const TRACE_HEAD = R"(
#define TRACE_NEAR 2.0e-5
#define TRACE_NUDGE 1.0e-4
#define TRACE_SLACK 2.0e-5
#define TRACE_FINE 4.0e-7
// (how far a beam's middle ray may land from the cubic through its nodes before its stretch of the spectrum is
// halved: in single precision two rays a nanometre apart through two vessels land up to half a pixel apart by
// rounding alone, and at the reference's 0.02 a carried vessel's pixels halved to 64 stretches, 1,300 rays each,
// for nothing: 30 ms frames, Stage 33)
#define BEAM_BETWEEN 0.5
)";

const char *const WRAPPER_TAIL = R"(
// (Stage 201) which of the lean pass's lists is this pass's (here, after the pass's defines: the head is before them)
#ifdef OPTICS_GROUPS
const uint LEFT_LIST = 1u;
#else
const uint LEFT_LIST = 0u;
#endif
#ifdef OPTICS_CORRECTIONS_APART
// (Stage 221) a part of a kept beam's band put in this list's jobs, for the parts pass to read (a pixel's pending record
// taken with its first; its jobs chained back from its last), unless the host reads none apart this frame, the pixel is
// a sensor's display, or there is no room (then it is read here, as ever)
int pending_now = -1; // (-1: none yet; -2: none to be had)
int pending_last = -1;
ivec2 pixel_at = ivec2(0, 0);
bool part_put(int beam, Path q, vec2 place, float nm0, float nm1, float nm, float g_lo, float g_hi, float t, float nm_share, float stride, vec3 weight) {
	if (params.apart == 0 || q.relay >= 0 || pending_now == -2) {
		return false;
	}
	if (pending_now == -1) {
		uint k = atomicAdd(job_buffer.args[2].w, 1u);
		if (k >= PENDING_MOST) {
			pending_now = -2;
			return false;
		}
		if (k % uint(OPTICS_GROUP_X * OPTICS_GROUP_Y) == 0u) {
			atomicAdd(job_buffer.args[2].x, 1u);
		}
		pending_now = int(k);
	}
	uint j = atomicAdd(job_buffer.args[LEFT_LIST].w, 1u);
	if (j >= JOBS_MOST) {
		return false;
	}
	if (j % uint(OPTICS_GROUP_X * OPTICS_GROUP_Y) == 0u) {
		atomicAdd(job_buffer.args[LEFT_LIST].x, 1u);
	}
	uint job = LEFT_LIST * JOBS_MOST + j;
	uint at = job * JOB_VECS;
	job_buffer.v[at] = vec4(place.x, place.y, nm0, nm1);
	job_buffer.v[at + 1u] = vec4(nm, g_lo, g_hi, float(ray_way));
	vec2 beam_at = beam_place_put(beam); // (Stage 517: the pool is longer than a float counts)
	job_buffer.v[at + 2u] = vec4(weight.x, weight.y, weight.z, beam_at.x);
	job_buffer.v[at + 3u] = vec4(q.x, q.y, q.size, float(pending_now));
	job_buffer.v[at + 4u] = vec4(0.0, 0.0, 0.0, float(pending_last));
	job_buffer.v[at + 5u] = vec4(t, nm_share, stride, beam_at.y);
	pending_last = int(job);
	return true;
}
// the step's estimate without its jobs, and its points, held for the finishing pass (true: the pixel is pending)
bool corrections_pending(vec3 est, float took) {
	if (pending_now < 0) {
		return false;
	}
	uint at = 2u * JOBS_MOST * JOB_VECS + uint(pending_now) * 2u;
	job_buffer.v[at] = vec4(est.x, est.y, est.z, took);
	job_buffer.v[at + 1u] = vec4(float(pixel_at.x), float(pixel_at.y), float(pending_last), 0.0);
	return true;
}
#endif
#if defined(OPTICS_METER_PASS) || defined(OPTICS_GLARE_PASS)
// (Stage 1751) Whether a pixel shows the wall from its table: the wall's own key, or the wall past a flame's shimmer (w -3,
// Stage 319). Its history is not its light: what a body or another view left in it (a flame seen nearer, its light past
// the white) is read as the wall's, never as a glare's source (a flame's ghost after a zoom: the user, 2026-12-29)
bool shows_wall(vec4 k) {
	return k == wall_key() || k.w == -3.0;
}
#endif
layout(local_size_x = OPTICS_GROUP_X, local_size_y = OPTICS_GROUP_Y, local_size_z = 1) in;
// ---- one invocation a pixel
// The pass over the whole screen (OPTICS_SCREEN_PASS) is compiled without the reading by a pixel's own rays, and
// leaves the pixels that are read by it alone; the beams' pass (OPTICS_BEAM_PASS), over the rectangles where they
// can be, takes those and no others.
#if defined(OPTICS_METER_PASS)
// The meter (Stage 90): each pixel's light in linear terms (a body's history, the wall's own where none is), its
// luminance summed over its group in shared memory and added once into its block's sum (16 x 9 blocks of 120 x 120)
shared float meter_sum[OPTICS_GROUP_X * OPTICS_GROUP_Y];
void main() {
#ifdef OPTICS_COLD_PROBE
	if (gl_GlobalInvocationID.z == uint(OPTICS_COLD_PROBE) + 7u) { // (Stage 136: LAB_COMPILE_COLD's, never so: a source the device's cache has not)
		return;
	}
#endif
	ivec2 at = ivec2(gl_GlobalInvocationID.xy) + ivec2(params.left, params.top); // (Stage 549: round what a panel hides)
	uint me = gl_LocalInvocationIndex;
	float y = 0.0;
	if (at.x < imageSize(shown_image).x && at.y < imageSize(shown_image).y) { // (Stage 255: a pass's own size)
		vec2 p = vec2(float(at.x) + 0.5, float(at.y) + 0.5);
		vec3 light = vec3(0.0); // (Stage 1332: and the eye's glare's light past the white, from what it reads here)
		if (!in_panels(p)) {
			vec4 k = imageLoad(key_image, at);
			if (shows_wall(k)) {
				y = wall_span(wall_profile(p.y), p.x - 0.5, p.x + 0.5);
			} else {
				vec4 hst = imageLoad(hist_image, at), prx = imageLoad(prox_image, at);
				light = vec3(hst.x + prx.x, hst.y + prx.y, hst.z + prx.z);
				y = meter_luminance(light);
				light = k.x == -3.0 ? vec3(0.0) : light;
			}
		}
		if (params.apart != 0) {
			vec3 e = glare_excess(light * display_exposure());
			glare_set(at.y * glare_w(0) + at.x, e);
			if (max(e.x, max(e.y, e.z)) > 0.0 && glare_args.any == 0u) { // (any channel: a green light's red is none, or under it)
				atomicMax(glare_args.any, 1u);
			}
		}
	}
	meter_sum[me] = clamp(y, 0.0, 250.0);
	barrier();
	for (uint reach = uint(OPTICS_GROUP_X * OPTICS_GROUP_Y) / 2u; reach > 0u; reach /= 2u) {
		if (me < reach) {
			meter_sum[me] += meter_sum[me + reach];
		}
		barrier();
	}
	if (me == 0u) {
		int bx = (int(gl_WorkGroupID.x) * OPTICS_GROUP_X + params.left) / 120, by = (int(gl_WorkGroupID.y) * OPTICS_GROUP_Y + params.top) / 120;
		if (bx < METER_X && by < METER_Y) {
			atomicAdd(exposure_buffer.sums[by * METER_X + bx], uint(meter_sum[0] * 256.0 + 0.5));
		}
	}
}
#elif defined(OPTICS_EXPOSE_PASS)
// The exposure's step (Stage 90): the brightest block's mean light, the target it and the room's level ask, a step
// toward it; the pixels shown again where it has moved by more than half a per cent; the sums cleared for the next frame
void main() {
#ifdef OPTICS_COLD_PROBE
	if (gl_GlobalInvocationID.z == uint(OPTICS_COLD_PROBE) + 7u) { // (Stage 136: LAB_COMPILE_COLD's, never so: a source the device's cache has not)
		return;
	}
#endif
	// (Stage 495) how many pixels wait or are coloured again for a change of their content, kept from frame to frame: the
	// most of this frame's count and seven eighths of what was kept. The colouring's stride is by it (colour_stride): a
	// lab that steps one frame in a few leaves the frames between with none changed, and a stride by the last frame's
	// count alone would colour every pixel at each step.
	ask_buffer.total[11] = max(ask_buffer.total[10 - params.parity], ask_buffer.total[11] - ask_buffer.total[11] / 8u);
	// (Stage 518) and so the pixels whose own record's rays moved: a hand moves one frame in two of a 120 Hz display's, so
	// the last frame's count was none at every move, and a whole bench (a reflection may meet the vessel carried: 69,000
	// pixels) was traced again in one frame
	ask_buffer.total[12] = max(ask_buffer.total[8 - params.parity], ask_buffer.total[12] - ask_buffer.total[12] / 8u);
	ask_buffer.total[15] = max(ask_buffer.total[14 - params.parity], ask_buffer.total[15] - ask_buffer.total[15] / 8u); // (Stage 583: and of them, those over another)
	for (int k = 0; k < METER_X * METER_Y; ++k) {
		exposure_buffer.sums[k] = 0u;
	}
	float t = exposure_target(params.level); // (Stage 1222: the room's light alone, not the meter's brightest block)
	float e = exposure_step(exposure_buffer.e > 0.0 ? exposure_buffer.e : 1.0, t, params.dt);
	exposure_buffer.e = e;
	exposure_buffer.target = t;
	float shown = exposure_buffer.shown_e > 0.0 ? exposure_buffer.shown_e : 1.0;
	if (abs(log(e / shown)) > 0.005) {
		exposure_buffer.shown_e = e;
		exposure_buffer.reshow = 1u;
	} else {
		exposure_buffer.shown_e = shown;
		exposure_buffer.reshow = 0u;
	}
	// (Stage 549) what an open panel hides is not shown again as the exposure moves: the exposure it was shown at is kept
	// from the panel's opening (params.left: one is open), and where it has gone, or the view has carried its place into
	// sight (params.top), and the exposure moved meanwhile, every pixel is shown again
	float hidden = exposure_buffer.hidden_e;
	if (params.top != 0 && hidden > 0.0 && abs(log(exposure_buffer.shown_e / hidden)) > 0.005) {
		exposure_buffer.reshow = 1u;
	}
	exposure_buffer.hidden_e = params.left == 0 ? 0.0 : hidden > 0.0 && params.top == 0 ? hidden : exposure_buffer.shown_e;
}
#elif defined(OPTICS_GLARE_PASS)
// (Stage 1332, GAME_SPEC §12.5) The eye's glare, a step of it over each pixel of a level (params.rect): mode 0, the light
// past the display's white of each pixel (its own light at the exposure it is shown at, as the meter reads it: the wall's
// none, past the white of the room it is never; while the view moves, params.listed, its anchor's state where the
// resample carries it from); 5 armed (each level's groups, none if nothing was past the white: the steps after are
// dispatched by them); 1 a level's means, 2 across, 3 down (its veil); 4 the finest's veil, and the picture shown with
// it into what the screen shows (as the passes showed it, if nothing was past the white)
void main() {
#ifdef OPTICS_COLD_PROBE
	if (gl_GlobalInvocationID.z == uint(OPTICS_COLD_PROBE) + 7u) { // (Stage 136: LAB_COMPILE_COLD's, never so: a source the device's cache has not)
		return;
	}
#endif
	int x = int(gl_GlobalInvocationID.x);
	int y = int(gl_GlobalInvocationID.y);
	int l = params.rect;
	if (x >= glare_w(l) || y >= glare_h(l)) {
		return;
	}
	if (params.mode == 0) {
		ivec2 at = ivec2(x, y);
		vec2 p = vec2(float(x) + 0.5, float(y) + 0.5);
		vec3 c = vec3(0.0);
		bool still = !(p.x >= params.room.x && p.x < params.room.z && p.y >= params.room.y && p.y < params.room.w);
		if (params.listed != 0 && !still) {
			vec3 a = anchor_place(p, params.view_now, params.view_from);
			if (anchor_covers(a, params.room)) {
				PixelState s = anchor_state(p, params.view_now, params.view_from, 0.0);
				c = vec3(s.hist.x + s.prox.x, s.hist.y + s.prox.y, s.hist.z + s.prox.z);
			}
		} else if (!in_panels(p)) {
			vec4 k = imageLoad(key_image, at);
			if (!shows_wall(k) && k.x != -3.0) {
				vec4 hst = imageLoad(hist_image, at), prx = imageLoad(prox_image, at);
				c = vec3(hst.x + prx.x, hst.y + prx.y, hst.z + prx.z);
			}
		}
		vec3 e = glare_excess(c * display_exposure());
		glare_set(y * glare_w(0) + x, e);
		if (max(e.x, max(e.y, e.z)) > 0.0 && glare_args.any == 0u) { // (any channel: a green light's red is none, or under it)
			atomicMax(glare_args.any, 1u);
		}
	} else if (params.mode == 5) {
		// (one invocation) armed: the steps' groups this frame, none if nothing was past the white
		if (x == 0 && y == 0) {
			uint on = glare_args.any;
			glare_args.on = on;
			glare_args.any = 0u;
			for (int k = 0; k < 12; k++) {
				uint gx = uint((glare_w(k) + OPTICS_GROUP_X - 1) / OPTICS_GROUP_X);
				uint gy = uint((glare_h(k) + OPTICS_GROUP_Y - 1) / OPTICS_GROUP_Y);
				glare_args.groups[k] = on != 0u && k < glare_levels() ? uvec4(gx, gy, 1u, 0u) : uvec4(0u, 0u, 0u, 0u);
			}
		}
	} else if (params.mode == 1) {
		glare_down(l, x, y);
	} else if (params.mode == 2) {
		glare_across(l, x, y);
	} else if (params.mode == 3) {
		glare_upward(l, x, y);
	} else {
		ivec2 at = ivec2(x, y);
		if (glare_args.on == 0u) {
			imageStore(seen_image, at, imageLoad(shown_image, at)); // (nothing past the white: the picture as the passes showed it)
			return;
		}
		vec3 veil = glare_veil(x, y);
		if (params.apart != 0) {
			glare_set(glare_u(glare_levels()) + y * glare_w(0) + x, veil); // (LAB_GLARE_PROBE: the veil kept, past the pyramid, to be read back)
		}
		imageStore(seen_image, at, glare_shown(imageLoad(shown_image, at), glare_get(y * glare_w(0) + x), veil));
	}
}
#elif defined(OPTICS_RESAMPLE_PASS)
// A view's change (Stage 42): what each pixel shows, carried from the anchor's pixels to the view now (mode 0, while
// the view moves); and at rest (mode 1), its state too, its content key's shape parts no longer its. (Stage 330) Mode
// 2, as the view starts to move: the anchor's part of the room folded into the room's picture at 1x (whole_seen).
// (Stage 578) Mode 3, a body's carry: over the part of the screen the bodies that moved straight reach, each pixel one of
// them bends takes the state of the pixel it came from (below).

// (Stage 330) what the room's picture at 1x shows at a place of it (linear), and whether every pixel it reads there
// was seen (1: folded from some view; 0: none has shown it yet)
vec4 whole_shown(vec3 a) {
	vec3 c = vec3(0.0);
	float seen = 1.0;
	for (int k = 0; k < 16; k++) {
		if (k >= anchor_samples(a)) {
			break;
		}
		vec3 at = anchor_sample(a, k);
		vec4 v = anchor_vec(4, int(at.x), int(at.y));
		c = c + vec3(v.x, v.y, v.z) * at.z;
		seen = at.z > 0.0 ? min(seen, v.w) : seen;
	}
	return vec4(c, seen);
}

// (Stage 1085, GAME_SPEC §12.3) whether every pixel the anchor shows a place of the room with had been traced: one no
// pass has reached yet shows black (no estimate), and folded as seen it is shown at the view's next jump to 1x as a
// body's picture (a black bar across the bench, for a frame)
bool anchor_traced(vec3 a) {
	for (int k = 0; k < 16; k++) {
		if (k >= anchor_samples(a)) {
			break;
		}
		vec3 at = anchor_sample(a, k);
		if (at.z > 0.0 && anchor_vec(0, int(at.x), int(at.y)).w < 1.0) {
			return false;
		}
	}
	return true;
}

// (Stage 621, GAME_SPEC §12.3 "A view's change resamples the settled pixels") the bare room at a place of the room's
// picture at 1x (linear; `l` as anchor_place gives it for the view at 1x, its z the span there of a pixel of the view
// now): the scene's table of the room at 1x with the bench's plate (the first of the wall's tiles, Ui's fixed_room:
// params.listed its directory), read over the place's box as the screen's pass reads the wall. Its edges are the room's
// at 1x, so a view in motion shows it where it stands at any zoom: its ruling and the bench's plate. (Not zoomed, the
// scene's own table is the room at 1x.)
vec3 room_at(vec3 l) {
	wall_base = params.listed >= 0 ? params.listed + int(wall_vec(params.listed).x) : 0;
	vec3 c;
	if (scene_vec(4).w > 0.5) {
		vec4 v = infrared_shown(1.0);
		c = vec3(anchor_linear(v.x), anchor_linear(v.y), anchor_linear(v.z));
	} else {
		float h = 0.5 * max(l.z, 1.0e-3);
		c = vec3(min(display_exposure() * wall_box(vec4(l.x - h, l.x + h, l.y - h, l.y + h)), 1.0));
	}
	wall_base = 0;
	return c;
}
// (Stage 621) whether the room's picture at 1x about a place shows the bare room alone: each of its pixels read there as
// the room shows that pixel (to the eye: seen_apart), none a body a view has shown
bool whole_bare(vec3 l) {
	for (int k = 0; k < 16; k++) {
		if (k >= anchor_samples(l)) {
			break;
		}
		vec3 at = anchor_sample(l, k);
		vec4 v = anchor_vec(4, int(at.x), int(at.y));
		vec3 r = room_at(vec3(at.x + 0.5, at.y + 0.5, 1.0));
		if (seen_apart(vec3(encode1(v.x), encode1(v.y), encode1(v.z)), vec3(encode1(r.x), encode1(r.y), encode1(r.z)))) {
			return false;
		}
	}
	return true;
}

void main() {
#ifdef OPTICS_COLD_PROBE
	if (gl_GlobalInvocationID.z == uint(OPTICS_COLD_PROBE) + 7u) { // (Stage 136: LAB_COMPILE_COLD's, never so: a source the device's cache has not)
		return;
	}
#endif
	ivec2 at = ivec2(gl_GlobalInvocationID.xy) + ivec2(params.left, params.top);
	if (at.x >= params.right || at.y >= params.bottom || at.x < 0 || at.y < 0 || at.x >= imageSize(shown_image).x || at.y >= imageSize(shown_image).y) {
		return;
	}
	vec2 p = vec2(float(at.x) + 0.5, float(at.y) + 0.5);
	// (Stage 290) past the view's part of the screen (the panels, the top bar) a pixel stays where it is: the view
	// carries only its own
	bool still = !(p.x >= params.room.x && p.x < params.room.z && p.y >= params.room.y && p.y < params.room.w);
	if (params.mode == 4) {
		// (Stage 583, GAME_SPEC §12.3 "What moves is shown where it is": over another) Mode 4, after a frame's tracing, over
		// what the frame's carries reached: a carried pixel over another whose picture changed (CARRIED_APART) and whose turn
		// it was not takes the picture of the nearest pixel traced this frame that looks through what it does (its key's
		// content part the same: the same bodies), as its own until its turn: pixelated where it was torn
		vec4 k = imageLoad(key_image, at);
		if (k.x != CARRIED || k.w != CARRIED_APART) {
			return;
		}
		for (int r = 1; r <= 2; r++) {
			ivec2 best = ivec2(-1);
			float near = 1.0e9;
			for (int dy = -r; dy <= r; dy++) {
				for (int dx = -r; dx <= r; dx++) {
					if (max(abs(dx), abs(dy)) != r) {
						continue; // (the ring at r alone: the nearer ones were looked at)
					}
					ivec2 m = at + ivec2(dx, dy);
					if (m.x < params.left || m.y < params.top || m.x >= params.right || m.y >= params.bottom) {
						continue;
					}
					vec4 km = imageLoad(key_image, m);
					float d = float(dx * dx + dy * dy);
					if (km.x >= 0.0 && km.z == k.z && d < near) {
						near = d;
						best = m;
					}
				}
			}
			if (best.x >= 0) {
				imageStore(hist_image, at, imageLoad(hist_image, best));
				imageStore(prox_image, at, imageLoad(prox_image, best));
				imageStore(shown_image, at, imageLoad(shown_image, best));
				return;
			}
		}
		return;
	}
	if (params.mode == 2) {
		// (Stage 330) a pixel of the room at 1x that the anchor's view holds: what the anchor showed there, kept
		vec3 w = anchor_place(p, vec4(1.0, 0.0, 0.0, 0.0), params.view_from);
		if (!still && anchor_covers(w, params.room) && anchor_traced(w)) {
			vec3 c = anchor_shown(w, 3);
			imageStore(whole_seen, at, vec4(encode1(c.x), encode1(c.y), encode1(c.z), 1.0));
		}
		return;
	}
	vec4 now = still ? vec4(1.0, 0.0, 0.0, 0.0) : params.view_now;
	vec4 from = still ? vec4(1.0, 0.0, 0.0, 0.0) : params.view_from;
	// where the view's anchor holds the room, its pixels; beyond, what the room showed at 1x where a view has shown it,
	// else the bare wall (Stage 330)
	vec3 a = anchor_place(p, now, from);
	bool covered = still || anchor_covers(a, params.room);
	if (!still && params.mode != 3) {
		// (Stage 330) a pixel past the view is left as it is, its alpha too: where a panel shows only its own drawing
		// the pass's pixel is clear, and it stays clear (written opaque, it was black)
		vec3 c;
		if (covered) {
			c = anchor_shown(a, 3);
		} else {
			// (Stage 621) past it, the room's picture at 1x where a view has shown a body there; elsewhere the bare room drawn
			// at the view now (as sharp as the room is at 1x), never a part of the screen the view has not laid out
			vec3 l = anchor_place(p, now, vec4(1.0, 0.0, 0.0, 0.0));
			vec4 w = whole_shown(l);
			bool body = w.w > 0.5 && !whole_bare(l);
			c = body ? vec3(w.x, w.y, w.z) : room_at(l);
#ifdef OPTICS_RESAMPLE_TINT
			c = body ? c * vec3(1.0, 0.6, 0.6) : c * vec3(0.6, 0.6, 1.0);
#endif
		}
		imageStore(shown_image, at, vec4(encode1(c.x), encode1(c.y), encode1(c.z), 1.0));
	}
	if (params.mode == 0) {
		return;
	}
	// (Stage 578: the pixel's path found at one place for a view's rest and a body's carry, carry_at)
	bool bare = !near_any(p);
	vec3 takes = vec3(0.0);
	if (!bare) {
		takes = carry_at(p, 1.0, params.mode == 3);
		bare = carry_cover <= 0.0;
	}
	if (params.mode == 3) {
		// (Stage 578, GAME_SPEC §12.3 "What moves is shown where it is") Mode 3, a body's carry, over the part of the screen
		// the scene's carries reach (the anchor's images hold that part as it was, copied before this pass): a pixel a
		// carried body bends takes the state, and what was shown, of the pixel it came from; one such a body bent before,
		// which another bends now, starts again
		if (takes.z == 2.0) {
			imageStore(key_image, at, vec4(-1.0));
		}
		ivec2 came = ivec2(int(floor(takes.x)), int(floor(takes.y)));
		if (takes.z != 1.0 || came.x < params.left || came.y < params.top || came.x >= params.right || came.y >= params.bottom) {
			return;
		}
		PixelState was;
		was.hist = anchor_vec(0, came.x, came.y);
		was.prox = anchor_vec(1, came.x, came.y);
		was.aux = anchor_vec(2, came.x, came.y);
		// A body's pixel, by its state (this pass writes the keys it would read, carried_from): one a pass stepped is
		// stamped with its run, the wall's has no stamp (its state is cleared where it is shown); one a view's rest left has
		// its frames. The stamp goes with the state, so one carried is carried again before its turn comes.
		if (was.aux.w == 0.0 && !(was.aux.y > 0.0)) {
			return; // (the wall's, or never stepped: nothing of the body's to carry)
		}
		float waited = float(params.stamp) - floor(abs(was.aux.w));
		if (carry_reshaped > 0.0 && !carry_behind(waited)) {
			return; // (Stage 1429: reshaped, and stepped since its outline stood a pixel away: it goes on as it is)
		}
		PixelState s = carried_state(was, carry_key);
		s.aux.w = was.aux.w;
		// (Stage 583) one over another body whose carried picture is not the one that stood here: marked, for its turn and the
		// fill (a free move's pixels are not: O50 holds them as Stage 578 did)
		vec4 came_seen = imageLoad(anchor_seen, came);
		vec4 here_seen = imageLoad(anchor_seen, at);
		if (carry_reshaped > 0.0 || (carry_over && (OPTICS_URGENT_ALL != 0 || seen_apart(vec3(came_seen.x, came_seen.y, came_seen.z), vec3(here_seen.x, here_seen.y, here_seen.z))))) { // (Stage 1429: or reshaped)
			s.key.w = CARRIED_APART;
		}
		vec3 came_plain = vec3(came_seen.x, came_seen.y, came_seen.z);
		if (OPTICS_SLIP != 0 && carry_slipped(waited) && (seen_apart(came_plain, imageLoad(anchor_seen, came + ivec2(int(sign(carry_slip_to.x)), 0)).xyz) || seen_apart(came_plain, imageLoad(anchor_seen, came + ivec2(0, int(sign(carry_slip_to.y)))).xyz))) { // (an edge's: slip_edge)
			s.key.w = CARRIED_BEHIND; // (Stage 1759: slipped from its turned body: traced at once)
		}
		imageStore(hist_image, at, s.hist);
		imageStore(key_image, at, s.key);
		imageStore(prox_image, at, s.prox);
		imageStore(aux_image, at, s.aux);
		imageStore(anim_image, at, s.anim);
		imageStore(tap_image, at, s.tap);
		imageStore(shown_image, at, came_seen);
		return;
	}
	if (bare || !covered) {
		imageStore(key_image, at, vec4(-3.0)); // the wall, shown again from its table; or no anchor: it starts afresh
		return;
	}
	PixelState s = anchor_state(p, now, from, carry_key);
	imageStore(hist_image, at, s.hist);
	imageStore(key_image, at, s.key);
	imageStore(prox_image, at, s.prox);
	imageStore(aux_image, at, s.aux);
	imageStore(anim_image, at, s.anim);
	imageStore(tap_image, at, s.tap);
}
#elif defined(OPTICS_CORNER_PASS)
// The corners' pass (Stage 33): one invocation a corner of the lattice, over a rectangle's corners (its pixels'
// and one more across and down), before the pixels' passes read them.
void main() {
#ifdef OPTICS_COLD_PROBE
	if (gl_GlobalInvocationID.z == uint(OPTICS_COLD_PROBE) + 7u) { // (Stage 136: LAB_COMPILE_COLD's, never so: a source the device's cache has not)
		return;
	}
#endif
	ivec2 at = ivec2(gl_GlobalInvocationID.xy) + ivec2(params.left, params.top);
	if (at.x >= params.right || at.y >= params.bottom || at.x < 0 || at.y < 0 || at.x > 1920 || at.y > 1080) {
		return;
	}
	if ((params.plain & 2) != 0 && (rest_buffer.v[rest_at(at) + 2u] & REST_CORNERS) == 0u) {
		return; // (Stage 550) its tile's squares say what they said when it was last looked at: it was traced for what stands there
	}
	bubble_phase = -1.0; // (Stage 233: the corners are the mean scene's, as the pixels' steps)
	corner_step(vec2(float(at.x), float(at.y)));
}
#elif defined(OPTICS_CORRECTION_PASS)
// (Stage 221) a part of a band, put apart by the full pass: read as it would have been there (its pixel's path, its
// grating's way, the kept beam; its correction's ray, if it has one), its light by its weight written beside it
void main() {
#ifdef OPTICS_COLD_PROBE
	if (gl_GlobalInvocationID.z == uint(OPTICS_COLD_PROBE) + 7u) { // (Stage 136: LAB_COMPILE_COLD's, never so: a source the device's cache has not)
		return;
	}
#endif
	uint j = gl_WorkGroupID.x * uint(OPTICS_GROUP_X * OPTICS_GROUP_Y) + gl_LocalInvocationIndex;
	if (j >= min(job_buffer.args[LEFT_LIST].w, JOBS_MOST)) {
		return;
	}
	uint at = (LEFT_LIST * JOBS_MOST + j) * JOB_VECS;
	vec4 v0 = job_buffer.v[at];
	vec4 v1 = job_buffer.v[at + 1u];
	vec4 v2 = job_buffer.v[at + 2u];
	vec4 v3 = job_buffer.v[at + 3u];
	vec4 v5 = job_buffer.v[at + 5u];
	Path q = path_of(vec2(v3.x, v3.y), v3.z);
	bubbles_for(q); // (Stage 1681: where its pixel reads its bubbles, as its step did: a part is an invocation of its own)
	lattice_on = true; // (as in the full pass: its corners were traced before it)
	ray_way = int(v1.w);
	Beam b = kept_beam(beam_place(v2.w, v5.w));
	float light = beam_band(b, beam_flat(b), v1.y, v1.z, v0.z, v0.w, v5.x, v1.x, v5.y);
#ifdef OPTICS_TWICE_ASKED
	if ((OPTICS_TWICE_ASKED & 256) != 0) {
		// (Stage 253) LAB_TWICE's bit 256: each part's band read twice (the second kept only where it cannot be), for timing
		float t = beam_band(b, beam_flat(b), v1.y, v1.z, v0.z + float(shape_vec(0).x > 3.0e38), v0.w, v5.x, v1.x, v5.y);
		light = t == -7.0e30 ? t : light;
	}
#endif
	if (v5.z > 0.0) {
		correction_span = vec2(1.0e30, -1.0e30);
		flew_none();
		light = light + v5.z * beam_correction(b, q, vec2(v0.x, v0.y), v0.z, v0.w, v1.x, v1.y, v1.z);
		job_buffer.v[at + 5u] = vec4(correction_span.x, correction_span.y, v5.z, v5.w); // (Stage 248: its ray's rows, for the finishing pass)
		job_buffer.v[at] = flew_crossed(); // (Stage 518: and where it flew, in what this pass alone reads)
		job_buffer.v[at + 1u] = vec4(flew_pack(vec2(q.x, q.y)), 0.0, 0.0, 0.0);
	}
	float before = job_buffer.v[at + 4u].w;
	job_buffer.v[at + 4u] = vec4(light * v2.x, light * v2.y, light * v2.z, before);
}
#elif defined(OPTICS_FINISH_PASS)
// (Stage 221) a pixel whose corrections were traced apart: its estimate with what they brought taken into its history,
// as the full pass takes a pixel's, and shown
void main() {
#ifdef OPTICS_COLD_PROBE
	if (gl_GlobalInvocationID.z == uint(OPTICS_COLD_PROBE) + 7u) { // (Stage 136: LAB_COMPILE_COLD's, never so: a source the device's cache has not)
		return;
	}
#endif
	uint k = gl_WorkGroupID.x * uint(OPTICS_GROUP_X * OPTICS_GROUP_Y) + gl_LocalInvocationIndex;
	if (k >= min(job_buffer.args[2].w, PENDING_MOST)) {
		return;
	}
	uint at = 2u * JOBS_MOST * JOB_VECS + k * 2u;
	vec4 held = job_buffer.v[at];
	vec4 where = job_buffer.v[at + 1u];
	if (where.x < 0.0) {
		return; // (Stage 407: a lean step's that missed, its parts left: the full pass's own are another record)
	}
	vec3 brought = vec3(0.0);
	int job = int(where.z);
	for (int i = 0; i < 4096; i++) {
		if (job < 0) {
			break;
		}
		vec4 r = job_buffer.v[uint(job) * JOB_VECS + 4u];
		brought = brought + vec3(r.x, r.y, r.z);
		// (Stage 248) a correction's ray's rows taken into its beam's record (here: parts of one beam run side by side)
		vec4 v5 = job_buffer.v[uint(job) * JOB_VECS + 5u];
		int beam_at = beam_place(job_buffer.v[uint(job) * JOB_VECS + 2u].w, v5.w);
		if (v5.z > 0.0 && v5.y >= v5.x) {
			int kept_at = beam_at + 22;
			vec4 passed = kept_vec(kept_at);
			kept_put(kept_at, vec4(min(passed.x, v5.x), max(passed.y, v5.y), passed.z, passed.w));
		}
		if (v5.z > 0.0) {
			// (Stage 518) and where it flew
			flew_none();
			flew_take(job_buffer.v[uint(job) * JOB_VECS + 1u].x, job_buffer.v[uint(job) * JOB_VECS], vec2(0.0, 0.0));
			flew_kept(beam_at, vec2(0.0, 0.0)); // (both from the pixel)
		}
		job = int(r.w);
	}
	ivec2 px = ivec2(int(where.x), int(where.y));
	PixelState s;
	s.key = imageLoad(key_image, px);
	s.hist = imageLoad(hist_image, px);
	s.prox = imageLoad(prox_image, px);
	s.aux = imageLoad(aux_image, px);
	s.anim = imageLoad(anim_image, px); // (Stage 233: its two colours, as the full pass stored them; shown at the frame's phase)
	s.tap = imageLoad(tap_image, px);
	bubble_phase = -1.0;
	display_phase = params.phase;
	bubble_span = max(params.phase_step, 0.0); // (Stage 314)
	History h;
	h.d = vec3(s.hist.x, s.hist.y, s.hist.z);
	h.points = s.hist.w;
	h.noise = s.aux.x;
	h.frames = s.aux.y;
	h = history_take(h, vec3(s.prox.x, s.prox.y, s.prox.z), vec3(held.x, held.y, held.z) + to_linear_srgb(brought), held.w);
	s.hist = vec4(h.d.x, h.d.y, h.d.z, h.points);
	s.aux = vec4(h.noise, h.frames, s.aux.z, s.aux.w);
	imageStore(hist_image, px, s.hist);
	imageStore(aux_image, px, s.aux);
	// (what shown() reads of its path: where it is, that something covers it, no sensor's display: those are not put apart)
	Path q;
	q.x = float(px.x) + 0.5;
	q.y = float(px.y) + 0.5;
	q.size = 1.0;
	q.cover = 1.0;
	q.layers = 0; // (Stage 319: nor looks through flames alone: a beamed pixel's)
	q.relay = -1;
	relay_slot = -1;
	imageStore(shown_image, px, shown(q, s));
}
#elif defined(OPTICS_RELAY_PASS)
// (Stage 430) A sensor's display's pixel a beams' pass stepped in this run (stamped negative): its record's step (Stage
// 46), what it asks for added to the pixel's and to the rays' total, and shown, as the beams' pass did after its step.
// An invocation of its own: its globals as declared (relay_step reads nothing the pixel's step leaves in them: the
// CPU's fresh frames, which step it so, are the same bits); compiled with groups, as the CPU's frames read every scene
void main() {
#ifdef OPTICS_COLD_PROBE
	if (gl_GlobalInvocationID.z == uint(OPTICS_COLD_PROBE) + 7u) { // (Stage 136: LAB_COMPILE_COLD's, never so: a source the device's cache has not)
		return;
	}
#endif
	ivec2 at = ivec2(gl_GlobalInvocationID.xy) + ivec2(params.left, params.top);
	if (at.x >= params.right || at.y >= params.bottom || at.x < 0 || at.y < 0 || at.x >= imageSize(shown_image).x || at.y >= imageSize(shown_image).y) {
		return;
	}
	PixelState s;
	s.aux = imageLoad(aux_image, at);
	if (s.aux.w != -float(params.stamp)) {
		return;
	}
	bubble_phase = -1.0;
	display_phase = params.phase;
	bubble_moved = params.phase >= 0.0 && params.phase_step >= 0.0;
	bubble_span = max(params.phase_step, 0.0);
	vec2 p = vec2(float(at.x) + 0.5, float(at.y) + 0.5);
	Path q = path_of(p, 1.0);
	s.key = imageLoad(key_image, at);
	s.hist = imageLoad(hist_image, at);
	s.prox = imageLoad(prox_image, at);
	s.anim = imageLoad(anim_image, at);
	s.tap = imageLoad(tap_image, at);
	relay_slot = q.relay >= 0 ? relay_slot_at(q.relay, p) : -1;
	s.aux.z = s.aux.z + relay_step(q, p, params.frame);
	s.aux.w = float(params.stamp);
	imageStore(aux_image, at, s.aux);
	if (s.aux.z > 0.0) {
		atomicAdd(ask_buffer.total[3 - params.parity], uint(s.aux.z + 0.5));
	}
	imageStore(shown_image, at, shown(q, s));
}
#else
#ifdef OPTICS_LEAN_PASS
// (Stage 382) A pixel whose rectangle found no room in the pool of kept beams (a vessel seen close: the bath and the
// flask in it, 1.29 million pixels at six times, past the pool's 381,000) traces its beam at every step: at each step
// of the lab every one of them was stepped in full (576,073, a second's frame; Godot's fence timed out). Such pixels are
// stepped in turns, a stride of frames: as many of them a frame as the rays' budget holds beams (RAY_POINTS_A_BEAM
// points each), by how many there are (the host's count, total[6]); the rest wait for their turn as they are. Whether
// it is this pixel's turn.
// (Stage 464: whether it is the pixel's turn, one frame in `stride`, the frame each pixel's own)
bool turn_at(ivec2 at, uint stride, uint index) {
	uint turn = uint(at.x) * 1664525u + uint(at.y) * 1013904223u;
	turn = (turn ^ (turn >> 16u)) * 0x7feb352du;
	turn = turn ^ (turn >> 15u);
	return stride <= 1u || (turn + index) % stride == 0u;
}
bool turn_of(ivec2 at, uint stride) {
	return turn_at(at, stride, uint(params.frame));
}
bool unkept_turn(ivec2 at) {
	return turn_of(at, uint(ceil(float(ask_buffer.total[6]) / max(params.rays / RAY_POINTS_A_BEAM, 1.0))));
}
// (Stage 464) pixels whose own record's rays moved: at most MOVED_A_FRAME of them traced again a frame (some 2 ms of the
// full pass on the M3 Pro, 0.45 us each), by how many there were the frame before (the totals' fourth pair), and each
// at least one frame in MOVED_STRIDE_MOST: what one shows is at most three frames behind
const uint MOVED_STRIDE_MOST = 4u;
// (Stage 495: `after`, the stride of the colouring's turn the pixel has just had (1: none). Its turns here are counted
// among those: the two strides neither multiply nor fall out of step with each other)
bool moved_turn(ivec2 at, uint after, uint before) {
	uint stride = clamp((ask_buffer.total[12] + uint(MOVED_A_FRAME) - 1u) / uint(MOVED_A_FRAME), 1u, MOVED_STRIDE_MOST);
	// (Stage 518) and where the count kept says few, the first frame of many: past a frame's share of them, in turns
	stride = before >= uint(MOVED_A_FRAME) ? MOVED_STRIDE_MOST : stride;
	return after <= 1u ? turn_of(at, stride) : turn_at(at, (stride + after - 1u) / after, uint(params.frame) / after);
}
// (Stage 511) A view come to rest (a zoom, a pan): every pixel read by its own rays has its light carried from where it
// stood and no beam yet, and all of them were traced in the one frame (254,000 for the tubes come to 6x: 61 to 102 ms).
// They are traced in turns, ARRIVED_A_FRAME of them a frame by how many are left (the totals' fourth pair, with those
// whose rays moved): each shows the picture carried until its own turn, ARRIVED_STRIDE_MOST frames at the most a turn.
const uint ARRIVED_A_FRAME = 12288u;
const uint ARRIVED_STRIDE_MOST = 32u;
bool arrived(vec4 key) {
	return key.x == -2.0 && exposure_buffer.reshow == 0u; // (anchor_state's: no shape of its own yet)
}
bool arrived_turn(ivec2 at) {
	return turn_of(at, clamp((ask_buffer.total[7 + params.parity] + ARRIVED_A_FRAME - 1u) / ARRIVED_A_FRAME, 1u, ARRIVED_STRIDE_MOST));
}
// (Stage 201) a pixel left to the full pass, put in its list: the full pass is then run over the lists alone, its
// pixels packed (spread over the rectangles, nearly every group of them held one the full pass must step, and a
// group runs as long as its slowest). A rectangle past RECTS_MOST is the full pass's as ever, over all of it.
void lean_leave(ivec2 at) {
	// (Stage 407) the parts it put apart before it missed are left: its pending record emptied, the finishing pass passes
	// it by, and the full pass puts its own (as if the lean step had not run)
	if (pending_now >= 0) {
		job_buffer.v[2u * JOBS_MOST * JOB_VECS + uint(pending_now) * 2u + 1u] = vec4(-1.0, -1.0, -1.0, 0.0);
	}
	if (params.rect >= RECTS_MOST) {
		return;
	}
	uint i = atomicAdd(left_buffer.args[LEFT_LIST].w, 1u);
	if (i % uint(OPTICS_FULL_PER) == 0u) {
		atomicAdd(left_buffer.args[LEFT_LIST].x, uint(OPTICS_FULL_SPREAD));
	}
	left_buffer.e[LEFT_LIST == 0u ? i : LEFT_MOST - 1u - i] = uvec4(uint(at.x), uint(at.y), uint(kept_slot + 1), uint(params.rect));
}
#endif
#ifdef OPTICS_BEAM_PASS
void main() {
#else
// (Stage 550) what the screen's pass found a pixel to be, for its tile's rest (main, below): whether the screen's pass is to
// look at it again next frame whatever its squares say (it shimmers, its bubbles are drawn, it has its own step to take);
// whether the beams' passes have something to do for it this frame; whether it is bare wall the air may move; and what it asks while it waits
bool rest_walk = false;
bool rest_beams = false;
bool rest_bare = false;
// (and the wall about its tile as far as the air bends: the one light each row of it shows there, -1 where it shows more; a
// pixel with one light all about it shows the same however the air moves: nothing shimmers there)
const int REST_ROWS = 128;
shared float rest_rows[REST_ROWS];
int rest_reach = -1; // (how far that is, whole pixels; -1: not looked up)
bool rest_even(ivec2 at) {
	if (rest_reach < 0) {
		return false;
	}
	int y = at.y - at.y / OPTICS_GROUP_Y * OPTICS_GROUP_Y;
	float light = rest_rows[y + rest_reach];
	for (int k = 0; k <= 2 * rest_reach && light >= 0.0; k++) {
		light = rest_rows[y + k] == light ? light : -1.0;
	}
	return light >= 0.0;
}
float rest_asks = 0.0;
// whether a beamed pixel waits its turn as it is: its content as it was, no batch come since its last step, no display's
// (step_idle's, but for the turn: its tile's)
bool rest_waits(Path q, PixelState s) {
	return q.relay < 0 && s.aux.z > 0.0 && s.aux.w >= 0.0 && fract(s.aux.w) == 0.0 && s.key.x == q.key.x && s.key.y == q.key.y && s.key.z == q.key.z && s.key.w == q.key.w;
}
void pixel_main() {
#endif
#ifdef OPTICS_COLD_PROBE
	if (gl_GlobalInvocationID.z == uint(OPTICS_COLD_PROBE) + 7u) { // (Stage 136: LAB_COMPILE_COLD's, never so: a source the device's cache has not)
		return;
	}
#endif
	// (Stage 495) a rectangle's groups lie on the screen's tiles (BATCH_TILE, a group's own size), from the tile its corner
	// is in: a tile's turn (a batch's, a colouring's) is then a group's, whole, and a group with no turn costs nothing
	ivec2 at = ivec2(gl_GlobalInvocationID.xy) + ivec2(params.left - params.left % OPTICS_GROUP_X, params.top - params.top % OPTICS_GROUP_Y);
	// (Stage 233) a pixel is stepped in the mean scene; its bubbles are drawn as it is shown, at the frame's phase
	bubble_phase = -1.0;
	display_phase = params.phase;
	bubble_moved = params.phase >= 0.0 && params.phase_step >= 0.0;
	bubble_span = max(params.phase_step, 0.0); // (Stage 314)
	int rect_now = params.rect;
	int listed_slot = -1;
#ifdef OPTICS_BEAM_PASS
	if (params.listed != 0) {
		// (Stage 201) a pixel the lean pass left, from its list: where it is, its record, its rectangle
		// (Stage 221: LAB_FULL_SPREAD, a group in every OPTICS_FULL_SPREAD, the rest empty: where on the GPU's
		// cores the working groups run, for timing)
		if (gl_WorkGroupID.x % uint(OPTICS_FULL_SPREAD) != 0u) {
			return;
		}
		uint group = gl_WorkGroupID.x / uint(OPTICS_FULL_SPREAD);
		// (Stage 407: LAB_FULL_PER=k, a group's first k entries of the list, its other lanes empty, for timing)
		if (gl_LocalInvocationIndex >= uint(OPTICS_FULL_PER)) {
			return;
		}
		uint i = group * uint(OPTICS_FULL_PER) + gl_LocalInvocationIndex;
#ifdef OPTICS_FULL_DEAL_ASKED
		// (Stage 221) LAB_FULL_DEAL: the list dealt to the groups as cards, entry e to group e % G, so neighbours (a
		// rim's, alike in cost) are in different groups, for timing
		uint dealt = (left_buffer.args[LEFT_LIST].w + uint(OPTICS_GROUP_X * OPTICS_GROUP_Y) - 1u) / uint(OPTICS_GROUP_X * OPTICS_GROUP_Y);
		if (group >= dealt) {
			return;
		}
		i = gl_LocalInvocationIndex * dealt + group;
#endif
		if (i >= left_buffer.args[LEFT_LIST].w) {
			return;
		}
#ifdef OPTICS_FULL_SAME_ASKED
		// (Stage 221) LAB_FULL_SAME=k: k groups, each stepping the list's first group's pixels, for timing alone
		// (whether groups of the same work run side by side: the picture is not held)
		if (group >= uint(OPTICS_FULL_SAME_ASKED)) {
			return;
		}
		group = 0u;
		i = gl_LocalInvocationIndex;
		if (i >= left_buffer.args[LEFT_LIST].w) {
			return;
		}
#endif
#ifdef OPTICS_FULL_GROUPS_ASKED
		if (group >= uint(OPTICS_FULL_GROUPS_ASKED)) {
			return; // (Stage 221) LAB_FULL_GROUPS: the lists' first groups alone, for timing (the picture is not held)
		}
#endif
		uvec4 e = left_buffer.e[LEFT_LIST == 0u ? i : LEFT_MOST - 1u - i];
		at = ivec2(e.xy);
		listed_slot = int(e.z) - 1;
		rect_now = int(e.w);
	} else
#endif
	if (at.x >= params.right || at.y >= params.bottom || at.x < params.left || at.y < params.top || at.x >= imageSize(shown_image).x || at.y >= imageSize(shown_image).y) {
		return;
	}
#ifdef OPTICS_LEAN_PASS
	if ((params.plain & 2) != 0 && (rest_buffer.v[rest_at(at) + 2u] & REST_LEAN) != 0u) {
		return; // (Stage 550) its tile rests: nothing to do in it, or all of it waits; what it asks is asked by the screen's pass
	}
#endif
	vec2 p = vec2(float(at.x) + 0.5, float(at.y) + 0.5);
#ifdef OPTICS_BEAM_PASS
	if (!near_any(p)) {
		return;
	}
	Path q = path_of(p, 1.0);
#ifdef OPTICS_TWICE_ASKED
	if ((OPTICS_TWICE_ASKED & 8) != 0) {
		// (Stage 253) LAB_TWICE's bit 8: the pixel's path found twice (the second kept only where it cannot be), for timing
		Path t = path_of(p + vec2(float(shape_vec(0).x > 3.0e38)), 1.0);
		if (t.cover == -7.0e30) {
			q = t;
		}
	}
#endif
	if (q.cover <= 0.0) {
		return;
	}
#else
	// no body here: the wall drawn there, written once for each wall (its state holds the wall's tag)
	Path q;
	bool bare = !near_any(p);
	if (!bare) {
		q = path_of(p, 1.0);
		bare = q.cover <= 0.0;
	}
#ifndef OPTICS_NO_SHIMMER
	rest_bare = bare && !in_panels(p) && !beyond_view(p) && !rest_even(at);
	if ((params.plain & 2) != 0 ? rest_bare && shimmer_any(p) : bare && shimmer_any(p)) {
		rest_walk = true;
		// (Stage 319) the wall past a flame's shimmer: shown again every frame, keyed apart from the wall's own (so
		// once nothing shimmers there it is shown again as the wall)
		imageStore(shown_image, at, wall_seen(p, 1.0));
		vec4 wall = wall_key();
		imageStore(key_image, at, vec4(wall.x, wall.y, wall.z, -3.0));
		imageStore(aux_image, at, vec4(0.0));
		imageStore(hist_image, at, vec4(0.0)); // (Stage 1751) no light of a body left where the wall is shown: the anchor
		imageStore(prox_image, at, vec4(0.0)); // takes it whole, and the glare reads it while the view moves
		return;
	}
#endif
	if (bare) {
		vec4 wall = wall_key();
		if (imageLoad(key_image, at) != wall || exposure_buffer.reshow != 0u) { // (Stage 90: or shown again at a new exposure)
			imageStore(shown_image, at, wall_shown(p, 1.0));
			imageStore(key_image, at, wall);
			imageStore(aux_image, at, vec4(0.0));
			imageStore(hist_image, at, vec4(0.0)); // (Stage 1751, as the shimmer's)
			imageStore(prox_image, at, vec4(0.0));
		}
		return;
	}
#endif
	PixelState s;
	s.key = imageLoad(key_image, at);
	s.aux = imageLoad(aux_image, at);
#ifdef OPTICS_LEAN_PASS
	// (Stage 518) what its rays may reach moved, and nowhere they flew: it goes on as it was, under the key of now
	if (q.key.w != s.key.w && exposure_buffer.reshow == 0u) {
		int record = kept_record(at);
		kept_slot = record < 0 ? -1 : record * (1 + KEPT_MOST * KEPT_BEAM);
		vec4 stood = key_stood(q, s.key);
		if (stood.w != s.key.w) {
			s.key = stood;
			imageStore(key_image, at, s.key);
		}
	}
#endif
	if (done(q, s.key, s.aux)) {
		// settled: what it shows stands, unless it was cleared while nothing covered it (a flame gone and lit
		// again as it was, a vessel moved away and back): then it is shown again from its history. (Stage 233) One
		// that looks through bubbles is shown again by the screen's pass while the phase moves: its two colours.
		s.anim = imageLoad(anim_image, at);
#ifdef OPTICS_BEAM_PASS
		bool bubbles_moved = false;
#else
		bool bubbles_moved = bubble_moved && s.anim.w > 0.5;
		rest_walk = s.anim.w > 0.5;
#endif
		if (imageLoad(shown_image, at).w < 0.5 || exposure_buffer.reshow != 0u || bubbles_moved) { // (Stage 90: or at a new exposure)
			s.hist = imageLoad(hist_image, at);
			s.prox = imageLoad(prox_image, at);
			s.tap = imageLoad(tap_image, at);
			relay_slot = q.relay >= 0 ? relay_slot_at(q.relay, p) : -1;
			imageStore(shown_image, at, shown(q, s));
		}
		return;
	}
	// whose pixel it is (asked only of a pixel with something still to do)
#ifndef OPTICS_BEAM_PASS
	rest_walk = true;
#endif
#ifdef OPTICS_BEAM_PASS
	if (!beamed(q)) {
		return;
	}
#else
	if (beamed(q) && (params.plain & 1) == 0) {
		rest_walk = imageLoad(anim_image, at).w > 0.5;
		rest_beams = !rest_waits(q, s) || (rest_walk && bubble_moved); // (one that waits with its bubbles drawn anew: the lean pass draws it)
		rest_asks = rest_beams ? 0.0 : s.aux.z;
		return; // the beams' own pass reads it (Stage 197: unless it is still compiling: then this pass, plainer)
	}
#endif
#ifdef OPTICS_BEAM_PASS
	// a pixel within two bodies' rectangles is stepped in the first's pass alone (Stage 33): once a frame, as a
	// pixel is (its state says in which run of the passes it was last stepped)
	// (Stage 495: and a half more where its step spent points, below)
	if (floor(abs(s.aux.w)) == float(params.stamp)) { // (Stage 430: negative, a display's, its record's step still to come)
		return;
	}
	// (Stage 96) which is the first is where the pixel is, not which pass came to it: the rectangles' passes then
	// read nothing of one another's, and run with no barrier between them (a tube is a rectangle a footprint: tens)
	for (int k = 0; k < rect_now && k < RECTS_MOST; k++) {
		ivec4 r = rect_buffer.v[k];
		if (at.x >= r.x && at.x < r.z && at.y >= r.y && at.y < r.w) {
			return;
		}
	}
#endif
	s.hist = imageLoad(hist_image, at);
	s.prox = imageLoad(prox_image, at);
	s.anim = imageLoad(anim_image, at);
	s.tap = imageLoad(tap_image, at);
#ifdef OPTICS_BEAM_PASS
	// (the rays' own budget, Stage 33: their asks are summed apart, in the totals' second pair; and the beams
	// traced last frame are counted against it, in the third: while a thing moves, what is settling waits)
	// (Stage 495) and less what the pixels coloured again in turns take of it (colour_points: three quarters at most)
	float colouring = OPTICS_COLOUR_TURNS != 0 ? colour_points(float(ask_buffer.total[11]), params.rays) : 0.0;
	float scale = budget_scale(float(ask_buffer.total[2 + params.parity]), max(params.rays - RAY_POINTS_A_BEAM * float(ask_buffer.total[4 + params.parity]) - colouring, 0.0), 1.0);
#else
	float scale = budget_scale(float(ask_buffer.total[params.parity]), params.budget, params.pixels);
#endif
#ifdef OPTICS_BEAM_PASS
	lattice_on = true; // its corners were traced by the pass before this one
	// its record (Stage 33), if its tile has room in the pool (Stage 511: by where it is, not by its rectangle)
	if (params.listed != 0) {
		kept_slot = listed_slot;
	} else {
		int record = kept_record(at);
		kept_slot = record < 0 ? -1 : record * (1 + KEPT_MOST * KEPT_BEAM);
	}
#endif
	bool waits = false; // (Stage 495: the pixel is not stepped this frame)
#ifdef OPTICS_BEAM_PASS
#if OPTICS_GROUP_X != BATCH_TILE_X || OPTICS_GROUP_Y != BATCH_TILE_Y
#error a group of the beams' passes is a tile of the turns (BATCH_TILE)
#endif
	// (Stage 495, GAME_SPEC §12.3 "A frame's work under one budget") A step that would leave the pixel as it is, is not
	// taken: its content as it was, what it asks under a batch at the budget's scale, the frame not its tile's turn
	// (step_idle), and no batch come since its last step (its stamp whole: one whose step spent points is stamped a half
	// more, and is stepped once again for what it asks now). What it asks is still asked. Seen close, most of a vessel's
	// pixels wait so for their corrections, and each was stepped at every frame to find that out. One that looks through
	// bubbles is shown again at the frame's phase (`waits`: not stepped, shown as it is at the main's end: one place
	// where a pixel is shown, for a place is a copy of all it calls).
	if (OPTICS_IDLE_SKIP != 0 && q.relay < 0 && exposure_buffer.reshow == 0u && fract(abs(s.aux.w)) == 0.0 && step_idle(q, s.key, s.aux, p, params.frame, scale)) {
		atomicAdd(ask_buffer.total[3 - params.parity], uint(s.aux.z + 0.5));
		if (!(bubble_moved && s.anim.w > 0.5)) {
			return;
		}
		waits = true;
	}
#endif
#ifdef OPTICS_LEAN_PASS
	// (Stage 201) the lean pass: a sensor's display traces its own (the full pass's); a step that missed is left to the
	// full pass, which steps the pixel as if this had not run (nothing of it stored)
	if (q.relay >= 0) {
		lean_leave(at);
		return;
	}
	// (Stage 382) one with no kept record: its lean step can only miss (its beam is traced), so it is not taken; on its
	// turn it is left to the full pass at once, else it waits as it is (unkept_turn)
	if (!waits && kept_slot < 0 && params.rect < RECTS_MOST) {
		if (unkept_turn(at)) {
			lean_leave(at);
		}
		return;
	}
	lean_missed = false;
	// (Stage 511) one a view come to rest carried: its beam is to be traced, so its lean step is not taken; on its turn
	// it is left to the full pass, else it waits as the picture carried
	if (!waits && OPTICS_ARRIVED_TURNS != 0 && params.rect < RECTS_MOST && arrived(s.key)) {
		atomicAdd(ask_buffer.total[8 - params.parity], 1u);
		if (arrived_turn(at)) {
			lean_leave(at);
		}
		return;
	}
	// (Stage 464) a history going on as it was: not one started again (its key cleared) nor shown again at a new exposure
	// (Stage 665: nor one an opaque thing has just uncovered, ENDED_KEY: what it shows is the thing's, so it waits for no turn)
	bool going_on = s.key.x != -1.0 && s.key.x > ENDED_KEY && exposure_buffer.reshow == 0u;
	// (Stage 495) One whose content changed while its kept record is its own for the shape it looks through (a liquid's
	// colour, a bath's temperature at each step of the lab: its rays as they were) is coloured again on its tile's turn,
	// the stride by how many there have been (the totals' fifth pair, and the count kept of them: the exposure's pass)
	// under the rays' budget (colour_stride:
	// a power of two, eight at most); the rest wait as they are, what they show at most seven frames behind, their
	// bubbles drawn at the frame's phase. Measured: 60 ns a pixel coloured, a hundredth of it one that waits with its
	// whole group (the tubes in their bath seen six times closer: 237,000 a frame).
	uint colour_every = 1u;
	int waits_for = !waits && going_on && (OPTICS_COLOUR_TURNS != 0 || OPTICS_MOVED_TURNS > 1) ? record_waits(q, s.key) : 0;
	// (Stage 537) One whose own record holds no more is traced again on its tile's turn, found before its lean step, which
	// could only miss (345,000 of a beaker's seen sixteen times closer, stepped at every frame to be told to wait: 9 ms of
	// them); the stride by how many there are (moved_stride), as the colouring's a power of two and eight at most. The rest
	// wait as they are, their bubbles drawn at the frame's phase.
	bool moved_told = false;
	if (OPTICS_MOVED_TURNS > 1 && waits_for == 2) {
		// (Stage 583) one that looks through a carried vessel and another that stood, its carried picture not the one that
		// stood at its place: among its own, by their count (the totals' last pair and the count kept of them, the
		// exposure's pass)
		bool slipped = OPTICS_URGENT_TURNS != 0 && s.key.w == CARRIED_BEHIND; // (Stage 1759: slipped from its turned body)
		bool urgent = slipped || (OPTICS_URGENT_TURNS != 0 && s.key.w == CARRIED_APART && (carried_over_another(q) || carried_reshaped(q))); // (Stage 1429: or reshaped)
		uint before = atomicAdd(ask_buffer.total[slipped ? 17 - params.parity : urgent ? 14 - params.parity : 8 - params.parity], 1u); // (Stage 1759: one slipped by its own count, the totals' ninth pair)
		moved_told = true;
		// (Stage 1429) one behind its reshaped body: traced at once (a neighbour's picture through a lens that grew is what
		// stood here before)
		float stride = urgent && carried_reshaped(q) ? 1.0 : slipped ? slipped_stride(float(before)) : urgent ? urgent_stride(float(ask_buffer.total[15]), float(before)) : moved_stride(float(ask_buffer.total[12]), float(before));
		if (!(urgent && !slipped && OPTICS_URGENT_TURNS == 2 ? interleaved_turn(at.x, at.y, params.frame, stride) : colour_turn(p, params.frame, stride))) { // (Stage 1759: a slipped one on its tile's turn, as the moved one it was)
			if (!(bubble_moved && s.anim.w > 0.5)) {
				return;
			}
			waits = true;
		} else if (params.rect < RECTS_MOST) {
			lean_leave(at); // (its beam is to be traced, as an arrived one's)
			return;
		}
	}
	if (OPTICS_COLOUR_TURNS != 0 && waits_for == 1) {
		uint before = atomicAdd(ask_buffer.total[10 - params.parity], 1u);
		colour_every = uint(OPTICS_FIRST_TURNS != 0 ? colour_stride_past(float(ask_buffer.total[11]), params.rays, float(before)) : colour_stride(float(ask_buffer.total[11]), params.rays));
		if (!colour_turn(p, params.frame, float(colour_every))) {
			if (!(bubble_moved && s.anim.w > 0.5)) {
				return;
			}
			waits = true;
		}
	}
#endif
	if (!waits) {
#ifdef OPTICS_CORRECTIONS_APART
	pixel_at = at;
#endif
	s = step_pixel(q, s, p, params.frame, scale);
#if defined(OPTICS_COUNT_ASKED) && defined(OPTICS_CORRECTIONS_APART)
	// (Stage 221) LAB_COUNT: the full pass's band parts and steps, summed and the most of a pixel's (in the jobs' fourth args;
	// Stage 407: a lean step's where it did not miss)
#ifdef OPTICS_LEAN_PASS
	if (!lean_missed) {
#else
	{
#endif
		atomicAdd(job_buffer.args[3].x, uint(count_parts));
		atomicMax(job_buffer.args[3].y, uint(count_parts));
		atomicAdd(job_buffer.args[3].z, uint(count_steps));
		atomicMax(job_buffer.args[3].w, uint(count_steps));
	}
#endif
#ifdef OPTICS_LEAN_PASS
	// (Stage 464) one whose own record no longer holds (what its rays found moved: the freezing point's ice heaps growing
	// a fifth of a pixel a frame, their solution's index with its temperature, under 15,000 pixels) traces its beam
	// again: such pixels are stepped in turns (moved_turn), as those with no record are (unkept_turn); the rest wait as
	// they are, what they show a frame or a few behind. The rays' budget does not set their share: the governor held it
	// at its ceiling, its cuts to half buying nothing (Stage 464's A/B). Not a history starting again, a new exposure, a
	// pixel newly covered (its record another's) nor a sensor's display: those are stepped at once.
	if (OPTICS_MOVED_TURNS != 0 && lean_missed && record_moved && going_on && !moved_told) { // (Stage 537: found by the step alone: a branch's light)
		uint before = atomicAdd(ask_buffer.total[8 - params.parity], 1u);
		if (!moved_turn(at, colour_every, before)) {
			if (pending_now >= 0) {
				job_buffer.v[2u * JOBS_MOST * JOB_VECS + uint(pending_now) * 2u + 1u] = vec4(-1.0, -1.0, -1.0, 0.0);
			}
			return;
		}
	}
	if (lean_missed) {
		lean_leave(at);
		return;
	}
#endif
	// a sensor's display: its record's step (Stage 46), what it asks for added to the pixel's
#ifdef OPTICS_BEAM_PASS
	// (Stage 430) in the beams' passes its record's step is the relay pass's, after them, an invocation of its own (no
	// copy of the tracer here for it: half the full pass's cold compile): the pixel stored stamped negative, stepped and
	// waiting for it; what it asks for and what it shows are the relay pass's (the lean pass left it to the full pass)
	if (q.relay >= 0) {
		s.aux.w = -float(params.stamp);
		if (beam_deferred) {
			atomicAdd(ask_buffer.total[5 - params.parity], 1u);
		}
		imageStore(hist_image, at, s.hist);
		imageStore(key_image, at, s.key);
		imageStore(prox_image, at, s.prox);
		imageStore(aux_image, at, s.aux);
		imageStore(anim_image, at, s.anim);
		imageStore(tap_image, at, s.tap);
		return;
	}
	s.aux.w = float(params.stamp) + (s.aux.w > 0.0 ? 0.5 : 0.0); // (Stage 495: a half more where the step spent points: what it asks is from before them)
	if (beam_deferred) {
		atomicAdd(ask_buffer.total[5 - params.parity], 1u);
	}
#else
	relay_slot = q.relay >= 0 ? relay_slot_at(q.relay, p) : -1;
	s.aux.z = s.aux.z + relay_step(q, p, params.frame);
#endif
	imageStore(hist_image, at, s.hist);
	imageStore(key_image, at, s.key);
	imageStore(prox_image, at, s.prox);
	imageStore(aux_image, at, s.aux);
	imageStore(anim_image, at, s.anim);
	imageStore(tap_image, at, s.tap);
	if (s.aux.z > 0.0) {
#ifdef OPTICS_BEAM_PASS
		atomicAdd(ask_buffer.total[3 - params.parity], uint(s.aux.z + 0.5));
#else
		atomicAdd(ask_buffer.total[1 - params.parity], uint(s.aux.z + 0.5));
#endif
	}
	} // (!waits)
	vec4 seen = shown(q, s);
#if defined(OPTICS_TWICE_ASKED) && defined(OPTICS_BEAM_PASS)
	if ((OPTICS_TWICE_ASKED & 4) != 0) {
		// (Stage 253) LAB_TWICE's bit 4: what is shown found twice (the second kept only where it cannot be), for timing
		Path qt = q;
		qt.x = qt.x + float(shape_vec(0).x > 3.0e38);
		vec4 t = shown(qt, s);
		if (t.w == -7.0e30) {
			seen = t;
		}
	}
#endif
	imageStore(shown_image, at, seen);
}
#ifndef OPTICS_BEAM_PASS
// (Stage 550, GAME_SPEC §12.3 "A tile at rest") The screen's pass by its tiles, a group each. A tile whose squares say what
// they said when it was last found at rest is not looked at: its pixels have nothing to do, or wait for their corrections,
// and what they ask is asked for them all at once. Else it is looked at, pixel by pixel, and what was found is kept.
shared uint rest_found; // 1: to be looked at again; 2: the beams' passes have something to do in it; 4: bare wall in it that the air may move
shared uint rest_most;
shared uint rest_sum;
void main() {
	bool asked = (params.plain & 2) != 0;
	ivec2 from = ivec2(gl_WorkGroupID.xy) * ivec2(OPTICS_GROUP_X, OPTICS_GROUP_Y) + ivec2(params.left, params.top); // (Stage 549: a part of the screen, from a tile's corner)
	uint at = rest_at(from);
	bool first = gl_LocalInvocationIndex == 0u;
	vec2 tile_p = vec2(from) + vec2(0.5);
	uint told = 0u;
	uvec4 was = uvec4(0u);
	float scale = 1.0;
	bool rests = false;
	bool look = true; // (one place where a pixel is looked at: each is a copy of all it calls)
	if (asked) {
		told = tile_told(tile_p);
		was = uvec4(rest_buffer.v[at], rest_buffer.v[at + 1u], rest_buffer.v[at + 2u], rest_buffer.v[at + 3u]);
		float colouring = OPTICS_COLOUR_TURNS != 0 ? colour_points(float(ask_buffer.total[11]), params.rays) : 0.0;
		scale = budget_scale(float(ask_buffer.total[2 + params.parity]), max(params.rays - RAY_POINTS_A_BEAM * float(ask_buffer.total[4 + params.parity]) - colouring, 0.0), 1.0); // (the beams' passes' own)
		if (first) {
			rest_found = 0u;
			rest_most = 0u;
			rest_sum = 0u;
		}
		barrier(); // (and every one of the group has read what the first writes below)
		rests = told != 0u && was.x == told && exposure_buffer.reshow == 0u;
		if (rests) {
			bool waits = was.y == 0u || asks_wait(uintBitsToFloat(was.y), tile_p, params.frame, scale);
			if (first) {
				uint bits = (was.z & (REST_ASKS | REST_BARE)) | (waits ? REST_LEAN : 0u);
				if (bits != was.z) {
					rest_buffer.v[at + 2u] = bits;
				}
				if (!waits) {
					rest_buffer.v[at] = 0u; // (its turn: the lean pass steps it, and it is looked at again at the next frame)
				} else if ((was.z & REST_ASKS) != 0u) {
					atomicAdd(ask_buffer.total[3 - params.parity], was.z & REST_ASKS);
				}
			}
			look = (was.z & REST_BARE) != 0u && shimmer_any(vec2(ivec2(gl_GlobalInvocationID.xy) + ivec2(params.left, params.top)) + vec2(0.5));
			if (look) {
				rest_buffer.v[at] = 0u; // (the air's shimmer has come over its wall)
			}
		} else {
			// the wall over the tile and as far about it as the air bends, row by row: each of the group a row or two
			int reach = int(ceil(shimmer_most())) + 1;
			wall_base = 0; // (the room's: past the view nothing shimmers)
			if (OPTICS_GROUP_Y + 2 * reach <= REST_ROWS) {
				for (int k = 0; k < REST_ROWS / (OPTICS_GROUP_X * OPTICS_GROUP_Y); k++) {
					int row = int(gl_LocalInvocationIndex) + k * OPTICS_GROUP_X * OPTICS_GROUP_Y;
					if (row < OPTICS_GROUP_Y + 2 * reach) {
						rest_rows[row] = wall_even(from.y - reach + row, float(from.x - reach), float(from.x + OPTICS_GROUP_X + reach));
					}
				}
				rest_reach = reach;
			}
			barrier();
		}
	}
	if (look) {
		pixel_main();
	}
	if (!asked || rests) {
		return;
	}
	uint found = (rest_walk ? 1u : 0u) | (rest_beams ? 2u : 0u) | (rest_bare ? 4u : 0u);
	if (found != 0u) {
		atomicOr(rest_found, found);
	}
	if (rest_asks > 0.0) {
		atomicMax(rest_most, floatBitsToUint(rest_asks)); // (a positive float's bits are in its order)
		atomicAdd(rest_sum, uint(rest_asks + 0.5));
	}
	barrier();
	if (first) {
		bool waits = (rest_found & 2u) == 0u && exposure_buffer.reshow == 0u && (rest_most == 0u || asks_wait(uintBitsToFloat(rest_most), tile_p, params.frame, scale));
		uint sum = min(rest_sum, REST_ASKS);
		rest_buffer.v[at] = waits && (rest_found & 1u) == 0u ? told : 0u;
		rest_buffer.v[at + 1u] = rest_most;
		rest_buffer.v[at + 2u] = sum | (waits ? REST_LEAN : 0u) | (told == 0u || was.w != told ? REST_CORNERS : 0u) | ((rest_found & 4u) != 0u ? REST_BARE : 0u);
		rest_buffer.v[at + 3u] = told;
		if (waits && sum > 0u) {
			atomicAdd(ask_buffer.total[3 - params.parity], sum);
		}
	}
}
#endif
#endif
)";

// (Stage 1332) two halves packed as GLSL's packHalf2x16 packs them (the first in the low bits), as floats
float half_float(uint32_t h) {
	const uint32_t sign = (h >> 15) & 1u, exponent = (h >> 10) & 31u, mantissa = h & 1023u;
	const float m = exponent == 0u ? static_cast<float>(mantissa) / 1024.0f * 6.103515625e-05f
								   : exponent == 31u ? (mantissa == 0u ? 65504.0f * 2.0f : 0.0f)
													 : std::ldexp(1.0f + static_cast<float>(mantissa) / 1024.0f, static_cast<int>(exponent) - 15);
	return sign != 0u ? -m : m;
}
godot::Vector2 half_pair(uint32_t v) {
	return godot::Vector2(half_float(v & 0xffffu), half_float(v >> 16));
}

double clock_s() {
	return static_cast<double>(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()) * 1e-6;
}

} // namespace

OpticsCompute::~OpticsCompute() {
	release();
}

void OpticsCompute::release() {
	unkept_sent_ = 0; // (Stage 382: a pool's count made again with its buffer)
	// (Stage 197) a pass still compiling is waited for (Metal's compile cannot be stopped; the device must outlive it)
	if (!compilers_.empty() && built_count_.load() < PASSES && failed_.is_empty()) {
		std::printf("the optical pass: waiting for the GPU's compile to finish (%d of %d passes compiled)\n", built_count_.load(), static_cast<int>(PASSES));
		std::fflush(stdout);
	}
	next_pass_.store(PASSES); // (none started after this)
	for (std::thread &t : compilers_) {
		if (t.joinable()) {
			t.join();
		}
	}
	compilers_.clear();
	if (rd_ == nullptr) {
		return;
	}
	shown_texture_.unref();
	for (int pass = 0; pass < PASSES; ++pass) {
		for (const godot::RID &rid : { uniforms_[pass], pipeline_[pass], shader_[pass] }) {
			if (rid.is_valid()) {
				rd_->free_rid(rid);
			}
		}
	}
	for (const godot::RID &rid : { corners_, kept_, growing_, relay_, scene_.rid, rows_.rid, lines_.rid, lights_.rid, wall_.rid, shapes_.rid, images_.rid, anchor_[0], anchor_[1], anchor_[2], anchor_[3], whole_, asked_, exposure_, rects_, left_, jobs_, rest_, state_[0],
				 state_[1], state_[2], state_[3], bubbles_[0], bubbles_[1], shown_, seen_, glare_, glare_args_ }) {
		if (rid.is_valid()) {
			rd_->free_rid(rid);
		}
	}
	rd_ = nullptr;
	programs_ = nullptr; // (Stage 255)
	have_scene_ = false;
	uploaded_ = uploaded_wall_ = uploaded_shapes_ = uploaded_images_ = uploaded_wall_tiles_ = 0;
}

godot::RID OpticsCompute::image(RenderingDevice::DataFormat format) {
	godot::Ref<godot::RDTextureFormat> f;
	f.instantiate();
	f->set_format(format);
	f->set_width(width_);
	f->set_height(height_);
	f->set_usage_bits(RenderingDevice::TEXTURE_USAGE_STORAGE_BIT | RenderingDevice::TEXTURE_USAGE_SAMPLING_BIT | RenderingDevice::TEXTURE_USAGE_CAN_UPDATE_BIT |
			RenderingDevice::TEXTURE_USAGE_CAN_COPY_TO_BIT | RenderingDevice::TEXTURE_USAGE_CAN_COPY_FROM_BIT);
	godot::Ref<godot::RDTextureView> view;
	view.instantiate();
	return rd_->texture_create(f, view);
}

// (Stage 578) what the pass shows now, as its image holds it (4 bytes a pixel, red first, rows from the top): LAB_TEAR
godot::PackedByteArray OpticsCompute::shown_pixels() const {
	return rd_ != nullptr && shown_.is_valid() ? rd_->texture_get_data(shown_, 0) : godot::PackedByteArray();
}

void OpticsCompute::pixels_held(godot::PackedByteArray &history, godot::PackedByteArray &estimate) const {
	if (rd_ != nullptr && state_[0].is_valid()) {
		history = rd_->texture_get_data(state_[0], 0);
		estimate = rd_->texture_get_data(state_[2], 0);
	}
}

void OpticsCompute::make_images() {
	for (godot::RID &s : state_) {
		s = image(RenderingDevice::DATA_FORMAT_R32G32B32A32_SFLOAT);
	}
	// a content key matches nothing at first: every pixel's history starts with its first frame
	rd_->texture_clear(state_[1], godot::Color(-1, -1, -1, -1), 0, 1, 0, 1);
	for (const int i : { 0, 2, 3 }) {
		rd_->texture_clear(state_[i], godot::Color(0, 0, 0, 0), 0, 1, 0, 1);
	}
	for (godot::RID &b : bubbles_) { // (Stage 233: none at first)
		b = image(RenderingDevice::DATA_FORMAT_R32G32B32A32_SFLOAT);
		rd_->texture_clear(b, godot::Color(0, 0, 0, 0), 0, 1, 0, 1);
	}
	shown_ = image(RenderingDevice::DATA_FORMAT_R8G8B8A8_UNORM);
	rd_->texture_clear(shown_, godot::Color(0, 0, 0, 0), 0, 1, 0, 1);
	// the pixels as they were at the view before it moved (Stage 42): their history, estimate and noise, and what
	// they showed
	for (int i = 0; i < 3; ++i) {
		anchor_[i] = image(RenderingDevice::DATA_FORMAT_R32G32B32A32_SFLOAT);
		rd_->texture_clear(anchor_[i], godot::Color(0, 0, 0, 0), 0, 1, 0, 1);
	}
	anchor_[3] = image(RenderingDevice::DATA_FORMAT_R8G8B8A8_UNORM);
	rd_->texture_clear(anchor_[3], godot::Color(0, 0, 0, 0), 0, 1, 0, 1);
	whole_ = image(RenderingDevice::DATA_FORMAT_R8G8B8A8_UNORM);
	rd_->texture_clear(whole_, godot::Color(0, 0, 0, 0), 0, 1, 0, 1);
	// (Stage 1332) what the screen shows, the passes' picture with the eye's glare
	seen_ = image(RenderingDevice::DATA_FORMAT_R8G8B8A8_UNORM);
	rd_->texture_clear(seen_, godot::Color(0, 0, 0, 0), 0, 1, 0, 1);
	shown_texture_.instantiate();
	shown_texture_->set_texture_rd_rid(seen_);
}

bool OpticsCompute::open_beside(const OpticsCompute &programs, int width, int height, godot::String &why) {
	if (programs.rd_ == nullptr) {
		why = "the pass it stands beside is not open";
		return false;
	}
	rd_ = programs.rd_;
	programs_ = &programs;
	width_ = std::clamp(width, 1, static_cast<int>(WIDTH));
	height_ = std::clamp(height, 1, static_cast<int>(HEIGHT));
	ray_points_ = programs.ray_points_;
	ray_ceiling_ = programs.ray_ceiling_;
	timed_ = false;
	make_images();
	opened_at_ = clock_s();
	return true;
}

// (Stage 201) the lean pass over a rectangle's pixels first, the full pass over what it left (LAB_LEAN=0: the full alone)
static bool lean_on() {
	static const bool lean = std::getenv("LAB_LEAN") == nullptr || std::string(std::getenv("LAB_LEAN")) != "0";
	return lean;
}

bool OpticsCompute::open(const godot::String &pixel_source, godot::String &why, int width, int height) {
	width_ = std::clamp(width, 1, static_cast<int>(WIDTH));
	height_ = std::clamp(height, 1, static_cast<int>(HEIGHT));
	godot::RenderingServer *rs = godot::RenderingServer::get_singleton();
	RenderingDevice *rd = rs != nullptr ? rs->get_rendering_device() : nullptr;
	if (rd == nullptr) {
		why = "no RenderingDevice (a headless or Compatibility renderer): the optical pass is off";
		return false;
	}
	if (pixel_source.is_empty()) {
		why = "the per-pixel source is missing (res://shaders/optics_pixel.glslinc: make native copies it)";
		return false;
	}
	// the source once for each pass: over the screen, over the beams' rectangles, over their corners
	rd_ = rd;
	if (const char *asked = std::getenv("LAB_RAY_POINTS")) {
		ray_points_ = static_cast<float>(std::atof(asked));
	}
	ray_ceiling_ = ray_points_;
	// (Stage 136) LAB_COMPILE_TIMES: each pass's compile, its parts (to SPIR-V; the device's own; the pipeline) and its
	// SPIR-V's size
	timed_ = std::getenv("LAB_COMPILE_TIMES") != nullptr;
	for (int pass = 0; pass < PASSES; ++pass) {
		sources_[pass].instantiate();
		sources_[pass]->set_language(RenderingDevice::SHADER_LANGUAGE_GLSL);
		sources_[pass]->set_stage_source(RenderingDevice::SHADER_STAGE_COMPUTE,
				godot::String(WRAPPER_HEAD) + godot::String(TRACE_HEAD) +
						// (Stage 136) LAB_COMPILE_COLD=n: a test no invocation passes, n in it, so the device's cache has not this source
						(std::getenv("LAB_COMPILE_COLD") != nullptr ? godot::String("#define OPTICS_COLD_PROBE ") + godot::String(std::getenv("LAB_COMPILE_COLD")) + godot::String("\n") : godot::String()) +
						// (Stage 465, docs/TDD_465_ZOOM_MEASURED.md §10, the user's choice; Stage 484, docs/TDD_484_LIMITS_BY_THE_FRAME.md)
						// the limits on a ray the picture is drawn with, each read from the frame's parameters where the per-pixel
						// source asks it (above `plain`'s bit: set_ray_limits), so one compiled pass draws every level of lab::Detail:
						// the legs walked, the wavelengths a ray is traced at, the turnings back inside a body, a body's meetings,
						// the one-way pixels' eighth, and the level's tag (in a refracting pixel's shape key)
						godot::String("#define OPTICS_LIMITS_LIVE\n#define OPTICS_LEGS_ASKED ((params.plain >> 8) & 3)\n#define OPTICS_NODES_ASKED ((params.plain >> 10) & 7)\n#define OPTICS_TRACE_TURNS_ASKED ((params.plain >> 13) & 7)\n#define OPTICS_TRACE_MOST_ASKED ((params.plain >> 16) & 31)\n#define OPTICS_ONE_WAY_ASKED ((params.plain >> 21) & 1)\n#define OPTICS_LIMITS_TAG ((params.plain >> 22) & 63)\n#define OPTICS_LIFT_SHARE params.room.x\n") +
						// (Stage 465) a study's limits, not taken, for a timing or a look alone: LAB_BENT_MOST (the vessels that may bend a
						// ray on its way in), LAB_MEMBERS_BENT (what stands in a vessel: 1 each traced alone, 0 met as it lies, flat)
						(std::getenv("LAB_BENT_MOST") != nullptr ? godot::String("#define OPTICS_BENT_MOST_ASKED ") + godot::String(std::getenv("LAB_BENT_MOST")) + godot::String("\n") : godot::String()) +
						(std::getenv("LAB_MEMBERS_BENT") != nullptr ? godot::String("#define OPTICS_MEMBERS_ASKED ") + godot::String(std::getenv("LAB_MEMBERS_BENT")) + godot::String("\n") : godot::String()) +
						godot::String("#define OPTICS_FULL_SPREAD ") + godot::String(std::getenv("LAB_FULL_SPREAD") != nullptr ? std::getenv("LAB_FULL_SPREAD") : "1") + godot::String("\n") +
						(std::getenv("LAB_RESAMPLE_TINT") != nullptr ? godot::String("#define OPTICS_RESAMPLE_TINT 1\n") : godot::String()) + // (Stage 621: LAB_RESAMPLE_TINT=1, for a look: past the anchor, the 1x picture reddened, the room drawn blued)
						godot::String("#define OPTICS_ARRIVED_TURNS ") + godot::String(std::getenv("LAB_ARRIVED_TURNS") != nullptr ? std::getenv("LAB_ARRIVED_TURNS") : "1") + godot::String("\n") + // (Stage 511: LAB_ARRIVED_TURNS=0, for timing)
						(std::getenv("LAB_MOVED_A_FRAME") != nullptr ? godot::String("#define OPTICS_MOVED_A_FRAME_ASKED ") + godot::String(std::getenv("LAB_MOVED_A_FRAME")) + godot::String("\n") : godot::String()) + // (Stage 583: a study's)
						godot::String("#define OPTICS_URGENT_ALL ") + godot::String(std::getenv("LAB_URGENT_ALL") != nullptr ? std::getenv("LAB_URGENT_ALL") : "0") + godot::String("\n") + // (Stage 583: 1, every carried pixel over another in the class, its picture changed or not)
						godot::String("#define OPTICS_URGENT_TURNS ") + godot::String(std::getenv("LAB_URGENT_TURNS") != nullptr ? std::getenv("LAB_URGENT_TURNS") : "2") + godot::String("\n") + // (Stage 583: 0, for a comparison: with the others whose rays moved)
						godot::String("#define OPTICS_SLIP ") + godot::String(std::getenv("LAB_SLIP") != nullptr ? std::getenv("LAB_SLIP") : "1") + godot::String("\n") + // (Stage 1759: 0, for a timing's comparison: no turned carry's pixel marked slipped, OpticsFrames::slip(false)'s)
						godot::String("#define OPTICS_MOVED_TURNS ") + godot::String(std::getenv("LAB_MOVED_TURNS") != nullptr ? std::getenv("LAB_MOVED_TURNS") : "2") + godot::String("\n") + // (Stage 464: 0, for timing: none; Stage 537: 1, as they were, after their lean step)
						godot::String("#define OPTICS_LAY ") + godot::String(std::getenv("LAB_LAY") != nullptr ? std::getenv("LAB_LAY") : "1") + godot::String("\n") + // (Stage 553: 0, for timing: a level that moves has every pixel of its vessel coloured again)
						godot::String("#define OPTICS_FIRST_TURNS ") + godot::String(std::getenv("LAB_FIRST_TURNS") != nullptr ? std::getenv("LAB_FIRST_TURNS") : "1") + godot::String("\n") + // (Stage 534: 0, for timing: a change after a quiet time coloured in one frame)
						godot::String("#define OPTICS_COLOUR_TURNS ") + godot::String(std::getenv("LAB_COLOUR_TURNS") != nullptr ? std::getenv("LAB_COLOUR_TURNS") : "1") + godot::String("\n") + // (Stage 495: 0, for timing: none)
						godot::String("#define OPTICS_IDLE_SKIP ") + godot::String(std::getenv("LAB_IDLE_SKIP") != nullptr ? std::getenv("LAB_IDLE_SKIP") : "1") + godot::String("\n") + // (Stage 495: 0, for timing: every step taken)
						godot::String("#define OPTICS_FULL_PER ") + godot::String(std::getenv("LAB_FULL_PER") != nullptr ? std::getenv("LAB_FULL_PER") : "64") + godot::String("\n") +
						(std::getenv("LAB_COUNT") != nullptr ? godot::String("#define OPTICS_COUNT_ASKED 1\n") : godot::String()) +
						godot::String("#define OPTICS_SECOND_COLOUR ") + godot::String(std::getenv("LAB_SECOND_COLOUR") != nullptr ? std::getenv("LAB_SECOND_COLOUR") : "1") + godot::String("\n") + // (Stage 610, for timing alone: 0 no second colour, 2 its walk without its light)
						(std::getenv("LAB_SECOND_RATIO") != nullptr ? godot::String("#define OPTICS_SECOND_RATIO_ASKED ") + godot::String(std::getenv("LAB_SECOND_RATIO")) + godot::String("\n") : godot::String()) + // (Stage 622: 1, for timing: every second colour read)
						(std::getenv("LAB_BATCH_MOST") != nullptr ? godot::String("#define OPTICS_BATCH_MOST_ASKED ") + godot::String(std::getenv("LAB_BATCH_MOST")) + godot::String("\n") : godot::String()) +
						(std::getenv("LAB_TWICE") != nullptr ? godot::String("#define OPTICS_TWICE_ASKED ") + godot::String(std::getenv("LAB_TWICE")) + godot::String("\n") : godot::String()) +
						(std::getenv("LAB_FULL_DEAL") != nullptr ? godot::String("#define OPTICS_FULL_DEAL_ASKED 1\n") : godot::String()) +
						(std::getenv("LAB_FULL_SAME") != nullptr ? godot::String("#define OPTICS_FULL_SAME_ASKED ") + godot::String(std::getenv("LAB_FULL_SAME")) + godot::String("\n") : godot::String()) +
						(std::getenv("LAB_FULL_GROUPS") != nullptr ? godot::String("#define OPTICS_FULL_GROUPS_ASKED ") + godot::String(std::getenv("LAB_FULL_GROUPS")) + godot::String("\n") : godot::String()) +
						(std::getenv("LAB_LEAST_BATCH") != nullptr ? godot::String("#define OPTICS_LEAST_BATCH_ASKED ") + godot::String(std::getenv("LAB_LEAST_BATCH")) + godot::String("\n") : godot::String()) +
						// (Stage 352: the full passes without their own copy of the corrections' tracing; the parts' passes trace them)
						godot::String(pass == BEAMS ? "#define OPTICS_BEAM_PASS 1\n#define OPTICS_CORRECTIONS_APART 1\n#define CORRECTIONS_IN_PLACE false\n"
										: pass == CORRECT ? "#define OPTICS_BEAM_PASS 1\n#define OPTICS_CORRECTION_PASS 1\n"
										: pass == CORRECT_GROUPS ? "#define OPTICS_BEAM_PASS 1\n#define OPTICS_GROUPS 1\n#define OPTICS_CORRECTION_PASS 1\n"
										: pass == FINISH ? "#define OPTICS_SCREEN_PASS 1\n#define OPTICS_FINISH_PASS 1\n"
										: pass == RELAY ? "#define OPTICS_BEAM_PASS 1\n#define OPTICS_GROUPS 1\n#define OPTICS_RELAY_PASS 1\n"
										: pass == BEAMS_LEAN ? "#define OPTICS_BEAM_PASS 1\n#define OPTICS_LEAN_PASS 1\n#define OPTICS_CORRECTIONS_APART 1\n"
										: pass == BEAMS_GROUPS_LEAN ? "#define OPTICS_BEAM_PASS 1\n#define OPTICS_GROUPS 1\n#define OPTICS_LEAN_PASS 1\n#define OPTICS_CORRECTIONS_APART 1\n"
										: pass == BEAMS_GROUPS ? "#define OPTICS_BEAM_PASS 1\n#define OPTICS_GROUPS 1\n#define OPTICS_CORRECTIONS_APART 1\n#define CORRECTIONS_IN_PLACE false\n"
										: pass == CORNERS ? "#define OPTICS_SCREEN_PASS 1\n#define OPTICS_CORNER_PASS 1\n"
										: pass == CORNERS_GROUPS ? "#define OPTICS_SCREEN_PASS 1\n#define OPTICS_CORNER_PASS 1\n#define OPTICS_GROUPS 1\n"
										: pass == RESAMPLE ? "#define OPTICS_SCREEN_PASS 1\n#define OPTICS_RESAMPLE_PASS 1\n"
										: pass == METER	   ? "#define OPTICS_SCREEN_PASS 1\n#define OPTICS_METER_PASS 1\n"
										: pass == EXPOSE   ? "#define OPTICS_SCREEN_PASS 1\n#define OPTICS_EXPOSE_PASS 1\n"
										: pass == GLARE	   ? "#define OPTICS_SCREEN_PASS 1\n#define OPTICS_GLARE_PASS 1\n"
														   : "#define OPTICS_SCREEN_PASS 1\n") +
						"#define OPTICS_GROUP_X " + godot::String::num_int64(pass == METER ? 8 : pass == EXPOSE ? 1 : GROUP_X) + "\n#define OPTICS_GROUP_Y " +
						godot::String::num_int64(pass == METER ? 8 : pass == EXPOSE ? 1 : GROUP_Y) + "\n" + pixel_source + godot::String(WRAPPER_TAIL) +
						godot::String());
	}
	make_images();
	// (Stage 197) the passes compiled off the main thread, two at a time (LAB_COMPILE_THREADS): the screen's first (a
	// frame runs once they are), then the corners' and the beams' (Stage 201: the lean, then the full), then their
	// groups' (a body standing in another; the longest); Godot compiles to SPIR-V and makes the pipeline outside its
	// device's lock. (Measured cold under a load of 44: all at once, the screen's pass came at 20 s, not 5, and the
	// whole took as long as one after another.) (Stage 352) Four at a time, the two full beams' passes (seven tenths of
	// the whole's seconds, cold) begun with the screen's: one after another on two threads they were most of the wait,
	// the small passes go on the other threads meanwhile (docs/TDD_352_COLD_COMPILE.md §4)
	opened_at_ = clock_s();
	const char *threads = std::getenv("LAB_COMPILE_THREADS");
	const int n = std::clamp(threads != nullptr ? std::atoi(threads) : 4, 1, static_cast<int>(PASSES));
	for (int i = 0; i < n; ++i) {
		compilers_.emplace_back([this] {
			// (Stage 352: the full beams' passes, the longest, begun first with the screen's; the parts' passes, which they
			// wait for, long ready before them)
			static constexpr int ORDER[PASSES] = { SCREEN, BEAMS, BEAMS_GROUPS, RELAY, RESAMPLE, METER, EXPOSE, GLARE, CORNERS, BEAMS_LEAN, FINISH, CORRECT, CORNERS_GROUPS, BEAMS_GROUPS_LEAN, CORRECT_GROUPS };
			for (int k = next_pass_.fetch_add(1); k < PASSES; k = next_pass_.fetch_add(1)) {
				compile(ORDER[k]);
			}
		});
	}
	// (Stage 197) LAB_COMPILE_WAIT: every pass compiled before this returns (a tool that times or pictures the pass:
	// make screenshots, pass-cost, prism-shots), still side by side
	if (std::getenv("LAB_COMPILE_WAIT") != nullptr) {
		for (std::thread &t : compilers_) {
			t.join();
		}
		compilers_.clear();
		if (failed(why)) {
			release();
			return false;
		}
	}
	return true;
}

// (Stage 197) One pass compiled, on a compiler thread: its shader and pipeline written, then its flag
// (Stage 446) a pass's container (shader_compile_binary_from_spirv's bytes) again, its Metal source without SPIRV-Cross's
// forced inlining (msl_unforced.hpp: half the cold compile); nothing where it is not as read there (another driver,
// another Godot, a source whose hash is not the container's), and the shader is then made from its SPIR-V as before
static godot::PackedByteArray unforced_bytecode(const godot::PackedByteArray &bytes, int &count) {
	count = 0;
	const std::optional<msl_unforced::Found> found = msl_unforced::locate(bytes.ptr(), static_cast<size_t>(bytes.size()));
	if (!found) return {};
	godot::PackedByteArray code = bytes.slice(static_cast<int64_t>(found->code_at), static_cast<int64_t>(found->code_at + found->code_size));
	if (found->flags == msl_unforced::FLAG_ZSTD) code = code.decompress(found->source_size, godot::FileAccess::COMPRESSION_ZSTD);
	if (code.size() != static_cast<int64_t>(found->source_size)) return {};
	const auto sha256 = [](const godot::PackedByteArray &data) {
		godot::Ref<godot::HashingContext> hashing;
		hashing.instantiate();
		hashing->start(godot::HashingContext::HASH_SHA256);
		hashing->update(data);
		return hashing->finish();
	};
	const godot::PackedByteArray was = sha256(code);
	if (was.size() != 32 || std::memcmp(was.ptr(), found->hash, 32) != 0) return {};
	int n = 0;
	const char *keep = std::getenv("LAB_MSL_KEEP"); // (a function's lines that keep their forced inlining: msl_unforced::KEEP_LINES)
	const std::string source = msl_unforced::unforced(std::string_view(reinterpret_cast<const char *>(code.ptr()), static_cast<size_t>(code.size())), &n,
			keep != nullptr ? std::atoi(keep) : msl_unforced::KEEP_LINES);
	if (n == 0) return {};
	godot::PackedByteArray text;
	text.resize(static_cast<int64_t>(source.size()));
	std::memcpy(text.ptrw(), source.data(), source.size());
	const godot::PackedByteArray hash = sha256(text);
	const std::vector<uint8_t> out = msl_unforced::rebuilt(bytes.ptr(), *found, source, hash.ptr());
	godot::PackedByteArray result;
	result.resize(static_cast<int64_t>(out.size()));
	std::memcpy(result.ptrw(), out.data(), out.size());
	count = n;
	return result;
}

void OpticsCompute::compile(int pass) {
	const double t0 = clock_s();
	const godot::Ref<godot::RDShaderSPIRV> spirv = rd_->shader_compile_spirv_from_source(sources_[pass]);
	const double t1 = clock_s();
	// (Stage 259) LAB_DUMP_SOURCE=dir: each pass's source as the device is given it, as pass<N>.comp (what
	// tools/pass_compile.py assembles off the GPU is held to it: --against)
	if (const char *dump = std::getenv("LAB_DUMP_SOURCE"); dump != nullptr) {
		const godot::CharString text = sources_[pass]->get_stage_source(RenderingDevice::SHADER_STAGE_COMPUTE).utf8();
		if (FILE *out = std::fopen((std::string(dump) + "/pass" + std::to_string(pass) + ".comp").c_str(), "wb")) {
			std::fwrite(text.get_data(), 1, static_cast<size_t>(text.length()), out);
			std::fclose(out);
		}
	}
	// (Stage 221) LAB_DUMP_SPIRV=dir: each pass's SPIR-V written there as pass<N>.spv, for reading what the device makes of it
	if (const char *dump = std::getenv("LAB_DUMP_SPIRV"); dump != nullptr && spirv.is_valid()) {
		const godot::PackedByteArray code = spirv->get_stage_bytecode(RenderingDevice::SHADER_STAGE_COMPUTE);
		const std::string path = std::string(dump) + "/pass" + std::to_string(pass) + ".spv";
		if (FILE *out = std::fopen(path.c_str(), "wb")) {
			std::fwrite(code.ptr(), 1, static_cast<size_t>(code.size()), out);
			std::fclose(out);
		}
	}
	if (spirv.is_null() || !spirv->get_stage_compile_error(RenderingDevice::SHADER_STAGE_COMPUTE).is_empty()) {
		const std::lock_guard<std::mutex> hold(failed_mutex_);
		failed_ = "the optical pass does not compile: " + (spirv.is_null() ? godot::String("no SPIR-V") : spirv->get_stage_compile_error(RenderingDevice::SHADER_STAGE_COMPUTE));
		next_pass_.store(PASSES);
		return;
	}
	const godot::String name = pass == BEAMS ? "chem optical pass: the beams" : pass == CORNERS ? "chem optical pass: the corners" : pass == BEAMS_GROUPS ? "chem optical pass: the beams, with groups" : pass == BEAMS_LEAN ? "chem optical pass: the beams, lean" : pass == BEAMS_GROUPS_LEAN ? "chem optical pass: the beams, lean, with groups" : pass == CORNERS_GROUPS ? "chem optical pass: the corners, with groups" : pass == CORRECT ? "chem optical pass: the corrections" : pass == CORRECT_GROUPS ? "chem optical pass: the corrections, with groups" : pass == FINISH ? "chem optical pass: the corrected pixels finished" : pass == RELAY ? "chem optical pass: the displays' records" : pass == RESAMPLE ? "chem optical pass: a view's change" : pass == METER ? "chem optical pass: the meter" : pass == EXPOSE ? "chem optical pass: the exposure" : pass == GLARE ? "chem optical pass: the eye's glare" : "chem optical pass";
	// (Stage 446) the Metal source unforced (LAB_MSL_FORCED=1: as SPIRV-Cross wrote it, every function inlined by force);
	// the corners' passes as before: unforced they ran slower on the GPU and forced they compile in seconds (TDD 446 §3)
	int unforced = 0;
	if (std::getenv("LAB_MSL_FORCED") == nullptr && pass != CORNERS && pass != CORNERS_GROUPS) {
		const godot::PackedByteArray bytecode = unforced_bytecode(rd_->shader_compile_binary_from_spirv(spirv, name), unforced);
		if (unforced > 0) shader_[pass] = rd_->shader_create_from_bytecode(bytecode);
	}
	if (!shader_[pass].is_valid()) {
		unforced = 0;
		shader_[pass] = rd_->shader_create_from_spirv(spirv, name);
	}
	if (!shader_[pass].is_valid()) {
		const std::lock_guard<std::mutex> hold(failed_mutex_);
		failed_ = "the optical pass's shader was not created";
		next_pass_.store(PASSES);
		return;
	}
	const double t2 = clock_s();
	pipeline_[pass] = rd_->compute_pipeline_create(shader_[pass]);
	const int count = built_count_.fetch_add(1) + 1;
	built_[pass].store(true, std::memory_order_release);
	if (timed_) {
		std::printf("compile pass %d: to SPIR-V %.1f s, the device's %.1f s, the pipeline %.1f s; SPIR-V %lld bytes; %d functions unforced; %d of %d at %.1f s\n", pass, t1 - t0, t2 - t1, clock_s() - t2,
				static_cast<long long>(spirv->get_stage_bytecode(RenderingDevice::SHADER_STAGE_COMPUTE).size()), unforced, count, static_cast<int>(PASSES), clock_s() - opened_at_);
		std::fflush(stdout);
	}
}

bool OpticsCompute::ready() const {
	return rd_ != nullptr && built(SCREEN) && built(RESAMPLE) && built(METER) && built(EXPOSE);
}

bool OpticsCompute::rays_built(bool groups) const {
	// (Stage 352) and the parts' passes: the full passes are compiled without the corrections' tracing, which those do
	return rd_ != nullptr && built(groups ? CORNERS_GROUPS : CORNERS) && built(groups ? BEAMS_GROUPS : BEAMS) &&
			(!lean_on() || built(groups ? BEAMS_GROUPS_LEAN : BEAMS_LEAN)) &&
			built(groups ? CORRECT_GROUPS : CORRECT) && built(FINISH) && built(RELAY); // (Stage 430: and the displays' records')
}

bool OpticsCompute::complete() const {
	return rd_ != nullptr && compiled() == PASSES;
}

bool OpticsCompute::failed(godot::String &why) const {
	if (programs_ != nullptr) {
		return programs_->failed(why); // (Stage 255)
	}
	const std::lock_guard<std::mutex> hold(failed_mutex_);
	why = failed_;
	return !failed_.is_empty();
}

void OpticsCompute::hold(Buffer &buffer, const float *data, int32_t floats) {
	const uint32_t bytes = static_cast<uint32_t>(floats > 0 ? floats : 0) * 4;
	if (bytes > buffer.capacity || !buffer.rid.is_valid()) {
		// larger than it was: a new buffer, with room to grow, and the uniform sets that name it made again; the
		// room beyond what it is given is cleared
		for (godot::RID &set : uniforms_) {
			if (set.is_valid()) {
				rd_->free_rid(set);
				set = godot::RID();
			}
		}
		uint32_t capacity = std::max<uint32_t>(1024, buffer.capacity);
		while (capacity < bytes) {
			capacity *= 2;
		}
		const godot::RID made = rd_->storage_buffer_create(capacity);
		if (buffer.rid.is_valid()) {
			rd_->free_rid(buffer.rid);
		}
		if (capacity > bytes) {
			rd_->buffer_clear(made, bytes, capacity - bytes);
		}
		buffer.rid = made;
		buffer.capacity = capacity;
	}
	if (bytes > 0) {
		godot::PackedByteArray given;
		given.resize(bytes);
		std::memcpy(given.ptrw(), data, bytes);
		rd_->buffer_update(buffer.rid, 0, bytes, given);
	}
}

void OpticsCompute::upload(const cg_optics &optics) {
	if (rd_ == nullptr) {
		return;
	}
	if (!have_scene_ || optics.revision != uploaded_) {
		// (Stage 578) its carries are of the scene these passes had: carried before the next frame's passes, once
		carry_due_ = have_scene_ && optics.carry_count > 0 && optics.carry_from == uploaded_;
		std::copy(optics.carry_box, optics.carry_box + 4, carry_box_);
		hold(scene_, optics.table, 4 * optics.vec_count);
		hold(rows_, optics.rows, optics.row_count);
		hold(lines_, optics.lines, 4 * optics.line_count);
		hold(lights_, optics.lights, 4 * optics.light_count);
		uploaded_ = optics.revision;
	}
	if (!have_scene_ || optics.wall_revision != uploaded_wall_ || optics.wall_tiles_revision != uploaded_wall_tiles_) {
		if (optics.wall_tiles != nullptr && optics.wall_tiles_count > 0) {
			// (Stage 333; Stage 621) the room a view in motion draws after the wall's own table: its reads (wall_of) as
			// they were, the resample pass's from the tiles' place on
			wall_joined_.assign(optics.wall, optics.wall + 4 * static_cast<size_t>(optics.wall_count));
			wall_joined_.insert(wall_joined_.end(), optics.wall_tiles, optics.wall_tiles + 4 * static_cast<size_t>(optics.wall_tiles_count));
			hold(wall_, wall_joined_.data(), static_cast<int32_t>(wall_joined_.size()));
			wall_tiles_at_ = optics.wall_count;
		} else {
			hold(wall_, optics.wall, 4 * optics.wall_count);
			wall_tiles_at_ = -1;
		}
		uploaded_wall_ = optics.wall_revision;
		uploaded_wall_tiles_ = optics.wall_tiles_revision;
	}
	if (!have_scene_ || optics.shapes_revision != uploaded_shapes_) {
		hold(shapes_, optics.shapes, 4 * optics.shape_count);
		uploaded_shapes_ = optics.shapes_revision;
	}
	// the images things emit by (Stage 42: a screen's), with a revision of their own
	if (!have_scene_ || optics.images_revision != uploaded_images_) {
		hold(images_, optics.images, optics.images != nullptr ? 4 * optics.image_count : 0);
		uploaded_images_ = optics.images_revision;
	}
	if (!asked_.is_valid()) {
		godot::PackedByteArray zero;
		zero.resize(72); // (Stage 382: and how many pixels have no kept record, one more; Stage 464: a pair more; Stage 495: another; Stage 1759: a pair, the slipped)
		zero.fill(0);
		asked_ = rd_->storage_buffer_create(72, zero);
	}
	if (!exposure_.is_valid()) {
		// (Stage 90) the exposure at 1, shown at 1, nothing to show again, the target 1; the sums nothing
		godot::PackedByteArray start;
		start.resize(4 * (4 + 144 + 1));
		start.fill(0);
		const float one = 1.0f;
		std::memcpy(start.ptrw(), &one, 4);
		std::memcpy(start.ptrw() + 4, &one, 4);
		std::memcpy(start.ptrw() + 12, &one, 4);
		exposure_ = rd_->storage_buffer_create(static_cast<uint32_t>(start.size()), start);
	}
	room_level_ = optics.room_level > 0.0f ? optics.room_level : 1.0f; // (Stage 90) the room's lights, for the exposure's bounds
	if (!glare_.is_valid()) {
		// (Stage 1332) the eye's glare: its head, then its pyramid at its most levels (each level's light, a level's blurred
		// across and the finest's narrower one's, each level's veil but the finest's), 8 bytes a colour
		int64_t at = 0;
		for (int l = 0; l < GLARE_MOST; ++l) {
			at += int64_t((width_ + (1 << l) - 1) >> l) * ((height_ + (1 << l) - 1) >> l);
		}
		const int64_t colours = at + 3 * int64_t(width_) * height_ + (at - int64_t(width_) * height_); // (and the veil, LAB_GLARE_PROBE's)
		glare_ = rd_->storage_buffer_create(static_cast<uint32_t>(4 * CG_OPTICS_GLARE_HEAD + 8 * colours));
		glare_made_ = -1.0f;
		godot::PackedByteArray zero;
		zero.resize(16 + 16 * GLARE_MOST);
		std::memset(zero.ptrw(), 0, static_cast<size_t>(zero.size()));
		glare_args_ = rd_->storage_buffer_create(static_cast<uint32_t>(zero.size()), zero, RenderingDevice::STORAGE_BUFFER_USAGE_DISPATCH_INDIRECT);
	}
	glare_deg_ = optics.eye_deg_per_px;
	groups_ = optics.groups != 0; // (Stage 114)
	squares_now_ = optics.squares_revision; // (Stage 550)
	phase_ = optics.phase; // (Stage 233) the bubbles' phase, and whether it moved
	phase_moved_ = optics.phase_moved;
	phase_span_ = optics.phase_span;
	// where the passes over the pixels read by their own rays run
	rectangles_.assign(optics.rectangles, optics.rectangles + (optics.rectangles != nullptr && optics.rectangle_count > 0 ? 4 * optics.rectangle_count : 0));
	// (Stage 549) and what the open panels hide, stepped by no pass; where one has gone, its place is shown again
	const std::vector<float> covers(optics.covers, optics.covers + (optics.covers != nullptr ? 4 * std::max(0, optics.cover_count) : 0));
	show_again_ = show_again_ || (covers != covers_ && !covers_.empty());
	covers_ = covers;
	rectangle_groups_.assign(static_cast<size_t>(optics.rectangle_count > 0 ? optics.rectangle_count : 0), 0);
	if (optics.rectangle_groups != nullptr) {
		rectangle_groups_.assign(optics.rectangle_groups, optics.rectangle_groups + optics.rectangle_count);
	}
	{
		// (Stage 96) the rectangles as the beams' pass asks whose a pixel is: clipped as its dispatches are
		godot::PackedByteArray clipped;
		clipped.resize(RECTS_MOST * 16);
		clipped.fill(0);
		int32_t *to = reinterpret_cast<int32_t *>(clipped.ptrw());
		for (size_t i = 0; i + 3 < rectangles_.size() && i / 4 < static_cast<size_t>(RECTS_MOST); i += 4) {
			to[i] = std::max(0, static_cast<int32_t>(rectangles_[i]));
			to[i + 1] = std::max(0, static_cast<int32_t>(rectangles_[i + 1]));
			to[i + 2] = std::min(width_, static_cast<int32_t>(rectangles_[i + 2]));
			to[i + 3] = std::min(height_, static_cast<int32_t>(rectangles_[i + 3]));
		}
		if (!left_.is_valid()) {
			// (Stage 201) the lean pass's lists: their arguments, then a pixel's entry for every pixel of the screen
			left_ = rd_->storage_buffer_create(static_cast<uint32_t>(32 + 16 * int64_t(LEFT_MOST)), godot::PackedByteArray(), RenderingDevice::STORAGE_BUFFER_USAGE_DISPATCH_INDIRECT);
		}
		if (!jobs_.is_valid()) {
			// (Stage 221) the corrections traced apart: the passes' arguments, each list's jobs, the pixels pending
			jobs_ = rd_->storage_buffer_create(static_cast<uint32_t>(64 + 16 * (int64_t(2) * JOBS_MOST * JOB_VECS + int64_t(PENDING_MOST) * 2)), godot::PackedByteArray(), RenderingDevice::STORAGE_BUFFER_USAGE_DISPATCH_INDIRECT);
		}
		if (!rest_.is_valid()) {
			// (Stage 550) what is known of each tile of the screen, a tile BATCH_TILE: nothing yet
			const uint32_t bytes = static_cast<uint32_t>((width_ + GROUP_X - 1) / GROUP_X * ((height_ + GROUP_Y - 1) / GROUP_Y) * 16);
			rest_ = rd_->storage_buffer_create(bytes);
			rest_forget();
		}
		if (!rects_.is_valid()) {
			// (Stage 511) and the tiles' slots in the pool of kept beams after them (kept_tiles_, below)
			const int64_t tiles = int64_t((width_ + KeptTiles::TILE - 1) / KeptTiles::TILE) * ((height_ + KeptTiles::TILE - 1) / KeptTiles::TILE);
			kept_tiles_ = KeptTiles();
			rects_ = rd_->storage_buffer_create(static_cast<uint32_t>(clipped.size() + (4 * tiles + 15) / 16 * 16));
			rd_->buffer_update(rects_, 0, static_cast<uint32_t>(clipped.size()), clipped);
		} else {
			rd_->buffer_update(rects_, 0, static_cast<uint32_t>(clipped.size()), clipped);
		}
	}
	if (!corners_.is_valid()) {
		// the lattice of pixel corners (Stage 33), over the whole screen: nothing traced at first
		const uint32_t bytes = 1921u * static_cast<uint32_t>(height_ + 1) * 4u * 16u; // (Stage 255: its rows, a row 1921 corners)
		corners_ = rd_->storage_buffer_create(bytes);
		rd_->buffer_clear(corners_, 0, bytes);
	}
	// each pixel's record in the pool of kept beams (Stage 33), by its tile of the screen (Stage 511, kept_tiles.hpp): a
	// tile has its own while a rectangle lies over it, whatever becomes of the others', up to the pool's most. The pool
	// grows with what the tiles need, what it held carried over; the screen's own is made whole at once (Stage 534): each
	// closer view grew it, at 6x a new buffer of 384 MB cleared and copied into, 23 ms of the arrival's first frame.
	{
		constexpr int64_t RECORD = int64_t(CG_OPTICS_KEPT_VECS) * 16;
		if (kept_most_ == 0) {
			// (Stage 549) the screen's pool grows past 384 MB where a view needs it and the machine has the memory; a
			// side-by-side screen's does not. (LAB_KEPT_MB: another most, for timing)
			const char *asked = std::getenv("LAB_KEPT_MB");
			const int64_t memory = programs_ == nullptr ? static_cast<int64_t>(godot::OS::get_singleton()->get_memory_info().get("physical", 0)) : 0;
			kept_most_ = asked != nullptr ? (int64_t(std::max(1, std::atoi(asked))) << 20) / RECORD / KeptTiles::RECORDS : KeptTiles::most_slots(memory, RECORD);
		}
		std::vector<KeptTiles::Box> boxes;
		for (size_t i = 0; i + 3 < rectangles_.size(); i += 4) {
			boxes.push_back({ static_cast<int32_t>(rectangles_[i]), static_cast<int32_t>(rectangles_[i + 1]), static_cast<int32_t>(rectangles_[i + 2]), static_cast<int32_t>(rectangles_[i + 3]) });
		}
		kept_tiles_.resize(width_, height_);
		const auto give = [&](int64_t most) {
			if (kept_tiles_.cover(boxes, most)) {
				const std::vector<int32_t> &slots = kept_tiles_.slots();
				godot::PackedByteArray bytes;
				bytes.resize(static_cast<int64_t>(slots.size() * 4));
				std::memcpy(bytes.ptrw(), slots.data(), slots.size() * 4);
				rd_->buffer_update(rects_, RECTS_MOST * 16, static_cast<uint32_t>(bytes.size()), bytes);
			}
			unkept_ = kept_tiles_.unkept(); // (Stage 382) the pixels with no record, for the stride of their full steps (unkept_turn)
		};
		const auto unbind = [&] {
			for (godot::RID &set : uniforms_) {
				if (set.is_valid()) {
					rd_->free_rid(set);
					set = godot::RID();
				}
			}
		};
		static const bool pass_times = std::getenv("LAB_PASS_TIMES") != nullptr;
		const double from_s = pass_times && asked_.is_valid() ? (rd_->buffer_get_data(asked_, 0, 4), clock_s()) : 0.0;
		const auto told = [&](const char *what, int64_t records) {
			if (pass_times && asked_.is_valid()) {
				rd_->buffer_get_data(asked_, 0, 4);
				// (Stage 534) and what a pool made or grown costs
				std::printf("PK f%d pool %s %lld records (%.0f MB) %.2f ms\n", frame_, what, static_cast<long long>(records), static_cast<double>(records * RECORD) / 1048576.0, (clock_s() - from_s) * 1000.0);
			}
		};
		// (a side-by-side screen's, a quarter of the pixels, grows at once with what it needs: two more whole ones would hold
		// 768 MB; LAB_KEPT_WHOLE=0: the screen's too, for timing)
		static const bool whole = std::getenv("LAB_KEPT_WHOLE") == nullptr || std::atoi(std::getenv("LAB_KEPT_WHOLE")) != 0;
		const bool own = whole && programs_ == nullptr;
		// (Stage 549: a pool just grown gives its new slots some tiles a frame, as many pixels as a frame traces of a view
		// come to rest: a pixel newly given a record is traced at once, and a hundred thousand of them held a frame 36 ms)
		constexpr int64_t GIVEN = 192;
		const int64_t room = kept_.is_valid() ? kept_capacity_ / KeptTiles::RECORDS : KeptTiles::most_slots(0, RECORD);
		kept_given_ = kept_given_ == 0 ? room : std::min(room, kept_given_ + GIVEN);
		give(own ? std::min(kept_most_, kept_given_) : kept_most_);
		if (const int64_t records = kept_tiles_.needed() * KeptTiles::RECORDS; !kept_.is_valid() || records > kept_capacity_) {
			unbind();
			const int64_t had = kept_.is_valid() ? kept_capacity_ : 0;
			const int64_t capacity = KeptTiles::capacity(records, kept_most_, RECORD, own);
			const uint32_t bytes = static_cast<uint32_t>(capacity * RECORD);
			const godot::RID grown = rd_->storage_buffer_create(bytes);
			rd_->buffer_clear(grown, 0, bytes);
			if (had > 0) {
				rd_->buffer_copy(kept_, grown, 0, 0, static_cast<uint32_t>(had * RECORD));
				rd_->free_rid(kept_);
			}
			kept_ = grown;
			kept_capacity_ = capacity;
			told("made", capacity);
		}
		// (Stage 549) The screen's own pool with a view that needs more: a larger one filled beside it, a piece a frame (the
		// records it has carried over, the rest cleared), and taken once it is whole. Grown in one frame, 384 MB to 670, it
		// held that frame 35 ms, the first a closer view is seen in. A record carried over and written since in the old pool
		// says whose it is and of what, as every record does: one that no longer holds is traced again.
		const int64_t wanted = kept_tiles_.wanted() * KeptTiles::RECORDS;
		if (growing_.is_valid() && wanted <= kept_capacity_) {
			rd_->free_rid(growing_); // (the view has gone back meanwhile)
			growing_ = godot::RID();
		}
		if (own && !growing_.is_valid() && wanted > kept_capacity_ && kept_capacity_ < kept_most_ * KeptTiles::RECORDS) {
			growing_capacity_ = KeptTiles::capacity(wanted, kept_most_, RECORD, true);
			growing_filled_ = 0;
			growing_ = rd_->storage_buffer_create(static_cast<uint32_t>(growing_capacity_ * RECORD));
			if (!growing_.is_valid()) {
				kept_most_ = kept_capacity_ / KeptTiles::RECORDS; // (the device has no room for it: the pool stays as it is)
			}
			told("asked", growing_capacity_);
		} else if (growing_.is_valid()) {
			constexpr int64_t PIECE = (int64_t(48) << 20) / RECORD;
			const int64_t to = growing_filled_ < kept_capacity_ ? std::min(growing_filled_ + PIECE, kept_capacity_) : std::min(growing_filled_ + PIECE, growing_capacity_);
			const uint32_t at = static_cast<uint32_t>(growing_filled_ * RECORD), bytes = static_cast<uint32_t>((to - growing_filled_) * RECORD);
			if (growing_filled_ < kept_capacity_) {
				rd_->buffer_copy(kept_, growing_, at, at, bytes);
			} else {
				rd_->buffer_clear(growing_, at, bytes);
			}
			growing_filled_ = to;
			told("filled to", to);
			if (growing_filled_ == growing_capacity_) {
				unbind();
				rd_->free_rid(kept_);
				kept_ = growing_;
				kept_capacity_ = growing_capacity_;
				growing_ = godot::RID();
				told("grown to", kept_capacity_);
			}
		}
	}
	// the sensor displays' pixels' records (Stage 46): as many as the scene asks, all zero again when that changes
	if (!relay_.is_valid() || optics.relay_pool != relay_pool_) {
		const int64_t records = std::max<int64_t>(optics.relay_pool, 1);
		if (!relay_.is_valid() || records > relay_capacity_) {
			for (godot::RID &set : uniforms_) {
				if (set.is_valid()) {
					rd_->free_rid(set);
					set = godot::RID();
				}
			}
			if (relay_.is_valid()) {
				rd_->free_rid(relay_);
			}
			relay_capacity_ = std::max<int64_t>(records, 1024);
			relay_ = rd_->storage_buffer_create(static_cast<uint32_t>(relay_capacity_ * CG_OPTICS_RELAY_VECS * 16));
		}
		rd_->buffer_clear(relay_, 0, static_cast<uint32_t>(relay_capacity_ * CG_OPTICS_RELAY_VECS * 16));
		relay_pool_ = optics.relay_pool;
	}
	// (Stage 197) a set for each pass compiled, made again as each comes
	bool missing = false;
	for (int pass = 0; pass < PASSES; ++pass) {
		missing = missing || (built(pass) && !uniforms_[pass].is_valid());
	}
	if (missing) {
		godot::TypedArray<godot::RDUniform> uniforms;
		const auto add = [&](RenderingDevice::UniformType type, int binding, const godot::RID &id) {
			godot::Ref<godot::RDUniform> u;
			u.instantiate();
			u->set_uniform_type(type);
			u->set_binding(binding);
			u->add_id(id);
			uniforms.push_back(u);
		};
		add(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 0, scene_.rid);
		add(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 1, rows_.rid);
		add(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 2, lines_.rid);
		add(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 3, lights_.rid);
		for (int i = 0; i < 4; ++i) {
			add(RenderingDevice::UNIFORM_TYPE_IMAGE, 4 + i, state_[i]);
		}
		add(RenderingDevice::UNIFORM_TYPE_IMAGE, 8, shown_);
		add(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 9, asked_);
		add(RenderingDevice::UNIFORM_TYPE_IMAGE, 10, bubbles_[0]); // (Stage 233)
		add(RenderingDevice::UNIFORM_TYPE_IMAGE, 12, bubbles_[1]);
		add(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 11, wall_.rid);
		add(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 13, shapes_.rid);
		add(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 16, images_.rid);
		for (int i = 0; i < 4; ++i) {
			add(RenderingDevice::UNIFORM_TYPE_IMAGE, 17 + i, anchor_[i]);
		}
		add(RenderingDevice::UNIFORM_TYPE_IMAGE, 21, whole_);
		add(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 14, corners_);
		add(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 15, kept_);
		add(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 22, relay_);
		add(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 23, exposure_); // (Stage 90)
		add(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 24, rects_); // (Stage 96)
		add(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 25, left_); // (Stage 201)
		add(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 26, jobs_); // (Stage 221)
		add(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 27, rest_); // (Stage 550)
		add(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 28, glare_); // (Stage 1332)
		add(RenderingDevice::UNIFORM_TYPE_IMAGE, 29, seen_);
		add(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 30, glare_args_);
		for (int pass = 0; pass < PASSES; ++pass) {
			if (uniforms_[pass].is_valid()) {
				rd_->free_rid(uniforms_[pass]);
				uniforms_[pass] = godot::RID();
			}
			if (built(pass)) {
				uniforms_[pass] = rd_->uniform_set_create(uniforms, shader(pass), 0);
			}
		}
	}
	have_scene_ = true;
}

int64_t OpticsCompute::unsettled() const {
	if (rd_ == nullptr || !asked_.is_valid() || !ready()) {
		return -1;
	}
	const godot::PackedByteArray bytes = rd_->buffer_get_data(asked_, 0, 64);
	uint32_t total[16] = {};
	if (bytes.size() != 64) {
		return -1;
	}
	std::memcpy(total, bytes.ptr(), 64);
	// (run() turns the parity at the frame's end: the frame just run summed into the totals it names now; Stage 464: a
	// pixel waiting its turn to trace its moved rays again is not settled)
	// (Stage 495: nor is one whose content changed, coloured again this frame or waiting its turn)
	return int64_t(total[parity_]) + total[2 + parity_] + total[4 + parity_] + total[7 + parity_] + total[9 + parity_];
}

bool OpticsCompute::settled() {
	const int64_t left = unsettled();
	if (left < 0) {
		return true;
	}
	if (frame_ != settle_frame_) {
		settle_frame_ = frame_;
		settle_run_ = left == 0 ? settle_run_ + 1 : 0;
	}
	// (unkept_turn's stride: the shader's RAY_POINTS_A_BEAM, 8 points a beam)
	const double beams = std::max(static_cast<double>(ray_points_) / 8.0, 1.0);
	return settle_run_ >= SETTLED_FRAMES + static_cast<int>(std::ceil(static_cast<double>(unkept_) / beams));
}

float OpticsCompute::exposure() const {
	if (rd_ == nullptr || !exposure_.is_valid()) {
		return 1.0f;
	}
	const godot::PackedByteArray bytes = rd_->buffer_get_data(exposure_, 4, 4);
	float shown = 1.0f;
	if (bytes.size() == 4) {
		std::memcpy(&shown, bytes.ptr(), 4);
	}
	return shown > 0.0f ? shown : 1.0f;
}

// (Stage 484) The limits on a ray the next frames' passes are given (the level's, lab::Detail's; chem_api.h:
// cg_ray_limits), and the level's tag. A limit the environment asks is that, whatever the level (a study's version,
// `make run FULL=1`: LAB_LEGS, LAB_NODES, LAB_TRACE_TURNS, LAB_TRACE_MOST, LAB_ONE_WAY).
void OpticsCompute::set_ray_limits(int legs, int wavelengths, int turns, int meetings, int one_way, int tag, double lift_share) {
	static const auto asked = [](const char *name, int least, int most) {
		const char *text = std::getenv(name);
		const int n = text != nullptr ? std::atoi(text) : -1;
		return n >= least && n <= most ? n : -1;
	};
	static const int asked_legs = asked("LAB_LEGS", 1, 3), asked_nodes = asked("LAB_NODES", 1, 4), asked_turns = asked("LAB_TRACE_TURNS", 0, 7),
			asked_most = asked("LAB_TRACE_MOST", 1, 31), asked_one_way = asked("LAB_ONE_WAY", 0, 1);
	const auto of = [](int asked_value, int level_value) { return asked_value >= 0 ? asked_value : level_value; };
	const int32_t limits = (of(asked_legs, legs) << 8) | (of(asked_nodes, wavelengths) << 10) | (of(asked_turns, turns) << 13) | (of(asked_most, meetings) << 16) | (of(asked_one_way, one_way) << 21);
	// (Stage 517) The pixels are told of a lift only where it changes the limits they are given: where the environment sets
	// them (`make run FULL=1`, the screenshots), the level moves and they do not, and every pixel started again for nothing
	if (tag != level_tag_) {
		level_tag_ = tag;
		lift_given_ = limits != limits_given_;
		limits_tag_ += lift_given_ ? 1 : 0;
	}
	// (Stage 521) and they take it up in turns, so much of the screen by now (LAB_LIFT_TURNS=0: at once, for timing)
	static const bool turns_asked = std::getenv("LAB_LIFT_TURNS") == nullptr || std::atoi(std::getenv("LAB_LIFT_TURNS")) != 0;
	lift_share_ = lift_given_ && turns_asked ? static_cast<float>(lift_share) : 1.0f;
	limits_given_ = limits;
	limit_bits_ = limits | ((limits_tag_ & 63) << 22);
}

// (Stage 484) the frame's load: the pixels read by their own rays (the rectangles'), what a view's cost follows
void OpticsCompute::ask_back(const godot::Callable &told) {
	if (rd_ == nullptr || !asked_.is_valid() || asking_back_) {
		return; // (one at a time)
	}
	back_rests_ = rests_;
	back_parity_ = parity_; // (run() turned it at the frame's start: the totals it names are the frame's just run)
	asking_back_ = rd_->buffer_get_data_async(asked_, told, 0, 48) == godot::OK;
}

void OpticsCompute::take_asked(const godot::PackedByteArray &bytes) {
	constexpr uint32_t ARRIVED_A_FRAME = 12288u; // (the shader's)
	asking_back_ = false;
	uint32_t total[12] = {};
	if (bytes.size() != 48) {
		return;
	}
	std::memcpy(total, bytes.ptr(), 48);
	// the budget's three kinds of work: the corrections' points, the beams traced, the pixels to colour again (the
	// shader's RAY_POINTS_A_BEAM and RAY_POINTS_A_COLOUR)
	rays_asked_.store(double(total[2 + back_parity_]) + 8.0 * double(total[4 + back_parity_]) + 2.0 * double(total[11]), std::memory_order_relaxed);
	if (back_rests_ == rests_ && total[7 + back_parity_] < ARRIVED_A_FRAME) {
		arriving_.store(false, std::memory_order_relaxed); // (the last of them traced: a frame's turn holds all that are left)
	}
}

double OpticsCompute::ray_load() const {
	double pixels = 0.0;
	for (size_t i = 0; i + 3 < rectangles_.size(); i += 4) {
		const double across = std::min(static_cast<float>(width_), rectangles_[i + 2]) - std::max(0.0f, rectangles_[i]);
		const double down = std::min(static_cast<float>(height_), rectangles_[i + 3]) - std::max(0.0f, rectangles_[i + 1]);
		pixels += std::max(0.0, across) * std::max(0.0, down);
	}
	return pixels;
}

// (Stage 549) The parts of the screen no open panel hides: the screen beside the panels' boxes, as few parts as they cut
// it into (a method since Stage 578: a body's carry runs over them too).
std::vector<std::array<int32_t, 4>> OpticsCompute::seen_parts() const {
	std::vector<std::array<int32_t, 4>> seen{ { 0, 0, width_, height_ } };
	for (size_t i = 0; i + 3 < covers_.size(); i += 4) {
		const int32_t c[4] = { static_cast<int32_t>(covers_[i]), static_cast<int32_t>(covers_[i + 1]), static_cast<int32_t>(covers_[i + 2]), static_cast<int32_t>(covers_[i + 3]) };
		std::vector<std::array<int32_t, 4>> parts;
		for (const std::array<int32_t, 4> &r : seen) {
			const int32_t t = std::clamp(c[1], r[1], r[3]), b = std::clamp(c[3], t, r[3]);
			for (const std::array<int32_t, 4> &p : { std::array<int32_t, 4>{ r[0], r[1], r[2], t }, { r[0], b, r[2], r[3] }, { r[0], t, std::clamp(c[0], r[0], r[2]), b }, { std::clamp(c[2], r[0], r[2]), t, r[2], b } }) {
				if (p[2] > p[0] && p[3] > p[1]) {
					parts.push_back(p);
				}
			}
		}
		seen = std::move(parts);
	}
	return seen;
}

void OpticsCompute::restart() {
	if (rd_ != nullptr) {
		rd_->texture_clear(state_[1], godot::Color(-1, -1, -1, -1), 0, 1, 0, 1);
		rest_forget();
		carry_due_ = false; // (Stage 578: every history starts again: nothing to carry)
	}
}

// (Stage 550) The pixels' states are another's than the passes left them (a history started again, a view's change): no
// tile is at rest, and every corner is looked at again
void OpticsCompute::rest_forget() {
	if (rest_.is_valid()) {
		rd_->buffer_clear(rest_, 0, static_cast<uint32_t>((width_ + GROUP_X - 1) / GROUP_X * ((height_ + GROUP_Y - 1) / GROUP_Y) * 16));
	}
	squares_asked_ = 0;
}

void OpticsCompute::run(double budget, bool again) {
	if (rd_ == nullptr || !have_scene_ || !ready()) {
		return;
	}
	// (Stage 197) a pass newly compiled: every pixel's history starts again (what it showed was the screen pass's)
	if (const int built_now = compiled(); built_now != seen_built_) {
		seen_built_ = built_now;
		restart();
	}
	if (carry_due_) {
		carry(); // (Stage 578: what moved straight since the scene these passes had takes its picture with it)
	}
	if (again) {
		--frame_;
		parity_ = 1 - parity_;
	} else {
		// this frame adds its asks into the other total, which starts from nothing
		rd_->buffer_clear(asked_, static_cast<uint32_t>(4 * (1 - parity_)), 4);
		rd_->buffer_clear(asked_, static_cast<uint32_t>(4 * (3 - parity_)), 4);
		rd_->buffer_clear(asked_, static_cast<uint32_t>(4 * (5 - parity_)), 4);
		rd_->buffer_clear(asked_, static_cast<uint32_t>(4 * (8 - parity_)), 4);
		rd_->buffer_clear(asked_, static_cast<uint32_t>(4 * (10 - parity_)), 4);
		rd_->buffer_clear(asked_, static_cast<uint32_t>(4 * (14 - parity_)), 4); // (Stage 583)
		rd_->buffer_clear(asked_, static_cast<uint32_t>(4 * (17 - parity_)), 4); // (Stage 1759)
	}
	if (unkept_ != unkept_sent_) {
		// (Stage 382) how many pixels have no record in the pool: their full steps' stride (unkept_turn)
		const uint32_t count = static_cast<uint32_t>(std::min<int64_t>(unkept_, UINT32_MAX));
		godot::PackedByteArray bytes;
		bytes.resize(4);
		std::memcpy(bytes.ptrw(), &count, 4);
		rd_->buffer_update(asked_, 24, 4, bytes);
		unkept_sent_ = unkept_;
	}
	phase_moved_ = show_again_ ? 1 : phase_moved_; // (Stage 549: the bubbles a panel hid, at the phase now)
	stamp_ = stamp_ % 8000000 + 1; // (a float holds it and a half more exactly, Stage 495; 0 is no run)
	// (Stage 90) the frame's seconds, for the exposure's step: none for a frame run again. (Stage 280) the host's frame's,
	// as it gave them (set_frame_seconds): a play's exposure steps alike at every run
	const float dt = again || !ran_ ? 0.0f : static_cast<float>(std::clamp(frame_s_, 0.0, 0.1));
	ran_ = true;
	const bool lean = lean_on();
	if (lean) {
		// (Stage 201) the lean pass's lists empty: no groups, one and one, nothing in them
		static const uint32_t empty[8] = { 0, 1, 1, 0, 0, 1, 1, 0 };
		godot::PackedByteArray bytes;
		bytes.resize(sizeof empty);
		std::memcpy(bytes.ptrw(), empty, sizeof empty);
		rd_->buffer_update(left_, 0, sizeof empty, bytes);
	}
	// (Stage 221) no corrections put apart yet: each list's, the pixels pending. (Stage 352: LAB_APART=0 is no more: the
	// full passes have no corrections' tracing of their own)
	const bool apart = true;
	// (Stage 407) and the lean pass's too; LAB_LEAN_APART=0: the lean pass puts none apart (a pixel that takes corrections
	// left to the full pass, as before), for timing the two
	static const bool lean_apart = std::getenv("LAB_LEAN_APART") == nullptr || std::string(std::getenv("LAB_LEAN_APART")) != "0";
	if (jobs_.is_valid()) {
		static const uint32_t none[16] = { 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 0, 0, 0 };
		godot::PackedByteArray cleared;
		cleared.resize(sizeof none);
		std::memcpy(cleared.ptrw(), none, sizeof none);
		rd_->buffer_update(jobs_, 0, sizeof none, cleared);
	}
	// (a list's corrections are put apart once its correction pass and the finishing pass are built)
	const bool finishing = apart && jobs_.is_valid() && built(FINISH) && uniforms_[FINISH].is_valid();
	const bool apart_list[2] = { finishing && built(CORRECT) && uniforms_[CORRECT].is_valid(), finishing && built(CORRECT_GROUPS) && uniforms_[CORRECT_GROUPS].is_valid() };
	// (Stage 197) a rectangle whose passes are still compiling (its corners', its beams', and with Stage 201's lean pass
	// its lean beams'): this frame's rectangles all left to the screen's pass, which takes their pixels too (plainer:
	// without the reading by their own rays); every history starts again whenever that changes
	bool plain = false;
	for (size_t i = 0; i + 3 < rectangles_.size(); i += 4) {
		const bool grouped = groups_ && i / 4 < rectangle_groups_.size() && rectangle_groups_[i / 4] != 0;
		// (Stage 349: a pass usable, its set made: one compiled between upload() and here bound none, its frame lost)
		plain = plain || !usable(grouped ? CORNERS_GROUPS : CORNERS) || !usable(grouped ? BEAMS_GROUPS : BEAMS) ||
				(lean && !usable(grouped ? BEAMS_GROUPS_LEAN : BEAMS_LEAN)) ||
				(apart && !apart_list[grouped ? 1 : 0]) || // (Stage 352: its corrections are its parts' passes' alone)
				(relay_pool_ > 0 && !usable(RELAY)); // (Stage 430: a display's record is the relay pass's alone)
	}
	if (plain != plain_) {
		plain_ = plain;
		restart();
	}
	// (Stage 221) LAB_PASS_TIMES: each pass's time on the GPU, a line a frame: the list ended at each pass and the device
	// waited for (Metal's timestamps read nothing through Godot's device), and how many pixels the lean pass listed
	static const bool pass_times = std::getenv("LAB_PASS_TIMES") != nullptr;
	// (Stage 272) LAB_PASS_TIMES=frame: the list whole, waited for once at its end (its time in the line's last place,
	// the meter's): what the waits between the passes add to them is the two's difference (tools/pass_times.py --whole)
	static const bool whole_list = pass_times && std::string(std::getenv("LAB_PASS_TIMES")) == "frame";
	const auto stall_ms = [&]() {
		rd_->buffer_get_data(asked_, 0, 4);
		return static_cast<double>(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()) / 1000.0;
	};
	double pt[6] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 }; // the screen, the corners, the lean pass, the full pass, the meter, the corrections apart (Stage 221)
	double pt_last = pass_times ? stall_ms() : 0.0;
	int64_t list = rd_->compute_list_begin();
	const auto cut = [&](int slot) {
		if (pass_times && !whole_list) {
			rd_->compute_list_end();
			const double t = stall_ms();
			pt[slot] += t - pt_last;
			pt_last = t;
			list = rd_->compute_list_begin();
		}
	};
	// (Stage 550, GAME_SPEC §12.3 "A tile at rest") a tile with nothing to do is left alone (LAB_TILE_REST=0: every pixel
	// looked at at every frame, as before, for timing and for the pictures held to it)
	static const bool rest_asked = std::getenv("LAB_TILE_REST") == nullptr || std::atoi(std::getenv("LAB_TILE_REST")) != 0;
	const bool rest = rest_asked && lean && !plain && squares_now_ != 0;
	const int32_t limit_bits = limit_bits_ | (rest ? 2 : 0); // (Stage 484) the frame's limits, above the plain bit
	// and where no square says anything else than at the last frame, nor the limits on the rays, no corner has anything to do
	// (Stage 549: and where a panel has gone: the tiles it hid were not asked while it stood, and are in this frame alone)
	const bool corners_due = !rest || show_again_ || squares_asked_ != squares_now_ || limits_asked_ != limit_bits || lift_asked_ != lift_share_;
	squares_asked_ = rest ? squares_now_ : 0;
	limits_asked_ = limit_bits;
	lift_asked_ = lift_share_;
	const float lift_share = lift_share_; // (Stage 521; in the vector only a view's change reads)
	const auto params_of = [&](int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t kept, int32_t rect, int32_t listed, int32_t apart_now) {
		const Params params{ frame_, parity_, static_cast<float>(budget), static_cast<float>(width_ * height_), left, top, right, bottom, kept, stamp_, ray_points_, dt, { 1, 0, 0, 0 }, { 1, 0, 0, 0 }, { lift_share, 0, 0, 0 }, 0, room_level_, rect, listed, limit_bits, apart_now, phase_, phase_moved_ != 0 ? phase_span_ : -1.0f };
		godot::PackedByteArray push;
		push.resize(sizeof params);
		std::memcpy(push.ptrw(), &params, sizeof params);
		return push;
	};
	// (Stage 1332) the meter writes the eye's glare's light past the white too, once its head is made (glare())
	const bool glare_metered = glare_on();
	const auto pass_over = [&](int pass, int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t kept = -1, int32_t rect = 0) {
		const Params params{ frame_, parity_, static_cast<float>(budget), static_cast<float>(width_ * height_), left, top, right, bottom, kept, stamp_, ray_points_, dt, { 1, 0, 0, 0 }, { 1, 0, 0, 0 }, { lift_share, 0, 0, 0 }, 0, room_level_, rect, 0, (pass == SCREEN && plain ? 1 : 0) | limit_bits, pass == BEAMS || (pass == BEAMS_LEAN && lean_apart) ? int32_t(apart_list[0]) : pass == BEAMS_GROUPS || (pass == BEAMS_GROUPS_LEAN && lean_apart) ? int32_t(apart_list[1]) : pass == METER ? int32_t(glare_metered) : 0, phase_, phase_moved_ != 0 ? phase_span_ : -1.0f };
		godot::PackedByteArray push;
		push.resize(sizeof params);
		std::memcpy(push.ptrw(), &params, sizeof params);
		rd_->compute_list_bind_compute_pipeline(list, pipeline(pass));
		rd_->compute_list_bind_uniform_set(list, uniforms_[pass], 0);
		rd_->compute_list_set_push_constant(list, push, static_cast<uint32_t>(push.size()));
		// groups two pixels wide and thirty-two tall: a vessel's pixels in one column are read in the same
		// number of parts, and pixels run together wait for the one with most to do (measured: 8 x 8, 1.72 ms
		// a pass where every history starts again; 2 x 32, 1.56)
		const int gx = pass == METER ? 8 : pass == EXPOSE ? 1 : GROUP_X, gy = pass == METER ? 8 : pass == EXPOSE ? 1 : GROUP_Y;
		// (Stage 495) the beams' passes' groups from the tile the rectangle's corner is in, as their main places them
		const bool tiled = pass == BEAMS || pass == BEAMS_GROUPS || pass == BEAMS_LEAN || pass == BEAMS_GROUPS_LEAN;
		const int32_t from_x = tiled ? left - left % gx : left, from_y = tiled ? top - top % gy : top;
		rd_->compute_list_dispatch(list, static_cast<uint32_t>((right - from_x + gx - 1) / gx), static_cast<uint32_t>((bottom - from_y + gy - 1) / gy), 1);
	};
	// the whole screen, with nothing of the reading by a pixel's own rays: what a pass costs follows what its shader
	// could do (measured, Stage 21: with the other readings in it, a settled pass 0.58 ms and a restarting one 2.15;
	// without, nothing and 1.56)
	// (Stage 549) round what an open panel hides: the parts of the screen beside its boxes, as few as they cut it into
	const std::vector<std::array<int32_t, 4>> seen = seen_parts();
	glare_seen_moved_ = glare_seen_moved_ || seen != glare_seen_; // (Stage 1332: a panel opened or closed: the glare's light written over the whole screen again)
	glare_seen_ = seen;
	const auto pass_seen = [&](int pass) {
		for (const std::array<int32_t, 4> &r : seen) {
			pass_over(pass, r[0], r[1], r[2], r[3]);
		}
	};
	pass_seen(SCREEN);
	cut(0);
	// then, over the rectangles where pixels can be read by their own rays: the corners of their pixels first (Stage
	// 33), then the pixels (Stage 29).
	// (Stage 96) Every rectangle's corners, then every rectangle's pixels, with a barrier between the two alone. A
	// corner is traced for what stands at its place, whichever rectangle's pass comes to it, and a pixel in two
	// rectangles is the first's by where it is (the passes' rect_buffer): no pass reads what another of its kind
	// wrote. Measured on the machine (M3 Pro, Metal): a barrier, or a change of pipeline, between two dispatches
	// costs 1.2 ms whatever they cover, so a rectangle cost 2.4 ms a frame in the order corners, pixels, corners,
	// pixels; the tubes' scene (49 rectangles, a tube's one a footprint) 148 ms a frame while it settled, and 31 so.
	// (The scene lists the rectangles of a complex first, so each kind of pass is two runs of one pipeline at most.)
	// (Stage 201) and the pixels by the lean pass first, a pass without the tracer: a pixel it steps is stamped, and one
	// whose step met the tracer it puts in a list; the full pass then runs over the lists alone, its pixels packed
	// (LAB_LEAN=0: the full pass alone, over the rectangles)
	bool any_grouped = false;
	for (int phase = 0; phase < 3 && !plain; ++phase) { // (Stage 197: plain, the screen's pass took them)
		if ((phase == 1 && !lean) || (phase == 0 && !corners_due)) {
			cut(1 + phase);
			continue;
		}
		rd_->compute_list_add_barrier(list);
		if (phase == 2 && lean) {
			for (int k = 0; k < 2; ++k) {
				if (k == 1 && !any_grouped) {
					continue;
				}
				const int pass = k == 0 ? BEAMS : BEAMS_GROUPS;
				if (!built(pass)) {
					continue; // (Stage 233: still compiling, and no rectangle asked for it: its lists are empty, its pipeline not yet made)
				}
				rd_->compute_list_bind_compute_pipeline(list, pipeline(pass));
				rd_->compute_list_bind_uniform_set(list, uniforms_[pass], 0);
				const godot::PackedByteArray push = params_of(0, 0, width_, height_, -1, 0, 1, int32_t(apart_list[k]));
				rd_->compute_list_set_push_constant(list, push, static_cast<uint32_t>(push.size()));
				rd_->compute_list_dispatch_indirect(list, left_, static_cast<uint32_t>(16 * k));
			}
		}
		for (size_t i = 0; i + 3 < rectangles_.size(); i += 4) {
			const int32_t left = std::max(0, static_cast<int32_t>(rectangles_[i])), top = std::max(0, static_cast<int32_t>(rectangles_[i + 1]));
			const int32_t right = std::min(width_, static_cast<int32_t>(rectangles_[i + 2])), bottom = std::min(height_, static_cast<int32_t>(rectangles_[i + 3]));
			if (right <= left || bottom <= top) {
				continue;
			}
			const bool grouped = groups_ && i / 4 < rectangle_groups_.size() && rectangle_groups_[i / 4] != 0; // (Stage 114)
			any_grouped = any_grouped || grouped;
			if (phase == 2 && lean && i / 4 < static_cast<size_t>(RECTS_MOST)) {
				continue; // (its pixels the lean pass left are in the lists)
			}
			if (phase == 0) {
				pass_over(grouped ? CORNERS_GROUPS : CORNERS, left, top, right + 1, bottom + 1);
			} else {
				if (i / 4 >= static_cast<size_t>(RECTS_MOST)) {
					rd_->compute_list_add_barrier(list); // (past the buffer's rectangles: by the pixel's stamp, as before)
				}
				const int beams = phase == 1 ? (grouped ? BEAMS_GROUPS_LEAN : BEAMS_LEAN) : (grouped ? BEAMS_GROUPS : BEAMS);
				pass_over(beams, left, top, right, bottom, 0, static_cast<int32_t>(i / 4));
			}
		}
		// (Stage 430) the displays' records the full passes left (their pixels stamped negative), after them: over the
		// rectangles' bounds, where a scene has a display, beside the corrections (no barrier of its own where they run)
		const auto relay_over = [&]() {
			int32_t left = width_, top = height_, right = 0, bottom = 0;
			for (size_t i = 0; i + 3 < rectangles_.size(); i += 4) {
				left = std::min(left, std::max(0, static_cast<int32_t>(rectangles_[i])));
				top = std::min(top, std::max(0, static_cast<int32_t>(rectangles_[i + 1])));
				right = std::max(right, std::min(width_, static_cast<int32_t>(rectangles_[i + 2])));
				bottom = std::max(bottom, std::min(height_, static_cast<int32_t>(rectangles_[i + 3])));
			}
			if (right > left && bottom > top) {
				pass_over(RELAY, left, top, right, bottom);
			}
		};
		const bool relaying = phase == 2 && relay_pool_ > 0 && usable(RELAY);
		if (phase == 2 && (apart_list[0] || apart_list[1])) {
			// (Stage 221) the corrections the full pass put apart, a thread a ray, each list's by its own tracer; then the
			// pixels pending, their histories taking what the rays brought
			cut(3);
			rd_->compute_list_add_barrier(list);
			if (relaying) {
				relay_over();
			}
			for (int k = 0; k < 2; ++k) {
				if (!apart_list[k]) {
					continue;
				}
				const int pass = k == 0 ? CORRECT : CORRECT_GROUPS;
				rd_->compute_list_bind_compute_pipeline(list, pipeline(pass));
				rd_->compute_list_bind_uniform_set(list, uniforms_[pass], 0);
				const godot::PackedByteArray push = params_of(0, 0, width_, height_, -1, 0, 1, 0);
				rd_->compute_list_set_push_constant(list, push, static_cast<uint32_t>(push.size()));
				rd_->compute_list_dispatch_indirect(list, jobs_, static_cast<uint32_t>(16 * k));
			}
			rd_->compute_list_add_barrier(list);
			rd_->compute_list_bind_compute_pipeline(list, pipeline(FINISH));
			rd_->compute_list_bind_uniform_set(list, uniforms_[FINISH], 0);
			const godot::PackedByteArray push = params_of(0, 0, width_, height_, -1, 0, 1, 0);
			rd_->compute_list_set_push_constant(list, push, static_cast<uint32_t>(push.size()));
			rd_->compute_list_dispatch_indirect(list, jobs_, 32);
			cut(5);
		} else if (relaying) {
			rd_->compute_list_add_barrier(list);
			relay_over();
		}
		cut(1 + phase);
	}
	// (Stage 583) the over-another class's fill, where this frame carried: before the meter reads what is shown
	if (carried_now_ && fill_on()) {
		rd_->compute_list_add_barrier(list);
		fill(list);
	}
	carried_now_ = false;
	// (Stage 90) the meter over the whole screen, then the exposure's step, for the next frame's pixels
	rd_->compute_list_add_barrier(list);
	pass_seen(METER);
	metered_ = glare_metered;
	rd_->compute_list_add_barrier(list);
	const int32_t open = covers_.empty() ? 0 : 1, gone = show_again_ ? 1 : 0; // (Stage 549: told in its place's stead, one group)
	pass_over(EXPOSE, open, gone, open + 1, gone + 1);
	show_again_ = false;
	rd_->compute_list_end();
	if (pass_times) {
		const double t = stall_ms();
		pt[4] = t - pt_last;
		uint32_t listed[2] = { 0, 0 };
		if (lean) {
			const godot::PackedByteArray args = rd_->buffer_get_data(left_, 0, 32);
			std::memcpy(&listed[0], args.ptr() + 12, 4);
			std::memcpy(&listed[1], args.ptr() + 28, 4);
		}
		// the rectangles, those past the lists' (their whole area the full pass's), and the pixels in each kind
		int rects = 0, past = 0;
		long area = 0, past_area = 0;
		for (size_t i = 0; i + 3 < rectangles_.size(); i += 4) {
			const long a = static_cast<long>(std::max(0.0f, std::min(static_cast<float>(width_), rectangles_[i + 2]) - std::max(0.0f, rectangles_[i]))) *
					static_cast<long>(std::max(0.0f, std::min(static_cast<float>(height_), rectangles_[i + 3]) - std::max(0.0f, rectangles_[i + 1])));
			++rects;
			area += a;
			if (i / 4 >= static_cast<size_t>(RECTS_MOST)) {
				++past;
				past_area += a;
			}
		}
		uint32_t jobs[3] = { 0, 0, 0 }; // (Stage 221: each list's corrections put apart, the pixels pending)
		uint32_t counted[4] = { 0, 0, 0, 0 }; // (LAB_COUNT: band parts, the most of a pixel; steps, the most)
		if (jobs_.is_valid()) {
			const godot::PackedByteArray args = rd_->buffer_get_data(jobs_, 0, 64);
			std::memcpy(&jobs[0], args.ptr() + 12, 4);
			std::memcpy(&jobs[1], args.ptr() + 28, 4);
			std::memcpy(&jobs[2], args.ptr() + 44, 4);
			std::memcpy(counted, args.ptr() + 48, 16);
		}
		if (counted[0] + counted[2] > 0) {
			std::printf("PC f%d parts %u (most %u) steps %u (most %u)\n", frame_, counted[0], counted[1], counted[2], counted[3]);
		}
		// (Stage 534) what of the frame's pixels was not as it was: changed (coloured again in turns), moved or arrived (traced
		// in turns), and the count kept of the changed, which their stride is by
		const godot::PackedByteArray totals = rd_->buffer_get_data(asked_, 0, 72); // (Stage 1759: and the slipped ones' pair)
		uint32_t total[18] = {};
		std::memcpy(total, totals.ptr(), std::min(sizeof total, static_cast<size_t>(totals.size())));
		if (rest) {
			// (Stage 550) the screen's tiles: how many the screen's pass will leave alone while their squares stand, how many the
			// lean pass left alone this frame, how many have bare wall in them that the air may move
			const godot::PackedByteArray held = rd_->buffer_get_data(rest_);
			const uint32_t *tiles = reinterpret_cast<const uint32_t *>(held.ptr());
			int rests = 0, leans = 0, bares = 0, walls = 0;
			for (int64_t i = 0; i + 3 < held.size() / 4; i += 4) {
				rests += tiles[i] != 0 ? 1 : 0;
				leans += (tiles[i + 2] & 0x80000000u) != 0 ? 1 : 0;
				bares += (tiles[i + 2] & 0x20000000u) != 0 ? 1 : 0;
				walls += (tiles[i + 2] & 0x20000000u) != 0 && tiles[i] == 0 ? 1 : 0;
			}
			std::printf("PQ f%d tiles %d rest %d lean %d bare %d bare not at rest %d corners %d\n", frame_, static_cast<int>(held.size() / 16), rests, leans, bares, walls, int(corners_due));
		}
		std::printf("PW f%d changed %u moved %u kept %u (moved kept %u; over another %u, kept %u; slipped %u)\n", frame_, total[10 - parity_], total[8 - parity_], total[11], total[12], total[14 - parity_], total[15], total[17 - parity_]);
		std::printf("PT f%d screen %.2f corners %.2f lean %.2f full %.2f apart %.2f meter %.2f listed %u+%u jobs %u+%u pending %u budget %.0f rays %.0f rects %d (%ld px) past %d (%ld px)%s\n", frame_, pt[0], pt[1], pt[2], pt[3], pt[5], pt[4],
				listed[0], listed[1], jobs[0], jobs[1], jobs[2], budget, static_cast<double>(ray_points_), rects, area, past, past_area, again ? " again" : "");
	}
	parity_ = 1 - parity_;
	++frame_;
}

void OpticsCompute::anchor(const float view[4], const float room[4]) {
	if (rd_ == nullptr) {
		return;
	}
	const godot::Vector3 origin(0, 0, 0), size(width_, height_, 1);
	const godot::RID from[4] = { state_[0], state_[2], state_[3], shown_ };
	for (int i = 0; i < 4; ++i) {
		rd_->texture_copy(from[i], anchor_[i], origin, origin, size, 0, 0, 0, 0);
	}
	dispatch_resample(view, view, room, 2); // (Stage 330) folded into the room's picture at 1x
}

// (Stage 578, GAME_SPEC §12.3 "What moves is shown where it is") The scene's carries, before a frame's passes: the part of
// the screen they reach as it was (its pixels' estimate, history, noise and what they showed) copied into the anchor's
// images, which no view reads while the view rests, and the resample pass's mode 3 over that part. No tile's rest is
// forgotten: where a body moved the squares say so themselves.
void OpticsCompute::carry() {
	carry_due_ = false;
	if (rd_ == nullptr || !have_scene_ || !uniforms_[RESAMPLE].is_valid() || std::getenv("LAB_NO_CARRY") != nullptr) {
		return;
	}
	const int x0 = std::clamp(static_cast<int>(carry_box_[0]), 0, width_), y0 = std::clamp(static_cast<int>(carry_box_[1]), 0, height_);
	const int x1 = std::clamp(static_cast<int>(carry_box_[2]), 0, width_), y1 = std::clamp(static_cast<int>(carry_box_[3]), 0, height_);
	if (x1 <= x0 || y1 <= y0) {
		return;
	}
	const godot::Vector3 origin(x0, y0, 0), size(x1 - x0, y1 - y0, 1);
	const godot::RID from[4] = { state_[0], state_[2], state_[3], shown_ };
	for (int i = 0; i < 4; ++i) {
		rd_->texture_copy(from[i], anchor_[i], origin, origin, size, 0, 0, 0, 0);
	}
	// (Stage 549) what an open panel hides is stepped by no pass: a pixel is carried within one part beside the panels,
	// from a pixel of that part (one across a panel's edge waits its turn, as before)
	for (const std::array<int32_t, 4> &part : seen_parts()) {
		const int32_t left = std::max(x0, part[0]), top = std::max(y0, part[1]), right = std::min(x1, part[2]), bottom = std::min(y1, part[3]);
		if (right <= left || bottom <= top) {
			continue;
		}
		Params params{ frame_, parity_, 0.0f, static_cast<float>(width_ * height_), left, top, right, bottom, -1, stamp_, ray_points_, 0.0f, {}, {}, {}, 3, room_level_, 0, wall_tiles_at_, 0, 0, phase_, -1.0f };
		godot::PackedByteArray push;
		push.resize(sizeof params);
		std::memcpy(push.ptrw(), &params, sizeof params);
		const int64_t list = rd_->compute_list_begin();
		rd_->compute_list_bind_compute_pipeline(list, pipeline(RESAMPLE));
		rd_->compute_list_bind_uniform_set(list, uniforms_[RESAMPLE], 0);
		rd_->compute_list_set_push_constant(list, push, static_cast<uint32_t>(push.size()));
		rd_->compute_list_dispatch(list, static_cast<uint32_t>((right - left + GROUP_X - 1) / GROUP_X), static_cast<uint32_t>((bottom - top + GROUP_Y - 1) / GROUP_Y), 1);
		rd_->compute_list_end();
	}
	++carries_;
	carried_now_ = true;
	fill_box_ = { x0, y0, x1, y1 };
}

// (Stage 583, GAME_SPEC §12.3 "What moves is shown where it is": over another) The fill: the resample pass's mode 4 over
// what the frame's carries reached, in the frame's list after its tracing (LAB_URGENT_FILL=0: none, for a comparison)
bool OpticsCompute::fill_on() const {
	const char *on = std::getenv("LAB_URGENT_FILL");
	return on == nullptr || std::string(on) != "0";
}
void OpticsCompute::fill(int64_t list) {
	const int32_t x0 = fill_box_[0], y0 = fill_box_[1], x1 = fill_box_[2], y1 = fill_box_[3];
	for (const std::array<int32_t, 4> &part : seen_parts()) {
		const int32_t left = std::max(x0, part[0]), top = std::max(y0, part[1]), right = std::min(x1, part[2]), bottom = std::min(y1, part[3]);
		if (right <= left || bottom <= top) {
			continue;
		}
		Params params{ frame_, parity_, 0.0f, static_cast<float>(width_ * height_), left, top, right, bottom, -1, stamp_, ray_points_, 0.0f, {}, {}, {}, 4, room_level_, 0, wall_tiles_at_, 0, 0, phase_, -1.0f };
		godot::PackedByteArray push;
		push.resize(sizeof params);
		std::memcpy(push.ptrw(), &params, sizeof params);
		rd_->compute_list_bind_compute_pipeline(list, pipeline(RESAMPLE));
		rd_->compute_list_bind_uniform_set(list, uniforms_[RESAMPLE], 0);
		rd_->compute_list_set_push_constant(list, push, static_cast<uint32_t>(push.size()));
		rd_->compute_list_dispatch(list, static_cast<uint32_t>((right - left + GROUP_X - 1) / GROUP_X), static_cast<uint32_t>((bottom - top + GROUP_Y - 1) / GROUP_Y), 1);
	}
}

void OpticsCompute::resample(const float now[4], const float from[4], const float room[4], bool rest) {
	dispatch_resample(now, from, room, rest ? 1 : 0);
}

bool OpticsCompute::glare_on() const {
	static const bool off = std::getenv("LAB_GLARE") != nullptr && std::string(std::getenv("LAB_GLARE")) == "0"; // (for timing, and the pictures without it)
	return !off && glare_deg_ > 0.0f && glare_made_ == glare_deg_ && glare_levels_ > 0 && glare_.is_valid() && glare_args_.is_valid() && usable(GLARE);
}

void OpticsCompute::glare(const float now[4], const float from[4], const float room[4], bool moving) {
	if (rd_ == nullptr || !shown_.is_valid() || !seen_.is_valid()) {
		return;
	}
	if (glare_deg_ > 0.0f && glare_deg_ != glare_made_ && glare_.is_valid()) {
		// the head at the eye's angle a pixel now (its fit some milliseconds: made again only when the view's scale moves)
		float head[CG_OPTICS_GLARE_HEAD];
		if (cg_optics_glare_head(glare_deg_, width_, height_, head, CG_OPTICS_GLARE_HEAD) == CG_OK) {
			godot::PackedByteArray bytes;
			bytes.resize(sizeof head);
			std::memcpy(bytes.ptrw(), head, sizeof head);
			rd_->buffer_update(glare_, 0, sizeof head, bytes);
			glare_levels_ = static_cast<int>(head[CG_OPTICS_GLARE_MOST + 1]);
			glare_made_ = glare_deg_;
		}
	}
	if (!glare_on()) {
		rd_->texture_copy(shown_, seen_, godot::Vector3(), godot::Vector3(), godot::Vector3(static_cast<float>(width_), static_cast<float>(height_), 1.0f), 0, 0, 0, 0);
		return;
	}
	static const bool pass_times = std::getenv("LAB_PASS_TIMES") != nullptr;
	const auto waited_s = [&]() {
		rd_->buffer_get_data(asked_, 0, 4);
		return clock_s();
	};
	const double from_s = pass_times ? waited_s() : 0.0;
	// (LAB_PASS_TIMES=glare: each step waited for, its milliseconds by its mode, a line a frame)
	static const bool step_times = pass_times && std::string(std::getenv("LAB_PASS_TIMES")) == "glare";
	double by_mode[6] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };
	double step_from = from_s;
	int64_t list = rd_->compute_list_begin();
	rd_->compute_list_bind_compute_pipeline(list, pipeline(GLARE));
	rd_->compute_list_bind_uniform_set(list, uniforms_[GLARE], 0);
	// (LAB_GLARE_PROBE=N: every N-th frame the light past white and the veil read back and held to the reference, and with
	// no light past white the picture with the glare to the one without it: a line each, `glare held` / `glare same`)
	static const int probe = std::getenv("LAB_GLARE_PROBE") != nullptr ? std::max(1, std::atoi(std::getenv("LAB_GLARE_PROBE"))) : 0;
	static int probe_frames = 0;
	const bool probing = probe > 0 && ++probe_frames % probe == 0;
	const auto step = [&](int mode, int level) {
		Params params{ frame_, parity_, 0.0f, static_cast<float>(width_ * height_), 0, 0, width_, height_, -1, stamp_, ray_points_, 0.0f, {}, {}, {}, mode, room_level_, level, moving ? 1 : 0, 0, probing ? 1 : 0, phase_, -1.0f };
		std::copy(now, now + 4, params.view_now);
		std::copy(from, from + 4, params.view_from);
		std::copy(room, room + 4, params.room);
		godot::PackedByteArray push;
		push.resize(sizeof params);
		std::memcpy(push.ptrw(), &params, sizeof params);
		rd_->compute_list_set_push_constant(list, push, static_cast<uint32_t>(push.size()));
		const int w = (width_ + (1 << level) - 1) >> level, h = (height_ + (1 << level) - 1) >> level;
		if (mode == 5) {
			rd_->compute_list_dispatch(list, 1, 1, 1);
		} else if (mode == 0 || mode == 4) {
			rd_->compute_list_dispatch(list, static_cast<uint32_t>((w + GROUP_X - 1) / GROUP_X), static_cast<uint32_t>((h + GROUP_Y - 1) / GROUP_Y), 1);
		} else {
			rd_->compute_list_dispatch_indirect(list, glare_args_, static_cast<uint32_t>(16 + 16 * level)); // (none if nothing is past the white)
		}
		rd_->compute_list_add_barrier(list);
		if (step_times) {
			rd_->compute_list_end();
			const double t = waited_s();
			by_mode[mode] += t - step_from;
			step_from = t;
			list = rd_->compute_list_begin();
			rd_->compute_list_bind_compute_pipeline(list, pipeline(GLARE));
			rd_->compute_list_bind_uniform_set(list, uniforms_[GLARE], 0);
		}
	};
	// (the per-pixel source's order: the light past white, the levels' means up, each level across and down from the last,
	// then the finest's across, its veil and the picture)
	if (moving || !metered_ || glare_seen_moved_) {
		step(0, 0); // (at rest the meter wrote it, from what it read, where the screen is seen)
	}
	metered_ = false;
	glare_seen_moved_ = false;
	step(5, 0);
	for (int l = 1; l < glare_levels_; ++l) {
		step(1, l);
	}
	for (int l = glare_levels_ - 1; l >= 1; --l) {
		step(2, l);
		step(3, l);
	}
	step(2, 0);
	step(4, 0);
	rd_->compute_list_end();
	if (pass_times) {
		std::printf("glare: %.3f ms (%d levels)", (waited_s() - from_s) * 1000.0, glare_levels_);
		if (step_times) {
			std::printf("; the light %.3f, means %.3f, across %.3f, down %.3f, shown %.3f", by_mode[0] * 1000.0, by_mode[1] * 1000.0, by_mode[2] * 1000.0, by_mode[3] * 1000.0, by_mode[4] * 1000.0);
		}
		std::printf("\n");
	}
	if (probing) {
		probe_scale_ = now[0]; // (Stage 1751: the view's scale the probe saw, the zoom's check by it)
		probe_glare();
	}
}

// (Stage 1332) LAB_GLARE_PROBE: the GPU's glare held to the reference (cg_optics_glare_held), or its picture to the passes'
void OpticsCompute::probe_glare() {
	const int64_t n = int64_t(width_) * height_;
	int64_t at = 0;
	for (int l = 0; l < glare_levels_; ++l) {
		at += int64_t((width_ + (1 << l) - 1) >> l) * ((height_ + (1 << l) - 1) >> l);
	}
	const int64_t veil_at = at + 2 * n + (at - n); // (glare_u(levels))
	const auto colours = [&](int64_t from) {
		const godot::PackedByteArray bytes = rd_->buffer_get_data(glare_, static_cast<uint32_t>(4 * CG_OPTICS_GLARE_HEAD + 8 * from), static_cast<uint32_t>(8 * n));
		std::vector<float> out(static_cast<size_t>(3 * n));
		const uint32_t *v = reinterpret_cast<const uint32_t *>(bytes.ptr());
		for (int64_t i = 0; i < n; ++i) {
			const godot::Vector2 a = half_pair(v[2 * i]), b = half_pair(v[2 * i + 1]);
			out[static_cast<size_t>(3 * i)] = a.x, out[static_cast<size_t>(3 * i + 1)] = a.y, out[static_cast<size_t>(3 * i + 2)] = b.x;
		}
		return out;
	};
	const std::vector<float> excess = colours(0), veil = colours(veil_at);
	cg_optics_glare_check check{};
	check.size = sizeof check;
	if (cg_optics_glare_held(excess.data(), veil.data(), width_, height_, glare_deg_, &check) != CG_OK) {
		return;
	}
	if (check.row >= 0) {
		std::printf("glare held [%s]: worst %.4f at %.4f deg a pixel, row %d, edge %d; drawn", probe_mark_.c_str(), static_cast<double>(check.worst), static_cast<double>(glare_deg_), check.row, check.edge);
		for (int k = 0; k < 5; ++k) {
			std::printf(" %.5g/%.5g", static_cast<double>(check.drawn[k]), static_cast<double>(check.reference[k]));
		}
		// (Stage 1751) and how much light is past the white, where: a flame's ghost is light past it where none is shown
		int64_t past = 0;
		double light = 0.0;
		for (int64_t i = 0; i < n; ++i) {
			const float e = excess[static_cast<size_t>(3 * i)] + excess[static_cast<size_t>(3 * i + 1)] + excess[static_cast<size_t>(3 * i + 2)];
			past += e > 0.0f ? 1 : 0;
			light += static_cast<double>(e);
		}
		std::printf("; past white %lld px, light %.5g; the scale %.5g\n", static_cast<long long>(past), light, static_cast<double>(probe_scale_));
	} else {
		const godot::PackedByteArray a = rd_->texture_get_data(shown_, 0), b = rd_->texture_get_data(seen_, 0);
		int64_t apart = 0;
		for (int64_t i = 0; i + 3 < a.size() && i + 3 < b.size(); i += 4) {
			apart += (a[i] != b[i] || a[i + 1] != b[i + 1] || a[i + 2] != b[i + 2] || a[i + 3] != b[i + 3]) ? 1 : 0;
		}
		std::printf("glare same [%s]: %lld of %lld pixels apart (nothing past white)\n", probe_mark_.c_str(), static_cast<long long>(apart), static_cast<long long>(n));
	}
	std::fflush(stdout);
}

void OpticsCompute::dispatch_resample(const float now[4], const float from[4], const float room[4], int mode) {
	if (rd_ == nullptr || !have_scene_ || !uniforms_[RESAMPLE].is_valid()) {
		return;
	}
	const bool rest = mode == 1;
	carry_due_ = false; // (Stage 578: the view moved: every pixel is carried by it, and the anchor's images are its)
	show_again_ = show_again_ || (rest && !covers_.empty()); // (Stage 549: what a panel hid, carried into sight by the view)
	if (mode != 2) { // (mode 2 folds the room's picture alone)
		rest_forget();
	}
	Params params{ frame_, parity_, 0.0f, static_cast<float>(width_ * height_), 0, 0, width_, height_, -1, stamp_, ray_points_, 0.0f, {}, {}, {}, mode, room_level_, 0, wall_tiles_at_, 0, 0, phase_, -1.0f }; // (Stage 333: listed, the wall's tiles)
	std::copy(now, now + 4, params.view_now);
	std::copy(from, from + 4, params.view_from);
	std::copy(room, room + 4, params.room);
	godot::PackedByteArray push;
	push.resize(sizeof params);
	std::memcpy(push.ptrw(), &params, sizeof params);
	// (Stage 534) LAB_PASS_TIMES: what a view's change costs beside a frame's passes, a line each time (PR: its mode, 0 the
	// picture carried while the view moves, 1 the pixels' state at its rest, 2 the room's picture at 1x; its milliseconds)
	static const bool pass_times = std::getenv("LAB_PASS_TIMES") != nullptr;
	const auto waited_s = [&]() {
		rd_->buffer_get_data(asked_, 0, 4);
		return clock_s();
	};
	const double from_s = pass_times ? waited_s() : 0.0;
	const int64_t list = rd_->compute_list_begin();
	rd_->compute_list_bind_compute_pipeline(list, pipeline(RESAMPLE));
	rd_->compute_list_bind_uniform_set(list, uniforms_[RESAMPLE], 0);
	rd_->compute_list_set_push_constant(list, push, static_cast<uint32_t>(push.size()));
	rd_->compute_list_dispatch(list, static_cast<uint32_t>((width_ + GROUP_X - 1) / GROUP_X), static_cast<uint32_t>((height_ + GROUP_Y - 1) / GROUP_Y), 1);
	rd_->compute_list_end();
	if (pass_times) {
		std::printf("PR mode %d %.2f ms\n", mode, (waited_s() - from_s) * 1000.0);
	}
	if (rest) {
		++rests_; // (Stage 511)
		arriving_.store(true, std::memory_order_relaxed);
		// The first frame at the view reads its budget's scale from the last frame's asks, which were a still
		// picture's: as though every pixel asks a fresh start's points, so that frame's batches keep to the budget
		// too. (Each pixel whose history starts again still reads its estimate whole: where a screen fills the room's
		// part of the screen, that first frame takes 250 ms on the machine measured; docs/TDD_42_VIEWER.md, Open.)
		const uint32_t fresh = static_cast<uint32_t>(width_ * height_) * 64u;
		godot::PackedByteArray total;
		total.resize(4);
		std::memcpy(total.ptrw(), &fresh, 4);
		rd_->buffer_update(asked_, static_cast<uint32_t>(4 * parity_), 4, total);
		// (Stage 511) and the rays' own: at rest nothing asked, so the first frame with its pixels' asks gave every one of
		// them its batch whole, whatever the budget (the tubes' at 3.8x: 248,000 points, 29 ms)
		const uint32_t rays = static_cast<uint32_t>(std::min(ray_load() * 64.0, 4.0e9));
		std::memcpy(total.ptrw(), &rays, 4);
		rd_->buffer_update(asked_, static_cast<uint32_t>(4 * (2 + parity_)), 4, total);
		// and as many pixels to trace as the rectangles have, so the first frame's turns are of so many (arrived_turn)
		const uint32_t carried = static_cast<uint32_t>(std::min(ray_load(), 4.0e9));
		std::memcpy(total.ptrw(), &carried, 4);
		rd_->buffer_update(asked_, static_cast<uint32_t>(4 * (7 + parity_)), 4, total);
	}
}

} // namespace chem_godot
