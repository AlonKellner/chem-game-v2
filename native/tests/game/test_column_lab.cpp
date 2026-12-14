// The vertical dimension in the lab (GAME_SPEC §6, §13, Stage 47): a vessel layered from its bench, by a gentle
// pour, mixed by a fast pour or a stirrer; a burner under its lowest layer; read as a whole and layer by layer; saved
// and loaded as it is; and on the screen, a band of each layer's own colour.
#include "lab/colour.hpp"
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include "part.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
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

double mol_in(const lab::LayerView &layer, const std::string &species) {
	return lab::mol_of(layer.contents, species); // (Stage 63: a salt read from its ions)
}

// what the layers over the copper hold of a species (the green may lie as more than one layer as its boundary is
// resolved: Stage 47)
double over_the_copper(const lab::ItemView &v, const std::string &species) {
	double out = 0.0;
	for (const lab::LayerView &layer : v.layers) {
		if (lab::mol_of(layer.contents, "copper_sulfate_aq") >= 1e-4) {
			break;
		}
		out += lab::mol_of(layer.contents, species);
	}
	return out;
}

double mol_in(const lab::ItemView &v, const std::string &species) {
	return lab::mol_of(v.contents, species);
}

// a beaker of 1.4 mol/kg copper sulfate, and a bottle of 0.8 mol/kg nickel sulfate
const char *const DENSE_AND_LIGHT = R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "beaker", "at": [12, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80,
		"contents": {"water": {"g": 80}, "copper_sulfate_aq": {"mol": 0.112}}},
	{"id": "bottle", "at": [4, 7], "kind": "vessel", "volume_ml": 500, "wall": "glass", "glassware": "bottle", "wall_g": 250,
		"contents": {"water": {"g": 200}, "nickel_sulfate_aq": {"mol": 0.16}}}]})";

} // namespace

TEST_CASE("column: the layered bench keeps green over blue, read as a whole and layer by layer; their boundary spreads (Stage 47)") {
	auto l = open(read("data/benches/layers.json"));
	l->set_checking(true);
	lab::ItemView v = item(*l, "beaker");
	REQUIRE(v.layers.size() == 2);
	CHECK(mol_in(v.layers[0], "nickel_sulfate_aq") > 0.06); // the top, green
	CHECK(mol_in(v.layers[0], "copper_sulfate_aq") == 0.0);
	CHECK(mol_in(v.layers[1], "copper_sulfate_aq") > 0.11); // under it, blue
	CHECK(mol_in(v, "copper_sulfate_aq") + 1e-9 >= 0.112 - 1e-6); // the whole, read as one
	CHECK(v.liquid_ml > 150.0);
	std::string why;
	REQUIRE_MESSAGE(l->advance(60 * 600, why), why); // ten minutes
	v = item(*l, "beaker");
	CHECK(v.layers.size() > 2); // the boundary resolved into thinner layers
	CHECK(mol_in(v.layers.front(), "copper_sulfate_aq") < 1e-4); // the top still green, the copper not near it
	CHECK(mol_in(v.layers.back(), "nickel_sulfate_aq") < 1e-4);
	MESSAGE("after ten minutes " << v.layers.size() << " layers");
}

TEST_CASE("column: a gentle pour lays a lighter liquid on a denser one; a fast one's stream mixes them as far as its energy pays (Stage 47, Stage 51)") {
	auto gentle = open(DENSE_AND_LIGHT);
	ok(*gentle, R"({"do": "pour", "from": "bottle", "to": "beaker", "ml": 40, "gentle": true})");
	lab::ItemView v = item(*gentle, "beaker");
	REQUIRE(v.layers.size() >= 2);
	CHECK(over_the_copper(v, "nickel_sulfate_aq") > 0.02); // on top, the green it poured
	CHECK(mol_in(v.layers.front(), "copper_sulfate_aq") < 1e-4);
	double under = 0.0; // the copper sulfate, in every layer under the one it poured (it splits as its boundary is resolved)
	for (size_t k = 1; k < v.layers.size(); ++k) {
		under += mol_in(v.layers[k], "copper_sulfate_aq");
	}
	CHECK(under > 0.11);
	// (Stage 51) poured at the bottle's full tilt from its lip over the beaker's brim, a stream falling some 7 cm:
	// 40 mL landing at 1.2 m/s carry about 30 mJ, a fifth of which is many times the 0.9 mJ that make the two one
	auto fast = open(DENSE_AND_LIGHT);
	ok(*fast, R"({"do": "pour", "from": "bottle", "to": "beaker", "ml": 40})");
	CHECK(item(*fast, "beaker").layers.empty());
}

TEST_CASE("column: a stirrer mixes a layered vessel into one as its turning builds; a short stir leaves it part mixed; a burner heats its lowest layer (Stage 47, Stage 49)") {
	// (Stage 49, the user's test: stirred, the layers merged at once) the turning builds over a second and a half,
	// and mixes the layers as far as what it dissipates pays
	auto stirred = open(read("data/benches/layers.json"));
	stirred->set_checking(true);
	ok(*stirred, R"({"do": "stir", "vessel": "beaker", "on": true})");
	ok(*stirred, R"({"do": "wait", "seconds": 0.25})");
	CHECK(item(*stirred, "beaker").layers.size() >= 2); // a quarter of a second: still layered
	ok(*stirred, R"({"do": "wait", "seconds": 5})");
	CHECK(item(*stirred, "beaker").layers.empty());
	auto brief = open(read("data/benches/layers.json"));
	ok(*brief, R"({"do": "stir", "vessel": "beaker", "on": true})");
	ok(*brief, R"({"do": "wait", "seconds": 0.3})");
	ok(*brief, R"({"do": "stir", "vessel": "beaker", "on": false})");
	ok(*brief, R"({"do": "wait", "seconds": 10})"); // its turning gone
	const lab::ItemView part = item(*brief, "beaker");
	REQUIRE(part.layers.size() >= 2);
	CHECK(mol_in(part.layers.back(), "nickel_sulfate_aq") > 1e-3); // the green stirred down into the blue
	// the top still the greener: less of the blue than an even mixture and than the bottom, more of the green
	const lab::LayerView &top = part.layers.front(), &bottom = part.layers.back();
	CHECK(mol_in(top, "copper_sulfate_aq") / top.liquid_ml < 0.112 / part.liquid_ml); // (an even mixture's)
	CHECK(mol_in(top, "copper_sulfate_aq") / top.liquid_ml < mol_in(bottom, "copper_sulfate_aq") / bottom.liquid_ml);
	CHECK(mol_in(top, "nickel_sulfate_aq") / top.liquid_ml > mol_in(bottom, "nickel_sulfate_aq") / bottom.liquid_ml);
	MESSAGE("a short stir: " << part.layers.size() << " layers; the top " << top.liquid_ml << " mL, Cu " << mol_in(top, "copper_sulfate_aq") << " mol; the bottom "
							 << bottom.liquid_ml << " mL, Ni " << mol_in(bottom, "nickel_sulfate_aq") << " mol");
	auto heated = open(read("data/benches/layers.json"));
	ok(*heated, R"({"do": "heat", "burner": "burner", "vessel": "beaker"})");
	ok(*heated, R"({"do": "valve", "burner": "burner", "to": 0.2})");
	ok(*heated, R"({"do": "wait", "seconds": 60})");
	const lab::ItemView v = item(*heated, "beaker");
	REQUIRE(v.layers.size() >= 2);
	// the blue under it warms first; it is still the denser, so they stay
	CHECK(v.layers.back().celsius > v.layers.front().celsius + 5.0);
	MESSAGE("a minute on a low flame: the bottom " << v.layers.back().celsius << " C, the top " << v.layers.front().celsius << " C");
}

TEST_CASE("column: a layered lab saved and loaded goes on exactly as the one not saved (Stage 47)") {
	auto first = open(read("data/benches/layers.json"));
	std::string why;
	REQUIRE(first->advance(60 * 100, why));
	auto second = lab::Lab::load(first->save(), why);
	REQUIRE_MESSAGE(second != nullptr, why);
	CHECK(second->digest() == first->digest());
	REQUIRE(first->advance(60 * 100, why));
	REQUIRE(second->advance(60 * 100, why));
	CHECK(second->digest() == first->digest());
}

TEST_CASE("column: on the screen a layered vessel is a band of each layer's colour, the pass's own the truth's (Stage 47)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/layers.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(0.0);
	const lab::OpticsScene &scene = ui->optics();
	REQUIRE(lab::check_O1(scene) == "");
	const int body = lab::optics_body(scene, "beaker");
	REQUIRE(body >= 0);
	namespace L = lab::optics_layout;
	const int set = static_cast<int>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::SET) * 4]);
	CHECK(scene.rows[static_cast<size_t>((set * L::ROWS_PER_SET + L::BANDS_ROW) * L::ROW)] == 2.0f);
	// a pixel in each band: low, blue; high, green
	const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS) * 4];
	const float *form = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::FORM) * 4];
	const int x = static_cast<int>(rect[0] + rect[2] / 2.0f + rect[2] * 0.15f);
	const float floor_y = rect[1] + rect[3] - scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::REFRACT) * 4 + 2] / form[1];
	const float surface = form[2];
	const int low = static_cast<int>(floor_y - 0.25f * (floor_y - surface)), high = static_cast<int>(floor_y - 0.8f * (floor_y - surface));
	const auto colour = [&](int y) {
		double rgb[3];
		lab::optics_truth(scene, x, y, rgb);
		return lab::to_lab(chem::optics::Xyz{ 0.4124564 * rgb[0] + 0.3575761 * rgb[1] + 0.1804375 * rgb[2], 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2],
				0.0193339 * rgb[0] + 0.1191920 * rgb[1] + 0.9503041 * rgb[2] });
	};
	const lab::CieLab blue = colour(low), green = colour(high);
	MESSAGE("low: L* " << blue.l << " a* " << blue.a << " b* " << blue.b << "; high: L* " << green.l << " a* " << green.a << " b* " << green.b);
	CHECK(blue.b < -10.0);
	CHECK(green.a < -3.0); // green
	CHECK(green.b > blue.b + 5.0);
	CHECK(lab::check_O2(scene, x, low) == "");
	CHECK(lab::check_O2(scene, x, high) == "");
}

TEST_CASE("column: the layered bench has vessels to layer by hand: the green poured gently onto the blue lies on it (Stage 47)") {
	// the user's test: the experiment had no second vessel to pour into
	auto l = open(read("data/benches/layers.json"));
	CHECK(item(*l, "blue").layers.empty());
	CHECK(mol_in(item(*l, "blue"), "copper_sulfate_aq") > 0.11);
	CHECK(mol_in(item(*l, "green"), "nickel_sulfate_aq") > 0.15);
	CHECK(item(*l, "empty").contents.size() > 0); // (its air)
	ok(*l, R"({"do": "pour", "from": "green", "to": "blue", "ml": 40, "gentle": true})");
	const lab::ItemView v = item(*l, "blue");
	REQUIRE(v.layers.size() >= 2);
	CHECK(over_the_copper(v, "nickel_sulfate_aq") > 0.02);
	CHECK(mol_in(v.layers.front(), "copper_sulfate_aq") < 1e-4);
	ok(*l, R"({"do": "pour", "from": "green", "to": "empty", "ml": 40})");
	CHECK(item(*l, "empty").liquid_ml > 30.0);
}

TEST_CASE("column: on the screen the pour menu's \"pour gently\" lays the green on the blue, its \"pour\" mixes them (Stage 47, Stage 51)") {
	for (const bool gently : { true, false }) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/layers.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->frame(1.0 / 60);
		const auto press = [&](const std::string &what, int mods) {
			float x = 0, y = 0;
			REQUIRE_MESSAGE(ui->locate(what, x, y), "not on the screen: " << what);
			ui->pointer(x, y, false, mods);
			ui->pointer(x, y, true, mods);
			ui->pointer(x, y, false, mods);
			ui->frame(1.0 / 60);
		};
		press("item:green", 0); // picked up
		press("item:blue", lab::Ui::ModRight); // onto the blue: the pour menu
		press("panel:slider@0.2", 0);
		press(gently ? "panel:gentle" : "panel:pour", 0);
		const lab::ItemView v = item(ui->lab(), "blue");
		if (gently) {
			REQUIRE(v.layers.size() >= 2);
			CHECK(over_the_copper(v, "nickel_sulfate_aq") > 0.02);
			CHECK(mol_in(v.layers.front(), "copper_sulfate_aq") < 1e-4);
		} else {
			// (Stage 51) its stream's energy mixes them
			CHECK(v.layers.empty());
			CHECK(mol_in(v, "nickel_sulfate_aq") > 0.02);
		}
	}
}

// ctest: parts 4
TEST_CASE("column: a held pour onto a layered vessel at any speed, a frame's first step checked, keeps every invariant (Stage 47)") {
	// the user's test: poured by hand, the lab stopped on C5. A pour that lands as a layer moves the liquid there
	// before the step; after unchecked steps a checked one could not then start where the last one ended.
	// (Stage 68: as ctest runs it, four entries, a target and a speed each)
	int screen = -1;
	for (const char *target : { "blue", "beaker" }) {
		for (const char *speed : { "speed:10", "speed:600" }) {
			if (++screen % part().count != part().index) {
				continue;
			}
			std::string why;
			std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/layers.json"), why);
			REQUIRE(ui != nullptr);
			ui->frame(1.0 / 60);
			float x = 0, y = 0;
			REQUIRE(ui->locate(speed, x, y));
			ui->pointer(x, y, false);
			ui->pointer(x, y, true);
			ui->pointer(x, y, false);
			float ax = 0, ay = 0, fx = 0, fy = 0;
			REQUIRE(ui->locate("item:green", ax, ay));
			REQUIRE(ui->locate(std::string("item:") + target, fx, fy));
			ui->pointer(ax, ay, true);
			ui->pointer(ax, ay, false);
			for (int k = 1; k <= 20; ++k) {
				ui->pointer(ax + (fx - ax) * static_cast<float>(k) / 20.0f, ay + (fy - ay) * static_cast<float>(k) / 20.0f, false);
				ui->frame(1.0 / 60.0);
			}
			ui->pointer(fx, fy, true);
			for (int k = 0; k < 360; ++k) {
				if (k == 240) {
					ui->pointer(fx, fy, false);
				}
				ui->frame(1.0 / 60.0);
			}
			for (const lab::Notice &n : ui->lab().view().notices) {
				if (n.says.find("invariant") != std::string::npos) {
					MESSAGE(target << " at " << speed << ", step " << n.step << ": " << n.says);
				}
			}
			CHECK_MESSAGE(ui->message().empty(), target << " at " << speed << ": " << ui->message());
			CHECK_FALSE(ui->lab().failed());
		}
	}
}

TEST_CASE("column: a layered vessel pours its top layer first, the one under it as the level reaches it (Stage 47)") {
	// the user's test: the layers looked mixed in the vessel poured from
	auto l = open(read("data/benches/layers.json"));
	l->set_checking(true);
	ok(*l, R"({"do": "pour", "from": "beaker", "to": "empty", "ml": 60})");
	lab::ItemView got = item(*l, "empty");
	CHECK(mol_in(got, "nickel_sulfate_aq") > 0.04); // the green, the top
	CHECK(mol_in(got, "copper_sulfate_aq") < 0.002);
	const lab::ItemView left = item(*l, "beaker");
	CHECK(mol_in(left, "copper_sulfate_aq") > 0.11); // the blue still in it, all of it
	ok(*l, R"({"do": "pour", "from": "beaker", "to": "empty", "ml": 60})");
	got = item(*l, "empty");
	CHECK(mol_in(got, "nickel_sulfate_aq") > 0.06); // the rest of the green
	CHECK(mol_in(got, "copper_sulfate_aq") > 0.02); // and then the blue
}

TEST_CASE("column: a layered vessel tipped to pour shows its layers level in the room: the top one at the lip, the lower at its far bottom (Stage 47)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/layers.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60);
	float ax = 0, ay = 0, fx = 0, fy = 0;
	REQUIRE(ui->locate("item:beaker", ax, ay));
	REQUIRE(ui->locate("item:empty", fx, fy));
	ui->pointer(ax, ay, true);
	ui->pointer(ax, ay, false);
	for (int k = 1; k <= 20; ++k) {
		ui->pointer(ax + (fx - ax) * static_cast<float>(k) / 20.0f, ay + (fy - ay) * static_cast<float>(k) / 20.0f, false);
		ui->frame(1.0 / 60.0);
	}
	ui->pointer(fx, fy, true);
	// held: tipped, and pouring (Stage 174: a second, the hand at its pouring place in half of it; at two seconds its
	// five seconds' pour has taken most of the top layer)
	for (int k = 0; k < 60; ++k) {
		ui->frame(1.0 / 60.0);
	}
	const lab::ItemView v = item(ui->lab(), "beaker");
	REQUIRE(v.turn > 0.3);
	REQUIRE(v.layers.size() >= 2);
	const lab::OpticsScene &scene = ui->optics();
	REQUIRE(lab::check_O1(scene) == "");
	const int body = lab::optics_body(scene, "beaker");
	REQUIRE(body >= 0);
	namespace L = lab::optics_layout;
	const int set = static_cast<int>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::SET) * 4]);
	CHECK(scene.rows[static_cast<size_t>((set * L::ROWS_PER_SET + L::BANDS_ROW) * L::ROW)] >= 2.0f); // its bands, tipped
	// the liquid's lowest and highest points on the screen, along the column through the rectangle's middle third
	const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS) * 4];
	const auto colour = [&](int x, int y) {
		double rgb[3];
		lab::optics_truth(scene, x, y, rgb);
		return lab::to_lab(chem::optics::Xyz{ 0.4124564 * rgb[0] + 0.3575761 * rgb[1] + 0.1804375 * rgb[2], 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2],
				0.0193339 * rgb[0] + 0.1191920 * rgb[1] + 0.9503041 * rgb[2] });
	};
	int blues = 0, greens = 0;
	for (int x = static_cast<int>(rect[0]); x < static_cast<int>(rect[0] + rect[2]); x += 4) {
		for (int y = static_cast<int>(rect[1]); y < static_cast<int>(rect[1] + rect[3]); y += 4) {
			const lab::CieLab c = colour(x, y);
			if (c.b < -25.0 && c.a > -20.0) {
				++blues; // the copper's blue
			} else if (c.a < -15.0 && c.b > -15.0) {
				++greens; // the nickel's green
			}
		}
	}
	MESSAGE("tipped: " << blues << " blue samples, " << greens << " green");
	CHECK(blues > 20);
	CHECK(greens > 20);
}

namespace {

// a bottle of green nickel sulfate over blue copper sulfate, and an empty beaker to drain it into
const char *const LAYERED_BOTTLE = R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "bottle", "at": [4, 7], "kind": "vessel", "volume_ml": 500, "wall": "glass", "glassware": "bottle", "wall_g": 250,
		"layers": [{"water": {"g": 80}, "nickel_sulfate_aq": {"mol": 0.064}}, {"water": {"g": 80}, "copper_sulfate_aq": {"mol": 0.112}}]},
	{"id": "cup", "at": [12, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80}]})";

} // namespace

TEST_CASE("column: an outlet at a layered vessel's bottom draws its lowest layer first (Stage 49)") {
	// Stage 47's Open: the outlet drew from the top layer
	auto l = open(read("data/benches/layers.json"));
	l->set_checking(true);
	ok(*l, R"({"do": "under", "item": "empty", "of": "beaker"})");
	std::string why;
	REQUIRE_MESSAGE(l->advance(1, why), why); // (an outlet runs all of what is over it each step: the lowest layer, then the next)
	const lab::ItemView got = item(*l, "empty");
	CHECK(mol_in(got, "copper_sulfate_aq") > 0.11); // the blue, from the bottom
	CHECK(mol_in(got, "nickel_sulfate_aq") < 1e-6);
	CHECK(mol_in(item(*l, "beaker"), "nickel_sulfate_aq") > 0.0639); // the green all still in it
	ok(*l, R"({"do": "undrain", "of": "beaker"})"); // its line comes off, from whichever layer it left
	const double there = item(*l, "empty").liquid_ml;
	REQUIRE_MESSAGE(l->advance(60, why), why);
	CHECK(item(*l, "empty").liquid_ml == doctest::Approx(there).epsilon(1e-3));
}

TEST_CASE("column: a layered bottle upside down runs its lowest layer out through its cap first, the one over it after (Stage 49)") {
	auto l = open(LAYERED_BOTTLE);
	l->set_checking(true);
	ok(*l, R"({"do": "invert", "item": "bottle", "over": "cup"})");
	ok(*l, R"({"do": "cap", "item": "bottle", "to": 1})");
	std::string why;
	REQUIRE_MESSAGE(l->advance(60, why), why); // a second: some of the blue
	lab::ItemView got = item(*l, "cup");
	CHECK(mol_in(got, "copper_sulfate_aq") > 0.005);
	CHECK(mol_in(got, "nickel_sulfate_aq") < 1e-4);
	// saved and loaded while its cap's drain leaves from a layer, it goes on exactly
	auto copy = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(copy != nullptr, why);
	REQUIRE_MESSAGE(copy->advance(60 * 10, why), why);
	REQUIRE_MESSAGE(l->advance(60 * 10, why), why);
	CHECK(copy->digest() == l->digest());
	REQUIRE_MESSAGE(l->advance(60 * 110, why), why); // two minutes: all of it, the green last
	got = item(*l, "cup");
	CHECK(mol_in(got, "copper_sulfate_aq") > 0.11);
	CHECK(mol_in(got, "nickel_sulfate_aq") > 0.06);
	MESSAGE("through the cap: " << got.liquid_ml << " mL");
}

TEST_CASE("column: the layered bench left alone at the screen's pace (steps of the guide's, 1/60 s at most, a frame's taken whole) keeps every invariant past where its boundary's diffusion once carried an odd charge by hydrogen sulfate alone (Stage 351)") {
	// The user's game (2026-12-09): T2 at step 7068, the world's entropy fell by 4.9e-8 J/K. A move of nickel ions
	// down the boundary with one quantum of bicarbonate left an odd charge, which sulfate's 2 does not divide; it went
	// whole to hydrogen sulfate, a trace, carried far past its own gradient. Now sulfate carries what it can, the
	// quantum left the next ion.
	auto l = open(read("data/benches/layers.json"));
	l->set_checking(true);
	lab::Lab::RunOptions o;
	o.longest = 1000000; // 1/60 s in ticks: the screen's step at 1x
	o.whole = true;
	int64_t owed = 0, done = 0;
	std::string why;
	for (int frame = 0; frame < 7300; ++frame) {
		owed += 1000000;
		int64_t ran = 0;
		REQUIRE_MESSAGE(l->run(owed - done, why, o, &ran), "frame " << frame << ", step " << l->step() << ": " << why);
		done += ran;
	}
	CHECK(l->step() > 7068);
	CHECK_FALSE(l->failed());
}


namespace {

// (Stage 455) the layers bench's beaker alone, its layers given: so many grams of water a layer, from the top, each with
// so many moles of copper sulfate
std::string graded_bench(const std::vector<double> &copper_mol, double water_g) {
	std::string bench = read("data/benches/layers.json");
	const size_t from = bench.find("\"layers\": [");
	REQUIRE(from != std::string::npos);
	size_t to = from;
	for (int depth = 0, k = static_cast<int>(bench.find('[', from)); k < static_cast<int>(bench.size()); ++k) {
		depth += bench[static_cast<size_t>(k)] == '[' ? 1 : bench[static_cast<size_t>(k)] == ']' ? -1 : 0;
		if (depth == 0) {
			to = static_cast<size_t>(k) + 1;
			break;
		}
	}
	std::ostringstream layers;
	layers << "\"layers\": [";
	for (size_t k = 0; k < copper_mol.size(); ++k) {
		layers << (k > 0 ? ", " : "") << "{\"water\": {\"g\": " << water_g << "}";
		if (copper_mol[k] > 0.0) {
			layers << ", \"copper_sulfate_aq\": {\"mol\": " << copper_mol[k] << "}";
		}
		layers << "}";
	}
	layers << "]";
	bench.replace(from, to - from, layers.str());
	return bench;
}

// a body's bands: each's set, bottom, top, middle, and the shares it runs on into the band under it and over it by
struct BandEntry {
	int set;
	double bottom, top, middle, down, up;
};

std::vector<BandEntry> bands_of(const lab::OpticsScene &scene, const std::string &id) {
	namespace L = lab::optics_layout;
	const int body = lab::optics_body(scene, id);
	REQUIRE(body >= 0);
	const int set = static_cast<int>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::SET) * 4]);
	const float *t = &scene.rows[static_cast<size_t>((set * L::ROWS_PER_SET + L::BANDS_ROW) * L::ROW)];
	std::vector<BandEntry> out;
	for (int k = 0; k < static_cast<int>(t[0]); ++k) {
		const float *e = t + 1 + L::BAND_STRIDE * k;
		out.push_back({ static_cast<int>(e[0]), e[1], e[2], e[3], e[4], e[5] });
	}
	return out;
}

const float *liquid_row(const lab::OpticsScene &scene, int set) {
	namespace L = lab::optics_layout;
	return &scene.rows[static_cast<size_t>((set * L::ROWS_PER_SET + L::LIQUID_ROW) * L::ROW)];
}

} // namespace

TEST_CASE("column: on the screen a graded column's colour runs on through its layers, each band's mean its own layer's, none past its neighbours; a step and a boundary of liquids that do not mix stay steps; the pass's own the truth's (Stage 455)") {
	namespace L = lab::optics_layout;
	std::string why;
	// eight layers of 20 g of water, copper sulfate from none at the top to 1.4 mol/kg at the foot, evenly
	std::vector<double> graded;
	for (int k = 0; k < 8; ++k) {
		graded.push_back(0.028 * k / 7.0);
	}
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(graded_bench(graded, 20.0), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(0.0);
	const lab::OpticsScene &scene = ui->optics();
	REQUIRE(lab::check_O1(scene) == "");
	const std::vector<BandEntry> bands = bands_of(scene, "beaker");
	REQUIRE(bands.size() == 8);
	// the ends a step (none past the column), every band between them runs on both ways: one colour's amount varies,
	// so the slopes' fit is exact, and an even gradient's slope is its differences' (minmod of equal ones: all of each)
	CHECK(bands.front().down == 0.0);
	CHECK(bands.back().up == 0.0);
	for (size_t k = 1; k + 1 < bands.size(); ++k) {
		CHECK(bands[k].down > 0.5);
		CHECK(bands[k].up > 0.5);
	}
	// each band's mean depth over its height is its own (the profile linear about its middle): at each wavelength
	for (size_t k = 1; k + 1 < bands.size(); ++k) {
		const BandEntry &b = bands[k];
		const float *own = liquid_row(scene, b.set), *lo = liquid_row(scene, bands[k - 1].set), *hi = liquid_row(scene, bands[k + 1].set);
		double worst = 0.0;
		for (int i = 0; i < L::ROW; i += 20) {
			double sum = 0.0;
			constexpr int N = 400;
			for (int j = 0; j < N; ++j) {
				const double z = b.bottom + (b.top - b.bottom) * (j + 0.5) / N;
				const bool below = z < b.middle;
				const double w = (below ? b.down : b.up) * std::clamp((z - b.middle) / ((below ? bands[k - 1].middle : bands[k + 1].middle) - b.middle), 0.0, 1.0);
				sum += (1.0 - w) * own[i] + w * (below ? lo[i] : hi[i]);
			}
			worst = std::max(worst, std::fabs(sum / N - own[i]) / std::max(static_cast<double>(own[i]), 1e-9));
		}
		MESSAGE("band " << k << ": its middle " << b.middle << " cm in " << b.bottom << " to " << b.top << ", it runs on by " << b.down << " and " << b.up
						<< "; its mean depth off its own by " << worst << " at worst");
		CHECK(worst < 0.02); // (its middle a little off its layer's halfway, where the profile's levels are drawn to the grain)
	}
	// on the screen (its left, clear of the print on its right): at each boundary of two bands the colour steps less
	// than the same scene's with no band running on (as it was drawn before), and the bands' own colour is where it was
	const int body = lab::optics_body(scene, "beaker");
	const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS) * 4];
	const int x = static_cast<int>(rect[0] + rect[2] / 2.0f - rect[2] * 0.15f);
	const double cm = scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + 1) * 4 + 1];
	const auto level = [&](int y) { return (rect[1] + rect[3] - (y + 0.5)) * cm; }; // (upright: its level, cm, from its base)
	lab::OpticsScene stepped = scene;
	{
		const int set = static_cast<int>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::SET) * 4]);
		float *t = &stepped.rows[static_cast<size_t>((set * L::ROWS_PER_SET + L::BANDS_ROW) * L::ROW)];
		for (size_t k = 0; k < bands.size(); ++k) {
			t[1 + L::BAND_STRIDE * k + 4] = t[1 + L::BAND_STRIDE * k + 5] = 0.0f;
		}
	}
	REQUIRE(lab::check_O1(stepped) == "");
	// (LAB_SHOTS=dir: the beaker as the truth draws it, graded and stepped side by side, for a look)
	if (const char *shots = std::getenv("LAB_SHOTS")) {
		const int x0 = static_cast<int>(rect[0]) - 4, y0 = static_cast<int>(rect[1]) - 4, wide = static_cast<int>(rect[2]) + 8, tall = static_cast<int>(rect[3]) + 8;
		const std::string path = std::string(shots) + "/column_graded_455.ppm";
		std::FILE *out = std::fopen(path.c_str(), "wb");
		REQUIRE(out != nullptr);
		std::fprintf(out, "P6\n%d %d\n255\n", 2 * wide + 4, tall);
		for (int y = 0; y < tall; ++y) {
			for (int at = 0; at < 2 * wide + 4; ++at) {
				double rgb[3] = { 1.0, 1.0, 1.0 };
				if (at < wide || at >= wide + 4) {
					lab::optics_area_truth(at < wide ? scene : stepped, x0 + (at < wide ? at : at - wide - 4), y0 + y, 1, rgb);
				}
				for (const double c : rgb) {
					const double v = std::clamp(c, 0.0, 1.0);
					std::fputc(static_cast<int>((v <= 0.0031308 ? 12.92 * v : 1.055 * std::pow(v, 1.0 / 2.4) - 0.055) * 255.0 + 0.5), out);
				}
			}
		}
		std::fclose(out);
		MESSAGE("written " << path << ": graded (left), stepped (right)");
	}
	const auto colour = [&](const lab::OpticsScene &of, int y) {
		double rgb[3];
		lab::optics_truth(of, x, y, rgb);
		return lab::to_lab(chem::optics::Xyz{ 0.4124564 * rgb[0] + 0.3575761 * rgb[1] + 0.1804375 * rgb[2], 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2],
				0.0193339 * rgb[0] + 0.1191920 * rgb[1] + 0.9503041 * rgb[2] });
	};
	const auto delta = [](const lab::CieLab &a, const lab::CieLab &b) { return std::sqrt((a.l - b.l) * (a.l - b.l) + (a.a - b.a) * (a.a - b.a) + (a.b - b.b) * (a.b - b.b)); };
	double now = 0.0, before = 0.0;
	for (size_t k = 1; k < bands.size(); ++k) {
		const int y = static_cast<int>(std::floor(rect[1] + rect[3] - bands[k].bottom / cm)); // (the row the boundary lies in)
		const int under = level(y) < bands[k].bottom ? y : y + 1, over = under - 1;
		REQUIRE(level(under) < bands[k].bottom);
		REQUIRE(level(over) >= bands[k].bottom);
		const double drawn = delta(colour(scene, under), colour(scene, over)), was = delta(colour(stepped, under), colour(stepped, over));
		MESSAGE("the boundary " << k << " at " << bands[k].bottom << " cm (rows " << over << ", " << under << "): Delta E " << drawn << " against " << was << " stepped");
		now += drawn;
		before += was;
	}
	CHECK(now < 0.6 * before);
	// at a band's middle its own colour, as before
	for (size_t k = 1; k + 1 < bands.size(); ++k) {
		const int y = static_cast<int>(std::floor(rect[1] + rect[3] - bands[k].middle / cm));
		CHECK(delta(colour(scene, y), colour(stepped, y)) < 0.25 * delta(colour(stepped, y), colour(stepped, y - static_cast<int>((bands[k].top - bands[k].bottom) / cm))) + 0.5);
	}
	CHECK(lab::check_O2(scene, x, static_cast<int>(std::floor(rect[1] + rect[3] - bands[3].bottom / cm))) == "");
	CHECK(lab::check_O2(scene, x, static_cast<int>(std::floor(rect[1] + rect[3] - bands[4].middle / cm))) == "");
	// a step the column holds: two layers, each a band of its own colour to its boundary (its ends' shares none)
	{
		std::unique_ptr<lab::Ui> two = lab::Ui::open(graded_bench({ 0.0, 0.112 }, 80.0), why);
		REQUIRE_MESSAGE(two != nullptr, why);
		two->frame(0.0);
		const std::vector<BandEntry> step = bands_of(two->optics(), "beaker");
		REQUIRE(step.size() == 2);
		CHECK((step[0].down == 0.0 && step[0].up == 0.0 && step[1].down == 0.0 && step[1].up == 0.0));
	}
	// a step beside a gradient: three layers, the middle one with the foot's amount; the middle runs on into neither
	// (its slope limited by the step over it to none)
	{
		std::unique_ptr<lab::Ui> three = lab::Ui::open(graded_bench({ 0.0, 0.03, 0.031 }, 40.0), why);
		REQUIRE_MESSAGE(three != nullptr, why);
		three->frame(0.0);
		const std::vector<BandEntry> by = bands_of(three->optics(), "beaker");
		REQUIRE(by.size() == 3);
		MESSAGE("beside a step: the middle band runs on by " << by[1].down << " and " << by[1].up);
		CHECK(by[1].up < 0.05);
	}
}

TEST_CASE("column: on the screen oil over water meets it at a step, its band running on into none (Stage 455)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/oil_and_water.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (const char *c : { R"({"do": "pour", "from": "oil", "to": "blue", "ml": 30})", R"({"do": "wait", "seconds": 20})" }) {
		REQUIRE_MESSAGE(ui->lab().command(c, why), why);
	}
	ui->frame(0.0);
	REQUIRE(lab::check_O1(ui->optics()) == "");
	int layered = 0;
	for (const lab::ItemView &v : ui->lab().view().items) {
		if (v.layers.size() < 2 || lab::optics_body(ui->optics(), v.id) < 0) {
			continue;
		}
		const std::vector<BandEntry> bands = bands_of(ui->optics(), v.id);
		for (size_t k = 0; k < bands.size() && k < v.layers.size(); ++k) {
			const lab::LayerView &layer = v.layers[v.layers.size() - 1 - k];
			if (layer.apart) {
				++layered;
				CHECK(bands[k].down == 0.0);
				CHECK(bands[k - 1].up == 0.0);
			}
		}
	}
	MESSAGE(layered << " boundaries of liquids that do not mix");
	CHECK(layered >= 1);
}
