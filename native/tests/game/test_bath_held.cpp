// A vessel in a bath is held in it (Stage 1752, GAME_SPEC §6 "A vessel in a vessel"; the user, 2026-12-29, on puzzle 21:
// "The rim of the placed vessel is out of the bath surface with some margin", "The bottom of the placed vessel doesn't touch
// the bottom of the bath with some margin", "Both should hold, and the restrictive one makes the decision").
#include "chem/world.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"
#include "part.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {

using nlohmann::json;

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no " << id);
	return lab::ItemView{};
}

void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}

std::unique_ptr<lab::Lab> open(const std::string &bench) {
	std::string why;
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

struct Stands {
	double foot = 0.0, rim = 0.0, level = 0.0; // the foot over the bath's floor; the rim over its surface; that over its floor, cm
};

Stands stands(const lab::Lab &l, const std::string &id) {
	const lab::ItemView x = item(l, id), o = item(l, x.stands_in);
	const lab::glass::Vessel *gx = lab::glass::find(x.glassware, x.nominal_ml), *go = lab::glass::find(o.glassware, o.nominal_ml);
	REQUIRE(gx != nullptr);
	REQUIRE(go != nullptr);
	Stands s;
	s.level = go->level(o.condensed_ml + o.displaced_ml) - go->floor;
	s.foot = x.held_cm;
	s.rim = x.held_cm + gx->height - s.level;
	return s;
}

// how high what lies in the bath stands, laid level, over its floor, cm: its liquid's surface where that covers it
double heap(const lab::Lab &l, const std::string &id) {
	const lab::ItemView o = item(l, item(l, id).stands_in);
	const lab::glass::Vessel *g = lab::glass::find(o.glassware, o.nominal_ml);
	REQUIRE(g != nullptr);
	return g->level(std::max(o.held_ml(), o.condensed_ml) + o.displaced_ml) - g->floor;
}

// a `size` mL beaker of `ml` of water and a 50 mL one of `held` g beside it, a 250 mL one of water to pour
std::string bench(double ml, int size = 1000) {
	return R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20}, "items": [
		{"id": "bath", "at": [14, 20], "kind": "vessel", "volume_ml": )" + std::to_string(size) + R"(, "wall": "glass", "glassware": "beaker", "wall_g": 230, "contents": {"water": {"g": )" +
			std::to_string(ml) + R"(}}},
		{"id": "jug", "at": [30, 20], "kind": "vessel", "volume_ml": 1000, "wall": "glass", "glassware": "beaker", "wall_g": 230, "contents": {"water": {"g": 800}}},
		{"id": "cup", "at": [6, 23], "kind": "vessel", "volume_ml": 50, "wall": "glass", "glassware": "beaker", "wall_g": 40, "contents": {"water": {"g": 20}}},
		{"id": "cup_2", "at": [2, 23], "kind": "vessel", "volume_ml": 50, "wall": "glass", "glassware": "beaker", "wall_g": 40, "contents": {"water": {"g": 20}}}]})";
}

} // namespace

TEST_CASE("bath held: puzzle 21's cup stands in its ice bath with its rim over the surface and its foot off the floor (Stage 1752)") {
	json b = json::parse(pupil::read("data/puzzles/cold_back.json"));
	auto l = open(b.dump());
	ok(*l, R"({"do": "stand", "item": "cup", "in": "bath"})");
	const Stands s = stands(*l, "cup");
	MESSAGE("foot " << s.foot << " cm over the floor, rim " << s.rim << " cm over the surface, the bath " << s.level << " cm deep");
	CHECK(s.foot >= 0.5 - 1e-6);
	CHECK(s.rim >= 1.0 - 1e-3);
}

TEST_CASE("bath held: the more restrictive of the rim and the foot decides, in a bath of any depth (Stage 1752)") {
	for (const double ml : { 60.0, 150.0, 300.0, 400.0, 500.0, 700.0, 900.0 }) {
		CAPTURE(ml);
		auto l = open(bench(ml));
		ok(*l, R"({"do": "stand", "item": "cup", "in": "bath"})");
		const Stands s = stands(*l, "cup");
		MESSAGE(ml << " mL: foot " << s.foot << ", rim " << s.rim << ", deep " << s.level);
		CHECK(s.foot >= 0.5 - 1e-6);
		CHECK(s.rim >= 1.0 - 1e-3);
		CHECK(std::min(s.foot - 0.5, s.rim - 1.0) < 1e-2); // (one of them is at its margin: no higher than it need be)
		CHECK(s.foot < s.level); // (its foot is in the liquid)
	}
}

TEST_CASE("bath held: an empty vessel or a film is no bath, and at_mm is where it is said (Stage 1752)") {
	auto dry = open(bench(0.0));
	ok(*dry, R"({"do": "stand", "item": "cup", "in": "bath"})");
	CHECK(item(*dry, "cup").held_cm == 0.0);
	auto film = open(bench(10.0)); // (under the foot's margin deep: held over it, it would be out of it)
	ok(*film, R"({"do": "stand", "item": "cup", "in": "bath"})");
	CHECK(item(*film, "cup").held_cm == 0.0);
	auto said = open(bench(700.0));
	ok(*said, R"({"do": "stand", "item": "cup", "in": "bath", "at_mm": 0})");
	CHECK(item(*said, "cup").held_cm == 0.0);
	ok(*said, R"({"do": "wait", "seconds": 5})");
	CHECK(item(*said, "cup").held_cm == 0.0);
}

TEST_CASE("bath held: a second vessel, and a pour into the bath, raise what is held there, never in a jump (Stage 1752)") {
	auto l = open(bench(900.0, 2000)); // (room on its floor for two)
	ok(*l, R"({"do": "stand", "item": "cup", "in": "bath"})");
	ok(*l, R"({"do": "stand", "item": "cup_2", "in": "bath"})");
	double was = item(*l, "cup").held_cm, clock = chem::ticks_seconds(l->ticks());
	const double first = was;
	ok(*l, R"({"do": "pour", "from": "jug", "to": "bath", "ml": 300})");
	for (int k = 0; k < 400; ++k) {
		ok(*l, R"({"do": "wait", "seconds": 0.05})");
		const double now = item(*l, "cup").held_cm;
		CHECK(now >= was);
		const double s = chem::ticks_seconds(l->ticks());
		CHECK(now - was <= (s - clock) * 2.0 + 1e-6); // (a typed pour runs on for seconds of the lab's clock)
		was = now;
		clock = s;
	}
	for (const std::string id : { "cup", "cup_2" }) {
		const Stands s = stands(*l, id);
		MESSAGE(id << ": from " << first << " to " << s.foot << " cm; rim " << s.rim);
		CHECK(s.rim >= 0.7 - 1e-2);
	}
	CHECK(was > first + 1.0);
	// saved and loaded, it is held as it was, and goes on so
	const std::string saved = l->save();
	std::string why;
	auto again = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(item(*again, "cup").held_cm == item(*l, "cup").held_cm);
	ok(*l, R"({"do": "pour", "from": "jug", "to": "bath", "ml": 50})");
	ok(*again, R"({"do": "pour", "from": "jug", "to": "bath", "ml": 50})");
	ok(*l, R"({"do": "wait", "seconds": 10})");
	ok(*again, R"({"do": "wait", "seconds": 10})");
	CHECK(item(*again, "cup").held_cm == item(*l, "cup").held_cm);
	// taken out, it stands on the bench
	ok(*l, R"({"do": "place", "item": "cup", "at": [6, 23]})");
	CHECK(item(*l, "cup").held_cm == 0.0);
}

TEST_CASE("bath held: every bench with a bath: what fits in it stands with its rim over the surface (Stage 1752)") {
	int held = 0;
	for (const char *id : { "cold_back", "first_crystal", "both_alone", "no_cold_bath", "water_three_ways", "four_clear_cups", "copper_from_blue", "salt_fire", "clean_chalk", "blue_out", "base_leaves" }) {
		CAPTURE(id);
		json b = json::parse(pupil::read("data/puzzles/" + std::string(id) + ".json"));
		b.erase("setup");
		for (const json &o : b.at("items")) {
			const std::string bath = o.at("id");
			for (const json &i : b.at("items")) {
				if (i.at("id") == bath || o.value("glassware", "") != "beaker" || !o.contains("contents") || !o.at("contents").contains("water") /* a dry salt is no bath */ || (i.value("glassware", "") != "beaker" && i.value("glassware", "") != "test_tube")) {
					continue;
				}
				auto l = open(b.dump());
				std::string why;
				if (!l->command(json{ { "do", "stand" }, { "item", i.at("id") }, { "in", bath } }.dump(), why)) {
					continue;
				}
				const Stands s = stands(*l, i.at("id"));
				if (s.foot > 0.0) {
					++held;
					if (const double h = heap(*l, i.at("id")); h > s.rim + s.level) { // (its ice more than its water fills: listed, docs/TDD_1752)
						MESSAGE("a heap over the rim: " << std::string(id) << ", " << i.at("id") << " in " << bath << ": the ice laid level " << h << " cm over the floor, the rim " << s.rim + s.level);
					}
					CHECK_MESSAGE(s.rim >= 1.0 - 1e-3, i.at("id") << " in " << bath << ": " << s.rim);
					CHECK(s.foot >= 0.5 - 1e-6);
				} else {
					const lab::ItemView v = item(*l, bath);
					const lab::glass::Vessel *g = lab::glass::find(v.glassware, v.nominal_ml);
					CHECK_MESSAGE(g->level(v.condensed_ml) - g->floor <= 0.5, i.at("id") << " in " << bath << " stands on its floor under " << s.level << " cm");
				}
			}
		}
	}
	MESSAGE(held << " held");
	CHECK(held >= 6);
}

TEST_CASE("bath held: on the screen it is drawn as high as the lab holds it (Stage 1752)") {
	const auto at = [](const char *mm) {
		std::string why;
		auto ui = lab::Ui::open(bench(500.0), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ok(ui->lab(), std::string(R"({"do": "stand", "item": "cup", "in": "bath")") + mm + "}");
		for (int k = 0; k < 60; ++k) {
			ui->frame(1.0 / 60.0);
		}
		float x = 0, y = 0;
		REQUIRE(reach::locate(*ui, "item:cup", x, y));
		return std::pair<double, double>{ item(ui->lab(), "cup").held_cm, y };
	};
	const auto [low_cm, low] = at(R"(, "at_mm": 0)");
	const auto [mid_cm, mid] = at(R"(, "at_mm": 20)");
	const auto [held_cm, held] = at("");
	const double px_cm = (low - mid) / 2.0;
	MESSAGE(px_cm << " px a cm; held " << held_cm << " cm, drawn " << (low - held) / px_cm);
	CHECK(low_cm == 0.0);
	CHECK(mid_cm == doctest::Approx(2.0));
	CHECK(px_cm > 3.0);
	CHECK((low - held) / px_cm == doctest::Approx(held_cm).epsilon(0.03));
}

TEST_CASE("bath held: in the ice baths of puzzles 24, 28 and 41 the rim is over the ice too, for as long as they are stood in (Stage 1752)") {
	const std::pair<const char *, const char *> STOOD[] = { { "cold_back", "cup" }, { "both_alone", "cup" }, { "four_clear_cups", "pan_1" } };
	for (const auto &[id, cup] : STOOD) {
		CAPTURE(id);
		auto l = open(json::parse(pupil::read("data/puzzles/" + std::string(id) + ".json")).dump());
		ok(*l, json{ { "do", "stand" }, { "item", cup }, { "in", "bath" } }.dump());
		for (int k = 0; k < 4; ++k) {
			const Stands s = stands(*l, cup);
			CHECK(s.rim + s.level > heap(*l, cup) + 0.5);
			ok(*l, R"({"do": "wait", "seconds": 600})");
		}
	}
}

TEST_CASE("bath held: puzzle 24 as a player may do it, the bath stirred, the cup taken out and put back: held again, and the saltpetre comes (Stage 1752)") {
	auto l = open(json::parse(pupil::read("data/puzzles/cold_back.json")).dump());
	const auto grams = [&] {
		double g = 0.0;
		for (const auto &c : item(*l, "cup").contents) {
			g += c.species == "potassium_nitrate" ? c.g : 0.0;
		}
		return g;
	};
	ok(*l, R"({"do": "stand", "item": "cup", "in": "bath"})");
	ok(*l, R"({"do": "stir", "vessel": "bath", "on": true})");
	ok(*l, R"({"do": "stir", "vessel": "cup", "on": true})");
	ok(*l, R"({"do": "wait", "seconds": 600})");
	CHECK(stands(*l, "cup").rim >= 0.7 - 1e-2);
	ok(*l, R"({"do": "place", "item": "cup", "at": [6, 23]})");
	ok(*l, R"({"do": "wait", "seconds": 60})");
	CHECK(item(*l, "cup").held_cm == 0.0);
	ok(*l, R"({"do": "stand", "item": "cup", "in": "bath"})");
	const Stands s = stands(*l, "cup");
	CHECK(s.foot >= 0.5 - 1e-6);
	CHECK(s.rim >= 1.0 - 1e-3);
	ok(*l, R"({"do": "wait", "seconds": 900})");
	MESSAGE("out for a minute and back: " << grams() << " g at " << item(*l, "cup").celsius << " C");
	CHECK(grams() >= 5.0);
}

TEST_CASE("bath held: the ice baths of puzzles 24, 28 and 41 melt from the first moment, and tell nothing else of themselves (Stage 1752)") {
	for (const char *id : { "cold_back", "both_alone", "four_clear_cups" }) {
		CAPTURE(id);
		auto l = open(json::parse(pupil::read("data/puzzles/" + std::string(id) + ".json")).dump());
		for (int k = 0; k < 20; ++k) {
			ok(*l, R"({"do": "wait", "seconds": 1})");
			const lab::ItemView bath = item(*l, "bath");
			REQUIRE(bath.reactions.size() == 1); // (never the steam that condenses on it beside: Stage 1542)
			CHECK(bath.reactions[0].equation == "H2O(s) -> H2O(l)");
		}
	}
}

TEST_CASE("bath held: in puzzle 41 the bath's stand takes no press: the chalk beside it, and each of the two pans it holds, is what a press on it takes (Stage 1752)") {
	std::string why;
	auto ui = lab::Ui::open(json::parse(pupil::read("data/puzzles/four_clear_cups.json")).dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ok(ui->lab(), R"({"do": "stand", "item": "pan_1", "in": "bath"})");
	ok(ui->lab(), R"({"do": "stand", "item": "pan_2", "in": "bath"})");
	for (int k = 0; k < 90; ++k) {
		ui->frame(1.0 / 60.0);
	}
	// (each asked over all of its own rectangle but its edges, where a neighbour's press area may begin)
	for (const std::string id : { "chalk", "pan_1", "pan_2" }) {
		CAPTURE(id);
		int asked = 0, own = 0;
		std::string centre, others; // (what took the rest, and where, tenths of it across and down)
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name != "item:" + id) {
				continue;
			}
			for (int i = 1; i < 10; ++i) {
				for (int j = 1; j < 10; ++j) {
					++asked;
					const std::string takes = ui->press_takes(e.x + e.w * static_cast<float>(i) / 10.0f, e.y + e.h * static_cast<float>(j) / 10.0f);
					own += takes == "item:" + id ? 1 : 0;
					centre = i == 5 && j == 5 ? takes : centre;
					others += takes == "item:" + id ? "" : " " + takes + " at " + std::to_string(i) + "," + std::to_string(j);
				}
			}
		}
		MESSAGE(id << ": " << own << " of " << asked << " places" << others);
		CHECK(asked == 81);
		CHECK(own >= 75); // (along its edge by the other pan a few are the bath's own)
		CHECK(centre == "item:" + id);
	}
}

TEST_CASE("bath held: at a person's pace, puzzle 24's cup is dragged over its bath, stood in it, taken hold of there and dragged out: held clear, and nowhere on the way does it leap (Stage 1752)") {
	pupil::Pupil p; // (the hand; the puzzle has no tutorial, so its own screen is given it)
	std::string why;
	p.ui = lab::Ui::open(json::parse(pupil::read("data/puzzles/cold_back.json")).dump(), why);
	REQUIRE_MESSAGE(p.ui != nullptr, why);
	for (int k = 0; k < 30; ++k) {
		p.ui->frame(1.0 / 60.0);
	}
	std::vector<std::array<float, 4>> seen; // (its rectangle on the screen, a frame each)
	p.on_frame = [&](double seconds) {
		p.ui->frame(seconds);
		const int b = lab::optics_body(p.ui->optics(), "cup");
		if (b >= 0) {
			namespace L = lab::optics_layout;
			const float *r = &p.ui->optics().table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4];
			seen.push_back({ r[0], r[1], r[2], r[3] });
		}
	};
	const auto drag = [&](const std::string &to) {
		lab::TutorialGesture g;
		g.drag = true;
		g.what = "item:cup";
		g.to = to;
		p.person(g);
	};
	drag("item:bath");
	lab::TutorialGesture stand;
	stand.what = "panel:stand";
	p.person(stand);
	for (int k = 0; k < 90; ++k) {
		p.on_frame(1.0 / 60.0);
	}
	REQUIRE(p.item("cup").stands_in == "bath");
	const Stands s = stands(p.ui->lab(), "cup");
	CHECK(s.foot >= 0.5 - 1e-6);
	CHECK(s.rim >= 0.7 - 1e-3);
	drag("square:7,22"); // (its press takes the cup, not the bath nor the stand that holds it)
	for (int k = 0; k < 90; ++k) {
		p.on_frame(1.0 / 60.0);
	}
	CHECK(p.item("cup").place == "bench");
	CHECK(p.item("cup").held_cm == 0.0);
	REQUIRE(seen.size() > 180);
	// (a leap is a frame that goes farther than both the one before it and the one after: the hand's own way speeds up and slows
	// down over many, 54 px a frame at its fastest)
	std::vector<float> went;
	for (size_t k = 1; k < seen.size(); ++k) {
		went.push_back(std::hypot(seen[k][0] - seen[k - 1][0], seen[k][1] - seen[k - 1][1]));
	}
	float leap = 0.0f;
	// (but the first of all, on the bench: it is taken along at the hand's own pace, 21 px, from rest)
	const size_t taken_up = static_cast<size_t>(std::find_if(went.begin(), went.end(), [](float w) { return w > 0.0f; }) - went.begin());
	for (size_t k = taken_up + 1; k + 1 < went.size(); ++k) {
		leap = std::max(leap, went[k] - std::max(went[k - 1], went[k + 1]));
	}
	MESSAGE("in " << seen.size() << " frames, at most " << leap << " px farther in one than in both beside it; it is " << seen.back()[3] << " px high");
	CHECK(leap < 0.1f * seen.back()[3]);
}
