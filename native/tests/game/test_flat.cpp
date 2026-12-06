// The room flat (Stage 244, T-GPU-1, docs/roadmap/GPU_QUALITY.md §3.1: OFF): a host with no optical pass (no
// compute, or its pass not yet compiled) sets the screen flat. Its draw then composes the room itself, so the
// instruments read with no host asking for the scene, and paints every body flat where the pass's picture would be:
// after what is under the pass, before what is over it, everything else the same.
#include "lab/optics_scene.hpp"
#include "lab/spectrometer.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>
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
	REQUIRE(ui->locate("item:copper_sulfate", x, y));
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
		REQUIRE_MESSAGE(ui.locate(what, x, y), what);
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
