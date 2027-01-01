// The tutorial's texts in the author mode (Stage 237, GAME_SPEC §13.11; §18 D19; docs/TDD_237_TEXT_PANELS.md §3.1):
// "tutorial" on the author's bar shows the bench's tutorial in the readout, in the inspector's place. Its title, each
// step's part, title, text and why, and each check's text are typed in place; a step is moved or taken out (a check
// taken out). Nothing but text and order is edited: a step's gestures and conditions are the recording's. Laid out
// once (tutor_layout), from which it is painted, pressed, typed and located, as the inspector is. "test" verifies the
// bench and its tutorial as chem_tool verify does, on a thread of its own (§3.2).
#include "ui_impl.hpp"

#include "lab/notebook.hpp"
#include "lab/quantity_pick.hpp"
#include "lab/tables.hpp"
#include "lab/tutorial.hpp"
#include "lab/verify.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string_view>
#include <tuple>

namespace lab {

namespace {

using json = nlohmann::json;
using Widget = Ui::Impl::InspectWidget;

constexpr int ROWS = 8; // the steps listed at once
constexpr int LIST_ROWS = 5; // (Stage 240) the report's questions and the results' lines listed at once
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
	return field == "tutor:text" || field == "tutor:why" || field == "tutor:q_truth" || field == "tutor:q_why";
}

// (Stage 240) a field typed onto its end (a long text's; a choice's truth, a quantity picked into it), not over
bool appended(std::string_view field) {
	return long_text(field) || field.rfind("tutor:c_truth:", 0) == 0;
}

size_t wrap_of(std::string_view field) {
	return field == "tutor:text" ? TEXT_WRAP : WHY_WRAP;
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
	// a long text's field, as tall as its text wrapped (what is being typed, while it is)
	const auto long_field = [&](const std::string &name, float &y, float fw, const std::string &value, const std::string &empty) {
		const bool typing = author.inspect.field == name;
		const size_t lines = std::max<size_t>(2, wrapped((typing ? author.inspect.typed : value) + "_", wrap_of(name)).size());
		const float h = static_cast<float>(lines) * 21.0f + 12.0f;
		field(name, Rect{ x, y, fw, h }, value, empty);
		y += h + 6;
	};
	// a list's rows, each pressed to choose it, moved up or down, or taken out
	const auto rows = [&](float y, int count, int first, int most, int chosen, const std::string &row, const std::string &up, const std::string &down, const std::string &gone,
					  const std::function<std::string(int)> &title) {
		for (int k = first; k < std::min(count, first + most); ++k) {
			const std::string shown = std::to_string(k + 1) + ". " + title(k);
			pressable(row + std::to_string(k), Rect{ x, y, w - 3 * 40, ROW_H - 4 }, shown.size() > 44 ? typeset::start_of(shown, 41) + "..." : shown, k == chosen);
			if (k > 0) {
				pressable(up + std::to_string(k), Rect{ x + w - 3 * 40 + 6, y, 34, ROW_H - 4 }, "^");
			}
			if (k + 1 < count) {
				pressable(down + std::to_string(k), Rect{ x + w - 2 * 40 + 6, y, 34, ROW_H - 4 }, "v");
			}
			pressable(gone + std::to_string(k), Rect{ x + w - 40 + 6, y, 34, ROW_H - 4 }, "x");
			y += ROW_H;
		}
	};
	float y = READOUT.y + 28;
	label(y, "the tutorial", INK, 20);
	const int steps = tutor_steps();
	if (steps == 0) {
		label(y + 34, "No tutorial yet: \"record a tutorial\" plays the bench and records one.", DIM, 15);
		return out;
	}
	const json &t = author.tutorial;
	field("tutor:title", Rect{ x, y + 16, w, 34 }, t.value("title", ""), "its title");
	y += 62;
	// (Stage 240) its tabs
	for (const char *tab : { "steps", "report", "results" }) {
		const size_t i = static_cast<size_t>(std::string_view(tab) == "steps" ? 0 : std::string_view(tab) == "report" ? 1 : 2);
		pressable(std::string("tutor:tab:") + tab, Rect{ x + static_cast<float>(i) * 124.0f, y, 116, 28 }, tab, author.tab == tab);
	}
	y += 44;
	const float body = y;
	if (author.tab == "report" || author.tab == "results") {
		const bool report = author.tab == "report";
		const json entries = t.value(report ? "report" : "results", json::array());
		const int n = static_cast<int>(entries.size()), chosen = std::clamp(report ? author.question : author.line, 0, std::max(0, n - 1));
		if (report) {
			label(y + 14, n == 0 ? "no questions: the report asks nothing" : std::to_string(n) + (n == 1 ? " question" : " questions") + ", asked at the end");
			pressable("tutor:q_new:number", Rect{ x + w - 236, y - 2, 112, 26 }, "+ a number");
			pressable("tutor:q_new:choice", Rect{ x + w - 118, y - 2, 118, 26 }, "+ a choice");
		} else {
			label(y + 14, n == 0 ? "no results: nothing is shown at the end" : std::to_string(n) + (n == 1 ? " line" : " lines") + " of results, shown at the end");
			pressable("tutor:l_new", Rect{ x + w - 118, y - 2, 118, 26 }, "+ a line");
		}
		y += 30;
		const int first = std::clamp(chosen - 2, 0, std::max(0, n - LIST_ROWS));
		rows(y, n, first, LIST_ROWS, chosen, report ? "tutor:q:" : "tutor:l:", report ? "tutor:q_up:" : "tutor:l_up:", report ? "tutor:q_down:" : "tutor:l_down:",
				report ? "tutor:q_out:" : "tutor:l_out:", [&](int k) { return entries.at(static_cast<size_t>(k)).value("label", std::string()); });
		y = body + 30 + LIST_ROWS * ROW_H + 16;
		if (!author.picking.target.empty()) {
			// the quantity picker (§3.3): a step at a time, each a set of buttons
			const Author::Picking &p = author.picking;
			const LabView now = lab->view();
			std::string path = "pick a quantity";
			for (const std::string *s : { &p.item, &p.kind, &p.what }) {
				path += s->empty() ? "" : " > " + *s;
			}
			label(y + 14, path, INK, 15);
			if (!p.item.empty()) {
				pressable("tutor:pick:back", Rect{ x + w - 196, y - 2, 90, 26 }, "back");
			}
			pressable("tutor:pick:close", Rect{ x + w - 100, y - 2, 100, 26 }, "close");
			y += 32;
			std::vector<std::pair<std::string, std::string>> choices; // (its name, as shown)
			int columns = 2;
			if (p.item.empty()) {
				label(y + 12, "its item (or a supply, by the name its first copy takes)");
				for (const std::string &i : pick_items(now)) {
					choices.emplace_back("tutor:pick:item:" + i, i);
				}
				columns = 3;
			} else if (p.kind.empty()) {
				label(y + 12, "what of it: a material it holds, the vessel's own quantities, or another");
				for (const std::string &k : pick_kinds(now, p.item)) {
					choices.emplace_back("tutor:pick:kind:" + k, k);
				}
			} else if (p.what.empty()) {
				const bool material = p.kind == "material";
				label(y + 12, material ? "the species: what it holds, or one the search finds (a product not there yet)" : "the quantity");
				y += 20;
				if (material) {
					field("tutor:pick_search", Rect{ x, y, w, 30 }, p.search, "search the table: a name or a formula");
					y += 36;
				}
				for (const std::string &q : pick_whats(now, p.item, p.kind, table_of(now.table), p.search)) {
					choices.emplace_back("tutor:pick:what:" + q, q);
				}
				y -= 20;
			} else {
				label(y + 12, "its measure (" + p.what + ")");
				for (const std::string &m : pick_measures(now, p.item, p.kind, p.what, table_of(now.table))) {
					choices.emplace_back("tutor:pick:measure:" + m, m);
				}
			}
			y += 24;
			const float cw = (w - static_cast<float>(columns - 1) * 6.0f) / static_cast<float>(columns);
			for (size_t i = 0; i < choices.size(); ++i) {
				const float cy = y + static_cast<float>(i / static_cast<size_t>(columns)) * 32.0f;
				if (cy + 28 > READOUT.y + READOUT.h) {
					break;
				}
				const std::string &shown = choices[i].second;
				pressable(choices[i].first, Rect{ x + static_cast<float>(i % static_cast<size_t>(columns)) * (cw + 6), cy, cw, 28 }, shown.size() > 26 ? typeset::start_of(shown, 23) + "..." : shown);
			}
			return out;
		}
		if (n == 0) {
			return out;
		}
		const json &it = entries.at(static_cast<size_t>(chosen));
		if (!report) {
			// a results line (§3.4): its label, its quantity, the figures shown
			label(y, "line " + std::to_string(chosen + 1) + ": its label, its quantity and the figures shown", INK, 15);
			y += 12;
			field("tutor:l_label", Rect{ x, y, w, 30 }, it.value("label", ""), "its label");
			y += 44;
			const bool quantity = it.contains("quantity");
			const json q = quantity ? it.at("quantity") : json::object();
			const std::string name = quantity ? pick_name(q.value("item", ""), q.value("what", ""), q.value("measure", "")) : it.value("item", "") + "." + it.value("species", "");
			label(y, "its quantity");
			pressable("tutor:l_pick", Rect{ x + 110, y - 18, w - 110, 28 }, name);
			y += 28;
			label(y, "shown");
			const std::vector<const char *> figures = quantity ? std::vector<const char *>{ "start", "least", "most", "now" } : std::vector<const char *>{ "g", "purity", "gas_share", "crystals" };
			const json show = it.value("show", quantity ? json::array({ "now" }) : json::array({ "g" }));
			for (size_t i = 0; i < figures.size(); ++i) {
				const bool on = std::find(show.begin(), show.end(), figures[i]) != show.end();
				pressable(std::string("tutor:l_show:") + figures[i], Rect{ x + 110 + static_cast<float>(i) * 94.0f, y - 18, 88, 28 }, figures[i], on);
			}
			return out;
		}
		// a question (§3.2)
		const bool choice = it.contains("choices");
		label(y, "question " + std::to_string(chosen + 1) + (choice ? ": a choice" : ": a number"), INK, 15);
		y += 12;
		field("tutor:q_label", Rect{ x, y, w, 30 }, it.value("label", ""), "what is asked");
		y += 36;
		const std::string warned = "the report's \"" + it.value("label", "") + "\"";
		if (!choice) {
			const float third = (w - 12) / 3;
			field("tutor:q_unit", Rect{ x, y, third, 30 }, it.value("unit", ""), "its unit");
			const double tolerance = it.value("tolerance", 0.0);
			char tol[48];
			std::snprintf(tol, sizeof tol, "%g", tolerance);
			field("tutor:q_tolerance", Rect{ x + third + 6, y, third, 30 }, tol, "its tolerance");
			pressable("tutor:q_relative", Rect{ x + 2 * (third + 6), y, third, 30 }, it.value("relative", false) ? "a share of it" : "absolute");
			y += 50;
			label(y, "its truth: an expression of the bench's quantities");
			pressable("tutor:q_pick", Rect{ x + w - 150, y - 20, 150, 26 }, "pick a quantity");
			y += 12;
			long_field("tutor:q_truth", y, w, it.value("truth", ""), "its truth");
			label(y + 10, tutor_value(it.value("truth", ""), it.value("unit", "")), testing.end_view ? INK : DIM);
			y += 22;
		} else {
			pressable("tutor:q_single", Rect{ x, y, 200, 28 }, it.value("single", false) ? "one choice only" : "any that hold");
			pressable("tutor:c_new", Rect{ x + w - 118, y, 118, 28 }, "+ a choice");
			y += 40;
			const json choices = it.at("choices");
			for (size_t j = 0; j < choices.size() && y + 50 < READOUT.y + READOUT.h; ++j) {
				const std::string J = std::to_string(j);
				field("tutor:c_label:" + J, Rect{ x, y, 150, 28 }, choices.at(j).value("label", ""), "its label");
				field("tutor:c_truth:" + J, Rect{ x + 156, y, w - 156 - 104, 28 }, choices.at(j).value("truth", ""), "holds above 0");
				pressable("tutor:c_pick:" + J, Rect{ x + w - 98, y, 58, 28 }, "pick");
				pressable("tutor:c_out:" + J, Rect{ x + w - 34, y, 34, 28 }, "x");
				y += 32;
				double v = 0.0;
				std::string no;
				const std::string truth = choices.at(j).value("truth", "");
				const std::string at = !testing.end_view ? "test to see whether it holds at the run's end"
						: evaluate(truth, *testing.end_view, v, no) ? (v > 0.0 ? "holds at the last test's end" : "does not hold at the last test's end")
																	: "at the last test's end: " + no;
				label(y + 8, at, testing.end_view ? INK : DIM, 13);
				y += 16;
			}
		}
		for (const Verified &v : testing.verdict) {
			for (const std::string &warning : v.warnings) {
				if (warning.rfind(warned, 0) == 0) {
					label(y + 12, "warning: " + warning.substr(warned.size() + 2), WARN, 13);
					y += 18;
				}
			}
		}
		y += 8;
		if (!choice) {
			pressable("tutor:q_predict", Rect{ x, y, w, 28 }, it.value("predict", false) ? "asked as a prediction before the run, too" : "asked at the end only");
			y += 36;
		}
		label(y + 10, "why the measured and the truth may differ (shown with the verdict)");
		y += 18;
		long_field("tutor:q_why", y, w, it.value("why", ""), "its why");
		return out;
	}
	// the steps, a window of ROWS about the chosen one
	const int first = std::clamp(author.first, 0, std::max(0, steps - ROWS));
	if (first > 0) {
		pressable("tutor:page:up", Rect{ x + w - 120, y - 2, 120, 24 }, "earlier steps");
	}
	label(y + 14, std::to_string(steps) + (steps == 1 ? " step" : " steps"));
	y += 28;
	rows(y, steps, first, ROWS, author.step, "tutor:step:", "tutor:up:", "tutor:down:", "tutor:out:",
			[&](int k) { return t.at("steps").at(static_cast<size_t>(k)).value("title", std::string()); });
	y += static_cast<float>(std::min(steps, first + ROWS) - first) * ROW_H;
	if (first + ROWS < steps) {
		pressable("tutor:page:down", Rect{ x + w - 120, y, 120, 24 }, "later steps");
	}
	y = body + 28 + ROWS * ROW_H + 40;
	// the chosen step's fields
	const int k = std::clamp(author.step, 0, steps - 1);
	const json &s = t.at("steps").at(static_cast<size_t>(k));
	label(y, "step " + std::to_string(k + 1) + ": its part, title, text and why, as the card shows them", INK, 15);
	y += 12;
	field("tutor:part", Rect{ x, y, w, 30 }, s.value("part", ""), "its part (a heading; none: the last one's)");
	y += 36;
	field("tutor:step_title", Rect{ x, y, w, 30 }, s.value("title", ""), "its title");
	y += 36;
	long_field("tutor:text", y, w, s.value("text", ""), "its text");
	long_field("tutor:why", y, w, s.value("why", ""), "its why (shown under \"why?\")");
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
	if (part.size() < 2) {
		return false;
	}
	const std::string &what = part[1];
	const int k = part.size() >= 3 ? std::atoi(part[2].c_str()) : 0;
	// (Stage 240) the tabs, the picker
	if (what == "tab" && part.size() == 3) {
		author.tab = part[2];
		author.picking = Author::Picking{};
		return true;
	}
	if (what == "pick" && part.size() >= 3) {
		Author::Picking &p = author.picking;
		const std::string value = part.size() >= 4 ? name.substr(name.find(':', 11) + 1) : std::string();
		if (part[2] == "close") {
			p = Author::Picking{};
		} else if (part[2] == "back") {
			(!p.what.empty() ? p.what : !p.kind.empty() ? p.kind : p.item).clear();
		} else if (part[2] == "item") {
			p.item = value;
		} else if (part[2] == "kind") {
			p.kind = value;
		} else if (part[2] == "what") {
			p.what = value;
			if (p.kind != "material") {
				tutor_pick(p.item, p.what, "");
			}
		} else if (part[2] == "measure") {
			tutor_pick(p.item, p.what, value);
		}
		return true;
	}
	// a list's own: the report's questions ("q"), the results' lines ("l"), each moved or taken out
	const auto list_edit = [&](const char *key, int &chosen, const std::string &op) -> bool {
		const int n = author.tutorial.contains(key) ? static_cast<int>(author.tutorial.at(key).size()) : 0;
		if (k < 0 || k >= n) {
			return false;
		}
		if (op == "") {
			chosen = k;
			author.picking = Author::Picking{};
			return true;
		}
		const int other = op == "up" ? k - 1 : k + 1;
		if (op != "out" && (other < 0 || other >= n)) {
			return false;
		}
		const bool edited = tutorial_edit([&](json &t, std::string &) {
			json &list = t.at(key);
			if (op == "out") {
				list.erase(static_cast<size_t>(k));
				if (list.empty()) {
					t.erase(key);
				}
			} else {
				std::swap(list.at(static_cast<size_t>(k)), list.at(static_cast<size_t>(other)));
			}
			return true;
		});
		if (edited) {
			chosen = op == "out" ? std::max(0, chosen > k ? chosen - 1 : std::min(chosen, n - 2)) : other;
			author.picking = Author::Picking{};
		}
		return edited;
	};
	for (const auto &[prefix, key, chosen] : { std::tuple<const char *, const char *, int *>{ "q", "report", &author.question }, { "l", "results", &author.line } }) {
		const std::string p(prefix);
		if (part.size() == 3 && (what == p || what == p + "_up" || what == p + "_down" || what == p + "_out")) {
			return list_edit(key, *chosen, what == p ? "" : what.substr(p.size() + 1));
		}
	}
	const int q = author.question;
	const auto question = [&](const std::function<void(json &)> &change) {
		return tutorial_edit([&](json &t, std::string &) {
			if (!t.contains("report") || q < 0 || q >= static_cast<int>(t.at("report").size())) {
				return true;
			}
			change(t.at("report").at(static_cast<size_t>(q)));
			return true;
		});
	};
	if (what == "q_new" && part.size() == 3) {
		const json made = part[2] == "choice" ? json{ { "label", "a new question" }, { "choices", json::array({ json{ { "label", "yes" }, { "truth", "0" } }, json{ { "label", "no" }, { "truth", "0" } } }) }, { "single", true } }
											  : json{ { "label", "a new question" }, { "unit", "" }, { "truth", "0" }, { "tolerance", 1 } };
		const bool edited = tutorial_edit([&](json &t, std::string &) {
			t["report"].push_back(made);
			return true;
		});
		if (edited) {
			author.question = static_cast<int>(author.tutorial.at("report").size()) - 1;
		}
		return edited;
	}
	if (what == "q_relative" || what == "q_predict" || what == "q_single") {
		const std::string key = what.substr(2);
		return question([&](json &r) {
			if (r.value(key, false)) {
				r.erase(key);
			} else {
				r[key] = true;
			}
		});
	}
	if (what == "q_pick") {
		author.picking = Author::Picking{ "truth", "", "", "", "" };
		return true;
	}
	if (what == "c_pick" && part.size() == 3) {
		author.picking = Author::Picking{ "choice:" + part[2], "", "", "", "" };
		return true;
	}
	if (what == "c_new") {
		return question([&](json &r) {
			if (r.contains("choices")) {
				r["choices"].push_back(json{ { "label", "choice " + std::to_string(r["choices"].size() + 1) }, { "truth", "0" } });
			}
		});
	}
	if (what == "c_out" && part.size() == 3) {
		return question([&](json &r) {
			if (r.contains("choices") && k >= 0 && k < static_cast<int>(r["choices"].size())) {
				r["choices"].erase(static_cast<size_t>(k)); // (fewer than two: refused as the tutorial opens)
			}
		});
	}
	if (what == "l_new") {
		author.picking = Author::Picking{ "line:new", "", "", "", "" };
		return true;
	}
	if (what == "l_pick") {
		author.picking = Author::Picking{ "line", "", "", "", "" };
		return true;
	}
	if (what == "l_show" && part.size() == 3) {
		const int l = author.line;
		return tutorial_edit([&](json &t, std::string &) {
			if (!t.contains("results") || l < 0 || l >= static_cast<int>(t.at("results").size())) {
				return true;
			}
			json &line = t.at("results").at(static_cast<size_t>(l));
			json show = line.value("show", line.contains("quantity") ? json::array({ "now" }) : json::array({ "g" }));
			const auto at = std::find(show.begin(), show.end(), part[2]);
			if (at != show.end()) {
				show.erase(at);
			} else {
				show.push_back(part[2]);
			}
			line["show"] = show;
			return true;
		});
	}
	// (Stage 237) the steps
	if (part.size() == 3 && what == "page") {
		author.first = std::clamp(author.first + (part[2] == "up" ? -ROWS : ROWS), 0, std::max(0, steps - ROWS));
		return true;
	}
	if (part.size() != 3) {
		return false;
	}
	if (what == "step") {
		author.step = k;
		return true;
	}
	if (what == "check_out") {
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
	if (what == "up" || what == "down") {
		const int other = what == "up" ? k - 1 : k + 1;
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
	if (what == "out") {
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

// (Stage 240) the picker's name put where it was opened for: a truth (in place of "" or "0"; after an operator or a
// bracket typed last; otherwise added to it), a choice's truth, a results line's quantity, or a new results line
auto Ui::Impl::tutor_pick(const std::string &item, const std::string &what, const std::string &measure) -> void {
	const std::string name = pick_name(item, what, measure), target = author.picking.target;
	const auto into = [&](const std::string &was) -> std::string {
		std::string trimmed = was;
		while (!trimmed.empty() && trimmed.back() == ' ') {
			trimmed.pop_back();
		}
		if (trimmed.empty() || trimmed == "0") {
			return name;
		}
		const char last = trimmed.back();
		return trimmed + (last == '+' || last == '-' || last == '*' || last == '/' || last == '(' || last == '^' ? " " : " + ") + name;
	};
	const int q = author.question, l = author.line;
	const bool edited = tutorial_edit([&](json &t, std::string &why) {
		if (target == "line:new") {
			json quantity{ { "item", item }, { "what", what } };
			if (!measure.empty()) {
				quantity["measure"] = measure;
			}
			t["results"].push_back(json{ { "label", name }, { "quantity", quantity }, { "show", json::array({ "now" }) } });
			return true;
		}
		if (target == "line") {
			if (!t.contains("results") || l < 0 || l >= static_cast<int>(t.at("results").size())) {
				return true;
			}
			json &line = t.at("results").at(static_cast<size_t>(l));
			json quantity{ { "item", item }, { "what", what } };
			if (!measure.empty()) {
				quantity["measure"] = measure;
			}
			if (!line.contains("quantity")) { // (an item's species, its figures, made a quantity's)
				line.erase("item");
				line.erase("species");
				line["show"] = json::array({ "now" });
			}
			line["quantity"] = quantity;
			return true;
		}
		if (!t.contains("report") || q < 0 || q >= static_cast<int>(t.at("report").size())) {
			why = "no question chosen";
			return false;
		}
		json &r = t.at("report").at(static_cast<size_t>(q));
		if (target == "truth" && !r.contains("choices")) {
			r["truth"] = into(r.value("truth", ""));
		} else if (target.rfind("choice:", 0) == 0 && r.contains("choices")) {
			const size_t j = static_cast<size_t>(std::atoi(target.c_str() + 7));
			if (j < r.at("choices").size()) {
				r.at("choices").at(j)["truth"] = into(r.at("choices").at(j).value("truth", ""));
			}
		}
		return true;
	});
	if (edited) {
		if (target == "line:new") {
			author.line = static_cast<int>(author.tutorial.at("results").size()) - 1;
		}
		author.picking = Author::Picking{};
	}
}

// (Stage 240) an expression's value where the last test's strict run ended, or why it has none
auto Ui::Impl::tutor_value(const std::string &expression, const std::string &unit) const -> std::string {
	if (!testing.end_view) {
		return "test to see its value at the run's end";
	}
	double value = 0.0;
	std::string why;
	if (!evaluate(expression, *testing.end_view, value, why)) {
		return "at the last test's end: " + why;
	}
	char shown[64];
	std::snprintf(shown, sizeof shown, "%.4g", value);
	return std::string("at the last test's end: ") + shown + (unit.empty() ? "" : " " + unit);
}

// a field's Enter: what was typed, kept
auto Ui::Impl::tutor_commit(const Author::Inspect &was) -> void {
	const std::vector<std::string> part = split_name(was.field);
	const int at = std::clamp(author.step, 0, std::max(0, tutor_steps() - 1));
	if (was.field == "tutor:pick_search") {
		return; // (the search is the picker's as it is typed)
	}
	tutorial_edit([&](json &t, std::string &why) {
		if (was.field == "tutor:title") {
			if (was.typed.empty()) {
				why = "a tutorial has a title";
				return false;
			}
			t["title"] = was.typed;
			return true;
		}
		// (Stage 240) a question's fields and its choices', a results line's label
		const std::string f = part.size() >= 2 ? part[1] : std::string();
		if (f.rfind("q_", 0) == 0 || f.rfind("c_", 0) == 0) {
			const int q = author.question;
			if (!t.contains("report") || q < 0 || q >= static_cast<int>(t.at("report").size())) {
				return true;
			}
			json &r = t.at("report").at(static_cast<size_t>(q));
			if (f == "q_label" || f == "q_truth") {
				if (was.typed.empty()) {
					why = f == "q_label" ? "a question asks something" : "a question has a truth: an expression";
					return false;
				}
				r[f.substr(2)] = was.typed;
			} else if (f == "q_unit" || f == "q_why") {
				if (was.typed.empty()) {
					r.erase(f.substr(2));
				} else {
					r[f.substr(2)] = was.typed;
				}
			} else if (f == "q_tolerance") {
				char *end = nullptr;
				const double v = std::strtod(was.typed.c_str(), &end);
				if (was.typed.empty() || end == nullptr || *end != '\0' || !(v > 0.0) || !std::isfinite(v)) {
					why = "a tolerance is a number above 0";
					return false;
				}
				r["tolerance"] = v;
			} else if ((f == "c_label" || f == "c_truth") && part.size() == 3 && r.contains("choices")) {
				const size_t j = static_cast<size_t>(std::atoi(part[2].c_str()));
				if (j >= r.at("choices").size()) {
					return true;
				}
				if (was.typed.empty()) {
					why = f == "c_label" ? "a choice has a label" : "a choice has a truth: above 0 it holds";
					return false;
				}
				r.at("choices").at(j)[f == "c_label" ? "label" : "truth"] = was.typed;
			}
			return true;
		}
		if (f == "l_label") {
			const int l = author.line;
			if (!t.contains("results") || l < 0 || l >= static_cast<int>(t.at("results").size())) {
				return true;
			}
			if (was.typed.empty()) {
				why = "a results line has a label";
				return false;
			}
			t.at("results").at(static_cast<size_t>(l))["label"] = was.typed;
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
			author.inspect = Author::Inspect{ "", w.name, w.value, !appended(w.name), 0 };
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
	if (author.on && author.tutoring && key == Ui::KeyEscape && !author.picking.target.empty() && (in.field.empty() || in.field == "tutor:pick_search")) {
		author.picking = Author::Picking{}; // (Stage 240) Escape closes the picker
		in = Author::Inspect{};
		return true;
	}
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
		if (in.field == "tutor:pick_search") {
			author.picking.search = in.typed;
		}
		return true;
	}
	if (key == Ui::KeyText) {
		if (codepoint < 32 || codepoint == 127 || codepoint > 0x10FFFF || (codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
			return true;
		}
		const std::string typed = in.typed + utf8_text(codepoint);
		if (typed.size() <= (appended(in.field) ? TEXT_MOST : TITLE_MOST)) {
			in.typed = typed;
		}
		if (in.field == "tutor:pick_search") {
			author.picking.search = in.typed; // (Stage 240: the picker's species found as it is typed)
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
				// (Stage 240) as much as its width holds: what is typed, its end; what is shown, its start
				const size_t most = static_cast<size_t>(std::max(4.0f, (w.r.w - 16) / 8.0f));
				const std::string fits = shown.size() <= most ? shown : typing ? "..." + typeset::end_of(shown, most - 3) : typeset::start_of(shown, most - 3) + "...";
				text(w.r.x + 8, w.r.y + w.r.h / 2 + 6, fits, color, 15);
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
		options.keep_end = true; // (Stage 240) the report's truths read where it ended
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
	for (const Verified &v : testing.verdict) {
		for (const VerifyRun &r : v.runs) {
			if (r.end && r.point.empty()) { // (Stage 240) the strict run's, played through: the last test's end
				testing.end = r.end;
				testing.end_view = std::make_shared<const LabView>(r.end->view());
			}
		}
	}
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
