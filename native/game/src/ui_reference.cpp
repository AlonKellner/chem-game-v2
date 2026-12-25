// The reference tables as pages of the notebook's reference tab (Stage 1486, GAME_SPEC §13.35; docs/roadmap/
// REFERENCE_TABLES.md stage RT-B; docs/TDD_1486_REFERENCE_PAGES.md): RT-A's tables (lab/reference_tables.hpp) drawn in
// the compendium's look, the pages a bench gives listed in the tab's strip.
//
// STUB (written with the stage's failing tests, before the pages): the strip as Stage 58 has it, four pages always.
#include "ui_impl.hpp"

namespace lab {

std::vector<std::string> Ui::reference_pages() const {
	impl_->collect();
	return { std::begin(Impl::PAGES), std::end(Impl::PAGES) };
}

std::string Ui::reference_page() const {
	impl_->collect();
	const Impl &m = *impl_;
	return m.notebook_open && m.notebook_tab == 2 && m.reference_page >= 0 && m.reference_page < 4 ? std::string(Impl::PAGES[m.reference_page]) : std::string();
}

} // namespace lab
