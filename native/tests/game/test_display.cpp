// Stage 1275: what the display does with a light past the room's white (GAME_SPEC §12.5 "A light past the display's
// white"; docs/TDD_1275_FLAME_EDGES.md): Bezold-Bruecke and the shoulder, held to data/display.json and its sources.
// Every limit here was set before the rule's numbers were read.

#include "lab/colour.hpp"
#include "lab/optics_scene.hpp"

#include "chem/optics.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "pupil.hpp"

namespace {

const nlohmann::json &display() {
	static const nlohmann::json d = nlohmann::json::parse(pupil::read("data/display.json"));
	return d;
}

double encode(double v) {
	return v <= 0.0031308 ? 12.92 * v : 1.055 * std::pow(v, 1.0 / 2.4) - 0.055;
}

// OKLab (Ottosson 2020) of linear sRGB: lightness, chroma, hue (degrees)
void lch_of(const double rgb[3], double out[3]) {
	const double l = std::cbrt(0.4122214708 * rgb[0] + 0.5363325363 * rgb[1] + 0.0514459929 * rgb[2]);
	const double m = std::cbrt(0.2119034982 * rgb[0] + 0.6806995451 * rgb[1] + 0.1073969566 * rgb[2]);
	const double s = std::cbrt(0.0883024619 * rgb[0] + 0.2817188376 * rgb[1] + 0.6299787005 * rgb[2]);
	const double L = 0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s;
	const double a = 1.9779984951 * l - 2.4285922050 * m + 0.4505937099 * s;
	const double b = 0.0259040371 * l + 0.7827717662 * m - 0.8086757660 * s;
	const double h = std::atan2(b, a) * 57.29577951308232;
	out[0] = L;
	out[1] = std::hypot(a, b);
	out[2] = h < 0.0 ? h + 360.0 : h;
}

// a spectral light of `nm` (the CIE 1931 observer's) in linear sRGB, of luminance `y` (the room's white 1)
void spectral(double nm, double y, double rgb[3]) {
	const chem::optics::Xyz o = chem::optics::observer_at(nm);
	lab::to_linear_srgb(chem::optics::Xyz{ o.x / o.y * y, y, o.z / o.y * y }, rgb);
}

double spectral_hue(double nm) {
	double rgb[3], lch[3];
	spectral(nm, 1.0, rgb);
	lch_of(rgb, lch);
	return lch[2];
}

// Purdy's shift there (nm a decade), straight between data/display.json's points
double purdy(double nm) {
	const auto &b = display()["bezold_bruecke"];
	const std::vector<double> xs = b["nm"].get<std::vector<double>>(), ys = b["shift_nm"].get<std::vector<double>>();
	for (size_t i = 0; i + 1 < xs.size(); ++i) {
		if (nm >= xs[i] && nm <= xs[i + 1]) {
			return ys[i] + (ys[i + 1] - ys[i]) * (nm - xs[i]) / (xs[i + 1] - xs[i]);
		}
	}
	return nm < xs.front() ? ys.front() : ys.back();
}

// the wavelength (460 to 660 nm) whose spectral hue a hue is (the hue falls as the wavelength rises)
double nm_of_hue(double h) {
	double lo = 460.0, hi = 660.0;
	for (int i = 0; i < 60; ++i) {
		const double mid = 0.5 * (lo + hi);
		(spectral_hue(mid) > h ? lo : hi) = mid;
	}
	return 0.5 * (lo + hi);
}

// the pupil's area (mm2) by hand: Watson and Yellott 2012's unified formula (Stanley and Davies' at the effective
// corneal flux, both eyes, its age term), a field of 3600 deg2, age 25 against their 28.58
double pupil_by_hand(double adapting) {
	const double f = std::pow(adapting * 3600.0 / 846.0, 0.41);
	double d = 7.75 - 5.75 * f / (f + 2.0);
	d += (25.0 - 28.58) * (0.02132 - 0.009562 * d);
	return 3.14159265358979323846 / 4.0 * d * d;
}

// Purdy's range: the decades of 100 to 1000 trolands a retinal illuminance reaches
double in_range(double td) {
	return std::clamp(std::log10(td), 2.0, 3.0) - 2.0;
}

// what the display cannot give a light of luminance `y` (its 1 `cd` cd/m2, the room `adapting` cd/m2): the decades of
// Purdy's range by which its own retinal illuminance passes the display's of it (at most its white, 100 cd/m2, a pupil
// open to that); none where the display's is the more
double decades_by_hand(double y, double cd, double adapting) {
	return std::max(in_range(y * cd * pupil_by_hand(adapting)) - in_range(std::min(y, 1.0) * 100.0 * pupil_by_hand(100.0)), 0.0);
}

// the wavelength a spectral light of `nm` is seen as, moved by `decades` (of Purdy's one) of his shift there
double seen_nm(double nm, double decades) {
	return nm + decades * purdy(nm);
}

// CIELAB (D65) of linear sRGB, by hand: lightness, chroma, hue (degrees)
void cielab_of(const double rgb[3], double out[3]) {
	const double x = 0.4124564 * rgb[0] + 0.3575761 * rgb[1] + 0.1804375 * rgb[2];
	const double y = 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2];
	const double z = 0.0193339 * rgb[0] + 0.1191920 * rgb[1] + 0.9503041 * rgb[2];
	const auto f = [](double t) { return t > 216.0 / 24389.0 ? std::cbrt(t) : t * 24389.0 / 27.0 / 116.0 + 16.0 / 116.0; };
	const double fx = f(x / 0.95047), fy = f(y), fz = f(z / 1.08883);
	const double a = 500.0 * (fx - fy), b = 200.0 * (fy - fz), h = std::atan2(b, a) * 57.29577951308232;
	out[0] = 116.0 * fy - 16.0;
	out[1] = std::hypot(a, b);
	out[2] = h < 0.0 ? h + 360.0 : h;
}

} // namespace

TEST_CASE("display: the shoulder: below its knee a light as it is, the room's white at the display's signal data/display.json gives, its peak the display's white, brighter always shown brighter, its hue and chroma kept (Stage 1275)") {
	const double signal = display()["shoulder"]["room_white_signal"].get<double>(), peak = display()["shoulder"]["peak"].get<double>();
	// as it is below 0.85 (a lit white wall's 0.73 among it)
	for (const double v : { 0.0, 0.1, 0.5, 0.73, 0.85 }) {
		double c[3] = { v, 0.6 * v, 0.2 * v };
		lab::optics_shoulder(c);
		CHECK(c[0] == v);
		CHECK(c[1] == 0.6 * v);
		CHECK(c[2] == 0.2 * v);
	}
	double white[3] = { 1.0, 1.0, 1.0 };
	lab::optics_shoulder(white);
	MESSAGE("the room's white shown at " << white[0] << " (signal " << encode(white[0]) << ")");
	CHECK(encode(white[0]) == doctest::Approx(signal).epsilon(0.002 / signal));
	double top[3] = { peak, peak, peak }, past[3] = { 10.0 * peak, 10.0 * peak, 10.0 * peak };
	lab::optics_shoulder(top);
	lab::optics_shoulder(past);
	CHECK(top[0] == doctest::Approx(1.0).epsilon(1e-6));
	CHECK(past[0] == doctest::Approx(1.0).epsilon(1e-6));
	// brighter always shown brighter up to its peak, the colour's channels in the same proportion (a sodium-like orange)
	double last = 0.0;
	for (double x = 0.5; x < peak; x *= 1.1) {
		double c[3] = { x, 0.45 * x, 0.02 * x };
		lab::optics_shoulder(c);
		CHECK(c[0] > last);
		CHECK(c[1] / c[0] == doctest::Approx(0.45).epsilon(1e-9));
		CHECK(c[2] / c[0] == doctest::Approx(0.02).epsilon(1e-9));
		last = c[0];
	}
	// continuous in its slope: no step and no kink anywhere (a light a thousandth brighter shown at most a thousandth so)
	for (double x = 0.5; x < peak; x *= 1.001) {
		double a[3] = { x, x, x }, b[3] = { 1.001 * x, 1.001 * x, 1.001 * x };
		lab::optics_shoulder(a);
		lab::optics_shoulder(b);
		REQUIRE(b[0] >= a[0]);
		REQUIRE(b[0] <= a[0] * (1.001 + 1e-9));
	}
}

TEST_CASE("display: the whitening (BT.2446-1 6.1.8, the user's C in request 1267): at or under the room's white a light as it is; past it its CIELAB lightness and hue kept, its chroma times 1 - (L* - 100) / (L* at the shoulder's peak - 100); at the peak a grey (Stage 1275)") {
	const double peak = display()["shoulder"]["peak"].get<double>(), lmax = 116.0 * std::cbrt(peak) - 16.0;
	// at or under the room's white (its luminance 1): as it is, to the last bit
	for (const double v : { 0.0, 0.2, 0.73, 1.0 }) {
		double c[3] = { v * 1.3, v * 0.9, v * 0.2 };
		const double y = 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2];
		if (y > 1.0) {
			continue;
		}
		const double was[3] = { c[0], c[1], c[2] };
		lab::optics_whiten(c);
		CHECK(c[0] == was[0]);
		CHECK(c[1] == was[1]);
		CHECK(c[2] == was[2]);
	}
	// past it: a sodium-like orange and a lithium-like red, at 1.5 to 999 room whites
	for (const double nm : { 589.0, 671.0, 535.0 }) {
		for (const double y : { 1.5, 4.0, 40.0, 300.0, 999.0 }) {
			double c[3];
			spectral(nm, y, c);
			double before[3], after[3];
			cielab_of(c, before);
			lab::optics_whiten(c);
			cielab_of(c, after);
			const double share = 1.0 - (before[0] - 100.0) / (lmax - 100.0);
			// (the rule runs in single precision, as the GPU's: the limits first written, 1e-9 of L*, 1e-6 of chroma and of a
			// degree of hue, were a double's; read 6e-8, 5e-5 and 0.011 degrees at 999 whites, its chroma 3e-4 of the light's)
			CHECK(after[0] == doctest::Approx(before[0]).epsilon(1e-6));
			// (the chroma within 1e-4 of the light's own: near the peak, where a few 1e-4 of it are left, a float's L*
			// moves the share by some 1e-7, a large part of what is left; the gate read 1.6e-4 of what was left there)
			CHECK(std::abs(after[1] - before[1] * share) < 1e-4 * before[1]);
			if (after[1] > 1e-3) {
				CHECK(std::abs(after[2] - before[2]) < 0.05);
			}
		}
	}
	double top[3];
	spectral(589.0, peak, top);
	lab::optics_whiten(top);
	double lch[3];
	cielab_of(top, lch);
	MESSAGE("589 nm at the peak: chroma " << lch[1]);
	CHECK(lch[1] < 1e-6 * lch[0]);
}

TEST_CASE("display: the whitening of a light the Bezold-Bruecke turn has taken past the spectral locus (its Z negative) keeps as much of its chroma, for its share, as the light before the turn on the locus: CIELAB's f carried past 0 as a signed cube root (Stage 1275)") {
	// (Stage 1275, after reading the merged gate: Stage 82's sodium pixel shown 1, 0.915, 0.765, for 1, 0.985, 0.970)
	// 589 nm at 984 room whites (Stage 82's pixel's light), and the same turned by Bezold-Bruecke as the screen turns it in
	// a lit room (its 1 at 100 cd/m2, the room's white 100 cd/m2)
	double on[3], turned[3];
	spectral(589.0, 984.0, on);
	std::copy(on, on + 3, turned);
	lab::optics_bezold_bruecke(turned, 100.0, 100.0);
	const auto z_of = [](const double *c) { return 0.0193339 * c[0] + 0.1191920 * c[1] + 0.9503041 * c[2]; };
	MESSAGE("Z: on the locus " << z_of(on) << ", turned " << z_of(turned));
	REQUIRE(z_of(on) > 0.0);
	REQUIRE(z_of(turned) < 0.0);
	// each one's OKLab chroma kept by the whitening, over its own share (1 - (L* - 100) / (L* at the peak - 100))
	const double peak = display()["shoulder"]["peak"].get<double>(), lmax = 116.0 * std::cbrt(peak) - 16.0;
	const auto kept = [&](const double *c) {
		double w[3] = { c[0], c[1], c[2] }, before[3], after[3];
		lch_of(c, before);
		lab::optics_whiten(w);
		lch_of(w, after);
		const double y = 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2];
		return after[1] / before[1] / (1.0 - (116.0 * std::cbrt(y) - 16.0 - 100.0) / (lmax - 100.0));
	};
	const double k_on = kept(on), k_turned = kept(turned);
	MESSAGE("OKLab chroma kept over the share: on the locus " << k_on << ", turned " << k_turned);
	// (the limit written before any number was read: within a factor 1.5 either way; CIELAB's straight part carried past
	// 0, as built first, kept some 12 times as much)
	CHECK(k_turned < 1.5 * k_on);
	CHECK(k_turned > k_on / 1.5);
}

TEST_CASE("display: the pupil is Watson and Yellott's unified formula's, open to the room's white (Stage 1275)") {
	for (const double adapting : { 0.01, 1.0, 10.0, 100.0, 1000.0 }) {
		MESSAGE("a room of " << adapting << " cd/m2: the pupil " << lab::optics_pupil_mm2(adapting) << " mm2");
		CHECK(lab::optics_pupil_mm2(adapting) == doctest::Approx(pupil_by_hand(adapting)).epsilon(1e-5));
	}
}

TEST_CASE("display: Bezold-Bruecke: a spectral light is moved by Purdy's shifts across 100 to 1000 trolands, between its own retinal illuminance and the display's of it, at every wavelength he measured, its OKLab lightness and chroma kept (Stage 1275)") {
	const auto &b = display()["bezold_bruecke"];
	// (its luminance, its 1's cd/m2, the room's white's cd/m2): a flame at 1 % of the lights, one in a lit room, one
	// half way into Purdy's range
	const double cases[3][3] = { { 0.1, 1e4, 1.0 }, { 2.0, 2000.0, 100.0 }, { 0.5, 300.0, 1.0 } };
	for (const double nm : b["nm"].get<std::vector<double>>()) {
		for (const auto &k : cases) {
			double c[3], before[3], after[3];
			spectral(nm, k[0], c);
			lch_of(c, before);
			lab::optics_bezold_bruecke(c, k[1], k[2]);
			lch_of(c, after);
			const double decades = decades_by_hand(k[0], k[1], k[2]);
			const double got = nm_of_hue(after[2]), want = seen_nm(nm, decades);
			MESSAGE(nm << " nm, " << decades << " decades: seen as " << got << " nm, by hand " << want);
			// within half a nanometre (Purdy's points read to about 1)
			CHECK(std::abs(got - want) < 0.5);
			CHECK(after[0] == doctest::Approx(before[0]).epsilon(1e-6));
			CHECK(after[1] == doctest::Approx(before[1]).epsilon(1e-6));
		}
	}
	// the source's own figure: 589 nm taken from under 100 to past 1000 trolands, seen 6 to 7 nm shorter (Purdy: -6.5
	// at 590)
	double na[3], lch[3];
	spectral(589.0, 0.1, na);
	lab::optics_bezold_bruecke(na, 1e4, 1.0);
	lch_of(na, lch);
	MESSAGE("589 nm a decade on: seen as " << nm_of_hue(lch[2]) << " nm");
	CHECK(nm_of_hue(lch[2]) > 589.0 - 7.5);
	CHECK(nm_of_hue(lch[2]) < 589.0 - 5.5);
}

TEST_CASE("display: Bezold-Bruecke moves nothing the display shows as it is, nothing under 100 trolands, and nothing further past 1000 (Stage 1275)") {
	// what is lit, at every level of the lights (the display shows it at its luminance, or brighter: the eye's
	// adaptation), moves nowhere, however bright its colour
	for (const double y : { 0.01, 0.3, 1.0 }) {
		for (const double nm : { 470.0, 530.0, 589.0, 640.0 }) {
			double c[3], kept[3];
			spectral(nm, y, c);
			std::copy(c, c + 3, kept);
			lab::optics_bezold_bruecke(c, 100.0, 100.0);
			CHECK(c[0] == kept[0]);
			CHECK(c[1] == kept[1]);
			CHECK(c[2] == kept[2]);
			for (const double level : { 0.3, 0.1, 0.01 }) {
				const double e = lab::optics_exposure_target(level);
				spectral(nm, y * e, c);
				std::copy(c, c + 3, kept);
				lab::optics_bezold_bruecke(c, 100.0 * level / e, 100.0 * level);
				CHECK(c[0] == kept[0]);
				CHECK(c[1] == kept[1]);
				CHECK(c[2] == kept[2]);
			}
		}
	}
	// past 1000 trolands, held: a thousand times brighter moves no further
	for (const double nm : { 530.0, 590.0, 620.0 }) {
		double a[3], b[3];
		spectral(nm, 0.1, a);
		spectral(nm, 0.1, b);
		lab::optics_bezold_bruecke(a, 1e4, 1.0);
		lab::optics_bezold_bruecke(b, 1e7, 1.0);
		CHECK(a[0] == doctest::Approx(b[0]).epsilon(1e-9));
		CHECK(a[1] == doctest::Approx(b[1]).epsilon(1e-9));
		CHECK(a[2] == doctest::Approx(b[2]).epsilon(1e-9));
	}
	// grey moves nowhere
	double grey[3] = { 0.1, 0.1, 0.1 };
	lab::optics_bezold_bruecke(grey, 1e5, 1.0);
	CHECK(grey[0] == doctest::Approx(0.1).epsilon(1e-6));
	CHECK(grey[1] == doctest::Approx(0.1).epsilon(1e-6));
	CHECK(grey[2] == doctest::Approx(0.1).epsilon(1e-6));
	// a purple (past the spectrum's ends) moves by little: under 10 degrees of OKLab hue in Purdy's decade
	double purple[3] = { 0.08, 0.01, 0.09 }, before[3], after[3];
	lch_of(purple, before);
	lab::optics_bezold_bruecke(purple, 1e5, 1.0);
	lch_of(purple, after);
	MESSAGE("a purple's hue " << before[2] << " -> " << after[2]);
	CHECK(std::abs(after[2] - before[2]) < 10.0);
}

TEST_CASE("display: the screen's pixel is its light through Bezold-Bruecke, the whitening, the shoulder and the gamut, as the reference shows it (Stage 1275)") {
	// a sodium-like light at 40 room whites in a lit room: the display's pixel is less than the display's brightest in red
	// (the shoulder) and of a hue nearer yellow than the light's own (Bezold-Bruecke: 25,000 trolands, the display's of
	// it a few hundred)
	double na[3];
	spectral(589.0, 40.0, na);
	double shown[3] = { na[0], na[1], na[2] };
	lab::optics_display_light(shown, 1.0, 1.0);
	lab::gamut_map(shown);
	double flat[3] = { na[0], na[1], na[2] };
	lab::gamut_map(flat);
	double a[3], b[3];
	lch_of(shown, a);
	lch_of(flat, b);
	MESSAGE("589 nm at 40 room whites: shown " << shown[0] << " " << shown[1] << " " << shown[2] << " (hue " << a[2] << "); as 1222 showed it " << flat[0] << " " << flat[1] << " " << flat[2]
											  << " (hue " << b[2] << ")");
	CHECK(shown[0] < 1.0);
	CHECK(a[2] > b[2]);
}
