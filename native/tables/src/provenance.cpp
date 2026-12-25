// Where each value of the data comes from (GAME_SPEC §4.1, Stage 510): chemdata/provenance.hpp.
#include "chemdata/provenance.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <set>

namespace chemdata {

namespace {

using json = nlohmann::json;

std::vector<std::string_view> segments_of(std::string_view path) {
	std::vector<std::string_view> out;
	size_t from = 0;
	while (from <= path.size()) {
		const size_t slash = std::min(path.find('/', from), path.size());
		out.push_back(path.substr(from, slash - from));
		from = slash + 1;
	}
	return out;
}

// '{a,b}' as its names, any other segment as itself
std::vector<std::string> spread(std::string_view segment) {
	if (segment.size() < 2 || segment.front() != '{' || segment.back() != '}') {
		return { std::string(segment) };
	}
	std::vector<std::string> out{ std::string() };
	for (const char c : segment.substr(1, segment.size() - 2)) {
		if (c == ',') {
			out.emplace_back();
		} else {
			out.back() += c;
		}
	}
	return out;
}

bool names(const std::vector<std::string> &segment, std::string_view name) {
	return std::find(segment.begin(), segment.end(), name) != segment.end();
}

// a pattern reaches a whole path: '*' one last segment, '**' one or more
bool reaches(const std::vector<std::vector<std::string>> &pattern, const std::vector<std::string_view> &path) {
	for (size_t k = 0; k < pattern.size(); ++k) {
		const bool last = k + 1 == pattern.size();
		if (last && pattern[k].size() == 1 && pattern[k][0] == "**") {
			return path.size() > k;
		}
		if (k >= path.size()) {
			return false;
		}
		if (!(last && pattern[k].size() == 1 && pattern[k][0] == "*") && !names(pattern[k], path[k])) {
			return false;
		}
	}
	return path.size() == pattern.size();
}

// a pattern names something at or under a path: they agree as far as the path goes
bool is_under(const std::vector<std::vector<std::string>> &pattern, const std::vector<std::string_view> &path) {
	for (size_t k = 0; k < path.size(); ++k) {
		if (k >= pattern.size()) {
			return false;
		}
		const bool wild = k + 1 == pattern.size() && pattern[k].size() == 1 && (pattern[k][0] == "*" || pattern[k][0] == "**");
		if (wild && pattern[k][0] == "**") {
			return true;
		}
		if (!wild && !names(pattern[k], path[k])) {
			return false;
		}
	}
	return true;
}

// a string that is a decimal number: -?digits(.digits)?([eE][-+]?digits)?
bool is_number(std::string_view s) {
	size_t i = 0;
	const auto digits = [&] {
		const size_t from = i;
		while (i < s.size() && s[i] >= '0' && s[i] <= '9') {
			++i;
		}
		return i > from;
	};
	if (i < s.size() && s[i] == '-') {
		++i;
	}
	if (!digits()) {
		return false;
	}
	if (i < s.size() && s[i] == '.') {
		++i;
		if (!digits()) {
			return false;
		}
	}
	if (i < s.size() && (s[i] == 'e' || s[i] == 'E')) {
		++i;
		if (i < s.size() && (s[i] == '-' || s[i] == '+')) {
			++i;
		}
		if (!digits()) {
			return false;
		}
	}
	return i == s.size();
}

void leaves(const json &v, const std::string &path, std::set<std::string> &out) {
	if (v.is_object()) {
		for (const auto &[k, x] : v.items()) {
			leaves(x, path + "/" + k, out);
		}
	} else if (v.is_array()) {
		for (const json &x : v) {
			std::string name = "#";
			if (x.is_object()) {
				for (const char *key : { "id", "symbol", "name", "half" }) { // (Stage 139: an electrode's couple by its half-reaction)
					if (x.contains(key) && x.at(key).is_string()) {
						name = x.at(key).get<std::string>();
						break;
					}
				}
			}
			leaves(x, path + "/" + name, out);
		}
	} else if (v.is_number() || (v.is_string() && is_number(v.get_ref<const std::string &>()))) {
		out.insert(path);
	}
}

std::string text_at(const json &e, const char *key) {
	return e.contains(key) && e.at(key).is_string() ? e.at(key).get<std::string>() : std::string();
}

std::vector<std::string> texts_at(const json &e, const char *key) {
	std::vector<std::string> out;
	if (e.contains(key) && e.at(key).is_array()) {
		for (const json &v : e.at(key)) {
			if (v.is_string()) {
				out.push_back(v.get<std::string>());
			}
		}
	}
	return out;
}

} // namespace

const char *name_of(ValueClass c) {
	switch (c) {
		case ValueClass::Measured:
			return "measured";
		case ValueClass::Calibrated:
			return "calibrated";
		case ValueClass::Estimated:
			return "estimated";
		case ValueClass::Design:
			break;
	}
	return "design";
}

const SourceEntry *Sources::of(std::string_view path) const {
	const std::vector<std::string_view> at = segments_of(path);
	const auto file = by_first_.find(at.front());
	if (file == by_first_.end()) {
		return nullptr;
	}
	for (const auto &[entry, pattern] : file->second) {
		if (reaches(entries_[entry].patterns[pattern], at)) {
			return &entries_[entry];
		}
	}
	return nullptr;
}

std::vector<const SourceEntry *> Sources::under(std::string_view path) const {
	std::vector<const SourceEntry *> out;
	const std::vector<std::string_view> at = segments_of(path);
	if (const auto file = by_first_.find(at.front()); file != by_first_.end()) {
		for (const auto &[entry, pattern] : file->second) {
			if (is_under(entries_[entry].patterns[pattern], at) && (out.empty() || out.back() != &entries_[entry])) {
				out.push_back(&entries_[entry]);
			}
		}
	}
	return out;
}

const Licence *Sources::licence(std::string_view id) const {
	const auto at = std::find_if(licences_.begin(), licences_.end(), [&](const Licence &l) { return l.id == id; });
	return at == licences_.end() ? nullptr : &*at;
}

std::string_view Sources::method(std::string_view id) const {
	const auto at = methods_.find(id);
	return at == methods_.end() ? std::string_view() : std::string_view(at->second);
}

std::shared_ptr<const Sources> read_sources(std::string_view text, std::string_view pack, std::string &why) {
	const json j = json::parse(text, nullptr, false);
	if (!j.is_object() || text_at(j, "format") != "chem-sources/1" || !j.contains("entries") || !j.at("entries").is_array()) {
		why = "sources.json is not chem-sources/1";
		return nullptr;
	}
	auto out = std::make_shared<Sources>();
	if (j.contains("given") && j.at("given").is_object()) {
		out->given_ = text_at(j.at("given"), "words");
	}
	if (j.contains("licences") && j.at("licences").is_object()) {
		for (const auto &[id, l] : j.at("licences").items()) {
			out->licences_.push_back({ id, text_at(l, "status"), text_at(l, "terms") });
		}
	}
	if (j.contains("methods") && j.at("methods").is_object()) {
		for (const auto &[id, m] : j.at("methods").items()) {
			out->methods_[id] = m.is_string() ? m.get<std::string>() : std::string();
		}
	}
	for (const json &e : j.at("entries")) {
		SourceEntry s;
		bool said = false;
		for (const ValueClass c : VALUE_CLASSES) {
			if (e.is_object() && e.contains(name_of(c)) && e.at(name_of(c)).is_string()) {
				s.kind = c;
				s.said = e.at(name_of(c)).get<std::string>();
				said = true;
				break;
			}
		}
		if (!said) {
			why = "sources.json: entry " + std::to_string(out->entries_.size()) + " is of no class (measured, calibrated, estimated, design)";
			return nullptr;
		}
		s.data = texts_at(e, "data");
		s.doc = texts_at(e, "doc");
		s.tests = texts_at(e, "tests");
		s.method = text_at(e, "method");
		s.error = text_at(e, "error");
		s.licence = text_at(e, "licence");
		s.kept = text_at(e, "kept");
		s.pack = pack;
		s.cites = e.is_object() && e.contains("refs") && e.at("refs").is_array(); // (Stage 1295)
		s.refs = texts_at(e, "refs");
		for (const std::string &p : s.data) {
			std::vector<std::vector<std::string>> segments;
			for (const std::string_view one : segments_of(p)) {
				segments.push_back(spread(one));
			}
			for (const std::string &first : segments.front()) {
				out->by_first_[first].emplace_back(out->entries_.size(), s.patterns.size());
			}
			s.patterns.push_back(std::move(segments));
		}
		out->entries_.push_back(std::move(s));
	}
	return out;
}

bool values_of(std::string_view name, std::string_view text, std::vector<std::string> &out, std::string &why) {
	out.clear();
	if (name.ends_with(".csv")) {
		out.emplace_back(name);
		return true;
	}
	const json j = json::parse(text, nullptr, false, true);
	if (j.is_discarded()) {
		why = std::string(name) + " is not JSON";
		return false;
	}
	std::set<std::string> found;
	leaves(j, std::string(name), found);
	out.assign(found.begin(), found.end());
	return true;
}

} // namespace chemdata
