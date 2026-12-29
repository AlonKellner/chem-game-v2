#pragma once

#include "lab/smooth.hpp"
#include "lab/ui.hpp"

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

// A screen's play walked for what changes at once (Stage 526, GAME_SPEC §12.8, §18 SM1; lab/smooth.hpp): the screen
// that plays goes its own way, frame by frame as it is given them, and what is played again from before a frame is
// played on a screen of its own, made new each time (a screen that was used keeps what a resume point does not hold: its
// hand, an open menu). That screen is placed where the first last stood with no hand at work (its lab copied, its work
// and what its frames owe set: a resume point holds no hand), then given what the first was given since, input
// for input and frame for frame (the first records: lab/journal.hpp's inputs). A frame played again in pieces has its
// pointer moved along the way it went in that frame, piece by piece: a hand moves through a frame, it does not jump at
// its end. A press, a release and a key stay where they were, at the frame's start: what answers them is held as it is.
namespace lab {

class SmoothScreen : public SmoothTimeline {
public:
	// `playing`: the screen that plays (the caller's; recorded from here on); `fresh`: a screen opened as it was opened,
	// each time one is asked for, for what is played again.
	SmoothScreen(Ui &playing, std::function<std::unique_ptr<Ui>()> fresh);
	int keep() override;
	bool back(int mark) override;
	void drop(int mark) override;
	void frame(double seconds) override;
	double least_s() const override;
	bool hand_acts() override;
	const OpticsScene &scene() override;
	std::vector<std::string> things() override; // (Stage 1466) the items the screen now shows, by id
	// (Stage 545) which half is walked while a pair's two labs are shown side by side (GAME_SPEC §13.20; the screen's own
	// scene is empty then): 0 the real lab, 1 the ideal lab; and whether two halves were ever shown
	void set_half(int half) { half_ = half; }
	bool halved() const { return halved_; }
	double lab_s() const override;
	// why a screen could not be placed at a mark, or stood elsewhere than the first had once placed ("": neither)
	const std::string &failure() const { return why_; }
	// the screen that stands where the walk stands (the one that plays, between frames)
	Ui &now() { return *now_; }
	// whole frames played again to stand where a hand was at work: what going back cost
	int64_t replayed() const { return replayed_; }

private:
	struct Input {
		char kind = 'p'; // (a journal's: p pointer, k key, z zoom, v pan, o the first view, w the whole view)
		std::vector<double> values;
	};
	// a frame of the playing screen: what it was given before it, and its length
	struct Step {
		std::vector<Input> inputs;
		double seconds = 0.0;
		bool acts = false; // a press, a release or a key among them, not a pointer's way alone
		int64_t ticks = -1; // the lab's clock as it began (after its inputs)
	};
	// where the playing screen stood with no hand at work, and every frame it played since
	struct Base {
		std::unique_ptr<Lab> lab;
		std::string screen, debt;
		float x = 0.0f, y = 0.0f; // its pointer
		int mods = 0;
		bool pointed = false;
		Ui::Booknotes booknotes{}; // (Stage 783: which panels stood open, which no resume point holds)
		std::shared_ptr<const Ui::UndoKept> undo; // (Stage 1436: its undo log, which no resume point holds)
		size_t given = 0; // how many of its first frame's inputs it had been given already
		std::vector<Step> steps;
	};
	// where a screen stands: so many whole frames past a base, and into the next by pieces (each one's end, a share of it)
	struct Place {
		std::shared_ptr<Base> base;
		size_t step = 0;
		std::vector<double> pieces;
		bool operator==(const Place &o) const { return base == o.base && step == o.step && pieces == o.pieces; }
	};
	struct Mark {
		Place place;
		int64_t frames = 0; // the playing screen's frames as it was kept (-1: kept of the other screen)
	};
	void told(); // what the playing screen was given since the last told, into its frame to come
	void give(Ui &ui, const Input &in);
	bool place(const Place &to); // the other screen stood there
	void piece(double to); // the other screen's frame on to this share of it
	Ui &playing_;
	std::function<std::unique_ptr<Ui>()> fresh_;
	std::unique_ptr<Ui> again_;
	Ui *now_;
	std::map<int, Mark> marks_;
	int next_ = 0;
	int64_t frames_ = 0; // the playing screen's frames
	std::shared_ptr<Base> base_; // the last
	bool open_ = false; // its last step is the frame to come
	bool lost_ = false; // the last `back` found nowhere to stand: no frame is played until the next
	float x_ = 0.0f, y_ = 0.0f; // the playing screen's pointer as last given
	int mods_ = 0;
	bool down_ = false, pointed_ = false;
	Place at_; // where the other screen stands (no base: nowhere)
	// the other screen's pointer as last given
	float ax_ = 0.0f, ay_ = 0.0f;
	int amods_ = 0;
	bool adown_ = false;
	// the frame it is in: where its pointer was as the frame began, and whether the frame's last input moves it there
	float fx_ = 0.0f, fy_ = 0.0f;
	bool moving_ = false;
	int64_t replayed_ = 0;
	int half_ = 0;
	bool halved_ = false;
	std::string why_;
};

} // namespace lab
