// The reaction signs' lab side (GAME_SPEC §13.24, docs/TDD_1165_REACTION_SIGNS.md): each vessel's net processes over the
// last lab second, from the kernel's own extents; running by a share of its scarcer consumed species a lab minute; its
// equation in least whole numbers, in ions and in formula units; its heat per mole and the watts it gives now; RS1.
#include "lab/calculator.hpp"
#include "lab/lab.hpp"
#include "lab/tables.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

namespace {

// a flask and a beaker, each holding its own contents, and a jar of chalk
std::unique_ptr<lab::Lab> bench(const std::string &flask, const std::string &beaker) {
	const std::string text = R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "flask", "at": [0, 0], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "contents": )" +
			flask + R"(},
		{"id": "beaker", "at": [5, 0], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "contents": )" +
			beaker + R"(},
		{"id": "jar", "at": [10, 0], "kind": "vessel", "volume_ml": 100, "wall": "glass", "wall_g": 60, "loss": 0.9, "contents": {"calcium_carbonate": {"g": 20, "particles": 20000}}}]})";
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	l->set_checking(false);
	return l;
}

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

const lab::ItemView &item(const lab::LabView &v, const std::string &id) {
	const auto at = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE_MESSAGE(at != v.items.end(), id);
	return *at;
}

// the sign a reaction of the kernel's is part of
const lab::ReactionSign *sign(const lab::ItemView &v, const std::string &reaction) {
	const auto at = std::find_if(v.reactions.begin(), v.reactions.end(),
			[&](const lab::ReactionSign &r) { return std::find(r.reactions.begin(), r.reactions.end(), reaction) != r.reactions.end(); });
	return at != v.reactions.end() ? &*at : nullptr;
}

// the sign that changes a species
const lab::ReactionSign *changing(const lab::ItemView &v, const std::string &species) {
	const int32_t s = lab::builtin_table().find(species).index;
	const auto at = std::find_if(v.reactions.begin(), v.reactions.end(), [&](const lab::ReactionSign &r) {
		return std::any_of(r.changes.begin(), r.changes.end(), [&](const lab::ReactionSign::Change &c) { return c.species == s; });
	});
	return at != v.reactions.end() ? &*at : nullptr;
}

bool has(const std::string &text, const std::string &part) {
	return text.find(part) != std::string::npos;
}

std::string signs_said(const lab::ItemView &v) {
	std::string out;
	for (const lab::ReactionSign &r : v.reactions) {
		std::string of;
		for (const std::string &id : r.reactions) {
			of += (of.empty() ? "" : ", ") + id;
		}
		out += "\n  " + r.equation + " [" + r.ionic + "] rate " + std::to_string(r.rate_mol_s) + " mol/s, heat " +
				(r.heat_j_mol ? std::to_string(*r.heat_j_mol) : std::string("not known")) + " J/mol, " + (r.watts ? std::to_string(*r.watts) : std::string("?")) + " W" +
				(r.whole ? "" : ", not whole") + (r.running ? ", running" : "") + " (" + of + ")";
	}
	return out + "\n  all: " + std::to_string(v.reactions_w) + " W";
}

int running(const lab::ItemView &v) {
	return static_cast<int>(std::count_if(v.reactions.begin(), v.reactions.end(), [](const lab::ReactionSign &r) { return r.running; }));
}

// pours the beaker into the flask and waits a quarter second at a time (a pour by hand runs over a few seconds) until a
// sign changing `species` is there, running
void pour_until(lab::Lab &l, const std::string &species) {
	must(l, R"({"do": "pour", "from": "beaker", "to": "flask", "ml": 25})");
	for (int k = 0; k < 120; ++k) {
		must(l, R"({"do": "wait", "seconds": 0.25})");
		const lab::LabView view = l.view(); // (kept: an item's view is a part of it)
		const lab::ReactionSign *r = changing(item(view, "flask"), species);
		if (r != nullptr && r->running) {
			return;
		}
	}
}

} // namespace

TEST_CASE("reaction signs: chalk in hydrochloric acid is one net process, written in formula units, running, its heat given out (Stage 1165)") {
	auto l = bench(R"({"water": {"g": 100}, "hydrochloric_acid_aq": {"mol": 0.1}})", R"({"water": {"g": 100}})");
	must(*l, R"({"do": "wait", "seconds": 5})");
	must(*l, R"({"do": "tip", "from": "jar", "to": "flask", "species": "calcium_carbonate", "g": 2})");
	must(*l, R"({"do": "wait", "seconds": 0.5})");
	const lab::LabView v = l->view();
	const lab::ItemView &flask = item(v, "flask");
	MESSAGE("flask:", signs_said(flask));
	// the equilibria the kernel solves together (the carbonate's precipitation backward, the bicarbonate's, carbonic acid's,
	// water's ions meeting, the carbon dioxide leaving the water): one sign
	CHECK(std::count_if(flask.reactions.begin(), flask.reactions.end(), [](const lab::ReactionSign &r) { return has(r.ionic, "CaCO3"); }) == 1);
	const lab::ReactionSign *chalk = changing(flask, "calcium_carbonate");
	REQUIRE(chalk != nullptr);
	CHECK(chalk->running);
	CHECK(chalk->whole);
	CHECK(chalk->reactions.size() >= 3);
	CHECK(sign(flask, "calcium_carbonate_precipitation") == chalk);
	CHECK(sign(flask, "carbonic_acid_dissociation") == chalk);
	CHECK(has(chalk->ionic, "CaCO3(s) + 2 H+(aq) -> "));
	CHECK(has(chalk->ionic, "Ca2+(aq)"));
	// in formula units, its ions paired with the vessel's chloride: CaCO3 + 2 HCl -> CaCl2 + CO2 + H2O
	CHECK(chalk->equation == chalk->molecular);
	CHECK(chalk->molecular.rfind("CaCO3(s) + 2 HCl(aq) -> ", 0) == 0);
	CHECK(has(chalk->molecular, "CaCl2(aq)"));
	CHECK(has(chalk->molecular, "CO2("));
	CHECK(has(chalk->molecular, "H2O(l)"));
	CHECK(std::count(chalk->molecular.begin(), chalk->molecular.end(), '+') == 3);
	// its heat: CaCO3(s) + 2 H+ -> Ca2+ + CO2(g) + H2O(l) is -15.3 kJ/mol by Wagman's formation enthalpies, a little more
	// with the share of its CO2 still in the water (-20.3 kJ/mol more); it gives heat
	REQUIRE(chalk->heat_j_mol.has_value());
	CHECK(*chalk->heat_j_mol < -14.0e3);
	CHECK(*chalk->heat_j_mol > -20.0e3);
	REQUIRE(chalk->watts.has_value());
	CHECK(*chalk->watts > 0.0);
	CHECK(*chalk->watts == doctest::Approx(chalk->rate_mol_s * -*chalk->heat_j_mol).epsilon(1e-9));
	// the vessel's total: all its reactions' heats
	double all = 0.0;
	for (const lab::ReactionSign &r : flask.reactions) {
		all += r.watts.value_or(0.0);
	}
	CHECK(flask.reactions_w == doctest::Approx(all).epsilon(1e-5)); // (Stage 1531: a sign under a fiftieth of the largest in amount and heat is not told: its mW are in reactions_w)
	CHECK(flask.reactions_w_known);
	CHECK(flask.reactions_w > 0.0);
	// the beaker of water beside it: nothing of the chalk's
	const lab::ItemView &beaker = item(v, "beaker");
	MESSAGE("beaker:", signs_said(beaker));
	CHECK(changing(beaker, "calcium_carbonate") == nullptr);
}

TEST_CASE("reaction signs: silver chloride runs while it comes out, in formula units, and not once settled (Stage 1165)") {
	auto l = bench(R"({"water": {"g": 50}, "silver_nitrate_aq": {"mol": 0.005}})", R"({"water": {"g": 50}, "sodium_chloride_aq": {"mol": 0.01}})");
	must(*l, R"({"do": "wait", "seconds": 5})");
	pour_until(*l, "silver_chloride");
	{
		const lab::LabView view = l->view();
		const lab::ItemView &flask = item(view, "flask");
		MESSAGE("forming:", signs_said(flask));
		const lab::ReactionSign *agcl = changing(flask, "silver_chloride");
		REQUIRE(agcl != nullptr);
		CHECK(agcl->running);
		CHECK(agcl->whole);
		// its ions paired with the vessel's spectators: silver with nitrate, chloride with sodium, and those two together
		CHECK(has(agcl->molecular, "AgNO3(aq)"));
		CHECK(has(agcl->molecular, "NaCl(aq)"));
		CHECK(has(agcl->molecular, "-> AgCl(s) + NaNO3(aq)"));
		REQUIRE(agcl->heat_j_mol.has_value());
		CHECK(*agcl->heat_j_mol == doctest::Approx(-65.5e3).epsilon(0.05)); // AgCl's lattice: -127.07 - 105.79 + 167.16
	}
	must(*l, R"({"do": "wait", "seconds": 120})");
	const lab::LabView view = l->view();
	const lab::ItemView &flask = item(view, "flask");
	MESSAGE("settled:", signs_said(flask));
	const lab::ReactionSign *agcl = changing(flask, "silver_chloride");
	CHECK((agcl == nullptr || !agcl->running));
}

TEST_CASE("reaction signs: plain water runs nothing (Stage 1165)") {
	auto l = bench(R"({"water": {"g": 100}})", R"({"water": {"g": 100}})");
	must(*l, R"({"do": "wait", "seconds": 30})");
	const lab::LabView view = l->view();
	const lab::ItemView &flask = item(view, "flask");
	MESSAGE("water:", signs_said(flask));
	CHECK(running(flask) == 0);
}

TEST_CASE("reaction signs: zinc phosphate's heat is not known, its formation enthalpy estimated by the build (Stage 1165)") {
	// its "dissolves" gives its constant and no heat: its entropy estimated by its volume, its enthalpy what that gives
	const chem::SpeciesTable &table = lab::builtin_table();
	CHECK(table.species(table.find("zinc_phosphate")).hf_estimated);
	CHECK(!table.species(table.find("calcium_carbonate")).hf_estimated);
	CHECK(!table.species(table.find("silver_chloride")).hf_estimated);
	std::string estimated;
	for (int32_t s = 0; s < table.species_count(); ++s) {
		estimated += table.species(chem::SpeciesId{ s }).hf_estimated ? " " + std::string(table.species(chem::SpeciesId{ s }).id) : std::string();
	}
	MESSAGE("formation enthalpies estimated:", estimated);
	auto l = bench(R"({"water": {"g": 50}, "zinc_sulfate_aq": {"mol": 0.003}})", R"({"water": {"g": 50}, "trisodium_phosphate_aq": {"mol": 0.004}})");
	must(*l, R"({"do": "wait", "seconds": 5})");
	pour_until(*l, "zinc_phosphate");
	const lab::LabView view = l->view();
	const lab::ItemView &flask = item(view, "flask");
	MESSAGE("zinc phosphate:", signs_said(flask));
	const lab::ReactionSign *zinc = changing(flask, "zinc_phosphate");
	REQUIRE(zinc != nullptr);
	CHECK(zinc->running);
	CHECK(!zinc->heat_j_mol.has_value());
	CHECK(!zinc->watts.has_value());
	CHECK(!flask.reactions_w_known);
}

TEST_CASE("reaction signs: RS1, a vessel's signs add up to what its reactions did, fires on a corrupted view (Stage 1165)") {
	auto l = bench(R"({"water": {"g": 100}, "hydrochloric_acid_aq": {"mol": 0.1}})", R"({"water": {"g": 100}})");
	must(*l, R"({"do": "wait", "seconds": 5})");
	must(*l, R"({"do": "tip", "from": "jar", "to": "flask", "species": "calcium_carbonate", "g": 2})");
	must(*l, R"({"do": "wait", "seconds": 0.5})");
	const lab::LabView view = l->view();
	const lab::ItemView &flask = item(view, "flask");
	REQUIRE(!flask.reactions.empty());
	CHECK(lab::check_RS1(flask).empty());
	lab::ItemView more = flask; // a sign's change made larger
	more.reactions[0].changes[0].mol_s *= 1.01;
	CHECK(lab::check_RS1(more).rfind("RS1", 0) == 0);
	lab::ItemView dropped = flask; // a sign left out
	dropped.reactions.erase(dropped.reactions.begin());
	CHECK(lab::check_RS1(dropped).rfind("RS1", 0) == 0);
	lab::ItemView kernel = flask; // the kernel's own change made other
	kernel.reacted[0].mol_s += 1e-3;
	CHECK(lab::check_RS1(kernel).rfind("RS1", 0) == 0);
}

TEST_CASE("reaction signs: a heat with a species of no formation enthalpy is not known, never guessed (Stage 1165)") {
	// elements X; x(s) with its formation enthalpy, x2(g) without
	chem::SpeciesDef x{ "x", "X", chem::Phase::Solid, 0, chem::Atoms{ { 1 } } };
	x.has_thermo = true;
	x.hf = -1000.0;
	x.cp = 20.0;
	x.s0 = 30.0;
	chem::SpeciesDef x2{ "x2", "X2", chem::Phase::Gas, 0, chem::Atoms{ { 2 } } };
	chem::SpeciesDef x2_known = x2;
	x2_known.id = "x2_known";
	x2_known.has_thermo = true;
	x2_known.hf = 500.0;
	x2_known.cp = 30.0;
	x2_known.s0 = 200.0;
	const auto table = chem::SpeciesTable::make({ { "X", 1000000 } }, { x, x2, x2_known });
	REQUIRE(table.has_value());
	const chem::Term unknown[] = { { chem::SpeciesId{ 0 }, -2 }, { chem::SpeciesId{ 1 }, 1 } };
	const chem::Term known[] = { { chem::SpeciesId{ 0 }, -2 }, { chem::SpeciesId{ 2 }, 1 } };
	const auto a = chem::Reaction::make(*table, "unknown", unknown);
	const auto b = chem::Reaction::make(*table, "known", known);
	REQUIRE(a.has_value());
	REQUIRE(b.has_value());
	CHECK(!lab::calc::heat_j_mol(*table, *a).has_value());
	// a formation enthalpy the build estimated: not known either
	chem::SpeciesDef x2_estimated = x2_known;
	x2_estimated.hf_estimated = true;
	const auto guessed = chem::SpeciesTable::make({ { "X", 1000000 } }, { x, x2_estimated });
	REQUIRE(guessed.has_value());
	const auto c = chem::Reaction::make(*guessed, "estimated", unknown);
	REQUIRE(c.has_value());
	CHECK(!lab::calc::heat_j_mol(*guessed, *c).has_value());
	REQUIRE(lab::calc::heat_j_mol(*table, *b).has_value());
	CHECK(*lab::calc::heat_j_mol(*table, *b) == doctest::Approx(500.0 + 2000.0));
}
