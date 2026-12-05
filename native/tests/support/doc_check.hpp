#pragma once

// A1's checks (Stage 205, GAME_SPEC §18, docs/TDD_205_LAB_REPORT.md §3): whether a writer's text is its format's.
// Each returns "" where it holds, else what is wrong and where.
#include "lab/zip.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <map>
#include <set>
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

// (Stage 206) XML 1.0 as a package's parts are written: its declaration first, then one root; every element closed in
// order, attributes quoted with ", `&` only as an entity (amp, lt, gt, quot, apos, or a character's number), no `<` in
// an attribute's value, nothing but white space outside the root, no control character but tab, CR and LF
inline std::string xml(std::string_view s) {
	std::vector<std::string> open;
	size_t i = 0;
	if (s.rfind("<?xml", 0) == 0) {
		const size_t end = s.find("?>");
		if (end == std::string_view::npos) {
			return "a declaration not ended";
		}
		i = end + 2;
	}
	int roots = 0;
	while (i < s.size()) {
		const unsigned char c = static_cast<unsigned char>(s[i]);
		if (c < 0x20 && c != '\t' && c != '\n' && c != '\r') {
			return "a control character" + where(s, i);
		}
		if (c == '&') {
			size_t j = i + 1;
			if (j < s.size() && s[j] == '#') {
				++j;
				const bool hex = j < s.size() && s[j] == 'x';
				j += hex ? 1 : 0;
				while (j < s.size() && (hex ? std::isxdigit(static_cast<unsigned char>(s[j])) : std::isdigit(static_cast<unsigned char>(s[j])))) {
					++j;
				}
			} else {
				const size_t from = j;
				while (j < s.size() && std::isalpha(static_cast<unsigned char>(s[j]))) {
					++j;
				}
				const std::string_view name = s.substr(from, j - from);
				if (name.empty()) {
					return "a bare &" + where(s, i);
				}
				if (name != "amp" && name != "lt" && name != "gt" && name != "quot" && name != "apos") {
					return "an entity XML does not define" + where(s, i);
				}
			}
			if (j >= s.size() || s[j] != ';') {
				return "a bare &" + where(s, i);
			}
			i = j + 1;
			continue;
		}
		if (c == '>') {
			return "a stray >" + where(s, i);
		}
		if (c != '<') {
			if (open.empty() && !std::isspace(c)) {
				return "text outside the root" + where(s, i);
			}
			++i;
			continue;
		}
		const bool closing = i + 1 < s.size() && s[i + 1] == '/';
		size_t j = i + (closing ? 2 : 1);
		const size_t name_from = j;
		while (j < s.size() && (std::isalnum(static_cast<unsigned char>(s[j])) || s[j] == '-' || s[j] == ':' || s[j] == '_' || s[j] == '.')) {
			++j;
		}
		const std::string tag(s.substr(name_from, j - name_from));
		if (tag.empty()) {
			return "a stray <" + where(s, i);
		}
		bool self = false;
		std::set<std::string> attributes;
		while (j < s.size() && s[j] != '>') {
			if (std::isspace(static_cast<unsigned char>(s[j]))) {
				++j;
			} else if (s[j] == '/' && j + 1 < s.size() && s[j + 1] == '>') {
				self = true;
				++j;
			} else {
				const size_t from = j;
				while (j < s.size() && (std::isalnum(static_cast<unsigned char>(s[j])) || s[j] == '-' || s[j] == ':' || s[j] == '_' || s[j] == '.')) {
					++j;
				}
				if (j == from || j >= s.size() || s[j] != '=' || j + 1 >= s.size() || s[j + 1] != '"') {
					return "an attribute not quoted" + where(s, j);
				}
				if (!attributes.insert(std::string(s.substr(from, j - from))).second) {
					return "an attribute twice" + where(s, from);
				}
				const size_t end = s.find('"', j + 2);
				if (end == std::string_view::npos || s.substr(j + 2, end - j - 2).find('<') != std::string_view::npos) {
					return "an attribute's value" + where(s, j);
				}
				const std::string_view value = s.substr(j + 2, end - j - 2);
				for (size_t a = value.find('&'); a != std::string_view::npos; a = value.find('&', a + 1)) {
					const size_t semi = value.find(';', a);
					if (semi == std::string_view::npos || semi - a > 8) {
						return "a bare & in an attribute" + where(s, j + 2 + a);
					}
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
		} else {
			if (open.empty() && ++roots > 1) {
				return "a second root" + where(s, i);
			}
			if (!self) {
				open.push_back(tag);
			}
		}
		i = j + 1;
	}
	if (roots == 0) {
		return "no root";
	}
	return open.empty() ? std::string() : "<" + open.back() + "> not closed";
}

// an attribute's value in a tag's text ("" none)
inline std::string attribute(std::string_view tag, std::string_view name) {
	const std::string key = " " + std::string(name) + "=\"";
	const size_t at = tag.find(key);
	if (at == std::string_view::npos) {
		return {};
	}
	const size_t from = at + key.size();
	return std::string(tag.substr(from, tag.find('"', from) - from));
}

// each <name .../> or <name ...> tag's text
inline std::vector<std::string_view> tags(std::string_view s, std::string_view name) {
	std::vector<std::string_view> out;
	const std::string open = "<" + std::string(name);
	for (size_t at = s.find(open); at != std::string_view::npos; at = s.find(open, at + 1)) {
		const char after = at + open.size() < s.size() ? s[at + open.size()] : '>';
		if (after == ' ' || after == '>' || after == '/') {
			out.push_back(s.substr(at, s.find('>', at) - at + 1));
		}
	}
	return out;
}

// (Stage 206) An Open Packaging Conventions package (ECMA-376 Part 2): a zip whose every entry reads (its CRC-32),
// every XML part (.xml, .rels) is well-formed, every part has a content type (its extension's default or an override)
// and every override names a part there, every relationship's internal target is a part there; an embedded package
// (.xlsx, .docx) the same, within
inline std::string package(std::string_view bytes) {
	std::vector<lab::zip::Entry> entries;
	std::string why;
	if (!lab::zip::read(bytes, entries, why)) {
		return "not a zip: " + why;
	}
	std::set<std::string> parts;
	const lab::zip::Entry *types = nullptr;
	for (const lab::zip::Entry &e : entries) {
		if (e.name == "[Content_Types].xml") {
			types = &e;
		} else {
			parts.insert("/" + e.name);
		}
	}
	if (types == nullptr) {
		return "no [Content_Types].xml";
	}
	for (const lab::zip::Entry &e : entries) {
		if (e.name.ends_with(".xml") || e.name.ends_with(".rels")) {
			if (const std::string bad = xml(e.data); !bad.empty()) {
				return e.name + ": " + bad;
			}
		}
	}
	std::set<std::string> defaults, overridden;
	for (const std::string_view t : tags(types->data, "Default")) {
		defaults.insert(attribute(t, "Extension"));
	}
	for (const std::string_view t : tags(types->data, "Override")) {
		const std::string part = attribute(t, "PartName");
		if (!parts.contains(part)) {
			return "[Content_Types].xml: an override of " + part + ", which is not in the package";
		}
		overridden.insert(part);
	}
	for (const std::string &part : parts) {
		const std::string ext = part.substr(part.rfind('.') + 1);
		if (!overridden.contains(part) && !defaults.contains(ext)) {
			return part + ": no content type";
		}
	}
	for (const lab::zip::Entry &e : entries) {
		if (!e.name.ends_with(".rels")) {
			continue;
		}
		// the source's folder: what holds the _rels folder
		const size_t rels = e.name.rfind("_rels/");
		const std::string folder = "/" + e.name.substr(0, rels);
		for (const std::string_view t : tags(e.data, "Relationship")) {
			if (attribute(t, "TargetMode") == "External") {
				continue;
			}
			std::string target = attribute(t, "Target");
			if (target.empty() || attribute(t, "Id").empty() || attribute(t, "Type").empty()) {
				return e.name + ": a relationship without its id, type or target";
			}
			std::string path = target.front() == '/' ? target : folder + target;
			// ../ and ./ resolved
			std::vector<std::string> segments;
			for (size_t from = 1; from <= path.size();) {
				size_t end = path.find('/', from);
				if (end == std::string::npos) {
					end = path.size();
				}
				const std::string seg = path.substr(from, end - from);
				if (seg == "..") {
					if (!segments.empty()) {
						segments.pop_back();
					}
				} else if (!seg.empty() && seg != ".") {
					segments.push_back(seg);
				}
				from = end + 1;
			}
			path.clear();
			for (const std::string &seg : segments) {
				path += "/" + seg;
			}
			if (!parts.contains(path)) {
				return e.name + ": a relationship to " + path + ", which is not in the package";
			}
		}
	}
	for (const lab::zip::Entry &e : entries) {
		if (e.name.ends_with(".xlsx") || e.name.ends_with(".docx")) {
			if (const std::string bad = package(e.data); !bad.empty()) {
				return e.name + ": " + bad;
			}
		}
	}
	return {};
}

// a part of a package ("" none)
inline std::string part(std::string_view bytes, const std::string &name) {
	std::vector<lab::zip::Entry> entries;
	std::string why;
	if (lab::zip::read(bytes, entries, why)) {
		for (const lab::zip::Entry &e : entries) {
			if (e.name == name) {
				return e.data;
			}
		}
	}
	return {};
}

// the text of a part's <w:t> (or <a:t>, <t>, <c:v>) elements, each followed by a space
inline std::string texts(std::string_view s, std::string_view element) {
	std::string out;
	const std::string open = "<" + std::string(element), close = "</" + std::string(element) + ">";
	for (size_t at = s.find(open); at != std::string_view::npos; at = s.find(open, at + 1)) {
		const char after = s[at + open.size()];
		if (after != '>' && after != ' ') {
			continue;
		}
		const size_t from = s.find('>', at) + 1;
		const size_t end = s.find(close, from);
		std::string t(s.substr(from, end - from));
		for (const auto &[entity, c] : { std::pair<const char *, const char *>{ "&lt;", "<" }, { "&gt;", ">" }, { "&quot;", "\"" }, { "&apos;", "'" }, { "&amp;", "&" } }) {
			for (size_t k = t.find(entity); k != std::string::npos; k = t.find(entity, k + 1)) {
				t.replace(k, std::strlen(entity), c);
			}
		}
		out += t + " ";
	}
	return out;
}

} // namespace doc_check
