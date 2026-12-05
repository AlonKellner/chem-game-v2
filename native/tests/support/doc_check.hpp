#pragma once

// A1's checks (Stage 205, GAME_SPEC §18, docs/TDD_205_LAB_REPORT.md §3): whether a writer's text is its format's.
// Each returns "" where it holds, else what is wrong and where.
#include <cctype>
#include <string>
#include <string_view>
#include <vector>

namespace doc_check {

inline std::string where(std::string_view s, size_t at) {
	const size_t from = at > 30 ? at - 30 : 0;
	return " at byte " + std::to_string(at) + ": …" + std::string(s.substr(from, 60)) + "…";
}

// HTML as XML: every element closed in order (void ones written self-closed), attributes quoted, `&` only as an
// entity, no stray `<` or `>`; the doctype, and a <style>'s text, as they are
inline std::string html(std::string_view s) {
	std::vector<std::string> open;
	size_t i = 0;
	if (s.rfind("<!DOCTYPE html>", 0) == 0) {
		i = 15;
	}
	while (i < s.size()) {
		const char c = s[i];
		if (c == '&') {
			size_t j = i + 1;
			if (j < s.size() && s[j] == '#') {
				++j;
				while (j < s.size() && std::isdigit(static_cast<unsigned char>(s[j]))) {
					++j;
				}
			} else {
				while (j < s.size() && std::isalpha(static_cast<unsigned char>(s[j]))) {
					++j;
				}
			}
			if (j == i + 1 || j >= s.size() || s[j] != ';') {
				return "a bare &" + where(s, i);
			}
			i = j + 1;
			continue;
		}
		if (c == '>') {
			return "a stray >" + where(s, i);
		}
		if (c != '<') {
			++i;
			continue;
		}
		const bool closing = i + 1 < s.size() && s[i + 1] == '/';
		size_t j = i + (closing ? 2 : 1);
		const size_t name_from = j;
		while (j < s.size() && (std::isalnum(static_cast<unsigned char>(s[j])) || s[j] == '-' || s[j] == ':')) {
			++j;
		}
		const std::string tag(s.substr(name_from, j - name_from));
		if (tag.empty()) {
			return "a stray <" + where(s, i);
		}
		// attributes: name="value", the value with no < and no bare &
		bool self = false;
		while (j < s.size() && s[j] != '>') {
			if (std::isspace(static_cast<unsigned char>(s[j]))) {
				++j;
			} else if (s[j] == '/' && j + 1 < s.size() && s[j + 1] == '>') {
				self = true;
				++j;
			} else {
				while (j < s.size() && (std::isalnum(static_cast<unsigned char>(s[j])) || s[j] == '-' || s[j] == ':')) {
					++j;
				}
				if (j >= s.size() || s[j] != '=' || j + 1 >= s.size() || s[j + 1] != '"') {
					return "an attribute not quoted" + where(s, j);
				}
				const size_t end = s.find('"', j + 2);
				if (end == std::string_view::npos || s.substr(j + 2, end - j - 2).find('<') != std::string_view::npos) {
					return "an attribute's value" + where(s, j);
				}
				j = end + 1;
			}
		}
		if (j >= s.size()) {
			return "a tag not ended" + where(s, i);
		}
		if (closing) {
			if (open.empty() || open.back() != tag) {
				return "</" + tag + "> closes " + (open.empty() ? std::string("nothing") : "<" + open.back() + ">") + where(s, i);
			}
			open.pop_back();
		} else if (!self) {
			open.push_back(tag);
			if (tag == "style") { // its text as it is, to its end
				const size_t end = s.find("</style>", j);
				if (end == std::string_view::npos) {
					return "a <style> not closed" + where(s, i);
				}
				j = end - 1;
			}
		}
		i = j + 1;
	}
	return open.empty() ? std::string() : "<" + open.back() + "> not closed";
}

// LaTeX: braces balance, every \begin has its \end, and no special is bare: % # $ _ ^ outside a comment line, & only
// in a table's row with one fewer than its columns
inline std::string latex(std::string_view s) {
	std::vector<std::string> envs;
	std::vector<int> columns;
	int depth = 0, amps = 0;
	size_t line_from = 0;
	for (size_t i = 0; i < s.size(); ++i) {
		const char c = s[i];
		if (i == line_from && c == '%') { // a comment line
			const size_t end = s.find('\n', i);
			i = end == std::string_view::npos ? s.size() : end;
			line_from = i + 1;
			continue;
		}
		if (c == '\n') {
			line_from = i + 1;
			continue;
		}
		if (c == '\\') {
			if (i + 1 < s.size() && !std::isalpha(static_cast<unsigned char>(s[i + 1]))) {
				if (s[i + 1] == '\\' && !columns.empty()) { // a row's end
					if (amps != 0 && amps != columns.back() - 1) {
						return "a row of " + std::to_string(amps + 1) + " cells in a table of " + std::to_string(columns.back()) + where(s, i);
					}
					amps = 0;
				}
				++i;
				continue;
			}
			size_t j = i + 1;
			while (j < s.size() && std::isalpha(static_cast<unsigned char>(s[j]))) {
				++j;
			}
			const std::string_view command = s.substr(i + 1, j - i - 1);
			if ((command == "begin" || command == "end") && j < s.size() && s[j] == '{') {
				const size_t end = s.find('}', j);
				const std::string env(s.substr(j + 1, end - j - 1));
				if (command == "begin") {
					envs.push_back(env);
					if (env == "longtable" || env == "tabular") {
						const size_t spec = s.find('{', end);
						const size_t spec_end = s.find('}', spec);
						columns.push_back(static_cast<int>(spec_end - spec - 1));
						amps = 0;
					}
				} else {
					if (envs.empty() || envs.back() != env) {
						return "\\end{" + env + "} closes " + (envs.empty() ? std::string("nothing") : envs.back()) + where(s, i);
					}
					envs.pop_back();
					if (env == "longtable" || env == "tabular") {
						columns.pop_back();
					}
				}
				i = end;
				continue;
			}
			i = j - 1;
			continue;
		}
		if (c == '{') {
			++depth;
		} else if (c == '}') {
			if (--depth < 0) {
				return "a } closes nothing" + where(s, i);
			}
		} else if (c == '%' || c == '#' || c == '$' || c == '_' || c == '^') {
			return std::string("a bare ") + c + where(s, i);
		} else if (c == '&') {
			if (columns.empty()) {
				return "a bare & outside a table" + where(s, i);
			}
			++amps;
		}
	}
	if (depth != 0) {
		return "braces do not balance (" + std::to_string(depth) + " open)";
	}
	return envs.empty() ? std::string() : "\\begin{" + envs.back() + "} not ended";
}

// Markdown: every table row has its header's columns (pipes not escaped counted)
inline std::string markdown(std::string_view s) {
	int header = -1;
	size_t from = 0;
	while (from < s.size()) {
		size_t end = s.find('\n', from);
		if (end == std::string_view::npos) {
			end = s.size();
		}
		const std::string_view line = s.substr(from, end - from);
		if (!line.empty() && line.front() == '|') {
			int pipes = 0;
			for (size_t i = 0; i < line.size(); ++i) {
				if (line[i] == '\\') {
					++i;
				} else if (line[i] == '|') {
					++pipes;
				}
			}
			if (header < 0) {
				header = pipes;
			} else if (pipes != header) {
				return "a row of " + std::to_string(pipes - 1) + " cells under a header of " + std::to_string(header - 1) + where(s, from);
			}
		} else {
			header = -1;
		}
		from = end + 1;
	}
	return {};
}

} // namespace doc_check
