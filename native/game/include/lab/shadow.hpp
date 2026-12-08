#pragma once
// (Stage 300, GAME_SPEC §13.20, §18 D32) The shadow lab: a pair of labs, the real one and an ideal one (a preset's knobs
// off), one input and one clock. The pair is the real lab's own (Lab::ideal, the command `shadow`); this is what is
// held of it.
#include <cstdint>
#include <string>

namespace lab {

// (D32) what a pair is held to, as it stands after a command or a run
struct PairTrace {
	int64_t real_ticks = 0, ideal_ticks = 0; // each lab's clock
	uint64_t given = 0; // the commands the real lab gave its ideal lab since the pair was made, copied or loaded
	uint64_t taken = 0; // those the ideal lab was given, by anything, since then
	bool broken = false; // either lab failed an invariant: it takes no more, and is held to nothing
};

// (D32) "" where the pair holds: its clocks one, tick for tick, and its ideal lab given what its real lab gave it and
// nothing else; else what does not hold
std::string check_D32(const PairTrace &p);

} // namespace lab
