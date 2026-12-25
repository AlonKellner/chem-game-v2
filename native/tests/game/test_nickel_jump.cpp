// The user's play (2026-12-25, Stage 1358; their look at Stage 1196's nickel crystals): a beaker of a nickel salt's
// solution boiled down on a burner: "many flickering specks near the water's depletion and while crystals form". Their
// save (native/tests/data/nickel_crystals_specks.json) played on at a person's pace, frames of 1/60 s, walked for SM1
// (GAME_SPEC §18: nothing on the bench changes at once; lab/smooth.hpp).
#include "chem/world.hpp"
#include "lab/colour.hpp"
#include "lab/glassware.hpp"
#include "chem/optics.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/smooth.hpp"
#include "lab/smooth_screen.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string read_save(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

std::unique_ptr<lab::Ui> opened() {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read_save("native/tests/data/nickel_crystals_specks.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	return ui;
}

// what drew a body: its item and its role (ui_compose's `who/role`, the scene's IDS x), as chem_tool smooth names it
std::string named(const lab::OpticsScene &scene, int body, const lab::Lab &lab) {
	namespace L = lab::optics_layout;
	if (body < 0) {
		return "the wall";
	}
	if (scene.table.empty() || body >= static_cast<int>(scene.table[0])) {
		return "body " + std::to_string(body);
	}
	const float tag = scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::IDS) * 4];
	std::vector<std::string> roles = { "", "body", "cap", "print", "steam", "stopper", "vapour", "soot", "flame", "flame_inner", "tube", "gauze", "leg left", "leg right" };
	for (const lab::ItemView &item : lab.view().items) {
		std::vector<std::string> own = roles;
		for (const lab::SubstanceView &x : item.contents) {
			own.push_back("deposit/" + x.species);
			own.push_back("deposit/" + x.species + "/in");
		}
		for (const std::string &role : own) {
			const std::string id = role.empty() ? item.id : item.id + "/" + role;
			if (tag == static_cast<float>(1 + (std::hash<std::string>{}(id) % ((1u << 20) - 1)))) {
				return id;
			}
		}
	}
	return "body " + std::to_string(body);
}

} // namespace
TEST_CASE("nickel jump: the jump at lab 1319 s named, with Stage 1381 (probe)" * doctest::skip()) {
	std::unique_ptr<lab::Ui> ui = opened();
	const std::vector<double> at_s = { 1316.0 }; // two seconds of the lab before each jump the first walk found
	const auto ticks_of = [&] { return ui->lab().view().ticks; };
	for (const double s0 : at_s) {
		while (static_cast<double>(ticks_of()) < s0 * 6.0e7) {
			ui->frame(1.0 / 60.0);
		}
		const std::string point = ui->resume_point();
		lab::SmoothScreen screen(*ui, [point] {
			std::string why;
			std::unique_ptr<lab::Ui> u = lab::Ui::open(point, why);
			REQUIRE_MESSAGE(u != nullptr, why);
			return u;
		});
		lab::SmoothWalk walk(screen, lab::SmoothMeasure{});
		walk.keep_scenes(true);
		for (int f = 0; f < 60 * 8; ++f) {
			walk.frame(1.0 / 60.0);
		}
		walk.finish();
		for (const lab::SmoothFound &f : walk.report().found) {
			const lab::OpticsScene *scene = f.move.body_after ? f.after.get() : f.before.get();
			MESSAGE("from " << s0 << " s: +" << f.screen_s << " s (lab " << f.lab_s << "): tile " << f.move.x << "," << f.move.y << " eye " << f.move.eye << " tiles " << f.move.tiles
					<< " body " << (scene ? named(*scene, f.move.body, ui->lab()) : std::string("?")) << " differ " << f.move.differ.size());
			for (const auto &[id, what] : f.move.differ) {
				MESSAGE("   differs: body id " << id << " what " << what);
			}
		}
	}
}


// the green bottle's view, frame by frame, across the jump (lab 1318.6 to 1319.4 s)
TEST_CASE("nickel jump: the green bottle's view across lab 1319 s (probe)" * doctest::skip()) {
	std::unique_ptr<lab::Ui> ui = opened();
	const auto lab_s = [&] { return static_cast<double>(ui->lab().view().ticks) / chem::TICKS_PER_SECOND; };
	while (lab_s() < 1318.6) {
		ui->frame(1.0 / 60.0);
	}
	while (lab_s() < 1319.4) {
		ui->frame(1.0 / 60.0);
		const lab::LabView v = ui->lab().view();
		for (const lab::ItemView &i : v.items) {
			if (i.id != "green") {
				continue;
			}
			std::ostringstream o;
			o << "lab " << lab_s() << " liquid " << i.liquid_ml << " cond " << i.condensed_ml << " swell " << i.swell_ml << " displaced " << i.displaced_ml << " sediment " << i.sediment_ml()
			  << " bed " << i.bed_ml() << " held " << i.held_ml() << " going " << i.going_ml << " over " << i.over_ml << " off " << i.off_ml << " foot_lift " << i.foot_lift_cm << " depth " << i.depth_cm
			  << " bubbles_end " << i.bubbles_end_cm << " deposits " << i.deposits.size() << " slabs " << i.slabs.size() << " C " << i.celsius << " strata";
			for (const lab::ItemView::Stratum &s : i.strata) {
				o << " [" << s.cm3 << " apex " << s.apex << " slope " << s.slope << " level " << s.level << " rain " << s.rain << " grain " << s.grain_um << "]";
			}
			for (const lab::SubstanceView &x : i.contents) {
				o << " " << x.species << ":" << x.phase << "=" << x.g;
			}
			MESSAGE(o.str());
		}
	}
}

// both windows: the thin film's threshold (Stage 1192) and the held-up solids (Torch's finding at 1177 s)
TEST_CASE("nickel jump: both windows, the film and the haze (probe)") {
	std::unique_ptr<lab::Ui> ui = opened();
	const auto lab_s = [&] { return static_cast<double>(ui->lab().view().ticks) / chem::TICKS_PER_SECOND; };
	for (const auto &[from, to] : std::vector<std::pair<double, double>>{ { 1177.3, 1177.8 }, { 1318.9, 1319.1 } }) {
		while (lab_s() < from) {
			ui->frame(1.0 / 60.0);
		}
		while (lab_s() < to) {
			ui->frame(1.0 / 60.0);
			for (const lab::ItemView &i : ui->lab().view().items) {
				if (i.id != "green") {
					continue;
				}
				const lab::glass::Vessel *g = lab::glass::find(i.glassware, i.nominal_ml);
				const double r = g != nullptr ? g->radius_inside(g->floor + 1e-3) : 0.0;
				double water = 0.0;
				for (const lab::SubstanceView &x : i.contents) {
					water += x.species == "water" && x.phase == 'l' ? x.g : 0.0;
				}
				std::ostringstream o;
				o << "lab " << lab_s() << " water_g " << water << " floor_cm2 " << 3.14159265 * r * r << " film_mm " << (r > 0.0 ? 10.0 * water / 0.95 / (3.14159265 * r * r) : -1.0) << " boiling " << i.boiling
				  << " bubble_mm " << i.bubble_mm << " number " << i.bubble_number << " end " << i.bubbles_end_cm << " suspended " << i.suspended << " shade " << i.flocs_shade << " cloud " << i.cloud_ml
				  << " held_h " << i.held_by_height.size() << " held_sizes " << i.held_sizes.size() << " grain " << i.grain_um << " floc " << i.floc_um << " fine " << i.fine_share << " strata " << i.strata.size()
				  << " sediment " << i.sediment_ml() << " C " << i.celsius;
				MESSAGE(o.str());
			}
		}
	}
}
