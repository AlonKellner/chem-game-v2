// Holders (GAME_SPEC §13 rack and centrifuge tubes; Stage 423, T-SEP-2; docs/TDD_423_HOLDERS.md): a test-tube rack holds
// vessels at its places, each standing on the bench at its place's square; what it holds goes with it, and lets go of
// it once it stands elsewhere. A conical centrifuge tube is its maker's.
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>
#include <memory>
#include <string>

namespace {

// (as test_balance_lab.cpp's) the lab's world, as its save holds it, but its bench, its build and its equipment's
// own fields: what a holder that joins nothing leaves as it was
nlohmann::json world_of(const lab::Lab &l) {
	nlohmann::json s = nlohmann::json::parse(l.save());
	s.erase("bench");
	s.erase("build");
	s.erase("items");
	return s;
}

// a bench of a rack, two centrifuge tubes, a test tube and a beaker
std::string bench() {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000},
		"items": [
			{"id": "rack", "kind": "rack", "at": [2, 13]},
			{"id": "small", "kind": "vessel", "glassware": "centrifuge_tube", "volume_ml": 15, "wall": "glass", "wall_g": 15, "at": [12, 2],
				"contents": {"water": {"g": 10}}},
			{"id": "large", "kind": "vessel", "glassware": "centrifuge_tube", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [14, 2]},
			{"id": "tube", "kind": "vessel", "glassware": "test_tube", "volume_ml": 18, "wall": "glass", "wall_g": 25, "at": [16, 2]},
			{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [20, 2]}
		]})";
}

std::unique_ptr<lab::Lab> open(const std::string &text) {
	std::string why;
	auto made = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(made != nullptr, why);
	return made;
}

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

std::string refused(lab::Lab &l, const std::string &command) {
	std::string why;
	const std::string before = l.digest(), saved = l.save();
	CHECK_MESSAGE(!l.command(command, why), command);
	CHECK(l.digest() == before);
	CHECK(l.save() == saved);
	return why;
}

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &i : l.view().items) {
		if (i.id == id) {
			return i;
		}
	}
	FAIL("no item " << id);
	return lab::ItemView{};
}

int index_of(const lab::Lab &l, const std::string &id) {
	const lab::LabView v = l.view();
	for (size_t i = 0; i < v.items.size(); ++i) {
		if (v.items[i].id == id) {
			return static_cast<int>(i);
		}
	}
	FAIL("no item " << id);
	return -1;
}

// it stands at the rack's place: its square that place's, its foot the rack's
void stands_at(const lab::Lab &l, const std::string &id, int place) {
	const lab::ItemView r = item(l, "rack"), x = item(l, id);
	CHECK(x.place == "bench");
	CHECK(x.held_by == index_of(l, "rack"));
	CHECK(x.held_at == place);
	CHECK(x.col == r.col + place - 1);
	CHECK(x.row + x.h == r.row + r.h);
	REQUIRE(r.places.size() == 6);
	CHECK(r.places[static_cast<size_t>(place - 1)] == index_of(l, id));
}

} // namespace

TEST_CASE("glassware: a centrifuge tube is its maker's, a cone from a round tip to its bore, its brim over its nominal volume (Stage 423)") {
	for (const auto &[ml, across, tall, cone] : { std::array<double, 4>{ 15.0, 1.7, 13.4, 2.2 }, std::array<double, 4>{ 50.0, 2.9, 14.7, 3.0 } }) {
		const lab::glass::Vessel *t = lab::glass::find("centrifuge_tube", ml);
		REQUIRE(t != nullptr);
		CAPTURE(ml);
		CHECK(t->diameter == doctest::Approx(across));
		CHECK(t->height == doctest::Approx(tall));
		CHECK(t->screw_cap);
		MESSAGE(ml << " mL: capacity " << t->capacity() << " mL, its nominal volume at " << t->level(ml) << " cm");
		// its nominal volume under its brim, with room to spare (its thread's), and no more than half again over it
		CHECK(t->capacity() > ml);
		CHECK(t->capacity() < 1.5 * ml);
		CHECK(t->level(ml) < t->height - 1.0);
		// conical: narrow near its tip, its bore's above its cone; what it holds in its cone a third of a cylinder's
		CHECK(t->radius_outside(0.1) < 0.4 * t->radius_outside(0.5 * tall));
		CHECK(t->radius_outside(0.5 * tall) == doctest::Approx(0.5 * across).epsilon(1e-3));
		const double bore = t->radius_inside(0.5 * tall), in_cone = t->volume_below(cone);
		CHECK(in_cone < 0.5 * 3.14159265358979 * bore * bore * cone);
		CHECK(in_cone > 0.2 * 3.14159265358979 * bore * bore * cone);
		CHECK(!t->marks.empty()); // graduated
	}
}

TEST_CASE("rack: a tube loaded stands at its place, goes with the rack and lets go off it (Stage 423)") {
	auto l = open(bench());
	auto alone = open(bench());
	const std::string digest_was = l->digest();
	// the first free place, then a place named; from the bench
	must(*l, R"({"do": "load", "rack": "rack", "item": "small"})");
	stands_at(*l, "small", 1);
	must(*l, R"({"do": "load", "rack": "rack", "item": "large", "place": 4})");
	stands_at(*l, "large", 4);
	must(*l, R"({"do": "load", "rack": "rack", "item": "tube"})");
	stands_at(*l, "tube", 2);
	CHECK(l->digest() != digest_was); // what holds what is the lab's state
	// it joins nothing in the world: a step of the two labs alike
	for (lab::Lab *x : { l.get(), alone.get() }) {
		must(*x, R"({"do": "wait", "seconds": 5})");
	}
	CHECK(world_of(*l) == world_of(*alone));
	// in the report: each place, what it holds
	const nlohmann::json report = nlohmann::json::parse(l->report());
	bool reported = false;
	for (const nlohmann::json &x : report.at("items")) {
		if (x.value("id", "") == "rack") {
			CHECK(x.at("places") == nlohmann::json::parse(R"(["small", "tube", null, "large", null, null])"));
			reported = true;
		}
	}
	CHECK(reported);
	// refused, with the reason: a beaker too wide for its holes; a place taken; a place it has not
	CHECK(refused(*l, R"({"do": "load", "rack": "rack", "item": "beaker"})").find("does not fit") != std::string::npos);
	CHECK(refused(*l, R"({"do": "load", "rack": "rack", "item": "beaker", "place": 1})").find("holds") != std::string::npos);
	CHECK(refused(*l, R"({"do": "load", "rack": "rack", "item": "beaker", "place": 7})").find("1 to 6") != std::string::npos);
	CHECK(!refused(*l, R"({"do": "load", "rack": "small", "item": "beaker"})").empty());
	CHECK(refused(*l, R"({"do": "unload", "rack": "rack", "place": 3})").find("nothing") != std::string::npos);
	// nothing else stands on its squares or its tubes'
	{
		const lab::ItemView r = item(*l, "rack"), b = item(*l, "beaker");
		const std::string at = "[" + std::to_string(r.col + 2) + ", " + std::to_string(r.row + r.h - b.h) + "]";
		CHECK(refused(*l, R"({"do": "place", "item": "beaker", "at": )" + at + "}").find("\"rack\" stands there") != std::string::npos);
		const lab::ItemView t = item(*l, "small");
		CHECK(refused(*l, R"({"do": "place", "item": "beaker", "at": [)" + std::to_string(t.col) + ", " + std::to_string(t.row - 3) + "]}").find("\"small\" stands there") != std::string::npos);
	}
	// saved and loaded: the same
	std::string why;
	auto loaded = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(loaded != nullptr, why);
	CHECK(loaded->save() == l->save());
	CHECK(loaded->digest() == l->digest());
	stands_at(*loaded, "large", 4);
	// the rack carried along the bench: what it holds goes with it
	must(*l, R"({"do": "place", "item": "rack", "at": [3, 13]})");
	CHECK(item(*l, "rack").col == 3);
	stands_at(*l, "small", 1);
	stands_at(*l, "tube", 2);
	stands_at(*l, "large", 4);
	must(*l, R"({"do": "move", "items": ["rack"], "by": [1, 0]})");
	stands_at(*l, "large", 4);
	// refused as one move where one of them cannot go
	CHECK(refused(*l, R"({"do": "move", "items": ["rack"], "by": [0, -10]})").find("would be off the bench") != std::string::npos); // (its rack on it, its tubes not)
	// a tube set elsewhere lets go; one moved to another place of it is held there
	must(*l, R"({"do": "place", "item": "tube", "at": [16, 2]})");
	CHECK(item(*l, "tube").held_by == -1);
	CHECK(item(*l, "rack").places[1] == -1);
	must(*l, R"({"do": "load", "rack": "rack", "item": "small", "place": 6})");
	stands_at(*l, "small", 6);
	CHECK(item(*l, "rack").places[0] == -1);
	// unloaded: beside it, free
	must(*l, R"({"do": "unload", "rack": "rack", "item": "large"})");
	CHECK(item(*l, "large").held_by == -1);
	CHECK(item(*l, "large").place == "bench");
	// stowed, the rack lets go of all it holds, which stands where it stood
	const lab::ItemView small_was = item(*l, "small");
	must(*l, R"({"do": "stow", "item": "rack"})");
	const lab::ItemView small = item(*l, "small");
	CHECK(small.held_by == -1);
	CHECK(small.place == "bench");
	CHECK(small.col == small_was.col);
	CHECK(small.row == small_was.row);
	// from the cabinet straight into a rack on the bench
	bool set = false; // (where the rack stood, what it let go of stands: a free stretch of the bench's foot)
	for (int col = 0; col <= 22 && !set; ++col) {
		std::string no;
		set = l->command(R"({"do": "place", "item": "rack", "at": [)" + std::to_string(col) + ", 13]}", no);
	}
	REQUIRE(set);
	must(*l, R"({"do": "stow", "item": "tube"})");
	must(*l, R"({"do": "load", "rack": "rack", "item": "tube", "place": 3})");
	stands_at(*l, "tube", 3);
	// a rack off the bench holds nothing
	must(*l, R"({"do": "stow", "item": "rack"})");
	CHECK(refused(*l, R"({"do": "load", "rack": "rack", "item": "large"})").find("not standing on the bench") != std::string::npos);
}

TEST_CASE("rack: a lab with nothing held saves as before (Stage 423)") {
	auto l = open(bench());
	CHECK(l->save().find("\"held\"") == std::string::npos);
	must(*l, R"({"do": "load", "rack": "rack", "item": "small"})");
	CHECK(l->save().find("\"held\"") != std::string::npos);
	must(*l, R"({"do": "unload", "rack": "rack", "place": 1})");
	CHECK(l->save().find("\"held\"") == std::string::npos);
}

TEST_CASE("rack: a tube carried onto a rack stands in the place under it; carried off, it is out (Stage 423)") {
	std::string why;
	auto ui = lab::Ui::open(bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	const auto at = [&](const std::string &what, float &x, float &y) { REQUIRE_MESSAGE(reach::locate(*ui, what, x, y), "not on the screen: " << what); };
	// a click to pick it up, frames at a person's pace while it is carried, a click to put it down (Stage 27)
	const auto carry_to = [&](const std::string &what, float x1, float y1) {
		float x0 = 0, y0 = 0;
		at(what, x0, y0);
		ui->pointer(x0, y0, false);
		ui->pointer(x0, y0, true);
		ui->pointer(x0, y0, false);
		for (int k = 1; k <= 10; ++k) {
			const float s = static_cast<float>(k) / 10.0f;
			ui->pointer(x0 + s * (x1 - x0), y0 + s * (y1 - y0), false);
			ui->frame(1.0 / 30.0);
		}
		ui->pointer(x1, y1, false);
		ui->pointer(x1, y1, true);
		ui->pointer(x1, y1, false);
		ui->frame(1.0 / 30.0);
	};
	const auto carry = [&](const std::string &what, const std::string &to) {
		float x1 = 0, y1 = 0;
		at(to, x1, y1);
		carry_to(what, x1, y1);
	};
	// over a place of the rack: its square's column, the rack's drawn middle
	const lab::ItemView r = item(ui->lab(), "rack");
	const auto over_place = [&](const std::string &what, int place) {
		float rx = 0, ry = 0, sx = 0, sy = 0;
		at("item:rack", rx, ry);
		at("square:" + std::to_string(r.col + place - 1) + "," + std::to_string(r.row + 1), sx, sy);
		carry_to(what, sx, ry);
	};
	over_place("item:small", 3);
	stands_at(ui->lab(), "small", 3);
	over_place("item:large", 6);
	stands_at(ui->lab(), "large", 6);
	CHECK(item(ui->lab(), "rack").places == std::vector<int>{ -1, -1, index_of(ui->lab(), "small"), -1, -1, index_of(ui->lab(), "large") });
	// carried off onto the bench: out of it
	carry("item:small", "square:12,8");
	CHECK(item(ui->lab(), "small").held_by == -1);
	CHECK(item(ui->lab(), "small").place == "bench");
	stands_at(ui->lab(), "large", 6);
}

TEST_CASE("rack: a picture of tubes in a rack, by the truth's own rays (written where LAB_PICTURE names a file, as a PPM) (Stage 423)") {
	const char *path = std::getenv("LAB_PICTURE");
	if (path == nullptr) {
		return;
	}
	std::string why;
	auto ui = lab::Ui::open(bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	must(ui->lab(), R"({"do": "load", "rack": "rack", "item": "small", "place": 2})");
	must(ui->lab(), R"({"do": "load", "rack": "rack", "item": "large", "place": 4})");
	must(ui->lab(), R"({"do": "load", "rack": "rack", "item": "tube", "place": 5})");
	for (int k = 0; k < 10; ++k) {
		ui->frame(1.0 / 60.0);
	}
	float rx = 0, ry = 0;
	REQUIRE(reach::locate(*ui, "item:rack", rx, ry));
	const lab::OpticsScene scene = ui->optics();
	const int w = 360, h = 300, x0 = static_cast<int>(rx) - w / 2, y0 = static_cast<int>(ry) - h + 60;
	std::vector<double> rgb(static_cast<size_t>(w) * h * 3, 0.0);
	std::vector<std::thread> threads;
	std::atomic<int> next{ 0 };
	for (unsigned t = 0; t < std::max(1u, std::thread::hardware_concurrency()); ++t) {
		threads.emplace_back([&] {
			for (int y = next.fetch_add(1); y < h; y = next.fetch_add(1)) {
				for (int x = 0; x < w; ++x) {
					lab::optics_area_truth(scene, x0 + x, y0 + y, 1, &rgb[(static_cast<size_t>(y) * w + x) * 3]);
				}
			}
		});
	}
	for (std::thread &t : threads) {
		t.join();
	}
	std::FILE *out = std::fopen(path, "wb");
	REQUIRE(out != nullptr);
	std::fprintf(out, "P6\n%d %d\n255\n", w, h);
	for (size_t i = 0; i < rgb.size(); ++i) {
		const double v = std::min(std::max(rgb[i], 0.0), 1.0), encoded = v <= 0.0031308 ? 12.92 * v : 1.055 * std::pow(v, 1.0 / 2.4) - 0.055;
		std::fputc(static_cast<int>(encoded * 255.0 + 0.5), out);
	}
	std::fclose(out);
}
