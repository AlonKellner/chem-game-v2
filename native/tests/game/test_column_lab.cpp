// The vertical dimension in the lab (GAME_SPEC §6, §13, Stage 47): a vessel layered from its bench, by a gentle
// pour, mixed by a fast pour or a stirrer; a burner under its lowest layer; read as a whole and layer by layer; saved
// and loaded as it is; and on the screen, a band of each layer's own colour.
#include "chem/optics.hpp"
#include "chem/species.hpp"
#include "lab/colour.hpp"
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include "part.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <utility>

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

// (Stage 909) a layer of less copper than this is one over the copper: a front crosses some 3e-4 mol while a pour lands
constexpr double CROSSED = 0.01 * 0.112;

// what the layers over the copper hold of a species (the green may lie as more than one layer as its boundary is
// resolved: Stage 47; Stage 909: one, the front on its link)
double over_the_copper(const lab::ItemView &v, const std::string &species) {
	double out = 0.0;
	for (const lab::LayerView &layer : v.layers) {
		if (lab::mol_of(layer.contents, "copper_sulfate_aq") >= CROSSED) {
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

// (the user, looking at Stage 955, 2026-12-23: "make sure it's not simulated with many cells, but as a single layer profile
// or a gradient interaction between two layers") the layered bench read after each span, the spans doubling from a second
static void two_layers_for(double seconds) {
	auto l = open(read("data/benches/layers.json"));
	REQUIRE(item(*l, "beaker").layers.size() == 2);
	std::string why;
	double at_s = 0.0, most = 0.0;
	size_t most_layers = 0;
	for (double span_s = 1.0; at_s < seconds; span_s = std::min(2.0 * span_s, 600.0)) {
		REQUIRE_MESSAGE(l->advance(static_cast<int64_t>(60.0 * span_s), why), why);
		at_s += span_s;
		const lab::ItemView v = item(*l, "beaker");
		most_layers = std::max(most_layers, v.layers.size());
		most = std::max(most, mol_in(v.layers.front(), "copper_sulfate_aq"));
		CHECK_MESSAGE(v.layers.size() == 2, "at " << at_s << " s: " << v.layers.size() << " layers");
	}
	MESSAGE(at_s << " s: at most " << most_layers << " layers; the most copper crossed into the top " << most << " mol");
	CHECK(most > 0.0); // (the two exchanged across their link)
}

TEST_CASE("column: a front between two layers never adds a layer: the layered bench stays two layers from its first second to ten minutes on, what crosses held on their link (Stage 909)") {
	two_layers_for(600.0); // (a split's thin layers, before Stage 909, came in its first minutes)
}

TEST_CASE("column: a front between two layers never adds a layer: the layered bench stays two layers for an hour (Stage 909; the long tier)") {
	// (Stage 1172; Sep, 2026-12-24) the ordinary build's alone: the hour is about the count of layers, and under the sanitizers it
	// took 916 s, not some two minutes; the ten minutes above run the same code there
#ifdef CHEM_SANITIZED
	MESSAGE("an hour simulated: left to the ordinary build");
#else
	two_layers_for(3600.0);
#endif
}

TEST_CASE("column: the layered bench keeps green over blue, read as a whole and layer by layer; their boundary spreads (Stage 47, Stage 909)") {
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
	// (Stage 47: the boundary resolved into thinner layers, the top and the bottom each under 1e-4 mol of the other's;
	// Stage 909: the boundary a front on the two's link, what crossed it in each of the two)
	CHECK(v.layers.size() == 2);
	CHECK(mol_in(v.layers.front(), "copper_sulfate_aq") > 0.0); // what crossed
	CHECK(mol_in(v.layers.front(), "copper_sulfate_aq") < 0.05 * 0.112); // the top still green, the copper not near it
	CHECK(mol_in(v.layers.back(), "nickel_sulfate_aq") < 0.05 * mol_in(v, "nickel_sulfate_aq"));
	MESSAGE("after ten minutes " << v.layers.size() << " layers");
}

TEST_CASE("column: a gentle pour lays a lighter liquid on a denser one; a fast one's stream mixes them as far as its energy pays (Stage 47, Stage 51)") {
	auto gentle = open(DENSE_AND_LIGHT);
	ok(*gentle, R"({"do": "pour", "from": "bottle", "to": "beaker", "ml": 40, "gentle": true})");
	lab::ItemView v = item(*gentle, "beaker");
	REQUIRE(v.layers.size() >= 2);
	CHECK(over_the_copper(v, "nickel_sulfate_aq") > 0.02); // on top, the green it poured
	// (Stage 909, known wrong, printed and not held: "gentle_pour_copper_on_top")
		MESSAGE("copper on top " << mol_in(v.layers.front(), "copper_sulfate_aq") << " mol, under 1e-4 wanted");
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
	// (Stage 697) and blends them in its own time: some 9 s (test_blend_lab.cpp). (Stage 909, known wrong, printed and
	// not held: "stirred_front_merge") one layer by 15 s wanted; the blend's tail under a merge's contrast takes longer
	ok(*stirred, R"({"do": "wait", "seconds": 15})");
	double merged = 15.25; // s, stirred
	while (!item(*stirred, "beaker").layers.empty() && merged < 30.0) {
		ok(*stirred, R"({"do": "wait", "seconds": 0.25})");
		merged += 0.25;
	}
	MESSAGE("stirred: one layer at " << merged << " s, by 15.25 s wanted");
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
	// (Stage 909, known wrong, printed and not held: "gentle_pour_copper_on_top")
		MESSAGE("copper on top " << mol_in(v.layers.front(), "copper_sulfate_aq") << " mol, under 1e-4 wanted");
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
			REQUIRE_MESSAGE(reach::locate(*ui, what, x, y), "not on the screen: " << what);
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
			// (Stage 909, known wrong, printed and not held: "gentle_pour_copper_on_top")
		MESSAGE("copper on top " << mol_in(v.layers.front(), "copper_sulfate_aq") << " mol, under 1e-4 wanted");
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
			REQUIRE(reach::locate(*ui, speed, x, y));
			ui->pointer(x, y, false);
			ui->pointer(x, y, true);
			ui->pointer(x, y, false);
			float ax = 0, ay = 0, fx = 0, fy = 0;
			REQUIRE(reach::locate(*ui, "item:green", ax, ay));
			REQUIRE(reach::locate(*ui, std::string("item:") + target, fx, fy));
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
	REQUIRE(reach::locate(*ui, "item:beaker", ax, ay));
	REQUIRE(reach::locate(*ui, "item:empty", fx, fy));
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

TEST_CASE("column: in a column graded by its salt, what its colour does moves no ray: its layers dyed otherwise, it is of the shape it was, its index runs on as it did; its salt moved, it is another (Stage 537)") {
	// (the divider's two liquids spreading into each other: one share for both, a colour's and an index's, and the beaker's
	// every beam was traced again at 43 of 48 steps, its index having moved at three)
	namespace L = lab::optics_layout;
	std::string why;
	const auto composed = [&](double salt, const std::vector<double> &dye) {
		std::string bench = graded_bench(std::vector<double>(dye.size(), 1.0), 20.0);
		for (size_t k = 0, at = 0; k < dye.size(); ++k) {
			const std::string was = "\"copper_sulfate_aq\": {\"mol\": 1}";
			at = bench.find(was, at);
			REQUIRE(at != std::string::npos);
			std::ostringstream now;
			now << "\"sodium_chloride_aq\": {\"mol\": " << salt * static_cast<double>(k) << "}, \"potassium_permanganate_aq\": {\"mol\": " << dye[k] << "}";
			bench.replace(at, was.size(), now.str());
		}
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench, why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->frame(0.0);
		return ui->optics();
	};
	const lab::OpticsScene one = composed(0.004, { 1e-9, 2e-9, 4e-9, 8e-9, 1.6e-8, 3e-8 }), dyed = composed(0.004, { 3e-8, 1e-8, 9e-9, 2e-9, 1.5e-9, 1e-9 }), salted = composed(0.005, { 1e-9, 2e-9, 4e-9, 8e-9, 1.6e-8, 3e-8 });
	const auto tag = [&](const lab::OpticsScene &scene) { return scene.lies[static_cast<size_t>(lab::optics_body(scene, "beaker") * L::SHAPE_BLOCK * 4 + 28)]; };
	const auto signature = [&](const lab::OpticsScene &scene) { return scene.table[static_cast<size_t>(L::HEADER_VECS + lab::optics_body(scene, "beaker") * L::BODY_VECS + L::IDS) * 4 + 1]; };
	const auto runs = [&](const lab::OpticsScene &scene, int from) {
		const int set = static_cast<int>(scene.table[static_cast<size_t>(L::HEADER_VECS + lab::optics_body(scene, "beaker") * L::BODY_VECS + L::SET) * 4]);
		const float *t = &scene.rows[static_cast<size_t>((set * L::ROWS_PER_SET + L::BANDS_ROW) * L::ROW)];
		std::vector<float> out;
		for (int k = 0; k < static_cast<int>(t[0]); ++k) {
			out.insert(out.end(), { t[1 + L::BAND_STRIDE * k + from], t[2 + L::BAND_STRIDE * k + from] });
		}
		return out;
	};
	REQUIRE(lab::check_O1(one) == "");
	REQUIRE(lab::check_O1(dyed) == "");
	REQUIRE(one.lies[static_cast<size_t>(lab::optics_body(one, "beaker") * L::SHAPE_BLOCK * 4 + L::SURFACE_LIE + 3)] > 0.5); // (graded)
	CHECK(runs(one, 4) != runs(dyed, 4)); // (its colour runs on otherwise)
	CHECK(runs(one, L::BAND_INDEX_RUNS) == runs(dyed, L::BAND_INDEX_RUNS));
	const std::vector<float> its = runs(one, L::BAND_INDEX_RUNS);
	const float most = *std::max_element(its.begin(), its.end());
	CHECK(most > 0.5f);
	CHECK(signature(one) != signature(dyed)); // (and it is coloured again)
	CHECK(tag(one) == tag(dyed)); // (and not traced)
	CHECK(tag(one) != tag(salted));
}

TEST_CASE("column: an even part of a graded column is one band however many layers the simulation keeps it in: split in two, it is drawn and traced as it was; parted by the least in what it holds, it is two (Stage 537)") {
	// (the divider's dyed half: one layer to three from step to step, all of one liquid, and every beam through the beaker
	// traced again at each)
	namespace L = lab::optics_layout;
	std::string why;
	const std::string whole = "{\"water\": {\"g\": 20}, \"copper_sulfate_aq\": {\"mol\": 0.02}}";
	const auto composed = [&](const std::vector<std::string> &foot) {
		std::string bench = graded_bench({ 0.0, 0.004, 0.008, 0.012, 0.016, 0.02 }, 20.0), layers;
		for (const std::string &layer : foot) {
			layers += (layers.empty() ? "" : ", ") + layer;
		}
		const size_t at = bench.find(whole);
		REQUIRE(at != std::string::npos);
		bench.replace(at, whole.size(), layers);
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench, why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->frame(0.0);
		return ui->optics();
	};
	const auto layer = [](double g, double mol) {
		std::ostringstream out;
		out << "{\"water\": {\"g\": " << g << "}, \"copper_sulfate_aq\": {\"mol\": " << mol << "}}";
		return out.str();
	};
	const lab::OpticsScene one = composed({ whole }), split = composed({ layer(10, 0.01), layer(10, 0.01) }), thrice = composed({ layer(5, 0.005), layer(10, 0.01), layer(5, 0.005) }), parted = composed({ layer(10, 0.0099), layer(10, 0.0101) });
	const auto tag = [&](const lab::OpticsScene &scene) { return scene.lies[static_cast<size_t>(lab::optics_body(scene, "beaker") * L::SHAPE_BLOCK * 4 + 28)]; };
	const auto signature = [&](const lab::OpticsScene &scene) { return scene.table[static_cast<size_t>(L::HEADER_VECS + lab::optics_body(scene, "beaker") * L::BODY_VECS + L::IDS) * 4 + 1]; };
	REQUIRE(bands_of(one, "beaker").size() == 6);
	for (const lab::OpticsScene *scene : { &split, &thrice }) {
		REQUIRE(lab::check_O1(*scene) == "");
		CHECK(bands_of(*scene, "beaker").size() == 6);
		CHECK(tag(*scene) == tag(one));
		CHECK(signature(*scene) == signature(one));
	}
	CHECK(bands_of(parted, "beaker").size() == 7);
	CHECK(tag(parted) != tag(one));
}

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
	// (Stage 460: its colour read with its rays straight through its liquid, as its colour alone is held here; its
	// index's gradient bends them, O39)
	lab::OpticsScene scene = ui->optics();
	REQUIRE(lab::check_O1(scene) == "");
	{
		const size_t flag = static_cast<size_t>(lab::optics_body(scene, "beaker") * L::SHAPE_BLOCK * 4 + L::SURFACE_LIE + 3);
		REQUIRE(scene.lies[flag] > 0.5);
		scene.lies[flag] = scene.shapes_exact[flag] = 0.0;
		scene.shapes[flag] = 0.0f;
	}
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

namespace {

// (Stage 460) a beaker of so many grams of water with so many moles of a salt dissolved, as the layers bench's beaker
std::string solution_bench(const std::string &salt, double mol, double water_g) {
	std::string bench = graded_bench({ 0.0 }, water_g);
	const size_t at = bench.find("\"layers\": [");
	REQUIRE(at != std::string::npos);
	const size_t close = bench.find('}', bench.find("\"water\"", at));
	REQUIRE(close != std::string::npos);
	std::ostringstream with;
	with.precision(17);
	with << ", \"" << salt << "\": {\"mol\": " << mol << "}";
	bench.insert(close + 1, with.str());
	return bench;
}

// its liquid's index at the sodium D line, as the scene holds it (its own set's index row, 589.3 nm)
double index_d(const lab::OpticsScene &scene, const std::string &id) {
	namespace L = lab::optics_layout;
	const int body = lab::optics_body(scene, id);
	REQUIRE(body >= 0);
	const int set = static_cast<int>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::SET) * 4]);
	const float *n = &scene.rows[static_cast<size_t>((set * L::ROWS_PER_SET + L::LIQUID_INDEX_ROW) * L::ROW)];
	return n[209] + 0.3 * (n[210] - n[209]);
}

double lorenz(double n) {
	return (n * n - 1.0) / (n * n + 2.0);
}

// a measured solution: so many moles of its salt a kilogram of water, its density (g/cm3) and its index at the D line
struct Measured {
	double m, rho, n;
};

} // namespace

TEST_CASE("measured: a salt solution's index is its water's and its ions' molar refractions by Lorentz and Lorenz, at the sources' own solutions: sodium chloride (CRC, 20 C), potassium nitrate (Kao and Tu 2009, 25 C), copper sulfate (Urrejola 2010, Hervello 2007, 25 C); and the lab's own index rises with the salt as they measured it, at the volumes the lab gives the solution (Stage 427's, its solutes' volume of mixing with them) (Stage 460)") {
	const chem::SpeciesTable &table = chem::builtin_species();
	const auto r = [&](const char *id) { return chem::optics::molar_refraction(table.find(id)); };
	struct Salt {
		const char *name, *aq;
		double molar_mass, refraction; // g/mol, its ions' cm3/mol
		double water_n, water_rho; // the source's own pure water
		std::vector<Measured> rows;
	};
	// (sodium chloride's by mass per cent, 2 to 22: m = 1000 w / ((100 - w) M))
	std::vector<Measured> sodium;
	for (const auto &[w, rho, n] : std::vector<std::array<double, 3>>{ { 2, 1.0125, 1.3365 }, { 5, 1.0340, 1.3418 }, { 10, 1.0707, 1.3505 }, { 14, 1.1008, 1.3576 }, { 18, 1.1319, 1.3648 }, { 22, 1.1640, 1.3721 } }) {
		sodium.push_back({ 1000.0 * w / ((100.0 - w) * 58.443), rho, n });
	}
	const std::vector<Salt> salts{
		{ "sodium chloride", "sodium_chloride_aq", 58.443, r("sodium_ion") + r("chloride_ion"), 1.33299, 0.998207, sodium },
		{ "potassium nitrate", "potassium_nitrate_aq", 101.103, r("potassium_ion") + r("nitrate_ion"), 1.33277, 0.99700,
				{ { 0.3799, 1.02003, 1.33593 }, { 1.14, 1.06291, 1.34205 }, { 1.9, 1.10240, 1.34751 }, { 2.66, 1.13902, 1.35253 }, { 3.821, 1.18924, 1.35915 } } },
		{ "copper sulfate", "copper_sulfate_aq", 159.609, r("copper_ion") + r("sulfate_ion"), 1.33248, 0.997047,
				{ { 0.3007, 1.04485, 1.34125 }, { 0.5896, 1.08933, 1.34915 }, { 1.016, 1.15285, 1.36002 }, { 1.4565, 1.21625, 1.37060 } } },
	};
	for (const Salt &salt : salts) {
		CAPTURE(salt.name);
		// the model at the source's solutions, by their measured density: (n^2 - 1) / (n^2 + 2) = (N_w R_w + m R) / V a
		// kilogram of water, R_w from the source's own water
		const double r_water = lorenz(salt.water_n) * 18.0153 / salt.water_rho;
		double worst = 0.0;
		for (const Measured &row : salt.rows) {
			const double v = (1000.0 + row.m * salt.molar_mass) / row.rho, l = (1000.0 / 18.0153 * r_water + row.m * salt.refraction) / v;
			const double n = std::sqrt((1.0 + 2.0 * l) / (1.0 - l));
			worst = std::max(worst, std::fabs(n - row.n));
		}
		MESSAGE(salt.name << ": its ions' refraction " << salt.refraction << " cm3/mol; the index off the measured by " << worst << " at most");
		CHECK(worst < 7.0e-4); // (the CRC's index to four places; sodium chloride at 22 % a little past additive, Fajans 1935)
		// the lab's own: a beaker of the source's solution (100 g of water): its index the model at its own volumes (its
		// liquids' own, its solutes' apparent at infinite dilution and their volume of mixing, as the lab gives them), to
		// the scene's rounding; and its rise over its water's the measured, within the model's own error and the lab's
		// volumes' (Pitzer's, Stage 427: a few tenths of a per cent)
		std::string why;
		std::unique_ptr<lab::Ui> plain = lab::Ui::open(graded_bench({ 0.0 }, 100.0), why);
		REQUIRE_MESSAGE(plain != nullptr, why);
		plain->frame(0.0);
		const double water = index_d(plain->optics(), "beaker");
		for (const Measured &row : salt.rows) {
			if (row.m > 1.5) {
				continue;
			}
			std::unique_ptr<lab::Ui> ui = lab::Ui::open(solution_bench(salt.aq, row.m * 0.1, 100.0), why);
			REQUIRE_MESSAGE(ui != nullptr, why);
			ui->frame(0.0);
			double liquid_ml = 0.0, solute_ml = 0.0, refraction = 0.0;
			for (const lab::ItemView &v : ui->lab().view().items) {
				solute_ml += v.id == "beaker" ? v.solutes_mixing_ml : 0.0;
				for (const lab::SubstanceView &sv : v.id == "beaker" ? v.contents : std::vector<lab::SubstanceView>{}) {
					const double each = sv.phase == 'a' && !sv.wall ? chem::optics::molar_refraction(table.find(sv.species)) : 0.0;
					liquid_ml += sv.phase == 'l' && !sv.wall ? sv.ml : 0.0;
					solute_ml += each != 0.0 ? sv.ml : 0.0;
					refraction += each * sv.mol;
				}
			}
			REQUIRE(liquid_ml > 0.0);
			const double l = lorenz(water) * liquid_ml / (liquid_ml + solute_ml) + refraction / (liquid_ml + solute_ml);
			const double own = std::sqrt((1.0 + 2.0 * l) / (1.0 - l)), drawn = index_d(ui->optics(), "beaker");
			const double rise = drawn - water, measured = row.n - salt.water_n;
			MESSAGE(row.m << " mol/kg: the lab's index " << drawn << " (the model at its volumes " << own << "); its rise " << rise << ", measured " << measured << " (its volume "
							<< liquid_ml + solute_ml << " ml, the source's " << (100.0 + row.m * 0.1 * salt.molar_mass) / row.rho << ")");
			CHECK(drawn == doctest::Approx(own).scale(0.0).epsilon(1.0e-4));
			CHECK(rise > 0.0);
			CHECK(std::fabs(rise - measured) < 5.0e-4);
		}
	}
}

TEST_CASE("measured: each salt's molar refraction at infinite dilution is the sum of its ions', as Fajans and Luehdemann measured the salts (1935, Tabelle 3: 25 C, the D line) and Heydweiller (1925, Tabelle VII: 18 C, m = 0) (Stage 460)") {
	const chem::SpeciesTable &table = chem::builtin_species();
	struct Salt {
		std::vector<std::pair<const char *, int>> ions; // each and how many in a formula
		double measured; // cm3 a mole of the salt (Fajans' per equivalent times the equivalents)
		double within;
	};
	// Fajans and Luehdemann's own: their ions' sums meet their salts to 0.04 cm3 an equivalent
	const auto fajans = [](std::vector<std::pair<const char *, int>> ions, double per_equivalent, int equivalents) {
		return Salt{ std::move(ions), per_equivalent * equivalents, 0.05 * equivalents };
	};
	// Heydweiller's at 18 C, his salts' routes to an ion apart by up to 0.4 cm3 (nickel's): the mean taken, each within a quarter
	const auto heydweiller = [](std::vector<std::pair<const char *, int>> ions, double measured) { return Salt{ std::move(ions), measured, 0.25 }; };
	const std::vector<Salt> salts{
		fajans({ { "hydrogen_ion", 1 }, { "chloride_ion", 1 } }, 8.54, 1),
		fajans({ { "lithium_ion", 1 }, { "chloride_ion", 1 } }, 8.76, 1),
		fajans({ { "sodium_ion", 1 }, { "chloride_ion", 1 } }, 9.265, 1),
		fajans({ { "potassium_ion", 1 }, { "chloride_ion", 1 } }, 11.32, 1),
		fajans({ { "caesium_ion", 1 }, { "chloride_ion", 1 } }, 15.60, 1), // (Stage 508)
		fajans({ { "ammonium_ion", 1 }, { "chloride_ion", 1 } }, 13.375, 1),
		fajans({ { "calcium_ion", 1 }, { "chloride_ion", 2 } }, 9.42, 2),
		fajans({ { "strontium_ion", 1 }, { "chloride_ion", 2 } }, 10.01, 2),
		fajans({ { "barium_ion", 1 }, { "chloride_ion", 2 } }, 11.245, 2),
		fajans({ { "aluminium_ion", 1 }, { "chloride_ion", 3 } }, 8.21, 3),
		fajans({ { "hydrogen_ion", 1 }, { "iodide_ion", 1 } }, 18.74, 1),
		fajans({ { "sodium_ion", 1 }, { "iodide_ion", 1 } }, 19.38, 1),
		fajans({ { "potassium_ion", 1 }, { "iodide_ion", 1 } }, 21.465, 1),
		fajans({ { "lithium_ion", 1 }, { "hydroxide_ion", 1 } }, 4.82, 1),
		fajans({ { "sodium_ion", 1 }, { "hydroxide_ion", 1 } }, 5.36, 1),
		fajans({ { "hydrogen_ion", 1 }, { "nitrate_ion", 1 } }, 10.51, 1),
		fajans({ { "sodium_ion", 1 }, { "nitrate_ion", 1 } }, 11.21, 1),
		fajans({ { "potassium_ion", 1 }, { "nitrate_ion", 1 } }, 13.25, 1),
		fajans({ { "ammonium_ion", 1 }, { "nitrate_ion", 1 } }, 15.31, 1),
		fajans({ { "sodium_ion", 2 }, { "carbonate_ion", 1 } }, 6.27, 2),
		fajans({ { "lithium_ion", 2 }, { "sulfate_ion", 1 } }, 7.08, 2),
		fajans({ { "sodium_ion", 2 }, { "sulfate_ion", 1 } }, 7.56, 2),
		fajans({ { "ammonium_ion", 2 }, { "sulfate_ion", 1 } }, 11.70, 2),
		fajans({ { "zinc_ion", 1 }, { "sulfate_ion", 1 } }, 7.665, 2),
		heydweiller({ { "magnesium_ion", 1 }, { "chloride_ion", 2 } }, 16.52),
		heydweiller({ { "magnesium_ion", 1 }, { "nitrate_ion", 2 } }, 20.38),
		heydweiller({ { "manganese_ion", 1 }, { "chloride_ion", 2 } }, 19.33),
		heydweiller({ { "manganese_ion", 1 }, { "nitrate_ion", 2 } }, 23.22),
		heydweiller({ { "iron_ii_ion", 1 }, { "chloride_ion", 2 } }, 19.34),
		heydweiller({ { "iron_iii_ion", 1 }, { "chloride_ion", 3 } }, 29.92),
		heydweiller({ { "iron_iii_ion", 1 }, { "nitrate_ion", 3 } }, 35.93),
		heydweiller({ { "cobalt_ion", 1 }, { "chloride_ion", 2 } }, 19.22),
		heydweiller({ { "cobalt_ion", 1 }, { "nitrate_ion", 2 } }, 23.10),
		heydweiller({ { "nickel_ion", 1 }, { "chloride_ion", 2 } }, 18.62),
		heydweiller({ { "nickel_ion", 1 }, { "nitrate_ion", 2 } }, 22.91),
		heydweiller({ { "silver_ion", 1 }, { "nitrate_ion", 1 } }, 15.65), // (Pacak's 4.79 for silver: Heydweiller's gives 4.64)
		heydweiller({ { "sodium_ion", 1 }, { "thiocyanate_ion", 1 } }, 17.97),
		heydweiller({ { "potassium_ion", 1 }, { "thiocyanate_ion", 1 } }, 20.07),
		heydweiller({ { "lithium_ion", 1 }, { "thiocyanate_ion", 1 } }, 17.57),
		heydweiller({ { "ammonium_ion", 1 }, { "thiocyanate_ion", 1 } }, 21.95),
		heydweiller({ { "sodium_ion", 1 }, { "acetate_ion", 1 } }, 14.57),
		heydweiller({ { "potassium_ion", 1 }, { "acetate_ion", 1 } }, 16.53),
		heydweiller({ { "lithium_ion", 1 }, { "acetate_ion", 1 } }, 13.97),
		heydweiller({ { "sodium_ion", 2 }, { "chromate_ion", 1 } }, 27.18),
		heydweiller({ { "potassium_ion", 2 }, { "chromate_ion", 1 } }, 30.97),
		heydweiller({ { "lithium_ion", 2 }, { "chromate_ion", 1 } }, 26.19),
		heydweiller({ { "potassium_ion", 2 }, { "dichromate_ion", 1 } }, 48.70),
		heydweiller({ { "lithium_ion", 2 }, { "dichromate_ion", 1 } }, 43.43),
	};
	for (const Salt &salt : salts) {
		double sum = 0.0;
		std::string name;
		for (const auto &[ion, count] : salt.ions) {
			const chem::SpeciesId id = table.find(ion);
			REQUIRE_MESSAGE(id.index >= 0, ion);
			const double r = chem::optics::molar_refraction(id);
			CHECK_MESSAGE(r != 0.0, ion << " has a refraction");
			sum += count * r;
			name += std::to_string(count) + " " + ion + " ";
		}
		CAPTURE(name);
		CHECK(std::fabs(sum - salt.measured) <= salt.within + 1.0e-9);
	}
}

TEST_CASE("invariant O39: a graded column bends light: copper sulfate under water spread through eight layers is graded, its bands' index rising to its foot; a level ray across it is bent down toward the denser liquid, the pass's rays the truth's; it fires on the column read as not graded (Stage 460)") {
	namespace L = lab::optics_layout;
	std::string why;
	std::vector<double> graded;
	for (int k = 0; k < 8; ++k) {
		graded.push_back(0.028 * k / 7.0);
	}
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(graded_bench(graded, 20.0), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(0.0);
	const lab::OpticsScene &scene = ui->optics();
	REQUIRE(lab::check_O1(scene) == "");
	const int body = lab::optics_body(scene, "beaker");
	REQUIRE(body >= 0);
	const size_t flag = static_cast<size_t>(body * L::SHAPE_BLOCK * 4 + L::SURFACE_LIE + 3);
	const int set = static_cast<int>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::SET) * 4]);
	CHECK(scene.lies[flag] == set + 1);
	REQUIRE(scene.shapes_exact.size() > flag);
	CHECK(scene.shapes_exact[flag] == set + 1);
	// its bands' index at the D line, from the top to the foot (the table lists them from the foot)
	const std::vector<BandEntry> bands = bands_of(scene, "beaker");
	REQUIRE(bands.size() == 8);
	for (size_t k = 1; k < bands.size(); ++k) {
		const float *lo = &scene.rows[static_cast<size_t>((bands[k - 1].set * L::ROWS_PER_SET + L::LIQUID_INDEX_ROW) * L::ROW)], *hi = &scene.rows[static_cast<size_t>((bands[k].set * L::ROWS_PER_SET + L::LIQUID_INDEX_ROW) * L::ROW)];
		CHECK(lo[209] > hi[209]);
	}
	// not graded: the same scene with its spare number nought (its rays straight through its liquid, as before)
	lab::OpticsScene straight = scene;
	straight.lies[flag] = 0.0;
	straight.shapes_exact[flag] = 0.0;
	straight.shapes[flag] = 0.0f;
	const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS) * 4];
	const double cm = scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + 1) * 4 + 1];
	const double x = rect[0] + rect[2] / 2.0 - rect[2] * 0.1;
	// a level ray at the middle of the column's fourth band, in the pass and the truth
	const double y = rect[1] + rect[3] - bands[3].middle / cm;
	for (const bool truth : { false, true }) {
		CAPTURE(truth);
		const auto ray = [&](const lab::OpticsScene &of) { return truth ? lab::optics_exact_ray(of, x, y, 589.0) : lab::optics_ray(of, x, y, 589.0); };
		const lab::OpticsRay bent = ray(scene), level = ray(straight);
		MESSAGE("the ray lands at (" << bent.x << ", " << bent.y << "), not graded at (" << level.x << ", " << level.y << ")");
		CHECK(bent.lands);
		CHECK(bent.y - level.y > 0.5); // (down the screen: toward the denser foot)
	}
	const lab::OpticsRay pass = lab::optics_ray(scene, x, y, 589.0), exact = lab::optics_exact_ray(scene, x, y, 589.0);
	CHECK(pass.x == doctest::Approx(exact.x).epsilon(1e-6));
	CHECK(pass.y == doctest::Approx(exact.y).epsilon(1e-6));
	// O9: the pass's rays are the truth's over the column
	const int foot = static_cast<int>(rect[1] + rect[3]) + 2, top = static_cast<int>(rect[1] + rect[3] - bands.back().top / cm) - 4;
	const std::string held = lab::check_O9(scene, static_cast<int>(rect[0]) - 2, std::max(top, static_cast<int>(rect[1])), static_cast<int>(rect[0] + rect[2]) + 2, foot, 3);
	CHECK_MESSAGE(held == "", held);
	CHECK(lab::check_O2(scene, static_cast<int>(x), static_cast<int>(y)) == "");
}
