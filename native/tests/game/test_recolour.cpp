// T-REN-3's Phase 0 (Stage 167; docs/TDD_167_RECOLOUR.md): what a pixel that bends light would lose if it kept the
// geometry of its correction rays, binned, and coloured them anew, in place of their light. The study prints where
// LAB_RECOLOUR_STUDY is set; its self-test runs always.
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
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

// A play's scenes at the frames asked: each (mark, the frame within it, counted from 1), as the screen composes it
struct Take {
	std::string mark;
	int frame = 0;
};
std::vector<lab::OpticsScene> scenes_of(const std::string &play_text, const std::vector<Take> &takes) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	// the experiments' catalogue, as a host opens it, where the play chooses its bench from it
	if (play_text.find("menu:experiments") != std::string::npos)
		REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(play_text, play, why), why);
	std::vector<lab::OpticsScene> out(takes.size());
	std::vector<bool> got(takes.size(), false);
	std::map<std::string, int> in_mark;
	std::string last;
	for (int i = 0; i < 20000 && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
		const std::string mark = play.mark();
		if (mark != last) {
			in_mark[mark] = 0; // (a mark met again counts from its start again)
			last = mark;
		}
		const int n = ++in_mark[mark];
		for (size_t t = 0; t < takes.size(); ++t) {
			if (!got[t] && takes[t].mark == mark && takes[t].frame == n) {
				out[t] = ui->optics();
				got[t] = true;
			}
		}
		if (std::find(got.begin(), got.end(), false) == got.end()) {
			break; // (every scene asked for taken: the rest of the play is not needed)
		}
	}
	for (size_t t = 0; t < takes.size(); ++t) {
		REQUIRE_MESSAGE(got[t], takes[t].mark << " frame " << takes[t].frame);
	}
	return out;
}

// the scene with every liquid's absorption (the first row of each set, in the visible) times `by`
lab::OpticsScene darker(const lab::OpticsScene &scene, double by) {
	lab::OpticsScene out = scene;
	const size_t row = static_cast<size_t>(lab::optics_layout::ROW), set_rows = static_cast<size_t>(lab::optics_layout::ROWS_PER_SET) * row;
	const size_t base = static_cast<size_t>(out.table[3]);
	for (size_t set = 0; set < base / set_rows; ++set) {
		for (size_t i = 0; i < row; ++i) {
			out.rows[set * set_rows + i] = static_cast<float>(out.rows[set * set_rows + i] * by);
		}
	}
	return out;
}

void print(const char *what, const lab::RecolourStudy &s, const std::vector<std::string> &colour_names, const lab::OpticsScene &scene) {
	std::printf("\n== %s (%d bodies): %d bending pixels (%d by a grating left out), %lld rays (%lld reached a neighbour)\n", what, static_cast<int>(scene.table[0]), s.pixels, s.gratings, static_cast<long long>(s.rays), static_cast<long long>(s.chained));
	std::printf("   routes a pixel: %.2f (", s.routes);
	for (size_t k = 0; k < s.routes_of.size(); ++k) {
		std::printf("%s%zu%s: %d", k ? ", " : "", k + 1, k + 1 == s.routes_of.size() ? "+" : "", s.routes_of[k]);
	}
	std::printf("); the mirrors' share of the light %.4f; a route's chord spread %.3f\n", s.mirror_share, s.chord_spread);
	std::printf("   legs a ray, their share of the light: the mirror's meeting nothing %.3f (%.4f), meeting a body %.3f (%.4f); a later branch's meeting nothing %.3f (%.4f), meeting a body %.3f (%.4f)\n",
			s.legs_a_ray[0][0], s.leg_share[0][0], s.legs_a_ray[0][1], s.leg_share[0][1], s.legs_a_ray[1][0], s.leg_share[1][0], s.legs_a_ray[1][1], s.leg_share[1][1]);
	for (size_t c = 0; c < s.colours.size(); ++c) {
		std::printf("   -- coloured as %s\n", colour_names[c].c_str());
		for (size_t v = 0; v < s.names.size(); ++v) {
			const lab::RecolourVariant &r = s.colours[c][v];
			std::printf("      %-34s mean %6.3f  p99 %6.3f  worst %7.3f (%4.0f,%4.0f)  >1 %4d  >2 %4d  >8 %3d  floats %6.1f\n", s.names[v].c_str(), r.mean, r.p99, r.worst, r.worst_x, r.worst_y, r.over_1, r.over_2, r.visible, r.floats);
		}
	}
	std::fflush(stdout);
}

std::string cost_play(int stir_frames) {
	std::string text = read("data/plays/cost.json");
	const std::string stir = "{\"frames\": 360, \"mark\": \"stir\"}";
	const size_t at = text.find(stir);
	REQUIRE(at != std::string::npos);
	text.replace(at, stir.size(), "{\"frames\": " + std::to_string(stir_frames) + ", \"mark\": \"stir\"}");
	return text;
}

} // namespace

TEST_CASE("recolour: each ray its own bin is each ray coloured anew, under its own colours and others (Stage 167)") {
	const std::vector<lab::OpticsScene> scenes = scenes_of(read("data/plays/cost.json"), { { "settled", 1 } });
	const lab::OpticsScene dark = darker(scenes[0], 8.0);
	const lab::RecolourStudy s = lab::optics_recolour_study(scenes[0], { &scenes[0], &dark }, 24, 4, 4);
	REQUIRE(s.pixels > 0);
	REQUIRE(s.names.size() > 1);
	for (const auto &colour : s.colours) {
		CHECK(colour[0].pixels == s.pixels);
		CHECK(colour[0].worst < 1.0e-6);
	}
	// not coloured anew is the picture as it was under its own colours, and another under the darker liquids: the study
	// sees the change it measures
	CHECK(s.names[1].find("not coloured anew") == 0);
	CHECK(s.colours[0][1].worst < 1.0e-6);
	CHECK(s.colours[1][1].worst > 1.0);
}

TEST_CASE("recolour: the study, printed where LAB_RECOLOUR_STUDY is set (Stage 167)") {
	if (std::getenv("LAB_RECOLOUR_STUDY") == nullptr) {
		return;
	}
	const int step = std::getenv("LAB_RECOLOUR_STEP") != nullptr ? std::atoi(std::getenv("LAB_RECOLOUR_STEP")) : 8;
	const int bands = 16, per_band = std::getenv("LAB_RECOLOUR_PER_BAND") != nullptr ? std::atoi(std::getenv("LAB_RECOLOUR_PER_BAND")) : 8;
	{
		// the cost play's flask, stirred 20 s: its vortex at its size from about 10 s, its malachite dissolving
		const std::vector<lab::OpticsScene> s = scenes_of(cost_play(2400), { { "stir", 1440 }, { "stir", 1500 }, { "stir", 1800 }, { "stir", 2400 }, { "fast", 360 } });
		const lab::OpticsScene quarter = darker(s[0], 0.25), four = darker(s[0], 4.0), sixteen = darker(s[0], 16.0);
		print("the stir at 12 s", lab::optics_recolour_study(s[0], { &s[0], &s[1], &s[2], &s[3], &s[4], &quarter, &four, &sixteen }, step, bands, per_band),
				{ "itself", "12.5 s", "15 s", "20 s", "then 3 s at 600x", "liquids x0.25", "liquids x4", "liquids x16" }, s[0]);
	}
	{
		// the cost play's flask at rest after the pour, and its settled bench
		const std::vector<lab::OpticsScene> s = scenes_of(read("data/plays/cost.json"), { { "rest", 90 }, { "settled", 60 } });
		const lab::OpticsScene four = darker(s[0], 4.0), sixteen = darker(s[0], 16.0);
		print("the flask at rest", lab::optics_recolour_study(s[0], { &s[0], &four, &sixteen }, step, bands, per_band), { "itself", "liquids x4", "liquids x16" }, s[0]);
	}
	{
		// Le Chatelier's bench: seven tubes, three in the steaming bath (the re-keying T-GPU-4 was for)
		const std::vector<lab::OpticsScene> s = scenes_of(read("data/plays/tubes.json"), { { "settled", 1 }, { "settled", 300 } });
		const lab::OpticsScene four = darker(s[0], 4.0), sixteen = darker(s[0], 16.0);
		print("Le Chatelier's tubes", lab::optics_recolour_study(s[0], { &s[0], &s[1], &four, &sixteen }, step, bands, per_band), { "itself", "2.5 s on", "liquids x4", "liquids x16" }, s[0]);
	}
	{
		// the titration's bench, its burette running
		const std::vector<lab::OpticsScene> s = scenes_of(read("data/plays/volumetric.json"), { { "running", 1 } });
		const lab::OpticsScene four = darker(s[0], 4.0), sixteen = darker(s[0], 16.0);
		print("the titration", lab::optics_recolour_study(s[0], { &s[0], &four, &sixteen }, step, bands, per_band), { "itself", "liquids x4", "liquids x16" }, s[0]);
	}
}

namespace {

// Frame by frame through a play: whether the scene's geometry moved (a body's shape tag, or the bodies), or only its
// colours (a body's colour tag or content tags, or the rows), and what the pass's frames (in single precision, every
// eighth pixel, as test_cost's) spent: the pixels read, their rays, of them the corrections', the beams traced, the
// histories started again. By the play's marks.
struct MarkCount {
	int frames = 0, geometry = 0, colour = 0;
	int64_t read = 0, rays = 0, corrections = 0, restarted = 0;
	double beams = 0.0;
};
void frames_of(const char *what, const std::string &play_text) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(play_text, play, why), why);
	const int step = 8;
	lab::OpticsFrames frames(step / 2, step / 2, 1920 / step, 1080 / step, 16.0, step, true);
	frames.routes(std::getenv("LAB_RECOLOUR_ROUTES_OFF") == nullptr); // (Stage 170: the corrections kept as light alone, to compare)
	std::vector<std::pair<std::string, MarkCount>> marks;
	lab::OpticsScene last;
	const size_t block = static_cast<size_t>(lab::optics_layout::SHAPE_BLOCK) * 4, body = static_cast<size_t>(lab::optics_layout::BODY_VECS) * 4;
	for (int i = 0; i < 20000 && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
		const lab::OpticsScene &scene = ui->optics();
		frames.frame(scene);
		const std::string mark = play.mark().empty() ? "(between)" : play.mark();
		if (marks.empty() || marks.back().first != mark) {
			marks.emplace_back(mark, MarkCount{});
		}
		MarkCount &c = marks.back().second;
		++c.frames;
		bool geometry = last.table.empty() || last.table[0] != scene.table[0] || last.shapes.size() != scene.shapes.size();
		bool colour = false;
		const int bodies = static_cast<int>(scene.table[0]);
		for (int b = 0; !geometry && b < bodies; ++b) {
			const size_t t = static_cast<size_t>(b) * block + 7 * 4;
			geometry = geometry || (t + 3 < scene.shapes.size() && scene.shapes[t] != last.shapes[t]);
			colour = colour || (t + 3 < scene.shapes.size() && (scene.shapes[t + 2] != last.shapes[t + 2] || scene.shapes[t + 3] != last.shapes[t + 3]));
			const size_t ids = static_cast<size_t>(lab::optics_layout::HEADER_VECS) * 4 + static_cast<size_t>(b) * body + 4 * 4;
			colour = colour || scene.table[ids + 1] != last.table[ids + 1];
		}
		colour = !geometry && (colour || scene.rows != last.rows);
		c.geometry += geometry ? 1 : 0;
		c.colour += colour ? 1 : 0;
		c.read += frames.read();
		c.rays += frames.rays();
		c.corrections += frames.corrections();
		c.beams += frames.beams_traced();
		for (int y = step / 2; y < 1080; y += step) {
			for (int x = step / 2; x < 1920; x += step) {
				c.restarted += frames.restarted(x, y) ? 1 : 0;
			}
		}
		last = scene;
	}
	std::printf("\n== %s, frame by frame (the screen's every %dth pixel; counts a frame, scaled to the whole screen)\n", what, step);
	std::printf("   %-12s %6s %9s %8s %10s %10s %12s %8s %10s\n", "mark", "frames", "geometry", "colour", "read", "rays", "corrections", "beams", "restarted");
	for (const auto &[mark, c] : marks) {
		const double n = std::max(c.frames, 1), s = static_cast<double>(step) * step;
		std::printf("   %-12s %6d %9d %8d %10.0f %10.0f %12.0f %8.0f %10.0f\n", mark.c_str(), c.frames, c.geometry, c.colour, static_cast<double>(c.read) * s / n, static_cast<double>(c.rays) * s / n, static_cast<double>(c.corrections) * s / n, c.beams * s / n,
				static_cast<double>(c.restarted) * s / n);
	}
	std::fflush(stdout);
}

} // namespace

TEST_CASE("recolour: what changes frame by frame and what the pass spends on it, printed where LAB_RECOLOUR_FRAMES is set (Stage 167)") {
	if (std::getenv("LAB_RECOLOUR_FRAMES") == nullptr) {
		return;
	}
	if (std::getenv("LAB_RECOLOUR_TUBES") != nullptr) { // (Le Chatelier's tubes alone)
		frames_of("Le Chatelier's tubes", read("data/plays/tubes.json"));
		return;
	}
	frames_of("the cost play, its stir 20 s", cost_play(2400));
	frames_of("Le Chatelier's tubes", read("data/plays/tubes.json"));
	frames_of("the titration", read("data/plays/volumetric.json"));
}
