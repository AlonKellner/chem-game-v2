// (Stage 1616, inbox q1736: one depth-true pass, a layer only a depth) a body on the hand's layer and the same body on
// the bench's layer as far in front of it are the same picture, where it overlaps what stands behind it and where not
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/smooth.hpp"
#include <doctest/doctest.h>
#include <cmath>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {

lab::ItemView shown(const std::string &item) {
	std::string why;
	const std::unique_ptr<lab::Lab> l = lab::Lab::open(R"({"format": "chem-bench/2", "room": {"celsius": 25, "air_mol": 1000}, "items": [)" + item + "]}", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE(!l->view().items.empty());
	return l->view().items.front();
}

lab::OpticsRoom room() {
	lab::OpticsRoom r;
	r.w = 1920.0f;
	r.h = 1080.0f;
	return r;
}

// the samples that differ between the two pictures over a box, and by how much at most (L*a*b*)
std::pair<int, double> differ(lab::SmoothPicture &a, lab::SmoothPicture &b, int x0, int y0, int x1, int y1) {
	std::vector<std::pair<int, int>> at;
	for (int y = y0; y < y1; y += 4) {
		for (int x = x0; x < x1; x += 4) {
			at.emplace_back(x, y);
		}
	}
	a.read(at, lab::SmoothMeasure{});
	b.read(at, lab::SmoothMeasure{});
	int n = 0;
	double most = 0.0;
	for (const auto &[x, y] : at) {
		const auto &p = a.at(x, y), &q = b.at(x, y);
		const double d = std::sqrt((p[0] - q[0]) * (p[0] - q[0]) + (p[1] - q[1]) * (p[1] - q[1]) + (p[2] - q[2]) * (p[2] - q[2]));
		n += d > 1.0 ? 1 : 0;
		most = std::max(most, d);
	}
	return { n, most };
}

} // namespace

TEST_CASE("depth-true: a test tube in front of a beaker draws alike on the hand's layer and on the bench's as far in front (Stage 1616)") {
	const lab::ItemView beaker = shown(R"({"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [20, 10], "contents": {"water": {"g": 150}}})");
	const lab::ItemView tube = shown(R"({"id": "tube", "kind": "vessel", "glassware": "test_tube", "volume_ml": 18, "wall": "glass", "wall_g": 25, "at": [20, 10], "contents": {"water": {"g": 5}}})");
	const float gap = room().gap_px;
	const auto picture = [&](int layer, float depth) {
		lab::OpticsBody b{ &beaker, 700.0f, 500.0f, 300.0f, 380.0f };
		lab::OpticsBody t{ &tube, 900.0f, 420.0f, 60.0f, 440.0f };
		t.layer = layer;
		t.depth = depth;
		lab::OpticsScene scene;
		lab::optics_compose(scene, room(), { b, t });
		return lab::SmoothPicture(scene);
	};
	lab::SmoothPicture hand = picture(1, 0.0f), bench = picture(0, -gap);
	const auto [over, over_most] = differ(hand, bench, 900, 520, 960, 860); // (where the tube is in front of the beaker)
	const auto [alone, alone_most] = differ(hand, bench, 900, 430, 960, 500); // (the tube over the beaker's rim, alone)
	MESSAGE("in front of the beaker: " << over << " samples differ, by up to " << over_most << "; over it alone: " << alone << ", by up to " << alone_most);
	CHECK(over == 0);
	CHECK(alone == 0);
}


TEST_CASE("depth-true: a test tube in front of a clamp's bar draws alike on the hand's layer and on the bench's as far in front (Stage 1616)") {
	const lab::ItemView tube = shown(R"({"id": "tube", "kind": "vessel", "glassware": "test_tube", "volume_ml": 18, "wall": "glass", "wall_g": 25, "at": [20, 10], "contents": {"water": {"g": 5}}})");
	const float gap = room().gap_px;
	const auto picture = [&](int layer, float depth) {
		lab::OpticsBody bar;
		bar.shape = lab::OpticsBody::Bar;
		bar.size = 2.5f;
		bar.surface = "burner_metal";
		bar.x0 = 800.0f;
		bar.y0 = 600.0f;
		bar.x1 = 940.0f;
		bar.y1 = 600.0f;
		lab::OpticsBody t{ &tube, 900.0f, 420.0f, 60.0f, 440.0f };
		t.layer = layer;
		t.depth = depth;
		lab::OpticsScene scene;
		lab::optics_compose(scene, room(), { bar, t });
		return lab::SmoothPicture(scene);
	};
	lab::SmoothPicture hand = picture(1, 0.0f), bench = picture(0, -gap);
	const auto [over, over_most] = differ(hand, bench, 900, 580, 960, 620); // (the bar's end behind the tube)
	const auto [alone, alone_most] = differ(hand, bench, 800, 580, 896, 620); // (the bar by itself)
	MESSAGE("the bar behind the tube: " << over << " samples differ, by up to " << over_most << "; by itself: " << alone << ", by up to " << alone_most);
	CHECK(over == 0);
	CHECK(alone == 0);
}

// (Stage 1690, the players' jumps: a dark foot line appears in one frame when something is carried near; printed marks swell)
// a beaker at rest is the same picture where a test tube held in the hand's layer is far from it and where it is brought
// beside it (its footprint met), over the part of the beaker the tube does not cover
TEST_CASE("depth-true: a beaker at rest draws alike where a held test tube is far and where it meets it (Stage 1690)") {
	const lab::ItemView beaker = shown(R"({"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [20, 10], "contents": {"water": {"g": 150}}})");
	const lab::ItemView tube = shown(R"({"id": "tube", "kind": "vessel", "glassware": "test_tube", "volume_ml": 18, "wall": "glass", "wall_g": 25, "at": [20, 10], "contents": {"water": {"g": 5}}})");
	const auto picture = [&](float tube_x) {
		lab::OpticsBody b{ &beaker, 700.0f, 500.0f, 300.0f, 380.0f };
		lab::OpticsBody t{ &tube, tube_x, 420.0f, 60.0f, 440.0f };
		t.layer = 1;
		t.depth = 0.0f;
		lab::OpticsScene scene;
		lab::optics_compose(scene, room(), { b, t });
		return lab::SmoothPicture(scene);
	};
	lab::SmoothPicture far = picture(1400.0f), near_by = picture(960.0f);
	const auto [n, most] = differ(far, near_by, 700, 500, 940, 900); // (the beaker's own side, left of the tube)
	MESSAGE("beaker at rest, tube far and near: " << n << " samples differ, by up to " << most);
	CHECK(n == 0);
}
