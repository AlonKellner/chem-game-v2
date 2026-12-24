// The reaction signs' lab side (GAME_SPEC §13.24, docs/TDD_1165_REACTION_SIGNS.md): each vessel's processes that turned
// over the last lab second, from the kernel's own extents; running by a share of its scarcer reactant a lab minute; its
// equation as a student writes it, its heat per mole and the watts it gives now.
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

const lab::ReactionSign *sign(const lab::ItemView &v, const std::string &id) {
	const auto at = std::find_if(v.reactions.begin(), v.reactions.end(), [&](const lab::ReactionSign &r) { return r.id == id; });
	return at != v.reactions.end() ? &*at : nullptr;
}

std::string signs_said(const lab::ItemView &v) {
	std::string out;
	for (const lab::ReactionSign &r : v.reactions) {
		out += "\n  " + r.id + ": " + r.equation + (r.written ? " (written)" : "") + (r.reversed ? " (reversed)" : "") + " rate " + std::to_string(r.rate_mol_s) +
				" mol/s, heat " + (r.heat_j_mol ? std::to_string(*r.heat_j_mol) : std::string("not known")) + " J/mol, " +
				(r.watts ? std::to_string(*r.watts) : std::string("?")) + " W" + (r.running ? ", running" : "");
	}
	return out;
}

int running(const lab::ItemView &v) {
	return static_cast<int>(std::count_if(v.reactions.begin(), v.reactions.end(), [](const lab::ReactionSign &r) { return r.running; }));
}

} // namespace

TEST_CASE("reaction signs: chalk in hydrochloric acid dissolves, running, its heat given out (Stage 1165)") {
	auto l = bench(R"({"water": {"g": 100}, "hydrochloric_acid_aq": {"mol": 0.1}})", R"({"water": {"g": 100}})");
	must(*l, R"({"do": "wait", "seconds": 5})");
	must(*l, R"({"do": "tip", "from": "jar", "to": "flask", "species": "calcium_carbonate", "g": 2})");
	must(*l, R"({"do": "wait", "seconds": 0.5})");
	const lab::LabView v = l->view();
	const lab::ItemView &flask = item(v, "flask");
	MESSAGE("flask:", signs_said(flask), "\n  all: ", flask.reactions_w, " W");
	// the chalk dissolving: in the equilibria the kernel solves together, calcium carbonate's precipitation run backward
	// (its listed dissolution by the acid is their sum, no reaction of its own in the simulation)
	const lab::ReactionSign *chalk = sign(flask, "calcium_carbonate_precipitation");
	REQUIRE(chalk != nullptr);
	CHECK(chalk->running);
	CHECK(chalk->reversed);
	CHECK(chalk->rate_mol_s < 0.0);
	// written as a student writes it (data/reactions.json "written"), as it runs: the chalk first
	const lab::Tables tables = lab::builtin_tables();
	const auto found = std::find_if(tables.reactions.begin(), tables.reactions.end(), [](const chem::Reaction &r) { return r.id() == "calcium_carbonate_precipitation"; });
	REQUIRE(found != tables.reactions.end());
	CHECK(lab::calc::written_terms(*found).data() != found->terms().data());
	CHECK(chalk->written);
	CHECK(chalk->equation.rfind("CaCO3(s) ", 0) == 0);
	// its heat per mole as shown, CaCO3(s) -> Ca2+ + CO3 2-: -542.83 - 677.14 + 1206.92 kJ/mol (Wagman's formation
	// enthalpies, data/species.json); it gives heat
	REQUIRE(chalk->heat_j_mol.has_value());
	CHECK(*chalk->heat_j_mol == doctest::Approx(-13.05e3).epsilon(0.01));
	REQUIRE(chalk->watts.has_value());
	CHECK(*chalk->watts > 0.0);
	CHECK(*chalk->watts == doctest::Approx(-chalk->rate_mol_s * -*chalk->heat_j_mol).epsilon(1e-9)); // (reversed: its heat's sign swapped)
	// the item's total: each process's watts
	double all = 0.0;
	for (const lab::ReactionSign &r : flask.reactions) {
		all += r.watts.value_or(0.0);
	}
	CHECK(flask.reactions_w == doctest::Approx(all));
	CHECK(flask.reactions_w_known);
	CHECK(flask.reactions_w > 0.0); // chalk in acid warms it, its steam's evaporation taken off
	// the beaker of water beside it: nothing of the chalk's (5 s from the bench's opening, its water still takes up the
	// room's carbon dioxide and fills its air with steam)
	const lab::ItemView &beaker = item(v, "beaker");
	MESSAGE("beaker:", signs_said(beaker));
	CHECK(sign(beaker, "calcium_carbonate_precipitation") == nullptr);
}

TEST_CASE("reaction signs: silver chloride runs while it comes out, written as a student writes it, and not once settled (Stage 1165)") {
	auto l = bench(R"({"water": {"g": 50}, "silver_nitrate_aq": {"mol": 0.005}})", R"({"water": {"g": 50}, "sodium_chloride_aq": {"mol": 0.01}})");
	must(*l, R"({"do": "wait", "seconds": 5})");
	must(*l, R"({"do": "pour", "from": "beaker", "to": "flask", "ml": 25})");
	{
		// a pour by hand runs over a few seconds: the first quarter of a second the precipitate is seen forming in
		bool seen = false;
		for (int k = 0; k < 120 && !seen; ++k) {
			must(*l, R"({"do": "wait", "seconds": 0.25})");
			const lab::LabView view = l->view(); // (kept: an item's view is a part of it)
			const lab::ItemView &flask = item(view, "flask");
			const lab::ReactionSign *agcl = sign(flask, "silver_chloride_precipitation");
			seen = agcl != nullptr && agcl->running;
		}
		const lab::LabView view = l->view(); // (kept: an item's view is a part of it)
		const lab::ItemView &flask = item(view, "flask");
		MESSAGE("forming:", signs_said(flask));
		const lab::ReactionSign *agcl = sign(flask, "silver_chloride_precipitation");
		REQUIRE(agcl != nullptr);
		CHECK(agcl->running);
		CHECK(agcl->written);
		CHECK(agcl->equation == "AgNO3(aq) + NaCl(aq) -> AgCl(s) + NaNO3(aq)");
		CHECK(agcl->rate_mol_s > 0.0);
		REQUIRE(agcl->heat_j_mol.has_value());
		CHECK(*agcl->heat_j_mol == doctest::Approx(-65.5e3).epsilon(0.05)); // AgCl's lattice: -127.07 - 105.79 + 167.16
	}
	must(*l, R"({"do": "wait", "seconds": 120})");
	const lab::LabView view = l->view(); // (kept: an item's view is a part of it)
	const lab::ItemView &flask = item(view, "flask");
	MESSAGE("settled:", signs_said(flask));
	const lab::ReactionSign *agcl = sign(flask, "silver_chloride_precipitation");
	CHECK((agcl == nullptr || !agcl->running));
}

TEST_CASE("reaction signs: plain water runs nothing (Stage 1165)") {
	auto l = bench(R"({"water": {"g": 100}})", R"({"water": {"g": 100}})");
	must(*l, R"({"do": "wait", "seconds": 30})");
	const lab::LabView view = l->view(); // (kept: an item's view is a part of it)
	const lab::ItemView &flask = item(view, "flask");
	MESSAGE("water:", signs_said(flask));
	CHECK(running(flask) == 0);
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
	REQUIRE(lab::calc::heat_j_mol(*table, *b).has_value());
	CHECK(*lab::calc::heat_j_mol(*table, *b) == doctest::Approx(500.0 + 2000.0));
}
