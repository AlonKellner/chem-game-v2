#pragma once
// A session's record of what was measured (GAME_SPEC §13, A record's readings; §18 D4): after each command, what instruments read of
// each vessel and when the lab warned, each with its resolution. A session's digests say whether its state is the
// same to the bit; these say, where it is not, whether anything a player could read has moved. Used by `chem_tool
// run --record` and `--check`, and by the landing's re-record (tools/land.py).
#include "lab/converge.hpp"
#include "lab/lab.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace lab {

// a warning's or a danger's time is read to this, s (a design value: a person timing an event by the lab's clock)
inline constexpr double RECORD_NOTICE_SECONDS = 1.0;

// What a record holds of a lab: `converge_readings` (each vessel's temperature, pH, pressure, conductivity and each
// substance's mass by phase), and each warning and danger so far by its place among them: "warning 2 s", its time.
ConvergeReadings record_readings(const LabView &view);
// the readings as a JSON object, name -> [value, resolution] or [value, resolution, true] where it is relative
std::string record_readings_json(const ConvergeReadings &readings);
// one line of a record: {"i", "do", "readings"}
std::string record_line(int index, std::string_view what, std::string_view readings_json);

// one reading that is not what was recorded: after which command, its name, both values and their difference in
// its resolutions (a reading only one side has is nought on the other)
struct RecordMoved {
	int command = 0;
	std::string what, name;
	double recorded = 0.0, now = 0.0, resolutions = 0.0;
};
struct RecordDifference {
	bool comparable = true; // false: the two are not of the same commands, or a line is no record's
	std::string why;
	double worst = 0.0; // the largest difference, in resolutions: over 1, a reading moved beyond what its instrument tells
	size_t beyond = 0; // how many moved by more than a resolution
	std::vector<RecordMoved> moved; // every reading that differs at all, the largest first
};
// two records (each a text of lines, as `record_line` writes them) compared reading by reading
RecordDifference record_compare(std::string_view recorded, std::string_view now);
// the readings that moved, the largest `most` of them, as a table to read
std::string record_table(const RecordDifference &difference, size_t most = 20);

} // namespace lab
