// A screen's play walked for what changes at once (Stage 526, GAME_SPEC §12.8, §18 SM1; lab/smooth_screen.hpp): the
// screen that plays a frame again stands where the first stood, a hand at work and all.
#include "lab/smooth_screen.hpp"

#include "lab/verify.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <atomic>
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

// the experiment's bench and tutorial, strict, as `chem_tool smooth` opens them
std::unique_ptr<lab::Pupil> opened(const std::string &id) {
	const nlohmann::json doc = nlohmann::json::parse(read("data/experiments.json"));
	for (const nlohmann::json &e : doc["experiments"]) {
		if (e["id"] == id) {
			std::string why;
			std::unique_ptr<lab::Pupil> p = lab::Pupil::open(read("data/" + e["bench"].get<std::string>()), read("data/" + e["tutorial"].get<std::string>()), true, why);
			REQUIRE_MESSAGE(p != nullptr, why);
			return p;
		}
	}
	FAIL("no experiment " << id);
	return nullptr;
}

} // namespace

TEST_CASE("smooth: a frame under a hand played again, whole or in halves, ends where the first screen's did (Stage 526)") {
	std::unique_ptr<lab::Pupil> pupil = opened("precipitate");
	double clock_ms = 0.0;
	pupil->ui->set_clock([&clock_ms] { return clock_ms; });
	lab::SmoothScreen screen(*pupil->ui, [&clock_ms] {
		std::unique_ptr<lab::Ui> ui = std::move(opened("precipitate")->ui);
		ui->set_clock([&clock_ms] { return clock_ms; });
		return ui;
	});
	std::atomic<bool> stop{ false };
	pupil->stop = &stop;
	int busy = 0, held = 0;
	pupil->on_frame = [&](double seconds) {
		clock_ms += seconds * 1000.0;
		const int mark = screen.keep();
		const bool hand = pupil->ui->hand_busy();
		screen.frame(seconds);
		busy += hand ? 1 : 0;
		// a frame well into a carry: the screen is placed where no hand was at work, and given every frame since
		if (hand && busy % 12 == 0 && held < 3) {
			++held;
			const std::string digest = pupil->ui->lab().digest();
			const int64_t ticks = pupil->ui->lab().ticks();
			const lab::OpticsScene first = pupil->ui->optics();
			const int end = screen.keep();
			// whole: the same lab, bit for bit, and the same scene
			screen.back(mark);
			CHECK(&screen.now() != pupil->ui.get());
			screen.frame(seconds);
			CHECK(screen.now().lab().digest() == digest);
			CHECK(screen.now().hand_busy());
			{
				// every body where the first screen has it (what a screen draws as it was until it has moved visibly, O43,
				// a screen made new draws afresh: the tables' last digits are each screen's own)
				const lab::OpticsScene &again = screen.scene();
				REQUIRE(again.table.size() == first.table.size());
				REQUIRE(again.table[0] == first.table[0]);
				for (int body = 0; body < static_cast<int>(first.table[0]); ++body) {
					const size_t at = static_cast<size_t>(lab::optics_layout::HEADER_VECS + body * lab::optics_layout::BODY_VECS + lab::optics_layout::RECT) * 4;
					CHECK(std::equal(first.table.begin() + static_cast<std::ptrdiff_t>(at), first.table.begin() + static_cast<std::ptrdiff_t>(at) + 4, again.table.begin() + static_cast<std::ptrdiff_t>(at)));
				}
			}
			// in halves, the pointer half way at the first's end: the same time, and the hand where it went
			screen.back(mark);
			screen.frame(seconds * 0.5);
			const int half = screen.keep();
			screen.frame(seconds * 0.5);
			CHECK(screen.now().lab().ticks() == ticks);
			CHECK(screen.now().hand_busy());
			// and from the half's mark, the second half alone
			screen.back(half);
			screen.frame(seconds * 0.5);
			CHECK(screen.now().lab().ticks() == ticks);
			screen.back(end);
			CHECK(&screen.now() == pupil->ui.get());
			screen.drop(half);
			screen.drop(end);
		}
		screen.drop(mark);
		if (held >= 3) {
			stop.store(true);
		}
	};
	std::string why;
	lab::play_as_person(*pupil, 60.0, why);
	CHECK(held == 3);
	CHECK(screen.replayed() > 0);
	CHECK_MESSAGE(screen.failure().empty(), screen.failure());
}

TEST_CASE("smooth: a pair shown side by side gives each half's own picture (Stage 545)") {
	std::unique_ptr<lab::Pupil> pupil = opened("combustion_ideal");
	lab::SmoothScreen screen(*pupil->ui, [] { return std::move(opened("combustion_ideal")->ui); });
	screen.frame(1.0 / 60.0);
	CHECK(pupil->ui->optics().table.empty()); // (the screen's own is the frame around the two)
	for (const int half : { 0, 1 }) {
		screen.set_half(half);
		REQUIRE(!screen.scene().table.empty());
		CHECK(screen.scene().table[0] > 0.0f);
	}
	CHECK(screen.halved());
}
