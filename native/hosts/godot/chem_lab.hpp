// The Godot host: ChemLab, the one node that hosts the game. The game itself,
// screen logic included, is behind chem_api.h: this node forwards the pointer,
// advances a frame, and paints: the draw list's first part itself, the optical
// pass (a compute shader over the whole screen, shown by a child), the list's
// second part over that (another child).
#pragma once

#include <deque>
#include <memory>
#include <string>

#include "chem_api.h"
#include "draw_list.hpp"
#include "optics_compute.hpp"

#include <godot_cpp/classes/audio_stream_generator_playback.hpp>
#include <godot_cpp/classes/audio_stream_player.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/input_event_with_modifiers.hpp>
#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/texture_rect.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <utility>
#include <vector>

namespace chem_godot {

class ChemLab : public godot::Node2D {
	GDCLASS(ChemLab, godot::Node2D)

public:
	~ChemLab() override;

	// the bench it opens (a "chem-bench/1" file)
	void set_bench_path(const godot::String &path);
	godot::String get_bench_path() const;
	// the tutorial over it (a "chem-tutorial/1" file); empty for none
	void set_tutorial_path(const godot::String &path);
	godot::String get_tutorial_path() const;
	// the experiments it lists (a "chem-experiments/1" file, its paths from its own folder; GAME_SPEC §13.7); empty for none
	void set_experiments_path(const godot::String &path);
	godot::String get_experiments_path() const;
	// where progress through the experiments is kept between runs (Stage 55); "" keeps none
	void set_progress_path(const godot::String &path);
	godot::String get_progress_path() const;
	// (Stage 186, GAME_SPEC §13.9) where the lab journal is kept (a file a run, named by the time; none: not recorded),
	// and the file this run writes
	void set_journals_folder(const godot::String &folder);
	godot::String get_journals_folder() const;
	void set_reports_folder(const godot::String &folder); // (Stage 1870)
	godot::String get_reports_folder() const;
	// (Stage 1731) where the author's own benches, and the supplies' pictures captured since, are read and kept; "" none
	void set_authored_folder(const godot::String &folder);
	godot::String get_authored_folder() const;
	void set_pictures_path(const godot::String &path);
	godot::String get_pictures_path() const;
	void set_packs_folder(const godot::String &folder); // (Stage 245) where level packs are read and written (user://packs)
	godot::String get_packs_folder() const;
	// (Stage 205) the player's choices kept between runs (the export panel's formats, the folder last saved to); "" none
	void set_settings_path(const godot::String &path);
	godot::String get_settings_path() const;
	// (Stage 205) the native dialogs asked where to save (on where the platform has them); off: the folders of user://
	void set_dialogs(bool on);
	bool get_dialogs() const;
	godot::String journal_path() const;
	// (Stage 196, GAME_SPEC §13.9) where the game stands is kept (chem-resume/1: the lab's save and the screen's work),
	// every five minutes and as the node goes, and opened from at launch; none: not kept
	void set_resume_path(const godot::String &path);
	godot::String get_resume_path() const;
	// (Stage 200, GAME_SPEC §13.9) The journal is written to <time>.jsonl.part and kept (renamed .jsonl) only with the
	// player's approval: asked as the window closes, or at launch for one a run left without asking (one in which
	// nothing was done is not asked about: discarded). close_asked asks it as the window's close does (which quits once
	// it is answered; this does not); asking: a question about a journal is on the screen. The kept journals are listed
	// in the experiments' menu's replays; one chosen is watched on the screen until its bar's "back" (replaying, and
	// the first place its lab differed from the record, "" for none).
	void close_asked();
	bool asking() const;
	bool replaying() const;
	godot::String replay_difference() const;
	// (Stage 84) whether the supplies' pictures it lacks are captured as it runs (the game: on), or it goes without them
	// (the Godot suite, which reads none: their capture is held by the native tests)
	void set_capture_pictures(bool on);
	bool get_capture_pictures() const;
	// [state (-1 none, 0 running, 1 complete, 2 failed), step, steps, strict (1) or free (0)]
	godot::PackedInt32Array tutorial() const;
	// strict or free (§13.2, Stage 41), as the card's switch sets it
	void set_strict(bool strict);
	// the experiment shown ("" for none of the catalogue's), and one opened by its id, as a click on it does
	godot::String experiment() const;
	bool choose(const godot::String &id);
	// A key, as the engine's would be (GAME_SPEC §13.3): code 0 text (by its code point), 1 backspace, 2 enter, 3 escape.
	void key(int code, int codepoint);
	// The signal parts (§13.3): each {id, kind, out, ringing, left_s}; and whether the clock is paused.
	godot::Array signals() const;
	bool paused() const;
	bool asleep() const; // (Stage 1079) the screen asleep, the host resting

	godot::String build_name() const;
	// (Stage 1240, GAME_SPEC §13.25) a string's width at a size: as the screen measures it in a face (0 regular, 1 bold;
	// cg_text_width), and as this host draws it in the font a Text command's w names (0 the screen's own text, 1 a run's
	// regular, 2 a run's bold; its get_string_size): the 1 px gate holds a run's one to the other
	double text_width(const godot::String &text, double size, int face) const;
	double drawn_width(const godot::String &text, int size, int w) const;
	// the library's self-check (cg_debug_report): the message reaches push_error
	int debug_report(const godot::String &message);

	// For tests and scripted play: what the mouse and the frame do.
	// mods: CG_POINTER_SHIFT, _CTRL, _META (§13.1)
	void pointer(double x, double y, bool down, int mods = 0);
	void frame(double seconds);
	// the centre of a named thing on the screen ("item:flask", "cell:3,1", ...), or (-1, -1)
	godot::Vector2 locate(const godot::String &what) const;
	godot::Vector2 reveal(const godot::String &what); // (Stage 101: scrolled into sight first, cg_ui_reveal)
	// the view of the room's scale (Stage 42; 1: all of it)
	double get_view_scale() const;
	godot::String report() const;
	godot::String message() const;
	// Where the debug panel's last export was written (user://saves/...), "" for none (§13.6).
	godot::String exported() const;
	// (Stage 145, GAME_SPEC §13.9) The folder the notebook's last export set was written to (user://exports/...), "" for none.
	godot::String exports_folder() const;
	// For looking at the optical pass alone, and at the screen without it.
	void set_flat_visible(bool on);
	void set_optics_visible(bool on);
	// A settled picture of the pass alone (1920 x 1080, RGBA8) against what each pixel should show:
	// [pixels a body covers, the largest difference on the eye metric (rounded up), pixels visibly
	// different (above 8), where the largest is: x, y].
	godot::PackedInt32Array optics_parity(const godot::PackedByteArray &rgba) const;
	// (Stage 442) asked once a frame while the game is at rest: whether the optical pass has settled (its last frames
	// asked for nothing more); true with no pass
	bool optics_settled();
	// Whether the pass runs here (a GPU with a RenderingDevice), and why not.
	bool optics_running() const;
	// (Stage 197) the optical pass still compiling for the GPU (the window and the lab work meanwhile): a play or a
	// picture that times or reads the pass waits until it is not
	bool optics_preparing() const;
	godot::String optics_why() const;
	// The most points a pixel may spend in a frame, on average over the screen (GAME_SPEC §12.2):
	// the setting that trades accuracy for speed on weaker hardware.
	void set_optics_budget(double points);
	// the lab's steps' share of a frame, ms (0: none: a tool's waits, which take no picture; below 0: this host's own)
	void set_step_budget(double ms);
	double get_optics_budget() const;
	// For timing: the pass run this many more times each frame; and every pixel's history started
	// again before each frame's pass (the worst frame: everything changed at once).
	void set_optics_extra(int passes);
	void set_optics_restarting(bool on);
	// A play (Stage 33; "chem-play/1"): gestures given to the screen frame by frame, and each of its marks
	// timed: played() gives, for each mark in the order met, [mark, frames, a frame's median and worst
	// time (ms, from one _process to the next; the device's own timestamps give nothing on Metal), and
	// since Stage 272 its mean]. A display hands frames out in whole refreshes: a frame at its rate reads
	// as its refresh, not less.
	bool play(const godot::String &play_json);
	bool playing() const;
	godot::Array played() const;
	// (Stage 330) how many of the play's pictures taken while the view moved showed more black than the last at rest
	int64_t shots_black() const;

	void _ready() override;
	void _process(double delta) override;
	void _input(const godot::Ref<godot::InputEvent> &event) override;
	void _draw() override;
	void _notification(int what);

protected:
	static void _bind_methods();

private:
	godot::String bench_path_ = "res://data/benches/lab.json";
	godot::String tutorial_path_ = "res://data/tutorials/demo.json";
	godot::String experiments_path_ = "res://data/experiments.json";
	godot::String progress_path_ = "user://progress.json";
	// the supplies' pictures (Stage 61): those built ahead (make native), and those this host captured since
	godot::String pictures_built_ = "res://pictures/supplies.json";
	chem_godot::Textures textures_; // (Stage 61) the pictures' textures, freed with the node
	chem_godot::Looks looks_; // (Stage 779) the cards' looks and the bold face, let go as the node leaves the tree
	godot::String pictures_kept_ = "user://pictures.json";
	bool capture_pictures_ = true;
	void keep_pictures();
	std::string progress_; // as last kept (Stage 55)
	void keep_progress();
	godot::CharString read_; // the last file the catalogue's reader gave (cg_read_file's text is borrowed)
	void paint(godot::CanvasItem *on, bool above);
	struct Drawn { // (Stage 512) a screen's list made for what lies under its pass, kept for what lies over it
		const cg_ui *of = nullptr;
		cg_draw_list list{};
	};
	Drawn drawn_[3]; // the screen's own, and the two side by side
	bool drawn(cg_ui *screen, int which, bool above, cg_draw_list &list);
	void paint_over(); // the overlay's draw signal
	void paint_side(int64_t run); // (Stage 250) a side-by-side screen's draw signal
	void show_sides(); // (Stage 250) the side-by-side screens, while shown
	void optics_frame(); // on the render thread
	void tear_frame(int step); // (Stage 578) LAB_TEAR: the frame just shown held to its scene's truth, on the render thread
	void rays_told(const godot::PackedByteArray &bytes); // (Stage 511) there too, some frames after one: what its pixels asked of the rays' budget
	void side_optics_frame(); // (Stage 255) the side-by-side screens' passes, on the render thread
	void close_side_passes(); // (Stage 255) on the render thread, once they are no longer shown
	void keep_export(); // the debug panel's export, written to user://saves/
	void keep_report(); // (Stage 1870) the situation the player asked for: state, picture and journal in a folder of its own
	void log_failure(); // (Stage 822) what stopped the lab, in Godot's log once (cg_ui_failure)
	std::string failure_logged_;
	godot::String exported_;
	void keep_exports(); // (Stage 145) the notebook's export set, written where the player says (Stage 205), else user://exports/<time>/
	// (Stage 205, GAME_SPEC §13.9) the files waiting on the dialog's answer; the settings
	godot::String settings_path_;
	bool dialogs_ = true;
	godot::String last_folder_;
	std::vector<std::pair<godot::String, godot::PackedByteArray>> to_write_;
	bool dialogs_here() const;
	void read_settings();
	void keep_settings();
	// (Stage 238, GAME_SPEC §13.13) the player's own settings the host applies: the clock's thread, the governor, the
	// journals kept (ask, always, never)
	bool pref_threaded_ = true, pref_governor_ = true;
	godot::String pref_journals_ = "ask";
	void apply_settings();
	void write_exports(const godot::String &folder);
	void export_folder_chosen(bool ok, const godot::PackedStringArray &paths, int64_t filter);
	godot::String exports_folder_;
	// (Stage 186) the lab journal: what the screen wrote since the last frame, appended to the run's file
	godot::String journals_folder_;
	godot::String reports_folder_ = "user://reports"; // (Stage 1870)
	godot::String journal_path_;
	godot::Ref<godot::FileAccess> journal_;
	void keep_journal(bool last = false);
	// (Stage 196) the resume point: its file, when it was last kept (the clock's microseconds)
	godot::String resume_path_;
	uint64_t resume_kept_usec_ = 0;
	void keep_resume();
	void open_resume();
	// (Stage 200) the journal kept with the player's approval: what is asked about, the leftovers still to ask about,
	// whether this run's journal holds a command, and whether the window's close waits for the answer
	enum class Asking { None, Leftover, Closing };
	Asking asking_ = Asking::None;
	godot::String asked_path_;
	std::vector<godot::String> leftovers_;
	bool journal_commanded_ = false;
	bool quit_after_ = false;
	bool holds_quit_ = false; // the tree's close is ours to accept, while the node is in it
	void ask_next_leftover();
	void answered(const godot::String &answer);
	void set_aside(const godot::String &path); // (Stage 1942) a journal not kept: among the last games'
	void list_journals();
	// (Stage 200) a replay watched: the screen shown is its own meanwhile (ui_), the lab's kept in main_ui_
	cg_replay *replay_ = nullptr;
	cg_ui *main_ui_ = nullptr;
	void open_replay(const godot::String &name);
	void open_comparison_asked(); // (Stage 249)
	void open_replay_text(const godot::CharString &journal, const godot::String &title, int64_t frame, bool play = false); // (Stage 218: frame >= 0: sought, paused; Stage 243: or played on)
	// (Stage 243, GAME_SPEC §13.14) the replay library: the folders of others' replays (the settings'), one chosen in
	// the platform's dialog, or given (a test's, a tool's)
	godot::PackedStringArray replay_folders_;
	void replay_folder_chosen(bool ok, const godot::PackedStringArray &paths, int64_t filter);
	void add_replay_folder(const godot::String &path);
	godot::PackedStringArray replay_folders_now() const;
	void close_replay();
	bool read_catalogue(godot::String &catalogue) const;
	static const char *read_beside_catalogue(void *user, const char *path);
	// (Stage 220, GAME_SPEC §13.11) the author's own benches: read at start, each "keep" written there
	godot::String authored_folder_ = "user://authored";
	static const char *read_authored(void *user, const char *path);
	void keep_authored();
	// (Stage 245, GAME_SPEC §13.15) level packs: each zip of user://packs/ given at start; "import a pack" through the
	// platform's file dialog (copied there once listed); each pack made written there
	godot::String packs_folder_ = "user://packs";
	void read_packs();
	void keep_packs();
	bool import_pack(const godot::String &path);
	// (Stage 262, GAME_SPEC §13.18) accessibility: what the screen says, read aloud (its "read aloud" on); the element tree
	// published as the platform's accessibility nodes while a screen reader is there (`publish_always`: always, for tests)
	void say_and_publish(double delta);
	void publish_tree();
	void tree_pressed(const godot::Variant &data, const godot::String &name, bool menu);
	void tree_focused(const godot::Variant &data, const godot::String &name);
	godot::String voice_, tree_;
	// (Stage 715, GAME_SPEC §13.22) the lab's sound: a generator at the mix's rate, given each frame what the game makes
	// of the bench for what it will take (LAB_SOUND=0: none; headless: none, but LAB_SOUND=1)
	bool play_sound(); // (Stage 1079: true where what it fed was silent, every sample 0)
	bool rest_quiet_ = false; // (Stage 1079) asleep, its sound fed until silent
	godot::AudioStreamPlayer *sound_player_ = nullptr;
	godot::Ref<godot::AudioStreamGeneratorPlayback> sound_playback_;
	std::vector<float> sound_frames_;
	int sound_rate_ = 0;
	double tree_wait_ = 0.0;
	bool publish_always_ = false;
	std::vector<godot::RID> tree_nodes_;

public:
	godot::Array elements();
	void set_publish_always(bool on) { publish_always_ = on; }
	bool get_publish_always() const { return publish_always_; }
	int64_t published() const { return static_cast<int64_t>(tree_nodes_.size()); }

private:
	void pack_chosen(bool status, const godot::PackedStringArray &paths, int64_t filter);

	cg_ui *ui_ = nullptr;
	bool down_ = false;
	bool panning_ = false; // the middle button held: the room's view moves with the pointer (Stage 42)
	bool anchored_ = false; // the view moves: the pass shows its pixels carried from the view `anchor_view_`
	godot::String shot_; // a picture a play asked for, taken three frames after it asked (Stage 42)
	// (Stage 779) every picture asked and not yet taken, with the frames left: a play that asks one each frame gets each
	std::deque<std::pair<godot::String, int>> shots_asked_;
	float anchor_view_[4] = { 1.0f, 0.0f, 0.0f, 0.0f };
	// (Stage 330) a play's pictures: the black pixels of the last taken at rest, and how many taken while the view moved
	// showed more of them than it (what a moving view shows was black where it had nothing)
	int64_t shot_black_ = -1;
	int shots_black_ = 0;
	static constexpr float PAN_PIXELS = 24.0f; // a trackpad's two-finger step, in pixels of the screen
	int32_t state_of(const godot::InputEventWithModifiers *event) const;
	godot::TextureRect *optics_ = nullptr; // what the optical pass shows
	godot::Node2D *overlay_ = nullptr; // what is painted over it
	godot::Node2D *sides_[2] = { nullptr, nullptr }; // (Stage 250) two replays side by side, each its screen scaled into its place
	bool side_shown_ = false;
	OpticsCompute compute_;
	// (Stage 255, GAME_SPEC §13.17) each side-by-side screen's own pass, beside the lab's (its passes compiled there),
	// at half the pixels each way; what it shows between its screen's draw and what is drawn over (after compute_:
	// gone before it)
	std::unique_ptr<OpticsCompute> side_compute_[2];
	godot::TextureRect *side_optics_[2] = { nullptr, nullptr };
	godot::Node2D *side_over_[2] = { nullptr, nullptr };
	bool side_anchored_[2] = { false, false };
	float side_anchor_view_[2][4] = {};
	void paint_side_over(int64_t run);
	float pass_scale_ = 1.0f; // (Stage 255) LAB_PASS_SCALE: the lab's own pass at that of the screen's pixels each way (a probe)
	godot::String optics_why_;
	bool optics_opened_ = false; // (Stage 197) its passes compiling or compiled
	bool quitting_ = false; // (Stage 197) closed while they compiled: quits once they have
	// (Stage 1079, GAME_SPEC §13.23) asleep: the host rests (Godot's low-processor mode, nothing drawn new) while the
	// screen sleeps; a window minimised puts it to sleep. `-- --sleep-probe`: awake, asleep, then woken by a key, each
	// phase's frames and the waking's time said (tools/sleep_cost.py)
	bool resting_ = false, minimised_ = false, low_processor_was_ = false;
	int rest_usec_was_ = 0;
	static constexpr int REST_USEC = 20'000; // an input waits this at most for the loop to take it
	bool rest();
	static void say_asleep(bool asleep); // (Stage 1797) to this Mac's own tools, where LAB_ASLEEP_DIR names their folder
	int probe_ = -1;
	uint64_t probe_usec_ = 0, probe_frames_ = 0;
	void sleep_probe(uint64_t now);
	// (Stage 1193) `-- --minimise-probe`: the window minimised and shown again by the host itself, what it saw said
	int mini_probe_ = -1;
	uint64_t mini_usec_ = 0, mini_said_ = 0;
	void minimise_probe(uint64_t now);
	int smoke_frames_ = 0; // (Stage 239) `-- --smoke`: an exported game's check, a line said and a quit after these frames
	void poll_optics();
	void quit_game();
	void end_sound(); // (Stage 1985) before the game quits
	bool sound_ended() const;
	static constexpr double SOUND_ENDS_MOST_S = 0.5; // (it takes 0.1 s at most; a mixer that runs no more is not waited for)
	double sound_ending_ = -1.0; // how long ago it was ended, s; under nought: it was not
	double optics_budget_ = 16.0;
	int optics_extra_ = 0;
	bool optics_restarting_ = false;
	struct Timed {
		godot::String mark;
		std::vector<double> frame_ms;
		std::vector<double> ui_ms, scene_ms, pass_ms, paint_ms; // of it, on the CPU: the game's frame, the scene composed, the pass sent, the list painted
		std::vector<double> rays; // (Stage 187) the rays' budget it was traced under (the governor's)
		std::vector<double> asked; // (Stage 511) the points its pixels asked of it, as last told
		std::vector<int> levels; // (Stage 484) the level of the rays' limits it was traced at
	};
	double ui_ms_ = 0.0, scene_ms_ = 0.0, pass_ms_ = 0.0, paint_ms_ = 0.0;
	int ray_level_ = 0; // (Stage 484) the level of the rays' limits the frame was traced at
	double frame_seconds_ = 0.0; // (Stage 280) the seconds the frame was given (a play's 1/120 s): the passes' exposure
	std::vector<Timed> timed_; // a play's marks
	Timed *timed_for(const godot::String &mark);
	godot::String mark_; // of the frame given last
	godot::String mark_said_ = "?"; // (Stage 272) LAB_PASS_TIMES: the mark its last line named
	bool tear_fed_ = false; // (Stage 578) LAB_TEAR: a play's frames were given to the measure, its rows not yet printed
	uint64_t last_usec_ = 0;
	// (Stage 1653) the frame log: the folder and name set once; the machine's load read once a second
	void open_frame_log();
	void note_frame(uint64_t now_usec, double frame_ms);
	double load_ = -1.0;
	uint64_t load_usec_ = 0;
	uint64_t kept_usec_ = 0; // (Stage 586) when what the host keeps of the lab every frame was last kept
	static constexpr uint64_t KEPT_LATE_USEC = 250'000;
	bool flat_visible_ = true;
	bool threaded_ = false; // the lab's steps on a thread of their own (Stage 164)
	double thread_most() const;
};

void register_host();
void unregister_host();

} // namespace chem_godot
