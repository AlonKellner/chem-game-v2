// A substance's names for a reader (Stage 1163): lab/names.hpp.
#include "lab/names.hpp"

#include "lab/names_data.hpp"

#include "chem/species.hpp"

#include <nlohmann/json.hpp>

#include <unordered_map>

namespace lab {

namespace {

struct Table {
	std::vector<SubstanceName> names;
	std::unordered_map<std::string, size_t> of; // species id -> its row
};

const Table &table() {
	static const Table made = [] {
		Table out;
		const nlohmann::json file = nlohmann::json::parse(names_data::NAMES_JSON); // (kept: a range over a temporary's member dangles)
		for (const nlohmann::json &row : file.at("names")) {
			out.names.push_back(SubstanceName{ row.value("everyday", std::string()), row.at("scientific").get<std::string>(),
				row.at("species").get<std::vector<std::string>>() });
			for (const std::string &id : out.names.back().species) {
				out.of.emplace(id, out.names.size() - 1);
			}
		}
		return out;
	}();
	return made;
}

} // namespace

const std::vector<SubstanceName> &substance_names() {
	return table().names;
}

const SubstanceName *name_of(std::string_view species) {
	const auto it = table().of.find(std::string(species));
	return it == table().of.end() ? nullptr : &table().names[it->second];
}

std::string name_words(const SubstanceName &name) {
	return name.everyday.empty() ? name.scientific : name.everyday + " (" + name.scientific + ")";
}

bool names_written(std::string &text, const chem::SpeciesTable &table, std::set<const SubstanceName *> &told, std::string &why) {
	static constexpr std::string_view OPENS = "{name:";
	std::string out;
	size_t at = 0;
	for (size_t open = text.find(OPENS); open != std::string::npos; open = text.find(OPENS, at)) {
		const size_t close = text.find('}', open);
		if (close == std::string::npos) {
			why = "a \"{name:\" has no \"}\"";
			return false;
		}
		const std::string id = text.substr(open + OPENS.size(), close - open - OPENS.size());
		const SubstanceName *name = name_of(id);
		const chem::SpeciesId species = table.find(id);
		if (name == nullptr || !table.has(species)) {
			why = "no name for \"" + id + "\"";
			return false;
		}
		out += text.substr(at, open - at);
		if (told.insert(name).second) {
			const std::string formula = chem::written(table.species(species).formula);
			out += name->everyday.empty() ? name->scientific + " (" + formula + ")" : name->everyday + " (" + name->scientific + ", " + formula + ")";
		} else {
			out += name->first();
		}
		at = close + 1;
	}
	text = out + text.substr(at);
	return true;
}

} // namespace lab
