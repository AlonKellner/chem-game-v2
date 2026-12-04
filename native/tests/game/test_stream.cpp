// A stream as it is drawn (GAME_SPEC §12.3, A stream; Stage 172): from a lip round its shoulder, or from an outlet's
// tip, down onto the middle of the first surface under it; a vessel held by a command stands where a hand holds it.
#include "lab/contents.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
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

// the last length of an item's stream
Box last_length(const lab::OpticsScene &scene, const std::string &id) {
	Box out = box(scene, id + "~stream");
	for (int k = 1; k < 16; ++k) {
		const Box next = box(scene, id + "~stream" + std::to_string(k));
		out = next.body >= 0 ? next : out;
	}
	return out;
}

const lab::ItemView &item(const lab::LabView &view, const std::string &id) {
	for (const lab::ItemView &v : view.items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return view.items.front();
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
	const Box flask = box(scene, "flask"), first = box(scene, "acid~stream"), last = last_length(scene, "acid"), lip = box(scene, "acid~lip");
	REQUIRE(flask.body >= 0);
	REQUIRE(first.body >= 0);
	REQUIRE(lip.body >= 0);
	// on the middle of the flask, every length of it
	CHECK(std::fabs(first.cx() - flask.cx()) < 0.5f);
	CHECK(std::fabs(last.cx() - flask.cx()) < 0.5f);
	// down to the acid's surface in the flask, and no further
	CHECK(std::fabs(last.foot() - surface_row(scene, "flask")) < 1.0f);
	// it thins as it falls
	CHECK(last.w <= first.w);
	// its shoulder ends where its column begins: its box reaches the column's top, and not past the column's far side
	CHECK(lip.foot() >= first.y - 1.0f);
	CHECK(lip.foot() <= first.y + first.w + 1.0f);
	CHECK(lip.x + lip.w <= first.x + first.w + 1.5f);
	// held upright again, no stream
	must(*ui, R"({"do": "pour", "from": "acid", "rate": 0})");
	for (int k = 0; k < 5; ++k) {
		ui->frame(1.0 / 60.0);
	}
	CHECK(box(ui->optics(), "acid~stream").body < 0);
	CHECK(box(ui->optics(), "acid~lip").body < 0);
}

TEST_CASE("stream: into an empty vessel a stream comes down to its floor; onto a pile, to the pile's top (Stage 172)") {
	auto ui = open("data/benches/demo.json");
	must(*ui, R"({"do": "hold", "item": "acid", "over": "beaker"})");
	must(*ui, R"({"do": "pour", "from": "acid", "rate": 0.86})");
	ui->frame(1.0 / 60.0);
	ui->frame(1.0 / 60.0);
	const lab::OpticsScene &scene = ui->optics();
	const Box beaker = box(scene, "beaker"), last = last_length(scene, "acid");
	REQUIRE(beaker.body >= 0);
	REQUIRE(last.body >= 0);
	CHECK(std::fabs(last.cx() - beaker.cx()) < 0.5f);
	// (its first drops are in it by now: within a few rows of the floor, inside the glass's foot)
	const lab::glass::Vessel *g = lab::glass::find("beaker", item(ui->lab().view(), "beaker").nominal_ml);
	REQUIRE(g != nullptr);
	const float floor_row = beaker.foot() - static_cast<float>(g->floor * beaker.w / (2.0 * g->widest()));
	CHECK(last.foot() <= floor_row + 0.5f);
	CHECK(last.foot() > floor_row - 4.0f);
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
	CHECK(std::fabs(last.foot() - surface_row(scene, "flask")) < 1.5f);
	CHECK(first.w <= 3.0f); // a fine bore's thread
	must(*ui, R"({"do": "cap", "item": "burette", "to": 0})");
	ui->frame(1.0 / 60.0);
	ui->frame(1.0 / 60.0);
	CHECK(box(ui->optics(), "burette~stream").body < 0);
}
