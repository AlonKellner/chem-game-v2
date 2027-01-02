// The lab's sounds (GAME_SPEC §13.22, Stage 715): a bubble's ring and a collapse held to their sources at the sources'
// conditions (docs/DATA_SOURCES.md, "The lab's sounds (Stage 715)"); the mixer's S1 (§18); a bench's sound from its view.
#include "lab/glassware.hpp"
#include "lab/shell.hpp"
#include "lab/sound.hpp"
#include "lab/flame_field.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include "loudness_iso532.hpp"
#include "part.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <array>
#include <functional>
#include <cmath>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <sstream>
#include <vector>

#include <algorithm>

using namespace lab::sound;

namespace {

constexpr int RATE = 48000;

std::vector<float> render(Mixer &m, double seconds) {
	std::vector<float> out(2 * static_cast<size_t>(seconds * RATE));
	m.render(out.data(), static_cast<int>(out.size() / 2), RATE);
	return out;
}

double rms(const std::vector<float> &x) {
	double s = 0.0;
	for (const float v : x) {
		s += static_cast<double>(v) * v;
	}
	return x.empty() ? 0.0 : std::sqrt(s / static_cast<double>(x.size()));
}

bool all_zero(const std::vector<float> &x) {
	for (const float v : x) {
		if (v != 0.0f) {
			return false;
		}
	}
	return true;
}

// a 1 mm bubble's water: 20 C, 1 atm
Source fizzing(double per_s, const std::string &id = "flask") {
	Source s;
	s.id = id;
	s.gas_per_s = per_s;
	s.gas_radius_m = 0.6e-3;
	s.rho = 998.2;
	s.nu = 1.0e-6;
	s.pressure_pa = 101325.0;
	return s;
}

} // namespace

TEST_CASE("measured: a bubble rings at Minnaert's pitch, damped by Devin's heat, its radiation and its viscosity, near van den Doel's fit (Stage 715)") {
	// Moss et al. 2010 (eq. 1): f0 = sqrt(3 gamma p0 / rho) / (2 pi r0), "for air bubbles in water ... f0 r0 = 3 m/s"
	const Ring one = ring(1e-3, 998.2, 1.0e-6, 101325.0);
	CHECK(one.hz == doctest::Approx(std::sqrt(3.0 * 1.4 * 101325.0 / 998.2) / (2.0 * 3.14159265358979 * 1e-3)));
	CHECK(one.hz * 1e-3 == doctest::Approx(3.26).epsilon(0.01));
	// the parts at 1 mm: radiation omega r / c, viscosity 4 nu / (omega r^2), heat by Devin's ratio
	CHECK(one.radiation == doctest::Approx(2.0 * 3.14159265358979 * one.hz * 1e-3 / 1482.0));
	CHECK(one.viscous == doctest::Approx(4.0e-6 / (2.0 * 3.14159265358979 * one.hz * 1e-6)));
	CHECK(one.thermal > one.radiation);
	CHECK(one.viscous < 0.01 * one.thermal);
	// van den Doel 2005's fit of the decay, d = 0.13 / r + 0.0072 r^-3/2 (1/s, r in m), within a fifth from 0.3 to 3 mm;
	// and the damping a few hundredths, the order Leighton gives for millimetre bubbles
	for (const double r : { 0.3e-3, 0.5e-3, 1e-3, 2e-3, 3e-3 }) {
		const Ring g = ring(r, 998.2, 1.0e-6, 101325.0);
		const double fit = 0.13 / r + 0.0072 / (r * std::sqrt(r));
		CAPTURE(r);
		CAPTURE(g.decay);
		CAPTURE(fit);
		CHECK(std::abs(g.decay / fit - 1.0) < 0.2);
		const double delta = g.thermal + g.radiation + g.viscous;
		CHECK(delta > 0.02);
		CHECK(delta < 0.08);
	}
	// a bubble's first pressure at the listener (Moss et al. eq. 4): 4 pi^2 eps r^3 f^2 / l
	CHECK(ring_pa(1e-3, one.hz, 0.05) == doctest::Approx(4.0 * 9.8696044 * 0.05 * 1e-9 * one.hz * one.hz / 0.5).epsilon(1e-6));
}

TEST_CASE("measured: a cavity collapses in Rayleigh's time, 0.915 R sqrt(rho / dp) (Stage 715)") {
	const Collapse c = collapse(1e-3, 1000.0, 1e5);
	CHECK(c.seconds == doctest::Approx(0.915e-3 * std::sqrt(1000.0 / 1e5) * data().slowing)); // (Rayleigh's, slowed by condensing)
	CHECK(c.pa > 0.0);
	// less crushed (the bulk nearer its boiling point), slower and fainter: the kettle quietens before it boils
	const Collapse near_boiling = collapse(1e-3, 1000.0, 3e3);
	CHECK(near_boiling.seconds > c.seconds);
	CHECK(near_boiling.pa < c.pa / 10.0);
	CHECK(collapse(1e-3, 1000.0, 0.0).pa == 0.0);
}

TEST_CASE("sound: AU1, a silent bench writes exact zeros and every sample lies in [-1, 1]; its check fires on a corrupted trace (Stage 715)") {
	Mixer m;
	m.set_scene(Scene{});
	m.set_volume(1.0, false);
	std::vector<float> quiet = render(m, 0.5);
	CHECK(m.silent());
	CHECK(all_zero(quiet));
	CHECK(check_AU1(quiet.data(), static_cast<int>(quiet.size() / 2), 0) == "");
	// corrupted: a sample past full scale, and one sounding on a silent bench
	std::vector<float> bad = quiet;
	bad[100] = 1.5f;
	CHECK(check_AU1(bad.data(), static_cast<int>(bad.size() / 2), static_cast<int>(bad.size())) != "");
	bad = quiet;
	bad[2001] = 1e-6f;
	CHECK(check_AU1(bad.data(), static_cast<int>(bad.size() / 2), 0) != "");
	// a bench past anything the game makes (bubbles faster than any vessel's) stays in [-1, 1]
	Scene loud;
	for (int k = 0; k < 6; ++k) {
		loud.sources.push_back(fizzing(20000.0, "v" + std::to_string(k)));
	}
	m.set_scene(loud);
	const std::vector<float> roar = render(m, 1.0);
	CHECK(rms(roar) > 0.0);
	CHECK(check_AU1(roar.data(), static_cast<int>(roar.size() / 2), static_cast<int>(roar.size())) == "");
}

TEST_CASE("sound: a fizzing vessel sounds, louder as its gas comes faster, as many bubbles as its rate; gone, it glides to exact silence (Stage 715)") {
	const auto heard = [](double per_s, uint64_t &rings) {
		Mixer m;
		m.set_volume(1.0, false);
		m.set_scene(Scene{ { fizzing(per_s) }, {}, {}, {} });
		render(m, 0.5); // (its rate glides up)
		const uint64_t before = m.rings_made();
		const std::vector<float> x = render(m, 2.0);
		rings = m.rings_made() - before;
		return rms(x);
	};
	uint64_t slow_rings = 0, fast_rings = 0;
	const double slow = heard(200.0, slow_rings), fast = heard(2000.0, fast_rings);
	CHECK(slow > 0.0);
	CHECK(fast > 2.0 * slow);
	// a Poisson process at its rate: 400 and 4000 in 2 s, within five of their deviations
	CHECK(std::abs(static_cast<double>(slow_rings) - 400.0) < 5.0 * 20.0);
	CHECK(std::abs(static_cast<double>(fast_rings) - 4000.0) < 5.0 * 63.0);
	// taken away: its rate glides to none, its rings ring out, then exact zeros (and no step on the way: SM1)
	Mixer m;
	m.set_volume(1.0, false);
	m.set_scene(Scene{ { fizzing(2000.0) }, {}, {}, {} });
	const std::vector<float> on = render(m, 1.0);
	m.set_scene(Scene{});
	const std::vector<float> off = render(m, 2.0);
	CHECK(m.silent());
	const size_t last_second = off.size() / 2;
	CHECK(all_zero(std::vector<float>(off.begin() + static_cast<long>(last_second), off.end())));
	double first_tenth = 0.0;
	for (size_t k = 0; k < static_cast<size_t>(0.1 * RATE) * 2; ++k) {
		first_tenth += static_cast<double>(off[k]) * off[k];
	}
	CHECK(first_tenth > 0.0); // (it does not stop at once)
	CHECK(check_AU1(off.data(), static_cast<int>(off.size() / 2), static_cast<int>(last_second / 2)) == "");
}

TEST_CASE("sound: the same scenes make the same samples, however the host asks for them (Stage 715)") {
	const auto made = [](int chunk) {
		Mixer m;
		m.set_volume(0.7, false);
		m.set_scene(Scene{ { fizzing(800.0) }, {}, {}, {} });
		std::vector<float> out(2 * RATE);
		for (int at = 0; at < RATE; at += chunk) {
			const int n = std::min(chunk, RATE - at);
			m.render(out.data() + 2 * at, n, RATE);
		}
		return out;
	};
	const std::vector<float> whole = made(RATE), frames = made(800), odd = made(37);
	CHECK(whole == frames);
	CHECK(whole == odd);
}

TEST_CASE("sound: muted, it glides to exact zeros; the volume's gain its square (Stage 715)") {
	const auto level = [](double volume) {
		Mixer m;
		m.set_volume(volume, false);
		m.set_scene(Scene{ { fizzing(300.0) }, {}, {}, {} });
		render(m, 0.5);
		return rms(render(m, 1.0));
	};
	const double full = level(1.0), half = level(0.5);
	REQUIRE(full > 0.0);
	CHECK(half / full == doctest::Approx(0.25).epsilon(0.02)); // (the same bubbles: one seed; tanh all but linear here)
	Mixer m;
	m.set_volume(1.0, false);
	m.set_scene(Scene{ { fizzing(300.0) }, {}, {}, {} });
	render(m, 0.5);
	m.set_volume(1.0, true);
	const std::vector<float> muting = render(m, 0.5);
	CHECK(!all_zero(std::vector<float>(muting.begin(), muting.begin() + 200))); // (a glide, not a cut)
	CHECK(all_zero(std::vector<float>(muting.begin() + static_cast<long>(muting.size() * 4 / 5), muting.end()))); // (12 glides: 100 dB down)
	CHECK(!m.silent()); // (it goes on underneath: unmuted, the bubbles are where they would be)
}

TEST_CASE("sound: a subcooled boil clicks as its steam bubbles collapse; the rolling boil rings without them (Stage 715)") {
	Source s;
	s.id = "beaker";
	s.steam_per_s = 300.0;
	s.steam_radius_m = 1.2e-3;
	s.rho = 965.0;
	s.nu = 0.33e-6;
	s.pressure_pa = 101325.0;
	s.subcooled_pa = 30e3; // (the bulk at about 90 C)
	Mixer subcooled;
	subcooled.set_volume(1.0, false);
	subcooled.set_scene(Scene{ { s }, {}, {}, {} });
	render(subcooled, 1.0);
	CHECK(subcooled.collapses_made() > 100);
	s.steam_surface = 1.0;
	s.subcooled_pa = 0.0;
	Mixer rolling;
	rolling.set_volume(1.0, false);
	rolling.set_scene(Scene{ { s }, {}, {}, {} });
	const std::vector<float> x = render(rolling, 1.0);
	CHECK(rolling.collapses_made() == 0);
	CHECK(rolling.rings_made() > 100);
	CHECK(rms(x) > 0.0);
}

TEST_CASE("sound: a beaker of acid on a carbonate sounds from its view; a bench of still water is silent, and so is a paused one (Stage 715)") {
	const auto bench = [](const char *contents) {
		return std::string(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
			{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [10, 7],
			"contents": )") + contents + "}]}";
	};
	std::string why;
	auto still = lab::Ui::open(bench(R"({"water": {"g": 100}})"), why);
	REQUIRE_MESSAGE(still != nullptr, why);
	std::vector<float> out(2 * 4800);
	for (int k = 0; k < 30; ++k) {
		still->frame(1.0 / 60.0);
		still->sound(out.data(), 800, RATE);
		CHECK(all_zero(std::vector<float>(out.begin(), out.begin() + 1600)));
	}
	auto fizz = lab::Ui::open(bench(R"({"water": {"g": 48.1}, "sulfuric_acid_aq": {"mol": 0.05}, "malachite": {"g": 2, "particles": 1000000}})"), why);
	REQUIRE_MESSAGE(fizz != nullptr, why);
	double heard = 0.0;
	for (int k = 0; k < 60; ++k) {
		fizz->frame(1.0 / 60.0);
		fizz->sound(out.data(), 800, RATE);
		heard += rms(std::vector<float>(out.begin(), out.begin() + 1600));
	}
	const lab::LabView v = fizz->lab().view();
	double gas = 0.0;
	for (const lab::ItemView &i : v.items) {
		gas += i.id == "beaker" ? i.gas_per_s : 0.0;
	}
	CAPTURE(gas);
	CHECK(gas > 0.0);
	CHECK(heard > 0.0);
	// paused: the picture stands and the sound glides to nothing
	REQUIRE(fizz->press("pause"));
	REQUIRE(fizz->paused());
	for (int k = 0; k < 120; ++k) {
		fizz->frame(1.0 / 60.0);
		fizz->sound(out.data(), 800, RATE);
	}
	CHECK(all_zero(std::vector<float>(out.begin(), out.begin() + 1600)));
}

TEST_CASE("sound: the volume and mute are the player's settings, kept, and M mutes (Stage 715)") {
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": []})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	CHECK(ui->volume() == 0.5);
	CHECK_FALSE(ui->muted());
	ui->key(lab::Ui::KeyText, 'm');
	CHECK(ui->muted());
	CHECK(ui->take_settings_changed());
	REQUIRE_MESSAGE(ui->set_settings(R"({"format": "chem-settings/1", "volume": 0.8, "mute": false})", why), why);
	CHECK(ui->volume() == 0.8);
	CHECK_FALSE(ui->muted());
	CHECK(ui->settings().find("\"volume\":0.8") != std::string::npos);
}

TEST_CASE("sound: a heated beaker's view says what its boil sounds by: steam bubbles collapsing under its boiling point, reaching the surface at it (Stage 715)") {
	std::string why;
	const char *bench = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [10, 7],
			"contents": {"water": {"g": 150}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})";
	auto lab = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(lab != nullptr, why);
	REQUIRE_MESSAGE(lab->command(R"({"do": "heat", "burner": "burner", "vessel": "beaker"})", why), why);
	REQUIRE_MESSAGE(lab->command(R"({"do": "valve", "burner": "burner", "to": 1})", why), why);
	const auto beaker = [&] {
		for (const lab::ItemView &v : lab->view().items) {
			if (v.id == "beaker") {
				return v;
			}
		}
		return lab::ItemView{};
	};
	bool collapsing = false, rolling = false;
	std::string trace;
	for (int s = 0; s < 1500 && !rolling; ++s) {
		REQUIRE_MESSAGE(lab->command(R"({"do": "wait", "seconds": 1})", why), why);
		const lab::ItemView v = beaker();
		if (v.steam_per_s > 0.0 && !v.bubbles_surface) {
			collapsing = collapsing || v.subcooled_pa > 0.0;
		}
		rolling = v.boiling && v.bubbles_surface;
		if (s % 5 == 0 || rolling) {
			char line[200];
			std::snprintf(line, sizeof line, "%4d s %6.2f C steam %8.1f/s r %.2f mm subcooled %7.0f Pa %5.2f K surface %d end %.2f cm depth %.2f cm void %.2e\n", s, v.celsius, v.steam_per_s, v.bubble_radius_cm * 10.0, v.subcooled_pa, v.subcooled_k, v.bubbles_surface ? 1 : 0, v.bubbles_end_cm, v.depth_cm, v.steam_void);
			trace += line;
		}
	}
	MESSAGE(trace);
	CHECK(collapsing);
	REQUIRE(rolling);
	const lab::ItemView v = beaker();
	CHECK(v.steam_per_s > 0.0);
	CHECK(v.subcooled_pa < 2000.0); // (its bulk at its boiling point: barely crushed)
	CHECK(v.liquid_kg_m3 == doctest::Approx(958.0).epsilon(0.005));
}

TEST_CASE("sound: an open column of air rings at its quarter wave, c / 4 (L + 0.61 a), higher as the vessel fills; a jet takes air down by Bin's law, none under its inception speed (Stage 725)") {
	const Column tall = column(0.20, 0.02), short_one = column(0.05, 0.02);
	CHECK(tall.hz == doctest::Approx(343.0 / (4.0 * (0.20 + 0.6133 * 0.02))));
	CHECK(short_one.hz > 3.0 * tall.hz);
	CHECK(tall.q <= data().most_q);
	CHECK(tall.q >= data().least_q);
	CHECK(column(0.0, 0.02).hz == 0.0);
	// 10 mL/s at 1.5 m/s after 10 cm: Bin's air ratio, (1 - (0.5/1.5)^2) 0.04 Fr^0.28 (h/d)^0.4, as bubbles
	const double d = 2.0 * std::sqrt(1e-5 / (3.14159265358979 * 1.5)), fr = 1.5 * 1.5 / (9.80665 * d);
	const double ratio = (1.0 - (0.5 / 1.5) * (0.5 / 1.5)) * 0.04 * std::pow(fr, 0.28) * std::pow(0.1 / d, 0.4);
	CHECK(jet_bubbles_per_s(10.0, 1.5, 0.1) * jet_bubble_m3() == doctest::Approx(ratio * 1e-5));
	CHECK(jet_bubbles_per_s(10.0, 0.45, 0.1) == 0.0);
	CHECK(jet_bubbles_per_s(20.0, 1.5, 0.1) > jet_bubbles_per_s(10.0, 1.5, 0.1));
	MESSAGE("10 mL/s at 1.5 m/s: " << jet_bubbles_per_s(10.0, 1.5, 0.1) << " bubbles a second, the air " << ratio << " of the water; a 20 cm column "
	        << tall.hz << " Hz (Q " << tall.q << "), 5 cm " << short_one.hz << " Hz");
}

TEST_CASE("sound: a pour sounds while it runs, rung by its vessel's column; it stops, and the bench falls to exact silence; drops ring one by one (Stage 725)") {
	Mixer m;
	Source s = fizzing(0.0, "beaker");
	s.jet_ml_s = 15.0;
	s.jet_m_s = 1.4;
	s.jet_fall_m = 0.08;
	s.column_m = 0.08;
	s.mouth_m = 0.03;
	m.set_scene(Scene{{s}, {}, {}, {}});
	const std::vector<float> pouring = render(m, 1.0);
	CHECK(rms(pouring) > 1e-3);
	CHECK(check_AU1(pouring.data(), static_cast<int>(pouring.size() / 2), static_cast<int>(pouring.size() / 2)) == "");
	CHECK(m.rings_made() > 100);
	m.set_scene(Scene{});
	const std::vector<float> after = render(m, 3.0);
	CHECK(check_AU1(after.data(), static_cast<int>(after.size() / 2), static_cast<int>(after.size() / 2) - RATE / 2) == "");
	CHECK(m.silent());
	// (Stage 1796) a drop landing rings once, every drop: 40 of them, 40 rings (they were a rate, six in ten of it heard)
	Mixer drip;
	const Source t = fizzing(0.0, "flask");
	for (int k = 0; k < 40; ++k) {
		drip.set_scene(Scene{{t}, {}, {}, {}, {{"flask", 2.3e-3, 1.4, 0.0}}});
		render(drip, 0.25);
	}
	CHECK(drip.rings_made() == 40);
}

TEST_CASE("sound: a burette's tap open runs a stream into its flask and is heard; barely open it drips, heard too; shut, the bench falls silent (Stage 725)") {
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "burette", "kind": "vessel", "glassware": "burette", "volume_ml": 50, "wall": "glass", "wall_g": 60, "at": [15, 17], "contents": {"water": {"g": 40}}},
		{"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [22, 23], "contents": {"water": {"g": 50}}}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "attach", "item": "burette", "to": "flask"})", why), why);
	std::vector<float> out(2 * 800);
	const auto heard = [&](double seconds) {
		double sum = 0.0;
		for (int k = 0; k < static_cast<int>(seconds * 60.0); ++k) {
			ui->frame(1.0 / 60.0);
			ui->sound(out.data(), 800, RATE);
			sum += rms(out);
		}
		return sum;
	};
	heard(0.5);
	CHECK(all_zero(out));
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "cap", "item": "burette", "to": 1.0})", why), why);
	CHECK(heard(2.0) > 0.0);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "cap", "item": "burette", "to": 0.02})", why), why);
	heard(1.0);
	CHECK(heard(5.0) > 0.0);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "cap", "item": "burette", "to": 0.0})", why), why);
	heard(4.0);
	CHECK(all_zero(out));
}

TEST_CASE("sound: a heated beaker is heard once its steam bubbles leave the floor, quietly at first (Stage 733)") {
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [10, 7],
			"contents": {"water": {"g": 150}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "heat", "burner": "burner", "vessel": "beaker"})", why), why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 1})", why), why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "wait", "seconds": 60})", why), why);
	const auto steams = [&] {
		const lab::LabView v = ui->lab().view();
		return std::any_of(v.items.begin(), v.items.end(), [](const lab::ItemView &i) { return i.id == "beaker" && i.steam_per_s > 0.0; });
	};
	int waited = 60;
	for (int k = 0; k < 12 && !steams(); ++k, waited += 5) { // (Stage 1839: its floor no longer takes the whole flame, and its first steam comes a little after the minute)
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "wait", "seconds": 5})", why), why);
	}
	for (const lab::ItemView &v : ui->lab().view().items) {
		if (v.id == "burner") {
			MESSAGE("its first steam by " << waited << " s; the flame gives the beaker " << v.vessel_w << " W of its " << v.released_w);
		}
	}
	REQUIRE(steams());
	std::vector<float> out(2 * 800);
	double heard = 0.0;
	for (int k = 0; k < 30; ++k) {
		ui->frame(1.0 / 60.0);
		ui->sound(out.data(), 800, RATE);
		heard += rms(out);
	}
	double steam = 0.0;
	for (const lab::ItemView &v : ui->lab().view().items) {
		steam += v.id == "beaker" ? v.steam_per_s : 0.0;
	}
	CHECK(steam > 0.0);
	CHECK(heard > 0.0);
}

TEST_CASE("measured: a bubbly liquid's speed of sound by Wood's equation, the liquid's own without gas and 20 m/s at its least, half gas; its quarter wave falls as the steam grows (Stage 733)") {
	CHECK(wood_m_s(0.0, 998.2, 1482.0, 101325.0) == doctest::Approx(1482.0));
	CHECK(wood_m_s(0.5, 998.2, 1482.0, 101325.0) == doctest::Approx(std::sqrt(4.0 * 101325.0 / 998.2)).epsilon(0.01));
	CHECK(wood_m_s(0.01, 998.2, 1482.0, 101325.0) == doctest::Approx(101.0).epsilon(0.02));
	CHECK(cloud_hz(0.0, 0.044, 958.0, 101325.0) == 0.0);
	CHECK(cloud_hz(0.02, 0.044, 958.0, 101325.0) > cloud_hz(0.15, 0.044, 958.0, 101325.0));
	MESSAGE("a 4.4 cm boil: " << cloud_hz(3e-4, 0.044, 958.0, 101325.0) << " Hz with 0.03 % steam, " << cloud_hz(0.02, 0.044, 958.0, 101325.0) << " Hz with 2 %, "
	        << cloud_hz(0.15, 0.044, 958.0, 101325.0) << " Hz with 15 %");
}

TEST_CASE("sound: a subcooled bubble collapses smaller the colder its bulk (Stage 733)") {
	CHECK(collapse_radius(1.17e-3, 0.0) == doctest::Approx(1.17e-3));
	CHECK(collapse_radius(1.17e-3, 80.0) < collapse_radius(1.17e-3, 50.0));
}

TEST_CASE("sound: a glassware size's wall modes come from its table, lower as liquid fills it and lower for a denser one; a size it does not hold has none (Stage 745)") {
	const lab::shell::Wall dry = lab::shell::wall("beaker", 250.0, 0.0, 1000.0), half = lab::shell::wall("beaker", 250.0, 0.5, 1000.0), dense = lab::shell::wall("beaker", 250.0, 0.5, 2000.0);
	CHECK(dry.hz[0] > 500.0);
	CHECK(dry.hz[0] < 2000.0);
	CHECK(dry.hz[1] > dry.hz[0]);
	CHECK(half.hz[0] < dry.hz[0]);
	CHECK(dense.hz[0] < half.hz[0]);
	CHECK(lab::shell::wall("beaker", 251.0, 0.0, 1000.0).hz[0] == 0.0);
	CHECK(lab::shell::wall("beaker", 250.0, 0.625, 1000.0).hz[0] < half.hz[0]); // (between the table's fills)
	MESSAGE("a 250 mL beaker's (2, 0): " << dry.hz[0] << " Hz empty, " << half.hz[0] << " half full of water; (3, 0) " << dry.hz[1] << " Hz");
}

TEST_CASE("sound: a heated beaker's boil starts quiet, sings louder as its bulk warms, and at its rolling boil goes quieter and low, as open pans do, its surface's bursts heard one by one (Stage 733)") {
	// three moments of the lab's own heated beaker (test_sound's trace): 30 C, 60 C, at the boil
	const auto at = [](double per_s, double pa, double k, bool surface, double end_m, double void_share) {
		Source s = fizzing(0.0, "beaker");
		s.steam_per_s = per_s;
		s.steam_radius_m = 1.17e-3;
		s.steam_surface = surface ? 1.0 : 0.0;
		s.subcooled_pa = pa;
		s.subcooled_k = k;
		s.steam_rise_m = end_m;
		s.steam_void = void_share;
		s.depth_m = 0.044;
		s.rho = 970.0;
		s.column_m = 0.051;
		s.mouth_m = 0.034;
		s.wall_fill = 0.44 / 0.95;
		s.wall_hz = lab::shell::wall("beaker", 250.0, s.wall_fill, 970.0).hz;
		Mixer m;
		m.set_volume(0.5, false);
		m.set_scene(Scene{{s}, {}, {}, {}});
		render(m, 0.5);
		const std::vector<float> x = render(m, 4.0);
		// its share under about 500 Hz (a one-pole low pass of the left channel) and its crest (peak over rms)
		double low = 0.0, all = 0.0, y = 0.0, peak = 0.0;
		const double a = 1.0 - std::exp(-2.0 * 3.14159265358979 * 500.0 / RATE);
		for (size_t i = 0; i < x.size(); i += 2) {
			y += a * (x[i] - y);
			low += y * y;
			all += static_cast<double>(x[i]) * x[i];
			peak = std::max(peak, std::abs(static_cast<double>(x[i])));
		}
		const double level = rms(x);
		return std::array<double, 3>{ 20.0 * std::log10(level), low / std::max(all, 1e-30), 20.0 * std::log10(peak / std::max(level, 1e-30)) };
	};
	const auto cold = at(6627.0, 97209.0, 71.0, false, 0.0004, 3.0e-4), song = at(18235.0, 81724.0, 40.7, false, 0.0006, 1.2e-3), rolling = at(31481.0, 1384.0, 0.39, true, 0.044, 0.15);
	MESSAGE("cold " << cold[0] << " dBFS, singing " << song[0] << ", rolling " << rolling[0] << "; under 500 Hz " << song[1] << " singing, " << rolling[1]
	                << " rolling; crest " << song[2] << " dB singing, " << rolling[2] << " rolling");
	CHECK(song[0] > cold[0] + 6.0);
	CHECK(song[0] < -12.0); // (not the 715 sample's -10)
	CHECK(rolling[0] < song[0] - 3.0); // (request 279: the rolling boil under the song, as the kettles)
	CHECK(rolling[1] > 2.0 * song[1]); // (the references: open pans' energy under 500 Hz at the boil)
	CHECK(rolling[2] > 12.0); // (their crest, 14 to 16 dB: single bursts heard)
}

TEST_CASE("sound: a blow on glass rings its wall's modes and dies away; a harder contact rings it brighter; a full vessel rings lower and shorter (Stage 745)") {
	const auto struck = [](double fill, double contact_s, std::vector<float> &out) {
		Source s;
		s.id = "beaker";
		s.rho = 1000.0;
		s.wall_fill = fill;
		s.wall_hz = lab::shell::wall("beaker", 250.0, fill, 1000.0).hz;
		Strike k;
		k.id = "beaker";
		k.pa_s = data().strike_pa_s;
		k.contact_s = contact_s;
		k.weight = { 1.0, 1.0, 1.0, 1.0 };
		Mixer m;
		m.set_volume(1.0, false);
		m.set_scene(Scene{{s}, {k}, {}, {}});
		out = render(m, 0.5);
		m.set_scene(Scene{});
		const std::vector<float> rest = render(m, 4.0);
		return std::pair{ rms(out), all_zero(std::vector<float>(rest.end() - 9600, rest.end())) };
	};
	// the share of a sound's energy over 4 kHz, by a first difference (a rough high pass: brighter, more of it)
	const auto bright = [](const std::vector<float> &x) {
		double hi = 0.0, all = 0.0;
		for (size_t i = 2; i < x.size(); i += 2) {
			const double d = static_cast<double>(x[i]) - x[i - 2];
			hi += d * d;
			all += static_cast<double>(x[i]) * x[i];
		}
		return hi / std::max(all, 1e-30);
	};
	std::vector<float> wood, glass, full;
	const auto [wood_rms, wood_dies] = struck(0.0, data().contact_wood_s, wood);
	const auto [glass_rms, glass_dies] = struck(0.0, data().contact_glass_s, glass);
	const auto [full_rms, full_dies] = struck(1.0, data().contact_wood_s, full);
	MESSAGE("set down empty on wood " << 20.0 * std::log10(wood_rms) << " dBFS, on glass " << 20.0 * std::log10(glass_rms) << ", full on wood " << 20.0 * std::log10(full_rms));
	CHECK(wood_rms > 0.0);
	CHECK(wood_dies);
	CHECK(glass_dies);
	CHECK(full_dies);
	CHECK(bright(glass) > bright(wood));
	CHECK(full_rms < wood_rms); // (its liquid damps it)
}

TEST_CASE("sound: a beaker set down on the bench is heard as its glass; carried and not yet set down, it is not (Stage 745)") {
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [10, 7], "contents": {}}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	std::vector<float> out(2 * 800);
	const auto frame = [&]() {
		ui->frame(1.0 / 60.0);
		ui->sound(out.data(), 800, RATE);
		return rms(out);
	};
	for (int k = 0; k < 10; ++k) {
		CHECK(frame() == 0.0);
	}
	float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
	REQUIRE(ui->locate("item:beaker", x0, y0));
	REQUIRE(ui->locate("square:18,7", x1, y1));
	ui->pointer(x0, y0, true);
	frame();
	for (int k = 1; k <= 10; ++k) {
		ui->pointer(x0 + (x1 - x0) * static_cast<float>(k) / 10.0f, y0 + (y1 - y0) * static_cast<float>(k) / 10.0f, true);
		CHECK(frame() == 0.0); // (in the hand: no blow yet)
	}
	ui->pointer(x1, y1, false);
	double heard = 0.0;
	for (int k = 0; k < 60; ++k) {
		heard = std::max(heard, frame());
	}
	CHECK(heard > 0.0);
	for (int k = 0; k < 300; ++k) {
		frame();
	}
	CHECK(all_zero(out)); // (it rings out)
}

TEST_CASE("sound: a flame's roar grows with its heat and as it premixes; a shorter flame roars higher; a struck-back flame rings its barrel's quarter wave (Stage 769)") {
	CHECK(roar_pa(0.0, 1.0) == 0.0);
	CHECK(roar_pa(1000.0, 1.0) > roar_pa(500.0, 1.0));
	CHECK(roar_pa(1000.0, 1.0) > roar_pa(1000.0, 0.0));
	CHECK(roar_pa(1000.0, 1.0) / roar_pa(250.0, 1.0) == doctest::Approx(2.0)); // (its power as its heat: its pressure as the root)
	CHECK(roar_hz(0.06) > roar_hz(0.12));
	CHECK(roar_hz(0.0) == 0.0);
	CHECK(barrel_hz(0.1, 293.15) == doctest::Approx(data().air_sound / 0.4));
	MESSAGE("a 1 kW flame: " << 20.0 * std::log10(roar_pa(1000.0, 1.0) / 2e-5) << " dB SPL open, " << 20.0 * std::log10(roar_pa(1000.0, 0.0) / 2e-5) << " shut; 6 cm tall "
	                         << roar_hz(0.06) << " Hz, 12 cm " << roar_hz(0.12) << " Hz; its barrel " << barrel_hz(0.1, 1250.0) << " Hz");
}

TEST_CASE("sound: a burner's flame roars at its own pitch and falls to exact silence when its gas is shut; a yellow flame flickers, a blue one does not; a pop is heard (Stage 769)") {
	const auto burner = [](double air) {
		Source s;
		s.id = "burner";
		s.flame_w = 1000.0;
		s.flame_air = air;
		s.roar_hz = roar_hz(air > 0.5 ? 0.06 : 0.12);
		s.flicker_hz = 12.0;
		s.gas_mol_s = 1.2e-3;
		return s;
	};
	// how much its level swings from one 1/48 s to the next (a flicker of 12 Hz: four windows a cycle)
	const auto swing = [](const std::vector<float> &x) {
		const size_t w = 2 * RATE / 48;
		std::vector<double> lv;
		for (size_t i = 0; i + w <= x.size(); i += w) {
			lv.push_back(rms(std::vector<float>(x.begin() + static_cast<std::ptrdiff_t>(i), x.begin() + static_cast<std::ptrdiff_t>(i + w))));
		}
		double mean = 0.0, var = 0.0;
		for (const double l : lv) {
			mean += l / static_cast<double>(lv.size());
		}
		for (const double l : lv) {
			var += (l - mean) * (l - mean) / static_cast<double>(lv.size());
		}
		return std::sqrt(var) / mean;
	};
	Mixer blue, yellow;
	blue.set_volume(0.5, false);
	yellow.set_volume(0.5, false);
	blue.set_scene(Scene{ { burner(1.0) }, {}, {}, {} });
	yellow.set_scene(Scene{ { burner(0.0) }, {}, {}, {} });
	render(blue, 0.5);
	render(yellow, 0.5);
	const std::vector<float> b = render(blue, 4.0), y = render(yellow, 4.0);
	MESSAGE("a roaring blue Bunsen " << 20.0 * std::log10(rms(b)) << " dBFS, a yellow one " << 20.0 * std::log10(rms(y)) << "; their level's swing " << swing(b) << ", " << swing(y));
	CHECK(rms(b) > rms(y));
	CHECK(swing(y) > 1.5 * swing(b));
	CHECK(20.0 * std::log10(rms(b)) < -20.0);
	CHECK(20.0 * std::log10(rms(b)) > -50.0);
	blue.set_scene(Scene{});
	render(blue, 3.0);
	CHECK(all_zero(render(blue, 0.5)));
	CHECK(blue.silent());
	// a pop on a burning burner (its volume and its roar risen first)
	Mixer m;
	m.set_volume(0.5, false);
	m.set_scene(Scene{ { burner(1.0) }, {}, {}, {} });
	const std::vector<float> before = render(m, 1.0);
	m.set_scene(Scene{ { burner(1.0) }, {}, { Pop{ "burner", data().pop_pa, 0.0 } }, {} });
	const std::vector<float> lit = render(m, 0.05);
	m.set_scene(Scene{ { burner(1.0) }, {}, {}, {} });
	const std::vector<float> after = render(m, 0.5);
	MESSAGE("a pop " << 20.0 * std::log10(rms(lit)) << " dBFS over 50 ms, its roar " << 20.0 * std::log10(rms(after)));
	CHECK(rms(lit) > 2.0 * rms(after));
}

TEST_CASE("sound: a Bunsen on the bench is heard while its gas burns, its lighting a pop, and the bench falls silent when its valve is shut (Stage 769)") {
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25, "at": [10, 7]}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	std::vector<float> out(2 * 800);
	const auto frame = [&]() {
		ui->frame(1.0 / 60.0);
		ui->sound(out.data(), 800, RATE);
		return rms(out);
	};
	for (int k = 0; k < 10; ++k) {
		CHECK(frame() == 0.0);
	}
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 1})", why), why);
	double first = 0.0, later = 0.0;
	for (int k = 0; k < 120; ++k) {
		const double l = frame();
		first = k < 6 ? std::max(first, l) : first;
		later = k >= 60 ? std::max(later, l) : later;
	}
	const lab::LabView v = ui->lab().view();
	for (const lab::ItemView &i : v.items) {
		if (i.id == "burner") {
			CAPTURE(i.released_w);
			CAPTURE(i.gas_mol_s);
			CHECK(i.gas_mol_s > 0.0);
		}
	}
	CHECK(later > 0.0);
	CHECK(first > later); // (its lighting's pop over its roar)
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 0})", why), why);
	for (int k = 0; k < 300; ++k) {
		frame();
	}
	CHECK(all_zero(out));
}

TEST_CASE("sound: a gas burner roars by Smith and Kilham's law: a Bunsen wide open as Stage 769 heard it, turned down as its flow's square, a Meker's laminar holes softer, higher (Stage 842)") {
	struct Heard {
		double db = 0.0, w = 0.0, mol_s = 0.0;
	};
	const auto hear = [](const std::string &make, double valve) {
		std::string why;
		const std::string own = make.empty() ? "" : R"("make": ")" + make + R"(", )";
		auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
			{"id": "burner", "kind": "burner", )" + own + R"("celsius": 1927, "conductance": 0.25, "at": [28, 24]}]})", why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": )" + std::to_string(valve) + "}", why), why);
		std::vector<float> out(2 * 800);
		double sum = 0.0;
		int n = 0;
		for (int k = 0; k < 240; ++k) {
			ui->frame(1.0 / 60.0);
			ui->sound(out.data(), 800, RATE);
			if (k >= 120) {
				const double r = rms(out);
				sum += r * r;
				++n;
			}
		}
		Heard h;
		h.db = 10.0 * std::log10(sum / n);
		for (const lab::ItemView &i : ui->lab().view().items) {
			if (i.id == "burner") {
				h.w = i.released_w;
				h.mol_s = i.gas_mol_s;
			}
		}
		return h;
	};
	const Heard open = hear("", 1.0), half = hear("", 0.5), meker = hear("meker", 1.0);
	MESSAGE("a Bunsen wide open " << open.db << " dBFS (" << open.w << " W, " << open.mol_s << " mol/s), half " << half.db << " (" << half.w << " W), a Meker " << meker.db << " (" << meker.w << " W, " << meker.mol_s << " mol/s)");
	CHECK(open.w == doctest::Approx(data().roar_at_w).epsilon(0.02)); // (the heat 769's level was heard at)
	CHECK(half.db < open.db - 4.0); // (its roar's power as its flow's square: 6 dB down, its hiss as well)
	CHECK(meker.db < open.db);
	namespace ff = lab::flame_field;
	for (const char *k : {"bunsen", "meker"}) { // (for the samples: each flame's height, its roar's peak, its flicker)
		const ff::Box b = ff::box_at(*ff::kind(k), ff::Point(1.0, 1.0), 0.0), h = ff::box_at(*ff::kind(k), ff::Point(0.6, 1.0), 0.0);
		MESSAGE(std::string(k) << ": " << b.height_m << " m tall, its roar " << roar_hz(b.height_m) << " Hz, at 0.6 " << roar_hz(h.height_m) << " Hz; its flicker " << ff::flicker_hz(k) << " Hz");
	}
}

// (Stage 812) the loudest frame after a vessel of the palette's is carried and set down on the bench, and its wall's
// glass, g (Stage 965: a beaker set down is what a salt's tip is heard beside)
static std::pair<double, double> set_down(const char *item) {
	std::string why;
	auto ui = lab::Ui::open(std::string(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [)") + item + "]}", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	std::vector<float> out(2 * 800);
	const auto frame = [&]() {
		ui->frame(1.0 / 60.0);
		ui->sound(out.data(), 800, RATE);
		return rms(out);
	};
	for (int k = 0; k < 10; ++k) {
		frame();
	}
	const lab::LabView v = ui->lab().view();
	double wall = 0.0;
	for (const lab::ItemView &i : v.items) {
		wall = i.id == "v" ? i.wall_g : wall;
	}
	float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
	REQUIRE(ui->locate("item:v", x0, y0));
	REQUIRE(ui->locate("square:18,7", x1, y1));
	ui->pointer(x0, y0, true);
	frame();
	for (int k = 1; k <= 10; ++k) {
		ui->pointer(x0 + (x1 - x0) * static_cast<float>(k) / 10.0f, y0 + (y1 - y0) * static_cast<float>(k) / 10.0f, true);
		frame();
	}
	ui->pointer(x1, y1, false);
	double heard = 0.0;
	for (int k = 0; k < 60; ++k) {
		heard = std::max(heard, frame());
	}
	return std::pair<double, double>{ heard, wall };
}

// (Stage 980) the samples (left ear) from a vessel's release on the bench on, after it is carried there at a person's pace
static std::vector<float> set_down_heard(const char *item) {
	std::string why;
	auto ui = lab::Ui::open(std::string(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [)") + item + "]}", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	std::vector<float> out(2 * 800), left;
	const auto frame = [&](bool keep) {
		ui->frame(1.0 / 60.0);
		ui->sound(out.data(), 800, RATE);
		for (size_t n = 0; keep && n < 800; ++n) {
			left.push_back(out[2 * n]);
		}
	};
	for (int k = 0; k < 10; ++k) {
		frame(false);
	}
	float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
	REQUIRE(ui->locate("item:v", x0, y0));
	REQUIRE(ui->locate("square:18,7", x1, y1));
	ui->pointer(x0, y0, true);
	frame(false);
	for (int k = 1; k <= 10; ++k) {
		ui->pointer(x0 + (x1 - x0) * static_cast<float>(k) / 10.0f, y0 + (y1 - y0) * static_cast<float>(k) / 10.0f, true);
		frame(false);
	}
	ui->pointer(x1, y1, false);
	for (int k = 0; k < 30; ++k) {
		frame(true);
	}
	return left;
}

TEST_CASE("sound: a beaker set down is heard on the physical scale: its own stop's knock (a sphere of its size, its acceleration noise) and its glass's ring after it, the ring as recordings of glass set down hear it beside the knock (Stage 980)") {
	const std::vector<float> x = set_down_heard(R"({"id": "v", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [10, 7], "contents": {}})");
	size_t at = 0;
	for (size_t n = 0; n < x.size(); ++n) {
		at = std::abs(x[n]) > std::abs(x[at]) ? n : at;
	}
	const double knock = std::abs(x[at]);
	const size_t ms = RATE / 1000;
	REQUIRE(at + 40 * ms < x.size());
	double ring = 0.0;
	for (size_t n = at + 10 * ms; n < at + 40 * ms; ++n) {
		ring += static_cast<double>(x[n]) * static_cast<double>(x[n]) / static_cast<double>(30 * ms);
	}
	const double ring_db = 10.0 * std::log10(ring) - 20.0 * std::log10(knock);
	double knock_s = 0.0;
	const double pa = knock_pa(250e-6, std::sqrt(2.0 * 9.80665 * 0.01), 5e-4, &knock_s);
	MESSAGE("an empty 250 mL beaker set down on wood: its knock " << pa << " Pa at 0.5 m over " << knock_s * 1e3 << " ms, heard at " << 20.0 * std::log10(knock) << " dBFS (left ear); its ring 10 to 40 ms after it " << ring_db << " dB under the knock's peak");
	CHECK(pa == doctest::Approx(1.04).epsilon(0.05)); // (rho0 a^3 cos U'' / (2 r c), a 3.9 cm, U'' 8.7e6 m/s^3)
	// (four CC0 recordings' clean set-downs, measured as here: -13 dB the median, -7 to -23. Past a drive whose ring's
	// first swing passes the knock, the measure tends to the ring's own (its first swing over its later rms, -13 dB):
	// what the recordings fix is a ring at least as large as the knock, not its drive; the drive is where its first
	// swing is the knock's)
	CHECK(ring_db > -23.0);
	CHECK(ring_db < -7.0);
}

// (Stage 1810) what the louder ear hears (Pa: at so low a volume no limiter works) from a vessel `v` carried at a person's pace and
// set down by hand: on the bench, in the beaker `big` (by the menu's "stand it in"), or on the burner `burner`'s stand, where it stood
// before. Nothing where it will not go there
enum class On { bench, glass, stand };
static std::vector<double> placed_heard(const std::string &items, On on) {
	constexpr double VOLUME = 0.05;
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [)" + items + "]}", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->set_settings(R"({"format": "chem-settings/1", "volume": )" + std::to_string(VOLUME) + "}", why), why);
	ui->whole_view();
	std::vector<float> out(2 * 800);
	std::array<std::vector<double>, 2> ears;
	const auto frames = [&](int count, bool keep) {
		for (int k = 0; k < count; ++k) {
			ui->frame(1.0 / 60.0);
			ui->sound(out.data(), 800, RATE);
			for (size_t n = 0; keep && n < out.size(); ++n) {
				ears[n % 2].push_back(std::atanh(static_cast<double>(out[n])) * data().full_scale_pa / (VOLUME * VOLUME));
			}
		}
	};
	const auto click = [&](float x, float y, int mods) {
		ui->pointer(x, y, true, mods);
		ui->pointer(x, y, false, mods);
	};
	float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
	const auto carry = [&]() {
		for (int k = 1; k <= 20; ++k) {
			ui->pointer(x0 + (x1 - x0) * static_cast<float>(k) / 20.0f, y0 + (y1 - y0) * static_cast<float>(k) / 20.0f, false);
			frames(1, false);
		}
	};
	frames(5, false);
	if (on == On::stand) {
		REQUIRE(ui->locate("item:burner", x0, y0));
		REQUIRE(ui->locate("item:v", x1, y1));
		click(x0, y0, 0);
		carry();
		click(x1, y1, 0);
		frames(40, false);
	}
	REQUIRE(ui->locate("item:v", x0, y0));
	REQUIRE(ui->locate(on == On::bench ? "square:34,15" : on == On::glass ? "item:big" : "item:burner", x1, y1));
	click(x0, y0, 0);
	carry();
	click(x1, y1, on == On::glass ? lab::Ui::ModRight : 0);
	if (on == On::glass) {
		frames(5, false);
		if (!ui->locate("panel:stand", x1, y1)) {
			return {};
		}
		click(x1, y1, 0);
	}
	frames(60, true);
	int under = -1;
	std::string in;
	const lab::LabView seen = ui->lab().view();
	for (const lab::ItemView &v : seen.items) {
		in = v.id == "v" ? v.stands_in : in;
		under = v.id == "burner" ? v.under : under;
	}
	if ((in == "big") != (on == On::glass) || (under >= 0) != (on == On::stand)) {
		return {};
	}
	const auto most = [](const std::vector<double> &x) { return std::abs(*std::max_element(x.begin(), x.end(), [](double l, double r) { return std::abs(l) < std::abs(r); })); };
	return most(ears[0]) >= most(ears[1]) ? ears[0] : ears[1];
}

static size_t loudest(const std::vector<double> &x) {
	size_t at = 0;
	for (size_t n = 0; n < x.size(); ++n) {
		at = std::abs(x[n]) > std::abs(x[at]) ? n : at;
	}
	return at;
}

TEST_CASE("sound: what is set down weighs its glass once: a 100 g beaker 100 g and its air, with 50 g of sand and 60 g of water 210 g (Stage 1810)") {
	const auto weighs = [](const char *contents) {
		std::string why;
		auto l = lab::Lab::open(std::string(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
			{"id": "v", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [10, 7], "contents": )") + contents + "}]}", why);
		REQUIRE_MESSAGE(l != nullptr, why);
		const lab::LabView seen = l->view();
		for (const lab::ItemView &v : seen.items) {
			if (v.id == "v") {
				// (the trap: its glass stands among its contents' rows too)
				CHECK(std::any_of(v.contents.begin(), v.contents.end(), [](const lab::SubstanceView &s) { return s.wall && s.g > 99.0; }));
				return lab::set_down_g(v);
			}
		}
		return 0.0;
	};
	CHECK(weighs("{}") == doctest::Approx(100.3).epsilon(0.002)); // (250 mL of air: 0.3 g)
	CHECK(weighs(R"({"quartz": {"g": 50, "particles": 50000}, "water": {"g": 60}})") == doctest::Approx(210.2).epsilon(0.002));
}

TEST_CASE("sound: a beaker standing still is not knocked as if set down: what is set into it alone stops (Stage 1810)") {
	// (a beaker of 1 g of glass: its blow, and both rings with it, next to nothing; what is heard is the knocks, which go by size)
	const char *light = R"({"id": "v", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 1, "at": [8, 7], "contents": {}})";
	const auto peak = [](const std::vector<double> &x) { return x.empty() ? 0.0 : std::abs(x[loudest(x)]); };
	const double alone = peak(placed_heard(light, On::bench));
	const double into = peak(placed_heard(std::string(light) + R"(, {"id": "big", "kind": "vessel", "glassware": "beaker", "volume_ml": 1000, "wall": "glass", "wall_g": 350, "at": [34, 15], "contents": {}})", On::glass));
	REQUIRE(alone > 0.0);
	double s = 0.0;
	const double wood = knock_pa(50e-6, data().hand_m_s, touch_s(1e-3, data().hand_m_s, Ground::wood), &s), touch = touch_s(1e-3, data().hand_m_s, Ground::glass);
	const double own = knock_pa(50e-6, data().hand_m_s, touch, &s) / wood, still = knock_pa(1000e-6, data().hand_m_s, touch, &s) / wood;
	MESSAGE("a light 50 mL beaker set into a 1000 mL one, its peak over its peak on the bench: " << into / alone << " (its own knock on glass over on wood: " << own << "; the still one's, were it set down: " << still << ")");
	CHECK(into / alone > 0.6 * own);
	CHECK(into / alone < 1.7 * own);
}

TEST_CASE("sound: glass touches glass as long as Hertz's law has it: longer the heavier, shorter the faster and on steel; a hand's set-down is slower than the fall a grain is measured by (Stage 1810)") {
	// (He and Wettlaufer, Soft Matter 10, 2264, 2014, eq. 1a: 100 g on a 2 mm foot, E* of borosilicate on itself 32.8 GPa, at 0.1 m/s)
	const double e = 63e9 / (2.0 * (1.0 - 0.04));
	CHECK(touch_s(0.1, 0.1, Ground::glass) == doctest::Approx(2.8683 * std::pow(0.01 / (2e-3 * e * e * 0.1), 0.2)).epsilon(1e-3));
	CHECK(touch_s(0.2, 0.1, Ground::glass) / touch_s(0.1, 0.1, Ground::glass) == doctest::Approx(std::pow(2.0, 0.4)));
	CHECK(touch_s(0.1, 0.2, Ground::glass) / touch_s(0.1, 0.1, Ground::glass) == doctest::Approx(std::pow(2.0, -0.2)));
	CHECK(touch_s(0.1, 0.1, Ground::steel) < touch_s(0.1, 0.1, Ground::glass));
	CHECK(touch_s(data().set_down_g * 1e-3, data().hand_m_s, Ground::wood) == doctest::Approx(data().contact_wood_s)); // (as the user heard it)
	CHECK(touch_s(0.2, 0.1, Ground::wood) / touch_s(0.1, 0.1, Ground::wood) == doctest::Approx(std::pow(2.0, 0.4)));
	CHECK(data().hand_m_s < std::sqrt(2.0 * 9.80665 * data().set_down_cm * 1e-2));
}

// ctest: parts 6
TEST_CASE("sound: no placing is louder than 16 sone at its loudest (ISO 532-1), nor reaches the limiter at the volume the game starts with: every vessel of the palette, empty and full of water, on the bench, in a beaker, on a burner's stand (Stage 1810)") {
	constexpr double MOST_SONE = 16.0; // (set 2027-01-01 before any figure was seen)
	std::ifstream file(std::string(CHEM_REPO_ROOT) + "/data/palette.json");
	std::vector<std::string> vessels;
	const std::function<void(const nlohmann::json &)> walk = [&](const nlohmann::json &j) {
		if (j.is_object() && j.value("kind", nlohmann::json()) == "vessel" && j.contains("glassware") && j.contains("wall_g")) {
			nlohmann::json v = { { "id", "v" }, { "kind", "vessel" }, { "at", { 10, 7 } } };
			for (const char *k : { "glassware", "volume_ml", "wall", "wall_g" }) {
				v[k] = j.at(k);
			}
			for (const double share : { 0.0, 0.8 }) {
				v.erase("contents"); // (empty: none told, as the palette's)
				if (share > 0.0) {
					if (v.at("glassware") == "gas_syringe" || v.at("glassware") == "thermometer") {
						continue; // (its plunger pushed in: it holds no water; a thermometer comes filled)
					}
					v["contents"]["water"] = { { "g", share * v.at("volume_ml").get<double>() } };
				}
				if (std::find(vessels.begin(), vessels.end(), v.dump()) == vessels.end()) {
					vessels.push_back(v.dump());
				}
			}
		} else if (j.is_structured()) {
			for (const nlohmann::json &k : j) {
				walk(k);
			}
		}
	};
	walk(nlohmann::json::parse(file));
	CHECK(vessels.size() >= 60);
	const double gain = std::pow(0.5, 2), limit = std::pow(10.0, data().limit_dbfs / 20.0) * data().full_scale_pa / gain; // (volume 0.5: a new player's)
	struct Place {
		On on;
		std::string name, with;
	};
	const Place places[] = { { On::bench, "bench", "" },
		{ On::glass, "glass", R"(, {"id": "big", "kind": "vessel", "glassware": "beaker", "volume_ml": 2000, "wall": "glass", "wall_g": 580, "at": [34, 15], "contents": {}})" },
		{ On::stand, "stand", R"(, {"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25, "at": [34, 15]})" } };
	std::map<std::string, std::vector<std::pair<double, std::string>>> heard; // (each place's, its loudness and its peak)
	int mine = 0;
	for (size_t n = 0; n < vessels.size(); ++n) {
		if (!part().mine(n)) {
			continue;
		}
		++mine;
		const nlohmann::json v = nlohmann::json::parse(vessels[n]);
		const std::string kind = v.at("glassware");
		// (Stage 1893) what does not stand in a 2 L beaker, and no other: what has an outlet or no foot, and the two too wide for it
		const bool goes_in = !(std::set<std::string>{ "dropper", "pipette", "burette", "filter_funnel", "filter_crucible", "separating_funnel", "bell_jar" }.contains(kind) || (kind == "beaker" && v.at("volume_ml") == 2000));
		for (const Place &p : places) {
			std::vector<double> x = placed_heard(vessels[n] + p.with, p.on);
			if (x.empty()) {
				CHECK_MESSAGE((p.on == On::glass && !goes_in), p.name << ": " << vessels[n]); // (not heard: it does not go there)
				continue;
			}
			CHECK_MESSAGE((p.on != On::glass || goes_in), p.name << ": " << vessels[n]);
			x.insert(x.begin(), static_cast<size_t>(RATE) / 10, 0.0);
			const std::vector<double> loud = iso532::loudness(x);
			const double sone = *std::max_element(loud.begin(), loud.end()), peak = std::abs(x[loudest(x)]);
			heard[p.name].push_back({ sone, std::to_string(peak) + " Pa, " + vessels[n] });
			CHECK_MESSAGE(peak > 0.0, vessels[n]);
			CHECK_MESSAGE(sone <= MOST_SONE, p.name << ": " << vessels[n]);
			CHECK_MESSAGE(peak < limit, p.name << ": " << vessels[n]);
		}
	}
	for (auto &[place, all] : heard) {
		std::sort(all.rbegin(), all.rend());
		MESSAGE("PLACED on the " << place << ": " << all.size() << " of " << mine << ", the loudest " << all.front().first << " sone, " << all.front().second);
	}
	CHECK(static_cast<int>(heard["bench"].size()) == mine);
	CHECK(static_cast<int>(heard["stand"].size()) == mine);
	CHECK(heard["glass"].size() > 0);
}

TEST_CASE("sound: a set-down's blow is its momentum: a test tube set down is softer than a beaker, its floor drumming (Stage 832)") {
	const auto [tube, tube_g] = set_down(R"({"id": "v", "kind": "vessel", "glassware": "test_tube", "volume_ml": 18, "wall": "glass", "wall_g": 25, "at": [10, 7], "contents": {}})");
	const auto [empty, empty_g] = set_down(R"({"id": "v", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [10, 7], "contents": {}})");
	const auto [full, full_g] = set_down(R"({"id": "v", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [10, 7], "contents": {"water": {"g": 200}}})");
	MESSAGE("set down: a test tube (" << tube_g << " g of glass) " << 20.0 * std::log10(tube) << " dBFS, a 250 mL beaker (" << empty_g << " g) " << 20.0 * std::log10(empty) << ", with 200 mL of water " << 20.0 * std::log10(full));
	CHECK(tube_g == doctest::Approx(25.0).epsilon(0.01));
	CHECK(empty_g == doctest::Approx(100.0).epsilon(0.01));
	CHECK(tube > 0.0);
	CHECK(empty > 0.0);
	CHECK(full > 0.0);
	CHECK(empty > tube); // (Stage 832: a beaker set down drums its floor; a test tube, light, rings only as it leans)
}

TEST_CASE("sound: glass that cracks is heard: a click and its wall struck where it cracked, then its crack's ticks as it grows; glass that does not crack is not (Stage 894)") {
	const auto hear = [](double hot_c, int &crack_frame) {
		std::string why;
		auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
			{"id": "hot", "at": [8, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "celsius": )" +
		                            std::to_string(hot_c) + R"(},
			{"id": "water", "at": [16, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80,
				"contents": {"water": {"g": 60}}}]})",
		                        why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		std::vector<float> out(2 * 800);
		for (int k = 0; k < 10; ++k) {
			ui->frame(1.0 / 60.0);
			ui->sound(out.data(), 800, RATE);
		}
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "pour", "from": "water", "to": "hot", "all": true})", why), why);
		std::vector<double> levels;
		crack_frame = -1;
		for (int k = 0; k < 120; ++k) {
			ui->frame(1.0 / 60.0);
			ui->sound(out.data(), 800, RATE);
			levels.push_back(rms(out));
			for (const lab::ItemView &i : ui->lab().view().items) {
				if (i.id == "hot" && i.cracked && crack_frame < 0) {
					crack_frame = k;
				}
			}
		}
		std::ostringstream said;
		for (size_t k = 0; k < 30 && k < levels.size(); ++k) {
			said << " " << 20.0 * std::log10(std::max(levels[k], 1e-12));
		}
		MESSAGE("its levels, frame by frame, dBFS:" << said.str());
		return levels;
	};
	int cracked_at = -1, whole_at = -1;
	const std::vector<double> cracked = hear(250.0, cracked_at), whole = hear(50.0, whole_at);
	REQUIRE(cracked_at >= 0);
	CHECK(whole_at < 0);
	const double at = *std::max_element(cracked.begin() + cracked_at, cracked.begin() + std::min<int>(cracked_at + 3, 120));
	// its crack's ticks: the frames over its growth (0.3 s) rising again over the one before, its ring dying between
	int rises = 0;
	for (int k = cracked_at + 2; k < std::min<int>(cracked_at + 24, 120); ++k) {
		rises += cracked[static_cast<size_t>(k)] > 1.2 * cracked[static_cast<size_t>(k - 1)] ? 1 : 0;
	}
	const double whole_most = *std::max_element(whole.begin(), whole.end());
	MESSAGE("cracked at frame " << cracked_at << ": " << 20.0 * std::log10(at) << " dBFS, " << rises << " rises as it grows; poured (all at once) into glass that holds, at most " << whole_most);
	CHECK(at > 1e-3);         // (over 60 dB under full scale)
	CHECK(rises >= 2);        // (its ticks)
	CHECK(whole_most == 0.0); // (the same pour into glass that holds: nothing)
}

TEST_CASE("sound: at a person's pace, a stopper pulled out of a flask by hand is heard: the air under it rushing in as it clears its neck, the flask's column ringing after; pushed back in, its knock on the brim; then silence (Stage 1011)") {
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "flask", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "conical_flask", "wall_g": 100, "at": [10, 7], "contents": {"water": {"g": 100}}},
		{"id": "stopper", "kind": "stopper", "wall": "latex", "wall_g": 8, "hold_n": 30, "loss": 0.1, "at": [16, 7]}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "attach", "item": "stopper", "to": "flask"})", why), why);
	std::vector<float> out(2 * 800);
	const auto peak = [&]() {
		ui->frame(1.0 / 60.0);
		ui->sound(out.data(), 800, RATE);
		double most = 0.0;
		for (const float x : out) {
			most = std::max(most, static_cast<double>(std::abs(x)));
		}
		return most;
	};
	double quiet = 0.0;
	for (int k = 0; k < 120; ++k) {
		quiet = peak(); // (the push-in's ring gone)
	}
	const auto shut = [&]() {
		for (const lab::ItemView &v : ui->lab().view().items) {
			if (v.id == "flask") {
				return v.shut;
			}
		}
		return false;
	};
	REQUIRE(shut());
	// pulled: the stopper taken up, carried away over a third of a second, set down on a free square (it comes off its
	// flask as it is set down there)
	float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
	REQUIRE(ui->locate("item:stopper", x0, y0));
	REQUIRE(ui->locate("square:18,7", x1, y1));
	ui->pointer(x0, y0, false); // (taken up by a click, carried, set down by a click: the screen's carry)
	ui->pointer(x0, y0, true);
	ui->pointer(x0, y0, false);
	peak();
	for (int k = 1; k <= 20; ++k) {
		ui->pointer(x0 + (x1 - x0) * static_cast<float>(k) / 20.0f, y0 + (y1 - y0) * static_cast<float>(k) / 20.0f, false);
		peak();
	}
	ui->pointer(x1, y1, true);
	ui->pointer(x1, y1, false);
	double pulled = 0.0;
	for (int k = 0; k < 10; ++k) {
		pulled = std::max(pulled, peak());
	}
	REQUIRE_FALSE(shut());
	// by the law: a 250 mL flask's 150 mL of air, its neck's 1.5 cm slid out sealed, then let in
	const lab::glass::Vessel *g = lab::glass::find("conical_flask", 250.0);
	REQUIRE(g != nullptr);
	const double r = 0.5 * g->mouth() * 1e-2, swept = 3.14159265358979323846 * r * r * 0.015, v = 150e-6;
	const double under = 101325.0 * std::pow(v / (v + swept), 1.4);
	const double m3 = (v + swept) * (1.0 - std::pow(under / 101325.0, 1.0 / 1.4));
	const double seconds = pulled_s(m3, 101325.0 - under, r);
	MESSAGE("pulled: " << m3 * 1e6 << " mL let in over " << seconds * 1e3 << " ms (" << (101325.0 - under) * 1e-3 << " kPa under), " << release_pa(m3, seconds) << " Pa at 0.5 m; its peak sample " << pulled << " (" << quiet << " before)");
	CHECK(pulled > 0.1); // (some 90 dB SPL at 0.5 m by the law: plainly heard at the opening view's 2 m)
	CHECK(pulled > 100.0 * std::max(quiet, 1e-6));
	std::vector<float> after(2 * 48000);
	for (int k = 0; k < 120; ++k) {
		peak();
	}
	ui->sound(after.data(), 48000, RATE);
	CHECK(check_AU1(after.data(), 48000, 48000).empty());
}

TEST_CASE("sound: a stoppered flask heated till its stopper pops is heard popping: its gas let out as the stopper clears its grip, a pulse over the burner's roar, its column ringing after (Stage 959)") {
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "flask", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "conical_flask", "wall_g": 100, "at": [10, 7], "contents": {"water": {"g": 100}}},
		{"id": "stopper", "kind": "stopper", "wall": "latex", "wall_g": 8, "hold_n": 30, "loss": 0.1},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "attach", "item": "stopper", "to": "flask"})", why), why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "heat", "burner": "burner", "vessel": "flask"})", why), why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 1})", why), why);
	const auto flask = [&] {
		for (const lab::ItemView &v : ui->lab().view().items) {
			if (v.id == "flask") {
				return v;
			}
		}
		return lab::ItemView{};
	};
	const double gives = flask().gives_way_kpa;
	for (const lab::ItemView &v : ui->lab().view().items) {
		if (v.id == "stopper") {
			CHECK(v.wall_g == doctest::Approx(8.0).epsilon(0.01)); // (its own mass, as its view gives it)
		}
	}
	for (int s = 0; s < 900 && flask().pressure_kpa < gives - 4.0; ++s) {
		REQUIRE_MESSAGE(ui->lab().advance(60, why), why);
	}
	REQUIRE(flask().sealed);
	std::vector<float> out(2 * 800);
	double before = 0.0, popped = 0.0, kpa = 0.0, gas_ml = 0.0;
	bool open = false;
	for (int k = 0; k < 60 * 120 && !open; ++k) {
		kpa = flask().pressure_kpa;
		gas_ml = flask().gas_ml;
		ui->frame(1.0 / 60.0);
		ui->sound(out.data(), 800, RATE);
		double peak = 0.0;
		for (const float x : out) {
			peak = std::max(peak, static_cast<double>(std::abs(x)));
		}
		open = !flask().sealed;
		(open ? popped : before) = peak;
	}
	REQUIRE(open);
	const double m3 = released_m3(gas_ml * 1e-6, kpa * 1e3, 101325.0), seconds = stopper_out_s(8e-3, kpa * 1e3 - 101325.0, 0.0161);
	MESSAGE("popped at " << kpa << " kPa, " << gas_ml << " mL of gas: " << m3 * 1e6 << " mL let out over " << seconds * 1e3 << " ms, " << release_pa(m3, seconds) << " Pa at 0.5 m; the frame's peak sample " << popped << " (the roar's before it " << before << ")");
	CHECK(m3 * 1e6 == doctest::Approx(gas_ml * (std::pow(kpa / 101.325, 1.0 / 1.4) - 1.0)).epsilon(0.02));
	CHECK(popped > 4.0 * before); // (heard over the roar: 12 dB)
	CHECK(popped <= 0.8913); // (the inbox's q634 B: physical, its peak brought down to -1 dBFS by the limiter)
	CHECK(popped > 0.85);
}

// (Stage 948) the left ear's sound and the right's over some frames: each's rms, and the lag (samples) by which the
// right ear's follows the left's (their cross-correlation's peak within a head's 0.6 ms; negative: the right's first)
struct Heard {
	double left = 0.0, right = 0.0;
	int lag = 0;
};
static Heard ears_heard(lab::Ui &ui, int frames, const std::function<void(int)> &each = {}) {
	std::vector<float> out(2 * 800), all;
	for (int k = 0; k < frames; ++k) {
		if (each) {
			each(k);
		}
		ui.frame(1.0 / 60.0);
		ui.sound(out.data(), 800, RATE);
		all.insert(all.end(), out.begin(), out.end());
	}
	Heard h;
	const size_t n = all.size() / 2;
	for (size_t i = 0; i < n; ++i) {
		h.left += static_cast<double>(all[2 * i]) * all[2 * i];
		h.right += static_cast<double>(all[2 * i + 1]) * all[2 * i + 1];
	}
	h.left = std::sqrt(h.left / static_cast<double>(n));
	h.right = std::sqrt(h.right / static_cast<double>(n));
	double best = -1.0e300;
	for (int lag = -30; lag <= 30; ++lag) {
		double c = 0.0;
		for (size_t i = 30; i + 30 < n; ++i) {
			c += static_cast<double>(all[2 * i]) * all[2 * static_cast<size_t>(static_cast<long>(i) + lag) + 1];
		}
		if (c > best) {
			best = c;
			h.lag = lag;
		}
	}
	return h;
}

TEST_CASE("sound: at a person's pace, the cursor moved across the bench while a burner roars: heard from its right, then ahead, then from its left, never a step; a beaker poured into another at half tilt heard from two metres (Stage 948)") {
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "from", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [3, 7], "contents": {"water": {"g": 200}}},
		{"id": "into", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [20, 7], "contents": {"water": {"g": 10}}},
		{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [12, 7], "contents": {"water": {"g": 150}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "heat", "burner": "burner", "vessel": "beaker"})", why), why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 1})", why), why);
	const float y = 440.0f + 0.5f * static_cast<float>(lab::glass::BENCH_H_PX), x0 = 401.0f, x1 = 400.0f + static_cast<float>(lab::glass::BENCH_W_PX) - 1.0f;
	ui->pointer(x0, y, false);
	ears_heard(*ui, 60); // (its roar risen)
	// four seconds from the bench's left end to its right, a frame's move at a time; each sixth of a second's lag and
	// balance: two metres out, the bench spans some 25 degrees, heard by when it reaches each ear (up to 0.1 ms, 5
	// samples), its levels a few tenths of a decibel apart
	std::vector<int> lags;
	std::vector<double> balance;
	for (int w = 0; w < 24; ++w) {
		const Heard h = ears_heard(*ui, 10, [&](int k) {
			const double u = (w * 10 + k) / 239.0;
			ui->pointer(static_cast<float>(x0 + (x1 - x0) * u), y, false);
		});
		REQUIRE(h.left > 0.0);
		lags.push_back(h.lag);
		balance.push_back(20.0 * std::log10(h.right / h.left));
	}
	std::ostringstream said;
	for (size_t i = 0; i < lags.size(); ++i) {
		said << " " << lags[i] << " (" << std::round(balance[i] * 10.0) / 10.0 << ")";
	}
	MESSAGE("the right ear's lag behind the left, samples (its level over the left's, dB), as the cursor crosses:" << said.str());
	CHECK(lags.front() < -2); // (the burner on the cursor's right: the right ear first)
	CHECK(lags.back() > 2); // (on its left)
	for (size_t i = 1; i < lags.size(); ++i) {
		CHECK(std::abs(lags[i] - lags[i - 1]) <= 2); // (SM1: no step)
		CHECK(std::abs(balance[i] - balance[i - 1]) < 1.0);
	}
	// the burner off; the beaker poured at half tilt (its stream at about 10 mL/s), the cursor over the bench's middle
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 0})", why), why);
	ui->pointer(0.5f * (x0 + x1), y, false);
	ears_heard(*ui, 120);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "hold", "item": "from", "over": "into"})", why), why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "pour", "from": "from", "rate": 0.6})", why), why);
	const Heard pour = ears_heard(*ui, 120);
	double ml_s = 0.0;
	for (const lab::ItemView &i : ui->lab().view().items) {
		ml_s = i.id == "from" ? i.pours_ml_s : ml_s;
	}
	MESSAGE("poured at " << ml_s << " mL/s, heard at " << 20.0 * std::log10(pour.left) << " and " << 20.0 * std::log10(pour.right) << " dBFS (left, right), the right ear " << -pour.lag << " samples first");
	CHECK(ml_s > 5.0);
	CHECK(pour.left > 0.0);
	CHECK(pour.lag < 0); // (the beaker it lands in stands right of the cursor)
}

TEST_CASE("sound: at a person's pace, zoomed in on a roaring burner's beaker from the experiment's opening view: heard nearer as a camera stands nearer, 6 dB a doubling of the zoom, never a step, no nearer than half a metre; the whole view farther, no farther than 4 m (Stage 978)") {
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [12, 7], "contents": {"water": {"g": 150}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "heat", "burner": "burner", "vessel": "beaker"})", why), why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 1})", why), why);
	float x = 0, y = 0; // (the experiment's opening view: the ears at 2 m)
	REQUIRE(ui->locate("item:beaker", x, y));
	ui->pointer(x, y, false);
	ears_heard(*ui, 60); // (its roar risen)
	// every 100 ms window's level (six frames, their power's mean), each notch at a window's start: a roar flickers a few
	// dB a frame, a window holds it to some 1 dB; an ear moved at once would put a notch's whole 6 dB between two windows,
	// a glide of 100 ms spreads it over three
	std::vector<double> windows, levels;
	const auto window = [&]() {
		double power = 0.0;
		for (int k = 0; k < 6; ++k) {
			const Heard h = ears_heard(*ui, 1);
			power += 0.5 * (h.left * h.left + h.right * h.right) / 6.0;
		}
		windows.push_back(10.0 * std::log10(power));
	};
	const auto settled = [&]() {
		double sum = 0.0;
		for (int k = 0; k < 5; ++k) {
			window();
			sum += std::pow(10.0, windows.back() / 10.0) / 5.0;
		}
		levels.push_back(10.0 * std::log10(sum));
	};
	settled();
	// three notches of the wheel at the pointer, each doubling the zoom, a second apart
	for (int notch = 0; notch < 3; ++notch) {
		ui->zoom(x, y, 2.0f);
		for (int k = 0; k < 5; ++k) {
			window();
		}
		settled();
	}
	// back to the whole view (its button: the view at once, the ears gliding after it): farther (as far as the opening
	// zoom, up to 4x, over 1), no farther than 4 m
	const size_t notched = windows.size();
	ui->whole_view();
	for (int k = 0; k < 5; ++k) {
		window();
	}
	settled();
	std::ostringstream said, each;
	for (const double l : levels) {
		said << " " << std::round(l * 10.0) / 10.0;
	}
	MESSAGE("the roar at the opening view, then zoomed 2x, 4x, 8x from it, then the whole view, dBFS:" << said.str());
	CHECK(levels[1] - levels[0] == doctest::Approx(6.0).epsilon(0.25)); // (2 m to 1 m: 1 / r, the room's reverberation aside)
	CHECK(levels[2] - levels[1] == doctest::Approx(6.0).epsilon(0.25)); // (1 m to 0.5 m)
	CHECK(std::abs(levels[3] - levels[2]) < 2.0); // (no nearer than 0.5 m: without the floor 6 dB more; the roar wanders some 1 dB a half second as its water heats)
	CHECK(levels[4] < levels[0] + 1.0); // (the whole view no nearer than the opening's 2 m)
	CHECK(levels[4] > levels[0] - 8.0); // (no farther than 4 m: 6 dB under 2 m, the wander aside)
	double most = 0.0;
	for (size_t i = 1; i < notched; ++i) { // (the wheel's notches)
		most = std::max(most, std::abs(windows[i] - windows[i - 1]));
		each << " " << std::round(windows[i] * 10.0) / 10.0;
	}
	MESSAGE("the most a window's level moved from the last's: " << most << " dB; every window's:" << each.str());
	CHECK(most < 4.5); // (SM1: the ears glide there, no step heard)
}

TEST_CASE("sound: two ears a head apart: a source to the left is louder and sooner in the left ear; twice as far, half the pressure; its room's reverberation dies to exact silence (Stage 948)") {
	const auto heard = [](double x, double z) {
		Mixer m;
		Source s;
		s.id = "burner";
		s.flame_w = 950.0;
		s.flame_air = 1.0;
		s.roar_hz = 300.0;
		s.at = { x, 0.1, 0.0 };
		Ears e;
		e.on = true;
		e.left = { -0.075, 0.1, z };
		e.right = { 0.075, 0.1, z };
		m.set_ears(e);
		m.set_scene(Scene{ { s }, {}, {}, {} });
		render(m, 0.5);
		std::vector<float> out = render(m, 1.0);
		double l = 0.0, r = 0.0;
		for (size_t i = 0; i + 1 < out.size(); i += 2) {
			l += static_cast<double>(out[i]) * out[i];
			r += static_cast<double>(out[i + 1]) * out[i + 1];
		}
		m.set_scene(Scene{});
		const std::vector<float> after = render(m, 6.0);
		CHECK(check_AU1(after.data(), static_cast<int>(after.size() / 2), static_cast<int>(after.size() / 2) - RATE) == "");
		CHECK(m.silent());
		return std::array<double, 2>{ std::sqrt(l), std::sqrt(r) };
	};
	const std::array<double, 2> left = heard(-1.0, 1.0), near = heard(0.0, 1.0), far = heard(0.0, 2.0);
	MESSAGE("a roar a metre to the left: left ear " << 20.0 * std::log10(left[0] / left[1]) << " dB over the right; ahead at 1 m and 2 m: " << 20.0 * std::log10(near[0] / far[0]) << " dB apart");
	CHECK(left[0] > 1.2 * left[1]);
	CHECK(near[0] == doctest::Approx(near[1]).epsilon(0.02));
	CHECK(20.0 * std::log10(near[0] / far[0]) == doctest::Approx(6.0).epsilon(0.25)); // (1 / r, the reverberation's share aside)
}

TEST_CASE("sound: a head between the ears: a roar 2 m to the left comes to the right ear round the head, between Woodworth's 0.66 ms and Kuhn's 0.77 ms after the left; ahead, to both at once (Stage 1102)") {
	// (GAME_SPEC §13.22) the head a sphere of Brown and Duda's radius, 8.75 cm, its middle the ears'; the lag found as the
	// peak of the two ears' cross-correlation
	const auto lag = [](double x, double z) {
		Mixer m;
		Source s;
		s.id = "burner";
		s.flame_w = 950.0;
		s.flame_air = 1.0;
		s.roar_hz = 300.0;
		s.at = { x, 0.1, z };
		Ears e;
		e.on = true;
		e.left = { -0.0875, 0.1, 0.0 };
		e.right = { 0.0875, 0.1, 0.0 };
		m.set_ears(e);
		m.set_scene(Scene{ { s }, {}, {}, {} });
		render(m, 0.5);
		const std::vector<float> out = render(m, 1.0);
		int best = 0;
		double most = -1.0;
		for (int k = -60; k <= 60; ++k) { // (the right ear's lag behind the left, in samples)
			double sum = 0.0;
			const size_t n = out.size() / 2;
			for (size_t i = 60; i + 60 < n; ++i) {
				sum += static_cast<double>(out[2 * i]) * out[2 * static_cast<size_t>(static_cast<long>(i) + k) + 1];
			}
			if (sum > most) {
				most = sum;
				best = k;
			}
		}
		return best;
	};
	const double woodworth = 0.0875 / 343.0 * (3.141592653589793 / 2.0 + 1.0) * RATE; // (a / c (theta + sin theta), far off: 31.5 samples)
	const int left = lag(-2.0, 0.0), right = lag(2.0, 0.0), ahead = lag(0.0, 2.0);
	MESSAGE("lag 2 m left " << left << " samples, right " << right << ", ahead " << ahead << "; Woodworth's far off " << woodworth << ", Kuhn's low-pitch " << 3.0 * 0.0875 / 343.0 * RATE << ", the ears straight 0.175 m apart " << 0.175 / 343.0 * RATE);
	// between a sphere's two limits: Woodworth's at high pitches (the path round the head) and Kuhn's at low ones, 3 a / c
	// sin theta (J. Acoust. Soc. Am. 62 (1977) 157): the path, and the shelves' own delays (tau (1 - alpha) each ear)
	const double kuhn = 3.0 * 0.0875 / 343.0 * RATE;
	CHECK(left >= std::floor(woodworth));
	CHECK(left <= std::ceil(kuhn) + 1);
	CHECK(right == -left);
	CHECK(ahead == 0);
}

TEST_CASE("sound: a heap tipped out is heard as it lands: its grains rattling an empty beaker's glass by their momentum (a fine powder all but silent, coarse grains louder by their mass), or splashing into its water; silent while it falls and after (Stage 956)") {
	const auto tipped = [](const std::string &particles, const std::string &into) {
		std::string why;
		auto ui = lab::Ui::open(std::string(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
			{"id": "jar", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [3, 9], "contents": {"malachite": {"g": 2, "particles": )") + particles + R"(}}},
			{"id": "into", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [14, 7], "contents": )" + into + "}]}", why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		std::vector<float> out(2 * 800);
		for (int k = 0; k < 30; ++k) {
			ui->frame(1.0 / 60.0);
			ui->sound(out.data(), 800, RATE);
		}
		const double before = rms(out);
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "tip", "from": "jar", "to": "into", "all": true})", why), why);
		std::vector<double> frames;
		for (int k = 0; k < 60; ++k) {
			ui->frame(1.0 / 60.0);
			ui->sound(out.data(), 800, RATE);
			frames.push_back(rms(out));
		}
		std::vector<float> after;
		for (int k = 0; k < 300; ++k) {
			ui->frame(1.0 / 60.0);
			ui->sound(out.data(), 800, RATE);
			after.insert(after.end(), out.begin(), out.end());
		}
		CHECK(check_AU1(after.data(), static_cast<int>(after.size() / 2), static_cast<int>(after.size() / 2) - 60 * 800) == "");
		CHECK(before == 0.0);
		const double loudest = *std::max_element(frames.begin(), frames.end());
		const int first = static_cast<int>(std::find_if(frames.begin(), frames.end(), [](double r) { return r > 0.0; }) - frames.begin());
		MESSAGE("2 g of malachite as " << particles << " grains tipped into " << into << ": first heard frame " << first << ", loudest " << 20.0 * std::log10(std::max(loudest, 1e-12)) << " dBFS");
		CHECK(first >= 2); // (its grains first fall: some 0.1 s to the beaker's floor or water)
		CHECK(loudest > 0.0);
		return 20.0 * std::log10(std::max(loudest, 1e-12));
	};
	const double fine = tipped("1000000", "{}"), coarse = tipped("6600", "{}"), wet = tipped("1000000", R"({"water": {"g": 100}})");
	// on glass the grains' sound's power as their count times each's momentum squared: the same mass in grains 150 times as
	// heavy, 150 times it (22 dB)
	CHECK(coarse - fine == doctest::Approx(21.8).epsilon(0.15));
	CHECK(wet > -50.0); // (into water: its splash, as a stream's)
	// (Stage 965) each grain's own tick on the glass, the glass's near field: a salt's size plainly heard on a dry beaker's
	// floor (by Heckl's plate some 36 dB SPL at 0.5 m), a fine powder some 20 dB under it
	// (Stage 980: every sound on one physical scale: a beaker set down rings some 76 dB SPL at 0.5 m, the salt's ticks some
	// 36 by the plate's law: quieter than it, by less than 45 dB; a level the listener's place moves alike)
	const double beaker = 20.0 * std::log10(set_down(R"({"id": "v", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [10, 7], "contents": {}})").first);
	MESSAGE("an empty 250 mL beaker set down " << beaker << " dBFS");
	CHECK(coarse < beaker);
	CHECK(coarse > beaker - 45.0);
	CHECK(fine < coarse - 15.0);
}

TEST_CASE("sound: a vessel's events come as often as the clock makes them: ten times the bubbles and drops at 10x, a tenth at 0.1x; its steady splash as it is (Stage 1182)") {
	const auto rings = [](Source s, double x) {
		Mixer m;
		s.events_x = x;
		m.set_scene(Scene{ { s }, {}, {}, {} });
		render(m, 0.5); // (its rates glide up)
		const uint64_t before = m.rings_made();
		render(m, 2.0);
		return static_cast<double>(m.rings_made() - before);
	};
	// a fizz of 200 bubbles a lab second: 400, 4000 and 40 in 2 s, within five of their deviations
	CHECK(std::abs(rings(fizzing(200.0), 1.0) - 400.0) < 5.0 * 20.0);
	CHECK(std::abs(rings(fizzing(200.0), 10.0) - 4000.0) < 5.0 * 63.0);
	CHECK(std::abs(rings(fizzing(200.0), 0.1) - 40.0) < 5.0 * 6.3);
	// (Stage 1796) drops, 4 a lab second, at 10x 40 a second: each heard once, however many land in a frame, never a rate
	Mixer m;
	for (int k = 0; k < 40; ++k) { // (2 s of frames of a twentieth, two landing in each)
		m.set_scene(Scene{{fizzing(0.0)}, {}, {}, {}, {{"flask", 2.3e-3, 1.4, 0.0}, {"flask", 2.3e-3, 1.4, 0.025}}});
		render(m, 0.05);
	}
	CHECK(m.drops_made() == 80);
	CHECK(m.rings_made() == 80);
	// a stream too slow to take air down: its splash alone, sample for sample the same at any speed
	Source s = fizzing(0.0, "beaker");
	s.jet_ml_s = 15.0;
	s.jet_m_s = 0.1;
	s.jet_fall_m = 0.001;
	const auto splash = [&](double x) {
		Mixer m;
		Source o = s;
		o.events_x = x;
		m.set_scene(Scene{ { o }, {}, {}, {} });
		return render(m, 1.0);
	};
	const std::vector<float> one = splash(1.0);
	CHECK(rms(one) > 0.0);
	CHECK(one == splash(10.0));
}

namespace {

// the power of the left ear's sound in a band about HZ (a band-pass of quality 2, Bristow-Johnson's biquad)
double band_power(const std::vector<float> &lr, double hz) {
	const double w = 2.0 * 3.14159265358979323846 * hz / RATE, alpha = std::sin(w) / (2.0 * 2.0), a0 = 1.0 + alpha;
	const double b0 = alpha / a0, b2 = -alpha / a0, a1 = -2.0 * std::cos(w) / a0, a2 = (1.0 - alpha) / a0;
	double x1 = 0.0, x2 = 0.0, y1 = 0.0, y2 = 0.0, sum = 0.0;
	for (size_t i = 0; i < lr.size(); i += 2) {
		const double x = lr[i], y = b0 * x + b2 * x2 - a1 * y1 - a2 * y2;
		x2 = x1;
		x1 = x;
		y2 = y1;
		y1 = y;
		sum += y * y;
	}
	return lr.empty() ? 0.0 : sum / static_cast<double>(lr.size() / 2);
}

} // namespace

namespace {

// (Stage 1359) a mixer's sound of a scene heard at a speed, its events as often as the clock makes them (events_x), after
// its speed and rates glided in
std::vector<float> at_speed(const std::vector<Source> &sources, double speed, double seconds) {
	Mixer m;
	std::vector<Source> each = sources;
	for (Source &s : each) {
		s.events_x = speed;
	}
	m.set_scene(Scene{ each, {}, {}, {} });
	m.set_speed(speed);
	render(m, 1.5);
	return render(m, seconds);
}

// how often the left ear's sound crosses nought, a second: its pitch's measure
double crossings(const std::vector<float> &lr) {
	double n = 0.0;
	for (size_t i = 2; i < lr.size(); i += 2) {
		n += (lr[i] >= 0.0f) != (lr[i - 2] >= 0.0f) ? 1.0 : 0.0;
	}
	return n / (static_cast<double>(lr.size() / 2) / RATE);
}

} // namespace

TEST_CASE("sound: at the clock's speed the lab's sound is a tape played at it: its pitch the speed's exactly, its loudness falling with the speed's distance from 1x on a log scale, none at 10x and at 0.1x (the user, 2026-12-25; Stage 1359)") {
	// 3 mm bubbles, ringing near 1.1 kHz: at 5x still under what the ear hears
	const double hz = ring(3e-3, 998.2, 1.0e-6, 101325.0).hz;
	CAPTURE(hz);
	Source big = fizzing(200.0);
	big.gas_radius_m = 3e-3;
	const std::vector<Source> fizz{ big };
	// at 1x as it was: no speed set and 1x alike, sample for sample
	{
		Mixer a, b;
		a.set_scene(Scene{ fizz, {}, {}, {} });
		b.set_scene(Scene{ fizz, {}, {}, {} });
		b.set_speed(1.0);
		CHECK(render(a, 1.0) == render(b, 1.0));
	}
	const std::vector<float> one = at_speed(fizz, 1.0, 2.0);
	// its bubbles' ring at the speed times their pitch: at 2x an octave up, at 0.5x an octave down
	const std::vector<float> two = at_speed(fizz, 2.0, 2.0), half = at_speed(fizz, 0.5, 2.0);
	CHECK(band_power(two, 2.0 * hz) > 3.0 * band_power(two, hz));
	CHECK(band_power(half, 0.5 * hz) > 3.0 * band_power(half, hz));
	CHECK(band_power(one, hz) > 3.0 * band_power(one, 2.0 * hz));
	// its power at its own pitch, as (1 - |log10 speed|)^2 of 1x's: a tape played fast rings as often and as briefly, the
	// same power
	const auto lab_power = [&](double speed) {
		const std::vector<float> x = at_speed(fizz, speed, 2.0);
		return band_power(x, speed * hz) / band_power(one, hz);
	};
	for (const double speed : { 2.0, 5.0, 0.5, 0.2 }) {
		const double g = 1.0 - std::abs(std::log10(speed));
		CAPTURE(speed);
		CHECK(lab_power(speed) == doctest::Approx(g * g).epsilon(0.4));
	}
	CHECK(lab_power(2.0) > lab_power(5.0));
	CHECK(lab_power(0.5) > lab_power(0.2));
	// at 10x and 0.1x none of its bubbles ring: its sound waits
	for (const double speed : { 10.0, 0.1, 60.0, 0.01 }) {
		Mixer m;
		Source s = big;
		s.events_x = speed;
		m.set_scene(Scene{ { s }, {}, {}, {} });
		m.set_speed(speed);
		render(m, 2.5);
		const uint64_t before = m.rings_made();
		render(m, 1.0);
		CAPTURE(speed);
		CHECK(m.rings_made() == before);
	}
}

TEST_CASE("sound: the clock's speed has a cue of no event: none at 1x; above it soft pink noise, higher and softer the faster past 10x; below it deep brown noise, lower the slower; in as the lab's sound fades (the user, 2026-12-25; Stage 1359)") {
	const std::vector<Source> none;
	CHECK(all_zero(at_speed(none, 1.0, 1.0)));
	std::vector<double> up_level, up_pitch, down_level, down_pitch;
	for (const double speed : { 2.0, 5.0, 10.0, 60.0, 600.0, 6000.0 }) {
		const std::vector<float> x = at_speed(none, speed, 2.0);
		up_level.push_back(rms(x));
		up_pitch.push_back(crossings(x));
	}
	for (const double speed : { 0.5, 0.2, 0.1, 0.01, 0.001 }) {
		const std::vector<float> x = at_speed(none, speed, 2.0);
		down_level.push_back(rms(x));
		down_pitch.push_back(crossings(x));
	}
	CAPTURE(up_level[0]);
	CAPTURE(up_level[2]);
	CAPTURE(up_level[5]);
	CAPTURE(up_pitch[0]);
	CAPTURE(up_pitch[5]);
	CAPTURE(down_pitch[0]);
	CAPTURE(down_pitch[4]);
	// in as the lab's fades: louder to 10x (and 0.1x), then softer a decade at a time past them
	CHECK(up_level[0] > 0.0);
	CHECK(up_level[1] > up_level[0]);
	CHECK(up_level[2] > up_level[1]);
	CHECK(up_level[3] < up_level[2]);
	CHECK(up_level[4] < up_level[3]);
	CHECK(up_level[5] < up_level[4]);
	CHECK(down_level[1] > down_level[0]);
	CHECK(down_level[2] > down_level[1]);
	CHECK(down_level[4] <= down_level[2]);
	// higher the faster, lower the slower; the slow cue under the fast one's at every speed
	for (size_t k = 1; k < up_pitch.size(); ++k) {
		CHECK(up_pitch[k] > up_pitch[k - 1]);
	}
	for (size_t k = 1; k < down_pitch.size(); ++k) {
		CHECK(down_pitch[k] < down_pitch[k - 1]);
	}
	CHECK(down_pitch[0] < up_pitch[0]);
	// soft: under -30 dBFS at its loudest
	CHECK(20.0 * std::log10(up_level[2]) < -30.0);
	CHECK(20.0 * std::log10(down_level[2]) < -30.0);
	// muted with the rest
	Mixer m;
	m.set_volume(1.0, true);
	m.set_speed(10.0);
	render(m, 1.0);
	CHECK(all_zero(render(m, 1.0)));
}

TEST_CASE("sound: a dense fizz as the clock's speed goes from 1x to 10x and back, and to 0.1x and back: what is heard fades, a tenth of a second moving it by under a third of the fizz's level at 1x (from silence to full in no less than 0.3 s), never silent; at 10x and 0.1x the cue alone (SM1; the user, 2026-12-25; Stage 1359)") {
	Mixer m;
	Source s = fizzing(20000.0);
	m.set_scene(Scene{ { s }, {}, {}, {} });
	render(m, 1.0);
	std::vector<double> windows; // (each tenth of a second's rms)
	for (const double speed : { 10.0, 1.0, 0.1, 1.0 }) {
		Source o = s;
		o.events_x = speed;
		m.set_scene(Scene{ { o }, {}, {}, {} });
		m.set_speed(speed);
		for (int k = 0; k < 20; ++k) {
			windows.push_back(rms(render(m, 0.1)));
		}
	}
	const double full = windows[39];
	double worst = 0.0;
	size_t at = 0;
	for (size_t k = 1; k < windows.size(); ++k) {
		const double moved = std::abs(windows[k] - windows[k - 1]) / full;
		if (moved > worst) {
			worst = moved;
			at = k;
		}
	}
	CAPTURE(at);
	CAPTURE(full);
	CAPTURE(windows[19]);
	CAPTURE(windows[59]);
	CHECK(worst < 1.0 / 3.0);
	CHECK(*std::min_element(windows.begin(), windows.end()) > 0.0);
	// at 10x and 0.1x, settled: the cue, at least 20 dB under the fizz at 1x
	CHECK(windows[19] < 0.1 * full);
	CHECK(windows[59] < 0.1 * windows[79]);
}

TEST_CASE("sound: at a person's pace, a fizzing beaker as the clock's keys step 1x, 2x, 5x, 10x and back, and to 0.1x: heard at every frame, quieter at 10x and at 0.1x, as loud again at 1x (the user, 2026-12-25; Stages 1359, 1421)") {
	const std::string bench = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [10, 7],
		"contents": {"water": {"g": 48.1}, "sulfuric_acid_aq": {"mol": 0.05}, "malachite": {"g": 2, "particles": 1000000}}}]})";
	std::string why;
	auto ui = lab::Ui::open(bench, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	std::vector<float> out(2 * 800);
	// a second at each: 1x; a key a second up to 2x, 5x and 10x (Stage 1421: 1, 2, 5 a decade); back to 1x (three
	// keys, a sixth of a second apart); to 0.1x; to 1x again
	const std::vector<std::string> keys = { "", "]", "]", "]", "[[[", "[[[", "]]]" };
	std::vector<double> power(keys.size(), 0.0);
	for (int k = 0; k < 60 * static_cast<int>(keys.size()); ++k) {
		const std::string &now = keys[static_cast<size_t>(k / 60)];
		if (k % 10 == 0 && static_cast<size_t>(k % 60 / 10) < now.size()) {
			ui->key(lab::Ui::KeyText, static_cast<uint32_t>(now[static_cast<size_t>(k % 60 / 10)]));
		}
		ui->frame(1.0 / 60.0);
		ui->sound(out.data(), 800, RATE);
		REQUIRE(check_AU1(out.data(), 800, 800) == "");
		const double r = rms(out);
		if (k > 20) {
			REQUIRE_MESSAGE(r > 0.0, "frame " << k << " silent");
		}
		if (k % 60 >= 40) { // (each second's last third: the speed glided in)
			power[static_cast<size_t>(k / 60)] += r * r;
		}
	}
	for (size_t k = 0; k < power.size(); ++k) {
		MESSAGE("second " << k << " (" << keys[k] << "): " << 10.0 * std::log10(power[k] / power[0]) << " dB of 1x's");
	}
	// (Stage 1421) each stop on the way up heard, and softer than the one before (2x 3 dB under 1x, 5x 10 dB, 10x 14)
	CHECK(power[1] < power[0]);
	CHECK(power[2] < power[1]);
	CHECK(power[3] < power[2]);
	CHECK(power[1] > 0.25 * power[0]); // 2x: still the lab's own sound
	CHECK(power[3] < 0.25 * power[0]); // 10x
	CHECK(power[5] < 0.25 * power[4]); // 0.1x
	CHECK(power[4] > 0.25 * power[0]); // 1x again
	CHECK(power[6] > 0.25 * power[0]);
}

TEST_CASE("sound: a drop rings once, when it lands and not before, by its own speed: twice as fast, four times the energy; what lands while the clock runs too fast to be heard is not heard after (Stage 1796)") {
	const auto energy = [](double m_s) {
		Mixer m;
		m.set_scene(Scene{{fizzing(0.0)}, {}, {}, {}, {{"flask", 2.3e-3, m_s, 0.01}}});
		CHECK(all_zero(render(m, 0.009))); // (still falling)
		CHECK(m.drops_made() == 0);
		const std::vector<float> landed = render(m, 0.5);
		CHECK(m.drops_made() == 1);
		return rms(landed) * rms(landed);
	};
	const double slow = energy(0.35), fast = energy(0.7);
	CHECK(slow > 0.0);
	CHECK(fast / slow == doctest::Approx(4.0).epsilon(0.03));
	Mixer m;
	m.set_speed(10.0);
	m.set_scene(Scene{{fizzing(0.0)}, {}, {}, {}});
	render(m, 4.0); // (its speed glides there)
	for (int k = 0; k < 60; ++k) {
		m.set_scene(Scene{{fizzing(0.0)}, {}, {}, {}, {{"flask", 2.3e-3, 1.4, 0.0}}});
		render(m, 1.0 / 60.0);
	}
	m.set_speed(1.0);
	m.set_scene(Scene{{fizzing(0.0)}, {}, {}, {}});
	render(m, 4.0);
	CHECK(m.drops_made() == 0);
}

TEST_CASE("sound: at a person's pace the sound lands each drop in the frame the lab does, one for one: a pipette over a beaker, a burette, a lip, at 1x and at 2x (Stage 1796)") {
	struct Row {
		std::string what, bench, from;
		std::vector<std::string> steps;
	};
	const Row rows[] = {
		{ "a pipette", "data/puzzles/hold_salt.json", "pipette", { R"({"do": "fill", "item": "pipette", "from": "cup_1"})", R"({"do": "attach", "item": "pipette", "to": "cup_2"})" } },
		{ "a burette", "data/benches/titration.json", "burette", { R"({"do": "pour", "from": "acid", "to": "flask", "ml": 50})", R"({"do": "pour", "from": "base", "to": "burette", "ml": 40})", R"({"do": "attach", "item": "burette", "to": "flask"})", R"({"do": "cap", "item": "burette", "to": 0.02})" } },
		{ "a lip", "data/benches/demo.json", "acid", { R"({"do": "pour", "from": "acid", "to": "beaker", "ml": 30})", R"({"do": "hold", "item": "acid", "over": "beaker"})" } },
	};
	for (const Row &r : rows) {
		for (const double speed : { 1.0, 2.0 }) {
			const std::string what = r.what + " at " + std::to_string(speed);
			CAPTURE(what);
			std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + r.bench);
			std::ostringstream text;
			text << in.rdbuf();
			std::string why;
			auto ui = lab::Ui::open(text.str(), why);
			REQUIRE_MESSAGE(ui != nullptr, why);
			const auto from = [&]() -> lab::ItemView {
				for (const lab::ItemView &v : ui->lab().view().items) {
					if (v.id == r.from) {
						return v;
					}
				}
				return {};
			};
			for (const std::string &s : r.steps) {
				REQUIRE_MESSAGE(ui->lab().command(s, why), why);
			}
			for (double rate = 0.6; r.from == "acid" && rate < 1.0; rate += 0.001) { // (turned until its lip lets go)
				REQUIRE_MESSAGE(ui->lab().command(R"({"do": "pour", "from": "acid", "rate": )" + std::to_string(rate) + "}", why), why);
				ui->frame(1.0 / 60.0);
				if (from().drips_ml_s > 0.0 || from().pours_ml_s > 0.0) {
					break;
				}
			}
			if (speed > 1.0) {
				ui->key(lab::Ui::KeyText, ']'); // (the clock's key: 2x)
			}
			std::vector<float> out(2 * 800);
			std::vector<int64_t> lands; // each drop the lab has in the air, once: when it lands on the clock
			std::vector<uint64_t> heard; // by each frame, how many the sound has landed
			std::vector<int64_t> clock;
			for (int k = 0; k < 480; ++k) {
				ui->frame(1.0 / 60.0);
				ui->sound(out.data(), 800, RATE);
				heard.push_back(ui->drops_heard());
				clock.push_back(ui->lab().view().ticks);
				for (const lab::ItemView::Aloft &a : from().aloft) {
					const int64_t at = clock.back() + std::llround((a.falls_s - a.began_s) * 6.0e7);
					if (a.drop && std::none_of(lands.begin(), lands.end(), [&](int64_t l) { return std::llabs(l - at) < 1000; })) {
						lands.push_back(at);
					}
				}
			}
			const auto down = [&](size_t k) { return static_cast<uint64_t>(std::count_if(lands.begin(), lands.end(), [&](int64_t l) { return l <= clock[k]; })); };
			// each drop's gap: the frame the sound lands it in less the frame the lab does
			int late = 0, early = 0;
			for (uint64_t n = 1; n <= std::min(down(479), heard.back()); ++n) {
				size_t is_down = 0, is_heard = 0;
				for (; down(is_down) < n; ++is_down) {
				}
				for (; heard[is_heard] < n; ++is_heard) {
				}
				late = std::max(late, static_cast<int>(is_heard) - static_cast<int>(is_down));
				early = std::max(early, static_cast<int>(is_down) - static_cast<int>(is_heard));
			}
			MESSAGE(what << ": " << down(479) << " drops landed, " << heard.back() << " heard; at most " << late << " frames late, " << early << " early");
			CHECK(down(479) >= 2);
			int off = 0;
			for (size_t k = 1; k + 1 < heard.size(); ++k) { // (never before the frame before it is down in, nor after the one after)
				off += heard[k] < down(k - 1) || heard[k] > down(k + 1) ? 1 : 0;
			}
			CHECK(off == 0);
		}
	}
}
