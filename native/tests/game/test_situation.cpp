// Stage 1870 (GAME_SPEC §13.9 "A report"): the situation given to the host at the player's ask, by the key or the clock's menu, at any
// time; what was given opens as it was; asking changes nothing of the lab and is in no journal.
#include "lab/text_metrics.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reference_hand.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <string>

using nlohmann::json;

TEST_CASE("situation: F5 gives the lab and the screen's work once, paused or with a hand full, and the lab goes on as it was (Stage 1870)") {
	refbody::Hand hand;
	hand.ui->record("test");
	hand.pause(0.2);
	CHECK(hand.ui->take_report().empty()); // (not asked)
	const auto asked = [&](const char *when) {
		CAPTURE(when);
		const std::string digest = hand.ui->lab().digest();
		hand.ui->take_journal();
		hand.ui->key(lab::Ui::KeyReport);
		const std::string got = hand.ui->take_report();
		CHECK(hand.ui->take_report().empty());
		CHECK(hand.ui->take_journal().empty());
		CHECK(hand.ui->lab().digest() == digest);
		const json r = json::parse(got, nullptr, false);
		REQUIRE(!r.is_discarded());
		CHECK(r.at("format") == "chem-resume/1");
		// opened in another screen: the lab as it was
		std::string why;
		auto other = lab::Ui::open(pupil::read("data/benches/fizz.json"), why);
		REQUIRE_MESSAGE(other != nullptr, why);
		REQUIRE_MESSAGE(other->resume(got, why), why);
		CHECK(other->lab().digest() == digest);
	};
	asked("running");
	hand.press("pause");
	asked("paused");
	hand.press("item:jar"); // (in hand)
	asked("a hand full");
}

TEST_CASE("situation: at a person's pace the clock's menu has a line for it, and the corner says where it went or why not (Stage 1870)") {
	refbody::Hand hand;
	hand.press("situation");
	CHECK_FALSE(hand.ui->take_report().empty());
	const auto said = [&](const std::string &text) {
		const lab::DrawList &list = hand.ui->draw();
		for (const lab::DrawCommand &c : list.commands) {
			if (c.type == lab::DrawCommand::Text && std::string(list.text.c_str() + c.first).find(text) != std::string::npos) {
				return true;
			}
		}
		return false;
	};
	hand.ui->report_written("/Users/someone/Library/Application Support/Chem Game v2/reports/2027-01-02_10-20-30.123", "");
	hand.pause(0.1);
	CHECK(said("situation saved: "));
	CHECK(said("2027-01-02_10-20-30.123"));
	// whole on the screen, however long the folder's path (the first picture of it ran off the right edge)
	for (const char *folder : { "/Users/someone/Library/Application Support/Chem Game v2/reports/2027-01-02_10-20-30.123",
				 "/home/WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW/2027-01-02_10-20-30.123", "/r/2027-01-02_10-20-30.123" }) {
		CAPTURE(folder);
		hand.ui->report_written(folder, "");
		hand.pause(0.1);
		const lab::DrawList &list = hand.ui->draw();
		int seen = 0;
		for (const lab::DrawCommand &c : list.commands) {
			const std::string line = c.type == lab::DrawCommand::Text ? list.text.c_str() + c.first : "";
			if (line.starts_with("situation saved: ")) {
				++seen;
				CHECK(line.ends_with("2027-01-02_10-20-30.123"));
				CHECK(c.x + lab::typeset::width(line, c.h, lab::typeset::Face::Regular) <= 1906.0f);
			}
		}
		CHECK(seen == 1);
	}
	hand.pause(8.5);
	CHECK_FALSE(said("situation saved: "));
	hand.ui->report_written("", "the disk is full");
	hand.pause(0.1);
	CHECK(said("situation not saved: the disk is full"));
}
