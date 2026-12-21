// Liquids frozen in a cold bath on the bench (GAME_SPEC §8 "A substance's phases"; Stage 532,
// docs/TDD_532_PHASE_SIBLINGS.md): the whole of a tube's freezing under the room's damp air, every invariant at every
// step, and what its last films of melt and dew ask of the column and of the steps.
#include "lab/lab.hpp"
#include "lab/colour.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"
#include "sparse.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>

namespace {

using nlohmann::json;

void ok(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
const lab::ItemView &item(const lab::LabView &v, const std::string &id) {
	for (const lab::ItemView &x : v.items) {
		if (x.id == id) {
			return x;
		}
	}
	FAIL("no item " << id);
	return v.items.front();
}
double grams(const lab::ItemView &v, const std::string &species) {
	double g = 0.0;
	for (const lab::SubstanceView &s : v.contents) {
		g += s.species == species ? s.g : 0.0;
	}
	return g;
}

// 110 g of crushed ice with 40 g of salt, and a test tube of 8 g of a liquid in it
std::string bench_of(const std::string &liquid) {
	const json tube = { { "id", "tube" }, { "kind", "vessel" }, { "glassware", "test_tube" }, { "volume_ml", 18 }, { "wall", "glass" }, { "wall_g", 25 }, { "at", { 33, 23 } },
		{ "contents", { { liquid, { { "g", 8 } } } } } };
	const json bath = { { "id", "bath" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 80 }, { "celsius", 0 }, { "at", { 26, 22 } },
		{ "contents", { { "ice", { { "g", 110 }, { "particles", 2000 } } }, { "water", { { "g", 15 } } } } } };
	const json salt = { { "id", "salt" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 50 }, { "wall", "glass" }, { "wall_g", 40 }, { "at", { 22, 23 } },
		{ "contents", { { "sodium_chloride", { { "g", 40 }, { "particles", 1000000 } } } } } };
	const json bench = { { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } }, { "items", { bath, salt, tube } } };
	return bench.dump();
}
void into_the_bath(lab::Lab &l) {
	ok(l, { { "do", "tip" }, { "from", "salt" }, { "to", "bath" }, { "species", "sodium_chloride" }, { "all", true } });
	ok(l, { { "do", "stir" }, { "vessel", "bath" }, { "on", true } });
	ok(l, { { "do", "wait" }, { "seconds", 60 } });
	ok(l, { { "do", "stand" }, { "item", "tube" }, { "in", "bath" } });
}

std::unique_ptr<lab::Lab> in_a_freezing_bath(const std::string &liquid) {
	std::string why;
	auto l = lab::Lab::open(bench_of(liquid), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	into_the_bath(*l);
	return l;
}

} // namespace

TEST_CASE("freezing: a tube of cyclohexane in ice and salt freezes solid, its last films of melt and dew no layers of their own (Stage 532)") {
	// (the bench's own invariants, at every step: a failed one refuses the command after it)
	const auto l = in_a_freezing_bath("cyclohexane");
	const int64_t from = l->view().step;
	double plateau = 0.0; // s within half a kelvin of its melting point, some of it solid
	size_t layers = 0;
	for (int k = 0; k < 24; ++k) {
		ok(*l, { { "do", "wait" }, { "seconds", 20 } });
		const lab::LabView v = l->view();
		const lab::ItemView &t = item(v, "tube");
		plateau += grams(t, "solid_cyclohexane") > 0.1 && std::abs(t.celsius - 6.67) < 0.5 ? 20.0 : 0.0;
		layers = std::max(layers, t.layers.size());
	}
	const lab::LabView v = l->view();
	const lab::ItemView &t = item(v, "tube");
	MESSAGE("after 480 s: " << grams(t, "solid_cyclohexane") << " g solid, " << grams(t, "cyclohexane") << " g liquid at " << t.celsius << " C; " << plateau << " s at its melting point; "
							<< (v.step - from) << " steps, " << layers << " layers at most");
	CHECK(grams(t, "solid_cyclohexane") > 7.9);
	CHECK(grams(t, "cyclohexane") < 0.01);
	CHECK(t.celsius < 0.0);
	CHECK(plateau >= 20.0);
	// what its last films cost: 24,000 steps with their two liquids in one sum and a layer of every quantum (1,600 before
	// it froze at all)
	CHECK(v.step - from < 4000);
	CHECK(layers <= 8);
}

TEST_CASE("freezing: what freezes fills the pores it froze in: a tube frozen through stands as tall as its solid, level and one piece, with no jump on the way (Stage 554)") {
	for (const std::string &liquid : { std::string("cyclohexane"), std::string("water") }) {
		const std::string solid = liquid == "water" ? "ice" : "solid_cyclohexane";
		CAPTURE(liquid);
		const auto l = in_a_freezing_bath(liquid);
		double was = 0.0, most = 0.0, share = 0.0, highest = 0.0, lowest = 1.0;
		bool first = true;
		for (int k = 0; k < (liquid == "water" ? 1200 : 480); ++k) {
			ok(*l, { { "do", "wait" }, { "seconds", 1 } });
			const lab::LabView v = l->view();
			const lab::ItemView &t = item(v, "tube");
			const double bed = t.solid_ml / t.bed_share;
			if (!first && share > 0.5) { // (the first of a supercooled water's ice comes at once)
				most = std::max(most, std::abs(bed - was) / t.condensed_ml);
			}
			highest = std::max(highest, t.condensed_ml);
			if (share > 0.5) {
				lowest = std::min(lowest, t.bed_share - share); // (it fills)
			}
			first = false;
			was = bed;
			CHECK((!t.block || t.off_ml == 0.0)); // (held by its glass, whatever its liquid bears)
			share = t.bed_share;
			if (k % 60 == 0) {
				MESSAGE(liquid << " " << k << " s: " << t.solid_ml << " mL solid of " << t.condensed_ml << ", share " << t.bed_share << ", bed " << bed << " mL, " << t.celsius << " C, off " << t.off_ml);
			}
		}
		const lab::LabView v = l->view();
		const lab::ItemView &t = item(v, "tube");
		MESSAGE(liquid << ": " << grams(t, solid) << " g solid, bed " << t.solid_ml / t.bed_share << " mL of " << t.condensed_ml << ", the most in a second " << most);
		MESSAGE("its most condensed " << highest << " mL, its share's least step " << lowest);
		CHECK(t.bed_share > 0.95); // (cyclohexane shrinks by a twentieth as it freezes: the gaps that leaves stay in it)
		CHECK(lowest > -0.001);
		CHECK(most < 0.1);
		CHECK(t.solid_ml / t.bed_share <= highest * (1.0 + 1e-4)); // (the room's frost on it lies as a heap)
		CHECK(t.block);
		// the crushed ice and the salt tipped on it are a heap still, though some of its water froze on the way
		MESSAGE("the bath's share " << item(v, "bath").bed_share << " with " << item(v, "bath").solid_ml << " mL solid");
		CHECK(item(v, "bath").bed_share < 0.55);
		CHECK_FALSE(item(v, "bath").block);
		CHECK(t.solid_ml / t.bed_share == doctest::Approx(t.condensed_ml).epsilon(0.04));
	}
}

TEST_CASE("freezing: frozen in place it pours nothing, however far it is tipped; saved and loaded it goes on as it would have (Stage 554)") {
	const auto l = in_a_freezing_bath("cyclohexane");
	std::string why;
	// half frozen: saved, and both gone on with
	double share = 0.0;
	for (int k = 0; k < 480 && !(share > 0.55); ++k) {
		ok(*l, { { "do", "wait" }, { "seconds", 1 } });
		share = item(l->view(), "tube").bed_share;
	}
	REQUIRE(share > 0.55);
	const auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(l->digest() == again->digest());
	ok(*l, { { "do", "wait" }, { "seconds", 20 } });
	ok(*again, { { "do", "wait" }, { "seconds", 20 } });
	CHECK(l->digest() == again->digest());
	CHECK(item(again->view(), "tube").bed_share == item(l->view(), "tube").bed_share);
	// frozen through, and held over a beaker at the full tilt
	ok(*l, { { "do", "wait" }, { "seconds", 420 } });
	REQUIRE(item(l->view(), "tube").block);
	const double solid = grams(item(l->view(), "tube"), "solid_cyclohexane");
	ok(*l, { { "do", "place" }, { "item", "tube" }, { "at", { 40, 23 } } });
	ok(*l, { { "do", "hold" }, { "item", "tube" }, { "over", "salt" } });
	ok(*l, { { "do", "pour" }, { "from", "tube" }, { "rate", 1.0 } });
	REQUIRE(l->advance(60 * 3, why));
	CHECK(grams(item(l->view(), "salt"), "solid_cyclohexane") == 0.0);
	CHECK(grams(item(l->view(), "tube"), "solid_cyclohexane") == doctest::Approx(solid).epsilon(0.05)); // (it melts a little, in the room)
	CHECK_FALSE(l->failed());
}

TEST_CASE("freezing: a block tipped turns with its vessel, its top across the tube as it froze, as the 3D truth has it (Stage 554)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench_of("cyclohexane"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	into_the_bath(ui->lab());
	ok(ui->lab(), { { "do", "wait" }, { "seconds", 420 } });
	ok(ui->lab(), { { "do", "place" }, { "item", "tube" }, { "at", { 40, 23 } } });
	ok(ui->lab(), { { "do", "hold" }, { "item", "tube" }, { "over", "salt" } });
	ok(ui->lab(), { { "do", "pour" }, { "from", "tube" }, { "rate", 0.5 } });
	ui->frame(0.0);
	REQUIRE(item(ui->lab().view(), "tube").block);
	const lab::OpticsScene &scene = ui->optics();
	namespace L = lab::optics_layout;
	int tube = -1;
	for (int b = 0; b < static_cast<int>(scene.table[0]); ++b) {
		const double *lie = &scene.lies[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4];
		tube = lie[19] > 1.5 ? b : tube;
	}
	REQUIRE(tube >= 0);
	const double *lie = &scene.lies[static_cast<size_t>(tube) * L::SHAPE_BLOCK * 4];
	CHECK(lie[22] > 1.0); // (cm up the tube)
	const auto seen = [](const double c[3]) {
		return lab::shown(chem::optics::Xyz{ 0.4124564 * c[0] + 0.3575761 * c[1] + 0.1804375 * c[2], 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2], 0.0193339 * c[0] + 0.1191920 * c[1] + 0.9503041 * c[2] });
	};
	// its pixels under its top and over it, by their place up the tube's own frame
	const double cm = scene.table[static_cast<size_t>(L::HEADER_VECS + tube * L::BODY_VECS + L::FORM) * 4 + 1];
	double worst = 0.0, sum = 0.0, under = 0.0, above = 0.0;
	int compared = 0, visible = 0, unders = 0, aboves = 0;
	for (int y = static_cast<int>(lie[9] - lie[11]); y < static_cast<int>(lie[9] + 2.0 * lie[11]); ++y) {
		for (int x = static_cast<int>(lie[4] - 1.2 * lie[11]); x < static_cast<int>(lie[4] + 1.2 * lie[11]); ++x) {
			const double px = x + 0.5 - lie[4], py = y + 0.5 - lie[5];
			const double fx = lie[4] + px * lie[6] + py * lie[7] - (lie[8] + 0.5 * lie[10]), fy = lie[9] + lie[11] - (lie[5] - px * lie[7] + py * lie[6]);
			if (std::abs(fx) > 0.25 * lie[10] || fy * cm < 0.5 || fy > lie[11] * 0.9 || (compared + x + y) % sparse() != 0) {
				continue;
			}
			double shown[3], truth[3];
			lab::optics_truth(scene, x, y, shown);
			lab::optics_area_truth(scene, x, y, 6, truth);
			const double e = lab::eye_difference(seen(shown), seen(truth));
			worst = std::max(worst, e);
			sum += e;
			visible += e > lab::EYE_VISIBLE ? 1 : 0;
			++compared;
			if (fy * cm < lie[22] - 0.2) {
				under += truth[1];
				++unders;
			} else if (fy * cm > lie[22] + 0.2) {
				above += truth[1];
				++aboves;
			}
		}
	}
	MESSAGE(compared << " pixels of the tipped tube: worst " << worst << ", mean " << sum / std::max(compared, 1) << ", " << visible << " visible; light under its top " << under / std::max(unders, 1) << " of " << unders << ", over it " << above / std::max(aboves, 1) << " of " << aboves);
	REQUIRE(compared > 40 / sparse());
	REQUIRE(unders > 0);
	REQUIRE(aboves > 0);
	CHECK(sum / compared < 1.5);
	CHECK(visible <= compared / 50 + 1);
	CHECK(std::abs(under / unders - above / aboves) > 0.02); // (white under it all along the tube, the room through the glass over it)
}

TEST_CASE("freezing: salt water's ice comes to be a block with no jump: where its white stands on the screen, step by step (Stage 554)") {
	json bench = json::parse(bench_of("water"));
	bench["items"][2]["contents"]["sodium_chloride_aq"] = { { "mol", 0.004 } };
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	into_the_bath(ui->lab());
	namespace L = lab::optics_layout;
	// the top of what is white in the tube, cm up its frame: its floating pile's to its surface's rim, its block's
	const auto top_cm = [&](bool over) {
		ui->frame(0.0);
		const lab::OpticsScene &scene = ui->optics();
		double top = 0.0;
		for (int b = 0; b < static_cast<int>(scene.table[0]); ++b) {
			const double *lie = &scene.lies[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4];
			const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4];
			if (rect[3] < 5.0f * rect[2]) {
				continue; // (no tube)
			}
			const bool slab = lie[14] > 0.5 && lie[61] > lie[60];
			top = std::max(top, lie[19] > 0.5 ? lie[22] : slab ? lie[15] + std::max({ lie[L::SURFACE_LIE + 6], lie[L::SURFACE_LIE + 8], 0.0 }) : 0.0);
			for (int s = 0; slab && over && s < L::SLABS_MOST; ++s) { // (Stage 645: what floats stands over its surface, and its heap on it)
				top = std::max(top, lie[L::SLABS_LIE + 2 * s + 1] > lie[L::SLABS_LIE + 2 * s] ? lie[L::SLABS_LIE + 2 * s + 1] : 0.0);
			}
			top = std::max(top, slab && lie[L::RAFT_LIE] > 0.0 ? lie[L::RAFT_LIE + 3] + lie[L::RAFT_LIE] : 0.0);
		}
		return top;
	};
	double was = 0.0, most = 0.0, at_block = 0.0;
	bool block = false;
	for (int k = 0; k < 700; ++k) {
		ok(ui->lab(), { { "do", "wait" }, { "seconds", 1 } });
		const lab::LabView v = ui->lab().view();
		const lab::ItemView &t = item(v, "tube");
		if (!(t.bed_share > 0.55)) {
			continue;
		}
		const double top = top_cm(t.over_ml > 0.0);
		const double moved = was > 0.0 ? std::abs(top - was) : 0.0;
		most = std::max(most, moved);
		at_block = t.block && !block ? moved : at_block;
		block = t.block;
		was = top;
	}
	MESSAGE("its top " << was << " cm; the most it moved in a second " << most << " cm, as it came to be a block " << at_block);
	CHECK(block);
	CHECK(most < 0.02);
}

TEST_CASE("freezing: a block lets go of its glass once its faces melt, and floats up whole, its share kept, with no jump (Stage 661)") {
	// a tube of water frozen through in the bath, then stood in the room: held by its glass until a film of it has melted
	// there, then one free piece, ice in its meltwater: afloat, risen over its rise time
	const auto l = in_a_freezing_bath("water");
	std::string why;
	for (int k = 0; k < 1200; ++k) {
		ok(*l, { { "do", "wait" }, { "seconds", 1 } });
	}
	REQUIRE(item(l->view(), "tube").block);
	ok(*l, { { "do", "place" }, { "item", "tube" }, { "at", { 45, 23 } } });
	lab::ItemView was = item(l->view(), "tube");
	const double share = was.bed_share;
	double first_melt = -1.0, let_go = -1.0, all_off = -1.0, most_step = 0.0;
	std::unique_ptr<lab::Lab> again;
	for (int k = 0; k < 900; ++k) {
		ok(*l, { { "do", "wait" }, { "seconds", 1 } });
		if (again != nullptr) {
			ok(*again, { { "do", "wait" }, { "seconds", 1 } });
		}
		const lab::ItemView t = item(l->view(), "tube");
		CHECK_MESSAGE(lab::check_H4(was, t).empty(), lab::check_H4(was, t));
		if (first_melt < 0.0 && t.solid_ml < was.solid_ml && t.condensed_ml > t.solid_ml) { // (melted: not its frost gone to the air)
			first_melt = k;
		}
		if (first_melt < 0.0) {
			CHECK_FALSE(t.let_go); // (frozen to its glass while nothing of it melts)
			CHECK(t.off_ml == 0.0);
		}
		if (let_go < 0.0 && t.let_go) {
			let_go = k;
			again = lab::Lab::load(l->save(), why); // (saved as it lets go)
			REQUIRE_MESSAGE(again != nullptr, why);
		}
		if (t.solid_ml > 0.0) {
			most_step = std::max(most_step, std::abs(t.off_ml / t.solid_ml - (was.solid_ml > 0.0 ? was.off_ml / was.solid_ml : 0.0)));
		}
		if (all_off < 0.0 && t.let_go && t.off_ml >= 0.999 * t.solid_ml) {
			all_off = k;
		}
		if (t.block) {
			CHECK(t.bed_share == doctest::Approx(share).epsilon(1e-4)); // (one piece: it melts from its faces in, its share as it was)
		}
		was = t;
	}
	MESSAGE("melting from " << first_melt << " s, let go at " << let_go << " s, all afloat at " << all_off << " s; the most a second moved of it off its floor " << most_step
							<< "; at the end " << was.solid_ml << " mL of ice, " << was.off_ml << " off its floor, share " << was.bed_share);
	CHECK(first_melt >= 0.0);
	CHECK(let_go >= first_melt);
	CHECK(let_go - first_melt < 5.0); // (a molecule's film melts at once)
	CHECK(all_off >= let_go);
	CHECK(most_step < 0.25); // (it rises over its rise time, a second at most being a quarter of it)
	CHECK(was.let_go);
	REQUIRE(again != nullptr);
	CHECK(again->digest() == l->digest()); // (saved as it let go, and gone on with: as it would have)
	CHECK_FALSE(l->failed());
}

TEST_CASE("freezing: H4 fires on a block off its floor while held, and on one let go with nothing melted (Stage 661)") {
	lab::ItemView before, after;
	before.id = after.id = "tube";
	before.block = after.block = true;
	before.solid_ml = after.solid_ml = 8.0;
	CHECK(lab::check_H4(before, after).empty());
	after.off_ml = 8.0;
	CHECK(lab::check_H4(before, after).find("held by its glass") != std::string::npos);
	after.let_go = true;
	CHECK(lab::check_H4(before, after).find("nothing of it melted") != std::string::npos);
	after.solid_ml = 7.99;
	CHECK(lab::check_H4(before, after).empty());
	after.block = false;
	CHECK(lab::check_H4(before, after).find("with no block") != std::string::npos);
}
