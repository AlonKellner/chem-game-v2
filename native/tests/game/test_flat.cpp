// The room flat (Stage 244, T-GPU-1, docs/roadmap/GPU_QUALITY.md §3.1: OFF): a host with no optical pass (no
// compute, or its pass not yet compiled) sets the screen flat. Its draw then composes the room itself, so the
// instruments read with no host asking for the scene, and paints every body flat where the pass's picture would be:
// after what is under the pass, before what is over it, everything else the same.
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/spectrometer.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include "part.hpp"
#include "reach.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

std::unique_ptr<lab::Ui> open(const std::string &bench) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read(bench), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
	ui->set_budget(3.0);
	return ui;
}

// frames as a host with no pass makes them: no optics(), only draw()
void frames(lab::Ui &ui, int n) {
	for (int f = 0; f < n; ++f) {
		ui.pointer(960, 20, false);
		ui.frame(1.0 / 60.0);
		ui.draw();
		REQUIRE_MESSAGE(!ui.lab().failed(), ui.message());
	}
}

bool same(const lab::DrawCommand &a, const lab::DrawCommand &b) {
	return a.type == b.type && a.color == b.color && a.width == b.width && a.first == b.first && a.count == b.count && a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h;
}

int channel(uint32_t colour, int c) {
	return static_cast<int>((colour >> (24 - 8 * c)) & 0xff);
}

// (Stage 261) what is painted flat a host can draw: every point finite and about the screen, every polygon with an
// area to cut into triangles (Godot: "Invalid polygon data, triangulation failed"); how many are not
int badly_painted(const lab::DrawList &list, int32_t from, int32_t to) {
	int bad = 0;
	for (int32_t i = from; i < to; ++i) {
		const lab::DrawCommand &c = list.commands[static_cast<size_t>(i)];
		if (c.type != lab::DrawCommand::Polygon) {
			continue;
		}
		double area = 0.0;
		bool placed = c.count >= 3;
		for (int32_t k = 0; k < c.count; ++k) {
			const float px = list.points[static_cast<size_t>(c.first + k) * 2], py = list.points[static_cast<size_t>(c.first + k) * 2 + 1];
			const float qx = list.points[static_cast<size_t>(c.first + (k + 1) % c.count) * 2], qy = list.points[static_cast<size_t>(c.first + (k + 1) % c.count) * 2 + 1];
			placed = placed && std::isfinite(px) && std::isfinite(py) && px > -100.0f && px < 2020.0f && py > -100.0f && py < 1180.0f;
			area += 0.5 * (static_cast<double>(px) * qy - static_cast<double>(qx) * py);
		}
		bad += placed && std::fabs(area) > 0.1 ? 0 : 1;
	}
	return bad;
}

} // namespace

TEST_CASE("flat: with no pass, the instruments read from the screen's own draw (Stage 244)") {
	std::unique_ptr<lab::Ui> ui = open("data/benches/lab.json");
	std::string why;
	REQUIRE(ui->lab().command(R"({"do":"place","item":"viewer","at":[31, 16]})", why));
	ui->set_flat(true);
	CHECK(ui->flat());
	frames(*ui, 30);
	const lab::Spectrometer *probe = ui->probe("viewer");
	REQUIRE(probe != nullptr);
	CHECK(probe->read_count() > 0);
	// and not flat, with no host asking for the scene, none do (as before: the host's pass asks)
	std::unique_ptr<lab::Ui> plain = open("data/benches/lab.json");
	REQUIRE(plain->lab().command(R"({"do":"place","item":"viewer","at":[31, 16]})", why));
	frames(*plain, 30);
	CHECK((plain->probe("viewer") == nullptr || plain->probe("viewer")->read_count() == 0));
}

TEST_CASE("flat: every body composed is painted, spliced in where the pass's picture is, the rest as it was (Stage 244)") {
	std::unique_ptr<lab::Ui> ui = open("data/benches/activity_series.json");
	frames(*ui, 10);
	ui->set_flat(false);
	const lab::DrawList plain = ui->draw();
	ui->set_flat(true);
	const lab::DrawList flat = ui->draw();
	const auto added = static_cast<int32_t>(flat.commands.size() - plain.commands.size());
	// every body the scene placed is drawn (each one a command at least)
	const int placed = static_cast<int>(ui->optics().table.at(0));
	CHECK(placed > 0);
	CHECK(added >= placed);
	CHECK(flat.above == plain.above + added);
	// what is under the pass, and what is over it, as they were; the points and the pictures only added to
	for (int32_t i = 0; i < plain.above; ++i) {
		CHECK(same(flat.commands[static_cast<size_t>(i)], plain.commands[static_cast<size_t>(i)]));
	}
	for (size_t i = static_cast<size_t>(plain.above); i < plain.commands.size(); ++i) {
		CHECK(same(flat.commands[i + static_cast<size_t>(added)], plain.commands[i]));
	}
	REQUIRE(flat.points.size() >= plain.points.size());
	CHECK(std::equal(plain.points.begin(), plain.points.end(), flat.points.begin()));
	CHECK(flat.images.size() >= plain.images.size());
	// each command's points and pictures are in the list
	for (const lab::DrawCommand &c : flat.commands) {
		if (c.type == lab::DrawCommand::Polygon) {
			CHECK(static_cast<size_t>(c.first + c.count) * 2 <= flat.points.size());
		} else if (c.type == lab::DrawCommand::Image) {
			CHECK(static_cast<size_t>(c.first) < flat.images.size());
		}
	}
	// set back: the list is the pass's again
	ui->set_flat(false);
	CHECK(ui->draw().commands.size() == plain.commands.size());
}

TEST_CASE("flat: a vessel's liquid is the colour of the room's light through it (Stage 244)") {
	std::unique_ptr<lab::Ui> ui = open("data/benches/activity_series.json");
	ui->set_flat(true);
	frames(*ui, 10);
	float x = 0, y = 0;
	REQUIRE(reach::locate(*ui, "item:copper_sulfate", x, y));
	const lab::DrawList list = ui->draw();
	// the polygons painted flat whose middle is the beaker's: its liquid, blue (copper(II) absorbs the red)
	int blue = 0, near = 0;
	for (int32_t i = 0; i < list.above; ++i) {
		const lab::DrawCommand &c = list.commands[static_cast<size_t>(i)];
		if (c.type != lab::DrawCommand::Polygon || c.count < 3) {
			continue;
		}
		float mx = 0, my = 0;
		for (int32_t k = 0; k < c.count; ++k) {
			mx += list.points[static_cast<size_t>(c.first + k) * 2];
			my += list.points[static_cast<size_t>(c.first + k) * 2 + 1];
		}
		mx /= static_cast<float>(c.count);
		my /= static_cast<float>(c.count);
		if (std::abs(mx - x) < 40 && std::abs(my - y) < 80) {
			++near;
			blue += channel(c.color, 2) > channel(c.color, 0) + 30 ? 1 : 0;
		}
	}
	CHECK(near > 0);
	CHECK(blue > 0);
}

TEST_CASE("flat: a vessel's layers each lie between their own levels, inside its glass; every polygon painted has an area (Stage 261)") {
	// the user, 2026-12-06: before the pass compiled, two layers were drawn without end above and below their vessel, and
	// Godot said "Invalid polygon data, triangulation failed". The scene's band table holds the lowest layer's bottom as
	// -1e9 and the top one's top as 1e9 (no end: the tracer looks them up by level); painted as heights, they were a
	// billion centimetres tall, sixteen steps along them one point to a float
	std::unique_ptr<lab::Ui> ui = open("data/benches/oil_and_water.json");
	std::string why;
	REQUIRE_MESSAGE(ui->lab().command(R"({"do":"pour","from":"oil","to":"blue","ml":30})", why), why);
	ui->set_flat(true);
	frames(*ui, 30);
	lab::ItemView blue;
	for (const lab::ItemView &v : ui->lab().view().items) {
		blue = v.id == "blue" ? v : blue;
	}
	REQUIRE(blue.layers.size() >= 2);
	float x = 0, y = 0;
	REQUIRE(reach::locate(*ui, "item:blue", x, y));
	const lab::DrawList list = ui->draw();
	CHECK(badly_painted(list, 0, list.above) == 0);
	int near = 0;
	float top = 1e9f, bottom = -1e9f;
	std::vector<std::pair<float, float>> spans; // each of the beaker's polygons, top to bottom on the screen
	for (int32_t i = 0; i < list.above; ++i) {
		const lab::DrawCommand &c = list.commands[static_cast<size_t>(i)];
		if (c.type != lab::DrawCommand::Polygon || c.count < 3) {
			continue;
		}
		double mx = 0.0;
		float lo = 1e9f, hi = -1e9f;
		for (int32_t k = 0; k < c.count; ++k) {
			const float px = list.points[static_cast<size_t>(c.first + k) * 2], py = list.points[static_cast<size_t>(c.first + k) * 2 + 1];
			mx += px;
			lo = std::min(lo, py);
			hi = std::max(hi, py);
		}
		mx /= c.count;
		if (std::fabs(mx - x) < 40.0) { // the beaker's: its layers, each within its glass
			++near;
			top = std::min(top, lo);
			bottom = std::max(bottom, hi);
			CHECK(hi - lo < 120.0f);
			spans.emplace_back(lo, hi);
		}
	}
	CHECK(near >= 2);
	MESSAGE("the beaker's layers painted from y " << top << " to " << bottom << " (its middle at " << y << ")");
	CHECK(bottom - top < 120.0f);
	// one on another: each layer's top where the one over it ends, no gap and no overlap
	std::sort(spans.begin(), spans.end());
	for (size_t k = 1; k < spans.size(); ++k) {
		CAPTURE(k);
		CHECK(std::fabs(spans[k].first - spans[k - 1].second) < 0.5f);
	}
}

// ctest: parts 4
TEST_CASE("flat: every bench painted flat is what a host can draw: its points on the screen, each polygon with an area (Stage 261)") {
	std::vector<std::string> benches;
	for (const auto &e : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/benches")) {
		if (e.path().extension() == ".json") {
			benches.push_back("data/benches/" + e.path().filename().string());
		}
	}
	std::sort(benches.begin(), benches.end());
	REQUIRE(benches.size() > 10);
	int painted = 0; // (Stage 1508) a part where no bench opens passes empty without it
	for (size_t b = 0; b < benches.size(); ++b) {
		if (static_cast<int>(b) % part().count != part().index) { // (as ctest runs it, a quarter of them an entry)
			continue;
		}
		CAPTURE(benches[b]);
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(read(benches[b]), why);
		if (ui == nullptr) { // (a bench the screen does not open alone: a tutorial's or a level's part)
			continue;
		}
		++painted;
		ui->set_budget(3.0);
		ui->set_flat(true);
		frames(*ui, 3);
		const lab::DrawList list = ui->draw();
		CHECK(badly_painted(list, 0, list.above) == 0);
	}
	CHECK(painted > 10);
}

TEST_CASE("flat: the probe reads at OFF as it reads with the pass, nanometre for nanometre (Stage 244, R-GPU-3)") {
	// the same bench, the same frames: one screen drawn flat, the other as a host with a pass draws it (its scene
	// asked for each frame, then its list)
	std::unique_ptr<lab::Ui> flat = open("data/benches/lab.json"), passed = open("data/benches/lab.json");
	std::string why;
	for (lab::Ui *ui : { flat.get(), passed.get() }) {
		REQUIRE(ui->lab().command(R"({"do":"place","item":"viewer","at":[31, 16]})", why));
		REQUIRE(ui->lab().command(R"({"do":"place","item":"acid","at":[25, 21]})", why));
	}
	flat->set_flat(true);
	// a clock that stands: each frame's probe reads its rays' limit, not what a time allows (the same work on both)
	for (lab::Ui *ui : { flat.get(), passed.get() }) {
		ui->set_clock([] { return 0.0; });
	}
	for (int f = 0; f < 40; ++f) {
		for (lab::Ui *ui : { flat.get(), passed.get() }) {
			ui->pointer(960, 20, false);
			ui->frame(1.0 / 60.0);
			if (ui == passed.get()) {
				ui->optics();
			}
			ui->draw();
		}
	}
	const lab::Spectrometer *a = flat->probe("viewer"), *b = passed->probe("viewer");
	REQUIRE(a != nullptr);
	REQUIRE(b != nullptr);
	CHECK(a->read_count() > 0);
	CHECK(a->read_count() == b->read_count());
	CHECK(a->counts() == b->counts());
	CHECK(a->mean() == b->mean());
}

TEST_CASE("flat: a supply's picture is the visible's, flat or not, whatever the debug view (Stage 244)") {
	// A picture is captured on the CPU and kept by the host under its supply's key. Captured with the debug infrared
	// view on, it was the long-wave range's (a room at 20 C: one dark colour), kept and shown by every renderer after.
	// Flat, it is captured against the wall as painted without the flat bodies
	const auto click = [](lab::Ui &ui, const std::string &what) {
		float x = 0, y = 0;
		REQUIRE_MESSAGE(reach::locate(ui, what, x, y), what);
		ui.pointer(x, y, false);
		ui.pointer(x, y, true);
		ui.pointer(x, y, false);
		ui.frame(1.0 / 60.0);
		ui.draw();
	};
	std::unique_ptr<lab::Ui> plain = open("data/benches/lab.json");
	REQUIRE(plain->capture_picture("acid"));
	const std::string visible = plain->pictures();
	CHECK(visible.find("\"rgb\"") != std::string::npos);
	for (const bool flat : { false, true }) {
		CAPTURE(flat);
		std::unique_ptr<lab::Ui> ui = open("data/benches/lab.json");
		ui->set_flat(flat);
		frames(*ui, 2);
		click(*ui, "debug");
		click(*ui, "debug:infrared");
		frames(*ui, 2);
		REQUIRE(ui->capture_picture("acid"));
		CHECK(ui->pictures() == visible);
	}
}

TEST_CASE("ui: a supply's picture is the supply's alone, whatever the hand holds over the box it is composed in (Stage 528)") {
	// A supply's picture is composed in the cabinet's first box. A flask just picked up there, still in hand over the box,
	// was in the next supply's picture, and the host kept it
	std::unique_ptr<lab::Ui> plain = open("data/benches/lab.json");
	REQUIRE(plain->capture_picture("beaker"));
	const std::string alone = plain->pictures();
	std::unique_ptr<lab::Ui> ui = open("data/benches/lab.json");
	frames(*ui, 2);
	float x = 0, y = 0;
	REQUIRE(reach::locate(*ui, "item:flask", x, y));
	ui->pointer(x, y, false);
	ui->pointer(x, y, true);
	ui->pointer(x, y, false); // (picked up: it follows the pointer)
	ui->pointer(x + 3.0f, y + 3.0f, false);
	ui->frame(1.0 / 60.0); // (the hand stays over the box: `frames` takes it away)
	ui->draw();
	REQUIRE(ui->capture_picture("beaker"));
	CHECK(ui->pictures() == alone);
	// and it is in hand still: put down on the bench
	REQUIRE(reach::locate(*ui, "square:25,27", x, y));
	ui->pointer(x, y, false);
	ui->pointer(x, y, true);
	ui->pointer(x, y, false);
	frames(*ui, 2);
	CHECK(ui->lab().view().items.size() == plain->lab().view().items.size() + 1);
}

TEST_CASE("ui: a tutorial holding the clock shows no speed the frame keeps (Stage 251)") {
	// The frame's budget holds the clock back and the screen says the speed it keeps (Stage 36); a tutorial that
	// waits for a gesture holds the clock, whose speed then decays to none: it read "keeping 1/infkx"
	std::unique_ptr<lab::Ui> ui = open("data/benches/lab.json");
	std::string why;
	REQUIRE_MESSAGE(ui->tutor(read("data/tutorials/demo.json"), why), why);
	ui->set_budget(8.0);
	frames(*ui, 60);
	const lab::DrawList list = ui->draw();
	CHECK(list.text.find("keeping") == std::string::npos);
	CHECK(list.text.find("inf") == std::string::npos);
}

namespace {

// (Stage 349, GAME_SPEC §12.3 "Seen while compiling") a frame as a host with a pass makes it, its passes over the
// bodies read by their own rays ready or not: every body is seen, drawn by a ready pass or flat. Where a rectangle's
// passes are not ready, the host's pass leaves every rectangle to its screen's pass (clear glass shows nothing there):
// each rectangle's body is then painted flat over the pass; where they all are, nothing is. What is wrong, or "".
std::string unseen(lab::Ui &ui, bool rays, bool groups) {
	ui.set_passes_ready(rays, groups);
	const lab::OpticsScene &scene = ui.optics();
	ui.draw();
	return lab::check_O38(scene, rays, groups, ui.rays_flat(), ui.flat_painted());
}

} // namespace

// ctest: parts 4
TEST_CASE("flat: whatever of the pass is compiled, every body of every bench is seen: by a pass that is ready, or flat (Stage 349)") {
	std::vector<std::string> benches;
	for (const auto &e : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/benches")) {
		if (e.path().extension() == ".json") {
			benches.push_back("data/benches/" + e.path().filename().string());
		}
	}
	std::sort(benches.begin(), benches.end());
	REQUIRE(benches.size() > 10);
	int rectangles = 0;
	for (size_t b = 0; b < benches.size(); ++b) {
		if (static_cast<int>(b) % part().count != part().index) {
			continue;
		}
		CAPTURE(benches[b]);
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(read(benches[b]), why);
		if (ui == nullptr) {
			continue;
		}
		ui->set_budget(3.0);
		for (int f = 0; f < 3; ++f) {
			ui->pointer(960, 20, false);
			ui->frame(1.0 / 60.0);
			ui->optics();
			ui->draw();
		}
		rectangles += static_cast<int>(ui->optics().rectangle_bodies.size());
		for (const bool rays : { true, false }) {
			for (const bool groups : { true, false }) {
				CAPTURE(rays);
				CAPTURE(groups);
				CHECK(unseen(*ui, rays, groups) == "");
			}
		}
		// and with no pass at all (the screen's passes still compiling): every body composed painted flat
		ui->set_passes_ready(true, true);
		ui->set_flat(true);
		frames(*ui, 1);
		const std::vector<int32_t> &painted = ui->flat_painted();
		for (size_t k = 0; k < painted.size(); ++k) {
			CAPTURE(k);
			CHECK(painted[k] > 0);
		}
	}
	CHECK(rectangles > 0);
}

TEST_CASE("flat: a vessel carried, poured and stirred at a person's pace is seen at every frame, its passes compiled or not (Stage 349)") {
	// the cost play (data/plays/cost.json): a flask filled, carried, poured into (a stream in the flask: a group), stirred
	std::string why;
	for (const bool rays : { false, true }) {
		CAPTURE(rays);
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->set_budget(3.0);
		lab::Play play;
		REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
		int checked = 0, grouped = 0, painted = 0;
		for (int i = 0; i < 4000 && play.next(*ui, 1.0 / 60.0) && play.mark() != "fast"; ++i) {
			ui->frame(1.0 / 60.0);
			if (i % 5 != 0) {
				continue;
			}
			CAPTURE(i);
			CAPTURE(play.mark());
			// (the groups' passes the last to compile: the screen's and the rays' without groups ready, or neither)
			REQUIRE(unseen(*ui, rays, false) == "");
			++checked;
			grouped += ui->optics().groups ? 1 : 0;
			painted += ui->rays_flat() > 0 ? 1 : 0;
		}
		CHECK(play.missed() == "");
		CHECK(checked > 100);
		CHECK(grouped > 0); // (the pour: its stream stands in the flask)
		CHECK(painted > 0);
	}
}

TEST_CASE("flat: O38 fires on a body with a rectangle left unpainted, and on bodies painted over passes that are ready (Stage 349)") {
	lab::OpticsScene scene;
	scene.rectangle_bodies = { 0, 2 }; // (slots)
	scene.rectangle_groups = { 1, 0 };
	scene.body_slot = { 0, 1, 2 }; // (each body given in its own)
	scene.groups = true;
	CHECK(lab::check_O38(scene, true, true, 0, {}) == "");
	CHECK(lab::check_O38(scene, true, true, 3, { 1, 0, 2 }) != ""); // (over passes that are ready)
	CHECK(lab::check_O38(scene, true, false, 3, { 1, 0, 2 }) == ""); // (the groups' not: every rectangle's body painted)
	CHECK(lab::check_O38(scene, true, false, 0, {}) != "");
	CHECK(lab::check_O38(scene, true, false, 1, { 1, 0, 0 }) != ""); // (body 2 unpainted)
	CHECK(lab::check_O38(scene, false, true, 2, { 0, 0, 2 }) != ""); // (body 0 unpainted)
	// slots not in the order the bodies were given (a tube's echoes, a body not placed): each found by its own
	scene.body_slot = { 2, -1, 0 };
	CHECK(lab::check_O38(scene, false, false, 2, { 1, 0, 1 }) == "");
	CHECK(lab::check_O38(scene, false, false, 1, { 0, 0, 1 }) != ""); // (slot 2's body, the first given, unpainted)
	scene.groups = false; // (no body stands in another: the groups' passes are not read)
	CHECK(lab::check_O38(scene, true, false, 0, {}) == "");
}
