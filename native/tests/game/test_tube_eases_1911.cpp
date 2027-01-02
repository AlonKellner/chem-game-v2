// (Stage 1911, GAME_SPEC §13, SM1) the liquid in a glass tube is drawn going to where the lab has it.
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

TEST_CASE("tubes: with the beaker taken from under it at a person's pace, a tube's liquid goes down over many frames to where the lab has it (Stage 1911)") {
	std::string why;
	auto p = lab::Pupil::open(pupil::read("data/benches/capillary.json"), pupil::read("data/tutorials/capillary.json"), true, why);
	REQUIRE_MESSAGE(p != nullptr, why);
	namespace L = lab::optics_layout;
	// how many of the pixels up the middle of the 1 mm tube are its purple liquid's: much less green than red
	const auto stands = [&]() {
		const lab::OpticsScene &scene = p->ui->optics();
		const int b = lab::optics_body(scene, "t1");
		if (b < 0) {
			return -1;
		}
		const float *r = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4];
		int count = 0;
		for (int y = static_cast<int>(r[1]); y < static_cast<int>(r[1] + r[3]); ++y) {
			double rgb[3] = {};
			lab::optics_truth(scene, static_cast<int>(r[0] + 0.5f * r[2]), y, rgb);
			count += rgb[1] < 0.6 * rgb[0] ? 1 : 0;
		}
		return count;
	};
	const auto lab_cm = [&]() {
		const lab::LabView v = p->ui->lab().view();
		for (const lab::TubingView &t : v.tubings) {
			if (t.id == "t1") {
				return t.column_cm;
			}
		}
		return -1.0;
	};
	const auto apart = [&]() {
		const lab::LabView v = p->ui->lab().view();
		return std::any_of(v.items.begin(), v.items.end(), [](const lab::ItemView &i) { return i.id == "water" && i.place == "bench" && i.col > 28; });
	};
	std::atomic<bool> stop{ false };
	p->stop = &stop;
	int last = -1, most = 0, first = -1, frames = 0;
	double lab_was = -1.0, lab_most = 0.0, lab_first = 0.0;
	p->on_frame = [&](double seconds) {
		if (!apart() || frames >= 90) {
			p->ui->frame(seconds);
			return;
		}
		// (1.5 s of it standing with nothing under it, a sixtieth at a time: a play's wait is played in longer frames)
		p->ui->frame(1.0 / 60.0);
		const int now = stands();
		const double cm = lab_cm();
		if (frames++ == 0) {
			first = now;
			lab_first = cm;
		} else {
			most = std::max(most, std::abs(now - last));
			lab_most = std::max(lab_most, std::fabs(cm - lab_was));
		}
		last = now;
		lab_was = cm;
		stop.store(frames >= 90);
	};
	lab::play_as_person(*p, 120.0, why); // (stopped, by design)
	REQUIRE(frames == 90);
	MESSAGE("drawn from " << first << " to " << last << " px, by at most " << most << " a frame; the lab's from " << lab_first << " to " << lab_was << " cm, by at most " << lab_most << " at once");
	CHECK(lab_most > 0.1); // (the lab's own step: what was drawn at once)
	CHECK(first - last > 20);
	CHECK(most < 0.2 * (first - last));
}

TEST_CASE("capillary: the beaker taken from under the tubes, their liquid changes nothing at once (Stage 1911)") {
	// main's walk (run 53114484005): step 2 by 63.3, step 3 by 103.1
	const sm1::Walked w = sm1::walked("data/benches/capillary.json", "data/tutorials/capillary.json", 2, 0.0, 3, 5.0);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(w.verdict.empty(), w.verdict);
}

TEST_CASE("tubes: as the beaker is lifted from under them, what of each tube was in it is drawn in every frame (Stage 1911)") {
	std::string why;
	auto p = lab::Pupil::open(pupil::read("data/benches/capillary.json"), pupil::read("data/tutorials/capillary.json"), true, why);
	REQUIRE_MESSAGE(p != nullptr, why);
	std::atomic<bool> stop{ false };
	p->stop = &stop;
	namespace L = lab::optics_layout;
	const auto top = [&](const char *id) {
		const lab::OpticsScene &scene = p->ui->optics();
		const int b = lab::optics_body(scene, id);
		return b < 0 ? -1.0f : scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4 + 1];
	};
	// the finest tube's column stands over the beaker's water, and that bit of it is seen through the beaker's clear glass
	// (px from the first purple up its middle to the first up a line beside it, the beaker's own water)
	const auto over_water = [&]() {
		const lab::OpticsScene &scene = p->ui->optics();
		const int b = lab::optics_body(scene, "t05");
		if (b < 0) {
			return 0;
		}
		const float *r = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4];
		const auto first = [&](float x) {
			for (int y = 640; y < 940; ++y) {
				double rgb[3] = {};
				lab::optics_truth(scene, static_cast<int>(x), y, rgb);
				if (rgb[1] < 0.6 * rgb[0]) {
					return y;
				}
			}
			return 940;
		};
		const float middle = r[0] + 0.5f * r[2];
		int top_of = 940; // (the beaker's glass bends the thread aside as it goes over it: by the nearest few)
		for (int k = -6; k <= 6; ++k) {
			top_of = std::min(top_of, first(middle + static_cast<float>(k)));
		}
		return first(middle + 14.0f) - top_of;
	};
	float stood = -1.0f;
	int frames = 0, least = 1000;
	std::string each;
	p->on_frame = [&](double seconds) {
		p->ui->frame(seconds);
		const float at = top("water");
		if (stop.load() || at < 0.0f) {
			return;
		}
		if (stood < 0.0f || (frames == 0 && at == stood)) {
			stood = at;
			return;
		}
		const int now = over_water();
		each += " " + std::to_string(now);
		least = std::min(least, now);
		if (++frames >= 4) {
			stop.store(true);
		}
	};
	lab::play_as_person(*p, 120.0, why); // (stopped, by design)
	REQUIRE(frames == 4);
	MESSAGE("the finest tube's column over the beaker's water, in the first four frames of its lift:" << each << " px");
	CHECK(least > 20); // (main: none of it, until the beaker was clear of its place)
}
