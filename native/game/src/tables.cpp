// A lab's tables (GAME_SPEC §13, Stage 148): lab/tables.hpp. The one file of the lab layer that names the built-in
// tables (ctest `game_tables`).
#include "lab/tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chemdata/model.hpp"
#include "chemdata/tables.hpp"
#include "lab/sha256.hpp"

#include <atomic>

namespace lab {

namespace {

std::atomic<uint64_t> fallbacks{ 0 };

} // namespace

Tables builtin_tables() {
	return Tables{ &chem::builtin_species(), chem::builtin_reactions() };
}

Tables tables_of(const chemdata::TableSet &set) {
	return Tables{ &set.table(), set.made_reactions(), set.model.id.empty() ? nullptr : &set.model };
}

chemdata::ModelName model_of(const Tables &tables) {
	return tables.model != nullptr ? *tables.model : chemdata::official_name();
}

std::string model_words(const chemdata::ModelName &model) {
	return model.id + " " + model.version;
}

bool same_model(const chemdata::ModelName &a, const chemdata::ModelName &b) {
	const bool one = !a.hash.empty() && !b.hash.empty() ? a.hash == b.hash : a.id == b.id && a.version == b.version;
	return one && a.engine == b.engine;
}

std::string model_warning(std::string_view what, const chemdata::ModelName &made, const chemdata::ModelName &on) {
	if (same_model(made, on)) {
		return std::string();
	}
	std::string was = model_words(made), now = model_words(on);
	if (was == now) { // (one id and version, other files: the hash says so, MODELS.md §5)
		was += " (its files " + made.hash.substr(0, 12) + ")";
		now += " (its files " + on.hash.substr(0, 12) + ")";
	}
	std::string text(what);
	if (!text.empty() && text[0] >= 'a' && text[0] <= 'z') {
		text[0] = static_cast<char>(text[0] - 'a' + 'A');
	}
	return text + " was made on " + was + " (engine " + made.engine + "); it opened on " + now + (made.engine != on.engine ? " (engine " + on.engine + ")" : "") + ": readings may differ.";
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

bool begins_as_builtin(const chem::SpeciesTable &table, std::string &why) {
	const chem::SpeciesTable &built = chem::builtin_species();
	if (&table == &built) {
		return true;
	}
	for (int k = 0; k < chem::builtin::SPECIES_LISTED; ++k) {
		const std::string_view want = built.species(chem::SpeciesId{ k }).id;
		const std::string_view has = k < table.species_count() ? table.species(chem::SpeciesId{ k }).id : std::string_view("none");
		if (has != want) {
			why = "the lab's species table does not begin with the build's species in their order: its species " + std::to_string(k) + " is " + std::string(has) +
					", the build's " + std::string(want) + " (the lab names some species by their place; a set's own species come after the build's)";
			return false;
		}
	}
	return true;
}

std::span<const chem::Term> written_terms(const chem::Reaction &reaction) {
	if (const chem::ReactionTexts *own = reaction.texts().get()) { // (Stage 478) a set's reaction: its own
		return own->written.empty() ? reaction.terms() : std::span<const chem::Term>(own->written);
	}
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
	if (const chem::ReactionTexts *own = reaction.texts().get()) { // (Stage 478)
		return &own->note;
	}
	for (const chem::ReactionNote &note : chem::builtin_reaction_notes()) {
		if (note.id == reaction.id()) {
			return &note;
		}
	}
	return nullptr;
}

TableIds table_ids(const Tables &tables) {
	TableIds out;
	const chem::SpeciesTable &table = table_of(tables.species);
	Sha256 hash;
	for (int32_t k = 0; k < table.species_count(); ++k) {
		out.species.emplace_back(table.species(chem::SpeciesId{ k }).id);
	}
	for (const chem::Reaction &r : tables.reactions) {
		const chem::Kinetics::Law law = r.kinetics().law;
		if (law == chem::Kinetics::Law::FirstOrder || law == chem::Kinetics::Law::Surface || law == chem::Kinetics::Law::Solution || law == chem::Kinetics::Law::Gas || law == chem::Kinetics::Law::Autocatalytic || law == chem::Kinetics::Law::Scale) {
			out.rated.emplace_back(r.id());
		} else if (law == chem::Kinetics::Law::Equilibrium) {
			out.equilibria.emplace_back(r.id());
		}
	}
	for (const std::vector<std::string> *list : { &out.species, &out.rated, &out.equilibria }) {
		hash.update_u64(list->size());
		for (const std::string &id : *list) {
			hash.update_u64(id.size());
			hash.update(id.data(), id.size());
		}
	}
	out.hash = hash.hex();
	return out;
}

} // namespace lab
