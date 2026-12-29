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

// (Stage 1690) a flat thing behind a vessel at rest keeps its picture where a tube is let go on the bench's layer as far in
// front as it was held beside the vessel (its box over the vessel's edge), as against the same tube on the plane, though no
// line the flat thing's pixels take meets the tube: the pin of the per-body rule (a rule that said "the layer has a body off
// the plane" moved it, the jumps of inbox q1825)
TEST_CASE("depth-true: a clamp's bar behind a beaker draws alike with a tube let go beside the beaker, in front or on the plane (Stage 1690)") {
	const lab::ItemView beaker = shown(R"({"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [20, 10], "contents": {"water": {"g": 150}}})");
	const lab::ItemView tube = shown(R"({"id": "tube", "kind": "vessel", "glassware": "test_tube", "volume_ml": 18, "wall": "glass", "wall_g": 25, "at": [20, 10], "contents": {"water": {"g": 5}}})");
	const float gap = room().gap_px;
	const auto picture = [&](float depth) {
		lab::OpticsBody bar;
		bar.shape = lab::OpticsBody::Bar;
		bar.size = 2.5f;
		bar.surface = "burner_metal";
		bar.x0 = 600.0f;
		bar.y0 = 700.0f;
		bar.x1 = 1100.0f;
		bar.y1 = 700.0f;
		lab::OpticsBody b{ &beaker, 700.0f, 500.0f, 300.0f, 380.0f };
		lab::OpticsBody t{ &tube, 985.0f, 420.0f, 60.0f, 440.0f }; // (its box over the beaker's right edge)
		t.layer = 0;
		t.depth = depth;
		lab::OpticsScene scene;
		lab::optics_compose(scene, room(), { bar, b, t });
		return lab::SmoothPicture(scene);
	};
	lab::SmoothPicture plane = picture(0.0f), front = picture(-gap);
	const auto [n, most] = differ(plane, front, 620, 680, 900, 720);
	MESSAGE("the bar behind the beaker, a tube beside it in front or on the plane: " << n << " samples differ, by up to " << most);
	// the rule of the layer: 45 samples (up to 59 L*) differ; the per-body rule: 2, by up to 9, at the beaker's left wall, where
	// the bar's edge is seen through the glass (a cause of 1616's other than the switch, which these rows do not cure)
	CHECK(n <= 3);
	CHECK(most < 12.0);
}
