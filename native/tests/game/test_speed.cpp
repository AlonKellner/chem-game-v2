// A frame's cost the same at any speed of the clock (Stage 36; GAME_SPEC §13.1): the screen runs a frame's steps
// under a budget of the CPU's time and carries the rest; the steps are the steps however they fall (D1). The
// budget's clock is the test's own: each step costs a fixed time, so what a frame runs is exact.
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

void press(lab::Ui &ui, const std::string &what) {
	float x = 0.0f, y = 0.0f;
	REQUIRE_MESSAGE(reach::locate(ui, what, x, y), what);
	ui.pointer(x, y, true);
	ui.pointer(x, y, false);
}

// the demo's bench with the flask heated, its malachite decomposing, at 600 times the clock's speed
std::unique_ptr<lab::Ui> busy() {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/demo.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (const char *c : { R"({"do": "heat", "burner": "burner", "vessel": "flask"})", R"({"do": "tip", "species": "malachite", "from": "jar", "to": "flask", "all": true})",
				 R"({"do": "valve", "burner": "burner", "to": 1})" }) {
		REQUIRE_MESSAGE(ui->lab().command(c, why), why);
	}
	ui->frame(1.0 / 120.0);
	press(*ui, "speed:600");
	return ui;
}

} // namespace

TEST_CASE("speed: under a budget a frame runs the steps its time holds and carries the rest; the lab is the lab of the same steps, and no more than a frame's worth is owed (Stage 36; Stage 117: guided steps)") {
	std::unique_ptr<lab::Ui> ui = busy();
	lab::Ui &u = *ui;
	// each step costs the budget's clock 0.05 ms: a budget of 3 ms holds 60 steps
	u.set_clock([&u] { return 0.05 * static_cast<double>(u.lab().step()); });
	u.set_budget(3.0);
	const int64_t frame_ticks = 600 * lab::STEP_TICKS / 2; // a frame of 1/120 s at 600x: 5 s
	for (int f = 0; f < 120; ++f) {
		const int64_t before = u.lab().step();
		u.frame(1.0 / 120.0);
		const int64_t ran = u.lab().step() - before;
		// (while it is busy: once its malachite has gone the guide's steps grow past a frame's span, and a frame may owe
		// less than one; Stage 111's buoyant exchange carries its steam off, and it goes within these ten minutes of its clock)
		double malachite = 0.0;
		for (const lab::ItemView &v : u.lab().view().items) {
			for (const lab::SubstanceView &c : v.contents) {
				malachite += v.id == "flask" && c.species == "malachite" ? c.g : 0.0;
			}
		}
		CHECK((ran >= 1 || malachite < 0.01));
		CHECK(ran <= 61);
	}
	// the same steps, run straight through (whole guided steps of a frame's span at 600x), give the same lab (D1)
	std::string why;
	std::unique_ptr<lab::Ui> straight = busy();
	lab::Lab::RunOptions o;
	o.longest = 600 * lab::STEP_TICKS;
	o.whole = true;
	REQUIRE(straight->lab().run(u.lab().ticks() - straight->lab().ticks(), why, o));
	CHECK(straight->lab().step() == u.lab().step());
	CHECK(straight->lab().ticks() == u.lab().ticks());
	CHECK(straight->lab().digest() == u.lab().digest());
	// the budget let go: what was carried is at most a frame's worth, so the next frame runs at most two frames' time
	// (and a whole step past it)
	u.set_budget(0.0);
	const int64_t before = u.lab().ticks();
	u.frame(1.0 / 120.0);
	CHECK(u.lab().ticks() - before <= 2 * frame_ticks + 600 * lab::STEP_TICKS);
	CHECK(u.lab().ticks() - before >= frame_ticks - 600 * lab::STEP_TICKS); // (less what the last whole step overran)
	// and then every tick asked, as with no budget at all: ten frames, fifty seconds of the clock (and what a whole
	// step overran)
	const int64_t next = u.lab().ticks();
	for (int f = 0; f < 10; ++f) {
		u.frame(1.0 / 120.0);
	}
	CHECK(u.lab().ticks() - next >= 10 * frame_ticks - 600 * lab::STEP_TICKS);
	CHECK(u.lab().ticks() - next <= 10 * frame_ticks + 600 * lab::STEP_TICKS);
}

TEST_CASE("speed: a budget that holds the frame's steps changes nothing; a step that costs more than the budget is still run, one a frame (Stage 36; Stage 117: guided steps)") {
	std::unique_ptr<lab::Ui> ui = busy(), free = busy();
	lab::Ui &u = *ui;
	u.set_clock([&u] { return 0.001 * static_cast<double>(u.lab().step()); });
	u.set_budget(3.0); // 3,000 steps' worth: a frame's fit
	for (int f = 0; f < 10; ++f) {
		u.frame(1.0 / 120.0);
		free->frame(1.0 / 120.0);
		CHECK(u.lab().digest() == free->lab().digest());
	}
	// each step costs ten budgets: the clock creeps, one step a frame, and the picture keeps its frames
	u.set_clock([&u] { return 30.0 * static_cast<double>(u.lab().step()); });
	for (int f = 0; f < 10; ++f) {
		const int64_t before = u.lab().step();
		u.frame(1.0 / 120.0);
		CHECK(u.lab().step() - before == 1);
	}
}
