// SM1 rows of main's walk made smooth (Stage 1636, GAME_SPEC §18 SM1; docs/TDD_1636_SM1_ROWS.md): each played at a
// person's pace and walked over a window of its play alone (sm1_walk.hpp), as chem_tool smooth plays and walks it.
#include "lab/optics_scene.hpp"

#include "sm1_walk.hpp"

#include <doctest/doctest.h>

#include <string>

namespace {

// of what changed at once, the rows a viewer's probe drew: its ring, its handle, its cable (ui_compose, Stage 42)
int probe_rows(const sm1::Walked &w) {
	return sm1::rows_of(w, [](const lab::OpticsScene &scene, int body) {
		for (int k = 0; k < 6; ++k) {
			for (const char *part : { "viewer/probe cable ", "viewer/probe ring " }) {
				if (lab::optics_part(scene, part + std::to_string(k)) == body) {
					return true;
				}
			}
		}
		return lab::optics_part(scene, "viewer/probe handle") == body;
	});
}

} // namespace

TEST_CASE("flames: the barium carried to the burner at a person's pace past the viewer's probe: nothing of the probe changes at once (Stage 1636)") {
	// main's walk (run 52045730524; on 1616's tip, its walk in TDD_1636): step 21 at 288.4 s, body 52 (the probe's
	// cable) by 110.9 over 2 tiles, and 12 frames after it alike. Walked from step 21, the hand at rest, to step 22's start
	const sm1::Walked w = sm1::walked("data/benches/flames.json", "data/tutorials/flames.json", 21, 0.0, 22, 0.0);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(probe_rows(w) == 0, w.verdict);
}

TEST_CASE("hydrogen_volume: the syringe let go beside its clamp comes to its place, and neither its plunger nor the clamp's end in its glass changes at once (Stage 1743)") {
	// main's walk (run 52436608510): 0.23 s of the lab's clock, the syringe by 47.2 over 17 tiles: the last frame it was the
	// hand's, on the bench's plane already, its glass showed the clamp's end, and its plunger by its depth. molar_volume's row
	// is this bench's and this step's. Walked from the syringe's step on, its carry and its landing whole
	const sm1::Walked w = sm1::walked("data/benches/hydrogen_volume.json", "data/tutorials/hydrogen_volume.json", 3, 0.0, 4, 0.5);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(w.verdict.empty(), w.verdict);
}

TEST_CASE("charles: the syringe let down into its bath is the same syringe as its foot passes the bath's mouth (Stage 1743)") {
	// main's walk: 64.24 s, step 6's first frames, the plunger's edge by 9.9 over 10 tiles, 9 frames alike
	const sm1::Walked w = sm1::walked("data/benches/charles.json", "data/tutorials/charles.json", 5, 63.0, 6, 64.6);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(w.verdict.empty(), w.verdict);
}

TEST_CASE("quota: the drop that falls from the funnel's stem as more slurry is poured on its paper stays the clear filtrate it left as (Stage 1743)") {
	// main's walk: 1332.51 s, the pour's first frame: the drop under the stem by 48.0, a light blue drop dark blue at once
	const sm1::Walked w = sm1::walked("data/benches/quota.json", "data/tutorials/quota.json", 13, 1300.0, 14, 1336.0);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(w.verdict.empty(), w.verdict);
}

TEST_CASE("quota: an amount poured on the funnel's paper in one step: the drops it has under the stem swell from nothing (Stage 1743)") {
	// main's walk: step 13's first frame, by 26.1: the pour's quarter second in one step, two drops fallen part of their way
	// and a third hanging, each drawn whole at the stem at once. Walked over the pour's step to the frame it ends in
	const sm1::Walked w = sm1::walked("data/benches/quota.json", "data/tutorials/quota.json", 12, 0.0, 14, 0.0, 0.2);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(w.verdict.empty(), w.verdict);
}

TEST_CASE("yield: the slurry poured on the funnel's paper at once: the dew on its glass stays as it is at the first moment, no liquid drawn yet (Stage 1746)") {
	// 174.745 s: the pour's first frame, by 6.2 over 4 tiles: the dew under where the whole pour will stand gone at once, for the
	// lab's liquid is there before any of it is drawn
	const sm1::Walked w = sm1::walked("data/benches/yield.json", "data/tutorials/yield.json", 13, 0.0, 14, 174.76);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	// (the walk goes on into the next step, whose tip of the solid is another row, at 175.34 s: reported:1798456632)
	CHECK(std::none_of(w.report.found.begin(), w.report.found.end(), [](const lab::SmoothFound &f) { return f.lab_s < 175.0; }));
}

TEST_CASE("copper_cycle: a wash poured on the funnel's paper at once, some of it run through before it is drawn: the liquid stands as it stood at the first moment (Stage 1746)") {
	// 256.56 s (and 269.19, the next wash): the pour's first frame, by 41.0: the funnel's 1.3 mL drawn as none, then there (alarm 1975)
	const sm1::Walked w = sm1::walked("data/benches/copper_cycle.json", "data/tutorials/copper_cycle.json", 11, 239.2, 14, 256.7);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(w.verdict.empty(), w.verdict);
}
