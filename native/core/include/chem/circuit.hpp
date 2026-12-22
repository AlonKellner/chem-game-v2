#pragma once

#include "chem/world.hpp"

#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

// Cells and circuits (GAME_SPEC §9, Stage 110): the data of its electrodes (what a circuit is made of, as the world
// holds it, is world.hpp's Circuit). The current itself is the simulation's (Simulation::conduct, src/circuit.cpp), applied through the third
// primitive (World::conduct).
namespace chem {

// (Stage 478) the build's own: builtin_species().electrodes()'s materials and convection; a world's are its table's
std::span<const ElectrodeMaterial> builtin_materials();
const ConvectionLaw &builtin_convection();
int32_t material_of(std::string_view id); // -1: none (the build's)
// an electron on the hydrogen scale (GAME_SPEC §9): half a hydrogen molecule less a hydrogen ion, each at its standard
// state and `kelvin`: its Gibbs energy, J/mol (`enthalpy`: its enthalpy); nought in a table without them
double electron_gibbs(const SpeciesTable &table, double kelvin, double *enthalpy = nullptr);
// an interface's anodic current density (A/m^2) at its overpotential: Butler and Volmer's (Stage 139: each way's own
// transfer coefficient), each way capped by its
// limiting current (GAME_SPEC §9: i0 (e^(aa f eta) - e^(-ac f eta)) / (1 + i0/iLa e^(aa f eta) + i0/iLc e^(-ac f eta)));
// a limit infinite caps nothing, a limit of nought runs nothing that way (Stage 139: what it would use is not there).
// Its slope in eta (the solve's and J3's)
double interface_current(double i0, double alpha_c, double alpha_a, double limit_c, double limit_a, double kelvin, double eta, double *slope = nullptr);
// no limit (an interface's way that nothing caps)
inline constexpr double NO_LIMIT = __builtin_huge_val();
// (Stage 744) a couple on an electrode's material in `cell` at `kelvin`: its equilibrium potential (V, on the hydrogen
// scale: the half's affinity as a reduction over n F, an aqueous ion absent taken at a quantum, a gas as a bubble of
// it alone) and its exchange current density (A/m^2: its paths', the ion's molality taken at least `floor`, the
// circuit's a micromole a kilogram); `probe`: the cell as the couple takes it. False where its affinity is not defined
bool couple_at(const SpeciesTable &table, const CellState &cell, const CoupleKinetics &couple, double kelvin, const CellMeta *meta, double &e_eq, double &i0, CellState *probe = nullptr,
		double floor = 1e-6);
// (Stage 744, GAME_SPEC §7 Surface law) a piece of `material` alone in the liquid of `cell`: its mixed potential (V),
// where every couple on it passes nought together, and its own couple's anodic current there (A/m^2; `electrons`:
// that half's). The ion's molality taken as it is (no floor). False where its own couple is not defined
bool mixed_potential(const SpeciesTable &table, const CellState &cell, int32_t material, double kelvin, const CellMeta *meta, double &potential, double &metal_current,
		int32_t *electrons = nullptr);

} // namespace chem
