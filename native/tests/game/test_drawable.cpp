// DL1 (GAME_SPEC §18; Stage 1778): every polygon the screen gives its host can be cut into triangles. The user's play of 2026-12-31:
// "ERROR: Invalid polygon data, triangulation failed. at: canvas_item_add_polygon". Every other case of lab_tests holds it too, in every
// frame it draws (test_main.cpp)
#include "lab/drawable.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace {

lab::DrawList one_polygon(const std::vector<float> &xy) {
	lab::DrawList list;
	list.points = xy;
	lab::DrawCommand c{};
	c.type = lab::DrawCommand::Polygon;
	c.color = 0xffffff8cu;
	c.first = 0;
	c.count = static_cast<int32_t>(xy.size() / 2);
	list.commands.push_back(c);
	return list;
}

// a full beaker and an empty one beside it
std::unique_ptr<lab::Ui> pair_of_beakers() {
	const nlohmann::json bench = { { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } },
		{ "items", nlohmann::json::array({
			{ { "id", "src" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 40 }, { "at", { 20, 23 } }, { "contents", { { "water", { { "g", 150 } } } } } },
			{ { "id", "dst" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 40 }, { "at", { 32, 23 } } } }) } };
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	for (int k = 0; k < 10; ++k) {
		ui->frame(1.0 / 60.0);
	}
	return ui;
}

} // namespace

TEST_CASE("drawable: DL1 fires on a polygon that crosses itself and on a sliver whose area rounds to the other sign, and passes over whole ones (Stage 1778)") {
	CHECK(lab::check_DL1(one_polygon({ 100, 100, 200, 100, 200, 200, 100, 200 })).empty());
	CHECK(lab::check_DL1(one_polygon({ 100, 200, 200, 200, 200, 100, 100, 100 })).empty()); // (the other way round)
	CHECK(lab::check_DL1(one_polygon({ 100, 100, 200, 100, 150, 120, 200, 200, 100, 200 })).empty()); // (a corner turned in)
	CHECK(lab::check_DL1(one_polygon({ 100, 100, 200, 100, 300, 100 })).empty()); // (flat: Godot lays flat triangles)
	const std::string crossed = lab::check_DL1(one_polygon({ 100, 100, 200, 200, 200, 100, 100, 200 }));
	CHECK_MESSAGE(crossed.find("DL1: polygon 0") == 0, crossed);
	CHECK(crossed.find("ffffff8c") != std::string::npos);
	CHECK_FALSE(lab::check_DL1(one_polygon({ 100, 100, 200, 100 })).empty()); // (two points)
	// a piece left of a span by the view's foot, as Stage 1749's cut made it
	const std::vector<float> sliver = { 1501.14722f, 1040.0f, 1501.21545f, 1039.83606f, 1501.60913f, 1040.0f };
	CHECK_FALSE(lab::check_DL1(one_polygon(sliver)).empty());
	CHECK_FALSE(lab::cut_is_drawn(sliver.data(), 3));
	// pieces a play drew before the mend: a beaker tilted over another, its outline cut by the view's foot (the next case, place 3, frame 3)
	for (const std::vector<float> &played : { std::vector<float>{ 1100.9102f, 1079.9012f, 1102.0675f, 1080.0f, 1100.9017f, 1080.0f }, std::vector<float>{ 1145.6976f, 1079.9685f, 1146.6976f, 1079.9746f, 1146.6975f, 1080.0f, 1145.6974f, 1080.0f } }) {
		CHECK_FALSE(lab::check_DL1(one_polygon(played)).empty());
		CHECK_FALSE(lab::cut_is_drawn(played.data(), static_cast<int>(played.size() / 2)));
	}
	std::vector<float> near_origin = sliver; // (the same piece at the screen's corner is cut well: it is the rounding)
	for (size_t k = 0; k < near_origin.size(); k += 2) {
		near_origin[k] -= 1501.0f;
		near_origin[k + 1] -= 1039.0f;
	}
	CHECK(lab::check_DL1(one_polygon(near_origin)).empty());
}

TEST_CASE("drawable: a beaker tilted over another, its outline cut by the view's edge at many places, is drawn of polygons Godot can draw (Stage 1778)") {
	int turned = 0, refused = 0;
	std::string first;
	for (int place = 0; place < 12; ++place) {
		std::unique_ptr<lab::Ui> ui = pair_of_beakers();
		float ax = 0.0f, ay = 0.0f, bx = 0.0f, by = 0.0f;
		REQUIRE(reach::locate(*ui, "item:dst", bx, by));
		ui->zoom(bx, by, 3.0f + 0.13f * static_cast<float>(place));
		for (int k = 0; k < 40; ++k) {
			ui->frame(1.0 / 60.0);
		}
		REQUIRE(reach::locate(*ui, "item:src", ax, ay));
		REQUIRE(reach::locate(*ui, "item:dst", bx, by));
		ui->pointer(ax, ay, true);
		ui->pointer(ax, ay, false);
		float px = ax, py = ay;
		for (int k = 1; k <= 30; ++k) {
			px = ax + (bx - ax) * static_cast<float>(k) / 30.0f;
			py = ay + (by - ay) * static_cast<float>(k) / 30.0f;
			ui->pointer(px, py, false);
			ui->frame(1.0 / 60.0);
		}
		ui->pointer(px, py, true);
		for (int k = 0; k < 120; ++k) {
			ui->frame(1.0 / 60.0);
			const lab::DrawList &list = ui->draw();
			for (const lab::DrawCommand &c : list.commands) {
				if (c.type != lab::DrawCommand::Polygon || (c.color >> 8) != 0xffffffu) {
					continue;
				}
				++turned; // (a white span of the ring, turned with the glass)
				if (!lab::triangulates(list.points.data() + 2 * static_cast<size_t>(c.first), c.count)) {
					++refused;
					if (first.empty()) {
						first = "place " + std::to_string(place) + ", frame " + std::to_string(k) + ": " + lab::check_DL1(list);
					}
				}
			}
		}
	}
	MESSAGE(turned << " turned pieces of the outline, " << refused << " refused; the first: " << first);
	CHECK(turned > 1000);
	CHECK_MESSAGE(refused == 0, first);
}

TEST_CASE("drawable: of a turned span cut by the view at random places, every piece drawn can be cut into triangles, and what is not drawn is under an eighth of a pixel a corner (Stage 1778)") {
	// the outline's own arithmetic (Ui::Impl::paint_focus_outline): a span one pixel high, turned about a lip, cut by the view's four sides
	uint64_t seed = 1778;
	const auto next = [&seed](float from, float to) {
		seed ^= seed << 13, seed ^= seed >> 7, seed ^= seed << 17;
		return from + (to - from) * static_cast<float>(seed % 1000003u) / 1000003.0f;
	};
	constexpr float LEFT = 0.0f, TOP = 64.0f, RIGHT = 1920.0f, FOOT = 1080.0f;
	int cut = 0, small = 0, refused = 0, would = 0;
	for (int it = 0; it < 1000000; ++it) {
		const float angle = next(-1.8f, 1.8f), c = std::cos(angle), s = std::sin(angle), px = next(LEFT, RIGHT), py = next(TOP, FOOT);
		const float l = std::floor(next(-200.0f, 200.0f)), t = std::floor(next(-300.0f, 300.0f)), w = std::ceil(next(0.0f, 60.0f));
		std::vector<float> xy;
		for (int k = 0; k < 4; ++k) {
			const float x = l + (k == 1 || k == 2 ? w : 0.0f), y = t + (k >= 2 ? 1.0f : 0.0f);
			xy.insert(xy.end(), { px + x * c - y * s, py + x * s + y * c });
		}
		bool crossed = false;
		for (int side = 0; side < 4 && !xy.empty(); ++side) {
			const size_t axis = side < 2 ? 0 : 1;
			const float edge = side == 0 ? LEFT : side == 1 ? RIGHT : side == 2 ? TOP : FOOT;
			const auto inside = [&](const float *p) { return side % 2 == 0 ? p[axis] >= edge : p[axis] <= edge; };
			std::vector<float> kept;
			const size_t n = xy.size() / 2;
			for (size_t k = 0; k < n; ++k) {
				const float *a = &xy[2 * k], *b = &xy[2 * ((k + 1) % n)];
				if (inside(a)) {
					kept.insert(kept.end(), { a[0], a[1] });
				}
				if (inside(a) != inside(b)) {
					const float f = (edge - a[axis]) / (b[axis] - a[axis]);
					kept.insert(kept.end(), { a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f });
					crossed = true;
				}
			}
			xy = std::move(kept);
		}
		const int n = static_cast<int>(xy.size() / 2);
		if (!crossed || n < 3) {
			continue;
		}
		++cut;
		const bool drawable = lab::triangulates(xy.data(), n);
		would += drawable ? 0 : 1;
		if (lab::cut_is_drawn(xy.data(), n)) {
			refused += drawable ? 0 : 1;
		} else {
			++small;
		}
	}
	MESSAGE(cut << " pieces cut by the view, " << small << " not drawn (under " << lab::CUT_LEAST_PX2 << " px2 a corner), " << would << " that Godot would refuse, " << refused << " of them drawn");
	CHECK(cut > 10000);
	CHECK(would > 0); // (the fault is there to be found)
	CHECK(refused == 0);
}
