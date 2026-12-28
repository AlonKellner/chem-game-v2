// A flame's light from what is in it (GAME_SPEC §12, Stage 82): each element's lines by Boltzmann's populations at the
// flame's temperature (as measured), its molecule's bands; the glow keeps each line's light and its centre; a flame test
// fills a lit burner's flame and it fades; the picture shows a sodium flame yellow and the spectral viewer its D lines.
#include "lab/colour.hpp"
#include "lab/conditions.hpp"
#include "lab/flame.hpp"
#include "lab/lamps.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include "chem/optics.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <map>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>

namespace {

std::unique_ptr<lab::Lab> open(const std::string &bench) {
	std::string why;
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}

lab::ItemView item(lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no " << id);
	return lab::ItemView{};
}

// what a burner holds of the drops put in it (Stage 1575: in its flame, and on its dipped loop, not yet in it), each element
std::vector<std::pair<std::string, double>> held(const lab::ItemView &v) {
	std::map<std::string, double> all;
	for (const auto *of : { &v.flame_load, &v.flame_bead }) {
		for (const auto &[e, mol] : *of) {
			all[e] += mol;
		}
	}
	return { all.begin(), all.end() };
}

double load_of(const lab::ItemView &v, const std::string &el) {
	for (const auto &[e, mol] : held(v)) {
		if (e == el) {
			return mol;
		}
	}
	return 0.0;
}

// its flame's alone
double in_flame(const lab::ItemView &v, const std::string &el) {
	for (const auto &[e, mol] : v.flame_load) {
		if (e == el) {
			return mol;
		}
	}
	return 0.0;
}

// (Stage 1575) the lab run until the burner's dipped loop is spent: its light at its most. Its seconds
double to_peak(lab::Lab &l, const std::string &burner) {
	std::string why;
	int f = 0;
	for (; f < 36000 && !item(l, burner).flame_bead.empty(); ++f) {
		REQUIRE_MESSAGE(l.command(R"({"do": "wait", "seconds": 0.016666666666666666})", why), why);
	}
	REQUIRE_MESSAGE(item(l, burner).flame_bead.empty(), "its loop never came to be spent");
	return f / 60.0;
}

// a lab burner (1927 C, the benches') and a beaker of 0.1 M sodium chloride, one of strontium chloride, one of water
const char *const BENCH = R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "salt", "at": [6, 7], "kind": "vessel", "volume_ml": 50, "wall": "glass", "glassware": "beaker", "wall_g": 40,
		"contents": {"water": {"g": 20}, "sodium_chloride_aq": {"mol": 0.002}}},
	{"id": "strontium", "at": [10, 7], "kind": "vessel", "volume_ml": 50, "wall": "glass", "glassware": "beaker", "wall_g": 40,
		"contents": {"water": {"g": 20}, "strontium_chloride_aq": {"mol": 0.002}}},
	{"id": "water", "at": [14, 7], "kind": "vessel", "volume_ml": 50, "wall": "glass", "glassware": "beaker", "wall_g": 40,
		"contents": {"water": {"g": 20}}},
	{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})";

constexpr double HC_K = 1.438776877; // cm K

} // namespace

TEST_CASE("flame: each line's share is Boltzmann's at the flame's temperature, its source's A and g; a molecule's bands carry their share (Stage 82)") {
	const double T = 1927.0 + 273.15;
	// (Stage 1195) thin: no atoms in the flame to take its lines back (a drop's taken back: test_flame_colours.cpp)
	const std::vector<lab::flame::Part> na = lab::flame::parts("Na", T, 0.0, 0.0);
	double total = 0.0;
	for (const lab::flame::Part &p : na) {
		total += p.share;
	}
	CHECK(total == doctest::Approx(1.0).epsilon(1e-12));
	// NSRDS-NBS 22: D2 588.995 (A 6.3e7, g 4), D1 589.592 (6.28e7, 2): nearly at one energy, in their g A / lambda ratio
	const auto share_at = [](const std::vector<lab::flame::Part> &ps, double nm) {
		for (const lab::flame::Part &p : ps) {
			if (std::abs(p.nm - nm) < 0.002) {
				return p.share;
			}
		}
		return 0.0;
	};
	const double d2 = share_at(na, 588.995), d1 = share_at(na, 589.592);
	CHECK(d2 / d1 == doctest::Approx((4.0 * 6.3e7 * std::exp(-HC_K * 16973.0 / T) / 588.995) / (2.0 * 6.28e7 * std::exp(-HC_K * 16956.0 / T) / 589.592)).epsilon(1e-9));
	// 568.82 nm (3p - 4d, E 34549.0, g 6, A 1.31e7) against D2: Boltzmann's factor across 17576 cm-1, about 1e-5
	const double far = share_at(na, 568.821);
	CHECK(far / d2 == doctest::Approx((6.0 * 1.31e7 * std::exp(-HC_K * 34549.0 / T) / 568.821) / (4.0 * 6.3e7 * std::exp(-HC_K * 16973.0 / T) / 588.995)).epsilon(1e-9));
	CHECK(far / d2 < 1e-4);
	// strontium: its SrOH bands carry 0.97 of its light at the burner's temperature (calibrated: its atoms mostly bound
	// as SrOH, its flame crimson), its atoms' lines the rest; (Stage 1195) its 460.7 nm line taken back by its own atoms,
	// 0.99
	double banded = 0.0;
	for (const lab::flame::Part &p : lab::flame::parts("Sr", T)) {
		banded += p.fwhm > 0.0 ? p.share : 0.0;
	}
	// (Stage 1449) held again: printed and not held since Stage 1222 (docs/TDD_1222_FLAME_SHAPE.md: 0.976 with the feed's depth
	// and Voigt wings), its limit kept; it holds on main at 2d4ae6d7e
	MESSAGE("strontium's bands' share " << banded);
	CHECK(banded == doctest::Approx(0.99).epsilon(0.005));
	// copper: its atoms barely excited at 2200 K, its light its CuOH's, half sodium's
	CHECK(lab::flame::brightness("Cu", T) == doctest::Approx(0.5).epsilon(0.01));
	// a hotter flame is brighter; calcium's atoms (its resonance line higher) a tenth of sodium's or less, its light
	// mostly its CaOH bands' (0.9 of it)
	CHECK(lab::flame::brightness("Na", T + 200.0) > lab::flame::brightness("Na", T));
	CHECK(lab::flame::brightness("Na", T) == doctest::Approx(1.0).epsilon(1e-12));
	double calcium_atoms = 0.0;
	for (const lab::flame::Part &p : lab::flame::parts("Ca", T)) {
		calcium_atoms += p.fwhm > 0.0 ? 0.0 : p.share * lab::flame::brightness("Ca", T);
	}
	CHECK(calcium_atoms < 0.1);
	CHECK(!lab::flame::shows("Cl"));
}

TEST_CASE("flame: its glow keeps each line's light and its centre, as a multiple of the room's light (Stage 82)") {
	const double T = 2200.15;
	const std::array<double, 401> g = lab::flame::glow({ { "Na", 1e-6 } }, T); // (Stage 1195: a loop's drop of 0.1 M, the unit; Stage 1222: 10 uL)
	const chem::optics::Spectrum &room = chem::optics::d65();
	double light = 0.0;
	for (int k = 0; k < 401; ++k) {
		light += g[static_cast<size_t>(k)] * room[static_cast<size_t>(k)] / room[180]; // back to the room's white at 560 nm
	}
	// (Stage 1222) all of it: Planck's law times its lines' widths (Voigt lines at the feed's depth), 7.620 W/m2/sr
	// (test_flame_brightness.cpp's by hand; Stage 1296: of sodium's atoms 0.98 free, 7.691 all), over the room's white at
	// 560 nm (D65 at 100 cd/m2)
	double lum = 0.0;
	for (size_t k = 0; k < room.size(); ++k) {
		lum += room[k] * chem::optics::ybar()[k];
	}
	CHECK(light * room[180] * 100.0 / 683.002 / lum == doctest::Approx(7.6204).epsilon(0.001));
	// the D lines' light centred where they are (most of it in them): between 588.995 and 589.592
	double d = 0.0, dm = 0.0;
	for (int k = 208; k <= 210; ++k) {
		const double p = g[static_cast<size_t>(k)] * room[static_cast<size_t>(k)] / room[180];
		d += p;
		dm += p * (380.0 + k);
	}
	CHECK(d > 0.999 * light);
	CHECK(dm / d > 588.995);
	CHECK(dm / d < 589.592);
	// nothing where it has no line
	CHECK(g[100] == 0.0);
}

TEST_CASE("flame: a flame test fills a lit burner's flame with what the drop carries, it fades by its 1/e time, and a save keeps it (Stage 82)") {
	auto l = open(BENCH);
	std::string why;
	// an unlit burner refuses
	CHECK(!l->command(R"({"do": "flame_test", "burner": "burner", "from": "salt"})", why));
	CHECK(why.find("not lit") != std::string::npos);
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	ok(*l, R"({"do": "flame_test", "burner": "burner", "from": "salt"})");
	// a 0.01 mL drop of 0.1 mol/kg (Stage 1222: a loop's 10 uL; its liquid about 20.1 mL): about 1 umol of sodium; no
	// chlorine shown
	// (Stage 1575: on its loop at the dip, the flame's as the loop dries and heats)
	const double drop = load_of(item(*l, "burner"), "Na");
	CHECK(drop == doctest::Approx(0.01e-3 / 20.1e-3 * 0.002).epsilon(0.02));
	CHECK(item(*l, "burner").flame_bead.size() == 1);
	// the vessel keeps its matter (the drop too small to count)
	CHECK(item(*l, "salt").liquid_ml > 20.0);
	// it fades: after 3 s, e^-1 of it (Stage 1575: from its light's most, its loop spent)
	const double peak_s = to_peak(*l, "burner");
	const double na = in_flame(item(*l, "burner"), "Na");
	MESSAGE("the drop's " << drop * 1e6 << " umol of sodium; at its light's most, " << peak_s << " s after the dip, " << na * 1e6 << " umol in the flame");
	CHECK(na > 0.5 * drop); // (something reached the flame: a fade of nothing would pass)
	ok(*l, R"({"do": "wait", "seconds": 3})");
	CHECK(in_flame(item(*l, "burner"), "Na") == doctest::Approx(na * std::exp(-1.0)).epsilon(0.02));
	// two metals at once; water adds nothing; (Stage 1195) strontium's chloride comes with it, its SrCl's bands shown
	ok(*l, R"({"do": "flame_test", "burner": "burner", "from": "strontium"})");
	ok(*l, R"({"do": "flame_test", "burner": "burner", "from": "water"})");
	CHECK(load_of(item(*l, "burner"), "Sr") > 0.0);
	CHECK(load_of(item(*l, "burner"), "Cl") > 0.0);
	CHECK(held(item(*l, "burner")).size() == 3);
	// a save keeps what is in the flame, and the digest follows it
	const std::string saved = l->save();
	auto again = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	CHECK(load_of(item(*again, "burner"), "Sr") == load_of(item(*l, "burner"), "Sr"));
	// long after, gone
	ok(*l, R"({"do": "wait", "seconds": 120})");
	CHECK(item(*l, "burner").flame_load.empty());
	CHECK(item(*l, "burner").flame_bead.empty());
}

TEST_CASE("flame: a sodium flame is drawn yellow, and the spectral viewer sees its D lines (Stage 82)") {
	// a flame of the lab's burner, wide open, with a micromole of sodium in it, alone in a room
	const std::array<double, 401> sodium = lab::flame::glow({ { "Na", 2e-6 } }, 2200.15);
	lab::OpticsBody cone;
	cone.shape = lab::OpticsBody::Cone;
	cone.x = 300.0f;
	cone.y = 200.0f;
	cone.w = 24.0f;
	cone.h = 42.0f;
	cone.light = "flame_sooty";
	cone.light_to = "flame_blue";
	cone.toward = 1.0;
	cone.kelvin = 2200.15;
	cone.id = 5;
	lab::OpticsRoom room;
	room.w = room.h = 1000;
	room.bench = 0.7305;
	room.elsewhere = 0.02;
	lab::OpticsScene plain, yellow;
	lab::optics_compose(plain, room, { cone });
	cone.glow_add = &sodium;
	lab::optics_compose(yellow, room, { cone });
	CHECK(lab::check_O1(yellow) == "");
	CHECK(lab::check_O2(yellow, 312, 230) == "");
	CHECK(lab::check_O2(yellow, 306, 215) == "");
	// the viewer's reading through the flame's middle: at 589 nm far above its neighbours and above the flame alone
	const double at589 = lab::optics_point(yellow, 312.0, 230.0, 589.0), at580 = lab::optics_point(yellow, 312.0, 230.0, 580.0);
	MESSAGE("through the flame: 589 nm " << at589 << ", 580 nm " << at580 << ", without sodium " << lab::optics_point(plain, 312.0, 230.0, 589.0));
	CHECK(at589 > 10.0 * at580);
	CHECK(at589 > 5.0 * lab::optics_point(plain, 312.0, 230.0, 589.0));
	// and the picture there: yellow (red and green well over blue), redder than the flame without it
	double with[3], without[3];
	lab::optics_area_truth(yellow, 312, 230, 4, with);
	lab::optics_area_truth(plain, 312, 230, 4, without);
	MESSAGE("the flame's pixel: with sodium " << with[0] << " " << with[1] << " " << with[2] << ", without " << without[0] << " " << without[1] << " " << without[2]);
	CHECK(with[0] > 1.5 * with[2]);
	CHECK(with[1] > 1.2 * with[2]);
	// shown (Stage 82: brighter than the display, scaled by its brightest channel; Stage 1275: through the display's
	// Bezold-Bruecke, whitening and shoulder first, as the screen shows it). Stage 82 held it a saturated orange-yellow
	// (green 0.15 to 0.6 of red, blue under 0.05), its chroma kept; the user's choice C (request 1267: BT.2446-1's
	// whitening) lowers a light's chroma past the room's white to a grey at 1000 room whites, and this pixel is 2700 (two
	// drops at the feed's depth, Stage 1222): shown the display's white, a grey (Stage 1275: 1, 0.988, 0.968; before C
	// its red 0.947)
	lab::optics_display_light(with, 1.0, 1.0);
	lab::gamut_map(with);
	MESSAGE("shown: " << with[0] << " " << with[1] << " " << with[2]);
	CHECK(with[0] == doctest::Approx(1.0).epsilon(0.01));
	CHECK(with[1] > 0.9);
	CHECK(with[2] > 0.9);
}

TEST_CASE("measured: a flame's lines are its sources' at the burner's temperature, its molecules' bands Meyerriecks and Kosanke's (Stage 82, 520)") {
	const double T = 1927.0 + 273.15;
	// the strongest of each element's parts (a line, or a molecule's band) at the lab burner's temperature
	const auto strongest = [&](const std::string &el, bool band) {
		double nm = 0.0, best = -1.0;
		for (const lab::flame::Part &p : lab::flame::parts(el, T)) {
			if ((p.fwhm > 0.0) == band && p.share > best) {
				best = p.share;
				nm = p.nm;
			}
		}
		return nm;
	};
	// the flame tests' lines (the National Bureau of Standards' tables, Stage 520): sodium's D lines, potassium's red doublet, lithium's red resonance, calcium's
	// 422.7, strontium's 460.7, barium's 553.5, copper's 510.6
	CHECK(strongest("Na", false) == doctest::Approx(588.995).epsilon(1e-5));
	CHECK(strongest("K", false) == doctest::Approx(766.491).epsilon(1e-5));
	CHECK(strongest("Li", false) == doctest::Approx(670.78).epsilon(1e-4));
	CHECK(strongest("Ca", false) == doctest::Approx(422.673).epsilon(1e-5));
	CHECK(strongest("Sr", false) == doctest::Approx(460.733).epsilon(1e-5));
	CHECK(strongest("Ba", false) == doctest::Approx(553.548).epsilon(1e-5));
	CHECK(strongest("Cu", false) == doctest::Approx(510.554).epsilon(1e-5));
	// the bands' peaks (their Table 2): CaOH 625, SrOH 682, BaOH 513, CuOH 546 nm
	CHECK(strongest("Ca", true) == doctest::Approx(625.0));
	CHECK(strongest("Sr", true) == doctest::Approx(682.0));
	CHECK(strongest("Ba", true) == doctest::Approx(513.0));
	CHECK(strongest("Cu", true) == doctest::Approx(546.0));
	// the alkalis' doublets 2 : 1 (their upper levels' g, 4 against 2, as a thin flame shows them: Stage 1195, none of
	// their atoms to take them back)
	double d2 = 0.0, d1 = 0.0, k2 = 0.0, k1 = 0.0;
	for (const lab::flame::Part &p : lab::flame::parts("Na", T, 0.0, 0.0)) {
		d2 += std::abs(p.nm - 588.995) < 0.01 ? p.share : 0.0;
		d1 += std::abs(p.nm - 589.592) < 0.01 ? p.share : 0.0;
	}
	for (const lab::flame::Part &p : lab::flame::parts("K", T, 0.0, 0.0)) {
		k2 += std::abs(p.nm - 766.490) < 0.01 ? p.share : 0.0;
		k1 += std::abs(p.nm - 769.896) < 0.01 ? p.share : 0.0;
	}
	CHECK(d2 / d1 == doctest::Approx(2.0).epsilon(0.02));
	CHECK(k2 / k1 == doctest::Approx(2.0).epsilon(0.03));
}

TEST_CASE("flame: on the screen, a vessel of a solution carried onto a lit burner is a flame test (Stage 82)") {
	std::string why;
	auto ui = lab::Ui::open(BENCH, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
	const auto drop = [&](const std::string &what, const std::string &onto) {
		float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		REQUIRE(reach::locate(*ui, "item:" + what, x0, y0));
		REQUIRE(reach::locate(*ui, "item:" + onto, x1, y1));
		ui->pointer(x0, y0, false);
		ui->pointer(x0, y0, true);
		ui->pointer(x0, y0, false);
		ui->pointer(x1, y1, false);
		ui->pointer(x1, y1, true);
		ui->pointer(x1, y1, false);
	};
	const auto sodium = [&] { return load_of(item(ui->lab(), "burner"), "Na"); };
	// the burner is in Supplies until it is set out; set out, unlit: nothing goes into its flame
	ok(ui->lab(), R"({"do": "place", "item": "burner", "at": [20, 7]})");
	ui->frame(1.0 / 60.0); // (Stage 679: the screen sees it set out, not in Supplies)
	drop("salt", "burner");
	CHECK(sodium() == 0.0);
	// lit: the drop's sodium in its flame, the vessel back where it stood
	const auto at = item(ui->lab(), "salt");
	ok(ui->lab(), R"({"do": "valve", "burner": "burner", "to": 1})");
	drop("salt", "burner");
	CHECK(sodium() > 0.5e-6); // (Stage 1222: a loop's 10 uL of 0.1 M, 1 umol)
	CHECK(item(ui->lab(), "salt").col == at.col);
	CHECK(item(ui->lab(), "salt").row == at.row);
}

TEST_CASE("flame: a bright flame fading shows no black pixel: what a pixel's history found is let go as its light falls, light beyond the display measured by its amount (Stage 90)") {
	// The user's black pixels in a very bright flame: the burner's flame after ten flame tests of salt, fading, its load
	// to 5 % at a time as the screen makes it (ui.cpp), four frames at each. A pixel's history kept the corrections it
	// found while the flame was brighter, its estimate fell, and they outweighed it: its red below nought, shown black.
	// (A pixel of the flame may be below nought in a channel and be right: a sodium line is outside sRGB.)
	lab::OpticsRoom room;
	room.w = room.h = 1000;
	room.bench = 0.7305;
	room.elsewhere = 0.02;
	for (const bool single : { false, true }) {
		lab::OpticsFrames frames(286, 150, 52, 100, 16.0, 1, single);
		std::array<double, 401> g{};
		std::vector<std::pair<double, double>> cut;
		int black = 0, frames_run = 0;
		std::string first;
		for (double ln = std::log(3e-5); ln > std::log(1e-7); ln -= 0.05) {
			const double mol = std::exp(std::round(ln / 0.05) * 0.05);
			g = lab::flame::glow({ { "Na", mol } }, 2200.15);
			cut = lab::flame::spikes({ { "Na", mol } }, 2200.15);
			lab::OpticsBody cone;
			cone.shape = lab::OpticsBody::Cone;
			cone.x = 300.0f;
			cone.y = 200.0f;
			cone.w = 24.0f;
			cone.h = 42.0f;
			cone.light = "flame_sooty";
			cone.light_to = "flame_blue";
			cone.toward = 1.0;
			cone.kelvin = 2200.15;
			cone.id = 5;
			cone.glow_add = &g;
			cone.glow_spikes = &cut;
			lab::OpticsScene scene;
			lab::optics_compose(scene, room, { cone });
			for (int f = 0; f < 4; ++f, ++frames_run) {
				frames.frame(scene);
				for (int y = 150; y < 250; ++y) {
					for (int x = 286; x < 338; ++x) {
						double shown[4];
						frames.shown(scene, x, y, shown);
						// (every pixel here is the bench, shown at 0.87 of the display's white, or the flame over it)
						if (!(std::max({ shown[0], shown[1], shown[2] }) > 0.5)) {
							if (black++ == 0) {
								first = std::to_string(mol) + " mol at (" + std::to_string(x) + ", " + std::to_string(y) + "): " + std::to_string(shown[0]) + " " + std::to_string(shown[1]) + " " + std::to_string(shown[2]);
							}
						}
					}
				}
			}
		}
		MESSAGE((single ? "single" : "double") << ": " << frames_run << " frames, " << black << " pixels dark" << (black > 0 ? ", the first at " + first : std::string()));
		CHECK(black == 0);
	}
}

TEST_CASE("measured: a discharge lamp's lines are its sources', and each lamp as bright as hydrogen's in its own colour (Stage 85, 520)") {
	const auto strongest = [](const std::string &gas) {
		std::array<double, 2> best{};
		for (const auto &l : lab::lamps::lines(gas)) {
			best = l[1] > best[1] ? l : best;
		}
		return best[0];
	};
	const auto intensity = [](const std::string &gas, double nm) {
		for (const auto &l : lab::lamps::lines(gas)) {
			if (std::abs(l[0] - nm) < 0.01) {
				return l[1];
			}
		}
		return 0.0;
	};
	// hydrogen's Balmer lines: H-alpha 656.280 the strongest, then H-beta 486.135, H-gamma 434.047, H-delta 410.173
	CHECK(strongest("H") == doctest::Approx(656.280).epsilon(1e-6));
	CHECK(intensity("H", 656.279) > intensity("H", 486.135));
	CHECK(intensity("H", 486.135) > intensity("H", 434.047));
	CHECK(intensity("H", 434.047) > intensity("H", 410.173));
	// the Rydberg formula through them: 1/lambda = R (1/4 - 1/n^2), in air (n 1.000277 at 656 nm)
	for (const auto &[n, nm] : { std::pair{ 3, 656.279 }, std::pair{ 4, 486.135 }, std::pair{ 5, 434.047 }, std::pair{ 6, 410.173 } }) {
		CHECK(intensity("H", nm) > 0.0);
		const double r = 1.0 / (nm * 1.000277e-9 * (0.25 - 1.0 / (n * n)));
		CHECK(r == doctest::Approx(1.09678e7).epsilon(2e-4)); // hydrogen's own, R_H = R_inf / (1 + m_e / m_p)
	}
	// helium's yellow 587.56 (Martin 1960); mercury's violet, blue and green 404.66, 435.83, 546.07 (Monograph 145), the
	// blue the strongest; neon's reds alike (Crosswhite 1975)
	CHECK(strongest("He") == doctest::Approx(587.562).epsilon(1e-6));
	CHECK(strongest("Hg") == doctest::Approx(435.835).epsilon(1e-6));
	CHECK(intensity("Hg", 546.074) == doctest::Approx(0.8 * intensity("Hg", 435.835)).epsilon(0.001));
	CHECK(intensity("Hg", 404.656) == doctest::Approx(0.45 * intensity("Hg", 435.835)).epsilon(0.001));
	CHECK(intensity("Ne", 640.225) == intensity("Ne", 692.947));
	// each tube's colour (CIE 1931) and its brightest channel of the display's, which is hydrogen's
	const auto shown = [](const std::string &gas) {
		const std::array<double, 401> g = lab::lamps::glow(gas, 1.0);
		const chem::optics::Spectrum &d65 = chem::optics::d65();
		std::array<double, 3> sum{};
		for (size_t k = 0; k < 401; ++k) {
			const double light = g[k] * d65[k] / d65[180];
			sum[0] += light * chem::optics::xbar()[k];
			sum[1] += light * chem::optics::ybar()[k];
			sum[2] += light * chem::optics::zbar()[k];
		}
		return sum;
	};
	const auto brightest = [&](const std::string &gas) {
		const std::array<double, 3> s = shown(gas);
		double rgb[3];
		lab::to_linear_srgb(chem::optics::Xyz{ s[0], s[1], s[2] }, rgb);
		return std::max({ rgb[0], rgb[1], rgb[2] });
	};
	for (const char *gas : { "He", "Hg", "Ne" }) {
		INFO(gas);
		CHECK(brightest(gas) == doctest::Approx(brightest("H")).epsilon(0.01));
	}
	// neon is orange-red (Stage 520: 0.65, 0.35), not the pink it was drawn since Stage 85
	const std::array<double, 3> neon = shown("Ne");
	CHECK(neon[0] / (neon[0] + neon[1] + neon[2]) == doctest::Approx(0.648).epsilon(0.005));
	CHECK(neon[1] / (neon[0] + neon[1] + neon[2]) == doctest::Approx(0.351).epsilon(0.005));
	// a lamp's glow keeps its light: all its lines' together, its model's (mercury's 102), at full power
	const std::array<double, 401> g = lab::lamps::glow("Hg", 1.0);
	const chem::optics::Spectrum &room = chem::optics::d65();
	double light = 0.0;
	for (size_t k = 0; k < 401; ++k) {
		light += g[k] * room[k] / room[180];
	}
	CHECK(light == doctest::Approx(102.0).epsilon(1e-9));
	CHECK(lab::lamps::glow("Hg", 0.5)[25] == doctest::Approx(0.5 * g[25]));
}

TEST_CASE("measured: potassium's violet line beside its red gives Meyerriecks and Kosanke's lilac, and copper chloride's bands their blue (Stage 498)") {
	const double T = 1900.0 + 273.15; // their propane flame
	const auto xy = [](const std::vector<lab::flame::Part> &parts, const auto &counts) {
		std::array<double, 3> sum{};
		for (const lab::flame::Part &p : parts) {
			if (!counts(p)) {
				continue;
			}
			const size_t i = static_cast<size_t>(std::lround(p.nm) - 380);
			sum[0] += p.share * chem::optics::xbar()[i];
			sum[1] += p.share * chem::optics::ybar()[i];
			sum[2] += p.share * chem::optics::zbar()[i];
		}
		const double all = sum[0] + sum[1] + sum[2];
		return std::array<double, 2>{ sum[0] / all, sum[1] / all };
	};
	// their Table 3: potassium with both its pairs (0.676, 0.238), its red one alone (0.735, 0.265)
	const std::vector<lab::flame::Part> k = lab::flame::parts("K", T);
	const auto both = xy(k, [](const lab::flame::Part &p) { return p.nm > 760.0 || p.nm < 410.0; });
	MESSAGE("potassium " << both[0] << ", " << both[1]);
	// KNOWN WRONG (potassium_flame_feed_depth; Stage 1222, inbox request 1217, the user's (1)): the depth a photometer's feed, no fit: (0.581, 0.194);
	// the limits kept
	WARN(both[0] == doctest::Approx(0.676).epsilon(0.015));
	WARN(both[1] == doctest::Approx(0.238).epsilon(0.015));
	// copper monochloride: (0.156, 0.073), its bands over a faint continuum ours leave out
	const auto hydroxide = lab::flame::parts("Cu", T);
	const auto much = lab::flame::parts("Cu", T, 1.0); // (so much that its copper is all chloride)
	const auto blue = xy(much, [](const lab::flame::Part &p) { return p.fwhm > 0.0; });
	MESSAGE("copper chloride " << blue[0] << ", " << blue[1]);
	CHECK(blue[0] == doctest::Approx(0.156).epsilon(0.03));
	CHECK(std::abs(blue[1] - 0.073) < 0.035);
	// their Fig. 17, copper(II) chloride in water: its band at 436 nm a quarter of the hydroxide's at 546 (Stage 1195: the
	// peaks, each band's light over its hat's width)
	const auto at = [](const std::vector<lab::flame::Part> &parts, double nm) {
		double share = 0.0;
		for (const lab::flame::Part &p : parts) {
			share += p.fwhm > 0.0 && p.nm == nm ? p.share / p.fwhm : 0.0;
		}
		return share;
	};
	const auto watery = lab::flame::parts("Cu", T, 4e-6); // (Stage 1222: a loop's 10 uL of 0.2 M, the chloride's 4 umol)
	CHECK(at(watery, 436.0) / at(watery, 546.0) == doctest::Approx(0.25).epsilon(0.1));
	// without chloride, what it was; with it, as bright, and the bluer the more there is, smoothly
	CHECK(at(hydroxide, 436.0) == 0.0);
	double before = 0.0;
	for (int i = 0; i <= 200; ++i) {
		const double mol = 4e-5 * i / 200.0;
		const auto now = lab::flame::parts("Cu", T, mol);
		CHECK(lab::flame::brightness("Cu", 2200.15, mol) == doctest::Approx(lab::flame::brightness("Cu", 2200.15)).epsilon(1e-9));
		CHECK(at(now, 436.0) >= before);
		CHECK(at(now, 436.0) - before < 0.01);
		before = at(now, 436.0);
	}
}

TEST_CASE("flame: a drop holding copper carries its chloride into the flame, where its blue shows; any other drop carries its metals alone (Stage 498)") {
	auto l = open(R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "green", "at": [6, 7], "kind": "vessel", "volume_ml": 50, "wall": "glass", "glassware": "beaker", "wall_g": 40,
			"contents": {"water": {"g": 20}, "copper_nitrate_aq": {"mol": 0.002}}},
		{"id": "blue", "at": [10, 7], "kind": "vessel", "volume_ml": 50, "wall": "glass", "glassware": "beaker", "wall_g": 40,
			"contents": {"water": {"g": 20}, "copper_nitrate_aq": {"mol": 0.002}, "sodium_chloride_aq": {"mol": 0.004}}},
		{"id": "one", "kind": "burner", "celsius": 1927, "conductance": 0.25},
		{"id": "two", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})");
	ok(*l, R"({"do": "valve", "burner": "one", "to": 1})");
	ok(*l, R"({"do": "valve", "burner": "two", "to": 1})");
	ok(*l, R"({"do": "flame_test", "burner": "one", "from": "green"})");
	ok(*l, R"({"do": "flame_test", "burner": "two", "from": "blue"})");
	CHECK(load_of(item(*l, "one"), "Cl") == 0.0);
	CHECK(load_of(item(*l, "two"), "Cl") == doctest::Approx(2.0 * load_of(item(*l, "two"), "Cu")).epsilon(0.01));
	const auto blue_of = [&](const char *id) {
		const std::array<double, 401> g = lab::flame::glow(held(item(*l, id)), 2200.15); // (Stage 1575: the drop's, on its loop at the dip)
		return g[436 - 380] / g[546 - 380];
	};
	CHECK(blue_of("one") < 0.01);
	CHECK(blue_of("two") > 0.1);
	// a reading of the flame's load counts its metals; its chloride by its name
	std::string why;
	lab::Quantity q;
	q.item = "two";
	q.what = "flame_umol";
	const double metals = lab::measure(l->view(), q).value_or(0.0);
	CHECK(metals == doctest::Approx(1e6 * (load_of(item(*l, "two"), "Cu") + load_of(item(*l, "two"), "Na"))).epsilon(1e-9));
	// (Stage 1575) the chlorine comes into the flame with its metals as the loop is spent: none for the drop with no chloride, some for the other, not more than the drop's
	const double drop_cl = load_of(item(*l, "two"), "Cl");
	(void)to_peak(*l, "one");
	(void)to_peak(*l, "two");
	CHECK(in_flame(item(*l, "one"), "Cl") == 0.0);
	CHECK(in_flame(item(*l, "two"), "Cl") > 0.0);
	CHECK(in_flame(item(*l, "two"), "Cl") <= drop_cl * (1.0 + 1e-9));
	CHECK(in_flame(item(*l, "two"), "Cu") > 0.0);
	// and the flame's own blue at its most (main's limits, read of the flame's load): the chloride's, with copper's
	const auto blue_in_flame = [&](const char *id) {
		const std::array<double, 401> g = lab::flame::glow(item(*l, id).flame_load, 2200.15);
		return g[436 - 380] / g[546 - 380];
	};
	CHECK(blue_in_flame("one") < 0.01);
	CHECK(blue_in_flame("two") > 0.1);
}

// ctest: threads 4
TEST_CASE("flame: potassium's flame shows no red speck: its line at 766.5 nm, where the eye's light ends, is never taken at a whole band's weight while its drop fades (Stage 498)") {
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "potassium", "at": [6, 7], "kind": "vessel", "volume_ml": 50, "wall": "glass", "glassware": "beaker", "wall_g": 40,
			"contents": {"water": {"g": 25}, "potassium_chloride_aq": {"mol": 0.0025}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	ok(ui->lab(), R"({"do": "place", "item": "burner", "at": [20, 7]})");
	ok(ui->lab(), R"({"do": "valve", "burner": "burner", "to": 1})");
	ui->pointer(5.0f, 5.0f, false);
	for (int f = 0; f < 5; ++f) {
		ui->frame(1.0 / 60.0);
	}
	namespace L = lab::optics_layout;
	int x0 = 0, y0 = 0, w = 0, h = 0;
	{
		const lab::OpticsScene &set = ui->optics();
		for (int b = 0; b < static_cast<int>(set.table[0]) && w == 0; ++b) {
			const float *r = &set.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4];
			if (r[L::FORM * 4] == 5.0f) { // (its flame's first body)
				x0 = static_cast<int>(r[0]);
				y0 = static_cast<int>(r[1]);
				w = static_cast<int>(r[2]) + 1;
				h = static_cast<int>(r[3]) + 1;
			}
		}
	}
	REQUIRE(w > 0);
	lab::OpticsFrames frames(x0, y0, w, h);
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
		frames.frame(ui->optics());
	}
	std::vector<double> plain;
	const auto read = [&](std::vector<double> &into) {
		for (int y = y0; y < y0 + h; ++y) {
			for (int x = x0; x < x0 + w; ++x) {
				double c[3];
				frames.colour(ui->optics(), x, y, c);
				into.push_back(c[0]);
			}
		}
	};
	read(plain);
	ok(ui->lab(), R"({"do": "flame_test", "burner": "burner", "from": "potassium"})");
	double most = 0.0;
	int specks = 0;
	// (Stage 1575) from the dip, through its light's coming in from nought, to 40 frames after its most
	for (int f = 0, after = 0; after < 40 && f < 36000; ++f, after += item(ui->lab(), "burner").flame_bead.empty() ? 1 : 0) {
		ui->frame(1.0 / 60.0);
		frames.frame(ui->optics());
		std::vector<double> now;
		read(now);
		for (size_t i = 0; i < now.size(); ++i) {
			most = std::max(most, now[i] - plain[i]);
			specks += now[i] - plain[i] > 0.3 ? 1 : 0;
		}
	}
	MESSAGE("in the room's full light its red adds at most " << most << " to a pixel (" << w << " x " << h << "); pixel-frames over 0.3: " << specks);
	CHECK(specks == 0); // (a speck stood 2 to 8 over)
}

TEST_CASE("flame: a metal's lines show no grain: each is cut at its whole nanometres, so a pixel's estimate has its light exactly, and its light is the spectrum's own (Stage 498)") {
	lab::OpticsRoom room;
	room.w = room.h = 1000;
	room.bench = 0.7305;
	room.elsewhere = 0.02;
	const auto lab_of = [](const double rgb[3]) {
		return lab::to_lab(chem::optics::Xyz{ 0.4124564 * rgb[0] + 0.3575761 * rgb[1] + 0.1804375 * rgb[2], 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2],
				0.0193339 * rgb[0] + 0.1191920 * rgb[1] + 0.9503041 * rgb[2] });
	};
	// a wide glow's middle, its load fading by 5 % every four frames as the screen makes it: a pixel beside the mean of the
	// two at its sides, on the eye metric; and beside the truth
	for (const auto &[el, whole] : { std::pair<const char *, double>{ "K", 2e-6 }, { "Na", 3.3e-8 } }) { // (Stage 1222: sodium's 3.3e-8 mol the light ten times the room's that 4e-8 was at Stage 82's per_mol)
		lab::OpticsFrames frames(440, 340, 60, 24, 16.0, 1, true);
		double grain = 0.0, off = 0.0;
		for (int step = 0; step < 10; ++step) {
			const double mol = std::exp(std::round(std::log(whole) / 0.05 - step) * 0.05);
			const std::array<double, 401> g = lab::flame::glow({ { el, mol } }, 2200.15);
			const std::vector<std::pair<double, double>> cut = lab::flame::spikes({ { el, mol } }, 2200.15);
			CHECK(cut.size() <= 12);
			lab::OpticsBody cone;
			cone.shape = lab::OpticsBody::Cone;
			cone.x = 400.0f;
			cone.y = 200.0f;
			cone.w = 140.0f;
			cone.h = 240.0f;
			cone.light = "flame_mantle";
			cone.kelvin = 2200.15;
			cone.id = 5;
			cone.glow_add = &g;
			cone.glow_spikes = &cut;
			lab::OpticsScene scene;
			lab::optics_compose(scene, room, { cone });
			for (int f = 0; f < 4; ++f) {
				frames.frame(scene);
			}
			for (int y = 341; step > 3 && y < 363; y += 2) {
				for (int x = 442; x < 498; x += 2) {
					double l[3], m[3], r[3];
					frames.colour(scene, x - 1, y, l);
					frames.colour(scene, x, y, m);
					frames.colour(scene, x + 1, y, r);
					const double beside[3] = { 0.5 * (l[0] + r[0]), 0.5 * (l[1] + r[1]), 0.5 * (l[2] + r[2]) };
					grain = std::max(grain, lab::eye_difference(lab_of(m), lab_of(beside)));
				}
			}
			if (step == 9) {
				double m[3], t[3];
				for (int x = 445; x < 498; x += 13) {
					frames.colour(scene, x, 352, m);
					lab::optics_truth(scene, x, 352, t);
					off = std::max(off, lab::eye_difference(lab_of(m), lab_of(t)));
				}
			}
		}
		MESSAGE(el << ": a pixel beside its neighbours " << grain << " at most, beside the truth " << off);
		// (0.8 and 3.2, sodium's in a light ten times the room's; 6.5 and 15.7 with each line read at one point of its band;
		// Stage 1222, potassium at the feed's depth: 50 with its 693 and 580 nm lines left to the points, 1.49 with them cut;
		// Stage 1296, each metal's free atoms alone, 1.60 and 4.54, the scatter of the moving points in a line's pieces.
		// Stage 1346: every point reads a piece within one whole nanometre at its middle, docs/TDD_1346_PASS_GRAIN.md)
		CHECK(grain < (el[0] == 'K' ? 1.5 : 4.5));
		CHECK(off < 4.0);
	}
	// every metal's cuts, alone and together: each pair of some width (one of none drew black pixels on the GPU, its line's
	// shape nought over nought at its own middle), within the light, and no more than were asked
	for (const std::vector<std::pair<std::string, double>> &held : std::vector<std::vector<std::pair<std::string, double>>>{ { { "K", 2e-6 } }, { { "Na", 2e-6 } }, { { "Li", 2e-6 } }, { { "Ca", 2e-6 } }, { { "Sr", 2e-6 } }, { { "Ba", 2e-6 } }, { { "Cu", 2e-6 } },
				 { { "Na", 1e-7 }, { "K", 2e-6 }, { "Li", 1e-6 } }, { { "Li", 1e-6 }, { "Na", 1e-6 }, { "K", 1e-6 }, { "Ca", 1e-6 }, { "Sr", 1e-6 }, { "Ba", 1e-6 } } }) {
		const auto cuts = lab::flame::spikes(held, 2200.15);
		CHECK(cuts.size() <= 12);
		for (const auto &[from, to] : cuts) {
			CHECK(to - from >= 1.0);
			CHECK((from >= 380.0 && to <= 780.0));
		}
	}
	// potassium's red is the spectrum's: its glow past 715 nm by the room's light and the eye there, over the glow's path at
	// its middle (88.7 px), drawn and in the truth (nine times it, and a hundredth of it, with the light's last entry even)
	const std::array<double, 401> g = lab::flame::glow({ { "K", 2e-6 } }, 2200.15);
	const std::vector<std::pair<double, double>> cut = lab::flame::spikes({ { "K", 2e-6 } }, 2200.15);
	double x = 0.0, y = 0.0, white = 0.0;
	std::array<double, 401> red{}, none{};
	for (size_t i = 0; i < 401; ++i) {
		white += chem::optics::d65()[i] * chem::optics::ybar()[i];
		red[i] = i > 350 ? g[i] : 0.0;
		x += red[i] * chem::optics::d65()[i] * chem::optics::xbar()[i];
		y += red[i] * chem::optics::d65()[i] * chem::optics::ybar()[i];
	}
	const double by_hand = 88.7 * (3.2404542 * x - 1.5371385 * y) / white;
	double drawn[2], truth[2];
	for (int with = 0; with < 2; ++with) {
		lab::OpticsBody cone;
		cone.shape = lab::OpticsBody::Cone;
		cone.x = 400.0f;
		cone.y = 200.0f;
		cone.w = 140.0f;
		cone.h = 240.0f;
		cone.light = "flame_mantle";
		cone.kelvin = 2200.15;
		cone.id = 5;
		cone.glow_add = with ? &red : &none;
		cone.glow_spikes = &cut;
		lab::OpticsScene scene;
		lab::optics_compose(scene, room, { cone });
		lab::OpticsFrames frames(468, 350, 4, 4, 16.0, 1, true);
		for (int f = 0; f < 64; ++f) {
			frames.frame(scene);
		}
		double c[3];
		frames.colour(scene, 470, 352, c);
		drawn[with] = c[0];
		lab::optics_truth(scene, 470, 352, c);
		truth[with] = c[0];
	}
	MESSAGE("potassium's red adds " << by_hand << " by hand, " << drawn[1] - drawn[0] << " drawn, " << truth[1] - truth[0] << " in the truth");
	CHECK(drawn[1] - drawn[0] == doctest::Approx(by_hand).epsilon(0.15));
	CHECK(truth[1] - truth[0] == doctest::Approx(by_hand).epsilon(0.1));
}
