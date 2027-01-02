// The open puzzle's name under the pointer (Stage 1859, GAME_SPEC §13.7; the user, 2026-12-31: "when the player hovers over the puzzle
// name, the puzzle index and name title grows larger, and the section name appears above, smaller"). A hand glides there in half a
// second, rests and leaves: the name grows and shrinks a little a frame, its section's stands over it while it is pointed at, and
// the checklist under it never moves.
#include "lab/lab.hpp"
#include "lab/text_metrics.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <string>

namespace {

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

std::unique_ptr<lab::Ui> screen() {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, data_file), why);
	ui->frame(1.0 / 60.0);
	return ui;
}

void open(lab::Ui &ui, const std::string &id) {
	std::string why;
	REQUIRE_MESSAGE(ui.choose(id, why), why);
	ui.pointer(960.0f, 900.0f, false);
	for (int f = 0; f < 30; ++f) {
		ui.frame(1.0 / 60.0);
	}
}

struct Drawn {
	float x, y, size, share, right;
};

// a text as it is drawn now, the last of its words
std::optional<Drawn> drawn(lab::Ui &ui, const std::string &words) {
	const lab::DrawList &d = ui.draw();
	std::optional<Drawn> out;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && c.y < 140.0f && std::string(d.text.c_str() + c.first) == words) {
			out = Drawn{ c.x, c.y, c.h, static_cast<float>(c.color & 0xffu) / 255.0f, c.x + static_cast<float>(lab::typeset::width(words, c.h, lab::typeset::Face::Bold)) };
		}
	}
	return out;
}

std::optional<lab::a11y::Element> element(lab::Ui &ui, const std::string &start) {
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name.rfind(start, 0) == 0) {
			return e;
		}
	}
	return std::nullopt;
}

std::string section_title(lab::Ui &ui, const std::string &id) {
	for (const lab::SectionView &s : ui.sections()) {
		if (s.id == id) {
			return s.title;
		}
	}
	return {};
}

} // namespace

TEST_CASE("puzzle name: pointed at, it grows and its section's name stands over it, smaller; left, both go back, a little a frame (Stage 1859)") {
	std::unique_ptr<lab::Ui> ui = screen();
	open(*ui, "carry_safely");
	const lab::PuzzleView p = ui->puzzle_list().front();
	REQUIRE(p.id == "carry_safely");
	const std::string section = section_title(*ui, p.section);
	REQUIRE_FALSE(section.empty());

	const std::optional<Drawn> rest = drawn(*ui, p.title);
	REQUIRE(rest);
	CHECK_FALSE(drawn(*ui, section)); // at rest the name alone
	const std::optional<lab::a11y::Element> row = element(*ui, "goals:"), name = element(*ui, "puzzle:name");
	REQUIRE(row);
	REQUIRE(name);
	CHECK(name->label == p.title); // read by a reader as it is, and its section
	CHECK(name->value.find(section) != std::string::npos);

	const float x = name->x + name->w / 2, y = name->y + name->h / 2;
	float size = rest->size, share = 0.0f;
	const auto frame = [&](float px, float py) {
		ui->pointer(px, py, false);
		ui->frame(1.0 / 60.0);
		const std::optional<Drawn> n = drawn(*ui, p.title), s = drawn(*ui, section);
		REQUIRE(n);
		CHECK_MESSAGE(std::abs(n->size - size) <= 1.2f, size << " to " << n->size); // (8 px over 0.2 s, its steepest half as fast again)
		const float now = s ? s->share : 0.0f;
		CHECK_MESSAGE(std::abs(now - share) <= 0.14f, share << " to " << now);
		CHECK(n->y == doctest::Approx(rest->y)); // its foot stays
		CHECK(n->x == doctest::Approx(rest->x));
		if (s) {
			CHECK(s->size < n->size);
			CHECK(s->y < n->y - 0.72f * n->size); // over the name's capitals
		}
		size = n->size;
		share = now;
	};
	for (int f = 1; f <= 30; ++f) { // half a second there
		const float t = static_cast<float>(f) / 30.0f;
		frame(960.0f + (x - 960.0f) * t, 900.0f + (y - 900.0f) * t);
	}
	for (int f = 0; f < 30; ++f) { // rested on
		frame(x, y);
	}
	CHECK(size >= 1.4f * rest->size);
	CHECK(share == doctest::Approx(1.0f));
	const std::optional<lab::a11y::Element> row_now = element(*ui, "goals:");
	REQUIRE(row_now);
	CHECK(row_now->y == doctest::Approx(row->y)); // the checklist stays
	CHECK(row_now->x == doctest::Approx(row->x));
	for (int f = 0; f < 60; ++f) { // a hand that trembles two pixels: it stands
		frame(x + (f % 2 == 0 ? 2.0f : -2.0f), y);
	}
	CHECK(size >= 1.4f * rest->size);
	for (int f = 1; f <= 30; ++f) { // and away
		const float t = static_cast<float>(f) / 30.0f;
		frame(x + (960.0f - x) * t, y + (900.0f - y) * t);
	}
	CHECK(size == doctest::Approx(rest->size));
	CHECK_FALSE(drawn(*ui, section));
}

TEST_CASE("puzzle name: of every puzzle, pointed at, it is drawn grown with its section over it, on the screen and clear of every button (Stage 1859)") {
	std::unique_ptr<lab::Ui> ui = screen();
	int seen = 0;
	for (const lab::PuzzleView &p : ui->puzzle_list()) {
		std::string why;
		REQUIRE_MESSAGE(ui->choose(p.id, why), p.id << ": " << why);
		ui->pointer(960.0f, 900.0f, false);
		ui->frame(1.0 / 60.0);
		ui->frame(1.0 / 60.0);
		const std::optional<lab::a11y::Element> name = element(*ui, "puzzle:name");
		REQUIRE_MESSAGE(name, p.id);
		ui->pointer(name->x + name->w / 2.0f, name->y + name->h / 2.0f, false);
		for (int f = 0; f < 15; ++f) { // (a quarter of a second: 0.2 s of growing)
			ui->frame(1.0 / 60.0);
		}
		const std::optional<Drawn> title = drawn(*ui, p.title), over = drawn(*ui, section_title(*ui, p.section));
		REQUIRE_MESSAGE(title, p.title);
		REQUIRE_MESSAGE(over, p.title);
		CHECK_MESSAGE(title->size == doctest::Approx(25.0f), p.title);
		CHECK_MESSAGE(over->y < title->y, p.title);
		const float right = std::max(title->right, over->right) + 8.0f, top = over->y - over->size, foot = title->y + 4.0f;
		CHECK_MESSAGE(right < 1920.0f, p.title);
		CHECK_MESSAGE(top >= 0.0f, p.title);
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.actions.empty() || e.name == "puzzle:name" || e.name.rfind("goal:", 0) == 0 || e.name == "square:") {
				continue; // (what is pressed; "square:" is the whole bench's grid, under everything)
			}
			const bool over_it = e.x < right && e.x + e.w > title->x && e.y < foot && e.y + e.h > top;
			CHECK_MESSAGE(!over_it, "\"" << p.title << "\", grown, lies on " << e.name);
		}
		++seen;
	}
	CHECK(seen == static_cast<int>(ui->puzzle_list().size()));
	CHECK(seen > 50);
}

TEST_CASE("puzzle name: a puzzle shows it, and an experiment opened after it shows none (Stage 1859)") {
	std::unique_ptr<lab::Ui> ui = screen();
	open(*ui, "pour_apart");
	CHECK(element(*ui, "puzzle:name"));
	open(*ui, "fizz");
	CHECK_FALSE(element(*ui, "puzzle:name"));
}
