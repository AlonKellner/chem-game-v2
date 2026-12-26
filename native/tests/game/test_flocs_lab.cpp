// A precipitate's flocs in the lab (GAME_SPEC §11, A precipitate's flocs; Stage 316): born through its liquid, clumped,
// settled over minutes.
#include "lab/colour.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <array>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

namespace {

using nlohmann::json;

std::string bench(const std::string &items) {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [)" + items + "]}";
}
std::string beaker(const std::string &id, int col, const std::string &contents) {
	return R"({"id": ")" + id + R"(", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [)" + std::to_string(col) + R"(, 7], "contents": )" + contents + "}";
}
std::unique_ptr<lab::Lab> open(const std::string &text) {
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}
void wait(lab::Lab &l, double seconds) {
	ok(l, json{ { "do", "wait" }, { "seconds", seconds } }.dump());
}
lab::ItemView item(lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return {};
}

// the top of what it holds up, a share of its condensed height: its highest sample by height holding a twentieth of
// their mean (mixed through: all of it, where it holds any up)
double cloud_top(const lab::ItemView &v) {
	if (v.held_by_height.empty()) {
		return v.suspended > 0.0 ? 1.0 : 0.0;
	}
	for (size_t k = v.held_by_height.size(); k-- > 0;) {
		if (v.held_by_height[k] > 0.05f) {
			return static_cast<double>(k + 1) / static_cast<double>(v.held_by_height.size());
		}
	}
	return 0.0;
}

// the top of what is seen of its solids, a share of its condensed height: its cloud's, or its sludge's where that stands
// higher (what lies, at its bed's share)
double seen_top(const lab::ItemView &v) {
	const double sludge = v.condensed_ml > 0.0 && v.bed_share > 0.0 ? (1.0 - v.suspended) * v.solid_ml / v.bed_share / v.condensed_ml : 0.0;
	return std::max(cloud_top(v), std::min(sludge, 1.0));
}

} // namespace

TEST_CASE("flocs: copper hydroxide made unstirred is a cloud through its liquid that flocs and settles over minutes; the bench's own solids lie (Stage 316)") {
	// the precipitate bench's: 0.01 mol of copper sulfate in 50 g of water, 0.025 mol of sodium hydroxide poured in
	auto l = open(bench(beaker("copper", 4, R"({"water": {"g": 50}, "copper_sulfate_aq": {"mol": 0.01}})") + "," +
			beaker("base", 10, R"({"water": {"g": 25}, "sodium_hydroxide_aq": {"mol": 0.025}})") + "," +
			beaker("sand", 16, R"({"water": {"g": 100}, "copper_oxide": {"g": 1, "particles": 700000}})")));
	CHECK(item(*l, "sand").suspended == 0.0); // (what a bench sets out lies)
	ok(*l, R"({"do": "pour", "from": "base", "to": "copper", "ml": 25})");
	wait(*l, 2);
	const double born = item(*l, "copper").suspended;
	MESSAGE("held up as it is made: " << born << ", its grains " << item(*l, "copper").grain_um << " um");
	CHECK(born > 0.9);
	// (Stage 316, Kynch's zones) its cloud's top falls as its sludge rises; where its flocs fill the liquid, it is a sludge
	// that packs as its network drains: what is seen of it sinks over minutes
	double half = -1.0, quarter = -1.0, was = 1.0, most_fell = 0.0;
	for (int k = 1; k <= 120; ++k) {
		wait(*l, 15);
		const lab::ItemView v = item(*l, "copper");
		const double top = seen_top(v);
		if (k <= 12 || k % 8 == 0) {
			MESSAGE((k * 0.25) << " min: held up " << v.suspended << ", seen to " << top << " of its depth, its sludge at " << v.bed_share << "; flocs " << v.floc_um << " um falling " << v.floc_mm_s << " mm/s");
		}
		if (half < 0.0 && top < 0.5) {
			half = k * 0.25;
		}
		if (quarter < 0.0 && top < 0.25) {
			quarter = k * 0.25;
		}
		most_fell = std::max(most_fell, was - top);
		was = top;
	}
	MESSAGE("seen under half its depth at " << half << " min, under a quarter at " << quarter << " min; the most it fell in 15 s " << most_fell);
	CHECK(half > 1.0); // (minutes: Guerra and others' flocs, a centimetre a few seconds' fall at their most, hindered)
	CHECK(quarter > 0.0);
	CHECK(quarter < 30.0); // (not the grains' day)
	CHECK(most_fell < 0.25); // (it sinks, never vanishes)
}

TEST_CASE("flocs: a little base makes a thinner cloud whose flocs grow slower, then sweep each other down; drawn as they grow (Stage 316)") {
	// the same copper sulfate, 5 mL of the base: some 0.24 g of copper hydroxide through 55 mL
	auto l = open(bench(beaker("copper", 4, R"({"water": {"g": 50}, "copper_sulfate_aq": {"mol": 0.01}})") + "," +
			beaker("base", 10, R"({"water": {"g": 25}, "sodium_hydroxide_aq": {"mol": 0.025}})")));
	ok(*l, R"({"do": "pour", "from": "base", "to": "copper", "ml": 5})");
	wait(*l, 2);
	const double born = item(*l, "copper").suspended;
	double seen = -1.0, cleared = -1.0;
	// (looked at every 5 s: they run together and come down within a minute)
	for (int k = 1; k <= 720; ++k) {
		wait(*l, 5);
		const lab::ItemView v = item(*l, "copper");
		const bool drawn = v.flocs_per_ml > 0.0 && v.floc_um > 2.0 * v.grain_um && v.fine_share > 0.5 && v.floc_mm_s > 0.0;
		if (k % 6 == 0 && (k <= 60 || k % 60 == 0)) {
			MESSAGE((k / 12.0) << " min: held up " << v.suspended << " (its top " << cloud_top(v) << "), flocs " << v.floc_um << " um falling " << v.floc_mm_s << " mm/s, " << v.flocs_per_ml << " a mL; drawn " << drawn);
		}
		if (seen < 0.0 && drawn && v.floc_um > 100.0) {
			seen = k / 12.0;
		}
		if (cleared < 0.0 && v.suspended == 0.0) {
			cleared = k / 12.0;
		}
	}
	MESSAGE("born held up " << born << "; flocs of 0.1 mm drawn from " << seen << " min, cleared at " << cleared << " min");
	CHECK(born > 0.9);
	CHECK(seen > 0.0); // (its flocs past a tenth of a millimetre while they are drawn)
	CHECK(cleared > 5.0); // (fewer grains meet less often: slower than the 25 mL's 3 min)
	CHECK(cleared < 20.0);
}

// The user's look (2026-12-10): a held-up cloud's beaker, a minute and a half after its base, turned black at its floor
// as its flocs came to be drawn. Its mean extinction times its chord is some hundreds: shown at the phase from its two
// colours, exp of it overflowed single precision (inf / inf), and under its liquid's floor its flocs were drawn as none
// against their mean. Zoomed to its floor, the phase moving: in single precision, as the GPU runs it, every pixel a
// colour; in double, its truth's (single precision's own error under a beaker's floor, some 4.7 here with or without
// flocs, is older than them)
TEST_CASE("flocs: a thick cloud's floor, its flocs drawn, is shown at the phase as its truth, never black (Stage 316)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/precipitate.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ok(ui->lab(), R"({"do": "pour", "from": "base", "to": "beaker", "ml": 10})");
	ui->frame(1.0 / 60.0);
	// (Stage 679) the beaker found where it is now: fitted at 4x, its liquid's floor 8 px over its foot (the glass's floor
	// between); zoomed to the view's most, 16x, about its middle 59 px over its foot, the floor 4 x 51 px under that
	float zx = 0.0f, zy = 0.0f;
	REQUIRE(ui->locate("item:beaker@0.5,1.0", zx, zy)); // (its foot's middle)
	zy -= 20.0f; // (Stage 779: about a point nearer its foot, the beaker low on the screen in the first view: its floor kept on it)
	ui->zoom(zx, zy, 16.0f);
	wait(ui->lab(), 60.0); // (Stage 485: its fronts over the beaker's own section, it clears by some 85 s; a minute, its flocs drawn)
	ui->frame(1.0 / 60.0);
	lab::OpticsScene scene = ui->optics();
	const int body = lab::optics_body(scene, "beaker");
	REQUIRE(body >= 0);
	namespace L = lab::optics_layout;
	REQUIRE(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::FLOCS_DRAWN) * 4] > 0.0f); // (its flocs drawn)
	// (Stage 779) where its foot is now, from its body's box: the zoom about a point near the view's edge is held inside the room
	const float *box = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::RECT) * 4];
	const float fx = box[0] + box[2] / 2.0f, fy = box[1] + box[3];
	const int x0 = static_cast<int>(fx) - 127, y0 = static_cast<int>(fy) - 4 * 59 + 4 * 51 - 8, w = 40, h = 30;
	MESSAGE("zoomed about " << zx << ", " << zy << "; its foot at " << fx << ", " << fy);
	REQUIRE(x0 >= 0);
	REQUIRE(y0 >= 0);
	REQUIRE(x0 + w <= 1920);
	REQUIRE(y0 + h <= 1080); // (its liquid's floor some 8 px under y0, its glass's under it)
	lab::OpticsFrames single(x0, y0, w, h, 16.0, 1, true), exact(x0, y0, w, h, 16.0, 1, false);
	for (int k = 0; k < 24; ++k) {
		scene.phase = static_cast<float>(5.0 + k / 60.0);
		scene.phase_moved = k > 0;
		single.frame(scene);
		exact.frame(scene);
	}
	const auto lab_of = [](const double rgb[3]) {
		return lab::to_lab(chem::optics::Xyz{ 0.4124564 * rgb[0] + 0.3575761 * rgb[1] + 0.1804375 * rgb[2], 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2],
			0.0193339 * rgb[0] + 0.1191920 * rgb[1] + 0.9503041 * rgb[2] });
	};
	int dark = 0;
	double most = 0.0;
	for (int y = y0; y < y0 + h; y += 2) {
		for (int x = x0; x < x0 + w; x += 4) {
			double rgb[3], truth[3];
			single.colour(scene, x, y, rgb);
			dark += std::isfinite(rgb[0] + rgb[1] + rgb[2]) && rgb[0] + rgb[1] + rgb[2] > 0.03 ? 0 : 1;
			exact.colour(scene, x, y, rgb);
			lab::optics_truth(scene, x, y, truth);
			most = std::max(most, lab::eye_difference(lab_of(rgb), lab_of(truth)));
		}
	}
	MESSAGE("its floor at the phase: " << dark << " pixels black or not a number in single precision; in double at most " << most << " from the truth");
	CHECK(dark == 0);
	CHECK(most < 2.0);
}

// The user's look (2026-12-10): the base poured, "nothing changes visually". A held-up cloud is opaque within a tenth of
// a millimetre; it turned the room's light back through half its chord of blue liquid, so it showed the liquid's colour.
// From the mean depth of its first scattering it is its own: lighter and greyer than the solution it clouds.
TEST_CASE("flocs: a cloud born in a coloured liquid is seen as its own colour, not its liquid's (Stage 316)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/precipitate.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto seen = [&]() {
		ui->frame(1.0 / 60.0);
		const lab::OpticsScene &scene = ui->optics();
		const int body = lab::optics_body(scene, "beaker");
		REQUIRE(body >= 0);
		namespace L = lab::optics_layout;
		const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS) * 4];
		double rgb[3];
		lab::optics_truth(scene, static_cast<int>(rect[0] + rect[2] * 0.5f), static_cast<int>(rect[1] + rect[3]) - 15, rgb); // (its liquid's middle, low)
		return lab::to_lab(chem::optics::Xyz{ 0.4124564 * rgb[0] + 0.3575761 * rgb[1] + 0.1804375 * rgb[2], 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2],
			0.0193339 * rgb[0] + 0.1191920 * rgb[1] + 0.9503041 * rgb[2] });
	};
	const lab::CieLab solution = seen();
	ok(ui->lab(), R"({"do": "pour", "from": "base", "to": "beaker", "ml": 10})");
	for (int k = 0; k < 24; ++k) { // (Stage 837: what a pour clouds comes in over the pour's third of a second)
		ui->frame(1.0 / 60.0);
	}
	const lab::CieLab cloud = seen();
	const double chroma = std::hypot(solution.a, solution.b), cloud_chroma = std::hypot(cloud.a, cloud.b);
	MESSAGE("the solution L " << solution.l << " chroma " << chroma << "; its cloud L " << cloud.l << " chroma " << cloud_chroma << ", " << lab::eye_difference(solution, cloud) << " apart");
	CHECK(cloud.l > solution.l + 3.0);
	CHECK(cloud_chroma < chroma - 8.0);
	CHECK(lab::eye_difference(solution, cloud) > 7.0);
}

// The user's second look (2026-12-10): the cloud cleared abruptly, its colour to clear and its flocs' fall a sudden switch;
// the third (2026-12-10): a clear front swept down it, then the whole beaker changed at once. Its column's layers (the
// user's choice): the flocs grow as the base poured in mixes, then settle hindered through its depth onto a bulky
// sludge that packs ever slower, drawn by height. Every 5 s at a person's pace over 20 min, sixteen heights of its
// liquid: what changes at once is where its cloud's top passes, never all of it; it clears in minutes; its sludge, once
// it lies, is bulky and only ever packs
TEST_CASE("flocs: zone settling: a cloud settles by height onto a bulky sludge that packs; seen every 5 s, never all of it changing at once (Stage 316)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/precipitate.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ok(ui->lab(), R"({"do": "pour", "from": "base", "to": "beaker", "ml": 10})");
	namespace L = lab::optics_layout;
	constexpr int HEIGHTS = 16;
	// its liquid's colour at sixteen heights from just over its floor to just under its level, down its middle
	const auto seen = [&]() {
		ui->frame(1.0 / 60.0);
		const lab::OpticsScene scene = ui->optics();
		const int body = lab::optics_body(scene, "beaker");
		REQUIRE(body >= 0);
		const auto vec = [&](int k, int part) { return static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + k) * 4 + static_cast<size_t>(part)]); };
		const double level = vec(L::FORM, 2), floor_row = vec(L::RECT, 1) + vec(L::RECT, 3) - vec(L::REFRACT, 2) / vec(L::FORM, 1);
		std::array<lab::CieLab, HEIGHTS> out{};
		for (int h = 0; h < HEIGHTS; ++h) {
			double rgb[3];
			const double row = floor_row - (h + 0.5) / HEIGHTS * (floor_row - level);
			lab::optics_truth(scene, static_cast<int>(vec(L::RECT, 0) + vec(L::RECT, 2) * 0.5), static_cast<int>(row), rgb);
			out[static_cast<size_t>(h)] = lab::to_lab(chem::optics::Xyz{ 0.4124564 * rgb[0] + 0.3575761 * rgb[1] + 0.1804375 * rgb[2], 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2],
				0.0193339 * rgb[0] + 0.1191920 * rgb[1] + 0.9503041 * rgb[2] });
		}
		return out;
	};
	std::array<lab::CieLab, HEIGHTS> was = seen();
	int most_at_once = 0;
	double most_at = 0.0, bed_was = -1.0, cleared = -1.0, sludge = -1.0;
	for (int k = 1; k <= 240; ++k) {
		wait(ui->lab(), 5.0);
		const lab::ItemView v = item(ui->lab(), "beaker");
		const std::array<lab::CieLab, HEIGHTS> now = seen();
		int changed = 0;
		for (int h = 0; h < HEIGHTS; ++h) {
			changed += lab::eye_difference(now[static_cast<size_t>(h)], was[static_cast<size_t>(h)]) > 10.0 ? 1 : 0;
		}
		if (changed > most_at_once) {
			most_at_once = changed;
			most_at = k * 5.0;
		}
		if (k % 12 == 0 || k <= 24) {
			MESSAGE((k * 5) << " s: held " << v.suspended << ", seen to " << seen_top(v) << ", its cloud's top " << cloud_top(v) << ", flocs " << v.floc_um << " um at " << v.floc_mm_s << " mm/s, its sludge at " << v.bed_share << "; " << changed << " of its heights changed, its middle L " << now[HEIGHTS / 2].l);
		}
		if (cleared < 0.0 && v.suspended == 0.0) {
			cleared = k * 5.0;
			sludge = v.bed_share;
		}
		if (cleared > 0.0) {
			CHECK(v.bed_share >= bed_was); // (it only ever packs)
			bed_was = v.bed_share;
		}
		was = now;
	}
	MESSAGE("the most of its " << HEIGHTS << " heights changed in 5 s: " << most_at_once << " (at " << most_at << " s); cleared at " << cleared / 60.0 << " min, its sludge at " << sludge << ", packed to " << bed_was);
	CHECK(most_at_once <= HEIGHTS / 2);
	CHECK(cleared > 60.0); // (Stage 316, Kynch's zones: its flocs formed under the pour's stream in some 15 s, its cloud's top sinks
	// to the sludge rising to meet it over a minute and more, not seconds; 75 s since Stage 522, its sludge no longer held to
	// the beaker's narrower foot)
	CHECK(sludge < 0.05); // (bulky: a tenth of a heap's packing at most)
	CHECK(bed_was > sludge); // (and packing)
	CHECK(bed_was < 0.5);
}

// The user's fourth look (2026-12-13): "it just flickers from 1 layer to 3 layers, to 2 layers, back to 1, the solids
// cone grows larger, becomes smaller". Kynch's zones in one cell: played frame by frame at 1x (60 frames a second) for
// four minutes after 25 mL of the base is poured, what is held up, what is seen of it (its cloud's top, its sludge's) and
// what lies (its bulk, drawn) move by a hair a frame and never back and forth; its colour at sixteen heights, each second,
// never all of it at once
// ctest: threads 2
TEST_CASE("flocs: Kynch's zones played frame by frame at 1x: what is held up, seen and lying moves by a hair a frame, never back and forth (Stage 316)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/precipitate.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ok(ui->lab(), R"({"do": "pour", "from": "base", "to": "beaker", "ml": 25})");
	namespace L = lab::optics_layout;
	constexpr int HEIGHTS = 16;
	const auto seen = [&]() {
		const lab::OpticsScene scene = ui->optics();
		const int body = lab::optics_body(scene, "beaker");
		REQUIRE(body >= 0);
		const auto vec = [&](int k, int part) { return static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + k) * 4 + static_cast<size_t>(part)]); };
		const double level = vec(L::FORM, 2), floor_row = vec(L::RECT, 1) + vec(L::RECT, 3) - vec(L::REFRACT, 2) / vec(L::FORM, 1);
		std::array<lab::CieLab, HEIGHTS> out{};
		for (int h = 0; h < HEIGHTS; ++h) {
			double rgb[3];
			const double row = floor_row - (h + 0.5) / HEIGHTS * (floor_row - level);
			lab::optics_truth(scene, static_cast<int>(vec(L::RECT, 0) + vec(L::RECT, 2) * 0.5), static_cast<int>(row), rgb);
			out[static_cast<size_t>(h)] = lab::to_lab(chem::optics::Xyz{ 0.4124564 * rgb[0] + 0.3575761 * rgb[1] + 0.1804375 * rgb[2], 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2],
				0.0193339 * rgb[0] + 0.1191920 * rgb[1] + 0.9503041 * rgb[2] });
		}
		return out;
	};
	const auto lies_of = [](const lab::ItemView &v) { // (what lies, drawn: its bulk, a share of its condensed volume)
		return v.condensed_ml > 0.0 && v.bed_share > 0.0 ? (1.0 - v.suspended) * v.solid_ml / v.bed_share / v.condensed_ml : 0.0;
	};
	const int64_t began = ui->lab().view().ticks;
	ui->frame(1.0 / 60.0);
	lab::ItemView was = item(ui->lab(), "beaker");
	std::array<lab::CieLab, HEIGHTS> colour_was = seen();
	double most_held = 0.0, most_top = 0.0, most_lies = 0.0;
	int most_top_at = 0;
	int turns_held = 0, turns_lies = 0, most_at_once = 0;
	double last_held_step = 0.0, last_lies_step = 0.0;
	constexpr int FRAMES = 60 * 240;
	for (int f = 1; f <= FRAMES; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::ItemView v = item(ui->lab(), "beaker");
		const double held_step = v.suspended - was.suspended, lies_step = lies_of(v) - lies_of(was);
		most_held = std::max(most_held, std::fabs(held_step));
		if (std::fabs(seen_top(v) - seen_top(was)) > most_top) {
			most_top = std::fabs(seen_top(v) - seen_top(was));
			most_top_at = f;
		}
		most_lies = std::max(most_lies, std::fabs(lies_step));
		// (back and forth: a step of over a thousandth one way right after one the other way)
		turns_held += std::fabs(held_step) > 1e-3 && std::fabs(last_held_step) > 1e-3 && (held_step > 0.0) != (last_held_step > 0.0) ? 1 : 0;
		turns_lies += std::fabs(lies_step) > 1e-3 && std::fabs(last_lies_step) > 1e-3 && (lies_step > 0.0) != (last_lies_step > 0.0) ? 1 : 0;
		last_held_step = std::fabs(held_step) > 1e-3 ? held_step : last_held_step;
		last_lies_step = std::fabs(lies_step) > 1e-3 ? lies_step : last_lies_step;
		if (f % 60 == 0) {
			const std::array<lab::CieLab, HEIGHTS> colour = seen();
			int changed = 0;
			for (int h = 0; h < HEIGHTS; ++h) {
				changed += lab::eye_difference(colour[static_cast<size_t>(h)], colour_was[static_cast<size_t>(h)]) > 10.0 ? 1 : 0;
			}
			most_at_once = std::max(most_at_once, changed);
			colour_was = colour;
			if (f % (60 * 15) == 0) {
				MESSAGE((f / 60) << " s: held " << v.suspended << ", seen to " << seen_top(v) << ", lying " << lies_of(v) << " of it at " << v.bed_share << "; " << changed << " heights changed in 1 s");
			}
		}
		was = v;
	}
	const double seconds = static_cast<double>(ui->lab().view().ticks - began) / 6.0e7 /* (the clock's ticks a second) */;
	MESSAGE(seconds << " s played; the most a frame moved: held " << most_held << ", seen " << most_top << ", lying " << most_lies << "; turned back: held " << turns_held << ", lying " << turns_lies << "; the most heights changed in 1 s " << most_at_once << "; seen moved most at frame " << most_top_at);
	CHECK(seconds > 0.9 * FRAMES / 60.0); // (at 1x)
	CHECK(most_top <= 1.0 / lab::ItemView::HELD_SAMPLES + 1e-9); // (a front moves, a sample of its height a frame at most)
	CHECK(most_lies < 0.01);
	CHECK(turns_held == 0);
	CHECK(turns_lies == 0);
	CHECK(most_at_once <= HEIGHTS / 4);
}

TEST_CASE("flocs: a settling bed's edge at a tenth of the clock, through the pass's own frames: a frame its pixels are traced again shows what the frames before did, no row jumping; its sludge level (Stage 316)") {
	// The user's fifth look (2026-12-13): at 0.1x the bed's cone grew for a frame and shrank back, again and again. Its
	// bed grows by a 64th of a pixel every few frames, and each time the pixels whose rays pass it were traced again and
	// their histories started again: the first frame of one shows its fixed estimate alone, which reads the held-up
	// solids where its beam enters the beaker, a row from where its bent rays cross them (12 % of the light at the bed's
	// edge). Now a young history whose rays moved and whose estimate did not keeps what its corrections found at one
	// point's weight (Stage 440's rule halves a settled one), and shows it. (Two things restarted them oftener, both gone: water's vapour from the hydroxide's
	// slow dehydration drawn as a gas's bubbles every other step, and the solids' long-wave row summed in float.)
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/precipitate.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ok(ui->lab(), R"({"do": "pour", "from": "base", "to": "beaker", "ml": 10})");
	ok(ui->lab(), R"({"do": "wait", "seconds": 55})");
	{
		float x = 0, y = 0;
		REQUIRE(reach::locate(*ui, "speed:0.1", x, y));
		ui->pointer(x, y, false);
		ui->pointer(x, y, true);
		ui->pointer(x, y, false);
	}
	namespace L = lab::optics_layout;
	ui->frame(1.0 / 60.0);
	lab::OpticsScene scene = ui->optics();
	const int body = lab::optics_body(scene, "beaker");
	REQUIRE(body >= 0);
	const auto vec = [&](int k, int part) { return static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + k) * 4 + static_cast<size_t>(part)]); };
	const double floor_row = vec(L::RECT, 1) + vec(L::RECT, 3) - vec(L::REFRACT, 2) / vec(L::FORM, 1), level = vec(L::FORM, 2);
	const int cx = static_cast<int>(vec(L::RECT, 0) + vec(L::RECT, 2) * 0.5), x0 = cx - 3, y0 = static_cast<int>(level), y1 = static_cast<int>(floor_row) + 2;
	lab::OpticsFrames frames(x0, y0, 7, y1 - y0, 16.0, 1, true); // (single precision, as the GPU)
	frames.split(true);
	const auto lum = [](const double *c) { return 0.2126 * c[0] + 0.7152 * c[1] + 0.0722 * c[2]; };
	double heap_was = vec(L::FORM, 3), worst = 0.0, most_jump = 0.0;
	std::vector<double> rows_were;
	int moved = 0, restarts = 0, worst_row = -1, worst_frame = -1;
	constexpr int WARM = 60, FRAMES = 240;
	for (int f = 0; f < WARM + FRAMES; ++f) {
		ui->frame(1.0 / 60.0);
		scene = ui->optics();
		frames.frame(scene);
		if (f < WARM) {
			continue; // (its histories as a person's frames leave them)
		}
		moved += vec(L::FORM, 3) != heap_was ? 1 : 0;
		heap_was = vec(L::FORM, 3);
		std::vector<double> rows_now;
		for (int y = y0; y < y1; ++y) {
			double pass = 0.0, truth = 0.0;
			for (int x = x0; x < x0 + 7; ++x) {
				double rgb[3];
				frames.colour(scene, x, y, rgb);
				pass += lum(rgb);
				lab::optics_truth(scene, x, y, rgb);
				truth += lum(rgb);
				restarts += frames.restarted(x, y) ? 1 : 0;
			}
			rows_now.push_back(pass / 7.0);
			if (!rows_were.empty()) {
				most_jump = std::max(most_jump, std::fabs(pass / 7.0 - rows_were[static_cast<size_t>(y - y0)]));
			}
			if (std::fabs(pass - truth) / 7.0 > worst) {
				worst = std::fabs(pass - truth) / 7.0;
				worst_row = y - y0;
				worst_frame = f;
			}
		}
		rows_were = rows_now;
	}
	MESSAGE("the bed drawn anew in " << moved << " of " << FRAMES << " frames; " << restarts << " pixel histories started again; a row's most from one frame to the next " << most_jump << "; the worst row " << worst << " of the light from the truth's (row " << worst_row << " of " << y1 - y0 << ", frame " << worst_frame << ")");
	CHECK(moved >= 5); // (it grows: drawn anew every few dozen frames, level since the sixth look: 7 of 240)
	CHECK(vec(L::MORE, 2) > 1.0e4); // (the sixth look: its sludge drawn level, a heap whose foot is past any vessel, not a powder's cone)
	// (before: a row 10 % of the light from one frame to the next and back, 9.5 % from the truth, 8,068 histories
	// started again; with the young history kept 1.6 %, 1.6 % (unsettled pixels' noise, both ways, for frames together)
	// and 32; drawn level, 0.8 %, 1.3 % and none)
	CHECK(most_jump < 0.02);
	CHECK(worst < 0.025);
	CHECK(restarts < 100);
}
