// A model's manifest and its patches (GAME_SPEC §4.1 "A model"; Stage 1207, docs/TDD_1207_MODEL_SWITCH.md)
#include "chemdata/model.hpp"

#include "chem/version.hpp"

#include <nlohmann/json.hpp>

#include <cmath>
#include <map>
#include <memory>
#include <utility>

namespace chemdata {

namespace {

using ordered = nlohmann::ordered_json;

constexpr const char *KEYS[] = { "id", "symbol", "name", "half" }; // how an array's objects are named (data/sources.json's)

bool id_ok(const std::string &id) {
	if (id.empty() || id.size() > 40) {
		return false;
	}
	for (const char c : id) {
		if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-')) {
			return false;
		}
	}
	return true;
}

// a date and a counter: "2026.12.24.1"
bool version_ok(const std::string &v) {
	int parts = 0;
	size_t digits = 0;
	for (const char c : v) {
		if (c == '.') {
			if (digits == 0) {
				return false;
			}
			++parts;
			digits = 0;
		} else if (c >= '0' && c <= '9') {
			++digits;
		} else {
			return false;
		}
	}
	return parts == 3 && digits > 0;
}

std::vector<std::string> split(const std::string &at) {
	std::vector<std::string> out;
	size_t from = 0;
	for (size_t i = 0; i <= at.size(); ++i) {
		if (i == at.size() || at[i] == '/') {
			out.push_back(at.substr(from, i - from));
			from = i + 1;
		}
	}
	return out;
}

// the value a path's keys name under `node`, or null
ordered *walk(ordered &node, const std::vector<std::string> &keys, size_t first) {
	ordered *at = &node;
	for (size_t k = first; k < keys.size(); ++k) {
		if (at->is_object()) {
			const auto it = at->find(keys[k]);
			if (it == at->end()) {
				return nullptr;
			}
			at = &*it;
		} else if (at->is_array()) {
			ordered *found = nullptr;
			for (ordered &e : *at) {
				for (const char *name : KEYS) {
					if (e.is_object() && e.contains(name) && e[name].is_string() && e[name].get<std::string>() == keys[k]) {
						found = &e;
						break;
					}
				}
				if (found != nullptr) {
					break;
				}
			}
			if (found == nullptr) {
				return nullptr;
			}
			at = found;
		} else {
			return nullptr;
		}
	}
	return at;
}

std::string number_text(double v) {
	return ordered(v).dump();
}

} // namespace

Model official_model() {
	Model m;
	m.id = std::string(OFFICIAL_ID);
	m.version = std::string(OFFICIAL_VERSION);
	m.engine = chem::ENGINE_VERSION;
	m.hash = m.identity = chem::builtin_model_sha256();
	m.title = "official";
	m.summary = "the game's own data, as the build embeds it";
	return m;
}

ModelName official_name() {
	return name_of(official_model());
}

ModelName name_of(const Model &model) {
	return ModelName{ chem::ENGINE_VERSION, model.id, model.version, model.identity.empty() ? model.hash : model.identity };
}

bool engine_version(std::string_view text, int *major, int *minor) {
	int parts[2] = { 0, 0 }, part = 0;
	size_t digits = 0;
	for (const char c : text) {
		if (c == '.' && part == 0 && digits > 0) {
			part = 1;
			digits = 0;
		} else if (c >= '0' && c <= '9' && digits < 4) {
			parts[part] = parts[part] * 10 + (c - '0');
			++digits;
		} else {
			return false;
		}
	}
	if (part != 1 || digits == 0) {
		return false;
	}
	if (major != nullptr) {
		*major = parts[0];
	}
	if (minor != nullptr) {
		*minor = parts[1];
	}
	return true;
}

bool engine_reads(std::string_view engine, std::string &why) {
	int major = 0, minor = 0;
	if (!engine_version(engine, &major, &minor)) {
		why = "its engine is no \"MAJOR.MINOR\": \"" + std::string(engine) + "\"";
		return false;
	}
	if (major != chem::ENGINE_MAJOR || minor > chem::ENGINE_MINOR) {
		why = "needs engine " + std::to_string(major) + (major == chem::ENGINE_MAJOR ? "." + std::to_string(minor) + " or later" : std::string(".x")) + "; this is " + chem::ENGINE_VERSION;
		return false;
	}
	return true;
}

bool read_model(std::string_view text, Model &out, std::string &why) {
	const ordered doc = ordered::parse(std::string(text), nullptr, false);
	if (doc.is_discarded() || !doc.is_object() || doc.value("format", std::string()) != "chem-model/1") {
		why = "a model is a \"chem-model/1\" manifest";
		return false;
	}
	for (const auto &[key, value] : doc.items()) {
		static const char *const OWN[] = { "format", "note", "id", "version", "engine", "hash", "title", "summary", "base", "patches" };
		bool own = false;
		for (const char *k : OWN) {
			own = own || key == k;
		}
		if (!own) {
			why = "a model's manifest has no \"" + key + "\"";
			return false;
		}
	}
	Model m;
	for (const auto &[key, into] : { std::pair<const char *, std::string *>{ "id", &m.id }, { "version", &m.version }, { "engine", &m.engine }, { "title", &m.title }, { "summary", &m.summary } }) {
		if (!doc.contains(key) || !doc[key].is_string() || doc[key].get<std::string>().empty()) {
			why = std::string("a model's \"") + key + "\" is a text";
			return false;
		}
		*into = doc[key].get<std::string>();
	}
	if (!id_ok(m.id)) {
		why = "a model's id is lowercase letters, digits, _ and -: \"" + m.id + "\"";
		return false;
	}
	if (!version_ok(m.version)) {
		why = "model " + m.id + ": a version is a date and a counter (\"2026.12.24.1\"): \"" + m.version + "\"";
		return false;
	}
	if (!engine_version(m.engine)) { // (Stage 1225, MODELS.md §5)
		why = "model " + m.id + ": its engine is the least it needs, \"MAJOR.MINOR\" (\"1.0\"): \"" + m.engine + "\"";
		return false;
	}
	if (doc.contains("hash")) { // (Stage 1225) its identity when it was made
		const bool hex = doc["hash"].is_string() && doc["hash"].get<std::string>().size() == 64 &&
				doc["hash"].get<std::string>().find_first_not_of("0123456789abcdef") == std::string::npos;
		if (!hex) {
			why = "model " + m.id + ": its hash is a SHA-256, 64 lowercase hex digits";
			return false;
		}
		m.hash = doc["hash"].get<std::string>();
	}
	if (doc.contains("base")) {
		if (!doc["base"].is_string()) {
			why = "model " + m.id + ": its base is a model's id";
			return false;
		}
		m.base = doc["base"].get<std::string>();
	}
	// (Stage 1207) until packs (T-PACK-1), a model patches the official alone: its files are the build's data
	if (!m.base.empty() && m.base != OFFICIAL_ID) {
		why = "model " + m.id + ": its base is the official model (\"" + std::string(OFFICIAL_ID) + "\"), not \"" + m.base + "\"";
		return false;
	}
	if (m.id == OFFICIAL_ID) {
		why = "model official: the official model is the build's own";
		return false;
	}
	const ordered patches = doc.value("patches", ordered::array());
	if (!patches.is_array() || (patches.empty() && m.base.empty())) {
		why = "model " + m.id + ": its patches are a list, on a base";
		return false;
	}
	if (!patches.empty() && m.base.empty()) {
		why = "model " + m.id + ": patches are of a base";
		return false;
	}
	for (const ordered &p : patches) {
		const bool shaped = p.is_object() && p.size() == 4 && p.contains("at") && p["at"].is_string() && p.contains("from") && p["from"].is_number() && p.contains("to") &&
				p["to"].is_number() && p.contains("why") && p["why"].is_string() && !p["why"].get<std::string>().empty();
		if (!shaped || !std::isfinite(p["from"].get<double>()) || !std::isfinite(p["to"].get<double>())) {
			why = "model " + m.id + ": a patch is {\"at\", \"from\", \"to\", \"why\"}, its numbers finite";
			return false;
		}
		m.patches.push_back(Patch{ p["at"].get<std::string>(), p["from"].get<double>(), p["to"].get<double>(), p["why"].get<std::string>() });
	}
	out = std::move(m);
	return true;
}

bool patched(const Files &base, const Model &model, Files &out, std::string &why, std::vector<std::string> *warnings) {
	std::map<std::string, ordered> docs; // each patched file, as read and changed
	for (const Patch &p : model.patches) {
		const std::vector<std::string> keys = split(p.at);
		size_t file = 0;
		std::string name;
		for (; file < keys.size(); ++file) {
			name += (file == 0 ? "" : "/") + keys[file];
			if (name.size() > 5 && name.compare(name.size() - 5, 5, ".json") == 0) {
				break;
			}
		}
		if (file + 1 >= keys.size()) {
			why = "model " + model.id + ": the patch at " + p.at + " names no value of a file";
			return false;
		}
		if (docs.find(name) == docs.end()) {
			std::string text;
			if (!base.read || !base.read(name, text)) {
				why = "model " + model.id + ": the patch at " + p.at + ": its base has no " + base.where + name;
				return false;
			}
			ordered doc = ordered::parse(text, nullptr, false);
			if (doc.is_discarded()) {
				why = "model " + model.id + ": the patch at " + p.at + ": " + base.where + name + " is not JSON";
				return false;
			}
			docs.emplace(name, std::move(doc));
		}
		ordered *value = walk(docs[name], keys, file + 1);
		if (value == nullptr || !value->is_number()) {
			why = "model " + model.id + ": the patch at " + p.at + " names " + (value == nullptr ? "nothing" : "no number") + " in its base";
			return false;
		}
		const double was = value->get<double>();
		if (was != p.from && warnings != nullptr) {
			warnings->push_back("model " + model.id + ": the patch at " + p.at + " is from " + number_text(p.from) + ", but its base holds " + number_text(was));
		}
		*value = p.to;
	}
	auto texts = std::make_shared<std::map<std::string, std::string>>();
	for (const auto &[name, doc] : docs) {
		(*texts)[name] = doc.dump(); // (each other value as it was read: nlohmann writes a number back to the same double)
	}
	out.where = base.where;
	out.read = [read = base.read, texts](std::string_view name, std::string &text) {
		const auto it = texts->find(std::string(name));
		if (it != texts->end()) {
			text = it->second;
			return true;
		}
		return read && read(name, text);
	};
	return true;
}

std::shared_ptr<const TableSet> load_model(const Files &base, const Model &model, std::string &why, std::vector<std::string> *warnings) {
	Files files;
	if (!patched(base, model, files, why, warnings)) {
		return nullptr;
	}
	std::shared_ptr<const TableSet> set = load_tables(files, why, name_of(model)); // (Stage 1225: named, as a save names it)
	if (!set) {
		why = "model " + model.id + ": " + why;
	}
	return set;
}

} // namespace chemdata
