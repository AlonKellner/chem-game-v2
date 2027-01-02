// The periodic table's slots (Stage 1411, GAME_SPEC §13.33): their places, which are open, what each says, PT1.
#include "lab/periodic_table.hpp"

#include "lab/compendium_page.hpp"
#include "lab/element_kinds_data.hpp"
#include "lab/name_cards.hpp"

#include "chem/species.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <string_view>

namespace lab::ptable {

namespace {

std::string lower(std::string_view s) {
	std::string out(s);
	for (char &c : out) {
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	}
	return out;
}

// the words of a text, split at whatever is no letter, digit or point (a weight's "63.546" one word)
std::vector<std::string> words_of(std::string_view s) {
	std::vector<std::string> out;
	std::string w;
	for (const char c : s) {
		if (std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '.') {
			w += c;
		} else if (!w.empty()) {
			out.push_back(std::move(w));
			w.clear();
		}
	}
	if (!w.empty()) {
		out.push_back(std::move(w));
	}
	return out;
}

} // namespace

Place place_of(int z) {
	if (z == 1) {
		return { 1, 0 };
	}
	if (z == 2) {
		return { 18, 0 };
	}
	for (const auto [first, row] : { std::pair{ 3, 1 }, std::pair{ 11, 2 } }) { // (periods 2 and 3: groups 1, 2, then 13 to 18)
		if (z >= first && z < first + 8) {
			const int k = z - first;
			return { k < 2 ? k + 1 : k + 11, row };
		}
	}
	if (z >= 19 && z <= 54) {
		return { (z - 19) % 18 + 1, z <= 36 ? 3 : 4 };
	}
	for (const Block &b : BLOCKS) { // (periods 6 and 7: groups 1 and 2; the f-block's fifteen in their row below; groups 4 to 18)
		const int first = b.first - 2;
		if (z >= first && z < b.first) {
			return { z - first + 1, b.row };
		}
		if (z >= b.first && z <= b.last) {
			return { z - b.first + 3, b.row + 2 };
		}
		if (z > b.last && z <= b.last + 15) {
			return { z - b.last + 3, b.row };
		}
	}
	return {};
}

bool openable(const ElementFacts &e, const chemdata::Sources *sources, const page::Works &works) {
	if (sources == nullptr || e.z < 1 || e.z > SLOTS) {
		return false;
	}
	// its atomic number's entry, whose table (IUPAC's periodic table) writes its name beside it, as data/elements.json's
	// note says: the name is a word, which data/sources.json's entries (numbers' paths) do not name
	const std::string path = "elements.json/elements/" + e.symbol + "/z";
	return page::sourced(page::Source{ path, sources->of(path) }, works);
}

std::vector<Slot> slots(const compendium::Memory &memory, const chemdata::Sources *sources, const page::Works &works) {
	std::vector<Slot> out(SLOTS);
	for (int z = 1; z <= SLOTS; ++z) {
		out[static_cast<size_t>(z - 1)].z = z;
	}
	for (const auto &[symbol, fresh] : memory.looked) {
		const ElementFacts *e = element_of(symbol);
		if (e == nullptr || !openable(*e, sources, works)) {
			continue; // (q1211, 5: a row with no source is left off, never filled in)
		}
		Slot &s = out[static_cast<size_t>(e->z - 1)];
		s.element = e;
		s.open = true;
		s.fresh = fresh;
	}
	return out;
}

std::string label_of(const Slot &s) {
	return s.open && s.element != nullptr ? s.element->name : std::string("hidden element");
}

std::string said(const Slot &s) {
	if (!s.open || s.element == nullptr) {
		return "not found yet: its slot opens when you meet the element and look at it";
	}
	return s.element->symbol + ", atomic number " + std::to_string(s.element->z) + ", standard atomic weight " + s.element->mass + (s.fresh ? "; new" : "") + "; press for its page";
}

Family family_of(Place p) {
	if (p.column < 1 || p == Place{ 1, 0 }) {
		return Family::None;
	}
	if (p.row >= 7) {
		return Family::Inner;
	}
	switch (p.column) {
		case 1: return Family::Alkali;
		case 2: return Family::AlkalineEarth;
		case 13:
		case 14: return Family::Boron;
		case 15: return Family::Pnictogen;
		case 16: return Family::Chalcogen;
		case 17: return Family::Halogen;
		case 18: return Family::Noble;
		default: return Family::Transition;
	}
}

namespace {

const char *approved(int column) {
	switch (column) {
		case 1: return "alkali metals";
		case 2: return "alkaline earth metals";
		case 15: return "pnictogens";
		case 16: return "chalcogens";
		case 17: return "halogens";
		case 18: return "noble gases";
		default: return nullptr;
	}
}

// the slots of a place's column (not the two rows below) or period (with its row below), by atomic number
std::vector<const Slot *> those(std::span<const Slot> slots, int column, int row) {
	std::vector<const Slot *> out;
	for (const Slot &s : slots) {
		const Place p = place_of(s.z);
		if (column > 0 ? p.column == column && p.row < 7 : p.row == row || (row >= 5 && p.row == row + 2)) {
			out.push_back(&s);
		}
	}
	return out;
}

std::string listed(const std::vector<std::string> &names) {
	std::string out;
	for (size_t k = 0; k < names.size(); ++k) {
		out += (k == 0 ? "" : k + 1 == names.size() ? " and " : ", ") + names[k];
	}
	return out;
}

std::string charge_word(int q) {
	return std::to_string(std::abs(q)) + (q > 0 ? "+" : "-");
}

std::string found_line(const std::vector<const Slot *> &all) {
	std::vector<std::string> names;
	for (const Slot *s : all) {
		if (s->open && s->element != nullptr) {
			names.push_back(s->element->name);
		}
	}
	const size_t hidden = all.size() - names.size();
	return (names.empty() ? std::string("You have found none of them yet.") : "You have found " + listed(names) + ".") + (hidden > 0 ? " Still hidden: " + std::to_string(hidden) + "." : "");
}

} // namespace

std::string group_name(int column, std::span<const Slot> slots) {
	if (const char *name = approved(column); name != nullptr) {
		return name;
	}
	const std::vector<const Slot *> all = those(slots, column, -1);
	if (!all.empty() && all.front()->open && all.front()->element != nullptr) {
		return all.front()->element->name + " group";
	}
	return "group " + std::to_string(column);
}

Told column_told(int column, std::span<const Slot> slots, const Charges &charges) {
	Told out;
	const std::string name = group_name(column, slots), number = "group " + std::to_string(column);
	out.title = name == number ? "Group " + std::to_string(column) : "Group " + std::to_string(column) + ": " + name;
	const std::vector<const Slot *> all = those(slots, column, -1);
	out.lines.push_back(found_line(all));
	// the ions of those found, where the game has them: one charge for all, or each its own (hydrogen is no member of its column's family)
	std::vector<std::string> ions, told;
	std::vector<int> shared;
	bool same = true;
	for (const Slot *s : all) {
		if (!s->open || s->element == nullptr || s->z == 1) {
			continue;
		}
		const auto q = charges.find(s->element->symbol);
		if (q == charges.end() || q->second.empty()) {
			continue;
		}
		same = same && q->second.size() == 1 && (shared.empty() || shared == q->second);
		shared = q->second;
		std::vector<std::string> words;
		for (const int c : q->second) {
			words.push_back(charge_word(c));
		}
		ions.push_back(s->element->name);
		told.push_back(s->element->name + " " + listed(words));
	}
	if (ions.size() > 1 && same) {
		out.lines.push_back("In water " + listed(ions) + (ions.size() == 2 ? " are both" : " are all") + " ions of charge " + charge_word(shared.front()) + ".");
	} else if (!ions.empty()) {
		out.lines.push_back("Their ions in water: " + listed(told) + ".");
	}
	if (column == 1) {
		const Slot *first = all.front();
		out.lines.push_back((first->open && first->element != nullptr ? "The first, " + first->element->name + "," : std::string("The first place")) + " is over them, but is no alkali metal.");
	}
	if (column >= 3 && column <= 12) {
		out.lines.push_back(column == 12 ? "Among the transition elements, groups 3 to 12; but group 12 is not always counted." : "Among the transition elements, groups 3 to 12.");
	}
	return out;
}

Told period_told(int period, std::span<const Slot> slots) {
	Told out;
	if (period < 1 || period > 7) {
		return out;
	}
	const std::vector<const Slot *> all = those(slots, 0, period - 1);
	out.title = "Period " + std::to_string(period);
	out.lines.push_back(std::to_string(all.size()) + " elements, atomic numbers " + std::to_string(all.front()->z) + " to " + std::to_string(all.back()->z) + (period >= 6 ? ", fifteen of them in the rows below." : "."));
	out.lines.push_back(found_line(all));
	return out;
}

double weight_share(const ElementFacts &e) {
	return std::clamp(std::atof(e.mass.c_str()) / WEIGHT_FULL, 0.0, 1.0);
}

// ---- (Stage 1964) a hidden tile's hints

const KindFacts *kind_of(std::string_view symbol) {
	static const std::map<std::string, KindFacts, std::less<>> made = [] {
		std::map<std::string, KindFacts, std::less<>> out;
		const nlohmann::json file = nlohmann::json::parse(element_kinds_data::ELEMENT_KINDS_JSON);
		for (const nlohmann::json &e : file.at("elements")) {
			const std::string word = e.at("kind").get<std::string>();
			out[e.at("symbol").get<std::string>()] = KindFacts{ word == "metal" ? Kind::Metal : word == "in between" ? Kind::Between : Kind::Nonmetal, e.at("states").get<std::vector<int>>() };
		}
		return out;
	}();
	const auto at = made.find(symbol);
	return at == made.end() ? nullptr : &at->second;
}

std::set<int> reachable(const chem::SpeciesTable &table) {
	std::set<int> out;
	for (const chem::SpeciesDef &s : table.all_species()) {
		if (!compendium::keepable(table, s.id)) {
			continue;
		}
		for (const std::string &symbol : elements_in(s.formula)) {
			if (const ElementFacts *e = element_of(symbol); e != nullptr) {
				out.insert(e->z);
			}
		}
	}
	return out;
}

namespace {

std::string weight_word(const ElementFacts &e) { // three figures: a guess is no more exact
	char text[32];
	std::snprintf(text, sizeof text, "%.3g", std::atof(e.mass.c_str()));
	return text;
}

// a slot's found kin, the nearest by atomic number first (the one before it, of two as near)
std::vector<const Slot *> nearest(int z, std::vector<const Slot *> all) {
	std::erase_if(all, [&](const Slot *s) { return !s->open || s->element == nullptr || s->z == z || s->z == 1; }); // (hydrogen is over its column and not of it)
	std::stable_sort(all.begin(), all.end(), [&](const Slot *a, const Slot *b) { return std::abs(a->z - z) < std::abs(b->z - z); });
	return all;
}

// the reason: up to two names, by atomic number
std::string because(std::vector<const Slot *> of) {
	if (of.size() > 2) {
		of.resize(2);
	}
	std::sort(of.begin(), of.end(), [](const Slot *a, const Slot *b) { return a->z < b->z; });
	std::string out = " (";
	for (size_t k = 0; k < of.size(); ++k) {
		out += (k == 0 ? "" : ", ") + of[k]->element->name;
	}
	return out + ")";
}

// the nearest of KIN, and the nearest that VALUE tells apart from it where there is one
template <typename Value>
std::vector<const Slot *> differing(const std::vector<const Slot *> &kin, Value value) {
	const auto other = std::find_if(kin.begin(), kin.end(), [&](const Slot *s) { return value(s) != value(kin.front()); });
	return other == kin.end() ? std::vector<const Slot *>{} : std::vector<const Slot *>{ kin.front(), *other };
}

} // namespace

Told hint(int z, std::span<const Slot> slots, const Charges &charges, const std::set<int> &reached) {
	Told out;
	if (z < 1 || z > static_cast<int>(slots.size()) || slots[static_cast<size_t>(z - 1)].open) {
		return out;
	}
	out.title = "Not found yet";
	const Place p = place_of(z);
	const bool inner = p.row >= 7, transition = !inner && p.column >= 3 && p.column <= 12;
	if (inner) {
		out.lines.push_back("Row: " + std::string(BLOCKS[p.row - 7].name));
	} else if (z == 1) {
		out.lines.push_back("Column: over the alkali metals, but none of them");
	} else {
		out.lines.push_back("Column: " + group_name(p.column, slots) + (transition ? ", transition elements" : ""));
	}
	// its weight: between the nearest found before it and after it
	const ElementFacts *before = nullptr, *after = nullptr;
	for (const Slot &s : slots) {
		if (!s.open || s.element == nullptr) {
			continue;
		}
		if (s.z < z) {
			before = s.element;
		} else if (s.z > z && after == nullptr) {
			after = s.element;
		}
	}
	if (before != nullptr && after != nullptr) {
		out.lines.push_back("Weight: likely " + weight_word(*before) + " to " + weight_word(*after) + " (" + before->name + ", " + after->name + ")");
	} else if (before != nullptr || after != nullptr) {
		const ElementFacts &one = before != nullptr ? *before : *after;
		out.lines.push_back(std::string("Weight: perhaps ") + (before != nullptr ? "over " : "under ") + weight_word(one) + " (" + one.name + ")");
	}
	if (z != 1 && !inner) {
		const std::vector<const Slot *> column = nearest(z, those(slots, p.column, -1));
		std::vector<const Slot *> metals = column;
		std::erase_if(metals, [](const Slot *s) { return kind_of(s->element->symbol) == nullptr; });
		const auto kind = [](const Slot *s) { return kind_of(s->element->symbol)->kind; };
		const std::vector<const Slot *> either = metals.empty() ? metals : differing(metals, kind);
		// its ion: its column's; among the transition elements its row's, which have several or not
		if (transition) {
			std::vector<const Slot *> several = nearest(z, those(slots, 0, p.row));
			std::erase_if(several, [](const Slot *s) { return family_of(place_of(s->z)) != Family::Transition || kind_of(s->element->symbol) == nullptr; });
			const size_t found = several.size();
			std::erase_if(several, [](const Slot *s) { return kind_of(s->element->symbol)->states.size() < 2; });
			if (2 * several.size() > found) {
				out.lines.push_back(std::string("Ion: ") + (several.size() > 1 ? "several are usual here" : "perhaps several") + because(several));
			}
		} else if (either.empty()) { // (a column that turns from no metal to metal on its way down tells nothing of an ion either)
			std::vector<const Slot *> kin = column;
			std::erase_if(kin, [&](const Slot *s) { const auto q = charges.find(s->element->symbol); return q == charges.end() || q->second.empty(); });
			const auto value = [&](const Slot *s) { return charges.find(s->element->symbol)->second; };
			const auto words = [&](const Slot *s) {
				std::vector<std::string> each;
				for (const int q : value(s)) {
					each.push_back(charge_word(q));
				}
				return listed(each);
			};
			if (!kin.empty()) {
				const std::vector<const Slot *> two = differing(kin, value);
				out.lines.push_back(!two.empty() ? "Ion: could be " + words(two[0]) + " or " + words(two[1]) + because(two) : std::string("Ion: ") + (kin.size() > 1 ? "likely " : "perhaps ") + words(kin.front()) + because(kin));
			}
		}
		if (!metals.empty()) {
			const std::string sure = metals.size() > 1 ? "likely" : "perhaps";
			const Kind k = kind(metals.front());
			out.lines.push_back(!either.empty() ? "Metal: could be either" + because(either) : "Metal: " + sure + (k == Kind::Metal ? "" : k == Kind::Between ? " in between" : " not") + because(metals));
		}
	}
	if (reached.count(z) == 0) {
		out.lines.push_back("No experiment here leads to it yet");
	}
	return out;
}

Told order_told(int z, std::span<const Slot> slots) {
	Told out;
	const auto open = [&](int k) -> const ElementFacts * { return k >= 1 && k <= static_cast<int>(slots.size()) && slots[static_cast<size_t>(k - 1)].open ? slots[static_cast<size_t>(k - 1)].element : nullptr; };
	const ElementFacts *self = open(z), *before = open(z - 1), *after = open(z + 1);
	if (self == nullptr) {
		return out;
	}
	const auto weight = [](const ElementFacts *e) { return std::atof(e->mass.c_str()); };
	constexpr const char *WHY = ": the order is by atomic number, not by weight.";
	if (before != nullptr && weight(self) < weight(before)) {
		out.lines.push_back("Lighter than " + before->name + " before it" + WHY);
	}
	if (after != nullptr && weight(self) > weight(after)) {
		out.lines.push_back("Heavier than " + after->name + " after it" + WHY);
	}
	if (!out.lines.empty()) {
		out.title = self->name;
		out.title.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(out.title.front())));
	}
	return out;
}

std::string check_PT1(std::span<const Slot> slots, std::span<const std::pair<int, std::string>> shown) {
	for (const auto &[z, words] : shown) {
		if (z < 1 || z > static_cast<int>(slots.size()) || slots[static_cast<size_t>(z - 1)].open) {
			continue;
		}
		const std::vector<std::string> w = words_of(words);
		const std::string low = lower(words);
		for (const ElementFacts &e : element_facts()) {
			if (e.z != z) {
				continue;
			}
			for (const std::string &one : w) {
				if (one == e.symbol || one == e.mass) {
					return "PT1: hidden slot " + std::to_string(z) + " shows its element's " + (one == e.symbol ? "symbol " : "weight ") + one + ": \"" + words + "\"";
				}
			}
			if (low.find(lower(e.name)) != std::string::npos) {
				return "PT1: hidden slot " + std::to_string(z) + " names its element, " + e.name + ": \"" + words + "\"";
			}
		}
	}
	return {};
}

} // namespace lab::ptable
