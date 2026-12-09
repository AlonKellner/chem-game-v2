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
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#ifndef CHEM_REPO_ROOT
#define CHEM_REPO_ROOT "."
#endif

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
	for (size_t k = 0; k < most.size() && k < 16; ++k) {
		std::printf(" %s %lld", most[k].second.c_str(), static_cast<long long>(most[k].first));
	}
	for (const auto &[what, frames] : m.moved) {
		if (what[0] == 's') {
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
	std::vector<lab::OpticsPixelWork> work;
	frames.study(&work);
	const size_t block = static_cast<size_t>(lab::optics_layout::SHAPE_BLOCK) * 4;
	std::vector<double> lies_was;
	std::vector<float> rows_was, table_was;
	std::vector<Mark> marks;
	Mark all;
	all.name = "all";
	for (int i = 0; i < 60000 && play.next(*ui, FRAME_S); ++i) {
		clock_ms += 1000.0 * FRAME_S;
		ui->frame(FRAME_S);
		const lab::OpticsScene &scene = ui->optics();
		frames.frame(scene);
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
			for (const lab::OpticsPixelWork &p : work) {
				m->traced += p.traced ? 1 : 0;
				m->corrections += p.corrections;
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
					if (scene.lies[k] != lies_was[k] && (field < 28 || field >= 38)) { // (not the tags and zones they make)
						++m->moved["b" + std::to_string(k / block) + "[" + std::to_string(field) + "]"];
					}
					if (field == 28 && scene.lies[k] != lies_was[k]) {
						++m->moved["b" + std::to_string(k / block) + ".shape"]; // (its shape's tag)
					}
				}
			}
			// each body's place in the table (its rectangle, form, more, refraction: what its shape's tag is made of)
			namespace L = lab::optics_layout;
			if (table_was.size() == scene.table.size()) {
				const int count = static_cast<int>(scene.table[0]);
				for (int b = 0; b < count; ++b) {
					// (and its light's tag, what a guard reads, Stage 281: "light3"; its bubbles, plume, bubbles drawn, gas drawn)
					for (const auto &[v, name] : { std::pair{ L::RECT, "rect" }, std::pair{ L::FORM, "form" }, std::pair{ L::MORE, "more" }, std::pair{ L::REFRACT, "refract" }, std::pair{ L::BUBBLES_DRAWN, "light" }, std::pair{ 6, "bubbles" },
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
		// and each set's rows a body's shape is hashed with (its liquid's index and k, its glass's index): the
		// frames each moved in, and the most it moved by at a wavelength
		if (rows_was.size() == scene.rows.size()) {
			const size_t sets = scene.rows.size() / static_cast<size_t>(lab::optics_layout::ROWS_PER_SET * lab::optics_layout::ROW);
			for (size_t s = 0; s < sets; ++s) {
				for (const auto &[r, name] : { std::pair{ lab::optics_layout::LIQUID_INDEX_ROW, "index" }, std::pair{ lab::optics_layout::WALL_INDEX_ROW, "glass" }, std::pair{ lab::optics_layout::LIQUID_K_ROW, "k" },
							 std::pair{ lab::optics_layout::LIQUID_ROW, "liquid" }, std::pair{ lab::optics_layout::SOLID_ROW, "solid" }, std::pair{ lab::optics_layout::TEMPS_ROW, "temps" } }) {
					const size_t from = (s * lab::optics_layout::ROWS_PER_SET + static_cast<size_t>(r)) * lab::optics_layout::ROW;
					double most = 0.0;
					for (size_t k = from; k < from + lab::optics_layout::ROW; ++k) {
						most = std::max(most, static_cast<double>(std::abs(scene.rows[k] - rows_was[k])));
					}
					if (most > 0.0) {
						const std::string what = "s" + std::to_string(s) + "[" + name + "]";
						for (Mark *m : { &marks.back(), &all }) {
							++m->moved[what];
							m->by[what] = std::max(m->by[what], most);
						}
					}
				}
			}
		}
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
