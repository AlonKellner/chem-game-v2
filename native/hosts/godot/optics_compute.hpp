// The optical pass on the GPU (GAME_SPEC §12.2): the per-pixel source
// (native/game/shader/optics_pixel.glsl, copied to res://shaders) wrapped as a
// compute shader and run over the whole screen every frame (and, compiled with
// the reading by a pixel's own rays, over the rectangles of what bends). Each pixel's state
// (its history, content key, fixed estimate, noise) lives in four float images
// on the GPU and is updated in place; the screen's total ask for points is
// summed on the GPU for the next frame's budget. Nothing is waited for (Stage
// 511: the rays' total comes back a few frames late, for the governor).
#pragma once

#include "chem_api.h"
#include "kept_tiles.hpp"

#include <godot_cpp/classes/rd_shader_source.hpp>
#include <godot_cpp/classes/rendering_device.hpp>
#include <godot_cpp/classes/texture2drd.hpp>
#include <godot_cpp/variant/rid.hpp>
#include <godot_cpp/variant/string.hpp>

#include <array>
#include <atomic>
#include <mutex>
#include <thread>
#include <string>
#include <vector>

namespace chem_godot {

class OpticsCompute {
public:
	static constexpr int WIDTH = 1920, HEIGHT = 1080;

	OpticsCompute() = default;
	~OpticsCompute();
	OpticsCompute(const OpticsCompute &) = delete;
	OpticsCompute &operator=(const OpticsCompute &) = delete;

	static constexpr int PASS_COUNT = 15; // (held to the passes' own count below: Stage 221 made thirteen, this said ten; Stage 430 fourteen; Stage 1332 fifteen)
	// Builds the passes from the per-pixel source; false (and why) where there is no RenderingDevice (the headless and
	// Compatibility renderers) or no source. (Stage 197) The passes compile on threads of their own (Metal's compile
	// of a pass is minutes when its cache has not the source, and Godot's Metal driver keeps no pipeline cache), so the
	// window opens at once: ready() once the passes over the whole screen are compiled (a frame runs), complete() once
	// every one is; a rectangle whose own passes are not yet compiled shows what the screen's pass gives it, and each
	// pass compiled starts every pixel's history again. LAB_COMPILE_THREADS: how many compile at once (4, Stage 352).
	// (Stage 255: its pixels width x height, at most the screen's; LAB_PASS_SCALE's probe)
	bool open(const godot::String &pixel_source, godot::String &why, int width = WIDTH, int height = HEIGHT);
	// (Stage 255, GAME_SPEC §13.17) a pass of its own beside `programs` (opened, outliving it): its passes are those
	// (compiled once, there), its pixels width x height (at most the screen's), every pixel's state its own; ready and
	// complete as they are. A side-by-side screen's, at half the pixels each way.
	bool open_beside(const OpticsCompute &programs, int width, int height, godot::String &why);
	bool ready() const;
	// (Stage 517) its pixels' history and fixed estimate, as the GPU holds them (rgba32f, a pixel a vec4): read back, the
	// frame waiting for them (a picture's check alone, O45)
	void pixels_held(godot::PackedByteArray &history, godot::PackedByteArray &estimate) const;
	godot::PackedByteArray shown_pixels() const; // (Stage 578) what the pass shows now: LAB_TEAR
	bool complete() const;
	// (Stage 349) whether the passes over a rectangle's pixels are compiled: its corners', its beams' and (Stage 201's,
	// LAB_LEAN) its lean beams'; `groups`: those compiled with OPTICS_GROUPS. Where a frame's rectangle's are not, run()
	// leaves every rectangle to the screen's pass, and the lab paints their bodies flat over it (cg_ui_set_passes_ready)
	bool rays_built(bool groups) const;
	int compiled() const { return programs_ != nullptr ? programs_->compiled() : built_count_.load(std::memory_order_acquire); }
	int width() const { return width_; }
	int height() const { return height_; }
	// (Stage 197) a pass that did not compile, and why (the host then closes it)
	bool failed(godot::String &why) const;
	void close() { release(); }
	// (Stage 187) the rays' budget for the frames after (the governor's); its ceiling, what it was opened with
	void set_ray_points(double points) { ray_points_ = static_cast<float>(points); }
	// (Stage 484) the limits on a ray the passes are given, and the level's tag; the pixels read by their own rays
	void set_ray_limits(int legs, int wavelengths, int turns, int meetings, int one_way, int tag, double lift_share);
	double ray_load() const;
	// (Stage 511) what the pixels asked of the rays' budget, points: read back of the passes' totals without waiting (a few
	// frames late; under 0: not known yet). ask_back: after a run, `told` is called with the totals' bytes; take_asked:
	// with them, the same thread
	void ask_back(const godot::Callable &told);
	void take_asked(const godot::PackedByteArray &bytes);
	double rays_asked() const { return rays_asked_.load(std::memory_order_relaxed); }
	// and whether that frame's pixels were still traced in turns, the view just come to rest
	bool arriving() const { return arriving_.load(std::memory_order_relaxed); }
	// (Stage 280) the seconds the next frame stands for, for the exposure's step: the host's frame's (a play's
	// 1/120 s whatever the machine makes of it), not the machine's clock between two runs
	void set_frame_seconds(double seconds) { frame_s_ = seconds; }
	double ray_ceiling() const { return ray_ceiling_; }
	double ray_points() const { return ray_points_; }
	// The scene's buffers, when its revision has moved; its wall's table and its shapes, when theirs have.
	void upload(const cg_optics &optics);
	// One frame over the screen, `budget` points a pixel at most (on the render thread). `again`: the
	// same frame run once more, for timing (no new total of asks, the same frame number).
	void run(double budget, bool again = false);
	// Every pixel's history starts again next frame (for timing the worst frame).
	void restart();
	// (Stage 90) the display's exposure the pixels are shown at, read back from the GPU (1 before any frame), for a
	// comparison of the picture with the truth
	float exposure() const;
	// (Stage 442) what the last frame left unsettled, read back from the GPU (the device waited for): the asks it summed
	// (the pixels' and the rays') and the beams it put off; none, nothing stepped asked for more (-1: no pass)
	int64_t unsettled() const;
	// (Stage 442) asked once a frame: whether the pass has settled, nothing unsettled for SETTLED_FRAMES frames in a
	// row (a change shows in the asks within a frame or two), and a turn's frames more where pixels with no kept record
	// wait their turns (unkept_turn: not stepped, they ask nothing); true with no pass (nothing to wait for)
	bool settled();
	static constexpr int SETTLED_FRAMES = 8;
	// A view's change (Stage 42; GAME_SPEC §12.3): the pixels as they stand kept as the anchor (when the view starts
	// to move); and what each pixel shows carried from the anchor's, made at the view `from`, to the view `now` (each
	// (scale, x, y, 0)), tracing nothing; `rest`: its state too, as it starts again at the view now. `room`: the room's
	// part of the screen (left, top, right, bottom). (Stage 330) The anchor, made at `view`, is folded into the room's
	// picture at 1x: what a view past the anchor's shows where some view showed it (where none has, the bare wall).
	void anchor(const float view[4], const float room[4]);
	void resample(const float now[4], const float from[4], const float room[4], bool rest);
	// (Stage 1332, GAME_SPEC §12.5 "A light past the display's white") The eye's glare over what the passes have shown, the
	// frame's last: the light past the display's white (each pixel's own light at the exposure it is shown at; while the
	// view moves, its anchor's at the place it is carried from, `moving`, the views as resample takes them), its veil on
	// a pyramid fitted to CIE 135 (cg_optics_glare_head) at upload's eye_deg_per_px, the picture shown with it. With no
	// glare pass yet, or no angle, what the passes showed, as it is.
	void glare(const float now[4], const float from[4], const float room[4], bool moving);
	void set_probe_mark(const std::string &mark) { probe_mark_ = mark; } // (LAB_GLARE_PROBE's lines name the play's mark)
	// What the screen shows: an RGBA8 texture, sRGB-encoded, alpha 0 where no body is (Stage 1332: with the eye's glare;
	// shown_pixels, what the passes showed).
	godot::Ref<godot::Texture2DRD> shown() const { return shown_texture_; }

private:
	void release();
	void probe_glare(); // (Stage 1332: LAB_GLARE_PROBE)
	godot::RID image(godot::RenderingDevice::DataFormat format);
	// the resample pass over the screen: 0 the view moving, 1 at rest, 2 the anchor folded into the room at 1x (Stage 330)
	void dispatch_resample(const float now[4], const float from[4], const float room[4], int mode);
	void carry(); // (Stage 578) the scene's carries, before a frame's passes
	bool fill_on() const; // (Stage 583) the over-another class's fill, after a frame's tracing (resample mode 4)
	void fill(int64_t list);
	std::vector<std::array<int32_t, 4>> seen_parts() const; // (Stage 549) the parts of the screen no open panel hides

	godot::RenderingDevice *rd_ = nullptr;
	// three passes of one source (GAME_SPEC §12.3): over the whole screen, compiled without the reading by a pixel's
	// own rays; the beams' (Stage 29), over the rectangles of the bodies whose pixels are read by it; and, before
	// that one, the corners' of those pixels (Stage 33)
	// (and, Stage 42, a view's change: what the pixels show and hold carried from one view to another)
	// (Stage 90: the meter and the exposure; Stage 114: the beams' and the corners' passes compiled with OPTICS_GROUPS, run
	// only while a body stands in another)
	enum Pass : int { SCREEN = 0, BEAMS = 1, CORNERS = 2, RESAMPLE = 3, METER = 4, EXPOSE = 5, BEAMS_GROUPS = 6, CORNERS_GROUPS = 7, BEAMS_LEAN = 8, BEAMS_GROUPS_LEAN = 9, CORRECT = 10, CORRECT_GROUPS = 11, FINISH = 12, RELAY = 13, GLARE = 14, PASSES = 15 }; // (Stage 201: the lean two; Stage 221: the corrections apart, and the pixels they finish; Stage 430: a beamed display's record stepped apart)
	static_assert(PASS_COUNT == PASSES, "PASS_COUNT (what the closing and the preparing say) is the passes' count");
	struct Params {
		int32_t frame, parity;
		float budget, pixels;
		int32_t left, top, right, bottom;
		int32_t kept, stamp; // where the rectangle's kept beams begin (the beams' pass); which run of the passes this is
		float rays; // the rays' budget: points a frame
		float dt; // (Stage 90) the frame's seconds, for the exposure's step
		float view_now[4], view_from[4], room[4]; // (a view's change, Stage 42)
		int32_t mode;
		float level; // (Stage 90) the room's light level (1: its full light)
		int32_t rect; // (Stage 96) which of the frame's rectangles the pass is over (the beams' pass)
		int32_t listed; // (Stage 201) the beams' full pass over the pixels the lean pass left (1), not a rectangle (0); (Stage 333) the resample pass's: where the wall's tiles' directory is in the wall's buffer (-1: none)
		int32_t plain; // (Stage 197) the screen's pass takes the beams' pixels too (their passes still compiling)
		int32_t apart; // (Stage 221) the full pass puts its corrections to kept beams apart, for the correction pass (1)
		float phase; // (Stage 233) the animation's phase (cg_optics.phase), and whether it moved since the frame before:
		float phase_step; // (Stage 314) -1 not; else the simulated seconds the frame stands for (cg_optics.phase_span; the
		// push constant is at its 128 bytes: eight scalars after the vectors)
	};
	godot::RID anchor_[4];
	godot::RID whole_; // what the room showed at 1x, when last seen whole (Stage 42)
	godot::RID shader_[PASSES], pipeline_[PASSES], uniforms_[PASSES];
	// (Stage 197) the passes compiling: the sources, made on the main thread; the threads, each taking the next pass
	// (ORDER); each pass's done flag (its shader and pipeline written first); what failed
	godot::Ref<godot::RDShaderSource> sources_[PASSES];
	std::vector<std::thread> compilers_;
	std::atomic<int> next_pass_{ 0 }, built_count_{ 0 };
	std::atomic<bool> built_[PASSES]{};
	int seen_built_ = 0; // (the render thread's: how many were compiled when the histories last started again)
	bool plain_ = false; // (the render thread's: the last frame left its rectangles to the screen's pass)
	mutable std::mutex failed_mutex_;
	godot::String failed_;
	double opened_at_ = 0.0;
	bool timed_ = false;
	void compile(int pass);
	// (Stage 349) a pass compiled and its set made (upload makes one for each pass compiled: a pass compiled since, not)
	bool usable(int pass) const { return built(pass) && uniforms_[pass].is_valid(); }
	bool built(int pass) const { return programs_ != nullptr ? programs_->built(pass) : built_[pass].load(std::memory_order_acquire); }
	// (Stage 255) a pass's shader and pipeline: its own, or those of the pass it stands beside (read once built)
	const godot::RID &shader(int pass) const { return programs_ != nullptr ? programs_->shader_[pass] : shader_[pass]; }
	const godot::RID &pipeline(int pass) const { return programs_ != nullptr ? programs_->pipeline_[pass] : pipeline_[pass]; }
	const OpticsCompute *programs_ = nullptr;
	int width_ = WIDTH, height_ = HEIGHT;
	void make_images(); // (each pixel's state, what it shows, the anchor's: width_ x height_)
	godot::RID corners_; // the lattice of pixel corners: three vec4s a corner (Stage 33)
	// each pixel's kept beams (Stage 33): a record for every pixel of the tiles the rectangles lie over (Stage 511), but
	// where the pool has no room for a tile: its pixels' beams are traced at every read. The screen's pool is made whole
	// at once (Stage 534), a side-by-side screen's grows with its tiles
	godot::RID kept_;
	int64_t kept_capacity_ = 0; // records
	godot::RID growing_; // (Stage 549) a larger pool, filled a piece a frame beside it
	int64_t kept_given_ = 0; // the slots it gives tiles so far (all it has, but just after it has grown)
	int64_t growing_capacity_ = 0, growing_filled_ = 0; // records
	godot::RID relay_; // the sensor displays' pixels' records (Stage 46)
	int64_t relay_capacity_ = 0, relay_pool_ = -1;
	std::atomic<double> rays_asked_{ -1.0 };
	std::atomic<bool> arriving_{ false };
	int32_t rests_ = 0, back_rests_ = 0; // the views come to rest, and how many when the totals on their way were asked
	bool asking_back_ = false; // (Stage 511) totals on their way
	int32_t back_parity_ = 0; // and which of them were the frame's
	KeptTiles kept_tiles_; // (Stage 511) where each pixel's record is
	int64_t kept_most_ = 0; // (Stage 549) the most slots the pool may have on this machine (0: not asked yet)
	int settle_frame_ = -1, settle_run_ = 0; // (Stage 442) the last frame settled() read, and how many in a row asked nothing
	int64_t unkept_ = 0, unkept_sent_ = 0; // (Stage 382) the pixels with no record in the pool, and the count the pass has
	// a pass's groups of pixels, across and down: pixels of a group wait for the one with most to do
	static constexpr int GROUP_X = 2, GROUP_Y = 32;
	std::vector<float> rectangles_; // where pixels are read by their own rays: left, top, right, bottom
	// a storage buffer and how many bytes it can hold: made anew, larger, when what it is given outgrows it
	struct Buffer {
		godot::RID rid;
		uint32_t capacity = 0;
	};
	void hold(Buffer &buffer, const float *data, int32_t floats);
	Buffer scene_, rows_, lines_, lights_, wall_, shapes_, images_;
	godot::RID asked_;
	godot::RID exposure_; // (Stage 90) the display's exposure: e, as shown, a reshow flag, the target; the meter's 16 x 9 block sums
	double frame_s_ = 0.0; // (Stage 90; Stage 280: the host's) the frame's seconds
	bool ran_ = false; // a frame has run: the first steps no exposure
	float room_level_ = 1.0f;
	float phase_ = -1.0f; // (Stage 233)
	int32_t phase_moved_ = 0;
	std::vector<float> covers_; // (Stage 549) what the open panels hide (cg_optics.covers)
	bool show_again_ = false; // and one has gone, or the view carried its place into sight, since the last run
	float phase_span_ = 0.0f; // (Stage 314)
	bool groups_ = false; // (Stage 114) whether a body stands in another: the passes compiled with OPTICS_GROUPS
	std::vector<int32_t> rectangle_groups_; // (Stage 114) each rectangle's: whether its passes run with OPTICS_GROUPS
	// (Stage 96) the frame's rectangles as the beams' pass reads them (left, top, right, bottom, on the screen), the
	// first RECTS_MOST of them: a pixel in two is stepped by the first that holds it
	static constexpr int RECTS_MOST = 1024;
	godot::RID rects_;
	// (Stage 201) the pixels the lean pass left to the full pass, packed: two lists (the passes without groups, from the
	// front; with them, from the back), each with its dispatch's arguments (groups, 1, 1, how many)
	static constexpr int LEFT_MOST = WIDTH * HEIGHT;
	// (Stage 221) the corrections traced apart: a list's jobs, a job's vec4s, the pixels pending (the shader's head says the same;
	// Stage 287: a list's room for every part a frame asks at the rays' budget, 131,072 before)
	static constexpr int JOBS_MOST = 393216, JOB_VECS = 6, PENDING_MOST = 65536;
	static_assert(JOBS_MOST >= CG_OPTICS_RAY_POINTS, "a parts' list has room for the rays' budget (Stage 287)");
	godot::RID left_;
	godot::RID jobs_; // (Stage 221)
	godot::RID rest_; // (Stage 550) what the screen's pass found of each tile (GAME_SPEC §12.3 "A tile at rest")
	uint64_t squares_now_ = 0, squares_asked_ = 0; // what the scene's squares say: as uploaded, at the last frame (0: none)
	int32_t limits_asked_ = -1;
	float lift_asked_ = -1.0f;
	void rest_forget();
	godot::RID state_[4];
	godot::RID bubbles_[2]; // (Stage 233) a pixel's bubbles as two colours: anim and tap (PixelState)
	godot::RID shown_;
	godot::RID seen_; // (Stage 1332) what the screen shows: what the passes showed, with the eye's glare
	godot::RID glare_; // (its head, then its pyramid)
	godot::RID glare_args_; // (whether anything is past the white, and the steps' groups: indirect)
	float glare_deg_ = 0.0f, glare_made_ = -1.0f; // (the eye's angle a pixel, and the head's)
	int glare_levels_ = 0;
	std::string probe_mark_;
	float probe_scale_ = 0.0f; // (Stage 1751)
	bool metered_ = false; // (the frame's meter wrote the glare's light past the white)
	std::vector<std::array<int32_t, 4>> glare_seen_; // (the parts of the screen seen when the glare's light was last written)
	bool glare_seen_moved_ = true;
	bool glare_on() const;
	static constexpr int GLARE_MOST = CG_OPTICS_GLARE_MOST;
	godot::Ref<godot::Texture2DRD> shown_texture_;
	uint64_t uploaded_ = 0, uploaded_wall_ = 0, uploaded_shapes_ = 0, uploaded_images_ = 0;
	// (Stage 333) the room's wall past the screen (cg_optics' wall_tiles), after the wall's own table in its buffer: where,
	// in vec4s (-1: none), and its revision; the two put together as they are uploaded
	int32_t wall_tiles_at_ = -1;
	uint64_t uploaded_wall_tiles_ = 0;
	std::vector<float> wall_joined_;
	bool have_scene_ = false;
	bool carry_due_ = false; // (Stage 578) the scene uploaded says carries from the one before it: carried at the next frame
	float carry_box_[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	bool carried_now_ = false; // (Stage 583: this frame carried, over fill_box_)
	std::array<int32_t, 4> fill_box_{};
	int64_t carries_ = 0; // (how many times a body's carry ran: LAB_PASS_TIMES)
	int32_t frame_ = 0;
	int32_t stamp_ = 0; // counts the runs of the passes (a pixel is stepped once in each)
	float ray_points_ = static_cast<float>(CG_OPTICS_RAY_POINTS); // the rays' budget (LAB_RAY_POINTS: another, for measuring)
	// (Stage 484) the frame's limits above the plain bit of the passes' parameters: as made, level 0's (Stage 465's five)
	int32_t limit_bits_ = (2 << 8) | (1 << 10) | (0 << 13) | (4 << 16) | (0 << 21);
	int32_t limits_given_ = limit_bits_; // (Stage 517) the limits alone, and their own tag: moved by a lift that changes them
	int level_tag_ = 0, limits_tag_ = 0;
	bool lift_given_ = false; // (Stage 521) the last move of the level's tag changed them
	float lift_share_ = 1.0f; // and how much of the screen has taken it up
	double ray_ceiling_ = CG_OPTICS_RAY_POINTS; // (Stage 187) what the governor raises it to
	int32_t parity_ = 0;
};

} // namespace chem_godot
