// The planner (GAME_SPEC §13, Stage 60): a target worked back along the route the student chooses.
#include "lab/names.hpp"
#include "lab/planner.hpp"
#include "lab/tables.hpp"

#include "chem/builtin_ids.hpp"

#include <doctest/doctest.h>

#include "reach.hpp"
using namespace lab::plan;

TEST_CASE("planner: copper sulfate crystals worked back to malachite, by the oxide or directly, with the yields expected (Stage 60)") {
	const chem::SpeciesTable &t = chem::builtin_species();
	namespace r = chem::builtin::reaction;
	// 5.00 g of the pentahydrate (0.020025 mol): crystallized from the solution, made from the oxide in acid, the oxide
	// from malachite heated
	const Plan by_oxide = work_back(t, chem::builtin_reactions(), chem::builtin::copper_sulfate_pentahydrate, 5.00,
			{ { r::pentahydrate_crystallization, 1.0 }, { r::copper_oxide_dissolution, 1.0 }, { r::malachite_decomposition, 1.0 } });
	REQUIRE_MESSAGE(by_oxide.ok, by_oxide.why);
	const double n = 5.00 / (static_cast<double>(t.molar_mass_ug(chem::builtin::copper_sulfate_pentahydrate)) * 1e-6); // (249.68 g/mol: the table's own, Stage 128)
	double malachite = 0.0, acid = 0.0, oxide = 0.0;
	for (const Need &need : by_oxide.needs) {
		malachite += need.species.index == chem::builtin::malachite.index ? need.g : 0.0;
		acid += need.species.index == chem::builtin::sulfuric_acid_aq.index ? need.mol : 0.0;
		oxide += need.species.index == chem::builtin::copper_oxide.index && need.carried ? need.g : 0.0;
	}
	CHECK(oxide == doctest::Approx(n * 79.545).epsilon(1e-4)); // 1.593 g of the oxide, carried
	CHECK(acid == doctest::Approx(n).epsilon(1e-6)); // a mole of acid to each
	CHECK(malachite == doctest::Approx(n / 2.0 * 221.11).epsilon(1e-4)); // two of the oxide from each malachite: 2.214 g
	// expecting 60 % of it to crystallize: everything before it, more by 1 / 0.6
	const Plan expecting = work_back(t, chem::builtin_reactions(), chem::builtin::copper_sulfate_pentahydrate, 5.00,
			{ { r::pentahydrate_crystallization, 0.6 }, { r::copper_oxide_dissolution, 1.0 }, { r::malachite_decomposition, 1.0 } });
	REQUIRE(expecting.ok);
	CHECK(expecting.extents[2] == doctest::Approx(by_oxide.extents[2] / 0.6));
	// directly: malachite in the acid, two of the sulfate from each
	const Plan direct = work_back(t, chem::builtin_reactions(), chem::builtin::copper_sulfate_pentahydrate, 5.00, { { r::pentahydrate_crystallization, 1.0 }, { r::malachite_dissolution, 1.0 } });
	REQUIRE(direct.ok);
	CHECK(direct.extents[1] == doctest::Approx(n / 2.0));
	// refused: a step that makes nothing the one before needs; a reaction that does not make the target
	CHECK_FALSE(work_back(t, chem::builtin_reactions(), chem::builtin::copper_sulfate_pentahydrate, 5.00, { { r::pentahydrate_crystallization, 1.0 }, { r::hydroxide_precipitation, 1.0 } }).ok);
	CHECK_FALSE(work_back(t, chem::builtin_reactions(), chem::builtin::copper_sulfate_pentahydrate, 5.00, { { r::copper_oxide_dissolution, 1.0 } }).ok);
	CHECK_FALSE(work_back(t, chem::builtin_reactions(), chem::builtin::copper_sulfate_pentahydrate, 0.0, { { r::pentahydrate_crystallization, 1.0 } }).ok);
	CHECK(makers(chem::builtin_reactions(), chem::builtin::copper_oxide).size() >= 2); // malachite heated, the hydroxide dehydrated
}

#include "lab/ui.hpp"
#include "pupil.hpp"

TEST_CASE("planner screen: a target typed, its route chosen step by step, worked back, and set as a goal in the outbox (Stage 60)") {
	pupil::Pupil p("data/benches/lab.json", "data/tutorials/demo.json", false);
	p.click("notebook");
	p.click("notebook:tab:planner");
	p.click("notebook:plan:target");
	p.type("CuSO4.5H2O");
	p.click("notebook:plan:grams");
	p.type("5");
	CHECK(p.drawn("step 1 makes CuSO4.5H2O"));
	CHECK(p.drawn("CuSO4(aq) + 5 H2O(l) -> CuSO4.5H2O(s)"));
	CHECK(p.drawn("0.020026 mol of its reaction")); // 5 g over 249.68 g/mol
	p.click("notebook:plan:add"); // the sulfate in solution: from the oxide, or from malachite directly
	CHECK(p.drawn("step 2 makes CuSO4"));
	float x = 0, y = 0;
	REQUIRE(reach::locate(*p.ui, "notebook:plan:next:1", x, y));
	// to the oxide's route, and a third step: the oxide from malachite
	for (int k = 0; k < 4 && !p.drawn("CuO(s) + H2SO4(aq)"); ++k) {
		p.click("notebook:plan:next:1");
	}
	REQUIRE(p.drawn("CuO(s) + H2SO4(aq) -> CuSO4(aq) + H2O(l)"));
	p.click("notebook:plan:add");
	CHECK(p.drawn("step 3 makes CuO"));
	for (int k = 0; k < 4 && !p.drawn("Cu2CO3(OH)2(s) -> 2 CuO(s)"); ++k) {
		p.click("notebook:plan:next:2");
	}
	CHECK(p.drawn("2.214 g (0.010013 mol) of Cu2CO3(OH)2"));
	CHECK(p.drawn("<- made by the next step"));
	// sixty percent crystallizing: everything before it more by 1 / 0.6
	p.click("notebook:plan:yield:0");
	p.type("60");
	CHECK(p.drawn("3.69 g (0.016688 mol) of Cu2CO3(OH)2"));
	p.click("notebook:plan:goal");
	bool goal = false;
	for (const lab::Goal &g : p.ui->lab().view().goals) {
		goal = goal || g.name == "5 g of CuSO4.5H2O";
	}
	CHECK(goal);
}

TEST_CASE("planner: a target is found by its formula, by either of its names in any case, and by a formula in any case where it can mean one alone (Stage 1898)") {
	const chem::SpeciesTable &t = lab::table_of(nullptr);
	const auto formula = [&](const char *typed) {
		const lab::plan::Target f = lab::plan::find_target(t, typed);
		return f.species.index < 0 ? std::string() : std::string(t.species(f.species).formula);
	};
	CHECK(formula("CuO") == "CuO");
	CHECK(formula("CuSO4.5H2O") == "CuSO4.5H2O");
	for (const char *typed : { "copper oxide", "Copper Oxide", "copper(II) oxide", "copper(ii)  oxide ", "black copper powder", "cuo" }) {
		CAPTURE(typed);
		CHECK(formula(typed) == "CuO");
	}
	CHECK(formula("copper sulfate") == "CuSO4");
	CHECK(formula("blue crystals") == "CuSO4.5H2O");
	CHECK(formula("table salt") == "NaCl");
	CHECK(formula("nacl") == "NaCl");
	CHECK(formula("carbon dioxide") == "CO2");
	for (const char *typed : { "", " ", "copper", "unobtainium", "oxide" }) { // (copper: a metal the table has, found by its name)
		CAPTURE(typed);
		CHECK(formula(typed) == (typed == std::string("copper") ? "Cu" : ""));
	}
	CHECK(formula("iron chloride").empty()); // (two of them: told, not picked)
	CHECK(lab::plan::find_target(t, "iron chloride").several == std::vector<std::string>{ "iron(II) chloride", "iron(III) chloride" });
	CHECK_FALSE(formula("iron(iii) chloride").empty());
	CHECK(lab::plan::find_target(t, "CuO").as_typed);
	CHECK_FALSE(lab::plan::find_target(t, "cuo").as_typed);
	// over the whole table: a formula as written is always its own; what it could be else is told, never picked
	int several = 0;
	for (int s = 0; s < t.species_count(); ++s) {
		const chem::SpeciesDef &d = t.species(chem::SpeciesId{ s });
		if (d.wall) {
			continue;
		}
		CHECK(formula(std::string(d.formula).c_str()) == d.formula);
		if (const lab::SubstanceName *n = lab::name_of(d.id)) {
			const lab::plan::Target f = lab::plan::find_target(t, n->scientific);
			CHECK_MESSAGE((f.species.index >= 0 || f.several.size() > 1), n->scientific);
			several += f.species.index < 0 ? 1 : 0;
		}
	}
	MESSAGE("species whose scientific name is more than one substance's: ", several);
}

TEST_CASE("planner screen: a name typed letter by letter, its space with it, plans as its formula does, and the goal is in the words typed; a formula in small letters is written right (Stage 1898)") {
	pupil::Pupil p("data/benches/lab.json", "data/tutorials/demo.json", false);
	p.click("notebook");
	p.click("notebook:tab:planner");
	CHECK(p.drawn("type a target's formula or its name"));
	const auto goal = [&](const std::string &name) {
		p.click("notebook:plan:goal");
		for (const lab::Goal &g : p.ui->lab().view().goals) {
			if (g.name == name) {
				return true;
			}
		}
		return false;
	};
	p.click("notebook:plan:target");
	p.type("copper oxide");
	p.click("notebook:plan:grams");
	p.type("5");
	CHECK(p.drawn("step 1 makes CuO"));
	CHECK(goal("5 g of copper oxide"));
	p.click("notebook:plan:target");
	p.type("cuo");
	CHECK(p.drawn("step 1 makes CuO"));
	CHECK(goal("5 g of CuO"));
	p.click("notebook:plan:target");
	p.type("copper(II) sulfate pentahydrate"); // (longer than its field)
	CHECK(p.drawn("step 1 makes CuSO4.5H2O"));
	CHECK(p.drawn("pentahydrate"));
	p.click("notebook:plan:target");
	p.type("iron chloride");
	CHECK(p.drawn("which one: iron(II) chloride or iron(III) chloride"));
	p.click("notebook:plan:target");
	p.type("coper");
	CHECK(p.drawn("the tables hold no coper"));
}
