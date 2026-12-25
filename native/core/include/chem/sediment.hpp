// A layer's sedimentation profile as few-parameter shapes of known forms (GAME_SPEC §6 "Cells and profiles", "What is
// dissolved in a field"; Stage 1041, docs/TDD_1041_FIELD_PROFILE.md "The design built"). A field-ordered layer is one cell;
// each species dissolved in it stands by height as one of these, over its mean (its whole-number amount is the cell's):
// - dilute: Boltzmann's rest and Mason and Weaver's modes from uniform, N kept by its own L1 bound (BOUND), exact in time;
//   before tD/h^2 = EARLY the meniscus's and the floor's half-lines (Laplace's closed forms; the series cannot be summed);
// - a field changed: what the field before left relaxing in this one, its projection on this field's modes (cosines at
//   none), or the floor's image (a steep rest let go, until IMAGE_UNTIL);
// - concentrated: a Galerkin projection of Lamm's equation on Mason and Weaver's modes of a reference sigma, sigma read
//   from the layer's table, and at rest the equilibrium ODE, d ln c / dz = sigma(c, z).
// Heights here: `z` up from the layer's floor (the rest e^(-sigma z), sigma > 0 sinks), a Galerkin's `down` from its top.
#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

namespace chem::sediment {

// The complementary error function, 1 - erf(x), and its scaled form e^(x^2) erfc(x) (which does not underflow where
// erfc does: past x = 26.5): fdlibm's s_erf.c, under 1 ulp, its exp the core's, the same everywhere. The early
// half-lines and a stopped column's image ask them. (Here, not in math.cpp: the flames' and plumes' solvers key on it.)
double erfc(double x);
double erfcx(double x);

constexpr double BOUND = 0.01; // the L1 a shape is held to (the inbox's question 943, set before any run): of the whole,
                               // and of the profile's own structure where that is under the whole
constexpr double EARLY = 0.005; // tD/h^2 under which the half-lines hold and the series is not summed
constexpr double IMAGE_UNTIL = 0.05; // tD/h^2 since a stop under which the floor's image holds
constexpr double STEEP = 10.0; // sigma h past which a rest let go is the floor's image (it lies within h / 10 of it)
constexpr int MOST_MODES = 256; // the series' most modes (none is reached: N falls from 32 at EARLY)
constexpr int PROJECTED = 64; // a relaxing departure's most modes
constexpr int GALERKIN_MODES = 8; // a Galerkin's most (the study's: within 3e-4 of the grid at every age)
constexpr int PARTS = 8; // a layer's quadrature points (`Simulation::parts`)
constexpr double SPAN_MOST = 600.0; // sigma h past which no field is (a layer's rest within a part in 1e260 of its floor)

// Gauss and Legendre's eight points and weights on [-1, 1]
extern const std::array<double, PARTS> GAUSS_X, GAUSS_W;

// Boltzmann's rest over its mean, sigma h e^(-sigma z) / (1 - e^(-sigma h))
double rest(double sigma, double h, double z);

// Mason and Weaver's from uniform at `age`: the rest and N - 1 = `modes` modes, or the half-lines (`early`). In a rotor's
// field (`stretch`, its rise with depth over its middle's, 1/m; `widening`, d ln A / d depth, 1/m) the half-lines are of the
// field as it is: the end it leaves, its boundary carried as the field carries it (reach) and stretched (its spread's time,
// (e^(2 g t) - 1) / 2 g, g = u stretch); its plateau thinned by the flow's divergence, e^(-(g + u widening) t); the end it
// comes to holding what the rest lost (its share)
struct Series {
	double sigma = 0.0, d = 0.0, h = 0.0, age = 0.0;
	bool early = false, uniform = true; // (uniform: age nought, no diffusion, no height)
	int modes = 0;
	bool rotor = false; // (the early half-lines of a field that grows with depth, or a layer that widens)
	double reach = 0.0, spread_t = 0.0, plateau = 1.0, share = 1.0, arrive_u = 0.0;
	double at(double z) const;
};
Series series(double sigma, double d, double h, double age, double stretch = 0.0, double widening = 0.0);

// A departure of mean nought relaxing `t` seconds by (sigma, d) on a closed layer h: its modes' projections, or the floor's
// image of a steep rest let go (`image`: the rest of `held_sigma` at the stop)
struct Relaxing {
	double sigma = 0.0, d = 0.0, h = 0.0, t = 0.0;
	std::vector<double> b; // each mode's (n = 1, 2, ...), N kept by the bound at t
	bool image = false;
	double held_sigma = 0.0;
	// (before EARLY_RELAX: the cosines past PROJECTED not yet faded) the start itself, its interior moved by D t (f'' + sigma
	// f'), and at each end the flux its departure held, g = f' + sigma (f - 1), let go into a closed wall: g 2 sqrt(D t) ierfc(x / 2 sqrt(D t))
	std::function<double(double)> start;
	double g_floor = 0.0, g_top = 0.0;
	// (`letting`: a young series' half-lines let go at no field, `t` on: the boundary it left spread by t more, the pile it
	// brought the floor's image of an exponential that holds what the pile held)
	bool letting = false;
	Series held{};
	double at(double z) const;
};
// before this t D / h^2 a relaxing start is its own, moved at its ends (the cosines it needs past PROJECTED still there)
constexpr double EARLY_RELAX = 0.001;
// A young series (`early`) let go `t` on in a field of sigma under 0.1 / h: its closed form until its spread is a quarter of
// the layer (its cosines resolve it from there), then those cosines, projected from it
Relaxing let_go(const Series &held, double sigma, double t);
// what `start` (a profile of mean 1, of height over the floor; kept, where it is young) less uniform becomes, `t` on
Relaxing relax(std::function<double(double)> start, double start_steep, double sigma, double d, double h, double t);
// the floor's image: a rest of `held` let go at no field, `t` on
Relaxing image(double held, double d, double h, double t);

// A concentrated species on its way: p = c / mean = sum a_m psi_m, psi_0 = e^(sb (y - h)), psi_m = e^(sb (y - h) / 2)
// (cos k y + sb / 2k sin k y), k = m pi / h, y down from the layer's top; a[0] fixed by the mean (the modes' means nought)
struct WeakForm; // (Stage 1041) a varying section's weak-form matrices, kept while its basis and section stand (not state)
struct Galerkin {
	double sb = 0.0, h = 0.0;
	std::vector<double> a;
	double at(double down) const;
	// (Stage 1041) at the RESTS + 1 depths i h / RESTS at once (out[i]): their angles' cosines and sines the same for every
	// basis, kept once
	void on_rests(double *out) const;
	// at depths fraction[i] of its height (out[i]), turns[i] cos and sin of pi fraction[i] (kept by the caller)
	void at_fractions(const double *fraction, const std::array<double, 2> *turns, size_t count, double *out) const;
	std::shared_ptr<WeakForm> weak{}; // (made again from sb, h, the modes and the section alone: a pure function of them)
};
// sigma(down) = by + per_metre down: a dilute species' exponent, its field's rise with depth (no concentration moves it)
struct Linear {
	double by = 0.0, per_metre = 0.0;
};
// sigma(down, p): the species' rest exponent (1/m) at a depth in the layer and a concentration over its mean
using Sigma = std::function<double(double, double)>;
Galerkin galerkin_uniform(double sb, double h, int n);
Galerkin galerkin_of(double sb, double h, int n, const std::function<double(double)> &p_down);
// a layer's cross-section at a depth in it (any scale: its shape alone counts); empty, an even one
using Section = std::function<double(double)>;
// `dt` on by ETD2RK (Cox and Matthews: the linear part exact, the nonlinear second order), in parts of at most two of the
// slowest mode's e-folds. (Stage 1041) In a `section` that varies, Lamm's weak form over it, int A chi dp/dt = -int A chi'
// d (p' - sigma p), its tests 1 (what it holds, kept exactly) and w psi_m (the even section's own: there it is the
// diagonal system above), by Alexander's L-stable two-stage SDIRK on each part's frozen sigma, in parts of at most half
// the slowest mode's e-fold; its mean 1 by volume
// (`linear`, where given: sigma is it, and the weak form's matrices are kept from step to step while the basis and the
// section stand, each step a few products of them)
// (`areas`, where given: the section at the weak form's points for its height, weak_areas's, read once for a layer's
// species of one height)
void galerkin_step(Galerkin &g, double d, double dt, const Sigma &sigma, const Section &section = {}, const Linear *linear = nullptr, const std::vector<double> *areas = nullptr);
std::vector<double> weak_areas(double h, const Section &section);
// what a Galerkin's series holds over its section by the weak form's points (weak_areas's `area`): the integral of the
// section times its series, its tests' first row by its modes; and (`whole`) of the section alone. Its kept weak form's
// row where that is this section's, else made the same way (the same sums in the same order)
double galerkin_held(const Galerkin &g, const std::vector<double> &area, double &whole);
// the trailing modes whose L1 together is under a tenth of the bound, dropped; how many are left. Of its structure, or
// (`least`) of the least departure its column tells from uniform where that is more: what is under it the bound never
// reads, so a profile far flatter than it keeps no finer modes than one at it
int galerkin_trim(Galerkin &g, double least = 0.0);
// (Stage 1041) N by the bound both ways: the tail under it dropped; where none is, its last mode past it, two more from
// nought (a section's narrowing gathers a foot finer than its first modes), to MOST_GALERKIN; how many are left
constexpr int MOST_GALERKIN = 32;
int galerkin_fit(Galerkin &g, double least = 0.0);

// The equilibrium ODE's rest, d ln p / dy = sigma(y, p), mean 1: ln p at RESTS + 1 depths
constexpr int RESTS = 64;
struct Rest {
	double h = 0.0;
	std::vector<double> ln_p;
	double at(double down) const;
};
// (Stage 1287: `depth_alone`, a sigma that reads no p, read once at each depth: the same numbers, no exp of p made)
Rest equilibrium(double h, const Sigma &sigma, bool depth_alone = false);

// A bead's band (Meselson, Stahl and Vinograd): where its density is the liquid's, `rho(z)` (kg/m^3, z up), its width
// sqrt(kT / (V |d rho/dz| a)) for a particle of V m^3 in a field a; on the floor or at the surface where it is never met
struct Band {
	enum class At : uint8_t { Within, Floor, Surface } at = At::Within;
	double centre = 0.0, width = 0.0, amount = 0.0; // m over the floor, m, quanta
};
Band band(const std::function<double(double)> &rho, double h, double own, double particle_m3, double field, double kelvin, double amount);

// The L1 bound of a series' terms past N (what the bound reads): exposed for the tests
double series_tail(const Series &s, int from);
// The L1 of Boltzmann's rest from uniform: a profile's own structure. Each shape's bound is BOUND of it where it is under
// one (a mild profile's tail held to a hundredth of what it departs by, not to a hundredth of the whole)
double structure(double sigma, double h);
// a Galerkin's L1 from uniform
double galerkin_structure(const Galerkin &g);

} // namespace chem::sediment
