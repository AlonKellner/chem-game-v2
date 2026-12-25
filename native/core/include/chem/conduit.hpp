#pragma once

#include <array>
#include <vector>

// (Stage 89, GAME_SPEC §6, Flow between vessels) A conduit: what joins two vessels and holds back what crosses it.
// Round pieces in series (a nozzle, a tube, a nozzle), each a bore and a length; its law from its geometry alone,
// pure. A mass rate m through it takes the drop
//   rho dP = sum over its pieces of m^2 / (2 A^2) (64 x + N12(a, b) + e),  x = L / (D Re)
// 64 x: Poiseuille's drop. Over it, the piece's entrance, seen two ways: a, attached (what Shah's laminar developing
// flow has over Poiseuille's, `entrance_excess`: 1.25 heads long, the boundary layer's short); b, separated (a
// contraction's loss, 0.5 (1 - A / A_before) where it narrows, and what Churchill's friction, `friction_factor`, has
// over Poiseuille's times L / D: nothing until it is turbulent). N12 their 12-norm: whichever loses more, joined as
// Churchill joins his regimes. e: Borda and Carnot's expansion out of it, (1 - A / A_after)^2 (into a vessel: 1). The
// Reynolds number m D / (A mu) holds no density, so the right side is one function for a liquid and a gas:
// `conduit_drive`.
namespace chem {

struct Piece {
	double bore = 0.0, length = 0.0; // m
	bool operator==(const Piece &) const = default;
};

inline constexpr int MAX_PIECES = 4;

struct Conduit {
	std::array<Piece, MAX_PIECES> pieces{}; // from the edge's a to its b
	int count = 0; // none: nothing holds back what crosses (the limit of a wide one)
	bool operator==(const Conduit &) const = default;
};

// every piece of a bore and a length above 0 and finite, no more than MAX_PIECES (none is good: no conduit)
bool good(const Conduit &conduit);

// The correlations' own numbers (data/flow.json, embedded by chem_datagen).
struct FlowLaw {
	double laminar = 0.0, join = 0.0, log = 0.0, smooth = 0.0, smooth_power = 0.0, transition = 0.0, power = 0.0; // Churchill 1977
	double entrance = 0.0, excess = 0.0, developed = 0.0, c = 0.0; // Shah 1978
	double contraction = 0.0; // a sharp-edged contraction's loss
	double dean_onset = 0.0, dean_power = 0.0; // White 1929 (Stage 95)
	double curved = 0.0, curved_slope = 0.0, curved_power = 0.0, curved_onset = 0.0, curved_straight = 0.0; // Ito 1959
	// (Stage 98) a long bubble's rise past a liquid: Viana et al. 2003's thirteen numbers (a to m); the least
	// rho g r^2 / sigma that moves, upright (Bretherton 1961) and aslant (Marcotte et al. 2024: its least, the angle
	// it is at, its two terms); the width of the fit between that and Viana's range; the angle under which Zukoski
	// 1966's part holds no more, and his curve (ten pairs: degrees from level, w); water's surface tension (IAPWS
	// 2014: B N/m, b, mu, Tc K)
	std::array<double, 13> viana{};
	double bubble_least = 0.0;
	std::array<double, 4> marcotte{};
	double bubble_fade = 0.0;
	double zukoski_from = 0.0;
	std::array<double, 20> zukoski{};
	std::array<double, 4> tension{};
	// (Stage 697, GAME_SPEC §6 Blending) Grenville and Nienow's blend time in a stirred vessel: n theta Po^(1/3) (D/T)^2 =
	// `blend` to the homogeneity `blend_homogeneity` (a share), the liquid as deep as the vessel is wide
	double blend = 0.0, blend_homogeneity = 0.0;
	// (Stage 1380, GAME_SPEC §6 A front between two layers) Kato and Nishiwaki's liquid axial dispersion in a bubble column:
	// u_G D_T / E_L = [0] Fr / (1 + [1] Fr^[2]), Fr = u_G / sqrt(g D_T)
	std::array<double, 3> dispersion = {};
};
const FlowLaw &builtin_flow();

// Churchill's friction factor (Darcy's) of a smooth round pipe at a Reynolds number above 0: 64 / Re laminar, the
// transition and the turbulent law in one.
double friction_factor(double reynolds);

// Shah's drop, over rho v^2 / 2, of laminar flow developing from a uniform profile over x = L / (D Re) > 0: the
// boundary layer's 13.76 sqrt(x) short, 64 x + 1.25 long; and what it has over Poiseuille's 64 x (never below 0).
double entrance_drop(double x);
double entrance_excess(double x);

// rho dP (kg/m^3 Pa) that a mass rate (kg/s, at least 0) takes through the conduit at a viscosity (Pa s), from its
// first piece to its last (`back`: from its last to its first). Rising with the rate. 0 with no conduit.
double conduit_drive(const Conduit &conduit, double rate, double viscosity, bool back = false);

// The rate (kg/s) that rho dP = `drive` pushes through it: the root of the above. 0 at no drive, and with no conduit
// or no viscosity (nothing to say how fast). (Stage 94) `give`: what a rate takes off its own drive, kg/m^3 Pa per
// kg/s (a liquid's crossing lowers the surface it leaves and raises the one it joins: rho g dt (1/A_from + 1/A_to)
// over a step): the root of conduit_drive(m) + give m = drive, so a crossing never passes the level it runs to.
double conduit_rate(const Conduit &conduit, double drive, double viscosity, bool back = false, double give = 0.0);

// A liquid's rate (kg/s) from a vessel at `from` Pa into one at `to` (0 unless from > to): at its density.
double liquid_rate(const Conduit &conduit, double from, double to, double density, double viscosity, bool back = false, double give = 0.0);

// A gas's rate (kg/s) from `from` Pa into `to`: at the density of the mean pressure at the giver's temperature,
// rho = M (from + to) / (2 R T) (the isothermal pipe's M (from^2 - to^2) / (2 R T), less its acceleration), and never
// above the choked rate through its narrowest section, A from sqrt(gamma M / (R T)) (2 / (gamma + 1))^((gamma + 1) /
// (2 (gamma - 1))). `molar_mass` kg/mol, `gamma` its heat capacities' ratio.
double gas_rate(const Conduit &conduit, double from, double to, double kelvin, double molar_mass, double gamma, double viscosity, bool back = false);

// (Stage 95, GAME_SPEC §6, Tubes) A turn. A curved pipe's friction over a straight one's, laminar, at a Dean number
// De = Re sqrt(a / R) (a the bore's radius, R the centre-line's): White's 1929, 1 up to De = 11.6. And a curved
// pipe's friction factor (Darcy's) at a Reynolds number and a curvature a / R (0: straight): the most of the straight
// pipe's (friction_factor), the laminar 64 / Re by White's ratio, and the straight pipe's turbulent friction
// (Churchill's without its laminar term) by Ito's 1959 ratio at Re (a / R)^2. `turn_heads`: what a length of a turn of a centre-line radius adds, in velocity heads, over
// a straight tube of that length: the curved friction's excess times length / bore. A fully developed coil's,
// taken for a short turn too (GAME_SPEC §6: what is left out).
double dean_ratio(double dean);
double curved_friction(double reynolds, double curvature);
double turn_heads(double bore, double radius, double length, double reynolds);

// (Stage 95, GAME_SPEC §6, Tubes) A tube's law by stretches: a slug's friction is its share of what the law above
// gives the whole tube. `tube_heads`: the loss, in velocity heads, of a flow that entered a tube of a bore from a
// vessel, from its inlet to a distance along it, at a Reynolds number above 0: a piece's law without its expansion,
// 64 x + N12(a(x), c + t), x = distance / (bore Re). At no distance, the contraction alone.
double tube_heads(double bore, double distance, double reynolds);

// A stretch of a tube: from `from` to `to` metres from the inlet its flow came in at (0 <= from <= to), with what
// of each turn lies in it; `out`: it ends at the tube's outlet, with the expansion into a vessel (one head).
struct Turn {
	double radius = 0.0, length = 0.0; // m: the centre-line's radius, and the length of the turn within the stretch
};
struct Stretch {
	double bore = 0.0, from = 0.0, to = 0.0;
	bool out = false;
	std::vector<Turn> turns;
};

// rho dP that a mass rate takes over the stretch: the heads at `to` less those at `from` (from the inlet itself, all
// of them: the contraction is the inlet's), each turn's (`turn_heads`), and the outlet's. A tube of one fluid, its
// stretches summed, is the conduit of one piece above. Rising with the rate; 0 at no rate.
double stretch_drive(const Stretch &stretch, double rate, double viscosity);

// The rate (kg/s) that rho dP = `drive` pushes through the stretch, with what the rate takes off its own drive
// (`give`, as conduit_rate's): the root of stretch_drive(m) + give m = drive. 0 where nothing holds it (no length, no
// inlet, no outlet, no give: nothing to say how fast).
double stretch_rate(const Stretch &stretch, double drive, double viscosity, double give = 0.0);

// A gas's rate through the stretch from `from` Pa to `to`, as gas_rate above: at the mean pressure's density, never
// above the choked rate through the bore.
double stretch_gas_rate(const Stretch &stretch, double from, double to, double kelvin, double molar_mass, double gamma, double viscosity);

// An interface between two slugs: the volume rate (m^3/s) at which a pressure difference `drive` (Pa, what is left
// of it once the weights are taken) moves it, each side's stretch at its own density and viscosity and one volume
// rate through both: the root of stretch_drive_a(rho_a q) / rho_a + stretch_drive_b(rho_b q) / rho_b + give q =
// drive (`give`: Pa per m^3/s). 0 at no drive, or where a side has no density or no viscosity.
double interface_rate(const Stretch &a, double density_a, double viscosity_a, const Stretch &b, double density_b, double viscosity_b, double drive, double give = 0.0);

// (Stage 98, GAME_SPEC §6, Tubes: the lighter passing the heavier) A long bubble's rise through a liquid at rest in
// a round tube. `surface_tension`: water's against its vapour at T, N/m (IAPWS 2014; every liquid's until each has
// its own). `bubble_froude`: Viana et al.'s Fr = U / sqrt(g D) upright, by the Eotvos number g rho D^2 / sigma and
// the buoyancy Reynolds number sqrt(D^3 g (rho - rho_lighter) rho) / mu (their fit; stated for Eo over 6).
// `bubble_least`: the least Eotvos number at which a bubble moves at all in a tube whose rise is `sine` of its
// angle from level (Bretherton's 3.37 upright, Marcotte et al.'s aslant). `bubble_rise`: the speed along the tube,
// m/s, of the lighter fluid's nose up through the heavier: Viana's and Zukoski's part for the angle, brought to
// nought at the least Eotvos number that moves, and to nought at level (a closed tube: nothing drives it). 0 where
// the heavier is not the denser, or has no viscosity or tension.
double surface_tension(double kelvin);
double bubble_froude(double eotvos, double reynolds);
double bubble_least(double sine);
double bubble_rise(double bore, double sine, double density, double lighter, double viscosity, double tension);

} // namespace chem
