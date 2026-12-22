// chemsim: the data and the files: version, species, reactions, check (Stage 711)
#include "chemsim.hpp"

#include "lab/schema.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>

namespace chemsim {

namespace {

std::string lower(std::string s) {
	std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	return s;
}

bool matches(const std::string &query, std::initializer_list<std::string> fields) {
	if (query.empty()) {
		return true;
	}
	const std::string q = lower(query);
	return std::any_of(fields.begin(), fields.end(), [&](const std::string &f) { return lower(f).find(q) != std::string::npos; });
}

} // namespace

int version(const Args &a) {
	cg_tables *tables = nullptr;
	if (const int status = read_tables(a.value("--data"), tables); status != DONE) {
		return status;
	}
	json out = { { "format", "chemsim-version/1" }, { "name", NAME }, { "build", cg_build_name() }, { "c_api", cg_api_version() } };
	out["species"] = tables != nullptr ? cg_tables_species_count(tables) : cg_species_count();
	out["reactions"] = tables != nullptr ? cg_tables_reaction_count(tables) : cg_reaction_count();
	out["data"] = tables != nullptr ? json(a.value("--data")) : json("built in");
	if (tables != nullptr) {
		out["data_hash"] = cg_tables_hash(tables);
	}
	cg_tables_free(tables);
	if (a.has("--json")) {
		std::printf("%s\n", out.dump(1, '\t').c_str());
	} else {
		std::printf("%s %s (C API %d): %d species and %d reactions, data %s\n", NAME, cg_build_name(), cg_api_version(), out["species"].get<int>(),
				out["reactions"].get<int>(), out["data"].get<std::string>().c_str());
	}
	return DONE;
}

namespace {

const char *phase_name(int32_t phase) {
	switch (phase) {
	case CG_PHASE_SOLID:
		return "s";
	case CG_PHASE_LIQUID:
		return "l";
	case CG_PHASE_GAS:
		return "g";
	default:
		return "aq";
	}
}

} // namespace

int species(const Args &a) {
	const std::string query = a.words.empty() ? "" : a.words[0];
	json rows = json::array();
	for (int32_t i = 0; i < cg_species_count(); ++i) {
		cg_species_info s{};
		s.size = sizeof s;
		if (cg_species_get(i, &s) != CG_OK || !matches(query, { s.id, s.formula })) {
			continue;
		}
		rows.push_back({ { "id", s.id }, { "formula", s.formula }, { "phase", phase_name(s.phase) }, { "charge", s.charge }, { "molar_mass_g_mol", s.molar_mass } });
	}
	if (a.has("--json")) {
		std::printf("%s\n", json{ { "format", "chemsim-species/1" }, { "species", rows } }.dump(1, '\t').c_str());
	} else {
		for (const json &r : rows) {
			std::printf("%-28s %-18s %-3s %+3d  %10.4f g/mol\n", r["id"].get<std::string>().c_str(), r["formula"].get<std::string>().c_str(),
					r["phase"].get<std::string>().c_str(), r["charge"].get<int>(), r["molar_mass_g_mol"].get<double>());
		}
	}
	if (rows.empty() && !query.empty()) {
		std::fprintf(stderr, "%s: no species matches \"%s\"\n", NAME, query.c_str());
	}
	return DONE;
}

int reactions(const Args &a) {
	const std::string query = a.words.empty() ? "" : a.words[0];
	json rows = json::array();
	for (int32_t i = 0; i < cg_reaction_count(); ++i) {
		const char *id = cg_reaction_id(i);
		const char *equation = cg_reaction_equation(i);
		if (id != nullptr && equation != nullptr && matches(query, { id, equation })) {
			rows.push_back({ { "id", id }, { "equation", equation } });
		}
	}
	if (a.has("--json")) {
		std::printf("%s\n", json{ { "format", "chemsim-reactions/1" }, { "reactions", rows } }.dump(1, '\t').c_str());
	} else {
		for (const json &r : rows) {
			std::printf("%-36s %s\n", r["id"].get<std::string>().c_str(), r["equation"].get<std::string>().c_str());
		}
	}
	if (rows.empty() && !query.empty()) {
		std::fprintf(stderr, "%s: no reaction matches \"%s\"\n", NAME, query.c_str());
	}
	return DONE;
}

// Each file held to the format it names ("format"), by the description the loaders check against
int check(const Args &a) {
	if (a.words.empty()) {
		return fail(USAGE, std::string("check: no file given (") + NAME + " check FILE...)");
	}
	if (a.has("--words")) {
		return words(a); // (Stage 809)
	}
	const std::vector<std::string> known = lab::schema::formats();
	json files = json::array();
	int status = DONE;
	for (const std::string &path : a.words) {
		json row = { { "path", path } };
		std::string text, why;
		json doc;
		if (!read_file(path, text)) {
			why = "cannot read it";
		} else if (is_words(text)) {
			// (Stage 717) a script in words: each line read, the session it means shown with --json
			json session;
			row["format"] = "words";
			if (words_to_session(text, session, why)) {
				row["ok"] = true;
				row["session"] = session;
				if (!a.has("--json")) {
					std::printf("%s: words, %zu commands\n", path.c_str(), session["script"].size());
				}
			} else {
				row["ok"] = false;
				row["why"] = why;
				status = USAGE;
				if (!a.has("--json")) {
					std::fprintf(stderr, "%s: %s\n", path.c_str(), why.c_str());
				}
			}
			files.push_back(row);
			continue;
		} else {
			try {
				doc = json::parse(text, nullptr, true, true);
			} catch (const std::exception &e) {
				why = std::string("not JSON: ") + e.what();
			}
		}
		if (why.empty() && (!doc.is_object() || !doc.contains("format") || !doc["format"].is_string())) {
			why = "names no format (a \"format\" key, as \"chem-bench/2\")";
		}
		if (why.empty()) {
			row["format"] = doc["format"];
			if (std::find(known.begin(), known.end(), doc["format"].get<std::string>()) == known.end()) {
				why = "no format \"" + doc["format"].get<std::string>() + "\" is known";
			} else {
				lab::schema::check(text, doc["format"].get<std::string>(), why);
			}
		}
		row["ok"] = why.empty();
		if (!why.empty()) {
			row["why"] = why;
			status = USAGE;
			if (!a.has("--json")) {
				std::fprintf(stderr, "%s: %s\n", path.c_str(), why.c_str());
			}
		} else if (!a.has("--json")) {
			std::printf("%s: %s\n", path.c_str(), doc["format"].get<std::string>().c_str());
		}
		files.push_back(row);
	}
	if (a.has("--json")) {
		std::printf("%s\n", json{ { "format", "chemsim-check/1" }, { "files", files } }.dump(1, '\t').c_str());
	}
	return status;
}

} // namespace chemsim
