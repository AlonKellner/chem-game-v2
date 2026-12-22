// A glass vessel's own modes (GAME_SPEC §13.22, Stage 745): its wall and floor a thin shell of revolution, solved by
// conical finite elements for each number of waves n round it (Love's thin-shell strains; Grafton and Strome's
// element: u and v linear, w a cubic along the meridian), a liquid in it an added mass on what it wets. What the
// sound strikes when glass is set down or stoppered; built ahead into data/glass_modes.json (chem_tool glass-modes).
#pragma once

#include <array>
#include <string>
#include <string_view>
#include <vector>

namespace lab::glass {
struct Vessel;
}

namespace lab::shell {

// A point of the meridian (m): its radius and height, the glass's thickness there, and what a liquid against it adds
// to its mass, kg/m^2 (0: dry)
struct Node {
	double r = 0.0, z = 0.0, h = 0.0, wet = 0.0;
};

struct Material { // (the table's: data/sound.json's wall, borosilicate glass 3.3, ISO 3585)
	double young_pa = 63e9, kg_m3 = 2230.0, poisson = 0.2;
};

// a mode: its frequency, and how far its shape swings at the node `base_node` (the base's edge) and at the brim (its
// greatest swing 1): how much a blow there sets it ringing
// (Stage 832) and its share of the vessel's mass as the vessel is stopped short: along its axis for n 0, across it for
// the beam's n 1 (its effective mass over the whole's; 0 for n >= 2, which no straight stop rings)
struct Mode {
	double hz = 0.0, base = 0.0, brim = 0.0, share = 0.0;
};

// The lowest `count` modes with n waves round it (n >= 2, or (Stage 832) n 0, its two whole motions passed over) of the shell along `meridian` (from the axis outward and
// up; its first node at the axis is held, its last free)
std::vector<Mode> modes(const std::vector<Node> &meridian, int n, int count, int base_node, const Material &glass = {});

// A vessel's meridian, its outside's chain cut into some `elements` straight pieces (m), the floor's thickness under
// its corner and the wall's over it; a liquid of density rho to the inside height `level_cm` wetting it with its
// added mass for n waves, rho r / n (a liquid in a cylinder: Lamb); `base_node`: where its floor meets its wall
std::vector<Node> meridian(const glass::Vessel &vessel, int elements, double level_cm = 0.0, double rho = 0.0, int n = 2, int *base_node = nullptr);

// (Stage 781) The vessel bent whole as a beam, free at both ends (n = 1: a slender tube's clink, far under its wall's
// own ring): Euler and Bernoulli's beam along its axis in `elements` Hermite pieces, each slice's stiffness its outside
// ring's E pi (r^4 - r_in^4) / 4, its mass its glass's and the liquid's in it to `level_cm` (moving with it whole); its two rigid
// motions passed over, its lowest `count` bending modes, each's swing at its foot and its brim
std::vector<Mode> beam_modes(const glass::Vessel &vessel, int elements, double level_cm, double rho, int count, const Material &glass = {});

// Rayleigh's inextensional ring (a long thin cylinder free at both ends): its n-wave frequency
double ring_hz(double radius_m, double thickness_m, int n, const Material &glass = {});

// The table of every offered glassware size's modes, as data/glass_modes.json holds it
std::string table_json();

// A glassware size's modes as the table gives them, its lowest six of its axisymmetric (n 0), its beam's (n 1) and its wall's (n 2 to 5), filled to `fill` of its inside height with a liquid of
// density rho: the table's water fills drawn straight between, the liquid's added mass scaled by its density; none
// (all 0) for a size it does not hold
// (Stage 832) its lowest six (n 0 and 1 where a straight stop rings them), each's n and its share
constexpr size_t WALL_MODES = 6;
struct Wall {
	std::array<double, WALL_MODES> hz{}, base{}, brim{}, share{};
	std::array<int, WALL_MODES> n{};
};
Wall wall(std::string_view kind, double nominal_ml, double fill, double rho);

} // namespace lab::shell
