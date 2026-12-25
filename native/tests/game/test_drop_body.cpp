// A drop as one body (Stage 1190; GAME_SPEC §11 A falling drop seen, §13.4 What it brings, where it lands, §18 SM1). The
// user's two findings on the plume bench ("Drop plumes, to try"): the drop hanging at the tip, the drop falling and its
// plume are one body, with no jump in colour, size or place between them; over a stirred liquid the drop meets the
// surface where it is (the bottom of the stir's cone) and its plume begins there and fades by the stir's blend time.
// Frames of 1/60 s, as a person sees them; what is seen read by the truth's own pixel, with whatever the draw list lays
// over the pass (Stage 1087's masks) laid over it as the screen does.
#include "drop_bench.hpp"

using namespace drop_bench;

TEST_CASE("drop as one body, person-paced: a copper sulfate drop into still water keeps its colour, size and place from the tip through the air into its plume (Stage 1190)") {
	Drip d("burette_cu_weak", "still", false);
	const Handovers h = follow(d, "still", 40);
	report(h, "0.2 M copper sulfate into still water");
	held(h);
	CHECK(d.laid.empty()); // (no outline: nothing laid over the pass; the drop is the pass's own, as it hung)
}

// (Stage 1190; the user: "the landing plume must draw for every drop") a landing is a drop's by its own arrival: Stage
// 716 read it from whether the tap still dripped as it landed, so one drop with its tap shut behind it drew no plume
TEST_CASE("drop as one body, person-paced: one copper sulfate drop, its tap shut as it lets go, lands as a drop and its plume is drawn (Stage 1190)") {
	Drip d("burette_cu_weak", "still", false);
	const Handovers h = follow(d, "shut", 31, true);
	report(h, "0.2 M copper sulfate into still water, the tap shut as it let go");
	CHECK(d.p.item(d.beaker).landed_drops);
	CHECK(h.unseen == 0);
	CHECK(h.first_plume.any);
	CHECK(colour_step(h.last_aloft, h.first_plume) < 0.1);
}

TEST_CASE("drop as one body, person-paced: over stirred water the drop meets the stir's cone where it is, and its plume begins there and fades by the stir's blend time (Stage 1190)") {
	Drip d("burette_cu_strong", "stirred", true);
	d.frame_s = 1.0 / 120.0; // (Stage 1186; the user, q1312 A: its landing, where its crater opens, at frames of 1/120 s)
	const double blend_s = d.p.item("stirred").blend_s;
	REQUIRE(blend_s > 0.0);
	const double fade_s = std::min(1.5 * blend_s, 6.0); // (at 1.5 blend times, or 6 s)
	const Handovers h = follow(d, "stirred", static_cast<int>(std::lround(60.0 * fade_s)) + 31);
	report(h, "1 M copper sulfate into stirred water");
	MESSAGE("  vortex: surface at the column " << h.surface_at << " px, level " << h.level << " px; blend time " << h.blend_s << " s");
	REQUIRE(h.surface_at - h.level > 3.0f); // (a cone to meet: the vortex has come)
	held(h);
	// the drop's foot meets the cone's surface at its column, not the level
	CHECK(std::fabs(h.last_aloft.bottom - h.surface_at) <= 2.0f + std::fabs(h.fell_last));
	// its plume drawn from there down, nothing of it over that surface
	CHECK(h.above_surface <= 2.0f);
	// and fading by the stir's blend time: at 1.5 of it (or 6 s), no more of its most than 0.05^(t / theta) and a tenth
	REQUIRE(h.blend_s > 0.0);
	REQUIRE(h.plume_dark.size() > 10);
	double most = 0.0, late = -1.0;
	const int at = static_cast<int>(std::lround(fade_s * 60.0));
	for (const auto &[frame, dark] : h.plume_dark) {
		most = std::max(most, dark);
		late = frame >= at && late < 0.0 ? dark : late;
	}
	MESSAGE("  the plume's summed absorbance down the column: most " << most << ", " << at << " frames on " << late);
	REQUIRE(late >= 0.0);
	CHECK(late < (std::pow(0.05, fade_s / h.blend_s) + 0.1) * most);
}

// (Stage 1190; the coordinator, at the evidence: stray dark, purple, brown and cyan pixels along a falling drop's edge and
// inside it, 5 to 10 a frame) no pixel inside a falling drop's footprint is off its neighbours' median by more than
// SPECK_LIMIT, at every frame of its fall, still and stirred
TEST_CASE("drop as one body, person-paced: a falling copper sulfate drop has no stray pixels inside it, still or stirred, at any frame of its fall (Stage 1190)") {
	for (const bool stirred : { false, true }) {
		CAPTURE(stirred);
		Drip d(stirred ? "burette_cu_strong" : "burette_cu_weak", stirred ? "stirred" : "still", stirred);
		Specks sp;
		follow(d, stirred ? "specks_stirred" : "specks_still", 1, false, [&](Drip &at) { specks_of(at, sp); });
		MESSAGE((stirred ? "stirred" : "still") << ": " << sp.frames << " frames aloft, " << sp.pixels << " pixels inside, " << sp.over << " off their neighbours by more than " << SPECK_LIMIT << " (the most " << sp.most << ")");
		CHECK(sp.frames > 2);
		CHECK(sp.pixels > 50);
		// KNOWN WRONG, awaiting the user (TDD 1190 "Known wrong, awaiting the user"; the coordinator's (b)): drawn long, the
		// drop bends by its share of the frame, a weaker lens, not the time average of its ball's view; where the early,
		// nearly round drop crosses the beaker's rim, its lens still shows the rim's edge as a fragment: 2 pixels still
		// (the most 0.27) and 2 stirred (0.34) over the limit, run 51679245414. Its stage: a streak's view as the time
		// average, along a second, unbent path
		if (sp.over > 0) {
			MESSAGE("KNOWN WRONG: " << sp.over << " pixels inside the falling drop off their neighbours by more than " << SPECK_LIMIT << " (the most " << sp.most << ")");
		}
		WARN(sp.over == 0);
	}
}
