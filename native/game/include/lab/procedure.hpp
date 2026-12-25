#pragma once

#include "lab/report_doc.hpp"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// The procedure (Stage 205, GAME_SPEC §13.9, docs/TDD_205_LAB_REPORT.md §2.3): what was done to a lab, as a lab report
// tells it, from what its journal kept of each command.
namespace lab {

class Lab;

// A command as it ran: the lab's clock then (and, for a run of like commands kept as one, its last), the command, and
// for each vessel it names where matter moves, its contents before and after
struct ProcedureEntry {
	struct Held {
		std::string item;
		double before_g = 0.0, after_g = 0.0; // what it holds, its wall not counted
		double before_ml = 0.0, after_ml = 0.0; // its liquid
		std::string what; // the species it holds most of (not a gas), before
		bool operator==(const Held &) const = default;
	};
	int64_t ticks = 0, until = 0;
	int count = 1; // like commands in a row, kept as one (a hand's pour: a command a frame)
	std::string command; // as given (JSON)
	bool ok = true;
	std::string reason; // refused: why, in English
	std::vector<Held> held;
	std::string puzzle; // (Stage 1482) the puzzle whose bench it was done on ("": the free bench, an experiment)
	bool operator==(const ProcedureEntry &) const = default;
};

// whether a command's vessels are read before and after it (where matter moves; not a hand's pour's frames, which
// are read where it begins and ends)
bool procedure_reads(std::string_view command_json);
// each vessel the command names, as it stands now (its contents)
std::vector<ProcedureEntry::Held> procedure_held(std::string_view command_json, const Lab &lab);
// an entry added to a procedure: kept as one with the last where it is the same command again (a hand's pour at its
// rate, a setting moved by hand, a refusal repeated)
void procedure_add(std::vector<ProcedureEntry> &procedure, ProcedureEntry entry);

// as the screen's work keeps them (chem-screen/1's `procedure`), and back
std::string procedure_json(const std::vector<ProcedureEntry> &procedure);
bool procedure_from_json(std::string_view json_text, std::vector<ProcedureEntry> &out, std::string &why);

// The procedure as a lab report writes it: a line a step, like steps merged (a pour from its hold to its end, a stir
// from its start to its end), each with the lab's time from and to
struct ProcedureLine {
	int64_t from = 0, to = 0;
	doc::Runs runs;
};
std::vector<ProcedureLine> procedure_lines(const std::vector<ProcedureEntry> &procedure);
// one command in words, as a step of its own ("tared balance")
doc::Runs procedure_worded(std::string_view command_json);
// the lab's clock as a report writes it: m:ss, or h:mm:ss past an hour
std::string clock_text(int64_t ticks);

// (Stage 222; here since Stage 231) A procedure as steps: each command run a word, its verb and the items it names
// ("take jar", "pour jar flask"; where, how much and how fast left out), a run of the same word one; refused commands
// left out. Two runs' steps compared by their edit distance: where they part (T-COM-5's comparisons)
std::vector<std::string> procedure_steps(const std::vector<ProcedureEntry> &procedure);
struct ProcedureDistance {
	int distance = 0;
	double share = 0.0; // of the longer
	std::vector<std::string> missed, added; // `b`'s steps `a` did not take; steps `a` took that `b` has not
};
ProcedureDistance procedure_distance(const std::vector<std::string> &a, const std::vector<std::string> &b);
// (Stage 249, GAME_SPEC §13.16) the alignment the distance is the cost of, in order: a row a step of each (`same`: one
// word), or of one alone (the other -1); the rows not `same` are the distance
struct StepRow {
	int a = -1, b = -1;
	bool same = false;
	bool operator==(const StepRow &) const = default;
};
std::vector<StepRow> procedure_alignment(const std::vector<std::string> &a, const std::vector<std::string> &b);
// where two runs part: the first row that is not the same step (the rows' count where none is)
size_t procedure_parting(const std::vector<StepRow> &rows);

} // namespace lab
