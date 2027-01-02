// The periodic table's slots (Stage 1411, GAME_SPEC §13.33): their places, which are open, what each says, PT1.
#include "lab/periodic_table.hpp"

#include "lab/compendium_page.hpp"
#include "lab/name_cards.hpp"

#include <algorithm>
#include <cctype>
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
