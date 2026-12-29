// Names and their cards (Stage 1254, GAME_SPEC §13.26): lab/name_cards.hpp.
#include "lab/name_cards.hpp"

#include "lab/elements_data.hpp"
#include "lab/mixtures.hpp"
#include "lab/names.hpp"

#include "chem/species.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace lab {

const std::vector<ElementFacts> &element_facts() {
	static const std::vector<ElementFacts> made = [] {
		std::vector<ElementFacts> out;
		const nlohmann::json file = nlohmann::json::parse(elements_data::ELEMENTS_JSON);
		for (const nlohmann::json &e : file.at("elements")) {
			out.push_back(ElementFacts{ e.at("symbol").get<std::string>(), e.value("name", std::string()), e.at("mass").get<std::string>(), e.value("z", 0) });
		}
		return out;
	}();
	return made;
}

const ElementFacts *element_of(std::string_view symbol) {
	for (const ElementFacts &e : element_facts()) {
		if (e.symbol == symbol) {
			return &e;
		}
	}
	return nullptr;
}

std::vector<std::string> elements_in(std::string_view formula) {
	std::vector<std::string> out;
	for (size_t k = 0; k < formula.size(); ++k) {
		if (formula[k] < 'A' || formula[k] > 'Z') {
			continue;
		}
		size_t end = k + 1;
		while (end < formula.size() && formula[end] >= 'a' && formula[end] <= 'z') {
			++end;
		}
		std::string symbol(formula.substr(k, end - k));
		if (std::find(out.begin(), out.end(), symbol) == out.end()) {
			out.push_back(std::move(symbol));
		}
		k = end - 1;
	}
	return out;
}

namespace cards {

float share(float from, bool open, double since, double now) {
	const double moved = std::max(0.0, now - since) / FADE_S;
	const double s = open ? static_cast<double>(from) + moved : static_cast<double>(from) - moved;
	return static_cast<float>(std::clamp(s, 0.0, 1.0));
}

std::string check_NC1(std::span<const float> shares, double frame_s) {
	const double most = frame_s / FADE_S + 0.01;
	for (size_t k = 0; k < shares.size(); ++k) {
		char at[160];
		if (!(shares[k] >= 0.0f && shares[k] <= 1.0f)) {
			std::snprintf(at, sizeof at, "NC1: frame %zu: a card's share %g is not within 0 and 1", k, static_cast<double>(shares[k]));
			return at;
		}
		const double before = k > 0 ? static_cast<double>(shares[k - 1]) : 0.0; // (a card comes from nothing)
		if (std::fabs(static_cast<double>(shares[k]) - before) > most) {
			std::snprintf(at, sizeof at, "NC1: frame %zu: a card's share moved %.3f to %.3f in one frame (most %.3f)", k, before, static_cast<double>(shares[k]), most);
			return at;
		}
	}
	return {};
}

namespace {

typeset::Run run(std::string text, uint32_t color, typeset::Face face = typeset::Face::Regular, float gap_em = 0.0f) {
	typeset::Run r;
	r.text = std::move(text);
	r.color = color;
	r.face = face;
	r.gap_em = gap_em;
	return r;
}

// "calcium, carbon and oxygen"
std::string listed(const std::vector<std::string> &words) {
	std::string out;
	for (size_t k = 0; k < words.size(); ++k) {
		out += (k == 0 ? "" : k + 1 == words.size() ? " and " : ", ") + words[k];
	}
	return out;
}

} // namespace

bool content_of(std::string_view name, const chem::SpeciesTable &table, Content &out) {
	out = Content{};
	if (name.starts_with("element:")) {
		const ElementFacts *e = element_of(name.substr(8));
		if (e == nullptr) {
			return false;
		}
		out.element = e;
		out.label = e->name;
		out.scientific = e->name;
		out.over.push_back(Line{ { run(e->name, ACCENT, typeset::Face::Bold) }, 20.0f });
		out.under.push_back(Line{ { run("symbol " + e->symbol, INK) }, 15.0f });
		out.under.push_back(Line{ { run("atomic number " + std::to_string(e->z), INK) }, 15.0f });
		out.under.push_back(Line{ { run("standard atomic weight " + e->mass, INK) }, 15.0f });
		out.page = "element:" + e->symbol;
		out.said = e->name + "; symbol " + e->symbol + "; atomic number " + std::to_string(e->z) + "; standard atomic weight " + e->mass;
		return true;
	}
	if (name.starts_with("mixture:")) { // (Stage 1730) a named mixture's: its names, its components, each a name
		const mixtures::Mixture *m = mixtures::find(name.substr(8));
		if (m == nullptr) {
			return false;
		}
		out.label = m->everyday;
		out.scientific = m->scientific;
		out.over.push_back(Line{ { run(m->everyday, ACCENT, typeset::Face::Bold) }, 20.0f });
		out.over.push_back(Line{ { run(m->scientific, INK) }, 15.0f });
		Line mix{ { run("a mix", DIM), run("of", DIM, typeset::Face::Regular, 0.3f) }, 15.0f };
		std::vector<std::string> words;
		for (const mixtures::Component &c : m->components) {
			if (!words.empty()) {
				typeset::Run comma = run(",", DIM);
				comma.glued = true;
				mix.runs.push_back(std::move(comma));
				mix.runs.push_back(run(" ", DIM));
			}
			Content of;
			const bool known = content_of("name:" + c.species, table, of);
			typeset::Run r = run(known ? of.label : c.species, ACCENT, typeset::Face::Bold, words.empty() ? 0.3f : 0.0f);
			r.hover = "name:" + c.species;
			words.push_back(known ? of.label : c.species);
			mix.runs.push_back(std::move(r));
		}
		out.under.push_back(std::move(mix));
		out.page = std::string(name);
		out.said = m->everyday + "; " + m->scientific + "; " + m->kind + "; a mix of " + listed(words);
		return true;
	}
	if (!name.starts_with("name:")) {
		return false;
	}
	const std::string id(name.substr(5));
	const chem::SpeciesId s = table.find(id);
	if (!table.has(s)) {
		return false;
	}
	const std::string formula(table.species(s).formula);
	const SubstanceName *n = name_of(id);
	std::string scientific = n != nullptr ? n->scientific : id;
	if (n == nullptr) {
		std::replace(scientific.begin(), scientific.end(), '_', ' ');
	}
	const std::string everyday = n != nullptr ? n->everyday : std::string();
	out.label = everyday.empty() ? scientific : everyday;
	out.scientific = scientific;
	out.over.push_back(Line{ { run(out.label, ACCENT, typeset::Face::Bold) }, 20.0f });
	if (!everyday.empty()) {
		out.over.push_back(Line{ { run(scientific, INK) }, 15.0f });
	}
	out.formula = typeset::formula_runs(formula, INK, 0);
	// (Stage 1699, HV1) the line wraps by the card's inner width at its units: "made", "of" and the first name have no space between them, so
	// they are one unit; each name after its comma stands after a real space (a run), so the line breaks between names and never runs past
	// the card (the names were joined by an em's gap alone, which the wrap takes for no break: the whole line was one unbreakable unit)
	typeset::Run made_run = run("made", DIM);
	typeset::Run of_run = run("of", DIM, typeset::Face::Regular, 0.3f);
	// (a run with no space before it joins the unit before it: "of" stays with "made", the first name with "of")
	Line made{ { std::move(made_run), std::move(of_run) }, 15.0f };
	std::vector<std::string> names;
	const std::vector<std::string> symbols = elements_in(formula);
	for (const std::string &symbol : symbols) {
		if (!names.empty()) { // (Stage 1423, Screen's find) a comma after the name before, on its line, no name's part
			typeset::Run comma = run(",", DIM);
			comma.glued = true;
			made.runs.push_back(std::move(comma));
			made.runs.push_back(run(" ", DIM)); // (the space after it: where the line may break)
		}
		const ElementFacts *e = element_of(symbol);
		const std::string word = e != nullptr && !e->name.empty() ? e->name : symbol;
		typeset::Run r = run(word, ACCENT, typeset::Face::Bold, names.empty() ? 0.3f : 0.0f); // (the first name, no space before it, stays with "made of")
		names.push_back(word);
		if (e != nullptr) {
			r.hover = "element:" + symbol; // (the user, q1179: "each molecule may have atom names in it, and those should lead to atom pages")
		}
		made.runs.push_back(std::move(r));
	}
	if (!names.empty()) {
		out.under.push_back(std::move(made));
	}
	out.page = id;
	out.head = true;
	out.said = (everyday.empty() ? std::string() : everyday + "; ") + scientific + "; " + chem::written(formula) + (names.empty() ? std::string() : "; made of " + listed(names));
	return true;
}

} // namespace cards

} // namespace lab
