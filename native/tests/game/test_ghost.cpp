// The user's ghost (Stage 77; docs/TDD_77_GHOST.md): salt poured by hand into the freezing point's ice bath, the bath
// stirred, its pile lowered slowly (a fraction of a pixel a frame at the room's whole view): the picture left the
// pile's old shape behind, a cone over the real one, and kept it once still. Its pixels' rays had moved as the pile's
// surface swept across them, yet the drift rule kept the corrections their old rays had found; settled, nothing asked
// for more. Held here: the play that showed it, the renderer's own frames over the bath, every pixel the truth's.
#include "lab/coat.hpp"
#include "lab/colour.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

double eye_between(const double a[3], const double b[3]) {
	const auto xyz = [](const double c[3]) {
		return chem::optics::Xyz{ 0.4124564 * c[0] + 0.3575761 * c[1] + 0.1804375 * c[2], 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2], 0.0193339 * c[0] + 0.1191920 * c[1] + 0.9503041 * c[2] };
	};
	return lab::eye_difference(lab::shown(xyz(a)), lab::shown(xyz(b)));
}

} // namespace

TEST_CASE("ghost: salt poured by hand into a bath stirred, its pile lowering slowly, leaves no shape of where it was (Stage 77)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/ghost.json"), play, why), why);
	std::unique_ptr<lab::OpticsFrames> frames;
	int x0 = 0, y0 = 0, w = 0, h = 0;
	for (int k = 0; k < 5000 && play.next(*ui); ++k) {
		ui->frame(1.0 / 120.0); // (a play's frames are a 120 Hz display's, as the host plays it)
		if (!frames && ui->experiment() == "freezing_point") {
			float bx = 0, by = 0;
			REQUIRE(reach::locate(*ui, "item:bath", bx, by));
			// the band of the bath its pile's cone moves through, whole pixels as the screen's (a sample, each pixel
			// with corners of its own, does not show it)
			x0 = static_cast<int>(bx) - 30;
			y0 = static_cast<int>(by) - 56;
			w = 60;
			h = 48;
			frames = std::make_unique<lab::OpticsFrames>(x0, y0, w, h, 16.0, 1, true);
		}
		if (frames) {
			frames->frame(ui->optics());
		}
		if (play.shot() == "ghost-4-paused-settled") {
			break; // paused, and settled 240 frames
		}
	}
	REQUIRE(frames);
	REQUIRE(play.mark() == "paused");
	const lab::OpticsScene &scene = ui->optics();
	int apart = 0, wx = 0, wy = 0;
	double worst = 0.0;
	for (int j = 0; j < h; ++j) {
		for (int i = 0; i < w; ++i) {
			const int x = x0 + i, y = y0 + j;
			if (lab::optics_cover(scene, x, y) < lab::OPTICS_PARITY_COVER) {
				continue; // (the wall beside its rounded corners: the host draws it from its table, as O4 leaves it)
			}
			double a[3], t[3];
			frames->colour(scene, x, y, a);
			lab::optics_area_truth(scene, x, y, 3, t);
			const double e = eye_between(a, t);
			apart += e > 8.0 ? 1 : 0;
			if (e > worst) {
				worst = e;
				wx = x;
				wy = y;
			}
		}
	}
	MESSAGE(apart << " of " << w * h << " pixels of the bath visibly apart from the truth; the worst " << worst << " at " << wx << "," << wy);
	CHECK(apart <= 2); // (a pixel or two at the glass's rim, its sub-pixel edge: as anywhere)
}

TEST_CASE("ghost: of five coats on a vessel's glass the one that shows least gives way, never what stands behind them; one that grows past the others changes nothing at once (Stage 683)") {
	const lab::glass::Vessel *g = lab::glass::find("beaker", 250.0);
	REQUIRE(g != nullptr);
	// a beaker of mercury, 100 px wide, its foot at 700 down the screen
	constexpr float X = 300.0f, WIDE = 100.0f, FOOT = 700.0f;
	const double px_cm = WIDE / (2.0 * g->widest());
	const float high = static_cast<float>(g->height * px_cm);
	lab::ItemView pot;
	pot.id = "pot";
	pot.kind = "vessel";
	pot.glassware = "beaker";
	pot.nominal_ml = 250;
	pot.volume_ml = g->capacity();
	pot.celsius = 20.0;
	pot.liquid_ml = pot.condensed_ml = 150.0;
	lab::SubstanceView mercury, glass;
	mercury.species = "mercury";
	mercury.phase = 'l';
	mercury.ml = 150.0;
	mercury.g = 150.0 * 13.534;
	mercury.mol = mercury.g / 200.59;
	glass.species = "glass";
	glass.phase = 's';
	glass.mol = 0.83;
	glass.g = 50.0;
	glass.wall = true;
	pot.contents = { mercury, glass };
	pot.wall_mm = 10.0 * g->wall;
	pot.floor_mm = 10.0 * g->floor;
	// five films on it, each `g_m2` of soot, alike all over
	const auto scene_of = [&](const std::array<double, 5> &g_m2, lab::OpticsScene &scene) {
		std::array<lab::OpticsPrint, 5> prints;
		lab::OpticsRoom room;
		room.w = room.h = 1000;
		room.bench = 0.7305;
		room.elsewhere = 0.02;
		lab::OpticsBody body;
		body.item = &pot;
		body.x = X;
		body.y = FOOT - high;
		body.w = WIDE;
		body.h = high;
		std::vector<lab::OpticsBody> bodies{ body };
		const std::vector<lab::walls::Ring> rings = lab::walls::rings_of(*g);
		for (size_t c = 0; c < prints.size(); ++c) {
			std::vector<lab::print::Coat> coats;
			for (size_t k = 0; k < rings.size(); ++k) {
				coats.push_back({ k, 0.0, true, false, 1.0, g_m2[c] * rings[k].outside_cm2 * 1e-4 });
			}
			lab::coat::Placed at;
			at.axis_x = X + 0.5 * WIDE;
			at.foot_y = FOOT;
			at.px_cm = px_cm;
			prints[c].own = true;
			prints[c].coat = lab::coat::block(lab::coat::of(*g, rings, coats, lab::coat::Kind::Film, 0, 0.0, 1.0, 0.0), at);
			lab::OpticsBody film;
			film.shape = lab::OpticsBody::Print;
			film.print = &prints[c];
			film.surface = c % 2 == 0 ? "soot_deposit" : "ice_deposit";
			film.x = X - 1.0f;
			film.y = FOOT - high - 1.0f;
			film.w = WIDE + 2.0f;
			film.h = high + 2.0f;
			film.id = 10 + static_cast<uint32_t>(c);
			bodies.push_back(film);
		}
		lab::optics_compose(scene, room, bodies);
		REQUIRE(lab::check_O1(scene) == "");
	};
	// the mercury and the glass over it; the growing coat the furthest of the five, then the nearest
	const std::array<std::array<int, 2>, 2> places{ { { 350, 690 }, { 350, 625 } } };
	const auto grown_past = [&](size_t grows, double from, double to, int steps, double &worst, double &leap) {
		std::array<std::array<double, 3>, 2> was{}, truth_was{};
		for (int k = 0; k <= steps; ++k) {
			const double grown = from * std::pow(to / from, static_cast<double>(k) / steps);
			std::array<double, 5> g_m2{ 9e-3, 4e-3, 1.4e-4, 1.4e-3, 6e-3 };
			g_m2[grows] = grown;
			lab::OpticsScene scene;
			scene_of(g_m2, scene);
			for (size_t p = 0; p < places.size(); ++p) {
				CAPTURE(grown);
				CAPTURE(p);
				const lab::OpticsRay ray = lab::optics_ray(scene, places[p][0] + 0.5, places[p][1] + 0.5, 550.0);
				CHECK(ray.bent == 1); // the beaker, whatever lies on it
				CHECK(ray.body[0] == 0);
				std::array<double, 3> now{}, truth{};
				lab::optics_truth(scene, places[p][0], places[p][1], now.data());
				lab::optics_area_truth(scene, places[p][0], places[p][1], 4, truth.data());
				worst = std::max(worst, eye_between(now.data(), truth.data()));
				for (size_t c = 0; c < 3 && k > 0; ++c) { // (in light, unrounded: the eye's metric reads the screen's 255 shades)
					leap = std::max(leap, std::abs((now[c] - was[p][c]) - (truth[c] - truth_was[p][c])));
				}
				was[p] = now;
				truth_was[p] = truth;
			}
		}
	};
	// what a renderer keeps from frame to frame of one that grew is what a new one draws of it grown: none stays given way
	{
		std::array<double, 5> g_m2{ 9e-3, 4e-3, 1.4e-4, 1.4e-3, 6e-3 };
		lab::OpticsFrames kept(340, 672, 12, 12, 16.0, 1, true), fresh(340, 672, 12, 12, 16.0, 1, true);
		lab::OpticsScene scene; // (one scene composed over and over, as the game's: what changed is said against it)
		for (int k = 0; k <= 60; ++k) {
			g_m2[4] = 1e-6 * std::pow(1.5e4, std::min(k, 40) / 40.0);
			scene_of(g_m2, scene);
			for (int f = 0; f < (k < 60 ? 2 : 120); ++f) {
				kept.frame(scene);
			}
		}
		for (int f = 0; f < 120; ++f) {
			fresh.frame(scene);
		}
		double apart = 0.0;
		for (int y = 672; y < 684; ++y) {
			for (int x = 340; x < 352; ++x) {
				double a[3], b[3];
				kept.colour(scene, x, y, a);
				fresh.colour(scene, x, y, b);
				apart = std::max(apart, eye_between(a, b));
			}
		}
		MESSAGE("kept from frame to frame as a coat grew, against drawn new: " << apart << " apart on the eye metric");
		CHECK(apart < 0.5 * lab::EYE_VISIBLE);
	}
	for (const size_t grows : { size_t{ 0 }, size_t{ 4 } }) {
		CAPTURE(grows);
		double worst = 0.0, leap = 0.0, finer = 0.0;
		// from what no eye sees to a tenth of the light, past each of the others; then closely about the shares at which it
		// and one of another colour trade places (0.012; whole by 0.024)
		double coarse = 0.0;
		grown_past(grows, 1e-6, 1.5e-2, 32, worst, coarse);
		grown_past(grows, 1e-3, 4e-3, 12, worst, leap);
		grown_past(grows, 1e-3, 4e-3, 48, worst, finer);
		MESSAGE("a coat grown past four others: the worst from the truth " << worst << " on the eye metric; a step's move at most " << leap << " of the room's light from the truth's, in steps a quarter as long " << finer);
		CHECK(worst < 0.5 * lab::EYE_VISIBLE);
		CHECK(finer < 0.4 * leap); // no jump: a finer step moves it less, as far as it is divided
		CHECK(finer < 0.002); // (half a shade of the screen's white, lab/coat.hpp's FILM_UNSEEN)
	}
}
