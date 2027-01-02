// Stage 1861 (GAME_SPEC §13.3 Pasting): text from outside typed into the field being typed in: in each kind of field, at a person's
// pace; as one line of what the field takes; a number whole or not at all; and nowhere but in a field.
#include "lab/a11y.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reference_hand.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <optional>
#include <sstream>
#include <string>

namespace {

using nlohmann::json;

struct Bench : pupil::Pupil {
	Bench() {
		std::string why;
		ui = lab::Ui::open(pupil::read("data/benches/fizz.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		frames(12);
	}
};

// the screen shows a text that begins with TEXT (a field typed into ends in its mark)
bool shows(pupil::Pupil &p, const std::string &text) {
	const lab::DrawList &list = p.ui->draw();
	for (const lab::DrawCommand &c : list.commands) {
		if (c.type == lab::DrawCommand::Text && std::string(list.text.c_str() + c.first).rfind(text, 0) == 0) {
			return true;
		}
	}
	return false;
}

void press(pupil::Pupil &p, const std::string &what) {
	p.click(what);
	p.frames(12);
}

void paste(pupil::Pupil &p, const std::string &text) {
	p.ui->paste(text);
	p.frames(12);
}

void catalogue(pupil::Pupil &p) {
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
	p.frames(12);
}

// the notes' own field: what it holds, by its element's place on the screen
void note_field(pupil::Pupil &p, const std::string &which) {
	press(p, "notebook:write:" + which);
}

std::string keys_of(pupil::Pupil &p) {
	std::istringstream in(p.ui->take_journal());
	std::string out;
	for (std::string line; std::getline(in, line);) {
		const json l = json::parse(line, nullptr, false);
		if (!l.is_discarded() && l.dump().find("\"k\"") != std::string::npos) {
			json kept = l;
			kept.erase("t");
			kept.erase("n");
			out += kept.dump() + "\n";
		}
	}
	return out;
}

} // namespace

TEST_CASE("paste: each kind of field takes the clipboard's text, as one line of its own characters (Stage 1861)") {
	Bench p;
	catalogue(p);

	// the cabinet's search
	press(p, "search:supplies");
	paste(p, "  copper\r\nsul\u00adfate\t");
	CHECK(shows(p, "copper sulfate"));
	p.ui->key(lab::Ui::KeyEscape);
	p.frames(6);

	// the notebook's two: a label, a value; the value just clicked gives way to what is pasted, as to what is typed
	press(p, "notebook");
	note_field(p, "label");
	paste(p, "mass of salt\n");
	CHECK(shows(p, "mass of salt"));
	note_field(p, "value");
	paste(p, "12.5 g");
	CHECK(shows(p, "12.5"));
	CHECK_FALSE(shows(p, "12.5 g"));

	// a calculator's formula, its small figures as a book prints them
	press(p, "notebook:tab:calculator");
	press(p, "notebook:calc:mass");
	press(p, "notebook:calc:field:0");
	paste(p, "Cu\u2082CO\u2083(OH)\u2082");
	CHECK(shows(p, "M = 221.114 g/mol"));
	press(p, "notebook:close");

	// the experiments' search, and the player's name
	press(p, "menu:experiments");
	press(p, "experiments:search");
	paste(p, "rust");
	CHECK(shows(p, "rust"));
	press(p, "menu:settings");
	press(p, "settings:name");
	paste(p, "Ada L\u2019s\n");
	CHECK(shows(p, "Ada L's"));
}

TEST_CASE("paste: at a person's pace the hand goes to a field, pastes, types on and leaves it: what was pasted stands in every frame (Stage 1861)") {
	refbody::Hand hand;
	const auto value = [&](const std::string &field) {
		for (const lab::a11y::Element &e : hand.ui->elements()) {
			if (e.name == field) {
				return e.value;
			}
		}
		return std::string("(no field)");
	};
	// for SECONDS, a frame at a time: the field holds TEXT, and so it is drawn
	const auto stands = [&](const std::string &field, const std::string &text, double seconds) {
		for (int k = 0; k < static_cast<int>(seconds * 60.0); ++k) {
			hand.frame();
			const lab::DrawList &list = hand.ui->draw();
			bool drawn = false;
			for (const lab::DrawCommand &c : list.commands) {
				drawn = drawn || (c.type == lab::DrawCommand::Text && std::string(list.text.c_str() + c.first).rfind(text, 0) == 0);
			}
			REQUIRE_MESSAGE(drawn, field << ", frame " << k << ": \"" << text << "\" is not drawn; it holds \"" << value(field) << "\"");
		}
	};
	float bx = 0.0f, by = 0.0f;
	REQUIRE(hand.seen("booknote:supplies", bx, by)); // (the card stands out while the hand rests on its tab)
	hand.glide(bx, by, 0.4);
	hand.pause(0.5);
	hand.press("search:supplies");
	hand.ui->paste("copper");
	stands("search:supplies", "copper", 0.5);
	hand.type(" s"); // (he types on where the pasted text ends)
	stands("search:supplies", "copper s", 0.5);
	hand.ui->key(lab::Ui::KeyBackspace);
	hand.pause(0.1);
	hand.ui->paste("sulfate\n");
	stands("search:supplies", "copper sulfate", 0.5);
	hand.ui->key(lab::Ui::KeyEscape);
	hand.pause(0.5);
	// the notebook's: a field left by the next one's press keeps what was pasted
	hand.press("notebook");
	hand.press("notebook:write:label");
	hand.ui->paste("mass of salt");
	stands("notebook:write:label", "mass of salt", 0.5);
	hand.press("notebook:write:value");
	hand.ui->paste("12.5 g");
	stands("notebook:write:value", "12.5", 0.5);
	stands("notebook:write:label", "mass of salt", 0.5);
	// the hand gone off both, a second paste with no field changes neither
	hand.press("notebook:close");
	hand.ui->paste("7");
	hand.pause(0.3);
	hand.press("notebook");
	stands("notebook:write:label", "mass of salt", 0.3);
	stands("notebook:write:value", "12.5", 0.3);
}

TEST_CASE("paste: a vessel's own label takes it, to the label's length (Stage 1861)") {
	Bench p;
	lab::TutorialGesture g;
	g.what = "item:jar";
	g.button = lab::TutorialGesture::Right; // (chosen, not carried)
	p.person(g);
	p.frames(12);
	press(p, "relabel:jar");
	paste(p, "the white one from the left shelf");
	const auto held = [&] {
		for (const lab::a11y::Element &e : p.ui->elements()) {
			if (e.name == "relabel:jar") {
				return e.value;
			}
		}
		return std::string("(no field)");
	};
	CHECK(held() == std::string("the white one from the left shelf").substr(0, 24));
}

TEST_CASE("paste: a number goes in whole or not at all (Stage 1861)") {
	Bench p;
	press(p, "notebook");
	struct Case {
		const char *copied;
		const char *in; // nullptr: nothing goes in, and the message says so
	};
	for (const Case &c : { Case{ "25 mL", "25" }, Case{ "\u22123.50\u00b0", "-3.50" }, Case{ "+7", "7" }, Case{ "1.5E+3", "1.5e3" }, Case{ "2e-4 mol", "2e-4" }, Case{ "8 eggs", "8" },
				 Case{ "0.12345678901234567", "0.12345678901234" }, // (16 signs: its last decimals go)
				 Case{ "1,000", nullptr }, Case{ "0,5", nullptr }, Case{ "1.2.3", nullptr }, Case{ "salt", nullptr }, Case{ "-", nullptr },
				 Case{ "12345678901234567", nullptr }, Case{ "1.2345678901234567e-3", nullptr } }) { // (cut, another number)
		CAPTURE(c.copied);
		note_field(p, "value");
		paste(p, "77");
		REQUIRE(shows(p, "77"));
		note_field(p, "value"); // (clicked again: what comes replaces it)
		paste(p, c.copied);
		if (c.in != nullptr) {
			CHECK(shows(p, c.in));
			CHECK_FALSE(shows(p, "77"));
		} else {
			CHECK(shows(p, "77")); // (what the field held stays)
			CHECK(p.ui->message() == "what was copied is no number this field takes");
		}
	}
}

TEST_CASE("paste: with no field to type in nothing is done: its letters are no keys (Stage 1861)") {
	Bench p;
	p.ui->record("test");
	p.frames(3);
	p.ui->take_journal();
	const double speed = p.ui->speed();
	paste(p, "mz==]s"); // (typed: the sound off, asleep, the clock faster)
	CHECK(p.ui->speed() == speed);
	CHECK(p.ui->message() == "click a text field first, then paste");
	CHECK(keys_of(p).empty());
	press(p, "search:supplies");
	paste(p, "\n \t\n");
	CHECK(p.ui->message() == "the clipboard holds no text");
	paste(p, "\u6c34\U0001f9ea"); // (signs the font lacks)
	CHECK(p.ui->message() == "what was copied has no letters this field takes");
	CHECK(keys_of(p).empty());
}

TEST_CASE("paste: a journal keeps it as typing, so a replay types it again (Stage 1861)") {
	const auto typed_by = [](bool pasted) {
		Bench p;
		p.ui->record("test");
		press(p, "search:supplies");
		p.ui->take_journal();
		if (pasted) {
			p.ui->paste("zinc oxide");
		} else {
			for (const char c : std::string("zinc oxide")) {
				p.ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
			}
		}
		return keys_of(p);
	};
	const std::string by_paste = typed_by(true);
	CHECK(!by_paste.empty());
	CHECK(by_paste == typed_by(false));
}
