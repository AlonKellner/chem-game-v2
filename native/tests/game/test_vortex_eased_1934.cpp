// (Stage 1934, GAME_SPEC §11 A vortex, SM1) a stirring begun turns its liquid's vortex from nothing, between the lab's steps too.
#include "pupil.hpp"

#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

namespace {

// how deep its vortex hangs as drawn (cm): its body's lie 16
double deep(lab::Ui &ui) {
	const lab::OpticsScene &scene = ui.optics();
	const int b = lab::optics_body(scene, "flask");
	REQUIRE(b >= 0);
	return scene.lies[static_cast<size_t>(b) * lab::optics_layout::SHAPE_BLOCK * 4 + 16];
}

} // namespace

TEST_CASE("vortex: a flask's stirring clicked on at a person's pace deepens its vortex in every part of a frame, by none of it at once (Stage 1934)") {
	std::string why;
	std::unique_ptr<lab::Pupil> p = lab::Pupil::open(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "flask", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "conical_flask", "wall_g": 100, "at": [24, 22],
			"contents": {"water": {"g": 60}}}]})",
			R"({"format": "chem-tutorial/1", "title": "t", "steps": [{"title": "Stir", "text": "Stir it.", "play": [{"click": "item:flask"}, {"click": "stir:flask"}],
				"checks": [{"text": "stirred", "when": {"item": "flask", "stirred": true}}]}]})",
			true, why);
	REQUIRE_MESSAGE(p != nullptr, why);
	double last = 0.0, most = 0.0, first = -1.0;
	int frames = 0;
	// (each frame in sixteen parts: a change a step of the lab makes at once is all in one of them)
	p->on_frame = [&](double seconds) {
		for (int k = 0; k < 16; ++k) {
			p->ui->frame(seconds / 16.0);
			const double is = deep(*p->ui);
			most = std::max(most, std::fabs(is - last));
			first = first < 0.0 && is > 0.0 ? is : first;
			last = is;
			frames += is > 0.0 ? 1 : 0;
		}
	};
	CHECK_MESSAGE(lab::play_as_person(*p, 120.0, why), why);
	for (int k = 0; k < 120; ++k) {
		p->on_frame(1.0 / 60.0);
	}
	MESSAGE("its vortex " << last << " cm deep at the last, by " << most << " cm at most in a sixteenth of a frame, " << first << " cm as first drawn, over " << frames << " parts");
	CHECK(frames > 16 * 60);
	CHECK(last > 0.5);
	CHECK(most < 0.03); // (half a pixel in the bench's own view, of some 20 a centimetre)
}
