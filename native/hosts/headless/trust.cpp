// chem_tool trust (Stage 223, GAME_SPEC §13.7 How far to trust it, §18 D16; docs/TDD_223_TRUST_PAGE.md): each
// experiment's trust page, written from the data
#include "lab/report_doc.hpp"
#include "lab/tables.hpp"
#include "lab/trust.hpp"

#include <nlohmann/json.hpp>

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::optional<std::string> text_of(const std::filesystem::path &path) {
	std::ifstream in(path, std::ios::binary);
	if (!in) {
		return std::nullopt;
	}
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

} // namespace

// chem_tool trust [ID...] [--data DIR] [--format html|md|tex|docx] [--out DIR]: each experiment of DIR's catalogue
// (data/ where none is given) named, all where none is, its page written to DIR/trust_<id>.<format> (Markdown where none
// is given; OUT the current folder where none). Exit 0 where every page was written, 1 where an id is not in the
// catalogue or a file is not of its format, 2 where a file cannot be read or written
int trust(int argc, char **argv) {
	std::filesystem::path data = "data", out = ".";
	std::string format = "md";
	std::vector<std::string> ids;
	for (int i = 0; i < argc; ++i) {
		const bool more = i + 1 < argc;
		if (std::strcmp(argv[i], "--data") == 0 && more) {
			data = argv[++i];
		} else if (std::strcmp(argv[i], "--out") == 0 && more) {
			out = argv[++i];
		} else if (std::strcmp(argv[i], "--format") == 0 && more) {
			format = argv[++i];
		} else if (argv[i][0] == '-') {
			std::fprintf(stderr, "usage: chem_tool trust [ID...] [--data DIR] [--format html|md|tex|docx] [--out DIR]\n");
			return 2;
		} else {
			ids.push_back(argv[i]);
		}
	}
	const std::optional<std::string> catalogue = text_of(data / "experiments.json");
	lab::trust::Data files;
	for (auto [name, into] : { std::pair{ "simplifications.json", &files.simplifications }, std::pair{ "sources.json", &files.sources }, std::pair{ "instruments.json", &files.instruments } }) {
		const std::optional<std::string> t = text_of(data / name);
		if (!t) {
			std::fprintf(stderr, "chem_tool trust: %s cannot be read\n", (data / name).string().c_str());
			return 2;
		}
		*into = *t;
	}
	files.times = text_of(data / "times.json").value_or(std::string()); // (Stage 229: where it is kept)
	files.shares = text_of(data / "shares.json").value_or(std::string()); // (Stage 332: where it is kept)
	const nlohmann::json c = catalogue ? nlohmann::json::parse(*catalogue, nullptr, false) : nlohmann::json();
	if (!c.is_object() || !c.contains("experiments")) {
		std::fprintf(stderr, "chem_tool trust: %s is not a catalogue\n", (data / "experiments.json").string().c_str());
		return 2;
	}
	std::error_code error;
	std::filesystem::create_directories(out, error);
	int status = 0, written = 0;
	std::vector<std::string> found;
	for (const nlohmann::json &x : c.at("experiments")) {
		lab::trust::Experiment e;
		e.id = x.value("id", std::string());
		if (!ids.empty() && std::find(ids.begin(), ids.end(), e.id) == ids.end()) {
			continue;
		}
		found.push_back(e.id);
		e.title = x.value("title", std::string());
		e.summary = x.value("summary", std::string());
		e.scene = x.value("scene", std::string());
		for (auto [key, path, text] : { std::tuple{ "bench", &e.bench_path, &e.bench }, std::tuple{ "tutorial", &e.tutorial_path, &e.tutorial } }) {
			if (x.contains(key) && x.at(key).is_string()) {
				*path = x.at(key).get<std::string>();
				const std::optional<std::string> t = text_of(data / *path);
				if (!t) {
					std::fprintf(stderr, "chem_tool trust: %s cannot be read\n", (data / *path).string().c_str());
					return 2;
				}
				*text = *t;
			}
		}
		lab::doc::Document d;
		std::string why;
		if (!lab::trust::page(e, files, lab::builtin_tables(), d, why)) {
			std::fprintf(stderr, "chem_tool trust: %s: %s\n", e.id.c_str(), why.c_str());
			status = 1;
			continue;
		}
		const std::string bytes = lab::doc::written(d, format);
		if (bytes.empty()) {
			std::fprintf(stderr, "chem_tool trust: no format %s (html, md, tex, docx)\n", format.c_str());
			return 2;
		}
		const std::filesystem::path file = out / ("trust_" + e.id + "." + format);
		std::ofstream(file, std::ios::binary) << bytes;
		if (!std::filesystem::exists(file)) {
			std::fprintf(stderr, "chem_tool trust: %s cannot be written\n", file.string().c_str());
			return 2;
		}
		++written;
	}
	for (const std::string &id : ids) {
		if (std::find(found.begin(), found.end(), id) == found.end()) {
			std::fprintf(stderr, "chem_tool trust: no experiment %s in the catalogue\n", id.c_str());
			status = 1;
		}
	}
	std::printf("%d trust pages in %s\n", written, out.string().c_str());
	return status;
}
