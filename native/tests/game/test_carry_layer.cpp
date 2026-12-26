// A carried body goes to the hand's layer only where it is clear (Stage 1571, GAME_SPEC §13 "What is in hand",
// §18 SM1; docs/TDD_1571_CARRY_LAYER.md). Main's smooth walk (run 51923164213, the flames experiment) found the
// barium bottle, picked up from under the viewer's probe cable, in front of the cable in one frame, and behind it again
// in one frame as it was set down (steps 22 and 25, by 108 and 111 on the eye): taken up, it went to the hand's layer,
// before all the bench's, at once. Played here at a person's pace and walked as chem_tool smooth walks (SmoothScreen,
// SmoothWalk, SmoothMeasure{}: the walk's own limits), on the flames tutorial's own bench and first steps: the burner
// opened, the viewer's probe in its flame, its cable across the bottles.
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/smooth.hpp"
#include "lab/smooth_screen.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"

#include "pupil.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {

// the body drawn by `who/role` in a scene (ui_compose's signature, IDS's x), -1 none
int body_of(const lab::OpticsScene &scene, const std::string &signed_as) {
	namespace L = lab::optics_layout;
	const float wanted = static_cast<float>(1 + (std::hash<std::string>{}(signed_as) % ((1u << 20) - 1)));
	const int n = scene.table.empty() ? 0 : static_cast<int>(scene.table[0]);
	for (int b = 0; b < n; ++b) {
		if (scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::IDS) * 4] == wanted) {
			return b;
		}
	}
	return -1;
}

struct Walked {
	int changed = 0; // found
	std::string verdict, failure;
	int in_front = 0, frames = 0; // frames the bottle was drawn before the cable, of those looked at
};

// The bench as the flames tutorial leaves it after its third step, then the bottle taken from its place under the cable
// by a hand at a person's pace (frames of 1/60 s, a second's rest, a glide of 3/4 s) to `dx`, `dy` from it, and let go
// there; walked from the hand's first move to a second after it is let go
Walked carried(float dx, float dy) {
	std::vector<lab::SmoothExcluded> declared;
	std::vector<std::string> excluded;
	std::string refused;
	REQUIRE_MESSAGE(lab::smooth_excluded(pupil::read("data/smooth.json"), declared, refused), refused);
	for (const lab::SmoothExcluded &e : declared) {
		excluded.push_back(e.id);
	}
	const std::string bench = pupil::read("data/benches/flames.json");
	nlohmann::json tutorial = nlohmann::json::parse(pupil::read("data/tutorials/flames.json"));
	{
		const nlohmann::json all = tutorial["steps"];
		REQUIRE(all.size() > 2);
		REQUIRE(all[2]["title"] == "The probe in the flame");
		tutorial["steps"] = nlohmann::json::array({ all[0], all[1], all[2] });
	}
	const std::string cut = tutorial.dump();
	double clock_ms = 0.0; // (the screens' clock, the same each run: chem_tool smooth's)
	const auto clock = [&clock_ms] { return clock_ms += 0.25; };
	std::string why;
	std::unique_ptr<lab::Pupil> pupil = lab::Pupil::open(bench, cut, true, why);
	REQUIRE_MESSAGE(pupil != nullptr, why);
	pupil->ui->set_clock(clock);
	REQUIRE_MESSAGE(lab::play_as_person(*pupil, 600.0, why), why);
	lab::Ui &ui = *pupil->ui;
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui.locate("item:barium", x, y));
	const float home_x = x, home_y = y;
	std::unique_ptr<lab::SmoothScreen> screen;
	std::unique_ptr<lab::SmoothWalk> walk;
	Walked out;
	bool down = false;
	const auto frames = [&](int count) {
		for (int k = 0; k < count; ++k) {
			ui.pointer(x, y, down);
			if (walk) {
				walk->frame(1.0 / 60.0);
				const lab::OpticsScene &s = ui.optics();
				const int bottle = lab::optics_body(s, "barium"), cable = body_of(s, "viewer/probe cable 2");
				REQUIRE(bottle >= 0);
				REQUIRE(cable >= 0);
				out.in_front += bottle > cable ? 1 : 0; // (a layer's are met in order: the later, the nearer)
				++out.frames;
			} else {
				ui.frame(1.0 / 60.0);
			}
			REQUIRE_MESSAGE(!ui.lab().failed(), ui.message());
		}
	};
	const auto glide = [&](float to_x, float to_y) {
		const float from_x = x, from_y = y;
		for (int k = 1; k <= 45; ++k) {
			x = from_x + (to_x - from_x) * static_cast<float>(k) / 45.0f;
			y = from_y + (to_y - from_y) * static_cast<float>(k) / 45.0f;
			frames(1);
		}
	};
	x = home_x - 200.0f;
	y = home_y - 300.0f;
	frames(60);
	glide(home_x, home_y);
	frames(30);
	REQUIRE_FALSE(ui.hand_busy());
	screen = std::make_unique<lab::SmoothScreen>(ui, [&] {
		std::string no;
		std::unique_ptr<lab::Pupil> other = lab::Pupil::open(bench, cut, true, no);
		std::unique_ptr<lab::Ui> fresh = other ? std::move(other->ui) : nullptr;
		if (fresh) {
			fresh->set_clock(clock);
		}
		return fresh;
	});
	walk = std::make_unique<lab::SmoothWalk>(*screen, lab::SmoothMeasure{}, excluded);
	{
		const lab::OpticsScene &s = ui.optics();
		REQUIRE(lab::optics_body(s, "barium") < body_of(s, "viewer/probe cable 2")); // (the premise: it stands behind the cable)
	}
	frames(20); // (a place the walk's screens can stand at, before the hand is at work)
	out.in_front = out.frames = 0;
	down = true;
	frames(6);
	glide(home_x + dx, home_y + dy);
	frames(6);
	down = false;
	frames(60);
	walk->finish();
	const lab::SmoothReport &report = walk->report();
	for (const lab::SmoothFound &f : report.found) {
		MESSAGE("changed at once at " << f.screen_s << " s of the walk, a frame of " << f.frame_s * 1.0e9 << " ns: the tile at " << f.move.x << "," << f.move.y << ", " << f.move.samples << " samples, "
				<< f.move.eye << " on the eye, " << f.move.tiles << " tiles, body " << f.move.body << "; " << f.alike << " alike");
	}
	MESSAGE(report.frames << " frames walked; the bottle before the cable in " << out.in_front << " of " << out.frames << "; " << report.violations() << " violations, " << report.unresolved << " unresolved");
	CHECK(report.shown > 0);
	out.changed = static_cast<int>(report.found.size());
	out.verdict = lab::check_SM1(report);
	out.failure = screen->failure();
	return out;
}

} // namespace

TEST_CASE("carry layer: the barium bottle taken from under the viewer's probe cable at a person's pace, lifted clear of it and set down again: nothing changes at once (Stage 1571)") {
	const Walked w = carried(0.0f, -300.0f); // (up, clear of the cable; let go there, it goes back down to the bench)
	CHECK(w.failure == "");
	CHECK(w.verdict == "");
	CHECK(w.in_front > 0); // (clear of it, the hand's)
}

TEST_CASE("carry layer: the barium bottle carried along under the viewer's probe cable at a person's pace, never clear of it, stays behind it all the way and is set down: nothing changes at once (Stage 1571)") {
	const Walked w = carried(50.0f, 0.0f); // (along the bottles' row, under the cable all the way)
	CHECK(w.failure == "");
	CHECK(w.verdict == "");
	CHECK(w.in_front == 0);
}
