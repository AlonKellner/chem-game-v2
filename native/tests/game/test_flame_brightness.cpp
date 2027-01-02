// A salt flame by its real brightness (GAME_SPEC §12.5, Stage 1222; docs/TDD_1222_FLAME_SHAPE.md): each atomic line's
// light is Planck's law at the flame's temperature times the line's equivalent width, against the room's white (D65 at
// ROOM_WHITE_CD_M2); a loop carries 10 uL of its solution; the flame's light falls from its middle as the mantle's column
// does, so a flame is drawn translucent and shaped, not as a column at the display's brightest.
//
// The limits, set before the game's figures were read: the glow's light against Planck's law times each line's width
// by hand within 1 % (arithmetic); the brightest pixel of a flame's own light within 25 % of the glow at the flame's
// middle (the picture's flicker phase and the pass's sampling); at least half of a sodium flame's pixels within the
// display (their brightest channel under its white).
#include "lab/colour.hpp"
#include "lab/flame.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include "chem/optics.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "pupil.hpp"
#include "reach.hpp"

namespace {

constexpr double K_B = 1.380649e-23, AMU = 1.66053906660e-27, C = 2.99792458e8;

// the room's white at each nanometre, W / (m^2 sr nm): D65 at ROOM_WHITE_CD_M2
double white_at(int k) {
	double lum = 0.0;
	for (size_t i = 0; i < chem::optics::d65().size(); ++i) {
		lum += chem::optics::d65()[i] * chem::optics::ybar()[i];
	}
	return chem::optics::d65()[static_cast<size_t>(k)] * lab::ROOM_WHITE_CD_M2 / 683.002 / lum;
}

// a glow's light, W / (m^2 sr), and its luminance in the room's whites
double radiance_of(const std::array<double, lab::flame::NM> &g) {
	double r = 0.0;
	for (int k = 0; k < lab::flame::NM; ++k) {
		r += g[static_cast<size_t>(k)] * white_at(k);
	}
	return r;
}
double luminance_of(const std::array<double, lab::flame::NM> &g) {
	double y = 0.0;
	for (int k = 0; k < lab::flame::NM; ++k) {
		y += g[static_cast<size_t>(k)] * white_at(k) * chem::optics::ybar()[static_cast<size_t>(k)];
	}
	return y * 683.002 / lab::ROOM_WHITE_CD_M2;
}

// (Stage 1222) a Voigt line's equivalent width over its Doppler 1/e width at a depth tau at its centre (its Doppler
// profile's) and a damping a, by its own integrals (the test's, not the game's tables): the integral over all x of
// 1 - exp(-tau H(a, x)), H(a, x) = a / pi of the integral of exp(-y^2) / ((x - y)^2 + a^2) over y; past x = 30 the
// Lorentz wing a / (sqrt(pi) x^2), whose integral has a closed form
double width_over_doppler(double tau, double a) {
	const double sqrt_pi = std::sqrt(3.14159265358979323846);
	const auto voigt = [&](double x) {
		if (!(a > 0.0)) {
			return std::exp(-x * x);
		}
		const int n = 4000;
		const double h = 16.0 / n;
		double s = 0.0;
		for (int i = 0; i <= n; ++i) {
			const double y = -8.0 + h * i;
			s += (i == 0 || i == n ? 0.5 : 1.0) * std::exp(-y * y) / ((x - y) * (x - y) + a * a);
		}
		return a / 3.14159265358979323846 * s * h;
	};
	const int n = 3000;
	const double top = 30.0, h = top / n;
	double s = 0.0;
	for (int i = 0; i <= n; ++i) {
		s += (i == 0 || i == n ? 0.5 : 1.0) * -std::expm1(-tau * voigt(h * i));
	}
	s *= h;
	if (a > 0.0) {
		// past 30: 1 - exp(-c / x^2), c = tau a / sqrt(pi), its integral from 30 to infinity: x (1 - e^(-c/x^2)) + sqrt(pi c)
		// erfc(sqrt(c) / x), evaluated at 30 (the first term's limit at infinity nought)
		const double c = tau * a / sqrt_pi;
		s += -top * -std::expm1(-c / (top * top)) + sqrt_pi * std::sqrt(c) * std::erf(std::sqrt(c) / top);
	}
	return 2.0 * s;
}

// a flame as Stage 1195's test shoots it: the flames bench, the burner wide open, a drop of `from` in its flame, the view
// zoomed to it; each pixel's truth (linear sRGB, before the display)
struct Shot {
	std::vector<double> lit;
	double wall[3] = { 0.0, 0.0, 0.0 }; // the wall's truth beside the flame, 150 pixels left of its box
	double exposure = 0.0; // what the display shows it at: the room's lights' level's (as the host asks it)
	double level = 1.0; // (Stage 1491) the room's lights' level, the display's rules read it
};
constexpr int W = 200, H = 380;

Shot shoot(const std::string &from) {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/benches/flames.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 1})", why), why);
	for (int i = 0; i < 120; ++i) {
		ui->frame(1.0 / 60.0);
	}
	if (from != "none") {
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "flame_test", "burner": "burner", "from": ")" + from + "\"}", why), why);
		MESSAGE(from << ": at its light's most " << reach::to_dip_peak(*ui) << " s after the dip"); // (Stage 1575: half a second after it before)
	} else {
		for (int i = 0; i < 30; ++i) {
			ui->frame(1.0 / 60.0);
		}
	}
	float bx = 0.0f, by = 0.0f;
	REQUIRE(ui->locate("item:burner", bx, by));
	ui->zoom(bx, by - 40.0f, 2.0f);
	for (int i = 0; i < 30; ++i) {
		ui->frame(1.0 / 60.0);
	}
	REQUIRE_MESSAGE(reach::flame_cut_off(*ui, "item:burner").empty(), reach::flame_cut_off(*ui, "item:burner")); // (Stage 1607)
	REQUIRE(ui->locate("item:burner", bx, by));
	const int x0 = static_cast<int>(bx) - W / 2, y0 = static_cast<int>(by) - 340;
	Shot s;
	lab::optics_truth(ui->optics(), x0 - 150, y0 + 100, s.wall);
	s.level = ui->room_level();
	s.exposure = lab::optics_exposure_target(s.level);
	for (int y = 0; y < H; y += 2) {
		for (int x = 0; x < W; x += 2) {
			double rgb[3];
			lab::optics_truth(ui->optics(), x0 + x, y0 + y, rgb);
			s.lit.insert(s.lit.end(), rgb, rgb + 3);
		}
	}
	return s;
}

const Shot &shot(const std::string &from) {
	static std::map<std::string, Shot> shots;
	auto found = shots.find(from);
	if (found == shots.end()) {
		found = shots.emplace(from, shoot(from)).first;
	}
	return found->second;
}

double y_of(const double *rgb) {
	return 0.2126 * rgb[0] + 0.7152 * rgb[1] + 0.0722 * rgb[2];
}

} // namespace

TEST_CASE("brightness: a flame's lines are Planck's law at its temperature times each line's equivalent width, against the room's white (Stage 1222)") {
	const double T = 1927.0 + 273.15;
	const double mol = 0.1 * lab::flame::drop_ml() * 1e-3; // a loop's drop of 0.1 M
	const std::array<double, lab::flame::NM> g = lab::flame::glow({ { "Na", mol } }, T);
	// sodium's D lines by hand: Planck's law, a Doppler width at the flame's temperature, its depth and damping the game's
	// (each held by hand below)
	double by_hand = 0.0;
	for (const double nm : { 588.995, 589.592 }) {
		const double tau = lab::flame::optical_depth("Na", nm, T, mol);
		const double doppler = nm * std::sqrt(2.0 * K_B * T / (22.99 * AMU)) / C;
		by_hand += chem::optics::planck(nm, T) * doppler * width_over_doppler(tau, lab::flame::damping_of("Na", nm, T));
	}
	double weak = 0.0; // what its other lines add (by the game's shares), under a hundredth
	for (const lab::flame::Part &p : lab::flame::parts("Na", T, 0.0, mol)) {
		if (std::abs(p.nm - 589.3) > 1.0) {
			weak += p.share;
		}
	}
	MESSAGE("sodium's drop: " << radiance_of(g) << " W/m2/sr from the glow, " << by_hand << " by hand (its D lines; the rest " << weak << " of it); " << luminance_of(g) << " room whites");
	CHECK(weak < 0.01);
	CHECK(radiance_of(g) * (1.0 - weak) == doctest::Approx(by_hand).epsilon(0.01));
	// a thermal line no brighter than a black body over its own width's few Doppler widths; KNOWN WRONG (flame_salt_brightness;
	// docs/TDD_1222_FLAME_SHAPE.md), kept (the user, q1552; q1250: a real 0.1 M sodium flame is that bright): at the feed's
	// depth its Voigt wings make it 40 room whites, the light itself, which no display rule moves; the limit kept, warned
	CHECK(luminance_of(g) > 0.3);
	WARN(luminance_of(g) < 10.0);
}

TEST_CASE("measured: a loop carries 10 uL of its solution; a line's depth is a photometer's feed through the bench burner's bore, its damping van Trigt's (Stage 1222)") {
	CHECK(lab::flame::drop_ml() == doctest::Approx(0.01));
	// by hand: Jenway's PFP7 takes 4 mL/min of 0.1 M into 6 L/min of air (20 C), Harvey's 5 % of it reaching the flame;
	// at 2200 K its atoms' density, through the bore's 13 mm, their column; potassium's 766.5 nm line (A 3.87e7 /s, g_k 4,
	// g_i 2; f = 1.4992 lambda^2 g_k A / g_i, lambda in cm) at its centre 0.02654 f N / (sqrt(pi) its Doppler 1/e width)
	const double T = 2200.15;
	const double n = 4.0e-3 * 0.05 / 6.0 * 0.1 * 6.02214076e23 * 1e-3 * 293.15 / T; // atoms / cm^3
	const double column = n * 1.3; // atoms / cm^2
	const double lam = 766.491e-7, f = 1.4992 * lam * lam * 4.0 * 3.87e7 / 2.0;
	const double width_hz = std::sqrt(2.0 * K_B * T / (39.098 * AMU)) * 100.0 / lam;
	// (Stage 1296) of its atoms, its free ones alone (Stage 1936: the burner's own, by equilibrium, held below)
	const double beta = lab::flame::free_fraction("K", T);
	const double tau = 0.02654 * f * column * beta / (std::sqrt(3.14159265358979323846) * width_hz);
	MESSAGE("potassium's 766.5 nm at a loop's drop: depth " << lab::flame::optical_depth("K", 766.491, T) << ", by hand " << tau << " (" << column << " atoms/cm2)");
	CHECK(lab::flame::optical_depth("K", 766.491, T) == doctest::Approx(tau).epsilon(0.02));
	// van Trigt, Hollander and Alkemade (1965), Table 2: a' 0.41 for sodium (air-acetylene, 2389 K), 0.78 for potassium
	// and 0.29 for lithium (CO-air, 1964 K); as T to the -1.2
	CHECK(lab::flame::damping_of("Na", 588.995, 2389.15) == doctest::Approx(0.41));
	CHECK(lab::flame::damping_of("K", 766.491, 1964.15) == doctest::Approx(0.78));
	CHECK(lab::flame::damping_of("Li", 670.78, 1964.15) == doctest::Approx(0.29));
	CHECK(lab::flame::damping_of("K", 766.491, 2200.15) == doctest::Approx(0.78 * std::pow(2200.15 / 1964.15, -1.2)));
}

TEST_CASE("measured: each metal's free atoms by equilibrium with its flame's burnt gas are the measured ones, in an air-acetylene flame and in a methane flame lean and rich (Stage 1936)") {
	using lab::flame::free_fraction;
	const auto within = [](const std::string &what, double law, double measured, double times) {
		MESSAGE(what << ": " << law << " by the law, " << measured << " measured");
		CHECK_MESSAGE(law > measured / times, what);
		CHECK_MESSAGE(law < measured * times, what);
	};
	// air-acetylene at 2515 K, 1.3 L of acetylene in 10.8 L of air a minute, so 1.45 times what its oxygen burns (Saturday and
	// Hieftje 1980's leaner flame, Figs. 1 and 4's captions, Table 4; copper their unit, theirs there 0.86)
	const lab::flame::FuelAir acetylene{ 2.0, 2.0, 1.45 };
	within("calcium", free_fraction("Ca", 2515.0, acetylene), 0.079, 1.5);
	within("strontium", free_fraction("Sr", 2515.0, acetylene), 0.090, 1.5);
	within("barium", free_fraction("Ba", 2515.0, acetylene), 0.0014, 2.0);
	within("copper", free_fraction("Cu", 2515.0, acetylene), 1.0, 1.1);
	// the alkalis in an air-acetylene flame whose mixture its abstract does not give (Halls 1977): the same taken
	within("sodium", free_fraction("Na", 2515.0, acetylene), 0.98, 1.1);
	within("potassium", free_fraction("K", 2515.0, acetylene), 0.85, 1.1);
	within("lithium", free_fraction("Li", 2515.0, acetylene), 0.26, 1.5);
	// methane and air, potassium carbonate fed (Weng et al. 2019): atoms 1.7e18 /m3 in Flame 1 (0.67, 1768 K), 4.87e19 in
	// Flame 5 (1.12, 1843 K), the hydroxide in the first nearly twice the second's (twice taken): so 0.018 and 0.51 free
	const double lean = 1.7e18, rich = 4.87e19, hydroxide = 2.0 * (rich - lean); // (the metal the same in both: h + lean = h / 2 + rich)
	within("potassium, lean", free_fraction("K", 1768.0, { 1.0, 4.0, 0.67 }), lean / (hydroxide + lean), 1.5);
	within("potassium, rich", free_fraction("K", 1843.0, { 1.0, 4.0, 1.12 }), rich / (hydroxide + lean), 2.0);
}

TEST_CASE("free atoms: the bench burner's flame frees fewer of each metal than the analyst's hotter one, and fewer the cooler it is; sodium most, barium least (Stage 1936)") {
	using lab::flame::free_fraction;
	double last = 1.0;
	for (const std::string el : { "Na", "K", "Li", "Sr", "Ca", "Ba" }) {
		const double here = free_fraction(el, 2200.15);
		MESSAGE(el << ": " << here << " at the burner's 1927 C, " << free_fraction(el, 1900.0) << " at 1900 K");
		CHECK_MESSAGE(here < last, el);
		CHECK_MESSAGE(here < free_fraction(el, 2515.0, { 2.0, 2.0, 1.45 }), el);
		for (double t = 1225.0; t < 2800.0; t += 50.0) {
			CHECK_MESSAGE(free_fraction(el, t) > free_fraction(el, t - 25.0), el << " at " << t);
		}
		// the table between its rows is the law itself
		CHECK(free_fraction(el, 2211.0) == doctest::Approx(free_fraction(el, 2211.0, { 1.0, 4.0, 1.0 })).epsilon(0.01));
		last = here;
	}
	CHECK(free_fraction("Mn", 2200.15) == 1.0); // one shown by no molecule
}

TEST_CASE("brightness: a salt's flame at its middle is as bright as its glow there, and falls from it; most of a sodium flame within the display (Stage 1222)") {
	const Shot &plain = shot("none"), &na = shot("sodium");
	double most = 0.0;
	std::vector<double> added;
	for (size_t i = 0; i < na.lit.size(); i += 3) {
		const double a[3] = { na.lit[i] - plain.lit[i], na.lit[i + 1] - plain.lit[i + 1], na.lit[i + 2] - plain.lit[i + 2] };
		added.push_back(y_of(a));
		most = std::max(most, added.back());
	}
	const double T = 1927.0 + 273.15, mol = 0.1 * lab::flame::drop_ml() * 1e-3 * std::exp(-1.0 / lab::flame::fade_s()); // its drop a second on
	const double glow = luminance_of(lab::flame::glow({ { "Na", mol } }, T));
	MESSAGE("sodium's flame: its brightest pixel " << most << " room whites, its glow at the middle " << glow);
	CHECK(most == doctest::Approx(glow).epsilon(0.25));
	// shaped: of its pixels (a hundredth of its most or more), at least half within the display. (Stage 1491, the user's
	// q1552, docs/TDD_1491_ROLLOFF_MARKS.md) Counted on the picture as the display shows it: each pixel's truth, plain
	// flame and wall with it, at the display's exposure through Stage 1275's rules (Bezold-Bruecke, whitening, the
	// shoulder) and the gamut, in 8 bits; within, its brightest channel under 255. (Its truth's brightest channel under the
	// display's white, the count until Stage 1491, printed.)
	int seen = 0, within = 0, truth_within = 0;
	for (size_t j = 0; j < added.size(); ++j) {
		if (added[j] >= most / 100.0) {
			++seen;
			const double *p = &na.lit[3 * j];
			truth_within += std::max({ p[0], p[1], p[2] }) < 1.0 ? 1 : 0;
			double shown[3] = { p[0] * na.exposure, p[1] * na.exposure, p[2] * na.exposure };
			lab::optics_display_light(shown, na.level, na.exposure);
			lab::gamut_map(shown);
			long top = 0;
			for (const double v : shown) {
				top = std::max(top, std::lround(255.0 * lab::srgb_encode(std::clamp(v, 0.0, 1.0))));
			}
			within += top < 255 ? 1 : 0;
		}
	}
	MESSAGE(within << " of its " << seen << " pixels within the display as shown (" << truth_within << " in its truth)");
	CHECK(within * 2 >= seen);
}

TEST_CASE("brightness: the eye adapts to the room's light alone: the wall beside a bright flame as bright as beside none (Stage 1222)") {
	const Shot &plain = shot("none"), &ba = shot("barium");
	MESSAGE("the wall shown at " << plain.wall[1] * plain.exposure << " beside the plain flame, " << ba.wall[1] * ba.exposure << " beside barium's");
	for (int c = 0; c < 3; ++c) {
		CHECK(ba.wall[c] * ba.exposure == doctest::Approx(plain.wall[c] * plain.exposure).epsilon(1e-6));
	}
	CHECK(plain.exposure == doctest::Approx(1.0));
}
