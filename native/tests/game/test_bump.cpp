// Bumping (GAME_SPEC §11 Bumping, Stage 802; T-MISHAP-3): water that has boiled and cooled has no air in its floor's
// cavities; heated again with nothing to start its bubbles (no fresh boiling chip, not stirred) it is held from boiling
// in its bulk, stands over its boiling point, and boils at once; warned of before and as it stands over, never refused.
#include "lab/bubbles.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <algorithm>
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
struct Run {
	double most_c = 0.0;
	bool bumped = false;
};
// heated for `seconds` at half its valve: the hottest it stood, whether it bumped
Run heat(lab::Lab &l, double seconds) {
	ok(l, R"({"do": "valve", "burner": "burner", "to": 0.5})");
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

TEST_CASE("bump: what a bump lifts past its brim is thrown out of its mouth through the air, landing on the floor to each side; all conserved (Stage 839)") {
	auto l = open(flask());
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "it"})");
	CHECK(!heat(*l, 60.0).bumped);
	cool(*l, 120.0);
	REQUIRE(heat(*l, 240.0).bumped);
	const lab::ItemView at = item(*l, "it");
	MESSAGE("thrown: up " << at.thrown_up_cm_s << " cm/s, out " << at.thrown_side_cm_s << " cm/s, from " << at.thrown_from_cm << " cm");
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
	// all of it landed: nothing in the air, on the floor to each side, as far apart as its flight
	const lab::ItemView v = item(*l, "it");
	CHECK(v.thrown_l.empty());
	CHECK(v.thrown_r.empty());
	double lo = 1e9, hi = -1e9, ml = 0.0;
	for (const lab::LabView::PuddleView &p : l->view().puddles) {
		lo = std::min(lo, p.x_cm);
		hi = std::max(hi, p.x_cm);
		ml += p.made.liquid_ml;
		MESSAGE("puddle at " << p.x_cm << " cm: " << p.made.liquid_ml << " mL");
	}
	CHECK(hi - lo > 6.0);
	CHECK(ml > 1.0);
}
