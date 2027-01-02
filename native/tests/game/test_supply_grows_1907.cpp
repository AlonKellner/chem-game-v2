// (Stage 1907, GAME_SPEC §13, SM1) a vessel taken from Supplies grows from its tile into the hand.
#include "sm1_walk.hpp"

#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <atomic>
#include <memory>
#include <string>

TEST_CASE("supply grows: a flask pressed in Supplies at a person's pace grows from nothing, and never shrinks (Stage 1907)") {
	std::string why;
	auto p = lab::Pupil::open(pupil::read("data/benches/lab.json"), pupil::read("data/tutorials/demo.json"), true, why);
	REQUIRE_MESSAGE(p != nullptr, why);
	namespace L = lab::optics_layout;
	std::atomic<bool> stop{ false };
	p->stop = &stop;
	float first = 0.0f, last = 0.0f, full = 0.0f, grew = 0.0f;
	int frames = 0;
	p->on_frame = [&](double seconds) {
		p->ui->frame(seconds);
		const lab::OpticsScene &scene = p->ui->optics();
		const std::string &taken = p->ui->lab().last_taken();
		const int b = taken.empty() || stop.load() ? -1 : lab::optics_body(scene, taken);
		if (b < 0) {
			return;
		}
		const float w = scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4 + 2];
		if (frames++ == 0) {
			first = w;
		}
		CHECK(w >= last - 0.01f);
		grew = std::max(grew, frames > 1 ? w - last : 0.0f);
		last = w;
		full = std::max(full, w);
		if (frames >= 12) { // (0.2 s: grown, and over Supplies yet)
			stop.store(true);
		}
	};
	lab::play_as_person(*p, 600.0, why); // (stopped: false, by design)
	REQUIRE(frames > 0);
	MESSAGE("from " << first << " to " << full << " px, by at most " << grew << " px a frame");
	CHECK(first < 0.25f * full);
	CHECK(grew < 0.5f * full);
}

TEST_CASE("demo: the flask and the jar taken from Supplies change nothing at once (Stage 1907)") {
	// main's walk (run 53114484005): step 1 by 11.4, step 3 by 36.3
	const sm1::Walked w = sm1::walked("data/benches/lab.json", "data/tutorials/demo.json", 1, 0.0, 4, 0.0);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(w.verdict.empty(), w.verdict);
}
