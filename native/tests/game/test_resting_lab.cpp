// A vessel resting on another's mouth (GAME_SPEC §13 "Places", §6, §11 "Deposits"; Stage 437): a round flask of ice
// water on a warm beaker of iodine, sunk in its mouth till its outside meets it; its cold floor under the rim takes the
// vapour as crystals, nothing over the rim; the beaker's mouth open to the room through the gap all round its rim.
#include "chem/optics.hpp"
#include "lab/a11y.hpp"
#include "lab/colour.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <functional>
#include <memory>
#include <sstream>
#include <string>

namespace {

const lab::ItemView *find(const lab::LabView &view, const std::string &id) {
	for (const lab::ItemView &v : view.items) {
		if (v.id == id) {
			return &v;
		}
	}
	return nullptr;
}

double on(const lab::ItemView &v, bool outside_only = false) {
	double mol = 0.0;
	for (const lab::ItemView::Deposit &d : v.deposits) {
		mol += d.species == "iodine" && (!outside_only || d.outside) ? d.mol : 0.0;
	}
	return mol;
}

double held(const lab::ItemView &v, const std::string &species) {
	double mol = 0.0;
	for (const lab::SubstanceView &s : v.contents) {
		mol += s.species == species && !s.wall ? s.mol : 0.0;
	}
	return mol;
}

// a 250 mL beaker at 60 C with 2 g of iodine powder (or none), a 250 mL round flask of ice water at 0 C beside it, a
// test tube, and a 50 mL beaker
std::string bench(bool iodine) {
	return std::string(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [10, 7], "celsius": 60, "contents": )") +
		(iodine ? R"({"iodine": {"g": 2, "particles": 1000000}})" : "{}") + R"(},
		{"id": "flask", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "round_flask", "wall_g": 60, "at": [16, 7], "celsius": 0, "contents": {"ice": {"g": 60}, "water": {"g": 60}}},
		{"id": "tube", "kind": "vessel", "volume_ml": 18, "wall": "glass", "glassware": "test_tube", "wall_g": 25, "at": [20, 7]},
		{"id": "small", "kind": "vessel", "volume_ml": 50, "wall": "glass", "glassware": "beaker", "wall_g": 30, "at": [23, 7]}]})";
}

std::unique_ptr<lab::Lab> open(bool iodine) {
	std::string why;
	auto l = lab::Lab::open(bench(iodine), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), why);
}

double iodine_in_all(const lab::LabView &view) {
	const lab::ItemView *b = find(view, "beaker"), *f = find(view, "flask");
	REQUIRE(b != nullptr);
	REQUIRE(f != nullptr);
	return held(*b, "iodine") + held(*b, "iodine_vapour") + on(*b) + on(*f);
}

// two linear sRGB colours apart on the eye metric (test_things.cpp's)
double eye(const double a[3], const double b[3]) {
	const auto seen = [](const double c[3]) {
		return lab::shown(chem::optics::Xyz{ 0.4124564 * c[0] + 0.3575761 * c[1] + 0.1804375 * c[2], 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2],
				0.0193339 * c[0] + 0.1191920 * c[1] + 0.9503041 * c[2] });
	};
	return lab::eye_difference(seen(a), seen(b));
}

const lab::a11y::Element *element(const std::vector<lab::a11y::Element> &tree, const std::string &name) {
	for (const lab::a11y::Element &e : tree) {
		if (e.name == name) {
			return &e;
		}
	}
	return nullptr;
}

} // namespace

TEST_CASE("resting: how deep a vessel sinks in a mouth: a sphere's cap, a flat floor wider than the mouth on its rim, one narrower goes in (Stage 437)") {
	const lab::glass::Vessel *flask = lab::glass::find("round_flask", 250), *beaker = lab::glass::find("beaker", 250), *small = lab::glass::find("beaker", 50),
							 *tube = lab::glass::find("test_tube", 18);
	REQUIRE(flask != nullptr);
	REQUIRE(beaker != nullptr);
	REQUIRE(small != nullptr);
	REQUIRE(tube != nullptr);
	const double m = beaker->mouth(), depth = lab::glass::rests_at(*flask, m);
	MESSAGE("a 250 mL round flask sinks " << depth << " cm into a 250 mL beaker's mouth (" << 2.0 * m << " cm across)");
	CHECK(depth > 1.0);
	CHECK(depth < 2.5);
	CHECK(flask->radius_outside(depth) == doctest::Approx(m).epsilon(1e-4));
	CHECK(flask->radius_outside(0.9 * depth) < m);
	CHECK(lab::glass::rests_at(*beaker, small->mouth()) == 0.0); // its flat floor on the small one's rim
	CHECK(lab::glass::rests_at(*tube, m) < 0.0); // it would go in
}

TEST_CASE("resting: a round flask of ice water rests on a warm beaker of iodine: sunk in its mouth, its floor under the rim takes the vapour as crystals on its outside, none over the rim; the iodine adds up, and lifted off it is as it was (Stage 437)") {
	auto l = open(true);
	ok(*l, R"({"do": "wait", "seconds": 1})");
	std::string why;
	CHECK_FALSE(l->command(R"({"do": "attach", "item": "tube", "to": "beaker"})", why)); // it would go in
	CHECK(why.find("stand it in") != std::string::npos);
	ok(*l, R"({"do": "attach", "item": "flask", "to": "beaker"})");
	{
		const lab::LabView view = l->view();
		const lab::ItemView *f = find(view, "flask"), *b = find(view, "beaker");
		REQUIRE(f != nullptr);
		REQUIRE(b != nullptr);
		CHECK(f->place == "on");
		CHECK(b->holds >= 0);
	}
	const double before = iodine_in_all(l->view());
	ok(*l, R"({"do": "wait", "seconds": 120})");
	const lab::LabView view = l->view();
	const lab::ItemView *f = find(view, "flask"), *b = find(view, "beaker");
	REQUIRE(f != nullptr);
	REQUIRE(b != nullptr);
	const double flask_mg = on(*f, true) * 253.809e3;
	MESSAGE("in two minutes: " << flask_mg << " mg on the flask's floor (" << f->wall_c.front() << " C there, " << f->wall_c.back() << " C at its neck), "
							   << on(*b) * 253.809e3 << " mg on the beaker's walls; the beaker's air " << b->celsius << " C");
	CHECK(flask_mg > 1.0);
	CHECK(on(*f) == doctest::Approx(on(*f, true))); // all of it on its outside
	// only the rings under the rim: a 250 mL flask's sunk 1.7 cm of its 14
	const lab::glass::Vessel *g = lab::glass::find("round_flask", 250), *gb = lab::glass::find("beaker", 250);
	const double depth = lab::glass::rests_at(*g, gb->mouth());
	for (const lab::ItemView::Deposit &d : f->deposits) {
		if (d.species == "iodine") { // (Stage 441: the room's dew is on all of its ice-cold outside)
			CHECK(d.ring <= static_cast<size_t>(std::ceil(depth)) + 1);
		}
	}
	const double after = iodine_in_all(view);
	CHECK(after <= before);
	CHECK(after > 0.95 * before);
	// lifted off: its mouth open again, the flask beside it with its crystals
	ok(*l, R"({"do": "detach", "item": "flask"})");
	const lab::LabView off = l->view();
	CHECK(find(off, "flask")->place == "bench");
	CHECK(find(off, "beaker")->holds < 0);
	ok(*l, R"({"do": "wait", "seconds": 1})");
}

TEST_CASE("resting: the beaker's mouth under a resting flask passes the room's air through the gap: less of its vapour leaves than open, more than none (Stage 437)") {
	const auto left = [](bool rest) {
		auto l = open(true);
		ok(*l, R"({"do": "wait", "seconds": 1})");
		if (rest) {
			ok(*l, R"({"do": "attach", "item": "flask", "to": "beaker"})");
		}
		const double before = iodine_in_all(l->view());
		ok(*l, R"({"do": "wait", "seconds": 60})");
		return before - iodine_in_all(l->view());
	};
	const double open_mol = left(false), rested_mol = left(true);
	MESSAGE("lost to the room in a minute: " << open_mol * 253.809e3 << " mg open, " << rested_mol * 253.809e3 << " mg under the resting flask");
	CHECK(rested_mol > 0.0);
	CHECK(rested_mol < 0.5 * open_mol);
}

TEST_CASE("resting: a flat floor wider than the mouth sits on its rim, its base's disc over the mouth facing the gas under it; with no iodine nothing deposits (Stage 437)") {
	auto l = open(false);
	ok(*l, R"({"do": "attach", "item": "beaker", "to": "small"})");
	ok(*l, R"({"do": "wait", "seconds": 30})");
	const lab::LabView view = l->view();
	CHECK(find(view, "beaker")->place == "on");
	CHECK(find(view, "beaker")->deposits.empty());
	ok(*l, R"({"do": "detach", "item": "beaker"})");
}

TEST_CASE("resting: saved and loaded with a flask resting, the lab goes on as it would have, digest for digest (Stage 437)") {
	auto l = open(true);
	ok(*l, R"({"do": "attach", "item": "flask", "to": "beaker"})");
	ok(*l, R"({"do": "wait", "seconds": 5})");
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	ok(*l, R"({"do": "wait", "seconds": 10})");
	ok(*again, R"({"do": "wait", "seconds": 10})");
	CHECK(again->digest() == l->digest());
	CHECK(find(again->view(), "flask")->place == "on");
}

// (Stage 437, test at a person's pace) the experiment on the screen: the burner put under the beaker, lit, its valve half
// open, the flask dropped on the beaker and "on its mouth" chosen, the clock sped up as a person does to watch: the flask
// drawn sunk in the beaker's mouth, its floor's crystals a print of their own grown from nothing (none leaves while the
// coat grows), the pass as the truth over them; lifted off, it stands on the bench with them
TEST_CASE("resting: the flask of ice water experiment at a person's pace: dropped on the warm beaker it rests sunk in its mouth, its floor takes a coat of crystals drawn on it, grown from nothing, frame by frame; the pass as the truth (Stage 437)") {
	namespace L = lab::optics_layout;
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/cold_flask.json");
	REQUIRE(static_cast<bool>(in));
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	auto ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto pause = [&](double seconds) {
		for (int k = 0; k < static_cast<int>(seconds * 60.0); ++k) {
			ui->frame(1.0 / 60.0);
		}
	};
	// the flask's deposit's body (ui_compose.cpp's id "flask/deposit/iodine"), a print whose strokes are each their own width
	const float tag = static_cast<float>(1 + (std::hash<std::string>{}("flask/deposit/iodine") % ((1u << 20) - 1)));
	const auto coat = [&](float rect[4]) {
		const lab::OpticsScene &scene = ui->optics();
		if (scene.table.empty()) {
			return 0;
		}
		const int count = static_cast<int>(scene.table[0]);
		for (int b = 0; b < count; ++b) {
			const size_t at = static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4;
			const float *form = &scene.table[at + static_cast<size_t>(L::FORM) * 4];
			if (scene.table[at + static_cast<size_t>(L::IDS) * 4] != tag || form[0] != 4.0f || form[3] > -0.5f) {
				continue;
			}
			const int start = static_cast<int>(scene.table[at + static_cast<size_t>(L::MORE) * 4] + 0.5f);
			const float n = scene.images[static_cast<size_t>(start) * 4];
			if (n < 0.0f) {
				std::copy_n(&scene.table[at + static_cast<size_t>(L::RECT) * 4], 4, rect);
				return static_cast<int>(-n);
			}
		}
		return 0;
	};
	float rect[4] = {};
	std::string missed;
	pause(1.5);
	REQUIRE_MESSAGE(lab::drag(*ui, "item:burner", "item:beaker", missed), missed);
	pause(1.5);
	REQUIRE_MESSAGE(lab::tap(*ui, "item:burner", missed), missed);
	pause(1.0);
	REQUIRE_MESSAGE(lab::tap(*ui, "valve:burner@0.5", missed), missed);
	pause(1.5);
	REQUIRE_MESSAGE(lab::drag(*ui, "item:flask", "item:beaker", missed), missed);
	pause(1.0);
	REQUIRE_MESSAGE(lab::tap(*ui, "panel:attach", missed), missed);
	pause(1.5);
	{
		const lab::LabView view = ui->lab().view();
		REQUIRE(find(view, "flask")->place == "on");
		// drawn sunk in the mouth: its floor under the beaker's top by the depth it sinks, a share of its height
		const std::vector<lab::a11y::Element> tree = ui->elements();
		const lab::a11y::Element *f = element(tree, "item:flask"), *b = element(tree, "item:beaker");
		REQUIRE(f != nullptr);
		REQUIRE(b != nullptr);
		const lab::glass::Vessel *g = lab::glass::find("round_flask", 250), *gb = lab::glass::find("beaker", 250);
		const double share = lab::glass::rests_at(*g, gb->mouth()) / g->height;
		MESSAGE("the flask's foot " << (f->y + f->h) - b->y << " px under the beaker's top, " << share * f->h << " px expected");
		CHECK(std::fabs((f->y + f->h) - b->y - share * f->h) < 2.0);
		CHECK(std::fabs((f->x + 0.5 * f->w) - (b->x + 0.5 * b->w)) < 2.0);
	}
	REQUIRE_MESSAGE(lab::tap(*ui, "speed:10", missed), missed);
	int was = coat(rect), most_new = 0, fewer = 0;
	for (int k = 0; k < 9 * 60; ++k) {
		ui->frame(1.0 / 60.0);
		const int now = coat(rect);
		fewer += now < was ? 1 : 0;
		most_new = std::max(most_new, now - was);
		was = now;
	}
	const lab::LabView view = ui->lab().view();
	const lab::ItemView *flask = find(view, "flask");
	REQUIRE(flask != nullptr);
	MESSAGE("after 90 s of the lab's: " << on(*flask) * 253.8e3 << " mg on the flask's floor; " << was << " crystals drawn, at most " << most_new << " come in a frame");
	CHECK(on(*flask, true) * 253.8e3 > 10.0);
	CHECK(was > 20);
	CHECK(fewer == 0);
	CHECK(most_new < 10);
	// the pass as the truth over the coat (a pixel in four each way, at most 150)
	// (Stage 441) the crystals themselves: the room's dew on the cold flask, in front of them, taken out of both. Its drops
	// are under a pixel here, read as the mist they are on the mean; the area's rays, an eighth of a pixel apart, meet each
	// drop, which is no truth of that mist (docs/TDD_441_CONDENSATION.md, Open)
	lab::OpticsScene scene = ui->optics();
	int dewed = 0;
	for (int b = 0; b < static_cast<int>(scene.table[0]); ++b) {
		const size_t at = static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4, form = at + static_cast<size_t>(L::FORM) * 4;
		if (scene.table[form] == 4.0f && scene.table[form + 3] < -1.5f) {
			scene.table[at + static_cast<size_t>(L::RECT) * 4] = -1.0e5f;
			++dewed;
		}
	}
	CHECK(dewed > 0);
	int compared = 0, over = 0, covered = 0;
	for (int y = static_cast<int>(rect[1]); y < static_cast<int>(rect[1] + rect[3]) && compared < 150; y += 4) {
		for (int x = static_cast<int>(rect[0]); x < static_cast<int>(rect[0] + rect[2]) && compared < 150; x += 4) {
			if (lab::optics_cover(scene, x, y) <= 0.0) {
				continue;
			}
			++covered;
			double shown[3], truth[3];
			lab::optics_truth(scene, x, y, shown);
			lab::optics_area_truth(scene, x, y, 8, truth);
			over += eye(shown, truth) >= lab::EYE_VISIBLE ? 1 : 0;
			++compared;
		}
	}
	MESSAGE(covered << " pixels of the coat, " << over << " over the eye's least");
	CHECK(covered > 0);
	CHECK(over * 20 <= compared);
	// picked up and put down on the bench: off the mouth, its crystals with it
	REQUIRE_MESSAGE(lab::drag(*ui, "item:flask", "square:40,22", missed), missed);
	pause(1.0);
	const lab::LabView off = ui->lab().view();
	CHECK(find(off, "flask")->place == "bench");
	CHECK(find(off, "beaker")->holds < 0);
	CHECK(on(*find(off, "flask")) > 0.0);
}
