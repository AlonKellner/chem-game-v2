#pragma once

#include "chemdata/tables.hpp"
#include "lab/lab.hpp"
#include "lab/procedure.hpp"
#include "lab/tables.hpp"

#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

// The lab journal (Stage 186, GAME_SPEC §13.9, docs/TDD_186_JOURNAL.md; R-EXP-2): everything done to a lab, as JSON
// lines ("chem-journal/1"), that replays to the same state bit for bit (D5).
namespace lab {

// The writer. Set on a lab (Lab::set_journal), it is told of every command, run, advance and setting the lab takes; a
// screen that records (Ui::record) tells it of every lab that replaces its own, and takes checkpoints. Not state.
// Thread-safe: a screen's stepping thread writes while its own thread may take the text.
class Journal {
public:
	// the header: this build, the tables' hash, the host ("chem_tool", a test's name, an engine's host) and the architecture
	// (Stage 238) and the player's name, where the settings give one
	Journal(std::string_view host, const Lab &lab, std::string_view player = {});

	// (a command's digest is its cost: about 2 ms) written after every command (0, as opened), or only where `ticks` of
	// the lab's clock have passed since the last digest written, and after every refusal: a screen's hand pours with a
	// command a frame (Ui::record: a quarter of a second). A replay holds what runs between to the next digest.
	void set_digest_every(int64_t ticks);

	// (the lab's own calls: Lab::command, run, advance, set_step_ticks, set_guide_limits)
	void command(std::string_view text, bool ok, const Lab &lab);
	// (Stage 205) a command about to run: the lab's clock, and the vessels it names where matter moves, read for the
	// procedure (Lab::command, before it runs)
	void commanding(std::string_view text, const Lab &lab);
	void ran(int64_t ticks, const Lab::RunOptions &options, int64_t done);
	void advanced(int64_t steps);
	void paced(int64_t step_ticks);
	void guided(const std::vector<double> &limits, double gas = -1.0); // (Stage 195: `gas` kept where set)
	void failed(std::string_view why);

	// the lab placed where another was (or the first): its save, why ("open", "load", "reset", "choose", "rollback");
	// (Stage 1482, GAME_SPEC §13.7 "A puzzle's report") the puzzle it is the bench of ("": none), written on the record
	// ("puzzle") and kept as the scope of every record and procedure entry after it, to the next lab placed
	void opened(const Lab &lab, std::string_view why, std::string_view puzzle = {});
	// the lab's save and digest, where a replay seeks from
	// (Stage 196) with the screen's work (chem-screen/1, as JSON) where a screen takes it; the replay reads the lab's alone
	// (Stage 200) and the screen's frame (its clock, what it owes: JSON), where a screen replay seeks from
	void checkpoint(const Lab &lab, std::string_view screen = {}, std::string_view frame = {});

	// (Stage 200, the screen's layer: a screen that records tells of these; the lab's replay passes them by)
	// one input: its kind ("p" pointer, "k" key, "z" zoom, "v" pan, "o" the view reset to the first view, "w" the view
	// whole: Stage 290) and its numbers
	void input(std::string_view kind, const std::vector<double> &values);
	// a frame of the screen: its length, and the ticks it ran where something cut it short of what it owed (-1: not)
	void framed(double seconds, int64_t cut);
	// the screen's work as it stands (chem-screen/1, JSON): where a screen replay begins
	void screen(std::string_view screen_json, std::string_view frame = {});
	// the lab's digest and its save's SHA-256: what the journal ends at
	void mark(const Lab &lab, std::string_view by = {}); // (Stage 205) by: "submit", the notebook's press

	// the text written since the last take (all of it, the first time)
	std::string take();
	// every line written, the header first
	std::string text() const;
	// the records written (the header not counted)
	size_t records() const;
	// (Stage 205) what the procedure is written from: each command since the lab was opened (a lab placed by `open`,
	// `choose` or `reset` begins it again), like ones in a row kept as one; not taken with the text
	std::vector<ProcedureEntry> procedure() const;
	void clear_procedure(); // (a screen's work placed: what it holds is the procedure before)
	// (Stage 1482) every entry done on the puzzle's benches since the journal began, all its visits, never cleared by a
	// placing (a puzzle's report counts it)
	std::vector<ProcedureEntry> procedure_of(std::string_view puzzle) const;

private:
	void line(std::string text);
	void flush_run(); // the run held open, written
	void flush_frames(); // (Stage 200) the frames held open, written
	mutable std::mutex mutex_;
	std::string text_;
	size_t taken_ = 0, records_ = 0;
	// a whole run held open: another at the same longest, with nothing between, adds to it
	bool open_run_ = false;
	int64_t digest_every_ = 0, digested_at_ = -1; // (the lab's clock at the last digest written; -1: none)
	int64_t run_ticks_ = 0, run_longest_ = 0;
	std::vector<Watch> run_until_; // (Stage 404) what the run held open watches for
	// (Stage 200) frames held open: a length, how many of it, the ticks a cut one ran (-1: not cut), and so on
	std::vector<double> frames_;
	// (Stage 205) the procedure, and the command about to run: its clock and its vessels as they were
	std::vector<ProcedureEntry> procedure_;
	int64_t commanding_ticks_ = -1;
	std::vector<ProcedureEntry::Held> commanding_held_;
	// (Stage 1482) the puzzle the lab placed last is the bench of ("": none), and each puzzle's entries, all its visits
	std::string puzzle_;
	std::map<std::string, std::vector<ProcedureEntry>, std::less<>> puzzles_;
};

// (Stage 1482, GAME_SPEC §13.7 "A puzzle's report") a puzzle's own journal from the whole: its header, then each run of
// records from an `open` naming the puzzle to the next `open` that does not ("" where none names it). It begins at a lab
// placed, with its save, so it replays alone
std::string journal_of(std::string_view journal, std::string_view puzzle);

// The replay (D5): a journal's records applied, in order, to a lab of its own, each held to what it recorded.
class Replay {
public:
	// the journal read: its header's format, its build's tables. null, with why, when it is not one
	static std::unique_ptr<Replay> open(std::string_view journal, std::string &why);
	// (Stage 1225, GAME_SPEC §4.1 "A model"; MODELS.md §6) replayed on `on`, the model chosen (its labs loaded on them).
	// Its digests, saves and answers are compared only where the journal was made on the same model, under the same
	// engine MAJOR.MINOR (an older journal, with none: on the official, any version); under another it plays, warns
	// (warning()) and compares nothing. Another table set is warned of, never refused
	static std::unique_ptr<Replay> open(std::string_view journal, std::string &why, const Tables &on);

	// every step against every invariant (off as opened, as the screen runs all but a frame's first)
	void set_checking(bool on) { checking_ = on; }

	// the next record applied: false at the end, or where it differs from what it recorded (`difference()`)
	bool step();
	// records applied until `n` are (or one differs)
	bool step_to(size_t n);
	// from the last `open` or checkpoint at or before `ticks` (the lab's clock), then forward to it
	bool seek(int64_t ticks);
	// every record: true where each is reproduced
	bool verify();
	// (Stage 822) records applied until the lab's clock is `ticks` (a failure's "from_ticks": where its step began): the
	// run that would pass it is run to it alone (a screen's frames, held open as one run, split where that step began);
	// a command whose own steps would pass it is left unapplied (the lab as that command began). True where the clock
	// is then `ticks`
	bool run_to(int64_t ticks);

	size_t at() const { return at_; } // the records applied
	size_t size() const { return records_.size(); }
	// the line (from 1, the header's) of the record at `n` (from 0)
	size_t line_of(size_t n) const { return n + 2; }
	// the first difference: what differed ("" while none has), at which record, the checkpoint before it, and the last
	// record whose digest or save agreed (what differs lies after it: a command's digest may be written only now and then)
	const std::string &difference() const { return difference_; }
	size_t differs_at() const { return differs_at_; }
	size_t checkpoint_before() const { return checkpoint_before_; }
	size_t last_agreed() const { return last_agreed_; }
	// the header's build (another build's journal is advisory: its steps may be another's)
	const std::string &build() const { return build_; }
	// (Stage 1225) whether it is held to what it recorded (made on the model it is played on, under this engine); what
	// is said where it is not ("" where it is); the model it was made on (an older journal's: id "official", no version)
	bool compares() const { return compares_; }
	const std::string &warning() const { return warning_; }
	const chemdata::ModelName &made_on() const { return made_; }
	// the lab as replayed so far (null before the first `open`)
	Lab *lab() { return lab_.get(); }

private:
	bool apply(size_t n);
	bool differs(size_t n, std::string what);
	std::vector<std::string> records_;
	std::unique_ptr<Lab> lab_;
	bool broken_ = false; // a `fail` replayed: the lab took nothing more until the next `open`
	bool checking_ = false;
	size_t at_ = 0;
	std::string difference_;
	size_t differs_at_ = 0, checkpoint_before_ = 0, last_agreed_ = 0;
	std::string build_;
	Tables on_; // (Stage 1225) what its labs are loaded on
	bool compares_ = true;
	std::string warning_;
	chemdata::ModelName made_;
};

} // namespace lab
