/* chem_api.h -- the game behind a plain C interface (GAME_SPEC §14).
 *
 * Rules of the boundary:
 *   - every struct starts with its `size` (the caller's sizeof), so a field can
 *     be added without breaking a host built against an older header;
 *   - enums are int32 and never renumbered;
 *   - the library owns all memory: a returned pointer is a borrowed view, valid
 *     until the next non-const call on the same object (or, for cg_last_error
 *     and cg_build_name, the next call on the same thread);
 *   - no exception crosses the boundary: a failure is a status, its message in
 *     cg_last_error().
 *
 * Stage 0: the build's identity and the error and log plumbing.
 * Stage 1: the built-in species and reactions.
 * Stage 7: the lab, driven by commands.
 * Stage 9: the screen: a pointer in, a draw list out.
 * Stage 145: exports, a set of named files the host writes.
 * Stage 1391: the calculator's prediction, a job off the frame.
 */
#ifndef CHEM_API_H
#define CHEM_API_H

#include <stdint.h>

#if defined(_WIN32)
#define CG_API __declspec(dllexport)
#else
#define CG_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef int32_t cg_status;
enum {
	CG_OK = 0,
	CG_ERR_INVALID_ARGUMENT = 1,
	CG_ERR_INTERNAL = 2,
	CG_ERR_REFUSED = 3, /* the command was refused; the lab is as it was (cg_last_error says why) */
	CG_ERR_INVARIANT = 4 /* an invariant failed; the lab takes no more commands */
};

/* The C API's own version: bumped when a host must change to keep working. */
#define CG_API_VERSION 1
CG_API int32_t cg_api_version(void);

/* "chem-game-v2 <GAME_SPEC version>" */
CG_API const char *cg_build_name(void);

/* (Stage 1225, GAME_SPEC §4.1 "A model") The engine's version, "MAJOR.MINOR" ("1.0"): the laws' forms, the tables'
 * formats and the interfaces a model fills. It moves apart from the build's (cg_build_name) and from a model's: a model
 * declares the least engine it needs, and is read by an engine of its own MAJOR and of its own MINOR or more. */
CG_API const char *cg_engine_version(void);

/* (Stage 1240, GAME_SPEC §13.25) A string's width in pixels at `size` in a face (0 the regular, 1 the bold: a run's
 * CG_DRAW_TEXT w less one), as the screen measures it (lab/text_metrics.hpp: the sum of its characters' advances in the
 * bundled font): what a host's own measure of a run, drawn as CG_DRAW_TEXT says, is held to (its 1 px gate). */
CG_API double cg_text_width(const char *utf8, float size, int32_t face);

/* The message of the calling thread's last failed call ("" if none). */
CG_API const char *cg_last_error(void);

/* Where the library's reports go (an invariant violation in a release build,
 * GAME_SPEC §4.4). A null sink restores the default, stderr. */
typedef void (*cg_log_fn)(void *user, const char *message);
CG_API void cg_set_log(cg_log_fn fn, void *user);

/* Stage 0 self-check, for a host's smoke test: reports `message` through the
 * log sink and fails with it. Returns CG_ERR_INVALID_ARGUMENT on null. */
CG_API cg_status cg_debug_report(const char *message);

/* ---- the built-in tables (GAME_SPEC §4.1): the species the game ships and its
 * reactions, each balanced in every element and in charge. */

enum {
	CG_PHASE_SOLID = 0,
	CG_PHASE_LIQUID = 1,
	CG_PHASE_GAS = 2,
	CG_PHASE_AQUEOUS = 3
};

typedef struct cg_species_info {
	uint32_t size; /* sizeof(cg_species_info), set by the caller */
	int32_t phase; /* CG_PHASE_* */
	int32_t charge;
	const char *id; /* "water" */
	const char *formula; /* "H2O" */
	double molar_mass; /* g/mol, derived from the formula */
} cg_species_info;

CG_API int32_t cg_species_count(void);
/* The strings are valid for the life of the library. */
CG_API cg_status cg_species_get(int32_t index, cg_species_info *out);

CG_API int32_t cg_reaction_count(void);
/* "malachite_decomposition"; NULL (and cg_last_error) for a bad index. */
CG_API const char *cg_reaction_id(int32_t index);
/* "Cu2CO3(OH)2(s) -> 2 CuO(s) + CO2(g) + H2O(g)"; NULL for a bad index. */
CG_API const char *cg_reaction_equation(int32_t index);

/* ---- the lab (GAME_SPEC §13): a bench of equipment over one closed world,
 * driven by commands. The library reads no files: the host passes the bench
 * (a file of data/benches) as text. */

typedef struct cg_lab cg_lab;

/* NULL, with cg_last_error, when the text is not a bench that can be built. */
CG_API cg_lab *cg_lab_open(const char *bench_json);
CG_API void cg_lab_close(cg_lab *lab);

/* ---- a table set read in play (GAME_SPEC §4.1 "A table set", Stage 478): the species, the solution model, the
 * reactions, the electrodes and what the species do to light, from files in the formats of data/ (elements.json,
 * species.json, reactions.json, solutions.json, liquids.json, electrodes.json, optics/media.json and the tables it
 * names). The library reads no files: the host adds each file's text by its name under the data's directory
 * ("species.json", "optics/media.json", "optics/d65.csv"), then loads. The same files give the tables the build
 * embeds, bit for bit, on every platform. */

typedef struct cg_tables cg_tables;

CG_API cg_tables *cg_tables_new(void);
/* A file's text (`size` bytes; it is copied). A name given again replaces the text given before. */
CG_API cg_status cg_tables_add(cg_tables *tables, const char *name, const char *text, uint64_t size);
/* Reads the files added into a set. CG_ERR_INVALID_ARGUMENT, with cg_last_error ("species.json: species x: ..."),
 * where the data are refused: a reaction that does not balance, a species named that there is not, a number out of
 * its range. Loading again reads the files as they are now; labs opened before keep the set they were opened on. */
CG_API cg_status cg_tables_load(cg_tables *tables);
CG_API int32_t cg_tables_species_count(const cg_tables *tables); /* 0 before a load */
CG_API int32_t cg_tables_reaction_count(const cg_tables *tables);
/* The tables' own hash (their species' and reactions' ids, as a save names them): cg_last_error before a load. Valid
 * until the next call on these tables. */
CG_API const char *cg_tables_hash(cg_tables *tables);
CG_API void cg_tables_free(cg_tables *tables);
/* A lab on a loaded set, in place of the build's tables (cg_lab_open). The lab keeps the set alive: the tables may
 * be freed before it is closed. NULL, with cg_last_error, where the tables are not loaded or the bench cannot be
 * built on them. */
CG_API cg_lab *cg_lab_open_on(const cg_tables *tables, const char *bench_json);

/* One command: a JSON object with a "do" (place, stow, heat, unheat, valve,
 * stir, pour, tip, attach, detach, under, submit, wait, wait_until). CG_ERR_REFUSED: nothing
 * changed, except that a command which changes connections first takes the lab
 * to a step boundary (at most one step). */
CG_API cg_status cg_lab_command(cg_lab *lab, const char *command_json);

/* Advances whole steps of 1/60 s of simulated time. */
CG_API cg_status cg_lab_advance(cg_lab *lab, int64_t steps);

/* Every invariant on every step: on (nonzero) by default. Off runs the same
 * states, bit for bit, several times faster. Set it before the first step. */
CG_API void cg_lab_set_checking(cg_lab *lab, int32_t on);

CG_API int64_t cg_lab_step(const cg_lab *lab);
/* (Stage 117) the lab's clock: its time since it began, in ticks of 1/60 us (its steps are of any length) */
CG_API int64_t cg_lab_ticks(const cg_lab *lab);

/* What is where, measured: JSON. Borrowed until the next call on this lab. */
CG_API const char *cg_lab_report(cg_lab *lab);

/* SHA-256 of the whole state, 64 hex digits: equal digests are equal states.
 * Borrowed until the next call on this lab. */
CG_API const char *cg_lab_digest(cg_lab *lab);

/* The whole lab as text. Borrowed until the next call on this lab. A lab
 * loaded from it continues exactly as this one would have. */
CG_API const char *cg_lab_save(cg_lab *lab);
/* NULL, with cg_last_error, when the text is not a save of this build's data. */
CG_API cg_lab *cg_lab_load(const char *save_json);
/* (Stage 198) The lab as a bench ("chem-bench/2"): the bench it was opened from, with every command it took since in
 * its "setup"; opened, it is this lab. Borrowed until the next call on this lab. NULL, with cg_last_error, after any
 * time has passed or for a lab loaded from a save (its save holds it). */
CG_API const char *cg_lab_bench(cg_lab *lab);
/* (Stage 220, GAME_SPEC §13.11) The same, its commands folded into its items while each can be (a copy taken onto a
 * square, a place or a move along the bench), the rest in its "setup". Borrowed, refused, as cg_lab_bench. */
CG_API const char *cg_lab_bench_items(cg_lab *lab);

/* (Stage 145, GAME_SPEC §13.9) The lab's notebook as text: "json"
 * (chem-notebook/1), "csv" (an entry a row, each reading with what its
 * instrument states) or "wide" (a moment a row, a label a column; CSV). NULL,
 * with cg_last_error, for another format. Borrowed until the next call on this
 * lab. */
CG_API const char *cg_lab_notebook(cg_lab *lab, const char *format);

/* (Stage 147, GAME_SPEC §13, A record's readings) What a session's record holds of the lab now: a
 * JSON object, each reading by its name ("flask celsius", "warning 2 s") as
 * [value, resolution], or [value, resolution, true] where the resolution is a
 * share of the value. Borrowed until the next call on this lab. */
CG_API const char *cg_lab_readings(cg_lab *lab);

/* ---- the screen (GAME_SPEC §13): a lab on a 1920 x 1080 screen. A host
 * forwards its pointer, calls cg_ui_frame once a frame, and paints the draw
 * list: everything a player does on the screen is decided here, the same on
 * every host. */

typedef struct cg_ui cg_ui;

CG_API cg_ui *cg_ui_open(const char *bench_json); /* NULL, with cg_last_error, for a bench that cannot be built */
CG_API void cg_ui_close(cg_ui *ui);

/* The pointer, in screen pixels: `state` is whether its button is down
 * (CG_POINTER_DOWN, or 1), with the keys held with it (§13.1: a click with one
 * adds an item to the selection or takes it away). */
enum {
	CG_POINTER_DOWN = 1,
	CG_POINTER_SHIFT = 2,
	CG_POINTER_CTRL = 4,
	CG_POINTER_META = 8,
	CG_POINTER_RIGHT = 16 /* the right button: the full menu over a vessel (Stage 27) */
};
CG_API void cg_ui_pointer(cg_ui *ui, float x, float y, int32_t state);
/* A frame of real time, in seconds: the lab advances by it times the speed
 * chosen on the screen. */
CG_API void cg_ui_frame(cg_ui *ui, double seconds);
/* A frame's budget for the lab's steps, in milliseconds of the CPU (Stage 36; lab::Ui::set_budget): each
 * cg_ui_frame runs whole steps until it has spent it and carries the rest, so a frame costs the same at any
 * speed of the clock and a heavy moment runs the clock slower. 0 (as opened): every step asked is run. */
CG_API void cg_ui_set_budget(cg_ui *ui, double ms);
/* (Stage 164; lab::Ui::set_threaded) The lab's steps on a thread of their own, for a host with a second core: a
 * cg_ui_frame asks its steps of it and returns, and what the host paints with (cg_ui_draw, cg_ui_optics, and
 * cg_ui_playing and cg_ui_play_shot) is answered while they run; any other call on the screen waits for them first,
 * so each finds the frame's steps run. A host calls those others before its cg_ui_frame, and still calls everything
 * on its one thread. Under a budget (cg_ui_set_budget) the steps have it whoever waits, and past it go on while no
 * call waits for the lab, until they have had most_ms (most of a frame; 0: the budget alone). The same steps (D1).
 * Off as opened. cg_ui_waits: how many calls so far waited for a frame's steps (one a frame, for a host that asks
 * in that order). */
CG_API void cg_ui_set_threaded(cg_ui *ui, int32_t on, double most_ms);
CG_API int64_t cg_ui_waits(cg_ui *ui);
/* (Stage 586; lab::Ui::set_unwaited) Threaded, a cg_ui_frame that finds the last frame's steps still running, nothing on
 * the screen moving by itself (no hand at work, no shake, the view still), gives them its time (a quarter second at
 * most) and returns at once: the picture stands as the lab stood, and their frame is one of both (the same steps, D1).
 * Off as opened. cg_ui_frames_kept: how many frames gave their time so. */
CG_API void cg_ui_set_unwaited(cg_ui *ui, int32_t on);
CG_API int64_t cg_ui_frames_kept(cg_ui *ui);
/* (Stage 586; lab::Ui::steps_running) Whether the last frame's steps still run on their thread: any call that waits for
 * them (above) would wait now. A host keeps what it keeps of the lab every frame (its files) once they have ended. */
CG_API int32_t cg_ui_steps_running(cg_ui *ui);
/* (Stage 527; lab::Ui::command_running) Whether a command that runs the lab's time itself (the pour panel's pour) is
 * on that thread still, where most_ms is over 0: the host goes on with cg_ui_frame and what it paints with, which
 * show the pour as it goes; a pointer, a key, the wheel and the view's calls are kept in their order until it has
 * ended. Any other call waits for all of it, so a host leaves those out while this is 1. Asking takes the command's
 * end where it has come. */
CG_API int32_t cg_ui_command_running(cg_ui *ui);
/* (Stage 187, GAME_SPEC §12.2; lab::Governor) The frame's ray budget held to what a frame costs. A host gives each
 * frame's time (from the frame before to it, ms) and its CPU's part (the screen, the scene, the pass sent, the list
 * painted), and traces the next frame's rays under the points returned: lowered while frames miss the target and
 * the GPU is what is slow, never under 15,000, raised again while they keep it, never over the ceiling.
 * cg_ui_set_governor: the target (ms a frame; 0 or less: off, the budget always the ceiling) and the ceiling (the
 * rays' budget, CG_OPTICS_RAY_POINTS); as opened, off. cg_ui_governor_lowered: whether it holds the budget under
 * its ceiling now. */
CG_API void cg_ui_set_governor(cg_ui *ui, double target_ms, double ceiling);
CG_API double cg_ui_frame_cost(cg_ui *ui, double frame_ms, double cpu_ms);
CG_API int32_t cg_ui_governor_lowered(cg_ui *ui);
/* (Stage 511) The points the pixels asked of the rays' budget in a frame a few before this one (what a host reads back
 * of the passes' totals without waiting for them; under 0, as opened: not told). A budget nobody asks is not raised by
 * the frames that keep the target, so a view come to rest begins with what its frames held, not with the ceiling; and
 * the limits' level may be lifted under it, for it holds nothing back. `arriving`: whether that frame was one of a view
 * just come to rest, its pixels still traced in turns (nothing is judged or raised by such a frame). */
CG_API void cg_ui_set_rays_asked(cg_ui *ui, double points, int32_t arriving);
/* (Stage 484, GAME_SPEC §12.3 "Lifted while the frame holds"; lab::Detail) The limits on a ray the picture is drawn
 * with, held to the frame beside the rays' budget. The picture starts with five limits (level 0: Stage 465's); a
 * level lifts some, the last (CG_RAY_LEVELS - 1) is the picture with none. cg_ui_frame_detail: a host gives each
 * frame's time and its CPU's part, as to cg_ui_frame_cost and before it, with the frame's load (the pixels read by
 * their own rays); the level returned is the next frame's: lifted after frames kept for a wait while the rays'
 * budget is whole (through every level not known to fail under this load), taken back where its frames miss (and
 * tried ever more rarely under that load), lowered at once under a load come by itself. While the level is over 0,
 * cg_ui_frame_cost leaves the rays' budget as it is: a missed frame lowers the level first. At level 0 the load is
 * cg_ui_frame_cost's too (Stage 496: a load grown by a quarter begins with as much less of the budget). Off while the governor
 * is off (cg_ui_set_governor): level 0.
 * cg_ui_ray_limits: the limits now, for the passes' parameters. `tag` moves with a lift: a host gives it to the
 * passes, and what a pixel keeps of its rays from before is traced again (a lowering traces nothing again: what was
 * traced with fewer limits holds). `lifts` counts the lifts made. (Stage 521) `lift_share`: how much of the screen has
 * taken the last lift up, 0 to 1, a frame further at each cg_ui_frame_detail: the passes take it tile by tile, what is
 * kept of a tile's rays held by the tag before it until its turn. A lift is judged once its pixels have settled (what
 * they ask, cg_ui_set_rays_asked, under the rays' budget); until then cg_ui_frame_cost has its frames. */
#define CG_RAY_LEVELS 5
typedef struct cg_ray_limits {
	uint32_t size; /* sizeof(cg_ray_limits), set by the caller */
	int32_t level; /* 0 to CG_RAY_LEVELS - 1 */
	int32_t lifts;
	int32_t tag;
	int32_t legs; /* the legs of a ray walked: 2 (no branch inside a vessel), 3 */
	int32_t wavelengths; /* a ray traced at: 1, 4 */
	int32_t turns; /* turnings back inside a body: 0, 4 */
	int32_t meetings; /* a body's surfaces a ray may meet: 4, 16 */
	int32_t one_way; /* the eighths of its corrections a pixel whose rays go one way asks: 0, 1 */
	float lift_share; /* (Stage 521) of the screen, with the last lift taken up: 1 with none on its way */
} cg_ray_limits;
CG_API int32_t cg_ui_frame_detail(cg_ui *ui, double frame_ms, double cpu_ms, double load);
CG_API cg_status cg_ui_ray_limits(cg_ui *ui, cg_ray_limits *out);
/* (Stage 197) The host's optical pass still compiling for its GPU: `ready` of `total` passes so far. The screen
 * notes it while ready < total; total 0: no note (lab::Ui::set_preparing). */
CG_API void cg_ui_set_preparing(cg_ui *ui, int32_t ready, int32_t total);
/* (Stage 244) The host has no optical pass (no compute, or its pass not yet compiled): nonzero, cg_ui_draw composes
 * the room itself (the instruments read) and paints what takes space flat, under `above` (lab::Ui::set_flat). */
CG_API void cg_ui_set_flat(cg_ui *ui, int32_t flat);
/* (Stage 349) The host's passes over the bodies read by their own rays, ready or not: `rays` those without groups,
 * `groups` those with. Where a rectangle's are not, cg_ui_draw paints every body with a rectangle flat, the first of
 * what is over the pass (at `above`), so nothing is unseen while the pass compiles (lab::Ui::set_passes_ready). */
CG_API void cg_ui_set_passes_ready(cg_ui *ui, int32_t rays, int32_t groups);
/* A play (Stage 33; lab/play.hpp, "chem-play/1"): what a hand does on the screen, as data. Once given, each
 * cg_ui_frame first gives the screen that frame's gestures. cg_ui_playing: the mark of the frame last given
 * ("" for none), or NULL when no play runs (none was given, or it is over). */
CG_API cg_status cg_ui_play(cg_ui *ui, const char *play_json);
CG_API const char *cg_ui_playing(cg_ui *ui);
/* (Stage 42) The picture the play asks for after the frame last given ("" for none, NULL when no play runs). */
CG_API const char *cg_ui_play_shot(cg_ui *ui);

enum {
	CG_DRAW_RECT = 0, /* x, y, w, h: filled. (Stage 779) width from 2 up: its corners' radius; count: a soft shadow's reach */
	CG_DRAW_OUTLINE = 1, /* x, y, w, h; width. (Stage 779) count from 1 up: its corners' radius */
	CG_DRAW_LINE = 2, /* from (x, y) to (w, h); width */
	CG_DRAW_POLYGON = 3, /* points[2 * first .. 2 * (first + count)): filled */
	CG_DRAW_CIRCLE = 4, /* centre x, y; radius w: filled */
	CG_DRAW_TEXT = 5, /* text + first, count bytes (also NUL-ended); baseline starts at x, y; size h; (Stage 1240) w its
	                     font (data/fonts/, Open Sans, kerning off): 0 the screen's own text, SemiBold as Godot draws its
	                     fallback; 1 a run in the regular face (SemiBold), 2 a run in the bold (Bold), each glyph placed on
	                     a quarter pixel at every size, so a run is as wide as its advances (cg_text_width). (Stage 779)
	                     width: 1 plain, 2 bold (the bold face), 3 turned a quarter (reading upward, about its start), 4 bold
	                     and turned; (Stage 1846) 10 n + k, k from 0: only the k-th of the text's n equal upright strips */
	CG_DRAW_IMAGE = 6, /* (Stage 61) images[first] stretched over x, y, w, h: a picture the screen paints */
	CG_DRAW_SMELL = 7 /* (Stage 1992) a smell's bands in a disc over x, y, w, h, at the colour's alpha, by 22 numbers from
	                     points[2 * first]: nine knobs (scale, teeth, direction, curl, wiggle, point, breakup, rough, cover),
	                     the back and the front colour (sRGB, 0 to 1), the edge's softness before and after the morph, the
	                     pleasantness (-1 to 1), the pulse of its tint (0 to 1), how far the bands have moved (across, along),
	                     0. One to a list at most. Its formula: tools/smell/viz/bands.glsl; the Godot host: shaders/smell_glyph.gdshader */
};

typedef struct cg_draw_command {
	int32_t type; /* CG_DRAW_* */
	uint32_t color; /* 0xRRGGBBAA */
	float width;
	int32_t first;
	int32_t count;
	float x, y, w, h;
} cg_draw_command;

/* (Stage 61) a picture: w by h pixels of 8-bit sRGB red, green and blue, row by row from the top; a hash that moves
 * only when a pixel does (keep its texture by it) */
typedef struct cg_draw_image {
	int32_t w, h;
	const uint8_t *rgb;
	uint64_t hash;
} cg_draw_image;

typedef struct cg_draw_list {
	uint32_t size; /* sizeof(cg_draw_list), set by the caller */
	int32_t command_count;
	const cg_draw_command *commands; /* in painting order */
	int32_t point_count; /* pairs */
	const float *points; /* x, y, x, y, ... */
	int32_t text_size;
	const char *text;
	int32_t above; /* the first command painted over the optical pass; those before it are under it */
	int32_t image_count; /* (Stage 61) */
	const cg_draw_image *images;
} cg_draw_list;

/* What to paint now. Borrowed until the next call on this ui. */
CG_API cg_status cg_ui_draw(cg_ui *ui, cg_draw_list *out);

/* The optical pass (GAME_SPEC §12, §12.2): what is in the vessels and the
 * balloons, painted between the two parts of the draw list. The host runs the
 * per-pixel source (native/game/shader/optics_pixel.glsl) over the whole screen
 * every frame, each pixel keeping its own history; these are its inputs, laid
 * out as lab/optics_scene.hpp says: the header and the bodies (vec_count
 * vec4s), each body's spectra at 1 nm (row_count floats), narrow lines
 * (line_count vec4s), the room light's energy table (light_count vec4s) and
 * the wall as a table (wall_count vec4s). */
typedef struct cg_optics {
	uint32_t size; /* sizeof(cg_optics), set by the caller */
	int32_t vec_count; /* the scene is 4 * vec_count floats */
	const float *table;
	uint64_t revision; /* moves when any of these four does: upload them then */
	int32_t row_count;
	const float *rows;
	int32_t line_count;
	const float *lines; /* 4 * line_count floats */
	int32_t light_count;
	const float *lights; /* 4 * light_count floats */
	/* The wall's table (GAME_SPEC §12.3): large and seldom changed, with a
	 * revision of its own. */
	int32_t wall_count;
	const float *wall; /* 4 * wall_count floats */
	uint64_t wall_revision;
	/* Where pixels are read by their own rays (GAME_SPEC §12.3, Stage 29: through
	 * anything that bends): rectangle_count rectangles of whole pixels (left, top,
	 * right, bottom). A host runs its passes over the corners and the pixels of
	 * these, after its pass over the whole screen. They change with `revision`. */
	int32_t rectangle_count;
	const float *rectangles; /* 4 * rectangle_count floats */
	/* The shapes (GAME_SPEC §12.3, Stage 29): each bending body's surfaces, for a
	 * host whose pass traces its rays live (shape_count vec4s), with a revision of
	 * their own. */
	int32_t shape_count;
	const float *shapes; /* 4 * shape_count floats */
	uint64_t shapes_revision;
	/* The images things emit by (GAME_SPEC §12.1, Stage 42: the spectral
	 * viewer's screen): image_count vec4s (none: 0 and null), with a revision of
	 * their own; the per-pixel source reads them as image_vec. */
	int32_t image_count;
	const float *images; /* 4 * image_count floats */
	uint64_t images_revision;
	/* The view of the room (GAME_SPEC §12.3, Stage 42), as the passes take one: (scale, x, y, 0), a point l of the
	 * layout at l * scale + (x, y) on the screen. The view the scene was made at; the view now; whether it is
	 * moving: while it moves the scene is not made again, and a host carries the pixels it last made from the one
	 * view to the other (the per-pixel source's anchor_state, compiled OPTICS_RESAMPLE_PASS), tracing nothing; at
	 * rest, the scene made at the view now, it carries each pixel's state once and goes on. */
	float view[4];
	float view_now[4];
	int32_t view_moving;
	float room[4]; /* the room's part of the screen, which the view is of: left, top, right, bottom */
	/* Stage 46: how many records the sensor displays' pixels have in a pool of their own (a host keeps
	 * CG_OPTICS_RELAY_VECS vec4s for each, zero at first; the per-pixel source lays them out) */
	int32_t relay_pool;
	/* Stage 90: the room's lights, a share of their full light: the display's exposure opens no wider than 8 times it */
	float room_level;
	/* Stage 114: whether any body stands in another (a group, traced at once): a host whose pass traces its rays
	 * live compiles the passes that trace twice, with OPTICS_GROUPS defined and without, and runs the first only
	 * while this is 1 (a group's tracer costs every pixel its registers) */
	int32_t groups;
	/* Stage 114: for each rectangle of `rectangles`, 1 where its rays may reach such a group (those come first): only there
	 * need the passes compiled with OPTICS_GROUPS run */
	const int32_t *rectangle_groups;
	/* Stage 233 (GAME_SPEC §11, Bubbles as a texture): the animation's phase a frame draws at (the lab's simulated
	 * seconds at the frame's clock, wrapped at 64 s; negative: nothing animated), and whether it moved since the
	 * frame before (1: the pixels that look through bubbles are drawn again). The per-pixel source's bubble_phase and
	 * bubble_moved: a host whose pass runs on its own sets them each frame (the GPU's: push constants). */
	float phase;
	int32_t phase_moved;
	/* Stage 314 (GAME_SPEC §12.5, A flame moves): the simulated seconds the frame stands for, up to its phase (a flame
	 * is drawn as its mean over them; 0: at its phase alone). The per-pixel source's bubble_span. */
	float phase_span;
	/* Stage 333; Stage 621 (GAME_SPEC §12.3): while zoomed, the room a view in motion draws where no view has shown a body:
	 * the room at 1x with the bench's plate over it. One vec4 a room, x the first vec4 of its table among these (laid out
	 * as `wall` is); then the tables. With a revision of its own: a change in it restarts no pixel's history. */
	int32_t wall_tiles_count;
	const float *wall_tiles; /* 4 * wall_tiles_count floats */
	uint64_t wall_tiles_revision;
	/* Stage 550 (GAME_SPEC §12.3 "A tile at rest"): moves when what any square of the screen's grid says of itself does (its
	 * last vec4s of `table`): while it stands, no pixel looks through anything else, and no corner of the lattice has
	 * anything to trace. 0: the scene's squares say nothing. */
	uint64_t squares_revision;
	/* Stage 549 (GAME_SPEC §12.3): the parts of the screen an open panel hides (left, top, right, bottom each, whole tiles of
	 * 8 pixels by 32): `rectangles` leaves them out already; a host's pass over the whole screen and its exposure's meter leave
	 * them out too, and where one goes the picture is shown again if the exposure has moved meanwhile. */
	int32_t cover_count;
	const float *covers; /* 4 * cover_count floats */
	/* Stage 578 (GAME_SPEC §12.3 "What moves is shown where it is"): the scene's carries (the last vec4s of `table`: the
	 * bodies that bend the view and moved since the scene before, each by how many whole pixels, or by its turn (Stage 1737), or
	 * small and resized, traced afresh (Stage 1737)): how many, the
	 * revision of the scene they are from, and the part of the screen they reach (left, top, right, bottom: those bodies as
	 * they are and as they were). A host whose last scene was that one carries those pixels' states before its passes, once:
	 * each takes what the per-pixel source's carry_at says of it. 0: none. */
	int32_t carry_count;
	uint64_t carry_from;
	float carry_box[4];
	/* Stage 1332 (GAME_SPEC §12.5 "A light past the display's white"): the angle a pass's pixel subtends at the eye of a
	 * person at the bench, in degrees, for the eye's glare (cg_optics_glare_head); 0: none drawn (Stage 1743: the
	 * infrared view). */
	float eye_deg_per_px;
} cg_optics;

/* A host whose pass traces its rays live keeps each pixel's beams between frames
 * (GAME_SPEC §12.3, Stage 33): a record of this many vec4s for each pixel of a
 * rectangle of `rectangles`, written and read by the per-pixel source alone
 * (kept_vec, kept_put), zero at first. */
#define CG_OPTICS_KEPT_VECS 71
#define CG_OPTICS_RELAY_VECS 4
/* And it gives the pixels read by their own rays a budget of their own: this
 * many points a frame over the whole screen (a point of theirs is a ray, or a
 * quarter of one), their asks summed apart from the others'. */
#define CG_OPTICS_RAY_POINTS 300000

/* Borrowed until the next call on this ui. */
CG_API cg_status cg_ui_optics(cg_ui *ui, cg_optics *out);

/* Stage 1332 (GAME_SPEC §12.5): the eye's glare, as a host's pass draws it (the per-pixel source's glare steps): its head
 * (CG_OPTICS_GLARE_HEAD floats: each of its pyramid's levels' weights, fitted to CIE 135/1999's total glare equation as
 * the reference has it at `deg_per_px` over a width x height picture; how many levels, at most CG_OPTICS_GLARE_MOST; the
 * picture's size; its Gaussians' taps). */
#define CG_OPTICS_GLARE_HEAD 24
#define CG_OPTICS_GLARE_MOST 12
CG_API cg_status cg_optics_glare_head(float deg_per_px, int32_t width, int32_t height, float *head, int32_t count);

/* Stage 1332: a host's glare held to the reference (lab::optics_glare_veil): from its light past the display's white
 * (`excess`, 3 floats a pixel, linear, as the eye takes it) and the veil it drew of it (`veil`, the same), width x height,
 * at `deg_per_px`; on the row where that light is brightest, at 0.1, 0.3, 0.6, 1 and 2 degrees left of its first pixel
 * past the white, the most the two veils' luminances stand apart, in a share of the reference's (`worst`), and each. */
typedef struct cg_optics_glare_check {
	uint32_t size; /* sizeof(cg_optics_glare_check), set by the caller */
	int32_t row, edge; /* the row and its first pixel past the white (-1: none) */
	float worst;
	float drawn[5], reference[5]; /* at each angle (0 where it is off the picture) */
} cg_optics_glare_check;
CG_API cg_status cg_optics_glare_held(const float *excess, const float *veil, int32_t width, int32_t height, float deg_per_px, cg_optics_glare_check *out);

/* A host's picture of the optical pass alone, the whole screen (width x height
 * pixels of 4 bytes, red first, rows from the top), settled, held to the
 * colour each pixel should show wherever a body is, on the eye metric (GAME_SPEC
 * §18: O4). */
typedef struct cg_optics_parity {
	uint32_t size; /* sizeof(cg_optics_parity), set by the caller */
	int32_t worst; /* the largest difference on the eye metric, rounded up */
	int64_t covered; /* pixels a body covers */
	int64_t over; /* of them, those visibly different (above 8 on the eye metric) */
	int32_t worst_x, worst_y; /* where the largest difference is */
	float exposure; /* in (Stage 90): the display's exposure the picture was shown at; 0 or less: 1 */
} cg_optics_parity;

CG_API cg_status cg_ui_optics_compare(cg_ui *ui, const uint8_t *rgba, int32_t width, int32_t height, cg_optics_parity *out);

/* (Stage 578, GAME_SPEC §12.3 "What moves is shown where it is", §18: O50) How torn a host's own frames show what
 * moves. cg_ui_tear: one frame of a play as the host's pass shows it now (width * height pixels of 4 bytes, red
 * first, rows from the top; alpha 0 where the pass leaves a pixel clear), held to the truth of the screen's scene on
 * every step-th pixel of what moved, its count added to the row of `mark` (the play's mark; NULL or "": nothing is
 * read or counted, no picture is needed, and the next mark starts anew). cg_ui_tear_report: the rows so far as `chem_tool study carry`
 * prints them (record 0) or as its record (otherwise: chem-carry/1, tools/carry_record.py), `id` the play's name
 * in them; valid until the next call that hands out text on the screen. */
CG_API cg_status cg_ui_tear(cg_ui *ui, const char *mark, const uint8_t *rgba, int32_t width, int32_t height, int32_t step);
CG_API const char *cg_ui_tear_report(cg_ui *ui, const char *id, int32_t record);

/* Whether a host's own images of the pass hold light (GAME_SPEC §18: O45):
 * `history` and `estimate`, a vec4 a pixel (the history's mean correction and
 * its points; the fixed estimate). CG_OK, or CG_ERR_INTERNAL where a settled
 * pixel shows less than no light: cg_last_error says how many and where. */
CG_API cg_status cg_optics_light(const float *history, const float *estimate, int64_t pixels);

/* A demo of the optical pass alone (GAME_SPEC §12.3), no chemistry: "prism", a
 * prism of flint glass in a dark room before a slit of white light. It is
 * driven like the screen: a pointer in, a draw list in two parts and the
 * optical pass's scene out. NULL and cg_last_error() for an unknown name. */
typedef struct cg_demo cg_demo;
CG_API cg_demo *cg_demo_open(const char *name);
CG_API void cg_demo_close(cg_demo *demo);
CG_API void cg_demo_pointer(cg_demo *demo, float x, float y, int32_t down);
/* Turn what the demo shows about its upright axis. */
CG_API void cg_demo_turn(cg_demo *demo, float radians);
/* Borrowed until the next call on this demo. */
CG_API cg_status cg_demo_draw(cg_demo *demo, cg_draw_list *out);
CG_API cg_status cg_demo_optics(cg_demo *demo, cg_optics *out);

/* A tutorial over the screen's lab (GAME_SPEC §13.2; the files of data/tutorials):
 * its card above the readout, and a pointer at what its step asks for. Reset
 * starts it again. CG_ERR_INVALID_ARGUMENT, with the reason in cg_last_error,
 * for one this bench cannot follow. */
CG_API cg_status cg_ui_tutor(cg_ui *ui, const char *tutorial_json);

enum {
	CG_TUTORIAL_NONE = -1,
	CG_TUTORIAL_RUNNING = 0,
	CG_TUTORIAL_COMPLETE = 1, /* every step passed, and its goal holds */
	CG_TUTORIAL_FAILED = 2 /* until a reset */
};

typedef struct cg_tutorial {
	uint32_t size; /* sizeof(cg_tutorial), set by the caller */
	int32_t state; /* CG_TUTORIAL_* */
	int32_t step; /* the current step, from 0; equal to steps once all are passed */
	int32_t steps;
	int32_t strict; /* Stage 41: 1 strict, 0 free (the screen's mode, with or without a tutorial); written when size covers it */
} cg_tutorial;

CG_API cg_status cg_ui_tutorial(cg_ui *ui, cg_tutorial *out);

/* Strict (1, as opened) or free (0) (GAME_SPEC §13.2, Stage 41), as the tutorial card's switch sets it:
 * strict, a running tutorial takes only its step's gestures and its clock waits for them; free, it only
 * points at them. The screen's own: it stays through a reset and another experiment. */
CG_API void cg_ui_set_strict(cg_ui *ui, int32_t strict);
/* The supplies' pictures (GAME_SPEC §13.1, Stage 61): a host gives back those it kept ("chem-pictures/1"); takes
 * every one the screen has (borrowed until the next call on this screen), and whether one was captured since it last
 * took them; chooses whether a supply with none has its own captured apart (off as opened); and (a build's tool)
 * has every one the bench lacks captured, waiting. (Stage 86) A file of another renderer's pictures is taken as none. */
CG_API cg_status cg_ui_add_pictures(cg_ui *ui, const char *pictures_json);
CG_API const char *cg_ui_pictures(cg_ui *ui);
CG_API int32_t cg_ui_pictures_changed(const cg_ui *ui);
CG_API void cg_ui_set_capture_ahead(cg_ui *ui, int32_t on);
CG_API void cg_ui_capture_pictures(cg_ui *ui);
/* (Stage 93) A build's tool shares pictures by key: every supply of the bench with its picture's key
 * ("chem-picture-keys/1": the renderer's key and each supply's id and key; borrowed until the next call on this
 * screen), and one supply's picture captured alone, waiting (CG_ERR_INVALID_ARGUMENT for no supply of that id). */
CG_API const char *cg_ui_picture_keys(cg_ui *ui);
CG_API cg_status cg_ui_capture_picture(cg_ui *ui, const char *supply);

/* The experiments (GAME_SPEC §13.7, Stage 41): a chem-experiments/1 catalogue (data/experiments.json), each
 * entry's bench and tutorial (null for none) inlined or a path, read by `read`: the file's text, borrowed
 * until the next call of it, or NULL for one it cannot read (`read` may be NULL when all are inlined). Each
 * is opened at once; CG_ERR_INVALID_ARGUMENT, with the reason in cg_last_error, for one that cannot be, and
 * nothing is taken. The top bar's "experiments" lists them. (Stage 1207, GAME_SPEC §13.7 "A model") Its "models"
 * (chem-model/1 manifests beside it, data/models/<id>/model.json) are listed by the list's "models" after the
 * official: `read` and `user` are kept to read a model's files when one is chosen, so `user` lives as long as the
 * screen. */
typedef const char *(*cg_read_file)(void *user, const char *path);
CG_API cg_status cg_ui_experiments(cg_ui *ui, const char *catalogue_json, cg_read_file read, void *user);
/* (Stage 1174, 1180; GAME_SPEC §13.7 Puzzles) The puzzles' catalogue (data/puzzles.json: chem-experiments/1 with its
 * "sections", every entry a puzzle with its "kind" and "section"), read as cg_ui_experiments reads one. The list's
 * "puzzles" button shows them in their own list, in the journey's order: the next marked, each solved a quiet mark
 * (kept in cg_ui_progress). CG_ERR_INVALID_ARGUMENT, with the reason, for one refused; nothing is taken. */
CG_API cg_status cg_ui_puzzles(cg_ui *ui, const char *catalogue_json, cg_read_file read, void *user);
/* (Stage 199, GAME_SPEC §13.7, Verified by playing) The catalogue's experiments verified by playing them: the
 * catalogue opened whole, then the experiment `id` (NULL: every one) checked, opened and its tutorial played to its
 * end in each of `modes` ("strict,person,free"; (Stage 288) "keys" too; NULL: the first three), files inlined or read by `read` as
 * cg_ui_experiments takes them. What was found as JSON ({"ok", "experiments": [{"id", "ok", "problems", "runs"}]}),
 * borrowed until the next call of it on this thread; NULL, with cg_last_error, for a catalogue refused or no such
 * experiment. It plays each run to its end: on a thread of the host's, not the screen's. */
CG_API const char *cg_verify(const char *catalogue_json, cg_read_file read, void *user, const char *id, const char *modes);
/* Opens the experiment of this id, as a click on it in the list does. */
CG_API cg_status cg_ui_choose(cg_ui *ui, const char *id);
/* The id of the experiment shown, "" for none of the catalogue's; borrowed until the next call on this ui. */
CG_API const char *cg_ui_experiment(cg_ui *ui);
/* Progress through the experiments (Stage 55): a chem-progress/1 document, {"format", "done": [ids]}, of those
 * completed; borrowed until the next call on this ui. The host keeps it between runs and gives it back. (Stage 1277)
 * It keeps what the player has met too, "met", "looked", "looked_new" (GAME_SPEC §13.27), and (Stage 1704) "met_mixtures", each only when not empty. */
CG_API const char *cg_ui_progress(cg_ui *ui);
CG_API cg_status cg_ui_set_progress(cg_ui *ui, const char *progress_json);

/* (Stage 220, GAME_SPEC §13.11) The author mode. cg_ui_authored: the author's own catalogue (user://authored/
 * experiments.json, its benches read by `read` beside it), listed after the game's under "Yours". cg_ui_author: a new
 * bench (id NULL or "") or the bench of the experiment `id`, authored, as the list's buttons do. cg_ui_authored_bench:
 * the bench being authored (chem-bench/2), "" when not authoring; borrowed until the next call on this ui.
 * cg_ui_take_authored: what "keep" made, once, as named files for the host to write under user://authored/ (each
 * name its path there: "experiments.json", "<name>/bench.json"; declared after cg_exports, below); none when
 * nothing was kept since. */
CG_API cg_status cg_ui_authored(cg_ui *ui, const char *catalogue_json, cg_read_file read, void *user);
CG_API cg_status cg_ui_author(cg_ui *ui, const char *id);
CG_API const char *cg_ui_authored_bench(cg_ui *ui);
/* (Stage 245, GAME_SPEC §13.15) Level packs. cg_ui_pack: a pack (a zip of stored entries) from its file's `size` bytes,
 * under `name` (its file's, without ".zip"): its levels listed after the game's and "Yours", each "<name>/<id>"; one
 * of the same name replaced; CG_ERR_REFUSED, with why, for one that is not a pack or has a level that does not open.
 * cg_ui_take_import_asked: 1 once after the list's "import a pack" was pressed (the host asks for a zip, gives it to
 * cg_ui_pack and, listed, copies it into user://packs/), else 0. cg_ui_take_packs: what "make a pack" made, once, each
 * "<name>.zip" for the host to write under user://packs/ (already listed; declared after cg_exports, below). */
CG_API cg_status cg_ui_pack(cg_ui *ui, const char *name, const char *bytes, int64_t size);
CG_API int cg_ui_take_import_asked(cg_ui *ui);
/* (245.4) A pack's replay, by the name the replay library gives it ("pack:<pack>/replays/<file>.jsonl", what
 * cg_ui_take_replay_asked says when it is chosen): its journal's text, borrowed while the pack is listed ("" none). */
CG_API const char *cg_ui_pack_journal(cg_ui *ui, const char *name);

/* A key for the screen's focused field (GAME_SPEC §13.3): CG_KEY_TEXT with
 * the character's code point, or backspace, enter, escape. */
/* CG_KEY_UNDO (Stage 34): the host's undo chord (Ctrl+Z, Cmd+Z); it brings back what was last put in the
 * trash. Backspace, with nothing being typed, puts what is chosen in the trash; a host sends Delete as it. */
/* CG_KEY_VIEW (Stage 42): the host's key for the whole room again, at 1x. */
/* (Stage 262, GAME_SPEC §13.18) the keyboard's focus: Tab, Shift+Tab, the arrows, the menu key (Shift+Enter); a space is
 * CG_KEY_TEXT ' ' (it presses the focus where no field is typed into). */
enum { CG_KEY_TEXT = 0, CG_KEY_BACKSPACE = 1, CG_KEY_ENTER = 2, CG_KEY_ESCAPE = 3, CG_KEY_UNDO = 4, CG_KEY_VIEW = 5, CG_KEY_TAB = 6, CG_KEY_BACKTAB = 7, CG_KEY_UP = 8,
	CG_KEY_DOWN = 9, CG_KEY_LEFT = 10, CG_KEY_RIGHT = 11, CG_KEY_MENU = 12,
	CG_KEY_FRAME_LOG = 13, CG_KEY_FRAME_LOG_SAVE = 14,
	CG_KEY_REPORT = 15 /* (Stage 1870) F5: cg_ui_take_report */ };
/* (Stage 1653, lab/frame_log.hpp; docs/TDD_1653_FRAME_LOG.md) The game's own frame times. cg_ui_frame_note: a frame as the
 * host measured it (ms, the window's size in pixels, the display's scale, the machine's load average, this process's CPU seconds used since it began: negative unknown),
 * once a frame. CG_KEY_FRAME_LOG (F3) shows or hides the corner (off as opened; its file written as it goes off),
 * CG_KEY_FRAME_LOG_SAVE (F4) writes the file now. cg_ui_frame_log_dir: the folder and the stamp the file is named by
 * (<dir>/<stamp>_<n>.json, a new file each write, never one written over). cg_ui_frame_log_write: the file now, once the
 * overlay has been on and frames came since the last write (`always` nonzero: whether or not); CG_OK, or CG_ERR_REFUSED (cg_last_error says why) where it could not be written. */
CG_API void cg_ui_frame_note(cg_ui *ui, double ms, int32_t width, int32_t height, double scale, double load, double cpu_s);
CG_API void cg_ui_frame_log_dir(cg_ui *ui, const char *dir, const char *stamp);
CG_API cg_status cg_ui_frame_log_write(cg_ui *ui, int32_t always);
/* (Stage 262) Accessibility (lab/a11y.hpp). cg_ui_elements: the screen's element tree as JSON ([{name, role, label,
 * value, state, actions, rect: [x, y, w, h], group}], in reading order; borrowed until the next call that hands out
 * text). cg_ui_focus: the keyboard's focus to an element by its name (a screen reader's focus moved there).
 * cg_ui_press_element: an element pressed by its name as Enter on it presses it (`menu` 1: as Shift+Enter); 0 where it
 * is not on the screen. cg_ui_take_spoken: what to say of where the focus moved, once ("" nothing new; borrowed).
 * cg_ui_speak: 1 where the settings' "read aloud" is on (the host says what cg_ui_take_spoken gives). */
CG_API const char *cg_ui_elements(cg_ui *ui);
CG_API void cg_ui_focus(cg_ui *ui, const char *name);
CG_API int cg_ui_press_element(cg_ui *ui, const char *name, int menu);
CG_API const char *cg_ui_take_spoken(cg_ui *ui);
CG_API int cg_ui_speak(cg_ui *ui);
/* (Stage 715, GAME_SPEC §13.22) The lab's sound: `frames` stereo frames into `lr` (left, right interleaved, floats in
 * [-1, 1]) at `rate` Hz, made from the bench as the last cg_ui_frame left it, the settings' volume and mute applied;
 * every sample exactly 0 where nothing sounds. It waits for nothing. Ask for what the audio device will take next,
 * each frame (the host plays it as it is; it holds no game logic). Returns 0, or -1 for a bad argument. */
CG_API int cg_ui_sound(cg_ui *ui, float *lr, int32_t frames, int32_t rate);
/* (Stage 1079, GAME_SPEC §13.23) Asleep, the player away. cg_ui_watch_idle(1): a person plays in this window, so it
 * falls asleep after the settings' `sleep_min` with no input (never while a play runs). cg_ui_sleep(1): asleep now (a
 * window minimised); 0: awake. cg_ui_asleep: 1 where it sleeps (its veil drawn whole, the sound silent): the host's cue
 * to draw nothing new and rest (its frames do nothing) until an input, which only wakes it, or cg_ui_sleep(0). */
CG_API void cg_ui_watch_idle(cg_ui *ui, int32_t on);
CG_API void cg_ui_sleep(cg_ui *ui, int32_t on);
CG_API int cg_ui_asleep(cg_ui *ui);
/* (Stage 1124, GAME_SPEC §13.23) The host's window minimised (1) or shown again (0): asleep or running on as the
 * player's setting `minimised` says ("ask": asleep, and asked once shown again whether it should pause when minimised,
 * the answer kept as the setting where its box is ticked). cg_ui_asking_minimised: 1 while that question stands. */
CG_API void cg_ui_minimised(cg_ui *ui, int32_t on);
CG_API int cg_ui_asking_minimised(cg_ui *ui);
/* (Stage 1193) The host's window as it is, each frame: minimised (its mode, 1) and drawn (1: it can be drawn; 0: hidden,
 * as macOS's Cmd+H leaves it, or covered whole). Out of sight either way is minimised (cg_ui_minimised); in sight behind
 * another app it runs on. */
CG_API void cg_ui_window(cg_ui *ui, int32_t minimised, int32_t drawn);
CG_API void cg_ui_key(cg_ui *ui, int32_t key, uint32_t codepoint);
/* (Stage 1861, GAME_SPEC §13.3 Pasting) The host's clipboard (UTF-8, NUL-terminated) typed into the field being typed in. */
CG_API void cg_ui_paste(cg_ui *ui, const char *utf8);

/* The view of the room (GAME_SPEC §13.1, Stage 42; Stage 290: the bench's alone, the cabinet and the outbox fixed,
 * an experiment opened fitted to its placed items): zoomed by `factor` about a point of the screen (a wheel's
 * notch, a pinch; over a panel nothing), moved by a hand's drag of (dx, dy) screen pixels, and what it is: its
 * scale and the layout's point at the view's top-left corner (view[3]). Home goes to the fit (cg_ui_key). */
CG_API void cg_ui_zoom(cg_ui *ui, float x, float y, float factor);
CG_API void cg_ui_pan(cg_ui *ui, float dx, float dy);
CG_API void cg_ui_view(cg_ui *ui, float view[3]);

/* The signals on the bench (GAME_SPEC §13.3): timers, monitors, alarms, notice parts, writers, circuits.
 * Borrowed until the next call on this ui. */
typedef struct cg_part {
	const char *id; /* "monitor1" */
	const char *kind; /* "timer", "monitor", "alarm", "notice", "writer", "circuit" */
	int32_t col, row; /* its square */
	int32_t out; /* it signals */
	int32_t ringing; /* an alarm, until answered */
	double left_s; /* a timer's time left */
} cg_part;

typedef struct cg_signals {
	uint32_t size; /* sizeof(cg_signals), set by the caller */
	int32_t count;
	const cg_part *parts;
	int32_t wires, rigs;
	int32_t ringing; /* the alarms ringing */
	int32_t paused; /* the screen's clock is paused */
} cg_signals;

CG_API cg_status cg_ui_signals(cg_ui *ui, cg_signals *out);

/* The last notice (a refusal's reason, a failed invariant), "" if none; the
 * lab's report (as cg_lab_report). Borrowed until the next call on this ui. */
CG_API const char *cg_ui_message(cg_ui *ui);
/* (Stage 822) What stopped the screen's lab, where an invariant failed (JSON:
 * invariant, its id in GAME_SPEC §18's catalogue; message, the readout's;
 * violation; step; ticks; and cell, cell_name, vessel where known), "" while
 * it runs: for the host's log. Borrowed until the next call on this ui. */
CG_API const char *cg_ui_failure(cg_ui *ui);
/* The lab's save and the screen's work (chem-resume/1, Stage 196) once the
 * debug panel's "export" was pressed (GAME_SPEC §13.6), for the host to write;
 * "" when it was not since the last call. Borrowed until the next call on this
 * ui. */
CG_API const char *cg_ui_take_export(cg_ui *ui);
/* (Stage 1870, GAME_SPEC §13.9 "A report") Once the player asks for it (CG_KEY_REPORT, or the clock's menu): the lab and the
 * screen's work as cg_ui_resume_point gives them, for the host to write into a folder of its own with a picture and the
 * journal so far ("" else; borrowed until the next call on this ui). cg_ui_report_written: the folder, or why not ("" : it
 * was), said on the screen. */
CG_API const char *cg_ui_take_report(cg_ui *ui);
CG_API void cg_ui_report_written(cg_ui *ui, const char *folder, const char *why);
/* (Stage 186, GAME_SPEC §13.9) The lab journal ("chem-journal/1", JSON lines):
 * from cg_ui_record on, everything done to the screen's lab and every lab that
 * replaces it, with a checkpoint every five minutes of its clock. `host` names
 * the host (its name). cg_ui_take_journal: the text written since the last take,
 * for the host to append to its file ("" when none, or not recording); borrowed
 * until the next call on this ui. cg_ui_mark_journal: the lab's digest and its
 * save's hash written, where a journal ends (a last take follows it). */
CG_API cg_status cg_ui_record(cg_ui *ui, const char *host);
CG_API const char *cg_ui_take_journal(cg_ui *ui);
CG_API cg_status cg_ui_mark_journal(cg_ui *ui);
/* (Stage 196, GAME_SPEC §13.9) Where the game stands ("chem-resume/1": the
 * lab's save and the screen's work: the tutorial and its place, the report's
 * answers, the notebook, the calculator, the clock, the view, the panels), for
 * the host to keep; borrowed until the next call on this ui. cg_ui_resume: one
 * placed (its lab, then the screen's work), or CG_ERR_INVALID_ARGUMENT with the
 * reason in cg_last_error and the screen as it was. cg_ui_open takes one too. */
CG_API const char *cg_ui_resume_point(cg_ui *ui);
CG_API cg_status cg_ui_resume(cg_ui *ui, const char *resume_point);
/* (Stage 200, GAME_SPEC §13.9) A journal is kept only with the player's
 * approval. cg_ui_ask_keep_journal: the screen asks it (Keep, Discard) over
 * everything else, its input the question's alone until it is answered;
 * cg_ui_take_keep_answer: "keep" or "discard" once, "" before (borrowed until
 * the next call on this ui). cg_ui_set_journals: the kept journals listed in
 * the experiments' menu's replays, a JSON array of [name, label], newest first;
 * cg_ui_take_replay_asked: the name of the one chosen there, once, "" else. */
CG_API void cg_ui_ask_keep_journal(cg_ui *ui, const char *question);
CG_API const char *cg_ui_take_keep_answer(cg_ui *ui);
CG_API cg_status cg_ui_set_journals(cg_ui *ui, const char *journals_json);
CG_API const char *cg_ui_take_replay_asked(cg_ui *ui);
/* (Stage 243, GAME_SPEC §13.14) The replay library. cg_ui_set_journals takes
 * [name, label, source] too (source: the folder of others' it is from);
 * cg_ui_read_journal: a listed journal's text, read for what the library
 * shows of it (refused, with cg_last_error, where it is not one);
 * cg_ui_replay_asked_frame: where the replay last asked begins (-1: its start;
 * else a frame, played on from there); cg_ui_take_replay_folder_asked: 1 once
 * where "add a folder of replays" was pressed; cg_ui_add_replay_folder: the
 * folder chosen, kept in the settings (`replay_folders`). */
CG_API cg_status cg_ui_read_journal(cg_ui *ui, const char *name, const char *text);
CG_API int64_t cg_ui_replay_asked_frame(cg_ui *ui);
CG_API int32_t cg_ui_take_replay_folder_asked(cg_ui *ui);
CG_API void cg_ui_add_replay_folder(cg_ui *ui, const char *path);
/* (Stage 249, GAME_SPEC §13.16) Comparisons. cg_ui_take_compare_asked: the two
 * rows of the library chosen to compare, once, as JSON [[name, level], [name,
 * level]] (a level -1: the journal's free lab), "" else; cg_ui_open_comparison:
 * their journals' texts, each read by playing it a little each frame (the
 * catalogue and its files given each replaying screen, as cg_replay_open's;
 * read only during the call), shown in the library's place. */
CG_API const char *cg_ui_take_compare_asked(cg_ui *ui);
/* (Stage 250, GAME_SPEC §13.17) Side by side: while two replays are shown side
 * by side (the comparison's "watch side by side"), each one's screen (0, 1;
 * borrowed until the next cg_ui_frame of this screen: painted as any, with its
 * optical pass) and where it goes: its top-left on this screen and its scale;
 * null while none is shown. This screen's draw list is then the frame around
 * them (the screens painted after its commands before `above`), its optics
 * empty. (Stage 512) A host asks it every frame: it waits for none of the
 * frame's steps. */
CG_API cg_ui *cg_ui_side_screen(cg_ui *ui, int32_t run);
CG_API void cg_ui_side_place(int32_t run, float *x, float *y, float *scale);
/* (Stage 255) The pass's pixels a pixel of the screen (1; a side screen's 0.5):
 * cg_ui_optics made at it, its views and room with it; what is drawn and the
 * pointer the screen's own. */
CG_API void cg_ui_set_pass_scale(cg_ui *ui, float scale);
CG_API cg_status cg_ui_open_comparison(cg_ui *ui, const char *journal_a, int32_t level_a, const char *journal_b, int32_t level_b, const char *catalogue_json, cg_read_file read, void *user);

/* (Stage 200, GAME_SPEC §13.9) The visual replay: a journal a screen recorded,
 * played on a screen of its own from its inputs and frames (D9). Opened on the
 * journal's text and the catalogue the recording screen had (as for
 * cg_ui_experiments; each file read at once, kept for the replay's seeks);
 * NULL, with cg_last_error, for a journal that is not a screen's.
 * cg_replay_ui: the replaying screen, borrowed for as long as the replay is
 * open (the same pointer throughout, whatever a seek does), to draw, paint and
 * locate on; it is not closed, and its input is the replay's. cg_replay_watch:
 * a frame of the host's, playing the recorded frames its length holds at the
 * replay's speed; cg_replay_pointer: the host's pointer, for the replay's bar
 * (play, speed, the scrub bar, back to the lab); cg_replay_seek: to a frame,
 * exactly. */
typedef struct cg_replay cg_replay;
typedef struct cg_replay_state {
	uint32_t size; /* sizeof(cg_replay_state), set by the caller */
	int64_t frame, frames; /* the frames played, the journal's */
	double seconds, length; /* the screen's clock played, the journal's */
	double speed;
	int32_t playing, over, back_asked;
	const char *difference; /* "" while the lab agrees with the record; borrowed until the next call on this replay */
} cg_replay_state;
CG_API cg_replay *cg_replay_open(const char *journal, const char *catalogue_json, cg_read_file read, void *user);
CG_API void cg_replay_close(cg_replay *replay);
CG_API cg_ui *cg_replay_ui(cg_replay *replay);
CG_API cg_status cg_replay_add_pictures(cg_replay *replay, const char *pictures_json);
CG_API void cg_replay_set_title(cg_replay *replay, const char *title);
CG_API void cg_replay_watch(cg_replay *replay, double seconds);
CG_API void cg_replay_pointer(cg_replay *replay, float x, float y, int32_t state);
CG_API void cg_replay_set_playing(cg_replay *replay, int32_t on);
CG_API cg_status cg_replay_seek(cg_replay *replay, int64_t frame);
CG_API cg_status cg_replay_state_of(cg_replay *replay, cg_replay_state *out);
/* (Stage 145, GAME_SPEC §13.9) A set of exported files, each a name
 * ("notebook.csv") and its UTF-8 text, for the host to write in a folder of its
 * own. Borrowed until the next call on this ui. */
typedef struct cg_export_file {
	const char *name;
	const char *text;
	int64_t text_size; /* bytes, without the terminating zero */
} cg_export_file;
typedef struct cg_exports {
	uint32_t size; /* sizeof(cg_exports), set by the caller */
	int32_t count;
	const cg_export_file *files;
} cg_exports;
/* every export the bench has now: the notebook, its plot, the report, each
 * spectral viewer's spectrum */
CG_API cg_status cg_ui_exports(cg_ui *ui, cg_exports *out);
/* the set the notebook's "export" button asked for; count 0 when it was not
 * pressed since the last call */
CG_API cg_status cg_ui_take_exports(cg_ui *ui, cg_exports *out);
/* (Stage 220) what the author mode's "keep" made: cg_ui_authored's note, above */
CG_API cg_status cg_ui_take_authored(cg_ui *ui, cg_exports *out);
/* (Stage 245) what "make a pack" made: cg_ui_pack's note, above */
CG_API cg_status cg_ui_take_packs(cg_ui *ui, cg_exports *out);
CG_API const char *cg_ui_report(cg_ui *ui);
/* (Stage 205, GAME_SPEC §13.9) The formats the notebook's export panel saves,
 * comma-separated file extensions of "html", "md", "tex" (the lab report),
 * "csv", "json" (the data), "svg" (the plot); "docx" (Word, Stage 206): for
 * the host to keep between sessions and give back (unknown names ignored).
 * Borrowed until the next call on this ui. cg_ui_take_exports gives the chosen
 * set once "save to..." is pressed, for the host to write where the player
 * says. cg_ui_export_format_names: every format the panel has, chosen or not
 * (a host keeps what the player turned off, so a format added later is on). */
CG_API const char *cg_ui_export_formats(cg_ui *ui);
CG_API const char *cg_ui_export_format_names(cg_ui *ui);
CG_API cg_status cg_ui_set_export_formats(cg_ui *ui, const char *formats);
/* (Stage 238, GAME_SPEC §13.13) The player's preferences, a chem-settings/1
 * document (JSON): "player" (in each journal's header from then on),
 * "threaded", "governor", "journals" ("ask", "always", "never"),
 * "export_formats_off". The host keeps it between runs (adding its own
 * "folder"), gives it back with cg_ui_set_settings (refused, with
 * cg_last_error, where it is not one), and applies what is its own (the
 * thread, the governor, the journals). cg_ui_take_settings_changed: 1 where
 * the screen changed them since the last call (the settings panel, the
 * export's boxes), then 0. cg_ui_settings is borrowed until the next call on
 * this ui. */
CG_API const char *cg_ui_settings(cg_ui *ui);
CG_API cg_status cg_ui_set_settings(cg_ui *ui, const char *settings_json);
CG_API int32_t cg_ui_take_settings_changed(cg_ui *ui);
/* (Stage 1992, GAME_SPEC §12.5 The smell at the pointer) The table of smells, data/smell/table.json's text: a file beside the
 * game under a licence of its own, never in this library. NULL or "": none, and nothing smells. A text that is not one:
 * refused with cg_last_error, and the screen keeps what it had. */
CG_API cg_status cg_ui_set_smells(cg_ui *ui, const char *table_json);
/* (Stage 205) The lab report as it stands, in one format ("html", "md",
 * "tex"); "" for another. Borrowed until the next call on this ui. */
CG_API const char *cg_ui_lab_report(cg_ui *ui, const char *format);
/* (Stage 206) The lab report in any of its formats ("docx", "html", "md",
 * "tex") as bytes: borrowed until the next call on this ui; another format
 * CG_ERR_INVALID_ARGUMENT. */
CG_API cg_status cg_ui_lab_report_file(cg_ui *ui, const char *format, const char **bytes, int64_t *size);

/* The centre of a named thing on the screen, for tests and scripted hosts:
 * "item:flask", "square:11,12", "cabinet", "outbox", "valve:burner@0.5",
 * "stir:flask", "panel:pour", "panel:slider@0.25", "panel:tip:malachite",
 * "panel:cancel", "pause", "speed:600", "check", "reset". 0 when it is not on
 * the screen now. */
CG_API int32_t cg_ui_locate(cg_ui *ui, const char *what, float *x, float *y);

/* The same, after scrolling it into sight as a hand turns the wheel: a row of
 * the experiments' list, an item scrolled out of the cabinet's (lab::scroll_to);
 * (Stage 290) a thing of the bench past the view, the view's "whole" pressed;
 * (Stage 679) one in a shut panel, the pointer left over the panel's booknote
 * (it opens), or one the open panels cover, the pointer left off them.
 * 0 when it is nowhere to be scrolled to. */
CG_API int32_t cg_ui_reveal(cg_ui *ui, const char *what, float *x, float *y);

/* ---- (Stage 1391, GAME_SPEC §13.32) the calculator's prediction: two substances and the conditions, what the bench
 * itself does with them (a hidden test tube, the bench's own kernel), run on a worker thread of its own, off the frame.
 * ASK_JSON: {"a": species, "b": species, "celsius": 25, "mol_a": 0.1, "mol_b": 0.1, "water_g": 1000, "seconds": 600,
 * "add": "acid"|"base", "add_mol": 0.1} (all but a and b as given). TABLES: a loaded set (the job keeps it alive), or
 * NULL: the build's. MET_JSON: a JSON array of the species the player has met (NULL: any may be asked; an unmet one is
 * refused, an unmet product flagged). SOURCES_JSON: data/sources.json's text (NULL: each number's path alone). NULL,
 * with cg_last_error, where the ask is no ask. */
typedef struct cg_prediction cg_prediction;
CG_API cg_prediction *cg_predict_start(const char *ask_json, const cg_tables *tables, const char *met_json, const char *sources_json);
/* nonzero once it is done */
CG_API int32_t cg_predict_done(const cg_prediction *prediction);
/* its result as JSON ({"kind": "reacts"|"unknown"|"slow"|"back"|"refused", "said", "processes", ...}), waiting where
 * it is not done; borrowed until the prediction is freed */
CG_API const char *cg_predict_result(cg_prediction *prediction);
/* the wall milliseconds it took (0 until done) */
CG_API double cg_predict_ms(const cg_prediction *prediction);
/* waits for it where it runs */
CG_API void cg_predict_free(cg_prediction *prediction);

#ifdef __cplusplus
}
#endif

#endif /* CHEM_API_H */
