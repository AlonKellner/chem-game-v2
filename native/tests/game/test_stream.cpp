// A stream as it is drawn (GAME_SPEC §12.3, A stream; Stage 172): from a lip round its shoulder, or from an outlet's
// tip, down onto the middle of the first surface under it; a vessel held by a command stands where a hand holds it.
#include "lab/contents.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/optics_trace.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cmath>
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
};
Fall fall(const lab::OpticsScene &scene, const std::string &id) {
	Fall out;
	const Box b = box(scene, id + "~stream");
	for (const lab::OpticsSection &s : scene.sections) {
		if (b.body < 0 || s.body != b.body || !(s.stream.a0 > 0.0)) {
			continue;
		}
		lab::trace::Shape shape;
		REQUIRE(lab::trace::stream(s.path, s.stream, shape));
		const double cm_per_px = static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + b.body * L::BODY_VECS + L::FORM) * 4 + 1]);
		REQUIRE(cm_per_px > 0.0);
		// (the shape's frame: its origin under the middle of its box as seen, its foot on the box's)
		const chem::Point3 first = s.path.point(0.0), last = s.path.point(s.path.length());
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
		out.foot = lab::trace::stream_radii(*surface, 100.0 * s.path.length() - 2.0 * lab::trace::STREAM_TAPER, leaves_z - 100.0 * last.z);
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
	ui->frame(1.0 / 60.0);
	ui->frame(1.0 / 60.0);
	const lab::OpticsScene &scene = ui->optics();
	const Box beaker = box(scene, "beaker");
	const Fall stream = fall(scene, "acid");
	REQUIRE(beaker.body >= 0);
	REQUIRE(stream.any);
	CHECK(std::fabs(stream.axis - beaker.cx()) < 0.5f);
	// (its first drops are in it by now: within a few rows of the floor, inside the glass's foot)
	const lab::glass::Vessel *g = lab::glass::find("beaker", item(ui->lab().view(), "beaker").nominal_ml);
	REQUIRE(g != nullptr);
	const float floor_row = beaker.foot() - static_cast<float>(g->floor * beaker.w / (2.0 * g->widest()));
	CHECK(stream.land <= floor_row + 0.5f);
	CHECK(stream.land > floor_row - 4.0f);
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
	// turned a little at a time: from nothing, through drops, to the weakest stream, and on
	bool weak_seen = false, strong_seen = false;
	double weakest = 1.0e9;
	for (double rate = 0.6; rate < 1.0 && !strong_seen; rate += 0.002) {
		must(*ui, R"({"do": "pour", "from": "acid", "rate": )" + std::to_string(rate) + "}");
		ui->frame(1.0 / 60.0);
		ui->frame(1.0 / 60.0);
		const lab::OpticsScene &scene = ui->optics();
		const lab::ItemView acid = item(ui->lab().view(), "acid");
		const Fall stream = fall(scene, "acid");
		if (!(acid.pours_ml_s > 0.0)) {
			CHECK_FALSE(stream.any); // in drops, or not yet: no stream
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
			CHECK(std::fabs(stream.land - surface) < 1.5f); // whole: down to the surface
			strong_seen = strong_seen || acid.pours_ml_s > 20.0;
		}
	}
	MESSAGE("the weakest stream " << weakest << " mL/s");
	CHECK(weak_seen);
	CHECK(strong_seen);
	CHECK(weakest > 1.0); // (under its lip's stream's rate it was drops)
	CHECK(weakest < 4.0);
}
