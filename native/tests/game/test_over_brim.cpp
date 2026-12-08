// Over the brim in the lab (GAME_SPEC §11 Over the brim; Stage 264): a vessel filled past its brim holds what its
// tension holds over it; the rest runs down its outside as a rivulet, onto the bench (the tray), into the bath it
// stands in, or, held up, off its foot to the bench; every quantum held to account all the way.
#include "chem/world.hpp"
#include "lab/drops.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/surface.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::unique_ptr<lab::Ui> open(const char *bench) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + bench);
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	auto ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	return ui;
}

void must(lab::Ui &ui, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(ui.lab().command(command, why), command << ": " << why);
}

lab::ItemView item(const lab::Lab &lab, const std::string &id) {
	for (const lab::ItemView &v : lab.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return lab::ItemView{};
}

// what a 50 mL beaker holds to its brim, and what water holds over it, mL
double dish_capacity() {
	const lab::glass::Vessel *g = lab::glass::find("beaker", 50.0);
	REQUIRE(g != nullptr);
	return g->capacity();
}
double dish_hold() {
	const lab::glass::Vessel *g = lab::glass::find("beaker", 50.0);
	lab::surface::Liquid water;
	water.length = 100.0 * std::sqrt(0.0728 / (998.2 * 9.80665));
	return lab::surface::brim(water, g->outside.back().b.r).volume;
}

double water_everywhere(const lab::Lab &lab) {
	double ml = 0.0;
	for (const lab::ItemView &v : lab.view().items) {
		ml += v.liquid_ml;
	}
	return ml;
}

} // namespace

TEST_CASE("over the brim: a dish filled past its brim holds its tension's bulge over it, and the rest runs down its outside onto the bench (Stage 264)") {
	auto ui = open("data/benches/specific_heat.json");
	ui->frame(1.0 / 60.0);
	const double before = item(ui->lab(), "tray").liquid_ml;
	must(*ui, R"({"do": "pour", "from": "cold", "to": "dish", "ml": 100})");
	const double cap = dish_capacity(), hold = dish_hold();
	const double just = item(ui->lab(), "dish").condensed_ml;
	MESSAGE("a 50 mL beaker: " << cap << " mL to its brim, " << hold << " mL more over it; after the pour it holds " << just << " mL");
	CHECK(just > cap + 0.9 * hold);
	CHECK(just <= cap + hold * 1.001 + 0.01);
	for (int f = 0; f < 60 * 10; ++f) {
		ui->frame(1.0 / 60.0);
	}
	// (its fill counts its glass, which is in its cell: 30 g, 11 mL; its water alone is what was poured less the tray's)
	const double tray = item(ui->lab(), "tray").liquid_ml - before, dish = item(ui->lab(), "dish").liquid_ml;
	MESSAGE("ten seconds on: the dish " << dish << " mL of water, the tray " << tray << " mL more");
	CHECK(item(ui->lab(), "dish").condensed_ml == doctest::Approx(just).epsilon(1e-3));
	CHECK(tray + dish == doctest::Approx(100.0).epsilon(2e-3)); // (its water's volume at the tray's temperature and the dish's)
}

TEST_CASE("over the brim: a dish stood in a bath and filled past its brim runs into the bath, none to the bench (Stage 264)") {
	auto ui = open("data/benches/specific_heat.json");
	must(*ui, R"({"do": "stand", "item": "dish", "in": "bath"})");
	ui->frame(1.0 / 60.0);
	const double tray0 = item(ui->lab(), "tray").liquid_ml, bath0 = item(ui->lab(), "bath").liquid_ml;
	must(*ui, R"({"do": "pour", "from": "cold", "to": "dish", "ml": 90})");
	for (int f = 0; f < 60 * 10; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const double dish = item(ui->lab(), "dish").liquid_ml, bath = item(ui->lab(), "bath").liquid_ml - bath0, tray = item(ui->lab(), "tray").liquid_ml - tray0;
	MESSAGE("the dish " << dish << " mL, the bath " << bath << " mL more, the tray " << tray);
	CHECK(item(ui->lab(), "dish").condensed_ml > dish_capacity());
	CHECK(bath > 10.0);
	CHECK(tray == doctest::Approx(0.0));
	CHECK(dish + bath == doctest::Approx(90.0).epsilon(2e-3));
}

TEST_CASE("over the brim: a dish held up over a burner and filled past its brim lets it go from its foot, to the bench, all of it in time (Stage 264)") {
	auto ui = open("data/benches/specific_heat.json");
	must(*ui, R"({"do": "heat", "burner": "burner", "vessel": "dish"})");
	ui->frame(1.0 / 60.0);
	const double tray0 = item(ui->lab(), "tray").liquid_ml, all0 = water_everywhere(ui->lab());
	must(*ui, R"({"do": "pour", "from": "cold", "to": "dish", "ml": 80})");
	// (drawn: what leaves its foot falls from it, a stream or drops)
	int streams = 0, drops = 0;
	for (int f = 0; f < 60 * 10; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::OpticsScene scene = ui->optics();
		streams += lab::optics_body(scene, "dish~footstream0") >= 0 ? 1 : 0;
		drops += lab::optics_body(scene, "dish~footdrop1") >= 0 ? 1 : 0;
	}
	const double dish = item(ui->lab(), "dish").liquid_ml, tray = item(ui->lab(), "tray").liquid_ml - tray0;
	MESSAGE("held up: the dish " << dish << " mL, the tray " << tray << " mL more; a stream from its foot drawn " << streams << " frames, a drop " << drops);
	CHECK(streams + drops > 10);
	CHECK(tray > 10.0);
	CHECK(dish + tray == doctest::Approx(80.0).epsilon(2e-3));
	CHECK(water_everywhere(ui->lab()) == doctest::Approx(all0).epsilon(2e-3));
}

namespace {

struct Box {
	int body = -1;
	float x = 0, y = 0, w = 0, h = 0;
	float foot() const { return y + h; }
};

Box box(const lab::OpticsScene &scene, const std::string &id) {
	namespace L = lab::optics_layout;
	Box out;
	out.body = lab::optics_body(scene, id);
	if (out.body >= 0) {
		const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + out.body * L::BODY_VECS + L::RECT) * 4];
		out.x = rect[0];
		out.y = rect[1];
		out.w = rect[2];
		out.h = rect[3];
	}
	return out;
}

} // namespace

TEST_CASE("over the brim: what runs down a dish's outside as a hand pours past its brim is drawn as it runs, on its right, from its brim down to the bench: its front goes down a little each frame and never back; the pour stopped, its top runs down after it, and it is gone when the last of it has run off (Stage 264)") {
	auto ui = open("data/benches/specific_heat.json");
	must(*ui, R"({"do": "pour", "from": "cold", "to": "dish", "ml": 55})");
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const Box dish = box(ui->optics(), "dish");
	REQUIRE(dish.body >= 0);
	must(*ui, R"({"do": "hold", "item": "cold", "over": "dish"})");
	must(*ui, R"({"do": "pour", "from": "cold", "rate": 0.86})");
	// the longest stretch drawn (what the dish's water's warming lets over, a few nanolitres a step, is a dot)
	const auto longest = [&]() {
		Box out;
		for (int k = 0; k < 4; ++k) {
			const Box b = box(ui->optics(), "dish~coat" + std::to_string(k));
			out = b.body >= 0 && b.h > out.h ? b : out;
		}
		return out;
	};
	float front = -1.0f, top = -1.0f, most_front = 0.0f, most_top = 0.0f, widest = 0.0f;
	int drawn = 0, within = 0;
	std::vector<float> steps;
	for (int f = 0; f < 60 * 16; ++f) {
		const bool pouring = f < 60 * 6;
		if (f == 60 * 6) {
			must(*ui, R"({"do": "unpour", "item": "cold"})");
		}
		ui->frame(1.0 / 60.0);
		const Box coat = longest();
		if (coat.body < 0 || coat.h < 1.0f) {
			continue;
		}
		++drawn;
		// on the dish's right, along its outside: from under its surface (one body with its liquid, as a lip's stream is,
		// the user 2026-12-07), over its brim, down to its foot, no wider out than itself
		CHECK(coat.x > dish.x + 0.2f * dish.w);
		CHECK(coat.x + coat.w > dish.x + dish.w - 2.0f);
		CHECK(coat.x + coat.w < dish.x + 1.3f * dish.w);
		CHECK(coat.y >= dish.y - 0.25f * dish.h);
		CHECK(coat.foot() <= dish.foot() + 2.0f);
		widest = std::max(widest, coat.w);
		within += coat.x < dish.x + 0.8f * dish.w ? 1 : 0;
		if (pouring) {
			if (front >= 0.0f) {
				CHECK_MESSAGE(coat.foot() >= front - 0.5f, "frame " << f << ": its front went back up, " << front << " to " << coat.foot());
				most_front = std::max(most_front, coat.foot() - front);
				// (down the straight of its wall, at one speed: no faster as it goes, as a fall would be)
				if (front > dish.y + 0.25f * dish.h && coat.foot() < dish.foot() - 0.15f * dish.h) {
					steps.push_back(coat.foot() - front);
				}
			}
			front = coat.foot();
		} else if (f >= 60 * 6 + 30 && coat.h > 0.1f * dish.h) {
			// (the pour's, once what was in the air of its stream as it stopped has landed and run over too; what the dish's
			// water lets over as it warms after, a few nanolitres a step, creeps down at its own pace from the brim, as thin
			// as anything is drawn)
			if (top >= 0.0f) {
				CHECK_MESSAGE(coat.y >= top - 0.5f, "frame " << f << ": its top went back up, " << top << " to " << coat.y);
				most_top = std::max(most_top, coat.y - top);
			}
			top = coat.y;
		}
	}
	MESSAGE("the dish " << dish.w << " by " << dish.h << " px; its rivulet drawn " << drawn << " frames, at most " << widest << " px wide; its front's most in a frame " << most_front << " px, its top's " << most_top);
	std::ostringstream said;
	for (const float s : steps) {
		said << " " << s;
	}
	MESSAGE("its front's steps down the straight of its wall, px a frame:" << said.str() << "; drawn from within its brim " << within << " frames");
	CHECK(drawn > 60);
	CHECK(within > 0.5 * drawn);
	REQUIRE(steps.size() >= 2);
	CHECK(*std::max_element(steps.begin(), steps.end()) < 1.25f * *std::min_element(steps.begin(), steps.end()) + 0.05f);
	CHECK(front > dish.foot() - 3.0f); // (it came down to the bench)
	CHECK(most_front < 0.25f * dish.h);
	CHECK(most_top < 0.25f * dish.h);
	const Box last = longest();
	CHECK_MESSAGE((last.body < 0 || last.h < 0.1f * dish.h), "ten seconds after the pour, a stretch " << last.h << " px long");
}

TEST_CASE("over the brim: a lab saved with liquid on a wall loads and goes on as it would (Stage 264)") {
	auto ui = open("data/benches/specific_heat.json");
	must(*ui, R"({"do": "heat", "burner": "burner", "vessel": "dish"})");
	must(*ui, R"({"do": "pour", "from": "cold", "to": "dish", "ml": 80})");
	ui->frame(1.0 / 60.0);
	std::string why;
	const std::string saved = ui->lab().save();
	auto other = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(other != nullptr, why);
	CHECK(other->digest() == ui->lab().digest());
	for (int f = 0; f < 120; ++f) {
		REQUIRE(ui->lab().run(chem::STEP_TICKS, why));
		REQUIRE(other->run(chem::STEP_TICKS, why));
	}
	CHECK(other->digest() == ui->lab().digest());
}

// (the user's look: a pour by hand, the bottle carried over the dish and held there; its stream flickered, a gap opening
// under it for the frames a lab's step runs ahead of the frame, and its rivulet stalled and began again at the brim, its
// coat's account of what was on the wall its mean's, not its own)
TEST_CASE("over the brim: poured by hand past a dish's brim, the hand's stream reaches the dish every frame, without a jump, and its rivulet runs from the brim to the bench every frame it pours over (Stage 264)") {
	auto ui = open("data/benches/specific_heat.json");
	must(*ui, R"({"do": "pour", "from": "cold", "to": "dish", "ml": 55})");
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const Box dish = box(ui->optics(), "dish");
	REQUIRE(dish.body >= 0);
	float x = 0, y = 0, tx = 0, ty = 0;
	REQUIRE(ui->locate("item:cold", x, y));
	REQUIRE(ui->locate("item:dish", tx, ty));
	ui->pointer(x, y, true); // picked up, carried over the dish at a hand's pace
	ui->pointer(x, y, false);
	for (int k = 1; k <= 20; ++k) {
		ui->pointer(x + (tx - x) * static_cast<float>(k) / 20.0f, y + (ty - y) * static_cast<float>(k) / 20.0f, false);
		ui->frame(1.0 / 60.0);
	}
	ui->pointer(tx, ty, true); // held over it: pouring by hand
	float foot = -1.0f, most_foot = 0.0f, top = -1.0f, most_top = 0.0f;
	int ran = 0;
	for (int f = 0; f < 300; ++f) {
		ui->frame(1.0 / 60.0);
		const Box s = box(ui->optics(), "cold~stream");
		if (f >= 40) { // (its first bit landed)
			REQUIRE_MESSAGE(s.body >= 0, "frame " << f << ": no stream");
			if (foot >= 0.0f) {
				most_foot = std::max(most_foot, std::fabs(s.foot() - foot));
			}
			foot = s.foot();
		}
		Box coat;
		for (int k = 0; k < 4; ++k) {
			const Box b = box(ui->optics(), "dish~coat" + std::to_string(k));
			coat = b.body >= 0 && b.h > coat.h ? b : coat;
		}
		if (top < 0.0f && coat.body >= 0 && coat.foot() >= dish.foot() - 3.0f) {
			top = coat.y; // (it has run down to the bench)
		} else if (top >= 0.0f) {
			++ran;
			CHECK_MESSAGE(coat.body >= 0, "frame " << f << ": no rivulet");
			CHECK_MESSAGE(coat.foot() >= dish.foot() - 3.0f, "frame " << f << ": its front off the bench, at " << coat.foot());
			most_top = std::max(most_top, std::fabs(coat.y - top));
		}
	}
	MESSAGE("the stream's foot moved " << most_foot << " px at most in a frame; the rivulet ran " << ran << " frames, its top " << most_top << " px from the brim's at most; the stream's foot at " << foot << ", the dish's brim at " << dish.y);
	CHECK(most_foot < 3.0f);
	// (the user's look: a stream into a full vessel stopped short of it; it reaches its surface, at its brim)
	CHECK(std::fabs(foot - dish.y) < 2.0f);
	CHECK(ran > 200);
	// (its top: where it comes over the brim, as high over it as it is thick, so a little higher as the hand's rate grows;
	// never begun again down the wall)
	CHECK(most_top < 0.1f * dish.h);
}

// (the user, 2026-12-07: "beading into droplets when the flow is low enough") A full dish dripped into: what comes over
// its brim slower than its drops become a stream gathers on its brim's outer edge and leaves it a drop at a time, each
// a bead down its outside at one speed, the next gathering as it goes; every drop of it to the bench
TEST_CASE("over the brim: a full dish dripped into lets what comes over go a drop at a time, each a bead down its outside at one speed, drawn as it goes and as it gathers on the brim (Stage 264)") {
	auto ui = open("data/benches/specific_heat.json");
	must(*ui, R"({"do": "pour", "from": "cold", "to": "dish", "ml": 72})");
	for (int f = 0; f < 600; ++f) {
		ui->frame(1.0 / 60.0);
	}
	must(*ui, R"({"do": "hold", "item": "cold", "over": "dish"})");
	// (tipped until it drips, and no further)
	double rate = 0.6;
	for (; rate < 1.0; rate += 0.001) {
		must(*ui, R"({"do": "pour", "from": "cold", "rate": )" + std::to_string(rate) + "}");
		ui->frame(1.0 / 60.0);
		const lab::ItemView c = item(ui->lab(), "cold");
		if (c.drips_ml_s > 0.0 || c.pours_ml_s > 0.0) {
			break;
		}
	}
	REQUIRE(item(ui->lab(), "cold").drips_ml_s > 0.0);
	// water's drop at a brim (its rim the liquid's own length's)
	lab::drops::Liquid water;
	water.tension = 0.0728;
	water.density = 998.2;
	water.viscosity = 1.0e-3;
	const double neck = 100.0 * std::sqrt(water.tension / (water.density * 9.80665));
	const double drop = lab::drops::drop_cm3(water, lab::drops::rim_cm(water, neck));
	const double tray0 = item(ui->lab(), "tray").liquid_ml;
	int beads = 0, drawn_beads = 0, drawn_hangs = 0;
	double falls = -1.0, most_hang = 0.0, poured = 0.0;
	const double cold0 = item(ui->lab(), "cold").liquid_ml;
	for (int f = 0; f < 60 * 8; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::ItemView d = item(ui->lab(), "dish");
		for (const lab::ItemView::Coat &q : d.coat) {
			if (!q.drop) {
				// (what the pour that filled it let over, and the trickles of its warming: lengths as before)
				continue;
			}
			++beads;
			// a whole number of drops, mostly one; each at the one speed of its regime
			const double n = q.ml / drop;
			CHECK(std::fabs(n - std::round(n)) < 0.02);
			CHECK(n >= 0.98);
			if (falls < 0.0) {
				falls = q.falls_s;
			}
			CHECK(q.falls_s == doctest::Approx(falls).epsilon(1e-6));
		}
		most_hang = std::max(most_hang, d.coat_hangs_ml);
		const lab::OpticsScene scene = ui->optics();
		drawn_beads += lab::optics_body(scene, "dish~bead0") >= 0 ? 1 : 0;
		drawn_hangs += lab::optics_body(scene, "dish~hangs") >= 0 ? 1 : 0;
	}
	poured = cold0 - item(ui->lab(), "cold").liquid_ml;
	const double tray = item(ui->lab(), "tray").liquid_ml - tray0;
	MESSAGE("water's drop at a brim " << drop << " mL; dripped " << poured << " mL in 8 s, the tray " << tray << " mL more; beads seen " << beads << " (frames x beads), each down the wall in " << falls << " s; drawn on " << drawn_beads << " frames, hanging drawn on " << drawn_hangs << ", the most hanging " << most_hang << " mL");
	CHECK(poured > 1.0);
	CHECK(beads > 10);
	CHECK(drawn_beads > 10);
	CHECK(drawn_hangs > 60 * 4);
	CHECK(most_hang < drop * 1.001);
	CHECK(falls > 0.0);
	// (every drop over, gone down the wall in time: the tray has what was dripped, but a drop gathering and the beads on
	// the wall)
	CHECK(tray == doctest::Approx(poured).epsilon(0.05));
}

// (the user's look, 2026-12-08: "Rivulets sometimes flicker") A hand let go over a full dish: its pour slows to drips, and
// each length that comes over is drawn joined to its surface while it comes; when it has stopped, its top runs on from
// there over the brim and down after the rest, a little a frame, as its front does: never, in one frame, from the brim
// to far down its wall
TEST_CASE("over the brim: what comes over as a hand's pour slows to drips is drawn joined to the surface while it comes, and its top, once it has stopped, runs down from the brim as its front does, never jumping down the wall (Stage 264)") {
	auto ui = open("data/benches/specific_heat.json");
	must(*ui, R"({"do": "pour", "from": "cold", "to": "dish", "ml": 55})");
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const Box dish = box(ui->optics(), "dish");
	float x = 0, y = 0, tx = 0, ty = 0;
	REQUIRE(ui->locate("item:cold", x, y));
	REQUIRE(ui->locate("item:dish", tx, ty));
	ui->pointer(x, y, true);
	ui->pointer(x, y, false);
	for (int k = 1; k <= 20; ++k) {
		ui->pointer(x + (tx - x) * static_cast<float>(k) / 20.0f, y + (ty - y) * static_cast<float>(k) / 20.0f, false);
		ui->frame(1.0 / 60.0);
	}
	ui->pointer(tx, ty, true);
	std::vector<Box> was;
	float most_front = 0.0f, most_top = 0.0f;
	int detached = 0;
	for (int f = 0; f < 420; ++f) {
		if (f == 300) {
			ui->pointer(tx, ty, false); // (let go: its pour slows to drips, then stops)
		}
		ui->frame(1.0 / 60.0);
		std::vector<Box> now;
		for (int k = 0; k < 4; ++k) {
			const Box b = box(ui->optics(), "dish~coat" + std::to_string(k));
			if (b.body >= 0 && b.h >= 1.0f) {
				now.push_back(b);
			}
		}
		for (const Box &b : now) {
			// (the stretch it was a frame before: the nearest above it)
			float step_top = 1e9f, step_front = 1e9f;
			for (const Box &a : was) {
				if (a.y <= b.y + 0.5f) {
					step_top = std::min(step_top, b.y - a.y);
				}
				if (a.foot() <= b.foot() + 0.5f) {
					step_front = std::min(step_front, b.foot() - a.foot());
				}
			}
			if (f < 300 && step_front < 1e8f && b.foot() < dish.foot() - 3.0f) {
				most_front = std::max(most_front, step_front);
			}
			if (f > 300 && b.y > dish.y + 3.0f && step_top < 1e8f) {
				++detached;
				most_top = std::max(most_top, step_top);
			}
		}
		was = now;
	}
	MESSAGE("the dish " << dish.h << " px tall; a front's most down a frame as it poured " << most_front << " px; a top's once it stopped " << most_top << " px, over " << detached << " stretches' frames");
	CHECK(detached > 5);
	// (a top runs over its brim and down at its run's speed, twice that while it is over the brim: a frame's going at most,
	// as a front's down the wall; it was drawn from the brim to far down in one frame, 32 to 37 px, before)
	REQUIRE(most_front > 0.0f);
	CHECK(most_top < 2.2f * most_front);
}
