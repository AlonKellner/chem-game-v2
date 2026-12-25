// The user's play (2026-12-25, Stage 1358; their look at Stage 1196's nickel crystals): a beaker of a nickel salt's
// solution boiled down on a burner: "many flickering specks near the water's depletion and while crystals form". Their
// save (native/tests/data/nickel_crystals_specks.json) played on at a person's pace, frames of 1/60 s, walked for SM1
// (GAME_SPEC §18: nothing on the bench changes at once; lab/smooth.hpp).
#include "lab/lab.hpp"
#include "lab/smooth.hpp"
#include "lab/smooth_screen.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cstdlib>
#include <fstream>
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

TEST_CASE("nickel specks: explore (Stage 1358)" * doctest::skip()) {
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
