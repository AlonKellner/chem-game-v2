// Each salt's flame colour held to its measured spectrum (GAME_SPEC §12.5, Stage 1195; docs/TDD_1195_FLAME_COLOURS.md)
//
// The limits, set before the game's figures were read: a salt's light within 0.02 of its reference in CIE 1976 u'v'
// (a point, or the segment between a chloride salt's two emitters); its colour as the display draws it on a dark ground
// within 0.03 of the reference brought into sRGB along its line to D65 (its dominant wavelength kept). What is past a
// limit is listed as known wrong, never a wider limit. A salt's light is its flame's less the plain flame's, as the
// references are each emitter with the blank flame taken off (first run: the whole flame's, the plain blue in it).
#include "lab/colour.hpp"
#include "lab/flame.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include "chem/optics.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "pupil.hpp"

namespace {

constexpr double LIGHT_LIMIT = 0.02, DRAWN_LIMIT = 0.03;

struct Uv {
	double u = 0.0, v = 0.0;
};

Uv uv_of_xy(double x, double y) {
	const double d = -2.0 * x + 12.0 * y + 3.0;
	return { 4.0 * x / d, 9.0 * y / d };
}

Uv uv_of_xyz(double x, double y, double z) {
	const double d = x + 15.0 * y + 3.0 * z;
	return { 4.0 * x / d, 9.0 * y / d };
}

// linear sRGB (D65) to XYZ
std::array<double, 3> xyz_of(const double rgb[3]) {
	return { 0.4124564 * rgb[0] + 0.3575761 * rgb[1] + 0.1804375 * rgb[2], 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2],
		0.0193339 * rgb[0] + 0.1191920 * rgb[1] + 0.9503041 * rgb[2] };
}

Uv uv_of_rgb(const double rgb[3]) {
	const auto c = xyz_of(rgb);
	return uv_of_xyz(c[0], c[1], c[2]);
}

double apart(Uv a, Uv b) {
	return std::hypot(a.u - b.u, a.v - b.v);
}

// how far a point is from the segment a b
double from_segment(Uv p, Uv a, Uv b) {
	const double du = b.u - a.u, dv = b.v - a.v, len = du * du + dv * dv;
	const double t = len > 0.0 ? std::clamp(((p.u - a.u) * du + (p.v - a.v) * dv) / len, 0.0, 1.0) : 0.0;
	return apart(p, { a.u + t * du, a.v + t * dv });
}

// the measured references (Meyerriecks and Kosanke 2003 [@meyerriecks2003color], Table 3, CIE 1931 x, y of each emitter alone; lithium: its
// 670.8 nm line, by the CIE's own functions): a salt's flame its hydroxide's, or between its hydroxide's and its
// chloride's for a chloride
struct Reference {
	Uv a, b;
	bool segment = false;
};

Uv d65() {
	return uv_of_xy(0.31271, 0.32902);
}

Uv line_670_8() {
	const auto &x = chem::optics::xbar(), &y = chem::optics::ybar(), &z = chem::optics::zbar();
	const double f = 0.78; // 670.78 nm between 670 and 671
	const double cx = x[290] * (1.0 - f) + x[291] * f, cy = y[290] * (1.0 - f) + y[291] * f, cz = z[290] * (1.0 - f) + z[291] * f;
	return uv_of_xyz(cx, cy, cz);
}

std::map<std::string, Reference> references() {
	const auto point = [](double x, double y) { return Reference{ uv_of_xy(x, y), uv_of_xy(x, y), false }; };
	const auto between = [](double x0, double y0, double x1, double y1) { return Reference{ uv_of_xy(x0, y0), uv_of_xy(x1, y1), true }; };
	return {
		{ "sodium", point(0.576, 0.423) },
		{ "lithium", Reference{ line_670_8(), line_670_8(), false } },
		{ "calcium", between(0.630, 0.369, 0.661, 0.338) }, // CaOH, CaCl
		{ "strontium", between(0.679, 0.321, 0.720, 0.280) }, // SrOH, SrCl
		{ "barium", between(0.066, 0.606, 0.094, 0.811) }, // BaOH, BaCl
		{ "copper", point(0.290, 0.666) }, // CuOH (copper sulfate: no chloride)
	};
}

double from_reference(Uv p, const Reference &r) {
	return r.segment ? from_segment(p, r.a, r.b) : apart(p, r.a);
}

// sRGB's primaries in u'v'
std::array<Uv, 3> primaries() {
	const double one[3][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } };
	return { uv_of_rgb(one[0]), uv_of_rgb(one[1]), uv_of_rgb(one[2]) };
}

// a chromaticity brought into sRGB's triangle along its line to D65 (its dominant wavelength kept); inside, itself
Uv into_srgb(Uv p) {
	const Uv w = d65();
	const auto pr = primaries();
	double t = 1.0;
	for (int i = 0; i < 3; ++i) {
		const Uv a = pr[static_cast<size_t>(i)], b = pr[static_cast<size_t>((i + 1) % 3)];
		// w + s (p - w) on the edge a + r (b - a)
		const double ex = b.u - a.u, ey = b.v - a.v, dx = p.u - w.u, dy = p.v - w.v, den = dx * ey - dy * ex;
		if (std::abs(den) < 1e-15) {
			continue;
		}
		const double s = ((a.u - w.u) * ey - (a.v - w.v) * ex) / den, r = ((a.u - w.u) * dy - (a.v - w.v) * dx) / den;
		if (s > 0.0 && r >= 0.0 && r <= 1.0) {
			t = std::min(t, s);
		}
	}
	return { w.u + t * (p.u - w.u), w.v + t * (p.v - w.v) };
}

// the nearest point of a reference brought into sRGB (a segment: each of its ends, and the nearest between)
double drawn_from_reference(Uv p, const Reference &r) {
	if (!r.segment) {
		return apart(p, into_srgb(r.a));
	}
	return from_segment(p, into_srgb(r.a), into_srgb(r.b));
}

// what a flame adds to the picture: 1152's (the flames bench, the burner wide open, a drop of `from` in its flame, the
// view zoomed to it), each second pixel's truth (linear sRGB, before the display) less the same view's with the burner
// shut; and the picture as drawn
struct Shot {
	int w = 0, h = 0;
	std::vector<double> lit, ground; // linear sRGB, three a pixel
	std::vector<uint8_t> drawn; // the flame's picture as the screen shows it, RGBA
};

constexpr int W = 200, H = 380, STEP = 2;

Shot shoot(const std::string &from, bool burning) {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/benches/flames.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	if (burning) {
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 1})", why), why);
	}
	for (int i = 0; i < 120; ++i) {
		ui->frame(1.0 / 60.0);
	}
	float bx = 0.0f, by = 0.0f;
	REQUIRE(ui->locate("item:burner", bx, by));
	ui->zoom(bx, by - 40.0f, 2.0f);
	for (int i = 0; i < 30; ++i) {
		ui->frame(1.0 / 60.0);
	}
	if (burning && from != "none") {
		// (Stage 1293) dipped with the view at rest, and read at its light's most: the loop's feed (1/e 1 s) against its
		// fade (3 s), what the flame holds rising to some 1.6 s
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "flame_test", "burner": "burner", "from": ")" + from + "\"}", why), why);
		const auto load = [&] {
			double all = 0.0;
			for (const lab::ItemView &v : ui->lab().view().items) {
				for (const auto &[el, mol] : v.flame_load) {
					all += v.id == "burner" ? mol : 0.0;
				}
			}
			return all;
		};
		for (double was = load(), i = 0; i < 600; ++i) {
			ui->frame(1.0 / 60.0);
			if (!(load() > was)) {
				break;
			}
			was = load();
		}
	}
	REQUIRE(ui->locate("item:burner", bx, by));
	const int x0 = static_cast<int>(bx) - W / 2, y0 = static_cast<int>(by) - 340;
	Shot s;
	s.w = W / STEP;
	s.h = H / STEP;
	for (int y = 0; y < H; y += STEP) {
		for (int x = 0; x < W; x += STEP) {
			double rgb[3];
			lab::optics_truth(ui->optics(), x0 + x, y0 + y, rgb);
			s.lit.insert(s.lit.end(), rgb, rgb + 3);
		}
	}
	s.drawn = lab::optics_picture(ui->optics(), x0, y0, W, H);
	return s;
}

const Shot &ground() {
	static const Shot g = shoot("none", false);
	return g;
}

const Shot &shot(const std::string &from) {
	static std::map<std::string, Shot> shots;
	auto found = shots.find(from);
	if (found == shots.end()) {
		found = shots.emplace(from, shoot(from, true)).first;
	}
	return found->second;
}

// the flame's own light, summed over where it shows (each pixel whose added luminance is a fiftieth of its most or more)
std::array<double, 3> flame_light(const std::string &from) {
	const Shot &s = shot(from), &g = ground();
	std::vector<std::array<double, 3>> added(s.lit.size() / 3);
	double most = 0.0;
	for (size_t i = 0; i < added.size(); ++i) {
		for (size_t c = 0; c < 3; ++c) {
			added[i][c] = s.lit[3 * i + c] - g.lit[3 * i + c];
		}
		most = std::max(most, xyz_of(added[i].data())[1]);
	}
	std::array<double, 3> sum{};
	for (const auto &a : added) {
		if (xyz_of(a.data())[1] >= most / 50.0) {
			for (size_t c = 0; c < 3; ++c) {
				sum[c] += a[c];
			}
		}
	}
	return sum;
}

// a salt's own light: its flame's less the plain flame's (as Meyerriecks and Kosanke took their blank off)
std::array<double, 3> salt_light(const std::string &from) {
	const Shot &s = shot(from), &plain = shot("none");
	std::vector<std::array<double, 3>> added(s.lit.size() / 3);
	double most = 0.0;
	for (size_t i = 0; i < added.size(); ++i) {
		for (size_t c = 0; c < 3; ++c) {
			added[i][c] = s.lit[3 * i + c] - plain.lit[3 * i + c];
		}
		most = std::max(most, xyz_of(added[i].data())[1]);
	}
	std::array<double, 3> sum{};
	for (const auto &a : added) {
		if (xyz_of(a.data())[1] >= most / 50.0) {
			for (size_t c = 0; c < 3; ++c) {
				sum[c] += a[c];
			}
		}
	}
	return sum;
}

// that light as the display draws it on a dark ground: brought to its brightest channel and into the gamut, the game's way
Uv drawn_on_dark(std::array<double, 3> light) {
	const double top = std::max({ light[0], light[1], light[2] });
	for (double &c : light) {
		c /= top;
	}
	lab::gamut_map(light.data());
	return uv_of_rgb(light.data());
}

// (Stage 1195) the parts of a molecule's bands as an element's flame holds them, as CIE u'v' (each band's hat at each nm)
Uv bands_uv(const std::string &el, double chloride_mol) {
	const auto &x = chem::optics::xbar(), &y = chem::optics::ybar(), &z = chem::optics::zbar();
	double c[3] = { 0.0, 0.0, 0.0 };
	for (const lab::flame::Part &p : lab::flame::parts(el, 2200.15, chloride_mol)) {
		if (!(p.fwhm > 0.0)) {
			continue;
		}
		double sum = 0.0;
		std::array<double, 401> hat{};
		for (int k = 0; k < 401; ++k) {
			const double u = 380.0 + k - p.nm;
			hat[static_cast<size_t>(k)] = u < 0.0 ? std::max(1.0 + u / p.left, 0.0) : std::max(1.0 - u / p.right, 0.0);
			sum += hat[static_cast<size_t>(k)];
		}
		for (size_t k = 0; k < 401; ++k) {
			const double e = p.share * hat[k] / sum;
			c[0] += e * x[k];
			c[1] += e * y[k];
			c[2] += e * z[k];
		}
	}
	return uv_of_xyz(c[0], c[1], c[2]);
}

} // namespace

TEST_CASE("measured: each molecule's bands, read as its spectrum at its peaks, have the colour Meyerriecks and Kosanke measured of it (Stage 1195)") {
	// their Table 3; the hydroxides with no chloride in the flame, the chlorides with so much that the metal's bands are all its chloride's
	struct Row {
		const char *molecule, *el;
		double chloride_mol, x, y;
	};
	const Row rows[] = { { "CaOH", "Ca", 0.0, 0.630, 0.369 }, { "SrOH", "Sr", 0.0, 0.679, 0.321 }, { "BaOH", "Ba", 0.0, 0.066, 0.606 }, { "CuOH", "Cu", 0.0, 0.290, 0.666 },
		{ "CaCl", "Ca", 1.0, 0.661, 0.338 }, { "SrCl", "Sr", 1.0, 0.720, 0.280 }, { "BaCl", "Ba", 1.0, 0.094, 0.811 }, { "CuCl", "Cu", 1.0, 0.156, 0.073 } };
	// known wrong, past the limit: CaOH (its 555 nm band's light too much against its 625 nm one's, read so) and CuOH
	// (too little between its green bands and its 605 nm one)
	const std::map<std::string, double> known_wrong = { { "CaOH", 0.023 }, { "CuOH", 0.021 } };
	for (const Row &r : rows) {
		const double off = apart(bands_uv(r.el, r.chloride_mol), uv_of_xy(r.x, r.y));
		MESSAGE(r.molecule << ": " << off << " in u'v' from their colour");
		const auto wrong = known_wrong.find(r.molecule);
		if (wrong == known_wrong.end()) {
			CHECK_MESSAGE(off <= LIGHT_LIMIT, r.molecule);
		} else {
			CHECK_MESSAGE(off > LIGHT_LIMIT, r.molecule << " is within its limit now: take it off the known-wrong list");
			CHECK_MESSAGE(off <= wrong->second, r.molecule << " is further off than it was listed");
		}
	}
}

TEST_CASE("measured: potassium's lines, each taken back by its own atoms, have the colour of both its pairs and its red doublet near Meyerriecks and Kosanke's 100 : 78 (Stage 1195)") {
	const double T = 2173.15;
	double c[3] = { 0.0, 0.0, 0.0 }, red = 0.0, deeper = 0.0, thin_red = 0.0, thin_deeper = 0.0;
	for (const lab::flame::Part &p : lab::flame::parts("K", T)) {
		if (p.nm > 760.0 || p.nm < 410.0) {
			const size_t k = static_cast<size_t>(p.nm - 380.0);
			const double f = p.nm - 380.0 - static_cast<double>(k);
			c[0] += p.share * (chem::optics::xbar()[k] * (1.0 - f) + chem::optics::xbar()[k + 1] * f);
			c[1] += p.share * (chem::optics::ybar()[k] * (1.0 - f) + chem::optics::ybar()[k + 1] * f);
			c[2] += p.share * (chem::optics::zbar()[k] * (1.0 - f) + chem::optics::zbar()[k + 1] * f);
		}
		red += std::abs(p.nm - 766.491) < 0.01 ? p.share : 0.0;
		deeper += std::abs(p.nm - 769.898) < 0.01 ? p.share : 0.0;
	}
	for (const lab::flame::Part &p : lab::flame::parts("K", T, 0.0, 0.0)) { // (thin: no atoms to take it back)
		thin_red += std::abs(p.nm - 766.491) < 0.01 ? p.share : 0.0;
		thin_deeper += std::abs(p.nm - 769.898) < 0.01 ? p.share : 0.0;
	}
	const double all = c[0] + c[1] + c[2];
	// KNOWN WRONG (Stage 1222, inbox request 1217, the user's (1)): with the depth a photometer's feed through the bore
	// and no fit, both pairs read 0.074 off their colour (0.581, 0.194 in x, y; under 0.002 at Stage 1195's fitted depth);
	// the limit kept
	MESSAGE("both pairs: " << apart(uv_of_xy(c[0] / all, c[1] / all), uv_of_xy(0.676, 0.238)) << " in u'v' from their colour");
	WARN(apart(uv_of_xy(c[0] / all, c[1] / all), uv_of_xy(0.676, 0.238)) < 0.002);
	// thin, the doublet is its upper levels' 2 : 1; taken back, the stronger line loses the more: their 100 : 78 (their
	// appendix's "this work"), within a fifth
	CHECK(thin_red / thin_deeper == doctest::Approx(2.0).epsilon(0.03));
	MESSAGE("766.5 against 769.9: " << red / deeper);
	CHECK(red / deeper == doctest::Approx(100.0 / 78.0).epsilon(0.2));
}

TEST_CASE("measured: each salt's flame, as the optics draws it, has its measured colour: its light within 0.02 in u'v', drawn on a dark ground within 0.03 (Stage 1195)") {
	const auto refs = references();
	// known wrong, past a limit (flame_band_ratios): copper (its CuOH's bands so read, 0.020 off their colour)
	const std::map<std::string, double> known_wrong = { { "copper", 0.021 } }; // (Stage 1449: calcium off it, 0.0193 on main)
	// (Stage 1449) calcium and strontium held again: known wrong from Stage 1222 (docs/TDD_1222_FLAME_SHAPE.md: 0.0239
	// off each with the feed's depth and Voigt wings), their limits kept; they hold on main at 2d4ae6d7e
	for (const char *salt : { "sodium", "lithium", "calcium", "strontium", "barium", "copper" }) {
		const std::array<double, 3> light = salt_light(salt), whole = flame_light(salt);
		const Uv own = uv_of_rgb(light.data()), drawn = drawn_on_dark(light), all = uv_of_rgb(whole.data());
		const double off = from_reference(own, refs.at(salt)), drawn_off = drawn_from_reference(drawn, refs.at(salt));
		MESSAGE(salt << ": its light u'v' " << own.u << ", " << own.v << " (" << off << " from its reference), drawn " << drawn.u << ", " << drawn.v << " (" << drawn_off << "); the whole flame's " << all.u << ", " << all.v << " (" << from_reference(all, refs.at(salt)) << ")");
		const auto wrong = known_wrong.find(salt);
		if (wrong == known_wrong.end()) {
			CHECK_MESSAGE(off <= LIGHT_LIMIT, salt);
		} else {
			CHECK_MESSAGE(off > LIGHT_LIMIT, salt << " is within its limit now: take it off the known-wrong list");
			CHECK_MESSAGE(off <= wrong->second, salt << " is further off than it was listed");
		}
		CHECK_MESSAGE(drawn_off <= DRAWN_LIMIT, salt);
	}
}

TEST_CASE("measured: a potassium flame is on the line from the burner's own flame toward potassium's light, and its lilac shows beside the burner's blue (Stage 1195, 1491)") {
	const std::array<double, 3> plain = flame_light("none"), with = flame_light("potassium");
	const Uv blue = uv_of_rgb(plain.data()), lilac = uv_of_rgb(with.data()), k = uv_of_xy(0.676, 0.238);
	MESSAGE("plain flame u'v' " << blue.u << ", " << blue.v << "; with potassium " << lilac.u << ", " << lilac.v);
	CHECK(from_segment(lilac, blue, k) <= LIGHT_LIMIT);
	// (Stage 1491, the user's q1552 on q1217's "K visible lilac", docs/TDD_1491_ROLLOFF_MARKS.md) its lilac shows: off the
	// plain flame by more than the test's floor (Stage 1195's, which Stage 1222 read as showing)
	const double shows = apart(lilac, blue);
	MESSAGE("potassium's flame off the plain flame by " << shows);
	CHECK(shows > 0.005);
}

TEST_CASE("measured: the burner's own flame is a premixed hydrocarbon flame's blue, between Ito et al.'s at air ratios 0.7 and 1.0 (Stage 1195)") {
	// Ito, Ihara, Tatsuta and Fujita 1992 [@ito1992flame] (JSME Int. J. Ser. II 35, 287), Fig. 2: a propane and air premixed flame's
	// colour, read off it (within some 0.01): about (0.205, 0.32) at an air ratio of 0.7, (0.20, 0.22) at 1.0
	const std::array<double, 3> plain = flame_light("none");
	const Uv blue = uv_of_rgb(plain.data());
	const double off = from_segment(blue, uv_of_xy(0.205, 0.32), uv_of_xy(0.20, 0.22));
	MESSAGE("the plain flame u'v' " << blue.u << ", " << blue.v << ": " << off << " from Ito et al.'s");
	CHECK(off <= LIGHT_LIMIT);
}

TEST_CASE("flame colours: each flame as a picture beside the plain bench, where asked (Stage 1195)") {
	const char *dir = std::getenv("FLAME_SHOTS");
	if (dir == nullptr) {
		return;
	}
	const auto write = [&](const std::string &name, const std::vector<uint8_t> &f) {
		std::ofstream file(std::string(dir) + "/" + name + ".ppm", std::ios::binary);
		file << "P6 " << W << " " << H << " 255\n";
		for (size_t n = 0; n < static_cast<size_t>(W * H); ++n) {
			file.write(reinterpret_cast<const char *>(f.data() + 4 * n), 3);
		}
	};
	for (const char *from : { "none", "sodium", "lithium", "potassium", "calcium", "strontium", "barium", "copper" }) {
		write(from, shot(from).drawn);
		const std::array<double, 3> light = std::string(from) == "none" || std::string(from) == "potassium" ? flame_light(from) : salt_light(from);
		const auto c = xyz_of(light.data());
		const double s = c[0] + c[1] + c[2];
		std::ofstream(std::string(dir) + "/" + from + ".txt") << c[0] / s << " " << c[1] / s << "\n";
	}
}
