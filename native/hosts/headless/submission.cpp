// chem_tool submit / submission (Stage 205, GAME_SPEC §13.9, §18 D10; docs/TDD_205_LAB_REPORT.md §2.4): a play through
// the screen, then the notebook's "submit", its bundle written; a bundle verified by replay. chem_tool class (Stage 211,
// D11; docs/TDD_211_ANALYTICS.md): a folder of them, each verified and read by its replay, as the instructor's report.
#include "lab/analytics.hpp"
#include "lab/play.hpp"
#include "lab/submission.hpp"
#include "lab/ui.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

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
	// "submit" pressed: the notebook opened first where the play left it shut (Stage 211: Beer and Lambert's leaves it open);
	// a frame first, so a command the play gave the lab directly runs before the press, as it is journalled
	ui->frame(1.0 / 120.0);
	std::string missed;
	if (!lab::tap(*ui, "notebook:submit", missed)) {
		if (!lab::tap(*ui, "notebook", missed)) {
			std::fprintf(stderr, "chem_tool submit: the notebook: %s\n", missed.c_str());
			return 1;
		}
		ui->frame(1.0 / 120.0);
		if (!lab::tap(*ui, "notebook:submit", missed)) {
			std::fprintf(stderr, "chem_tool submit: its \"submit\": %s\n", missed.c_str());
			return 1;
		}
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

// chem_tool class FOLDER [--catalogue EXPERIMENTS] [--out DIR]: every .zip in FOLDER (not its subfolders), by name, verified
// and read by its replay (D11); class.html, class.csv, items.csv and (Stage 222) mistakes.csv written into DIR (FOLDER
// where none is named). (Stage 222) Each student's deviation from its experiment's reference: reference.zip in FOLDER
// (not a student), else the experiment's tutorial played by its own gestures (D15). Exit 0
// where every submission verified, 1 where any did not (each listed with why), 2 where the folder cannot be read
int class_report(int argc, char **argv) {
	if (argc < 1) {
		std::fprintf(stderr, "usage: chem_tool class FOLDER [--catalogue EXPERIMENTS] [--out DIR]\n");
		return 2;
	}
	const std::filesystem::path folder = argv[0];
	const char *catalogue_file = nullptr;
	std::filesystem::path out = folder;
	for (int i = 1; i + 1 < argc; ++i) {
		if (std::strcmp(argv[i], "--catalogue") == 0) {
			catalogue_file = argv[++i];
		} else if (std::strcmp(argv[i], "--out") == 0) {
			out = argv[++i];
		}
	}
	std::error_code error;
	std::vector<std::filesystem::path> bundles;
	for (const std::filesystem::directory_entry &e : std::filesystem::directory_iterator(folder, error)) {
		if (e.is_regular_file() && e.path().extension() == ".zip") {
			bundles.push_back(e.path());
		}
	}
	if (error) {
		std::fprintf(stderr, "chem_tool class: %s cannot be read: %s\n", argv[0], error.message().c_str());
		return 2;
	}
	std::sort(bundles.begin(), bundles.end());
	lab::analytics::Class klass([&](lab::Ui &ui) {
		std::string why;
		if (!catalogue(ui, catalogue_file, why)) {
			std::fprintf(stderr, "chem_tool class: the catalogue: %s\n", why.c_str());
		}
	});
	std::vector<std::string> unread; // (cannot be read: listed with why, not replayed)
	std::vector<std::string> names;
	for (const std::filesystem::path &path : bundles) {
		const std::string name = path.filename().string();
		const std::optional<std::string> bundle = read(path);
		if (name == "reference.zip") {
			if (bundle) {
				klass.add_reference(name, *bundle);
			}
			continue;
		}
		names.push_back(name);
		if (!bundle) {
			unread.push_back(name);
			continue;
		}
		klass.add(name, *bundle);
	}
	while (klass.work(1e10)) {
	}
	klass.wait();
	std::vector<lab::analytics::Student> read_students = klass.students(), students;
	size_t next = 0;
	for (const std::string &name : names) { // (in the folder's order)
		if (std::find(unread.begin(), unread.end(), name) != unread.end()) {
			lab::analytics::Student s;
			s.file = name;
			s.why = "it cannot be read";
			students.push_back(std::move(s));
		} else {
			students.push_back(std::move(read_students[next++]));
		}
	}
	int refused = 0;
	std::set<std::string> experiments;
	for (const lab::analytics::Student &s : students) {
		refused += s.verified ? 0 : 1;
		if (s.verified) {
			std::printf("%s: verified; %s, %d of %zu within, the tutorial %s, screen %s (active %s)%s\n", s.file.c_str(), s.title.empty() ? "a lab" : s.title.c_str(), s.within, s.items.size(),
					s.tutorial.c_str(), lab::analytics::clock(s.screen_s).c_str(), lab::analytics::clock(s.active_s).c_str(),
					s.deviation ? (", " + std::to_string(s.deviation->distance) + " steps from " + s.deviation->reference).c_str() : "");
			experiments.insert(s.experiment);
		} else {
			std::printf("%s: not verified: %s\n", s.file.c_str(), s.why.c_str());
		}
	}
	for (const std::string &e : experiments) {
		if (const std::string why = klass.reference_why(e); !why.empty()) {
			std::printf("%s: its tutorial gave no reference: %s\n", e.c_str(), why.c_str());
		}
	}
	std::filesystem::create_directories(out, error);
	const std::pair<const char *, std::string> files[] = {
		{ "class.html", lab::analytics::class_html(students, "The class: " + folder.filename().string()) },
		{ "class.csv", lab::analytics::class_csv(students) },
		{ "items.csv", lab::analytics::items_csv(students) },
		{ "mistakes.csv", lab::analytics::mistakes_csv(students) },
	};
	for (const auto &[name, text] : files) {
		std::ofstream file(out / name, std::ios::binary);
		file << text;
		if (!file) {
			std::fprintf(stderr, "chem_tool class: %s cannot be written\n", (out / name).string().c_str());
			return 2;
		}
	}
	std::printf("%zu submissions (%d not verified): class.html, class.csv, items.csv, mistakes.csv in %s\n", students.size(), refused, out.string().c_str());
	return refused == 0 ? 0 : 1;
}
