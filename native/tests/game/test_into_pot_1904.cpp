// (Stage 1904, GAME_SPEC §13, SM1) what is let go straight into a vessel goes over its mouth and down into it.
#include "sm1_walk.hpp"

#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <memory>
#include <string>

TEST_CASE("into the pot: a rod let go over its pot at a person's pace goes over the rim and down, no frame far from the last (Stage 1904)") {
	std::string why;
	auto p = lab::Pupil::open(pupil::read("data/benches/battery.json"), pupil::read("data/tutorials/battery.json"), true, why);
	REQUIRE_MESSAGE(p != nullptr, why);
	namespace L = lab::optics_layout;
	struct Box {
		float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
	};
	const auto box = [](const lab::OpticsScene &scene, const char *id) {
		const int b = id == std::string("zinc1") ? lab::optics_part(scene, "zinc1/rod") : lab::optics_body(scene, id);
		REQUIRE(b >= 0);
		const float *r = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4];
		return Box{ r[0], r[1], r[2], r[3] };
	};
	std::atomic<bool> stop{ false };
	p->stop = &stop;
	int frames = 0;
	float over = -1.0e9f, most = 0.0f;
	Box rod, pot;
	p->on_frame = [&](double seconds) {
		p->ui->frame(seconds);
		if (stop.load()) {
			return;
		}
		const lab::LabView v = p->ui->lab().view();
		const auto zinc = std::find_if(v.items.begin(), v.items.end(), [](const lab::ItemView &i) { return i.id == "zinc1"; });
		const lab::OpticsScene &scene = p->ui->optics();
		if (lab::optics_part(scene, "zinc1/rod") < 0) {
			return;
		}
		const Box was = rod;
		rod = box(scene, "zinc1");
		if (zinc == v.items.end() || zinc->stands_in != "pot1") {
			return;
		}
		pot = box(scene, "pot1");
		most = std::max(most, std::hypot(rod.x - was.x, rod.y - was.y) / static_cast<float>(std::max(seconds * 60.0, 1.0)));
		over = std::max(over, pot.y - (rod.y + rod.h));
		if (++frames >= 90) {
			stop.store(true);
		}
	};
	lab::play_as_person(*p, 600.0, why); // (stopped: false, by design)
	REQUIRE(frames > 0);
	MESSAGE("its foot came " << over << " px over the rim; at most " << most << " px a sixtieth, a rod of " << rod.h << "; " << frames << " frames");
	CHECK(over > 0.0f); // (over the rim, not through the glass)
	CHECK(most < 0.5f * rod.h);
	CHECK(rod.x > pot.x);
	CHECK(rod.x + rod.w < pot.x + pot.w);
	CHECK(rod.y + rod.h > pot.y + 0.5f * pot.h); // (and down in it)
	CHECK(rod.y + rod.h <= pot.y + pot.h + 1.0f);
}

TEST_CASE("battery: the rods let go over their pots change nothing at once (Stage 1904)") {
	// main's walk (run 53114484005): step 2 by 44 and step 4 by 47.7; here the first three rods
	const sm1::Walked w = sm1::walked("data/benches/battery.json", "data/tutorials/battery.json", 2, 0.0, 3, 0.0);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(w.verdict.empty(), w.verdict);
}
