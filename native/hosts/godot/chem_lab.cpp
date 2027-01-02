#include "chem_lab.hpp"

#include "chem_optics_demo.hpp"
#include "draw_list.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <cstring>
#include <ctime>

#include <godot_cpp/classes/audio_server.hpp>
#include <godot_cpp/classes/audio_stream_generator.hpp>
#include <godot_cpp/classes/dir_access.hpp>
#include <godot_cpp/classes/display_server.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/global_constants.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/input_event_magnify_gesture.hpp>
#include <godot_cpp/classes/input_event_mouse.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/input_event_mouse_motion.hpp>
#include <godot_cpp/classes/input_event_pan_gesture.hpp>
#include <godot_cpp/classes/json.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/theme_db.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/classes/viewport_texture.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/callable_method_pointer.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

// the lab's steps' share of a frame (Stage 36): 3 ms of it; on a thread of their own (Stage 164) they have that
// whoever waits, and while nobody waits for the lab three quarters of the display's frame, the rest left for the
// screen to take its lab back in and for a step that runs over
constexpr double LAB_STEP_BUDGET_MS = 3.0;
constexpr double LAB_STEP_SHARE = 0.75;
// (Stage 196) where the game stands, kept every five minutes (and as the node goes)
constexpr uint64_t RESUME_EVERY_USEC = 300'000'000;

namespace chem_godot {

namespace {

void on_log(void *, const char *message) {
	godot::UtilityFunctions::push_error(godot::String::utf8(message));
}

// (Stage 200) a kept journal's name (<date>_<time>.jsonl) as the replays' list shows it
godot::String journal_label(const godot::String &name) {
	const godot::String stem = name.trim_suffix(".jsonl");
	if (stem.length() >= 19 && stem[10] == '_') {
		return stem.substr(0, 10) + " " + stem.substr(11, 8).replace("-", ":") + stem.substr(19);
	}
	return stem;
}

constexpr const char *RECENT = "recent"; // (Stage 1942) the last games' journals, in the journals' folder
constexpr int64_t RECENT_KEPT = 10;

} // namespace

ChemLab::~ChemLab() {
	close_replay(); // (Stage 200: the lab's own screen again)
	keep_progress(); // (the last frame's: Stage 164)
	keep_resume(); // (Stage 196: where the game stands, as it closes)
	keep_journal(true); // (Stage 186: its mark, where it ends; Stage 200: still .part, unasked: asked about at the next launch)
	if (ui_ != nullptr) {
		cg_ui_frame_log_write(ui_, 0); // (Stage 1653) as it closes, once the overlay has been on
	}
	cg_ui_close(ui_);
}

// (Stage 200, GAME_SPEC §13.9) the window's close waits for the journal's question, once a journal is written
void ChemLab::_notification(int what) {
	if (what == NOTIFICATION_ACCESSIBILITY_UPDATE) {
		publish_tree(); // (Stage 262)
	} else if (what == NOTIFICATION_WM_CLOSE_REQUEST) {
		quit_after_ = true;
		close_asked();
	} else if (what == NOTIFICATION_EXIT_TREE) {
		say_asleep(false); // (Stage 1797)
		looks_.clear(); // (Stage 779: the bold face's shaped texts and the cards' looks were left at exit, never let go)
		// (Stage 797) the sound ended and let go before the player is freed: its playback is not held past it
		if (sound_player_ != nullptr) {
			sound_player_->stop();
			sound_player_ = nullptr;
			// (Stage 1985) said where the suite asks (--smoke): whether the engine leaves it at exit then goes by its threads' time
			if (godot::OS::get_singleton()->get_cmdline_user_args().has("--smoke")) {
				const bool held = sound_playback_.is_valid() && sound_playback_->get_reference_count() > 1;
				godot::UtilityFunctions::print("ChemLab: its sound ", sound_playback_.is_null() ? "was not played" : held ? "is held yet" : "was let go");
			}
		}
		sound_playback_.unref();
		if (holds_quit_ && get_tree() != nullptr) {
			get_tree()->set_auto_accept_quit(true);
			holds_quit_ = false;
		}
	}
}

void ChemLab::close_asked() {
	close_replay();
	keep_journal(); // (what was written last: whether a command was among it)
	if (ui_ == nullptr || journal_.is_null() || !journal_commanded_) {
		// nothing done in it: not asked about, discarded
		if (!journal_.is_null()) {
			keep_journal(true);
			godot::DirAccess::remove_absolute(journal_path_);
			journal_path_ = "";
		}
		if (quit_after_ && get_tree() != nullptr) {
			keep_progress();
			keep_resume();
			quit_game();
		}
		return;
	}
	if (asking_ != Asking::Closing) {
		asking_ = Asking::Closing; // (a leftover asked about meanwhile stays: asked about at the next launch)
		if (pref_journals_ != "ask") { // (Stage 238: the player's settings answer it)
			answered(pref_journals_ == "always" ? "keep" : "discard");
			return;
		}
		cg_ui_ask_keep_journal(ui_, "Keep this session's journal, to replay it?");
	}
}

// (Stage 197) The game quits, its state kept: at once, or, while the optical pass still compiles, once it has
// compiled, the window minimized meanwhile (Metal's compile cannot be stopped, and the device must outlive it; done,
// Metal's cache holds it for the next launch)
void ChemLab::quit_game() {
	if (optics_opened_ && !compute_.complete()) {
		quitting_ = true;
		set_process_input(false);
		godot::DisplayServer::get_singleton()->window_set_mode(godot::DisplayServer::WINDOW_MODE_MINIMIZED);
		godot::UtilityFunctions::print("ChemLab: closing once the optical pass has compiled (", compute_.compiled(), " of ", OpticsCompute::PASS_COUNT, ")");
		return;
	}
	quitting_ = true; // (Stage 1985: once its sound has been let go, a few frames on)
	set_process_input(false);
	end_sound();
}

// (Stage 1985) the sound ends. The engine holds its playback until its mixer has run once more and a frame has passed after it; the
// game gone before that, it was left at exit ("1 ObjectDB instance was leaked"): we keep ours to see when it is the last
void ChemLab::end_sound() {
	if (sound_player_ != nullptr && sound_ending_ < 0.0) {
		sound_player_->stop();
		sound_ending_ = 0.0;
	}
}

bool ChemLab::sound_ended() const {
	return sound_playback_.is_null() || sound_playback_->get_reference_count() <= 1 || sound_ending_ >= SOUND_ENDS_MOST_S;
}

bool ChemLab::asking() const {
	return asking_ != Asking::None;
}

void ChemLab::answered(const godot::String &answer) {
	const bool keep = answer == "keep";
	const Asking was = asking_;
	asking_ = Asking::None;
	if (was == Asking::Closing) {
		keep_journal(true);
		const godot::String kept = journal_path_.trim_suffix(".part");
		if (keep) {
			godot::DirAccess::rename_absolute(journal_path_, kept);
		} else {
			set_aside(journal_path_);
		}
		journal_path_ = keep ? kept : godot::String();
		list_journals();
		if (quit_after_ && get_tree() != nullptr) {
			keep_progress();
			keep_resume();
			quit_game();
		}
	} else if (was == Asking::Leftover) {
		if (keep) {
			godot::DirAccess::rename_absolute(asked_path_, asked_path_.trim_suffix(".part"));
		} else {
			set_aside(asked_path_);
		}
		asked_path_ = "";
		list_journals();
		ask_next_leftover();
	}
}

// (Stage 1942, GAME_SPEC §13.9; the user, 2027-01-02) a journal not kept: the last RECENT_KEPT games' stay beside the kept ones, in a
// folder of their own, so that a fault can be played again; an older one goes. None where the player's setting is never to keep one
void ChemLab::set_aside(const godot::String &path) {
	const godot::String folder = journals_folder_.path_join(RECENT);
	const godot::String file = path.get_file().trim_suffix(".part");
	if (pref_journals_ == "never" || godot::DirAccess::make_dir_recursive_absolute(folder) != godot::OK || godot::DirAccess::rename_absolute(path, folder.path_join(file)) != godot::OK) {
		godot::DirAccess::remove_absolute(path);
		return;
	}
	std::vector<godot::String> games;
	for (const godot::String &name : godot::DirAccess::get_files_at(folder)) {
		if (name.ends_with(".jsonl") && name.length() >= 25 && name[10] == '_') { // (one the game named: a file a person put here stays)
			games.push_back(name);
		}
	}
	std::sort(games.begin(), games.end());
	for (int64_t k = 0; k + RECENT_KEPT < static_cast<int64_t>(games.size()); ++k) {
		godot::DirAccess::remove_absolute(folder.path_join(games[static_cast<size_t>(k)]));
	}
}

// a journal a run left unasked (the newest first): one in which nothing was done is discarded unasked
void ChemLab::ask_next_leftover() {
	while (asking_ == Asking::None && !leftovers_.empty() && ui_ != nullptr) {
		const godot::String path = leftovers_.back();
		leftovers_.pop_back();
		if (godot::FileAccess::get_file_as_string(path).find("\"r\":\"cmd\"") < 0) {
			godot::DirAccess::remove_absolute(path);
			continue;
		}
		asked_path_ = path;
		asking_ = Asking::Leftover;
		if (pref_journals_ != "ask") { // (Stage 238: the player's settings answer it)
			answered(pref_journals_ == "always" ? "keep" : "discard");
			return;
		}
		cg_ui_ask_keep_journal(ui_, ("A session of " + journal_label(path.get_file().trim_suffix(".part")) + " closed without being asked: keep its journal, to replay it?").utf8().get_data());
	}
}

// the kept journals, newest first, for the replays' list
void ChemLab::list_journals() {
	cg_ui *lab = main_ui_ != nullptr ? main_ui_ : ui_;
	if (lab == nullptr || journals_folder_.is_empty()) {
		return;
	}
	// (Stage 243) the player's own, then each folder of others' the settings name: [name, label, source], each read for
	// what the library shows of it (the others' by their whole path)
	struct Listed {
		godot::String name, label, source, text;
	};
	std::vector<Listed> kept;
	const auto from = [&](const godot::String &folder, bool own) {
		for (const godot::String &file : godot::DirAccess::get_files_at(folder)) {
			// (one a screen recorded: its frames; a lab journal of Stage 186's replays headless alone, chem_tool replay)
			if (!file.ends_with(".jsonl")) {
				continue;
			}
			const godot::String text = godot::FileAccess::get_file_as_string(folder.path_join(file));
			if (text.find("\"r\":\"f\"") >= 0) {
				kept.push_back(Listed{ own ? file : folder.path_join(file), journal_label(file), own ? godot::String() : folder.trim_suffix("/").get_file(), text });
			}
		}
	};
	from(journals_folder_, true);
	replay_folders_ = replay_folders_now();
	for (const godot::String &folder : replay_folders_) {
		if (godot::DirAccess::dir_exists_absolute(folder)) {
			from(folder, false);
		}
	}
	std::sort(kept.begin(), kept.end(), [](const Listed &a, const Listed &b) { return b.label < a.label; });
	godot::Array list;
	for (const Listed &l : kept) {
		godot::Array entry;
		entry.append(l.name);
		entry.append(l.label);
		entry.append(l.source);
		list.append(entry);
	}
	if (cg_ui_set_journals(lab, godot::JSON::stringify(list).utf8().get_data()) != CG_OK) {
		godot::UtilityFunctions::push_warning("ChemLab: the journals' list: ", godot::String::utf8(cg_last_error()));
	}
	for (const Listed &l : kept) {
		cg_ui_read_journal(lab, l.name.utf8().get_data(), l.text.utf8().get_data()); // (one that is not: its label alone)
	}
}

// (Stage 243) the folders of others' replays, as the settings hold them
godot::PackedStringArray ChemLab::replay_folders_now() const {
	cg_ui *lab = main_ui_ != nullptr ? main_ui_ : ui_;
	godot::PackedStringArray out;
	if (lab == nullptr) {
		return out;
	}
	const godot::Variant parsed = godot::JSON::parse_string(godot::String::utf8(cg_ui_settings(lab)));
	if (parsed.get_type() == godot::Variant::DICTIONARY) {
		const godot::Dictionary d = parsed;
		const godot::Array folders = d.get("replay_folders", godot::Array());
		for (int64_t k = 0; k < folders.size(); ++k) {
			out.append(godot::String(folders[k]));
		}
	}
	return out;
}

void ChemLab::replay_folder_chosen(bool ok, const godot::PackedStringArray &paths, int64_t /*filter*/) {
	if (ok && !paths.is_empty()) {
		add_replay_folder(paths[0]);
	}
}

void ChemLab::add_replay_folder(const godot::String &path) {
	cg_ui *lab = main_ui_ != nullptr ? main_ui_ : ui_;
	if (lab == nullptr) {
		return;
	}
	cg_ui_add_replay_folder(lab, path.utf8().get_data());
	cg_ui_take_settings_changed(lab);
	keep_settings();
	list_journals();
}

bool ChemLab::read_catalogue(godot::String &catalogue) const {
	catalogue = experiments_path_.is_empty() ? godot::String() : godot::FileAccess::get_file_as_string(experiments_path_);
	return !catalogue.is_empty();
}

// a file the catalogue names, from its own folder (cg_read_file: borrowed until the next)
const char *ChemLab::read_beside_catalogue(void *user, const char *path) {
	ChemLab *self = static_cast<ChemLab *>(user);
	const godot::String text = godot::FileAccess::get_file_as_string(self->experiments_path_.get_base_dir().path_join(godot::String::utf8(path)));
	if (text.is_empty()) {
		return nullptr;
	}
	self->read_ = text.utf8();
	return self->read_.get_data();
}

// (Stage 220) a file of the author's own catalogue, from user://authored/ (borrowed until the next)
const char *ChemLab::read_authored(void *user, const char *path) {
	ChemLab *self = static_cast<ChemLab *>(user);
	if (self->authored_folder_.is_empty()) {
		return nullptr; // (Stage 1731: "" is no folder, never the working one)
	}
	const godot::String text = godot::FileAccess::get_file_as_string(self->authored_folder_.path_join(godot::String::utf8(path)));
	if (text.is_empty()) {
		return nullptr;
	}
	self->read_ = text.utf8();
	return self->read_.get_data();
}

// (Stage 200) a kept journal watched: the screen shown is the replay's until its bar's "back"
void ChemLab::open_replay(const godot::String &name) {
	if (replay_ != nullptr || journals_folder_.is_empty()) {
		return;
	}
	// (Stage 243) one of others' by its whole path; where the library asked it to begin (-1: its start), played on
	const godot::String path = name.is_absolute_path() ? name : journals_folder_.path_join(name);
	const int64_t frame = cg_ui_replay_asked_frame(ui_);
	if (name.begins_with("pack:")) { // (Stage 245) a pack's: its text the screen's
		const godot::String text = godot::String::utf8(cg_ui_pack_journal(ui_, name.utf8().get_data()));
		open_replay_text(text.utf8(), journal_label(name.get_file()), frame, true);
		return;
	}
	open_replay_text(godot::FileAccess::get_file_as_string(path).utf8(), journal_label(name.get_file()), frame, true);
}

// (Stage 249) the two rows the library chose to compare: their journals read and given the screen, with the catalogue
// each replaying screen is opened on
void ChemLab::open_comparison_asked() {
	const godot::String asked = godot::String::utf8(cg_ui_take_compare_asked(ui_));
	if (asked.is_empty() || journals_folder_.is_empty()) {
		return;
	}
	const godot::Variant parsed = godot::JSON::parse_string(asked);
	if (parsed.get_type() != godot::Variant::ARRAY || godot::Array(parsed).size() != 2) {
		return;
	}
	const godot::Array pair = parsed;
	godot::CharString texts[2];
	int32_t levels[2] = { -1, -1 };
	for (int k = 0; k < 2; ++k) {
		const godot::Array one = pair[k];
		const godot::String name = one[0];
		levels[k] = static_cast<int32_t>(static_cast<int64_t>(one[1]));
		// (Stage 255) a pack's (Stage 245) by its name, as a replay of it opens; else its file
		texts[k] = name.begins_with("pack:") ? godot::String::utf8(cg_ui_pack_journal(ui_, name.utf8().get_data())).utf8()
											 : godot::FileAccess::get_file_as_string(name.is_absolute_path() ? name : journals_folder_.path_join(name)).utf8();
	}
	godot::String catalogue;
	const godot::CharString catalogue_text = read_catalogue(catalogue) ? catalogue.utf8() : godot::CharString();
	if (cg_ui_open_comparison(ui_, texts[0].get_data(), levels[0], texts[1].get_data(), levels[1], catalogue_text.length() > 0 ? catalogue_text.get_data() : nullptr, &ChemLab::read_beside_catalogue, this) != CG_OK) {
		godot::UtilityFunctions::push_warning("ChemLab: the two replays cannot be compared: ", godot::String::utf8(cg_last_error()));
	}
}

// (Stage 218) a journal's text watched: played from its start, or sought to `frame` and paused there
void ChemLab::open_replay_text(const godot::CharString &text, const godot::String &title, int64_t frame, bool play) {
	if (replay_ != nullptr) {
		return;
	}
	godot::String catalogue;
	const godot::CharString catalogue_text = read_catalogue(catalogue) ? catalogue.utf8() : godot::CharString();
	cg_replay *opened = cg_replay_open(text.get_data(), catalogue_text.length() > 0 ? catalogue_text.get_data() : nullptr, &ChemLab::read_beside_catalogue, this);
	if (opened == nullptr) {
		godot::UtilityFunctions::push_warning("ChemLab: the journal of ", title, " cannot be replayed: ", godot::String::utf8(cg_last_error()));
		return;
	}
	for (const godot::String &pictures : { pictures_built_, pictures_kept_ }) {
		const godot::String kept = !pictures.is_empty() && godot::FileAccess::file_exists(pictures) ? godot::FileAccess::get_file_as_string(pictures) : godot::String();
		if (!kept.is_empty()) {
			cg_replay_add_pictures(opened, kept.utf8().get_data());
		}
	}
	cg_replay_set_title(opened, title.utf8().get_data());
	if (frame > 0 && cg_replay_seek(opened, frame) != CG_OK) {
		godot::UtilityFunctions::push_warning("ChemLab: ", title, ": the replay stopped before frame ", frame, ": ", godot::String::utf8(cg_last_error()));
	}
	cg_replay_set_playing(opened, frame < 0 || play ? 1 : 0);
	replay_ = opened;
	main_ui_ = ui_;
	ui_ = cg_replay_ui(opened);
	down_ = false;
}

void ChemLab::close_replay() {
	if (replay_ == nullptr) {
		return;
	}
	ui_ = main_ui_;
	main_ui_ = nullptr;
	cg_replay_close(replay_);
	replay_ = nullptr;
	last_usec_ = 0; // (Stage 1653) the replay's minutes are no frame of the lab's
	down_ = false;
}

bool ChemLab::replaying() const {
	return replay_ != nullptr;
}

godot::String ChemLab::replay_difference() const {
	cg_replay_state state{};
	state.size = sizeof state;
	return replay_ != nullptr && cg_replay_state_of(replay_, &state) == CG_OK ? godot::String::utf8(state.difference) : godot::String();
}

// the lab's steps' most in a frame on their own thread, while nobody waits for the lab
double ChemLab::thread_most() const {
	const godot::DisplayServer *display = godot::DisplayServer::get_singleton();
	const double hz = display != nullptr ? static_cast<double>(display->screen_get_refresh_rate()) : -1.0;
	// (a display that does not say: 120 Hz, the shorter frame)
	return LAB_STEP_SHARE * 1000.0 / (hz >= 1.0 ? std::clamp(hz, 30.0, 240.0) : 120.0);
}

void ChemLab::set_bench_path(const godot::String &path) {
	bench_path_ = path;
}

godot::String ChemLab::get_bench_path() const {
	return bench_path_;
}

void ChemLab::set_tutorial_path(const godot::String &path) {
	tutorial_path_ = path;
}

godot::String ChemLab::get_tutorial_path() const {
	return tutorial_path_;
}

void ChemLab::set_experiments_path(const godot::String &path) {
	experiments_path_ = path;
}

godot::String ChemLab::get_experiments_path() const {
	return experiments_path_;
}

void ChemLab::set_capture_pictures(bool on) {
	capture_pictures_ = on;
}

bool ChemLab::get_capture_pictures() const {
	return capture_pictures_;
}

void ChemLab::set_progress_path(const godot::String &path) {
	progress_path_ = path;
}

godot::String ChemLab::get_progress_path() const {
	return progress_path_;
}

void ChemLab::set_journals_folder(const godot::String &folder) {
	journals_folder_ = folder;
}

void ChemLab::set_authored_folder(const godot::String &folder) {
	authored_folder_ = folder;
}

godot::String ChemLab::get_authored_folder() const {
	return authored_folder_;
}

void ChemLab::set_pictures_path(const godot::String &path) {
	pictures_kept_ = path;
}

godot::String ChemLab::get_pictures_path() const {
	return pictures_kept_;
}

void ChemLab::set_packs_folder(const godot::String &folder) {
	packs_folder_ = folder;
}

godot::String ChemLab::get_packs_folder() const {
	return packs_folder_;
}

godot::String ChemLab::get_journals_folder() const {
	return journals_folder_;
}

void ChemLab::set_reports_folder(const godot::String &folder) {
	reports_folder_ = folder;
}

godot::String ChemLab::get_reports_folder() const {
	return reports_folder_;
}

void ChemLab::set_settings_path(const godot::String &path) {
	settings_path_ = path;
}

godot::String ChemLab::get_settings_path() const {
	return settings_path_;
}

void ChemLab::set_dialogs(bool on) {
	dialogs_ = on;
}

bool ChemLab::get_dialogs() const {
	return dialogs_;
}

godot::String ChemLab::journal_path() const {
	return journal_path_;
}

void ChemLab::set_resume_path(const godot::String &path) {
	resume_path_ = path;
}

godot::String ChemLab::get_resume_path() const {
	return resume_path_;
}

// (Stage 196, GAME_SPEC §13.9) where the game stands, kept: written beside its file, then put in its place (a run that
// ends while it is written keeps the last whole one)
void ChemLab::keep_resume() {
	if (ui_ == nullptr || resume_path_.is_empty()) {
		return;
	}
	resume_kept_usec_ = godot::Time::get_singleton()->get_ticks_usec();
	const char *point = cg_ui_resume_point(ui_);
	if (point == nullptr) {
		godot::UtilityFunctions::push_warning("ChemLab: where the game stands could not be kept: ", godot::String::utf8(cg_last_error()));
		return;
	}
	godot::DirAccess::make_dir_recursive_absolute(resume_path_.get_base_dir());
	const godot::String writing = resume_path_ + ".new";
	const godot::Ref<godot::FileAccess> file = godot::FileAccess::open(writing, godot::FileAccess::WRITE);
	if (file.is_null()) {
		godot::UtilityFunctions::push_warning("ChemLab: where the game stands cannot be written to ", writing);
		return;
	}
	const size_t size = std::strlen(point);
	godot::PackedByteArray bytes;
	bytes.resize(static_cast<int64_t>(size));
	std::memcpy(bytes.ptrw(), point, size);
	file->store_buffer(bytes);
	file->close();
	godot::DirAccess::rename_absolute(writing, resume_path_);
}

// (Stage 196) the game opened where it was left; one that does not open (another build's tables, a broken file) set
// aside as `.bad`, with a warning, the bench as it opened
void ChemLab::open_resume() {
	if (ui_ == nullptr || resume_path_.is_empty() || !godot::FileAccess::file_exists(resume_path_)) {
		return;
	}
	const godot::PackedByteArray bytes = godot::FileAccess::get_file_as_bytes(resume_path_);
	const std::string text(reinterpret_cast<const char *>(bytes.ptr()), static_cast<size_t>(bytes.size()));
	if (cg_ui_resume(ui_, text.c_str()) != CG_OK) {
		godot::UtilityFunctions::push_warning("ChemLab: the game could not resume from ", resume_path_, " (set aside as .bad): ", godot::String::utf8(cg_last_error()));
		godot::DirAccess::remove_absolute(resume_path_ + ".bad");
		godot::DirAccess::rename_absolute(resume_path_, resume_path_ + ".bad");
	}
}

// (Stage 186, GAME_SPEC §13.9) the journal's text written since the last frame, appended as it is, byte for byte;
// flushed where a lab was placed or a checkpoint taken (so a run that ends badly keeps them), and at its end
void ChemLab::keep_journal(bool last) {
	cg_ui *lab = main_ui_ != nullptr ? main_ui_ : ui_; // (Stage 200: the lab's journal, not a replay's)
	if (lab == nullptr || journal_.is_null()) {
		return;
	}
	if (last) {
		cg_ui_mark_journal(lab);
	}
	const char *text = cg_ui_take_journal(lab);
	const size_t size = std::strlen(text);
	if (size > 0) {
		godot::PackedByteArray bytes;
		bytes.resize(static_cast<int64_t>(size));
		std::memcpy(bytes.ptrw(), text, size);
		journal_->store_buffer(bytes);
		const std::string_view written(text, size);
		journal_commanded_ = journal_commanded_ || written.find("\"r\":\"cmd\"") != std::string_view::npos; // (Stage 200)
		if (last || written.find("\"r\":\"open\"") != std::string_view::npos || written.find("\"r\":\"checkpoint\"") != std::string_view::npos) {
			journal_->flush();
		}
	}
	if (last) {
		journal_->close();
		journal_.unref();
	}
}

// progress through the experiments (Stage 55): written whenever it has changed
void ChemLab::keep_pictures() {
	if (ui_ == nullptr || pictures_kept_.is_empty() || !cg_ui_pictures_changed(ui_)) {
		return;
	}
	const char *now = cg_ui_pictures(ui_);
	const godot::Ref<godot::FileAccess> file = godot::FileAccess::open(pictures_kept_, godot::FileAccess::WRITE);
	if (now != nullptr && file.is_valid()) {
		file->store_string(godot::String::utf8(now));
	}
}

void ChemLab::keep_progress() {
	if (ui_ == nullptr || progress_path_.is_empty()) {
		return;
	}
	const std::string now = cg_ui_progress(ui_);
	if (now == progress_) {
		return;
	}
	const godot::Ref<godot::FileAccess> file = godot::FileAccess::open(progress_path_, godot::FileAccess::WRITE);
	if (file.is_valid()) {
		file->store_string(godot::String::utf8(now.c_str()));
		progress_ = now;
	}
}

godot::PackedInt32Array ChemLab::tutorial() const {
	godot::PackedInt32Array out;
	cg_tutorial t;
	t.size = sizeof t;
	if (ui_ != nullptr && cg_ui_tutorial(ui_, &t) == CG_OK) {
		out.push_back(t.state);
		out.push_back(t.step);
		out.push_back(t.steps);
		out.push_back(t.strict);
	}
	return out;
}

void ChemLab::set_strict(bool strict) {
	if (ui_ != nullptr) {
		cg_ui_set_strict(ui_, strict ? 1 : 0);
	}
}

godot::String ChemLab::experiment() const {
	return ui_ != nullptr ? godot::String::utf8(cg_ui_experiment(ui_)) : godot::String();
}

bool ChemLab::choose(const godot::String &id) {
	return ui_ != nullptr && cg_ui_choose(ui_, id.utf8().get_data()) == CG_OK;
}

void ChemLab::key(int code, int codepoint) {
	if (ui_ != nullptr) {
		cg_ui_key(ui_, code, static_cast<uint32_t>(codepoint));
	}
}

godot::Array ChemLab::signals() const {
	godot::Array out;
	cg_signals sig;
	sig.size = sizeof sig;
	if (ui_ == nullptr || cg_ui_signals(ui_, &sig) != CG_OK) {
		return out;
	}
	for (int32_t i = 0; i < sig.count; ++i) {
		godot::Dictionary d;
		d["id"] = godot::String::utf8(sig.parts[i].id);
		d["kind"] = godot::String::utf8(sig.parts[i].kind);
		d["out"] = sig.parts[i].out != 0;
		d["ringing"] = sig.parts[i].ringing != 0;
		d["left_s"] = sig.parts[i].left_s;
		out.push_back(d);
	}
	return out;
}

bool ChemLab::paused() const {
	cg_signals sig;
	sig.size = sizeof sig;
	return ui_ != nullptr && cg_ui_signals(ui_, &sig) == CG_OK && sig.paused != 0;
}

bool ChemLab::asleep() const {
	return ui_ != nullptr && cg_ui_asleep(ui_) != 0;
}

double ChemLab::text_width(const godot::String &text, double size, int face) const {
	return cg_text_width(text.utf8().get_data(), static_cast<float>(size), face);
}

double ChemLab::drawn_width(const godot::String &text, int size, int w) const {
	const godot::Ref<godot::Font> font = screen_font(w);
	return font.is_valid() ? font->get_string_size(text, godot::HORIZONTAL_ALIGNMENT_LEFT, -1.0f, size).x : 0.0;
}

godot::String ChemLab::build_name() const {
	return godot::String::utf8(cg_build_name());
}

int ChemLab::debug_report(const godot::String &message) {
	return cg_debug_report(message.utf8().get_data());
}

void ChemLab::_ready() {
	if (godot::Engine::get_singleton()->is_editor_hint()) {
		return;
	}
	// (Stage 1733, tools/own_user.py) a tool that opens the game names the folder user:// must be in, never the player's: where
	// it is not, the game ends with nothing read
	if (const godot::String under = godot::OS::get_singleton()->get_environment("LAB_USER_UNDER").simplify_path(); !under.is_empty()) {
		const godot::String user = godot::OS::get_singleton()->get_user_data_dir().simplify_path();
		if (!user.to_lower().begins_with(under.to_lower() + "/")) {
			godot::UtilityFunctions::push_error("ChemLab: user:// is ", user, ", not in LAB_USER_UNDER (", under, "): nothing read, the game ends");
			get_tree()->quit(3);
			return;
		}
	}
	const godot::String bench = godot::FileAccess::get_file_as_string(bench_path_);
	if (bench.is_empty()) {
		godot::UtilityFunctions::push_error("ChemLab: cannot read the bench ", bench_path_);
		return;
	}
	ui_ = cg_ui_open(bench.utf8().get_data());
	if (ui_ == nullptr) {
		godot::UtilityFunctions::push_error("ChemLab: ", godot::String::utf8(cg_last_error()));
		return;
	}
	open_frame_log(); // (Stage 1653)
	// A frame of the display (120 Hz: 8.3 ms) gives the lab's steps 3 ms of the CPU (Stage 36): the frame costs the
	// same at any speed of the clock. (Stage 164) With a second core they run on a thread of their own while the
	// scene, the draw list and the optical pass are made, and go on past the 3 ms while the screen does not wait for
	// its lab, to three quarters of the display's frame (LAB_THREADED=0: as before).
	threaded_ = godot::OS::get_singleton()->get_processor_count() > 1 && godot::OS::get_singleton()->get_environment("LAB_THREADED") != "0";
	// (Stage 239) an exported game checked (`-- --smoke`, tools/package.py): the extension loaded, the bench read
	// from the package, a few frames made; then a line said and a quit
	if (godot::OS::get_singleton()->get_cmdline_user_args().has("--smoke")) {
		smoke_frames_ = 30;
	}
	if (godot::OS::get_singleton()->get_cmdline_user_args().has("--sleep-probe")) {
		probe_ = 0; // (Stage 1079)
	}
	if (godot::OS::get_singleton()->get_cmdline_user_args().has("--minimise-probe")) {
		mini_probe_ = 0; // (Stage 1193)
	}
	cg_ui_watch_idle(ui_, 1); // (Stage 1079) a person's window: it sleeps when left (never while a play runs)
	cg_ui_set_budget(ui_, LAB_STEP_BUDGET_MS);
	cg_ui_set_threaded(ui_, threaded_ ? 1 : 0, thread_most());
	cg_ui_set_unwaited(ui_, std::getenv("LAB_UNWAITED") == nullptr || std::strcmp(std::getenv("LAB_UNWAITED"), "0") != 0 ? 1 : 0); // (Stage 586; LAB_UNWAITED=0: off)
	// the supplies' pictures (Stage 61): those built ahead, then those kept from before; any still missing captured
	// apart, a supply at a time, and kept
	for (const godot::String &path : { pictures_built_, pictures_kept_ }) {
		const godot::String text = !path.is_empty() && godot::FileAccess::file_exists(path) ? godot::FileAccess::get_file_as_string(path) : godot::String();
		if (!text.is_empty() && cg_ui_add_pictures(ui_, text.utf8().get_data()) != CG_OK) {
			godot::UtilityFunctions::push_warning("ChemLab: the pictures ", path, ": ", godot::String::utf8(cg_last_error()));
		}
	}
	cg_ui_set_capture_ahead(ui_, capture_pictures_ ? 1 : 0);
	if (!tutorial_path_.is_empty()) {
		const godot::String tutorial = godot::FileAccess::get_file_as_string(tutorial_path_);
		if (tutorial.is_empty() || cg_ui_tutor(ui_, tutorial.utf8().get_data()) != CG_OK) {
			godot::UtilityFunctions::push_error("ChemLab: the tutorial ", tutorial_path_, ": ", tutorial.is_empty() ? godot::String("cannot be read") : godot::String::utf8(cg_last_error()));
		}
	}
	// the experiments (Stage 41): the catalogue, its benches and tutorials read from its own folder
	if (!experiments_path_.is_empty()) {
		const godot::String catalogue = godot::FileAccess::get_file_as_string(experiments_path_);
		if (catalogue.is_empty() || cg_ui_experiments(ui_, catalogue.utf8().get_data(), &ChemLab::read_beside_catalogue, this) != CG_OK) {
			godot::UtilityFunctions::push_error("ChemLab: the experiments ", experiments_path_, ": ", catalogue.is_empty() ? godot::String("cannot be read") : godot::String::utf8(cg_last_error()));
		}
	}
	// (Stage 1180) the puzzles' catalogue beside the experiments' (data/puzzles.json), where there is one
	if (!experiments_path_.is_empty()) {
		const godot::String puzzles = experiments_path_.get_base_dir().path_join("puzzles.json");
		if (godot::FileAccess::file_exists(puzzles) &&
				cg_ui_puzzles(ui_, godot::FileAccess::get_file_as_string(puzzles).utf8().get_data(), &ChemLab::read_beside_catalogue, this) != CG_OK) {
			godot::UtilityFunctions::push_error("ChemLab: the puzzles ", puzzles, ": ", godot::String::utf8(cg_last_error()));
		}
	}
	// (Stage 220) the benches the player authored and kept, listed after the game's under "Yours"
	const godot::String authored = authored_folder_.path_join("experiments.json");
	if (!authored_folder_.is_empty() && godot::FileAccess::file_exists(authored)) {
		const godot::String catalogue = godot::FileAccess::get_file_as_string(authored);
		if (cg_ui_authored(ui_, catalogue.utf8().get_data(), &ChemLab::read_authored, this) != CG_OK) {
			godot::UtilityFunctions::push_warning("ChemLab: the authored benches ", authored, ": ", godot::String::utf8(cg_last_error()));
		}
	}
	read_packs(); // (Stage 245)
	// progress kept from an earlier run (Stage 55)
	if (!progress_path_.is_empty() && godot::FileAccess::file_exists(progress_path_)) {
		const godot::String kept = godot::FileAccess::get_file_as_string(progress_path_);
		if (cg_ui_set_progress(ui_, kept.utf8().get_data()) != CG_OK) {
			godot::UtilityFunctions::push_warning("ChemLab: the progress ", progress_path_, " is not one: ", godot::String::utf8(cg_last_error()));
		}
	}
	progress_ = cg_ui_progress(ui_);
	open_resume(); // (Stage 196: after the bench, the tutorial and the catalogue; before the journal, which opens on it)
	resume_kept_usec_ = godot::Time::get_singleton()->get_ticks_usec();
	read_settings(); // (Stage 205: the export panel's formats, the folder last saved to)
	// (Stage 186) the lab journal, from the first frame: a file a run, named by the time; (Stage 200) written as
	// .part, kept only with the player's approval: those earlier runs left unasked are asked about now
	if (!journals_folder_.is_empty()) {
		godot::DirAccess::make_dir_recursive_absolute(journals_folder_);
		for (const godot::String &name : godot::DirAccess::get_files_at(journals_folder_)) {
			if (name.ends_with(".jsonl.part")) {
				leftovers_.push_back(journals_folder_.path_join(name));
			}
		}
		std::sort(leftovers_.begin(), leftovers_.end()); // (the newest asked first: taken from the back)
		// (a name no journal has: two runs in a second are two files, and a leftover is never written over)
		const godot::String stem = journals_folder_.path_join(godot::Time::get_singleton()->get_datetime_string_from_system(false, false).replace(":", "-").replace("T", "_"));
		godot::String named = stem;
		const auto taken = [this](const godot::String &name) {
			const auto there = [](const godot::String &file, const char *end) { return godot::FileAccess::file_exists(file + godot::String(end)); };
			return there(name, ".jsonl.part") || there(name, ".jsonl") || there(journals_folder_.path_join(RECENT).path_join(name.get_file()), ".jsonl");
		};
		for (int n = 2; taken(named); ++n) {
			named = stem + godot::String(".") + godot::String::num_int64(n);
		}
		journal_path_ = named + ".jsonl.part";
		journal_ = godot::FileAccess::open(journal_path_, godot::FileAccess::WRITE);
		if (journal_.is_null()) {
			godot::UtilityFunctions::push_warning("ChemLab: the journal cannot be written to ", journal_path_);
			journal_path_ = "";
		} else {
			cg_ui_record(ui_, "godot");
			keep_journal();
			get_tree()->set_auto_accept_quit(false); // (the window's close asks first: _notification)
			holds_quit_ = true;
		}
		list_journals();
		ask_next_leftover();
	}
	// the optical pass: a compute shader over the whole screen, shown under what is painted over it
	// (Stage 255) LAB_PASS_SCALE=s: the pass at s of the screen's pixels each way, shown one to one at the top left (a
	// probe of what a side screen's pass is: its pictures held to the truth as any)
	if (const char *scaled = std::getenv("LAB_PASS_SCALE"); scaled != nullptr) {
		pass_scale_ = std::clamp(static_cast<float>(std::atof(scaled)), 0.125f, 1.0f);
	}
	optics_ = memnew(godot::TextureRect);
	optics_->set_size(godot::Vector2(1920.0f * pass_scale_, 1080.0f * pass_scale_));
	optics_->set_mouse_filter(godot::Control::MOUSE_FILTER_IGNORE);
	optics_->set_expand_mode(godot::TextureRect::EXPAND_IGNORE_SIZE);
	add_child(optics_);
	if (compute_.open(godot::FileAccess::get_file_as_string("res://shaders/optics_pixel.glslinc"), optics_why_, static_cast<int>(OpticsCompute::WIDTH * pass_scale_), static_cast<int>(OpticsCompute::HEIGHT * pass_scale_))) {
		optics_opened_ = true; // (Stage 197: its passes compile meanwhile, poll_optics)
		optics_->set_texture(compute_.shown());
		// (Stage 187) the frame's ray budget held to what a frame costs, a refresh at 120 Hz (LAB_GOVERNOR=0: off,
		// the pass's own cost timed; its ceiling the rays' budget, LAB_RAY_POINTS's where given)
		// (Stage 238) the player's settings may turn it off
		apply_settings();
	} else if (godot::DisplayServer::get_singleton() == nullptr || godot::DisplayServer::get_singleton()->get_name() != "headless") {
		// (Stage 251) no error: since Stage 244 a machine without one draws the room flat (OFF), as a browser does
		godot::UtilityFunctions::print("ChemLab: ", optics_why_, "; the room is drawn flat");
	}
	// (Stage 250) two replays side by side: each screen scaled into its place, over the pass, under the overlay
	for (int k = 0; k < 2; ++k) {
		float x = 0, y = 0, scale = 1;
		cg_ui_side_place(k, &x, &y, &scale);
		sides_[k] = memnew(godot::Node2D);
		sides_[k]->set_position(godot::Vector2(x, y));
		sides_[k]->set_scale(godot::Vector2(scale, scale));
		sides_[k]->set_visible(false);
		add_child(sides_[k]);
		sides_[k]->connect("draw", godot::Callable(this, "_paint_side").bind(static_cast<int64_t>(k)));
		// (Stage 255) its pass (the screen's size in the screen's own pixels: its texture is half, one to one on the
		// screen), then what is drawn over it
		side_optics_[k] = memnew(godot::TextureRect);
		side_optics_[k]->set_size(godot::Vector2(1920.0f, 1080.0f));
		side_optics_[k]->set_mouse_filter(godot::Control::MOUSE_FILTER_IGNORE);
		side_optics_[k]->set_expand_mode(godot::TextureRect::EXPAND_IGNORE_SIZE);
		side_optics_[k]->set_visible(false);
		sides_[k]->add_child(side_optics_[k]);
		side_over_[k] = memnew(godot::Node2D);
		sides_[k]->add_child(side_over_[k]);
		side_over_[k]->connect("draw", godot::Callable(this, "_paint_side_over").bind(static_cast<int64_t>(k)));
	}
	overlay_ = memnew(godot::Node2D);
	add_child(overlay_);
	// (Stage 715) the lab's sound (the node's last child): a generator at the mix's rate, its buffer 60 ms (a few frames
	// of the display)
	if (godot::OS::get_singleton()->get_environment("LAB_SOUND") != "0") {
		sound_rate_ = static_cast<int>(godot::AudioServer::get_singleton()->get_mix_rate());
		godot::Ref<godot::AudioStreamGenerator> generator;
		generator.instantiate();
		generator->set_mix_rate(static_cast<float>(sound_rate_));
		generator->set_buffer_length(0.06f);
		sound_player_ = memnew(godot::AudioStreamPlayer);
		sound_player_->set_stream(generator);
		add_child(sound_player_);
		// (Stage 797) headless, nobody hears it: made, not played (the suite, playing, hung at Godot's exit in one run in
		// six on CI's runners; LAB_SOUND=1: played all the same)
		godot::DisplayServer *display = godot::DisplayServer::get_singleton();
		if (godot::OS::get_singleton()->get_environment("LAB_SOUND") == "1" || (display != nullptr && display->get_name() != "headless")) {
			sound_player_->play();
			sound_playback_ = sound_player_->get_stream_playback();
		}
	}
	overlay_->connect("draw", godot::Callable(this, "_paint_over"));
	set_process(true);
	set_process_input(true);
}

// (Stage 197) the optical pass's compile: how far on, for the screen's note; a pass that did not compile, said
void ChemLab::poll_optics() {
	if (!optics_opened_) {
		return;
	}
	godot::String why;
	if (compute_.failed(why)) {
		optics_why_ = why;
		godot::UtilityFunctions::push_error("ChemLab: ", why);
		close_side_passes(); // (Stage 255: theirs are its; no frame of theirs runs before it is ready)
		compute_.close();
		optics_opened_ = false;
		if (ui_ != nullptr) {
			cg_ui_set_preparing(ui_, 0, 0);
		}
		return;
	}
	if (ui_ != nullptr) {
		cg_ui_set_preparing(ui_, compute_.compiled(), OpticsCompute::PASS_COUNT);
	}
}

void ChemLab::_process(double delta) {
	for (Drawn &kept : drawn_) { // (Stage 512) a frame's lists are its own
		kept.of = nullptr;
	}
	frame_seconds_ = delta; // (Stage 280) the frame's seconds, for the passes' exposure (a play's: 1/120 s, below)
	if (ui_ != nullptr && replay_ == nullptr) {
		if (probe_ >= 0) {
			sleep_probe(godot::Time::get_singleton()->get_ticks_usec());
		}
		if (mini_probe_ >= 0) {
			minimise_probe(godot::Time::get_singleton()->get_ticks_usec());
		}
		if (!quitting_ && rest()) { // (Stage 1985: closed asleep, it quits all the same)
			if (!rest_quiet_) {
				rest_quiet_ = play_sound(); // (what rang rings out to its silence, then nothing more is fed)
			}
			return; // (Stage 1079) asleep: nothing made, nothing drawn new
		}
	}
	poll_optics();
	// (Stage 244, GPU_QUALITY.md §3.1: OFF) no pass ready (no RenderingDevice, or not yet compiled): the screen draws
	// the room flat and its instruments read without it
	if (ui_ != nullptr) {
		cg_ui_set_flat(ui_, compute_.ready() ? 0 : 1);
		// (Stage 349) and, the screen's passes ready, whether those over the bodies read by their own rays are: where not,
		// the lab paints those bodies flat over the pass (nothing the hand works with unseen while the pass compiles)
		cg_ui_set_passes_ready(ui_, compute_.rays_built(false) ? 1 : 0, compute_.rays_built(true) ? 1 : 0);
		if (pass_scale_ != 1.0f) {
			cg_ui_set_pass_scale(ui_, pass_scale_); // (Stage 255: LAB_PASS_SCALE's probe)
		}
	}
	if (quitting_) { // (Stage 197: closed while the pass compiled)
		end_sound(); // (Stage 1985)
		sound_ending_ += delta;
		if ((!optics_opened_ || compute_.complete()) && sound_ended()) {
			get_tree()->quit();
		}
		return;
	}
	if (replay_ != nullptr) {
		// (Stage 200) a replay watched: its recorded frames played, its bar the host's pointer's; the lab's own screen
		// waits, its clock not run, until the bar's "back"
		cg_replay_watch(replay_, delta);
		cg_replay_state state{};
		state.size = sizeof state;
		if (cg_replay_state_of(replay_, &state) == CG_OK && state.back_asked != 0) {
			close_replay();
		} else {
			if (compute_.ready()) {
				godot::RenderingServer::get_singleton()->call_on_render_thread(callable_mp(this, &ChemLab::optics_frame));
			}
			queue_redraw();
			overlay_->queue_redraw();
			return;
		}
	}
	if (ui_ != nullptr) {
		// a play's frames are timed from one _process to the next, each under the mark it was given
		const uint64_t now = godot::Time::get_singleton()->get_ticks_usec();
		if (!mark_.is_empty() && last_usec_ != 0) {
			Timed *t = timed_for(mark_);
			t->frame_ms.push_back(static_cast<double>(now - last_usec_) / 1000.0);
			// (LAB_PLAY_PRINT: a slow frame's parts, Stage 42)
			if (t->frame_ms.back() > 30.0 && godot::OS::get_singleton()->has_environment("LAB_PLAY_PRINT")) {
				godot::UtilityFunctions::print("slow frame under ", mark_, ": ", t->frame_ms.back(), " ms; the screen ", ui_ms_, ", the scene ", scene_ms_, ", the pass ", pass_ms_, ", painting ", paint_ms_);
			}
			t->ui_ms.push_back(ui_ms_);
			t->scene_ms.push_back(scene_ms_);
			t->pass_ms.push_back(pass_ms_);
			t->paint_ms.push_back(paint_ms_);
			t->rays.push_back(compute_.ray_points());
			t->levels.push_back(ray_level_);
			t->asked.push_back(compute_.rays_asked());
		}
		// (Stage 187) the frame's time and its CPU's part to the governor, which gives the next frame's rays
		if (last_usec_ != 0 && compute_.ready()) {
			// (Stage 484) and to the level of the rays' limits, first: a frame missed at a level over 0 lowers the level, not the rays
			const double frame_ms = static_cast<double>(now - last_usec_) / 1000.0, cpu_ms = ui_ms_ + scene_ms_ + pass_ms_ + paint_ms_;
			const int level_was = ray_level_;
			static const bool asked = std::getenv("LAB_RAYS_ASKED") == nullptr || std::atoi(std::getenv("LAB_RAYS_ASKED")) != 0;
			cg_ui_set_rays_asked(ui_, asked ? compute_.rays_asked() : -1.0, asked && compute_.arriving() ? 1 : 0); // (Stage 511; LAB_RAYS_ASKED=0: not told, for timing)
			ray_level_ = cg_ui_frame_detail(ui_, frame_ms, cpu_ms, compute_.ray_load());
			if (ray_level_ != level_was && std::getenv("LAB_LEVEL_PRINT") != nullptr) { // (a look's aid: each change of level said)
				static const char *const what[CG_RAY_LEVELS] = { "the five limits", "the meetings lifted", "and the branch inside a vessel", "and the four wavelengths", "none: the full picture" };
				std::printf("rays' limits: level %d to %d (%s), the frame %.1f ms\n", level_was, ray_level_, what[std::clamp(ray_level_, 0, CG_RAY_LEVELS - 1)], frame_ms);
				std::fflush(stdout);
			}
			compute_.set_ray_points(cg_ui_frame_cost(ui_, frame_ms, cpu_ms));
		}
		// (Stage 484) the passes' limits: the level's (before any frame is measured, and with the governor off: level 0's)
		cg_ray_limits limits{};
		limits.size = sizeof limits;
		if (cg_ui_ray_limits(ui_, &limits) == CG_OK) {
			compute_.set_ray_limits(limits.legs, limits.wavelengths, limits.turns, limits.meetings, limits.one_way, limits.tag, limits.lift_share);
			for (int k = 0; k < 2; ++k) {
				if (side_compute_[k]) {
					side_compute_[k]->set_ray_limits(limits.legs, limits.wavelengths, limits.turns, limits.meetings, limits.one_way, limits.tag, limits.lift_share);
				}
			}
		}
		paint_ms_ = 0.0;
		if (last_usec_ != 0) {
			note_frame(now, static_cast<double>(now - last_usec_) / 1000.0); // (Stage 1653)
		}
		last_usec_ = now;
		// (Stage 164) What asks the screen of its lab comes before the frame: from cg_ui_frame until the next of these
		// the frame's steps are on their own thread, and the scene and the draw list are made while they run (the
		// first of these waits for them: counted with the screen's time)
		// (Stage 527) while a command runs beside the frames there is nothing new to hand over: these wait for its end.
		// (Stage 586) And while the last frame's steps still run: the first of these would wait for them (isopycnic's
		// step outlasts a frame, and every other frame waited some 10 ms here), and none of it is wanted at once; a
		// quarter second late at most
		if (cg_ui_command_running(ui_) == 0 && (cg_ui_steps_running(ui_) == 0 || now - kept_usec_ >= KEPT_LATE_USEC)) {
			kept_usec_ = now;
			keep_progress();
			keep_pictures();
			keep_export();
			keep_report(); // (Stage 1870)
			log_failure(); // (Stage 822)
			keep_exports();
			keep_authored(); // (Stage 220)
			keep_packs(); // (Stage 245)
			say_and_publish(delta); // (Stage 262)
			keep_journal(); // (Stage 186)
			if (cg_ui_take_settings_changed(ui_) != 0) {
				keep_settings(); // (Stage 238: the settings panel, the export's boxes)
				apply_settings();
				if (replay_folders_now() != replay_folders_) {
					list_journals(); // (Stage 243: a folder of others' taken away)
				}
			}
			if (cg_ui_take_replay_folder_asked(ui_) != 0 && dialogs_here()) {
				godot::DisplayServer::get_singleton()->file_dialog_show("A folder of replays (others' journals, .jsonl)", last_folder_, "", false, godot::DisplayServer::FILE_DIALOG_MODE_OPEN_DIR, godot::PackedStringArray(),
						callable_mp(this, &ChemLab::replay_folder_chosen));
			}
			// (Stage 200) the journal's question answered; a replay chosen in the menu's list
			if (asking_ != Asking::None) {
				const godot::String answer = godot::String::utf8(cg_ui_take_keep_answer(ui_));
				if (!answer.is_empty()) {
					answered(answer);
					if (ui_ == nullptr || (quit_after_ && asking_ == Asking::None)) {
						return;
					}
				}
			}
			const godot::String asked = godot::String::utf8(cg_ui_take_replay_asked(ui_));
			if (!asked.is_empty()) {
				open_replay(asked);
				if (replay_ != nullptr) {
					return;
				}
			}
			open_comparison_asked(); // (Stage 249)
			if (now - resume_kept_usec_ >= RESUME_EVERY_USEC) {
				keep_resume(); // (Stage 196)
			}
		}
		// (a play's frames are a 120 Hz display's, whatever this machine makes of them: the same play each time)
		frame_seconds_ = cg_ui_playing(ui_) != nullptr ? 1.0 / 120.0 : delta;
		cg_ui_frame(ui_, frame_seconds_);
		play_sound(); // (Stage 715)
		ui_ms_ = static_cast<double>(godot::Time::get_singleton()->get_ticks_usec() - now) / 1000.0;
		const char *mark = cg_ui_playing(ui_);
		mark_ = mark != nullptr ? godot::String::utf8(mark) : godot::String();
		// (Stage 272) LAB_PASS_TIMES: the mark the frames from here are under, a line where it changes ("-": none), so
		// each pass's line a frame (PT, OpticsCompute::run) is given to its mark (tools/pass_times.py)
		static const bool pass_times = std::getenv("LAB_PASS_TIMES") != nullptr;
		if (pass_times && mark_ != mark_said_) {
			mark_said_ = mark_;
			std::printf("PM %s\n", mark_.is_empty() ? "-" : mark_.utf8().get_data());
		}
		if (smoke_frames_ > 0 && --smoke_frames_ == 0) {
			// (Stage 251) and a refusal the lab catches (a bench that is not JSON): where exceptions are not caught (a
			// web build's), the game ends here, with no line
			cg_lab *refused = cg_lab_open("{");
			const godot::String caught = refused == nullptr ? godot::String::utf8(cg_last_error()) : godot::String("opened");
			if (refused != nullptr) {
				cg_lab_close(refused);
			}
			godot::UtilityFunctions::print("ChemLab: smoke: ", godot::String::utf8(cg_build_name()), " opened ", bench_path_, ", 30 frames made; the optical pass ",
					optics_opened_ ? godot::String("opened") : "off (" + optics_why_ + ")", "; a bad bench refused: ", caught.left(80));
			if (!optics_opened_) {
				quit_game(); // (Stage 1985: as a player's close ends it)
			} else {
				get_tree()->quit();
			}
			return;
		}
		// a picture the play asks for (Stage 42): taken once the frame is painted, into LAB_SHOTS (or user://)
		for (std::pair<godot::String, int> &asked : shots_asked_) {
			--asked.second;
		}
		if (!shots_asked_.empty() && shots_asked_.front().second <= 0 && get_viewport() != nullptr) {
			shot_ = shots_asked_.front().first;
			shots_asked_.pop_front();
			const godot::String dir = godot::OS::get_singleton()->has_environment("LAB_SHOTS") ? godot::OS::get_singleton()->get_environment("LAB_SHOTS") : godot::String("user://");
			const godot::Ref<godot::Image> image = get_viewport()->get_texture()->get_image();
			if (image.is_valid()) {
				image->save_png(dir.path_join(shot_ + ".png"));
				godot::UtilityFunctions::print("play: ", shot_, ".png");
				if (compute_.ready() && flat_visible_) {
					// (Stage 330) a picture taken while the view moves shows no more black than the last at rest: no part
					// of the screen goes black for want of what it showed (the panels' clear pixels; the room past the anchor)
					const godot::Ref<godot::Image> rgba = image->duplicate();
					rgba->convert(godot::Image::FORMAT_RGBA8);
					const godot::PackedByteArray px = rgba->get_data();
					int64_t black = 0;
					for (int64_t i = 0; i + 3 < px.size(); i += 4) {
						black += px[i] == 0 && px[i + 1] == 0 && px[i + 2] == 0 ? 1 : 0;
					}
					const int64_t slack = px.size() / 4 / 1000; // (a thousandth of the screen: a resampled edge's)
					// (Stage 331) whose view moves: the side screens' passes while they are shown (the lab's own pass
					// runs no frame then, its flag as it was left), else the lab's
					const bool moving = side_shown_ ? side_anchored_[0] || side_anchored_[1] : anchored_;
					if (!moving) {
						shot_black_ = black;
						godot::UtilityFunctions::print("play: black ", shot_, ": ", black, " pixels, at rest");
					} else {
						// (Stage 331) with no picture at rest before it there is nothing to hold it to: said, so a play meant to
						// hold it shows its mistake (a picture is taken three frames after its step, in the next one: a still step
						// after a picture at rest keeps that picture at rest)
						const bool unheld = shot_black_ < 0;
						const bool more = !unheld && black > shot_black_ + slack;
						shots_black_ += more ? 1 : 0;
						godot::UtilityFunctions::print("play: black ", shot_, ": ", black, " pixels, the view moving (at rest before: ", shot_black_, ")", more ? " MORE" : "",
								unheld ? " UNHELD: no picture at rest before it" : "");
						if (more) {
							godot::UtilityFunctions::push_error("play: ", shot_, ": the moving view shows black where the view at rest did not (Stage 330)");
						}
					}
				}
				if (compute_.ready() && !side_shown_) {
					// (Stage 517) and no settled pixel of the GPU's shows less than no light (O45): what no gate sees, none
					// having a GPU (a kept beam read from the place beside its own)
					godot::PackedByteArray history, estimate;
					compute_.pixels_held(history, estimate);
					if (history.size() > 0 && history.size() == estimate.size() && cg_optics_light(reinterpret_cast<const float *>(history.ptr()), reinterpret_cast<const float *>(estimate.ptr()), history.size() / 16) != CG_OK) {
						shots_black_ += 1;
						godot::UtilityFunctions::push_error("play: ", shot_, ": ", cg_last_error());
					}
				}
				// (Stage 77) with LAB_SHOT_PARITY, the picture was taken without what the screen draws flat: the GPU's
				// pass held to the truth's (O4), as the screenshots' are
				if (!flat_visible_) {
					image->convert(godot::Image::FORMAT_RGBA8);
					const godot::PackedInt32Array parity = optics_parity(image->get_data());
					if (parity.size() == 5) {
						godot::UtilityFunctions::print("play: O4 ", shot_, ": ", parity[0], " pixels in bodies, the largest difference ", parity[1], " on the eye metric (at ", parity[3], ", ",
								parity[4], "), ", parity[2], " visible; at the exposure ", compute_.exposure()); // (Stage 90)
					}
					set_flat_visible(true);
				}
			}
		}
		const char *shot = cg_ui_play_shot(ui_);
		if (shot != nullptr && shot[0] != '\0') {
			shots_asked_.emplace_back(godot::String::utf8(shot), 3);
			if (godot::OS::get_singleton()->has_environment("LAB_SHOT_PARITY")) {
				set_flat_visible(false); // (painted without it for the two frames before the picture)
			}
		}
		show_sides(); // (Stage 250)
		if (compute_.ready() && !side_shown_) {
			godot::RenderingServer::get_singleton()->call_on_render_thread(callable_mp(this, &ChemLab::optics_frame));
		}
		if (side_shown_ && side_compute_[0] && side_compute_[0]->ready()) { // (Stage 255)
			godot::RenderingServer::get_singleton()->call_on_render_thread(callable_mp(this, &ChemLab::side_optics_frame));
		}
		queue_redraw();
		overlay_->queue_redraw();
	}
}

void ChemLab::_input(const godot::Ref<godot::InputEvent> &event) {
	if (ui_ == nullptr) {
		return;
	}
	if (replay_ != nullptr) {
		// (Stage 200) a replay's screen takes what was recorded: the host's pointer is its bar's alone
		const godot::Ref<godot::InputEventMouseButton> pressed = event;
		const godot::Ref<godot::InputEventMouse> mouse = event;
		if (pressed.is_valid() && pressed->get_button_index() == godot::MOUSE_BUTTON_LEFT) {
			down_ = pressed->is_pressed();
		}
		if (mouse.is_valid()) {
			const godot::Vector2 at = get_global_transform_with_canvas().affine_inverse().xform(mouse->get_position());
			cg_replay_pointer(replay_, at.x, at.y, down_ ? CG_POINTER_DOWN : 0);
		}
		return;
	}
	const godot::Ref<godot::InputEventMouseButton> button = event;
	// the view of the room (Stage 42): the wheel zooms about the pointer, a pinch zooms, two fingers or the middle
	// button held move it
	if (button.is_valid() && (button->get_button_index() == godot::MOUSE_BUTTON_WHEEL_UP || button->get_button_index() == godot::MOUSE_BUTTON_WHEEL_DOWN)) {
		if (button->is_pressed()) {
			const godot::Vector2 at = get_global_transform_with_canvas().affine_inverse().xform(button->get_position());
			const float notches = std::max(button->get_factor(), 1.0f);
			cg_ui_zoom(ui_, at.x, at.y, std::pow(button->get_button_index() == godot::MOUSE_BUTTON_WHEEL_UP ? 1.25f : 0.8f, notches));
		}
		return;
	}
	if (button.is_valid() && button->get_button_index() == godot::MOUSE_BUTTON_MIDDLE) {
		panning_ = button->is_pressed();
		return;
	}
	const godot::Ref<godot::InputEventMagnifyGesture> pinch = event;
	if (pinch.is_valid()) {
		const godot::Vector2 at = get_global_transform_with_canvas().affine_inverse().xform(pinch->get_position());
		cg_ui_zoom(ui_, at.x, at.y, static_cast<float>(pinch->get_factor()));
		return;
	}
	const godot::Ref<godot::InputEventPanGesture> pan = event;
	if (pan.is_valid()) {
		const godot::Vector2 by = pan->get_delta() * -PAN_PIXELS;
		cg_ui_pan(ui_, by.x, by.y);
		return;
	}
	if (button.is_valid() && (button->get_button_index() == godot::MOUSE_BUTTON_LEFT || button->get_button_index() == godot::MOUSE_BUTTON_RIGHT)) {
		down_ = button->is_pressed();
		const bool right = button->get_button_index() == godot::MOUSE_BUTTON_RIGHT; // the full menu (Stage 27)
		const godot::Vector2 at = get_global_transform_with_canvas().affine_inverse().xform(button->get_position());
		cg_ui_pointer(ui_, at.x, at.y, state_of(button.ptr()) | (right ? CG_POINTER_RIGHT : 0));
		return;
	}
	// keys for the screen's focused field (GAME_SPEC §13.3)
	const godot::Ref<godot::InputEventKey> key = event;
	if (key.is_valid() && key->is_pressed()) {
		const godot::Key code = key->get_keycode();
		if (((key->is_ctrl_pressed() || key->is_meta_pressed()) && (code == godot::KEY_0 || code == godot::KEY_KP_0)) || code == godot::KEY_HOME) {
			cg_ui_key(ui_, CG_KEY_VIEW, 0); // the whole room again (Stage 42)
		} else if ((key->is_ctrl_pressed() || key->is_meta_pressed()) && code == godot::KEY_Z) {
			cg_ui_key(ui_, CG_KEY_UNDO, 0); // (Stage 34: what was last put in the trash comes back)
		} else if ((key->is_ctrl_pressed() || key->is_meta_pressed()) && !key->is_alt_pressed() && code == godot::KEY_V) {
			if (!key->is_echo()) { // (Stage 1861: the clipboard, into the field being typed in; once a press)
				godot::DisplayServer *screen = godot::DisplayServer::get_singleton();
				cg_ui_paste(ui_, screen->has_feature(godot::DisplayServer::FEATURE_CLIPBOARD) ? screen->clipboard_get().utf8().get_data() : "");
			}
		} else if (code == godot::KEY_F5) {
			if (!key->is_echo()) {
				cg_ui_key(ui_, CG_KEY_REPORT, 0); // (Stage 1870: the situation, for a report)
			}
		} else if (code == godot::KEY_F3 || code == godot::KEY_F4) {
			cg_ui_key(ui_, code == godot::KEY_F3 ? CG_KEY_FRAME_LOG : CG_KEY_FRAME_LOG_SAVE, 0); // (Stage 1653: the frame-time overlay, its file)
		} else if (code == godot::KEY_TAB) {
			cg_ui_key(ui_, key->is_shift_pressed() ? CG_KEY_BACKTAB : CG_KEY_TAB, 0); // (Stage 262: the keyboard's focus)
		} else if (code == godot::KEY_UP || code == godot::KEY_DOWN || code == godot::KEY_LEFT || code == godot::KEY_RIGHT) {
			cg_ui_key(ui_, code == godot::KEY_UP ? CG_KEY_UP : code == godot::KEY_DOWN ? CG_KEY_DOWN : code == godot::KEY_LEFT ? CG_KEY_LEFT : CG_KEY_RIGHT, 0);
		} else if (code == godot::KEY_MENU || ((code == godot::KEY_ENTER || code == godot::KEY_KP_ENTER) && key->is_shift_pressed())) {
			cg_ui_key(ui_, CG_KEY_MENU, 0); // (an item's menu: a right-click at the focus)
		} else if (code == godot::KEY_BACKSPACE || code == godot::KEY_DELETE) {
			cg_ui_key(ui_, CG_KEY_BACKSPACE, 0);
		} else if (code == godot::KEY_ENTER || code == godot::KEY_KP_ENTER) {
			cg_ui_key(ui_, CG_KEY_ENTER, 0);
		} else if (code == godot::KEY_ESCAPE) {
			cg_ui_key(ui_, CG_KEY_ESCAPE, 0);
		} else if (key->get_unicode() > 0) {
			cg_ui_key(ui_, CG_KEY_TEXT, static_cast<uint32_t>(key->get_unicode()));
		}
		return;
	}
	const godot::Ref<godot::InputEventMouseMotion> motion = event;
	if (motion.is_valid() && panning_) {
		const godot::Vector2 by = motion->get_relative() * get_global_transform_with_canvas().affine_inverse().get_scale();
		cg_ui_pan(ui_, by.x, by.y);
	}
	if (motion.is_valid()) {
		const godot::Vector2 at = get_global_transform_with_canvas().affine_inverse().xform(motion->get_position());
		cg_ui_pointer(ui_, at.x, at.y, state_of(motion.ptr()));
	}
}

// (Stage 1797, docs/TDD_1797_ASLEEP_IS_AWAY.md) whether this game sleeps, for the tools of the Mac it is made on (tools/playing.py):
// a file by its pid in the folder LAB_ASLEEP_DIR names (make run), there while it sleeps. Without the name: nothing
void ChemLab::say_asleep(bool asleep) {
	godot::OS *os = godot::OS::get_singleton();
	const godot::String folder = os->get_environment("LAB_ASLEEP_DIR");
	if (folder.is_empty()) {
		return;
	}
	const godot::String path = folder.path_join(godot::String::num_int64(os->get_process_id()));
	if (!asleep) {
		if (godot::FileAccess::file_exists(path)) {
			godot::DirAccess::remove_absolute(path);
		}
		return;
	}
	godot::DirAccess::make_dir_recursive_absolute(folder);
	const godot::Ref<godot::FileAccess> file = godot::FileAccess::open(path, godot::FileAccess::WRITE);
	if (file.is_valid()) {
		file->store_line("asleep");
	}
}

// (Stage 1079, GAME_SPEC §13.23) the screen asleep: the loop rests (low-processor mode: a frame drawn only where
// something changed, which nothing does; input still taken at once, within REST_USEC), nothing made. A minimised window
// puts it to sleep, and shown again wakes it. True while it rests
bool ChemLab::rest() {
	godot::DisplayServer *ds = godot::DisplayServer::get_singleton();
	// (a headless run's display has no window to see: it says minimised and not drawn, and is neither). (Stage 1193) the
	// window's raw facts to the screen, which decides (Ui::window): its mode, and whether it can be drawn (macOS's Cmd+H
	// leaves the mode as it was and only stops it being drawn)
	const bool seen = ds != nullptr && ds->get_name() != "headless";
	const bool mode_minimised = seen && ds->window_get_mode() == godot::DisplayServer::WINDOW_MODE_MINIMIZED;
	const bool drawn = !seen || ds->window_can_draw();
	minimised_ = mode_minimised || !drawn; // (the probe's line)
	cg_ui_window(ui_, mode_minimised ? 1 : 0, drawn ? 1 : 0);
	const bool asleep = cg_ui_asleep(ui_) != 0;
	if (asleep != resting_) {
		resting_ = asleep;
		say_asleep(asleep);
		godot::OS *os = godot::OS::get_singleton();
		if (asleep) {
			low_processor_was_ = os->is_in_low_processor_usage_mode();
			rest_usec_was_ = os->get_low_processor_usage_mode_sleep_usec();
			os->set_low_processor_usage_mode(true);
			os->set_low_processor_usage_mode_sleep_usec(REST_USEC);
			rest_quiet_ = false;
		} else {
			os->set_low_processor_usage_mode(low_processor_was_);
			os->set_low_processor_usage_mode_sleep_usec(rest_usec_was_);
			last_usec_ = 0; // (the time asleep is no frame's)
		}
	}
	return asleep;
}

// (Stage 1079) `-- --sleep-probe`: 15 s awake, then asleep (as Z does) until 35 s, then a key; each phase said
void ChemLab::sleep_probe(uint64_t now) {
	const uint64_t frames = godot::Engine::get_singleton()->get_frames_drawn();
	const auto say = [&](const char *what, double ms) {
		std::printf("SLEEP %s %.3f s %llu frames %.1f ms\n", what, static_cast<double>(now - probe_usec_) / 1e6, static_cast<unsigned long long>(frames - probe_frames_), ms);
		std::fflush(stdout);
		probe_usec_ = now;
		probe_frames_ = frames;
	};
	if (probe_ == 0) {
		probe_ = 1;
		probe_usec_ = now;
		probe_frames_ = frames;
		std::printf("SLEEP begin\n");
		std::fflush(stdout);
	} else if (probe_ == 1 && now - probe_usec_ >= 15'000'000) {
		say("awake", 0.0);
		cg_ui_sleep(ui_, 1);
		probe_ = 2;
	} else if (probe_ == 2 && resting_) {
		say("dozed", 0.0);
		probe_ = 3;
	} else if (probe_ == 3 && now - probe_usec_ >= 20'000'000) {
		say("asleep", 0.0);
		godot::Ref<godot::InputEventKey> key;
		key.instantiate();
		key->set_keycode(godot::KEY_A);
		key->set_unicode('a');
		key->set_pressed(true);
		godot::Input::get_singleton()->parse_input_event(key);
		probe_ = 4;
	} else if (probe_ == 4 && !resting_ && cg_ui_asleep(ui_) == 0) {
		say("woke", static_cast<double>(now - probe_usec_) / 1000.0);
		probe_ = 5;
	} else if (probe_ == 5 && now - probe_usec_ >= 5'000'000) {
		say("after", 0.0);
		probe_ = -1;
		get_tree()->quit();
	}
}

// (Stage 1193) `-- --minimise-probe`: 5 s awake, the window minimised (as the yellow button and Cmd+M do), 6 s so,
// shown again, 4 s more; every half second a line of what the host sees (the window's mode, whether it took it as
// minimised, the screen asleep, the question standing, frames drawn); then a quit
void ChemLab::minimise_probe(uint64_t now) {
	godot::DisplayServer *ds = godot::DisplayServer::get_singleton();
	if (mini_probe_ == 0) {
		mini_probe_ = 1;
		mini_usec_ = now;
		std::printf("MINI begin %s\n", ds->get_name().utf8().get_data());
		std::fflush(stdout);
	}
	const double s = static_cast<double>(now - mini_usec_) / 1e6;
	if (now - mini_said_ >= 500'000) {
		mini_said_ = now;
		std::printf("MINI %.1f s mode %d draws %d focused %d minimised %d asleep %d asking %d frames %llu\n", s, static_cast<int>(ds->window_get_mode()),
			ds->window_can_draw() ? 1 : 0, ds->window_is_focused() ? 1 : 0, minimised_ ? 1 : 0, cg_ui_asleep(ui_), cg_ui_asking_minimised(ui_),
			static_cast<unsigned long long>(godot::Engine::get_singleton()->get_frames_drawn()));
		std::fflush(stdout);
	}
	const bool watch = godot::OS::get_singleton()->get_cmdline_user_args().has("--watch"); // (another hides and shows it)
	if (watch && mini_probe_ == 1) {
		mini_probe_ = 3; // (watched to 24 s)
	} else if (mini_probe_ == 1 && s >= 5.0) {
		std::printf("MINI minimise\n");
		ds->window_set_mode(godot::DisplayServer::WINDOW_MODE_MINIMIZED);
		mini_probe_ = 2;
	} else if (mini_probe_ == 2 && s >= 11.0) {
		std::printf("MINI show\n");
		ds->window_set_mode(godot::DisplayServer::WINDOW_MODE_WINDOWED);
		mini_probe_ = 3;
	} else if (mini_probe_ == 3 && s >= (watch ? 24.0 : 15.0)) {
		const godot::String shot = godot::OS::get_singleton()->get_environment("MINI_SHOT"); // (the window as shown again)
		if (!shot.is_empty()) {
			get_viewport()->get_texture()->get_image()->save_png(shot);
		}
		std::printf("MINI end asking %d\n", cg_ui_asking_minimised(ui_));
		std::fflush(stdout);
		mini_probe_ = -1;
		get_tree()->quit();
	}
}

// the button, and the keys held with it (§13.1)
int32_t ChemLab::state_of(const godot::InputEventWithModifiers *event) const {
	return (down_ ? CG_POINTER_DOWN : 0) | (event->is_shift_pressed() ? CG_POINTER_SHIFT : 0) | (event->is_ctrl_pressed() ? CG_POINTER_CTRL : 0) |
			(event->is_meta_pressed() ? CG_POINTER_META : 0);
}

void ChemLab::pointer(double x, double y, bool down, int mods) {
	if (replay_ != nullptr) {
		down_ = down;
		cg_replay_pointer(replay_, static_cast<float>(x), static_cast<float>(y), down ? CG_POINTER_DOWN : 0);
		return;
	}
	if (ui_ != nullptr) {
		down_ = down;
		cg_ui_pointer(ui_, static_cast<float>(x), static_cast<float>(y), (down ? CG_POINTER_DOWN : 0) | mods);
	}
}

// (Stage 822) what stopped the lab on an invariant, in Godot's log (user://logs/) once: its id, step, tick, cell, vessel
// and the readout's message, as the game gives them (cg_ui_failure)
void ChemLab::log_failure() {
	const char *f = cg_ui_failure(ui_);
	if (f == nullptr || failure_logged_ == f) {
		return;
	}
	failure_logged_ = f;
	if (f[0] != '\0') {
		godot::UtilityFunctions::push_error("ChemLab: the lab stopped on an invariant: ", godot::String::utf8(f));
	}
}

// the debug panel's export (§13.6): the lab's save, in user://saves/, named by the time
void ChemLab::keep_export() {
	const char *save = cg_ui_take_export(ui_);
	if (save == nullptr || save[0] == '\0') {
		return;
	}
	godot::DirAccess::make_dir_recursive_absolute("user://saves");
	const godot::String path = "user://saves/lab-" + godot::String::num_int64(static_cast<int64_t>(godot::Time::get_singleton()->get_unix_time_from_system() * 1000.0)) + ".json";
	const godot::Ref<godot::FileAccess> file = godot::FileAccess::open(path, godot::FileAccess::WRITE);
	if (file.is_null()) {
		godot::UtilityFunctions::push_error("ChemLab: the export could not be written to ", path);
		return;
	}
	file->store_string(godot::String::utf8(save));
	file->close();
	exported_ = path;
	godot::UtilityFunctions::print("ChemLab: the lab's save exported to ", godot::ProjectSettings::get_singleton()->globalize_path(path));
}

godot::String ChemLab::exported() const {
	return exported_;
}

// a name of the date and time, to the millisecond (two in a second are two names)
static godot::String time_stamp() {
	const int64_t ms = static_cast<int64_t>(godot::Time::get_singleton()->get_unix_time_from_system() * 1000.0) % 1000;
	return godot::Time::get_singleton()->get_datetime_string_from_system(false, false).replace(":", "-").replace("T", "_") + "." + godot::String::num_int64(ms).pad_zeros(3);
}

// (Stage 1870, GAME_SPEC §13.9 "A report") the situation as the player asked for it, in <reports>/<date>_<time>/: lab.json (the lab and
// the screen's work, opened again as a resume point is), screen.png (the last frame drawn), journal.jsonl (what was done so far, as far
// as a journal is written), about.txt. The last REPORTS_KEPT folders stay; of an older one the files written here go, nothing else
void ChemLab::keep_report() {
	const char *asked = cg_ui_take_report(ui_);
	if (asked == nullptr || asked[0] == '\0') {
		return;
	}
	static const char *const FILES[] = { "lab.json", "screen.png", "journal.jsonl", "about.txt" };
	constexpr int64_t REPORTS_KEPT = 10;
	const godot::String state = godot::String::utf8(asked); // (borrowed until the next call)
	const godot::String folder = reports_folder_.path_join(time_stamp());
	godot::DirAccess::make_dir_recursive_absolute(folder);
	const auto write = [&](const char *name, const godot::String &text) {
		const godot::Ref<godot::FileAccess> file = godot::FileAccess::open(folder.path_join(name), godot::FileAccess::WRITE);
		return file.is_valid() && file->store_string(text);
	};
	if (!write(FILES[0], state)) {
		cg_ui_report_written(ui_, "", ("no file could be written in " + godot::ProjectSettings::get_singleton()->globalize_path(reports_folder_)).utf8().get_data());
		return;
	}
	godot::String lacks;
	godot::Ref<godot::Image> picture;
	if (godot::DisplayServer::get_singleton()->get_name() != "headless" && get_viewport() != nullptr) {
		picture = get_viewport()->get_texture()->get_image();
	}
	if (picture.is_null() || picture->save_png(folder.path_join(FILES[1])) != godot::OK) {
		lacks += "no picture could be taken\n";
	}
	keep_journal(); // (up to this frame)
	if (journal_.is_valid()) {
		journal_->flush();
	}
	if (journal_path_.is_empty() || godot::DirAccess::copy_absolute(journal_path_, folder.path_join(FILES[2])) != godot::OK) {
		lacks += "no journal is written by this game\n";
	}
	write(FILES[3], godot::String::utf8(cg_build_name()) + "\nbench: " + bench_path_ + "\n" + godot::OS::get_singleton()->get_name() + "\n" + lacks);
	godot::PackedStringArray all;
	for (const godot::String &name : godot::DirAccess::get_directories_at(reports_folder_)) {
		if (godot::FileAccess::file_exists(reports_folder_.path_join(name).path_join(FILES[3]))) { // (else it is not one of these: neither counted nor touched)
			all.push_back(name);
		}
	}
	all.sort(); // (their names are their times)
	for (int64_t k = 0; k + REPORTS_KEPT < all.size(); ++k) {
		const godot::String old = reports_folder_.path_join(all[k]);
		for (const char *name : FILES) {
			if (godot::FileAccess::file_exists(old.path_join(name))) {
				godot::DirAccess::remove_absolute(old.path_join(name));
			}
		}
		if (godot::DirAccess::get_files_at(old).is_empty() && godot::DirAccess::get_directories_at(old).is_empty()) {
			godot::DirAccess::remove_absolute(old);
		}
	}
	const godot::String where = godot::ProjectSettings::get_singleton()->globalize_path(folder);
	cg_ui_report_written(ui_, where.utf8().get_data(), "");
	godot::UtilityFunctions::print("ChemLab: the situation saved to ", where);
}

// (Stage 1653, docs/TDD_1653_FRAME_LOG.md) the frame log's file: <cache>/chem-game-v2/frame_log/<stamp>.json (the platform's
// cache folder: ~/Library/Caches on a Mac), named once a launch; each frame given to the screen with the window's size, the
// display's scale and the load average (read once a second; unknown where the platform has none)
void ChemLab::open_frame_log() {
	const godot::String dir = godot::OS::get_singleton()->get_cache_dir().path_join("chem-game-v2").path_join("frame_log");
	cg_ui_frame_log_dir(ui_, dir.utf8().get_data(), time_stamp().utf8().get_data());
}

void ChemLab::note_frame(uint64_t now_usec, double frame_ms) {
	godot::DisplayServer *ds = godot::DisplayServer::get_singleton();
	if (ds == nullptr || ui_ == nullptr) {
		return;
	}
	if (load_usec_ == 0 || now_usec - load_usec_ >= 1'000'000) {
#if defined(_WIN32)
		load_ = -1.0; // (not known there)
#else
		double l[1];
		load_ = ::getloadavg(l, 1) == 1 ? l[0] : -1.0;
#endif
		load_usec_ = now_usec;
	}
	// this process's CPU seconds, all threads (std::clock is that where the platform keeps it so; Windows: not known)
#if defined(_WIN32)
	const double cpu_s = -1.0;
#else
	const double cpu_s = static_cast<double>(std::clock()) / static_cast<double>(CLOCKS_PER_SEC);
#endif
	const godot::Vector2i size = ds->window_get_size();
	cg_ui_frame_note(ui_, frame_ms, size.x, size.y, ds->screen_get_scale(), load_, cpu_s);
}

// (Stage 205) the platform's own dialogs, where it has them (none headless) and they are wanted
bool ChemLab::dialogs_here() const {
	godot::DisplayServer *ds = godot::DisplayServer::get_singleton();
	return dialogs_ && ds != nullptr && ds->has_feature(godot::DisplayServer::FEATURE_NATIVE_DIALOG_FILE);
}

// (Stage 205) the export panel's formats and the folder last saved to, as the player left them; (Stage 238) the
// whole of the player's settings, chem-settings/1, the screen's to check and hold (a file before 238: its formats)
void ChemLab::read_settings() {
	if (settings_path_.is_empty() || ui_ == nullptr || !godot::FileAccess::file_exists(settings_path_)) {
		apply_settings();
		return;
	}
	const godot::String text = godot::FileAccess::get_file_as_string(settings_path_);
	const godot::Variant parsed = godot::JSON::parse_string(text);
	if (parsed.get_type() != godot::Variant::DICTIONARY) {
		apply_settings();
		return;
	}
	const godot::Dictionary d = parsed;
	if (d.get("format", "") == godot::String("chem-settings/1")) {
		if (cg_ui_set_settings(ui_, text.utf8().get_data()) != CG_OK) {
			godot::UtilityFunctions::push_warning("ChemLab: the settings ", settings_path_, ": ", godot::String::utf8(cg_last_error()));
		}
	} else if (d.has("export_formats_off")) { // (Stage 206: what the player turned off, so a format added since is on)
		const godot::PackedStringArray off = godot::String(d["export_formats_off"]).split(",", false);
		godot::String on;
		for (const godot::String &name : godot::String::utf8(cg_ui_export_format_names(ui_)).split(",", false)) {
			if (!off.has(name)) {
				on += (on.is_empty() ? godot::String() : godot::String(",")) + name;
			}
		}
		cg_ui_set_export_formats(ui_, on.utf8().get_data());
	}
	if (d.has("folder")) {
		last_folder_ = d["folder"];
	}
	apply_settings();
}

void ChemLab::keep_settings() {
	cg_ui *lab = main_ui_ != nullptr ? main_ui_ : ui_;
	if (settings_path_.is_empty() || lab == nullptr) {
		return;
	}
	const godot::Variant parsed = godot::JSON::parse_string(godot::String::utf8(cg_ui_settings(lab)));
	if (parsed.get_type() != godot::Variant::DICTIONARY) {
		return;
	}
	godot::Dictionary d = parsed;
	d["folder"] = last_folder_;
	const godot::Ref<godot::FileAccess> file = godot::FileAccess::open(settings_path_, godot::FileAccess::WRITE);
	if (file.is_valid()) {
		file->store_string(godot::JSON::stringify(d, "\t"));
	}
}

// (Stage 238) what of the settings is the host's: the lab's steps on a thread (with a second core, LAB_THREADED not 0),
// the frame's governor (LAB_GOVERNOR=0 still off), the journal's question at the close
void ChemLab::apply_settings() {
	cg_ui *lab = main_ui_ != nullptr ? main_ui_ : ui_;
	if (lab == nullptr) {
		return;
	}
	const godot::Variant parsed = godot::JSON::parse_string(godot::String::utf8(cg_ui_settings(lab)));
	if (parsed.get_type() == godot::Variant::DICTIONARY) {
		const godot::Dictionary d = parsed;
		pref_threaded_ = d.get("threaded", true);
		pref_governor_ = d.get("governor", true);
		pref_journals_ = d.get("journals", "ask");
	}
	godot::OS *os = godot::OS::get_singleton();
	threaded_ = pref_threaded_ && os->get_processor_count() > 1 && os->get_environment("LAB_THREADED") != "0";
	if (ui_ != nullptr && replay_ == nullptr) {
		cg_ui_set_threaded(ui_, threaded_ ? 1 : 0, thread_most());
	}
	if (optics_opened_ && ui_ != nullptr) {
		const char *governed = std::getenv("LAB_GOVERNOR");
		const bool off = !pref_governor_ || (governed != nullptr && std::string(governed) == "0");
		cg_ui_set_governor(ui_, off ? 0.0 : 1000.0 / 120.0, compute_.ray_ceiling());
	}
}

// (Stage 145, GAME_SPEC §13.9) the notebook's export: the set the panel chose (Stage 205), written where the player says
// (a folder asked of the platform's dialog), else in a folder of its own named by the time
void ChemLab::keep_exports() {
	cg_exports set{};
	set.size = sizeof set;
	if (cg_ui_take_exports(ui_, &set) != CG_OK || set.count == 0) {
		return;
	}
	to_write_.clear();
	for (int32_t i = 0; i < set.count; ++i) {
		godot::PackedByteArray bytes;
		bytes.resize(set.files[i].text_size);
		std::memcpy(bytes.ptrw(), set.files[i].text, static_cast<size_t>(set.files[i].text_size));
		to_write_.emplace_back(godot::String::utf8(set.files[i].name), bytes);
	}
	keep_settings(); // (the formats as they were saved)
	if (dialogs_here()) {
		godot::DisplayServer::get_singleton()->file_dialog_show("Save the exports in a folder", last_folder_, "", false, godot::DisplayServer::FILE_DIALOG_MODE_OPEN_DIR, godot::PackedStringArray(),
				callable_mp(this, &ChemLab::export_folder_chosen));
		return;
	}
	write_exports("user://exports/" + time_stamp());
}

void ChemLab::export_folder_chosen(bool ok, const godot::PackedStringArray &paths, int64_t /*filter*/) {
	if (!ok || paths.is_empty()) {
		to_write_.clear(); // (cancelled: nothing written)
		return;
	}
	last_folder_ = paths[0];
	keep_settings();
	write_exports(paths[0]);
}

void ChemLab::write_exports(const godot::String &folder) {
	godot::DirAccess::make_dir_recursive_absolute(folder);
	for (const auto &[name, bytes] : to_write_) {
		const godot::String path = folder.path_join(name);
		const godot::Ref<godot::FileAccess> file = godot::FileAccess::open(path, godot::FileAccess::WRITE);
		if (file.is_null()) {
			godot::UtilityFunctions::push_error("ChemLab: the export could not be written to ", path);
			to_write_.clear();
			return;
		}
		file->store_buffer(bytes); // as it is, byte for byte (its byte-order mark kept)
		file->close();
	}
	exports_folder_ = folder;
	godot::UtilityFunctions::print("ChemLab: ", static_cast<int64_t>(to_write_.size()), " files exported to ", godot::ProjectSettings::get_singleton()->globalize_path(folder));
	to_write_.clear();
}

// (Stage 220, GAME_SPEC §13.11) what the author mode's "keep" made: each file written under user://authored/ by its
// name there (the catalogue, and the bench in its own folder)
void ChemLab::keep_authored() {
	cg_exports set{};
	set.size = sizeof set;
	if (ui_ == nullptr || cg_ui_take_authored(ui_, &set) != CG_OK || set.count == 0 || authored_folder_.is_empty()) {
		return;
	}
	for (int32_t i = 0; i < set.count; ++i) {
		const godot::String path = authored_folder_.path_join(godot::String::utf8(set.files[i].name));
		godot::DirAccess::make_dir_recursive_absolute(path.get_base_dir());
		const godot::Ref<godot::FileAccess> file = godot::FileAccess::open(path, godot::FileAccess::WRITE);
		if (file.is_null()) {
			godot::UtilityFunctions::push_error("ChemLab: the authored bench could not be written to ", path);
			return;
		}
		godot::PackedByteArray bytes;
		bytes.resize(set.files[i].text_size);
		std::memcpy(bytes.ptrw(), set.files[i].text, static_cast<size_t>(set.files[i].text_size));
		file->store_buffer(bytes);
		file->close();
	}
	godot::UtilityFunctions::print("ChemLab: kept in ", godot::ProjectSettings::get_singleton()->globalize_path(authored_folder_));
}

// (Stage 245, GAME_SPEC §13.15) each pack in user://packs/, given to the screen by its file's name (a refused one warned)
void ChemLab::read_packs() {
	if (packs_folder_.is_empty() || !godot::DirAccess::dir_exists_absolute(packs_folder_)) {
		return; // (no folder yet: no packs, and no engine error)
	}
	const godot::PackedStringArray files = godot::DirAccess::get_files_at(packs_folder_);
	for (int64_t i = 0; i < files.size(); ++i) {
		if (files[i].get_extension().to_lower() == "zip") {
			import_pack(packs_folder_.path_join(files[i]));
		}
	}
}

// a pack's file given to the screen under its name; listed, true
bool ChemLab::import_pack(const godot::String &path) {
	const godot::PackedByteArray bytes = godot::FileAccess::get_file_as_bytes(path);
	const godot::CharString name = path.get_file().get_basename().utf8();
	if (cg_ui_pack(ui_, name.get_data(), reinterpret_cast<const char *>(bytes.ptr()), bytes.size()) != CG_OK) {
		godot::UtilityFunctions::push_warning("ChemLab: the pack ", path, ": ", godot::String::utf8(cg_last_error()));
		return false;
	}
	return true;
}

// what "make a pack" made, written under user://packs/; "import a pack" asked: the platform's file dialog
void ChemLab::keep_packs() {
	cg_exports set{};
	set.size = sizeof set;
	if (ui_ != nullptr && cg_ui_take_packs(ui_, &set) == CG_OK && set.count > 0) {
		godot::DirAccess::make_dir_recursive_absolute(packs_folder_);
		for (int32_t i = 0; i < set.count; ++i) {
			const godot::String path = packs_folder_.path_join(godot::String::utf8(set.files[i].name));
			const godot::Ref<godot::FileAccess> file = godot::FileAccess::open(path, godot::FileAccess::WRITE);
			if (file.is_null()) {
				godot::UtilityFunctions::push_error("ChemLab: the pack could not be written to ", path);
				continue;
			}
			godot::PackedByteArray bytes;
			bytes.resize(set.files[i].text_size);
			std::memcpy(bytes.ptrw(), set.files[i].text, static_cast<size_t>(set.files[i].text_size));
			file->store_buffer(bytes);
			file->close();
			godot::UtilityFunctions::print("ChemLab: a pack made: ", godot::ProjectSettings::get_singleton()->globalize_path(path));
		}
	}
	if (ui_ == nullptr || cg_ui_take_import_asked(ui_) == 0) {
		return;
	}
	if (!dialogs_here()) {
		godot::UtilityFunctions::push_warning("ChemLab: no file dialog here: put the pack's zip in ", godot::ProjectSettings::get_singleton()->globalize_path(packs_folder_));
		return;
	}
	godot::PackedStringArray filters;
	filters.push_back("*.zip ; level packs");
	godot::DisplayServer::get_singleton()->file_dialog_show("Import a level pack", last_folder_, "", false, godot::DisplayServer::FILE_DIALOG_MODE_OPEN_FILE, filters,
			callable_mp(this, &ChemLab::pack_chosen));
}

// the file dialog's answer: the zip given to the screen, and once listed copied into user://packs/
void ChemLab::pack_chosen(bool status, const godot::PackedStringArray &paths, int64_t) {
	if (!status || paths.is_empty() || ui_ == nullptr) {
		return;
	}
	const godot::String path = paths[0];
	if (!import_pack(path)) {
		return; // (the screen says why)
	}
	godot::DirAccess::make_dir_recursive_absolute(packs_folder_);
	const godot::String into = packs_folder_.path_join(path.get_file());
	if (godot::DirAccess::copy_absolute(path, into) != godot::OK) {
		godot::UtilityFunctions::push_error("ChemLab: the pack could not be copied to ", into);
	}
}

godot::String ChemLab::exports_folder() const {
	return exports_folder_;
}

// (Stage 715, GAME_SPEC §13.22) what the generator will take, made by the game and pushed as it is
bool ChemLab::play_sound() {
	if (ui_ == nullptr || sound_playback_.is_null() || sound_rate_ <= 0) {
		return true;
	}
	const int32_t n = sound_playback_->get_frames_available();
	if (n <= 0) {
		return false;
	}
	sound_frames_.resize(2 * static_cast<size_t>(n));
	if (cg_ui_sound(ui_, sound_frames_.data(), n, sound_rate_) != 0) {
		return true;
	}
	const bool silent = std::all_of(sound_frames_.begin(), sound_frames_.end(), [](float s) { return s == 0.0f; });
	godot::PackedVector2Array buffer;
	buffer.resize(n);
	godot::Vector2 *out = buffer.ptrw();
	for (int32_t k = 0; k < n; ++k) {
		out[k] = godot::Vector2(sound_frames_[2 * static_cast<size_t>(k)], sound_frames_[2 * static_cast<size_t>(k) + 1]);
	}
	sound_playback_->push_buffer(buffer);
	return silent;
}

void ChemLab::frame(double seconds) {
	if (replay_ != nullptr) {
		cg_replay_watch(replay_, seconds); // (Stage 200: a replay's frames, as _process plays them)
		return;
	}
	if (ui_ != nullptr) {
		// (Stage 164) a frame asked by hand (a tool's, a test's) runs its steps before it returns, under the budget
		// alone: nothing is painted meanwhile, and whoever asked reads the lab at once
		cg_ui_set_threaded(ui_, 0, 0.0);
		cg_ui_frame(ui_, seconds);
		cg_ui_set_threaded(ui_, threaded_ ? 1 : 0, thread_most());
		keep_export();
		keep_report(); // (Stage 1870)
		log_failure(); // (Stage 822)
		keep_exports();
		keep_authored(); // (Stage 220)
		keep_journal(); // (Stage 186)
		if (cg_ui_take_settings_changed(ui_) != 0) {
			keep_settings(); // (Stage 238)
			apply_settings();
			if (replay_folders_now() != replay_folders_) {
				list_journals(); // (Stage 243: a folder of others' taken away)
			}
		}
		if (cg_ui_take_replay_folder_asked(ui_) != 0 && dialogs_here()) {
			godot::DisplayServer::get_singleton()->file_dialog_show("A folder of replays (others' journals, .jsonl)", last_folder_, "", false, godot::DisplayServer::FILE_DIALOG_MODE_OPEN_DIR, godot::PackedStringArray(),
					callable_mp(this, &ChemLab::replay_folder_chosen));
		}
		open_comparison_asked(); // (Stage 249)
		show_sides(); // (Stage 250)
		queue_redraw();
		overlay_->queue_redraw();
	}
}

double ChemLab::get_view_scale() const {
	float view[3] = { 1.0f, 0.0f, 0.0f };
	if (ui_ != nullptr) {
		cg_ui_view(ui_, view);
	}
	return view[0];
}

godot::Vector2 ChemLab::locate(const godot::String &what) const {
	float x = -1.0f, y = -1.0f;
	if (ui_ == nullptr || cg_ui_locate(ui_, what.utf8().get_data(), &x, &y) == 0) {
		return godot::Vector2(-1.0f, -1.0f);
	}
	return godot::Vector2(x, y);
}

godot::Vector2 ChemLab::reveal(const godot::String &what) { // (scrolled into sight first, as a hand turns the wheel)
	float x = -1.0f, y = -1.0f;
	if (ui_ == nullptr || cg_ui_reveal(ui_, what.utf8().get_data(), &x, &y) == 0) {
		return godot::Vector2(-1.0f, -1.0f);
	}
	return godot::Vector2(x, y);
}

godot::String ChemLab::report() const {
	return ui_ != nullptr ? godot::String::utf8(cg_ui_report(ui_)) : godot::String();
}

godot::String ChemLab::message() const {
	return ui_ != nullptr ? godot::String::utf8(cg_ui_message(ui_)) : godot::String();
}

void ChemLab::set_flat_visible(bool on) {
	flat_visible_ = on;
	queue_redraw();
	if (overlay_ != nullptr) {
		overlay_->queue_redraw();
	}
}

void ChemLab::set_optics_visible(bool on) {
	if (optics_ != nullptr) {
		optics_->set_visible(on);
	}
}

bool ChemLab::optics_settled() {
	return compute_.settled();
}

godot::PackedInt32Array ChemLab::optics_parity(const godot::PackedByteArray &rgba) const {
	godot::PackedInt32Array out;
	cg_optics_parity parity;
	parity.size = sizeof parity;
	parity.exposure = compute_.exposure(); // (Stage 90) the truth at the exposure the picture was shown at
	if (ui_ == nullptr || rgba.size() != 1920 * 1080 * 4) {
		return out;
	}
	// (Stage 255) a pass at fewer pixels: its own, at the top left
	const int w = compute_.width(), h = compute_.height();
	godot::PackedByteArray own = rgba;
	if (w != 1920 || h != 1080) {
		own.resize(int64_t(w) * h * 4);
		for (int y = 0; y < h; ++y) {
			std::memcpy(own.ptrw() + int64_t(y) * w * 4, rgba.ptr() + int64_t(y) * 1920 * 4, size_t(w) * 4);
		}
	}
	if (cg_ui_optics_compare(ui_, own.ptr(), w, h, &parity) != CG_OK) {
		return out;
	}
	out.push_back(static_cast<int32_t>(parity.covered));
	out.push_back(parity.worst);
	out.push_back(static_cast<int32_t>(parity.over));
	out.push_back(parity.worst_x);
	out.push_back(parity.worst_y);
	return out;
}

bool ChemLab::optics_running() const {
	return compute_.complete();
}

bool ChemLab::optics_preparing() const {
	return optics_opened_ && !compute_.complete();
}

godot::String ChemLab::optics_why() const {
	return optics_why_;
}

void ChemLab::set_step_budget(double ms) {
	if (ui_ != nullptr) {
		cg_ui_set_budget(ui_, ms < 0.0 ? LAB_STEP_BUDGET_MS : ms);
	}
}

void ChemLab::set_optics_budget(double points) {
	optics_budget_ = points > 0.0 ? points : 0.0;
}

double ChemLab::get_optics_budget() const {
	return optics_budget_;
}

void ChemLab::set_optics_extra(int passes) {
	optics_extra_ = passes > 0 ? passes : 0;
}

void ChemLab::set_optics_restarting(bool on) {
	optics_restarting_ = on;
}

ChemLab::Timed *ChemLab::timed_for(const godot::String &mark) {
	for (Timed &t : timed_) {
		if (t.mark == mark) {
			return &t;
		}
	}
	timed_.push_back(Timed{ mark, {}, {}, {}, {}, {}, {}, {}, {} });
	return &timed_.back();
}

bool ChemLab::play(const godot::String &play_json) {
	timed_.clear();
	mark_ = godot::String();
	return ui_ != nullptr && cg_ui_play(ui_, play_json.utf8().get_data()) == CG_OK;
}

bool ChemLab::playing() const {
	return ui_ != nullptr && cg_ui_playing(ui_) != nullptr;
}

int64_t ChemLab::shots_black() const {
	return shots_black_;
}

godot::Array ChemLab::played() const {
	godot::Array out;
	if (!compute_.complete() && godot::DisplayServer::get_singleton() != nullptr && godot::DisplayServer::get_singleton()->get_name() != "headless") {
		// (a window with no optical pass, or one still compiling: its frames are not the pass's, and are not given as if they were)
		godot::UtilityFunctions::push_error("ChemLab: the optical pass is off, so the play's frames were not timed: ", optics_why_);
		return out;
	}
	const auto of = [](std::vector<double> v, bool worst) {
		if (v.empty()) {
			return -1.0;
		}
		std::sort(v.begin(), v.end());
		return worst ? v.back() : v[v.size() / 2];
	};
	for (const Timed &t : timed_) {
		if (std::getenv("LAB_PLAY_SERIES") != nullptr) { // every frame of the mark, in order (ms)
			std::printf("%s:", t.mark.utf8().get_data());
			for (size_t i = 0; i < t.frame_ms.size(); ++i) {
				std::printf("%s%.1f", i % 30 == 0 ? "\n  " : " ", t.frame_ms[i]); // (Stage 311: tenths, for a census against 8.3 ms)
			}
			std::printf("\n the game's frame, the scene composed, the pass sent, the list painted (CPU):");
			for (size_t i = 0; i < t.frame_ms.size(); ++i) {
				std::printf("%s%.1f/%.1f/%.1f/%.1f", i % 20 == 0 ? "\n  " : " ", t.ui_ms[i], t.scene_ms[i], t.pass_ms[i], t.paint_ms[i]);
			}
			std::printf("\n the rays' budget (the governor's, thousands of points):");
			for (size_t i = 0; i < t.rays.size(); ++i) {
				std::printf("%s%.0f", i % 30 == 0 ? "\n  " : " ", t.rays[i] / 1000.0);
			}
			std::printf("\n what the pixels asked of it, as last told (thousands of points; Stage 511):");
			for (size_t i = 0; i < t.asked.size(); ++i) {
				std::printf("%s%.0f", i % 30 == 0 ? "\n  " : " ", t.asked[i] / 1000.0);
			}
			std::printf("\n the level of the rays' limits (Stage 484: 0 the five, 4 none):");
			for (size_t i = 0; i < t.levels.size(); ++i) {
				std::printf("%s%d", i % 60 == 0 ? "\n  " : "", t.levels[i]);
			}
			std::printf("\n");
		}
		if (std::getenv("LAB_PLAY_LEVELS") != nullptr && !t.levels.empty()) { // (Stage 484) the mark's level of the rays' limits
			double level_sum = 0.0;
			int changes = 0;
			for (size_t i = 0; i < t.levels.size(); ++i) {
				level_sum += t.levels[i];
				changes += i > 0 && t.levels[i] != t.levels[i - 1] ? 1 : 0;
			}
			std::printf("level %s: mean %.2f, last %d, %d changes in %d frames\n", t.mark.utf8().get_data(), level_sum / static_cast<double>(t.levels.size()), t.levels.back(), changes, static_cast<int>(t.levels.size()));
		}
		godot::Array row;
		row.push_back(t.mark);
		row.push_back(static_cast<int64_t>(t.frame_ms.size()));
		row.push_back(of(t.frame_ms, false));
		row.push_back(of(t.frame_ms, true));
		// (Stage 272) and the mean: where the device is behind, a frame in many waits for it and the rest do not, and the
		// median says the rest's
		double sum = 0.0;
		for (const double ms : t.frame_ms) {
			sum += ms;
		}
		row.push_back(t.frame_ms.empty() ? -1.0 : sum / static_cast<double>(t.frame_ms.size()));
		out.push_back(row);
	}
	return out;
}

// one frame of the optical pass: the scene's buffers when they have changed, then every pixel
void ChemLab::optics_frame() {
	cg_optics optics;
	optics.size = sizeof optics;
	const uint64_t began = godot::Time::get_singleton()->get_ticks_usec();
	if (ui_ == nullptr || cg_ui_optics(ui_, &optics) != CG_OK) {
		return;
	}
	if (static const bool view_print = std::getenv("LAB_VIEW_PRINT") != nullptr; view_print) { // (Stage 1669, a look's aid: the view each frame, as the pass takes it)
		static int frame_no = 0;
		std::printf("view %4d: dt %.4f scene (%.3f %.1f %.1f) now (%.3f %.1f %.1f) moving %d room (%.0f %.0f %.0f %.0f)\n", frame_no++, frame_seconds_, optics.view[0], optics.view[1], optics.view[2],
			optics.view_now[0], optics.view_now[1], optics.view_now[2], optics.view_moving, optics.room[0], optics.room[1], optics.room[2], optics.room[3]);
		std::fflush(stdout);
	}
	const uint64_t composed = godot::Time::get_singleton()->get_ticks_usec();
	scene_ms_ = static_cast<double>(composed - began) / 1000.0;
	compute_.upload(optics);
	// A view's change (Stage 42): while the view moves, its pixels carried from where they stood, nothing traced; at
	// rest, their state carried once to the view now, and on. (Stage 330) Each anchor is folded into the room's picture
	// at 1x, whatever its view: what a view past it shows where a view has shown the room
	if (optics.view_moving) {
		if (!anchored_) {
			compute_.anchor(optics.view, optics.room);
			std::copy(optics.view, optics.view + 4, anchor_view_);
			anchored_ = true;
		}
		compute_.resample(optics.view_now, anchor_view_, optics.room, false);
		compute_.glare(optics.view_now, anchor_view_, optics.room, true); // (Stage 1332: the eye's glare, the frame's last)
		pass_ms_ = static_cast<double>(godot::Time::get_singleton()->get_ticks_usec() - composed) / 1000.0;
		static const int moving_tear_step = std::getenv("LAB_TEAR") != nullptr ? std::atoi(std::getenv("LAB_TEAR")) : 0;
		if (moving_tear_step > 0) {
			tear_frame(moving_tear_step); // (Stage 621) the frames of a view's move held to the view now, as any other
		}
		return;
	}
	if (anchored_) {
		compute_.resample(optics.view, anchor_view_, optics.room, true);
		anchored_ = false;
	}
	if (optics_restarting_) {
		compute_.restart();
	}
	compute_.set_frame_seconds(frame_seconds_); // (Stage 280)
	compute_.run(optics_budget_);
	for (int i = 0; i < optics_extra_; ++i) {
		if (optics_restarting_) {
			compute_.restart();
		}
		compute_.run(optics_budget_, true);
	}
	compute_.set_probe_mark(mark_.utf8().get_data());
	compute_.glare(optics.view, optics.view, optics.room, false); // (Stage 1332: the eye's glare, the frame's last)
	// (Stage 511: by the object's id and the method's name, which Godot looks up when the totals come, some frames on;
	// callable_mp keeps the pointer, and a lab freed meanwhile was called through it)
	compute_.ask_back(godot::Callable(this, "rays_told"));
	pass_ms_ = static_cast<double>(godot::Time::get_singleton()->get_ticks_usec() - composed) / 1000.0;
	static const int tear_step = std::getenv("LAB_TEAR") != nullptr ? std::atoi(std::getenv("LAB_TEAR")) : 0;
	if (tear_step > 0) {
		tear_frame(tear_step);
	}
}

// (Stage 578, GAME_SPEC §18 O50) LAB_TEAR=N: each frame of a play, what this pass shows of the scene it has just stepped
// held to that scene's truth on every N-th pixel of what moves (cg_ui_tear), mark by mark; at the play's end the rows
// printed as `chem_tool study carry` prints the CPU's frames', and written as its record to LAB_TEAR_JSON (the play's
// name in them the file's; make carry-gpu). Slow: the picture is read back and the truth read at every frame of a move.
void ChemLab::tear_frame(int step) {
	if (!compute_.ready()) {
		return; // (no pass: a headless run's)
	}
	const char *mark = cg_ui_playing(ui_);
	if (mark != nullptr) {
		tear_fed_ = true;
		if (mark[0] == '\0') {
			cg_ui_tear(ui_, mark, nullptr, 0, 0, step);
			return;
		}
		const godot::PackedByteArray shown = compute_.shown_pixels();
		if (shown.size() != static_cast<int64_t>(4) * compute_.width() * compute_.height() || cg_ui_tear(ui_, mark, shown.ptr(), compute_.width(), compute_.height(), step) != CG_OK) {
			godot::UtilityFunctions::push_error("ChemLab: LAB_TEAR: ", shown.size() == 0 ? "no picture of the pass" : cg_last_error());
		}
		return;
	}
	if (!tear_fed_) {
		return;
	}
	tear_fed_ = false;
	const char *json = std::getenv("LAB_TEAR_JSON");
	std::string id = json != nullptr ? json : "play";
	id = id.substr(id.find_last_of('/') + 1);
	id = id.substr(0, id.rfind('.'));
	if (const char *lines = cg_ui_tear_report(ui_, id.c_str(), 0); lines != nullptr) {
		std::fputs(lines, stdout);
		std::fflush(stdout);
	}
	if (const char *record = json != nullptr ? cg_ui_tear_report(ui_, id.c_str(), 1) : nullptr; record != nullptr) {
		if (std::FILE *out = std::fopen(json, "w"); out != nullptr) {
			std::fputs(record, out);
			std::fclose(out);
		} else {
			godot::UtilityFunctions::push_error("ChemLab: LAB_TEAR_JSON: could not write ", json);
		}
	}
}

void ChemLab::rays_told(const godot::PackedByteArray &bytes) {
	compute_.take_asked(bytes);
}

void ChemLab::_draw() {
	paint(this, false);
}

void ChemLab::paint_over() {
	paint(overlay_, true);
}

// (Stage 250) while two replays are shown side by side: each screen scaled into its place; the lab's own pass hidden,
// this screen the frame around them. (Stage 255) Each with its own pass beside the lab's, at half the pixels each way,
// once the lab's passes are compiled: drawn flat until then, and where there is no pass
void ChemLab::show_sides() {
	const bool shown = ui_ != nullptr && cg_ui_side_screen(ui_, 0) != nullptr;
	if (shown != side_shown_ && optics_ != nullptr) {
		optics_->set_visible(!shown);
	}
	if (shown && !side_shown_ && optics_opened_ && !side_compute_[0]) {
		for (int k = 0; k < 2; ++k) {
			float x = 0, y = 0, scale = 1;
			cg_ui_side_place(k, &x, &y, &scale);
			std::unique_ptr<OpticsCompute> pass = std::make_unique<OpticsCompute>();
			godot::String why;
			if (!pass->open_beside(compute_, static_cast<int>(OpticsCompute::WIDTH * scale), static_cast<int>(OpticsCompute::HEIGHT * scale), why)) {
				godot::UtilityFunctions::print("ChemLab: a side screen's pass: ", why, "; drawn flat");
				break;
			}
			side_compute_[k] = std::move(pass);
			side_anchored_[k] = false;
			if (side_optics_[k] != nullptr) {
				side_optics_[k]->set_texture(side_compute_[k]->shown());
			}
		}
	} else if (!shown && side_shown_ && side_compute_[0]) {
		for (godot::TextureRect *t : side_optics_) {
			if (t != nullptr) {
				t->set_visible(false);
				t->set_texture(godot::Ref<godot::Texture2D>());
			}
		}
		// (freed where its frames run, after the last of them)
		godot::RenderingServer::get_singleton()->call_on_render_thread(callable_mp(this, &ChemLab::close_side_passes));
	}
	side_shown_ = shown;
	for (int k = 0; k < 2; ++k) {
		if (sides_[k] == nullptr) {
			continue;
		}
		cg_ui *screen = shown ? cg_ui_side_screen(ui_, k) : nullptr;
		const bool passed = screen != nullptr && side_compute_[k] && side_compute_[k]->ready();
		if (screen != nullptr) {
			cg_ui_set_flat(screen, passed ? 0 : 1);
			cg_ui_set_passes_ready(screen, passed && side_compute_[k]->rays_built(false) ? 1 : 0, passed && side_compute_[k]->rays_built(true) ? 1 : 0); // (Stage 349)
			if (passed) {
				// (its rays' budget the lab's governor's, by its share of the screen's pixels)
				side_compute_[k]->set_ray_points(compute_.ray_points() * side_compute_[k]->width() * side_compute_[k]->height() / (double(OpticsCompute::WIDTH) * OpticsCompute::HEIGHT));
			}
		}
		if (side_optics_[k] != nullptr) {
			side_optics_[k]->set_visible(passed);
		}
		sides_[k]->set_visible(screen != nullptr);
		if (screen != nullptr) {
			sides_[k]->queue_redraw();
			side_over_[k]->queue_redraw();
		}
	}
}

// (Stage 255) each side screen's pass: as the lab's own (optics_frame), its scene its screen's at the pass's scale
void ChemLab::side_optics_frame() {
	// (Stage 502) the frame's scene and pass are the two screens' together: what the governor and the plays' reports read
	const auto ticks = [] { return godot::Time::get_singleton()->get_ticks_usec(); };
	scene_ms_ = pass_ms_ = 0.0;
	for (int k = 0; k < 2; ++k) {
		const uint64_t began = ticks();
		cg_ui *screen = ui_ != nullptr ? cg_ui_side_screen(ui_, k) : nullptr;
		OpticsCompute *pass = side_compute_[k].get();
		if (screen == nullptr || pass == nullptr || !pass->ready()) {
			continue;
		}
		cg_optics optics;
		optics.size = sizeof optics;
		if (cg_ui_optics(screen, &optics) != CG_OK) {
			continue;
		}
		const uint64_t composed = ticks();
		scene_ms_ += static_cast<double>(composed - began) / 1000.0;
		const auto passed = [&] { pass_ms_ += static_cast<double>(ticks() - composed) / 1000.0; };
		pass->upload(optics);
		if (optics.view_moving) {
			if (!side_anchored_[k]) {
				pass->anchor(optics.view, optics.room); // (Stage 330: folded into its room's picture at 1x too)
				std::copy(optics.view, optics.view + 4, side_anchor_view_[k]);
				side_anchored_[k] = true;
			}
			pass->resample(optics.view_now, side_anchor_view_[k], optics.room, false);
			pass->glare(optics.view_now, side_anchor_view_[k], optics.room, true); // (Stage 1332)
			passed();
			continue;
		}
		if (side_anchored_[k]) {
			pass->resample(optics.view, side_anchor_view_[k], optics.room, true);
			side_anchored_[k] = false;
		}
		pass->set_frame_seconds(frame_seconds_); // (Stage 280)
		pass->run(optics_budget_);
		pass->glare(optics.view, optics.view, optics.room, false); // (Stage 1332)
		passed();
	}
}

void ChemLab::close_side_passes() {
	for (std::unique_ptr<OpticsCompute> &pass : side_compute_) {
		pass.reset();
	}
}

// (Stage 512) a screen's draw list: made for what lies under its pass, and the same one read for what lies over it, drawn
// next in the same frame (the list stands until that screen is drawn again; each screen's is its own)
bool ChemLab::drawn(cg_ui *screen, int which, bool above, cg_draw_list &list) {
	Drawn &kept = drawn_[which];
	if (above && kept.of == screen) {
		list = kept.list;
		kept.of = nullptr;
		return true;
	}
	kept.of = nullptr;
	if (cg_ui_draw(screen, &list) != CG_OK) {
		return false;
	}
	if (!above) {
		kept = Drawn{ screen, list };
	}
	return true;
}

void ChemLab::paint_side(int64_t run) {
	cg_ui *screen = ui_ != nullptr ? cg_ui_side_screen(ui_, static_cast<int32_t>(run)) : nullptr;
	if (screen == nullptr || sides_[run] == nullptr || !flat_visible_) { // (Stage 255: a picture of the passes alone, LAB_SHOT_PARITY's)
		return;
	}
	const uint64_t began = godot::Time::get_singleton()->get_ticks_usec();
	cg_draw_list list;
	list.size = sizeof list;
	if (drawn(screen, 1 + static_cast<int>(run), false, list)) {
		paint_list(sides_[run], list, false, &textures_, &looks_);
	}
	paint_ms_ += static_cast<double>(godot::Time::get_singleton()->get_ticks_usec() - began) / 1000.0; // (Stage 502)
}

// (Stage 255) what is drawn over a side screen's pass
void ChemLab::paint_side_over(int64_t run) {
	cg_ui *screen = ui_ != nullptr ? cg_ui_side_screen(ui_, static_cast<int32_t>(run)) : nullptr;
	if (screen == nullptr || side_over_[run] == nullptr || !flat_visible_) { // (Stage 255: a picture of the passes alone, LAB_SHOT_PARITY's)
		return;
	}
	const uint64_t began = godot::Time::get_singleton()->get_ticks_usec();
	cg_draw_list list;
	list.size = sizeof list;
	if (drawn(screen, 1 + static_cast<int>(run), true, list)) {
		paint_list(side_over_[run], list, true, &textures_, &looks_);
	}
	paint_ms_ += static_cast<double>(godot::Time::get_singleton()->get_ticks_usec() - began) / 1000.0; // (Stage 502)
}

void ChemLab::paint(godot::CanvasItem *on, bool above) {
	if (ui_ == nullptr || on == nullptr || !flat_visible_) {
		return;
	}
	const uint64_t began = godot::Time::get_singleton()->get_ticks_usec();
	cg_draw_list list;
	list.size = sizeof list;
	if (drawn(ui_, 0, above, list)) {
		paint_list(on, list, above, &textures_, &looks_);
	}
	paint_ms_ += static_cast<double>(godot::Time::get_singleton()->get_ticks_usec() - began) / 1000.0;
}

void ChemLab::_bind_methods() {
	godot::ClassDB::bind_method(godot::D_METHOD("set_bench_path", "path"), &ChemLab::set_bench_path);
	godot::ClassDB::bind_method(godot::D_METHOD("get_bench_path"), &ChemLab::get_bench_path);
	ADD_PROPERTY(godot::PropertyInfo(godot::Variant::STRING, "bench_path", godot::PROPERTY_HINT_FILE, "*.json"), "set_bench_path", "get_bench_path");
	godot::ClassDB::bind_method(godot::D_METHOD("set_tutorial_path", "path"), &ChemLab::set_tutorial_path);
	godot::ClassDB::bind_method(godot::D_METHOD("get_tutorial_path"), &ChemLab::get_tutorial_path);
	ADD_PROPERTY(godot::PropertyInfo(godot::Variant::STRING, "tutorial_path", godot::PROPERTY_HINT_FILE, "*.json"), "set_tutorial_path", "get_tutorial_path");
	godot::ClassDB::bind_method(godot::D_METHOD("set_experiments_path", "path"), &ChemLab::set_experiments_path);
	godot::ClassDB::bind_method(godot::D_METHOD("get_experiments_path"), &ChemLab::get_experiments_path);
	ADD_PROPERTY(godot::PropertyInfo(godot::Variant::STRING, "experiments_path", godot::PROPERTY_HINT_FILE, "*.json"), "set_experiments_path", "get_experiments_path");
	godot::ClassDB::bind_method(godot::D_METHOD("set_capture_pictures", "on"), &ChemLab::set_capture_pictures);
	godot::ClassDB::bind_method(godot::D_METHOD("get_capture_pictures"), &ChemLab::get_capture_pictures);
	ADD_PROPERTY(godot::PropertyInfo(godot::Variant::BOOL, "capture_pictures"), "set_capture_pictures", "get_capture_pictures");
	godot::ClassDB::bind_method(godot::D_METHOD("set_progress_path", "path"), &ChemLab::set_progress_path);
	godot::ClassDB::bind_method(godot::D_METHOD("get_progress_path"), &ChemLab::get_progress_path);
	ADD_PROPERTY(godot::PropertyInfo(godot::Variant::STRING, "progress_path"), "set_progress_path", "get_progress_path");
	godot::ClassDB::bind_method(godot::D_METHOD("set_journals_folder", "folder"), &ChemLab::set_journals_folder);
	godot::ClassDB::bind_method(godot::D_METHOD("get_journals_folder"), &ChemLab::get_journals_folder);
	ADD_PROPERTY(godot::PropertyInfo(godot::Variant::STRING, "journals_folder"), "set_journals_folder", "get_journals_folder");
	godot::ClassDB::bind_method(godot::D_METHOD("set_reports_folder", "folder"), &ChemLab::set_reports_folder);
	godot::ClassDB::bind_method(godot::D_METHOD("get_reports_folder"), &ChemLab::get_reports_folder);
	ADD_PROPERTY(godot::PropertyInfo(godot::Variant::STRING, "reports_folder"), "set_reports_folder", "get_reports_folder");
	godot::ClassDB::bind_method(godot::D_METHOD("set_authored_folder", "folder"), &ChemLab::set_authored_folder);
	godot::ClassDB::bind_method(godot::D_METHOD("get_authored_folder"), &ChemLab::get_authored_folder);
	ADD_PROPERTY(godot::PropertyInfo(godot::Variant::STRING, "authored_folder"), "set_authored_folder", "get_authored_folder");
	godot::ClassDB::bind_method(godot::D_METHOD("set_pictures_path", "path"), &ChemLab::set_pictures_path);
	godot::ClassDB::bind_method(godot::D_METHOD("get_pictures_path"), &ChemLab::get_pictures_path);
	ADD_PROPERTY(godot::PropertyInfo(godot::Variant::STRING, "pictures_path"), "set_pictures_path", "get_pictures_path");
	godot::ClassDB::bind_method(godot::D_METHOD("set_packs_folder", "folder"), &ChemLab::set_packs_folder);
	godot::ClassDB::bind_method(godot::D_METHOD("get_packs_folder"), &ChemLab::get_packs_folder);
	ADD_PROPERTY(godot::PropertyInfo(godot::Variant::STRING, "packs_folder"), "set_packs_folder", "get_packs_folder");
	godot::ClassDB::bind_method(godot::D_METHOD("pack_chosen", "ok", "paths", "filter"), &ChemLab::pack_chosen);
	godot::ClassDB::bind_method(godot::D_METHOD("set_settings_path", "path"), &ChemLab::set_settings_path);
	godot::ClassDB::bind_method(godot::D_METHOD("get_settings_path"), &ChemLab::get_settings_path);
	ADD_PROPERTY(godot::PropertyInfo(godot::Variant::STRING, "settings_path"), "set_settings_path", "get_settings_path");
	godot::ClassDB::bind_method(godot::D_METHOD("set_dialogs", "on"), &ChemLab::set_dialogs);
	godot::ClassDB::bind_method(godot::D_METHOD("get_dialogs"), &ChemLab::get_dialogs);
	ADD_PROPERTY(godot::PropertyInfo(godot::Variant::BOOL, "dialogs"), "set_dialogs", "get_dialogs");
	godot::ClassDB::bind_method(godot::D_METHOD("export_folder_chosen", "ok", "paths", "filter"), &ChemLab::export_folder_chosen);
	godot::ClassDB::bind_method(godot::D_METHOD("replay_folder_chosen", "ok", "paths", "filter"), &ChemLab::replay_folder_chosen);
	godot::ClassDB::bind_method(godot::D_METHOD("add_replay_folder", "path"), &ChemLab::add_replay_folder);
	godot::ClassDB::bind_method(godot::D_METHOD("journal_path"), &ChemLab::journal_path);
	godot::ClassDB::bind_method(godot::D_METHOD("close_asked"), &ChemLab::close_asked);
	godot::ClassDB::bind_method(godot::D_METHOD("asking"), &ChemLab::asking);
	godot::ClassDB::bind_method(godot::D_METHOD("replaying"), &ChemLab::replaying);
	godot::ClassDB::bind_method(godot::D_METHOD("replay_difference"), &ChemLab::replay_difference);
	godot::ClassDB::bind_method(godot::D_METHOD("set_resume_path", "path"), &ChemLab::set_resume_path);
	godot::ClassDB::bind_method(godot::D_METHOD("get_resume_path"), &ChemLab::get_resume_path);
	ADD_PROPERTY(godot::PropertyInfo(godot::Variant::STRING, "resume_path"), "set_resume_path", "get_resume_path");
	godot::ClassDB::bind_method(godot::D_METHOD("tutorial"), &ChemLab::tutorial);
	godot::ClassDB::bind_method(godot::D_METHOD("set_strict", "strict"), &ChemLab::set_strict);
	godot::ClassDB::bind_method(godot::D_METHOD("experiment"), &ChemLab::experiment);
	godot::ClassDB::bind_method(godot::D_METHOD("choose", "id"), &ChemLab::choose);
	godot::ClassDB::bind_method(godot::D_METHOD("elements"), &ChemLab::elements); // (Stage 262)
	godot::ClassDB::bind_method(godot::D_METHOD("published"), &ChemLab::published);
	godot::ClassDB::bind_method(godot::D_METHOD("set_publish_always", "on"), &ChemLab::set_publish_always);
	godot::ClassDB::bind_method(godot::D_METHOD("get_publish_always"), &ChemLab::get_publish_always);
	ADD_PROPERTY(godot::PropertyInfo(godot::Variant::BOOL, "publish_always"), "set_publish_always", "get_publish_always");
	godot::ClassDB::bind_method(godot::D_METHOD("key", "code", "codepoint"), &ChemLab::key);
	godot::ClassDB::bind_method(godot::D_METHOD("signals"), &ChemLab::signals);
	godot::ClassDB::bind_method(godot::D_METHOD("paused"), &ChemLab::paused);
	godot::ClassDB::bind_method(godot::D_METHOD("asleep"), &ChemLab::asleep);
	godot::ClassDB::bind_method(godot::D_METHOD("build_name"), &ChemLab::build_name);
	godot::ClassDB::bind_method(godot::D_METHOD("text_width", "text", "size", "face"), &ChemLab::text_width);
	godot::ClassDB::bind_method(godot::D_METHOD("drawn_width", "text", "size", "w"), &ChemLab::drawn_width);
	godot::ClassDB::bind_method(godot::D_METHOD("debug_report", "message"), &ChemLab::debug_report);
	godot::ClassDB::bind_method(godot::D_METHOD("pointer", "x", "y", "down", "mods"), &ChemLab::pointer, DEFVAL(0));
	godot::ClassDB::bind_method(godot::D_METHOD("frame", "seconds"), &ChemLab::frame);
	godot::ClassDB::bind_method(godot::D_METHOD("locate", "what"), &ChemLab::locate);
	godot::ClassDB::bind_method(godot::D_METHOD("reveal", "what"), &ChemLab::reveal);
	godot::ClassDB::bind_method(godot::D_METHOD("get_view_scale"), &ChemLab::get_view_scale);
	godot::ClassDB::bind_method(godot::D_METHOD("report"), &ChemLab::report);
	godot::ClassDB::bind_method(godot::D_METHOD("message"), &ChemLab::message);
	godot::ClassDB::bind_method(godot::D_METHOD("exported"), &ChemLab::exported);
	godot::ClassDB::bind_method(godot::D_METHOD("exports_folder"), &ChemLab::exports_folder);
	godot::ClassDB::bind_method(godot::D_METHOD("set_flat_visible", "on"), &ChemLab::set_flat_visible);
	godot::ClassDB::bind_method(godot::D_METHOD("set_optics_visible", "on"), &ChemLab::set_optics_visible);
	godot::ClassDB::bind_method(godot::D_METHOD("optics_parity", "rgba"), &ChemLab::optics_parity);
	godot::ClassDB::bind_method(godot::D_METHOD("optics_settled"), &ChemLab::optics_settled);
	godot::ClassDB::bind_method(godot::D_METHOD("optics_running"), &ChemLab::optics_running);
	godot::ClassDB::bind_method(godot::D_METHOD("optics_preparing"), &ChemLab::optics_preparing);
	godot::ClassDB::bind_method(godot::D_METHOD("optics_why"), &ChemLab::optics_why);
	godot::ClassDB::bind_method(godot::D_METHOD("set_optics_budget", "points"), &ChemLab::set_optics_budget);
	godot::ClassDB::bind_method(godot::D_METHOD("set_step_budget", "ms"), &ChemLab::set_step_budget);
	godot::ClassDB::bind_method(godot::D_METHOD("get_optics_budget"), &ChemLab::get_optics_budget);
	ADD_PROPERTY(godot::PropertyInfo(godot::Variant::FLOAT, "optics_budget"), "set_optics_budget", "get_optics_budget");
	godot::ClassDB::bind_method(godot::D_METHOD("set_optics_extra", "passes"), &ChemLab::set_optics_extra);
	godot::ClassDB::bind_method(godot::D_METHOD("set_optics_restarting", "on"), &ChemLab::set_optics_restarting);
	godot::ClassDB::bind_method(godot::D_METHOD("play", "play_json"), &ChemLab::play);
	godot::ClassDB::bind_method(godot::D_METHOD("playing"), &ChemLab::playing);
	godot::ClassDB::bind_method(godot::D_METHOD("shots_black"), &ChemLab::shots_black); // (Stage 330)
	godot::ClassDB::bind_method(godot::D_METHOD("rays_told", "bytes"), &ChemLab::rays_told); // (Stage 511)
	godot::ClassDB::bind_method(godot::D_METHOD("played"), &ChemLab::played);
	godot::ClassDB::bind_method(godot::D_METHOD("optics_frame"), &ChemLab::optics_frame);
	godot::ClassDB::bind_method(godot::D_METHOD("_paint_over"), &ChemLab::paint_over);
	godot::ClassDB::bind_method(godot::D_METHOD("_paint_side", "run"), &ChemLab::paint_side);
	godot::ClassDB::bind_method(godot::D_METHOD("_paint_side_over", "run"), &ChemLab::paint_side_over); // (Stage 255)
}

void register_host() {
	cg_set_log(on_log, nullptr);
	GDREGISTER_CLASS(ChemLab);
	register_demo();
}

void unregister_host() {
	cg_set_log(nullptr, nullptr); // no log sink pointing into an unloaded library
	release_fonts(); // (Stage 1240) the screen's font, before the engine's objects go
}

// (Stage 262, GAME_SPEC §13.18) accessibility: what the screen says of where the keyboard's focus moved, read aloud where
// the settings' "read aloud" is on; and the element tree published as the platform's accessibility nodes (AccessKit),
// made again when it changes, while a screen reader is there
void ChemLab::say_and_publish(double delta) {
	if (ui_ == nullptr) {
		return;
	}
	godot::DisplayServer *ds = godot::DisplayServer::get_singleton();
	const godot::String said = godot::String::utf8(cg_ui_take_spoken(ui_));
	if (!said.is_empty() && cg_ui_speak(ui_) != 0 && ds != nullptr) {
		if (voice_.is_empty()) {
			const godot::PackedStringArray voices = ds->tts_get_voices_for_language(godot::OS::get_singleton()->get_locale_language());
			voice_ = voices.is_empty() ? godot::String() : voices[0];
		}
		if (!voice_.is_empty()) {
			ds->tts_speak(said, voice_, 50, 1.0f, 1.0f, 0, true); // (what was being said, cut off: the focus moved on)
		}
	}
	tree_wait_ -= delta;
	if (ds == nullptr || tree_wait_ > 0.0 || (ds->accessibility_screen_reader_active() != 1 && !publish_always_)) {
		return;
	}
	tree_wait_ = 0.25; // (four times a second at most)
	const godot::String tree = godot::String::utf8(cg_ui_elements(ui_));
	if (tree != tree_) {
		tree_ = tree;
		queue_accessibility_update();
	}
}

namespace {

godot::DisplayServer::AccessibilityRole role_of(const godot::String &role) {
	using DS = godot::DisplayServer;
	if (role == "button") {
		return DS::ROLE_BUTTON;
	}
	if (role == "tab") {
		return DS::ROLE_TAB;
	}
	if (role == "text field") {
		return DS::ROLE_TEXT_FIELD;
	}
	if (role == "slider") {
		return DS::ROLE_SLIDER;
	}
	if (role == "row") {
		return DS::ROLE_LIST_ITEM;
	}
	if (role == "item") {
		return DS::ROLE_IMAGE;
	}
	if (role == "grid") {
		return DS::ROLE_TABLE;
	}
	if (role == "cell") {
		return DS::ROLE_CELL;
	}
	return DS::ROLE_REGION;
}

} // namespace

void ChemLab::publish_tree() {
	godot::DisplayServer *ds = godot::DisplayServer::get_singleton();
	const godot::RID root = get_accessibility_element();
	if (ds == nullptr || !root.is_valid()) {
		return;
	}
	ds->accessibility_update_set_role(root, godot::DisplayServer::ROLE_CONTAINER);
	ds->accessibility_update_set_name(root, "the chemistry lab");
	ds->accessibility_update_set_transform(root, get_global_transform_with_canvas());
	for (const godot::RID &old : tree_nodes_) {
		ds->accessibility_free_element(old);
	}
	tree_nodes_.clear();
	const godot::Variant parsed = godot::JSON::parse_string(tree_);
	if (parsed.get_type() != godot::Variant::ARRAY) {
		return;
	}
	const godot::Array elements = parsed;
	for (int64_t i = 0; i < elements.size(); ++i) {
		const godot::Dictionary e = elements[i];
		const godot::RID node = ds->accessibility_create_sub_element(root, role_of(e.get("role", "")));
		tree_nodes_.push_back(node);
		const godot::String name = e.get("name", "");
		ds->accessibility_update_set_name(node, e.get("label", ""));
		const godot::String value = e.get("value", "");
		if (!value.is_empty()) {
			ds->accessibility_update_set_value(node, value);
		}
		const godot::Array r = e.get("rect", godot::Array());
		if (r.size() == 4) {
			ds->accessibility_update_set_bounds(node, godot::Rect2(r[0], r[1], r[2], r[3]));
		}
		ds->accessibility_update_add_action(node, godot::DisplayServer::ACTION_CLICK, callable_mp(this, &ChemLab::tree_pressed).bind(name, false));
		ds->accessibility_update_add_action(node, godot::DisplayServer::ACTION_SHOW_CONTEXT_MENU, callable_mp(this, &ChemLab::tree_pressed).bind(name, true));
		ds->accessibility_update_add_action(node, godot::DisplayServer::ACTION_FOCUS, callable_mp(this, &ChemLab::tree_focused).bind(name));
		const godot::Array state = e.get("state", godot::Array());
		if (state.has("focused")) {
			ds->accessibility_update_set_focus(node);
		}
	}
}

void ChemLab::tree_pressed(const godot::Variant &, const godot::String &name, bool menu) {
	if (ui_ != nullptr) {
		cg_ui_press_element(ui_, name.utf8().get_data(), menu ? 1 : 0);
	}
}

void ChemLab::tree_focused(const godot::Variant &, const godot::String &name) {
	if (ui_ != nullptr) {
		cg_ui_focus(ui_, name.utf8().get_data());
	}
}

// the element tree as the screen gives it (for tests and the debug view)
godot::Array ChemLab::elements() {
	if (ui_ == nullptr) {
		return godot::Array();
	}
	const godot::Variant parsed = godot::JSON::parse_string(godot::String::utf8(cg_ui_elements(ui_)));
	return parsed.get_type() == godot::Variant::ARRAY ? godot::Array(parsed) : godot::Array();
}

} // namespace chem_godot
