// The periodic table on the screen (Stage 1411, GAME_SPEC §13.33). (Stubs: the tests first.)
#include "ui_impl.hpp"

namespace lab {

std::string Ui::compendium_view() const {
	return "substances";
}

std::vector<Ui::PtableSlotView> Ui::periodic_table() const {
	return {};
}

} // namespace lab
