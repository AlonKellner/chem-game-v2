// (Stage 1746, GAME_SPEC §12.8, SM1) A liquid that comes in at once, or goes at once, has its SURFACE go smoothly, whatever the
// vessel's shape. It was its volume: in a funnel's point 2 mL of 56 stand most of the way up, so the first frame had the
// liquid there at once (yield's step 14).
#include "lab/glassware.hpp"
#include "lab/optics_scene.hpp"
#include "lab/surface.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>
#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace L = lab::optics_layout;

// The law, set before any number was read: a smoothstep's greatest speed is 1.5 times its mean, so no frame of the 0.3 s it takes
// (a frame a lab step: what goes is eased by the lab's steps, Stage 764)
// moves the surface by more than 1.5 dt / 0.3 of its whole way (and a tenth of that for rounding).
TEST_CASE("a liquid that comes in at once rises by its height, and one that goes at once falls by it, in a funnel, a flask and a beaker (Stage 1746)") {
	struct Vessel {
		const char *kind;
		double ml;
	};
	constexpr double DT = 1.0 / 60.0, MOST = 1.1 * 1.5 * DT / 0.3;
	for (const Vessel &v : { Vessel{ "separating_funnel", 250.0 }, Vessel{ "conical_flask", 250.0 }, Vessel{ "beaker", 250.0 } }) {
		CAPTURE(v.kind);
		const lab::glass::Vessel *g = lab::glass::find(v.kind, v.ml);
		REQUIRE(g != nullptr);
		std::string why;
		const std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "seed": 1, "room": {"celsius": 20, "air_mol": 1000}, "items": [
			{"id": "mix", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [20, 9], "contents": {"water": {"g": 60}}},
			{"id": "cup", "kind": "vessel", "glassware": ")" + std::string(v.kind) + R"(", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [32, 9], "contents": {}}]})", why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		for (int k = 0; k < 30; ++k) {
			ui->frame(1.0 / 60.0);
		}
		// (on a floor it does not yet cover, a liquid is a puddle that spreads as thick as its surface tension has it: its height
		// goes from there, the game's own law of it)
		const std::vector<lab::ItemView> items = ui->lab().view().items;
		const auto held = std::find_if(items.begin(), items.end(), [](const lab::ItemView &i) { return i.id == "mix"; });
		REQUIRE(held != items.end());
		const double puddle = lab::surface::puddle(lab::surface::Liquid{ held->capillary_cm, held->wall_cos, held->dry_cos });
		REQUIRE(puddle > 0.0);
		REQUIRE(puddle < 0.3);
		const auto level = [&] { // (its liquid's surface over its inside's floor, cm)
			const lab::OpticsScene &scene = ui->optics();
			const int body = lab::optics_body(scene, "cup");
			REQUIRE(body >= 0);
			const double *lie = &scene.lies[static_cast<size_t>(body) * L::SHAPE_BLOCK * 4];
			return lie[14] > 0.5 ? std::max(lie[15] - g->floor, puddle) : puddle;
		};
		for (const bool comes : { true, false }) {
			CAPTURE(comes);
			const std::string pour = comes ? R"({"do": "pour", "from": "mix", "to": "cup", "all": true})" : R"({"do": "pour", "from": "cup", "to": "mix", "all": true})";
			double was = level(), most = 0.0;
			const double first = was;
			REQUIRE_MESSAGE(ui->lab().command(pour, why), why);
			for (int k = 0; k < 60; ++k) {
				ui->frame(DT);
				const double now = level();
				most = std::max(most, std::fabs(now - was));
				was = now;
			}
			const double way = std::max(was, first); // (from the floor itself, where the surface begins or ends, a puddle or not)
			const std::string which = std::string(v.kind) + (comes ? ", filled: " : ", emptied: ");
			MESSAGE(which << way << " cm, by at most " << most << " in a frame, " << most / way << " of the way (the law's " << MOST << ")");
			REQUIRE(way > 1.0);
			CHECK(most <= MOST * way);
		}
	}
}

// (GAME_SPEC §12.8, SM1) What a first liquid holds up comes in with it. All of it was there in the first of the liquid: a trace of
// copper oxide nobody sees in 56 mL was drawn in next to none, at 4e10 a centimetre. The law: as it
// comes, the liquid is never thicker with its grains than it is once it has come (their extinction a centimetre; a tenth for
// what settles in that half second). Water poured at once on a powder, the stirrer on.
TEST_CASE("a first liquid that comes in at once is at no moment thicker with what it holds up than when it has come (Stage 1746)") {
	for (const std::string &oxide_g : { std::string("0.002"), std::string("0.5") }) {
		CAPTURE(oxide_g);
		std::string why;
		const std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "seed": 1, "room": {"celsius": 20, "air_mol": 1000}, "items": [
			{"id": "mix", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [20, 9], "contents": {"water": {"g": 60}}},
			{"id": "cup", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [32, 9], "contents": {"copper_oxide": {"g": )" + oxide_g + R"(, "sizes": [{"um": 5, "share": 1}]}}}]})", why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "stir", "vessel": "cup", "on": true})", why), why);
		ui->frame(1.0 / 60.0);
		const auto haze = [&] {
			const lab::OpticsScene &scene = ui->optics();
			const int body = lab::optics_body(scene, "cup");
			REQUIRE(body >= 0);
			return static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::MORE) * 4]);
		};
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "pour", "from": "mix", "to": "cup", "all": true})", why), why);
		ui->frame(0.0003); // (a thousandth of the time it takes to come)
		double most = haze();
		for (int k = 0; k < 30; ++k) {
			ui->frame(1.0 / 60.0);
			most = std::max(most, haze());
		}
		const double come = haze();
		MESSAGE(oxide_g << " g of oxide: at most " << most << " a centimetre as it comes, " << come << " once it has");
		REQUIRE(come > 0.0);
		CHECK(most <= 1.1 * come);
	}
}

// (GAME_SPEC §12.8, SM1) Two changes at once, one on the other: a pour in, and before it is drawn in, some of it gone again (a funnel
// that drains as the lab's clock runs on; alarm 1975). At their first moment the screen has what it had. The arrivals were taken back
// oldest first: all that came from the less that was left, so a funnel with 1.3 mL in it was drawn dry. Both orders of the two.
TEST_CASE("a pour in and one out before it is drawn: at their first moment the surface stands where it stood (Stage 1746)") {
	const lab::glass::Vessel *g = lab::glass::find("separating_funnel", 250.0);
	REQUIRE(g != nullptr);
	for (const bool in_first : { true, false }) {
		CAPTURE(in_first);
		std::string why;
		const std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "seed": 1, "room": {"celsius": 20, "air_mol": 1000}, "items": [
			{"id": "mix", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [20, 9], "contents": {"water": {"g": 100}}},
			{"id": "cup", "kind": "vessel", "glassware": "separating_funnel", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [32, 9], "contents": {"water": {"g": 10}}}]})", why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		for (int k = 0; k < 30; ++k) {
			ui->frame(1.0 / 60.0);
		}
		const auto level = [&] {
			const lab::OpticsScene &scene = ui->optics();
			const int body = lab::optics_body(scene, "cup");
			REQUIRE(body >= 0);
			const double *lie = &scene.lies[static_cast<size_t>(body) * L::SHAPE_BLOCK * 4];
			return lie[14] > 0.5 ? lie[15] - g->floor : 0.0;
		};
		const std::string in = R"({"do": "pour", "from": "mix", "to": "cup", "ml": 60})", out = R"({"do": "pour", "from": "cup", "to": "mix", "ml": )" + std::string(in_first ? "40" : "8") + "}"; // (in first: more goes than it had)
		const double was = level();
		REQUIRE(was > 0.5);
		REQUIRE_MESSAGE(ui->lab().command(in_first ? in : out, why), why);
		ui->frame(0.0001); // (a three thousandth of the time either takes)
		const double between = level();
		REQUIRE_MESSAGE(ui->lab().command(in_first ? out : in, why), why);
		ui->frame(0.0001);
		const double now = level();
		for (int k = 0; k < 60; ++k) {
			ui->frame(1.0 / 60.0);
		}
		MESSAGE(was << " cm, then " << between << ", then " << now << "; " << level() << " once both are drawn");
		CHECK(level() > was + 0.5);
		CHECK(std::fabs(between - was) < 0.01);
		CHECK(std::fabs(now - was) < 0.01);
	}
}
