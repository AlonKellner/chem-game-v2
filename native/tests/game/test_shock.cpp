// Glass that cracks from sudden heat or cold (GAME_SPEC §6 "Glass that cracks", Stage 714): the materials and their
// strength at their makers' own conditions, the three readings of a wall's thermal stress, a crack's slit, and CR1.
#include "chem/species.hpp"
#include "lab/shock.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"
#include "lab/tables.hpp"
#include "lab/glassware.hpp"
#include "lab/walls.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace {

const chem::SpeciesTable &table() { return *lab::builtin_tables().species; }

// (Stage 1140) the step that takes a wall of a material and a thickness (m) to its strength, quenched into water (K)
double water_step(const lab::shock::Material &m, double thickness) {
	using namespace lab::shock;
	return strength(m, table()) / (stiffness(m) * quench_share(thickness, props(m, table()).conductivity));
}

} // namespace

TEST_CASE("measured: Manson's quench law, a plate's surface stress by its Biot number: none at none, all of it at an infinite one, a fifth of it at 1, 0.43 at 4 (Stage 1140)") {
	using namespace lab::shock;
	CHECK(manson(0.0) == 0.0);
	CHECK(manson(1e9) == doctest::Approx(1.0).epsilon(1e-6));
	// Manson's 1 / (1.5 + 3.25 / Bi - 0.5 exp(-16 / Bi)) (NACA TN 2933, 1954)
	CHECK(manson(1.0) == doctest::Approx(1.0 / (1.5 + 3.25 - 0.5 * std::exp(-16.0))));
	CHECK(manson(1.0) == doctest::Approx(0.21).epsilon(0.02));
	CHECK(manson(4.0) == doctest::Approx(0.434).epsilon(0.02));
	CHECK(manson(2.0) < manson(4.0));
}

TEST_CASE("measured: borosilicate's makers' rated steps at their thicknesses, Corning's 160 K at 3.2 mm and SIMAX's 175 K at 3 mm and 303 K at 1 mm, are one strength by Manson's law, some 17 MPa (Stage 1140)") {
	using namespace lab::shock;
	const Material *glass = material("glass");
	REQUIRE(glass != nullptr);
	// SCHOTT's DURAN data (E 63 GPa, nu 0.2, alpha 3.3e-6/K)
	CHECK(glass->young == doctest::Approx(63e9));
	CHECK(glass->poisson == doctest::Approx(0.2));
	CHECK(glass->expansion == doctest::Approx(3.3e-6));
	// each source's own wall cracks at its own step, within a twentieth: one strength and one quench's h hold all three
	CHECK(water_step(*glass, 3.2e-3) == doctest::Approx(160.0).epsilon(0.05));
	CHECK(water_step(*glass, 3.0e-3) == doctest::Approx(175.0).epsilon(0.05));
	CHECK(water_step(*glass, 1.0e-3) == doctest::Approx(303.0).epsilon(0.05));
	// over DURAN's service rating's 13.5 MPa, under BOROFLOAT 33's 25 MPa bending strength
	CHECK(strength(*glass, table()) == doctest::Approx(17e6).epsilon(0.06));
	MESSAGE("borosilicate's strength " << strength(*glass, table()) * 1e-6 << " MPa; its steps " << water_step(*glass, 3.2e-3) << ", " << water_step(*glass, 3.0e-3) << ", " << water_step(*glass, 1.0e-3) << " K");
}

TEST_CASE("measured: soda-lime glass and fused silica take borosilicate's strength, their steps by their stiffness and conductivity; porcelain at 300 K for its 3.2 mm (Stage 1140)") {
	using namespace lab::shock;
	const Material *glass = material("glass"), *soda = material("soda_lime"), *silica = material("fused_silica"), *porcelain = material("porcelain");
	REQUIRE(glass != nullptr);
	REQUIRE(soda != nullptr);
	REQUIRE(silica != nullptr);
	REQUIRE(porcelain != nullptr);
	CHECK(strength(*soda, table()) == doctest::Approx(strength(*glass, table())));
	CHECK(strength(*silica, table()) == doctest::Approx(strength(*glass, table())));
	// soda-lime's stiffness three times borosilicate's: a third of its step or so; fused silica's a sixth: some six times
	CHECK(water_step(*soda, 3.2e-3) < 0.45 * water_step(*glass, 3.2e-3));
	CHECK(water_step(*silica, 3.2e-3) > 4.0 * water_step(*glass, 3.2e-3));
	// porcelain (CoorsTek's E 104 GPa, alpha 4.9e-6/K) rated by mullite's water-quench step, its thickness a stand-in
	CHECK(water_step(*porcelain, 3.2e-3) == doctest::Approx(300.0).epsilon(1e-9));
	CHECK(strength(*porcelain, table()) < 130e6); // under its modulus of rupture
	MESSAGE("soda-lime " << water_step(*soda, 3.2e-3) << " K, fused silica " << water_step(*silica, 3.2e-3) << " K at 3.2 mm; porcelain's strength " << strength(*porcelain, table()) * 1e-6 << " MPa");
}

TEST_CASE("shock: a slab's faces under its heat: through-flow is linear, a quench from one face a parabola (Stage 714)") {
	using namespace lab::shock;
	const double t = 1.1e-3, k = 1.2, q = 1e5;
	// steady through-flow (in at the outside, out at the inside): each face q t / 2k from the mean
	Faces f = slab(q, -q, t, k);
	CHECK(f.outside == doctest::Approx(q * t / (2.0 * k)));
	CHECK(f.inside == doctest::Approx(-q * t / (2.0 * k)));
	// a wall held round: its cooler face in tension by that much; a floor free to bow: none
	CHECK(through(f, q, -q, t, k, false) == doctest::Approx(q * t / (2.0 * k)));
	CHECK(through(f, q, -q, t, k, true) == doctest::Approx(0.0));
	// cooled from its inside alone: the inside q t / 3k under the mean; a plate's curve q t / 12 k
	f = slab(0.0, -q, t, k);
	CHECK(f.inside == doctest::Approx(-q * t / (3.0 * k)));
	CHECK(f.outside == doctest::Approx(q * t / (6.0 * k)));
	CHECK(through(f, 0.0, -q, t, k, false) == doctest::Approx(q * t / (3.0 * k)));
	CHECK(through(f, 0.0, -q, t, k, true) == doctest::Approx(q * t / (12.0 * k)));
	// warmed: no tension on a plate
	CHECK(through(slab(q, 0.0, t, k), q, 0.0, t, k, true) == doctest::Approx(0.0));
}

TEST_CASE("shock: an onset grows only by what a contact newly takes, and fades over the slab's own time (Stage 714)") {
	using namespace lab::shock;
	const double tau = relax_s(1.1e-3, 1.2, 2230.0 * 800.0);
	CHECK(tau == doctest::Approx(1.1e-3 * 1.1e-3 * 2230.0 * 800.0 / (9.8696044 * 1.2)).epsilon(1e-6));
	double x = onset(0.0, 50.0, 0.0, 1.0); // water meets hot glass: the whole departure at once
	CHECK(x == doctest::Approx(50.0));
	const double fade = std::exp(-0.01 / tau);
	x = onset(x, 49.0, 50.0, fade); // the glass cools under it: it fades, it does not grow
	CHECK(x == doctest::Approx(50.0 * fade));
	CHECK(onset(0.0, 10.0, 20.0, fade) == doctest::Approx(0.0)); // a contact drawing less: nothing new
}

TEST_CASE("shock: along a wall, a straight profile holds no hoop stress and a step half of itself (Stage 714)") {
	using namespace lab::shock;
	const double len = 0.09, beta = shell_beta(0.034, 1.1e-3, 0.2);
	CHECK(beta == doctest::Approx(std::pow(3.0 * 0.96 / (0.034 * 0.034 * 1.1e-3 * 1.1e-3), 0.25)).epsilon(1e-9));
	CHECK(std::fabs(hoop([](double s) { return 300.0 + 1000.0 * s; }, len, 0.0, beta, 48)) < 1e-9);
	// 100 K colder under a level at 4.5 cm, over 2 mm of glass (a wall's profile is smooth: the fin's own length): the
	// glass just under it is held toward the warm glass over it, as the kernel's own integral holds it (a fine sum)
	const auto wall = [](double s) { return 350.0 + 50.0 * std::tanh((s - 0.045) / 0.002); };
	const auto kernel = [&](double u) { return 0.5 * beta * std::exp(-beta * std::fabs(u)) * (std::cos(beta * u) + std::sin(beta * std::fabs(u))); };
	double fine = 0.0;
	for (int i = 0; i <= 900; ++i) {
		const double s = 0.03 + 0.03 * i / 900.0;
		double sum = 0.0;
		const int n = 20000;
		const double reach = 12.0 / beta, h = 2.0 * reach / n;
		for (int j = 0; j <= n; ++j) {
			const double u = -reach + h * j;
			sum += (j == 0 || j == n ? 0.5 : 1.0) * h * kernel(u) * wall(s + u);
		}
		fine = std::max(fine, sum - wall(s));
	}
	double where = 0.0;
	const double read = hoop(wall, len, 0.0, beta, 180, &where);
	MESSAGE("the kernel's own " << fine << " K, read " << read << " K at " << where * 100.0 << " cm");
	CHECK(fine > 15.0);
	CHECK(read == doctest::Approx(fine).epsilon(0.05));
	CHECK(where < 0.045);
	CHECK(where > 0.040);
}

TEST_CASE("shock: a crack's slit lets out by its head, nothing over the level (Stage 714)") {
	using namespace lab::shock;
	const Crack c{ 1e-4, 0.02, 0.61, 0.3 };
	CHECK(slit_m3_s(c, 0.05, 0.04, false) == doctest::Approx(0.0)); // over the level
	CHECK(slit_m3_s(c, 0.0, 0.05, true) == doctest::Approx(0.61 * 1e-4 * 0.02 * std::sqrt(2.0 * 9.80665 * 0.05)));
	// a slit up the wall wholly under the level: the integral of each height's head
	const double h = 0.06, b = 0.01, top = b + 0.02;
	const double want = 0.61 * 1e-4 * (2.0 / 3.0) * std::sqrt(2.0 * 9.80665) * (std::pow(h - b, 1.5) - std::pow(h - top, 1.5));
	CHECK(slit_m3_s(c, b, h, false) == doctest::Approx(want));
}

TEST_CASE("invariants: CR1 fires on a crack under the glass's strength and on glass standing past it (Stage 714)") {
	using namespace lab::shock;
	CHECK(check_CR1({ { "beaker", 0.8, -1.0, false }, { "flask", 0.4, 1.2, false } }).empty());
	CHECK(check_CR1({ { "beaker", 3.0, -1.0, true } }).empty()); // W3 off: unbreakable glass may stand past it
	CHECK(check_CR1({ { "beaker", 0.6, 0.9, false } }).find("CR1") == 0);
	CHECK(check_CR1({ { "beaker", 1.1, -1.0, false } }).find("CR1") == 0);
}

namespace {

// a dry 250 mL beaker at `hot_c`, a beaker of 60 g of water at 20 C beside it
std::string hot_beaker(double hot_c) {
	return R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "hot", "at": [8, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "celsius": )" +
		std::to_string(hot_c) + R"(},
		{"id": "water", "at": [16, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80,
			"contents": {"water": {"g": 60}}}]})";
}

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

bool said(const lab::Lab &l, const std::string &item, const std::string &part, lab::Notice::Level level) {
	for (const lab::Notice &n : l.view().notices) {
		if (n.item == item && n.level == level && n.says.find(part) != std::string::npos) {
			return true;
		}
	}
	return false;
}

double floor_ml(lab::Lab &l) {
	double ml = 0.0;
	for (const lab::LabView::PuddleView &p : l.view().puddles) {
		ml += p.made.liquid_ml;
	}
	return ml;
}

// pour all of the water into the hot beaker and wait `seconds`
void pour_and_wait(lab::Lab &l, double seconds) {
	ok(l, R"({"do": "pour", "from": "water", "to": "hot", "all": true})");
	std::string why;
	REQUIRE_MESSAGE(l.advance(static_cast<int64_t>(60 * seconds), why), why);
}

std::vector<float> bars_h(const lab::OpticsScene &scene) {
	namespace L = lab::optics_layout;
	std::vector<float> out;
	const int count = scene.table.empty() ? 0 : static_cast<int>(scene.table[0]);
	for (int b = 0; b < count; ++b) {
		if (static_cast<int>(scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::FORM) * 4] + 0.5f) == static_cast<int>(lab::OpticsBody::Bar)) {
			out.push_back(scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4 + 3]);
		}
	}
	return out;
}
// (Stage 902) the screen's bars' heights, summed (a crack is a print of its vessel, passed as a bar: as it grows, its box does)
float prints_h(const lab::OpticsScene &scene) {
	namespace L = lab::optics_layout;
	float h = 0.0f;
	const int count = scene.table.empty() ? 0 : static_cast<int>(scene.table[0]);
	for (int b = 0; b < count; ++b) {
		if (static_cast<int>(scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::FORM) * 4] + 0.5f) == static_cast<int>(lab::OpticsBody::Bar)) {
			h += scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4 + 3];
		}
	}
	return h;
}

} // namespace

TEST_CASE("shock: cold water poured into a dry beaker at 250 C cracks it, warned before; it leaks onto the floor (Stage 714)") {
	auto l = open(hot_beaker(250.0));
	pour_and_wait(*l, 1.0);
	CHECK(said(*l, "hot", "can crack its glass", lab::Notice::Warning));
	const lab::ItemView v = item(*l, "hot");
	MESSAGE("strain " << v.strain << ", cracked " << v.cracked << " at " << v.crack_cm << " cm");
	REQUIRE(v.cracked);
	CHECK(said(*l, "hot", "cracked at", lab::Notice::Danger));
	CHECK(!v.burst); // (cracked, not shattered: what it holds stays, but for what its crack lets out)
	// its crack drawn growing over 0.3 s, then whole
	std::string why;
	REQUIRE(l->advance(60, why));
	CHECK(item(*l, "hot").crack_grown == doctest::Approx(1.0));
	const double held = item(*l, "hot").liquid_ml, spilt = floor_ml(*l);
	REQUIRE(l->advance(60 * 20, why));
	const double held_after = item(*l, "hot").liquid_ml, spilt_after = floor_ml(*l);
	MESSAGE("held " << held << " -> " << held_after << " mL; the floor " << spilt << " -> " << spilt_after << " mL");
	CHECK(held_after < held - 1.0);
	CHECK(spilt_after > spilt + 1.0);
	CHECK(l->view().conserved);
}

// (Stage 1140, inbox questions 1132 and 1141: the user's A, "warned at 150 C") the claim as Stage 714 made it, at the
// beaker's own floor: its quench line by Manson's law at the floor ring's thickness (2.6 mm: some 179 K), worked out here.
// Was: into a 100 C beaker warned of (80 % of DURAN's rated step at 3.2 mm), at 50 C nothing said
TEST_CASE("shock: cold water poured into a beaker 0.72 of its floor's quench line over it (some 150 C) is warned of and does not crack; at 0.45 of it (some 100 C) nothing is said (Stage 714)") {
	const lab::glass::Vessel *g = lab::glass::find("beaker", 250.0);
	REQUIRE(g != nullptr);
	const double line = water_step(*lab::shock::material("glass"), lab::walls::rings_of(*g).front().thickness_cm * 1e-2);
	MESSAGE("the floor's line " << line << " K: warned at " << 20.0 + 0.72 * line << " C, quiet at " << 20.0 + 0.45 * line << " C");
	{
		auto l = open(hot_beaker(20.0 + 0.72 * line));
		pour_and_wait(*l, 5.0);
		const lab::ItemView v = item(*l, "hot");
		MESSAGE("strain " << v.strain);
		for (const lab::Notice &n : l->view().notices) {
			if (n.item == "hot" && n.level >= lab::Notice::Warning) {
				MESSAGE(n.says);
			}
		}
		CHECK(said(*l, "hot", "can crack its glass (", lab::Notice::Warning));
		CHECK(!v.cracked);
		CHECK(v.strain < lab::shock::warn_share());
	}
	auto l = open(hot_beaker(20.0 + 0.45 * line));
	pour_and_wait(*l, 5.0);
	CHECK(!item(*l, "hot").cracked);
	CHECK(!said(*l, "hot", "can crack", lab::Notice::Warning));
	CHECK(!said(*l, "hot", "strained", lab::Notice::Warning));
}

TEST_CASE("shock: with W3 off a beaker's glass does not crack, warned of nothing (Stage 714)") {
	auto l = open(hot_beaker(250.0));
	ok(*l, R"({"do": "knob", "id": "safety.burst", "on": false, "item": "hot"})");
	pour_and_wait(*l, 2.0);
	const lab::ItemView v = item(*l, "hot");
	MESSAGE("strain " << v.strain);
	CHECK(!v.cracked);
	CHECK(!said(*l, "hot", "can crack", lab::Notice::Warning));
	CHECK(l->view().conserved);
}

TEST_CASE("shock: a cracked beaker saved and loaded is cracked still, and goes on as the one not saved (Stage 714)") {
	auto l = open(hot_beaker(250.0));
	pour_and_wait(*l, 1.0);
	REQUIRE(item(*l, "hot").cracked);
	std::string why;
	const std::string saved = l->save();
	auto back = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(back != nullptr, why);
	CHECK(item(*back, "hot").cracked);
	CHECK(item(*back, "hot").crack_cm == item(*l, "hot").crack_cm);
	REQUIRE(l->advance(60 * 5, why));
	REQUIRE(back->advance(60 * 5, why));
	CHECK(item(*back, "hot").liquid_ml == item(*l, "hot").liquid_ml);
}

// (Stage 946, the user's word on inbox request 620: "empty beaker shouldn't crack"; Stage 714 had it warned of and
// cracked, which Stage 924's floor ring, its corner's round in it, left behind)
TEST_CASE("shock: a dry borosilicate beaker heated on a full flame for three minutes does not crack (Stage 946)") {
	auto l = open(R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "hot", "at": [8, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})");
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "hot"})");
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 1.0})");
	std::string why;
	double most = 0.0;
	for (int s = 1; s <= 180; ++s) {
		REQUIRE(l->advance(60, why));
		most = std::max(most, item(*l, "hot").strain);
	}
	const lab::ItemView v = item(*l, "hot");
	MESSAGE("three minutes: its floor " << v.wall_c[0] << " C, its wall " << v.wall_c[1] << " C, its strain at most " << most);
	CHECK(!v.cracked);
	CHECK(!said(*l, "hot", "cracked at", lab::Notice::Danger));
	CHECK(l->view().conserved);
}

// (Stage 946: known wrong from its flame on the walls, inbox request 620, until its flame's glow: its floor 173 C after
// 30 s, and the water poured beside the lump cracks it again. The lump's heat still goes into the poured water's one
// cell, T-MISHAP-5.) (Stage 1140, inbox question 1132: the user's A) its line the floor's own quench by Manson's law at
// its thickness, worked out here, not Stage 714's 105 K; heated 90 s (written before its run, was 30 s) to pass it
TEST_CASE("shock: a lump of copper heated on a full flame in a dry beaker: its glass warming under it cracks nothing, cold water poured on the hot floor beside it does (Stage 714)") {
	auto l = open(R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "hot", "at": [8, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80,
			"contents": {"copper": {"g": 40}}},
		{"id": "water", "at": [16, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80,
			"contents": {"water": {"g": 60}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})");
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "hot"})");
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 0.3})");
	std::string why;
	REQUIRE(l->advance(60 * 90, why));
	const lab::ItemView heated = item(*l, "hot");
	MESSAGE("after 90 s on the burner, its floor " << heated.wall_c[0] << " C; strain " << heated.strain << ", the most " << heated.cracked);
	REQUIRE(!heated.cracked);
	ok(*l, R"({"do": "unheat", "burner": "burner"})");
	pour_and_wait(*l, 2.0);
	const lab::ItemView v = item(*l, "hot");
	MESSAGE("poured: strain " << v.strain << ", cracked " << v.cracked);
	// the line: what takes the floor's glass to its strength, quenched into water at the floor ring's thickness
	const lab::glass::Vessel *g = lab::glass::find("beaker", 250.0);
	REQUIRE(g != nullptr);
	const double line = water_step(*lab::shock::material("glass"), lab::walls::rings_of(*g).front().thickness_cm * 1e-2);
	MESSAGE("its floor " << heated.wall_c[0] - 20.0 << " K over the water; the line " << line << " K");
	CHECK(heated.wall_c[0] - 20.0 > line);
	CHECK(v.cracked == (heated.wall_c[0] - 20.0 > line));
}

TEST_CASE("shock: a crack is drawn growing over the screen's 0.3 s from when the screen first shows it, though the lab runs ahead (Stage 902)") {
	// (Sound's finding, Stage 894) at the screen's speed a pour's command runs its own time: the lab's crack is whole by
	// the first frame after it; the screen's grows from that frame
	std::string why;
	auto ui = lab::Ui::open(hot_beaker(250.0), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "pour", "from": "water", "to": "hot", "all": true})", why), why);
	const float before = prints_h(ui->optics());
	const auto crack_h = [&] { return prints_h(ui->optics()) - before; };
	std::vector<float> h;
	int first = -1;
	for (int f = 0; f < 60 && h.size() < 30; ++f) {
		ui->frame(1.0 / 60.0);
		if (first < 0 && crack_h() > 0.0f) {
			first = f;
		}
		if (first >= 0) {
			h.push_back(crack_h());
		}
	}
	REQUIRE(first >= 0);
	MESSAGE("its crack first drawn at frame " << first << ": " << h[0] << " px high, then " << h[4] << ", " << h[9] << ", " << h[19] << ", " << h[29]);
	CHECK(h[0] < 0.25f * h[29]); // (a frame's sixtieth of a second: a part of it)
	CHECK(h[9] > h[0]);
	CHECK(h[19] == doctest::Approx(h[29])); // (whole by 0.3 s)
	for (size_t k = 1; k < h.size(); ++k) {
		CHECK(h[k] >= h[k - 1]);
	}
}

TEST_CASE("shock: a lab loaded with its beaker cracked shows its crack whole at once (Stage 902)") {
	auto l = open(hot_beaker(250.0));
	pour_and_wait(*l, 1.0);
	REQUIRE(item(*l, "hot").cracked);
	std::string why;
	auto ui = lab::Ui::open(l->save(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	const std::vector<float> first = bars_h(ui->optics());
	REQUIRE(!first.empty());
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
	}
	// every bar drawn on its first frame (its crack among them) stands as it will: none grows after (a leak's stream may
	// come)
	const std::vector<float> later = bars_h(ui->optics());
	for (const float h : first) {
		CHECK(std::any_of(later.begin(), later.end(), [&](float x) { return std::fabs(x - h) < 1e-3f; }));
	}
}
