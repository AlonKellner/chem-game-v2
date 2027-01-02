// (Stage 1792, GAME_SPEC §13.1; the user, 2026-12-31: "tags and the vessel title ... present even without a hover for all vessels on
// screen (by default), like some kind of fancy labels") The standing tags over a vessel: its readings (volume, temperature, pH,
// mass; each a value, a unit and an up or down trend), the contents title under them. This header holds the whole of its state
// (`Tags`, one struct that ui_impl.hpp only holds) and its look values (`TagLook`, one table).
#pragma once

#include <array>
#include <cstddef>
#include <map>
#include <string>
#include <vector>

namespace lab {

// every look value of the standing tags, in one place (times in seconds, lengths in pixels of the 1920 x 1080 screen)
struct TagLook {
	static constexpr float TAG_H = 31.0f, TAG_GAP = 2.0f, TAG_PAD = 5.0f; // a tag's box (as wide as its value, or its unit and the trend beside it), the gap between two
	static constexpr float ROW_LEAST = 60.0f; // a row is no narrower than this (one tag), and no wider than its vessel
	static constexpr float TITLE_H = 26.0f, TITLE_PAD = 10.0f, TITLE_SIZE = 15.0f;
	static constexpr float HOT_H = 22.0f, HOT_SIZE = 14.0f; // (Stage 1888) the line under the title that says a hot thing burns bare hands
	static constexpr double TOLD_S = 4.0; // (Stage 1957) a click on that line keeps it, and the gear it points at lit, this long
	static constexpr float ABOVE = 8.0f; // the title's foot over the vessel's top
	static constexpr float VALUE_SIZE = 13.0f, UNIT_SIZE = 10.0f;
	static constexpr double MOVE_S = 0.2; // a title's step up and the tags' giving way ease over this
	static constexpr double FADE_S = 0.25; // a vessel's tags ease in and out over this (SM1: nothing changes at once)
	static constexpr double TREND_S = 2.0; // a trend arrow stays this long after the last change it saw
	static constexpr double SAMPLE_S = 0.5; // a reading is compared with the one this long ago
	static constexpr float STEP_UP = 30.0f; // a title that meets another stands this much higher
	static constexpr int STEPS_MOST = 3;
	static constexpr float RISE = 2.0f; // a trend chevron's half-width
	// a change smaller than this is no trend: volume mL, temperature C, pH, mass g
	static constexpr double EPS_ML = 0.05, EPS_C = 0.2, EPS_PH = 0.02, EPS_G = 0.01;
};

// (Stage 1888; the inbox, q2307; Stage 1952) what a thing says under its title where carrying it, dressed as the person is, would lower a
// bar: always, pointed at or not (the user, 2027-01-02); once the gear it asks is worn, while the pointer rests on it alone. By its heat, by the corrosive liquid in it (UN GHS H314, "causes severe skin burns and eye damage")
inline constexpr std::array<const char *, 2> HAZARD_WORDS{ "hot: it burns bare hands", "corrosive: it burns skin and eyes" };
inline constexpr std::array<const char *, 2> HAZARD_SHORT{ "hot", "corrosive" }; // (Stage 1952) what stands where the whole has no room

struct Tags {
	struct Reading {
		double now = 0.0, before = 0.0, at = -1.0e9, moved = -1.0e9;
		int dir = 0; // the trend: 1 up, -1 down, 0 none
		bool seen = false;
	};
	struct One {
		Reading ml, c, ph, g;
		float lift = 0.0f, row = 1.0f; // the title's eased step up (pixels), and how much of the tag row is shown (crowding)
		float share = 0.0f; // how much of its tags is shown, 0 to 1
		float open = 0.0f; // (Stage 1838) how far its readings are open, 0 to 1: pointed at, in the hand or in a pour
		std::array<float, 2> hazard{}; // (Stage 1888, 1952) how far each of HAZARD_WORDS is shown, 0 to 1 (any kind of thing, not a vessel alone)
		std::array<float, 2> whole{}; // (Stage 1952) how far each is written whole, 0 to 1: at 0 its first word alone, where the whole would cover a neighbour's title
		double hazard_seen = -1.0e9, line_dt = 0.0;
		std::array<float, 2> slide{}; // (Stage 1952) how far aside those lines stand, clear of the bars beside it, eased: written by their first word, and whole
		float line_lift = 0.0f; // and how far up, where there is no title to stand under
		float line_y = 0.0f, line_off = 0.0f; // (Stage 1957) where the first of them stood last, and how far off its place it is held while the pointer is on one
		float hazards() const { return hazard[0] + hazard[1]; } // (lines: its title stands so many higher)
		std::string words; // what they say, as the a11y tree tells it ("20 mL, 25 C, 5.00 g"), kept while they are shown
		double seen = -1.0e9; // the screen's clock as it was last wanted
	};
	struct Zone { // (Stage 1838) a place that counts as pointing at its vessel: its title, its readings while open (as last drawn)
		std::string id;
		float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
		size_t hazard = 0; // (Stage 1952) a red line's: which of HAZARD_WORDS
		std::string warning() const { return hazard == 0 ? id : id + ":corrosive"; } // its name after "warning:"
	};
	std::vector<Zone> zones;
	std::vector<Zone> hazards; // (Stage 1888) where those lines stood this frame: what the mouse outline keeps clear of
	std::string lit, told; // (Stage 1957) whose warning points at the gear now (the pointer on it, or clicked); the one clicked,
	size_t lit_hazard = 0, told_hazard = 0; // (Stage 1952) which of its lines,
	double told_until = -1.0e9; // and until when it stays
	std::map<std::string, One> of; // by the vessel's id
	size_t from = 0, to = 0; // the draw commands of this frame's tags (the names read from drawn text skip them)
	bool standing = true; // (the setting: over every vessel at rest; off: over the hovered one alone)
};

} // namespace lab
