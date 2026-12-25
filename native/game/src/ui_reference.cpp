// The reference tables as pages of the notebook's reference tab (Stage 1486, GAME_SPEC §13.35; docs/roadmap/
// REFERENCE_TABLES.md stage RT-B; docs/TDD_1486_REFERENCE_PAGES.md): RT-A's tables (lab/reference_tables.hpp) drawn in
// the compendium's look, the pages a bench gives listed in the tab's strip.
//
// Built so far: which pages a bench gives (ref_pages, Ui::reference_pages). Not yet: the strip drawn from them, the
// tables' pages, the "why", the fade, the tree's rows (the stage's tests fail until they are).
#include "ui_impl.hpp"

#include "lab/reference_tables.hpp"

#include <cstdint>

namespace lab {

auto Ui::Impl::ref_pages() const -> std::vector<std::string> {
	const bool in_puzzle = puzzle_shown();
	const std::string now = std::to_string(reinterpret_cast<uintptr_t>(bench.data())) + "#" + std::to_string(bench.size()) + "#" + (in_puzzle ? "p" : tutorial ? "t" : "f");
	if (now == ref_pages_key) {
		return ref_pages_kept;
	}
	ref_pages_key = now;
	const reftab::Given g = reftab::given(bench, in_puzzle ? reftab::Where::puzzle : tutorial ? reftab::Where::tutorial : reftab::Where::free_lab);
	std::vector<std::string> out;
	if (!in_puzzle) { // (Stage 58's pages: the free lab's and the tutorials'; in a puzzle the compendium alone of them)
		out = { "elements", "compendium", "reactions" };
	} else {
		out = { "compendium" };
	}
	static constexpr reftab::Table ORDER[] = { reftab::Table::densities, reftab::Table::solubility, reftab::Table::dyes, reftab::Table::metals }; // (the strip's order)
	for (const reftab::Table t : ORDER) {
		if (g.table(t) != nullptr) {
			out.emplace_back(reftab::name_of(t));
		}
	}
	ref_pages_kept = out;
	return out;
}

std::vector<std::string> Ui::reference_pages() const {
	impl_->collect();
	return impl_->ref_pages();
}

// STUB until the strip is drawn from ref_pages: Stage 58's four pages by number
std::string Ui::reference_page() const {
	impl_->collect();
	const Impl &m = *impl_;
	return m.notebook_open && m.notebook_tab == 2 && m.reference_page >= 0 && m.reference_page < 4 ? std::string(Impl::PAGES[m.reference_page]) : std::string();
}

} // namespace lab
