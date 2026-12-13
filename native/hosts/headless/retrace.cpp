// chem_tool study retrace (Stage 347; GAME_SPEC §19, §12.3; T-GPU-5): why a play's pixels are traced again. An
// experiment's census play (data/plays/census.json with its id, as tools/census.py plays it) is played as the host
// plays it, and the optical pass's own frames step every eighth pixel across and down (`--step`) in single precision,
// as the GPU steps them (the lean pass first). Each mark says how many pixels were read, how many the full pass stepped,
// how many beams were traced again and why (Stage 248's reasons: OpticsPixelWork::keep), the corrections taken, and
// which of the bodies' drawn values moved and in how many frames (what a pixel's record is held to). No GPU, and
// the same on every machine and under any load: what the GPU's census cannot tell apart from its own spread.
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#ifndef CHEM_REPO_ROOT
#define CHEM_REPO_ROOT "."
#endif

extern "C" long long *g445_map; // TEMP445
extern "C" long long g445_why[16]; // TEMP445
extern "C" int g445_px[2]; // TEMP445
namespace {

std::string read_repo(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

// the reasons a kept record was or was not held (the per-pixel source's OPTICS_KEEP_HOOK, -1 to 7)
const char *const REASONS[9] = { "none-asked", "held", "shape", "lies-there", "rows", "branch-colour", "none-for-it", "none-fit", "held-at-change" };

struct Mark {
	std::string name;
	int64_t frames = 0, read = 0, lean = 0, full = 0, traced = 0, corrections = 0;
	int64_t restarted = 0, restarted_full = 0; // (Stage 377) pixels whose history started again; of them, the full pass's
	int64_t corrections_restarted = 0; // the corrections those took
	// of the full pass's pixels that took corrections: how many, whose key moved (each part), and those settled by
	// frames, by points (under SETTLED_POINTS, under the most, at the most)
	int64_t corrected = 0, corrected_key[4] = {}, corrected_still = 0, corrected_young = 0, corrected_points[3] = {}, corrected_rays = 0;
	int64_t reasons[9] = {};
	int64_t traced_by[9] = {}; // of those traced, by the reason: a record held for what it looks through and traced
	// all the same (a guard's light changed, Stage 281; a part's read) is "held"
	// of those traced again for rows: the rows changed over the whole body (a liquid or a heap come or gone), else
	// how many rows changed and how many its rays' rows spread over (pixels, in the body's own frame)
	int64_t rows_whole = 0, rows_some = 0;
	double rows_zone = 0.0, rows_span = 0.0;
	std::map<std::string, int64_t> moved; // "b<body>[<field>]", "s<set>[index|glass|k]": the frames it moved in
	std::map<std::string, double> by; // a set's row: the most it moved by in a frame
};

void row(const std::string &id, const Mark &m) {
	const double n = static_cast<double>(std::max<int64_t>(m.frames, 1));
	std::printf("retrace %s %s frames %lld read %.1f full %.1f traced %.1f corrections %.1f a frame;", id.c_str(), m.name.c_str(), static_cast<long long>(m.frames),
			static_cast<double>(m.read) / n, static_cast<double>(m.full) / n, static_cast<double>(m.traced) / n, static_cast<double>(m.corrections) / n);
	std::printf(" restarted %.1f (the full pass's %.1f, their corrections %.1f);", static_cast<double>(m.restarted) / n, static_cast<double>(m.restarted_full) / n, static_cast<double>(m.corrections_restarted) / n);
	std::printf(" corrected %.1f (rays %.1f; key x %.1f y %.1f z %.1f w %.1f, still %.1f; frames under 4 %.1f; points <128 %.1f <4096 %.1f 4096 %.1f);", static_cast<double>(m.corrected) / n, static_cast<double>(m.corrected_rays) / n,
			static_cast<double>(m.corrected_key[0]) / n, static_cast<double>(m.corrected_key[1]) / n, static_cast<double>(m.corrected_key[2]) / n, static_cast<double>(m.corrected_key[3]) / n, static_cast<double>(m.corrected_still) / n,
			static_cast<double>(m.corrected_young) / n, static_cast<double>(m.corrected_points[0]) / n, static_cast<double>(m.corrected_points[1]) / n, static_cast<double>(m.corrected_points[2]) / n);
	for (int k = 2; k < 9; ++k) {
		if (m.reasons[k] > 0) {
			std::printf(" %s %.1f", REASONS[k], static_cast<double>(m.reasons[k]) / n);
		}
	}
	std::printf("; traced by:");
	for (int k = 0; k < 9; ++k) {
		if (m.traced_by[k] > 0) {
			std::printf(" %s %.1f", REASONS[k], static_cast<double>(m.traced_by[k]) / n);
		}
	}
	if (m.rows_whole + m.rows_some > 0) {
		const double some = static_cast<double>(std::max<int64_t>(m.rows_some, 1));
		std::printf("; rows: whole body %.1f, else %.1f with %.2f rows changed, its rays over %.2f", static_cast<double>(m.rows_whole) / n, static_cast<double>(m.rows_some) / n, m.rows_zone / some, m.rows_span / some);
	}
	// the drawn values that moved in the most frames
	std::vector<std::pair<int64_t, std::string>> most;
	for (const auto &[what, frames] : m.moved) {
		most.emplace_back(frames, what);
	}
	std::sort(most.begin(), most.end(), [](const auto &a, const auto &b) { return a.first > b.first || (a.first == b.first && a.second < b.second); });
	std::printf("; moved:");
	for (size_t k = 0; k < most.size() && k < 48; ++k) {
		std::printf(" %s %lld", most[k].second.c_str(), static_cast<long long>(most[k].first));
	}
	for (const auto &[what, frames] : m.moved) {
		if (m.by.count(what) > 0) {
			std::printf("; %s %lld frames, at most %.3g", what.c_str(), static_cast<long long>(frames), m.by.at(what));
		}
	}
	std::printf("\n");
}

} // namespace

int retrace_study(int argc, char **argv) {
	std::string id;
	int step = 8, seconds = 120;
	for (int i = 0; i < argc; ++i) {
		const std::string a = argv[i];
		if (a == "--experiment" && i + 1 < argc) {
			id = argv[++i];
		} else if (a == "--step" && i + 1 < argc) {
			step = std::max(1, std::atoi(argv[++i]));
		} else if (a == "--seconds" && i + 1 < argc) {
			seconds = std::max(1, std::atoi(argv[++i]));
		} else {
			id.clear();
			break;
		}
	}
	if (id.empty()) {
		std::fprintf(stderr, "chem_tool study retrace --experiment ID [--step N] [--seconds S]\n  why the census play's pixels are traced again, mark by mark (every N-th pixel; the person's S seconds)\n");
		return 2;
	}
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read_repo("data/benches/lab.json"), why);
	if (ui == nullptr || !ui->experiments(read_repo("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read_repo("data/" + path); })) {
		std::fprintf(stderr, "retrace: %s\n", why.c_str());
		return 1;
	}
	// the census's play with this experiment's row and the person's seconds (tools/census.py's)
	std::string text = read_repo("data/plays/census.json");
	const std::string row_was = "experiment:capillary", person_was = "\"person\": 120";
	const size_t at = text.find(row_was), person = text.find(person_was);
	if (at == std::string::npos || person == std::string::npos) {
		std::fprintf(stderr, "retrace: data/plays/census.json has no capillary row or person's 120 s\n");
		return 1;
	}
	text.replace(person, person_was.size(), "\"person\": " + std::to_string(seconds));
	text.replace(text.find(row_was), row_was.size(), "experiment:" + id);
	lab::Play play;
	if (!lab::Play::read(text, play, why)) {
		std::fprintf(stderr, "retrace: the play: %s\n", why.c_str());
		return 1;
	}
	// the screen's clock as the pass's study has it: the play's frames, standing within a frame
	double clock_ms = 0.0;
	ui->set_clock([&clock_ms] { return clock_ms; });
	constexpr double FRAME_S = 1.0 / 120.0;
	const int w = 1920 / step, h = 1080 / step;
	lab::OpticsFrames frames(step / 2, step / 2, w, h, 16.0, step, true);
	frames.split(true); // (the lean pass's step first, as the GPU's: O36)
	frames.apart(true); // (Stage 407) its kept beams' parts put apart, by the lean pass too, as the GPU's
	frames.fresh(true); // and each invocation begun with the source's globals as declared, as a GPU's
	std::vector<lab::OpticsPixelWork> work;
	frames.study(&work);
	const size_t block = static_cast<size_t>(lab::optics_layout::SHAPE_BLOCK) * 4;
	std::vector<double> lies_was;
	std::vector<float> rows_was, table_was, lines_was;
	std::vector<Mark> marks;
	lab::OpticsScene scene_was; // (the frame before's: a corrected pixel's key then)
	bool have_was = false;
	Mark all;
	all.name = "all";
	for (int i = 0; i < 60000 && play.next(*ui, FRAME_S); ++i) {
		clock_ms += 1000.0 * FRAME_S;
		ui->frame(FRAME_S);
		const lab::OpticsScene &scene = ui->optics();
		if (i == 0 && std::getenv("LAB_445_PX") != nullptr) std::sscanf(std::getenv("LAB_445_PX"), "%d,%d", &g445_px[0], &g445_px[1]); // TEMP445
		static std::vector<long long> map445(std::getenv("LAB_445_MAP") != nullptr ? static_cast<size_t>(w * h * 4) : 0); // TEMP445
		g445_map = !map445.empty() && play.mark() == std::getenv("LAB_445_MARK") ? map445.data() : nullptr; // TEMP445
		if (std::getenv("LAB_445_BODIES") != nullptr && i == std::atoi(std::getenv("LAB_445_BODIES"))) { // TEMP445
			namespace L = lab::optics_layout;
			const int count = static_cast<int>(scene.table[0]);
			std::fprintf(stderr, "T445 mark %s bodies %d\n", play.mark().c_str(), count);
			for (int b = 0; b < count; ++b) {
				auto g445 = [&](int v, int c) { return scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + v) * 4 + static_cast<size_t>(c)]; };
				std::fprintf(stderr, "T445 body %d rect %.0f %.0f %.0f %.0f form %.2f %.2f %.2f %.2f set %.0f %.1f %.0f %.0f refract %.2f %.0f %.2f %.0f\n", b, g445(0,0), g445(0,1), g445(0,2), g445(0,3), g445(1,0), g445(1,1), g445(1,2), g445(1,3), g445(7,0), g445(7,1), g445(7,2), g445(7,3), g445(5,0), g445(5,1), g445(5,2), g445(5,3));
			}
		}
		frames.frame(scene);
		if (!map445.empty() && i % 500 == 0) { // TEMP445
			if (FILE *o = std::fopen(std::getenv("LAB_445_MAP"), "w")) {
				std::fprintf(o, "%d %d\n", w, h);
				for (long long v : map445) std::fprintf(o, "%lld\n", v);
				for (int k = 0; k < 16; ++k) std::fprintf(stderr, "%s%lld", k ? " " : "T445 why ", g445_why[k]);
				std::fprintf(stderr, "\n");
				std::fclose(o);
			}
		}
		if (marks.empty() || marks.back().name != play.mark()) {
			auto found = std::find_if(marks.begin(), marks.end(), [&](const Mark &m) { return m.name == play.mark(); });
			if (found == marks.end()) {
				marks.push_back(Mark{});
				marks.back().name = play.mark();
			} else {
				std::rotate(found, found + 1, marks.end()); // (a mark come back to: its rows go on)
			}
		}
		for (Mark *m : { &marks.back(), &all }) {
			++m->frames;
			m->read += frames.read();
			m->lean += frames.lean();
			m->full += static_cast<int64_t>(work.size());
			m->corrections += frames.corrections(); // (Stage 422: every pass's; since Stage 407 the lean pass's too, not in `work`)
			for (int y = step / 2; y < 1080; y += step) {
				for (int x = step / 2; x < 1920; x += step) {
					m->restarted += frames.restarted(x, y) ? 1 : 0;
				}
			}
			for (const lab::OpticsPixelWork &p : work) {
				if (frames.restarted(p.x, p.y)) {
					++m->restarted_full;
					m->corrections_restarted += p.corrections;
				}
				m->traced += p.traced ? 1 : 0;
				if (p.corrections > 0 && have_was) {
					++m->corrected;
					m->corrected_rays += p.corrections;
					double now[4], was[4], hist[4], prox[4], aux[4];
					lab::optics_point_key(scene, p.x + 0.5, p.y + 0.5, 1.0, now);
					lab::optics_point_key(scene_was, p.x + 0.5, p.y + 0.5, 1.0, was);
					bool moved = false;
					for (int c = 0; c < 4; ++c) {
						m->corrected_key[c] += now[c] != was[c] ? 1 : 0;
						moved = moved || now[c] != was[c];
					}
					m->corrected_still += moved ? 0 : 1;
					frames.state(p.x, p.y, hist, prox, aux);
					m->corrected_young += aux[1] < 4.0 ? 1 : 0;
					++m->corrected_points[hist[3] < 128.0 ? 0 : hist[3] < 4096.0 ? 1 : 2];
				}
				++m->reasons[std::clamp(p.keep + 1, 0, 8)];
				m->traced_by[std::clamp(p.keep + 1, 0, 8)] += p.traced ? 1 : 0;
				if (p.keep == 3) {
					const double zone = p.keep_span[3] - p.keep_span[2];
					if (!(zone < 1.0e6)) {
						++m->rows_whole;
					} else {
						++m->rows_some;
						m->rows_zone += zone;
						m->rows_span += p.keep_span[1] - p.keep_span[0];
					}
				}
			}
			if (lies_was.size() == scene.lies.size()) {
				for (size_t k = 0; k < scene.lies.size(); ++k) {
					const size_t field = k % block;
					if (scene.lies[k] != lies_was[k] && std::getenv("LAB_449_LIES") != nullptr && play.mark() == std::getenv("LAB_449_LIES") && (k / block == 5 || k / block == 9)) std::fprintf(stderr, "T449lie f%d b%zu[%zu] %.9g -> %.9g\n", i, k / block, field, lies_was[k], scene.lies[k]); // TEMP449
					if (scene.lies[k] != lies_was[k] && (field < 28 || field >= 38)) { // (not the tags and zones they make)
						++m->moved["b" + std::to_string(k / block) + "[" + std::to_string(field) + "]"];
					}
					if (field == 28 && scene.lies[k] != lies_was[k]) {
						++m->moved["b" + std::to_string(k / block) + ".shape"]; // (its shape's tag)
					}
					if (field == 30 && scene.lies[k] != lies_was[k]) {
						const std::string b = "b" + std::to_string(k / block);
						++m->moved[b + ".content"]; // (its content's tag; the rows it changed on)
						m->by[b + ".content"] = std::max(m->by[b + ".content"], scene.lies[k + 3] - scene.lies[k + 2]);
					}
				}
			}
			// each body's place in the table (its rectangle, form, more, refraction: what its shape's tag is made of)
			namespace L = lab::optics_layout;
			if (table_was.size() == scene.table.size()) {
				const int count = static_cast<int>(scene.table[0]);
				for (int b = 0; b < count; ++b) {
					// (and its light's tag, what a guard reads, Stage 281: "light3"; its bubbles, plume, bubbles drawn, gas drawn)
					for (const auto &[v, name] : { std::pair{ L::RECT, "rect" }, std::pair{ L::FORM, "form" }, std::pair{ L::MORE, "more" }, std::pair{ L::REFRACT, "refract" }, std::pair{ L::BUBBLES_DRAWN, "light" }, std::pair{ L::IDS, "ids" }, std::pair{ L::SET, "set" }, std::pair{ 6, "bubbles" },
								 std::pair{ 8, "plume" }, std::pair{ L::GAS_DRAWN, "gas" } }) {
						for (int c = 0; c < 4; ++c) {
							const size_t k = static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + v) * 4 + static_cast<size_t>(c);
							if (k < scene.table.size() && scene.table[k] != table_was[k]) {
								++m->moved["b" + std::to_string(b) + "." + name + std::to_string(c)];
							}
						}
					}
				}
			}
		}
		// and each set's rows (what a body's shape, colour and light are hashed with), visible then long-wave: the frames
		// each moved in, and the most it moved by at a wavelength
		if (rows_was.size() == scene.rows.size()) {
			namespace L = lab::optics_layout;
			// (one name a row: a row added to a set is named here, or this fails to build; Stage 431: 382's gas row had none)
			constexpr const char *NAMES[] = { "liquid", "solid", "wall", "index", "glass", "glow", "bubble", "bands", "k", "gas", "temps" };
			static_assert(std::size(NAMES) == L::ROWS_PER_SET && L::GAS_ROW == 9 && L::TEMPS_ROW == 10);
			const size_t sets = scene.rows.size() / static_cast<size_t>(L::ROWS_PER_SET * (L::ROW + L::LWIR_ROW));
			const size_t long_wave = sets * L::ROWS_PER_SET * L::ROW;
			for (size_t s = 0; s < sets; ++s) {
				for (int r = 0; r < 2 * L::ROWS_PER_SET; ++r) {
					const bool lw = r >= L::ROWS_PER_SET;
					const size_t width = lw ? L::LWIR_ROW : L::ROW;
					const size_t from = (lw ? long_wave : 0) + (s * L::ROWS_PER_SET + static_cast<size_t>(r % L::ROWS_PER_SET)) * width;
					double most = 0.0;
					for (size_t k = from; k < from + width && k < scene.rows.size(); ++k) {
						most = std::max(most, static_cast<double>(std::abs(scene.rows[k] - rows_was[k])));
					}
					if (most > 0.0) {
						const std::string what = "s" + std::to_string(s) + "[" + (lw ? "lw-" : "") + NAMES[r % L::ROWS_PER_SET] + "]";
						for (Mark *m : { &marks.back(), &all }) {
							++m->moved[what];
							m->by[what] = std::max(m->by[what], most);
						}
					}
				}
			}
		}
		if (lines_was.size() == scene.lines.size() && lines_was != scene.lines) {
			for (Mark *m : { &marks.back(), &all }) {
				++m->moved["lines"];
			}
		}
		scene_was = scene;
		have_was = true;
		lines_was = scene.lines;
		rows_was = scene.rows;
		table_was = scene.table;
		lies_was = scene.lies;
	}
	for (Mark &m : marks) {
		std::replace(m.name.begin(), m.name.end(), ' ', '_');
		row(id, m);
	}
	row(id, all);
	return 0;
}
