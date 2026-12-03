// A lab's tables (GAME_SPEC §13, Stage 148): lab/tables.hpp. The one file of the lab layer that names the built-in
// tables (ctest `game_tables`).
#include "lab/tables.hpp"

#include <atomic>

namespace lab {

namespace {

std::atomic<uint64_t> fallbacks{ 0 };

} // namespace

Tables builtin_tables() {
	return Tables{ &chem::builtin_species(), chem::builtin_reactions() };
}

const chem::SpeciesTable &table_of(const chem::SpeciesTable *table) {
	if (table != nullptr) {
		return *table;
	}
	fallbacks.fetch_add(1, std::memory_order_relaxed);
	return chem::builtin_species();
}

uint64_t table_fallbacks() {
	return fallbacks.load(std::memory_order_relaxed);
}

const chem::SpeciesTable &builtin_table() {
	return chem::builtin_species();
}

std::span<const chem::Term> written_terms(const chem::Reaction &reaction) {
	const auto all = chem::builtin_reactions();
	for (size_t k = 0; k < all.size(); ++k) {
		if (&all[k] == &reaction || all[k].id() == reaction.id()) {
			const auto written = chem::builtin_written(k);
			return written.empty() ? reaction.terms() : written;
		}
	}
	return reaction.terms();
}

const chem::ReactionNote *reaction_note(const chem::Reaction &reaction) {
	for (const chem::ReactionNote &note : chem::builtin_reaction_notes()) {
		if (note.id == reaction.id()) {
			return &note;
		}
	}
	return nullptr;
}

} // namespace lab
