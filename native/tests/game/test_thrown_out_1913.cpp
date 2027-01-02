// Stage 1913 (GAME_SPEC §13.2; docs/TDD_1913_THE_BATH_THROWN_OUT.md): a tutorial's step may ask for a thing thrown out
#include <doctest/doctest.h>

#include "pupil.hpp"

#include <nlohmann/json.hpp>

#include <memory>
#include <string>

namespace {

// a cup of ice and a spare one; the one step: the ice thrown out
struct Hand : lab::Pupil {
	Hand() {
		std::string why;
		std::unique_ptr<lab::Pupil> made = lab::Pupil::open(R"({"format": "chem-bench/2", "grid": [30, 16], "room": {"celsius": 20}, "items": [
			{"id": "ice", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "celsius": 0, "at": [12, 7], "contents": {"ice": {"g": 50, "particles": 500}, "water": {"g": 20}}},
			{"id": "spare", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [20, 7], "contents": {}}]})",
				R"({"format": "chem-tutorial/1", "title": "Out", "steps": [{"title": "The ice out", "text": "Carry the ice to the trash, at the foot of Supplies.",
			"checks": [{"text": "the ice in the trash", "when": {"item": "ice", "place": "trash"}}], "play": [{"drag": ["item:ice", "trash"]}]}]})",
				true, why);
		REQUIRE_MESSAGE(made != nullptr, why);
		ui = std::move(made->ui);
	}
	std::string place(const std::string &id) { return item(id)->place; }
	void carry(const std::string &what, const std::string &to) {
		std::string why;
		(void)drag(what, to, why);
		ui->frame(1.0 / 60.0);
	}
};

} // namespace

TEST_CASE("thrown out: a strict step that asks for a thing in the trash takes it there, and it alone, and nowhere else (Stage 1913)") {
	Hand hand;
	REQUIRE(hand.place("ice") == "bench");
	hand.carry("item:spare", "trash");
	CHECK(hand.place("spare") == "bench"); // (not what the step asks)
	hand.carry("item:ice", "cabinet");
	CHECK(hand.place("ice") == "bench"); // (Storage is not the trash)
	CHECK(hand.ui->tutorial()->view().state == lab::TutorialView::Running);
	hand.carry("item:ice", "trash");
	CHECK(hand.place("ice") == "trash");
	hand.ui->frame(1.0 / 60.0);
	CHECK(hand.ui->tutorial()->view().state == lab::TutorialView::Complete);
}

TEST_CASE("thrown out: the ammine lesson throws its ice bath out once the crystals are grown, so its melting is read by nothing after (Stage 1913)") {
	const nlohmann::json steps = nlohmann::json::parse(pupil::read("data/tutorials/ammine.json")).at("steps");
	size_t out = steps.size();
	for (size_t i = 0; i < steps.size(); ++i) {
		const std::string plays = steps[i].value("play", nlohmann::json::array()).dump();
		if (plays.find(R"(["item:bath","trash"])") != std::string::npos) {
			out = i;
		} else if (i > out) {
			CHECK_MESSAGE(steps[i].dump().find("bath") == std::string::npos, steps[i].at("title").get<std::string>()); // nothing after asks for it
		}
	}
	REQUIRE(out < steps.size());
	CHECK(steps[out].at("checks").dump().find(R"("place":"trash")") != std::string::npos);
}
