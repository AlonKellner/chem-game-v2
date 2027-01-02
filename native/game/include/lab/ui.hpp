#pragma once

#include "lab/a11y.hpp"
#include "lab/colour_names.hpp"
#include "lab/export.hpp"
#include "lab/frame_log.hpp"
#include "lab/lab.hpp"
#include "lab/level.hpp"
#include "lab/procedure.hpp"
#include "lab/smell.hpp"
#include "lab/sound.hpp"
#include "lab/optics_scene.hpp"
#include "lab/spectrometer.hpp"
#include "lab/text_spans.hpp"
#include "lab/tutorial.hpp"
#include "lab/view.hpp"

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <utility>
#include <string>
#include <string_view>
#include <vector>

// The screen, engine-free (GAME_SPEC §13): a lab, a pointer, and a draw list.
// A host forwards the mouse, calls frame() and paints the list; everything a
// player does on the screen becomes a lab command here, so it is the same on
// every host and is tested without one.
//
// The screen is 1920 x 1080: the cabinet on the left, the bench in the middle,
// the outbox under it, the readouts on the right, the clock on top.
namespace lab {
// (Stage 1326, GAME_SPEC §13 Booknotes) how long the pointer rests on a booknote before its panel opens: a hand that brushes
// it on its way elsewhere (some 70 ms) opens nothing, as a person's hover means to
inline constexpr double BOOKNOTE_REST_S = 0.15;
// (Stage 1326, SM1) how long a booknote's panel takes to slide in from its edge of the screen, or back: what it covers of
// the bench is covered over frames, as a hand slides a drawer, never at once (it is where it opens for the hand at once)
inline constexpr double PANEL_SLIDE_S = 0.2;

struct DrawCommand {
	enum Type : int32_t { Rect = 0, Outline = 1, Line = 2, Polygon = 3, Circle = 4, Text = 5, Image = 6, Smell = 7 };
	int32_t type = Rect;
	uint32_t color = 0xffffffff; // 0xRRGGBBAA
	// Outline, Line: the line's width. (Stage 779, the mockup) Rect: from 2 up, its corners' radius, `count` its shadow's
	// reach (px, soft, below and around it). Text: its style, 1 plain, 2 bold, 3 turned a quarter to read upward, 4 both;
	// (Stage 1846) 10 n + k: the k-th of its n equal upright strips alone
	float width = 1.0f;
	int32_t first = 0; // Polygon: its first point (a pair of floats). Text: the offset of its string
	int32_t count = 0; // Polygon: how many points. (Stage 779) Outline: from 1 up, its corners' radius (px)
	// Rect, Outline: x, y, w, h. Line: x1, y1, x2, y2. Circle: centre and w = radius.
	// Text: x, y of its baseline's start and h = its size. Image (Stage 61): x, y, w, h, the picture `first` of the
	// list's images stretched over it. Smell (Stage 1992): x, y, w, h, a disc of a smell's bands by the numbers `first` of the
	// points, `count` pairs of them (SMELL_FLOATS, as paint_smell lays them: chem_api.h's CG_DRAW_SMELL).
	float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
};

// A picture the screen paints (Stage 61: a supply's, captured ahead): its pixels across and down, 8-bit sRGB red,
// green and blue row by row from the top, and a hash that moves only when a pixel does (a host keeps its texture by it)
struct DrawImage {
	int32_t w = 0, h = 0;
	const uint8_t *rgb = nullptr;
	uint64_t hash = 0;
};

struct DrawList {
	std::vector<DrawCommand> commands; // in painting order
	int32_t above = 0; // the first command painted over the optical pass (§12); those before it are under it
	std::vector<float> points; // x, y pairs
	std::string text; // the strings, each ended by a NUL
	std::vector<DrawImage> images; // (Stage 61) the pictures painted, borrowed until the next frame
	int32_t panel_first = 0, panel_end = 0; // (Stage 1714) the tables' panel's commands: in the screen's own coordinates, wherever they lie
};

class SideBySide; // (Stage 250: lab/side_by_side.hpp)

// (Stage 1087, GAME_SPEC §11 Drops, A falling drop seen) A drop in the air from a tip or a lip, as the screen places it
// (Stage 1190: the pass draws it, the body that hung; nothing is laid over the pass): a capsule `r` about the way from
// its tail (where it was a frame's lab time ago) to its head, in screen pixels, `rgba` what its liquid lets through of
// white over its width at its own absorbance (its alpha the darkening), or a clear liquid's (`lens`)
struct FallingDrop {
	std::string id; // "<vessel>~drop<n>"
	float x = 0.0f, y = 0.0f, tail_x = 0.0f, tail_y = 0.0f, r = 0.0f;
	uint32_t rgba = 0;
	bool lens = false;
};

// (Stage 528) how many supplies' pictures' keys have been spelled out since the program began: a supply's is kept until
// what it is spelled from changes (a test's: a frame with nothing changed in Supplies spells none)
unsigned long long supply_keys_spelled();

// (Stage 1174, GAME_SPEC §13.7 Puzzles; puzzle system 1) a section of the puzzles' journey, and a puzzle as the list has it
struct SectionView {
	std::string id, title, summary, explain;
	bool operator==(const SectionView &) const = default;
};
struct PuzzleView {
	std::string id, title, summary;
	std::string kind; // "I" introduction, "R" riddle, "T" test, "S" show-off
	std::string section; // its section's id
	std::vector<std::string> hints; // (session Puzzle's help layer)
	std::string explain; // its optional walk-through
	bool solved = false; // chem-progress/1 holds it
	bool open = true; // (Stage 1435) in sequence: solved, the first, after a solved one, or let in so far
	bool operator==(const PuzzleView &) const = default;
};

class Ui {
public:
	// a bench, or (Stage 71) a lab's save (chem-save/2 or an older /1, the debug panel's export) as it was saved
	static std::unique_ptr<Ui> open(std::string_view bench_json, std::string &why);
	// (Stage 148, GAME_SPEC §13, A lab's tables) its lab on tables given, as Lab::open and Lab::load (lab/tables.hpp);
	// every lab the screen opens after it (an experiment's, a reset's, a copy) is on that lab's tables
	static std::unique_ptr<Ui> open(std::string_view bench_json, std::string &why, const Tables &tables);
	~Ui();

	// The pointer, in screen pixels, whether its button is down, and the keys
	// held with it: a click with one adds an item to the selection or takes it
	// away (§13.1).
	// keys held with the pointer, and its right button (Stage 27: the full menu over a vessel)
	enum Mod : int32_t { ModShift = 1, ModCtrl = 2, ModMeta = 4, ModAny = 7, ModRight = 8 };
	void pointer(float x, float y, bool down, int mods = 0);
	// (Stage 1326) a jump's hand resting where it is for `seconds` of the screen's own time, the lab's standing: a booknote
	// rested on opens its panel, and the panels are drawn where they settle (plays and tests that jump; a person-paced hand
	// rests through frames)
	void hand_rests(double seconds);
	// A key for the part editor's focused field (GAME_SPEC §13.3): text (a
	// character, by its code point), backspace, enter (set), escape (cancel; with
	// no editor open, let go of the selection).
	// (KeyView, Stage 42: the room seen whole again, at 1x)
	// (Stage 262, GAME_SPEC §13.18) the keyboard's focus: Tab and Shift+Tab (KeyBackTab) between the screen's stops, the
	// arrows within a grid's group, KeyMenu (Shift+Enter, the menu key) a right-click at the focus; Enter and a space
	// press the focus (a field focused takes them as typed). A press so is the press a click at the focus makes, and
	// recorded as the pointer's.
	enum Key : int32_t { KeyText = 0, KeyBackspace = 1, KeyEnter = 2, KeyEscape = 3, KeyUndo = 4, KeyView = 5, KeyTab = 6, KeyBackTab = 7, KeyUp = 8, KeyDown = 9, KeyLeft = 10,
		KeyRight = 11, KeyMenu = 12,
		KeyFrameLog = 13, KeyFrameLogSave = 14 /* (Stage 1653) F3: the frame-time overlay on or off (its file written as it goes off); F4: the file now */,
		KeyReport = 15 /* (Stage 1870) F5: the situation written for a report (take_report) */ };
	void key(Key key, uint32_t codepoint = 0);
	// (Stage 1861, GAME_SPEC §13.3 Pasting) text from outside (the host's clipboard, UTF-8) typed into the field being typed in, as
	// one line of the characters it takes; with no field, or nothing that fits, the message says so and nothing else is done
	void paste(std::string_view utf8);
	// (Stage 1653, lab/frame_log.hpp) the host's measured frame (its delta, the window in pixels, the display's scale, the
	// machine's load: negative unknown) into the ring of the last 600; the overlay (off as opened) shows its statistics in a
	// corner and draws nothing while off. The file's folder and the name it goes by (<stamp>.json): set by the host; written as
	// the overlay goes off, by KeyFrameLogSave and by write_frame_log (the host's exit: only once the overlay has been on).
	void frame_note(const FrameSample &sample);
	void set_frame_log_dir(const std::string &dir, const std::string &stamp);
	bool frame_log_shown() const;
	const FrameLog &frame_log() const;
	bool write_frame_log(std::string &path, std::string &why, bool only_if_used = false);
	// The view of the room (GAME_SPEC §13.1, Stage 42): a camera on the bench and the wall above it (Stage 290: the
	// cabinet and the outbox stay as they are, with the top bar, the readout's column and the panels), from 1x (all of
	// it) to 16x. Zoomed by `factor` about a point of the screen (what is under it stays under it), moved by a hand's
	// drag (pixels of the screen); reset_view to the experiment's first view (Stage 290: what is placed, fitted with a
	// quarter of its size more on every side, no closer than 4x; nothing placed, the bench's middle at 2x), whole_view
	// to 1x. The room is laid out anew at each view: its bodies, the wall and the depths, so a closer view shows what is
	// finer (a screen's subpixels). The pointer's points over the bench are the view's.
	void zoom(float x, float y, float factor);
	void pan(float dx, float dy);
	void reset_view();
	// (Stage 1769) the farthest zoom out is the room whole, not the level's bounds (Stage 1669): a play's own ("whole_room"), where its records were made at the room's scales; nothing else sets it
	void set_whole_room(bool on);
	void whole_view();
	View view() const;
	// Whether the view is moving (Stage 42; GAME_SPEC §12.3): it changed within the last VIEW_QUIET_MS of the screen's
	// clock (Stage 280: its frames' seconds summed, so a play rests after the same frames at every run).
	// While it moves the scene (optics()) is not made again: it stands at the view it was made at (scene_view()),
	// and a host shows its pixels carried to the view now, tracing nothing; at rest it is made at the view once.
	static constexpr double VIEW_QUIET_MS = 120.0;
	bool view_moving() const;
	View scene_view() const;
	// the room's part of the screen, which the view is of
	static ViewRoom view_room();
	// (Stage 255, GAME_SPEC §13.17) the pass's pixels a pixel of the screen: optics() made at it, every length of the
	// screen `s` of its own (1; a side screen's 0.5: its pass at half the pixels each way). The view is a similarity
	// (O18) at any; what is drawn, the pointer and the probes stay the screen's own
	void set_pass_scale(float s);
	float pass_scale() const;
	// (Stage 1275) the angle a pass's pixel subtends at the eye of a person at the bench (optics_eye_deg_per_px at the
	// view's scale: the bench's glassware's pixels a centimetre)
	// (Stage 1743) 0, no glare, while the view is the infrared's
	double eye_deg_per_px() const;
	// A frame of real time: the lab advances by it times the speed. One step
	// of each frame is checked against every invariant; all of them when the
	// screen's "check every step" is on.
	void frame(double seconds);
	// A frame's time for the lab's steps (Stage 36; GAME_SPEC §13.1), in milliseconds of the CPU: a frame runs
	// whole steps of 1/60 s until it has spent it, and what it could not run is run in the next frames (no more
	// than one frame's worth is carried), so a frame costs the same at any speed of the clock and a heavy moment
	// runs the clock slower, never the picture. 0 (as opened): no budget, every step a frame asks is run (up to
	// twenty seconds' worth). The steps are the same steps however they fall into frames (D1).
	void set_budget(double ms);
	// (Stage 1754) for tests only: the length of a hand's pour plan (lab seconds; the user's is 1.5) and the clock's pace while it pours (1x). 0, 0: as opened
	void set_pour_plan_for_test(double plan_seconds, double pace);
	// (Stage 164, GAME_SPEC §13.1) The lab's steps on a thread of their own: a frame asks its steps of it and
	// returns, and the screen is painted (draw(), optics()) while they run; anything else asked of the screen waits
	// for them first, so a frame's steps are run for whoever looks. The same steps (D1). Under a budget the steps
	// have it whoever waits, as on the screen's own thread, and past it go on while nobody waits for the lab, until
	// they have had `most_ms` (0: the budget alone). Off as a screen opens: a host with a second core turns it on,
	// and gives `most_ms` most of a frame.
	void set_threaded(bool on, double most_ms = 0.0);
	// (Stage 586, GAME_SPEC §13.1) threaded, a frame that finds the last frame's steps still running, nothing on the
	// screen moving by itself (no hand at work, no shake, the view still), gives them its time (a quarter second at most)
	// and waits for none of them: the picture stands as the lab stood. The same steps (D1). Off as opened.
	void set_unwaited(bool on);
	int64_t frames_kept() const; // how many frames kept their time so
	// (Stage 1861) a test's: a batch with the thread counts as running however fast this machine ran it, so unwaited frames are kept
	// short on any machine, as on one whose steps outlast a frame (a quarter second at most; what waits for the steps still has them)
	void hold_steps(bool on);
	// (Stage 586) whether the last frame's steps still run on their thread: what asks of the lab now waits for them
	bool steps_running();
	bool threaded() const;
	// How many times something asked of the screen found a frame's steps on their thread and waited for them (one a
	// frame, for a host that asks in the right order: what it paints with, draw(), optics(), view(), scene_view() and
	// view_moving(), never waits).
	int64_t waits() const;
	// (Stage 527, GAME_SPEC §13.1) whether a command that runs the lab's time itself (the pour panel's "pour") is with
	// the stepping thread still: frames are drawn meanwhile (the pour as it goes), and a pointer, a key, a wheel are
	// kept in their order and done once it has ended. Only where the thread has a most of its own (set_threaded's
	// most_ms over 0: a host that draws to a display); else a command is waited for in the press that gives it.
	bool command_running() const;
	// (Stage 512) the lab's views made on the screen's own thread: none of a frame whose steps a thread ran
	int64_t views_made() const;
	// (Stage 1647) how many times a balloon's shape was compared with the one it holds (a test's counter)
	int64_t balloon_compares() const;
	// (Stage 1647) the calls that ask a balloon's shape and the hit tests' sweeps over the items; and a test's switch for the
	// hold as Stage 1429 made it (one entry for an id, no memory), to count what it cost beside what it costs
	int64_t balloon_asks() const;
	int64_t item_asks() const;
	void set_balloon_hold_legacy(bool on);
	int64_t balloon_solves() const; // (Stage 1647) shapes solved anew
	void set_balloon_log(bool on); // record each state a balloon's shape is asked at
	std::vector<std::string> balloon_states() const;
	// The debug infrared view (GAME_SPEC §12.4, Stage 46): the whole picture as an 8-14 um thermal camera sees it, a
	// temperature a colour (the debug panel's "infrared"); off as opened.
	void set_infrared(bool on);
	// (Stage 1773) a vessel's hover card tells its name, reading and rows (the debug panel's "facts"); off as opened, the layers bar
	// alone.
	void set_card_facts(bool on);
	// (Stage 1773) the contents title a vessel's hover card stands above it with ("" none: no such vessel, empty, or the bench keeps its contents)
	std::string vessel_title(std::string_view id) const;
	bool infrared() const;
	// (Stage 90) the room's lights, a share of their full light (the top bar's "lights"; Stage 1222: a dimmer, where it is
	// set, 0.01 to 1; the room drawn follows it over some 0.25 s)
	double room_level() const;
	// The supplies' pictures (GAME_SPEC §13.1, Stage 61): each supply's box is a picture captured once, by the
	// renderer's own source on the CPU, of it alone in its box as the room lights it, kept by what is drawn of it.
	// A host gives back what it kept (`add_pictures`: those built ahead for the benches of data/, then its own), and
	// keeps what is new (`pictures`, a "chem-pictures/1" text of every one there is; `pictures_changed` while one
	// was captured since it was last taken). A box with no picture yet is drawn by the pass until its own is
	// captured, apart, a supply at a time. `capture_pictures` captures every one this bench lacks, waiting (a build's
	// tool, a test). (Stage 86) A picture's key holds the renderer's (RENDERER_KEY, a hash of the files it is rendered
	// by), and a file says which renderer made it: one of another renderer's is taken as none, and `pictures` gives
	// this one's alone, so a change to the renderer captures every picture again and leaves none of the old behind.
	bool add_pictures(std::string_view text, std::string &why);
	std::string pictures();
	bool pictures_changed() const;
	void capture_pictures();
	// (Stage 93) what a build's tool shares pictures by: every supply of this bench with its picture's key, as
	// "chem-picture-keys/1" ({"renderer", "supplies": [{"id", "key"}]}, the supplies in their order), and one supply's
	// picture captured alone, waiting (false: no supply of that id). Kept by key in a store any tree reads.
	std::string picture_keys() const;
	bool capture_picture(const std::string &supply);
	// whether a supply with no picture has its own captured apart, a supply at a time (a host's choice: off as opened)
	void set_capture_ahead(bool on);
	// What a thermal camera on the bench last read (Stage 48): its hottest, coldest and centre (C) and where its hottest
	// and coldest are (its sensor pixels from its frame's top-left), the span it shows and at what gain; false until
	// its first reading.
	struct ThermalShown {
		double hottest_c = 0.0, coldest_c = 0.0, centre_c = 0.0;
		int hot_x = 0, hot_y = 0, cold_x = 0, cold_y = 0;
		double low_c = 0.0, high_c = 0.0;
		std::string gain;
		bool over = false;
	};
	bool thermal(std::string_view camera, ThermalShown &out) const;
	// what the budget is measured by: milliseconds, from any start (a test gives its own; by default the
	// steady clock). (Stage 280) What a frame's work costs alone, the steps' budget and the probes' rays: the view's
	// rest and the probes' scene go by the screen's own clock, the frames' seconds
	void set_clock(std::function<double()> ms_now);
	// the clock's speed the lab has kept to over the last frames (the speed chosen, or less where the budget
	// held it back); 0 while paused
	double achieved() const;
	// (Stage 1673) what the steps of the last frame took of the budget (ms), and the frames made so far (a hand's
	// pour frame is one): both for tests
	double budget_used_ms() const;
	uint64_t frames_made() const;
	// What to paint now: the commands under the optical pass, the pass itself
	// (what is in the vessels and the balloons, from optics()), the commands over it.
	const DrawList &draw();
	// (Stage 1087) the drops in the air as the last scene made has them, placed by the view now
	std::vector<FallingDrop> falling_drops() const;
	// What the optical pass shows now (GAME_SPEC §12).
	const OpticsScene &optics();
	// (Stage 1749) the most cells a focus ring's mask was made on so far: a test holds it to the view's size at any zoom
	std::size_t focus_mask_cells() const;
	std::size_t focus_rings_made() const; // (rings built so far: a count a test holds)
	float joined_level_most() const; // (the joined line's own level, the highest of any: a test holds its way in and out)
	// (Stage 621) What the optical pass would show at the view now: optics() while the view rests; while it moves the scene
	// made at the view as it is, which optics() is not (a study's truth for the frames of a view's move: O50). The scene
	// the host carries stays as optics() made it.
	const OpticsScene &optics_now();
	// A spectral viewer's probe, as it has read so far, and the picture on its screen (GAME_SPEC §13.1, Stage 42);
	// null for none such, or one not yet on the screen. Read when the scene is made (optics()).
	const Spectrometer *probe(std::string_view viewer) const;
	// (Stage 273, GAME_SPEC §13.18, D29) the colour reader: the vessel the readout shows (its id; "" none), the point it
	// reads in the scene's pixels, whether it has named it, what it read (L*a*b*) and its name; the scene it reads
	// (the probes', without their own heads)
	struct ColourRead {
		std::string item;
		double x = 0.0, y = 0.0;
		bool settled = false;
		CieLab lab;
		ColourName named;
		ColourName told; // (Stage 922) the last it read settled: what is told while it reads again (empty: none yet)
		const OpticsScene *scene = nullptr;
	};
	ColourRead colour_read() const;
	// (Stage 278, GAME_SPEC §13.18, D30) what a press at (x, y) on the bench takes of the items and their handles
	// ("item:<id>", "port:<id>", "sense:<id>", "outlet:<id>", "plunger:<id>", "frame:<id>", "probe:<id>"; "" nothing),
	// each press area at least `least` of the screen's pixels across (the game's 24); and every such target on the
	// bench now, with its centre (Stage 290: both on the screen, through the view; a target the view does not show is
	// not among them)
	std::string press_takes(float x, float y, float least = 24.0f) const;
	struct PressTarget {
		std::string name;
		float x = 0.0f, y = 0.0f;
	};
	std::vector<PressTarget> press_targets() const;
	const Picture *screen(std::string_view viewer) const;

	// The screen's lab. (Stage 164) With the steps on their thread, asked for again after each frame: asking waits
	// for the frame's steps, and a reference kept over a frame does not.
	Lab &lab();
	// A tutorial over the lab (GAME_SPEC §13.2): its card above the readout,
	// and a pointer at what its step asks for. false, with the reason, for a
	// tutorial this bench cannot follow. Reset starts it again.
	bool tutor(std::string_view tutorial_json, std::string &why);
	// null without one
	const Tutorial *tutorial() const;
	// Strict (as opened, and the card's switch, tutorial:strict; GAME_SPEC §13.2, Stage 41): a running
	// tutorial refuses every gesture its step does not ask for, and its clock waits while the step asks for
	// one. Free: it only points at what the step asks for; every gesture is the player's, and so is the
	// clock. Steps pass by the state either way, and a failure fails the run either way. The mode is the
	// screen's: it stays through a reset and another experiment.
	void set_strict(bool strict);
	// (Stage 197) The host's optical pass still compiling for its GPU: READY of TOTAL passes so far. A note over the
	// screen while READY < TOTAL (what is drawn by a pass not yet compiled shows the plainer pass's picture); none once
	// every one is, or with TOTAL 0.
	void set_preparing(int32_t ready, int32_t total);
	// (Stage 244, GPU_QUALITY.md §3.1: OFF) The host has no optical pass (no compute: a browser, Godot's Compatibility
	// renderer, a machine without Vulkan or D3D12; or its pass not yet compiled): draw() then composes the room
	// itself, so the instruments read, and paints what takes space flat, under what is drawn over the pass.
	void set_flat(bool flat);
	bool flat() const;
	// (Stage 349, GAME_SPEC §12.3 "Seen while compiling") whether the host's passes over the bodies read by their own
	// rays are ready: `rays` those without groups (corners, beams, lean beams), `groups` those with (OPTICS_GROUPS). Where
	// a rectangle's are not (by the scene's rectangle_groups, as the host's pass decides it), the pass leaves every
	// rectangle to its screen's pass, plainer (clear glass shows nothing): draw() then paints every body that has a
	// rectangle flat, over the pass's picture, so that nothing the hand works with is unseen. Both by default.
	void set_passes_ready(bool rays, bool groups);
	// (Stage 349) whether the last draw() painted the bodies read by their own rays flat over the pass, and how many commands
	int32_t rays_flat() const;
	// (Stage 349) the last flat painting's commands for each body composed (the scene's bodies, in its order): what the
	// invariant "every body is seen" reads; empty when nothing was painted flat
	const std::vector<int32_t> &flat_painted() const;
	bool strict() const;
	// (Stage 1412) a strict tutorial's clock standing for a gesture owed (not while a hand's plunger or a tap's fill it set
	// going takes the lab's time)
	bool clock_held() const;
	// The experiments (GAME_SPEC §13.7, Stage 41; `chem-experiments/1`): each an id, a title, a summary, its
	// bench and its tutorial (null for none) inlined, all of them opened here and refused if one cannot be
	// (with the reason). The top bar's "experiments" opens a list of them; one chosen opens its bench and its
	// tutorial in place of what is open, and reset starts it again. The entry that is what is open now is
	// marked as shown. A bench or a tutorial given as a path (the catalogue file's own, data/experiments.json)
	// is read by `read` (none: refused); it gives the file's text, or nothing for one it cannot read.
	// (Stage 78) The list is one column of rows under a search field, ten on the screen at once, scrolled a whole row
	// at a time by the wheel or a trackpad's two fingers (anywhere while it is open) or its bar held; it opens with
	// the entry shown in sight. While it is open the keys are its field's: each typed word must start one of an
	// entry's words (its id's, title's, summary's and its "keywords"' if it has them; lab/search.hpp), Enter opens
	// the first row left, Escape clears the query or, with none, closes the list; closed, the query is let go.
	// (Stage 1207, GAME_SPEC §13.7 "A model"; docs/TDD_1207_MODEL_SWITCH.md) The catalogue's "models" (each a chem-model/1
	// manifest's path beside it, chemdata/model.hpp) are listed by the list's "models" panel after the official (the
	// build's tables): one chosen opens the bench again, fresh, on its tables, read then through `read` (the official's
	// files, its patches applied as they are read) and kept; the top bar names it while it is not the official. So
	// `read`, and what it reads by, is kept as long as the screen is: a host's reader lives as long as its screen.
	bool experiments(std::string_view catalogue_json, std::string &why, const std::function<std::optional<std::string>(const std::string &path)> &read = {});
	// (Stage 1207) the id of the model the bench runs on ("official": the build's own tables)
	std::string model() const;
	// (Stage 1174, GAME_SPEC §13.7 Puzzles; puzzle system 1) the puzzles' catalogue (data/puzzles.json, chem-experiments/1
	// with "sections"): every entry a puzzle with its kind and a section the catalogue has; each opened here as an
	// experiment is, and the catalogue refused whole where one is not. Their own list (the inbox's answer to q1084)
	bool puzzles(std::string_view catalogue_json, std::string &why, const std::function<std::optional<std::string>(const std::string &path)> &read = {});
	std::vector<SectionView> sections() const;
	std::vector<PuzzleView> puzzle_list() const; // each puzzle in the journey's order, solved where chem-progress/1 has it
	// (Stage 223, GAME_SPEC §13.7 How far to trust it) an experiment's trust page (lab/trust.hpp), from the data the
	// catalogue's reader gave beside it (simplifications.json, sources.json, instruments.json); none, with why, where it
	// has no such experiment or the reader had no simplifications.json. A row of the experiments' list has its button
	// ("how far to trust it", `trust:<id>`): the page queued for the host as an export (take_exports), in each of the
	// export panel's document formats chosen (HTML where none is), trust_<id>.<format>
	std::optional<doc::Document> trust_page(std::string_view id, std::string &why) const;
	// (Stage 220, GAME_SPEC §13.11) The author's own catalogue (user://authored/experiments.json, its benches beside
	// it, read by `read`): listed after the game's under "Yours", played and authored again; one whose id the game's
	// catalogue holds is left out. An empty list is no entries.
	bool authored(std::string_view catalogue_json, std::string &why, const std::function<std::optional<std::string>(const std::string &path)> &read = {});
	// (Stage 245, GAME_SPEC §13.15) A level pack (lab/pack.hpp) from its file's bytes, under its name (the file's, without
	// ".zip"): its levels listed after the game's and the author's own, in the packs' names' order, each named
	// "<pack>/<id>" and marked with its pack; one of the same name replaced. Each level is opened as a catalogue's is: a
	// pack that is not one, or with a level that does not open, is refused whole, with why, and nothing of it listed.
	bool pack(std::string_view name, std::string_view bytes, std::string &why);
	std::vector<std::string> packs() const; // the packs listed, by name
	// the list's "packs" panel: "import a pack" pressed, once (the host asks for a zip, reads it, gives it to pack()
	// and, listed, copies it into user://packs/); "make a pack": what it made, once, each "<name>.zip" for the host to
	// write under user://packs/ (already listed)
	bool take_import_asked();
	std::vector<exports::File> take_packs();
	// (245.4) a pack's replay, by the name the replay library gives it ("pack:<pack>/replays/<file>.jsonl", what
	// take_replay_asked() says when it is chosen): its journal's text ("": no such), the screen's while the pack is
	// listed
	std::string_view pack_journal(std::string_view name) const;
	// (Stage 262, GAME_SPEC §13.18; lab/a11y.hpp) The element tree: every element on the screen now, as a screen reader
	// and the keyboard see it (its name, Ui::locate's; its role, label, value, state, actions, rectangle and group), in
	// reading order. The screen is painted for it (its labels are what is drawn).
	std::vector<a11y::Element> elements();
	// (Stage 1151) the open panel over a thing of the room ("notices", "notebook", ...), which is then not in the tree: a
	// press there is the panel's; "" where nothing lies over it
	std::string covered(std::string_view name) const;
	// the keyboard's focus: an element's name ("" none; a bench's square "square:c,r"), set as Tab would (an element a
	// screen reader's focus moved to), and what to say of where it moved, once ("" nothing new)
	void focus(std::string_view name);
	std::string focused() const;
	// (Stage 288) what the focus stands for: a square's, the item standing on it ("item:<id>"; "" none); glass tubing's
	// fine point while it is laid ("tubing-point:x,z", cm); else the focus
	std::string focus_means() const;
	// (Stage 288) the presses the pointer has made, not the keys (a key's press is a click at the focus): the keys way
	// (lab/verify.hpp) holds it at none
	int64_t pointer_presses() const;
	std::string take_spoken();
	// (Stage 1456; a test's, never set in play) while held, a prediction asked of the calculator is made but does not
	// begin; released, it runs. Nothing of its answer or of the frame changes
	void hold_predictions(bool held);
	// the settings' "read aloud" (chem-settings/1 `speak`): the host says what take_spoken gives through the platform's
	// text-to-speech; and an element pressed by its name, as Enter on it does (a screen reader's click; `menu`: as
	// Shift+Enter): false where it is not on the screen
	bool speak() const;
	// (Stage 715, GAME_SPEC §13.22) the lab's sound: `frames` stereo frames (left, right) at `rate` Hz, made from the
	// bench as the last frame left it (paused, it falls silent over a glide), the settings' volume and mute over it;
	// every sample exactly 0 where nothing sounds. It waits for nothing: the stepping thread's steps are heard once
	// collected. The settings' volume (0 to 1, chem-settings/1 `volume`) and mute (`mute`; M on the keyboard)
	void sound(float *lr, int frames, int rate);
	double volume() const;
	bool muted() const;
	// (Stage 1820, AU2) from now the sound keeps its accounts, and what they say (a test's: lab/sound.hpp)
	void audit_sound();
	std::vector<sound::Share> sound_account() const;
	void sound_false_set_down(const std::string &id); // (Stage 1893) the fault its check is for: a set-down heard, and nothing moved
	uint64_t drops_heard() const; // (Stage 1796) how many drops the sound has let land (a test's count)
	// (Stage 1079, GAME_SPEC §13.23) asleep: the player away, the game spends next to nothing. Watched (a host's window a
	// person plays, not a play's), it falls asleep after the settings' `sleep_min` of the screen's clock with no input (0:
	// never); sleep(true) at once (Z on the keyboard, the settings' "sleep now", a host's window minimised). It dozes first
	// (SLEEP_DOZE_S: a veil drawn over the screen, the sound gliding to silence), then sleeps: frame() does nothing, the
	// lab's clock stands, and a host draws nothing new until it wakes. Any input wakes it at once (sleep(false) too), and
	// does no more than wake it: a press so, and what the button does until it is let go, are not the bench's. The veil
	// lifts over SLEEP_LIFT_S. asleep(): asleep (a host's cue to rest), not dozing
	static constexpr double SLEEP_DOZE_S = 0.5, SLEEP_LIFT_S = 0.2;
	void watch_idle(bool on);
	void sleep(bool on);
	bool asleep() const;
	bool sleeping() const; // dozing or asleep
	// (Stage 1124, §13.23) the host's window minimised (on) or shown again (off): asleep or running on as the player's
	// setting says ("ask": asleep, and asked once it is shown again whether it should pause when minimised)
	void minimised(bool on);
	bool asking_minimised() const;
	// (Stage 1193) the host's window as it is: minimised (its mode), and whether it can be drawn (on macOS, Cmd+H hides it
	// and a window covered whole is not drawn, its mode as it was). Out of sight, either way, is minimised; in sight behind
	// another app (only its focus gone), it runs on
	void window(bool minimised_mode, bool drawn);
	// (Stage 1240, GAME_SPEC §13.25 Text in runs) text in runs shown over the screen, its first baseline at (x, y), wrapped
	// to `width` at `size` (lab/text_spans.hpp's lay_block), each run one Text command (its w 1 + its face), until
	// shown again with none; a run's hover name is a name Ui::locate and Ui::name_at find its box by. No screen shows any
	// yet: the compendium's names and cards will (docs/roadmap/COMPENDIUM.md, stage b)
	void show_text(std::vector<typeset::Run> runs, float x, float y, float size, float width);
	// (Stage 1254, GAME_SPEC §13.26 Names and their cards) the names' cards now, open or fading out: its name
	// ("name:<species>", "element:<symbol>"), where it is on the screen, the share of it shown (0 to 1, as it fades), whether
	// a press pinned it, and its level (0 a word's, 1 nested over one, a name's in it). A tutorial card's names are runs
	// (its step's {name:...}); a name's card opens after a rest of lab::cards::REST_S on it (lab/name_cards.hpp)
	struct NameCardView {
		std::string name;
		float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
		float share = 0.0f;
		bool pinned = false, open = false;
		int level = 0;
	};
	std::vector<NameCardView> name_cards() const;
	// (Stage 1367, GAME_SPEC §13.24 Reaction signs) the reaction signs' badges now, lit or fading: its name
	// ("sign:<vessel>:<n>", n its slot in its vessel's row), its vessel, its equation as written, its badge on the screen
	// (its box: a press there is the sign's), the share of it shown (0 to 1: signs::FADE_S as its process starts and stops,
	// HAND_FADE_S as its vessel is carried), whether its process runs, and whether it takes the pointer now. Its panel is a
	// name card of that name (name_cards)
	struct SignView {
		std::string name, vessel, equation;
		float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
		float share = 0.0f;
		bool running = false, takes = false;
	};
	std::vector<SignView> signs() const;
	bool press(std::string_view name, bool menu = false);
	// (Stage 220) The author mode: a new bench (id "") or the bench of the experiment of this id, authored, as the
	// list's "author a new bench" and a row's "author" do; false, with the reason, for none such or one that is a scene
	bool author(std::string_view id, std::string &why);
	// whether the author mode is open, and the bench it authors (chem-bench/2, its file as it stands)
	bool authoring() const;
	std::string authored_bench() const;
	// (Stage 237) the tutorial being authored with it ("": none), as "keep" would write it
	std::string authored_tutorial() const;
	// what "keep" made, once, for the host to write under user://authored/ (each file's name its path there:
	// "experiments.json", "<name>/bench.json"); empty when nothing was kept since the last call
	std::vector<exports::File> take_authored();
	// opens the experiment of this id, as a click on it does; false, with the reason, for none such
	bool choose(std::string_view id, std::string &why);
	// the id of the experiment shown, "" for none of the catalogue's
	std::string experiment() const;
	// (Stage 236, GAME_SPEC §13.12) the level shown, its identity made from its files, and what it is to this screen's
	// catalogue: the published challenge, yours, an edited copy, another version, one not had; the free lab for none
	LevelView level() const;
	// Progress through the experiments (GAME_SPEC §13.7, Stage 55): the ids of those completed, in a
	// `chem-progress/1` document {"format", "done": [ids]}; the host keeps it between runs and gives it back. The
	// list marks each done, and the next in the catalogue's order. set_progress refuses a document that is not one.
	// (Stage 1277, GAME_SPEC §13.27) it keeps, too, the substances met ("met": species ids) and the elements looked at
	// ("looked": symbols; "looked_new": those whose slot in the periodic table is not yet seen, Stage 1411), each written only once it has one, so
	// a file without them (an older one) reads as nothing met yet.
	std::string progress() const;
	bool set_progress(std::string_view progress_json, std::string &why);
	// (Stage 1277, GAME_SPEC §13.27) the compendium: the species met (a vessel the player handled held it on the bench, or a
	// card they read named it), the elements looked at with whether each is new, and the ids of the reference's list's rows
	// as its search and chips have them now, in its order
	std::vector<std::string> met_substances() const;
	// (Stage 1704, COMPENDIUM_VIEWS.md stage D) the mixtures met (ids of data/mixtures.json's rows: a vessel the player handled held one; no other route is built yet), in the file's order
	std::vector<std::string> met_mixtures() const;
	std::vector<std::pair<std::string, bool>> looked_elements() const;
	std::vector<std::string> compendium_rows() const;
	// (Stage 1295, GAME_SPEC §13.28) the compendium's page shown in the list's place: "<species>", "element:<symbol>", or ""
	// (the list, or the compendium not shown)
	std::string compendium_page() const;
	// (Stage 1411, GAME_SPEC §13.33) the compendium's view the switch chose: "substances" (the list) or "periodic table";
	// and the table's 118 slots as it was drawn last, by atomic number: each one's symbol ("" while it is hidden), whether
	// it is open and new, where it is on the screen, the share of its element shown (0 its "?", to 1 as it fades open)
	// and of its "new" dot (fading out once the slot is seen)
	std::string compendium_view() const;
	struct PtableSlotView {
		int z = 0;
		std::string symbol;
		bool open = false, fresh = false;
		float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
		float share = 0.0f, dot = 0.0f;
	};
	std::vector<PtableSlotView> periodic_table() const;
	// (Stage 1486, GAME_SPEC §13.35; RT-B) the notebook reference tab's pages as its strip lists them now, in order (each
	// a button "notebook:ref:<page>": in the free lab and the tutorials every page; in a puzzle the compendium and the tables
	// its bench's "tools" give, and no other), and the page shown ("" where the reference tab is not)
	std::vector<std::string> reference_pages() const;
	std::string reference_page() const;
	// The item selected ("" for none): the last one chosen.
	std::string selected() const;
	// Everything selected, in the order it was chosen (§13.1).
	std::vector<std::string> selection() const;
	// The last notice: a refusal's reason, a failed invariant.
	const std::string &message() const;
	// The lab's save, once the debug panel's "export" was pressed (GAME_SPEC
	// §13.6), for the host to write; "" when it was not since the last call.
	std::string take_export();
	// (Stage 1870, GAME_SPEC §13.9 "A report") once the player asks (F5, the clock's menu: "situation"): the resume point (as the debug
	// panel's export), for the host to write with a picture and the journal so far; "" else. At any time: a puzzle, paused, a
	// hand full. What came of it is said in the screen's corner: the folder, or why not
	std::string take_report();
	void report_written(std::string_view folder, std::string_view why);
	// (Stage 196, GAME_SPEC §13.9) The screen's work ("chem-screen/1": the report's answers, predictions and checks, the
	// plot, the notebook's unwritten row, the calculator, the tutorial and where it stands, the speed, the view, the
	// panels), and set from it (refused, with why: nothing is set). A resume point ("chem-resume/1": the lab's save and
	// the screen's work) placed: its lab replaces the screen's, and its work is set. Ui::open takes one as well.
	std::string screen_work() const;
	bool set_screen_work(std::string_view text, std::string &why);
	std::string resume_point() const;
	bool resume(std::string_view text, std::string &why);
	// (Stage 186, GAME_SPEC §13.9) The lab journal (lab/journal.hpp, "chem-journal/1"): from now on the screen records
	// everything done to its lab and every lab that replaces it (opened, reset, chosen, a supply's copy taken back), with
	// a checkpoint every five minutes of its clock. `host` names what records (a host, a tool, a test). Again: nothing more.
	void record(std::string_view host);
	bool recording() const;
	// (Stage 234, GAME_SPEC §13.11) a tutorial recorded: every gesture from here, named as a tutorial's `play` names it
	// (lab::TutorialRecorder); off, none. Its gestures so far.
	void record_tutorial(bool on);
	std::vector<TutorialGesture> tutorial_recorded() const;
	// the journal's text written since the last take (all of it the first time; "" when the screen does not record)
	std::string take_journal();
	// the lab's digest and its save's SHA-256 written, where a journal ends (a host's last take follows it)
	void mark_journal();
	// (Stage 200, GAME_SPEC §13.9) What a screen replay (lab/screen_replay.hpp) asks of the screen it plays on: a frame
	// cut short where the recorded one was (its ticks; -1: what it owes), the frame's clock and debt where it seeks from
	// (JSON), and whether it replays (the wall clock it reads is then its own clock, so what it shows is the same each
	// time; where its hand is drawn)
	void replay_frame(double seconds, int64_t cut);
	std::string frame_debt() const;
	bool set_frame_debt(std::string_view text, std::string &why);
	// (Stage 783, GAME_SPEC §13.1) which booknote panel each side holds open, by the pointer and by a pin: no save holds
	// it (a resumed screen's panels are shut); a walk's screen placed where another stood is given it (lab/smooth_screen.hpp)
	// (Stage 1326) and each slid panel's share of the way in (Supplies, Storage), and a rest on a booknote begun: the
	// booknote (0: none) and how long since, a side each
	struct Booknotes {
		std::array<int, 4> open{};
		std::array<double, 3> drawn{}; // (Stage 1712: Supplies', Storage' and the tables' share)
		std::array<int, 2> resting{};
		std::array<double, 2> rested_s{};
	};
	// (Stage 1712) what takes Escape before the tables' panel, innermost first, each with whether it is open: one list, data
	std::vector<std::pair<std::string, bool>> escape_takers() const;
	std::array<int, 4> booknotes_open() const;
	void set_booknotes_open(const std::array<int, 4> &open);
	Booknotes booknotes_state() const; // (Stage 1326) and where each panel stands in its slide and a rest begun
	void set_booknotes_state(const Booknotes &notes);
	void set_replaying(bool on);
	bool replaying() const;
	// the screen's clock between the journal's checkpoints (five minutes, as opened; a test's shorter)
	void set_checkpoint_every(double seconds);
	// a replaying screen's lab, copied as it wrote its last checkpoint (null: none since the last take): a replay seeks
	// to that checkpoint from it, exactly (a copy carries all a save does and what a step reads of the last)
	std::unique_ptr<Lab> take_checkpoint_copy();
	// a lab placed with the screen's work set on it, as `resume` places a resume point's
	bool resume(std::unique_ptr<Lab> lab, std::string_view screen_json, std::string &why);
	// (Stage 200) The closing question (the user's choice: a session's journal is kept only with the player's
	// approval, asked as the game closes): asked over the screen, which takes no other press while it stands; answered
	// "keep" or "discard" ("" until then). Nothing of it is recorded.
	void ask_keep_journal(std::string_view question);
	bool asking_keep() const;
	std::string take_keep_answer();
	// The journals kept (the host's, newest first): each a name, given back when one is chosen in the experiments'
	// list's replays, and what the list shows of it
	void set_journals(const std::vector<std::pair<std::string, std::string>> &journals);
	bool set_journals(std::string_view journals_json, std::string &why); // [[name, label], ...] ((Stage 243) or [name, label, source]: the folder it is from)
	// (Stage 205) what was done to the lab shown (its journal's procedure, and a resume's before it): what a lab report's
	// procedure is written from (lab/procedure.hpp)
	std::vector<ProcedureEntry> procedure() const;
	// (Stage 205, GAME_SPEC §13.9) the lab report as the screen stands (lab/report_doc.hpp: its writers), from what it
	// holds and its procedure
	doc::Document lab_report() const;
	std::string take_replay_asked();
	// (Stage 243, GAME_SPEC §13.14) the replay library: a journal's text read (what the list shows of it: its player,
	// levels, length, outcome, rules and chapters; lab/library.hpp), refused with why where it is not one; where the
	// replay asked begins (-1: its start; else a frame, played on from there); a folder of others' replays asked for
	// (the host's dialog), one added or taken away (kept in the settings: `replay_folders`)
	bool read_journal(std::string_view name, std::string_view text, std::string &why);
	int64_t replay_asked_frame() const;
	bool take_replay_folder_asked();
	void add_replay_folder(std::string_view path);
	std::vector<std::string> replay_folders() const;
	// (Stage 249, GAME_SPEC §13.16) comparisons: two of the library's rows chosen ("compare" on each), for the host to
	// read: [[name, level], [name, level]] once ("" else; a level -1: the journal's free lab); their journals' texts
	// given, each read by playing it (a budget a frame; `prepare` gives each replaying screen its catalogue), refused
	// with why where either is not one; whether both are read
	std::string take_compare_asked();
	bool open_comparison(std::string_view a, int level_a, std::string_view b, int level_b, std::function<void(Ui &)> prepare, std::string &why);
	bool comparison_ready() const;
	// (Stage 250, GAME_SPEC §13.17) two replays side by side (the comparison's "watch side by side"): while shown, each
	// one's screen (borrowed until the next frame: painted with its optical pass where `side_place` says, its size
	// times `scale`) and the transport (lab/side_by_side.hpp); null else. This screen's own draw() is then the frame
	// around them (its optics() empty), and takes every press, recording none.
	// (Stage 301, GAME_SPEC §13.20) Or a pair's two labs side by side (the toggle's "both"): each half a face of this
	// screen (its draw(), optics() and view this screen's, of the half's lab: 0 the real lab, 1 the ideal lab). This
	// screen's draw() is then the frame around them; it takes the pointer as the window's (a point over a half the same
	// point of the screen, in that half; a drag keeps its half), records it, and locate() says points in the half last
	// pointed at.
	Ui *side_screen(int run);
	static void side_place(int run, float &x, float &y, float &scale);
	SideBySide *side_by_side();
	// A replay's bar and the hand, drawn over a replaying screen (lab/screen_replay.hpp gives them each frame)
	struct ReplayBar {
		int64_t frame = 0, frames = 0;
		double seconds = 0.0, length = 0.0, speed = 1.0;
		bool playing = false;
		std::vector<int64_t> marks; // where a seek begins (the start, each checkpoint)
		std::vector<int64_t> chapters; // (Stage 243) where each chapter begins: "next step" goes to the next
		std::string next; // the next chapter's words ("" none)
		float hand_x = 0.0f, hand_y = 0.0f;
		bool hand_down = false;
		std::string title, difference; // what is replayed; where it stopped differing from its record ("": it does not)
		bool controls = true; // (Stage 250) false: the hand alone (a side-by-side's screens share one transport)
	};
	void set_replay_bar(const ReplayBar &bar);
	// the bar's control at a point of the screen: "play", "speed", "next" (Stage 243), "back", "track" (`share`: how far
	// along it), "" none
	static std::string replay_control_at(float x, float y, double &share);
	// (Stage 145, GAME_SPEC §13.9) What the bench has to export now, as named files: the notebook (notebook.json,
	// notebook.csv, notebook-wide.csv), its plot when it has points (plot.svg), a tutorial's report (report.json,
	// report.csv, report.md: a truth only once checked), each spectral viewer's spectrum (spectrum-<id>.csv)
	std::vector<exports::File> exports() const;
	// The set the notebook's "export" button asked for, once, for the host to write; empty when it was not pressed
	// since the last call
	std::vector<exports::File> take_exports();
	// (Stage 205, GAME_SPEC §13.9) The formats the notebook's export panel saves, each a file's extension: "docx" (Stage 206), "html", "md",
	// "tex" (the lab report; md also the report's answers), "csv", "json" (the data), "svg" (the plot); every one at
	// first. Set by the panel's boxes, or by the host from what the player chose before (unknown names ignored).
	static const std::vector<std::string> &export_format_names();
	// (Stage 1342) the text of the readout's record button of a quantity's `what` ("absorbance": "+ A"), as a card names it
	static std::string record_button(const std::string &what);
	// (Stage 238, GAME_SPEC §13.13) The player's preferences (chem-settings/1): their name (in each journal's header
	// from then on), the lab's steps on a thread, the frame governor, a session's journal as the game closes (ask,
	// always, never), the export's formats. The host keeps them between runs and applies its own; take_settings_changed:
	// changed on the screen since the last call (the settings panel, the export's boxes). set_settings refuses a
	// document that is not one.
	std::string settings() const;
	bool set_settings(std::string_view settings_json, std::string &why);
	// (Stage 1792) the standing tags and titles over every vessel at rest (default on); off: over the hovered one alone
	void set_standing_tags(bool on);
	bool take_settings_changed();
	std::string player() const;
	std::vector<std::string> export_formats() const;
	void set_export_formats(const std::vector<std::string> &formats);
	double speed() const;
	// (Stage 526, GAME_SPEC §12.8) whether a hand is at work on the screen: the button held, an item in hand or carried,
	// a pour by hand on its way there or back, a plunger held. What a resume point does not hold: a screen placed at one
	// has no hand.
	bool hand_busy() const;
	// (Stage 580) whether a person works on the screen now, as the last frame left it: a hand at work (hand_busy's, its
	// lab's steps not collected first) or the view moving. What the level of the rays' detail is held to (lab::Detail)
	bool working() const;
	bool paused() const;

	// The centre of a named thing on the screen, for tests and scripted hosts:
	//   probe:<viewer> (its probe's disc: in its holder, in hand, or where it is fixed)   holder:<viewer>
	//   screen:<viewer>[@u,v] (a place of its screen, 0 to 1)   item:<id>@u,v (a place of an item in its own frame)
	//   readout:probe:holder (the button that sends the chosen viewer's probe home)   (Stage 42)
	//   item:<id>   square:<col>,<row> (a drop there puts the square the item is
	//   held by on it)   cabinet   outbox
	//   valve:<burner>@<0..1>   collar:<burner>@<0..1>   collar:<burner>:follow (Stage 523: its air)   stir:<vessel>
	//   panel:pour  panel:slider@<0..1>  panel:tip:<species>  panel:cancel
	//   pause   speed:<1|10|60|600>   check   reset
	//   tutorial:strict (the card's switch)   menu:experiments   experiment:<id> (while the list is open, its row
	//   left by the search and in sight; a play scrolls to it: lab::scroll_to)   experiments:search (its field)
	//   experiments:scroll (where the wheel turns it)   experiments:bar (its thumb, while not every row is in sight)
	//   experiments:bar@<0..1> (a place on its track)   (Stage 78)
	//   drawer:<timer|monitor|alarm|notice|writer|controller> (Stage 241: a part's box in the cabinet, after the supplies;
	//   named for the drawer it was in; in the parts' tab and "all"; a play presses its tab and scrolls to it)
	//   tubing:new (the glass tubing's box, beside them)   tab:<all|glass|materials|acids|bases|heat|instruments|parts>
	//   (the cabinet's tab, while shown: lab/themes.hpp)   port:<part>   choose:<wire|reset>
	//   part:edit   part:reset   part:unwire:<to>   part:unrig:<item>:<control>
	//   circuit:create (on Storage's top, for the parts chosen)   part:open   part:give_back
	//   circuit:close   circuit:up   inner:<col>,<row> (a square of the open circuit)
	//   notices   notices:<detail|event|warning|danger> (its switch)   notices:close
	//   edit:level:<detail|event|warning|danger>   edit:item:any (a notice part's)
	//   debug   debug:<step|export|up|down|close> (the debug panel, §13.6)
	//   slot:<1..6>   goal:<1..6> (a slot's goal button)   edit:name   edit:term:<r>:<what|measure|compare|value|remove>
	//   edit:term:add   edit:remove (the goal editor, §13.5)
	//   edit:set   edit:cancel   (the part editor, while it is open)
	//     a monitor's: edit:item:<id>   edit:quantity   edit:pick:<what>   edit:measure:<g|count|size|purity>
	//       edit:compare:<above|below|at_least|at_most|reaches|between|outside>   edit:value:<0|1>   edit:nudge:<-3..3>
	//     a timer's: edit:value   edit:nudge:<-3..3>
	//     a rig's: edit:form:<onoff|change>   edit:<on|off|change>:<stir|stop|reset|leave|value|nudge:<-2..2>>
	//   notebook   notebook:<close|erase|x|tx|y|ty|fit|log:1|log:5|log:30|unlog|write:label|write:value|write>
	//   record:<item>:<what>   report:<k>   report:check (Stage 54)
	//   nm:<spectrophotometer>@<nm> (its slider)   nm:<spectrophotometer>:<+|->   blank:<spectrophotometer>
	//   predict:<n> (the n-th prediction's field)   predict:make (Stage 55)
	//   cell:<spectrophotometer> (its cell holder's switch)   cell:<spectrophotometer>:<+|-> (Stage 56)
	//   held:<id> (Stage 1398: the item in hand, where it is drawn now: on its way, held under a tap)
	//   supply:<id> (Stage 1206: a supply in the cabinet, where a copy on the bench bears its id, as item:<id> names it)
	//   menu:author:new (the list's "author a new bench")   menu:author:<id> (a row's "author", in sight)
	//   author:name   author:keep   author:leave (the author's bar, in the clock's place while authoring) (Stage 220)
	// false when it is not on the screen now.
	bool locate(std::string_view what, float &x, float &y) const;
	// (Stage 1649, GAME_SPEC §13.27, §13.28, §13.33) the compendium's body (its list, a substance's or an element's page, the
	// periodic table) shown in a rectangle of the screen, over everything the notebook shows of it: the reference tab. The screen
	// gives its rectangle (x, y, w, h: pixels) each frame it puts it, and whether it is open; the body is drawn into it, its
	// presses answered there, its names found by `locate` there (the notebook's first where both show it). One state: a page
	// opened in the tab is the page the notebook shows. The body scales to the width (530 px is its own; 60% the least), and
	// needs the height its tallest body needs at that scale (the periodic table with its foot line, computed from the layout's own
	// constants: `reference_least`): a smaller rectangle says "too small" and answers nothing
	void set_reference_tab(float x, float y, float w, float h, bool open);
	// (Stage 1691, GAME_SPEC §13.28 A page's preview) a preview card of SPECIES' page: the page's head only (its names, formula,
	// picture and its first properties), drawn by the page's own code with the body left out, in the one card look (Stage 1652),
	// its top-left corner at (x, y) (moved to lie within the screen), shown each frame until it is shut with "". Another species
	// shut the one before and starts its own card from nothing; so does the same species asked for at another place (a card is a
	// species at a place); one asked for again within its fade turns back from its share, the newest, over the cards shutting; each card fades as a name's card does. A species not yet met is
	// drawn as the compendium draws an unmet name (grey, plain), and a glance meets nothing: only a page opened (or a card read)
	// does. The place is the card's identity (Stage 1699): a caller gives the SAME (x, y) each frame it asks for the card, fixed while
	// its word stays (the word's own rectangle, never the pointer); a place within 0.5 px of an entry of the species is that entry (the one
	// shown, else the nearest), one that moves 0.5 px or more a frame starts a new card from nothing every frame, so the preview never
	// becomes visible and leaves faint cards (a name's card allows its word FOLLOW_PX = 2 px). A preview holds only general facts of a named species, and is shown for any name, on a secret bench too (its absence
	// would tell what a secret vessel holds). Whoever hovers a name anywhere calls it; it names nothing of its own
	void show_preview(std::string_view species, float x, float y);
	// where the newest preview card lies now (its share above 0), false where none does
	bool preview_rect(float &x, float &y, float &w, float &h) const;
	// the share (0 to 1) the card of SPECIES is shown at now (the strongest, where it has cards at several places); 0 where it has none
	float preview_share(std::string_view species) const;
	// the least rectangle that shows the body for a given width: the width itself, not under 60% of 530 (least_w); the height
	// the body needs at that width's scale (least_h)
	static void reference_least(float width, float &least_w, float &least_h);
	// (Stage 813, T-SMELL-6; GAME_SPEC §12.5 A mouth's gas at a point) the gases at a point of the screen (its pixels, as
	// `locate`'s), their mean over a disc of `radius` pixels: each gas's mole fraction, by species name, the room's air's
	// and every open mouth's share of its excess there (its plume, the room's dispersal, its pool) as the last frame
	// placed them; and the smell of them by a table of smells (lab/smells.hpp: none, nothing smells)
	std::map<std::string, double> gases_at(float x, float y, float radius) const;
	smell::Point smell_at(float x, float y, float radius, const Smells *smells) const;
	// (Stage 1992, T-SMELL-7; §12.5 The smell at the pointer) the table of smells the screen shows them by (null: none, and
	// nothing smells); the smell's card as it stands: its share shown, its place, its words as the tree says them
	void set_smells(std::shared_ptr<const Smells> smells);
	struct SmellShown {
		double level = 0.0, intensity = 0.0, pleasantness = 0.0;
		float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
		std::string words, says;
	};
	SmellShown smell_shown() const;
	// (Stage 290) where a name lies in the screen's layout as at 1x, whether or not the view shows it (the bench's past
	// the view among them): the way from one name to another, as the arrows take it (a play's "arrows_to")
	bool place_of(std::string_view what, float &x, float &y) const;
	// (Stage 648, GAME_SPEC §12.5 "What a flame meets") what stands over a burner's flame on the bench as the screen draws
	// it: the gap (m) from the burner's mouth to its bottom (0: nothing) and what it is (flame_field::Over: a vessel on a
	// gauze, a crucible in its triangle; -1 nothing); false where no burner is so named. A flame is solved under what
	// stands at its burner's one bench gap alone: the tests hold everything that stands over a flame there
	bool flame_floor(std::string_view burner, double &gap_m, int &over) const;
	// (Stage 290) whether a name is the bench's and lies past the view now (its "whole" would show it)
	bool past_view(std::string_view what) const;
	// (Stage 234, GAME_SPEC §13.11) its inverse: the name of what is at a place of the screen ("" for nothing named), as
	// a tutorial's gesture names it; `from` where a drag began, "" for a press (a probe's: a place within an item, a
	// plunger's: a volume; an item carried: what stands on the bench)
	std::string name_at(float x, float y, std::string_view from = {}) const;
	// (Stage 1438, GAME_SPEC §13.21) the lab's commands the screen gave and the lab took since it was last asked, each
	// once, in their names' order: kept only once asked for (lab/gestures.hpp; a game played by a person keeps none)
	std::vector<std::string> take_commands();

	// (Stage 183) the screen's own, named by its kinds' entries (native/game/src/ui_kinds.hpp); complete only there
	struct Impl;

private:
	explicit Ui(std::unique_ptr<Impl> impl);
	bool locate_screen(std::string_view what, float &x, float &y) const; // (Stage 301) locate's, on the screen (a half's)
	const DrawList &drawn_list(); // (Stage 1778: draw()'s, before DL1 reads it)
	std::unique_ptr<Impl> impl_;
};

} // namespace lab
