#pragma once

namespace chem {
class SpeciesTable;
struct CellState;
} // namespace chem

// Drops (GAME_SPEC §11, Drops; Stage 174; docs/TDD_174_DROPS.md; R-LIQ-3): how much liquid a tip lets fall at a
// time, when what leaves it is drops and when a stream, and where a stream breaks into drops. Pure: a liquid's
// surface tension, density and viscosity, and lengths. Lengths in cm, volumes in cm^3, rates in mL/s; the data
// (data/drops.json) and its sources in docs/DATA_SOURCES.md.
namespace lab::drops {

// What a liquid brings: its surface tension (N/m), its density (kg/m^3) and its viscosity (Pa s). None (a tension
// of nought) for what is no liquid.
struct Liquid {
	double tension = 0.0, density = 0.0, viscosity = 0.0;
};
// a cell's liquid's, at its temperature (K)
Liquid of(const chem::SpeciesTable &table, const chem::CellState &cell, double kelvin);

// Tate's law, corrected. A drop hangs from a tip by the tension round the tip's wetted rim, 2 pi r gamma, and falls
// when it weighs that; less what stays on the tip, which Harkins and Brown measured as a function of the tip's
// radius over the cube root of the fallen drop's volume. Lando and Oakley's fit of it: m g = r gamma / F(x),
// x = r / V^(1/3), F = c0 + c1 x + c2 x^2 (F = 1 / 2 pi would be Tate's own). `weight_factor`: F at x, x taken
// within the fit's range, and no less than Tate's (a drop is not heavier than its tip can hold).
double weight_factor(double x);
// The volume of the drop a tip of radius `tip_cm` (its wetted rim's) lets fall, slowly formed: where V rho g =
// r gamma / F(r / V^(1/3)). A tip wider than the fit reaches (a lip, a rod's flat end) lets fall the drop of the
// widest it covers: what hangs from a wide wet surface is as large as the liquid's own length lets it be, not the
// surface's.
double drop_cm3(const Liquid &of, double tip_cm);
// the rim a drop hangs from at a tip of that radius: the tip's own, or the widest the fit covers for the liquid
double rim_cm(const Liquid &of, double tip_cm);

// Dripping, or a stream (Clanet and Lasheras): a tip of inside diameter D and outside D_o lets its liquid go as
// drops until the liquid leaves faster than its own free end is drawn back, at the Weber number rho V^2 D / gamma =
// 4 (Bo_o / Bo) [1 + K Bo_o Bo - sqrt((1 + K Bo_o Bo)^2 - 1)]^2, Bo = sqrt(rho g D^2 / 2 gamma) and Bo_o the same of
// D_o: 4 D_o / D for a fine tip, less for a wide one, whose drops' weight helps. `jets_weber`: that number;
// `jets_ml_s`: the rate it is reached at.
double jets_weber(const Liquid &of, double inner_cm, double outer_cm);
double jets_ml_s(const Liquid &of, double inner_cm, double outer_cm);

// How far a stream `across_cm` in diameter runs at `cm_s` before it breaks into drops (Weber's length, as Lienhard
// and Day give it): L = D sqrt(We) ln(D / 2 delta) (1 + 3 sqrt(We) / Re), We = rho V^2 D / gamma, Re = rho V D / mu;
// ln(D / 2 delta), how small the disturbance it starts with, 12 for most streams. A viscous liquid's runs further.
double breaks_cm(const Liquid &of, double across_cm, double cm_s);

// A thread's own breaking (Rayleigh): a disturbance of wavenumber k on a thread of radius a grows as exp(w t),
// w^2 = (gamma / rho a^3) ka (I1(ka) / I0(ka)) (1 - (ka)^2): only one longer than the thread's girth grows, and one
// grows fastest, at ka = 0.697, a wavelength 9.02 a. `growth`: w^2 in units of gamma / rho a^3 at ka; `fastest_ka`:
// the data's 0.697. One wavelength of the thread makes one drop: its radius (3 pi / 2 ka)^(1/3) a = 1.89 a
// (`thread_drop_cm`).
double growth(double ka);
double fastest_ka();
double thread_drop_cm(double radius_cm);

// (Stage 1186, GAME_SPEC §11 A splash) A drop's splash on a deep pool of its liquid, `age_s` after the pool took it
// (data/splash.json; docs/DATA_SOURCES.md, A drop's splash). Its crater: a hemisphere of radius R by Lherm, Deguen,
// Alboussiere and Landeau 2022's energy balance (measured), 1/4 g R^4 + (sigma / rho) R^2 + xi R^3 R'^2 = 2/3 phi Ri^3 U^2,
// phi = Fr^-0.156 (Fr = U^2 / g Ri), its front no faster than half the drop's speed; closing in twice the time it took
// to open, its depth slowing evenly to rest at the level (declared: Worthington's hollow is there yet, flattened, at 2.2
// times its time to open). Then its Worthington jet: as high as Iqbal et al. 2026 measured at its Weber number, none
// under We 60 (Michon, Josserand and Seon 2017), up and back in the time a thing thrown to that height takes, from rest
// to rest as a sine's square (declared), half as wide as the drop (declared). Pure: the drop's diameter
// `across_cm`, its speed as it lands and its liquid's capillary length sqrt(sigma / rho g); lengths in cm.
struct Splash {
	double depth = 0.0, half = 0.0; // the crater under the surface: how deep, and half as wide
	double jet = 0.0, jet_half = 0.0; // the jet's height over the surface, and half its width
	double closed_s = 0.0; // the age its crater has closed at (s): the drop's liquid lines it till then
	double most = 0.0; // its crater's radius at its deepest (cm)
	bool over = false; // nothing is left of it from here on
};
Splash splash(double across_cm, double cm_s, double capillary_cm, double age_s);

} // namespace lab::drops
