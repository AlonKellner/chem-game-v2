// A stream as it is drawn (GAME_SPEC §12.3, A stream; Stage 172): from a lip round its shoulder, or from an outlet's
// tip, down onto the middle of the first surface under it; a vessel held by a command stands where a hand holds it.
#include "lab/contents.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/optics_trace.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

namespace L = lab::optics_layout;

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

struct Box {
	int body = -1;
	float x = 0, y = 0, w = 0, h = 0;
	float cx() const { return x + 0.5f * w; }
	float foot() const { return y + h; }
};

Box box(const lab::OpticsScene &scene, const std::string &id) {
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

// the last length of an item's stream (an outlet's, a powder's: a column in lengths)
Box last_length(const lab::OpticsScene &scene, const std::string &id) {
	Box out = box(scene, id + "~stream");
	for (int k = 1; k < 16; ++k) {
		const Box next = box(scene, id + "~stream" + std::to_string(k));
		out = next.body >= 0 ? next : out;
	}
	return out;
}

// A stream over a lip, one body (a path's shape): where on the screen its axis comes down and where it ends (pixels),
// its section where it leaves the lip and at its foot (cm), and whether it is one of a complex.
struct Fall {
	bool any = false, grouped = false;
	float axis = 0, land = 0, begins = 0;
	lab::trace::Radii leaves, foot;
	double reaches = 0.0; // (Stage 174) how far along its path past the lip it ends, cm
};
Fall fall(const lab::OpticsScene &scene, const std::string &id) {
	Fall out;
	const Box b = box(scene, id + "~stream");
	for (const lab::OpticsSection &s : scene.sections) {
		if (b.body < 0 || s.body != b.body || !(s.stream.a0 > 0.0)) {
			continue;
		}
		lab::trace::Shape shape;
		REQUIRE(lab::trace::stream(s.path, s.stream, shape, nullptr, s.to));
		const double cm_per_px = static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + b.body * L::BODY_VECS + L::FORM) * 4 + 1]);
		REQUIRE(cm_per_px > 0.0);
		// (the shape's frame: its origin under the middle of its box as seen, its foot on the box's)
		const chem::Point3 first = s.path.point(0.0), last = s.path.point(s.to); // (Stage 174: where it ends, its path's end or short of it)
		out.reaches = 100.0 * s.to - s.stream.leaves;
		out.any = true;
		out.axis = b.cx() + static_cast<float>((100.0 * last.x + shape.datum.x) / cm_per_px);
		out.land = b.foot() - static_cast<float>((100.0 * last.z + shape.datum.y) / cm_per_px);
		out.begins = b.cx() + static_cast<float>((100.0 * first.x + shape.datum.x) / cm_per_px);
		const lab::trace::Patch *surface = nullptr;
		for (const lab::trace::Patch &patch : shape.patches) {
			surface = surface == nullptr && patch.stream ? &patch : surface;
		}
		REQUIRE(surface != nullptr);
		const double leaves_z = 100.0 * s.path.point(s.stream.leaves / 100.0).z;
		out.leaves = lab::trace::stream_radii(*surface, s.stream.leaves, 0.0);
		out.foot = lab::trace::stream_radii(*surface, 100.0 * s.to - 2.0 * lab::trace::STREAM_TAPER, leaves_z - 100.0 * last.z);
		const double *lie = &scene.lies[static_cast<size_t>(b.body) * L::SHAPE_BLOCK * 4];
		out.grouped = lie[39] != 0.0;
	}
	return out;
}

// (a copy: the view it is asked of is most often a temporary, gone at the statement's end; a reference kept into
// it was read after it was freed, which the sanitizers' run on main found, Stage 179)
lab::ItemView item(const lab::LabView &view, const std::string &id) {
	for (const lab::ItemView &v : view.items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return lab::ItemView{};
}

// the demo's bottle of acid held over its beaker and turned, a thousandth of its tilt at a time, until its lip lets
// go: the tilt it does at
double lets_go(lab::Ui &ui) {
	must(ui, R"({"do": "hold", "item": "acid", "over": "beaker"})");
	for (double rate = 0.6; rate < 1.0; rate += 0.001) {
		must(ui, R"({"do": "pour", "from": "acid", "rate": )" + std::to_string(rate) + "}");
		ui.frame(1.0 / 60.0);
		const lab::ItemView acid = item(ui.lab().view(), "acid");
		if (acid.drips_ml_s > 0.0 || acid.pours_ml_s > 0.0) {
			return rate;
		}
	}
	FAIL("its lip never lets go");
	return 1.0;
}

// the row of a vessel's liquid's surface on its axis, as the scene lays it
float surface_row(const lab::OpticsScene &scene, const std::string &id) {
	const Box b = box(scene, id);
	REQUIRE(b.body >= 0);
	const double *lie = &scene.shapes_exact[static_cast<size_t>(b.body) * L::SHAPE_BLOCK * 4];
	const double cm_per_px = static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + b.body * L::BODY_VECS + L::FORM) * 4 + 1]);
	return b.foot() - static_cast<float>(lie[15] / cm_per_px);
}

} // namespace

TEST_CASE("stream: a vessel held by a command stands where a hand would hold it, and its stream comes round its shoulder down onto the middle of the liquid under it (Stage 172)") {
	auto ui = open("data/benches/demo.json");
	must(*ui, R"({"do": "pour", "from": "acid", "to": "flask", "ml": 60})"); // (some acid in the flask to land on)
	must(*ui, R"({"do": "hold", "item": "acid", "over": "flask"})");
	must(*ui, R"({"do": "pour", "from": "acid", "rate": 0.86})");
	for (int k = 0; k < 20; ++k) {
		ui->frame(1.0 / 60.0);
	}
	const lab::OpticsScene &scene = ui->optics();
	REQUIRE(item(ui->lab().view(), "acid").pours_ml_s > 0.0);
	const Box flask = box(scene, "flask"), bottle = box(scene, "acid");
	const Fall stream = fall(scene, "acid");
	REQUIRE(flask.body >= 0);
	REQUIRE(bottle.body >= 0);
	REQUIRE(stream.any);
	// its axis on the middle of the flask, down to the acid's surface in the flask and no further
	CHECK(std::fabs(stream.axis - flask.cx()) < 0.5f);
	CHECK(std::fabs(stream.land - surface_row(scene, "flask")) < 1.0f);
	// one body with the bottle's liquid: of the bottle's complex, begun within the bottle (under its surface, behind
	// its lip), with no piece of its own at the lip
	CHECK(scene.groups);
	CHECK(stream.grouped);
	CHECK(stream.begins > bottle.x);
	CHECK(stream.begins < bottle.x + bottle.w);
	CHECK(box(scene, "acid~lip").body < 0);
	// where it leaves: deeper than it is thick (as deep as the mouth is wet, as thick as the acid stands over the lip)
	const lab::ItemView acid = item(ui->lab().view(), "acid");
	CHECK(stream.leaves.a > 1.5 * stream.leaves.b);
	CHECK(2.0 * stream.leaves.b < acid.head_cm);
	CHECK(2.0 * stream.leaves.b > 0.9 * acid.head_cm * std::cos(std::max(acid.turn - 1.5707963267948966, 0.0)));
	// at its foot: a thread, about as thick as it is deep, its section a small part of what it left with
	CHECK(stream.foot.a < 1.5 * stream.foot.b);
	CHECK(stream.foot.a * stream.foot.b < 0.5 * stream.leaves.a * stream.leaves.b);
	// the pass's tracer follows every ray through the stream and the bottle's mouth as the truth's does (O9: its
	// stream_meet against the truth's stream_hit, in the bottle's complex)
	{
		const Box s = box(scene, "acid~stream");
		CHECK(lab::check_O9(scene, static_cast<int>(s.x) - 12, static_cast<int>(s.y) - 4, static_cast<int>(s.x + s.w) + 3, static_cast<int>(s.y + s.h) + 2, 1) == "");
	}
	// held upright again, no stream
	must(*ui, R"({"do": "pour", "from": "acid", "rate": 0})");
	for (int k = 0; k < 5; ++k) {
		ui->frame(1.0 / 60.0);
	}
	CHECK(box(ui->optics(), "acid~stream").body < 0);
	CHECK_FALSE(ui->optics().groups);
}

TEST_CASE("stream: into an empty vessel a stream comes down to its floor; onto a pile, to the pile's top (Stage 172)") {
	auto ui = open("data/benches/demo.json");
	must(*ui, R"({"do": "hold", "item": "acid", "over": "beaker"})");
	must(*ui, R"({"do": "pour", "from": "acid", "rate": 0.86})");
	for (int f = 0; f < 15; ++f) { // (Stage 174: a quarter of a second, its front's fall to the floor)
		ui->frame(1.0 / 60.0);
	}
	const lab::OpticsScene &scene = ui->optics();
	const Box beaker = box(scene, "beaker");
	const Fall stream = fall(scene, "acid");
	REQUIRE(beaker.body >= 0);
	REQUIRE(stream.any);
	CHECK(std::fabs(stream.axis - beaker.cx()) < 0.5f);
	// (what has landed is in it by now: within some rows of the floor, inside the glass's foot)
	const lab::glass::Vessel *g = lab::glass::find("beaker", item(ui->lab().view(), "beaker").nominal_ml);
	REQUIRE(g != nullptr);
	const float floor_row = beaker.foot() - static_cast<float>(g->floor * beaker.w / (2.0 * g->widest()));
	CHECK(stream.land <= floor_row + 0.5f);
	CHECK(stream.land > floor_row - 12.0f);
}

TEST_CASE("stream: an open burette's stream falls from its tip onto the middle of the liquid in the flask under it; shut, there is none (Stage 172)") {
	auto ui = open("data/benches/titration.json");
	must(*ui, R"({"do": "pour", "from": "acid", "to": "flask", "ml": 50})");
	must(*ui, R"({"do": "pour", "from": "base", "to": "burette", "ml": 40})");
	must(*ui, R"({"do": "attach", "item": "burette", "to": "flask"})");
	ui->frame(1.0 / 60.0);
	CHECK(box(ui->optics(), "burette~stream").body < 0);
	CHECK(item(ui->lab().view(), "burette").drains_ml_s == 0.0);
	must(*ui, R"({"do": "cap", "item": "burette", "to": 1})");
	for (int k = 0; k < 6; ++k) {
		ui->frame(1.0 / 60.0);
	}
	const lab::OpticsScene &scene = ui->optics();
	const lab::ItemView &burette = item(ui->lab().view(), "burette");
	CHECK(burette.drains_ml_s > 0.2);
	CHECK(burette.drains_ml_s < 2.0); // (its 50 mL in some 80 s)
	const Box tap = box(scene, "burette"), flask = box(scene, "flask"), first = box(scene, "burette~stream"), last = last_length(scene, "burette");
	REQUIRE(first.body >= 0);
	CHECK(std::fabs(first.cx() - tap.cx()) < 0.5f); // from its tip, on its axis
	CHECK(std::fabs(first.y - tap.foot()) < 1.0f);
	CHECK(std::fabs(last.cx() - flask.cx()) < 1.0f); // which stands over the flask's
	CHECK(first.w <= 3.0f); // a fine bore's thread
	{
		// (Stage 174) so fine and so fast a thread breaks before it lands: its column ends where it breaks, some
		// centimetres under the tip, and from there on its drops, down to the base's surface in the flask
		const double cm_per_px = static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + first.body * L::BODY_VECS + L::FORM) * 4 + 1]);
		const float surface = surface_row(scene, "flask");
		REQUIRE(burette.breaks_cm > 0.5);
		CHECK(std::fabs(last.foot() - (tap.foot() + static_cast<float>(burette.breaks_cm / cm_per_px))) < 1.5f);
		CHECK(last.foot() < surface - 4.0f);
		int broken = 0;
		float was = last.foot() - 1.0f, lowest = 0.0f;
		for (int k = 0; k < 16; ++k) {
			const Box ball = box(scene, "burette~broken" + std::to_string(k));
			if (ball.body < 0) {
				break;
			}
			++broken;
			CHECK(std::fabs(ball.cx() - flask.cx()) < 1.0f);
			CHECK(ball.y > was); // each lower than the one after it
			CHECK(ball.foot() <= surface + 0.5f);
			was = ball.y;
			lowest = ball.foot();
		}
		CHECK(broken >= 3);
		// (to the surface, or as far as the drops drawn reach)
		CHECK((broken == 16 || lowest > surface - 12.0f));
	}
	must(*ui, R"({"do": "cap", "item": "burette", "to": 0})");
	ui->frame(1.0 / 60.0);
	ui->frame(1.0 / 60.0);
	CHECK(box(ui->optics(), "burette~stream").body < 0);
	for (int f = 0; f < 20; ++f) { // (Stage 174: its last has its fall)
		ui->frame(1.0 / 60.0);
	}
	CHECK(box(ui->optics(), "burette~tail0").body < 0);
	CHECK(box(ui->optics(), "burette~broken0").body < 0);
}

TEST_CASE("stream: a dripping burette's drop hangs at its tip, a ball of what is owed that grows; the drop that has left is under it by its fall, and lands on the flask's surface (Stage 174)") {
	auto ui = open("data/benches/titration.json");
	must(*ui, R"({"do": "pour", "from": "acid", "to": "flask", "ml": 50})");
	must(*ui, R"({"do": "pour", "from": "base", "to": "burette", "ml": 40})");
	must(*ui, R"({"do": "attach", "item": "burette", "to": "flask"})");
	must(*ui, R"({"do": "cap", "item": "burette", "to": 0.2})");
	float widest = 0.0f, was = 0.0f;
	int hung = 0, fell = 0, grew = 0;
	for (int f = 0; f < 240; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::OpticsScene &scene = ui->optics();
		const lab::ItemView burette = item(ui->lab().view(), "burette");
		const Box tap = box(scene, "burette"), hangs = box(scene, "burette~drop"), falls = box(scene, "burette~drop1");
		CHECK(box(scene, "burette~stream").body < 0); // no stream
		if (burette.hangs_ml > 0.0) {
			REQUIRE(hangs.body >= 0);
			++hung;
			// at its tip, on its axis; a ball of what is owed (no smaller than a pixel and a tenth)
			CHECK(std::fabs(hangs.cx() - tap.cx()) < 0.6f);
			// (a path's body's box: as wide as the ball, and its radius more above and below it)
			const double cm_per_px = static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + hangs.body * L::BODY_VECS + L::FORM) * 4 + 1]);
			const double across = 2.0 * std::cbrt(0.75 * burette.hangs_ml / 3.14159265358979) / cm_per_px;
			CHECK(hangs.w == doctest::Approx(std::max(across, 1.1) * 1.02).epsilon(0.08));
			CHECK(hangs.h == doctest::Approx(2.0 * hangs.w).epsilon(0.02));
			CHECK(std::fabs(hangs.y + 0.5f * hangs.w - tap.foot()) < 1.0f);
			grew += hangs.w > was + 1e-4f ? 1 : 0;
			was = hangs.w;
			widest = std::max(widest, hangs.w);
		} else {
			CHECK(hangs.body < 0);
			was = 0.0f;
		}
		if (!burette.falling.empty()) {
			REQUIRE(falls.body >= 0);
			++fell;
			// under the tip by what it has fallen, g t^2 / 2, and not past the surface it lands on
			const double cm_per_px = static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + falls.body * L::BODY_VECS + L::FORM) * 4 + 1]);
			const float fallen = static_cast<float>(0.5 * 980.665 * burette.falling[0].since_s * burette.falling[0].since_s / cm_per_px);
			const float surface = surface_row(scene, "flask");
			// (its box: its radius more above and below the ball)
			CHECK(falls.foot() - 0.5f * falls.w <= surface + 1.0f);
			if (tap.foot() + fallen + falls.w < surface - 1.0f) {
				CHECK(std::fabs(falls.y + 0.5f * falls.w - (tap.foot() + fallen)) < 1.5f);
			}
			CHECK(std::fabs(falls.cx() - tap.cx()) < 0.6f);
		} else {
			CHECK(falls.body < 0);
		}
	}
	CHECK(hung > 150);
	CHECK(grew > 100); // it grows frame by frame
	CHECK(fell >= 3); // and is seen on its way down
	CHECK(widest > 2.0f); // a drop of a twentieth of a millilitre, some 4 mm across: two pixels and more
	CHECK(widest < 5.0f);
	// the pass follows a drop's rays as the truth does (O9)
	const lab::OpticsScene &scene = ui->optics();
	const Box hangs = box(scene, "burette~drop");
	if (hangs.body >= 0) {
		CHECK(lab::check_O9(scene, static_cast<int>(hangs.x) - 2, static_cast<int>(hangs.y) - 2, static_cast<int>(hangs.x + hangs.w) + 3, static_cast<int>(hangs.y + hangs.h) + 3, 1) == "");
	}
}

TEST_CASE("stream: a hand's weak stream breaks before it lands, its lower part drops down to the surface; a strong one runs whole (Stage 174)") {
	auto ui = open("data/benches/demo.json");
	must(*ui, R"({"do": "hold", "item": "acid", "over": "beaker"})");
	// turned a little at a time, each held a quarter of a second (its front's fall): from nothing, through drops, to the
	// weakest stream, and on
	bool weak_seen = false, strong_seen = false;
	double weakest = 1.0e9;
	for (double rate = 0.6; rate < 1.0 && !strong_seen; rate += weak_seen ? 0.01 : 0.002) {
		must(*ui, R"({"do": "pour", "from": "acid", "rate": )" + std::to_string(rate) + "}");
		for (int f = 0; f < 15; ++f) {
			ui->frame(1.0 / 60.0);
		}
		const lab::OpticsScene &scene = ui->optics();
		const lab::ItemView acid = item(ui->lab().view(), "acid");
		const Fall stream = fall(scene, "acid");
		if (!(acid.pours_ml_s > 0.0)) {
			// in drops, or not yet: no stream, but what stands out over the lip toward the next drop
			CHECK((!stream.any || stream.reaches <= acid.capillary_cm * (1.0 + 1.0e-9)));
			continue;
		}
		REQUIRE(stream.any);
		weakest = std::min(weakest, acid.pours_ml_s);
		const float surface = surface_row(scene, "beaker");
		const Box first = box(scene, "acid~broken0");
		if (first.body >= 0) {
			// its stream ends over the surface, and its drops go on from there, on its axis, no lower than the surface
			weak_seen = true;
			CHECK(stream.land < surface - 1.0f);
			CHECK(std::fabs(first.cx() - stream.axis) < 0.6f);
			CHECK(first.y + 0.5f * first.w >= stream.land - 1.0f);
			CHECK(first.foot() - 0.5f * first.w <= surface + 1.0f);
		} else {
			CHECK(std::fabs(stream.land - surface) < 2.5f); // whole: down to the surface (which rises under it)
			strong_seen = strong_seen || acid.pours_ml_s > 20.0;
		}
	}
	MESSAGE("the weakest stream " << weakest << " mL/s");
	CHECK(weak_seen);
	CHECK(strong_seen);
	CHECK(weakest > 1.0); // (under its lip's stream's rate it was drops)
	CHECK(weakest < 4.0);
}

TEST_CASE("stream: what a lip's law owes its next drop stands out over the lip, one body with its vessel's liquid, the further the nearer the drop is to whole and no further than its liquid's own length; no ball hangs there; a drop that has left is in the air under it, over the middle of the beaker (Stage 174)") {
	auto ui = open("data/benches/demo.json");
	lets_go(*ui);
	int stood = 0, fell = 0, sank = 0;
	double furthest = 0.0, capillary = 0.0;
	float drop_was = 0.0f;
	double since_was = 0.0;
	for (int f = 0; f < 600; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::OpticsScene &scene = ui->optics();
		const lab::ItemView acid = item(ui->lab().view(), "acid");
		REQUIRE(acid.pours_ml_s == 0.0); // in drops all the while
		capillary = acid.capillary_cm;
		CHECK(box(scene, "acid~drop").body < 0); // no ball at the lip
		const Fall out = fall(scene, "acid");
		if (acid.hangs_ml > 0.0) {
			REQUIRE(out.any);
			++stood;
			CHECK(out.grouped);
			CHECK(out.reaches == doctest::Approx(std::min(acid.hangs_ml / acid.drop_ml, 1.0) * acid.capillary_cm).epsilon(1.0e-6));
			furthest = std::max(furthest, out.reaches);
		} else {
			CHECK_FALSE(out.any);
		}
		const Box falls = box(scene, "acid~drop1");
		if (!acid.falling.empty()) {
			REQUIRE(falls.body >= 0);
			++fell;
			CHECK(std::fabs(falls.cx() - box(scene, "beaker").cx()) < 1.5f);
			CHECK(falls.foot() - 0.5f * falls.w <= surface_row(scene, "beaker") + 1.0f);
			if (acid.falling[0].since_s > since_was && since_was > 0.0) {
				sank += falls.y > drop_was ? 1 : 0; // the same drop, a frame on: lower
			}
			drop_was = falls.y;
			since_was = acid.falling[0].since_s;
		} else {
			CHECK(falls.body < 0);
			since_was = 0.0;
		}
	}
	MESSAGE("stood out " << stood << " frames, at the most " << furthest << " cm of the liquid's " << capillary << "; a drop in the air " << fell << " frames");
	CHECK(stood > 300);
	CHECK(fell >= 6);
	CHECK(sank >= fell / 2);
	CHECK(furthest > 0.7 * capillary);
	CHECK(furthest <= capillary * (1.0 + 1.0e-9));
	// the pass follows its rays as the truth does (O9)
	const lab::OpticsScene &scene = ui->optics();
	// (with the bottle's mouth about it: it stands at the bottle's rim, where some rays graze the meeting of the rim's
	// own surfaces and are told apart by a last digit, which O9 lets one ray in a hundred be; by itself, some pixels,
	// those are 8 of 756, every one of them the bottle's glass's and none the liquid's)
	const Box body = box(scene, "acid~stream");
	if (body.body >= 0) {
		CHECK(lab::check_O9(scene, static_cast<int>(body.x) - 40, static_cast<int>(body.y) - 30, static_cast<int>(body.x + body.w) + 6, static_cast<int>(body.y + body.h) + 12, 1) == "");
	}
	CHECK_FALSE(ui->lab().failed());
}

TEST_CASE("stream: a hand's stream begins at the lip and its front falls to the surface frame by frame; stopped, it ends at the lip and what of it is in the air falls on from its top, its foot on the surface as it was, until its last has landed (Stage 174)") {
	auto ui = open("data/benches/demo.json");
	const double at = lets_go(*ui);
	must(*ui, R"({"do": "pour", "from": "acid", "rate": )" + std::to_string(at + 0.05) + "}");
	float was = 0.0f, axis = 0.0f;
	int in_air = 0, landed = -1;
	for (int f = 0; f < 60; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::OpticsScene &scene = ui->optics();
		const lab::ItemView acid = item(ui->lab().view(), "acid");
		REQUIRE(acid.pours_ml_s > 8.0); // a stream that runs whole
		const Fall stream = fall(scene, "acid");
		REQUIRE(stream.any);
		CHECK(stream.grouped);
		const float surface = surface_row(scene, "beaker");
		CHECK(stream.land <= surface + 1.5f);
		if (landed < 0 && stream.land < surface - 1.5f) {
			// its front in the air: lower at every frame, and under its lip by no more than a fall from there in the time
			// (at the most a metre a second as it left)
			++in_air;
			CHECK(stream.land > was + 0.5f);
			REQUIRE(acid.streamed.size() == 1);
			const double seconds = acid.streamed[0].began_s;
			CHECK(stream.reaches <= 100.0 * seconds + 0.5 * 980.665 * seconds * seconds + 1.0e-6);
			CHECK(stream.reaches >= 0.5 * 980.665 * seconds * seconds);
		} else if (landed < 0) {
			landed = f;
		} else {
			CHECK(std::fabs(stream.land - surface) < 1.5f); // landed: on the surface from then on
		}
		was = stream.land;
		axis = stream.axis;
	}
	MESSAGE("its front in the air " << in_air << " frames");
	CHECK(in_air >= 3);
	REQUIRE(landed > 0);
	CHECK(landed < 20);
	// the pass follows a stream cut short as the truth does (O9): begun again, its front a few frames down
	must(*ui, R"({"do": "pour", "from": "acid", "rate": )" + std::to_string(at - 0.05) + "}");
	for (int f = 0; f < 40; ++f) {
		ui->frame(1.0 / 60.0);
	}
	CHECK(item(ui->lab().view(), "acid").streamed.empty());
	must(*ui, R"({"do": "pour", "from": "acid", "rate": )" + std::to_string(at + 0.05) + "}");
	for (int f = 0; f < 3; ++f) {
		ui->frame(1.0 / 60.0);
	}
	{
		const lab::OpticsScene &scene = ui->optics();
		const Fall cut = fall(scene, "acid");
		REQUIRE(cut.any);
		CHECK(cut.land < surface_row(scene, "beaker") - 3.0f);
		const Box body = box(scene, "acid~stream");
		CHECK(lab::check_O9(scene, static_cast<int>(body.x) - 2, static_cast<int>(body.y) - 2, static_cast<int>(body.x + body.w) + 3, static_cast<int>(body.y + body.h) + 3, 1) == "");
	}
	for (int f = 0; f < 40; ++f) {
		ui->frame(1.0 / 60.0);
	}
	// stopped at the lip: nothing passes
	must(*ui, R"({"do": "pour", "from": "acid", "rate": )" + std::to_string(at - 0.05) + "}");
	int tails = 0, sank = 0;
	bool gone = false;
	float top_was = 0.0f;
	for (int f = 0; f < 40; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::OpticsScene &scene = ui->optics();
		const lab::ItemView acid = item(ui->lab().view(), "acid");
		CHECK(acid.pours_ml_s == 0.0);
		CHECK(box(scene, "acid~stream").body < 0); // nothing at the lip
		const Box tail = box(scene, "acid~tail0");
		if (tail.body >= 0) {
			CHECK_FALSE(gone);
			++tails;
			const float surface = surface_row(scene, "beaker");
			// its top goes down (from its shoulder's foot, once its last is round the shoulder: a frame or two)
			CHECK(tail.y > top_was - 0.01f);
			sank += tail.y > top_was + 0.5f ? 1 : 0;
			CHECK(std::fabs(tail.cx() - axis) < 0.8f); // on the axis its stream fell on
			CHECK(std::fabs(tail.foot() - surface) < 2.0f + tail.w); // its foot on the surface still (its box: its width more about it)
			if (tails == 1) {
				CHECK(tail.h > 20.0f); // a frame after it ended its top has not gone far: most of its fall is in the air still
			}
			top_was = tail.y;
			if (tails == 2) {
				CHECK(lab::check_O9(scene, static_cast<int>(tail.x) - 2, static_cast<int>(tail.y) - 2, static_cast<int>(tail.x + tail.w) + 3, static_cast<int>(tail.y + tail.h) + 3, 1) == "");
			}
		} else {
			gone = gone || tails > 0;
		}
	}
	MESSAGE("its last in the air " << tails << " frames, lower at " << sank << " of them");
	CHECK(tails >= 3);
	CHECK(sank >= tails - 2);
	CHECK(gone);
	CHECK_FALSE(ui->lab().failed());
}

TEST_CASE("stream: a burette opened wide: its stream's front falls from its tip toward the flask's surface, its column and then the drops it breaks into; shut, it ends at the tip and its last falls on from its top (Stage 174)") {
	auto ui = open("data/benches/titration.json");
	must(*ui, R"({"do": "pour", "from": "acid", "to": "flask", "ml": 50})");
	must(*ui, R"({"do": "pour", "from": "base", "to": "burette", "ml": 40})");
	must(*ui, R"({"do": "attach", "item": "burette", "to": "flask"})");
	ui->frame(1.0 / 60.0);
	must(*ui, R"({"do": "cap", "item": "burette", "to": 1})");
	// the lowest of it: its column's foot, or its lowest drop's
	const auto lowest = [](const lab::OpticsScene &scene) {
		float low = last_length(scene, "burette").body >= 0 ? last_length(scene, "burette").foot() : 0.0f;
		for (int k = 0; k < 16; ++k) {
			const Box ball = box(scene, "burette~broken" + std::to_string(k));
			low = ball.body >= 0 ? std::max(low, ball.foot() - 0.5f * ball.w) : low;
		}
		return low;
	};
	float was = 0.0f, came_to = 0.0f, surface = 0.0f;
	int in_air = 0, landed = -1;
	for (int f = 0; f < 40; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::OpticsScene &scene = ui->optics();
		const float low = lowest(scene);
		surface = surface_row(scene, "flask");
		if (!(low > 0.0f)) {
			CHECK(landed < 0); // (not yet two pixels of it)
			continue;
		}
		CHECK(low <= surface + 1.5f);
		CHECK(low > box(scene, "burette").foot());
		if (landed < 0 && low > was + 0.5f) {
			++in_air; // its front, lower at every frame
			came_to = low;
		} else if (landed < 0) {
			landed = f; // down: from here its lowest drop is the one nearest the surface, as they come
		}
		was = low;
	}
	MESSAGE("its front in the air " << in_air << " frames, down to " << surface - came_to << " px over the surface (its drops that far apart)");
	CHECK(in_air >= 3);
	REQUIRE(landed > 0);
	CHECK(landed < 20);
	CHECK(came_to > surface - 40.0f);
	must(*ui, R"({"do": "cap", "item": "burette", "to": 0})");
	int tails = 0, falling = 0;
	bool gone = false;
	float top_was = 0.0f;
	for (int f = 0; f < 40; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::OpticsScene &scene = ui->optics();
		CHECK(box(scene, "burette~stream").body < 0); // nothing at the tip
		const Box tail = box(scene, "burette~tail0");
		const bool any = tail.body >= 0 || box(scene, "burette~broken0").body >= 0;
		if (tail.body >= 0) {
			++tails;
			CHECK(tail.y > top_was + 0.5f); // its top goes down
			CHECK(tail.y > box(scene, "burette").foot());
			top_was = tail.y;
		}
		CHECK_FALSE((gone && any));
		falling += any ? 1 : 0;
		gone = gone || (falling > 0 && !any);
	}
	MESSAGE("its last in the air " << falling << " frames, its column " << tails);
	CHECK(tails >= 1);
	CHECK(falling >= 2);
	CHECK(gone);
	CHECK_FALSE(ui->lab().failed());
}
