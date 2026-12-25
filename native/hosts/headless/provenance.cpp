// chem_tool tables --provenance (GAME_SPEC §4.1 "Where a value comes from"; Stage 510): every value of the data with its
// class, its source, the pack that holds it and the terms its source is used under.
//
//   tables --provenance [--data DIR]          a table by file: how many values of each class, and of each kind of terms
//   tables --provenance ID... [--data DIR]    every value of a species, a reaction, an item: where each comes from
//   tables --provenance --paths [--data DIR]  each value's path and its entry's place in sources.json (tools/check_sources.py --twin)
//
// 1 where a value has no entry, or an ID names nothing.
#include "chemdata/provenance.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace {

bool read(const std::filesystem::path &path, std::string &text) {
	std::ifstream in(path, std::ios::binary);
	if (!in) {
		return false;
	}
	std::ostringstream out;
	out << in.rdbuf();
	text = out.str();
	return true;
}

// a path holds a segment
bool names(const std::string &path, const std::string &id) {
	return ("/" + path + "/").find("/" + id + "/") != std::string::npos;
}

} // namespace

int provenance(int argc, char **argv) {
	std::filesystem::path data = "data";
	bool paths = false;
	std::vector<std::string> ids;
	for (int i = 0; i < argc; ++i) {
		if (std::strcmp(argv[i], "--data") == 0 && i + 1 < argc) {
			data = argv[++i];
		} else if (std::strcmp(argv[i], "--paths") == 0) {
			paths = true;
		} else if (argv[i][0] == '-') {
			std::fprintf(stderr, "usage: chem_tool tables --provenance [ID...] [--paths] [--data DIR]\n");
			return 2;
		} else {
			ids.emplace_back(argv[i]);
		}
	}
	std::string text, why;
	if (!read(data / "sources.json", text)) {
		std::fprintf(stderr, "chem_tool tables: %s cannot be read\n", (data / "sources.json").string().c_str());
		return 2;
	}
	const std::shared_ptr<const chemdata::Sources> sources = chemdata::read_sources(text, chemdata::OFFICIAL, why);
	if (!sources) {
		std::fprintf(stderr, "chem_tool tables: %s\n", why.c_str());
		return 2;
	}
	std::vector<std::string> files;
	std::error_code error;
	for (const std::filesystem::directory_entry &f : std::filesystem::recursive_directory_iterator(data, error)) {
		const std::string name = std::filesystem::relative(f.path(), data, error).generic_string();
		// (Stage 1207) data/models/<id>/ is a model's own folder, held to its own sources.json (tools/check_sources.py)
		if (f.is_regular_file() && (name.ends_with(".json") || name.ends_with(".csv")) && name != "sources.json" && !name.starts_with("models/")) {
			files.push_back(name);
		}
	}
	std::sort(files.begin(), files.end());
	int values = 0, without = 0;
	std::map<std::string, std::map<std::string, int>> by_file; // file: class: values
	std::map<std::string, int> by_class, by_licence;
	std::map<std::string, int> found;
	for (const std::string &name : files) {
		std::vector<std::string> held;
		if (!read(data / name, text) || !chemdata::values_of(name, text, held, why)) {
			std::fprintf(stderr, "chem_tool tables: %s\n", why.empty() ? name.c_str() : why.c_str());
			return 2;
		}
		const size_t slash = name.find('/');
		const std::string group = slash == std::string::npos || name == "optics/media.json" ? name : name.substr(0, slash + 1);
		for (const std::string &path : held) {
			++values;
			const chemdata::SourceEntry *e = sources->of(path);
			if (e == nullptr) {
				++without;
				std::fprintf(stderr, "data/%s: no entry of sources.json says where it comes from\n", path.c_str());
				continue;
			}
			if (paths) {
				std::printf("%s\t%d\n", path.c_str(), static_cast<int>(e - sources->entries().data()));
			}
			++by_file[group][chemdata::name_of(e->kind)];
			++by_class[chemdata::name_of(e->kind)];
			++by_licence[e->licence.empty() ? "own" : e->licence];
			for (const std::string &id : ids) {
				if (!names(path, id)) {
					continue;
				}
				if (++found[id]; !paths) {
					std::printf("%s\n  %s, pack %s, terms %s\n  %s\n", path.c_str(), chemdata::name_of(e->kind), e->pack.c_str(), e->licence.empty() ? "own" : e->licence.c_str(), e->said.c_str());
					if (e->kind == chemdata::ValueClass::Estimated) {
						std::printf("  method: %s (%s); error expected: %s\n", e->method.c_str(), std::string(sources->method(e->method)).c_str(), e->error.c_str());
					}
				}
				break;
			}
		}
	}
	for (const std::string &id : ids) {
		if (found.count(id) == 0) {
			std::fprintf(stderr, "chem_tool tables: no value of the data is %s's\n", id.c_str());
			return 1;
		}
	}
	if (!paths && ids.empty()) {
		std::printf("%-24s %9s %11s %10s %7s\n", "values by file", "measured", "calibrated", "estimated", "design");
		const auto line = [](const std::string &name, const std::map<std::string, int> &n) {
			const auto of = [&](const char *c) {
				const auto at = n.find(c);
				return at == n.end() ? 0 : at->second;
			};
			std::printf("%-24s %9d %11d %10d %7d\n", name.c_str(), of("measured"), of("calibrated"), of("estimated"), of("design"));
		};
		for (const auto &[name, n] : by_file) {
			line(name, n);
		}
		line("all", by_class);
		std::printf("\n%-18s %-11s %7s  %s\n", "terms", "status", "values", "what they are");
		for (const auto &[id, n] : by_licence) {
			const chemdata::Licence *l = sources->licence(id);
			std::printf("%-18s %-11s %7d  %s\n", id.c_str(), l == nullptr ? "?" : l->status.c_str(), n, l == nullptr ? "not declared" : l->terms.c_str());
		}
		std::printf("\n%d values, %d with no source (pack %s)\n", values, without, std::string(chemdata::OFFICIAL).c_str());
	}
	return without > 0 ? 1 : 0;
}
