// (Stage 1838, GAME_SPEC §13.1; the user, 2027-01-01 21:21Z, user_words.md: "only the title should be visible by default ... hovering should open the
// full info") At rest a vessel wears its title alone; its readings open on the pointer, on a vessel in the hand, and in a pour, eased in and out.
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"
#include <memory>
#include <optional>
#include <string>

#include <doctest/doctest.h>

namespace {
// whether a text command of the last drawn list says exactly `what` (the tags' unit "mL", a title's word)
bool says(lab::Ui &ui, const std::string &what) {
	const lab::DrawList &d = ui.draw();
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && what == std::string(d.text.c_str() + c.first)) {
			return true;
		}
	}
	return false;
}
// where a text command says exactly `what`: its x, baseline y (false if none)
bool where(lab::Ui &ui, const std::string &what, float &x, float &y) {
	const lab::DrawList &d = ui.draw();
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && what == std::string(d.text.c_str() + c.first)) {
			x = c.x;
			y = c.y;
			return true;
		}
	}
	return false;
}
void frames(lab::Ui &ui, int n) {
	for (int k = 0; k < n; ++k) {
		ui.frame(1.0 / 60.0);
		ui.draw(); // (the tags ease by what is drawn: a person's screen draws every frame)
	}
}
} // namespace

TEST_CASE("titleonly: at rest a vessel shows its title and no reading; pointed at, its readings open; the pointer away, they close (Stage 1838)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/fizz.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->pointer(5.0f, 5.0f, false);
	frames(*ui, 60);
	CHECK_MESSAGE(!says(*ui, "mL"), "at rest: a volume reading stands over a vessel");
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "item:jar", x, y));
	ui->pointer(x, y, false);
	frames(*ui, 60);
	CHECK_MESSAGE(says(*ui, "mL"), "pointed at: the readings did not open");
	ui->pointer(5.0f, 5.0f, false);
	frames(*ui, 90);
	CHECK_MESSAGE(!says(*ui, "mL"), "the pointer away: the readings stayed");
}

TEST_CASE("titleonly: a vessel picked up keeps its readings, wherever the pointer goes with it (Stage 1838)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/fizz.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->pointer(5.0f, 5.0f, false);
	frames(*ui, 30);
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "item:jar", x, y));
	ui->pointer(x, y, false);
	frames(*ui, 10);
	ui->pointer(x, y, true); // pressed and lifted: in the hand
	ui->pointer(x, y, false);
	for (int k = 1; k <= 40; ++k) {
		ui->pointer(x + 6.0f * static_cast<float>(k), y - 3.0f * static_cast<float>(k), false);
		frames(*ui, 1);
	}
	frames(*ui, 40);
	CHECK_MESSAGE(says(*ui, "mL"), "in the hand: the readings did not stay");
}

TEST_CASE("titleonly: a hand that goes from a vessel up over its title to its readings keeps them open, none blinking; away, they close (Stage 1838)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/fizz.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->pointer(5.0f, 5.0f, false);
	frames(*ui, 30);
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "item:jar", x, y));
	ui->pointer(x, y, false);
	frames(*ui, 60);
	float mx = 0.0f, my = 0.0f;
	REQUIRE(where(*ui, "mL", mx, my));
	REQUIRE(my < y);
	// up at a person's pace (3 px a frame) to the readings' own height; a blink is a frame without them after they stood
	bool seen = true;
	int blinks = 0;
	float py = y;
	for (int k = 0; k < 400 && py > my - 8.0f; ++k) {
		py -= 3.0f;
		ui->pointer(mx + 4.0f, py, false);
		frames(*ui, 1);
		const bool now = says(*ui, "mL");
		blinks += seen && !now ? 1 : 0;
		seen = now;
	}
	CHECK(blinks == 0);
	ui->pointer(mx + 4.0f, my - 8.0f, false);
	frames(*ui, 60);
	CHECK_MESSAGE(says(*ui, "mL"), "on the readings themselves: they closed");
	ui->pointer(5.0f, 5.0f, false);
	frames(*ui, 120);
	CHECK_MESSAGE(!says(*ui, "mL"), "away: the readings stayed");
}

#include <filesystem>
#include <nlohmann/json.hpp>

TEST_CASE("titleonly: no vessel's title ends in an ellipsis, over every puzzle's opening (Stage 1838; the user 2027-01-01 21:30Z: no ellipsis in titles)") {
	const nlohmann::json list = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	size_t titles = 0;
	for (const auto &e : list.at("experiments")) {
		const std::string id = e.at("id").get<std::string>();
		if (!std::filesystem::exists(std::string(CHEM_REPO_ROOT) + "/data/puzzles/" + id + ".json")) {
			continue;
		}
		std::string why;
		auto ui = lab::Ui::open(pupil::read("data/benches/fizz.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE(ui->puzzles(pupil::read("data/puzzles.json"), why, [](const std::string &q) -> std::optional<std::string> { return pupil::read("data/" + q); }));
		REQUIRE(ui->choose(id, why));
		frames(*ui, 20);
		for (const lab::ItemView &iv : ui->lab().view().items) {
			if (iv.kind != "vessel") {
				continue;
			}
			const std::string t = ui->vessel_title(iv.id);
			++titles;
			const bool dots = t.size() >= 3 && t.compare(t.size() - 3, 3, "...") == 0;
			const bool hell = t.size() >= 3 && t.compare(t.size() - 3, 3, "\xE2\x80\xA6") == 0;
			CHECK_MESSAGE((!dots && !hell), id << "/" << iv.id << ": title \"" << t << "\" ends in an ellipsis");
		}
	}
	CHECK(titles > 300);
}
