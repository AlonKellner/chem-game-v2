// The user's play (2026-12-25, Stage 1358; their look at Stage 1196's nickel crystals): a beaker of a nickel salt's
// solution boiled down on a burner: "many flickering specks near the water's depletion and while crystals form". Their
// save (native/tests/data/nickel_crystals_specks.json) played on at a person's pace, frames of 1/60 s, walked for SM1
// (GAME_SPEC §18: nothing on the bench changes at once; lab/smooth.hpp).
#include "lab/colour.hpp"
#include "chem/optics.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/smooth.hpp"
#include "lab/smooth_screen.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string read_save(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

std::unique_ptr<lab::Ui> opened() {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read_save("native/tests/data/nickel_crystals_specks.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	return ui;
}

// what drew a body: its item and its role (ui_compose's `who/role`, the scene's IDS x), as chem_tool smooth names it
std::string named(const lab::OpticsScene &scene, int body, const lab::Lab &lab) {
	namespace L = lab::optics_layout;
	if (body < 0) {
		return "the wall";
	}
	if (scene.table.empty() || body >= static_cast<int>(scene.table[0])) {
		return "body " + std::to_string(body);
	}
	const float tag = scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::IDS) * 4];
	std::vector<std::string> roles = { "", "body", "cap", "print", "steam", "stopper", "vapour", "soot", "flame", "flame_inner", "tube", "gauze", "leg left", "leg right" };
	for (const lab::ItemView &item : lab.view().items) {
		std::vector<std::string> own = roles;
		for (const lab::SubstanceView &x : item.contents) {
			own.push_back("deposit/" + x.species);
			own.push_back("deposit/" + x.species + "/in");
		}
		for (const std::string &role : own) {
			const std::string id = role.empty() ? item.id : item.id + "/" + role;
			if (tag == static_cast<float>(1 + (std::hash<std::string>{}(id) % ((1u << 20) - 1)))) {
				return id;
			}
		}
	}
	return "body " + std::to_string(body);
}

} // namespace

TEST_CASE("nickel specks: timeline (Stage 1358)" * doctest::skip()) {
	std::unique_ptr<lab::Ui> ui = opened();
	for (int f = 0; f < 60 * 60 * 30; ++f) {
		ui->frame(1.0 / 60.0);
		if (f % 1800 == 0) {
			const lab::LabView v = ui->lab().view();
			std::ostringstream o;
			for (const lab::ItemView &i : v.items) {
				double water = 0.0, solid = 0.0;
				for (const lab::SubstanceView &x : i.contents) {
					water += x.species == "water" && x.phase == 'l' ? x.g : 0.0;
					solid += x.phase == 's' ? x.g : 0.0;
				}
				if (water + solid > 0.0) {
					o << " " << i.id << ": " << water << " g water, " << solid << " g solid, " << i.celsius << " C, boiling " << i.boiling << ", layers " << i.layers.size() << ";";
				}
			}
			MESSAGE("min " << f / 3600.0 << " ticks " << v.ticks << ":" << o.str());
		}
	}
}

TEST_CASE("nickel specks: points (Stage 1358)" * doctest::skip()) {
	// resume points of the user's play: before its crystals' first (lab 1177.5 s), before its 215 s jump, before X3 stopped it
	std::unique_ptr<lab::Ui> ui = opened();
	const char *out = std::getenv("OUT");
	REQUIRE(out != nullptr);
	const std::vector<std::pair<int64_t, const char *>> at = { { 70900000000, "crystals" }, { 79300000000, "late" }, { 79840000000, "x3" } };
	size_t next = 0;
	for (int f = 0; f < 60 * 60 * 18 && next < at.size(); ++f) {
		ui->frame(1.0 / 60.0);
		if (ui->lab().view().ticks >= at[next].first) {
			std::ofstream(std::string(out) + "/" + at[next].second + ".json") << ui->resume_point();
			MESSAGE(at[next].second << " at ticks " << ui->lab().view().ticks);
			++next;
		}
	}
	CHECK(next == at.size());
}

TEST_CASE("nickel specks: explore old (Stage 1358)" * doctest::skip()) {
	std::unique_ptr<lab::Ui> ui = opened();
	const int LEAD = 60 * 60 * 13 + 1800; // 13.5 min: the green bottle's last 47 g of water, its crystals to come
	for (int f = 0; f < LEAD; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const std::string point = ui->resume_point();
	lab::SmoothScreen screen(*ui, [point] {
		std::string why;
		std::unique_ptr<lab::Ui> u = lab::Ui::open(point, why);
		REQUIRE_MESSAGE(u != nullptr, why);
		return u;
	});
	lab::SmoothWalk walk(screen, lab::SmoothMeasure{});
	const int MOST = 60 * 60 * 4 + 1800;
	for (int f = 0; f < MOST; ++f) {
		walk.frame(1.0 / 60.0);
		if (f % 600 == 0) {
			const lab::LabView v = ui->lab().view();
			for (const lab::ItemView &i : v.items) {
				if (i.id == "green") {
					double water = 0.0, solid = 0.0;
					for (const lab::SubstanceView &x : i.contents) {
						water += x.species == "water" && x.phase == 'l' ? x.g : 0.0;
						solid += x.phase == 's' ? x.g : 0.0;
					}
					MESSAGE("frame " << f << " ticks " << v.ticks << ": water " << water << " g, solids " << solid << " g, " << i.celsius << " C, found " << walk.report().found.size());
				}
			}
		}
	}
	walk.finish();
	MESSAGE("paused " << ui->paused() << " failure '" << ui->lab().failure() << "'");
	const lab::SmoothReport &r = walk.report();
	MESSAGE("frames " << r.frames << " found " << r.found.size() << " unresolved " << r.unresolved);
	for (const lab::SmoothFound &f : r.found) {
		std::ostringstream c;
		for (const std::string &s : f.causes) {
			c << s << "; ";
		}
		MESSAGE(f.screen_s << " s (lab " << f.lab_s << "): tile " << f.move.x << "," << f.move.y << " eye " << f.move.eye << " samples " << f.move.samples << " tiles " << f.move.tiles << " body " << f.move.body << " excl '" << f.excluded << "' causes " << c.str());
	}
}

TEST_CASE("nickel specks: the jumps named (Stage 1358)" * doctest::skip()) {
	std::unique_ptr<lab::Ui> ui = opened();
	const std::vector<double> at_s = { 1175.0, 1316.0 }; // two seconds of the lab before each jump the first walk found
	const auto ticks_of = [&] { return ui->lab().view().ticks; };
	for (const double s0 : at_s) {
		while (static_cast<double>(ticks_of()) < s0 * 6.0e7) {
			ui->frame(1.0 / 60.0);
		}
		const std::string point = ui->resume_point();
		lab::SmoothScreen screen(*ui, [point] {
			std::string why;
			std::unique_ptr<lab::Ui> u = lab::Ui::open(point, why);
			REQUIRE_MESSAGE(u != nullptr, why);
			return u;
		});
		lab::SmoothWalk walk(screen, lab::SmoothMeasure{});
		walk.keep_scenes(true);
		for (int f = 0; f < 60 * 5; ++f) {
			walk.frame(1.0 / 60.0);
		}
		walk.finish();
		for (const lab::SmoothFound &f : walk.report().found) {
			const lab::OpticsScene *scene = f.move.body_after ? f.after.get() : f.before.get();
			MESSAGE("from " << s0 << " s: +" << f.screen_s << " s (lab " << f.lab_s << "): tile " << f.move.x << "," << f.move.y << " eye " << f.move.eye << " tiles " << f.move.tiles
					<< " body " << (scene ? named(*scene, f.move.body, ui->lab()) : std::string("?")) << " differ " << f.move.differ.size());
			for (const auto &[id, what] : f.move.differ) {
				MESSAGE("   differs: body id " << id << " what " << what);
			}
		}
	}
}

// every pixel of the green bottle's rectangle (and a margin), frame by frame, at the renderer's first frame: what changes,
// and what changes and comes back within two frames (a flicker), where SM1's samples (one in four pixels) may miss it
TEST_CASE("nickel specks: pixels (Stage 1358)" * doctest::skip()) {
	namespace L = lab::optics_layout;
	std::unique_ptr<lab::Ui> ui = opened();
	const auto ticks_of = [&] { return ui->lab().view().ticks; };
	for (const double s0 : { 1150.0, 1200.0, 1300.0 }) {
		while (static_cast<double>(ticks_of()) < s0 * 6.0e7) {
			ui->frame(1.0 / 60.0);
		}
		ui->frame(1.0 / 60.0);
		const lab::OpticsScene &first = ui->optics();
		const int body = lab::optics_body(first, "green");
		REQUIRE(body >= 0);
		const float *r = &first.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::RECT) * 4];
		MESSAGE("lab " << s0 << " s: the bottle's rect " << r[0] << " " << r[1] << " " << r[2] << " " << r[3]);
		const int x0 = std::clamp(static_cast<int>(std::floor(std::min(r[0], r[0] + r[2]))) - 8, 0, 1919), y0 = std::clamp(static_cast<int>(std::floor(std::min(r[1], r[1] + r[3]))) - 8, 0, 1079);
		const int w = std::clamp(static_cast<int>(std::fabs(r[2])) + 16, 1, 400), h = std::clamp(static_cast<int>(std::fabs(r[3])) + 16, 1, 600);
		MESSAGE("  read at " << x0 << "," << y0 << " " << w << "x" << h);
		std::vector<std::vector<lab::CieLab>> frames;
		const int FRAMES = 30;
		for (int f = 0; f < FRAMES; ++f) {
			ui->frame(1.0 / 60.0);
			const lab::OpticsScene &scene = ui->optics();
			std::vector<lab::CieLab> px(static_cast<size_t>(w * h));
			for (int y = 0; y < h; ++y) {
				for (int x = 0; x < w; ++x) {
					double rgb[3];
					lab::smooth_first(scene, x0 + x, y0 + y, rgb);
					px[static_cast<size_t>(y * w + x)] = lab::to_lab(chem::optics::Xyz{ 0.4124564 * rgb[0] + 0.3575761 * rgb[1] + 0.1804375 * rgb[2], 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2],
							0.0193339 * rgb[0] + 0.1191920 * rgb[1] + 0.9503041 * rgb[2] });
				}
			}
			frames.push_back(std::move(px));
		}
		const auto eye = [](const lab::CieLab &a, const lab::CieLab &b) { return std::sqrt((a.l - b.l) * (a.l - b.l) + (a.a - b.a) * (a.a - b.a) + (a.b - b.b) * (a.b - b.b)); };
		for (int f = 1; f < FRAMES; ++f) {
			int changed = 0, flicker = 0, big = 0;
			std::ostringstream where;
			for (size_t k = 0; k < frames[static_cast<size_t>(f)].size(); ++k) {
				const double d = eye(frames[static_cast<size_t>(f)][k], frames[static_cast<size_t>(f - 1)][k]);
				changed += d > 4.0 ? 1 : 0;
				big += d > 15.0 ? 1 : 0;
				if (d > 4.0 && f + 1 < FRAMES && eye(frames[static_cast<size_t>(f + 1)][k], frames[static_cast<size_t>(f - 1)][k]) < 2.0) {
					if (++flicker <= 4) {
						where << " " << x0 + static_cast<int>(k) % w << "," << y0 + static_cast<int>(k) / w << " (" << d << ")";
					}
				}
			}
			MESSAGE("  frame " << f << ": changed " << changed << ", by much " << big << ", flicker " << flicker << where.str());
		}
	}
}

// the bottle's pictures, frame by frame, as raw sRGB bytes into $OUT (seen by eye)
TEST_CASE("nickel specks: pictures (Stage 1358)" * doctest::skip()) {
	std::unique_ptr<lab::Ui> ui = opened();
	const char *out = std::getenv("OUT");
	REQUIRE(out != nullptr);
	const auto ticks_of = [&] { return ui->lab().view().ticks; };
	const int x0 = 319, y0 = 380, w = 381, h = 220;
	for (const double s0 : { 1200.0, 1300.0 }) {
		while (static_cast<double>(ticks_of()) < s0 * 6.0e7) {
			ui->frame(1.0 / 60.0);
		}
		for (int f = 0; f < 30; ++f) {
			ui->frame(1.0 / 60.0);
			const lab::OpticsScene &scene = ui->optics();
			std::string bytes(static_cast<size_t>(w * h * 3), '\0');
			for (int y = 0; y < h; ++y) {
				for (int x = 0; x < w; ++x) {
					double rgb[3];
					lab::smooth_first(scene, x0 + x, y0 + y, rgb);
					for (int c = 0; c < 3; ++c) {
						const double v = std::clamp(rgb[c], 0.0, 1.0), srgb = v <= 0.0031308 ? 12.92 * v : 1.055 * std::pow(v, 1.0 / 2.4) - 0.055;
						bytes[static_cast<size_t>((y * w + x) * 3 + c)] = static_cast<char>(static_cast<int>(std::lround(srgb * 255.0)));
					}
				}
			}
			std::ofstream(std::string(out) + "/f" + std::to_string(static_cast<int>(s0)) + "_" + std::to_string(f) + ".rgb", std::ios::binary) << bytes;
		}
	}
}

// one frame at 1300 s, the bottle's foot: the renderer's first frame against the truth (the converged picture)
TEST_CASE("nickel specks: truth (Stage 1358)" * doctest::skip()) {
	std::unique_ptr<lab::Ui> ui = opened();
	const char *out = std::getenv("OUT");
	REQUIRE(out != nullptr);
	while (static_cast<double>(ui->lab().view().ticks) < 1300.0 * 6.0e7) {
		ui->frame(1.0 / 60.0);
	}
	const int x0 = 600, y0 = 490, w = 100, h = 80;
	for (int f = 0; f < 3; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::OpticsScene &scene = ui->optics();
		for (const bool truth : { false, true }) {
			if (truth && f > 0) {
				continue;
			}
			std::string bytes(static_cast<size_t>(w * h * 3), '\0');
			for (int y = 0; y < h; ++y) {
				for (int x = 0; x < w; ++x) {
					double rgb[3];
					(truth ? lab::optics_truth : lab::smooth_first)(scene, x0 + x, y0 + y, rgb);
					for (int c = 0; c < 3; ++c) {
						const double v = std::clamp(rgb[c], 0.0, 1.0), srgb = v <= 0.0031308 ? 12.92 * v : 1.055 * std::pow(v, 1.0 / 2.4) - 0.055;
						bytes[static_cast<size_t>((y * w + x) * 3 + c)] = static_cast<char>(static_cast<int>(std::lround(srgb * 255.0)));
					}
				}
			}
			std::ofstream(std::string(out) + (truth ? "/truth" : "/first") + std::to_string(f) + ".rgb", std::ios::binary) << bytes;
		}
	}
}
