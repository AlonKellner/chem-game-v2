// A slight move of the rays (Stage 564; GAME_SPEC §12.3, §18: O49, O43). A liquid that dissolves, warms or cools bends light a
// little more or less at every step of the lab. Held here: its index is drawn as it was though its colour is drawn anew; a
// move of it by less than a pixel is taken up tile by tile, once each, so many pixels a frame (O49), while what is drawn is
// never further than O43 allows from what is there; a larger one goes at once; two layers a step of their rounding apart are
// one band, and the edge between two that part is drawn where it was (what floats in a
// layered liquid, coloured only where it lies: test_lay.cpp). Each check fires on a scene made wrong.
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace {

namespace L = lab::optics_layout;
constexpr size_t SHAPE = 28; // (a body's shape's tag in its lies)
constexpr size_t INDEX = static_cast<size_t>(L::LIQUID_INDEX_ROW) * L::ROW;
constexpr size_t BANDS = static_cast<size_t>(L::BANDS_ROW) * L::ROW;
constexpr int STEP = 8;

lab::OpticsRoom screen_room(bool held) {
	lab::OpticsRoom room;
	room.w = 1920.0f;
	room.h = 1080.0f;
	room.held = held;
	return room;
}

lab::ItemView shown(const std::string &item) {
	std::string why;
	const std::unique_ptr<lab::Lab> l = lab::Lab::open(R"({"format": "chem-bench/2", "room": {"celsius": 25, "air_mol": 1000}, "items": [)" + item + "]}", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE(!l->view().items.empty());
	return l->view().items.front();
}

lab::ItemView brine() {
	return shown(R"({"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [20, 10], "contents": {"water": {"g": 200}, "sodium_chloride_aq": {"mol": 0.1}}})");
}

// the same with `by` more salt in it: its index moves, and no colour
lab::ItemView salted(const lab::ItemView &v, double by) {
	lab::ItemView w = v;
	const auto salt = [&](std::vector<lab::SubstanceView> &of) {
		for (lab::SubstanceView &s : of) {
			if (s.species.find("sodium") != std::string::npos || s.species.find("chloride") != std::string::npos) {
				s.mol *= 1.0 + by;
				s.g *= 1.0 + by;
			}
		}
	};
	salt(w.contents);
	for (auto &layer : w.layers) {
		salt(layer.contents);
	}
	return w;
}

void composed(lab::OpticsScene &scene, const lab::ItemView &v, bool held) {
	lab::optics_compose(scene, screen_room(held), { lab::OpticsBody{ &v, 500.0f, 60.0f, 700.0f, 950.0f } });
}

} // namespace

TEST_CASE("bent: a liquid whose index creeps is drawn with the one it had until a ray lands a quarter of a pixel off, and each such move is taken up tile by tile, once each, within the frame's room (O49), never a pixel from what is there (O43) (Stage 564)") {
	const lab::ItemView v = brine();
	lab::OpticsScene drawn, was;
	composed(drawn, v, true);
	int moves = 0, waiting = 0;
	int64_t turned_in_all = 0, turned_this = 0, least = 1 << 30;
	for (int step = 1; step <= 1500; ++step) {
		was = drawn;
		const lab::ItemView now = salted(v, 2.0e-4 * step);
		composed(drawn, now, true);
		lab::OpticsScene there;
		composed(there, now, false);
		REQUIRE_MESSAGE(lab::check_O43(drawn, there) == "", "step " << step << ": " << lab::check_O43(drawn, there));
		int64_t turned = 0;
		const std::string why = lab::check_O49(was, drawn, STEP, &turned);
		REQUIRE_MESSAGE(why == "", "step " << step << ": " << why);
		if (drawn.rows[INDEX + 200] != was.rows[INDEX + 200]) {
			CHECK_MESSAGE(drawn.bent_waits == 1.0, "step " << step << ": a move begins while the last is being taken up, or goes at once");
			CHECK(turned == 0);
			++moves;
			turned_this = 0;
		}
		waiting += drawn.bent_waits > 0.0 ? 1 : 0;
		turned_in_all += turned;
		turned_this += turned;
		if (was.bent_waits > 0.0 && drawn.bent_waits == 0.0) {
			least = std::min(least, turned_this);
		}
	}
	MESSAGE(moves << " moves over 1500 frames, " << waiting << " of them with tiles waiting; " << turned_in_all << " pixels of the sample turned, " << least << " at least a move");
	CHECK(moves >= 3);
	CHECK(waiting > moves);
	CHECK(least > 4000); // (the liquid's part of 700 by 950, every 64th pixel)
}

TEST_CASE("bent: a move of the index past a pixel goes at once, and a scene composed with nothing held has none waiting (Stage 564)") {
	const lab::ItemView v = brine(), far = salted(v, 1.5);
	lab::OpticsScene drawn;
	composed(drawn, v, true);
	const lab::OpticsScene was = drawn;
	composed(drawn, far, true);
	CHECK(drawn.lies[SHAPE] != was.lies[SHAPE]);
	CHECK(drawn.bent_waits == 0.0);
	CHECK(lab::check_O49(was, drawn, STEP).find("not its tile's turn") != std::string::npos); // (so it fires)
	lab::OpticsScene free = was;
	composed(free, salted(v, 0.03), false);
	CHECK(free.bent_waits == 0.0);
}

TEST_CASE("bent: O49 fires on a move every pixel takes up in one frame, on one taken back, and O43 on an index a pixel off with nothing waiting (Stage 564)") {
	const lab::ItemView v = brine();
	lab::OpticsScene drawn, was;
	composed(drawn, v, true);
	int step = 0;
	while (drawn.bent_waits == 0.0 && ++step < 1500) {
		was = drawn;
		composed(drawn, salted(v, 2.0e-4 * step), true);
	}
	REQUIRE(drawn.bent_waits == 1.0);
	CHECK(lab::check_O49(was, drawn, STEP) == "");
	const size_t share = static_cast<size_t>(L::STOOD_BASE + 1) * 4 + 3;
	lab::OpticsScene all = drawn; // (as if every tile had its turn in the next frame)
	all.table[share] = 0.0f;
	all.bent_waits = 0.0;
	CHECK(lab::check_O49(drawn, all, STEP).find("room for") != std::string::npos);
	lab::OpticsScene half = drawn;
	half.table[share] = 0.5f;
	half.bent_waits = 0.5;
	lab::OpticsScene back = half;
	back.table[share] = 0.75f;
	back.bent_waits = 0.75;
	CHECK(lab::check_O49(half, back, STEP).find("waits for it again") != std::string::npos);
	lab::OpticsScene there;
	composed(there, salted(v, 2.0e-4 * step), false);
	lab::OpticsScene off = there;
	for (size_t k = 0; k < static_cast<size_t>(L::ROW); ++k) {
		off.rows[INDEX + k] += 0.001f;
	}
	CHECK(lab::check_O43(off, there).find("index") != std::string::npos);
}

TEST_CASE("bent: a colour that moves visibly is drawn anew and leaves the index as it was drawn: no ray is told to be traced again (Stage 564)") {
	const lab::ItemView v = shown(R"({"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [20, 10], "contents": {"water": {"g": 200}, "copper_sulfate_aq": {"mol": 0.0002}}})");
	const auto coloured = [&](double by) {
		lab::ItemView w = v;
		for (lab::SubstanceView &s : w.contents) {
			if (s.species.find("copper") != std::string::npos) {
				s.mol *= 1.0 + by;
				s.g *= 1.0 + by;
			}
		}
		return w;
	};
	lab::OpticsScene drawn;
	composed(drawn, coloured(0.0), true);
	const lab::OpticsScene first = drawn;
	int colours = 0, shapes = 0;
	for (int step = 1; step <= 60; ++step) {
		const lab::OpticsScene was = drawn;
		composed(drawn, coloured(0.01 * step), true);
		const size_t ids = static_cast<size_t>(L::HEADER_VECS + L::IDS) * 4 + 1;
		colours += drawn.table[ids] != was.table[ids] ? 1 : 0;
		shapes += drawn.lies[SHAPE] != was.lies[SHAPE] ? 1 : 0;
	}
	MESSAGE("a faint blue strengthened by 60 %: its colour drawn anew " << colours << " times, its rays told " << shapes);
	CHECK(colours >= 2);
	CHECK(shapes == 0);
}

TEST_CASE("bent: two layers a step of their rounding apart are one band of a column, however the lab splits them (Stage 564)") {
	const lab::ItemView v = shown(R"({"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [20, 10], "layers": [
		{"water": {"g": 60}, "copper_sulfate_aq": {"mol": 0.006}}, {"water": {"g": 60}, "copper_sulfate_aq": {"mol": 0.00600001}}, {"water": {"g": 60}}]})");
	REQUIRE(v.layers.size() == 3);
	lab::OpticsScene scene;
	composed(scene, v, true);
	const int bands = static_cast<int>(scene.rows[BANDS]);
	int moved = 0;
	for (int step = 1; step <= 40; ++step) { // (its middle layer richer by a 10,000th and poorer, over the edges of the rounding)
		lab::ItemView w = v;
		for (lab::SubstanceView &s : w.layers[1].contents) {
			if (s.species.find("copper") != std::string::npos) {
				s.mol *= 1.0 + 1.0e-4 * (step % 7 - 3);
			}
		}
		composed(scene, w, true);
		moved += static_cast<int>(scene.rows[BANDS]) != bands ? 1 : 0;
	}
	CHECK(bands == 2);
	CHECK(moved == 0);
}
