#pragma once
// (Stage 1937) The tests' lists of the puzzles (native/tests/data/puzzle_*.txt): a puzzle a line, its id first, sorted, so that two stages
// that each add a puzzle change no line of each other's (the merge driver `sections`). "# ..." to a line's end is a note.
#include "pupil.hpp"

#include <algorithm>
#include <sstream>
#include <string>
#include <vector>

namespace puzzle_lists {

using Rows = std::vector<std::vector<std::string>>;

// what is wrong with a list's rows: two of one puzzle, or one out of its place
inline std::vector<std::string> faults(const Rows &rows) {
	std::vector<std::string> out;
	for (size_t i = 1; i < rows.size(); ++i) {
		if (rows[i][0] <= rows[i - 1][0]) {
			out.push_back(rows[i][0] + (rows[i][0] == rows[i - 1][0] ? " stands twice" : " stands after " + rows[i - 1][0]));
		}
	}
	return out;
}

inline Rows rows_of(const std::string &text) {
	Rows out;
	std::istringstream lines(text);
	for (std::string line; std::getline(lines, line);) {
		std::istringstream words(line.substr(0, line.find('#')));
		std::vector<std::string> row;
		for (std::string w; words >> w;) {
			row.push_back(w);
		}
		if (!row.empty()) {
			out.push_back(row);
		}
	}
	return out;
}

inline Rows read(const std::string &name) {
	const Rows rows = rows_of(pupil::read("native/tests/data/" + name));
	REQUIRE_MESSAGE(!rows.empty(), name);
	for (const std::string &f : faults(rows)) {
		FAIL_CHECK(name << ": " << f);
	}
	return rows;
}

inline std::vector<std::string> split(const std::string &words) {
	std::vector<std::string> out;
	std::istringstream in(words);
	for (std::string w; std::getline(in, w, ',');) {
		out.push_back(w);
	}
	return out;
}

} // namespace puzzle_lists
