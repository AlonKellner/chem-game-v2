// A draw by height (Stage 474, GAME_SPEC §18 DR1)
#include "lab/draw.hpp"

namespace lab::draw {

std::string check_DR1(const chem::SpeciesTable &table, const std::vector<Held> &held, const std::vector<Taken> &taken, bool whole,
		const std::vector<bool> &sinking) {
	for (const Taken &t : taken) {
		const Held *h = nullptr;
		for (const Held &c : held) {
			h = c.cell == t.cell ? &c : h;
		}
		if (h == nullptr) {
			return "DR1: a draw takes from cell " + std::to_string(t.cell) + ", which it does not draw from";
		}
		for (const chem::SpeciesAmount &a : t.amounts) {
			const auto s = static_cast<size_t>(a.species.index);
			const int64_t had = s < h->amount.size() ? h->amount[s] : 0;
			if (a.amount.quanta < 0 || a.amount.quanta > had) {
				return "DR1: a draw takes " + std::to_string(a.amount.quanta) + " quanta of " + std::string(table.species(a.species).id) + " from cell " +
						std::to_string(t.cell) + ", which held " + std::to_string(had);
			}
			if (table.species(a.species).wall) {
				return "DR1: a draw takes " + std::string(table.species(a.species).id) + ", a wall";
			}
		}
	}
	if (!whole) {
		return {};
	}
	for (const Held &h : held) {
		for (size_t s = 0; s < h.amount.size(); ++s) {
			const chem::SpeciesDef &def = table.species(chem::SpeciesId{ static_cast<int32_t>(s) });
			const bool drawn = !def.wall && (def.phase == chem::Phase::Liquid || def.phase == chem::Phase::Aqueous || (s < sinking.size() && sinking[s]));
			if (!drawn || h.amount[s] <= 0) {
				continue;
			}
			int64_t took = 0;
			for (const Taken &t : taken) {
				for (const chem::SpeciesAmount &a : t.amounts) {
					took += t.cell == h.cell && static_cast<size_t>(a.species.index) == s ? a.amount.quanta : 0;
				}
			}
			if (took != h.amount[s]) {
				return "DR1: a draw of the whole leaves " + std::to_string(h.amount[s] - took) + " quanta of " + std::string(def.id) + " in cell " +
						std::to_string(h.cell);
			}
		}
	}
	return {};
}

} // namespace lab::draw
