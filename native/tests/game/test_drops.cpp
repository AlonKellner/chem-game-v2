// Drops (GAME_SPEC §11, Drops; Stage 174; lab/drops.hpp): a tip's drop held to a stalagmometer's measured one,
// dripping and a stream to Clanet and Lasheras's limit, a stream's length to Lienhard and Day's water, a thread's
// breaking to Rayleigh's relation worked out here.
#include "lab/drops.hpp"

#include <doctest/doctest.h>

#include <cmath>

namespace D = lab::drops;

namespace {

constexpr double PI = 3.14159265358979323846;
// water at 20 C: its tension as the stalagmometer's paper takes it (72.75 mN/m), its density, its viscosity
const D::Liquid WATER{ 0.07275, 998.2, 1.002e-3 };

} // namespace

TEST_CASE("drops: measured, water from a stalagmometer's flat end 5.14 mm across falls in drops of 74.36 mg, 0.62 of what Tate's law gives (Stage 174)") {
	// Sklubalova and Zatloukal 2007, Pharmazie 62, 750: Table 2 and section 3.3 (Traube's stalagmometer, 20.0 C)
	const double cm3 = D::drop_cm3(WATER, 0.257);
	const double mg = cm3 * 0.9982 * 1000.0;
	CHECK(mg == doctest::Approx(74.36).epsilon(0.005));
	const double tate_mg = 2.0 * PI * 0.257e-2 * WATER.tension / 9.80665 * 1.0e6;
	CHECK(tate_mg == doctest::Approx(119.79).epsilon(0.002)); // (their M)
	CHECK(mg / tate_mg == doctest::Approx(0.62).epsilon(0.01)); // (their F_HB)
}

TEST_CASE("drops: Lando and Oakley's fit as it is given, and no drop heavier than Tate's (Stage 174)") {
	// Bunnell, Bourell and Marcus 1994, eq. 3: F = 0.14782 + 0.27896 x - 0.166 x^2
	CHECK(D::weight_factor(0.6) == doctest::Approx(0.14782 + 0.27896 * 0.6 - 0.166 * 0.36).epsilon(1e-12));
	CHECK(D::weight_factor(1.0) == doctest::Approx(0.26078).epsilon(1e-9));
	// beyond its range: as at its end; never under Tate's 1 / 2 pi
	CHECK(D::weight_factor(2.0) == D::weight_factor(1.2));
	CHECK(D::weight_factor(0.0) == D::weight_factor(0.3));
	CHECK(D::weight_factor(0.3) > 1.0 / (2.0 * PI));
	// a finer tip, a smaller drop; a tip wider than the fit reaches, the drop of the widest it covers and no more
	double was = 0.0;
	for (const double tip : { 0.02, 0.05, 0.1, 0.2, 0.3, 0.5 }) {
		const double v = D::drop_cm3(WATER, tip);
		CHECK(v > was);
		// (it weighs no more than its tip's rim can hold)
		CHECK(v * 1.0e-6 * WATER.density * 9.80665 <= 2.0 * PI * tip * 1.0e-2 * WATER.tension * (1.0 + 1e-9));
		was = v;
	}
	const double widest = D::drop_cm3(WATER, 5.0);
	CHECK(widest == doctest::Approx(D::drop_cm3(WATER, 50.0)).epsilon(1e-9));
	CHECK(widest > 0.15);
	CHECK(widest < 0.3);
	// a burette's tip, 3 mm across its rim: a drop of about a twentieth of a millilitre
	CHECK(D::drop_cm3(WATER, 0.15) == doctest::Approx(0.05).epsilon(0.15));
	// what is no liquid lets nothing fall
	CHECK(D::drop_cm3(D::Liquid{}, 0.15) == 0.0);
	// a liquid of less tension, a smaller drop (ethanol: 22 mN/m, 789 kg/m3)
	CHECK(D::drop_cm3(D::Liquid{ 0.0223, 789.0, 1.2e-3 }, 0.15) < 0.5 * D::drop_cm3(WATER, 0.15));
}

TEST_CASE("drops: dripping becomes a stream at Clanet and Lasheras's Weber number: 4 D_o / D for a fine tip, less for a wide one (Stage 174)") {
	// the formula as their abstract gives it, K = 0.37 for water into air
	const double inner = 0.1, outer = 0.2; // cm
	const double bo = std::sqrt(WATER.density * 9.80665 * 1.0e-6 / (2.0 * WATER.tension)), bo_o = 2.0 * bo, pulls = 1.0 + 0.37 * bo * bo_o;
	CHECK(D::jets_weber(WATER, inner, outer) == doctest::Approx(4.0 * 2.0 * std::pow(pulls - std::sqrt(pulls * pulls - 1.0), 2.0)).epsilon(1e-12));
	// a fine tip: the speed a free end is drawn back at (Taylor's), We = 4, by the wall's share
	CHECK(D::jets_weber(WATER, 1.0e-4, 1.0e-4) == doctest::Approx(4.0).epsilon(1e-3));
	CHECK(D::jets_weber(WATER, 1.0e-4, 3.0e-4) == doctest::Approx(12.0).epsilon(1e-3));
	// wider, less: a drop's weight helps it away
	double was = 1.0e9;
	for (const double across : { 0.02, 0.05, 0.1, 0.2, 0.4, 0.8 }) {
		const double we = D::jets_weber(WATER, across, across);
		CHECK(we < was);
		CHECK(we > 0.0);
		was = we;
	}
	// a burette's tip (1 mm bore, 2 mm over its glass) drips under some 0.4 mL/s and streams over it
	CHECK(D::jets_ml_s(WATER, 0.1, 0.2) == doctest::Approx(0.44).epsilon(0.1));
	// the rate is that number's: rho V^2 D / gamma
	const double ml_s = D::jets_ml_s(WATER, 0.1, 0.2), speed = ml_s * 1.0e-6 / (0.25 * PI * 1.0e-6);
	CHECK(WATER.density * speed * speed * 1.0e-3 / WATER.tension == doctest::Approx(D::jets_weber(WATER, 0.1, 0.2)).epsilon(1e-9));
}

TEST_CASE("drops: measured, a stream of cold water runs 12 of its diameters times the root of its Weber number before it breaks, as Lienhard and Day's did (11.5), and a viscous one further (Stage 174)") {
	// Lienhard and Day 1970, J. Basic Eng. 92, 515: eq. 1 (Weber's), ln(D / 2 delta) 12 +/- 1; their cold water from
	// orifices of 1/32 to 1/8 inch, 11.5 +/- 0.5 (Fig. 5)
	for (const double inch : { 1.0 / 32.0, 1.0 / 16.0, 3.0 / 32.0, 1.0 / 8.0 }) {
		const double across = inch * 2.54; // cm
		for (const double cm_s : { 200.0, 500.0, 1000.0 }) {
			const double weber = WATER.density * cm_s * cm_s * 1.0e-4 * across * 1.0e-2 / WATER.tension;
			const double length = D::breaks_cm(WATER, across, cm_s) / (across * std::sqrt(weber));
			CHECK(length > 11.5 - 0.5);
			CHECK(length < 12.0 + 1.0);
		}
	}
	// the law itself: with the viscous term, 3 sqrt(We) / Re
	const D::Liquid thick{ 0.063, 1260.0, 1.4 }; // glycerol
	const double across = 0.2, cm_s = 100.0, weber = thick.density * 1.0 * 0.2e-2 / thick.tension, reynolds = thick.density * 1.0 * 0.2e-2 / thick.viscosity;
	CHECK(D::breaks_cm(thick, across, cm_s) == doctest::Approx(across * std::sqrt(weber) * 12.0 * (1.0 + 3.0 * std::sqrt(weber) / reynolds)).epsilon(1e-12));
	CHECK(D::breaks_cm(thick, across, cm_s) > 3.0 * D::breaks_cm(D::Liquid{ thick.tension, thick.density, 1.0e-3 }, across, cm_s));
	// faster, further; nothing for no stream
	CHECK(D::breaks_cm(WATER, 0.3, 200.0) > D::breaks_cm(WATER, 0.3, 100.0));
	CHECK(D::breaks_cm(WATER, 0.3, 0.0) == 0.0);
}

TEST_CASE("drops: derived, of the disturbances on a thread the one of wavenumber 0.697 over its radius grows fastest, a wavelength 9.02 radii; one wavelength a drop, 1.89 radii (Stage 174)") {
	// Rayleigh's relation, w^2 = (gamma / rho a^3) ka (I1(ka) / I0(ka)) (1 - (ka)^2): its greatest, searched here
	double best = 0.0, at = 0.0;
	for (double ka = 0.001; ka < 1.0; ka += 0.0001) {
		const double w2 = D::growth(ka);
		CHECK(w2 > 0.0); // every disturbance longer than the thread's girth grows
		if (w2 > best) {
			best = w2;
			at = ka;
		}
	}
	CHECK(at == doctest::Approx(0.697).epsilon(0.002));
	CHECK(D::fastest_ka() == doctest::Approx(at).epsilon(0.002));
	CHECK(2.0 * PI / D::fastest_ka() == doctest::Approx(9.02).epsilon(0.002));
	CHECK(D::growth(1.0) == doctest::Approx(0.0).epsilon(1e-12));
	CHECK(D::growth(1.2) < 0.0); // shorter than the girth: it does not grow
	// (its greatest: 0.3433^2 in units of gamma / rho a^3, the known growth rate 0.343 sqrt(gamma / rho a^3))
	CHECK(std::sqrt(best) == doctest::Approx(0.3433).epsilon(0.002));
	// one wavelength of the thread a drop
	CHECK(D::thread_drop_cm(1.0) == doctest::Approx(1.89).epsilon(0.002));
	const double a = 0.2, drop = D::thread_drop_cm(a);
	CHECK(4.0 / 3.0 * PI * drop * drop * drop == doctest::Approx(PI * a * a * 2.0 * PI * a / D::fastest_ka()).epsilon(1e-12));
}

TEST_CASE("drops: as a tip widens, as a liquid's tension falls and as it thickens, a drop's size, the rate it streams at and a stream's length move with no step (Stage 174)") {
	// a tip from a hair to a lip, a half percent wider at a time: the drop's volume and the stream's rate
	double drop_was = 0.0, jets_was = 0.0, worst_drop = 0.0, worst_jets = 0.0;
	for (double tip = 0.01; tip < 6.0; tip *= 1.005) {
		const double drop = D::drop_cm3(WATER, tip), jets = D::jets_ml_s(WATER, tip, 2.0 * D::rim_cm(WATER, tip + 0.1));
		if (drop_was > 0.0) {
			CHECK(drop >= drop_was * (1.0 - 1e-12)); // wider, no smaller
			worst_drop = std::max(worst_drop, drop / drop_was - 1.0);
			worst_jets = std::max(worst_jets, std::fabs(jets / jets_was - 1.0));
		}
		drop_was = drop;
		jets_was = jets;
	}
	CHECK(worst_drop < 0.012); // (a half percent of radius: about that of volume, twice at the most)
	CHECK(worst_jets < 0.03);
	// water with a spirit stirred in: its tension from 72 down to 22 mN/m, its density with it
	double was = 0.0, worst = 0.0;
	for (double share = 0.0; share <= 1.0; share += 0.005) {
		const D::Liquid mixed{ 0.0728 - 0.0505 * share, 998.0 - 209.0 * share, 1.0e-3 + 0.2e-3 * share };
		const double drop = D::drop_cm3(mixed, 0.15);
		if (was > 0.0) {
			CHECK(drop < was);
			worst = std::max(worst, 1.0 - drop / was);
		}
		was = drop;
	}
	CHECK(worst < 0.012); // (a two-hundredth of the spirit at a time: a percent of the drop at the most)
	// thicker: a stream's length grows without a step, from water's to a syrup's
	was = 0.0;
	worst = 0.0;
	for (double viscosity = 1.0e-3; viscosity < 2.0; viscosity *= 1.02) {
		const double length = D::breaks_cm(D::Liquid{ 0.0728, 998.0, viscosity }, 0.2, 100.0);
		if (was > 0.0) {
			CHECK(length > was);
			worst = std::max(worst, length / was - 1.0);
		}
		was = length;
	}
	CHECK(worst < 0.02);
	// faster: longer, without a step, from nothing
	was = 0.0;
	for (double cm_s = 1.0; cm_s < 400.0; cm_s *= 1.01) {
		const double length = D::breaks_cm(WATER, 0.2, cm_s);
		CHECK(length > was);
		CHECK(length < was * 1.011 + 1e-9 + (was == 0.0 ? 1.0 : 0.0));
		was = length;
	}
}
