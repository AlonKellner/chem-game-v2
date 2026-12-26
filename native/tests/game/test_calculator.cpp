// The calculator (GAME_SPEC §13, Stage 58): molar masses from the tables' atomic weights, moles, a solution's mass,
// a dilution, a reaction's stoichiometry, its limiting reagent and yields.
#include "lab/calculator.hpp"

#include "chem/builtin_ids.hpp"
#include "chemdata/provenance.hpp"
#include "lab/reference_tables.hpp"
#include "lab/tables.hpp"

#include <doctest/doctest.h>

#include <cmath>

#include "reach.hpp"
using namespace lab::calc;

namespace {

const chem::Reaction &reaction(int index) {
	return chem::builtin_reactions()[static_cast<size_t>(index)];
}

} // namespace

TEST_CASE("calculator: a formula's molar mass and its composition, from the tables' atomic weights (Stage 58)") {
	const chem::SpeciesTable &t = chem::builtin_species();
	const MolarMass penta = molar_mass(t, "CuSO4.5H2O");
	REQUIRE_MESSAGE(penta.ok, penta.why);
	CHECK(penta.g_per_mol == doctest::Approx(63.546 + 32.06 + 9 * 15.999 + 10 * 1.008).epsilon(1e-12)); // 249.68
	CHECK(penta.g_per_mol == doctest::Approx(static_cast<double>(t.molar_mass_ug(chem::builtin::copper_sulfate_pentahydrate)) * 1e-6).epsilon(1e-12));
	double share = 0.0;
	for (const auto &[symbol, pct] : penta.shares) {
		share += pct;
		if (symbol == "Cu") {
			CHECK(pct == doctest::Approx(100.0 * 63.546 / 249.68).epsilon(1e-4)); // 25.45 %
		}
	}
	CHECK(share == doctest::Approx(100.0));
	CHECK(molar_mass(t, "Cu2CO3(OH)2").g_per_mol == doctest::Approx(221.11).epsilon(1e-4)); // malachite
	const MolarMass gold = molar_mass(t, "AuCl3");
	CHECK_FALSE(gold.ok);
	CHECK(gold.why.find("Au") != std::string::npos);
	CHECK_FALSE(molar_mass(t, "cuso4").ok);
	CHECK_FALSE(molar_mass(t, "").ok);
}

TEST_CASE("calculator: moles, a solution's mass and a dilution (Stage 58)") {
	CHECK(moles(2.497, 249.68) == doctest::Approx(0.0100008).epsilon(1e-5));
	CHECK(grams(0.01, 249.68) == doctest::Approx(2.4968));
	CHECK(solution_grams(0.0400, 250.0, 249.68) == doctest::Approx(2.4968)); // 250 mL of 0.0400 M from the pentahydrate
	CHECK(dilution_ml(0.100, 0.0100, 100.0) == doctest::Approx(10.0));
}

TEST_CASE("calculator: a reaction's stoichiometry, its limiting reagent and its yield (Stage 58)") {
	const chem::SpeciesTable &t = chem::builtin_species();
	const chem::Reaction &r = reaction(chem::builtin::reaction::copper_oxide_dissolution); // CuO + H2SO4 -> CuSO4 + H2O
	CHECK(equation(t, r) == "CuO(s) + H2SO4(aq) -> CuSO4(aq) + H2O(l)");
	// 2.00 g of the oxide and 0.0100 mol of the acid (0.98 g): the acid limits
	const Stoichiometry s = stoichiometry(t, r, { 2.00, 0.0100 * 98.072, std::nullopt, std::nullopt });
	REQUIRE_MESSAGE(s.ok, s.why);
	CHECK(s.limiting == 1);
	CHECK(s.extent == doctest::Approx(0.0100).epsilon(1e-6));
	CHECK(s.terms[2].g == doctest::Approx(0.0100 * 159.60).epsilon(1e-4)); // the copper sulfate it can make
	CHECK(s.terms[0].g == doctest::Approx(0.0100 * 79.545).epsilon(1e-4)); // the oxide it uses
	CHECK(percent_yield(1.436, s.terms[2].g) == doctest::Approx(90.0).epsilon(0.001));
	// a product's mass alone says how far it went
	const Stoichiometry back = stoichiometry(t, r, { std::nullopt, std::nullopt, 1.596, std::nullopt });
	REQUIRE(back.ok);
	CHECK(back.terms[0].g == doctest::Approx(0.79545).epsilon(1e-3));
	CHECK_FALSE(stoichiometry(t, r, {}).ok);
	CHECK_FALSE(stoichiometry(t, r, { -1.0 }).ok);
	// malachite's decomposition, two of the oxide a formula
	const chem::Reaction &m = reaction(chem::builtin::reaction::malachite_decomposition);
	const Stoichiometry heat = stoichiometry(t, m, { 2.211 });
	REQUIRE(heat.ok);
	CHECK(heat.terms[1].g == doctest::Approx(2.0 * 0.01 * 79.545).epsilon(1e-3)); // 1.591 g of the oxide from 2.211 g
}

TEST_CASE("calculator: the reference's solubility is the model's own equilibrium (Stage 58)") {
	const chem::SpeciesTable &t = chem::builtin_species();
	const chem::Reaction &r = reaction(chem::builtin::reaction::pentahydrate_crystallization);
	const double m20 = solubility(t, r, chem::builtin::copper_sulfate_aq, 293.15);
	// Stage 57's measured run settled to 1.2375 mol/kg at 20 C (19.75 g per 100 g); (Stage 341) with the activities at
	// their temperature and copper sulfate's heat fitted again to its solubility from 0 to 100 C, 1.2318 (19.66 g)
	CHECK(m20 == doctest::Approx(1.2318).epsilon(0.002));
	CHECK(solubility(t, r, chem::builtin::copper_sulfate_aq, 333.15) == doctest::Approx(2.5969).epsilon(0.003));
}

#include "lab/ui.hpp"
#include "pupil.hpp"

TEST_CASE("calculator screen: the notebook's tabs, the reference's pages from the tables, a formula refused saying why (Stage 58)") {
	pupil::Pupil p("data/benches/prepare.json", "data/tutorials/prepare.json", false);
	p.click("notebook");
	float x = 0, y = 0;
	CHECK_FALSE(p.ui->locate("notebook:calc:mass", x, y)); // the notebook's own tab first
	p.click("notebook:tab:reference");
	const auto eased = [&p] { // (Stage 1487) the compendium's list and table ease one into the other (SM1, FOCUS_FADE_S)
		for (int k = 0; k < 20; ++k) {
			p.ui->frame(1.0 / 60.0);
		}
	};
	p.click("notebook:ref:elements"); // (Stage 1487: the compendium's periodic table, Stage 58's page of weights gone)
	eased();
	CHECK(p.drawn("Compendium: periodic table"));
	CHECK_FALSE(p.drawn("Cu  63.546 g/mol"));
	p.click("notebook:ref:compendium"); // (Stage 1277: the species' table became the compendium, the substances met)
	eased();
	CHECK(p.drawn("substances not yet met stay hidden"));
	p.click("notebook:ref:reactions");
	eased(); // (Stage 1486: a page change fades in, SM1)
	CHECK(p.drawn("CuO(s) + H2SO4(aq) -> CuSO4(aq) + H2O(l)"));
	CHECK(p.drawn("first order, Ea 147.6 kJ/mol"));
	p.click("notebook:ref:solubility"); // (Stage 1486: Stage 58's copper sulfate page is the solubility table, one row of it: its pages test_reference_pages.cpp)
	eased();
	CHECK(p.drawn("g/100 g"));
	{ // (Stage 1546; Stage 58's check of copper sulfate's 19.7 restored) its row's 20 C cell: the table's own value, the model's
		std::string why;
		const std::shared_ptr<const chemdata::Sources> sources = chemdata::read_sources(pupil::read("data/sources.json"), chemdata::OFFICIAL, why);
		REQUIRE_MESSAGE(sources != nullptr, why);
		lab::page::Works works;
		REQUIRE_MESSAGE(lab::page::read_works(pupil::read("data/references.json"), works, why), why);
		const lab::reftab::RefTable table = lab::reftab::make(lab::reftab::Table::solubility, lab::builtin_tables(), sources.get(), works);
		const lab::reftab::Row *row = table.row("copper_sulfate_pentahydrate");
		REQUIRE(row != nullptr);
		size_t at = table.columns.size();
		for (size_t c = 0; c < table.columns.size(); ++c) {
			if (table.columns[c].label.find("20") == 0) {
				at = c;
			}
		}
		REQUIRE(at < row->cells.size());
		const std::string value = row->cells[at].value.substr(0, row->cells[at].value.find(' ')); // (the number: its unit is the column's, drawn dim under its head)
		CHECK(value.find("19.7") == 0); // g per 100 g of water at 20 C: the model's own 19.66 (Stage 341)
		// the page lists 100 rows and shows a dozen: the wheel (no button) brings the row into the list, as a hand's would, a frame at a time
		float rx = 0.0f, ry = 0.0f;
		REQUIRE(p.ui->locate("notebook:ref:solubility", rx, ry));
		p.ui->pointer(rx, ry + 300.0f, false); // (over the list, under the strip)
		bool seen = p.drawn(value);
		for (const float dy : { -40.0f, 40.0f }) { // (one way, then the other where that way ends)
			for (int k = 0; k < 120 && !seen; ++k) {
				p.ui->pan(0.0f, dy);
				for (int f = 0; f < 6; ++f) {
					p.ui->frame(1.0 / 60.0);
				}
				seen = p.drawn(value);
			}
		}
		CHECK_MESSAGE(seen, "the wheel never brought copper sulfate's " << value << " into the list");
	}
	p.click("notebook:tab:calculator");
	p.click("notebook:calc:mass");
	p.click("notebook:calc:field:0");
	p.type("AuCl3");
	CHECK(p.drawn("the tables know no Au"));
	p.click("notebook:calc:field:0"); // clicked again: what is typed replaces it
	p.type("Cu2CO3(OH)2");
	CHECK(p.drawn("M = 221.114 g/mol"));
	p.click("notebook:calc:reaction");
	CHECK(reach::locate(*p.ui, "notebook:calc:field:4", x, y)); // its terms and the yield's field
	CHECK_FALSE(p.ui->locate("notebook:calc:field:6", x, y));
}
