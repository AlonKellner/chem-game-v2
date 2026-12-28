// A salt dipped into a flame, walked for SM1 at a person's pace (Stage 1575, GAME_SPEC §13 flame_test, §18 SM1;
// docs/TDD_1293_SALT_GLOW.md F.4). Main's smooth walk (run 52005635878 at a340e1cc1, q1746) found the flames tutorial's
// step 25 ("Cu's band in the notebook") changed at once, 111.1 on the eye over 11 tiles for 5 frames: the flame as
// copper enters it (Stage 1623's runner walk; Stage 1571's probe found barium's the same, 27.9 over 11 tiles). Played
// here as chem_tool smooth plays it (lab::play_as_person, the screens' clock a quarter millisecond a call) and walked as
// it walks (SmoothScreen, SmoothWalk, SmoothMeasure{}: the walk's own limits), from the dip's step, the hand at rest,
// over the step after it: what changed at once in the flame's column over the burner is counted.
#include "lab/flame.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/smooth.hpp"
#include "lab/smooth_screen.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"

#include "pupil.hpp"

#include <doctest/doctest.h>

#include <array>
#include <atomic>
#include <map>
#include <nlohmann/json.hpp>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace {

struct Walked {
	lab::SmoothReport report;
	std::string verdict, failure;
	int in_flame = 0; // of what changed at once, what lay in the flame's column over the burner
};

// The flames tutorial played as a person plays it; walked from the first frame of step `dip` (1 its first) with the hand
// at rest, through the dip, and at least `after` frames of the steps after it, until its loop is spent (its light at
// its most: a step that asks for a gesture holds the lab's clock but while a loop is in a flame), then the play stopped
Walked walked(int dip, int after) {
	std::vector<lab::SmoothExcluded> declared;
	std::vector<std::string> excluded;
	std::string refused;
	REQUIRE_MESSAGE(lab::smooth_excluded(pupil::read("data/smooth.json"), declared, refused), refused);
	for (const lab::SmoothExcluded &e : declared) {
		excluded.push_back(e.id);
	}
	const std::string bench = pupil::read("data/benches/flames.json"), tutorial = pupil::read("data/tutorials/flames.json");
	double clock_ms = 0.0; // (the screens' clock, the same each run: chem_tool smooth's)
	const auto clock = [&clock_ms] { return clock_ms += 0.25; };
	std::string why;
	std::unique_ptr<lab::Pupil> pupil = lab::Pupil::open(bench, tutorial, true, why);
	REQUIRE_MESSAGE(pupil != nullptr, why);
	pupil->ui->set_clock(clock);
	std::unique_ptr<lab::SmoothScreen> screen;
	std::unique_ptr<lab::SmoothWalk> walk;
	std::atomic<bool> stop{ false };
	pupil->stop = &stop;
	Walked out;
	int frames_after = 0;
	float bx = 0.0f, by = 0.0f; // the burner, where the screen last showed it
	pupil->on_frame = [&](double seconds) {
		if (!walk && pupil->tutorial().step + 1 == dip && !pupil->ui->hand_busy()) {
			screen = std::make_unique<lab::SmoothScreen>(*pupil->ui, [&] {
				std::string no;
				std::unique_ptr<lab::Pupil> other = lab::Pupil::open(bench, tutorial, true, no);
				std::unique_ptr<lab::Ui> fresh = other ? std::move(other->ui) : nullptr;
				if (fresh) {
					fresh->set_clock(clock);
				}
				return fresh;
			});
			walk = std::make_unique<lab::SmoothWalk>(*screen, lab::SmoothMeasure{}, excluded);
			walk->keep_scenes(true);
		}
		if (walk && !stop.load()) {
			walk->frame(seconds);
			(void)pupil->ui->locate("item:burner", bx, by);
			frames_after += pupil->tutorial().step + 1 > dip ? 1 : 0;
			bool loaded = false;
			for (const lab::ItemView &v : pupil->ui->lab().view().items) {
				loaded = loaded || !v.flame_bead.empty();
			}
			if (pupil->tutorial().step + 1 > dip + 2 || (frames_after >= after && !loaded)) {
				stop.store(true);
			}
		} else {
			pupil->ui->frame(seconds);
		}
	};
	lab::play_as_person(*pupil, 600.0, why); // (stopped: false, by design)
	REQUIRE_MESSAGE(walk != nullptr, "step " << dip << " never stood with the hand at rest");
	walk->finish();
	out.report = walk->report();
	for (const lab::SmoothFound &f : out.report.found) {
		// the flame's column: a burner's width each side of it, from its foot to some 400 px over it
		const bool flame = f.move.x + 32 > static_cast<int>(bx) - 96 && f.move.x < static_cast<int>(bx) + 96 && f.move.y + 32 > static_cast<int>(by) - 400 && f.move.y < static_cast<int>(by) + 32;
		MESSAGE("changed at once at " << f.lab_s << " s of the lab's clock (" << f.screen_s << " s of the walk), a frame of " << f.frame_s * 1.0e9 << " ns: the tile at " << f.move.x << ","
				<< f.move.y << ", " << f.move.samples << " samples, " << f.move.eye << " on the eye, " << f.move.tiles << " tiles, body " << f.move.body << "; " << f.alike << " alike"
				<< (flame ? " (in the flame)" : "") << (f.excluded.empty() ? "" : " excluded: " + f.excluded));
		out.in_flame += f.excluded.empty() && flame ? 1 : 0;
	}
	MESSAGE(out.report.frames << " frames walked; the burner at " << bx << "," << by << "; " << out.report.violations() << " violations, " << out.report.unresolved << " unresolved");
	out.verdict = lab::check_SM1(out.report);
	out.failure = screen->failure();
	return out;
}

} // namespace

TEST_CASE("flames: copper dipped into the flame at a person's pace comes into its light from nought: nothing of the flame changes at once (Stage 1575)") {
	// main's walk (run 52005635878): step 25's first frames, the flame by 111.1 over 11 tiles as copper entered it
	const Walked w = walked(24, 120);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(w.in_flame == 0, w.verdict);
}

TEST_CASE("flames: barium dipped into the flame at a person's pace comes into its light from nought: nothing of the flame changes at once (Stage 1575)") {
	// Stage 1571's probe: the flame by 27.9 over 11 tiles at 4.80 s of the flames tutorial's play, as barium entered it
	const Walked w = walked(21, 120);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(w.in_flame == 0, w.verdict);
}

TEST_CASE("flames: sodium dipped into the flame at a person's pace comes into its light from nought: nothing of the flame changes at once (Stage 1575)") {
	// Watch's walk after Stage 1616: step 5 (sodium), the flame by 40.3 as the salt entered it at once
	const Walked w = walked(4, 120);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(w.in_flame == 0, w.verdict);
}

TEST_CASE("flames: the dip says its drop dries on the loop first and the colour comes after, a second dip of the loaded loop says it was dipped again (Stage 1575)") {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/benches/flames.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	const auto said = [&](const std::string &part) {
		int n = 0;
		for (const lab::Notice &x : l->view().notices) {
			n += x.item == "burner" && x.says.find(part) != std::string::npos ? 1 : 0;
		}
		return n;
	};
	const auto bead_na = [&] {
		double all = 0.0;
		for (const lab::ItemView &v : l->view().items) {
			if (v.id == "burner") {
				for (const auto &[e, mol] : v.flame_bead) {
					all += e == "Na" ? mol : 0.0;
				}
			}
		}
		return all;
	};
	// the top bar shows a notice's first 31 characters (ui_notebook.cpp: 40 of the clock's 9 and 2 spaces): what it says there
	const auto top_bar = [&](const std::string &part) {
		const lab::LabView view = l->view();
		for (auto n = view.notices.rbegin(); n != view.notices.rend(); ++n) {
			if (n->item == "burner") {
				return n->says.substr(0, 31).find(part) != std::string::npos;
			}
		}
		return false;
	};
	const auto load = [&] {
		double all = 0.0;
		for (const lab::ItemView &v : l->view().items) {
			if (v.id == "burner") {
				for (const auto &[e, mol] : v.flame_load) {
					all += e == "Na" ? mol : 0.0;
				}
			}
		}
		return all;
	};
	REQUIRE_MESSAGE(l->command(R"({"do": "valve", "burner": "burner", "to": 1})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "wait", "seconds": 2})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "flame_test", "burner": "burner", "from": "sodium"})", why), why);
	// the first notice says the drop dries first, and the colour is not yet there
	CHECK(said("dries on the loop first, then the colour") == 1);
	CHECK(said("dipped again") == 0);
	CHECK(top_bar("dries, then colours"));
	CHECK(load() == 0.0);
	const double dropped = bead_na();
	CHECK(dropped > 0.0);
	int frames = 0;
	for (; frames < 3600 && !(load() > 0.0); ++frames) {
		REQUIRE_MESSAGE(l->command(R"({"do": "wait", "seconds": 0.016666666666666666})", why), why);
	}
	CHECK(load() > 0.0); // (the first colour comes after the first notice, a person's frames later)
	CHECK(bead_na() > 0.0); // (and while the loop still holds salt: it is not spent when the colour first comes)
	CHECK(bead_na() < dropped);
	// a second click on the loop still carrying salt: said to be dipped again
	const double held = bead_na();
	REQUIRE_MESSAGE(l->command(R"({"do": "flame_test", "burner": "burner", "from": "sodium"})", why), why);
	CHECK(said("dipped again") == 1);
	CHECK(top_bar("dipped again: new drop"));
	CHECK(bead_na() == doctest::Approx(held + dropped).epsilon(0.02)); // (another drop on what it still holds, as the notice says)
	CHECK(said("dries on the loop first, then the colour") == 1);
}

TEST_CASE("measured: each salt's vapour pressure over the loop is NIST-JANAF's at the tables' own temperatures, its chloride's over its condensed salt, rising with temperature between them (Stage 1575)") {
	// log10 p (bar) = the gas's log Kf less the condensed salt's: NaCl Cl-056/Cl-055, KCl Cl-039/Cl-038, LiCl
	// Cl-044/Cl-043, CaCl2 Ca-012/Ca-011, SrCl2 Cl-122/Cl-121, BaCl2 Ba-016/Ba-015, CuCl Cl-012/Cl-011
	// the literal log10 p (bar) at 1000, 1200 and 1400 K, DATA_SOURCES.md's table of them (made from the tables by hand, apart from the data)
	const std::map<std::string, std::array<double, 3>> literal = { { "Na", { -4.212, -2.499, -1.386 } }, { "K", { -3.880, -2.268, -1.203 } }, { "Li", { -3.683, -2.152, -1.089 } },
		{ "Ca", { -7.658, -5.155, -3.463 } }, { "Sr", { -8.690, -5.911, -4.069 } }, { "Ba", { -8.810, -5.855, -3.985 } }, { "Cu", { -4.927, -3.199, -2.001 } } };
	for (const auto &[el, want] : literal) {
		for (size_t k = 0; k < 3; ++k) {
			CHECK(std::abs(std::log10(lab::flame::salt_vapour_pa(el, 1000.0 + 200.0 * static_cast<double>(k)) / 1e5) - want[k]) < 5e-4);
		}
	}
	for (const char *el : { "Na", "K", "Li", "Ca", "Sr", "Ba", "Cu" }) {
		const std::vector<std::pair<double, double>> rows = lab::flame::salt_rows(el);
		REQUIRE(rows.size() == 3);
		for (const auto &[kelvin, log10_bar] : rows) {
			const double got = std::log10(lab::flame::salt_vapour_pa(el, kelvin) / 1e5);
			MESSAGE(el << " at " << kelvin << " K: " << got << " against JANAF's " << log10_bar);
			CHECK(got == doctest::Approx(log10_bar).epsilon(1e-9));
		}
		double was = 0.0;
		for (double kelvin = 300.0; kelvin <= 2000.0; kelvin += 10.0) {
			const double p = lab::flame::salt_vapour_pa(el, kelvin);
			CHECK(p > was);
			was = p;
		}
	}
	// Hertz and Knudsen's free evaporation: sodium chloride at 1200 K, by hand
	const double p = lab::flame::salt_vapour_pa("Na", 1200.0);
	CHECK(lab::flame::salt_leaves_mol_m2_s("Na", 1200.0) == doctest::Approx(p / std::sqrt(2.0 * 3.14159265358979323846 * 0.058443 * 8.314462618 * 1200.0)).epsilon(1e-9));
	// a metal with no salt of its own leaves as sodium's does
	CHECK(lab::flame::salt_vapour_pa("Fe", 1200.0) == p);
}

TEST_CASE("measured: a dipped loop is a calibrated 4 mm loop of platinum wire, its heat capacity platinum's 21.452 g/cm3 and 132.561 J/(kg K) at 20 C over the loop's length of its 0.5 mm wire (Stage 1575)") {
	constexpr double PI = 3.14159265358979323846;
	CHECK(lab::flame::loop_m() == doctest::Approx(4e-3).epsilon(1e-12)); // (Albers and Fletcher's)
	const double m3 = 0.25 * PI * 0.5e-3 * 0.5e-3 * PI * 4e-3;
	CHECK(lab::flame::loop_wire_j_k() == doctest::Approx(m3 * 21452.0 * 132.561).epsilon(1e-9));
	MESSAGE("the loop's wire: " << lab::flame::loop_wire_j_k() * 1e3 << " mJ/K");
}

TEST_CASE("flames: a dipped drop's salt comes into the flame from nought as its loop dries and heats, rising until the loop is spent, the most of it then in the flame (Stage 1575)") {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/benches/flames.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	const auto burner = [&] {
		for (const lab::ItemView &v : l->view().items) {
			if (v.id == "burner") {
				return v;
			}
		}
		FAIL("no burner");
		return lab::ItemView{};
	};
	const auto sum = [](const std::vector<std::pair<std::string, double>> &of, const std::string &el) {
		double all = 0.0;
		for (const auto &[e, mol] : of) {
			all += e == el ? mol : 0.0;
		}
		return all;
	};
	REQUIRE_MESSAGE(l->command(R"({"do": "valve", "burner": "burner", "to": 1})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "wait", "seconds": 2})", why), why);
	for (const char *salt : { "sodium", "potassium", "lithium", "calcium", "strontium", "barium", "copper" }) {
		const std::string name = salt;
		const std::string el = name == "sodium" ? "Na" : name == "potassium" ? "K" : name == "lithium" ? "Li" : name == "copper" ? "Cu" : name == "barium" ? "Ba" : name == "strontium" ? "Sr" : "Ca";
		REQUIRE_MESSAGE(l->command(std::string(R"({"do": "flame_test", "burner": "burner", "from": ")") + salt + "\"}", why), why);
		const double drop = sum(burner().flame_bead, el);
		REQUIRE(drop > 0.0);
		CHECK(sum(burner().flame_load, el) == 0.0);
		double was = 0.0, first_s = -1.0, gone = 0.0; // gone: what the flame's fade took, the load's own rate over the frames (trapezoid)
		int f = 0;
		bool rose = true;
		for (; f < 36000 && !burner().flame_bead.empty(); ++f) {
			REQUIRE_MESSAGE(l->command(R"({"do": "wait", "seconds": 0.016666666666666666})", why), why);
			const double now = sum(burner().flame_load, el);
			rose = rose && (burner().flame_bead.empty() || now >= was); // (the frame the loop is spent in: its last crumb is less than the flame's fade of the rest)
			first_s = first_s < 0.0 && now > 1e-4 * drop ? (f + 1) / 60.0 : first_s;
			gone += 0.5 * (was + now) / 60.0 / lab::flame::fade_s();
			was = now;
		}
		MESSAGE(name << ": a ten-thousandth of its drop in the flame " << first_s << " s after the dip, its most " << was / drop << " of it at " << f / 60.0 << " s");
		CHECK(rose);
		CHECK(first_s > 0.0);
		// the account (conservation): the drop is what is in the flame, what is still on the wire (none: the loop is spent) and what the flame's fade took, within a hundredth
		const double on_wire = sum(burner().flame_bead, el);
		MESSAGE(name << ": in the flame " << was / drop << ", on the wire " << on_wire / drop << ", faded " << gone / drop << " of the drop");
		CHECK(on_wire == 0.0);
		CHECK(was + on_wire + gone == doctest::Approx(drop).epsilon(0.01));
		REQUIRE_MESSAGE(l->command(R"({"do": "wait", "seconds": 60})", why), why);
	}
}

TEST_CASE("measured: a dipped loop's salt crosses its film at Fuller's diffusivity and a cylinder's Sherwood number, in series with Hertz and Knudsen's evaporation (Stage 1575)") {
	// Fuller, Schettler and Giddings's law by hand (a salt of 58.443 g/mol, chlorine's 38.4 volume, air's 19.7 and 28.96): 1200 K
	const double mab = 2.0 / (1.0 / 58.443 + 1.0 / 28.96), across = std::cbrt(38.4) + std::cbrt(19.7);
	const double by_hand = 1e-4 * 0.00143 * std::pow(1200.0, 1.75) / (1.01325 * std::sqrt(mab) * across * across);
	CHECK(lab::flame::salt_diffusivity_m2_s("Na", 1200.0) == doctest::Approx(by_hand).epsilon(1e-9));
	// a vapour of 58 g/mol in air at 1200 K: about 2 cm2/s (1e-4 m2/s, within a factor of 2)
	CHECK(by_hand > 1e-4);
	CHECK(by_hand < 4e-4);
	// the film's rate is a Sherwood number of order one over its diameter: a wire of 0.5 mm at 1 m/s
	const double film = lab::flame::salt_film_mol_m2_s("Na", 1300.0, 1900.0, 1.0);
	const double kinetic = lab::flame::salt_leaves_mol_m2_s("Na", 1300.0);
	const double both = lab::flame::salt_leaves_in_film_mol_m2_s("Na", 1300.0, 1900.0, 1.0);
	CHECK(film > 0.0);
	CHECK(both == doctest::Approx(1.0 / (1.0 / kinetic + 1.0 / film)).epsilon(1e-12));
	CHECK(both < kinetic);
	CHECK(both < film);
	// a still gas: the free convection's, never nothing
	CHECK(lab::flame::salt_film_mol_m2_s("Na", 1300.0, 1900.0, 0.0) > 0.0);
	// the film is the slower of the two by far (a vapour crosses a wire's film at about a metre a second, leaves a crust at hundreds): it alone sets the rate
	CHECK(both == doctest::Approx(film).epsilon(0.05));
}

TEST_CASE("measured: a hot platinum wire radiates Foote's total emissivity, slowing its heating (Stage 1575)") {
	// Foote 1915, Table 1: 0.030 at 0 C, 0.124 at 1000 C, 0.162 at 1500 C, 0.175 at 1700 C; straight between its rows
	CHECK(lab::flame::loop_emissivity(273.15) == doctest::Approx(0.030).epsilon(1e-9));
	CHECK(lab::flame::loop_emissivity(1273.15) == doctest::Approx(0.124).epsilon(1e-9));
	CHECK(lab::flame::loop_emissivity(1773.15) == doctest::Approx(0.162).epsilon(1e-9));
	CHECK(lab::flame::loop_emissivity(1973.15) == doctest::Approx(0.175).epsilon(1e-9));
	CHECK(lab::flame::loop_emissivity(1323.15) == doctest::Approx(0.128).epsilon(1e-9)); // (50 C on from 1000 C: half way to 0.132)
}

TEST_CASE("flames: a loop's heating and leaving are the same at 120 steps a second as at 480: its salt is spent within a twentieth of the time (Stage 1575)") {
	lab::flame::DropWater water;
	water.boil_k = 373.15;
	water.cp = 75.3;
	water.boils_j_mol = 40660.0;
	for (const char *el : { "Na", "Ba" }) {
		double spent_at[2] = { 0.0, 0.0 };
		for (int k = 0; k < 2; ++k) {
			lab::flame::Bead bead;
			bead.metals = { { el, 1.0e-6 } };
			bead.kelvin = 293.15;
			bead.water_mol = 5.5e-4; // (10 uL)
			std::vector<std::pair<std::string, double>> load;
			double t = 0.0;
			for (; t < 60.0 && !bead.metals.empty(); t += 0.05) {
				lab::flame::loop_after(bead, load, water, 1900.0, 1.0, 0.05, 293.15, k == 0 ? 480.0 : 120.0);
			}
			spent_at[k] = t;
		}
		MESSAGE(el << ": spent at " << spent_at[0] << " s (480 a second), " << spent_at[1] << " s (120)");
		CHECK(spent_at[0] > 0.5);
		CHECK(spent_at[0] < 60.0);
		CHECK(spent_at[1] == doctest::Approx(spent_at[0]).epsilon(0.05));
	}
}

TEST_CASE("measured: the film's Fuller constants are estimators.json's own (Stage 1575)") {
	// flame.json's loop/film copies estimators.json/fuller's constants (the lab's flame has no estimator in reach): they must not drift
	const nlohmann::json est = nlohmann::json::parse(pupil::read("data/estimators.json")).at("fuller");
	const nlohmann::json flame = nlohmann::json::parse(pupil::read("data/flame.json")).at("model").at("loop").at("film");
	for (const char *k : { "constant", "power", "air_volume", "air_mass" }) {
		CHECK(flame.at(k).get<double>() == est.at(k).get<double>());
	}
	CHECK(flame.at("vapour_volume").get<double>() == est.at("molecules").at("Cl2").get<double>());
}

TEST_CASE("flames: a drop whose water has no boiling point dries at once, its loop spent in the flame (Stage 1575)") {
	// a species table with no water or steam gives a default `DropWater`: the drop is taken as dry, not left wet for ever
	lab::flame::Bead bead;
	bead.metals = { { "Na", 1.0e-6 } };
	bead.kelvin = 293.15;
	bead.water_mol = 5.5e-4;
	std::vector<std::pair<std::string, double>> load;
	double t = 0.0;
	for (; t < 60.0 && !bead.metals.empty(); t += 0.05) {
		lab::flame::loop_after(bead, load, lab::flame::DropWater{}, 1900.0, 1.0, 0.05, 293.15);
	}
	CHECK(t < 10.0);
	CHECK(bead.metals.empty());
}
