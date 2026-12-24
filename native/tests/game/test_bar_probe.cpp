// probe (Stage 1085, not kept): Year1's play natively, each frame's draw list scanned for a black box over the bench
#include "lab/play.hpp"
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
