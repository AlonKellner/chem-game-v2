// The user's play (2026-12-25, Stage 1381; their look at Stage 1196's nickel crystals, Stage 1358): a bottle of a
// nickel salt's solution boiled down on a burner. At lab step 66575, 10 g of its water left, its floor's puddle (cell
// "floor~0", Stage 265) was carried past the activity model's range (X3: ionic strength 20.0219 after, 20 before) and
// the lab stopped. Their save played on (native/tests/data/nickel_crystals_specks.json, Stage 1358) to a resume point
// 0.017 s of the lab before it (native/tests/data/nickel_puddle_dry_x3.json), played on at a person's pace. GAME_SPEC §8,
// §18 X3 (Stage 256: a solution dried out at the model's range leaves the model).
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

std::string read_save(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

} // namespace

TEST_CASE("puddle dry: the user's bottle boiled down at a person's pace goes on past its floor's puddle reaching the activity range: the lab never stops (Stage 1381)") {
	const int64_t STOPPED_AT = 79857162088; // where it stopped on main (step 66575)
	const int64_t ON_TICKS = 60LL * 1000000000LL; // a minute of the lab past it, at least
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read_save("native/tests/data/nickel_puddle_dry_x3.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	int64_t ticks = ui->lab().view().ticks;
	REQUIRE(ticks < STOPPED_AT);
	for (int f = 0; f < 60 * 60 * 3 && ticks < STOPPED_AT + ON_TICKS; ++f) {
		ui->frame(1.0 / 60.0);
		const std::string failure = ui->lab().failure();
		REQUIRE_MESSAGE(failure.empty(), "frame " << f << ": " << failure);
		ticks = ui->lab().view().ticks;
	}
	CHECK(ticks >= STOPPED_AT + ON_TICKS);
	double water = 0.0;
	for (const lab::ItemView &i : ui->lab().view().items) {
		if (i.id == "green") {
			for (const lab::SubstanceView &x : i.contents) {
				water += x.species == "water" && x.phase == 'l' ? x.g : 0.0;
			}
		}
	}
	MESSAGE("the green bottle's liquid water a minute on: " << water << " g");
	CHECK(water < 10.36); // it boils on
}

TEST_CASE("puddle dry: explore from 9 s before (Stage 1381)" * doctest::skip()) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read_save("native/tests/data/nickel_puddle_late.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int f = 0; f < 60 * 12 && ui->lab().failure().empty(); ++f) {
		ui->frame(1.0 / 60.0);
	}
	MESSAGE(ui->lab().failure());
}
