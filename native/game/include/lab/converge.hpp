#pragma once
// Convergence (Stage 116; GAME_SPEC §3, the user's contract: a measured result at long steps as at short ones): a
// session played at steps of a given length, and what an instrument reads of each vessel after each command, so two
// lengths' runs are compared in the instruments' resolutions. Used by `chem_tool converge` and the gate's test.
#include "lab/lab.hpp"

#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace lab {

// one reading of an item and its instrument's resolution (relative: a share of the reading)
struct ConvergeReading {
	double value = 0.0, resolution = 1.0;
	bool relative = false;
};
// by name: "flask celsius", "flask water l g"
using ConvergeReadings = std::map<std::string, ConvergeReading>;

// what instruments read of each vessel in the room: its temperature to 0.1 C, its pH to 0.01, its pressure to 0.1 kPa,
// its conductivity to 0.5 %, each substance's mass in each phase to 0.01 g
ConvergeReadings converge_readings(const LabView &view);

// (Stage 173) how far `read` stands from `reference`, in the reference's resolutions (a relative one of the reading
// itself, 1e-9 at least, as converge_compare's), and which reading stands farthest ("flask pH 7.21 for 7.57"). A
// substance one of them holds none of is nought grams there; a pH or a conductivity one of them has none of (a vessel
// with no solution) is not read.
double converge_apart(const ConvergeReadings &reference, const ConvergeReadings &read, std::string *where = nullptr);

struct ConvergeRun {
	std::vector<ConvergeReadings> after; // after each command
	int64_t steps = 0;
	double ms = 0.0;
	std::string failed; // the command refused, and why; "" when the run played
};

// A session's bench and its script (a JSON array of commands), played at steps of `ticks`: every wait to its seconds
// exactly (its whole steps, then one of what is left), every other command's own steps at 1/60 s, so the runs at two
// lengths differ in their waits alone. `ticks` 0: every wait in the lab's own guided steps (Stage 117).
// `setup`, if given, is applied to the lab as it opens (the guide's limits: chem_tool converge's calibration, M4's
// self-test).
ConvergeRun converge_play(std::string_view bench_json, std::string_view script_json, int64_t ticks, const std::function<void(Lab &)> &setup = {});

// the largest difference between two runs' readings after the same command, in resolutions, and where (`label` names
// the commands: their "do")
struct ConvergeDifference {
	double worst = 0.0;
	std::string where;
};
ConvergeDifference converge_compare(const ConvergeRun &reference, const ConvergeRun &run, std::string_view script_json);

} // namespace lab
