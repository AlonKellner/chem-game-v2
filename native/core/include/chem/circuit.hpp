#pragma once

#include "chem/world.hpp"

#include <cstddef>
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

// (Stage 1283) a branch of a circuit's nodal solve (Simulation::conduct's): its current from p to q at the nodes'
// potentials
struct CircuitBranch {
	enum class Kind : uint8_t { Resistor, Interface, Supply, Diode };
	Kind kind = Kind::Resistor;
	size_t p = 0, q = 0; // current from p to q
	double ohms = 0.0, emf = 0.0; // a resistor: (V_p - V_q - emf) / ohms
	double volts = 0.0, amps = 0.0; // a supply, p its positive: -amps tanh((volts - (V_p - V_q)) / (ohms amps))
	double saturation = 0.0, thermal_v = 0.0; // (Stage 140) a diode's junction, p its anode: saturation (e^((V_p - V_q) / thermal_v) - 1)
	// an interface, p its metal's node, q its surface's: its anodic current at eta = V_p - V_q - e_eq
	double e_eq = 0.0, i0 = 0.0, area = 0.0, alpha_c = 0.5, alpha_a = 0.5, limit_c = NO_LIMIT, limit_a = NO_LIMIT, kelvin = 298.15;
	size_t interface = 0; // Conducted::interfaces' index
	size_t segment = 0; // a liquid segment's: Conducted::segments' index + 1 (0: a lead or a meter, or an access)
	bool load = false; // a lead's or a meter's: its heat goes to the room
	size_t liquid_a = 0, liquid_b = 0; // a segment's or an access's cells (nodes' cells), for its heat
};
// (Stage 1283) the potentials `v` (sized to `nodes`) that balance every node's currents, one node of each connected part
// held at nought, from a first guess (each metal at its first interface's equilibrium); false: not solved
bool solve_circuit(const std::vector<CircuitBranch> &branches, size_t nodes, std::vector<double> &v);

} // namespace chem
