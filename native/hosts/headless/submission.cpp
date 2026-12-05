// chem_tool submit / submission (Stage 205, GAME_SPEC §13.9, §18 D10; docs/TDD_205_LAB_REPORT.md §2.4): a play through
// the screen, then the notebook's "submit", its bundle written; a bundle verified by replay.
#include "lab/play.hpp"
#include "lab/submission.hpp"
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

// the catalogue's experiments given to a screen (where one is named)
bool catalogue(lab::Ui &ui, const char *file, std::string &why) {
	if (file == nullptr) {
		return true;
	}
	const std::optional<std::string> text = read(file);
	const std::filesystem::path dir = std::filesystem::path(file).parent_path();
	if (!text) {
		why = std::string(file) + " cannot be read";
		return false;
	}
	return ui.experiments(*text, why, [&](const std::string &path) { return read(dir / path); });
}

} // namespace

// chem_tool submit BENCH PLAY OUT [--catalogue EXPERIMENTS] [--frames N]: the play's frames through a screen that
// records, then the notebook opened and its "submit" pressed; the bundle written to OUT
int submit(int argc, char **argv) {
	if (argc < 3) {
		std::fprintf(stderr, "usage: chem_tool submit BENCH PLAY OUT [--catalogue EXPERIMENTS] [--frames N]\n");
		return 2;
	}
	const std::optional<std::string> bench = read(argv[0]), play_text = read(argv[1]);
	if (!bench || !play_text) {
		std::fprintf(stderr, "chem_tool submit: %s cannot be read\n", !bench ? argv[0] : argv[1]);
		return 2;
	}
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(*bench, why);
	if (!ui) {
		std::fprintf(stderr, "chem_tool submit: %s\n", why.c_str());
		return 2;
	}
	int most = 100000;
	const char *catalogue_file = nullptr;
	for (int i = 3; i + 1 < argc; ++i) {
		if (std::strcmp(argv[i], "--frames") == 0) {
			most = std::atoi(argv[++i]);
		} else if (std::strcmp(argv[i], "--catalogue") == 0) {
			catalogue_file = argv[++i];
		}
	}
	if (!catalogue(*ui, catalogue_file, why)) {
		std::fprintf(stderr, "chem_tool submit: the catalogue: %s\n", why.c_str());
		return 2;
	}
	lab::Play play;
	if (!lab::Play::read(*play_text, play, why)) {
		std::fprintf(stderr, "chem_tool submit: %s\n", why.c_str());
		return 2;
	}
	ui->record("chem_tool");
	for (int frames = 0; frames < most && play.next(*ui); ++frames) {
		ui->frame(1.0 / 120.0);
	}
	std::string missed;
	if (!lab::tap(*ui, "notebook", missed)) {
		std::fprintf(stderr, "chem_tool submit: the notebook: %s\n", missed.c_str());
		return 1;
	}
	ui->frame(1.0 / 120.0);
	if (!lab::tap(*ui, "notebook:submit", missed)) {
		std::fprintf(stderr, "chem_tool submit: its \"submit\": %s\n", missed.c_str());
		return 1;
	}
	ui->frame(1.0 / 120.0);
	const std::string bundle = ui->submission(ui->take_journal(), why);
	if (bundle.empty()) {
		std::fprintf(stderr, "chem_tool submit: %s\n", why.c_str());
		return 1;
	}
	std::ofstream out(argv[2], std::ios::binary);
	out << bundle;
	if (!out) {
		std::fprintf(stderr, "chem_tool submit: %s cannot be written\n", argv[2]);
		return 2;
	}
	std::printf("a submission of %zu bytes into %s\n", bundle.size(), argv[2]);
	return 0;
}

// chem_tool submission BUNDLE [--catalogue EXPERIMENTS]: every entry as its manifest says, the journal replayed through a
// screen to its mark, and the files that screen made as "submit" was pressed the bundle's, byte for byte (D10): exit 0,
// else 1 with what differs
int submission(int argc, char **argv) {
	if (argc < 1) {
		std::fprintf(stderr, "usage: chem_tool submission BUNDLE [--catalogue EXPERIMENTS]\n");
		return 2;
	}
	const std::optional<std::string> bundle = read(argv[0]);
	if (!bundle) {
		std::fprintf(stderr, "chem_tool submission: %s cannot be read\n", argv[0]);
		return 2;
	}
	const char *catalogue_file = nullptr;
	for (int i = 1; i + 1 < argc; ++i) {
		if (std::strcmp(argv[i], "--catalogue") == 0) {
			catalogue_file = argv[++i];
		}
	}
	lab::SubmissionChecked checked;
	std::string why;
	const bool ok = lab::verify_submission(*bundle, [&](lab::Ui &ui) {
		std::string refused;
		if (!catalogue(ui, catalogue_file, refused)) {
			std::fprintf(stderr, "chem_tool submission: the catalogue: %s\n", refused.c_str());
		}
	}, checked, why);
	if (!ok) {
		std::printf("not verified: %s\n", why.c_str());
		return 1;
	}
	std::printf("verified: %zu entries; %s%s%s at %.3f s of the lab's clock, replayed to its mark and every file made again the same\n", checked.entries,
			checked.title.empty() ? "a lab" : checked.title.c_str(), checked.experiment.empty() ? "" : " ", checked.experiment.empty() ? "" : ("(" + checked.experiment + ")").c_str(),
			static_cast<double>(checked.ticks) / 6.0e7);
	return 0;
}
