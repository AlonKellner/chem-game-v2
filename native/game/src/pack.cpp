// Level packs (Stage 245, GAME_SPEC §13.15; lab/pack.hpp).
#include "lab/pack.hpp"

#include "lab/schema.hpp"
#include "lab/zip.hpp"

#include <algorithm>
#include <set>

namespace lab {

using json = nlohmann::json;

bool pack_name_ok(std::string_view name) {
	return !name.empty() && name.size() <= 40 &&
			std::all_of(name.begin(), name.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-'; });
}

std::string pack_id(std::string_view pack, std::string_view id) {
	return std::string(pack) + "/" + std::string(id);
}

namespace {

// a path inside the pack: relative, its parts neither empty nor "." nor ".."
bool inside(std::string_view path) {
	if (path.empty() || path.front() == '/' || path.find('\\') != std::string_view::npos || path.find(':') != std::string_view::npos) {
		return false;
	}
	size_t at = 0;
	while (at <= path.size()) {
		const size_t end = std::min(path.find('/', at), path.size());
		const std::string_view part = path.substr(at, end - at);
		if (part.empty() || part == "." || part == "..") {
			return false;
		}
		at = end + 1;
	}
	return true;
}

} // namespace

bool read_pack(std::string_view name, std::string_view bytes, Pack &out, std::string &why) {
	const std::string called = std::string(name) + ".zip";
	if (!pack_name_ok(name)) {
		why = "\"" + std::string(name) + "\" is not a pack's name: letters, digits, _ and -, at most forty";
		return false;
	}
	std::vector<zip::Entry> entries;
	if (!zip::read(bytes, entries, why)) {
		why = called + ": " + (why.find("method") != std::string::npos || why.find("compress") != std::string::npos ? "it is compressed: a pack is zipped stored (zip -0)" : why);
		return false;
	}
	if (entries.size() > PACK_MOST_ENTRIES) {
		why = called + ": more than " + std::to_string(PACK_MOST_ENTRIES) + " entries";
		return false;
	}
	Pack p;
	p.name = std::string(name);
	size_t total = 0;
	for (zip::Entry &e : entries) {
		if (!e.name.empty() && e.name.back() == '/' && e.data.empty()) {
			continue; // (a folder's own entry)
		}
		if (!inside(e.name)) {
			why = called + ": \"" + e.name + "\" is not a path inside it";
			return false;
		}
		if (p.files.count(e.name) != 0) {
			why = called + ": \"" + e.name + "\" is in it twice";
			return false;
		}
		total += e.data.size();
		if (total > PACK_MOST_BYTES) {
			why = called + ": more than " + std::to_string(PACK_MOST_BYTES >> 20) + " MB";
			return false;
		}
		if (e.name.rfind("replays/", 0) == 0 && e.name.size() > 14 && e.name.substr(e.name.size() - 6) == ".jsonl") {
			p.replays.push_back(e.name);
		}
		p.files[e.name] = std::move(e.data);
	}
	const auto catalogue = p.files.find("experiments.json");
	if (catalogue == p.files.end()) {
		why = called + ": no experiments.json";
		return false;
	}
	p.catalogue = json::parse(catalogue->second, nullptr, false);
	if (p.catalogue.is_discarded() || !schema::check(catalogue->second, "chem-experiments/1", why)) {
		why = called + ": experiments.json: " + (p.catalogue.is_discarded() ? std::string("not JSON") : why);
		return false;
	}
	if (p.catalogue.at("experiments").empty()) {
		why = called + ": no levels";
		return false;
	}
	for (const json &e : p.catalogue.at("experiments")) {
		for (const char *key : { "bench", "tutorial" }) {
			if (!e.contains(key) || !e.at(key).is_string()) {
				continue;
			}
			const std::string path = e.at(key).get<std::string>();
			if (!inside(path) || p.files.count(path) == 0) {
				why = called + ": " + e.value("id", std::string("a level")) + "'s " + key + " \"" + path + "\" is not in it";
				return false;
			}
		}
	}
	out = std::move(p);
	return true;
}

bool make_pack(const std::vector<PackLevel> &levels, std::string &bytes, std::string &why) {
	if (levels.empty()) {
		why = "a pack has a level at least";
		return false;
	}
	json catalogue{ { "format", "chem-experiments/1" }, { "experiments", json::array() } };
	std::vector<zip::Entry> files, replays;
	std::set<std::string> ids;
	for (const PackLevel &l : levels) {
		const std::string id = l.entry.value("id", "");
		if (id.empty() || !inside(id) || id.find('/') != std::string::npos) {
			why = "a level's id is a name: \"" + id + "\"";
			return false;
		}
		if (!ids.insert(id).second) {
			why = "two levels are named " + id;
			return false;
		}
		json entry = l.entry;
		if (!l.bench.empty()) {
			entry["bench"] = id + "/bench.json";
			files.push_back(zip::Entry{ id + "/bench.json", l.bench });
		}
		if (!l.tutorial.empty()) {
			entry["tutorial"] = id + "/tutorial.json";
			files.push_back(zip::Entry{ id + "/tutorial.json", l.tutorial });
		} else {
			entry.erase("tutorial");
		}
		for (size_t n = 0; n < l.replays.size(); ++n) {
			replays.push_back(zip::Entry{ "replays/" + id + "-" + std::to_string(n + 1) + ".jsonl", l.replays[n] });
		}
		catalogue["experiments"].push_back(std::move(entry));
	}
	std::vector<zip::Entry> all{ zip::Entry{ "experiments.json", catalogue.dump(1, '\t') + "\n" } };
	all.insert(all.end(), files.begin(), files.end());
	all.insert(all.end(), replays.begin(), replays.end());
	bytes = zip::stored(all);
	return true;
}

} // namespace lab
