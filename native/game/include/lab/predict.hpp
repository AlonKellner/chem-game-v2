#pragma once
// The calculator's prediction (Stage 1391, GAME_SPEC §13.32; the user's item 51, "a chemistry calculator, which given two
// molecules tells me their reaction"; the inbox's q1384): given two substances and conditions, what the bench itself does
// with them. A hidden test tube: a fresh Lab with one vessel, opened from a bench as any bench is (no path of its own, no
// table of rules), run on the kernel the bench runs, its net processes read as the reaction signs make them (§13.24) but
// over the whole run (Lab::keep_totals). Where none joins the two, why not, in three kinds, each with its numbers and
// where they come from (data/sources.json): (a) the lab knows no process that joins them; (b) one would, slowly (the
// tube run an hour at 25 and at 80 C); (c) it goes back (its K from its own Gibbs energy). No screen: a later stage draws
// it. Run off the frame: `Job` runs one on a worker thread of its own (start, poll, result).
#include "lab/compendium.hpp"
#include "lab/compendium_page.hpp"
#include "lab/reference_tables.hpp"
#include "lab/lab.hpp"
#include "lab/tables.hpp"

#include <atomic>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace chemdata {
class Sources;
}

namespace lab::predict {

// a process is seen where it turned at least this share of its scarcer reactant over the run, and SEEN_MOL
inline constexpr double SEEN_SHARE = 0.01;
inline constexpr double SEEN_MOL = 1.0e-6;
// (b) how long the slow tube runs, s, and its hot temperature, C
inline constexpr double SLOW_SECONDS = 3600.0;
inline constexpr double SLOW_COLD_C = 25.0, SLOW_HOT_C = 80.0;
// the hidden tube's second substance, dissolved, is carried in this share of the water (the tube holds the rest); a
// solid or a liquid goes in dry, as it is
inline constexpr double CARRIER_SHARE = 0.1;
// a process's key (CP1): the formulas of its terms of at least this share of its largest, each side
inline constexpr double KEY_SHARE = 0.05;
// CP1's tolerance, fixed before any pair was run (docs/TDD_1391_CALCULATOR.md): a process's share of its scarcer
// reactant within 5 points, or a tenth of the larger share, whichever is wider
inline constexpr double CP1_POINTS = 0.05, CP1_SHARE = 0.10;

// what is asked: two substances (species ids) and the conditions. As given: 25 C, 0.1 mol of each in 1 kg of water
// (0.1 mol/kg), the room at 1 atm, 10 lab minutes; `add` "acid" (hydrochloric acid) or "base" (sodium hydroxide),
// `add_mol` of it, or "" none
struct Ask {
	std::string a, b;
	double celsius = 25.0;
	double mol_a = 0.1, mol_b = 0.1;
	double water_g = 1000.0;
	double seconds = 600.0;
	std::string add;
	double add_mol = 0.1;
};
// an Ask from JSON ({"a": ..., "b": ..., "celsius", "mol_a", "mol_b", "water_g", "seconds", "add", "add_mol"}); false
// with why where it is not one
bool read_ask(std::string_view json, Ask &out, std::string &why);
// the species met, from a JSON array of their ids (the C API's); false with why where it is not one
bool read_met(std::string_view json, compendium::Memory &out, std::string &why);

// where a number comes from: a value's path as data/sources.json names it, and (Sources given) its entry's class and words
struct Cite {
	std::string path;
	std::string kind; // "measured", "calibrated", "estimated", "design"; "" where no entry says (or none was given)
	std::string said;
};

// what a process forms: a species, its phase (s, l, g; a dissolved), what it does ("falls out", "leaves as a gas", ""),
// and whether the player has met it (false: the screen draws its name without its card until it is opened)
struct Formed {
	std::string species, formula;
	char phase = 'a';
	std::string does;
	bool met = true;
};

// a net process over the whole run, as a sign makes one (§13.24)
struct Process {
	std::string equation, ionic; // in formula units where it can be, and in ions
	bool whole = true;
	std::vector<std::string> reactions; // the kernel's, by id
	std::vector<std::pair<std::string, double>> changes; // species id, mol over the run (formed positive)
	std::vector<std::string> took, made; // its key: the formulas consumed and formed (terms of KEY_SHARE of its largest)
	double mol = 0.0; // moles of its equation as shown
	std::string scarcer; // the reactant it used the most of, as a share
	double share = 0.0; // how far it went: of its scarcer reactant, what it took over that and what is left of it
	std::optional<double> heat_kj_mol; // per mole of its equation; none: not known (§13.24)
	std::vector<Formed> formed;
	bool seen = false; // SEEN_SHARE and SEEN_MOL
	bool joins = false; // it takes of both substances asked (of what each is or makes in water)
};

enum class Kind {
	refused, // not asked: why says (a substance the tables have not, an ion alone, one not met)
	reacts, // a process seen joins the two
	unknown, // (a) no reaction the lab knows joins them
	slow, // (b) one would, slowly
	back, // (c) it goes back
};
const char *name_of(Kind k);

struct Result {
	Kind kind = Kind::refused;
	std::string why; // refused: why; else the verdict in words
	std::vector<std::string> unmet; // refused: the substances asked that are not met
	std::vector<Process> processes; // every net process of the tube (each substance's own dissolving too), seen or not
	// (b), (c): the reaction that would join them (the kernel's id) and its equation
	std::string reaction, reaction_equation;
	int reactions_searched = 0; // (a): the lab's reactions looked through
	double share_cold = 0.0, share_hot = 0.0; // (b): how far it goes in SLOW_SECONDS at SLOW_COLD_C and SLOW_HOT_C
	double log10_k = std::nan(""), log10_q = std::nan(""); // (c): its K at the asked temperature, and Q as asked (molalities)
	std::vector<Cite> sources; // what the verdict's numbers stand on
	std::string colour_start, colour_end; // daylight through the tube's liquid, named (§13.5); "" where it has none
	// what it cost: the tubes run (1, or 3 with (b)), their steps, the lab seconds run
	int tubes = 0;
	int64_t steps = 0;
	double lab_seconds = 0.0;
};

// the prediction, on TABLES (the bench's: the same kernel and the same data); MET where the screen asks (null: anything
// may be asked), SOURCES the numbers' (null: paths alone). Pure: nothing outside it changes
Result predict(const Ask &ask, const Tables &tables, const compendium::Memory *met = nullptr, const chemdata::Sources *sources = nullptr);
std::string to_json(const Result &r);

// ---- what a lab did, as the calculator tells it (the hidden tube's, and a bench's: CP1)
// mol of each species over ITEMS' contents now
std::map<std::string, double> held(const Lab &lab, std::span<const std::string> items);
// the net processes a lab kept (Lab::keep_totals) over ITEMS' cells; START what the items held as it began
std::vector<Process> processes_of(const Lab &lab, std::span<const std::string> items, const std::map<std::string, double> &start, const compendium::Memory *met = nullptr);
// what a substance is or makes in water by the lab's own reactions (itself, a retired unit's ions, and what any reaction
// one side of which it holds alone with water makes, again and again; an acid's own hydrogen ion and a base's hydroxide ion too, Stage 1544)
std::set<int32_t> family(const chem::SpeciesTable &table, std::span<const chem::Reaction> reactions, chem::SpeciesId s);
// marks each process that takes of both families (of what one is or makes and the other not)
void mark_joins(const chem::SpeciesTable &table, std::span<const chem::Reaction> reactions, std::string_view a, std::string_view b, std::vector<Process> &processes);

// CP1 (§18): the calculator's prediction is the bench's own: each process that joins the two (`joins`), seen on either
// side, is on the other, by its key, and the shares of their scarcer reactants are within CP1_POINTS, or CP1_SHARE of the
// larger. "" where it holds. `joining_only` false: every process seen (the room's carbon dioxide taken up, water
// evaporating, each one's own dissolving: what the vessel and the way the two are put together decide as much as they)
std::string check_CP1(std::span<const Process> predicted, std::span<const Process> bench, bool joining_only = true);

// ---- the pairs the data mixes (CP1's over many): every two substances a tutorial or puzzle puts in one vessel. A
// vessel's own contents, given together; and, walking a tutorial's play, a drag of one vessel onto another (a pour, a
// pipette taking or giving): what each holds then meets the other's. Water is the tube's own and pairs with nothing
struct Pair {
	std::string a, b; // a < b
	std::string where; // the first file it was found in
	bool operator<(const Pair &o) const { return std::tie(a, b) < std::tie(o.a, o.b); }
};
std::vector<Pair> pairs_mixed(std::string_view tutorial_json, std::string_view bench_json, std::string_view where);

// ---- (§13.32, the inbox's condition e) whether a bench offers the calculator: its "tools" where it says ("calculator"
// among them), else on everywhere but in a puzzle (Stage 1433: lab::reftab::given's rule, read for every aid alike)
using Where = reftab::Where;
bool calculator_allowed(std::string_view bench_json, Where where);

// ---- (Stage 1404, §13.32) what the screen draws of it
// why a substance may not be asked about ("" it may: a substance the tables have, no ion alone, no gas, not water, no wall)
std::string refused(const chem::SpeciesTable &table, std::string_view id);
// how each goes into the tube, in words, as tube_bench sets it out: "silver nitrate in 0.9 kg of water; table salt
// poured in, dissolved in 0.1 kg of water" (NAME: a species' name as the screen gives it)
std::string how_added(const chem::SpeciesTable &table, const Ask &ask, const std::function<std::string(std::string_view)> &name);
// a term of an equation as written ("2 NaCl(aq)"): its coefficient ("" for one), its formula and phase, and the species
// it stands for where one is had ("" none: an ion, or a formula unit the table has not): the ones asked first, then one
// of that formula in that phase, then a neutral one of that formula in any (a dissolved salt: the salt), the met first
struct Term {
	std::string coefficient, formula, phase, species;
	bool product = false;
};
std::vector<Term> terms_of(const chem::SpeciesTable &table, std::string_view equation, const Ask &ask, const compendium::Memory *met = nullptr);
// the result's numbers, each a fact with what it stands on (data/sources.json's paths, their entries where the sources
// are given): "predict:share:<n>" and "predict:heat:<n>" of the n-th process shown (`shown`), "predict:reach" (a),
// "predict:cold" and "predict:hot" (b), "predict:k" and "predict:q" (c). The engine's numbers are shown whatever their
// sources: a value without an entry is listed with none
std::vector<page::Fact> facts_of(const Result &r, const Ask &ask, const Tables &tables, const chemdata::Sources *sources);
// the processes the screen shows of a reacting result: those that join the two and were seen, in the tube's order
std::vector<const Process *> shown(const Result &r);
// the notebook's line of a result: a label of at most 24 characters ("AgNO3 + NaCl"), a number and its unit
struct Note {
	std::string label, unit;
	double value = 0.0;
};
Note note_of(const chem::SpeciesTable &table, const Result &r, const Ask &ask);

// ---- a prediction run off the frame: started on a worker thread of its own (an 8 MB stack, as the stepper's), polled,
// its result read once done. The tables (and the sources) are the caller's to keep alive until it is done
class Job {
public:
	// `held` (Stage 1456; a test's, none in play): the worker begins only once it reads false, so a test of what the
	// screen shows while a job runs hangs on no pair's cost. It outlives the job, and is false before the job is ended
	Job(Ask ask, Tables tables, std::optional<compendium::Memory> met = std::nullopt, const chemdata::Sources *sources = nullptr, const std::atomic<bool> *held = nullptr);
	~Job(); // waits for it
	Job(const Job &) = delete;
	Job &operator=(const Job &) = delete;
	bool done() const;
	void wait();
	const Result &result(); // waits where it is not done
	double ms() const; // what it took, wall ms (0 until done)

	struct State;

private:
	std::unique_ptr<State> state_;
};

} // namespace lab::predict
