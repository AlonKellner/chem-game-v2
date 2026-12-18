#include "chem/reaction_index.hpp"
#include "rates.hpp"

namespace chem {

namespace {

void put(ReactionsBySpecies &to, SpeciesId s, size_t r) {
	if (s.index < 0 || static_cast<size_t>(s.index) >= to.of.size()) {
		return;
	}
	std::vector<int32_t> &list = to.of[static_cast<size_t>(s.index)];
	if (list.empty() || list.back() != static_cast<int32_t>(r)) {
		list.push_back(static_cast<int32_t>(r));
	}
}

SpeciesId rarer(const std::vector<int32_t> &named, SpeciesId best, SpeciesId s) {
	return best.index < 0 || named[static_cast<size_t>(s.index)] < named[static_cast<size_t>(best.index)] ? s : best;
}

} // namespace

std::vector<int32_t> times_named(const SpeciesTable &table, std::initializer_list<std::span<const Reaction>> lists) {
	std::vector<int32_t> named(static_cast<size_t>(table.species_count()), 0);
	for (const std::span<const Reaction> list : lists) {
		for (const Reaction &r : list) {
			for (const Term &t : r.terms()) {
				++named[static_cast<size_t>(t.species.index)];
			}
		}
	}
	return named;
}

ReactionsBySpecies equilibria_by_species(const SpeciesTable &table, std::span<const Reaction> equilibria) {
	const std::vector<int32_t> named = times_named(table, { equilibria });
	ReactionsBySpecies out;
	out.of.resize(named.size());
	out.words = (equilibria.size() + 63) / 64;
	for (size_t e = 0; e < equilibria.size(); ++e) {
		SpeciesId takes, makes;
		for (const Term &t : equilibria[e].terms()) {
			SpeciesId &side = t.nu < 0 ? takes : makes;
			side = rarer(named, side, t.species);
		}
		put(out, takes, e);
		put(out, makes, e);
	}
	return out;
}

ReactionsBySpecies rated_by_species(const SpeciesTable &table, std::span<const Reaction> rated) {
	const std::vector<int32_t> named = times_named(table, { rated });
	ReactionsBySpecies out;
	out.of.resize(named.size());
	out.words = (rated.size() + 63) / 64;
	for (size_t r = 0; r < rated.size(); ++r) {
		const Kinetics &kinetics = rated[r].kinetics();
		SpeciesId key = kinetics.in;
		for (int32_t o = 0; o < kinetics.order_count; ++o) {
			const RateOrder &order = kinetics.orders[static_cast<size_t>(o)];
			key = order.order > 0.0 ? rarer(named, key, order.species) : key;
		}
		put(out, key, r);
		if (const rates::Law *law = rates::law_of(kinetics.law); law != nullptr && law->surface && kinetics.nucleation > 0.0) { // (Stage 574: it bears nuclei)
			SpeciesId from;
			for (const Term &t : rated[r].terms()) {
				from = t.nu < 0 ? rarer(named, from, t.species) : from;
			}
			put(out, from, r);
		}
	}
	return out;
}

} // namespace chem
