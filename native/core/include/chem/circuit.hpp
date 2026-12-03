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

// One path of a couple's exchange (data/electrodes.json; Stage 139): its exchange current density `i0` (A/m^2) at its
// source's molality of the ion that reacts (`molal`, mol/kg), scaled to another by (m / molal)^order (i0 = n F k
// c^(1 - alpha_c): order 1 - alpha_c); and by another species it goes with, (m_with / with_molal)^with_order (none:
// `with` invalid; copper's in acid, first order in H+)
struct CouplePath {
	double i0 = 0.0, molal = 1.0, order = 0.5;
	SpeciesId with;
	double with_molal = 1.0, with_order = 0.0;
};
// A couple's kinetics on an electrode's material: its exchange current the sum of its paths' (Stage 139: each measured
// in its own solution); its cathodic and anodic transfer coefficients
struct CoupleKinetics {
	int32_t half = -1; // builtin_half_reactions()'s
	double alpha_c = 0.5, alpha_a = 0.5;
	std::span<const CouplePath> paths;
};
// an electrode's material: the solid it is made of and the couples that run on it
struct ElectrodeMaterial {
	std::string_view id;
	SpeciesId metal;
	std::span<const CoupleKinetics> couples;
};
// the natural convection at a vertical electrode (Wilke, Eisenberg and Tobias): Sh = a (Sc Gr)^power over its height
struct ConvectionLaw {
	double a = 0.0, power = 0.0;
};
std::span<const ElectrodeMaterial> builtin_materials();
const ConvectionLaw &builtin_convection();
int32_t material_of(std::string_view id); // -1: none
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

} // namespace chem
