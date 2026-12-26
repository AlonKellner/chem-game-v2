// The flames experiment's Ba step walked for SM1 (Stage 1571, GAME_SPEC §18 SM1; docs/TDD_1571_NOTEBOOK_SLIDES.md). Main's
// smooth walk (run 51923164213) found its steps 22 and 25 ("Ba's band in the notebook", "Cu's band in the notebook")
// changing at once, by 108 and 111 on the eye. Played here as chem_tool smooth plays it (lab::play_as_person over the
// tutorial's own gestures) and walked as it walks (SmoothScreen, SmoothWalk, SmoothMeasure{}: the walk's own limits),
// the tutorial cut to the steps that bring the flame there: the burner opened, the viewer's probe in the flame, barium
// in it, and Ba written in the notebook.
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

// what drew a body of a scene, by its signature (IDS's x: ui_compose's `who/role`), as chem_tool smooth's role_of but
// over the roles a flame test's bench draws (its probe's too); its signature where none is found
std::string drawn_by(const lab::OpticsScene &scene, int body, const lab::Lab &lab) {
	namespace L = lab::optics_layout;
	if (body < 0 || scene.table.empty() || body >= static_cast<int>(scene.table[0])) {
		return "the wall";
	}
	const float *r = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::RECT) * 4];
	const float t = scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::IDS) * 4];
	const std::string box = " [" + std::to_string(static_cast<int>(r[0])) + "," + std::to_string(static_cast<int>(r[1])) + " " + std::to_string(static_cast<int>(r[2])) + "x" + std::to_string(static_cast<int>(r[3])) + "]";
	std::vector<std::string> roles{ "body", "flame", "flame_inner", "flame_soot", "face", "print", "lamp", "cap", "handle", "head", "tube", "stopper", "strip", "wire", "port", "sense port",
		"button", "label", "probe handle", "soot", "fuel", "wick", "collar", "outlet", "steam", "vapour" };
	for (int k = 0; k < 6; ++k) {
		roles.push_back("probe ring " + std::to_string(k));
		roles.push_back("probe cable " + std::to_string(k));
	}
	for (const lab::ItemView &item : lab.view().items) {
		if (lab::optics_body(scene, item.id) == body) {
			return item.id + " (its own)" + box;
		}
		for (const std::string &role : roles) {
			if (t == static_cast<float>(1 + (std::hash<std::string>{}(item.id + "/" + role) % ((1u << 20) - 1)))) {
				return item.id + "/" + role + box;
			}
		}
	}
	return "signature " + std::to_string(static_cast<long long>(t)) + box;
}

} // namespace

TEST_CASE("notebook slides: the flames experiment played at a person's pace from barium put in the flame to Ba written in the notebook: nothing on the bench changes at once (Stage 1571)") {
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
		REQUIRE(all.size() > 21);
		REQUIRE(all[20]["title"] == "Barium");
		REQUIRE(all[21]["title"] == "Ba's band in the notebook");
		tutorial["steps"] = nlohmann::json::array({ all[0], all[1], all[2], all[20], all[21] }); // (walked from the fourth)
	}
	const std::string cut = tutorial.dump();
	constexpr int WALKED_FROM = 3;
	double clock_ms = 0.0; // (the screens' clock, the same each run: chem_tool smooth's)
	const auto clock = [&clock_ms] { return clock_ms += 0.25; };
	std::string why;
	std::unique_ptr<lab::Pupil> pupil = lab::Pupil::open(bench, cut, true, why);
	REQUIRE_MESSAGE(pupil != nullptr, why);
	pupil->ui->set_clock(clock);
	std::unique_ptr<lab::SmoothScreen> screen;
	std::unique_ptr<lab::SmoothWalk> walk;
	std::vector<std::pair<double, int>> stepped; // (the walk's seconds as each step began)
	double walked_s = 0.0;
	int played = 0;
	bool notebook_open = false, busy = false;
	pupil->on_frame = [&](double seconds) {
		++played;
		const int step = pupil->tutorial().step;
		if (!walk && step >= WALKED_FROM && !pupil->ui->hand_busy()) {
			screen = std::make_unique<lab::SmoothScreen>(*pupil->ui, [&] {
				std::string no;
				std::unique_ptr<lab::Pupil> other = lab::Pupil::open(bench, cut, true, no);
				std::unique_ptr<lab::Ui> ui = other ? std::move(other->ui) : nullptr;
				if (ui) {
					ui->set_clock(clock);
				}
				return ui;
			});
			walk = std::make_unique<lab::SmoothWalk>(*screen, lab::SmoothMeasure{}, excluded);
			walk->keep_scenes(true);
		}
		if (!walk) {
			pupil->ui->frame(seconds);
			return;
		}
		if (stepped.empty() || stepped.back().second != step + 1) {
			stepped.emplace_back(walked_s, step + 1);
			MESSAGE("step " << step + 1 << " from " << walked_s << " s of the walk");
		}
		if (pupil->ui->hand_busy() != busy) {
			busy = !busy;
			MESSAGE("the hand " << std::string(busy ? "busy" : "free") << " from " << walked_s << " s of the walk");
		}
		walk->frame(seconds);
		walked_s += seconds;
		float nx = 0.0f, ny = 0.0f;
		const bool open = pupil->ui->locate("notebook:write:label", nx, ny);
		if (open != notebook_open) {
			notebook_open = open;
			MESSAGE("the notebook " << std::string(open ? "opened" : "shut") << " by " << walked_s << " s of the walk");
		}
	};
	REQUIRE_MESSAGE(lab::play_as_person(*pupil, 600.0, why), why);
	REQUIRE(walk != nullptr);
	walk->finish();

	const lab::SmoothReport &report = walk->report();
	for (const lab::SmoothFound &f : report.found) {
		int step = 0;
		for (const auto &[at, s] : stepped) {
			step = at <= f.screen_s + 1.0e-9 ? s : step;
		}
		MESSAGE("changed at once at " << f.screen_s << " s of the walk (step " << step << " of the cut tutorial), a frame of " << f.frame_s * 1.0e9 << " ns: the tile at " << f.move.x << "," << f.move.y
				<< ", " << f.move.samples << " samples, " << f.move.eye << " on the eye, " << f.move.tiles << " tiles, body " << f.move.body << " ("
				<< (f.before && f.after ? drawn_by(f.move.body_after ? *f.after : *f.before, f.move.body, pupil->ui->lab()) : std::string("?")) << "); " << f.alike << " alike; excluded: " << f.excluded);
		for (const auto &[id, what] : f.move.differ) {
			MESSAGE("  differs: signature " << static_cast<long long>(id) << ", its numbers " << what);
		}
		for (int side = 0; side < 2 && f.before && f.after; ++side) {
			namespace L = lab::optics_layout;
			const lab::OpticsScene &sc = side == 0 ? *f.before : *f.after;
			const int n = sc.table.empty() ? 0 : static_cast<int>(sc.table[0]);
			std::string over;
			for (int b = 0; b < n; ++b) {
				const float *r = &sc.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4];
				if (r[0] < f.move.x + 32 && r[0] + r[2] > f.move.x && r[1] < f.move.y + 32 && r[1] + r[3] > f.move.y) {
					over += " #" + std::to_string(b) + " " + drawn_by(sc, b, pupil->ui->lab()) + ";";
				}
			}
			MESSAGE("  " << (side == 0 ? "before" : "after") << ": " << n << " bodies, lights " << sc.lights_level << ", exposure " << sc.exposure << "; over the tile:" << over);
		}
	}
	MESSAGE(played << " frames played, " << report.frames << " walked over " << walked_s << " s; " << report.violations() << " violations, " << report.unresolved << " unresolved");
	CHECK(screen->failure() == "");
	CHECK(report.shown > 0);
	CHECK(lab::check_SM1(report) == "");
}
