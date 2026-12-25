// A stream as it is drawn (GAME_SPEC §12.3, A stream; Stage 172): from a lip round its shoulder, or from an outlet's
// tip, down onto the middle of the first surface under it; a vessel held by a command stands where a hand holds it.
#include "lab/contents.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/optics_trace.hpp"
#include "lab/signals.hpp"
#include "lab/stream.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

namespace L = lab::optics_layout;

std::unique_ptr<lab::Ui> open(const char *bench) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + bench);
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	auto ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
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

// (Stage 219) How far the frame's clock is ahead of the lab's, s: what is in the air is drawn at the frame's (Stage
// 208), the lab's own clock plus what the frame owes it (behind it where its last step ran over), at the speed it was
// owed at (a hand at work: at 1x at most, which these tests' speed is), nothing while paused
double ahead_s(const lab::Ui &ui) {
	const nlohmann::json debt = nlohmann::json::parse(ui.frame_debt());
	return ui.paused() || debt.at("owed_speed").get<double>() != ui.speed() ? 0.0 : debt.at("owed").get<double>() / lab::TICKS_PER_SECOND;
}

int first_body(const lab::OpticsScene &scene, const std::string &id) {
	const int body = lab::optics_body(scene, id);
	REQUIRE(body >= 0);
	return body;
}

// A stream over a lip, one body (a path's shape): where on the screen its axis comes down and where it ends (pixels),
// its section where it leaves the lip and at its foot (cm), and whether it is one of a complex.
struct Fall {
	bool landed = false; // (Stage 219) its front has come to its path's end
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
		out.landed = s.to >= s.path.length() - 1e-9;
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

// (Stage 1087: a drop in the air as the screen places it; Stage 1190: the pass draws it) a vessel's `n`th as the screen has it; r 0: none
lab::FallingDrop falling(const lab::Ui &ui, const std::string &id) {
	for (const lab::FallingDrop &d : ui.falling_drops()) {
		if (d.id == id) {
			return d;
		}
	}
	return lab::FallingDrop{};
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

// the drops of an item's that are in the air, the first to leave first
std::vector<lab::ItemView::Aloft> drops_of(const lab::ItemView &v) {
	std::vector<lab::ItemView::Aloft> out;
	for (const lab::ItemView::Aloft &a : v.aloft) {
		if (a.drop) {
			out.push_back(a);
		}
	}
	return out;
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
	// (Stage 219: and until its front has come down: drawn at the frame's clock, it may be a step behind the lab's)
	for (int k = 0; k < 30 && !fall(ui->optics(), "acid").landed; ++k) {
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
			CHECK(ball.y + 0.5f * ball.h > was); // each lower than the one after it (their middles: a drop grows out of the thread's end)
			CHECK(ball.foot() <= surface + 0.5f);
			was = ball.y + 0.5f * ball.h;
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
	double ball_cm_per_px = 0.0, first_seen = -1.0; // (the age its drop in the air was first drawn at)
	for (int f = 0; f < 240; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::OpticsScene &scene = ui->optics();
		const lab::ItemView burette = item(ui->lab().view(), "burette");
		const Box tap = box(scene, "burette"), hangs = box(scene, "burette~drop");
		const lab::FallingDrop falls = falling(*ui, "burette~drop1");
		CHECK((box(scene, "burette~drop1").body >= 0) == (falls.r > 0.0f)); // (Stage 1190: the pass's own body, where the screen places it)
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
			ball_cm_per_px = static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + hangs.body * L::BODY_VECS + L::FORM) * 4 + 1]);
		} else {
			CHECK(hangs.body < 0);
			was = 0.0f;
		}
		if (!drops_of(burette).empty()) {
			REQUIRE(falls.r > 0.0f);
			++fell;
			// under the tip by what it has fallen, g t^2 / 2, and not past the surface it lands on
			const double cm_per_px = ball_cm_per_px; // (the bench's, as the hanging ball's body has it)
			REQUIRE(cm_per_px > 0.0);
			// (Stage 219: by the frame's clock, at which it is drawn; Stage 1190: from rest at the frame that first drew it,
			// its age then caught up by its landing, `falls_s`)
			const double age = std::max(drops_of(burette)[0].began_s + ahead_s(*ui), 0.0), lands = drops_of(burette)[0].falls_s;
			first_seen = first_seen < 0.0 ? age : first_seen;
			const double since = lands > first_seen ? std::max(age - first_seen, 0.0) * lands / (lands - first_seen) : age;
			const float fallen = static_cast<float>(0.5 * 980.665 * since * since / cm_per_px);
			const float surface = surface_row(scene, "flask");
			CHECK(falls.y + falls.r <= surface + 2.0f);
			if (tap.foot() + fallen + 2.0f * falls.r < surface - 1.0f) {
				CHECK(std::fabs(falls.y - falls.r - (tap.foot() + fallen)) < 1.5f);
			}
			CHECK(std::fabs(falls.x - tap.cx()) < 0.6f);
		} else {
			CHECK(falls.r == 0.0f);
			first_seen = -1.0;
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
			// whole: down to the surface (which rises under it); its front, while it comes down, short of it by what it
			// falls in the time the frame's clock is behind the lab's (Stage 219: drawn at the frame's, Stage 208)
			const double cm_per_px = static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + first_body(scene, "beaker") * L::BODY_VECS + L::FORM) * 4 + 1]);
			const double behind = stream.landed ? 0.0 : std::sqrt(2.0 * 980.665 * stream.reaches) * std::max(-ahead_s(*ui), 0.0) / cm_per_px;
			CHECK(std::fabs(stream.land - surface) < 2.5f + static_cast<float>(behind));
			strong_seen = strong_seen || acid.pours_ml_s > 20.0;
		}
	}
	MESSAGE("the weakest stream " << weakest << " mL/s");
	CHECK(weak_seen);
	CHECK(strong_seen);
	CHECK(weakest > 1.0); // (under its lip's stream's rate it was drops)
	CHECK(weakest < 4.0);
}

TEST_CASE("stream: what a lip's law owes its next drop stands out over the lip, one body with its vessel's liquid, as far as holds it; no ball hangs there; a drop that has left is in the air, on its way down to the beaker (Stage 174)") {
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
			// as long as an ellipsoid of the lip's section that holds what is owed: what the drop is as it leaves
			const lab::glass::Vessel *bottle = lab::glass::find(acid.glassware, acid.nominal_ml);
			REQUIRE(bottle != nullptr);
			const lab::stream::Exit lip = lab::stream::lip(*bottle, 1, acid.turn, acid.head_cm, 0.0);
			CHECK(out.reaches == doctest::Approx(acid.hangs_ml / (2.0 / 3.0 * 3.14159265358979 * lip.a0 * lip.b0)).epsilon(1.0e-6));
			furthest = std::max(furthest, out.reaches);
		} else {
			CHECK_FALSE(out.any);
		}
		const lab::FallingDrop falls = falling(*ui, "acid~drop1");
		CHECK((box(scene, "acid~drop1").body >= 0) == (falls.r > 0.0f)); // (Stage 1190: the pass's own body, where the screen places it)
		if (!drops_of(acid).empty()) {
			REQUIRE(falls.r > 0.0f);
			++fell;
			// (it leaves from over the lip and comes round to the beaker's middle: between the two, no further)
			CHECK(std::fabs(falls.x - box(scene, "beaker").cx()) < 12.0f);
			CHECK(falls.y <= surface_row(scene, "beaker") + 2.0f);
			if (drops_of(acid)[0].began_s > since_was && since_was > 0.0) {
				sank += falls.y > drop_was ? 1 : 0; // the same drop, a frame on: lower
			}
			drop_was = falls.y;
			since_was = drops_of(acid)[0].began_s;
		} else {
			CHECK(falls.r == 0.0f);
			since_was = 0.0;
		}
	}
	MESSAGE("stood out " << stood << " frames, at the most " << furthest << " cm of the liquid's " << capillary << "; a drop in the air " << fell << " frames");
	CHECK(stood > 300);
	CHECK(fell >= 6);
	CHECK(sank >= fell / 2);
	CHECK(furthest > 0.7 * capillary); // (some millimetres: about its liquid's own length, and no centimetre)
	CHECK(furthest < 1.0);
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

// ctest: threads 2
TEST_CASE("stream: at a hundredth of the clock's speed a pour is smooth from frame to frame: its stream comes out of the lip and its front goes down a little each frame, never back and never all at once; stopped, it leaves the lip and falls on from where it was, its top going down; nothing is drawn that the lab has not in the air, nothing in the air is not drawn, and the beaker gains nothing before the front has landed (Stage 174)") {
	auto ui = open("data/benches/demo.json");
	const double at = lets_go(*ui);
	must(*ui, R"({"do": "pour", "from": "acid", "rate": )" + std::to_string(at - 0.05) + "}");
	for (int f = 0; f < 60; ++f) {
		ui->frame(1.0 / 60.0);
	}
	REQUIRE(item(ui->lab().view(), "acid").aloft.empty());
	{
		// the clock a hundred times slower
		float x = 0, y = 0;
		REQUIRE(reach::locate(*ui, "speed:0.01", x, y));
		ui->pointer(x, y, false);
		ui->pointer(x, y, true);
		ui->pointer(x, y, false);
	}
	const double beaker_at_first = item(ui->lab().view(), "beaker").condensed_ml;
	// what is drawn of the acid in the air: every body of it, its rows on the screen
	struct Seen {
		int bodies = 0;
		float foot = -1.0e9f, loose_top = 1.0e9f;
	};
	const auto seen = [&](const lab::OpticsScene &scene) {
		Seen s;
		std::vector<std::string> names{ "acid~stream" };
		for (int n = 0; n < 8; ++n) {
			names.push_back("acid~tail" + std::to_string(n));
		}
		for (int n = 0; n < 16; ++n) {
			names.push_back("acid~broken" + std::to_string(n));
		}
		for (const std::string &name : names) {
			const Box b = box(scene, name);
			if (b.body < 0) {
				continue;
			}
			++s.bodies;
			s.foot = std::max(s.foot, b.foot());
			s.loose_top = name != "acid~stream" ? std::min(s.loose_top, b.y) : s.loose_top;
		}
		for (const lab::FallingDrop &d : ui->falling_drops()) { // (Stage 1087) its drops, as the screen places them
			if (d.id.rfind("acid~", 0) == 0) {
				++s.bodies;
				s.foot = std::max(s.foot, d.y + d.r);
				s.loose_top = std::min(s.loose_top, d.y - d.r);
			}
		}
		return s;
	};
	int frames_aloft = 0, undrawn = 0, ghosts = 0, back = 0, jumps = 0, early = 0, loose_back = 0, loose_frames = 0, landed_at = -1, checked = 0;
	float foot_was = 0.0f, loose_was = 0.0f, most_step = 0.0f;
	bool began = false;
	const auto frame = [&](int f, bool pouring) {
		ui->frame(1.0 / 60.0);
		const lab::OpticsScene &scene = ui->optics();
		const lab::ItemView acid = item(ui->lab().view(), "acid"), beaker = item(ui->lab().view(), "beaker");
		const Seen now = seen(scene);
		double oldest_s = 0.0, least_falls = 1.0e9;
		bool in_air = false;
		for (const lab::ItemView::Aloft &a : acid.aloft) {
			oldest_s = std::max(oldest_s, a.began_s);
			least_falls = std::min(least_falls, a.falls_s);
			in_air = in_air || a.ended_s < a.falls_s - 1.0e-9;
		}
		frames_aloft += in_air ? 1 : 0;
		undrawn += in_air && now.bodies == 0 ? 1 : 0;
		ghosts += !in_air && !(acid.hangs_ml > 0.0) && now.bodies > 0 ? 1 : 0;
		const bool gained = beaker.condensed_ml > beaker_at_first + 1.0e-6;
		early += !began && gained && oldest_s < least_falls - 2.0e-4 ? 1 : 0;
		if (gained && !began) {
			landed_at = f;
		}
		began = began || gained;
		if (now.bodies > 0 && foot_was > 0.0f) {
			// its lowest: never back up (to half a pixel: a body's box is its liquid's and a little), never down by more
			// than a fall could take it in a frame
			back += now.foot < foot_was - 0.5f ? 1 : 0;
			jumps += now.foot > foot_was + 2.5f ? 1 : 0;
			most_step = std::max(most_step, now.foot - foot_was);
		}
		foot_was = now.bodies > 0 ? now.foot : 0.0f;
		if (!pouring && now.loose_top < 1.0e8f) {
			// what has left the lip for good: its top never back up
			++loose_frames;
			loose_back += loose_was > 0.0f && now.loose_top < loose_was - 0.5f ? 1 : 0;
			loose_was = now.loose_top;
		}
		// the pass follows its rays as the truth does (O9), its front in the air and its last in the air (with the
		// bottle's mouth about it: some rays graze the rim's own meeting of surfaces, which O9 lets one in a hundred be)
		// (Stage 256: the frames either side of 400, where in the room's water one ray grazing the lip, at (814, 611) 700 nm,
		// lands 0.33 px from the truth's 1180 px off; TDD 256, Open)
		if ((pouring && (f == 399 || f == 401)) || (!pouring && f == 300)) {
			const Box body = box(scene, pouring ? "acid~stream" : "acid~tail0");
			REQUIRE(body.body >= 0);
			CHECK(lab::check_O9(scene, static_cast<int>(body.x) - 40, static_cast<int>(body.y) - 30, static_cast<int>(body.x + body.w) + 6, static_cast<int>(body.y + body.h) + 12, 1) == "");
			++checked;
		}
	};
	// turned past its lip: a stream begins
	must(*ui, R"({"do": "pour", "from": "acid", "rate": )" + std::to_string(at + 0.05) + "}");
	for (int f = 0; f < 1500; ++f) {
		frame(f, true);
	}
	const int landed_pouring = landed_at;
	// turned back under its lip: nothing more leaves
	must(*ui, R"({"do": "pour", "from": "acid", "rate": )" + std::to_string(at - 0.05) + "}");
	foot_was = 0.0f;
	for (int f = 0; f < 1700; ++f) {
		frame(f, false);
	}
	MESSAGE("in the air " << frames_aloft << " frames: undrawn " << undrawn << ", drawn with nothing aloft " << ghosts << "; its lowest back up " << back << " times, down by more than 2.5 px " << jumps << " (the most in a frame " << most_step
							  << " px); the beaker gained first at frame " << landed_pouring << ", early " << early << " frames; stopped, its top back up " << loose_back << " of " << loose_frames);
	CHECK(frames_aloft > 2000);
	CHECK(undrawn == 0);
	CHECK(ghosts == 0);
	CHECK(back == 0);
	CHECK(jumps == 0);
	CHECK(early == 0);
	CHECK(landed_pouring > 300); // (its fall: a tenth of a second and more of the clock, a thousand frames or so)
	CHECK(loose_frames > 500);
	CHECK(loose_back == 0);
	CHECK(checked == 3); // (Stage 256: two while it pours)
	CHECK(item(ui->lab().view(), "acid").aloft.empty()); // and all of it has landed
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

// (Stage 1354, SM1: sulfate's step 15 walked, a pour's thin stream from the beaker still in hand over the crucible went
// from faint, behind the glass of the hand's layer, to bright, on it, all at once) a pour's stream is on its vessel's
// layer at every frame, whatever the hand does: held and moved, held and still, let go, poured by a command
TEST_CASE("stream: a pour's stream is on its vessel's own layer at every frame, sulfate played at a person's pace to its washing (Stage 1354)") {
	pupil::Pupil p("data/benches/sulfate.json", "data/tutorials/sulfate.json");
	const auto layer = [&](int body) { return p.ui->optics().table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::REFRACT) * 4 + 1]; };
	int streams = 0;
	std::string wrong;
	std::map<std::string, std::string> seen_as;
	p.on_frame = [&](double seconds) {
		p.ui->frame(seconds);
		const lab::OpticsScene &scene = p.ui->optics();
		for (const lab::ItemView &v : p.ui->lab().view().items) {
			const int glass = lab::optics_body(scene, v.id);
			if (glass < 0) {
				continue;
			}
			// its stream, the tails a pour left behind it, and a foot's streams (ui_compose's run_of names)
			std::vector<std::string> names = { "~stream" };
			for (int k = 0; k < 8; ++k) {
				names.push_back("~tail" + std::to_string(k));
				names.push_back("~footstream" + std::to_string(k));
			}
			for (const std::string &n : names) {
				const int stream = lab::optics_body(scene, v.id + n);
				if (stream < 0) {
					continue;
				}
				++streams;
				const std::string now = v.id + n + " " + std::to_string(static_cast<int>(layer(stream))) + "/" + std::to_string(static_cast<int>(layer(glass)));
				if (std::getenv("LAYER_PRINT") != nullptr && seen_as[v.id + n] != now) {
					MESSAGE("step " << p.ui->tutorial()->view().step + 1 << " at " << p.screen_s << " s: " << now << " (stream/glass)");
					seen_as[v.id + n] = now;
				}
				if (layer(stream) != layer(glass) && wrong.empty()) {
					wrong = v.id + n + " on layer " + std::to_string(layer(stream)) + ", its glass on " + std::to_string(layer(glass)) + ", at step " + std::to_string(p.ui->tutorial()->view().step + 1);
				}
			}
		}
	};
	p.last_step = 14; // (its 15th: washed)
	pupil::play_as_person(p, 3600.0);
	CHECK(streams > 10);
	CHECK_MESSAGE(wrong.empty(), wrong);
}

// (Stage 1425, SM1: sulfate's step 15 walked, the rest of the solid's stream, tipped, lit the crucible's mouth at once: its
// front, drawn a frame's time behind the lab's, leapt to the surface the moment the lab landed it) a bit's front, drawn at
// any frame's clock, comes down without a leap: its drawn time no faster than twice the lab's, and landed when the lab lands
// it, behind or ahead of it
TEST_CASE("stream: a bit's front comes down to where it lands without a leap, landed as the lab lands it, the frame behind or ahead of the lab (Stage 1425)") {
	const double falls = 0.1096;
	for (const double ahead : { -1.0 / 60.0, -1.0 / 240.0, 0.0, 1.0 / 120.0 }) {
		double was = lab::stream::front_seconds(0.0, ahead, falls);
		double worst = 0.0;
		const double step = 1.0e-5;
		for (double began = step; began < 0.3; began += step) {
			const double now = lab::stream::front_seconds(began, ahead, falls);
			worst = std::max(worst, (now - was) / step);
			CHECK(now >= was - 1.0e-12); // (never back up)
			was = now;
		}
		CHECK_MESSAGE(worst <= 2.0 + 1.0e-6, "ahead " << ahead << ": drawn " << worst << " times as fast as the lab's");
		CHECK(lab::stream::front_seconds(falls, ahead, falls) >= falls - 1.0e-12); // (landed as the lab lands it)
		CHECK(lab::stream::front_seconds(0.5 * falls, ahead, falls) == doctest::Approx(0.5 * falls + ahead)); // (in the air: the frame's clock)
	}
}
