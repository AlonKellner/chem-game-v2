#pragma once
// An equation's letters coloured by the molecule their atoms came from (Stage 1846, GAME_SPEC §13.24 "Atoms and where they
// came from"): two colourings, each fading into the other. In the first each molecule on the left has a colour and the right's
// letters take it; in the second each on the right has one and the left's letters take it. A letter of several sources is
// drawn in as many upright strips. AT2 (§18): no colour changes at once.
#include "lab/text_spans.hpp"

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace chem {
class SpeciesTable;
}

namespace lab::atoms {

// the left's colours and the right's, by a term's place: apart to an eye without one of the three cones too, all seen on a
// card, none the goals' green or red, none of one side's on the other (test_atom_tints_1846.cpp)
inline constexpr std::array<uint32_t, 5> LEFT_INKS{ 0xf68c11ffu, 0xa17ff5ffu, 0x91c3f6ffu, 0xeead89ffu, 0x49a8b3ffu };
inline constexpr std::array<uint32_t, 3> RIGHT_INKS{ 0x7195e8ffu, 0xc5c619ffu, 0x4dece4ffu };
// (Stage 1873) each one's twin on a white card (look B): its hue, dark enough to be read there, held to the same rules
inline constexpr std::array<uint32_t, 5> LEFT_ON_WHITE{ 0x945619ffu, 0x6b0ed1ffu, 0x01335bffu, 0x67310dffu, 0x1a6f78ffu };
inline constexpr std::array<uint32_t, 3> RIGHT_ON_WHITE{ 0x030c71ffu, 0x616219ffu, 0x225855ffu };
uint32_t on_white(uint32_t ink); // an ink's twin (its alpha kept); any other colour as it is
inline constexpr double STILL_S = 3.0, TURN_S = 1.0; // a colouring stands, then fades into the other

// the second colouring's part, `t` seconds after the first came: 0, up over TURN_S, 1, down again
double second_at(double t);
// whether the colours turn at `t`, or within `soon` of it
bool turning(double t, double soon);

// Tints an equation's runs (signs::equation_runs', lab::equation_runs'); their layout is as it was. False, and nothing
// tinted, where there is nothing to tell, a side has more terms than colours, or the runs do not show the whole equation
bool tint(std::vector<typeset::Run> &runs, std::string_view equation, const chem::SpeciesTable &table);

// how much of the colours is shown (0: the run's own ink), and how much of them is the second colouring
struct Glow {
	float share = 0.0f;
	double second = 0.0;
	bool white = false; // (Stage 1873) the letters stand on a white card: the twins, from look B's ink
};

// a laid run as it is painted: whole, or a piece a tint, each strip of a letter a piece of its own (the `part`th of `parts`)
struct Piece {
	float x = 0.0f;
	std::string text;
	uint32_t color = 0;
	int part = 0, parts = 1;
};
std::vector<Piece> pieces(const typeset::Run &run, const typeset::Placed &at, const Glow &glow);

// AT2 (§18): frame by frame, from the first colouring and no colour, neither part leaves 0 to 1 nor moves by more than a
// frame's own; "" where it holds, else what fails (starting "AT2")
std::string check_AT2(std::span<const Glow> frames, double frame_s);

} // namespace lab::atoms
