// chemsim: what the verbs share (Stage 711, 717)
#include "chemsim.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>

namespace chemsim {

int fail(int code, const std::string &message) {
	std::fprintf(stderr, "%s: %s\n", NAME, message.c_str());
	return code;
}

bool read_file(const fs::path &path, std::string &text) {
	std::ifstream in(path, std::ios::binary);
	if (!in) {
		return false;
	}
	std::ostringstream out;
	out << in.rdbuf();
	text = out.str();
	return true;
}

bool write_file(const fs::path &path, const std::string &text) {
	std::ofstream out(path, std::ios::binary);
	return out && (out << text);
}

// ---- the table set given with --data: its .json files and its optics' .json and .csv files, each by its name under
// it (chem_tool's --tables, Stage 478); nullptr where none was given; the caller frees it
int read_tables(const std::string &dir, cg_tables *&out) {
	out = nullptr;
	if (dir.empty()) {
		return DONE;
	}
	std::error_code none;
	if (!fs::is_directory(dir, none)) {
		return fail(USAGE, "--data " + dir + ": not a folder");
	}
	cg_tables *tables = cg_tables_new();
	for (const char *under : { "", "optics" }) {
		for (const fs::directory_entry &entry : fs::directory_iterator(fs::path(dir) / under, none)) {
			const std::string ext = entry.path().extension().string();
			std::string file;
			if (entry.is_regular_file(none) && (ext == ".json" || ext == ".csv") && read_file(entry.path(), file)) {
				cg_tables_add(tables, fs::relative(entry.path(), dir, none).generic_string().c_str(), file.data(), file.size());
			}
		}
	}
	if (cg_tables_load(tables) != CG_OK) {
		const std::string why = cg_last_error();
		cg_tables_free(tables);
		return fail(USAGE, "--data " + dir + ": " + why);
	}
	out = tables;
	return DONE;
}

bool parse_time(const std::string &word, double &seconds, std::string &why) {
	static const std::vector<std::pair<std::string, double>> units = { { "ms", 1e-3 }, { "s", 1.0 }, { "min", 60.0 }, { "m", 60.0 }, { "h", 3600.0 } };
	seconds = 0.0;
	size_t at = 0;
	while (at < word.size()) {
		size_t used = 0;
		double n = 0.0;
		try {
			n = std::stod(word.substr(at), &used);
		} catch (const std::exception &) {
			used = 0;
		}
		if (used == 0 || n < 0.0 || !std::isfinite(n)) {
			why = "not a time (as 90s, 15m, 2h, 1h30m)";
			return false;
		}
		at += used;
		const auto unit = std::find_if(units.begin(), units.end(), [&](const auto &u) { return word.compare(at, u.first.size(), u.first) == 0; });
		if (unit == units.end()) {
			why = "a time takes its unit: ms, s, m (or min), h";
			return false;
		}
		at += unit->first.size();
		seconds += n * unit->second;
	}
	if (word.empty()) {
		why = "no time given";
		return false;
	}
	return true;
}

int open_save(const std::string &path, cg_lab *&lab) {
	lab = nullptr;
	std::string text;
	if (!read_file(path, text)) {
		return fail(USAGE, "cannot read the save \"" + path + "\"");
	}
	lab = cg_lab_load(text.c_str());
	if (lab == nullptr) {
		return fail(USAGE, path + ": " + cg_last_error());
	}
	cg_lab_set_checking(lab, 0);
	return DONE;
}

double clock(const cg_lab *lab) {
	return static_cast<double>(cg_lab_ticks(lab)) / 6.0e7; // (Stage 117: ticks of 1/60 us)
}

} // namespace chemsim
