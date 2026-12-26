#include <cstdio>
#include <cstdlib>
// (Stage 1572, GAME_SPEC §18 SM1; Screen's 1534 with it) A pour's end: the vessel eases back upright and the stream's last
// liquid falls on as a tail, never stood upright or cleared in a frame. Main's walk found gravimetric's and sulfate's
// wash bottle (10 mL typed, "pour") stood up at once as its pour ended, its stream gone with it (steps 17 and 19, 78 by
// eye over 23 tiles). Gravimetric's bench and its three steps (the crucible on the flask, washed, run through) walked
// here as main's walk walks them, at 1x, at 60x and with the clock stood at the end.
#include "lab/lab.hpp"
#include "lab/conditions.hpp"
#include "lab/smooth.hpp"
#include "lab/smooth_screen.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"
#include "lab/optics_scene.hpp"
#include <algorithm>

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

std::string bench_text() {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/gravimetric.json");
	REQUIRE(static_cast<bool>(in));
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

// the play, a step at a time as a lesson's (a person's pace: lab::play_as_person): the bottle dragged over the beaker, 10
// typed and poured, at `speed` first where it is not 1x; and, `stood`, the clock stood as the pour ends and set going
// again a step later; then a step of the hand's own (the slider set back) for the frames after
std::string lesson(const std::string &speed, bool stood) {
	nlohmann::json wash = nlohmann::json::array();
	if (speed != "speed:1") {
		wash.push_back({ { "click", speed } });
	}
	wash.push_back({ { "drag", { "item:water", "item:crucible" } } });
	wash.push_back({ { "type", "10" } });
	wash.push_back({ { "click", "panel:pour" } });
	const nlohmann::json on = { { "text", "on" }, { "when", { { "item", "crucible" }, { "on", "flask" } } } };
	const nlohmann::json washed = { { "text", "washed" }, { "when", { { "item", "water" }, { "species", "water" }, { "below_g", 392 } } } };
	const nlohmann::json drained = { { "text", "drained" }, { "wait", true }, { "when", { { "item", "crucible" }, { "species", "water" }, { "below_g", 1 } } } };
	nlohmann::json steps = nlohmann::json::array();
	steps.push_back({ { "title", "On" }, { "text", "The crucible on the flask." }, { "checks", { on } }, { "play", { { { "drag", { "item:crucible", "item:flask" } } } } } });
	steps.push_back({ { "title", "Washed" }, { "text", "Pour 10 mL into the crucible." }, { "checks", { washed } }, { "play", wash } });
	if (stood) {
		steps.push_back({ { "title", "Stand" }, { "text", "Stand the clock." }, { "checks", { washed } }, { "play", { { { "click", "pause" } } } } });
		steps.push_back({ { "title", "Go on" }, { "text", "Set it going." }, { "checks", { washed } }, { "play", { { { "click", "pause" } } } } });
	}
	steps.push_back({ { "title", "Until it has run through" }, { "text", "Watch it drain." }, { "checks", { drained } }, { "play", nullptr } });
	return nlohmann::json{ { "format", "chem-tutorial/1" }, { "title", "pour ends" }, { "steps", steps } }.dump();
}

// walked as main's walk walks a lesson (chem_tool smooth: lab::Pupil, frames of 1/60 s), what SM1 finds; the beaker's water
lab::SmoothReport poured(const std::string &speed, bool stood, double &got_g) {
	setenv("SEP_PROBE", "1", 1);
	const std::string tutorial = lesson(speed, stood), bench = bench_text();
	std::string why;
	std::unique_ptr<lab::Pupil> pupil = lab::Pupil::open(bench, tutorial, true, why);
	REQUIRE_MESSAGE(pupil != nullptr, why);
	double clock_ms = 0.0;
	const auto clock = [&clock_ms] { return clock_ms += 0.25; };
	pupil->ui->set_clock(clock);
	std::fprintf(stderr, "PROBE playing %p\n", static_cast<void *>(pupil->ui.get()));
	lab::SmoothScreen screen(*pupil->ui, [&] {
		std::string refused;
		std::unique_ptr<lab::Pupil> other = lab::Pupil::open(bench, tutorial, true, refused);
		std::unique_ptr<lab::Ui> ui = other ? std::move(other->ui) : nullptr;
		if (ui) {
			ui->set_clock(clock);
		}
		return ui;
	});
	lab::SmoothWalk walk(screen, lab::SmoothMeasure{});
	walk.keep_scenes(true);
	double before_g = 0.0; // (the crucible's slurry has its own water)
	for (const lab::ItemView &v : pupil->ui->lab().view().items) {
		if (v.id == "crucible" || v.id == "flask") {
			before_g += lab::grams(v, "water");
		}
	}
	pupil->on_frame = [&](double seconds) { walk.frame(seconds); };
	const bool played = lab::play_as_person(*pupil, 60.0, why);
	walk.finish();
	REQUIRE_MESSAGE(played, why);
	got_g = -before_g;
	for (const lab::ItemView &v : pupil->ui->lab().view().items) {
		if (v.id == "crucible" || v.id == "flask") {
			got_g += lab::grams(v, "water");
		}
	}
	const lab::SmoothReport &r = walk.report();
	for (const lab::SmoothFound &f : r.found) {
		if (f.before && f.after) { // (probe) the place as it was and as it is, coarse, side by side
			const int w = 480, h = 400, k = 8;
			const int x0 = std::clamp(f.move.x + 16 - w / 2, 0, 1920 - w), y0 = std::clamp(f.move.y + 16 - h / 2, 0, 1080 - h);
			const std::vector<uint8_t> a = lab::optics_picture(*f.before, x0, y0, w, h), b = lab::optics_picture(*f.after, x0, y0, w, h);
			const char *ramp = " .:-=+*#%@";
			std::fprintf(stderr, "PICTURE at %d,%d from %d,%d\n", f.move.x, f.move.y, x0, y0);
			for (int row = 0; row < h; row += k) {
				std::string line;
				for (const std::vector<uint8_t> *pic : { &a, &b }) {
					for (int col = 0; col < w; col += k) {
						double sum = 0.0;
						for (int dy = 0; dy < k; ++dy) {
							for (int dx = 0; dx < k; ++dx) {
								const size_t at = (static_cast<size_t>(row + dy) * static_cast<size_t>(w) + static_cast<size_t>(col + dx)) * 4;
								sum += 0.3 * (*pic)[at] + 0.59 * (*pic)[at + 1] + 0.11 * (*pic)[at + 2];
							}
						}
						line += ramp[std::clamp(static_cast<int>(9.99 - sum / (k * k) / 255.0 * 9.99), 0, 9)];
					}
					line += " | ";
				}
				std::fprintf(stderr, "PICTURE %s\n", line.c_str());
			}
		}
		MESSAGE(speed << ": changed at once at " << f.screen_s << " s (lab " << f.lab_s << "): the tile at " << f.move.x << "," << f.move.y << ", " << f.move.tiles << " tiles, body " << f.move.body);
	}
	MESSAGE(speed << std::string(stood ? ", stood" : "") << ": " << got_g << " g more in the crucible and its flask; " << r.frames << " frames walked, " << r.found.size() << " found");
	CHECK(screen.failure() == "");
	CHECK(r.shown > 0);
	return r;
}

} // namespace

TEST_CASE("pour ends: 10 mL poured from the wash bottle at 1x: the bottle eases back and its stream's tail falls on; nothing changes at once, and the crucible and its flask get its 10 mL (Stage 1572)") {
	double got = 0.0;
	const lab::SmoothReport r = poured("speed:1", false, got);
	CHECK(r.found.empty());
	CHECK(got == doctest::Approx(10.0).epsilon(0.02));
}

TEST_CASE("pour ends: the same at 60x: its tail, under a frame long, changes nothing at once (Stage 1572)") {
	double got = 0.0;
	const lab::SmoothReport r = poured("speed:60", false, got);
	CHECK(r.found.empty());
	CHECK(got == doctest::Approx(10.0).epsilon(0.02));
}

TEST_CASE("pour ends: the same with the clock stood as it ends: nothing falls while it stands, and nothing changes at once as it goes on (Stage 1572)") {
	double got = 0.0;
	const lab::SmoothReport r = poured("speed:1", true, got);
	CHECK(r.found.empty());
	CHECK(got == doctest::Approx(10.0).epsilon(0.02));
}
