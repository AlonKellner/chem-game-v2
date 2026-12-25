#pragma once

#include "lab/ui.hpp"

#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

// The visual replay (Stage 200, GAME_SPEC §13.9, docs/TDD_200_VISUAL_REPLAY.md; R-EXP-3): a journal a screen recorded,
// played again on a screen of its own from its inputs and frames. What that screen does to its lab is held to the
// lab's records, line for line (D9).
namespace lab {

class ScreenReplay {
public:
	// What a host gives a screen before it records (the experiments' catalogue): given each screen the replay opens
	using Prepare = std::function<void(Ui &)>;
	// the journal read, its screen opened where it begins (its first lab placed, with the screen's work); null, with
	// why, where it is not one a screen recorded
	static std::unique_ptr<ScreenReplay> open(std::string_view journal, std::string &why, Prepare prepare = {});

	// the next record played: false at the end, or where the lab differs from what was recorded (`difference()`)
	bool step();
	// on, frame by frame, until `frame` frames have been played (or the end, or a difference)
	bool to_frame(int64_t frame);
	// to `frame`, exactly: ahead of what has been played, on from where it stands; behind it, from the last checkpoint
	// at or before it that the replay has played past (its lab as it was then, copied), or the start
	bool seek(int64_t frame);
	// from the last checkpoint at or before `frame` as the journal holds it (its lab's save), then on to it: exact
	// where a save continues as the lab it was made of (D2)
	bool seek_by_saves(int64_t frame);
	// every record, to the end: true where each lab record is reproduced
	bool verify();

	// The viewer (the replays' list, Stage 200): a frame of the host's plays the recorded frames its length holds at the
	// speed while playing, and gives the screen its bar; the bar's controls take the host's pointer (the replaying
	// screen takes none of it: what it is given is what was recorded); "back to the lab" asked
	void watch(double seconds);
	void pointer(float x, float y, bool down);
	bool playing() const { return playing_; }
	void set_playing(bool on);
	double speed() const { return speed_; }
	bool back_asked() const { return back_; }
	void set_title(std::string title) { title_ = std::move(title); }
	// (Stage 250) the bar's controls drawn (as opened), or the hand alone: one of two side by side
	void set_controls(bool on);

	Ui &ui() { return *ui_; }
	int64_t frame() const { return frame_; } // the frames played
	int64_t frames() const { return frames_; } // the journal's frames
	double seconds() const { return seconds_; } // the screen's clock played, from where the journal begins
	int64_t inputs() const { return inputs_; } // (Stage 211) the inputs given so far (a pointer's, a key's, the view's)
	double length() const { return length_; } // the journal's
	// the frames at which a replay can begin: the start and each checkpoint
	const std::vector<int64_t> &seekable() const { return seekable_frames_; }
	// (Stage 243) on to where the next chapter begins (a step of the procedure, a level begun): false where none is left
	bool next_chapter();
	bool over() const { return at_ >= records_.size(); }
	// the pointer as the hand last gave it: where, and whether pressed
	float hand_x() const { return hand_x_; }
	float hand_y() const { return hand_y_; }
	bool hand_down() const { return hand_down_; }

	// the first difference: what ("" while none), at which record (from 0, the header not counted), and the last
	// record that agreed
	const std::string &difference() const { return difference_; }
	size_t differs_at() const { return differs_at_; }
	size_t last_agreed() const { return last_agreed_; }

private:
	ScreenReplay() = default;
	bool begin_at(size_t record, std::string &why, bool by_save = false); // the screen opened at the start or a checkpoint
	bool compare(); // the lab lines written and recorded so far, held pairwise
	bool differs(size_t n, std::string what);
	struct Run {
		double seconds = 0.0;
		int64_t count = 0, cut = -1;
	};
	std::vector<std::string> records_; // (the header not counted)
	std::vector<char> lab_line_; // whether each record is of the lab's layer
	std::vector<int64_t> frames_before_; // the frames before each record
	std::vector<double> seconds_before_;
	std::vector<size_t> seekable_; // the start's record and each checkpoint's
	std::vector<int64_t> seekable_frames_;
	std::vector<int64_t> chapter_frames_; // (Stage 243) where each chapter begins (lab/library.hpp)
	std::vector<std::string> chapter_words_;
	Prepare prepare_;
	std::unique_ptr<Ui> ui_;
	size_t at_ = 0; // the next record
	std::vector<Run> runs_; // the record at `at_`'s frames (an `f`), and how far into them
	size_t run_ = 0;
	int64_t in_run_ = 0;
	int64_t frame_ = 0, frames_ = 0;
	double seconds_ = 0.0, length_ = 0.0;
	int64_t inputs_ = 0;
	std::deque<std::pair<size_t, std::string>> recorded_; // lab lines recorded and not yet held to what was written
	std::deque<std::string> written_; // lab lines the replaying screen wrote and not yet held
	std::unique_ptr<Lab> pending_copy_; // the replaying screen's lab at the checkpoint it last wrote, until held
	std::map<size_t, std::unique_ptr<Lab>> copies_; // each checkpoint played past: its lab, copied
	int64_t furthest_ = 0; // the frames played, at most
	float hand_x_ = 0.0f, hand_y_ = 0.0f;
	bool hand_down_ = false;
	bool from_checkpoint_ = false; // (Stage 1436) begun at a checkpoint: its screen's undo log empty there
	bool load_runs(); // the record at `at_`, an `f`: its runs, not yet played (false: it is not one)
	void show_bar();
	bool playing_ = false, back_ = false, pressed_ = false, controls_ = true;
	double speed_ = 1.0, owed_ = 0.0;
	std::string title_;
	std::string difference_;
	size_t differs_at_ = 0, last_agreed_ = 0;
};

} // namespace lab
