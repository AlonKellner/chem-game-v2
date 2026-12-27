// (Stage 549, GAME_SPEC §12.3 "What a panel hides") what the screen's open panels hide is stepped by no pass: the scene's
// rectangles less their boxes, every pixel beside them as it was; the boxes what is open now, each under a panel painted opaque.
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <array>
#include <fstream>
#include <memory>
#include <optional>
#include <random>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

// whose step a pixel is: the first rectangle that holds it (as the passes' rect_buffer), its body and its group; -1: no one's
std::pair<int, int> stepped_by(const lab::OpticsScene &scene, float x, float y) {
	for (size_t k = 0; k * 4 + 3 < scene.rectangles.size(); ++k) {
		const float *r = &scene.rectangles[k * 4];
		if (x >= r[0] && x < r[2] && y >= r[1] && y < r[3]) {
			return { scene.rectangle_bodies[k], scene.rectangle_groups[k] };
		}
	}
	return { -1, -1 };
}

bool hidden(const std::vector<float> &covers, float x, float y) {
	for (size_t k = 0; k + 3 < covers.size(); k += 4) {
		if (x >= covers[k] && x < covers[k + 2] && y >= covers[k + 1] && y < covers[k + 3]) {
			return true;
		}
	}
	return false;
}

} // namespace

TEST_CASE("covers: what opaque boxes hide is in no rectangle, and every pixel beside them is stepped by the rectangle that stepped it (Stage 549)") {
	std::mt19937 rng(549);
	const auto at = [&](int most) { return static_cast<float>(std::uniform_int_distribution<int>(0, most)(rng)); };
	const auto box = [&] {
		const float l = at(90), t = at(60);
		return std::array<float, 4>{ l, t, l + 1.0f + at(40), t + 1.0f + at(40) };
	};
	int cut = 0, whole = 0;
	for (int round = 0; round < 200; ++round) {
		lab::OpticsScene scene;
		const int count = 1 + static_cast<int>(at(5));
		for (int k = 0; k < count; ++k) {
			const std::array<float, 4> r = box();
			scene.rectangles.insert(scene.rectangles.end(), r.begin(), r.end());
			scene.rectangle_bodies.push_back(k);
			scene.rectangle_groups.push_back(k % 2);
		}
		const lab::OpticsScene before = scene;
		std::vector<std::array<float, 4>> boxes;
		for (int k = static_cast<int>(at(3)); k > 0; --k) {
			boxes.push_back(box());
		}
		lab::optics_leave_out(scene, boxes);
		REQUIRE(scene.covers.size() == boxes.size() * 4);
		REQUIRE(scene.rectangle_bodies.size() * 4 == scene.rectangles.size());
		REQUIRE(scene.rectangle_groups.size() == scene.rectangle_bodies.size());
		for (float y = 0.5f; y < 110.0f; y += 1.0f) {
			for (float x = 0.5f; x < 140.0f; x += 1.0f) {
				const bool under = hidden(scene.covers, x, y);
				const std::pair<int, int> was = stepped_by(before, x, y), now = stepped_by(scene, x, y);
				REQUIRE(now == (under ? std::pair<int, int>{ -1, -1 } : was));
				cut += under && was.first >= 0 ? 1 : 0;
				whole += !under && was.first >= 0 ? 1 : 0;
			}
		}
		// none open: as it was made
		lab::OpticsScene none = before;
		lab::optics_leave_out(none, {});
		REQUIRE(none.rectangles == before.rectangles);
		REQUIRE(none.covers.empty());
	}
	CHECK(cut > 1000);
	CHECK(whole > 1000);
}

TEST_CASE("covers: an open panel's place is left out of the pass from the frame it opens to the frame it shuts, under a box painted opaque (Stage 549)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	double clock_ms = 0.0;
	ui->set_clock([&] { return clock_ms; });
	const auto frame = [&] {
		clock_ms += 1000.0 / 60.0;
		ui->pointer(960.0f, 20.0f, false);
		ui->frame(1.0 / 60.0);
	};
	const auto painted = [&] {
		frame();
		ui->optics();
		ui->draw();
	};
	// glass on the bench's right, seen close: it stands under the notebook
	REQUIRE_MESSAGE(ui->lab().command(R"({"do":"place","item":"acid","at":[36, 20]})", why), why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do":"place","item":"flask","at":[42, 20]})", why), why);
	ui->whole_view(); // (the first view is fitted to what stood there)
	for (int i = 0; i < 30; ++i) {
		painted();
	}
	float ax = 0, ay = 0;
	REQUIRE(reach::locate(*ui, "item:flask", ax, ay));
	ui->zoom(ax, ay, 3.0f);
	for (int i = 0; i < 60; ++i) {
		painted();
	}
	REQUIRE(!ui->view_moving());
	REQUIRE_MESSAGE(reach::cut_off(*ui, "item:flask").empty(), reach::cut_off(*ui, "item:flask")); // (Stage 1607)
	const auto click = [&](const std::string &what) {
		float x = 0, y = 0;
		if (!reach::locate(*ui, what, x, y)) {
			std::string notes;
			for (const lab::a11y::Element &e : ui->elements()) {
				notes += e.group == "booknotes" || e.name.rfind("booknote", 0) == 0 || e.name.rfind("menu:", 0) == 0 ? " " + e.name + "/" + e.group + "@" + std::to_string(static_cast<int>(e.x)) + "," + std::to_string(static_cast<int>(e.y)) : "";
			}
			MESSAGE("the screen's booknotes and menu:" << notes);
		}
		REQUIRE_MESSAGE(reach::locate(*ui, what, x, y), what);
		ui->pointer(x, y, true);
		ui->pointer(x, y, false);
	};
	int under_glass = 0;
	for (const std::string panel : { "notebook", "notices", "debug", "menu:experiments" }) {
		CAPTURE(panel);
		const lab::OpticsScene before = ui->optics();
		REQUIRE(before.covers.empty());
		click(panel);
		frame();
		const lab::OpticsScene open = ui->optics(); // (before the screen is painted with it, as the host's order is)
		REQUIRE(open.covers.size() == (panel == "debug" ? 8u : 4u)); // (Stage 679: the debug view keeps the details open beside it, two boxes)
		const float *c = open.covers.data();
		for (int k = 0; k < 4; ++k) {
			CHECK(static_cast<int>(c[k]) % (k % 2 == 0 ? 8 : 32) == 0);
		}
		// painted over the pass, opaque, over all of it
		const lab::DrawList &list = ui->draw();
		bool opaque = false;
		for (size_t i = static_cast<size_t>(list.above); i < list.commands.size(); ++i) {
			const lab::DrawCommand &d = list.commands[i];
			opaque = opaque || (d.type == lab::DrawCommand::Rect && (d.color & 0xffu) == 0xffu && d.x <= c[0] && d.y <= c[1] && d.x + d.w >= c[2] && d.y + d.h >= c[3]);
		}
		CHECK(opaque);
		for (float y = 4.5f; y < 1080.0f; y += 8.0f) {
			for (float x = 4.5f; x < 1920.0f; x += 8.0f) {
				const bool under = hidden(open.covers, x, y);
				if (under) {
					REQUIRE(stepped_by(open, x, y).first == -1);
					under_glass += stepped_by(before, x, y).first >= 0 ? 1 : 0;
				}
			}
		}
		if (std::string(panel) == "menu:experiments") {
			ui->key(lab::Ui::KeyEscape); // (Stage 779: its button in the clock's menu, under the list: shut by Escape)
		} else {
			click(panel);
		}
		frame();
		CHECK(ui->optics().covers.empty()); // (shut: its place stepped in the frame that shows it)
		ui->draw();
	}
	CHECK(under_glass > 100);
}
