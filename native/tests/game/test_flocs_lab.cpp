// A precipitate's flocs in the lab (GAME_SPEC §11, A precipitate's flocs; Stage 316): born through its liquid, clumped,
// settled over minutes.
#include "lab/colour.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <array>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <string>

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
	double half = -1.0, cleared = -1.0;
	for (int k = 1; k <= 60; ++k) {
		wait(*l, 30);
		const lab::ItemView v = item(*l, "copper");
		if (k <= 10 || k % 10 == 0) {
			const double minutes = k * 0.5;
			MESSAGE((minutes) << " min: held up " << v.suspended << ", flocs " << v.floc_um << " um falling " << v.floc_mm_s << " mm/s; grains " << v.grain_um << " um, solid " << v.solid_ml << " mL");
		}
		if (half < 0.0 && v.suspended < 0.5 * born) {
			half = k * 0.5;
		}
		if (cleared < 0.0 && v.suspended == 0.0) {
			cleared = k * 0.5;
		}
	}
	MESSAGE("half settled at " << half << " min, all at " << cleared << " min");
	CHECK(half > 1.0); // (a cloud for minutes: Guerra and others' flocs, a centimetre a few seconds' fall at their most)
	CHECK(cleared > 0.0);
	CHECK(cleared < 30.0); // (not the grains' day)
}

TEST_CASE("flocs: a little base makes a thinner cloud whose flocs grow slower, then sweep each other down; drawn as they grow (Stage 316)") {
	// the same copper sulfate, 5 mL of the base: some 0.24 g of copper hydroxide through 55 mL
	auto l = open(bench(beaker("copper", 4, R"({"water": {"g": 50}, "copper_sulfate_aq": {"mol": 0.01}})") + "," +
			beaker("base", 10, R"({"water": {"g": 25}, "sodium_hydroxide_aq": {"mol": 0.025}})")));
	ok(*l, R"({"do": "pour", "from": "base", "to": "copper", "ml": 5})");
	wait(*l, 2);
	const double born = item(*l, "copper").suspended;
	double seen = -1.0, cleared = -1.0;
	for (int k = 1; k <= 120; ++k) {
		wait(*l, 30);
		const lab::ItemView v = item(*l, "copper");
		const bool drawn = v.flocs_per_ml > 0.0 && v.floc_um > 2.0 * v.grain_um && v.fine_share > 0.5 && v.floc_mm_s > 0.0;
		if (k <= 10 || k % 10 == 0) {
			MESSAGE((k * 0.5) << " min: held up " << v.suspended << " (its top " << cloud_top(v) << "), flocs " << v.floc_um << " um falling " << v.floc_mm_s << " mm/s, " << v.flocs_per_ml << " a mL; drawn " << drawn);
		}
		if (seen < 0.0 && drawn && v.floc_um > 100.0) {
			seen = k * 0.5;
		}
		if (cleared < 0.0 && v.suspended == 0.0) {
			cleared = k * 0.5;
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
	ui->zoom(1127.0f, 560.0f, 16.0f);
	wait(ui->lab(), 90.0);
	ui->frame(1.0 / 60.0);
	lab::OpticsScene scene = ui->optics();
	const int body = lab::optics_body(scene, "beaker");
	REQUIRE(body >= 0);
	namespace L = lab::optics_layout;
	REQUIRE(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::FLOCS_DRAWN) * 4] > 0.0f); // (its flocs drawn)
	const int x0 = 1000, y0 = 590, w = 40, h = 30; // (its liquid's floor at about y 598, its glass's under it)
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
		if (k % 12 == 0) {
			MESSAGE((k * 5) << " s: its top " << cloud_top(v) << ", flocs " << v.floc_um << " um at " << v.floc_mm_s << " mm/s, its sludge at " << v.bed_share << "; " << changed << " of its heights changed, its middle L " << now[HEIGHTS / 2].l);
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
	CHECK(cleared > 180.0); // (minutes, not seconds)
	CHECK(sludge < 0.05); // (bulky: a tenth of a heap's packing at most)
	CHECK(bed_was > sludge); // (and packing)
	CHECK(bed_was < 0.5);
}
