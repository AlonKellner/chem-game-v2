// Glass that cracks from sudden heat or cold (GAME_SPEC §6 "Glass that cracks", Stage 714): the materials and their
// strength at their makers' own conditions, the three readings of a wall's thermal stress, a crack's slit, and CR1.
#include "chem/builtin_ids.hpp"
#include "chem/optics.hpp"
#include "chem/species.hpp"
#include "lab/flame.hpp"
#include "lab/glassware.hpp"
#include "lab/shock.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"
#include "lab/tables.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace {

const chem::SpeciesTable &table() { return *lab::builtin_tables().species; }

// the step that takes a material to its strength where water meets it at once (K)
double water_step(const lab::shock::Material &m) {
	using namespace lab::shock;
	const double own = effusivity(props(m, table())), water = water_effusivity(table(), rated_kelvin());
	return strength(m, table()) / (stiffness(m) * contact_share(own, water));
}

} // namespace

TEST_CASE("measured: DURAN's glass cracks at the 100 K step its maker rates it to, quenched in water at 20 C (Stage 714)") {
	using namespace lab::shock;
	const Material *glass = material("glass");
	REQUIRE(glass != nullptr);
	// SCHOTT's DURAN data (E 63 GPa, nu 0.2, alpha 3.3e-6/K) and DWK's DURAN brochure's thermal shock resistance up to
	// 100 K: the source's own step, at once into water, is the strength itself
	CHECK(glass->young == doctest::Approx(63e9));
	CHECK(glass->poisson == doctest::Approx(0.2));
	CHECK(glass->expansion == doctest::Approx(3.3e-6));
	CHECK(water_step(*glass) == doctest::Approx(100.0).epsilon(1e-12));
	// water's effusivity near glass's: the surface takes a little over half the step (0.52), about 13.5 MPa
	const double share = contact_share(effusivity(props(*glass, table())), water_effusivity(table(), rated_kelvin()));
	CHECK(share == doctest::Approx(0.52).epsilon(0.01));
	CHECK(strength(*glass, table()) == doctest::Approx(13.5e6).epsilon(0.01));
}

TEST_CASE("measured: soda-lime glass cracks at about 31 K in water, porcelain at 300 K (Stage 714)") {
	using namespace lab::shock;
	const Material *soda = material("soda_lime"), *porcelain = material("porcelain");
	REQUIRE(soda != nullptr);
	REQUIRE(porcelain != nullptr);
	// soda-lime takes borosilicate's strength (the same annealed surface): its step is that one's, scaled by its stiffness
	// and its contact with water
	CHECK(water_step(*soda) == doctest::Approx(31.0).epsilon(0.03));
	CHECK(strength(*soda, table()) == doctest::Approx(strength(*material("glass"), table())));
	// porcelain (CoorsTek's E 104 GPa, alpha 4.9e-6/K) rated by mullite's water-quench step on the same sheet
	CHECK(water_step(*porcelain) == doctest::Approx(300.0).epsilon(1e-12));
	CHECK(strength(*porcelain, table()) < 130e6); // under its modulus of rupture
}

TEST_CASE("measured: fused silica breaks at the 48 MPa of tension its maker gives it, not at borosilicate's strength (Stage 1813)") {
	using namespace lab::shock;
	const Material *silica = material("fused_silica");
	REQUIRE(silica != nullptr);
	// Momentive, Mechanical properties of fused quartz: tensile strength 4.8e7 Pa; Tosoh's ES and ED-H, at 25 C: 49 MPa. Its
	// own number, not a step's and not another glass's
	CHECK(strength(*silica, table()) == doctest::Approx(48e6).epsilon(1e-12));
	CHECK(strength(*silica, table()) > 3.0 * strength(*material("glass"), table()));
	// the step into water that would take it there, by the same law as the rated ones: 48 / 13.5 of the 547 K of before
	CHECK(water_step(*silica) == doctest::Approx(1945.0).epsilon(0.03));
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

TEST_CASE("shock: cold water poured into a beaker at 100 C is warned of (80 % of DURAN's rated step) and does not crack; at 50 C nothing is said (Stage 714)") {
	{
		auto l = open(hot_beaker(100.0));
		pour_and_wait(*l, 5.0);
		const lab::ItemView v = item(*l, "hot");
		MESSAGE("strain " << v.strain);
		CHECK(said(*l, "hot", "can crack its glass (80 %", lab::Notice::Warning));
		CHECK(!v.cracked);
		CHECK(v.strain < lab::shock::warn_share());
	}
	auto l = open(hot_beaker(50.0));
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

TEST_CASE("shock: a dry beaker on a full flame is warned of within seconds and stands it; cold water poured in then cracks it: never heat glass empty (Stage 714; Stage 1839)") {
	// (Stage 1839, the inbox's 2274) it cracked in the flame alone, at 48 s, while the whole flame went into its floor
	auto l = open(R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "hot", "at": [8, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80},
		{"id": "jug", "at": [24, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 100, "contents": {"water": {"g": 150}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})");
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "hot"})");
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 1.0})");
	std::string why;
	double warned_s = -1.0;
	for (int s = 1; s <= 180; ++s) {
		REQUIRE(l->advance(60, why));
		if (warned_s < 0.0 && said(*l, "hot", "glass is strained", lab::Notice::Warning)) {
			warned_s = s;
		}
		REQUIRE_FALSE(item(*l, "hot").cracked);
	}
	const lab::ItemView v = item(*l, "hot");
	MESSAGE("warned at " << warned_s << " s; at 180 s its floor " << v.wall_c[0] << " C, its wall " << v.wall_c[1] << " C");
	REQUIRE(warned_s > 0.0);
	CHECK(warned_s <= 10.0);
	CHECK(said(*l, "hot", "glass is strained", lab::Notice::Warning)); // (it stands)
	ok(*l, R"({"do": "unheat", "burner": "burner"})");
	ok(*l, R"({"do": "pour", "from": "jug", "to": "hot", "ml": 100})");
	REQUIRE(l->advance(60 * 5, why));
	CHECK(item(*l, "hot").cracked);
	CHECK(said(*l, "hot", "cracked at", lab::Notice::Danger));
	CHECK(l->view().conserved);
}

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
	REQUIRE(l->advance(60 * 30, why));
	const lab::ItemView heated = item(*l, "hot");
	MESSAGE("after 30 s on the burner, its floor " << heated.wall_c[0] << " C; strain " << heated.strain << ", the most " << heated.cracked);
	REQUIRE(!heated.cracked);
	ok(*l, R"({"do": "unheat", "burner": "burner"})");
	pour_and_wait(*l, 2.0);
	const lab::ItemView v = item(*l, "hot");
	MESSAGE("poured: strain " << v.strain << ", cracked " << v.cracked);
	CHECK(v.cracked == (heated.wall_c[0] - 20.0 > 105.0));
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

TEST_CASE("shock: the optics' glass is as dense as the walls' glass, its one home (Stage 1452)") {
	// (Stage 1452) borosilicate glass's density stands in data/walls.json (the balance, the sound, the shock read it);
	// the optics' table set (optics/media.json, below the lab, a model's to swap) keeps its own, held to it here in the
	// default set: a drift of either fails
	const lab::shock::Material *glass = lab::shock::material("glass");
	REQUIRE(glass != nullptr);
	CHECK(glass->density == 2230.0);
	CHECK(chem::optics::index_density(chem::builtin::glass) * 1000.0 == glass->density);
}

TEST_CASE("shock: a flame's heat is shared over the floor and the wall it washes, all of it, falling up the wall; a narrow tube's wall takes most of it, a wide beaker's floor (Stage 1839)") {
	const lab::flame::Gas gas{ 400.0 / 890.6e3, 0.5 }; // (400 W of methane, half its air drawn in)
	const lab::flame::Flame f = lab::flame::burnt(gas, lab::flame::methane_j_mol(lab::builtin_table()), 0.05, 293.15, 0.011, 0.050);
	REQUIRE(f.across > 0.0);
	std::vector<double> floors;
	for (const auto &[glass, ml] : { std::pair<const char *, double>{ "test_tube", 18.0 }, { "beaker", 250.0 } }) {
		const lab::glass::Vessel *g = lab::glass::find(glass, ml);
		REQUIRE(g != nullptr);
		const std::vector<double> all = lab::flame::reached_shares(f, *g, { g->floor, 0.5 * g->height, g->height }, 323.0);
		const std::vector<double> finer = lab::flame::reached_shares(f, *g, { g->floor, 0.25 * g->height, 0.5 * g->height, g->height }, 323.0);
		double sum = 0.0;
		for (const double s : all) {
			CHECK(s >= 0.0);
			sum += s;
		}
		CHECK(sum == doctest::Approx(1.0).epsilon(1e-9));
		CHECK(finer[2] + finer[3] == doctest::Approx(all[2]).epsilon(0.01)); // (cut elsewhere, the same share)
		CHECK(finer[2] > finer[3]); // (it falls as it climbs)
		floors.push_back(all[0] + all[1]);
		MESSAGE(glass << ": its floor takes " << floors.back());
	}
	CHECK(floors[0] < 0.5);
	CHECK(floors[1] > floors[0]);
}

TEST_CASE("shock: a test tube with water in it, heated and its flame taken off, is whole, at a low flame and a full one; empty in the flame and cold water poured in, it cracks (Stage 1839)") {
	for (const double wall_g : { 25.0, 45.0 }) {
		for (const double valve : { 0.2, 1.0 }) {
			CAPTURE(wall_g);
			CAPTURE(valve);
			auto l = open(R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
				{"id": "tube", "at": [8, 7], "kind": "vessel", "volume_ml": 18, "wall": "glass", "glassware": "test_tube", "wall_g": )" +
				std::to_string(wall_g) + R"(, "contents": {"water": {"g": 8}}},
				{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})");
			ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "tube"})");
			ok(*l, R"({"do": "valve", "burner": "burner", "to": )" + std::to_string(valve) + "}");
			ok(*l, R"({"do": "wait_until", "item": "tube", "above_c": 90, "timeout": 300})");
			ok(*l, R"({"do": "unheat", "burner": "burner"})");
			std::string why;
			REQUIRE(l->advance(60 * 30, why));
			CHECK_FALSE(item(*l, "tube").cracked);
			CHECK(l->view().conserved);
		}
	}
	auto dry = open(R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "tube", "at": [8, 7], "kind": "vessel", "volume_ml": 18, "wall": "glass", "glassware": "test_tube", "wall_g": 25},
		{"id": "jug", "at": [20, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 100, "contents": {"water": {"g": 100}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})");
	ok(*dry, R"({"do": "heat", "burner": "burner", "vessel": "tube"})");
	ok(*dry, R"({"do": "valve", "burner": "burner", "to": 1.0})");
	std::string why;
	REQUIRE(dry->advance(60 * 120, why));
	CHECK(said(*dry, "tube", "glass is strained", lab::Notice::Warning));
	ok(*dry, R"({"do": "unheat", "burner": "burner"})");
	ok(*dry, R"({"do": "pour", "from": "jug", "to": "tube", "ml": 8})");
	REQUIRE(dry->advance(60 * 5, why));
	CHECK(item(*dry, "tube").cracked);
}

TEST_CASE("shock: a cracked beaker moved leaks where it stands and nowhere else: its loss is that of one never moved, its old puddles gain nothing (Stage 1902)") {
	const auto lost = [](int moves, double &old_gain) {
		auto l = open(hot_beaker(250.0));
		pour_and_wait(*l, 1.0);
		REQUIRE(item(*l, "hot").cracked);
		std::string why;
		const int at[4] = { 0, 4, 12, 22 };
		for (int k = 1; k <= moves; ++k) {
			ok(*l, R"({"do": "place", "item": "hot", "at": [)" + std::to_string(at[k]) + ", 7]}");
			REQUIRE(l->advance(2, why));
		}
		const auto was = l->view().puddles;
		const double held = item(*l, "hot").liquid_ml, floor = floor_ml(*l);
		REQUIRE(l->advance(300, why));
		CHECK(l->view().conserved);
		const double gone = held - item(*l, "hot").liquid_ml;
		double most = 0.0;
		for (const auto &p : l->view().puddles) {
			for (const auto &q : was) {
				most = std::max(most, p.x_cm == q.x_cm ? p.made.liquid_ml - q.made.liquid_ml : 0.0);
			}
		}
		old_gain = floor_ml(*l) - floor - most; // (what the other puddles took: all but the one that gained the most)
		MESSAGE(moves << " moves: lost " << gone << " mL in 5 s, the other puddles " << old_gain << " mL");
		return gone;
	};
	double none = 0.0, others = 0.0;
	const double still = lost(0, none);
	REQUIRE(still > 1.0);
	for (const int moves : { 1, 3 }) {
		CHECK(lost(moves, others) == doctest::Approx(still).epsilon(0.1)); // (a little less water stands over the slit by then)
		CHECK(others < 0.05);
	}
}
