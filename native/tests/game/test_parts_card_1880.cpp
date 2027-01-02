// (Stage 1880, GAME_SPEC §13.1; the review after landing, F39-F43) the parts card keeps open while it is read, its list counts as its title does,
// and a share is "100 %" only of what is exactly pure.
#include "lab/text_metrics.hpp"
#include "lab/ui.hpp"
#include <nlohmann/json.hpp>
#include "pupil.hpp"
#include "reach.hpp"
#include <cmath>
#include <memory>
#include <string>
#include <vector>

#include <doctest/doctest.h>

namespace {
void frames(lab::Ui &ui, int n) {
	for (int k = 0; k < n; ++k) {
		ui.frame(1.0 / 60.0);
		ui.draw();
	}
}
int says_part(lab::Ui &ui, const std::string &part) { // how many texts hold `part`
	const lab::DrawList &d = ui.draw();
	int n = 0;
	for (const lab::DrawCommand &c : d.commands) {
		n += c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first).find(part) != std::string::npos ? 1 : 0;
	}
	return n;
}
} // namespace

TEST_CASE("parts card, person-paced: read with the pointer on it, it stays open; no row says 100 % beside others (Stage 1880)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/fizz.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->pointer(5.0f, 5.0f, false);
	frames(*ui, 30);
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "vessel-title:jar", x, y));
	ui->pointer(x, y, false);
	frames(*ui, 90);
	float cx = 0.0f, cy = 0.0f;
	REQUIRE(reach::locate(*ui, "parts-card:0", cx, cy));
	for (int k = 1; k <= 30; ++k) { // (half a second's travel, a step a frame, as a hand moves)
		ui->pointer(x + (cx - x) * static_cast<float>(k) / 30.0f, y + (cy - y) * static_cast<float>(k) / 30.0f, false);
		frames(*ui, 1);
	}
	x = cx;
	y = cy;
	frames(*ui, 120); // (two seconds of reading it)
	CHECK_MESSAGE(reach::locate(*ui, "parts-card:0", x, y), "the card shut while the pointer read it (F41)");
	const bool sole_or_none = says_part(*ui, "100 %  ") == 0 || says_part(*ui, " %  ") == 1;
	CHECK_MESSAGE(sole_or_none, "a row of the list says 100 % beside others (F39)");
}

namespace {
// the fizz bench with its jar made of `water_g` of water and `salt_mol` of a salt in it (F39, F42, F43)
std::string salted_bench(double water_g, const std::string &salt, double salt_mol, int at_x = 18) {
	nlohmann::json b = nlohmann::json::parse(pupil::read("data/benches/fizz.json"));
	for (nlohmann::json &it : b.at("items")) {
		if (it.at("id") == "jar") {
			it["volume_ml"] = 250;
			it["at"] = nlohmann::json::array({ at_x, 23 });
			it["glassware"] = "beaker";
			it["contents"] = nlohmann::json::object({ { "water", { { "g", water_g } } }, { salt, { { "mol", salt_mol } } } });
		}
	}
	return b.dump();
}
// every text of the last drawn list that holds `part`
std::vector<std::string> texts_with(lab::Ui &ui, const std::string &part) {
	std::vector<std::string> found;
	const lab::DrawList &d = ui.draw();
	for (const lab::DrawCommand &c : d.commands) {
		const std::string t = c.type == lab::DrawCommand::Text ? std::string(d.text.c_str() + c.first) : std::string();
		if (!t.empty() && t.find(part) != std::string::npos) {
			found.push_back(t);
		}
	}
	return found;
}
// the pointer travels to where `what` stands over half a second, a step a frame
bool travel_to(lab::Ui &ui, const std::string &what) {
	float tx = 0.0f, ty = 0.0f, fx = 0.0f, fy = 0.0f;
	if (!reach::locate(ui, what, tx, ty)) {
		return false;
	}
	fx = tx > 200.0f ? 5.0f : 400.0f;
	fy = 5.0f;
	for (int k = 1; k <= 30; ++k) {
		ui.pointer(fx + (tx - fx) * static_cast<float>(k) / 30.0f, fy + (ty - fy) * static_cast<float>(k) / 30.0f, false);
		frames(ui, 1);
	}
	return true;
}
} // namespace

TEST_CASE("parts card, person-paced: a 99.8 % water with a salt in it is not 100 %, and its list counts the salt once, as the title does (Stage 1880)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(salted_bench(200.0, "sodium_chloride_aq", 0.0085), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->pointer(5.0f, 5.0f, false);
	frames(*ui, 30);
	REQUIRE(travel_to(*ui, "vessel-title:jar"));
	frames(*ui, 90);
	float x = 0.0f, y = 0.0f;
	REQUIRE_MESSAGE(reach::locate(*ui, "parts-card:0", x, y), "the card did not open");
	const std::vector<std::string> rows = texts_with(*ui, " %  ");
	std::string all;
	for (const std::string &r : rows) {
		all += "[" + r + "] ";
	}
	CHECK_MESSAGE(texts_with(*ui, "100 %").empty(), "a share says 100 % of what has a salt beside it (F39): " << all);
	CHECK_MESSAGE(rows.size() == 2, "the list is not two rows, the water and the salt once (F42): " << all);
	CHECK_MESSAGE(texts_with(*ui, "more not listed").empty(), "the list counts ions the title does not (F42)");
}

TEST_CASE("parts card, person-paced: a title lying under the open notebook opens no card (Stage 1880)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(salted_bench(200.0, "sodium_chloride_aq", 0.0085, 31), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->pointer(5.0f, 5.0f, false);
	frames(*ui, 30);
	float tx = 0.0f, ty = 0.0f, bx = 0.0f, by = 0.0f;
	REQUIRE(travel_to(*ui, "item:jar"));
	frames(*ui, 60);
	REQUIRE_MESSAGE(reach::locate(*ui, "vessel-title:jar", tx, ty), "the title stands while the vessel is pointed at");
	REQUIRE_MESSAGE(reach::locate(*ui, "notebook", bx, by), "no notebook button");
	ui->pointer(bx, by, true);
	frames(*ui, 2);
	ui->pointer(bx, by, false);
	frames(*ui, 30);
	REQUIRE_MESSAGE(ui->locate("notebook:tab:reference", bx, by), "the notebook did not open");
	ui->pointer(tx, ty, false);
	frames(*ui, 120);
	CHECK_MESSAGE(!reach::locate(*ui, "parts-card:0", bx, by), "a card opened unseen beneath the notebook (F40); title at " << tx << "," << ty);
}

TEST_CASE("parts card, person-paced: a long layer title stays in its box, its characters whole (Stage 1880)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(salted_bench(30.0, "iron_iii_nitrate_aq", 0.3), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->pointer(5.0f, 5.0f, false);
	frames(*ui, 30);
	REQUIRE(travel_to(*ui, "item:jar"));
	frames(*ui, 90);
	const lab::DrawList &d = ui->draw();
	int seen = 0;
	for (const lab::DrawCommand &c : d.commands) {
		const std::string t = c.type == lab::DrawCommand::Text ? std::string(d.text.c_str() + c.first) : std::string();
		if (t.find("itrate") != std::string::npos) {
			++seen;
			CHECK_MESSAGE(lab::typeset::width(t, 10.0, lab::typeset::Face::Bold) <= 240.0, "a title wider than the 240 px box: " << t);
			CHECK_MESSAGE(lab::typeset::start_of(t, t.size()) == t, "a title cut inside a character: " << t);
		}
	}
	std::string sample;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && c.h >= 9.0f && c.h <= 16.0f) {
			sample += std::string(d.text.c_str() + c.first) + " | ";
		}
	}
	CHECK_MESSAGE(seen > 0, "no title with the salt was drawn; texts: " << sample);
}

TEST_CASE("parts card, person-paced: the card open over its own vessel names its rows where a press takes them, not the vessel (Stage 1954)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/layers.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->pointer(5.0f, 5.0f, false);
	frames(*ui, 30);
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "vessel-title:beaker", x, y));
	ui->pointer(x, y, false);
	frames(*ui, 90);
	float cx = 0.0f, cy = 0.0f, bx = 0.0f, by = 0.0f;
	REQUIRE_MESSAGE(reach::locate(*ui, "parts-card:0", cx, cy), "the card did not open");
	REQUIRE(reach::locate(*ui, "item:beaker", bx, by));
	for (int k = 1; k <= 40; ++k) { // (the hand goes down from the title to the row, a step a frame)
		ui->pointer(x + (cx - x) * static_cast<float>(k) / 40.0f, y + (cy - y) * static_cast<float>(k) / 40.0f, false);
		frames(*ui, 1);
	}
	CHECK_MESSAGE(ui->name_at(cx, cy) == "parts-card:0", "a press on the card's first row is named " << ui->name_at(cx, cy));
	CHECK_MESSAGE(reach::locate(*ui, "parts-card:0", x, y), "the card shut on the way to its row");
	// the press itself, as a person makes it: the row's page opens, and the vessel under the card is not the one taken
	CHECK(ui->compendium_page().empty());
	ui->pointer(cx, cy, true);
	frames(*ui, 6);
	ui->pointer(cx, cy, false);
	frames(*ui, 6);
	CHECK_MESSAGE(!ui->compendium_page().empty(), "a press on the card's row opened no page (went to the vessel behind it?)");
	float ax = 0.0f, ay = 0.0f;
	REQUIRE(reach::locate(*ui, "item:beaker", ax, ay));
	const bool stayed = std::fabs(ax - bx) < 1.0f && std::fabs(ay - by) < 1.0f;
	CHECK_MESSAGE(stayed, "the vessel under the card was taken by the press");
}
