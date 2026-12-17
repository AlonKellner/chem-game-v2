// Floating and banding in the kernel (GAME_SPEC §6 "Floating and banding", Stage 485; T-SEP-11): FL1 (§18), a column's
// solids lie at their bands. Water over 20 % salt water in a 15 mL tube: polyethylene terephthalate (1.39 g/cm^3) sinks
// through both, polystyrene (1.05) rests on the salt water, polypropylene (0.905) floats on the water. FL1 fires on
// each set where it does not rest, and stratify's moves leave the column as FL1 holds it.
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <string>
#include <vector>

using namespace chem;

namespace {

constexpr double RADIUS = 0.0075; // m: a 15 mL centrifuge tube's inside
constexpr double AREA = 3.14159265358979323846 * RADIUS * RADIUS;
constexpr double KELVIN = 298.15;

Amount amount_of(double mol) {
	bool ok = false;
	const Amount a = amount_from_mol(mol, ok);
	REQUIRE(ok);
	return a;
}

struct Column {
	CellId top;
	std::vector<CellId> layers;
	std::unique_ptr<Simulation> sim;
};

struct Bead {
	SpeciesId species;
	double g = 0.0;
	int layer = 0; // -1: the tube's top
};

double g_per_mol(SpeciesId s) {
	return static_cast<double>(builtin_species().molar_mass_ug(s)) * 1e-6;
}

// a 15 mL tube, its first layer 4 g of water, its second 4 g of water with 1 g of salt (20 % by mass; `inverted`, the
// other way up), each bead set in the layer it names
Column tube(const std::vector<Bead> &beads, bool inverted = false) {
	const SpeciesTable &table = builtin_species();
	World::Builder b(table);
	Column out;
	const CellId air = b.add_cell("air");
	b.set_amount(air, builtin::nitrogen, amount_of(6e-4)).set_amount(air, builtin::oxygen, amount_of(1.6e-4)).set_temperature(air, KELVIN);
	out.top = b.add_rigid_cell("tube", 15e-6);
	b.add_edge(out.top, air, PHASES_GAS);
	b.set_amount(out.top, builtin::glass, amount_of(8.0 / 60.08)).set_temperature(out.top, KELVIN);
	CellId over = out.top;
	for (int i = 0; i < 4; ++i) {
		const CellId layer = b.add_layer_cell("tube layer " + std::to_string(i + 1));
		b.add_column_edge(layer, over);
		out.layers.push_back(layer);
		over = layer;
	}
	b.set_column(out.top, AREA);
	const CellId fresh = out.layers[inverted ? 1 : 0], brine = out.layers[inverted ? 0 : 1];
	b.set_amount(fresh, builtin::water, amount_of(4.0 / 18.015)).set_temperature(fresh, KELVIN);
	const double salt = 1.0 / 58.44; // 1 g of NaCl in 4 g of water: 20 % by mass
	b.set_amount(brine, builtin::water, amount_of(4.0 / 18.015)).set_temperature(brine, KELVIN);
	b.set_amount(brine, builtin::sodium_ion, amount_of(salt)).set_amount(brine, builtin::chloride_ion, amount_of(salt));
	for (const Bead &bead : beads) {
		const CellId in = bead.layer < 0 ? out.top : out.layers[static_cast<size_t>(bead.layer)];
		b.set_amount(in, bead.species, amount_of(bead.g / g_per_mol(bead.species)));
	}
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	out.sim = std::make_unique<Simulation>(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	out.sim->set_checking(false);
	return out;
}

// the column's cells, its top first, as it is now
std::vector<CellId> column(const Column &t) {
	std::vector<CellId> out{ t.top };
	for (CellId at = t.top;;) {
		CellId next{};
		for (const Edge &e : t.sim->world().edges()) {
			if (e.open && e.column && e.b == at) {
				next = e.a;
			}
		}
		if (next.index < 0) {
			return out;
		}
		out.push_back(next);
		at = next;
	}
}

// the cell of the column that holds the species (its index down the column), -1 with none, -2 where two do
int where(const Column &t, SpeciesId s) {
	int at = -1;
	const std::vector<CellId> cells = column(t);
	for (size_t i = 0; i < cells.size(); ++i) {
		if (t.sim->world().snapshot_cell(cells[i]).amount[static_cast<size_t>(s.index)] > 0) {
			at = at == -1 ? static_cast<int>(i) : -2;
		}
	}
	return at;
}

// the liquid's density in the column's cell i, kg/m^3 (0 with none)
double rho_at(const Column &t, size_t i) {
	double rho = 0.0;
	const CellState &s = t.sim->world().snapshot_cell(column(t)[i]);
	return cell_liquid_volume(builtin_species(), s, KELVIN, true) > 0.0 && liquid_density(builtin_species(), s, KELVIN, rho) ? rho : 0.0;
}

} // namespace

TEST_CASE("floating: FL1 fires on a bead that has not sunk or floated to its band, and stratify leaves each at its own (Stage 485)") {
	Column t = tube({ Bead{ builtin::pet, 0.2, 0 }, Bead{ builtin::polystyrene, 0.2, 0 }, Bead{ builtin::polypropylene, 0.2, 1 } });
	const Violations set_out = check_FL1(builtin_species(), t.sim->world(), t.top);
	REQUIRE(set_out.size() == 2);
	CHECK(set_out[0].rfind("FL1: ", 0) == 0);
	CHECK(set_out[0].find("pet") != std::string::npos);
	CHECK(set_out[1].find("polypropylene") != std::string::npos);
	t.sim->set_step_seconds(1.0);
	for (int k = 0; k < 3; ++k) {
		t.sim->step();
	}
	const Violations rested = check_FL1(builtin_species(), t.sim->world(), t.top);
	CHECK_MESSAGE(rested.empty(), (rested.empty() ? std::string() : rested.front()));
	// the water risen into the top, the salt water under it
	REQUIRE(rho_at(t, 0) > 990.0);
	REQUIRE(rho_at(t, 0) < 1010.0);
	REQUIRE(rho_at(t, 1) > 1140.0);
	// polyethylene terephthalate through to the foot of the salt water (split in two by its gradient, Stage 444)
	int lowest = 1;
	for (size_t i = 2; i < column(t).size(); ++i) {
		lowest = rho_at(t, i) > 0.0 ? static_cast<int>(i) : lowest;
	}
	CHECK(where(t, builtin::pet) == lowest);
	CHECK(where(t, builtin::polystyrene) == 0);
	CHECK(where(t, builtin::polypropylene) == 0);
}

TEST_CASE("floating: FL1 passes over a column whose lighter liquid lies under, and fires on a bead lying dry over liquid (Stage 485)") {
	// the salt water over the water overturns before anything rests: a bead in it is passed over
	Column inverted = tube({ Bead{ builtin::pet, 0.2, 0 } }, true);
	CHECK(check_FL1(builtin_species(), inverted.sim->world(), inverted.top).empty());
	// a bead in the dry top, liquid under it, falls in, however light it is
	Column dry = tube({ Bead{ builtin::polypropylene, 0.2, -1 } });
	const Violations v = check_FL1(builtin_species(), dry.sim->world(), dry.top);
	REQUIRE(v.size() == 1);
	CHECK(v[0].find("polypropylene") != std::string::npos);
	CHECK(v[0].find("no lighter than") != std::string::npos);
}
