// A black card (GAME_SPEC §13 black card; Stage 945; docs/TDD_945_BLACK_CARD.md): a black matte card on a foot with a
// rack's places before it, so a faint white precipitate in a tube stood there shows against black, as it does not against
// the pale wall a rack leaves behind it.
#include "chem/optics.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/palette.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

namespace L = lab::optics_layout;

// two test tubes and a beaker, and a holder after them in the items (as one taken from the supplies comes last)
std::string bench(const char *holder, int holder_row) {
	return std::string(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000},
		"items": [
			{"id": "tube", "kind": "vessel", "glassware": "test_tube", "volume_ml": 18, "wall": "glass", "wall_g": 25, "at": [12, 2],
				"contents": {"water": {"g": 8}, "calcium_chloride_aq": {"mol": 0.0002}}},
			{"id": "soda", "kind": "vessel", "glassware": "test_tube", "volume_ml": 18, "wall": "glass", "wall_g": 25, "at": [16, 2],
				"contents": {"water": {"g": 3}, "sodium_carbonate_aq": {"mol": 0.00002}}},
			{"id": "holder", "kind": ")") +
			holder + R"(", "at": [2, )" + std::to_string(holder_row) + R"(]}
		]})";
}
std::string on_card() { return bench("black_card", 10); }
std::string on_rack() { return bench("rack", 13); }

std::unique_ptr<lab::Ui> open(const std::string &text) {
	std::string why;
	auto ui = lab::Ui::open(text, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	return ui;
}

void must(lab::Ui &ui, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(ui.lab().command(command, why), command << ": " << why);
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

void frames(lab::Ui &ui, int n) {
	for (int k = 0; k < n; ++k) {
		ui.frame(1.0 / 60.0);
	}
}

// a body's block of the scene's table, and its lie
struct Body {
	double x = 0, y = 0, w = 0, h = 0, form = 0, depth = 0;
};
Body body(const lab::OpticsScene &scene, int b) {
	const auto vec = [&](int which, int k) { return static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + which) * 4 + static_cast<size_t>(k)]); };
	return Body{ vec(L::RECT, 0), vec(L::RECT, 1), vec(L::RECT, 2), vec(L::RECT, 3), vec(L::FORM, 0), scene.shapes_exact[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4 + L::DEPTH_LIE] };
}

// the card's body: the slab that covers most of the holder's drawn place
int card_of(const lab::OpticsScene &scene, const Body &tube) {
	const int count = static_cast<int>(scene.table[0]);
	for (int b = 0; b < count; ++b) {
		const Body c = body(scene, b);
		if (c.form == 3.0 && c.h > 0.7 * tube.h && c.w > 3.0 * tube.w) {
			return b;
		}
	}
	return -1;
}

double lightness(const lab::OpticsScene &scene, double x, double y) {
	double rgb[3];
	lab::optics_area_truth(scene, static_cast<int>(std::lround(x)), static_cast<int>(std::lround(y)), 1, rgb);
	return 0.2126 * rgb[0] + 0.7152 * rgb[1] + 0.0722 * rgb[2];
}

// the mean lightness of the lower part of the liquid of the tube, its middle
double liquid(const lab::OpticsScene &scene) {
	const Body t = body(scene, lab::optics_body(scene, "tube"));
	double sum = 0.0;
	int n = 0;
	for (double dx = -0.2; dx <= 0.2; dx += 0.1) {
		for (double up = 0.12; up <= 0.3; up += 0.03) {
			sum += lightness(scene, t.x + (0.5 + dx) * t.w, t.y + (1.0 - up) * t.h);
			++n;
		}
	}
	return sum / n;
}

} // namespace

TEST_CASE("measured: a black card's reflectance is Marshall et al.'s flat black paint's, 0.045 to 0.05 across the visible (Stage 945)") {
	// Marshall et al. 2014 (arXiv 1407.8265), Fig. 4: flat black enamel's total reflectance, 4.5 to 5 % from 400 to 700 nm
	const chem::optics::Spectrum *card = chem::optics::surface("black_card");
	REQUIRE(card != nullptr);
	for (size_t i = 0; i < card->size(); ++i) {
		CHECK((*card)[i] >= 0.045);
		CHECK((*card)[i] <= 0.05);
	}
}

TEST_CASE("measured: the room's side walls reflect as Marshall et al.'s flat black paint, 0.045 to 0.05 across the visible (Stage 1807)") {
	// the user's word (2026-12-31): the cube's side walls black, "like actual walls with black paint"; the black card's paint
	const chem::optics::Spectrum *wall = chem::optics::surface("room_black");
	REQUIRE(wall != nullptr);
	for (size_t i = 0; i < wall->size(); ++i) {
		CHECK((*wall)[i] >= 0.045);
		CHECK((*wall)[i] <= 0.05);
	}
}

TEST_CASE("black card: the supplies hold it, and a tube stood on it stands at its place and goes with it (Stage 945)") {
	const std::vector<nlohmann::json> entries = lab::palette(*lab::builtin_tables().species);
	bool offered = false;
	for (const nlohmann::json &e : entries) {
		offered = offered || (e.at("id") == "black_card" && e.at("kind") == "black_card");
	}
	CHECK(offered);
	auto ui = open(on_card());
	must(*ui, R"({"do": "load", "black_card": "holder", "item": "tube", "place": 3})");
	const lab::ItemView card = item(ui->lab(), "holder"), tube = item(ui->lab(), "tube");
	CHECK(card.places.size() == 6);
	CHECK(tube.held_at == 3);
	CHECK(tube.col == card.col + 2);
	CHECK(tube.row + tube.h == card.row + card.h);
	must(*ui, R"({"do": "place", "item": "holder", "at": [4, 10]})");
	CHECK(item(ui->lab(), "tube").col == 6);
	must(*ui, R"({"do": "unload", "black_card": "holder", "place": 3})");
	CHECK(item(ui->lab(), "tube").held_by == -1);
}

TEST_CASE("black card: a tube carried onto it by the pointer stands in the place under it (Stage 945)") {
	auto ui = open(on_card());
	float x0 = 0, y0 = 0, sx = 0, sy = 0, cx = 0, cy = 0;
	const lab::ItemView card = item(ui->lab(), "holder");
	REQUIRE(reach::locate(*ui, "item:tube", x0, y0));
	REQUIRE(reach::locate(*ui, "square:" + std::to_string(card.col + 3) + "," + std::to_string(card.row + 4), sx, sy));
	REQUIRE(reach::locate(*ui, "item:holder", cx, cy));
	ui->pointer(x0, y0, false);
	ui->pointer(x0, y0, true);
	ui->pointer(x0, y0, false);
	sy = cy; // (over the place's column, the card's drawn middle)
	for (int k = 1; k <= 10; ++k) {
		const float s = static_cast<float>(k) / 10.0f;
		ui->pointer(x0 + s * (sx - x0), y0 + s * (sy - y0), false);
		ui->frame(1.0 / 30.0);
	}
	ui->pointer(sx, sy, false);
	ui->pointer(sx, sy, true);
	ui->pointer(sx, sy, false);
	ui->frame(1.0 / 30.0);
	INFO("said: " << ui->message() << "; from " << x0 << "," << y0 << " to " << sx << "," << sy << "; card at " << cx << "," << cy);
	CHECK(item(ui->lab(), "tube").held_by >= 0);
	CHECK(item(ui->lab(), "tube").held_at == 4);
}

TEST_CASE("black card: its card is a body of the optics behind the tube before it, dark against the wall (Stage 945)") {
	auto ui = open(on_card()), rack = open(on_rack());
	must(*ui, R"({"do": "load", "black_card": "holder", "item": "tube", "place": 3})");
	must(*rack, R"({"do": "load", "rack": "holder", "item": "tube", "place": 3})");
	frames(*ui, 90);
	frames(*rack, 90);
	const lab::OpticsScene scene = ui->optics(), plain = rack->optics();
	const int tube = lab::optics_body(scene, "tube");
	REQUIRE(tube >= 0);
	const Body t = body(scene, tube);
	const int card = card_of(scene, t);
	REQUIRE(card >= 0);
	const Body c = body(scene, card);
	CHECK(card < tube); // given before it: in a layer, what is given later is in front
	CHECK(c.depth > t.depth); // and farther from the eye
	// beside the tube, the card where the rack leaves the wall
	const double x = t.x + t.w + 3.0, y = t.y + 0.5 * t.h;
	CHECK(x < c.x + c.w);
	CHECK(lightness(scene, x, y) < 0.3 * lightness(plain, x, y));
}

TEST_CASE("black card: a faint precipitate shows more against it than the same tube in a rack (Stage 945)") {
	const auto contrast = [](const std::string &text, const char *holder) {
		auto ui = open(text);
		must(*ui, std::string(R"({"do": "load", ")") + holder + R"(": "holder", "item": "tube", "place": 3})");
		frames(*ui, 90);
		const double clear = liquid(ui->optics());
		must(*ui, R"({"do": "pour", "from": "soda", "to": "tube", "ml": 1})");
		frames(*ui, 200);
		const double cloudy = liquid(ui->optics());
		MESSAGE(holder << ": clear " << clear << ", with the precipitate " << cloudy);
		return std::abs(cloudy - clear) / clear;
	};
	CHECK(contrast(on_card(), "black_card") > contrast(on_rack(), "rack"));
}

TEST_CASE("black card: the free lab's supplies hold it (Stage 1026)") {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/lab.json");
	REQUIRE(static_cast<bool>(in));
	std::ostringstream text;
	text << in.rdbuf();
	auto ui = open(text.str());
	bool held = false;
	for (const lab::ItemView &s : ui->lab().view().supplies) {
		held = held || (s.id == "black_card" && s.kind == "black_card");
	}
	CHECK(held);
}

TEST_CASE("black card: a tube on it is drawn with it while a hand carries it, at a person's pace (Stage 1787)") {
	auto ui = open(on_card());
	must(*ui, R"({"do": "load", "black_card": "holder", "item": "tube", "place": 3})");
	frames(*ui, 30);
	float cx = 0, cy = 0, tx = 0, ty = 0, tx2 = 0, ty2 = 0;
	REQUIRE(reach::locate(*ui, "item:holder", cx, cy));
	REQUIRE(reach::locate(*ui, "item:tube", tx, ty));
	const Body was = body(ui->optics(), lab::optics_body(ui->optics(), "tube"));
	ui->pointer(cx, cy, false);
	ui->frame(1.0 / 30.0);
	ui->pointer(cx, cy, true);
	ui->frame(1.0 / 30.0);
	ui->pointer(cx, cy, false); // (a click takes it up, as for the tube)
	ui->frame(1.0 / 30.0);
	for (int k = 1; k <= 12; ++k) {
		ui->pointer(cx + 8.0f * static_cast<float>(k), cy - 6.0f * static_cast<float>(k), false);
		ui->frame(1.0 / 30.0);
	}
	float hx = 0, hy = 0;
	REQUIRE(reach::locate(*ui, "item:holder", hx, hy));
	REQUIRE(reach::locate(*ui, "item:tube", tx2, ty2));
	INFO("card from " << cx << "," << cy << " to " << hx << "," << hy << "; tube from " << tx << "," << ty << " to " << tx2 << "," << ty2);
	const Body now = body(ui->optics(), lab::optics_body(ui->optics(), "tube"));
	INFO("tube body " << was.x << "," << was.y << " to " << now.x << "," << now.y);
	CHECK(std::abs(now.x - was.x) + std::abs(now.y - was.y) > 0.5);
	(void)tx2; (void)ty2; (void)hx; (void)hy;
	// // it went with the card, not left standing
}
