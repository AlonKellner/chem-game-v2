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

TEST_CASE("mixtures: the third tube let down into the bath passes behind no clamp of the two that stand in it, nor before one, at once (Stage 1752)") {
	// the walk with the tubes held (run 52616832566): step 7's first frames, a clamp by 77.2: the tube was over it on its way
	// down, still nearer the eye, and under it from the frame its foot was at the bath's mouth
	const sm1::Walked w = sm1::walked("data/benches/mixtures.json", "data/tutorials/mixtures.json", 6, 0.0, 7, 38.6);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(w.verdict.empty(), w.verdict);
}

TEST_CASE("freezing_ideal: the first ice that floats takes nothing from the heap under it, and the supercooled tube's ice comes, not all in a frame (Stage 1752)") {
	// the same walk: step 8, the bath by 16.6 (its heap's top over its liquid gone as the first of it floated), and step 9,
	// the water by 17.9 (1.3 mL of ice in one of the lab's steps)
	const sm1::Walked w = sm1::walked("data/benches/freezing_ideal.json", "data/tutorials/freezing_ideal.json", 8, 0.0, 10, 0.5);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(w.verdict.empty(), w.verdict);
}

TEST_CASE("freezing_point: the bath's ice taken up by its stirring, the two tubes' ice as it comes, as it reaches the floor and as it packs, go smoothly (Stage 1752)") {
	// the same walk: steps 11 to 14, by 11.7, 14.4, 18.3, 8.0 and 13.9 (main's own rows there by 11.7, 11.6, 11.5 and 11.2)
	const sm1::Walked w = sm1::walked("data/benches/freezing_point.json", "data/tutorials/freezing_point.json", 11, 0.0, 14, 82.5);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(w.verdict.empty(), w.verdict);
}

TEST_CASE("prepare: a stirred flask filled to its mark at once, and its stirring spun up at 60 times the clock: its vortex goes smoothly (Stage 1906)") {
	// main's walks since Stage 1738: 10.711 s, by 11.3 over 5 tiles: drawn, until its next step, with the vortex of the half
	// flask it had been, 13 cm deep in its neck for 7.5; and 11.896 s, by 16.1: a step of the lab turning it up, half a second long
	const sm1::Walked w = sm1::walked("data/benches/prepare.json", "data/tutorials/prepare.json", 10, 0.0, 10, 1.0e9, 3.0);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(w.verdict.empty(), w.verdict);
}

TEST_CASE("separate: the oven stays on its squares as the dish is put into it and taken out (Stage 1863)") {
	// main's walk (run 53114484005): steps 13 and 14, by 78.1: the oven on its own squares in one frame and across the bench
	// under the dish in the next, and back. copper_cycle's steps 20 and 21 and yield's 21 and 22 are the same. Walked from step 13's first
	// frame, the dish just let go, for a tenth of a second of the lab's (the
	// frame it jumped in and two more); and step 14, the dish taken out
	for (const int step : { 13, 14 }) {
		CAPTURE(step);
		const sm1::Walked w = sm1::walked("data/benches/separate.json", "data/tutorials/separate.json", step, 0.0, step + 1, 0.0, step == 13 ? 0.1 : 3.0, false);
		CHECK(w.report.shown > 0);
		CHECK(w.report.unresolved == 0);
		CHECK(w.failure.empty());
		CHECK_MESSAGE(w.verdict.empty(), w.verdict);
	}
}

TEST_CASE("henry: a syringe's plunger goes out on its gas through each of the lab's steps, not at their ends at once (Stage 1892)") {
	// main's walk (run 53114484005): its gas, over its own pressure, flings it out by 35 px in the lab's first step and more in the
	// next two, each at once, by 10.5. effusion's step 8 and syringes' 3 and 4 were the same
	const sm1::Walked w = sm1::walked("data/benches/henry.json", "data/tutorials/henry.json", 2, 0.0, 2, 1.0e9, 0.05, false);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(w.verdict.empty(), w.verdict);
}

TEST_CASE("solution_heat: two beakers stirred up at ten times the clock: their vortices deepen smoothly (Stage 1906)") {
	// main's walks since Stage 1738: 0.228, 0.370 and 2.270 s of the lab's clock, by 9.3, 58.5 and 12.8: each a step of the lab
	const sm1::Walked w = sm1::walked("data/benches/solution_heat.json", "data/tutorials/solution_heat.json", 10, 0.0, 12, 2.5);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(w.verdict.empty(), w.verdict);
}

TEST_CASE("yield: the powder tipped out of the beaker goes as it lay, though a trace of salt dries out where it was (Stage 1906)") {
	// main's walks since Stage 1746: 175.338 s, by 73.3 over 3 tiles: the heap of copper oxide on its way out of the beaker lost
	// its lay for a small pile, and then all but went, as the last film's copper sulfate came out of it (under a ten-thousandth of a mL)
	const sm1::Walked w = sm1::walked("data/benches/yield.json", "data/tutorials/yield.json", 14, 0.0, 15, 175.6);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(w.verdict.empty(), w.verdict);
}

TEST_CASE("vacuum: a flask brought to the boil at 60 times the clock: its bubbles rise to its surface smoothly (Stage 1933)") {
	// every walk of main's since 12-27: 1.826 s into the play, 109.537 s of the lab's, by 12.9 over 12 tiles: a step of the lab, half a
	// second of it, in which the bubbles that had ended halfway up reached the water's surface
	const sm1::Walked w = sm1::walked("data/benches/vacuum.json", "data/tutorials/vacuum.json", 4, 0.0, 4, 115.0);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(w.verdict.empty(), w.verdict);
}

TEST_CASE("nernst: a salt bridge laid across another, before the blue, runs out from one beaker to the other, and back as it is taken off (Stage 1933)") {
	// main's walks, nernst step 11, 20.9 s into the play: the whole bridge there in one frame, by 24.2 over 20 tiles
	// (as there: before a blue beaker with its rod, and across another bridge, which goes to a layer nearer the eye: 31.1 over 9)
	const sm1::Walked w = sm1::walked("data/benches/nernst.json", "native/tests/data/bridge_laid_1933.json", 2, 0.0, 3, 1.0e9);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK_MESSAGE(w.failure.empty(), w.failure);
	CHECK_MESSAGE(w.verdict.empty(), w.verdict);
}

TEST_CASE("hydrate, heating_curve: what still falls as its vessel is set down stays before the glass it falls into (Stage 1897)") {
	// main's walk (run 53114484005): hydrate's step 4 by 61.6 (the blue salt's stream, behind the beaker's marks at once as its jar
	// stood) and heating_curve's step 4 by 10.5 (an ice cube behind the foam cup's wall)
	for (const char *id : { "hydrate", "heating_curve" }) {
		CAPTURE(id);
		const std::string file = std::string(id) + ".json";
		const sm1::Walked w = sm1::walked("data/benches/" + file, "data/tutorials/" + file, 4, 0.0, 4, 1.0e9, 0.02, false);
		CHECK(w.report.shown > 0);
		CHECK(w.report.unresolved == 0);
		CHECK(w.failure.empty());
		CHECK_MESSAGE(w.verdict.empty(), w.verdict);
	}
}
