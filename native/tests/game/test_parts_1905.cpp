// (Stage 1905, GAME_SPEC §13.3; the user, 2026-12-31: "I want parts to occupy a 2x2 square on the grid, and I want them to be more
// similar to other instruments") a part's footprint, a save from when it was one square laid out anew, a circuit's inside doubled.
#include "lab/instruments.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/part_look.hpp"
#include "lab/signals.hpp"
#include "lab/ui.hpp"
#include "lab/view.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

using nlohmann::json;

std::unique_ptr<lab::Lab> bench() {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/demo.json");
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	auto made = lab::Lab::open(text.str(), why);
	REQUIRE_MESSAGE(made != nullptr, why);
	return made;
}

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

std::string refused(lab::Lab &l, const std::string &command) {
	std::string why;
	CHECK_MESSAGE(!l.command(command, why), command);
	return why;
}

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &i : l.view().items) {
		if (i.id == id) {
			return i;
		}
	}
	FAIL("no item " << id);
	return {};
}

std::unique_ptr<lab::Lab> loaded(const std::string &save) {
	std::string why;
	auto l = lab::Lab::load(save, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

// every part's place set in a save, as an older game wrote it
json &part_of(json &save, const std::string &id) {
	json *found = nullptr;
	for (json &p : save.at("bench").at("signals").at("parts")) {
		found = p.at("id") == id ? &p : found;
	}
	REQUIRE(found != nullptr);
	return *found;
}

bool apart(const lab::ItemView &a, const lab::ItemView &b) { return a.col + a.w <= b.col || b.col + b.w <= a.col || a.row + a.h <= b.row || b.row + b.h <= a.row; }

// nothing on the bench stands over a part, and every part is on the bench
void check_apart(const lab::Lab &l) {
	const lab::LabView v = l.view();
	for (size_t i = 0; i < v.items.size(); ++i) {
		const lab::ItemView &a = v.items[i];
		if (a.part.id.empty() || a.place != "bench") {
			continue;
		}
		CHECK(a.col >= 0);
		CHECK(a.row >= 0);
		CHECK(a.col + a.w <= v.cols);
		CHECK(a.row + a.h <= v.rows);
		for (size_t j = 0; j < v.items.size(); ++j) {
			if (j != i && v.items[j].place == "bench" && v.items[j].col >= 0 && v.items[j].kind != "mark") {
				CHECK_MESSAGE(apart(a, v.items[j]), a.id << " and " << v.items[j].id);
			}
		}
	}
}

} // namespace

TEST_CASE("parts: a part stands on two squares by two, and no other stands on any of them (Stage 1905)") {
	auto l = bench();
	must(*l, R"({"do": "part", "kind": "timer", "at": [3, 1]})");
	CHECK(item(*l, "timer1").w == 2);
	CHECK(item(*l, "timer1").h == 2);
	for (const char *at : { "[4, 1]", "[3, 2]", "[4, 2]", "[2, 0]", "[3, 1]" }) {
		CHECK(refused(*l, std::string(R"({"do": "part", "kind": "alarm", "at": )") + at + "}").find("\"timer1\" stands there") != std::string::npos);
	}
	must(*l, R"({"do": "part", "kind": "alarm", "at": [5, 1]})"); // beside it, touching
	const int cols = l->view().cols;
	CHECK(refused(*l, R"({"do": "part", "kind": "alarm", "at": [)" + std::to_string(cols - 1) + ", 1]}").find("off the bench") != std::string::npos);
	must(*l, R"({"do": "part", "kind": "alarm", "at": [)" + std::to_string(cols - 2) + ", 1]}");
	CHECK(refused(*l, R"({"do": "move", "items": ["timer1"], "by": [1, 0]})").find("stands where") != std::string::npos);
	check_apart(*l);
}

TEST_CASE("parts: a save from when a part was one square opens, its parts on free squares near where they stood, its wires kept; saved again it moves nothing (Stage 1905)") {
	auto l = bench();
	must(*l, R"({"do": "part", "kind": "timer", "at": [3, 1]})");
	must(*l, R"({"do": "part", "kind": "monitor", "at": [6, 1]})");
	must(*l, R"({"do": "part", "kind": "alarm", "at": [9, 1]})");
	must(*l, R"({"do": "part", "kind": "alarm", "at": [12, 1]})");
	must(*l, R"({"do": "wire", "from": "timer1", "to": "alarm1"})");
	const std::string was = l->digest();
	json save = json::parse(l->save());
	part_of(save, "timer1").at("at") = { 3, 1 };
	part_of(save, "monitor1").at("at") = { 4, 1 }; // as close as they could stand
	part_of(save, "alarm1").at("at") = { 4, 2 };
	part_of(save, "alarm2").at("at") = { l->view().cols - 1, 5 }; // in the last column
	auto old = loaded(save.dump());
	CHECK(old->digest() == was); // (where a part stands is not the world)
	check_apart(*old);
	REQUIRE(old->view().wires.size() == 1);
	CHECK(old->view().wires.front().from == "timer1");
	CHECK(old->view().wires.front().to == "alarm1");
	CHECK(item(*old, "alarm2").col == l->view().cols - 2); // a square in, no farther
	CHECK(item(*old, "alarm2").row == 5);
	for (const char *id : { "timer1", "monitor1", "alarm1" }) {
		CHECK(std::abs(item(*old, id).col - 4) <= 4);
		CHECK(std::abs(item(*old, id).row - 1) <= 4);
	}
	const std::vector<lab::Notice> said = old->view().notices;
	CHECK(std::count_if(said.begin(), said.end(), [](const lab::Notice &n) { return n.says.find("parts are larger") != std::string::npos; }) == 1);
	for (const char *id : { "timer1", "monitor1", "alarm1", "alarm2" }) { // (the notice names each that moved, and no other)
		const int was_col = id == std::string("timer1") ? 3 : id == std::string("alarm2") ? l->view().cols - 1 : 4, was_row = id == std::string("alarm1") ? 2 : id == std::string("alarm2") ? 5 : 1;
		const bool moved = item(*old, id).col != was_col || item(*old, id).row != was_row;
		CHECK_MESSAGE(std::any_of(said.begin(), said.end(), [&](const lab::Notice &n) { return n.says.find("parts are larger") != std::string::npos && n.says.find(id) != std::string::npos; }) == moved, id);
	}
	auto again = loaded(old->save());
	for (const char *id : { "timer1", "monitor1", "alarm1", "alarm2" }) {
		CHECK(item(*again, id).col == item(*old, id).col);
		CHECK(item(*again, id).row == item(*old, id).row);
	}
	CHECK(again->view().notices.size() == said.size());
}

TEST_CASE("parts: a circuit from when a part was one square opens with its places doubled; one made now is left as it is (Stage 1905)") {
	auto l = bench();
	must(*l, R"({"do": "part", "kind": "timer", "at": [3, 1]})");
	must(*l, R"({"do": "part", "kind": "monitor", "at": [5, 3]})");
	must(*l, R"({"do": "circuit", "parts": ["timer1", "monitor1"]})");
	CHECK(item(*l, "circuit1").w == 2);
	auto same = loaded(l->save());
	CHECK(item(*same, "circuit1").part.inner_w == item(*l, "circuit1").part.inner_w);
	CHECK(item(*same, "monitor1").col == item(*l, "monitor1").col);
	json save = json::parse(l->save());
	part_of(save, "circuit1").at("inner") = { 6, 4 };
	part_of(save, "monitor1").at("at") = { 1, 0 };
	auto old = loaded(save.dump());
	CHECK(item(*old, "circuit1").part.inner_w == 12);
	CHECK(item(*old, "circuit1").part.inner_h == 8);
	CHECK(item(*old, "timer1").col == 0);
	CHECK(item(*old, "monitor1").col == 2);
	CHECK(item(*old, "monitor1").row == 0);
	must(*old, R"({"do": "uncircuit", "circuit": "circuit1"})");
	check_apart(*old);
	// one thrown away in such a save comes back so too
	must(*l, R"({"do": "trash", "item": "circuit1"})");
	save = json::parse(l->save());
	for (json &p : save.at("bench").at("trash").at("parts")) {
		if (p.at("id") == "circuit1") {
			p.at("inner") = { 6, 4 };
		} else if (p.at("id") == "monitor1") {
			p.at("at") = { 1, 0 };
		}
	}
	old = loaded(save.dump());
	must(*old, R"({"do": "restore", "item": "circuit1"})");
	CHECK(item(*old, "circuit1").part.inner_w == 12);
	CHECK(item(*old, "monitor1").col == 2);
	check_apart(*old);
}

TEST_CASE("parts: where an old save's bench has no room for them all, one goes to the trash with its wires, is told of, and put back is joined as it was (Stage 1905)") {
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [6, 2], "room": {"celsius": 20}, "items": []})", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	must(*l, R"({"do": "part", "kind": "timer", "at": [0, 0]})");
	must(*l, R"({"do": "part", "kind": "monitor", "at": [2, 0]})");
	must(*l, R"({"do": "part", "kind": "alarm", "at": [4, 0]})");
	must(*l, R"({"do": "wire", "from": "timer1", "to": "monitor1"})");
	must(*l, R"({"do": "wire", "from": "monitor1", "to": "alarm1"})");
	json save = json::parse(l->save());
	save.at("bench").at("grid") = { 4, 2 };
	part_of(save, "monitor1").at("at") = { 1, 0 };
	part_of(save, "alarm1").at("at") = { 2, 0 };
	auto old = loaded(save.dump());
	check_apart(*old);
	const lab::LabView v = old->view();
	REQUIRE(v.trash.size() == 1);
	const std::string id = v.items[static_cast<size_t>(v.trash.front())].id;
	CHECK(std::count_if(v.notices.begin(), v.notices.end(), [&](const lab::Notice &n) { return n.says.find("no room on the bench for " + id + ":") != std::string::npos; }) == 1);
	// room made, and it is put back: both wires again
	const std::string away = id == "alarm1" ? "timer1" : "alarm1";
	const lab::ItemView was = item(*old, away);
	must(*old, R"({"do": "scrap", "part": ")" + away + "\"}");
	must(*old, R"({"do": "place", "item": ")" + id + R"(", "at": [)" + std::to_string(was.col) + ", " + std::to_string(was.row) + "]}");
	CHECK(item(*old, id).place == "bench");
	const std::vector<lab::Wire> wires = old->view().wires;
	CHECK(std::any_of(wires.begin(), wires.end(), [&](const lab::Wire &w) { return w.from == id || w.to == id; }));
	check_apart(*old);
}

TEST_CASE("parts: a sign's curves are curves: at the closest view no stroke lies a tenth of a pixel from the true arc, and none is thicker than the sketch's (Stage 1905; the user, 2027-01-02)") {
	namespace pl = lab::part_look;
	using At = std::array<double, 2>;
	const auto arc = [](double x, double y, double r, double from, double to) {
		std::vector<At> p;
		for (int k = 0; k <= 20000; ++k) {
			const double a = 6.283185307179586 * (from + (to - from) * k / 20000.0);
			p.push_back({ x + r * std::cos(a), y + r * std::sin(a) });
		}
		return p;
	};
	const auto quad = [](At a, At c, At b) {
		std::vector<At> p;
		for (int k = 0; k <= 20000; ++k) {
			const double u = k / 20000.0, v = 1.0 - u;
			p.push_back({ v * v * a[0] + 2 * u * v * c[0] + u * u * b[0], v * v * a[1] + 2 * u * v * c[1] + u * u * b[1] });
		}
		return p;
	};
	// the sketch's own curves, each told by where it is and how many strokes it is drawn by, in the order they are drawn
	struct Curve {
		const char *kind;
		size_t first, count;
		std::vector<At> is;
	};
	const Curve curves[] = {
		{ "timer", 0, 72, arc(0, 0, 20, 0, 1) },
		{ "controller", 0, 72, arc(0, 0, 18, 0, 1) },
		{ "monitor", 0, 24, quad({ -26, 0 }, { 0, -26 }, { 26, 0 }) },
		{ "monitor", 24, 24, quad({ 26, 0 }, { 0, 26 }, { -26, 0 }) },
		{ "alarm", 1, 12, quad({ 20, 12 }, { 13, 4 }, { 13, -6 }) },
		{ "alarm", 14, 36, arc(0, -6, 13, 0.5, 1) },
		{ "alarm", 50, 12, quad({ -13, -6 }, { -13, 4 }, { -20, 12 }) },
	};
	const double side = 34.0 * static_cast<double>(lab::VIEW_MOST); // (a part's side at the closest view, pixels)
	for (const Curve &c : curves) {
		const std::vector<std::array<float, 5>> s = pl::sign(c.kind);
		REQUIRE(s.size() >= c.first + c.count);
		const double px = static_cast<double>(pl::sign_at(c.kind)[2]) * side, unit = 1.0 / static_cast<double>(pl::SIGN); // (of a box's unit)
		double worst = 0.0;
		for (size_t k = c.first; k < c.first + c.count; ++k) {
			for (const double u : { 0.0, 0.5, 1.0 }) {
				const double x = static_cast<double>(s[k][0]) + u * static_cast<double>(s[k][2] - s[k][0]), y = static_cast<double>(s[k][1]) + u * static_cast<double>(s[k][3] - s[k][1]);
				double near = 1e30;
				for (const At &p : c.is) {
					near = std::min(near, std::hypot(x - p[0] * unit, y - p[1] * unit));
				}
				worst = std::max(worst, near * px);
			}
		}
		MESSAGE(c.kind << " from stroke " << c.first << ": " << worst << " px off its curve at the closest view");
		for (const double view : { 1.0, 4.0, static_cast<double>(lab::VIEW_MOST) }) { // (the opening view, the usual one, the closest)
			CHECK(worst * view / static_cast<double>(lab::VIEW_MOST) <= pl::CURVE_OFF_PX);
		}
	}
	for (const char *kind : { "timer", "monitor", "alarm", "notice", "writer", "controller", "circuit" }) {
		const std::vector<std::array<float, 5>> s = pl::sign(kind);
		CHECK(s.size() <= 96); // (the pass's PRINT_TRIED)
		for (const std::array<float, 5> &st : s) {
			const bool dot = std::hypot(st[2] - st[0], st[3] - st[1]) < 0.01f;
			CHECK((dot || st[4] <= (pl::has_figure(kind) ? pl::PEN : pl::PEN_LARGE)));
		}
	}
}

TEST_CASE("parts: each stroke of a sign is drawn as wide as itself, not as its widest: beside the eye's line, as far as its pupil is wide, is the case (Stage 1905)") {
	namespace pl = lab::part_look;
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": []})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "part", "kind": "monitor", "at": [20, 12]})", why), why);
	ui->frame(0.1);
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("item:monitor1", x, y));
	ui->zoom(x, y, 8.0f);
	ui->frame(1.0);
	ui->frame(0.1);
	REQUIRE(ui->locate("item:monitor1", x, y));
	const float side = 34.0f * ui->view().scale;
	const std::array<float, 3> at = pl::sign_at("monitor");
	const float cx = x + (at[0] - 0.5f) * side, cy = y + (at[1] - 0.5f) * side, half = at[2] * side, top = cy - 13.0f / 24.0f * half;
	const auto light = [&](float px, float py) { return lab::optics_through(ui->optics(), static_cast<int>(px), static_cast<int>(py), 500.0); };
	CHECK(light(cx, cy) < 0.5 * light(cx, top - 5.0f / 128.0f * side)); // (its pupil dark, the case over its lid light: 5 of 128, inside the pupil's 7)
	CHECK(light(cx, top) < 0.7 * light(cx, top - 5.0f / 128.0f * side)); // (its lid's line between)
	CHECK(light(cx, top + 4.0f / 128.0f * side) == doctest::Approx(light(cx, top - 5.0f / 128.0f * side)).epsilon(0.02)); // (and light again under it)
}

TEST_CASE("parts: a display's digits: seven pointed segments, its unlit ones faint behind, and at the opening view no digit is read as another (Stage 1905; the user, 2027-01-02)") {
	namespace in = lab::instruments;
	namespace pl = lab::part_look;
	const auto light = [](const std::array<uint8_t, 3> &c) { // (sRGB's relative luminance, WCAG 2)
		const auto lin = [](double v) { return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
		return 0.2126 * lin(c[0] / 255.0) + 0.7152 * lin(c[1] / 255.0) + 0.0722 * lin(c[2] / 255.0);
	};
	const auto contrast = [&](const std::array<uint8_t, 3> &a, const std::array<uint8_t, 3> &b) { return (std::max(light(a), light(b)) + 0.05) / (std::min(light(a), light(b)) + 0.05); };
	MESSAGE("lit " << contrast(in::SEGMENT_LIT, in::SEGMENT_GLASS) << " to 1, unlit " << contrast(in::SEGMENT_UNLIT, in::SEGMENT_GLASS) << " to 1, lit over unlit " << contrast(in::SEGMENT_LIT, in::SEGMENT_UNLIT));
	CHECK(contrast(in::SEGMENT_LIT, in::SEGMENT_GLASS) >= 4.5);
	CHECK(contrast(in::SEGMENT_LIT, in::SEGMENT_UNLIT) >= 4.5);
	CHECK(contrast(in::SEGMENT_UNLIT, in::SEGMENT_GLASS) < 1.5);
	CHECK(contrast(in::SEGMENT_UNLIT, in::SEGMENT_GLASS) > 1.1); // (seen at all)
	const int lit[10] = { 6, 2, 5, 5, 4, 5, 6, 3, 7, 6 };
	// each digit as the opening view shows it, 27 pixels by 10, its light a pixel's mean; with its unlit segments and without
	const int w = 27, h = 10;
	const auto seen = [&](const std::string &text, bool unlit) {
		std::vector<double> out(static_cast<size_t>(w * h), 0.0);
		lab::Picture p;
		in::plot_segments(text, p, pl::DISPLAY_PX, 8);
		for (int y = 0; y < p.h; ++y) {
			for (int x = 0; x < p.w; ++x) {
				const uint8_t *c = p.at(x, y);
				const double l = light({ c[0], c[1], c[2] });
				out[static_cast<size_t>(y * h / p.h * w + x * w / p.w)] += unlit || l > 2.0 * light(in::SEGMENT_UNLIT) ? l : light(in::SEGMENT_GLASS);
			}
		}
		return out;
	};
	for (int d = 0; d < 10; ++d) {
		const std::string text(1, static_cast<char>('0' + d));
		const std::vector<in::Segment> s = in::segments(text, pl::DISPLAY_PX);
		CHECK(s.size() == 7);
		CHECK(std::count_if(s.begin(), s.end(), [](const in::Segment &g) { return g.lit; }) == lit[d]);
		CHECK(std::is_partitioned(s.begin(), s.end(), [](const in::Segment &g) { return !g.lit; })); // (the lit drawn over the unlit)
		const std::vector<double> is = seen(text, true);
		int best = -1;
		double least = 1e30;
		for (int o = 0; o < 10; ++o) {
			const std::vector<double> as = seen(std::string(1, static_cast<char>('0' + o)), false);
			double apart = 0.0;
			for (size_t k = 0; k < is.size(); ++k) {
				apart += (is[k] - as[k]) * (is[k] - as[k]);
			}
			if (apart < least) {
				least = apart;
				best = o;
			}
		}
		CHECK(best == d);
	}
}

TEST_CASE("parts: rested on, a part's card says what it is set to, and no temperature or room of its own (Stage 1905)") {
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": []})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (const char *c : { R"({"do": "part", "kind": "timer", "at": [20, 12]})", R"({"do": "set", "part": "timer1", "seconds": 240})", R"({"do": "part", "kind": "alarm", "at": [26, 12]})" }) {
		REQUIRE_MESSAGE(ui->lab().command(c, why), why);
	}
	ui->frame(1.0 / 60.0);
	for (const auto &[part, says] : { std::pair<const char *, const char *>{ "timer1", "left of" }, { "alarm1", "rings when its input turns on" } }) {
		INFO(part);
		float x = 0.0f, y = 0.0f;
		REQUIRE(ui->locate(std::string("item:") + part, x, y));
		ui->pointer(x, y, false);
		std::string drawn;
		for (int f = 0; f < 120; ++f) {
			ui->frame(1.0 / 60.0);
			drawn = ui->draw().text;
		}
		CHECK(drawn.find(says) != std::string::npos);
		CHECK(drawn.find("0.00 C") == std::string::npos);
		CHECK(drawn.find("mL of") == std::string::npos);
	}
}

TEST_CASE("parts: a display's digits are one colour at the closest view too, no stripes of red, green and blue as a screen's (Stage 1905; the user, 2027-01-02)") {
	namespace pl = lab::part_look;
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": []})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "part", "kind": "timer", "at": [20, 12]})", why), why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "set", "part": "timer1", "seconds": 528})", why), why); // (8:48)
	ui->frame(0.1);
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("item:timer1", x, y));
	ui->zoom(x, y, 16.0f);
	ui->frame(1.0);
	ui->frame(0.1);
	REQUIRE(ui->locate("item:timer1", x, y));
	const float side = 34.0f * ui->view().scale, left = x - 0.5f * side + pl::DISPLAY_X * side, top = y - 0.5f * side + pl::DISPLAY_Y * side;
	const auto &scene = ui->optics();
	std::vector<std::array<double, 3>> lit;
	double most = 0.0;
	for (float py = top + 0.15f * pl::DISPLAY_H * side; py < top + 0.85f * pl::DISPLAY_H * side; py += 7.0f) {
		for (float px = left + 0.3f * pl::DISPLAY_W * side; px < left + 0.97f * pl::DISPLAY_W * side; px += 1.0f) { // (every pixel across: a stripe is one wide)
			const auto at = [&](double nm) { return lab::optics_through(scene, static_cast<int>(px), static_cast<int>(py), nm); };
			lit.push_back({ at(460.0), at(530.0), at(620.0) });
			most = std::max(most, lit.back()[1]);
		}
	}
	double least_r = 1e9, most_r = 0.0, least_b = 1e9, most_b = 0.0;
	int read = 0;
	for (const auto &l : lit) {
		if (l[1] > 0.7 * most) { // (on a lit segment, whole)
			++read;
			least_r = std::min(least_r, l[2] / l[1]);
			most_r = std::max(most_r, l[2] / l[1]);
			least_b = std::min(least_b, l[0] / l[1]);
			most_b = std::max(most_b, l[0] / l[1]);
		}
	}
	MESSAGE(read << " of " << lit.size() << " pixels on lit segments: red over green " << least_r << " to " << most_r << ", blue over green " << least_b << " to " << most_b);
	CHECK(read > 200);
	CHECK(most_r - least_r < 0.05);
	CHECK(most_b - least_b < 0.05);
}

TEST_CASE("parts: the other instruments' display is as it was: no segment of a part's in it (Stage 1905)") {
	lab::Picture p;
	lab::instruments::plot_display("12.34 g", p);
	CHECK(p.w == 96);
	CHECK(p.h == 15);
	bool soft = false;
	for (size_t k = 0; k + 2 < p.rgb.size(); k += 3) {
		const std::array<int, 3> c{ p.rgb[k], p.rgb[k + 1], p.rgb[k + 2] };
		soft = soft || !(c == std::array<int, 3>{ 0, 0, 0 } || c == std::array<int, 3>{ 70, 235, 190 } || c == std::array<int, 3>{ 5, 11, 9 } || c == std::array<int, 3>{ 40, 150, 120 });
	}
	CHECK_FALSE(soft);
}
