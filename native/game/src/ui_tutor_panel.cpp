// The tutorial's texts in the author mode (Stage 237, GAME_SPEC §13.11; §18 D19; docs/TDD_237_TEXT_PANELS.md §3.1):
// "tutorial" on the author's bar shows the bench's tutorial in the readout, in the inspector's place. Its title, each
// step's part, title, text and why, and each check's text are typed in place; a step is moved or taken out (a check
// taken out). Nothing but text and order is edited: a step's gestures and conditions are the recording's. Laid out
// once (tutor_layout), from which it is painted, pressed, typed and located, as the inspector is. "test" verifies the
// bench and its tutorial as chem_tool verify does, on a thread of its own (§3.2).
#include "ui_impl.hpp"

#include "lab/tutorial.hpp"
#include "lab/verify.hpp"

#include <algorithm>
#include <cstdlib>
#include <string_view>

namespace lab {

namespace {

using json = nlohmann::json;
using Widget = Ui::Impl::InspectWidget;

constexpr int ROWS = 8; // the steps listed at once
constexpr float ROW_H = 32;
constexpr size_t TITLE_MOST = 80, TEXT_MOST = 800; // (a title's, a part's and a check's; a text's and a why's)
constexpr size_t TEXT_WRAP = 46, WHY_WRAP = 54; // as the card wraps them (paint_tutorial)

std::vector<std::string> split_name(std::string_view s) {
	std::vector<std::string> out(1);
	for (const char c : s) {
		if (c == ':') {
			out.emplace_back();
		} else {
			out.back() += c;
		}
	}
	return out;
}

// a long text's field: typed onto its end, shown wrapped as the card wraps it
bool long_text(std::string_view field) {
	return field == "tutor:text" || field == "tutor:why";
}

size_t wrap_of(std::string_view field) {
	return field == "tutor:why" ? WHY_WRAP : TEXT_WRAP;
}

} // namespace

auto Ui::Impl::tutor_steps() const -> int {
	return author.tutorial.is_object() && author.tutorial.contains("steps") ? static_cast<int>(author.tutorial.at("steps").size()) : 0;
}

auto Ui::Impl::tutor_layout() const -> std::vector<InspectWidget> {
	std::vector<Widget> out;
	const float x = READOUT.x + 16, w = READOUT.w - 32;
	const auto label = [&](float y, const std::string &s, uint32_t color = DIM, float size = 14) { out.push_back(Widget{ "", Rect{ x, y, w, 0 }, Widget::Text, s, "", false, color, size }); };
	const auto field = [&](const std::string &name, Rect r, const std::string &value, const std::string &empty) {
		out.push_back(Widget{ name, r, Widget::Field, value.empty() ? empty : value, value });
	};
	const auto pressable = [&](const std::string &name, Rect r, const std::string &shown, bool on = false) { out.push_back(Widget{ name, r, Widget::Button, shown, "", on }); };
	float y = READOUT.y + 28;
	label(y, "the tutorial", INK, 20);
	const int steps = tutor_steps();
	if (steps == 0) {
		label(y + 34, "No tutorial yet: \"record a tutorial\" plays the bench and records one.", DIM, 15);
		return out;
	}
	const json &t = author.tutorial;
	field("tutor:title", Rect{ x, y + 16, w, 34 }, t.value("title", ""), "its title");
	y += 70;
	// the steps, a window of ROWS about the chosen one
	const int first = std::clamp(author.first, 0, std::max(0, steps - ROWS));
	if (first > 0) {
		pressable("tutor:page:up", Rect{ x + w - 120, y - 2, 120, 24 }, "earlier steps");
	}
	label(y + 14, std::to_string(steps) + (steps == 1 ? " step" : " steps"));
	y += 28;
	for (int k = first; k < std::min(steps, first + ROWS); ++k) {
		const json &s = t.at("steps").at(static_cast<size_t>(k));
		const std::string shown = std::to_string(k + 1) + ". " + s.value("title", "");
		pressable("tutor:step:" + std::to_string(k), Rect{ x, y, w - 3 * 40, ROW_H - 4 }, shown.size() > 44 ? shown.substr(0, 41) + "..." : shown, k == author.step);
		if (k > 0) {
			pressable("tutor:up:" + std::to_string(k), Rect{ x + w - 3 * 40 + 6, y, 34, ROW_H - 4 }, "^");
		}
		if (k + 1 < steps) {
			pressable("tutor:down:" + std::to_string(k), Rect{ x + w - 2 * 40 + 6, y, 34, ROW_H - 4 }, "v");
		}
		pressable("tutor:out:" + std::to_string(k), Rect{ x + w - 40 + 6, y, 34, ROW_H - 4 }, "x");
		y += ROW_H;
	}
	if (first + ROWS < steps) {
		pressable("tutor:page:down", Rect{ x + w - 120, y, 120, 24 }, "later steps");
	}
	y = READOUT.y + 28 + 70 + 28 + ROWS * ROW_H + 40;
	// the chosen step's fields
	const int k = std::clamp(author.step, 0, steps - 1);
	const json &s = t.at("steps").at(static_cast<size_t>(k));
	label(y, "step " + std::to_string(k + 1) + ": its part, title, text and why, as the card shows them", INK, 15);
	y += 12;
	field("tutor:part", Rect{ x, y, w, 30 }, s.value("part", ""), "its part (a heading; none: the last one's)");
	y += 36;
	field("tutor:step_title", Rect{ x, y, w, 30 }, s.value("title", ""), "its title");
	y += 36;
	for (const char *key : { "text", "why" }) {
		const std::string name = std::string("tutor:") + key, value = s.value(key, "");
		const bool typing = author.inspect.field == name;
		const size_t lines = std::max<size_t>(2, wrapped((typing ? author.inspect.typed : value) + "_", wrap_of(name)).size());
		const float h = static_cast<float>(lines) * 21.0f + 12.0f;
		field(name, Rect{ x, y, w, h }, value, std::string("its ") + key + (std::string(key) == "why" ? " (shown under \"why?\")" : ""));
		y += h + 6;
	}
	const json checks = s.value("checks", json::array());
	label(y + 14, checks.empty() ? "no checks: the step completes once its gestures are made" : "its checks, as the card lists them");
	y += 24;
	for (size_t j = 0; j < checks.size() && y + 30 < READOUT.y + READOUT.h; ++j) {
		field("tutor:check:" + std::to_string(j), Rect{ x, y, w - 40, 28 }, checks.at(j).value("text", ""), "its text");
		pressable("tutor:check_out:" + std::to_string(j), Rect{ x + w - 34, y, 34, 28 }, "x");
		y += 32;
	}
	return out;
}

auto Ui::Impl::tutor_rect(std::string_view what, Rect &r) const -> bool {
	if (!author.on || !author.tutoring || what.substr(0, 6) != "tutor:") {
		return false;
	}
	for (const Widget &w : tutor_layout()) {
		if (!w.name.empty() && w.name == what) {
			r = w.r;
			return true;
		}
	}
	return false;
}

// an edit of the tutorial: opened again against the bench (strict); refused, it stays as it was and why is said. A
// tutorial with no steps left is none.
auto Ui::Impl::tutorial_edit(const std::function<bool(json &tutorial, std::string &why)> &change) -> bool {
	json next = author.tutorial;
	std::string why;
	if (!change(next, why)) {
		message = why;
		return false;
	}
	if (next == author.tutorial) {
		return true;
	}
	if (next.at("steps").empty()) {
		author.tutorial = json();
		author.step = author.first = 0;
		author.changed = true;
		author.leaving = false;
		return true;
	}
	if (!Tutorial::open(next.dump(), lab->view(), why)) {
		message = "not so: " + why;
		return false;
	}
	author.tutorial = std::move(next);
	author.changed = true;
	author.leaving = false;
	return true;
}

auto Ui::Impl::tutor_button(const std::string &name) -> bool {
	const std::vector<std::string> part = split_name(name);
	const int steps = tutor_steps();
	if (part.size() == 3 && part[1] == "page") {
		author.first = std::clamp(author.first + (part[2] == "up" ? -ROWS : ROWS), 0, std::max(0, steps - ROWS));
		return true;
	}
	if (part.size() != 3) {
		return false;
	}
	const int k = std::atoi(part[2].c_str());
	if (part[1] == "step") {
		author.step = k;
		return true;
	}
	if (part[1] == "check_out") {
		const int at = std::clamp(author.step, 0, steps - 1);
		return tutorial_edit([&](json &t, std::string &) {
			json &checks = t.at("steps").at(static_cast<size_t>(at))["checks"];
			if (k >= 0 && k < static_cast<int>(checks.size())) {
				checks.erase(static_cast<size_t>(k));
			}
			return true;
		});
	}
	if (k < 0 || k >= steps) {
		return false;
	}
	if (part[1] == "up" || part[1] == "down") {
		const int other = part[1] == "up" ? k - 1 : k + 1;
		if (other < 0 || other >= steps) {
			return false;
		}
		const bool edited = tutorial_edit([&](json &t, std::string &) {
			std::swap(t.at("steps").at(static_cast<size_t>(k)), t.at("steps").at(static_cast<size_t>(other)));
			return true;
		});
		if (edited) {
			author.step = other; // (the step moved stays chosen)
			author.first = std::clamp(author.first, std::max(0, other - ROWS + 1), other);
		}
		return edited;
	}
	if (part[1] == "out") {
		const bool edited = tutorial_edit([&](json &t, std::string &) {
			t.at("steps").erase(static_cast<size_t>(k));
			return true;
		});
		if (edited) {
			author.step = std::clamp(author.step > k ? author.step - 1 : author.step, 0, std::max(0, tutor_steps() - 1));
			author.first = std::clamp(author.first, 0, std::max(0, tutor_steps() - ROWS));
		}
		return edited;
	}
	return false;
}

// a field's Enter: what was typed, kept
auto Ui::Impl::tutor_commit(const Author::Inspect &was) -> void {
	const std::vector<std::string> part = split_name(was.field);
	const int at = std::clamp(author.step, 0, std::max(0, tutor_steps() - 1));
	tutorial_edit([&](json &t, std::string &why) {
		if (was.field == "tutor:title") {
			if (was.typed.empty()) {
				why = "a tutorial has a title";
				return false;
			}
			t["title"] = was.typed;
			return true;
		}
		json &s = t.at("steps").at(static_cast<size_t>(at));
		if (was.field == "tutor:step_title") {
			if (was.typed.empty()) {
				why = "a step has a title";
				return false;
			}
			s["title"] = was.typed;
		} else if (was.field == "tutor:part" || was.field == "tutor:why") {
			const std::string key = was.field.substr(6);
			if (was.typed.empty()) {
				s.erase(key);
			} else {
				s[key] = was.typed;
			}
		} else if (was.field == "tutor:text") {
			s["text"] = was.typed;
		} else if (part.size() == 3 && part[1] == "check") {
			const size_t j = static_cast<size_t>(std::atoi(part[2].c_str()));
			if (!s.contains("checks") || j >= s.at("checks").size()) {
				return true;
			}
			if (was.typed.empty()) {
				why = "a check has a text: the card lists it";
				return false;
			}
			s.at("checks").at(j)["text"] = was.typed;
		}
		return true;
	});
}

auto Ui::Impl::tutor_press(float x, float y) -> bool {
	if (!author.on || !author.tutoring) {
		return false;
	}
	for (const Widget &w : tutor_layout()) {
		if (w.name.empty() || !w.r.has(x, y)) {
			continue;
		}
		if (w.kind == Widget::Field) {
			// a long text is typed onto its end (a draft edited, not lost); a short one over
			author.inspect = Author::Inspect{ "", w.name, w.value, !long_text(w.name), 0 };
			return true;
		}
		author.inspect = Author::Inspect{};
		tutor_button(w.name);
		return true;
	}
	author.inspect = Author::Inspect{};
	return READOUT.has(x, y); // (the panel's own)
}

auto Ui::Impl::type_tutor(Ui::Key key, uint32_t codepoint) -> bool {
	Author::Inspect &in = author.inspect;
	if (!author.on || !author.tutoring || in.field.rfind("tutor:", 0) != 0) {
		return false;
	}
	if (key == Ui::KeyEscape) {
		in = Author::Inspect{};
		return true;
	}
	if (in.fresh && (key == Ui::KeyBackspace || key == Ui::KeyText)) {
		in.fresh = false;
		in.typed.clear(); // (the first key: what was shown makes way)
		if (key == Ui::KeyBackspace) {
			return true;
		}
	}
	if (key == Ui::KeyBackspace) {
		while (!in.typed.empty() && (static_cast<unsigned char>(in.typed.back()) & 0xC0) == 0x80) {
			in.typed.pop_back();
		}
		if (!in.typed.empty()) {
			in.typed.pop_back();
		}
		return true;
	}
	if (key == Ui::KeyText) {
		if (codepoint < 32 || codepoint == 127 || codepoint > 0x10FFFF || (codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
			return true;
		}
		const std::string typed = in.typed + utf8_text(codepoint);
		if (typed.size() <= (long_text(in.field) ? TEXT_MOST : TITLE_MOST)) {
			in.typed = typed;
		}
		return true;
	}
	if (key != Ui::KeyEnter) {
		return true;
	}
	const Author::Inspect was = in;
	in = Author::Inspect{};
	tutor_commit(was);
	return true;
}

auto Ui::Impl::paint_tutor() -> void {
	outline(READOUT, GRID, 1);
	const Author::Inspect &in = author.inspect;
	for (const Widget &w : tutor_layout()) {
		switch (w.kind) {
		case Widget::Text:
			text(w.r.x, w.r.y, w.label, w.color, w.size);
			break;
		case Widget::Button:
			button(w.r, w.label, w.on, 15);
			break;
		case Widget::Field: {
			const bool typing = in.field == w.name;
			rect_fill(w.r, typing ? rgba(30, 30, 30) : rgba(24, 24, 24));
			outline(w.r, typing ? GUIDE : GRID, typing ? 2.0f : 1.0f);
			const std::string shown = typing ? (in.fresh ? w.value : in.typed) + (in.fresh ? "" : "_") : w.label;
			const uint32_t color = typing || !w.value.empty() ? INK : DIM;
			if (long_text(w.name)) {
				float ly = w.r.y + 22;
				for (const std::string &l : wrapped(shown, wrap_of(w.name))) {
					text(w.r.x + 8, ly, l, color, 16);
					ly += 21;
				}
			} else {
				text(w.r.x + 8, w.r.y + w.r.h / 2 + 6, shown, color, 15);
			}
			break;
		}
		}
	}
}

// ------------------------------------------------------------- test (§3.2)

auto Ui::Impl::test_start() -> void {
	test_stop("");
	testing.shared = std::make_shared<Testing::Shared>();
	testing.file = author.file;
	testing.tutorial = author.tutorial;
	testing.shown = true;
	testing.done = false;
	testing.verdict.clear();
	testing.why.clear();
	author.tutoring = false;
	author.inspect = Author::Inspect{};
	json entry = { { "id", "authored" }, { "title", author.name.empty() ? std::string("your bench") : author.name }, { "bench", "bench.json" } };
	json played = author.tutorial;
	if (played.is_object()) {
		played["bench"] = "bench.json";
		entry["tutorial"] = "tutorial.json";
	}
	const std::string listed = json{ { "format", "chem-experiments/1" }, { "experiments", json::array({ entry }) } }.dump(), bench_text = author.file.dump(),
			  tutorial_text = played.is_object() ? played.dump() : std::string();
	const std::shared_ptr<Testing::Shared> shared = testing.shared;
	testing.run = std::async(std::launch::async, [listed, bench_text, tutorial_text, shared]() -> std::pair<std::vector<Verified>, std::string> {
		VerifyOptions options;
		options.unknowns = true;
		options.stop = &shared->stop;
		options.progress = [shared](const std::string &at) {
			const std::lock_guard<std::mutex> lock(shared->m);
			shared->progress = at;
		};
		std::vector<Verified> out;
		std::string why;
		const auto read = [&](const std::string &path) -> std::optional<std::string> {
			if (path == "bench.json") {
				return bench_text;
			}
			if (path == "tutorial.json" && !tutorial_text.empty()) {
				return tutorial_text;
			}
			return std::nullopt;
		};
		if (!verify(listed, read, { "authored" }, options, out, why)) {
			return { {}, why };
		}
		return { out, std::string() };
	});
	message = played.is_object() ? "testing: strict, at a person's pace and free, then the unknowns ..." : "testing the bench: no tutorial to play";
}

auto Ui::Impl::test_stop(const std::string &why) -> void {
	if (testing.shared && testing.run.valid() && !testing.done) {
		testing.shared->stop = true;
		testing.run.wait(); // (it ends at its next frame)
		testing.run = {};
		testing.verdict.clear();
		testing.why = why;
		testing.done = !why.empty();
	}
}

auto Ui::Impl::test_follow() -> void {
	if (!testing.run.valid() || testing.done) {
		return;
	}
	if (!author.on || author.file != testing.file || author.tutorial != testing.tutorial || rec.on) {
		test_stop(author.on ? "stopped: the file changed" : "stopped: left");
		message = "test: " + testing.why;
		return;
	}
	if (testing.run.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
		return;
	}
	auto [verdict, why] = testing.run.get();
	testing.verdict = std::move(verdict);
	testing.why = std::move(why);
	testing.done = true;
	const bool ok = testing.why.empty() && !testing.verdict.empty() && testing.verdict.front().ok;
	message = ok ? "test: passed" : "test: failed (the readout says where)";
}

auto Ui::Impl::test_rect(std::string_view what, Rect &r) const -> bool {
	if (what == "author:test") {
		r = test_button_rect();
		return author.on;
	}
	if (what == "test:close") {
		r = test_close_rect();
		return author.on && testing.shown && !author.tutoring;
	}
	return false;
}

auto Ui::Impl::paint_test() -> void {
	outline(READOUT, GRID, 1);
	button(test_close_rect(), "close", false, 15);
	const float x = READOUT.x + 16;
	float y = READOUT.y + 34;
	const auto lines = [&](const std::string &s, uint32_t color, float size = 15) {
		for (const std::string &l : wrapped(s, 56)) {
			text(x, y, l, color, size);
			y += size + 6;
		}
	};
	if (!testing.done) {
		text(x, y, "testing ...", INK, 20);
		y += 34;
		std::string at;
		if (testing.shared) {
			const std::lock_guard<std::mutex> lock(testing.shared->m);
			at = testing.shared->progress;
		}
		lines(at.empty() ? "opening the bench and its tutorial" : at, DIM);
		y += 8;
		lines("Strict, at a person's pace and free, then each range at its ends and middle and each alternative, strict: as chem_tool verify plays it. Changing the file stops it.", DIM, 14);
		return;
	}
	if (!testing.why.empty()) {
		text(x, y, "test: not run", BAD, 20);
		y += 34;
		lines(testing.why, INK);
		return;
	}
	const Verified &v = testing.verdict.front();
	text(x, y, v.ok ? "test: passed" : "test: failed", v.ok ? GOOD : BAD, 22);
	y += 36;
	for (const std::string &problem : v.problems) {
		lines(problem, BAD);
	}
	if (v.runs.empty() && v.problems.empty()) {
		lines("The bench opens; there is no tutorial to play.", DIM);
	}
	for (const VerifyRun &r : v.runs) {
		if (y > READOUT.y + READOUT.h - 40) {
			break;
		}
		const std::string what = std::string(verify_mode_name(r.mode)) + (r.point.empty() ? std::string() : ", " + r.point);
		lines(what + (r.ok ? ": passed, " + std::to_string(r.gestures) + " gestures" : ": " + r.why), r.ok ? INK : BAD);
		y += 4;
	}
	for (const std::string &w : v.warnings) {
		lines("warning: " + w, DIM, 14);
	}
}

} // namespace lab
