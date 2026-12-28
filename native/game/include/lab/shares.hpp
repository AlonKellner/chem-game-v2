#pragma once

#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "lab/report_doc.hpp"

// Each reason's share (Stage 332, GAME_SPEC §13.7 Each reason's share, §18 D34; docs/TDD_332_SHARES.md; the roadmap's
// T-KNOB-4, R-KNOB-5): how far an experiment's result is off and why, measured by playing its strict run with its
// reasons (the knobs of the `textbook` preset, or a pair's own) off in every combination, each reason's share its
// Shapley value. Measured ahead (chem_tool shares), kept in data/shares.json (chem-shares/1), shown on the trust page
// and in the lab report's Discussion.
namespace lab::shares {

// a player: one reason (a knob's id), or several as one ("the rest", or a catalogue group's: "heat", ...)
struct Player {
	std::string id; // the knob's id, or the group's name
	std::vector<std::string> knobs; // its knobs (one, its own id, for a knob alone)
	bool operator==(const Player &) const = default;
};

// a report item measured: f(S) its value with the knobs of S off
struct Item {
	std::string label, unit;
	bool error = true; // its value the answer less the truth (false: the truth's value, the item having no answer)
	bool relative = false; // its tolerance relative (the page gives the value of its truth too)
	double truth = 0.0; // the real lab's truth (for a relative item's share of it)
	double tolerance = 0.0; // its report's tolerance, in its unit (a relative one times the truth)
	double real = 0.0, ideal = 0.0; // f(∅), f(P)
	std::vector<double> shares; // one a player, in the players' order
	bool operator==(const Item &) const = default;
};

struct Experiment {
	std::string against; // "textbook", or "pair" (the bench's own shadow)
	std::vector<std::string> reasons; // P as asked: the knobs off in the ideal (those the bench has off already left out)
	std::vector<std::string> subjects; // left on: with one off alone, the tutorial does not play to its end
	std::vector<std::string> untouched; // off alone, no value moved
	std::vector<Player> players;
	std::vector<Item> items;
	int runs = 0; // strict runs played (the players' 2^n, and each reason's alone where they were played)
	std::string unmeasured; // why, where it was not measured ("" where it was)
	bool operator==(const Experiment &) const = default;
};
using Shares = std::map<std::string, Experiment>;

// chem-shares/1: {"format", "note", "experiments": {id: {...}}}; false, with why, for another text
bool read(std::string_view text, Shares &out, std::string &why);
std::string to_json(const Shares &shares);

// (Stage 1660) The first i below n that PLAYS(i) says true of, n where none does; asked in order on `jobs` threads, and none
// begun past one that plays: the same i whatever the threads, for at most jobs - 1 more than the i + 1 it needs.
size_t first_that_plays(size_t n, int jobs, const std::function<bool(size_t)> &plays);

// The Shapley values of n players, from f's value on each of the 2^n sets of them (bit i: player i in): each player's
// marginal f(S ∪ {i}) - f(S) weighed by |S|! (n - |S| - 1)! / n!. They add to f(all) - f(none).
std::vector<double> shapley(int n, const std::vector<double> &f);

// (D34) what is wrong with an experiment's shares ("" where nothing): its items' shares and the method's own add to
// its real value, each reason named once (a player's, a subject or untouched), each a knob of the catalogue, a share a
// player
std::string check_D34(const Experiment &e);

// A strict run's report values, from its golden record's last line (lab/record.hpp's): each item's answer and truth by
// its label (`[value, resolution, relative?]` readings "report: LABEL answer" and "report: LABEL truth")
struct Reported {
	std::optional<double> answer, truth;
	double resolution = 0.0;
	bool relative = false;
};
std::map<std::string, Reported> reported(std::string_view report_line);

// The budget a measure keeps to
struct Budget {
	double cpu_s = 1200.0; // of one experiment, its strict runs' CPU (some twenty minutes of a runner's)
	int most_players = 6; // 2^6 = 64 runs at most
};

// One experiment measured: its catalogue entry read by `read` (its bench, its tutorial), its strict run played as it
// is, then with its reasons off as above (`jobs` runs at once). false, with why, where it cannot be read; an
// experiment that cannot be measured is returned with `unmeasured` said (no tutorial, no item, a run not played).
// The players are chosen by the budget, from one run's CPU (the machine's): where `kept` is the experiment's measure
// as kept, with the same reasons and subjects, its players are kept too, so a measure made again on another machine
// is made the same way.
struct Options {
	Budget budget;
	int jobs = 1;
	const Experiment *kept = nullptr;
	std::function<void(const std::string &)> progress; // each run as it ends
};
bool measure(std::string_view catalogue_json, const std::function<std::optional<std::string>(const std::string &path)> &read, const std::string &id,
		const Options &options, Experiment &out, std::string &why);

// (ctest shares_drift) an experiment's kept shares against its golden record's report line: "" where each item's real
// value is within a tenth of its gap (or a hundredth of its tolerance, the larger) of the record's; else what moved
std::string drift(const Experiment &kept, std::string_view report_line);

// (Stage 416, docs/TDD_416_SHARES_AFTER_THE_LAND.md) the experiments whose shares wait to be measured again after their
// golden record moved (bench/verify/shares_pending.txt): an id a line, its first word; `#` begins a note, a line of
// none is blank. shares_drift holds them to D34 alone; the land's follow-up measures them on main (tools/shares.py)
std::set<std::string> pending_ids(std::string_view text);

// The table a page shows for one item: a row a reason (its label from data/knobs.json, a group's its knobs' labels),
// its share in the item's unit and of the whole; the method's own last. The whole: an error's, the real error (the
// shares and the method's own add to it); a truth's, the gap (the reasons' shares add to it)
struct Row {
	std::string reason;
	double value = 0.0, of_whole = 0.0; // of_whole: a fraction (0 where the whole is 0)
	bool own = false; // the method's own
};
std::vector<Row> rows(const Experiment &e, const Item &item);
// a player's words: a knob's label ("heat lost to the room"), a group's ("the heat knobs: ...", "the rest: ...")
std::string reason_of(const Player &p);

// What a page says of an experiment's shares (the trust page's second section, the lab report's Discussion): a
// paragraph, then a table an item; `shares` null: none measured for it (no entry in data/shares.json)
void blocks(const Experiment *shares, std::vector<doc::Block> &out);

} // namespace lab::shares
