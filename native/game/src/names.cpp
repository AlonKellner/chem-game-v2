// A substance's names for a reader (Stage 1163): lab/names.hpp.
#include "lab/names.hpp"

#include "lab/names_data.hpp"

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
	return name.everyday.empty() || name.everyday == name.scientific ? name.scientific : name.everyday + " (" + name.scientific + ")";
}

} // namespace lab
