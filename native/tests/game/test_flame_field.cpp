// A flame's fields (GAME_SPEC §12.5, Stage 313): the ladders chem_flamegen solved at build time against what was
// measured of such flames (Roper's height, the puffing frequency, methane's laminar flame speed, the spirit burner's
// wick), a parameter's sweep smooth on the screen, each channel's light calibrated to the cone it replaced, and soot's
// light by heat (Kirchhoff's: as bright as its emitter where it is thin, no brighter than Planck's law where it is not).
#include "lab/flame.hpp"
#include "lab/flame_field.hpp"
#include "lab/optics_scene.hpp"

#include "chem/optics.hpp"
#include "chem/species.hpp"

#include "approx.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <utility>
#include <vector>

namespace ff = lab::flame_field;

namespace {

constexpr double PI = 3.14159265358979323846;

// Roper's laminar flame height (Roper 1977; Roper, Smith and Cunningham 1977, for a round port): L = 1330 Q (T_room /
// T_fuel) / ln(1 + 1/S), Q its volume flow (m^3/s) at its own temperature, S the moles of air a mole of the stream
// needs, its fuel's oxygen less what it carries
double roper_m(const ff::Stream &s, double air_mol_per_fuel_mol, double fuel_molar_mass) {
	const double q = s.speed_m_s * PI * s.bore_radius_m * s.bore_radius_m;
	// the stream's moles of fuel and of air in a mole of it, from its fuel's mass fraction
	const double fuel_mol = s.fuel / fuel_molar_mass, all_mol = 1.0 / s.molar_mass;
	const double carried_air = (all_mol - fuel_mol) / all_mol, fuel_share = fuel_mol / all_mol;
	const double need = fuel_share * air_mol_per_fuel_mol - carried_air;
	return 1330.0 * q * (300.0 / s.kelvin) / std::log(1.0 + 1.0 / need);
}

const ff::Rung &rung(const char *kind, double param) {
	const ff::Kind *k = ff::kind(kind);
	REQUIRE(k != nullptr);
	for (const ff::Rung &r : k->rungs) {
		if (std::abs(r.param - param) < 1e-9) {
			return r;
		}
	}
	FAIL("no rung " << param);
	return k->rungs.front();
}

// an emitter's luminance (its light against the room's, the eye's weights)
double luminance(const char *name) {
	const chem::optics::Spectrum *e = chem::optics::emitter(name);
	REQUIRE(e != nullptr);
	double y = 0.0;
	for (size_t i = 0; i < e->size(); ++i) {
		y += (*e)[i] * chem::optics::ybar()[i] * chem::optics::d65()[i];
	}
	return y;
}

} // namespace

TEST_CASE("measured: a flame's field is as high as Roper's laminar flame, and puffs at Cetegen and Ahmed's frequency for its bore (Stage 313)") {
	// Roper's height for a Bunsen with its air near closed (a diffusion flame: no inner cone below the rich limit), its
	// stoichiometric height on the axis: (Stage 488) Roper's is a luminous height, a flame's stoichiometric one some
	// 0.73 of it (Sunderland et al. 1999, Table 2: methane's 0.129 against Roper's 0.178), held within a quarter of
	// that (a lazy flame's puffs, a stream partly premixed); a spirit burner's, whose wick is no round jet, within two
	// fifths of Roper's. A finer grid moves these by a few per cent (docs/TDD_488_CONVERGED_FLAMES.md).
	for (const double v : { 0.05, 0.15, 0.3, 0.45, 0.6 }) {
		const ff::Stream s = ff::bunsen(v);
		REQUIRE(s.flame_speed_m_s == 0.0);
		const double roper = roper_m(s, 9.52, 16.04), solved = rung("bunsen", v).stoichiometric_m;
		MESSAGE("bunsen " << v << ": " << solved * 1e3 << " mm, Roper's " << roper * 1e3 << " mm");
		CHECK(solved == doctest::Approx(0.73 * roper).epsilon(0.25));
	}
	for (const double share : { 0.3, 0.65, 1.0, 1.35 }) {
		const ff::Stream s = ff::spirit(share);
		const double roper = roper_m(s, 14.28, 46.07), solved = rung("spirit", share).stoichiometric_m;
		MESSAGE("spirit " << share << ": " << solved * 1e3 << " mm, Roper's " << roper * 1e3 << " mm");
		CHECK(solved == doctest::Approx(roper).epsilon(0.4));
	}
	// the puffing frequency (Cetegen and Ahmed 1993, f = 1.5 / sqrt(D), D the port's diameter in m) where a Bunsen's
	// flame puffs, within its scatter and the solver's (a spirit burner's small flames puff faster: Open)
	for (const ff::Kind &k : ff::table()) {
		for (const ff::Rung &r : k.rungs) {
			if (ff::puffs(r)) {
				const double d = 2.0 * (k.name == "bunsen" ? ff::bunsen(r.param) : ff::spirit(r.param)).bore_radius_m;
				MESSAGE(k.name << " " << r.param << ": " << r.flicker_hz << " Hz, Cetegen and Ahmed's " << 1.5 / std::sqrt(d));
				if (k.name == "bunsen") {
					CHECK(r.flicker_hz == doctest::Approx(1.5 / std::sqrt(d)).epsilon(0.3));
				}
			}
		}
	}
}

TEST_CASE("measured: a jet of methane's flame is as high as Sunderland et al. measured its stoichiometric height (Stage 488)") {
	// Sunderland, Mendelson, Yuan and Urban, Combust. Flame 116, 376 (1999), Table 2: buoyant, attached, unflickering
	// methane jets in still air (bores 0.19 to 5.5 mm, 0.04 to 4.6 mg/s), the height where the stoichiometric sheet (its
	// peak blue light) crosses the axis, L = 0.129 d Re (95 %: 0.006), Re = 4 m / (pi mu d) with methane's viscosity at
	// 298 K, 11.071 uPa s (NIST Chemistry WebBook, 0.101325 MPa); lengths within 5 % (95 %). Roper's correlation, fitted
	// to luminous heights, gives 0.178 (Table 2): a flame's stoichiometric height is some 0.73 of Roper's. Held within
	// 15 %: their coefficient's 4.7 % and their lengths' 5 %, and the unity slope they fit where their buoyant lengths'
	// own was 1.09 (over the jets' threefold flow, 5 % either side); the solver's slope is 1.18.
	const std::vector<ff::Check> &all = ff::checks();
	REQUIRE(all.size() == 2);
	for (const ff::Check &c : all) {
		const double re = 4.0 * c.kg_s / (PI * 11.071e-6 * c.bore_m), measured = 0.129 * c.bore_m * re;
		MESSAGE("jet " << c.bore_m * 1e3 << " mm, " << c.kg_s * 1e6 << " mg/s: " << c.stoichiometric_m * 1e3 << " mm, Sunderland's " << measured * 1e3 << " mm (Re " << re << ")");
		CHECK(c.stoichiometric_m == doctest::Approx(measured).epsilon(0.15));
		CHECK(c.flicker_hz == 0.0); // as theirs, it does not flicker
	}
}

TEST_CASE("measured: a methane flame's soot is NIST's: as much of it, growing with the flame, its base blue, and as hot where it is most as Santoro measured (Stage 535)") {
	// NIST's steady methane flames on a copy of Santoro's burner (an 11.1 mm bore in a coflow of air; laser-induced
	// incandescence; BFRL, Diffusion Flame Measurements): the most soot of any height over its area (ppm by volume, cm^2),
	// the most anywhere, the height it has a tenth of the most by as a share of where it ends
	struct Flame {
		double ml_s, ppm_cm2, ppm, from;
	};
	const std::vector<Flame> measured = { { 3.87, 0.0116, 0.105, 15.0 / 38.0 }, { 7.53, 0.1027, 0.342, 20.0 / 79.0 }, { 9.78, 0.1948, 0.586, 25.0 / 107.0 } };
	const std::vector<ff::SootMeasure> &all = ff::soot_measures();
	REQUIRE(all.size() == measured.size());
	for (size_t i = 0; i < all.size(); ++i) {
		const ff::SootMeasure &s = all[i];
		const Flame &m = measured[i];
		MESSAGE(s.ml_s << " mL/s: " << s.soot_ppm_cm2 << " ppm cm2 (measured " << m.ppm_cm2 << "), " << s.soot_ppm << " ppm (" << m.ppm << "), from " << s.soot_from_m / s.stoichiometric_m << " of its height (" << m.from << "), " << s.soot_k << " K");
		REQUIRE(s.ml_s == m.ml_s);
		CHECK(s.flicker_hz == 0.0); // steady, as theirs
		// its rate is fitted to the two larger flames' soot over their area (within 25 %); the rest is checked, not fitted:
		// the most anywhere within a factor of 3 (the solver's cell, 0.9 mm, is as wide as the soot's shell), its base's
		// blue within a seventh of its height, the smallest flame's soot too much (TDD 535, Open) but the least of the three
		if (i > 0) {
			CHECK(s.soot_ppm_cm2 == doctest::Approx(m.ppm_cm2).epsilon(0.25));
			CHECK(s.soot_ppm_cm2 > all[i - 1].soot_ppm_cm2);
		}
		CHECK(s.soot_ppm < 3.0 * m.ppm);
		CHECK(s.soot_ppm > m.ppm / 3.0);
		CHECK(std::abs(s.soot_from_m / s.stoichiometric_m - m.from) < 1.0 / 7.0);
		// 1874 K: Santoro's thermocouple (its radiation corrected) where NIST's middle flame's soot is most, 50 mm up and
		// 3.5 mm out; the thermocouple's 5 %
		CHECK(s.soot_k == doctest::Approx(1874.0).epsilon(0.05));
	}
}

TEST_CASE("flame: however its gas is set, opening a burner to its air never makes its soot glow more, and wide open it has none (Stage 535)") {
	// (six tenths open, its stream 1.9 of the stoichiometric throughout: read as hot as a pure fuel's flame is at that
	// mixture, it made five times the soot of a flame less open, from its rim up)
	const ff::Kind &k = *ff::kind("bunsen");
	// (all its soot's light, not its brightest line: a flame that sways less is drawn sharper)
	const auto glows = [](const ff::Field &f) { return f.total(ff::SOOT) * f.half_width_m * f.height_m; };
	for (const double gas : { 0.05, 0.3, 0.6, 1.0 }) {
		const double shut = glows(ff::at(k, ff::Point{ gas, 0.05 }));
		REQUIRE(shut > 0.0);
		double was = shut;
		std::string line;
		for (const double air : { 0.05, 0.15, 0.3, 0.45, 0.6, 0.75, 0.9, 1.0 }) {
			const double b = glows(ff::at(k, ff::Point{ gas, air }));
			line += " " + std::to_string(b / shut);
			CHECK(b <= was + 0.05 * shut);
			was = b;
		}
		MESSAGE("gas " << gas << ", its air from 0.05 to 1:" << line);
		CHECK(was == 0.0);
	}
}

TEST_CASE("flame: a puff of soot is one puff: at no moment does its cut-off cycle take its light under nought, where it was drawn as a stack of discs (Stage 535)") {
	double worst = 0.0;
	const auto held = [&worst](const ff::Rung &r) {
		float most = 0.0f;
		for (size_t i = ff::SOOT; i < r.mean.size(); i += ff::CHANNELS) {
			most = std::max(most, r.mean[i]);
		}
		for (size_t i = ff::SOOT; i < r.mean.size(); i += ff::CHANNELS) {
			const double mean = r.mean[i];
			for (int p = 0; p < 48 && mean > 0.0; ++p) {
				double v = mean;
				for (int n = 0; n < ff::HARMONICS; ++n) {
					const double angle = 2.0 * PI * (n + 1) * p / 48.0;
					v += r.wave[static_cast<size_t>(2 * n)][i] * std::cos(angle) + r.wave[static_cast<size_t>(2 * n + 1)][i] * std::sin(angle);
				}
				worst = std::min(worst, v / most);
			}
		}
	};
	for (const ff::Kind &k : ff::table()) {
		std::for_each(k.rungs.begin(), k.rungs.end(), held);
		for (const std::vector<ff::Rung> &list : k.floors) {
			std::for_each(list.begin(), list.end(), held);
		}
		for (const ff::Kind &side : k.sides) {
			std::for_each(side.rungs.begin(), side.rungs.end(), held);
		}
	}
	MESSAGE("the least a cell's soot comes to: " << worst << " of its flame's brightest");
	CHECK(worst > -0.05); // (its cycles' mean is not quite all its frames')
}

TEST_CASE("measured: soot glows a candle's orange: Planck's law at the temperature a methane flame's was measured at, thin (Stage 535)") {
	// against daylight's white: x and y of Planck's law at 1874 K, each wavelength's emissivity as its inverse
	const chem::optics::Spectrum &e = *chem::optics::emitter("flame_soot");
	double X = 0.0, Y = 0.0, Z = 0.0, px = 0.0, py = 0.0, pz = 0.0;
	for (size_t i = 0; i < e.size(); ++i) {
		const double nm = 380.0 + static_cast<double>(i), light = e[i] * chem::optics::d65()[i];
		const double planck = std::pow(nm / 600.0, -6.0) / (std::exp(1.438777e7 / nm / 1874.0) - 1.0);
		X += light * chem::optics::xbar()[i], Y += light * chem::optics::ybar()[i], Z += light * chem::optics::zbar()[i];
		px += planck * chem::optics::xbar()[i], py += planck * chem::optics::ybar()[i], pz += planck * chem::optics::zbar()[i];
	}
	MESSAGE("soot's glow: x " << X / (X + Y + Z) << ", y " << Y / (X + Y + Z));
	CHECK(X / (X + Y + Z) == doctest::Approx(px / (px + py + pz)).epsilon(0.002));
	CHECK(Y / (X + Y + Z) == doctest::Approx(py / (px + py + pz)).epsilon(0.002));
	CHECK(X / (X + Y + Z) > 0.51); // orange: the colour placed by eye before was (0.468, 0.466), a yellow
}

TEST_CASE("measured: methane's laminar flame speed through its measured points, none past the rich limit; the spirit's stream is its wick's rate (Stage 313)") {
	CHECK(ff::flame_speed(0.7) == doctest::Approx(0.156).epsilon(1e-9));
	CHECK(ff::flame_speed(1.0) == doctest::Approx(0.36).epsilon(1e-9));
	CHECK(ff::flame_speed(1.3) == doctest::Approx(0.247).epsilon(1e-9));
	CHECK(ff::flame_speed(1.1) > ff::flame_speed(1.3));
	CHECK(ff::flame_speed(1.68) == 0.0);
	// the spirit burner's stream: its wick's rate (Stage 124, flame::wick_kg_s) as ethanol's vapour at its boiling point
	const ff::Stream s = ff::spirit(1.0);
	// (Stage 1293) its molar mass the table's (data/flame.json's worked out from it at build)
	const chem::SpeciesTable &t = chem::builtin_species();
	const double vapour = 101325.0 * static_cast<double>(t.molar_mass_ug(t.find("ethanol_vapour"))) * 1e-9 / (8.314462618 * s.kelvin);
	CHECK(s.speed_m_s * vapour * PI * s.bore_radius_m * s.bore_radius_m == doctest::Approx(lab::flame::wick_kg_s(lab::flame::spirit())).epsilon(1e-9));
}

TEST_CASE("flame: a parameter's sweep in small steps is a smooth change of each channel's light and of its box (Stage 313)") {
	for (const ff::Kind &k : ff::table()) {
		const double lo = k.rungs.front().param, hi = k.rungs.back().param;
		std::array<std::vector<double>, ff::CHANNELS> lights;
		for (int i = 0; i <= 400; ++i) {
			const ff::Field f = ff::at(k, lo + (hi - lo) * i / 400.0);
			for (int c = 0; c < ff::CHANNELS; ++c) {
				lights[static_cast<size_t>(c)].push_back(f.total(c) * f.half_width_m * f.height_m);
			}
		}
		double brightest = 0.0;
		for (const auto &l : lights) {
			brightest = std::max(brightest, *std::max_element(l.begin(), l.end()));
		}
		for (int c = 0; c < ff::CHANNELS; ++c) {
			const std::vector<double> &l = lights[static_cast<size_t>(c)];
			const double most = *std::max_element(l.begin(), l.end());
			if (!(most > 1e-6 * brightest)) {
				continue; // (Stage 595: a channel of no light to speak of, a premixed flame's trace of soot, has no step to see)
			}
			size_t at = 1;
			for (size_t i = 1; i < l.size(); ++i) {
				at = std::abs(l[i] - l[i - 1]) > std::abs(l[at] - l[at - 1]) ? i : at;
			}
			const double biggest = std::abs(l[at] - l[at - 1]);
			MESSAGE(k.name << " channel " << c << ": the biggest step " << biggest / most << " of its most, at " << lo + (hi - lo) * static_cast<double>(at) / 400.0);
			CHECK(biggest <= 0.02 * most); // (a four-hundredth of the ladder a step: none over a fiftieth of its most)
		}
	}
}

TEST_CASE("flame: each channel's light is the cone's it replaced: what is bright of its mantle the cone's blue, of its soot twice the cone's at its sootiest (Stage 535), of its hot gas the cone's long-wave (Stage 313)") {
	// what is bright of a grid: its 95th percentile
	const auto bright = [](std::vector<double> v) {
		std::sort(v.begin(), v.end());
		return v[static_cast<size_t>(0.95 * static_cast<double>(v.size() - 1))];
	};
	for (const char *name : { "bunsen", "spirit" }) {
		const ff::Look &look = ff::look(name);
		const ff::Kind &k = *ff::kind(name);
		const auto shown = [&](double param, int c) { // (its columns as drawn, pixels of path a metre's)
			const ff::Field f = ff::at(k, param);
			std::vector<double> v;
			for (int z = 0; z < ff::GRID_Z; ++z) {
				for (int x = 0; x < ff::GRID_X; ++x) {
					v.push_back(f.at(x, z, c) * look.drawn * look.light[static_cast<size_t>(c)]);
				}
			}
			return bright(v);
		};
		// the cone's chords on the same grid: its radius from its volume and its height at nought and wide open
		const double v0 = ff::cone_volume_m3(name, 0.0);
		const double h0 = std::string(name) == "bunsen" ? 0.01021 : 0.02894, radius = std::sqrt(3.0 * v0 / (PI * h0));
		std::vector<double> chords;
		for (int z = 0; z < ff::GRID_Z; ++z) {
			for (int x = 0; x < ff::GRID_X; ++x) {
				const double reach = radius * (1.0 - (z + 0.5) / ff::GRID_Z), from = (x + 0.5) / ff::GRID_X * radius;
				chords.push_back(2.0 * std::sqrt(std::max(reach * reach - from * from, 0.0)));
			}
		}
		const double cone = bright(chords), soot = ff::cone_soot_share(name, 1.0);
		CHECK(shown(1.0, ff::MANTLE) * luminance(look.emitter[ff::MANTLE]) == doctest::Approx((1.0 - soot) * cone * luminance("flame_blue")).epsilon(1e-6));
		const double sootiest = std::string(name) == "bunsen" ? 0.05 : 1.0;
		CHECK(shown(sootiest, ff::SOOT) * luminance(look.emitter[ff::SOOT]) == doctest::Approx(2.0 * ff::cone_soot_share(name, sootiest) * cone * luminance("flame_sooty")).epsilon(1e-6));
		CHECK(shown(1.0, ff::HOT) == doctest::Approx(cone).epsilon(1e-6));
	}
}

TEST_CASE("flame: soot glows by heat: as bright as its emitter where it is thin, at a cool flame no brighter than Planck's law, and it darkens what is behind it (Stage 313)") {
	lab::OpticsRoom room;
	room.w = room.h = 400;
	room.bench = 0.7305;
	room.elsewhere = 0.02;
	const auto seen = [&](const char *light, const char *thermal, double kelvin, double strength) {
		lab::OpticsBody b;
		b.shape = lab::OpticsBody::Cone;
		b.x = 100.0f;
		b.y = 100.0f;
		b.w = 40.0f;
		b.h = 80.0f;
		b.light = light;
		b.thermal = thermal;
		b.kelvin = kelvin;
		b.strength = strength;
		b.id = 3;
		lab::OpticsScene scene;
		lab::optics_compose(scene, room, { b });
		lab::OpticsFrames frames(110, 160, 20, 4, 64.0);
		for (int f = 0; f < 6; ++f) {
			frames.frame(scene);
		}
		double rgb[3];
		frames.colour(scene, 120, 162, rgb);
		return rgb[0];
	};
	const double wall = seen(nullptr, nullptr, 0.0, 1.0);
	const double lit = seen("flame_soot", nullptr, 0.0, 1.0) - wall, hot = seen(nullptr, "flame_soot", 2000.0, 1.0) - wall;
	MESSAGE("the wall " << wall << "; soot's light over it " << lit << " as an emitter, " << hot << " by heat at 2000 K");
	CHECK(hot == doctest::Approx(lit).epsilon(0.01));
	// a hundred times as much soot at 900 K: Planck's law at 900 K is far under its emitter's light, so it shows no
	// more than a black body there, and passes almost none of the wall behind it
	const double cool = seen(nullptr, "flame_soot", 900.0, 100.0);
	MESSAGE("a hundred times the soot at 900 K: " << cool);
	CHECK(cool < 0.2 * wall);
}

TEST_CASE("measured: a Bunsen wide open burns a laboratory burner's gas: some 105 L/h of methane, within the datasheets' 95 to 110 L/h, its heat a datasheet's 1.2 kW within 15 % (Stage 336)") {
	// the datasheets (docs/DATA_SOURCES.md, "A Bunsen's gas (Stage 336)"): Karl Hecht's 110 L/h at 1.20 to 1.25 kW,
	// Fisher's 107.5 L/h, Marienfeld's 95 L/h, of natural gas; methane stands in for it (some nine tenths methane, its
	// heat by volume a tenth more)
	const ff::Stream s = ff::bunsen(1.0);
	const double area = PI * s.bore_radius_m * s.bore_radius_m;
	// the stream's methane by moles: its mass fraction over its molar mass, times the stream's molar mass
	const double methane_share = s.fuel / 16.04 * s.molar_mass;
	const double litres_h = s.cold_speed_m_s * area * methane_share * 1e3 * 3600.0;
	const double kw = litres_h * 1e-3 / 3600.0 * 101325.0 / (8.314462618 * 300.0) * 890.6; // methane's higher heating value, kJ/mol (NIST)
	MESSAGE("a Bunsen wide open: " << litres_h << " L/h of methane, " << kw << " kW");
	CHECK(litres_h >= 95.0);
	CHECK(litres_h <= 110.0);
	CHECK(std::abs(kw - 1.2) <= 0.15 * 1.2);
}

TEST_CASE("measured: a premixed methane flame's light is Nori's spectrum at an equivalence ratio of 1.22, and its C2* over its CH* Kojima et al.'s (Stage 498)") {
	// Nori (PhD thesis, Georgia Tech, 2008), Fig. 3.5's methane flame over Fig. B.1's response, energy a nanometre, its
	// sum 1 over 418 to 442 nm
	const std::pair<int, double> nori[] = { { 396, 0.0315 }, { 400, 0.0295 }, { 404, 0.0282 }, { 408, 0.0280 }, { 412, 0.0281 }, { 416, 0.0283 }, { 420, 0.0307 }, { 424, 0.0364 }, { 426, 0.0432 },
		{ 428, 0.0521 }, { 430, 0.1062 }, { 432, 0.0337 }, { 434, 0.0364 }, { 436, 0.0376 }, { 438, 0.0297 }, { 440, 0.0257 }, { 444, 0.0242 }, { 448, 0.0234 }, { 452, 0.0231 }, { 456, 0.0217 }, { 460, 0.0234 },
		{ 464, 0.0250 }, { 468, 0.0297 }, { 472, 0.0252 }, { 476, 0.0201 }, { 480, 0.0200 }, { 484, 0.0204 }, { 488, 0.0190 }, { 492, 0.0197 }, { 496, 0.0181 }, { 500, 0.0184 }, { 504, 0.0209 }, { 508, 0.0264 } };
	const chem::optics::Spectrum &lean = *chem::optics::emitter("flame_cone"), &rich = *chem::optics::emitter("flame_cone_rich");
	const double toward = ff::c2_ch(1.22) / ff::c2_ch(1.5);
	const auto energy = [&](int nm) {
		const size_t i = static_cast<size_t>(nm - 380);
		return (lean[i] + (rich[i] - lean[i]) * toward) * chem::optics::d65()[i];
	};
	const auto over = [&](int first, int last) {
		double sum = 0.0;
		for (int nm = first; nm <= last; ++nm) {
			sum += energy(nm);
		}
		return sum;
	};
	double worst = 0.0, square = 0.0;
	for (const auto [nm, measured] : nori) {
		const double off = energy(nm) / over(418, 442) - measured;
		worst = std::max(worst, std::abs(off));
		square += off * off;
	}
	const double rms = std::sqrt(square / static_cast<double>(std::size(nori)));
	MESSAGE("off Nori's by " << worst / 0.1062 << " of its peak at most, " << rms / 0.1062 << " rms; 500 to 518 nm " << over(500, 518) / over(418, 442) << " of its 418 to 442 (his 0.484)");
	CHECK(rms < 0.05 * 0.1062);
	CHECK(over(500, 518) / over(418, 442) == doctest::Approx(0.484).epsilon(0.15));
	// Kojima et al.'s ratio is photons': the rich emitter's C2* bands over its CH*'s are its greatest as energy
	double c2 = 0.0, ch = 0.0;
	for (int nm = 500; nm <= 518; ++nm) {
		c2 += (rich[static_cast<size_t>(nm - 380)] - lean[static_cast<size_t>(nm - 380)]) * chem::optics::d65()[static_cast<size_t>(nm - 380)];
	}
	const chem::optics::Spectrum &co2 = *chem::optics::emitter("flame_mantle");
	double cone = 0.0, continuum = 0.0, cone_red = 0.0, co2_red = 0.0; // (the continuum's share read past 600 nm, where CH* is none)
	for (int nm = 418; nm <= 442; ++nm) {
		cone += lean[static_cast<size_t>(nm - 380)] * chem::optics::d65()[static_cast<size_t>(nm - 380)];
		continuum += co2[static_cast<size_t>(nm - 380)] * chem::optics::d65()[static_cast<size_t>(nm - 380)];
	}
	for (int nm = 600; nm <= 640; ++nm) {
		cone_red += lean[static_cast<size_t>(nm - 380)] * chem::optics::d65()[static_cast<size_t>(nm - 380)];
		co2_red += co2[static_cast<size_t>(nm - 380)] * chem::optics::d65()[static_cast<size_t>(nm - 380)];
	}
	ch = cone - continuum * cone_red / co2_red;
	CHECK(c2 / ch == doctest::Approx(ff::c2_ch(1.5) * 431.0 / 513.0).epsilon(0.02));
	CHECK(ff::c2_ch(1.2) == doctest::Approx(0.613));
}

TEST_CASE("flame: its cone turns from blue to green as its air is closed, smoothly, its light as bright at every mixture, and its metals as bright as they were (Stage 498)") {
	const auto xy = [](const ff::Look &look, const ff::Blend &b, ff::Channel c) {
		const size_t k = static_cast<size_t>(c);
		const chem::optics::Spectrum &from = *chem::optics::emitter(look.emitter[k]), &to = *chem::optics::emitter(b.to[k]);
		std::array<double, 3> sum{};
		for (size_t i = 0; i < from.size(); ++i) {
			const double e = (from[i] + (to[i] - from[i]) * b.toward[k]) * chem::optics::d65()[i] * b.light[k];
			sum[0] += e * chem::optics::xbar()[i];
			sum[1] += e * chem::optics::ybar()[i];
			sum[2] += e * chem::optics::zbar()[i];
		}
		const double all = sum[0] + sum[1] + sum[2];
		return std::array<double, 3>{ sum[0] / all, sum[1] / all, sum[1] };
	};
	const ff::Look &bunsen = ff::look("bunsen");
	const auto open = xy(bunsen, ff::blend("bunsen", 1.0), ff::INNER), closing = xy(bunsen, ff::blend("bunsen", 0.75), ff::INNER);
	MESSAGE("the cone wide open " << open[0] << ", " << open[1] << "; at 0.75 " << closing[0] << ", " << closing[1]);
	CHECK(closing[1] > open[1] + 0.02); // greener
	for (const ff::Channel c : { ff::INNER, ff::MANTLE }) {
		auto before = xy(bunsen, ff::blend("bunsen", 0.0), c);
		const double bright = before[2];
		for (int i = 1; i <= 400; ++i) {
			const auto now = xy(bunsen, ff::blend("bunsen", i / 400.0), c);
			CHECK(std::hypot(now[0] - before[0], now[1] - before[1]) < 0.003);
			CHECK(now[2] == doctest::Approx(bright).epsilon(1e-9));
			before = now;
		}
	}
	// a flame's metals glow in its mantle, by its light: the mantle's emitters at the luminance the one before them had
	// (Stage 313's, 0.002 + 0.012 at 431 nm, 14 wide, + 0.01 at 450, 140 wide)
	double was = 0.0;
	for (size_t i = 0; i < 401; ++i) {
		const double nm = 380.0 + static_cast<double>(i), a = (nm - 431.0) / 14.0, b = (nm - 450.0) / 140.0;
		was += (0.002 + 0.012 * std::exp(-a * a) + 0.01 * std::exp(-b * b)) * chem::optics::ybar()[i] * chem::optics::d65()[i];
	}
	CHECK(luminance("flame_diffusion") == doctest::Approx(was).epsilon(0.001));
	CHECK(luminance("flame_mantle") == doctest::Approx(was).epsilon(0.001));
	CHECK(ff::blend("spirit", 1.0).toward == std::array<double, ff::CHANNELS>{}); // a wick's flame, a diffusion flame
}

TEST_CASE("flame: its box asked for alone is its field's, to the bit: every burner, under, on and past its ladder, free and under what stands over it (Stage 559)") {
	namespace ff = lab::flame_field;
	int kinds = 0, floored = 0; // (Stage 648: under what stands over it on the bench, a gauze or a crucible)
	for (const char *name : { "spirit", "bunsen" }) {
		const ff::Kind *k = ff::kind(name);
		if (k == nullptr || k->rungs.empty()) {
			continue;
		}
		++kinds;
		const double most = k->rungs.back().param;
		for (const double of : { 0.0, 0.03, 0.21, 0.5, 0.777, 1.0, 1.4 }) {
			for (const double gap : { 0.0, 0.004, 0.02, 0.047, k->bench_gap_m, 0.07, 0.11, 0.6 }) {
				for (const int over : { ff::GAUZE, ff::CRUCIBLE }) {
					const ff::Field f = ff::at(*k, of * most, gap, over);
					const ff::Box b = ff::box_at(*k, of * most, gap, over);
					CHECK(b.half_width_m == f.half_width_m);
					CHECK(b.height_m == f.height_m);
					const ff::Box free = ff::box_at(*k, of * most, 0.0);
					floored += b.half_width_m != free.half_width_m || b.height_m != free.height_m ? 1 : 0;
					for (const double air : { 0.0, 0.1, 0.35, 0.8, 1.0 }) { // (its gas and its air apart, Stage 523)
						const ff::Point p(of * most, air);
						const ff::Field g = ff::at(*k, p, gap, over);
						const ff::Box c = ff::box_at(*k, p, gap, over);
						CHECK(c.half_width_m == g.half_width_m);
						CHECK(c.height_m == g.height_m);
					}
				}
			}
		}
	}
	CHECK(kinds >= 1);
	CHECK(floored > 0);
}
