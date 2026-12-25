// The user's play (2026-12-25, Stage 1358; their look at Stage 1196's nickel crystals): a beaker of a nickel salt's
// solution boiled down on a burner: "many flickering specks near the water's depletion and while crystals form". Their
// save (native/tests/data/nickel_crystals_specks.json) played on at a person's pace, frames of 1/60 s, walked for SM1
// (GAME_SPEC §18: nothing on the bench changes at once; lab/smooth.hpp).
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/smooth.hpp"
#include "lab/smooth_screen.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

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

TEST_CASE("nickel specks: timeline (Stage 1358)" * doctest::skip()) {
	std::unique_ptr<lab::Ui> ui = opened();
	for (int f = 0; f < 60 * 60 * 30; ++f) {
		ui->frame(1.0 / 60.0);
		if (f % 1800 == 0) {
			const lab::LabView v = ui->lab().view();
			std::ostringstream o;
			for (const lab::ItemView &i : v.items) {
				double water = 0.0, solid = 0.0;
				for (const lab::SubstanceView &x : i.contents) {
					water += x.species == "water" && x.phase == 'l' ? x.g : 0.0;
					solid += x.phase == 's' ? x.g : 0.0;
				}
				if (water + solid > 0.0) {
					o << " " << i.id << ": " << water << " g water, " << solid << " g solid, " << i.celsius << " C, boiling " << i.boiling << ", layers " << i.layers.size() << ";";
				}
			}
			MESSAGE("min " << f / 3600.0 << " ticks " << v.ticks << ":" << o.str());
		}
	}
}

TEST_CASE("nickel specks: points (Stage 1358)" * doctest::skip()) {
	// resume points of the user's play: before its crystals' first (lab 1177.5 s), before its 215 s jump, before X3 stopped it
	std::unique_ptr<lab::Ui> ui = opened();
	const char *out = std::getenv("OUT");
	REQUIRE(out != nullptr);
	const std::vector<std::pair<int64_t, const char *>> at = { { 70900000000, "crystals" }, { 79300000000, "late" }, { 79840000000, "x3" } };
	size_t next = 0;
	for (int f = 0; f < 60 * 60 * 18 && next < at.size(); ++f) {
		ui->frame(1.0 / 60.0);
		if (ui->lab().view().ticks >= at[next].first) {
			std::ofstream(std::string(out) + "/" + at[next].second + ".json") << ui->resume_point();
			MESSAGE(at[next].second << " at ticks " << ui->lab().view().ticks);
			++next;
		}
	}
	CHECK(next == at.size());
}

TEST_CASE("nickel specks: explore old (Stage 1358)" * doctest::skip()) {
	std::unique_ptr<lab::Ui> ui = opened();
	const int LEAD = 60 * 60 * 13 + 1800; // 13.5 min: the green bottle's last 47 g of water, its crystals to come
	for (int f = 0; f < LEAD; ++f) {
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
	const int MOST = 60 * 60 * 4 + 1800;
	for (int f = 0; f < MOST; ++f) {
		walk.frame(1.0 / 60.0);
		if (f % 600 == 0) {
			const lab::LabView v = ui->lab().view();
			for (const lab::ItemView &i : v.items) {
				if (i.id == "green") {
					double water = 0.0, solid = 0.0;
					for (const lab::SubstanceView &x : i.contents) {
						water += x.species == "water" && x.phase == 'l' ? x.g : 0.0;
						solid += x.phase == 's' ? x.g : 0.0;
					}
					MESSAGE("frame " << f << " ticks " << v.ticks << ": water " << water << " g, solids " << solid << " g, " << i.celsius << " C, found " << walk.report().found.size());
				}
			}
		}
	}
	walk.finish();
	MESSAGE("paused " << ui->paused() << " failure '" << ui->lab().failure() << "'");
	const lab::SmoothReport &r = walk.report();
	MESSAGE("frames " << r.frames << " found " << r.found.size() << " unresolved " << r.unresolved);
	for (const lab::SmoothFound &f : r.found) {
		std::ostringstream c;
		for (const std::string &s : f.causes) {
			c << s << "; ";
		}
		MESSAGE(f.screen_s << " s (lab " << f.lab_s << "): tile " << f.move.x << "," << f.move.y << " eye " << f.move.eye << " samples " << f.move.samples << " tiles " << f.move.tiles << " body " << f.move.body << " excl '" << f.excluded << "' causes " << c.str());
	}
}

TEST_CASE("nickel specks: the jumps named (Stage 1358)") {
	std::unique_ptr<lab::Ui> ui = opened();
	const std::vector<double> at_s = { 1175.0, 1316.0 }; // two seconds of the lab before each jump the first walk found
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
		for (int f = 0; f < 60 * 5; ++f) {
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
