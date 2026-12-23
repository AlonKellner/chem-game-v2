// Bumping (GAME_SPEC §11 Bumping, Stage 802; T-MISHAP-3): water that has boiled and cooled has no air in its floor's
// cavities; heated again with nothing to start its bubbles (no fresh boiling chip, not stirred) it is held from boiling
// in its bulk, stands over its boiling point, and boils at once; warned of before and as it stands over, never refused.
#include "lab/bubbles.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/thrown.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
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
bool said(const lab::Lab &l, const std::string &item, const std::string &part, lab::Notice::Level level) {
	for (const lab::Notice &n : l.view().notices) {
		if (n.item == item && n.level == level && n.says.find(part) != std::string::npos) {
			return true;
		}
	}
	return false;
}
// a 250 mL flask of hot tap water on a burner, a jar of quartz grains (boiling chips) beside it
std::string flask(const std::string &extra = "") {
	return R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "it", "at": [8, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "conical_flask", "wall_g": 110,
			"celsius": 95, "contents": {"water": {"g": 150})" + extra + R"(}},
		{"id": "chips", "at": [14, 7], "kind": "vessel", "volume_ml": 50, "wall": "glass", "glassware": "beaker", "wall_g": 40,
			"contents": {"quartz": {"g": 2, "particles": 20}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})";
}
// an 18 mL test tube of hot tap water, 12 g, on the burner (on a low flame, not boiling over)
// (tube_glass_off) a test tube's floor glass stands at some 960 C on a low flame over its boiling water (main's wall, the
// finding of Stage 839's merge with 714): the flame turned off, it cracks; the throw's tests take its glass unbreakable
// (W3 off) until that is mended
std::string tube() {
	return R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "it", "at": [8, 7], "kind": "vessel", "volume_ml": 18, "wall": "glass", "glassware": "test_tube", "wall_g": 25,
			"celsius": 95, "contents": {"water": {"g": 12}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})";
}
struct Run {
	double most_c = 0.0;
	bool bumped = false;
};
// heated for `seconds` at half its valve: the hottest it stood, whether it bumped
Run heat(lab::Lab &l, double seconds, double valve = 0.5) {
	ok(l, "{\"do\": \"valve\", \"burner\": \"burner\", \"to\": " + std::to_string(valve) + "}");
	Run r;
	std::string why;
	for (int s = 0; s < static_cast<int>(2.0 * seconds) && !r.bumped; ++s) {
		REQUIRE_MESSAGE(l.advance(30, why), why);
		r.most_c = std::max(r.most_c, item(l, "it").celsius);
		r.bumped = said(l, "it", "bumped", lab::Notice::Danger);
	}
	return r;
}
void cool(lab::Lab &l, double seconds) {
	ok(l, R"({"do": "valve", "burner": "burner", "to": 0.0})");
	std::string why;
	REQUIRE_MESSAGE(l.advance(static_cast<int>(60.0 * seconds), why), why);
}

} // namespace

TEST_CASE("measured: bumping's numbers are their sources' (Stage 802)") {
	// Chang (degassed water in glass sits at 105-106 C unboiling and bumps at 107-108 C): held 7 K; Steinke and Kandlikar
	// (nucleation early at 8.0 ppm of dissolved oxygen, none until the boil at 5.4: of 9.1 at saturation): 0.74, between
	CHECK(lab::bubbles::bump_held_k() == 7.0);
	CHECK(lab::bubbles::bump_air_sites() > 5.4 / 9.09);
	CHECK(lab::bubbles::bump_air_sites() < 8.0 / 9.09);
}

TEST_CASE("measured: the throw's numbers are their sources' (Stage 839)") {
	// Hussein, Capp and George (laser Doppler): a round jet's half-velocity radius grows 0.094 of the distance; Gunn and
	// Kinzer: a 2.0 mm water drop falls at 6.49 m/s in still air
	CHECK(lab::bubbles::jet_spread() == 0.094);
	CHECK(lab::bubbles::thrown_terminal_m_s() == 6.49);
}

TEST_CASE("bump: fresh tap water boils without bumping; boiled, cooled and heated again it is warned of, stands over its boil and bumps; all conserved (Stage 802)") {
	auto l = open(flask());
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "it"})");
	const Run first = heat(*l, 60.0);
	MESSAGE("first boil: at most " << first.most_c << " C");
	CHECK(!first.bumped);
	CHECK(first.most_c < 100.6);
	cool(*l, 120.0);
	const Run again = heat(*l, 240.0);
	MESSAGE("again: at most " << again.most_c << " C, bumped " << again.bumped);
	CHECK(said(*l, "it", "it may bump once it boils", lab::Notice::Warning));
	CHECK(said(*l, "it", "not boiling: it may bump", lab::Notice::Warning));
	CHECK(again.bumped);
	CHECK(again.most_c > 104.0);
	CHECK(again.most_c < 108.0);
	// what it threw: about 1.9 g of steam at once lifts it past its brim, and some of it runs over; not all
	const double left_ml = item(*l, "it").liquid_ml;
	MESSAGE("left after its bump: " << left_ml << " mL of 150");
	CHECK(left_ml < 148.0);
	CHECK(left_ml > 50.0);
	CHECK(l->view().conserved);
	// the burst boiled its superheat off: back at its boil
	std::string why;
	REQUIRE(l->advance(30, why));
	CHECK(item(*l, "it").celsius < 101.0);
}

TEST_CASE("bump: a fresh boiling chip dropped in before it boils again keeps it from bumping; one boiled and cooled with it is spent (Stage 802)") {
	{
		auto l = open(flask());
		ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "it"})");
		CHECK(!heat(*l, 60.0).bumped);
		cool(*l, 120.0);
		ok(*l, R"({"do": "tip", "from": "chips", "to": "it", "species": "quartz", "g": 0.2, "about": true})");
		const Run again = heat(*l, 240.0);
		MESSAGE("a fresh chip: at most " << again.most_c << " C");
		CHECK(!again.bumped);
		CHECK(again.most_c < 100.6);
	}
	{
		auto l = open(flask(R"(, "quartz": {"g": 0.2, "particles": 2})"));
		ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "it"})");
		CHECK(!heat(*l, 60.0).bumped);
		cool(*l, 120.0);
		const Run again = heat(*l, 240.0);
		MESSAGE("a spent chip: at most " << again.most_c << " C, bumped " << again.bumped);
		CHECK(again.bumped);
	}
}

TEST_CASE("bump: a stirred flask boiled again does not bump (Stage 802)") {
	auto l = open(flask());
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "it"})");
	CHECK(!heat(*l, 60.0).bumped);
	cool(*l, 120.0);
	ok(*l, R"({"do": "stir", "vessel": "it", "on": true})");
	const Run again = heat(*l, 240.0);
	CHECK(!again.bumped);
}

TEST_CASE("bump: a flask held over its boil saved and loaded goes on as the one not saved (Stage 802)") {
	auto l = open(flask());
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "it"})");
	CHECK(!heat(*l, 60.0).bumped);
	cool(*l, 120.0);
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 0.5})");
	std::string why;
	for (int s = 0; s < 480 && !(item(*l, "it").celsius > 101.0); ++s) {
		REQUIRE(l->advance(30, why));
	}
	REQUIRE(item(*l, "it").celsius > 101.0);
	auto back = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(back != nullptr, why);
	for (int s = 0; s < 20; ++s) {
		REQUIRE(l->advance(30, why));
		REQUIRE(back->advance(30, why));
		CHECK(item(*back, "it").celsius == item(*l, "it").celsius);
	}
}

TEST_CASE("bump: a fresh boiling chip dropped into water standing over its boil sets it off at once, warned, not refused (Stage 802)") {
	auto l = open(flask());
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "it"})");
	CHECK(!heat(*l, 60.0).bumped);
	cool(*l, 120.0);
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 0.5})");
	std::string why;
	for (int s = 0; s < 480 && !(item(*l, "it").celsius > 102.0); ++s) {
		REQUIRE(l->advance(30, why));
	}
	REQUIRE(item(*l, "it").celsius > 102.0);
	CHECK(!said(*l, "it", "bumped", lab::Notice::Danger));
	ok(*l, R"({"do": "tip", "from": "chips", "to": "it", "species": "quartz", "g": 0.2, "about": true})");
	REQUIRE(l->advance(2, why));
	CHECK(said(*l, "it", "bumped", lab::Notice::Danger));
	REQUIRE(l->advance(60, why));
	CHECK(item(*l, "it").celsius < 101.0);
	CHECK(l->view().conserved);
}

TEST_CASE("bump: a test tube's bump throws what its slug lifts out of its mouth through the air, landing on the floor to each side; a flask's runs down its outside; all conserved (Stage 839)") {
	{
		// a flask: its bubble (as wide as its water is deep) narrower than its body: the steam rises past, none thrown
		auto l = open(flask());
		ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "it"})");
		CHECK(!heat(*l, 60.0).bumped);
		cool(*l, 120.0);
		REQUIRE(heat(*l, 240.0).bumped);
		CHECK(item(*l, "it").thrown_up_cm_s == 0.0);
		std::string why;
		REQUIRE(l->advance(300, why));
		CHECK(item(*l, "it").thrown_l.empty());
		CHECK(l->view().conserved);
	}
	auto l = open(tube());
	ok(*l, R"({"do": "knob", "id": "safety.burst", "on": false, "item": "it"})"); // (W3 off: tube_glass_off)
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "it"})");
	CHECK(!heat(*l, 60.0, 0.15).bumped);
	MESSAGE("boiled: " << item(*l, "it").liquid_ml << " mL");
	cool(*l, 120.0);
	REQUIRE(heat(*l, 240.0, 0.15).bumped);
	const lab::ItemView at = item(*l, "it");
	MESSAGE("thrown: up " << at.thrown_up_cm_s << " cm/s, out " << at.thrown_side_cm_s << " cm/s, from " << at.thrown_from_cm << " cm; " << at.liquid_ml << " mL left");
	CHECK(at.thrown_up_cm_s > 0.0);
	std::string why;
	size_t most_l = 0, most_r = 0;
	for (int k = 0; k < 40; ++k) {
		REQUIRE(l->advance(15, why));
		const lab::ItemView v = item(*l, "it");
		most_l = std::max(most_l, v.thrown_l.size());
		most_r = std::max(most_r, v.thrown_r.size());
		CHECK(l->view().conserved);
	}
	MESSAGE("in the air at once: " << most_l << " left, " << most_r << " right");
	CHECK(most_l > 0);
	CHECK(most_r > 0);
	// all of it landed: nothing in the air, on the floor beside it (a slug pushed out over a burst of seconds leaves its
	// mouth slowly: it lands a few centimetres out, by its flight)
	const lab::ItemView v = item(*l, "it");
	CHECK(v.thrown_l.empty());
	CHECK(v.thrown_r.empty());
	const lab::thrown::Launch launch{ at.thrown_up_cm_s, at.thrown_side_cm_s, at.thrown_terminal_cm_s, at.thrown_from_cm };
	MESSAGE("its flight: " << lab::thrown::lands_s(launch) << " s, " << lab::thrown::at(launch, lab::thrown::lands_s(launch)).out_cm << " cm out from its mouth's edge");
	double ml = 0.0;
	for (const lab::LabView::PuddleView &p : l->view().puddles) {
		ml += p.made.liquid_ml;
		MESSAGE("puddle at " << p.x_cm << " cm: " << p.made.liquid_ml << " mL");
	}
	CHECK(ml > 0.5);
}

TEST_CASE("thrown: a drop's flight comes down where and when its weight and drag have it (Stage 839)") {
	using lab::thrown::Launch;
	// no drag (a terminal speed far past its speed): a parabola, from rest a fall of 1 m in sqrt(2 / g)
	const Launch still{ 0.0, 0.0, 1.0e9, 100.0 };
	CHECK(lab::thrown::lands_s(still) == doctest::Approx(std::sqrt(2.0 / 9.80665)).epsilon(1e-4));
	const Launch thrown{ 300.0, 50.0, 1.0e9, 100.0 };
	const double t = lab::thrown::lands_s(thrown);
	CHECK(t == doctest::Approx((300.0 + std::sqrt(300.0 * 300.0 + 2.0 * 980.665 * 100.0)) / 980.665).epsilon(1e-4));
	CHECK(lab::thrown::at(thrown, t).out_cm == doctest::Approx(50.0 * t).epsilon(1e-4));
	CHECK(lab::thrown::at(thrown, t).up_cm == doctest::Approx(-100.0));
	// with a 2 mm drop's drag: it falls toward its terminal speed and goes less far
	const Launch dragged{ 300.0, 50.0, 649.0, 100.0 };
	CHECK(lab::thrown::lands_s(dragged) > t);
	CHECK(lab::thrown::at(dragged, lab::thrown::lands_s(dragged)).out_cm < 50.0 * t);
}

TEST_CASE("thrown: the screen draws a bump's thrown drops each side, on their flight, until they land (Stage 839)") {
	std::string why;
	auto ui = lab::Ui::open(tube(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ok(ui->lab(), R"({"do": "knob", "id": "safety.burst", "on": false, "item": "it"})"); // (W3 off: tube_glass_off)
	ok(ui->lab(), R"({"do": "heat", "burner": "burner", "vessel": "it"})");
	CHECK(!heat(ui->lab(), 60.0, 0.15).bumped);
	cool(ui->lab(), 120.0);
	REQUIRE(heat(ui->lab(), 240.0, 0.15).bumped);
	int left = 0, right = 0;
	for (int f = 0; f < 60 * 4; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::OpticsScene scene = ui->optics();
		left += lab::optics_body(scene, "it~thrown0_1") >= 0 ? 1 : 0;
		right += lab::optics_body(scene, "it~thrown1_1") >= 0 ? 1 : 0;
	}
	MESSAGE("drawn in the air: " << left << " frames to its left, " << right << " to its right");
	CHECK(left > 10);
	CHECK(right > 10);
	CHECK(lab::optics_body(ui->optics(), "it~thrown0_1") < 0); // (all landed)
}
