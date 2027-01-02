#pragma once

#include "lab/smell.hpp"

#include <array>
#include <span>
#include <string>
#include <utility>
#include <vector>

// A smell as it is shown (T-SMELL-7, Stage 1992; docs/roadmap/SMELL.md §9, GAME_SPEC §12.5 "The smell at the pointer"): a
// point's sixteen numbers as what the bands' shader draws (tools/smell/viz/bands.glsl), its strength as an opacity and in
// words, its words, the pulse of its pleasantness. Pure: the host's seconds are handed in (decision 19), and no state,
// digest or save knows of any of it. The overlay (T-SMELL-8) takes the same.
namespace lab::smell {

// what the shader takes of a look (procedural.py's order: scale, teeth, direction, curl, wiggle, point, breakup, rough, cover)
inline constexpr size_t KNOBS = 9;
struct Look {
	std::array<double, KNOBS> knobs{};
	std::array<double, 3> back{}, front{}; // sRGB, 0 to 1
	double soft = 0.0, after = 0.0; // the edge's two softnesses, in the field's units (procedural.soft_of)
};
Look look_of(const std::array<double, SMELL_NUMBERS> &numbers);
// three colour numbers as sRGB (looks.colour_lab, OKLab to sRGB)
std::array<double, 3> colour_of(double lightness, double a, double b);

inline constexpr double DIRECTION = 0.15; // the bands' one direction (learned.FIXED)
inline constexpr double ROOM_LEVEL = 0.33; // the standard room smell level (the user's review, decision 24)
inline constexpr double LEAST = 0.02; // an intensity under this is no smell to show (a nose finds it less than once in fifty)
inline constexpr std::array<double, 2> SPEEDS{ 0.11, 0.07 }; // the look's units a host second, across the bands and along them
inline constexpr double PULSE_S = 3.0, PULSE_UP_S = 1.0; // from one pulse of the tint to the next, and how long it is there

// how strongly it is shown, 0 to 1, "as the frame's brightness" (decision 12): its intensity over the room's level, or over
// the strongest in view where that is above it
double shown(double intensity, double strongest);
// the pulse at `t` host seconds since the smell came, 0 to 1 (procedural.pulse)
double pulse(double t);

// its strength in words (by its intensity, so the same whatever else is in view): "barely there" to "overpowering"
const char *level_word(double intensity);
// its pleasantness in words: "foul", "unpleasant", "", "pleasant", "lovely" (none near the middle)
const char *pleasant_word(double pleasantness);
// its words, at most `most`, each once: its parts' by how much of the smell each is, a word said early in its row before one
// said late; `like`: the strongest part's words are another's, or it has none and only a likeness
struct Words {
	std::vector<std::string> words;
	std::string like;
	bool stings = false; // an irritant is smelled
	std::string line() const; // "sharp, sour"; "like butane"; "no words for it"
};
Words words_of(const Point &p, std::span<const Part> parts, size_t most = 4);

} // namespace lab::smell
