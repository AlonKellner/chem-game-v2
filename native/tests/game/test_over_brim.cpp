// Over the brim in the lab (GAME_SPEC §11 Over the brim; Stage 264): a vessel filled past its brim holds what its
// tension holds over it; the rest runs down its outside as a rivulet, onto the bench (the tray), into the bath it
// stands in, or, held up, off its foot to the bench; every quantum held to account all the way.
#include "chem/world.hpp"
#include "lab/drops.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/signals.hpp"
#include "lab/surface.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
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

// (Stage 265) what is on the floor: the tray's, and each puddle's
double on_floor(const lab::Lab &lab) {
	const lab::LabView view = lab.view();
	double ml = 0.0;
	for (const lab::ItemView &v : view.items) {
		ml += v.kind == "tray" ? v.liquid_ml : 0.0;
	}
	for (const lab::LabView::PuddleView &p : view.puddles) {
		ml += p.made.liquid_ml;
	}
	return ml;
}

double water_everywhere(const lab::Lab &lab) {
	double ml = 0.0;
	for (const lab::ItemView &v : lab.view().items) {
		ml += v.kind == "tray" ? 0.0 : v.liquid_ml;
	}
	return ml + on_floor(lab);
}

} // namespace

TEST_CASE("over the brim: a dish filled past its brim holds its tension's bulge over it, and the rest runs down its outside onto the bench (Stage 264)") {
	auto ui = open("data/benches/specific_heat.json");
	ui->frame(1.0 / 60.0);
	const double before = on_floor(ui->lab());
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
	const double tray = on_floor(ui->lab()) - before, dish = item(ui->lab(), "dish").liquid_ml;
	MESSAGE("ten seconds on: the dish " << dish << " mL of water, the tray " << tray << " mL more");
	CHECK(item(ui->lab(), "dish").condensed_ml == doctest::Approx(just).epsilon(1e-3));
	CHECK(tray + dish == doctest::Approx(100.0).epsilon(2e-3)); // (its water's volume at the tray's temperature and the dish's)
}

TEST_CASE("over the brim: a dish stood in a bath and filled past its brim runs into the bath, none to the bench (Stage 264)") {
	auto ui = open("data/benches/specific_heat.json");
	must(*ui, R"({"do": "stand", "item": "dish", "in": "bath"})");
	ui->frame(1.0 / 60.0);
	const double tray0 = on_floor(ui->lab()), bath0 = item(ui->lab(), "bath").liquid_ml;
	must(*ui, R"({"do": "pour", "from": "cold", "to": "dish", "ml": 90})");
	for (int f = 0; f < 60 * 10; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const double dish = item(ui->lab(), "dish").liquid_ml, bath = item(ui->lab(), "bath").liquid_ml - bath0, tray = on_floor(ui->lab()) - tray0;
	MESSAGE("the dish " << dish << " mL, the bath " << bath << " mL more, the tray " << tray);
	CHECK(item(ui->lab(), "dish").condensed_ml > dish_capacity());
	CHECK(bath > 10.0);
	CHECK(tray == doctest::Approx(0.0));
	CHECK(dish + bath == doctest::Approx(90.0).epsilon(2e-3));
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

// (Stage 265) the floor's plate: the slab across the bench
Box plate_of(const lab::OpticsScene &scene) {
	namespace L = lab::optics_layout;
	Box out;
	const int count = static_cast<int>(scene.table[0]);
	for (int b = 0; b < count; ++b) {
		const float *at = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4];
		if (at[L::FORM * 4] == 3.0f && at[L::RECT * 4 + 2] > 1000.0f) {
			out.body = b;
			out.x = at[L::RECT * 4];
			out.y = at[L::RECT * 4 + 1];
			out.w = at[L::RECT * 4 + 2];
			out.h = at[L::RECT * 4 + 3];
		}
	}
	return out;
}

} // namespace

TEST_CASE("over the brim: a dish held up over a burner and filled past its brim lets it go from its foot, to the bench, all of it in time (Stage 264)") {
	auto ui = open("data/benches/specific_heat.json");
	must(*ui, R"({"do": "heat", "burner": "burner", "vessel": "dish"})");
	ui->frame(1.0 / 60.0);
	const double tray0 = on_floor(ui->lab()), all0 = water_everywhere(ui->lab());
	must(*ui, R"({"do": "pour", "from": "cold", "to": "dish", "ml": 80})");
	// (drawn: what leaves its foot falls from it, a stream or drops; Stage 265: a stream leaving it as the rivulet
	// reaches it, the rivulet's own body on down from it)
	const Box dish_box = box(ui->optics(), "dish");
	int streams = 0, drops = 0;
	for (int f = 0; f < 60 * 10; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::OpticsScene scene = ui->optics();
		bool falls = lab::optics_body(scene, "dish~footstream0") >= 0;
		for (int k = 0; k < 4 && !falls; ++k) {
			const Box c = box(scene, "dish~coat" + std::to_string(k));
			falls = c.body >= 0 && c.foot() > dish_box.foot() + 4.0f;
		}
		streams += falls ? 1 : 0;
		drops += lab::optics_body(scene, "dish~footdrop1") >= 0 ? 1 : 0;
	}
	const double dish = item(ui->lab(), "dish").liquid_ml, tray = on_floor(ui->lab()) - tray0;
	MESSAGE("held up: the dish " << dish << " mL, the tray " << tray << " mL more; a stream from its foot drawn " << streams << " frames, a drop " << drops);
	CHECK(streams + drops >= 8); // (its pour ran over within the command: the last of it, a sixth of a second, falls from its foot as the frames begin)
	CHECK(tray > 10.0);
	CHECK(dish + tray == doctest::Approx(80.0).epsilon(2e-3));
	CHECK(water_everywhere(ui->lab()) == doctest::Approx(all0).epsilon(2e-3));
}

TEST_CASE("over the brim: what runs down a dish's outside as a hand pours past its brim is drawn as it runs, on its right, from its brim down to the bench: its front goes down a little each frame and never back; the pour stopped, its top runs down after it, and it is gone when the last of it has run off (Stage 264)") {
	auto ui = open("data/benches/specific_heat.json");
	must(*ui, R"({"do": "pour", "from": "cold", "to": "dish", "ml": 55})");
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const Box dish = box(ui->optics(), "dish"), plate = plate_of(ui->optics());
	REQUIRE(dish.body >= 0);
	REQUIRE(plate.body >= 0);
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
	float front = -1.0f, top = -1.0f, most_front = 0.0f, most_top = 0.0f, widest = 0.0f, fell = 0.0f;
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
		// the user 2026-12-07), over its brim, down to its foot and (Stage 265: it stands a square over the floor) on
		// down from it to the floor's plate, no wider out than itself (its box holds its widest half about its end)
		CHECK(coat.x > dish.x + 0.2f * dish.w);
		CHECK(coat.x + coat.w > dish.x + dish.w - 2.0f);
		CHECK(coat.x + coat.w < dish.x + 1.3f * dish.w);
		CHECK(coat.y >= dish.y - 0.25f * dish.h);
		CHECK(coat.foot() <= plate.y + 0.15f * dish.h);
		widest = std::max(widest, coat.w);
		within += coat.x < dish.x + 0.8f * dish.w ? 1 : 0;
		if (pouring) {
			if (front >= 0.0f) {
				// (Stage 265: and on down from its foot to the floor, never back up to its foot, as the lab lets go of each
				// length that has reached it; down its wall a little a frame, falling from its foot faster, as a fall is)
				CHECK_MESSAGE(coat.foot() >= front - 0.5f, "frame " << f << ": its front went back up, " << front << " to " << coat.foot());
				if (coat.foot() <= dish.foot()) {
					most_front = std::max(most_front, coat.foot() - front);
				}
				fell = std::max(fell, coat.foot() - dish.foot());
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
	CHECK(front > dish.foot() - 3.0f); // (it came down to its foot)
	CHECK(fell > 0.8f * (plate.y - dish.foot())); // (and on down to the floor, Stage 265)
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
	const double tray0 = on_floor(ui->lab());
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
	const double tray = on_floor(ui->lab()) - tray0;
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

// (the user, 2026-12-08: "drops currently can hang indefinitely, I don't want that") A full dish warmed lets its
// expansion over, a trickle: what comes over gathers as a drop that sets off round its brim toward the rivulet's way and
// leaves there once it is a whole drop or once it has been on its way RIM_DROP_S (10 s), whatever it is then; its way
// round only goes on; and once nothing more comes, the last of it leaves within those 10 s too
TEST_CASE("over the brim: a trickle over a brim leaves a drop at most every 10 s, whole or not, each going round the brim to the rivulet's way as it gathers; none hangs once the trickle stops (Stage 264)") {
	auto ui = open("data/benches/specific_heat.json");
	must(*ui, R"({"do": "pour", "from": "cold", "to": "dish", "ml": 72})");
	must(*ui, R"({"do": "heat", "burner": "burner", "vessel": "dish"})");
	std::string why;
	lab::drops::Liquid water;
	water.tension = 0.0728;
	water.density = 998.2;
	water.viscosity = 1.0e-3;
	const double neck = 100.0 * std::sqrt(water.tension / (water.density * 9.80665));
	const double drop = lab::drops::drop_cm3(water, lab::drops::rim_cm(water, neck));
	const double tick_s = static_cast<double>(chem::STEP_TICKS) / chem::TICKS_PER_SECOND;
	double was_hangs = 0.0, was_along = 0.0, began = -1.0, longest = 0.0, least = 1e9, most = 0.0;
	int left = 0, backward = 0;
	bool stopped = false;
	double stopped_at = -1.0, last_left = -1.0;
	for (int s = 0; s < static_cast<int>(240.0 / tick_s); ++s) {
		const double t = s * tick_s;
		if (!stopped && t >= 150.0) {
			// (its trickle stopped: the burner taken away, and some poured off, since as it warms back to the room it would
			// let its expansion over still, Stage 265)
			must(*ui, R"({"do": "unheat", "burner": "burner"})");
			must(*ui, R"({"do": "pour", "from": "dish", "to": "cold", "ml": 2})");
			stopped = true;
			stopped_at = t;
		}
		REQUIRE_MESSAGE(ui->lab().run(chem::STEP_TICKS, why), why);
		const lab::ItemView d = item(ui->lab(), "dish");
		if (d.coat_hangs_ml > 0.0 && !(was_hangs > 0.0)) {
			began = t; // (a drop begins to gather)
		}
		if (d.coat_hangs_ml > 0.0 && was_hangs > 0.0) {
			backward += d.coat_hangs_along < was_along - 1e-12 ? 1 : 0;
		}
		if (was_hangs > 0.0 && d.coat_hangs_ml < was_hangs) {
			// (one left: as much as had gathered, whole or not)
			++left;
			last_left = t;
			longest = std::max(longest, t - began);
			least = std::min(least, was_hangs);
			most = std::max(most, was_hangs);
			began = d.coat_hangs_ml > 0.0 ? t : -1.0;
		}
		was_hangs = d.coat_hangs_ml;
		was_along = d.coat_hangs_along;
	}
	const lab::ItemView d = item(ui->lab(), "dish");
	MESSAGE("water's whole drop " << drop << " mL; " << left << " drops left the brim, the longest on its way " << longest << " s, from " << least << " to " << most << " mL; the last at " << last_left << " s, the heat off at " << stopped_at << " s; hanging at the end " << d.coat_hangs_ml << " mL");
	CHECK(left >= 3);
	CHECK(longest <= 10.0 + 2.0 * tick_s);
	CHECK(least < 0.9 * drop); // (a trickle's drops leave before they are whole)
	CHECK(most <= drop * 1.001);
	CHECK(backward == 0);
	CHECK(d.coat_hangs_ml == 0.0); // (nothing hangs on, its trickle stopped 90 s before)
	CHECK(d.foot_aloft.empty());	 // (nor falls from its foot, held up a square over the floor: Stage 265)
}

// (the user, 2026-12-08: drops on a rim, "overflow or pour", leave at most 10 s apart) A vessel turned to the least tilt at
// which its lip passes anything, a ten-thousandth at a time, and held there as its level falls: its drip slows until its
// lip holds what is left, and while it drips a drop leaves at most RIM_DROP_S after it began to gather (its lip's hold
// stops it before it is that slow: the bound holds by it, and by RIM_DROP_S where it would not); once it has stopped,
// nothing stands out over its lip (drawn back behind it). At a tip a drop hangs as it is (the burette's, Stage 174)
TEST_CASE("over the brim: a vessel turned barely past where its lip lets go drips at most 10 s apart as its drip slows, and nothing stands out over its lip once it stops (Stage 264)") {
	auto ui = open("data/benches/demo.json");
	must(*ui, R"({"do": "hold", "item": "acid", "over": "beaker"})");
	double rate = 0.6;
	for (; rate < 1.0; rate += 0.001) {
		must(*ui, R"({"do": "pour", "from": "acid", "rate": )" + std::to_string(rate) + "}");
		ui->frame(1.0 / 60.0);
		if (item(ui->lab(), "acid").drips_ml_s > 0.0 || item(ui->lab(), "acid").pours_ml_s > 0.0) {
			break;
		}
	}
	REQUIRE(rate < 1.0);
	// (back a thousandth, then on a ten-thousandth at a time: its slowest drip)
	rate -= 0.001;
	for (; rate < 1.0; rate += 0.0001) {
		must(*ui, R"({"do": "pour", "from": "acid", "rate": )" + std::to_string(rate) + "}");
		ui->frame(1.0 / 60.0);
		if (item(ui->lab(), "acid").drips_ml_s > 0.0) {
			break;
		}
	}
	const double tick_s = static_cast<double>(chem::STEP_TICKS) / chem::TICKS_PER_SECOND;
	std::string why;
	double was = 0.0, began = -1.0, longest = 0.0, slowest = 1e9, stopped = -1.0;
	int left = 0;
	for (int s = 0; s < static_cast<int>(90.0 / tick_s); ++s) {
		const double t = s * tick_s;
		REQUIRE_MESSAGE(ui->lab().run(chem::STEP_TICKS, why), why);
		const lab::ItemView acid = item(ui->lab(), "acid");
		if (acid.drips_ml_s > 0.0) {
			slowest = std::min(slowest, acid.drips_ml_s);
		} else if (stopped < 0.0) {
			stopped = t;
		}
		if (acid.hangs_ml > 0.0 && !(was > 0.0)) {
			began = t;
		}
		if (acid.drips_ml_s > 0.0 && was > 0.0 && acid.hangs_ml < was) {
			// (one left: what had gathered over its lip)
			++left;
			longest = std::max(longest, t - began);
			began = acid.hangs_ml > 0.0 ? t : -1.0;
		}
		was = acid.hangs_ml;
	}
	const lab::ItemView acid = item(ui->lab(), "acid");
	MESSAGE("at " << rate << " of its tilt: " << left << " drops left its lip, its drip slowing to " << slowest << " mL/s before it stopped at " << stopped << " s; the longest a drop gathered " << longest << " s");
	CHECK(left >= 5);
	CHECK(stopped > 0.0);
	CHECK(longest <= 10.0 + 2.0 * tick_s);
	CHECK(acid.hangs_ml == 0.0);
}

// (the user's look, 2026-12-08: "the rivulet still flickers when I overflow a beaker in the two liquid layers scene ... As
// the flow rates change, the rivulet flickers") The layers bench's bottle poured by hand into its layered beaker until it
// runs over, then on until the bottle is empty: as the rate falls from 30 mL/s to nothing, its rivulet comes over as
// one body whose way and width move a little a frame. (It was drawn about its newest length's width, and a length begins
// each time the rate has moved by a half or so: at each, the whole body's way over the brim and off its wall and its
// width moved at once, 1.6 to 3.4 px.)
TEST_CASE("over the brim: as a hand's pour into a layered beaker runs over and slows, its rivulet's way and width move a little a frame, never at once as a new length begins (Stage 264)") {
	auto ui = open("data/benches/layers.json");
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const Box beaker = box(ui->optics(), "beaker");
	float x = 0, y = 0, tx = 0, ty = 0;
	REQUIRE(ui->locate("item:green", x, y));
	REQUIRE(ui->locate("item:beaker", tx, ty));
	ui->pointer(x, y, true);
	ui->pointer(x, y, false);
	for (int k = 1; k <= 20; ++k) {
		ui->pointer(x + (tx - x) * static_cast<float>(k) / 20.0f, y + (ty - y) * static_cast<float>(k) / 20.0f, false);
		ui->frame(1.0 / 60.0);
	}
	ui->pointer(tx, ty, true);
	Box was;
	float most_x = 0.0f, most_w = 0.0f;
	int held = 0, lengths = 0;
	for (int f = 0; f < 420; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::OpticsScene &scene = ui->optics();
		const lab::ItemView d = item(ui->lab(), "beaker");
		const bool pours = item(ui->lab(), "green").pours_ml_s > 0.0;
		Box now;
		int drawn = 0;
		for (int k = 0; k < 4; ++k) {
			const Box b = box(scene, "beaker~coat" + std::to_string(k));
			if (b.body >= 0) {
				now = b;
				++drawn;
			}
		}
		lengths = std::max(lengths, static_cast<int>(d.coat.size()));
		// (one body coming over, down to the bench, this frame and the last, as the bottle pours)
		const bool one = pours && drawn == 1 && now.y < beaker.y + 3.0f && now.foot() > beaker.foot() - 3.0f;
		if (one && was.body >= 0) {
			++held;
			most_x = std::max(most_x, std::fabs(now.x - was.x));
			most_w = std::max(most_w, std::fabs(now.w - was.w));
		}
		was = one ? now : Box{};
	}
	MESSAGE("the rivulet as one body " << held << " frames, its lengths at most " << lengths << " at once; its left edge moved at most " << most_x << " px in a frame, its width " << most_w);
	CHECK(held > 30);
	CHECK(lengths >= 2); // (the rate moved on and new lengths began)
	CHECK(most_x < 1.25f);
	CHECK(most_w < 1.25f);
}

// (Stage 265, the user after 264: "the rivulet can still flicker, especially when the incoming flow is high". Found: a
// vessel poured by hand was drawn at the frame's turn against its step's volume, its head and rate rising frame by frame
// until the step drained them back; with frames that do not fall on the steps (a fast screen, uneven), its stream and
// its own place went to and fro, a step's drain the more the faster it poured)
TEST_CASE("over the brim: a beaker poured by hand at 35 to 45 mL/s into a small dish, on a fast screen's uneven frames: its stream, its own place and the dish's rivulet never go to and fro, and the rivulet runs from the brim to the bench (Stage 265)") {
	auto ui = open("data/benches/specific_heat.json");
	must(*ui, R"({"do": "pour", "from": "cold", "to": "dish", "ml": 55})");
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const Box dish = box(ui->optics(), "dish");
	REQUIRE(dish.body >= 0);
	float x = 0, y = 0, tx = 0, ty = 0;
	REQUIRE(ui->locate("item:warm", x, y));
	REQUIRE(ui->locate("item:dish", tx, ty));
	ui->pointer(x, y, true);
	ui->pointer(x, y, false);
	for (int k = 1; k <= 20; ++k) {
		ui->pointer(x + (tx - x) * static_cast<float>(k) / 20.0f, y + (ty - y) * static_cast<float>(k) / 20.0f, false);
		ui->frame(1.0 / 60.0);
	}
	ui->pointer(tx, ty, true);
	// each frame: how many lengths are drawn, and the longest's box; the hand's stream's; the dish's own; the pourer's
	struct Seen {
		int lengths = 0;
		Box coat, stream, dish, pourer;
		bool pours = false;
	};
	std::vector<Seen> seen;
	for (int f = 0; f < 900; ++f) {
		ui->frame((f % 3 == 0 ? 1.4 : 0.8) / 144.0); // (a fast screen, its frames uneven)
		const lab::OpticsScene &scene = ui->optics();
		Seen s;
		s.pours = item(ui->lab(), "warm").pours_ml_s > 1.0;
		for (int k = 0; k < 4; ++k) {
			const Box b = box(scene, "dish~coat" + std::to_string(k));
			if (b.body >= 0) {
				s.coat = b.h > s.coat.h ? b : s.coat;
				++s.lengths;
			}
		}
		s.stream = box(scene, "warm~stream");
		s.dish = box(scene, "dish");
		s.pourer = box(scene, "warm");
		seen.push_back(s);
	}
	// (a flicker: a value that goes one way a frame and back the next; the lengths drawn changing to and fro)
	int over = 0, whole = 0, to_and_fro = 0, lengths_changed = 0;
	float most_x = 0.0f, most_w = 0.0f, most_top = 0.0f;
	const auto reverses = [](float a, float b, float c) { return (b - a) * (c - b) < 0.0f && std::fabs(b - a) > 0.1f && std::fabs(c - b) > 0.1f; };
	for (size_t f = 2; f < seen.size(); ++f) {
		const Seen &a = seen[f - 2], &b = seen[f - 1], &c = seen[f];
		if (!c.pours || c.coat.body < 0 || b.coat.body < 0 || a.coat.body < 0) {
			continue;
		}
		++over;
		whole += c.coat.y < dish.y + 3.0f && c.coat.foot() > dish.foot() - 3.0f ? 1 : 0;
		lengths_changed += c.lengths != b.lengths ? 1 : 0;
		const bool fro = reverses(a.coat.x, b.coat.x, c.coat.x) || reverses(a.coat.w, b.coat.w, c.coat.w) || reverses(a.coat.y, b.coat.y, c.coat.y) || reverses(a.stream.x, b.stream.x, c.stream.x) || reverses(a.stream.w, b.stream.w, c.stream.w) || reverses(a.dish.y, b.dish.y, c.dish.y) ||
			reverses(a.pourer.x, b.pourer.x, c.pourer.x) || reverses(a.pourer.y, b.pourer.y, c.pourer.y);
		if (fro) {
			++to_and_fro;
			MESSAGE("frame " << f << ": " << c.lengths << " lengths; coat x " << a.coat.x << " " << b.coat.x << " " << c.coat.x << ", w " << a.coat.w << " " << b.coat.w << " " << c.coat.w << ", top " << a.coat.y << " " << b.coat.y << " " << c.coat.y << "; stream x " << a.stream.x << " " << b.stream.x << " " << c.stream.x << " w " << a.stream.w << " " << b.stream.w << " " << c.stream.w << "; dish top " << a.dish.y << " " << b.dish.y << " " << c.dish.y);
		}
		most_x = std::max(most_x, std::fabs(c.coat.x - b.coat.x));
		most_w = std::max(most_w, std::fabs(c.coat.w - b.coat.w));
		most_top = std::max(most_top, std::fabs(c.coat.y - b.coat.y));
	}
	MESSAGE("poured over " << over << " frames, the rivulet whole " << whole << ", its lengths drawn changing " << lengths_changed << " times; at most a frame: x " << most_x << ", w " << most_w << ", top " << most_top << " px; " << to_and_fro << " to and fro");
	CHECK(over > 300);
	CHECK(whole > 0.95 * over); // (from the brim to the bench, but while its front first runs down)
	CHECK(to_and_fro == 0);
}

TEST_CASE("over the brim: a bottle poured by hand into a small beaker, on a fast screen's uneven frames: what lies in each is drawn at the frame's time, its surface never going toward the lip and back between the lab's steps (Stage 265)") {
	namespace L = lab::optics_layout;
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/dilution.json");
	std::ostringstream read;
	read << in.rdbuf();
	std::string text = read.str(), why;
	const size_t at = text.find("\"volume_ml\": 250"); // (the first beaker, "tenth", made 50 mL: the bottle runs it over)
	REQUIRE(at != std::string::npos);
	text.replace(at, 16, "\"volume_ml\": 50 ");
	auto ui = lab::Ui::open(text, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
	}
	float x = 0, y = 0, tx = 0, ty = 0;
	REQUIRE(ui->locate("item:acid", x, y));
	REQUIRE(ui->locate("item:tenth", tx, ty));
	ui->pointer(x, y, true);
	ui->pointer(x, y, false);
	for (int k = 1; k <= 20; ++k) {
		ui->pointer(x + (tx - x) * static_cast<float>(k) / 20.0f, y + (ty - y) * static_cast<float>(k) / 20.0f, false);
		ui->frame(1.0 / 60.0);
	}
	ui->pointer(tx, ty, true);
	// each frame, each vessel's surface as drawn: how far it stands over its lowest lip in the room (its level, cm along
	// the room's up in its own frame, less its lower lip's; the bottle turns about its lip, so what is seen is this)
	struct Lie {
		double level = 0.0;
		bool pours = false;
	};
	std::vector<Lie> bottle, beaker;
	for (int f = 0; f < 700; ++f) {
		ui->frame((f % 3 == 0 ? 1.4 : 0.8) / 144.0);
		const lab::OpticsScene &scene = ui->optics();
		for (const auto &[id, into] : { std::pair<const char *, std::vector<Lie> *>{ "acid", &bottle }, { "tenth", &beaker } }) {
			const lab::ItemView v = item(ui->lab(), id);
			const lab::glass::Vessel *g = lab::glass::find(v.glassware, v.nominal_ml);
			REQUIRE(g != nullptr);
			const int b = lab::optics_body(scene, id);
			REQUIRE(b >= 0);
			const size_t s = static_cast<size_t>(b) * L::SHAPE_BLOCK * 4;
			const double up_x = scene.shapes_exact[s + 12], up_y = scene.shapes_exact[s + 13];
			const double lip = std::min(up_x * g->mouth() + up_y * g->height, -up_x * g->mouth() + up_y * g->height);
			into->push_back(Lie{ scene.shapes_exact[s + 15] - lip, item(ui->lab(), "acid").pours_ml_s > 5.0 });
		}
	}
	// a level that goes one way a frame and back the next by more than a tenth of a pixel each way (at the glass's
	// 11.75 px a cm, at 1x)
	constexpr double TENTH_PX_CM = 0.1 / 11.75;
	const auto to_and_fro = [](const std::vector<Lie> &l, double &most) {
		int n = 0;
		most = 0.0;
		for (size_t k = 2; k < l.size(); ++k) {
			if (!l[k].pours || !l[k - 2].pours) {
				continue;
			}
			const double d1 = l[k - 1].level - l[k - 2].level, d2 = l[k].level - l[k - 1].level;
			if (d1 * d2 < 0.0) {
				const double by = std::min(std::fabs(d1), std::fabs(d2));
				most = std::max(most, by);
				n += by > TENTH_PX_CM ? 1 : 0;
			}
		}
		return n;
	};
	double bottle_most = 0.0, beaker_most = 0.0;
	const int bottle_n = to_and_fro(bottle, bottle_most), beaker_n = to_and_fro(beaker, beaker_most);
	int pouring = 0;
	for (const Lie &l : bottle) {
		pouring += l.pours ? 1 : 0;
	}
	MESSAGE("over " << pouring << " frames poured: the bottle's level to and fro " << bottle_n << " times (at most " << bottle_most << " cm), the beaker's " << beaker_n << " (at most " << beaker_most << " cm)");
	CHECK(pouring > 400);
	CHECK(bottle_n <= 2); // (drawn at the lab's steps: 20 times, up to 0.011 cm; at the frame's time, once at 0.0085)
	CHECK(beaker_n == 0);
}

TEST_CASE("over the brim: probe, a bottle poured by hand into a beaker past its brim (Stage 265)") {
	if (std::getenv("PROBE_RUN") == nullptr) {
		return; // (a probe of the flicker, by hand: PROBE_RUN=1, PROBE_FROM, PROBE_N, PROBE_Y, PROBE_H, PROBE_T, PROBE_CSV)
	}
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/dilution.json");
	std::ostringstream read;
	read << in.rdbuf();
	std::string text = read.str(), why;
	const size_t at = text.find("\"volume_ml\": 250"); // (the first beaker, "tenth", made 100 mL: the bottle runs it over)
	REQUIRE(at != std::string::npos);
	text.replace(at, 16, "\"volume_ml\": 50 ");
	auto ui = lab::Ui::open(text, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
	}
	float x = 0, y = 0, tx = 0, ty = 0;
	REQUIRE(ui->locate("item:acid", x, y));
	REQUIRE(ui->locate("item:tenth", tx, ty));
	ui->pointer(x, y, true);
	ui->pointer(x, y, false);
	for (int k = 1; k <= 20; ++k) {
		ui->pointer(x + (tx - x) * static_cast<float>(k) / 20.0f, y + (ty - y) * static_cast<float>(k) / 20.0f, false);
		ui->frame(1.0 / 60.0);
	}
	ui->pointer(tx, ty, true);
	std::vector<std::string> ids;
	for (int k = 0; k < 6; ++k) {
		for (const char *part : { "~coat", "~bead", "~footstream", "~footdrop" }) {
			ids.push_back("tenth" + std::string(part) + std::to_string(k));
		}
		ids.push_back("acid~tail" + std::to_string(k));
		ids.push_back("acid~drop" + std::to_string(k));
	}
	ids.push_back("acid~stream");
	ids.push_back("acid~drop");
	ids.push_back("tenth");
	ids.push_back("acid");
	std::vector<std::vector<Box>> seen;
	std::vector<double> poured;
	// (the picture: the region of the bottle's stream and the beaker's rivulet, as the pass draws it frame by frame and
	// as the truth has it, between frames PROBE_FROM and PROBE_FROM + PROBE_N)
	const int from = std::getenv("PROBE_FROM") ? std::atoi(std::getenv("PROBE_FROM")) : 300, n = std::getenv("PROBE_N") ? std::atoi(std::getenv("PROBE_N")) : 0;
	const int RX = 648, RY = std::getenv("PROBE_Y") ? std::atoi(std::getenv("PROBE_Y")) : 455, STEP = 2, RW = 40, RH = std::getenv("PROBE_H") ? std::atoi(std::getenv("PROBE_H")) : 100, TSTEP = std::getenv("PROBE_T") ? std::atoi(std::getenv("PROBE_T")) : 50; // (TSTEP: every TSTEP-th sample's truth)
	lab::OpticsFrames frames(RX, RY, RW, RH, 16.0, STEP);
	std::vector<std::vector<double>> shown_l(static_cast<size_t>(RW * RH)), truth_l(static_cast<size_t>(RW * RH));
	std::vector<int> restarts;
	std::vector<std::vector<std::string>> states(static_cast<size_t>(RW * RH)); // (each frame: the estimate's L*, + what its history adds, its points, its drift x10)
	const auto lightness = [](const double rgb[3]) {
		const double yy = 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2];
		return yy > 0.008856 ? 116.0 * std::cbrt(yy) - 16.0 : 903.3 * yy;
	};
	for (int f = 0; f < 2400; ++f) {
		ui->frame(std::getenv("PROBE_EVEN") ? 1.0 / 60.0 : (f % 3 == 0 ? 1.4 : 0.8) / 144.0); // (PROBE_EVEN: a step a frame)
		if (f >= from && f < from + n) {
			const lab::OpticsScene &scene = ui->optics();
			std::vector<lab::OpticsPixelWork> work;
			frames.study(&work);
			frames.frame(scene);
			for (const lab::OpticsPixelWork &w : work) {
				if (w.x == 652 && w.y == 461) {
					MESSAGE("frame " << static_cast<int>(f) << " pixel 652,461: traced " << w.traced << ", lean tried " << w.lean_tried << ", rays " << w.rays << ", corrections " << w.corrections << ", keep " << w.keep);
				}
			}
			int restarted = 0;
			for (int j = 0; j < RH; ++j) {
				for (int i = 0; i < RW; ++i) {
					const int px = RX + i * STEP, py = RY + j * STEP;
					double rgb[3];
					frames.colour(scene, px, py, rgb);
					shown_l[static_cast<size_t>(j * RW + i)].push_back(lightness(rgb));
					restarted += frames.restarted(px, py) ? 1 : 0;
					double hist[4], prox[4], aux[4];
					frames.state(px, py, hist, prox, aux);
					std::ostringstream st;
					st << static_cast<int>(lightness(prox)) << "+" << static_cast<int>(lightness(rgb) - lightness(prox)) << "(p" << static_cast<int>(hist[3]) << " d" << static_cast<int>(prox[3] * 10.0) << (frames.restarted(px, py) ? " R" : "") << ")";
					states[static_cast<size_t>(j * RW + i)].push_back(st.str());
					if (i % TSTEP == 0 && j % TSTEP == 0) {
						lab::optics_truth(scene, px, py, rgb);
						truth_l[static_cast<size_t>(j * RW + i)].push_back(lightness(rgb));
					}
				}
			}
			restarts.push_back(restarted);
		}
		std::vector<Box> s;
		for (const std::string &id : ids) {
			s.push_back(box(ui->optics(), id));
		}
		seen.push_back(s);
		const lab::ItemView t = item(ui->lab(), "tenth"), a = item(ui->lab(), "acid");
		poured.push_back(a.pours_ml_s);
		// (PROBE_STEPS: a row a step of the lab's, as the frame finds it: what pours, what is in each, what stands over the
		// beaker's brim, the newest length's rate down its outside)
		static int64_t last_ticks = -1;
		if (const char *steps = std::getenv("PROBE_STEPS"); steps != nullptr && ui->lab().view().ticks != last_ticks) {
			static std::ofstream out(steps);
			if (last_ticks < 0) {
				out << "frame,seconds,pours,bottle_ml,beaker_ml,over_ml,coat_ml_s,coat_n\n";
			}
			last_ticks = ui->lab().view().ticks;
			double newest = 0.0, ended = 1e9;
			for (const lab::ItemView::Coat &c : t.coat) {
				if (c.ended_s < ended && c.began_s > c.ended_s) {
					ended = c.ended_s;
					newest = c.ml / (c.began_s - c.ended_s);
				}
			}
			out << f << "," << lab::seconds_of_ticks(last_ticks) << "," << a.pours_ml_s << "," << a.liquid_ml << "," << t.liquid_ml << "," << t.liquid_over_ml << "," << newest << "," << t.coat.size() << "\n";
		}
		if (f % 120 == 0) {
			MESSAGE("frame " << f << ": tenth " << t.liquid_ml << " mL, coat " << t.coat.size() << " lengths, acid pours " << a.pours_ml_s << " mL/s");
		}
	}
	if (const char *dump = std::getenv("PROBE_CSV")) {
		std::ofstream csv(dump);
		csv << "frame,id,x,y,w,h,pours\n";
		for (size_t f = 0; f < seen.size(); ++f) {
			for (size_t i = 0; i < ids.size(); ++i) {
				if (seen[f][i].body >= 0) {
					csv << f << "," << ids[i] << "," << seen[f][i].x << "," << seen[f][i].y << "," << seen[f][i].w << "," << seen[f][i].h << "," << poured[f] << "\n";
				}
			}
		}
	}
	if (n > 0) {
		// a flicker in a pixel: its lightness up by more than 3 L* a frame, then down by more (or down then up)
		const auto count = [](const std::vector<std::vector<double>> &series, int &worst_at, int &pixels) {
			int all = 0, worst = 0;
			pixels = 0;
			for (size_t p = 0; p < series.size(); ++p) {
				const std::vector<double> &s = series[p];
				int here = 0;
				for (size_t k = 2; k < s.size(); ++k) {
					const double d1 = s[k - 1] - s[k - 2], d2 = s[k] - s[k - 1];
					here += d1 * d2 < 0.0 && std::fabs(d1) > 3.0 && std::fabs(d2) > 3.0 ? 1 : 0;
				}
				all += here;
				pixels += here > 0 ? 1 : 0;
				if (here > worst) {
					worst = here;
					worst_at = static_cast<int>(p);
				}
			}
			return all;
		};
		int shown_worst = -1, truth_worst = -1, shown_pixels = 0, truth_pixels = 0;
		const int shown_flickers = count(shown_l, shown_worst, shown_pixels), truth_flickers = count(truth_l, truth_worst, truth_pixels);
		// the map: a row a sample row, '#' a pixel that flickers, '.' its last L* under 80 (a body), ' ' the wall
		std::ostringstream map;
		for (int j = 0; j < RH; ++j) {
			map << "\n" << RY + j * STEP << " ";
			for (int i = 0; i < RW; ++i) {
				const std::vector<double> &s = shown_l[static_cast<size_t>(j * RW + i)];
				int here = 0;
				for (size_t k = 2; k < s.size(); ++k) {
					const double d1 = s[k - 1] - s[k - 2], d2 = s[k] - s[k - 1];
					here += d1 * d2 < 0.0 && std::fabs(d1) > 3.0 && std::fabs(d2) > 3.0 ? 1 : 0;
				}
				map << (here > 0 ? '#' : !s.empty() && s.back() < 80.0 ? '.' : ' ');
			}
		}
		MESSAGE("x from " << RX << " by " << STEP << ":" << map.str());
		int most_restarts = 0, all_restarts = 0;
		for (const int r : restarts) {
			most_restarts = std::max(most_restarts, r);
			all_restarts += r;
		}
		MESSAGE("frames " << from << ".." << from + n << ": shown " << shown_flickers << " flickers in " << shown_pixels << " pixels; truth " << truth_flickers << " in " << truth_pixels << " pixels (a quarter sampled); restarted " << all_restarts << " pixel-frames, at most " << most_restarts << " of " << RW * RH << " a frame");
		for (const int w : { shown_worst, truth_worst }) {
			if (w >= 0) {
				std::ostringstream line;
				for (size_t k = 0; k < shown_l[static_cast<size_t>(w)].size(); ++k) {
					line << static_cast<int>(shown_l[static_cast<size_t>(w)][k]) << (truth_l[static_cast<size_t>(w)].size() > k ? "/" + std::to_string(static_cast<int>(truth_l[static_cast<size_t>(w)][k])) : "") << " ";
				}
				MESSAGE("pixel " << RX + (w % RW) * STEP << "," << RY + (w / RW) * STEP << " shown/truth L*: " << line.str());
				std::ostringstream st;
				for (const std::string &s : states[static_cast<size_t>(w)]) {
					st << s << " ";
				}
				MESSAGE("its state, estimate+history (points, drift x10): " << st.str());
			}
		}
	}
	int flickers = 0;
	const auto reverses = [](float a, float b, float c) { return (b - a) * (c - b) < 0.0f && std::fabs(b - a) > 0.3f && std::fabs(c - b) > 0.3f; };
	for (size_t i = 0; i < ids.size(); ++i) {
		int blinks = 0, fro = 0;
		for (size_t f = 2; f < seen.size(); ++f) {
			const Box &a = seen[f - 2][i], &b = seen[f - 1][i], &c = seen[f][i];
			const bool blink = (a.body >= 0) == (c.body >= 0) && (b.body >= 0) != (a.body >= 0);
			const bool back = a.body >= 0 && b.body >= 0 && c.body >= 0 && (reverses(a.x, b.x, c.x) || reverses(a.w, b.w, c.w) || reverses(a.y, b.y, c.y) || reverses(a.foot(), b.foot(), c.foot()));
			if ((blink || back) && blinks + fro < 6) {
				MESSAGE(ids[i] << " frame " << f << (blink ? " blinks" : " to and fro") << ": x " << a.x << " " << b.x << " " << c.x << ", w " << a.w << " " << b.w << " " << c.w << ", y " << a.y << " " << b.y << " " << c.y << ", foot " << a.foot() << " " << b.foot() << " " << c.foot() << ", pours " << poured[f]);
			}
			blinks += blink ? 1 : 0;
			fro += back ? 1 : 0;
		}
		if (blinks + fro > 0) {
			MESSAGE(ids[i] << ": " << blinks << " blinks, " << fro << " to and fro");
		}
		flickers += blinks + fro;
	}
	CHECK(flickers == 0);
}
