// probe (Stage 1085, not kept): Year1's play natively, each frame's draw list scanned for a black box over the bench
#include "lab/play.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <fstream>
#include <sstream>
#include <string>

TEST_CASE("probe: the black bar (Stage 1085)") {
	pupil::Pupil p("data/benches/lab.json", "data/tutorials/demo.json", false);
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) { return pupil::read("data/" + path); }), why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(pupil::read("native/tests/game/probe/pbar.json"), play, why), why);
	int frame = 0;
	while (play.next(*p.ui, 1.0 / 120.0) && frame < 1500) {
		p.ui->frame(1.0 / 120.0);
		++frame;
		const lab::OpticsScene &sc = p.ui->optics();
		const auto shapes = [&](const std::vector<float> &v, const char *what) {
			for (size_t k = 0; k + 4 < v.size(); k += 5) {
				if (v[k + 2] > 300.0f && v[k + 3] < 60.0f && v[k + 1] > 300.0f && v[k + 1] < 700.0f) {
					MESSAGE("frame " << frame << " view " << p.ui->view().scale << " scene_view " << p.ui->scene_view().scale << " " << what << " shape at " << v[k] << "," << v[k + 1] << " " << v[k + 2] << "x" << v[k + 3] << " radiance " << v[k + 4]);
				}
			}
		};
		if (frame > 300) {
			shapes(sc.drawn, "drawn");
			shapes(sc.drawn_glass, "glass");
			shapes(sc.screen_drawn, "screen_drawn");
			for (size_t k = 0; k + 3 < sc.rectangles.size(); k += 4) {
				if (sc.rectangles[k + 2] - sc.rectangles[k] > 300.0f && sc.rectangles[k + 3] - sc.rectangles[k + 1] < 60.0f) {
					MESSAGE("frame " << frame << " rectangle " << sc.rectangles[k] << "," << sc.rectangles[k + 1] << " to " << sc.rectangles[k + 2] << "," << sc.rectangles[k + 3]);
				}
			}
		}
		const lab::DrawList &list = p.ui->draw();
		for (size_t k = 0; k < list.commands.size(); ++k) {
			const lab::DrawCommand &c = list.commands[k];
			const bool bar = c.x > 690.0f && c.x < 730.0f && c.y > 480.0f && c.y < 520.0f && c.w > 400.0f && c.h < 60.0f;
			if (bar || (c.type == lab::DrawCommand::Image && c.w * c.h > 5000.0f) || ((c.type == lab::DrawCommand::Rect) && c.w * c.h > 5000.0f && (c.color & 0xffffff00u) == 0u && (c.color & 0xffu) > 0x80u)) {
				MESSAGE("frame " << frame << " step mark '" << play.mark() << "' cmd " << k << " type " << c.type << " at " << c.x << "," << c.y << " " << c.w << "x" << c.h << " color " << std::hex << c.color << std::dec << " above " << list.above << " first " << c.first);
			}
		}
	}
	MESSAGE("frames " << frame);
}
