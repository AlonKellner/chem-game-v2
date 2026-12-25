// The periodic table's slots (Stage 1411, GAME_SPEC §13.33): their places, which are open, what each says, PT1.
#include "lab/periodic_table.hpp"

#include "lab/compendium_page.hpp"
#include "lab/name_cards.hpp"

#include <cctype>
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
