// chem_tool record / replay (Stage 186, GAME_SPEC §13.9; docs/TDD_186_JOURNAL.md): a play recorded through the screen
// as a lab journal, and a journal replayed headless, every record held to what it recorded (D5).
#include "chem_api.h"

#include "lab/journal.hpp"
#include "lab/play.hpp"
#include "lab/screen_replay.hpp"
#include "lab/ui.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>

namespace {

std::optional<std::string> read(const std::filesystem::path &path) {
	std::ifstream in(path, std::ios::binary);
	if (!in) {
		return std::nullopt;
	}
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

bool write(const std::filesystem::path &path, const std::string &text) {
	std::ofstream out(path, std::ios::binary);
	out << text;
	return static_cast<bool>(out);
}

} // namespace

// chem_tool record BENCH PLAY OUT [--catalogue FILE] [--frames N]: the play's frames (1/120 s each) through the screen, headless,
// recorded; the journal written to OUT
int record(int argc, char **argv) {
	if (argc < 3) {
		std::fprintf(stderr, "usage: chem_tool record BENCH PLAY OUT [--catalogue EXPERIMENTS] [--frames N]\n");
		return 2;
	}
	const std::optional<std::string> bench = read(argv[0]), play_text = read(argv[1]);
	if (!bench || !play_text) {
		std::fprintf(stderr, "chem_tool record: %s cannot be read\n", !bench ? argv[0] : argv[1]);
		return 2;
	}
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(*bench, why);
	if (!ui) {
		std::fprintf(stderr, "chem_tool record: %s\n", why.c_str());
		return 2;
	}
	int most = 100000; // (the play's frames, at most)
	for (int i = 3; i + 1 < argc; ++i) {
		if (std::strcmp(argv[i], "--frames") == 0) {
			most = std::atoi(argv[++i]);
		} else if (std::strcmp(argv[i], "--catalogue") == 0) {
			const std::filesystem::path file = argv[++i];
			const std::optional<std::string> catalogue = read(file);
			const std::filesystem::path dir = file.parent_path();
			if (!catalogue || !ui->experiments(*catalogue, why, [dir](const std::string &path) { return read(dir / path); })) { // (Stage 1207: kept by the screen)
				std::fprintf(stderr, "chem_tool record: the catalogue %s: %s\n", file.string().c_str(), why.c_str());
				return 2;
			}
		}
	}
	lab::Play play;
	if (!lab::Play::read(*play_text, play, why)) {
		std::fprintf(stderr, "chem_tool record: %s\n", why.c_str());
		return 2;
	}
	if (play.whole_room()) { // (Stage 1769) the journal holds zooms as point and factor, not the limit they were clamped by: a replay would clamp them elsewhere
		std::fprintf(stderr, "chem_tool record: this play holds the room whole (\"whole_room\"); a journal does not say so, and its replay would zoom elsewhere\n");
		return 2;
	}
	ui->record("chem_tool");
	int frames = 0;
	for (; frames < most && play.next(*ui); ++frames) {
		ui->frame(1.0 / 120.0);
	}
	if (!play.missed().empty()) {
		std::fprintf(stderr, "chem_tool record: not on the screen when its step came: %s\n", play.missed().c_str());
		return 1;
	}
	ui->mark_journal();
	const std::string journal = ui->take_journal();
	if (!write(argv[2], journal)) {
		std::fprintf(stderr, "chem_tool record: %s cannot be written\n", argv[2]);
		return 2;
	}
	std::printf("%d frames recorded: %zu bytes into %s\n", frames, journal.size(), argv[2]);
	return 0;
}

// (Stage 200) chem_tool replay JOURNAL --screen [--catalogue EXPERIMENTS]: a journal a screen recorded, replayed through
// a screen from its inputs and frames, each lab record held to the recorded one (D9); then sought back to each
// checkpoint and on from it
static int replay_screen(const std::string &text, const char *catalogue_file) {
	std::optional<std::string> catalogue, puzzles;
	std::filesystem::path dir;
	if (catalogue_file != nullptr) {
		catalogue = read(catalogue_file);
		dir = std::filesystem::path(catalogue_file).parent_path();
		puzzles = read(dir / "puzzles.json"); // (Stage 1218) beside it, as a host reads it
		if (!catalogue) {
			std::fprintf(stderr, "chem_tool replay: %s cannot be read\n", catalogue_file);
			return 2;
		}
	}
	std::string why;
	std::unique_ptr<lab::ScreenReplay> r = lab::ScreenReplay::open(text, why, [&](lab::Ui &ui) {
		std::string refused;
		const auto beside = [&](const std::string &path) { return read(dir / path); };
		if (catalogue && (!ui.experiments(*catalogue, refused, beside) || (puzzles && !ui.puzzles(*puzzles, refused, beside)))) { // (Stage 1207: kept by the screen)
			std::fprintf(stderr, "chem_tool replay: the catalogue: %s\n", refused.c_str());
		}
	});
	if (!r) {
		std::fprintf(stderr, "chem_tool replay: %s\n", why.c_str());
		return 2;
	}
	bool ok = r->verify();
	const std::vector<int64_t> seekable = r->seekable();
	for (size_t k = seekable.size(); ok && k-- > 1;) {
		ok = r->seek(seekable[k]) && r->seek(std::min(seekable[k] + 1, r->frames()));
	}
	if (!ok) {
		std::printf("record %zu differs: %s\n  the last that agreed: record %zu\n", r->differs_at(), r->difference().c_str(), r->last_agreed());
		return 1;
	}
	std::printf("%lld frames (%.3f s of the screen's clock) replayed through a screen, every lab record reproduced; sought to each of %zu checkpoints\n",
			static_cast<long long>(r->frames()), r->length(), seekable.size() - 1);
	return 0;
}

// chem_tool replay JOURNAL [--to N] [--check] [--save OUT]: exit 0 where every record is reproduced, 1 at the first
// that is not (named), 2 where the file is not a journal of this build's tables
int replay(int argc, char **argv) {
	if (argc < 1) {
		std::fprintf(stderr, "usage: chem_tool replay JOURNAL [--to N] [--check] [--save OUT] | JOURNAL --screen [--catalogue EXPERIMENTS]\n");
		return 2;
	}
	const std::optional<std::string> text = read(argv[0]);
	if (!text) {
		std::fprintf(stderr, "chem_tool replay: %s cannot be read\n", argv[0]);
		return 2;
	}
	size_t to = SIZE_MAX;
	bool checking = false;
	const char *save = nullptr;
	bool screen = false;
	const char *catalogue = nullptr;
	for (int i = 1; i < argc; ++i) {
		if (std::strcmp(argv[i], "--to") == 0 && i + 1 < argc) {
			to = static_cast<size_t>(std::strtoull(argv[++i], nullptr, 10));
		} else if (std::strcmp(argv[i], "--check") == 0) {
			checking = true;
		} else if (std::strcmp(argv[i], "--save") == 0 && i + 1 < argc) {
			save = argv[++i];
		} else if (std::strcmp(argv[i], "--screen") == 0) {
			screen = true;
		} else if (std::strcmp(argv[i], "--catalogue") == 0 && i + 1 < argc) {
			catalogue = argv[++i];
		} else {
			std::fprintf(stderr, "chem_tool replay: %s is not an option\n", argv[i]);
			return 2;
		}
	}
	if (screen) {
		return replay_screen(*text, catalogue);
	}
	std::string why;
	std::unique_ptr<lab::Replay> r = lab::Replay::open(*text, why);
	if (!r) {
		std::fprintf(stderr, "chem_tool replay: %s\n", why.c_str());
		return 2;
	}
	if (r->build() != cg_build_name()) {
		std::printf("recorded by %s, replayed by %s: advisory (another build's steps may differ)\n", r->build().c_str(), cg_build_name());
	}
	if (!r->warning().empty()) {
		std::printf("%s\n", r->warning().c_str()); // (Stage 1225: another model is warned of, played and not compared)
	}
	r->set_checking(checking);
	const bool ok = r->step_to(std::min(to, r->size()));
	if (!ok) {
		std::printf("record %zu (line %zu) differs: %s\n  the last that agreed: line %zu; the checkpoint before it: line %zu\n", r->differs_at(), r->line_of(r->differs_at()), r->difference().c_str(),
				r->line_of(r->last_agreed()), r->line_of(r->checkpoint_before()));
	} else {
		std::printf("%zu of %zu records %s%s; the lab at %.3f s, step %lld\n", r->at(), r->size(), r->compares() ? "reproduced" : "played (not compared)", checking ? ", every step checked" : "",
				r->lab() != nullptr ? static_cast<double>(r->lab()->ticks()) / 6.0e7 : 0.0, r->lab() != nullptr ? static_cast<long long>(r->lab()->step()) : 0LL);
	}
	if (save != nullptr && r->lab() != nullptr && !write(save, r->lab()->save())) {
		std::fprintf(stderr, "chem_tool replay: %s cannot be written\n", save);
		return 2;
	}
	// (Stage 1225) a journal played and not compared (another model, other tables) is no pass for a gate: 3
	return !ok ? 1 : r->compares() ? 0 : 3;
}
