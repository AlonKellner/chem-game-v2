// Search in Supplies and in Storage (GAME_SPEC §13.1, Stage 61): lab/search.hpp.
#include "lab/names.hpp"
#include "lab/search.hpp"
#include "kinds.hpp"
#include "lab/conditions.hpp"
#include "lab/tables.hpp"

#include "chem/species.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>

namespace lab::search {

namespace {

std::string lower(std::string_view s) {
	std::string out(s);
	std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	return out;
}

// a name, whole and by its words ("conical_flask": "conical_flask", "conical", "flask")
void add_name(std::vector<std::string> &out, std::string_view name) {
	const std::string whole = lower(name);
	if (whole.empty()) {
		return;
	}
	out.push_back(whole);
	std::string word;
	for (const char c : whole + " ") {
		if (std::isalnum(static_cast<unsigned char>(c)) || c == '.') {
			word += c;
		} else if (!word.empty()) {
			out.push_back(word);
			word.clear();
		}
	}
}

} // namespace

bool room_air(const SubstanceView &s, double gas_mol) {
	return !s.wall && s.phase == 'g' &&
			(s.species == "nitrogen" || s.species == "oxygen" || (s.species == "carbon_dioxide" && s.mol <= 1e-3 * gas_mol) || (s.species == "steam" && s.mol <= 0.1 * gas_mol));
}

std::vector<std::string> keywords(const ItemView &v, std::string_view goal, bool secret) {
	std::vector<std::string> out;
	add_name(out, v.id);
	add_name(out, v.label);
	add_name(out, v.second_label); // (Stage 1170)
	if (const KindDef *k = kind_def(v.kind); k != nullptr && !k->words.empty()) { // (Stage 184) its entry's words: a camera's, the viewer's
		out.insert(out.end(), k->words.begin(), k->words.end());
	} else {
		add_name(out, v.kind);
	}
	if (!v.glassware.empty()) {
		add_name(out, v.glassware);
	}
	if (v.nominal_ml > 0.0) {
		const std::string ml = std::to_string(static_cast<long long>(std::lround(v.nominal_ml)));
		out.push_back(ml);
		out.push_back(ml + "ml");
	}
	bool holds = false;
	double gas = 0.0; // (Stage 65) its gas, mol: the room's carbon dioxide in it is its air's, a trace
	for (const SubstanceView &s : v.contents) {
		gas += !s.wall && s.phase == 'g' ? s.mol : 0.0;
	}
	for (const SubstanceView &s : v.contents) {
		if (s.wall) {
			add_name(out, s.species); // what it is made of
			continue;
		}
		holds = holds || !room_air(s, gas);
		if (secret) {
			continue; // (Stage 1170) found by its labels, not by what it holds
		}
		add_name(out, s.species);
		add_name(out, s.formula);
		if (const SubstanceName *known = name_of(s.species)) { // (Stage 1163) "table salt", "sodium chloride"
			add_name(out, known->everyday);
			add_name(out, known->scientific);
		}
		out.push_back(s.phase == 's' ? "solid" : s.phase == 'l' ? "liquid" : s.phase == 'g' ? "gas" : "dissolved");
		if (s.phase == 'a') {
			out.push_back("solution");
		}
	}
	// (Stage 63) what its dissolved ions make: a retired formula unit's name and formula (sulfuric acid, copper sulfate);
	// (Stage 76) of them those that are a share of it, a hundredth of the most it holds of one at least (a sulfate
	// whose metal gives up a hydrogen ion holds a trace of bisulfate, which is no sulfuric acid)
	const chem::SpeciesTable &table = table_of(v.table); // (Stage 148: the item's lab's)
	std::vector<std::pair<int, double>> units;
	double most = 0.0;
	for (int k = 0; !secret && k < table.species_count(); ++k) {
		const chem::SpeciesDef &d = table.species(chem::SpeciesId{ k });
		if (d.retired) {
			const double mol = mol_of(v.contents, std::string(d.id), &table);
			if (mol > 1e-9) {
				units.emplace_back(k, mol);
				most = std::max(most, mol);
			}
		}
	}
	for (const auto &[k, mol] : units) {
		if (mol >= 0.01 * most) {
			const chem::SpeciesDef &d = table.species(chem::SpeciesId{ k });
			add_name(out, std::string(d.id));
			add_name(out, std::string(d.formula));
			if (const SubstanceName *known = name_of(d.id)) { // (Stage 1163) a solution's own: "washing soda"
				add_name(out, known->everyday);
				add_name(out, known->scientific);
			}
		}
	}
	if ((v.kind == "vessel" || v.kind == "balloon") && !holds) {
		out.push_back("empty");
	}
	if (!goal.empty()) {
		add_name(out, goal);
		out.push_back("goal");
	}
	if (v.place == "outbox" && v.slot > 0) {
		out.push_back(std::to_string(v.slot));
	}
	if (v.kind == "vessel" || v.kind == "balloon" || v.kind == "stopper") {
		if (v.celsius > 40.0) {
			out.push_back("hot");
		}
		if (v.celsius < 10.0) {
			out.push_back("cold");
		}
	}
	if (v.boiling) {
		out.push_back("boiling");
	}
	if (v.sealed) {
		out.push_back("sealed");
	}
	if (v.holds >= 0) {
		out.push_back("stoppered");
	}
	if (v.burst) {
		out.push_back("broken");
	}
	return out;
}

std::vector<std::string> words(std::string_view text) {
	std::vector<std::string> out;
	add_name(out, text);
	return out;
}

std::vector<std::string> bench_words(const nlohmann::json &bench, const Limits &limits, const chem::SpeciesTable &table) {
	// other words a person has for a thing, by its kind or its glassware
	static const std::vector<std::pair<std::string_view, std::vector<std::string>>> ALSO{
		{ "balance", { "scale", "scales", "weigh" } },
		{ "beaker", { "cup", "glass" } },
		{ "burner", { "flame", "fire", "heat" } },
		{ "conical_flask", { "erlenmeyer" } },
		{ "filter_funnel", { "filter", "paper" } },
		{ "measuring_cylinder", { "graduated" } },
		{ "pipette", { "dropper" } },
	};
	std::vector<std::string> out;
	const auto add_also = [&](std::string_view name) {
		for (const auto &[of, also] : ALSO) {
			if (of == name) {
				out.insert(out.end(), also.begin(), also.end());
			}
		}
	};
	for (const nlohmann::json &item : bench.value("items", nlohmann::json::array())) {
		add_name(out, item.value("label", ""));
		for (const nlohmann::json &l : item.value("labels", nlohmann::json::array())) {
			if (l.value("type", "") != "mystery") { // (the name asked of the player)
				add_name(out, l.value("text", ""));
			}
		}
		const std::string kind = item.value("kind", ""), glassware = item.value("glassware", "");
		if (const KindDef *k = kind_def(kind); k != nullptr && !k->words.empty()) {
			out.insert(out.end(), k->words.begin(), k->words.end());
		}
		if (kind != "vessel") { // (no word a person looks for; its glassware is)
			add_name(out, kind);
			add_also(kind);
		}
		add_name(out, glassware);
		add_also(glassware);
		if (limits.hides(item.value("id", ""), "contents")) {
			continue;
		}
		const nlohmann::json contents = item.value("contents", nlohmann::json::object());
		for (const auto &[species, amount] : contents.items()) {
			if (const SubstanceName *known = name_of(species)) {
				add_name(out, known->everyday);
				add_name(out, known->scientific);
			} else {
				add_name(out, species);
			}
			if (const chem::SpeciesId id = table.find(species); table.has(id)) {
				add_name(out, std::string(table.species(id).formula));
			}
		}
	}
	for (const nlohmann::json &g : bench.value("gear", nlohmann::json::array())) {
		add_name(out, g.is_string() ? g.get<std::string>() : std::string());
	}
	for (const nlohmann::json &t : bench.value("tools", nlohmann::json::array())) { // "reference:solubility", or with the rows it shows
		if (t.is_string()) {
			add_name(out, t.get<std::string>());
		} else if (t.is_object()) {
			for (const auto &[name, rows] : t.items()) {
				add_name(out, name);
			}
		}
		out.emplace_back("table");
	}
	std::sort(out.begin(), out.end());
	out.erase(std::unique(out.begin(), out.end()), out.end());
	return out;
}

// (Stage 225) the fewest edits that make the query's word the start of the keyword: a letter put in, taken out or
// changed, or two neighbours swapped, each one (the optimal string alignment distance from the word to the keyword's
// nearest start); more than `most` is most + 1
int edits_to_a_start(std::string_view word, std::string_view keyword, int most) {
	const int n = static_cast<int>(word.size());
	const int m = std::min(static_cast<int>(keyword.size()), n + most);
	if (m < n - most) {
		return most + 1;
	}
	// d[i][j]: the word's first i letters against the keyword's first j; three rows kept (a swap reaches two back)
	std::vector<int> before(static_cast<size_t>(m + 1)), last(static_cast<size_t>(m + 1)), row(static_cast<size_t>(m + 1));
	for (int j = 0; j <= m; ++j) {
		last[static_cast<size_t>(j)] = j;
	}
	for (int i = 1; i <= n; ++i) {
		row[0] = i;
		int least = row[0];
		for (int j = 1; j <= m; ++j) {
			const size_t J = static_cast<size_t>(j);
			const int same = word[static_cast<size_t>(i - 1)] == keyword[J - 1] ? 0 : 1;
			int d = std::min({ last[J] + 1, row[J - 1] + 1, last[J - 1] + same });
			if (i > 1 && j > 1 && word[static_cast<size_t>(i - 1)] == keyword[J - 2] && word[static_cast<size_t>(i - 2)] == keyword[J - 1]) {
				d = std::min(d, before[J - 2] + 1);
			}
			row[J] = d;
			least = std::min(least, d);
		}
		if (least > most) {
			return most + 1; // (no start can come back under it)
		}
		std::swap(before, last);
		std::swap(last, row);
	}
	// the word whole against each start of the keyword: the nearest
	return std::min(*std::min_element(last.begin(), last.end()), most + 1);
}

// (Stage 225) a typed word's slips allowed: none under five letters (four letters and a slip meet too many words:
// "titr" met "litres", "nitrate") or with a digit in it (a capacity, a slot or a formula is meant as typed: "250ml" is
// no 200 mL flask, "h2so3" no sulfuric acid), one to seven letters, two from eight
int slips_allowed(std::string_view word) {
	if (std::any_of(word.begin(), word.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; })) {
		return 0;
	}
	return word.size() < 5 ? 0 : word.size() < 8 ? 1 : 2;
}

// (Stage 225) a typed word and one keyword, how near: the keyword itself (0); one it starts (1); or, three characters
// or more and from a letter, one it lies within (2: "sulf" in "bisulfate", "so4" in "h2so4"); or, its first letter the
// keyword's, a slip or two from one of its starts (2 + its slips: "sulphate": "sulfate", "aluminum": "aluminium",
// "beakr": "beaker"); none, -1
int word_rank(std::string_view word, std::string_view keyword) {
	if (keyword.rfind(word, 0) == 0) {
		return keyword.size() == word.size() ? 0 : 1;
	}
	if (word.size() >= 3 && std::isalpha(static_cast<unsigned char>(word[0])) && keyword.find(word) != std::string_view::npos) {
		return 2;
	}
	const int most = slips_allowed(word);
	if (most == 0 || keyword.empty() || keyword[0] != word[0]) {
		return -1;
	}
	const int slips = edits_to_a_start(word, keyword, most);
	return slips <= most ? 2 + slips : -1;
}

bool word_matches(std::string_view word, std::string_view keyword) {
	return word_rank(word, keyword) >= 0;
}

namespace {

// a query's words, lowercase
std::vector<std::string> query_words(std::string_view query) {
	std::vector<std::string> out;
	std::string word;
	for (const char c : lower(query) + " ") {
		if (!std::isspace(static_cast<unsigned char>(c))) {
			word += c;
		} else if (!word.empty()) {
			out.push_back(word);
			word.clear();
		}
	}
	return out;
}

} // namespace

int rank(std::string_view query, const std::vector<std::string> &keywords) {
	int sum = 0;
	for (const std::string &word : query_words(query)) {
		int best = -1;
		for (const std::string &k : keywords) {
			const int r = word_rank(word, k);
			best = r >= 0 && (best < 0 || r < best) ? r : best;
			if (best == 0) {
				break;
			}
		}
		if (best < 0) {
			return -1;
		}
		sum += best;
	}
	return sum;
}

bool matches(std::string_view query, const std::vector<std::string> &keywords) {
	for (const std::string &word : query_words(query)) {
		const bool found = std::any_of(keywords.begin(), keywords.end(), [&](const std::string &k) { return k.rfind(word, 0) == 0; }) ||
				std::any_of(keywords.begin(), keywords.end(), [&](const std::string &k) { return word_matches(word, k); });
		if (!found) {
			return false;
		}
	}
	return true;
}

} // namespace lab::search
