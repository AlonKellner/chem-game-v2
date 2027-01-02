// Soot on what a flame touches (GAME_SPEC §11 "Soot"; Stage 538): a yellow flame's soot drawn to the glass over it by the
// fall in temperature that heats it, laid on its rings as carbon of the gas it burned; none from a blue flame.
#include "lab/coat.hpp"
#include "lab/flame.hpp"
#include "lab/flame_field.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"
#include "lab/walls.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace {

std::unique_ptr<lab::Lab> bench() {
	std::string why;
	auto made = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000},
		"items": [
			{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25, "at": [40, 20]},
			{"id": "pot", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [10, 10], "contents": {"water": {"g": 150}}}
		]})", why);
	REQUIRE_MESSAGE(made != nullptr, why);
	return made;
}

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

void run(lab::Lab &l, double seconds) {
	std::string why;
	REQUIRE_MESSAGE(l.advance(static_cast<int64_t>(std::llround(seconds * 60.0)), why), why);
	REQUIRE(!l.failed());
}

// the pot over the burner, its gas and its collar set
std::unique_ptr<lab::Lab> lit(double gas, double air) {
	auto l = bench();
	must(*l, R"({"do": "heat", "burner": "burner", "vessel": "pot"})");
	must(*l, R"({"do": "collar", "burner": "burner", "to": )" + std::to_string(air) + "}");
	must(*l, R"({"do": "valve", "burner": "burner", "to": )" + std::to_string(gas) + "}");
	return l;
}

// the soot on each ring of the pot, mg, its base first
std::vector<double> soot_rings(const lab::Lab &l) {
	for (const lab::ItemView &i : l.view().items) {
		if (i.id == "pot") {
			return { i.soot_mg.begin(), i.soot_mg.end() };
		}
	}
	FAIL("no pot");
	return {};
}

// the soot on the pot's glass, mg
double soot_mg(const lab::Lab &l) {
	for (const lab::ItemView &i : l.view().items) {
		if (i.id == "pot") {
			double all = 0.0;
			for (const double mg : i.soot_mg) {
				all += mg;
			}
			return all;
		}
	}
	FAIL("no pot");
	return 0.0;
}

} // namespace

TEST_CASE("measured: soot drifts to a cold wall as NIST weighed it (Stage 538)") {
	// Technical Note 1985-upd1, Table 4 (3 SLM, upright) and Fig. 27: the weighed clustered around 0.6 and 0.3 mm/s, +-13 %
	CHECK(lab::flame::soot_drift_m_s(273.15 + 69.0, 197.4e2) * 1e3 == doctest::Approx(0.6).epsilon(0.13));
	CHECK(lab::flame::soot_drift_m_s(273.15 + 46.0, 103.9e2) * 1e3 == doctest::Approx(0.3).epsilon(0.13));
}

TEST_CASE("soot: a flame under a glass carries soot to it with its collar shut, less as it opens, none wide open (Stage 538)") {
	for (const double gas : { 0.3, 1.0 }) {
		double before = 1.0;
		for (const double air : { 0.05, 0.3, 0.6, 1.0 }) {
			double most = 0.0;
			for (int k = 0; k < 20; ++k) {
				most = std::max(most, lab::flame_field::soot_under("bunsen", { gas, air }, 0.005 * k));
			}
			MESSAGE("gas " << gas << ", air " << air << ": the most soot just under it " << most * 1e6 << " ppm by mass");
			CHECK(most <= before);
			before = most;
		}
		CHECK(before == 0.0);
	}
}

TEST_CASE("soot: what is laid is no more than the heat's share of it, most on the base and fading up the side (Stage 538)") {
	const lab::flame::Flame f = lab::flame::burnt(lab::flame::gas_at(1.0, 0.05, lab::flame::bunsen().gas_ml_min), 802.3e3, 0.15, 293.15, lab::flame::bunsen().bore, lab::flame::bunsen().gap);
	const lab::glass::Vessel *g = lab::glass::find("beaker", 250.0);
	REQUIRE(g != nullptr);
	const std::vector<double> heights{ 0.01, 0.02, 0.03, 0.04, 0.05, 0.06, 0.07, 0.08, 0.09, 0.10 };
	const std::vector<double> even = lab::flame::soot_laid(f, *g, heights, 373.0, [](double) { return 1e-4; });
	REQUIRE(even.size() == heights.size() + 1);
	double all = 0.0;
	for (size_t k = 0; k < even.size(); ++k) {
		all += even[k];
		CHECK((k < 2 || even[k] <= even[k - 1] + 1e-18));
	}
	// by the law itself: 0.55 Pr Q Y / (c_p T), Q what the glass takes, thinned by what was laid (under a tenth)
	const double q = lab::flame::taken_share(f, lab::flame::reached_m2(f, *g), 373.0) * f.carries_w_k * (f.kelvin - 373.0), film = 0.5 * (f.kelvin + 373.0);
	const double plain = 0.55 * 0.71 * q * 1e-4 / (1180.0 * film);
	MESSAGE(q << " W into the beaker: " << all * 6e7 << " mg of soot a minute where a ten-thousandth of its gas is soot, " << plain * 6e7 << " unthinned");
	CHECK(all < plain * 1.05);
	CHECK(all > plain * 0.75);
	CHECK(lab::flame::soot_laid(f, *g, heights, f.kelvin + 1.0, [](double) { return 1e-4; })[0] == 0.0); // (a wall hotter than its gas)
}

TEST_CASE("soot: a yellow flame blackens a beaker of water over a minute or two, a blue one leaves it clean; the gas's carbon is counted (Stage 538)") {
	auto yellow = lit(1.0, 0.05), blue = lit(1.0, 1.0);
	run(*yellow, 60.0);
	run(*blue, 60.0);
	const auto said = [](const lab::Lab &l) {
		const std::vector<lab::Notice> &all = l.view().notices;
		return std::count_if(all.begin(), all.end(), [](const lab::Notice &n) { return n.item == "pot" && n.says.find("soot") != std::string::npos; });
	};
	CHECK(said(*yellow) == 1);
	CHECK(said(*blue) == 0);
	const double laid = soot_mg(*yellow);
	MESSAGE("a minute of a yellow flame: " << laid << " mg of soot on the beaker");
	CHECK(laid > 0.1); // (some 50 cm^2 of it met: 0.1 mg is 0.02 g/m^2, an eighth of its light stopped)
	CHECK(laid < 10.0); // (a hundredth of the carbon burnt: 860 mg)
	CHECK(soot_mg(*blue) == 0.0);
	// off the flame it stays, and gathers no more
	must(*yellow, R"({"do": "unheat", "burner": "burner"})");
	run(*yellow, 5.0);
	const double after = soot_mg(*yellow);
	run(*yellow, 30.0);
	CHECK(soot_mg(*yellow) == after);
	CHECK(after == doctest::Approx(laid).epsilon(0.05));
}

TEST_CASE("soot: the knob H13 off, the glass stays clean; a lab saved over a yellow flame goes on laying it the same (Stage 538)") {
	auto off = lit(1.0, 0.05);
	must(*off, R"({"do": "knob", "id": "burner.soot", "on": false})");
	run(*off, 20.0);
	CHECK(soot_mg(*off) == 0.0);
	auto on = lit(0.5, 0.05);
	run(*on, 10.0);
	std::string why;
	auto again = lab::Lab::load(on->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	run(*on, 10.0);
	run(*again, 10.0);
	CHECK(soot_mg(*on) > 0.0);
	CHECK(soot_mg(*again) == soot_mg(*on));
	CHECK(again->digest() == on->digest());
}

TEST_CASE("measured: soot burns at the rate Guo, Anderson and Sunderland fitted to twelve studies (Stage 538)") {
	// Fuel 172, 248 (2016), eq. 12, kg/(m^2 s), worked by hand at the ends of their range and between, p_O2 in Pa
	CHECK(lab::flame::soot_burnt_kg_m2_s(800.0, 21000.0) == doctest::Approx(2.17e-9).epsilon(0.02));
	CHECK(lab::flame::soot_burnt_kg_m2_s(1200.0, 21000.0) == doctest::Approx(3.11e-5).epsilon(0.02));
	CHECK(lab::flame::soot_burnt_kg_m2_s(2000.0, 5000.0) == doctest::Approx(1.43e-2).epsilon(0.02));
	// a film of it in air: hours at 500 C, minutes at 600 C, none to speak of on a beaker of boiling water
	const auto half_gone_s = [](double celsius) { return 0.693 / lab::flame::soot_burnt_per_s(273.15 + celsius, 21200.0); };
	MESSAGE("half of a film gone: " << half_gone_s(500.0) / 3600.0 << " h at 500 C, " << half_gone_s(600.0) / 60.0 << " min at 600 C");
	CHECK(half_gone_s(500.0) > 3600.0);
	CHECK(half_gone_s(600.0) < 600.0);
	CHECK(half_gone_s(100.0) > 1e15);
}

TEST_CASE("soot: a blue flame burns the black off an empty crucible, its carbon to the room's air as carbon dioxide; a beaker of water keeps its own (Stage 538)") {
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000},
		"items": [
			{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25, "at": [40, 20]},
			{"id": "pot", "kind": "vessel", "glassware": "crucible", "volume_ml": 30, "wall": "porcelain", "wall_g": 20, "at": [10, 10]}
		]})", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	must(*l, R"({"do": "heat", "burner": "burner", "vessel": "pot"})");
	must(*l, R"({"do": "collar", "burner": "burner", "to": 0.05})");
	must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	run(*l, 20.0);
	const double black = soot_mg(*l);
	const std::vector<double> rings = soot_rings(*l);
	CHECK(black > 0.0);
	must(*l, R"({"do": "collar", "burner": "burner", "to": 1})");
	double was = black;
	std::vector<double> kept; // (Stage 1839: read at three minutes, not at ten: soot burns above some 500 C, and its rim, 443 C before, is at 594 C now
	// that the flame heats its side too: it burns clean as well in time, last as it should, and the order is read while it can be seen)
	for (int minute = 1; minute <= 10; ++minute) {
		run(*l, 60.0);
		kept = minute == 3 ? soot_rings(*l) : kept;
		const double now = soot_mg(*l);
		MESSAGE("a blue flame for " << minute << " min: " << now << " mg of " << black);
		CHECK(now <= was);
		was = now;
	}
	// (Stage 648: its sides black too, up which its flame curls under it: the hot base and the side's foot burnt clean, its
	// upper, cooler side kept, some half of all of it)
	CHECK(was < 0.6 * black);
	// gone where it is hottest, kept where it is coolest: its rim stays black
	REQUIRE(kept.size() == rings.size());
	for (size_t k = 0; k < kept.size(); ++k) {
		MESSAGE("ring " << k << ": " << kept[k] << " mg of " << rings[k]);
	}
	REQUIRE(rings.front() > 0.0);
	REQUIRE(rings.back() > 0.0);
	CHECK(kept.front() < 0.05 * rings.front());
	CHECK(kept.back() > 0.5 * rings.back());
	const auto &all = l->view().notices;
	CHECK(std::count_if(all.begin(), all.end(), [](const lab::Notice &n) { return n.says.find("burns off") != std::string::npos; }) == 1);
	// and its save goes on burning it the same
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	run(*l, 5.0);
	run(*again, 5.0);
	CHECK(again->digest() == l->digest());
}

TEST_CASE("soot: laying it takes no more of the lab's steps: a wall that takes soot and heat is measured as one that takes heat (Stage 538)") {
	// (the step's guide held a wall whose matter changed to its own few tenths of a kelvin: the manometer's flask over a
	// yellow flame took 834 steps a minute where it takes 195, and every bench's readings moved with them)
	const auto steps = [](bool soot) {
		auto l = lit(0.3, 0.3);
		must(*l, std::string(R"({"do": "knob", "id": "burner.soot", "on": )") + (soot ? "true}" : "false}"));
		must(*l, R"({"do": "wait", "seconds": 60})");
		CHECK((soot_mg(*l) > 0.0) == soot);
		return l->step();
	};
	const int64_t with = steps(true), without = steps(false);
	MESSAGE("a minute over a yellow flame: " << with << " steps with its soot, " << without << " without");
	CHECK(with <= without + without / 10);
}

namespace {

// a beaker's soot as a block: every ring of its outside holding `g_m2`, its foot at the screen's (0, 0), upright
std::vector<float> film_block(const lab::glass::Vessel &g, double g_m2, double px_cm) {
	const std::vector<lab::walls::Ring> rings = lab::walls::rings_of(g);
	std::vector<lab::print::Coat> coats;
	for (size_t k = 0; k < rings.size(); ++k) {
		coats.push_back({ k, 0.0, true, false, 1.0, g_m2 * rings[k].outside_cm2 * 1e-4 });
	}
	lab::coat::Placed p;
	p.px_cm = px_cm;
	return lab::coat::block(lab::coat::of(g, rings, coats, lab::coat::Kind::Film, 0, 0.0, 1.0, 0.0), p);
}

// what it stops at a place of the face: across from the axis and up from the foot, cm
double stops(const std::vector<float> &block, double x_cm, double y_cm, double px_cm) {
	double o[4];
	lab::optics_coat(block, x_cm * px_cm, -y_cm * px_cm, 0.25, o);
	CHECK(o[0] == o[1]); // (what it covers it stops: no hole in it)
	CHECK(o[2] == 0.0); // and it turns nothing
	CHECK(o[3] == 0.0);
	return o[1];
}

} // namespace

TEST_CASE("measured: soot's film stops the light Mulholland and Johnsson measured, 8.7 m^2 a gram; more of it seen aslant; a little more soot is a little darker, up to black (Stage 538)") {
	const lab::glass::Vessel *g = lab::glass::find("beaker", 250.0);
	REQUIRE(g != nullptr);
	for (const double px_cm : { 14.0, 90.0 }) {
		CHECK(stops(film_block(*g, 0.0, px_cm), 0.0, 4.0, px_cm) == 0.0);
		for (const double g_m2 : { 0.01, 0.05, 0.1, 0.3 }) {
			const double front = stops(film_block(*g, g_m2, px_cm), 0.0, 4.0, px_cm);
			CHECK(front >= 1.0 - std::exp(-(8.7 - 1.1) * g_m2));
			CHECK(front <= 1.0 - std::exp(-(8.7 + 1.1) * g_m2));
			// at half a right angle round the glass the line crosses sqrt(2) of it
			const double round = g->radius_outside(4.0) * std::sqrt(0.5);
			CHECK(stops(film_block(*g, g_m2, px_cm), round, 4.0, px_cm) == doctest::Approx(1.0 - std::exp(-8.7 * g_m2 * std::sqrt(2.0))).epsilon(0.01));
		}
		// R-LIQ-8: no jump anywhere on the face as the film grows from nothing to black, nor up the glass and across it
		const double r = g->radius_outside(4.0);
		double was[5] = {};
		for (int k = 1; k <= 400; ++k) {
			const std::vector<float> now = film_block(*g, 0.0025 * k, px_cm);
			for (int i = 0; i < 5; ++i) {
				const double s = stops(now, r * 0.245 * i, 4.0, px_cm);
				CHECK(s >= was[i]);
				CHECK(s - was[i] < 0.09); // (the steepest, at the edge: 1 - exp(-4 x 8.7 x 0.0025))
				was[i] = s;
			}
		}
		CHECK(was[0] > 0.999);
	}
}

TEST_CASE("soot: on the screen a yellow flame's soot darkens the glass over it a little more at each frame, and a blue flame's beaker has none; drawn anew only where it can be told (Stage 538)") {
	const auto open = [](double air) {
		std::string why;
		auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000},
			"items": [
				{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25, "at": [40, 20]},
				{"id": "pot", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [10, 10], "contents": {"water": {"g": 150}}}
			]})", why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		must(ui->lab(), R"({"do": "heat", "burner": "burner", "vessel": "pot"})");
		must(ui->lab(), R"({"do": "collar", "burner": "burner", "to": )" + std::to_string(air) + "}");
		must(ui->lab(), R"({"do": "valve", "burner": "burner", "to": 1})");
		return ui;
	};
	// the darkest of its rings, straight through, and what the block holds
	const auto film = [](lab::Ui &ui, std::vector<float> &block) {
		namespace L = lab::optics_layout;
		block.clear();
		const lab::OpticsScene &scene = ui.optics();
		const float tag = static_cast<float>(1 + (std::hash<std::string>{}("pot/soot") % ((1u << 20) - 1)));
		double most = 0.0;
		for (int b = scene.table.empty() ? -1 : static_cast<int>(scene.table[0]) - 1; b >= 0; --b) {
			const size_t at = static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4;
			if (scene.table[at + static_cast<size_t>(L::IDS) * 4] != tag) {
				continue;
			}
			const size_t start = static_cast<size_t>(scene.table[at + static_cast<size_t>(L::MORE) * 4] + 0.5f) * 4;
			const size_t long_ = static_cast<size_t>(lab::coat::HEAD_VECS + lab::coat::RING_VECS * static_cast<int>(scene.images[start + 1])) * 4;
			block.assign(scene.images.begin() + static_cast<std::ptrdiff_t>(start), scene.images.begin() + static_cast<std::ptrdiff_t>(start + long_));
			CHECK(block[0] == 3.0f);
			for (size_t k = static_cast<size_t>(lab::coat::HEAD_VECS) * 4; k < block.size(); k += static_cast<size_t>(lab::coat::RING_VECS) * 4) {
				most = std::max(most, static_cast<double>(block[k + 7]));
			}
		}
		return most;
	};
	auto yellow = open(0.05), blue = open(1.0);
	std::vector<float> was, now;
	double dark = 0.0, jump = 0.0;
	int anew = 0;
	constexpr int FRAMES = 60 * 60;
	for (int k = 0; k < FRAMES; ++k) {
		yellow->frame(1.0 / 60.0);
		const double d = film(*yellow, now);
		jump = std::max(jump, std::abs(d - dark));
		anew += now != was ? 1 : 0;
		dark = d;
		was = now;
	}
	MESSAGE("a minute of a yellow flame: its darkest ring stops " << dark << " of the light, at most " << jump << " more a frame, drawn anew " << anew << " times in " << FRAMES << " frames");
	CHECK(dark > 0.3);
	CHECK(jump < 0.03);
	CHECK(anew < FRAMES / 4);
	for (int k = 0; k < 10 * 60; ++k) {
		blue->frame(1.0 / 60.0);
	}
	CHECK(film(*blue, now) == 0.0);
	CHECK(now.empty());
}
