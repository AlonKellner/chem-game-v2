// The calculator's prediction (GAME_SPEC §13.32, §18 CP1; docs/TDD_1391_CALCULATOR.md): two substances in a hidden test
// tube on the bench's own kernel, its net processes over the run as the reaction signs make them; where none joins them,
// why not in three kinds with their numbers and sources; only what was met may be asked; a job off the frame; a bench's
// "tools"; and CP1, the calculator's prediction the bench's own, over every pair the data's tutorials and puzzles mix.
#include "lab/lab.hpp"
#include "lab/palette.hpp"
#include "lab/predict.hpp"
#include "lab/tables.hpp"

#include "chemdata/provenance.hpp"

#include <doctest/doctest.h>
#include "part.hpp"
#include "pupil.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <tuple>
#include <vector>

namespace {

using lab::predict::Ask;
using lab::predict::Kind;
using lab::predict::Process;
using lab::predict::Result;

Result ask(const std::string &a, const std::string &b, const lab::compendium::Memory *met = nullptr, const chemdata::Sources *sources = nullptr) {
	Ask q;
	q.a = a;
	q.b = b;
	return lab::predict::predict(q, lab::builtin_tables(), met, sources);
}

const Process *joining(const Result &r) {
	const auto at = std::find_if(r.processes.begin(), r.processes.end(), [](const Process &p) { return p.joins && p.seen; });
	return at != r.processes.end() ? &*at : nullptr;
}

bool has(const std::string &text, const std::string &part) {
	return text.find(part) != std::string::npos;
}

const chemdata::Sources &sources() {
	static const std::shared_ptr<const chemdata::Sources> s = [] {
		std::string why;
		auto read = chemdata::read_sources(pupil::read("data/sources.json"), chemdata::OFFICIAL, why);
		REQUIRE_MESSAGE(read != nullptr, why);
		return read;
	}();
	return *s;
}

} // namespace

TEST_CASE("calculator: silver nitrate and sodium chloride: silver chloride falls out, all of the scarcer, its heat given out (Stage 1391)") {
	const Result r = ask("silver_nitrate_aq", "sodium_chloride_aq");
	MESSAGE(lab::predict::to_json(r));
	REQUIRE(r.kind == Kind::reacts);
	const Process *p = joining(r);
	REQUIRE(p != nullptr);
	CHECK(p->equation == "NaCl(aq) + AgNO3(aq) -> AgCl(s) + NaNO3(aq)");
	CHECK(has(p->ionic, "Ag+(aq)"));
	CHECK(has(p->ionic, "Cl-(aq)"));
	CHECK(has(p->ionic, "-> AgCl(s)"));
	CHECK(p->share > 0.99); // (the solubility product is 1.8e-10: none is left)
	CHECK(p->mol == doctest::Approx(0.1).epsilon(0.01));
	REQUIRE(p->heat_kj_mol.has_value());
	CHECK(*p->heat_kj_mol == doctest::Approx(-65.5).epsilon(0.02)); // (Σ ν hf: -127.07 - 105.58 - (-167.16) = -65.5 kJ/mol)
	REQUIRE(p->formed.size() >= 1);
	const auto chloride = std::find_if(p->formed.begin(), p->formed.end(), [](const lab::predict::Formed &f) { return f.species == "silver_chloride"; });
	REQUIRE(chloride != p->formed.end());
	CHECK(chloride->does == "falls out");
	CHECK(chloride->met); // (no memory given: everything is met)
	CHECK(r.tubes == 1);
	CHECK(has(r.why, "AgCl falls out"));
}

TEST_CASE("calculator: an acid and a base: water made, its heat the neutralisation's (Stage 1391)") {
	const Result r = ask("hydrochloric_acid_aq", "sodium_hydroxide_aq");
	MESSAGE(r.why);
	REQUIRE(r.kind == Kind::reacts);
	const Process *p = joining(r);
	REQUIRE(p != nullptr);
	CHECK(p->equation == "HCl(aq) + NaOH(aq) -> H2O(l) + NaCl(aq)");
	CHECK(p->share > 0.99);
	REQUIRE(p->heat_kj_mol.has_value());
	CHECK(*p->heat_kj_mol == doctest::Approx(-55.8).epsilon(0.02)); // (the NBS tables' H+ + OH- -> H2O: -55.84 kJ/mol)
}

TEST_CASE("calculator: (a) the lab knows no process that joins them, said as the engine's reach (Stage 1391)") {
	for (const auto &[a, b] : { std::pair{ "pet", "pmma" }, std::pair{ "hydrochloric_acid_aq", "sulfuric_acid_aq" } }) {
		const Result r = ask(a, b);
		MESSAGE(std::string(a), " + ", std::string(b), ": ", r.why);
		CHECK(r.kind == Kind::unknown);
		CHECK(r.reactions_searched == static_cast<int>(lab::builtin_tables().reactions.size()));
		CHECK(has(r.why, "the engine's reach, not a claim about nature"));
		CHECK(joining(r) == nullptr);
		REQUIRE(r.sources.size() == 2);
		CHECK(r.sources[0].path == "reactions.json");
	}
}

TEST_CASE("calculator: (b) iron in hydrochloric acid goes, but slowly: an hour at 25 and at 80 C, by its own rate law (Stage 1391)") {
	// (Stage 1456; Year1's word) the pair was zinc in iron(II) sulfate, slow only while the tube held the zinc as one
	// lump: in Storage's grains its own law turns 49 % of it in the ten minutes. Iron in the acid is slow in grains too
	const Result r = ask("hydrochloric_acid_aq", "iron", nullptr, &sources());
	MESSAGE(lab::predict::to_json(r));
	REQUIRE(r.kind == Kind::slow);
	CHECK(r.reaction == "iron_in_acid");
	CHECK(r.reaction_equation == "Fe(s) + 2 H+(aq) -> Fe2+(aq) + H2(g)");
	CHECK(r.tubes == 3);
	CHECK(r.share_cold > 0.0); // (some 0.9 % of the acid in an hour at 25 C, 89 % at 80 C: its 92 kJ/mol)
	CHECK(r.share_cold < lab::predict::SEEN_SHARE);
	CHECK(r.share_hot > 2.0 * r.share_cold);
	CHECK(has(r.why, "in an hour"));
	// what it stands on: its law's own numbers in data/reactions.json, each with its entry
	REQUIRE(r.sources.size() == 2);
	CHECK(r.sources[0].path == "reactions.json/reactions/iron_in_acid/kinetics/prefactor");
	CHECK(r.sources[1].path == "reactions.json/reactions/iron_in_acid/kinetics/activation_kj");
	for (const lab::predict::Cite &c : r.sources) {
		CHECK_MESSAGE(!c.kind.empty(), c.path);
	}
	// in the ten minutes asked, under what is seen
	for (const Process &p : r.processes) {
		CHECK_MESSAGE(!(p.joins && p.seen), p.ionic);
	}
}

TEST_CASE("calculator: how far a process went is told by what the vessels held of it at the start, never by what came on the way: rusting's hydroxide and the air's oxygen (Stage 890)") {
	// zinc in iron(II) sulfate, and iron in hydrochloric acid: the air's oxygen dissolves and rusts the iron(II), so the
	// tube's processes take oxygen and hydroxide too, each used up as fast as it comes, and FeOH+, a form of the iron(II)
	for (const auto &[a, b] : { std::pair{ "iron_ii_sulfate_aq", "zinc" }, std::pair{ "hydrochloric_acid_aq", "iron" } }) {
		const Result r = ask(a, b);
		REQUIRE(!r.processes.empty());
		for (const Process &p : r.processes) {
			MESSAGE(std::string(b), ": ", p.ionic, "; the scarcer ", p.scarcer, ", ", p.share);
			if (!p.joins) {
				continue;
			}
			for (const char *no : { "hydroxide_ion", "oxygen", "oxygen_aq", "iron_ii_hydroxo_ion" }) {
				CHECK_MESSAGE(p.scarcer != no, b);
			}
			// its share is of the 0.1 mol there at the start (Stage 1456's grains: the zinc goes in minutes, the iron does not)
			for (const auto &[id, mol] : p.changes) {
				if (id == p.scarcer) {
					CHECK(p.share == doctest::Approx(-mol / 0.1).epsilon(0.05));
				}
			}
		}
	}
}

TEST_CASE("calculator: a weak acid joins what its hydrogen ions take, as a strong one does; a salt's metal ion does not (Stage 1544)") {
	// acetic acid with magnesium and with its oxide, tartaric acid with zinc: never "no process joins them"
	for (const auto &[a, b, by] : { std::tuple{ "magnesium", "acetic_acid_aq", "magnesium_in_acid" }, std::tuple{ "magnesium_oxide", "acetic_acid_aq", "magnesium_oxide_dissolution" }, std::tuple{ "zinc", "tartaric_acid_aq", "zinc_in_acid" } }) {
		const Result r = ask(a, b);
		MESSAGE(std::string(a), " + ", std::string(b), ": ", std::string(lab::predict::name_of(r.kind)), "; ", r.why);
		CHECK((r.kind == Kind::reacts || r.kind == Kind::slow));
		if (r.kind == Kind::slow) {
			CHECK(r.reaction == by);
			CHECK(r.share_hot > r.share_cold);
		} else if (const Process *p = joining(r); p != nullptr) {
			CHECK(std::find(p->reactions.begin(), p->reactions.end(), by) != p->reactions.end());
			// told by the acid's 0.1 mol, one hydrogen ion each, not by the few free at a time (93 % of those had passed)
			double solid = 0.0;
			for (const auto &[id, mol] : p->changes) {
				solid = id == a ? -mol : solid;
			}
			REQUIRE(solid > 0.0);
			CHECK(p->scarcer == b);
			CHECK(p->share == doctest::Approx(2.0 * solid / 0.1).epsilon(0.05));
		}
	}
	// a weak acid and a hydroxide that is a solid: what the one gives up meets what the other does
	for (const auto &[a, b] : { std::pair{ "magnesium_hydroxide", "acetic_acid_aq" }, std::pair{ "calcium_hydroxide", "acetic_acid_aq" }, std::pair{ "magnesium_hydroxide", "hydrochloric_acid_aq" } }) {
		const Result r = ask(a, b);
		MESSAGE(std::string(a), " + ", std::string(b), ": ", std::string(lab::predict::name_of(r.kind)), "; ", r.why);
		CHECK(r.kind == Kind::reacts);
		if (std::string(b) == "acetic_acid_aq" && joining(r) != nullptr) { // all of its 0.1 mol, and half of the hydroxide
			CHECK(joining(r)->scarcer == b);
			CHECK(joining(r)->share > 0.98);
		}
	}
	// copper gives no hydrogen to an acid, weak or strong; table salt has none to give
	for (const auto &[a, b] : { std::pair{ "copper", "acetic_acid_aq" }, std::pair{ "magnesium", "sodium_chloride_aq" } }) {
		const Result r = ask(a, b);
		MESSAGE(std::string(a), " + ", std::string(b), ": ", std::string(lab::predict::name_of(r.kind)), "; ", r.why);
		CHECK(r.kind != Kind::reacts);
		CHECK(r.kind != Kind::slow);
	}
	const chem::SpeciesTable &table = *lab::builtin_tables().species;
	const auto gives = [&](const char *id, const char *ion = "hydrogen_ion") { return lab::predict::family(table, lab::builtin_tables().reactions, table.find(id)).count(table.find(ion).index) > 0; };
	for (const char *id : { "copper_hydroxide", "magnesium_hydroxide", "sodium_hydroxide_aq" }) {
		CHECK_MESSAGE(gives(id, "hydroxide_ion"), id);
	}
	for (const char *id : { "magnesium", "sodium_chloride_aq", "acetic_acid_aq", "calcium_carbonate" }) {
		CHECK_MESSAGE(!gives(id, "hydroxide_ion"), id);
	}
	for (const char *id : { "acetic_acid_aq", "phosphoric_acid_aq", "sulfuric_acid_aq", "tartaric_acid_aq" }) {
		CHECK_MESSAGE(gives(id), id);
	}
	for (const char *id : { "sodium_chloride_aq", "sodium_hydroxide_aq", "copper_sulfate_aq", "iron_ii_sulfate_aq", "magnesium_oxide" }) {
		CHECK_MESSAGE(!gives(id), id);
	}
}

TEST_CASE("calculator: (c) table salt and saltpetre: potassium chloride would go back, its K from its own Gibbs energy (Stage 1391)") {
	const Result r = ask("sodium_chloride", "potassium_nitrate_aq", nullptr, &sources());
	MESSAGE(lab::predict::to_json(r));
	REQUIRE(r.kind == Kind::back);
	CHECK(std::isfinite(r.log10_k));
	REQUIRE(std::isfinite(r.log10_q));
	CHECK(r.log10_q > r.log10_k); // (it goes back: what it would make dissolves)
	CHECK(has(r.why, "it goes back"));
	CHECK(has(r.why, "from its own Gibbs energy"));
	// each term's formation enthalpy and entropy, or a salt's dissolving where its thermo is built from it
	REQUIRE(!r.sources.empty());
	for (const lab::predict::Cite &c : r.sources) {
		CHECK_MESSAGE(c.path.rfind("species.json/species/", 0) == 0, c.path);
	}
}

TEST_CASE("calculator: only what was met is asked about, and what forms unmet is flagged (Stage 1391)") {
	lab::compendium::Memory met;
	met.met = { "silver_nitrate_aq" };
	Result r = ask("silver_nitrate_aq", "sodium_chloride_aq", &met);
	CHECK(r.kind == Kind::refused);
	CHECK(r.unmet == std::vector<std::string>{ "sodium_chloride_aq" });
	CHECK(r.processes.empty());
	met.met.insert("sodium_chloride_aq");
	r = ask("silver_nitrate_aq", "sodium_chloride_aq", &met);
	REQUIRE(r.kind == Kind::reacts);
	const Process *p = joining(r);
	REQUIRE(p != nullptr);
	for (const lab::predict::Formed &f : p->formed) {
		CHECK_MESSAGE(f.met == (met.met.count(f.species) > 0), f.species); // (silver chloride: not met yet)
	}
	CHECK(std::any_of(p->formed.begin(), p->formed.end(), [](const lab::predict::Formed &f) { return f.species == "silver_chloride" && !f.met; }));
}

TEST_CASE("calculator: what is not asked: an ion alone, a gas, water, one twice, a name the tables have not (Stage 1391)") {
	for (const auto &[a, b, said] : { std::tuple{ "chloride_ion", "sodium_chloride", "is an ion" }, std::tuple{ "hydrogen", "sodium_chloride", "is a gas" },
				 std::tuple{ "water", "sodium_chloride", "the tube's own" }, std::tuple{ "sodium_chloride", "sodium_chloride", "not one twice" },
				 std::tuple{ "unobtainium", "sodium_chloride", "the tables have no unobtainium" } }) {
		const Result r = ask(a, b);
		CHECK(r.kind == Kind::refused);
		CHECK_MESSAGE(has(r.why, said), r.why);
	}
	Ask q;
	std::string why;
	CHECK(lab::predict::read_ask(R"({"a": "zinc", "b": "iron_ii_sulfate_aq", "celsius": 80, "add": "acid"})", q, why));
	CHECK(q.celsius == 80.0);
	CHECK(q.add == "acid");
	CHECK(q.seconds == 600.0);
	CHECK_FALSE(lab::predict::read_ask(R"({"a": "zinc"})", q, why));
	CHECK_FALSE(lab::predict::read_ask(R"({"a": "zinc", "b": "iron_ii_sulfate_aq", "kelvin": 300})", q, why));
	q = Ask{};
	q.a = "zinc";
	q.b = "iron_ii_sulfate_aq";
	q.add = "salt";
	CHECK(lab::predict::predict(q, lab::builtin_tables()).kind == Kind::refused);
}

TEST_CASE("calculator: the conditions asked: warmer goes further, acid added changes what goes (Stage 1391)") {
	// magnesium in hydrochloric acid, ten minutes at 25 and at 80 C: its rate law's activation, as the bench's
	Ask q;
	q.a = "hydrochloric_acid_aq";
	q.b = "magnesium";
	const Result cold = lab::predict::predict(q, lab::builtin_tables());
	q.celsius = 80.0;
	const Result hot = lab::predict::predict(q, lab::builtin_tables());
	REQUIRE(joining(cold) != nullptr);
	REQUIRE(joining(hot) != nullptr);
	CHECK(joining(hot)->share > joining(cold)->share);
	// magnesium in water with acid added: the acid's hydrogen ions take the metal
	q = Ask{};
	q.a = "magnesium";
	q.b = "sodium_chloride_aq";
	q.add = "acid";
	const Result acid = lab::predict::predict(q, lab::builtin_tables());
	MESSAGE(acid.why);
	CHECK(std::any_of(acid.processes.begin(), acid.processes.end(), [](const Process &p) { return has(p.ionic, "Mg(s)") && has(p.ionic, "H2(g)"); }));
}

TEST_CASE("calculator: a job runs it off the frame: the same result, the bench beside it as it was (Stage 1391)") {
	Ask q;
	q.a = "potassium_iodide_aq";
	q.b = "potassium_persulfate_aq";
	const Result alone = lab::predict::predict(q, lab::builtin_tables());
	// a bench stepped on this thread while the job runs on its own
	const std::string bench = R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "flask", "at": [0, 0], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100,
		 "contents": {"water": {"g": 100}, "sodium_chloride": {"g": 5, "particles": 5000}}}]})";
	std::string why;
	auto quiet = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(quiet != nullptr, why);
	for (int k = 0; k < 30; ++k) {
		REQUIRE(quiet->run(static_cast<int64_t>(6.0e7), why));
	}
	auto busy = lab::Lab::open(bench, why);
	REQUIRE(busy != nullptr);
	lab::predict::Job job(q, lab::builtin_tables());
	int polled = 0;
	for (int k = 0; k < 30; ++k) {
		REQUIRE(busy->run(static_cast<int64_t>(6.0e7), why));
		polled += job.done() ? 0 : 1;
	}
	CHECK(busy->digest() == quiet->digest());
	const Result &r = job.result();
	CHECK(job.done());
	CHECK(job.ms() > 0.0);
	CHECK(lab::predict::to_json(r) == lab::predict::to_json(alone));
	MESSAGE("polled while running: ", polled, "; the job took ", job.ms(), " ms");
}

TEST_CASE("calculator: a lab's kept totals are no state: the same steps, the same digest, kept or not (Stage 1391)") {
	const std::string bench = R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "flask", "at": [0, 0], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100,
		 "contents": {"water": {"g": 100}, "sodium_chloride": {"g": 5, "particles": 5000}}}]})";
	std::string why;
	auto kept = lab::Lab::open(bench, why), plain = lab::Lab::open(bench, why);
	REQUIRE(kept != nullptr);
	kept->keep_totals(true);
	REQUIRE(kept->run(static_cast<int64_t>(20 * 6.0e7), why));
	REQUIRE(plain->run(static_cast<int64_t>(20 * 6.0e7), why));
	CHECK(kept->digest() == plain->digest());
	CHECK(kept->save() == plain->save());
	const std::string items[] = { "flask" };
	const lab::Lab::Kept k = kept->kept(items);
	CHECK(k.seconds == doctest::Approx(20.0));
	REQUIRE(!k.processes.empty());
	CHECK(plain->kept(items).processes.empty());
	// RS1 over the whole run: the processes' changes are what the reactions did
	lab::ItemView v;
	v.id = "flask";
	v.reactions = k.processes;
	v.reacted = k.reacted;
	v.untold = k.untold;
	CHECK(lab::check_RS1(v).empty());
}

TEST_CASE("calculator: a bench's tools: the calculator on but in a puzzle, where its \"tools\" turn it on (Stage 1391)") {
	using lab::predict::Where;
	const std::string plain = R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": []})";
	const std::string with = R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [], "tools": ["calculator"]})";
	const std::string none = R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [], "tools": []})";
	CHECK(lab::predict::calculator_allowed(plain, Where::free_lab));
	CHECK(lab::predict::calculator_allowed(plain, Where::tutorial));
	CHECK_FALSE(lab::predict::calculator_allowed(plain, Where::puzzle));
	CHECK(lab::predict::calculator_allowed(with, Where::puzzle));
	CHECK_FALSE(lab::predict::calculator_allowed(none, Where::tutorial));
	// the field is the bench format's own: a bench with it opens, a tool it does not know is refused by name
	std::string why;
	CHECK_MESSAGE(lab::Lab::open(with, why) != nullptr, why);
	CHECK(lab::Lab::open(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [], "tools": ["slide_rule"]})", why) == nullptr);
	CHECK(has(why, "tools"));
	// no puzzle offers it yet: off in every one
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/puzzles")) {
		CHECK_FALSE_MESSAGE(lab::predict::calculator_allowed(pupil::read("data/puzzles/" + f.path().filename().string()), Where::puzzle), f.path().filename().string());
	}
}

TEST_CASE("calculator: CP1 fires on a prediction that is not the bench's (Stage 1391)") {
	const Result r = ask("silver_nitrate_aq", "sodium_chloride_aq");
	REQUIRE(joining(r) != nullptr);
	const std::vector<Process> &good = r.processes;
	CHECK(lab::predict::check_CP1(good, good).empty());
	// a share moved past its tolerance
	std::vector<Process> moved = good;
	for (Process &p : moved) {
		if (p.joins) {
			p.share -= 0.2;
		}
	}
	CHECK(has(lab::predict::check_CP1(moved, good), "CP1"));
	// a process dropped
	std::vector<Process> dropped;
	std::copy_if(good.begin(), good.end(), std::back_inserter(dropped), [](const Process &p) { return !p.joins; });
	CHECK(has(lab::predict::check_CP1(dropped, good), "is not the calculator's"));
	CHECK(has(lab::predict::check_CP1(good, dropped), "is not the bench's"));
	// another product
	std::vector<Process> other = good;
	for (Process &p : other) {
		if (p.joins) {
			p.made.push_back("AgI");
		}
	}
	CHECK(has(lab::predict::check_CP1(other, good), "CP1"));
	// within its tolerance: still the bench's
	std::vector<Process> near = good;
	for (Process &p : near) {
		if (p.joins) {
			p.share -= 0.04;
		}
	}
	CHECK(lab::predict::check_CP1(near, good).empty());
}

namespace {

// every pair the data mixes in one vessel: the tutorials' (the puzzles' among them) and every puzzle's bench
std::vector<lab::predict::Pair> pairs_of_the_data() {
	std::set<lab::predict::Pair> all;
	const std::string root = std::string(CHEM_REPO_ROOT) + "/data/";
	std::vector<std::filesystem::path> tutorials;
	for (const auto &f : std::filesystem::directory_iterator(root + "tutorials")) {
		tutorials.push_back(f.path());
	}
	std::sort(tutorials.begin(), tutorials.end());
	for (const std::filesystem::path &t : tutorials) {
		const nlohmann::json tutorial = nlohmann::json::parse(pupil::read("data/tutorials/" + t.filename().string()));
		const std::string bench_text = pupil::read("data/" + (std::filesystem::path("tutorials") / tutorial.at("bench").get<std::string>()).lexically_normal().generic_string());
		for (const lab::predict::Pair &p : lab::predict::pairs_mixed(pupil::read("data/tutorials/" + t.filename().string()), bench_text, "tutorials/" + t.filename().string())) {
			all.insert(p);
		}
	}
	std::vector<std::filesystem::path> puzzles;
	for (const auto &f : std::filesystem::directory_iterator(root + "puzzles")) {
		puzzles.push_back(f.path());
	}
	std::sort(puzzles.begin(), puzzles.end());
	for (const std::filesystem::path &b : puzzles) {
		for (const lab::predict::Pair &p : lab::predict::pairs_mixed("{}", pupil::read("data/puzzles/" + b.filename().string()), "puzzles/" + b.filename().string())) {
			all.insert(p);
		}
	}
	return std::vector<lab::predict::Pair>(all.begin(), all.end());
}

// the bench's own way (CP1's other side): each substance in its own beaker of half the water, the second poured into
// the first, what solid stays tipped after it, as a tutorial mixes two solutions; run to the same time
std::vector<Process> on_a_bench(const Ask &q, std::string &why) {
	// the water split as a hand adding a reagent splits it, the calculator's way (CARRIER_SHARE dissolved, a solid or a
	// liquid dry), in beakers of the sizes it takes (a 2 L for the kilogram, a 250 mL for the tenth, a 50 mL dry): what is
	// set out in each vessel at its fast equilibria as it opens (Stage 64) is then the same, and how the second goes in.
	// The places are the bench's own. (A 1000 mL second beaker moved a surface's share: docs/TDD_1391_CALCULATOR.md)
	const chem::Phase b_phase = lab::builtin_tables().species->species(lab::builtin_tables().species->find(q.b)).phase;
	const bool dissolved = b_phase == chem::Phase::Aqueous, solid = b_phase == chem::Phase::Solid;
	const double carried_g = dissolved ? lab::predict::CARRIER_SHARE * q.water_g : 0.0;
	const auto beaker = [&](const std::string &id, int col, const std::string &species, double mol, double ml, double water_g) {
		nlohmann::json contents = { { species, { { "mol", mol } } } };
		// (Stage 1456) a solid as Storage's jar hands it out (so many grains to so many grams), as a player has it and as
		// the calculator's tube now takes it: both stood as one lump, which dissolves by its film in hours
		const chem::SpeciesTable &table = *lab::builtin_tables().species;
		const chem::SpeciesId sid = table.find(species);
		if (table.species(sid).phase == chem::Phase::Solid) {
			const nlohmann::json jar = lab::jar_amount(table, species);
			if (jar.is_object() && jar.contains("particles")) {
				const double grams = mol * static_cast<double>(table.molar_mass_ug(sid)) * 1e-6;
				contents[species]["particles"] = std::max<int64_t>(1, static_cast<int64_t>(std::llround(jar.at("particles").get<double>() * grams / jar.at("g").get<double>())));
			}
		}
		if (water_g > 0.0) {
			contents["water"] = { { "g", water_g } };
		}
		return nlohmann::json{ { "id", id }, { "at", { col, 0 } }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", ml }, { "wall", "glass" }, { "wall_g", ml / 5.0 },
			{ "contents", contents } };
	};
	const nlohmann::json bench = { { "format", "chem-bench/2" }, { "room", { { "celsius", q.celsius } } },
		{ "items", nlohmann::json::array({ beaker("first", 0, q.a, q.mol_a, 2000.0, q.water_g - carried_g), beaker("second", 10, q.b, q.mol_b, dissolved ? 250.0 : 50.0, carried_g) }) } };
	auto l = lab::Lab::open(bench.dump(), why);
	if (!l) {
		return {};
	}
	const std::string items[] = { "first", "second" };
	const std::map<std::string, double> start = lab::predict::held(*l, items);
	l->keep_totals(true);
	if (!solid && !l->command(R"({"do": "pour", "from": "second", "to": "first", "all": true})", why)) {
		return {};
	}
	std::string none_left;
	if (!l->command(R"({"do": "tip", "from": "second", "to": "first", "all": true})", none_left) && solid) {
		why = none_left; // (poured: none left may be refused, nothing done; a solid: the tip is the whole of it)
		return {};
	}
	const int64_t left = static_cast<int64_t>(std::round(q.seconds * 6.0e7)) - l->ticks();
	if (left > 0 && !l->run(left, why)) {
		return {};
	}
	std::vector<Process> out = lab::predict::processes_of(*l, items, start);
	lab::predict::mark_joins(*l->tables().species, l->tables().reactions, q.a, q.b, out);
	return out;
}

} // namespace

TEST_CASE("calculator: the pairs the data mixes are gathered from its tutorials and puzzles (Stage 1391)") {
	const std::vector<lab::predict::Pair> pairs = pairs_of_the_data();
	MESSAGE(pairs.size(), " pairs");
	CHECK(pairs.size() >= 150);
	const auto found = [&](const std::string &a, const std::string &b) {
		return std::any_of(pairs.begin(), pairs.end(), [&](const lab::predict::Pair &p) { return p.a == std::min(a, b) && p.b == std::max(a, b); });
	};
	CHECK(found("silver_nitrate_aq", "sodium_chloride_aq")); // (a pour in a tutorial's play)
	CHECK(found("calcium_carbonate", "iron_iii_hydroxide")); // (given together in one puzzle's vessel)
	CHECK(found("sodium_bicarbonate", "hydrochloric_acid_aq")); // (a tablet, then a pipette's acid, in one flask)
	CHECK_FALSE(found("water", "hydrochloric_acid_aq")); // (water is the tube's own)
}

// ctest: parts 8
TEST_CASE("calculator: CP1 over every pair the data mixes: the calculator's net processes are the bench's (Stage 1391)") {
	const std::vector<lab::predict::Pair> pairs = pairs_of_the_data();
	const Part part = ::part();
	int compared = 0, refused = 0, failed = 0, apart_beside = 0;
	std::string slowest;
	std::map<std::string, int> kinds;
	double ms_most = 0.0, ms_sum = 0.0;
	for (size_t i = 0; i < pairs.size(); ++i) {
		if (!part.mine(i)) {
			continue;
		}
		Ask q;
		q.a = pairs[i].a;
		q.b = pairs[i].b;
		const auto t0 = std::chrono::steady_clock::now();
		const Result r = lab::predict::predict(q, lab::builtin_tables());
		const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
		if (r.kind == Kind::refused) {
			++refused;
			MESSAGE("not asked: ", q.a, " + ", q.b, " (", pairs[i].where, "): ", r.why);
			continue;
		}
		ms_sum += ms;
		kinds[lab::predict::name_of(r.kind)] += 1;
		std::string why;
		const std::vector<Process> bench = on_a_bench(q, why);
		CHECK_MESSAGE(why.empty(), q.a, " + ", q.b, ": the bench: ", why);
		const std::string cp1 = lab::predict::check_CP1(r.processes, bench);
		CHECK_MESSAGE(cp1.empty(), q.a, " + ", q.b, " (", pairs[i].where, "): ", cp1);
		failed += cp1.empty() ? 0 : 1;
		const std::string every = lab::predict::check_CP1(r.processes, bench, false);
		if (!every.empty()) {
			++apart_beside;
			MESSAGE("beside the reaction (not held): ", q.a, " + ", q.b, ": ", every);
		}
		if (ms > ms_most) {
			ms_most = ms;
			slowest = q.a + " + " + q.b + " (" + lab::predict::name_of(r.kind) + ")";
		}
		++compared;
	}
	std::string said;
	for (const auto &[k, n] : kinds) {
		said += " " + k + " " + std::to_string(n);
	}
	MESSAGE("part ", part.index, "/", part.count, ": ", compared, " pairs compared (", failed, " apart; ", apart_beside, " apart in what goes on beside the reaction), ", refused, " not asked;", said, "; ",
			ms_sum / std::max(1, compared), " ms a prediction, ", ms_most, " the most (", slowest, ")");
	CHECK(compared > 0);
}
