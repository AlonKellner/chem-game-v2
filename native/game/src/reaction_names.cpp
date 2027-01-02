// A reaction's simple name (Stage 1867): lab/reaction_names.hpp.
#include "lab/reaction_names.hpp"

#include "lab/lab.hpp"
#include "lab/reaction_names_data.hpp"

#include <nlohmann/json.hpp>

#include <unordered_map>

namespace lab {

namespace {

struct Table {
	std::vector<ReactionName> names;
	std::unordered_map<std::string, size_t> of; // a reaction's id -> its row
};

const Table &table() {
	static const Table made = [] {
		Table out;
		std::string text;
		for (const char *part : reaction_names_data::REACTION_NAMES_JSON) {
			text += part;
		}
		const nlohmann::json file = nlohmann::json::parse(text);
		const nlohmann::json &kinds = file.at("kinds");
		for (const nlohmann::json &row : file.at("names")) {
			const nlohmann::json &kind = kinds.at(row.at("kind").get<std::string>());
			const bool step = kind.value("step", false);
			const std::string main = row.value("main", std::string()), term = kind.at("term").get<std::string>(), term_back = kind.value("term_back", term);
			ReactionName n;
			n.reaction = row.at("reaction").get<std::string>();
			n.forward = ReactionWay{ row.at("name").get<std::string>(), row.value("term", term), step && main != "forward" };
			n.back = ReactionWay{ row.value("back", std::string()), row.value("term_back", term_back), step && main != "back" };
			n.kind_forward = ReactionWay{ kind.at("name").get<std::string>(), term, n.forward.step };
			n.kind_back = ReactionWay{ kind.value("back", kind.at("name").get<std::string>()), term_back, n.back.step };
			n.why_back = row.value("why_back", kind.at("why_back").get<std::string>()); // (Stage 1990)
			out.of.emplace(n.reaction, out.names.size());
			out.names.push_back(std::move(n));
		}
		return out;
	}();
	return made;
}

} // namespace

const std::vector<ReactionName> &reaction_names() {
	return table().names;
}

const ReactionName *reaction_name_of(std::string_view reaction) {
	const auto it = table().of.find(std::string(reaction));
	return it == table().of.end() ? nullptr : &table().names[it->second];
}

ReactionWay name_of(const ReactionSign &sign, bool products_hidden) {
	const ReactionName *n = reaction_name_of(sign.main);
	if (n == nullptr) {
		return ReactionWay{};
	}
	return products_hidden ? n->kind(sign.backward) : n->way(sign.backward);
}

} // namespace lab
