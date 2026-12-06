#pragma once

#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json.hpp>

// Limits a file declares (GAME_SPEC §13.10, Stage 214; R-ED-7, R-ED-8): what a bench, a tutorial or a catalogue's
// entry keeps from view while it is open. The game is unlimited by default; each limit here at its default is no
// limit. Limits guard an honest student's view, not the truth: the C API, saves and journals keep it.
namespace lab {

struct Limits {
	bool debug = true; // false: no debug panel, no export from it
	bool instruments = false; // readings by instruments (§13, Readings), from any of the files
	std::set<std::string> withheld; // quantities (a Quantity's `what`) no readout shows and the notebook does not take
	bool card_values = true; // false: a tutorial's or a goal's card shows no live value
	bool sensing = false; // true: monitors, controllers and goals read what an instrument reads
	bool report_truth = true; // false ("never"): a checked report says right or wrong, not the truth
	double speed_most = 1e6; // the clock no faster than this
	std::optional<std::vector<std::string>> supplies; // the cabinet only these, by id
	bool per_student = false; // the seed from the course, the assignment and the student
	bool per_group = false; // (Stage 229) the seed from the course, the assignment and the group: one bench a group
	std::string course, assignment, student;
	std::string group; // (Stage 229) the group's id (a per-group bench's; its student names the member)

	bool operator==(const Limits &) const = default;
	bool none() const { return *this == Limits{}; }
	// a quantity the file withholds
	bool withholds(const std::string &what) const { return withheld.count(what) > 0; }
};

// A file's `limits` (checked against its format before): false, with why, where a value is not one
bool limits_from(const nlohmann::json &j, Limits &out, std::string &why);
// Written back: only the limits that are not their default
nlohmann::json limits_json(const Limits &l);
// The strictest of two (GAME_SPEC §13.10, the user's choice): a limit on in either is on; the least speed; the
// supplies' lists intersected; a seed per student over one per group over a shared one (Stage 229). The names
// (course, assignment, student, group) are `a`'s where it has them, else `b`'s.
Limits strictest(const Limits &a, const Limits &b);

// A file's own limits (a bench's, a tutorial's, an entry's: its `limits`, none where it declares none)
bool limits_of(const nlohmann::json &file, Limits &out, std::string &why);
// A bench as it is opened under more limits (its own and `more`, the strictest; the names `more`'s where it has them: an entry's over its tutorial's over its bench's):
// the text to open, the same text where `more` adds nothing; "" with why where its limits are not limits
std::string bench_limited(std::string_view bench_json, const Limits &more, std::string &why);

// A catalogue's entry's bench as the screen opens it: the entry's and its tutorial's limits joined into the bench's
// (the strictest), and a student's seed's assignment the entry's id unless a file names one; "" with why where a file's
// limits are not limits
std::string entry_bench(const nlohmann::json &entry, const std::string &bench_json, const std::string &tutorial_json, std::string &why);
// A bench's text as it opens for a student (its limits' student, where it asks for a seed per student or per group and
// names none; Stage 229: its group too, where it asks for one per group and names none); the same text otherwise, or
// for no one
std::string bench_as(const std::string &bench_json, const std::string &student, const std::string &group = {});
// (Stage 229) whom a bench asks for before it opens: a per-student bench naming no student its student; a per-group
// one naming no group its group, and its student
bool asks_student(const Limits &l);
bool asks_group(const Limits &l);

// A student's seed (§13.10): the first eight bytes, little-endian, of SHA-256 over "chem-student-seed/1" and the three,
// each ended by a zero byte. The same three give the same seed on every machine.
uint64_t student_seed(const std::string &course, const std::string &assignment, const std::string &student);
// (Stage 229) A group's seed: the same over "chem-group-seed/1", the course, the assignment and the group. Every member
// of a group opens the same bench (D17).
uint64_t group_seed(const std::string &course, const std::string &assignment, const std::string &group);

} // namespace lab
