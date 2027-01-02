// predictions, reports, records, the debug panel, a step, lessons (Stage 121: ui.cpp split by area, docs/TDD_121_UI_SPLIT.md; GAME_SPEC §13)
#include "ui_kinds.hpp"

namespace lab {

auto Ui::Impl::clear_report() -> void {
	answers.clear();
	report_checks.clear();
	report_focus = -1;
	guesses.clear();
	predictions.clear();
	guess_focus = -1;
}

auto Ui::Impl::predicted_items() const -> std::vector<int> {
	std::vector<int> out;
	if (tutorial) {
		for (size_t k = 0; k < tutorial->report().size(); ++k) {
			if (tutorial->report()[k].predict) {
				out.push_back(static_cast<int>(k));
			}
		}
	}
	return out;
}

auto Ui::Impl::predictions_made() const -> int {
	int n = 0;
	for (const std::optional<double> &p : predictions) {
		n += p ? 1 : 0;
	}
	return n;
}

auto Ui::Impl::make_predictions() -> void {
	const size_t n = tutorial->report().size();
	guesses.resize(n);
	predictions.resize(n);
	for (const int k : predicted_items()) {
		char *end = nullptr;
		const std::string &g = guesses[static_cast<size_t>(k)];
		const double v = std::strtod(g.c_str(), &end);
		if (!predictions[static_cast<size_t>(k)] && !g.empty() && end != nullptr && *end == '\0') {
			predictions[static_cast<size_t>(k)] = v;
		}
	}
	message = predicting() ? "a prediction is a number: type one in each field" : std::string();
}

auto Ui::Impl::predict_press(float x, float y) -> bool {
	if (!predict_shown()) {
		return false;
	}
	const std::vector<int> items = predicted_items();
	for (size_t n = 0; n < items.size(); ++n) {
		if (guess_field(static_cast<int>(n)).has(x, y)) {
			guess_focus = items[n];
			return true;
		}
	}
	if (guess_make().has(x, y)) {
		make_predictions();
		return true;
	}
	return false;
}

auto Ui::Impl::type_predict(Ui::Key key, uint32_t codepoint) -> bool {
	if (!predict_shown() || guess_focus < 0) {
		return false;
	}
	guesses.resize(tutorial->report().size());
	predictions.resize(tutorial->report().size());
	if (predictions[static_cast<size_t>(guess_focus)]) {
		return false; // made: no longer being typed (Stage 560: the keys after it are the bench's)
	}
	std::string &g = guesses[static_cast<size_t>(guess_focus)];
	if (key == Ui::KeyText && ((codepoint >= '0' && codepoint <= '9') || codepoint == '.' || codepoint == '-' || codepoint == 'e') && g.size() < 16) {
		g += static_cast<char>(codepoint);
	} else if (key == Ui::KeyBackspace && !g.empty()) {
		g.pop_back();
	} else if (key == Ui::KeyEnter) {
		make_predictions();
	} else if (key == Ui::KeyEscape) {
		guess_focus = -1;
	}
	return true;
}

auto Ui::Impl::paint_predict() -> void {
	const std::vector<TutorialReport> &items = tutorial->report();
	float y = TUTOR.y + TUTOR.h + 46;
	text(READOUT.x + 16, y, "Before you start: predict", INK, 18);
	text(READOUT.x + 16, y + 26, "what you expect, kept as you make it, beside what you find", DIM, 14);
	const std::vector<int> ks = predicted_items();
	for (size_t n = 0; n < ks.size(); ++n) {
		const size_t k = static_cast<size_t>(ks[n]);
		const Rect f = guess_field(static_cast<int>(n));
		text(READOUT.x + 16, f.y + 21, items[k].label, INK, 15);
		rect_fill(f, rgba(24, 24, 24));
		const bool made = k < predictions.size() && predictions[k];
		outline(f, guess_focus == static_cast<int>(k) && !made ? GUIDE : GRID, guess_focus == static_cast<int>(k) ? 2.0f : 1.0f);
		const std::string typed = made ? text_of("%.6g", *predictions[k]) : k < guesses.size() ? guesses[k] : std::string();
		text(f.x + 8, f.y + 21, typed + (guess_focus == static_cast<int>(k) && !made ? "_" : ""), made ? GOOD : INK, 16);
		text(f.x + f.w + 10, f.y + 21, items[k].unit, DIM, 15);
	}
	button(guess_make(), "predict", false, 15);
}

auto Ui::Impl::report_extra(int k) const -> float {
	if (!tutorial || k < 0 || k >= static_cast<int>(tutorial->report().size())) {
		return 0.0f;
	}
	const std::vector<TutorialChoice> &choices = tutorial->report()[static_cast<size_t>(k)].choices;
	if (choices.empty()) {
		return 0.0f;
	}
	// its chips' rows as report_chip lays them, and a gap under them, past the 80 px a row least takes
	float x = READOUT.x + 16;
	int rows = 1;
	for (const TutorialChoice &c : choices) {
		const float w = 20.0f + 8.0f * static_cast<float>(c.label.size());
		if (x + w > READOUT.x + READOUT.w - 16 && x > READOUT.x + 16) {
			x = READOUT.x + 16;
			++rows;
		}
		x += w + 6;
	}
	return std::max(0.0f, 30.0f + 24.0f + static_cast<float>(rows - 1) * 28.0f + 16.0f - 80.0f);
}

auto Ui::Impl::report_chip(int k, int i) const -> Rect {
	const std::vector<TutorialChoice> &choices = tutorial->report()[static_cast<size_t>(k)].choices;
	const Rect f = report_field(k);
	float x = READOUT.x + 16, y = f.y + 30;
	for (int n = 0; n < static_cast<int>(choices.size()); ++n) {
		const float w = 20.0f + 8.0f * static_cast<float>(choices[static_cast<size_t>(n)].label.size());
		if (x + w > READOUT.x + READOUT.w - 16 && x > READOUT.x + 16) {
			x = READOUT.x + 16;
			y += 28;
		}
		if (n == i) {
			return Rect{ x, y, w, 24 };
		}
		x += w + 6;
	}
	return Rect{};
}

auto Ui::Impl::check_report() -> void {
	answers.resize(tutorial->report().size());
	report_checks = judged();
	++checks_made; // (Stage 211: what the instructor reads; not the screen's work)
}

// (Stage 211) each item as "check" would judge it now, the screen left as it is: what the instructor reads
auto Ui::Impl::judged() const -> std::vector<ReportCheck> {
	const std::vector<TutorialReport> &items = tutorial->report();
	std::vector<ReportCheck> checks(items.size());
	for (size_t k = 0; k < items.size(); ++k) {
		ReportCheck &c = checks[k];
		const std::string answer = k < answers.size() ? answers[k] : std::string();
		c.done = true;
		if (!items[k].choices.empty()) {
			// (Stage 85) right where the picks are the choices that hold
			bool any = false, all = true;
			c.held.assign(items[k].choices.size(), false);
			for (size_t i = 0; i < items[k].choices.size(); ++i) {
				double v = 0.0;
				std::string why_not;
				if (!evaluate(items[k].choices[i].truth, view, v, why_not)) {
					c.why = "its truth cannot be worked out: " + why_not;
					all = false;
					break;
				}
				c.held[i] = v > 0.0;
				any = any || picked(k, i);
				all = all && c.held[i] == picked(k, i);
			}
			c.within = c.why.empty() && any && all;
			if (c.why.empty() && !any) {
				c.why = "nothing to check: choose";
			}
			continue;
		}
		if (!evaluate(items[k].truth, view, c.truth, c.why)) {
			c.why = "its truth cannot be worked out: " + c.why;
			continue;
		}
		char *end = nullptr;
		c.yours = std::strtod(answer.c_str(), &end);
		const bool number = !answer.empty() && end != nullptr && *end == '\0';
		const double allowed = items[k].relative ? items[k].tolerance * std::fabs(c.truth) : items[k].tolerance;
		c.within = number && std::fabs(c.yours - c.truth) <= allowed;
		if (!number) {
			c.why = "nothing to check: type a number";
		}
	}
	return checks;
}

auto Ui::Impl::report_press(float x, float y) -> bool {
	if (!report_active()) {
		return false;
	}
	answers.resize(tutorial->report().size());
	for (int k = 0; k < static_cast<int>(answers.size()); ++k) {
		const TutorialReport &item = tutorial->report()[static_cast<size_t>(k)];
		if (!item.choices.empty()) {
			// (Stage 85) a chip toggles; one only where the item is single
			for (int i = 0; i < static_cast<int>(item.choices.size()); ++i) {
				if (report_chip(k, i).has(x, y)) {
					std::string &a = answers[static_cast<size_t>(k)];
					a.resize(item.choices.size(), '0');
					const bool was = a[static_cast<size_t>(i)] == '1';
					if (item.single) {
						a.assign(item.choices.size(), '0');
					}
					a[static_cast<size_t>(i)] = was ? '0' : '1';
					report_focus = -1;
					return true;
				}
			}
			continue;
		}
		if (report_field(k).has(x, y)) {
			report_focus = k;
			return true;
		}
	}
	if (report_check().has(x, y)) {
		check_report();
		return true;
	}
	return false;
}

auto Ui::Impl::type_report(Ui::Key key, uint32_t codepoint) -> bool {
	if (!report_active() || report_focus < 0) {
		return false;
	}
	answers.resize(tutorial->report().size());
	if (!tutorial->report()[static_cast<size_t>(report_focus)].choices.empty()) {
		return false; // (Stage 85) chosen, not typed
	}
	std::string &a = answers[static_cast<size_t>(report_focus)];
	if (key == Ui::KeyText && ((codepoint >= '0' && codepoint <= '9') || codepoint == '.' || codepoint == '-' || codepoint == 'e') && a.size() < 16) {
		a += static_cast<char>(codepoint);
	} else if (key == Ui::KeyBackspace && !a.empty()) {
		a.pop_back();
	} else if (key == Ui::KeyEnter) {
		check_report();
	} else if (key == Ui::KeyEscape) {
		report_focus = -1;
	}
	return true;
}

auto Ui::Impl::report_says(size_t k) const -> std::string {
	const std::vector<TutorialReport> &items = tutorial->report();
	if (k >= items.size() || k >= report_checks.size() || !report_checks[k].done) {
		return {};
	}
	const ReportCheck &c = report_checks[k];
	if (!items[k].choices.empty()) {
		std::string says = c.why;
		if (says.empty()) {
			std::string right;
			for (size_t i = 0; i < items[k].choices.size() && i < c.held.size(); ++i) {
				right += c.held[i] ? (right.empty() ? "" : ", ") + items[k].choices[i].label : std::string();
			}
			says = c.within ? "yours is right: " + right : "not quite: " + (right.empty() ? std::string("none of them") : right);
			if (!lab_view.limits.report_truth) { // (Stage 214) what is right kept by the file
				says = c.within ? "yours is right" : "not quite";
			}
		}
		return says;
	}
	std::string says = c.why.empty() ? text_of("the truth %.4g", c.truth) + (c.within ? ": yours is within it" : text_of(": yours is off by %.3g", c.yours - c.truth)) : c.why;
	if (c.why.empty() && !lab_view.limits.report_truth) { // (Stage 214) the truth kept by the file
		says = c.within ? "yours is within its tolerance" : "yours is not within its tolerance";
	}
	if (items[k].ideal && lab_view.limits.report_truth) {
		says += text_of("; the textbook's %.4g", *items[k].ideal);
	}
	if (k < predictions.size() && predictions[k]) {
		says += text_of("; you predicted %.4g", *predictions[k]); // (Stage 55)
	}
	return says;
}

auto Ui::Impl::paint_report() -> void {
	const std::vector<TutorialReport> &items = tutorial->report();
	float y = report_top() - 24;
	text(READOUT.x + 16, y, "Your report: type or choose each result, then check it", INK, 18);
	for (size_t k = 0; k < items.size(); ++k) {
		const Rect f = report_field(static_cast<int>(k));
		if (!items[k].choices.empty()) {
			// (Stage 85) its chips: picked filled; once checked, those that hold outlined
			text(READOUT.x + 16, f.y + 21, items[k].label, INK, 15);
			const bool checked = k < report_checks.size() && report_checks[k].done;
			float bottom = f.y + 30;
			for (size_t i = 0; i < items[k].choices.size(); ++i) {
				const Rect r = report_chip(static_cast<int>(k), static_cast<int>(i));
				const bool on = picked(k, i);
				// (Stage 1028, Playtest: a chosen answer looked, and read, the same as one not chosen: "Nothing on the screen
				// changed", clicked again and undone) chosen, it is painted as every toggle on is, so it reads [on] too
				rect_fill(r, on ? BUTTON_ON : rgba(24, 24, 24));
				// (Stage 214) what holds outlined only where the open file shows the truth
				const bool holds = checked && lab_view.limits.report_truth && i < report_checks[k].held.size() && report_checks[k].held[i];
				outline(r, holds ? GOOD : on ? GUIDE : GRID, holds ? 2.0f : 1.0f);
				text(r.x + 10, r.y + 17, items[k].choices[i].label, on ? INK : DIM, 14);
				bottom = std::max(bottom, r.y + r.h);
			}
			if (checked) {
				text(READOUT.x + 16, bottom + 18, report_says(k), report_checks[k].within ? GOOD : WARN, 14);
			}
			continue;
		}
		text(READOUT.x + 16, f.y + 21, items[k].label, INK, 15);
		rect_fill(f, rgba(24, 24, 24));
		outline(f, report_focus == static_cast<int>(k) ? GUIDE : GRID, report_focus == static_cast<int>(k) ? 2.0f : 1.0f);
		const std::string typed = k < answers.size() ? answers[k] : std::string();
		text(f.x + 8, f.y + 21, typed + (report_focus == static_cast<int>(k) ? "_" : ""), INK, 16);
		text(f.x + f.w + 10, f.y + 21, items[k].unit, DIM, 15);
		if (k < report_checks.size() && report_checks[k].done) {
			const ReportCheck &c = report_checks[k];
			text(READOUT.x + 16, f.y + 50, report_says(k), c.within ? GOOD : WARN, 14);
			if (!items[k].why.empty()) {
				const std::vector<std::string> w = wrapped(items[k].why, 64);
				text(READOUT.x + 16, f.y + 70, w.empty() ? std::string() : w.front() + (w.size() > 1 ? " .." : ""), DIM, 13);
			}
		}
	}
	button(report_check(), "check", false, 15);
	y = report_check().y + 60;
	for (size_t k = 0; k < items.size() && k < report_checks.size() && report_checks[k].done; ++k) {
		for (const std::string &l : wrapped(items[k].why, 60)) {
			if (y > READOUT.y + READOUT.h - 30) {
				break;
			}
			text(READOUT.x + 16, y, l, DIM, 13);
			y += 18;
		}
	}
}

std::string Ui::record_button(const std::string &what) { return Impl::record_name(what); } // (Stage 1342)

auto Ui::Impl::record_buttons() const -> std::vector<std::pair<std::string, Rect>> {
	std::vector<std::pair<std::string, Rect>> out;
	if (selected < 0 || selected >= static_cast<int>(view.items.size()) || draft.edit != Draft::None || report_active() || (carrying && drag >= 0)) {
		// (Stage 1047, Playtest: none under a report, which is drawn in the readout's place; Stage 1120, Playtest g6: none
		// while a hand carries a thing, whose press there puts it down: a button drawn and told then was a press that did
		// not do what it said)
		return out;
	}
	const ItemView &v = view.items[static_cast<size_t>(selected)];
	std::vector<std::string> whats;
	if (const UiKind *ui = ui_kind(v.kind); ui != nullptr && ui->record != nullptr) {
		whats = { ui->record }; // (Stage 55; Stage 184: before its lab entry's readings, which hold what it is set to; Stage 185 its screen entry's)
	} else if (const KindDef *kind = kind_def(v.kind); kind != nullptr && !kind->reads.empty()) {
		whats.assign(kind->reads.begin(), kind->reads.end()); // (Stage 140, 110, 151; Stage 183 its lab entry's readings)
	} else if (v.kind == "vessel") {
		whats.emplace_back("celsius");
		if (v.ph && !(lab_view.secret && lab_view.limits.hides(v.id, "ph"))) { // (Stage 1362: nor its pH as told, unmeasured; Stage 1402: as its bench says)
			whats.emplace_back("ph");
		}
		if (v.us_cm && !(lab_view.secret && lab_view.limits.hides(v.id, "conductivity"))) { // (Stage 1170: not of a secret vessel; Stage 1402: as its bench says)
			whats.emplace_back("us_cm"); // (Stage 65)
		}
		if (v.thermometer) {
			whats.emplace_back("reading_c"); // (Stage 100)
		}
		if (v.syringe) {
			whats.emplace_back("plunger_ml"); // (Stage 79)
		} else if (v.scale_ml) {
			whats.emplace_back("scale_ml");
		} else if ((!view.instruments || v.read_ml) && !(lab_view.secret && lab_view.limits.hides(v.id, "volume"))) {
			whats.emplace_back("liquid_ml"); // (Stage 1424: not where its room is kept: its weight beside it is a density)
		}
		// (Stage 522) where its settling cloud's top stands, in an open vessel (whose pressure is the room's: there is room
		// for one of them)
		const bool cloud = !v.sealed && v.cloud_ml >= 0.0 && (!view.instruments || v.read_cloud_ml);
		const bool boundary = v.boundary_ml >= 0.0 && (!view.instruments || v.read_boundary_ml); // (Stage 560)
		if (cloud || boundary || !(lab_view.secret && lab_view.limits.hides(v.id, "pressure"))) { // (Stage 1170: no pressure of a secret vessel; Stage 1402: as its bench says)
			whats.emplace_back(cloud ? "cloud_ml" : boundary ? "boundary_ml" : "kpa");
		}
	}
	whats.resize(std::min<size_t>(whats.size(), 5)); // (Stage 546: as many as the panel holds)
	for (size_t k = 0; k < whats.size(); ++k) {
		out.emplace_back(whats[k], Rect{ READOUT.x + 16 + static_cast<float>(k) * 96, READOUT.y + READOUT.h - 168, 90, 28 });
	}
	return out;
}

void Ui::Impl::lights_slide(float x) {
	// (Stage 1222) a decade a button's width, from where it was set at the press, to a whole per cent; a hand's tremor
	// (4 pixels) none
	if (!lights_moved && std::fabs(x - lights_from_x) <= 4.0f) {
		return;
	}
	lights_moved = true;
	const double wanted = lights_from * chem::portable::pow(10.0, static_cast<double>(x - lights_from_x) / LIGHTS_PX_PER_DECADE);
	room_set = std::clamp(std::round(wanted * 100.0) / 100.0, LIGHTS_LEAST, 1.0);
}

void Ui::Impl::lights_let_go() {
	if (!lights_drag) {
		return;
	}
	lights_drag = false;
	if (lights_moved) {
		return;
	}
	// a click: Stage 90's steps, the next under where it is set (from the least, back to full)
	double next = LIGHT_LEVELS[0];
	for (const double level : LIGHT_LEVELS) {
		if (level < room_set - 1e-9) {
			next = level;
			break;
		}
	}
	room_set = next;
}

void Ui::Impl::lights_ease(double seconds) {
	// (Stage 1222, SM1) the room drawn at its lights as they follow where they are set, in their logarithm: most of the
	// way in 0.25 s (three of its 0.08 s), the last thousandth of its logarithm at once
	if (room_level == room_set) {
		return;
	}
	const double was_log = chem::portable::log(room_level), set_log = chem::portable::log(room_set);
	const double now_log = set_log + (was_log - set_log) * chem::portable::exp(-std::max(seconds, 0.0) / LIGHTS_EASE_S);
	room_level = std::fabs(now_log - set_log) < 1e-3 ? room_set : chem::portable::exp(now_log);
}

auto Ui::Impl::debug_press(float x, float y) -> bool {
	if (lights_button().has(x, y)) {
		// (Stage 1222) a dimmer: held, a drag sets it; let go where it was pressed, a click steps it (lights_let_go)
		lights_drag = true;
		lights_moved = false;
		lights_from_x = x;
		lights_from = room_set;
		return true;
	}
	if (situation_button().has(x, y)) { // (Stage 1870)
		report_asked = true;
		return true;
	}
	if (lab_view.debug_allowed() && debug_button().has(x, y)) { // (Stage 214: not while the open file withholds it)
		debug_open = !debug_open;
		notices_open = notices_open && !debug_open;
		debug_from = 0;
		return true;
	}
	if (!debug_shown()) {
		return false;
	}
	for (int k = 0; k < DEBUG_BUTTON_COUNT; ++k) {
		if (!debug_rect(k).has(x, y)) {
			continue;
		}
		if (k == 0) {
			step_once();
		} else if (k == 1) {
			exported = resume_json().dump(); // (Stage 196; Stage 822: with what stopped the lab, where it stopped)
			message = "exported: the host keeps the lab's save and the screen's work (chem-resume/1)";
		} else if (k == 2) {
			debug_from = std::max(0, debug_from - 12);
		} else if (k == 3) {
			debug_from += 12;
		} else if (k == 5) {
			infrared = !infrared;
			message = infrared ? "infrared: the room as an 8-14 um camera sees it (5 K under the room to 95 K over it)" : "infrared: off";
		} else if (k == 6) {
			card_facts = !card_facts;
			message = card_facts ? "facts: a vessel's card tells its reading and rows again" : "facts: off, a vessel's card holds its layers bar alone";
		} else {
			debug_open = false;
		}
		return true;
	}
	return DEBUG.has(x, y); // the panel takes what falls on it
}

auto Ui::Impl::step_once() -> void {
	if (held()) {
		message = "The clock waits for you: " + tutorial->view().left; // (Stage 1363) what is left of the step
		return;
	}
	paused = true;
	owed = 0.0;
	std::string why;
	lab->set_checking(true);
	const bool ok = lab->advance(1, why, true);
	lab->set_checking(false);
	if (!ok) {
		message = why;
	} else if (seen().rang()) {
		ring();
	}
	refresh();
	follow();
}

auto Ui::Impl::debug_lines() const -> std::vector<Line> {
	std::vector<Line> out;
	const auto add = [&](const std::string &t, uint32_t c, float size = 14, float indent = 0) {
		for (const std::string &l : wrapped(t, static_cast<size_t>((DEBUG.w - 40 - indent) / (size * 0.52f)))) {
			out.push_back(Line{ l, c, size, indent });
		}
	};
	if (selected < 0) {
		add("select an item to look inside it", DIM);
		return out;
	}
	// (Stage 527) while a command runs beside the frames, what the lab last said: painting waits for none of it
	if (!alongside.on || debug_said.first != id(selected)) {
		debug_said = { id(selected), seen().debug(id(selected)) };
	}
	const ItemDebug &d = debug_said.second;
	if (!d.found) {
		add(id(selected) + " holds nothing: a burner's flame", DIM);
		return out;
	}
	if (d.part) { // a signal part: what it is doing (Stage 28)
		add(d.item, INK, 18);
		for (const std::string &f : d.facts) {
			add(f, INK, 13, 10);
		}
		return out;
	}
	add(d.item + (d.has_temperature ? text_of(": %.2f C", d.celsius) + text_of(", heat capacity %.1f J/K", d.heat_capacity) : ": no temperature"), INK, 18);
	for (const std::string &f : d.facts) { // its pressure, its pour (Stage 28)
		add(f, INK, 13, 10);
	}
	add("what it holds: mol, g, mole fraction in its mixture, molality, activity", DIM, 13);
	for (const SpeciesDebug &s : d.species) {
		std::string row = s.formula + text_of("  %.4g mol", s.mol) + text_of("  %.4g g", s.g) + text_of("  x %.4g", s.fraction);
		if (s.phase == 'a') {
			row += text_of("  %.4g mol/kg", s.molality);
		}
		add(row + text_of("  a %.4g", s.activity), INK, 13, 10);
	}
	add("its flows in the last step, into it", DIM, 13);
	if (d.flows.empty()) {
		add("none", DIM, 13, 10);
	}
	for (const FlowDebug &f : d.flows) {
		std::string row = f.process + " with " + f.with + ":";
		if (f.watts != 0.0) {
			row += text_of(" %+.4g W", f.watts);
		}
		if (f.grams_per_s != 0.0) {
			row += text_of(" %+.4g g/s", f.grams_per_s);
		}
		add(row, INK, 13, 10);
	}
	add("its reactions", DIM, 13);
	for (const ReactionDebug &r : d.reactions) {
		add(r.equation, INK, 14, 10);
		add(r.explain, DIM, 12, 20);
		add(text_of("rate %.3g mol/s", r.rate_mol_s) + (r.weighed ? text_of(", affinity %.3g kJ/mol", r.affinity_kj) : std::string()), INK, 12, 20);
		// running: green; at rest by its nature: plain; held back: amber
		const bool running = r.limit.rfind("fast:", 0) == 0 || r.limit.rfind("supersaturated", 0) == 0 || r.limit.rfind("limited by its surface", 0) == 0;
		const bool resting = r.limit == "at equilibrium" || r.limit.rfind("fast: held", 0) == 0 || r.limit.rfind("it does not run on its own", 0) == 0;
		add("limit: " + r.limit, resting ? INK : running ? GOOD : WARN, 13, 20);
	}
	return out;
}

auto Ui::Impl::debug_shown() const -> bool {
	return debug_open && !drawer_shown(Drawer::Supplies) && !drawer_shown(Drawer::Storage);
}

auto Ui::Impl::paint_debug() -> void {
	if (lab_view.debug_allowed()) { // (Stage 214, GAME_SPEC §13.10) none while the open file withholds it
		button(debug_button(), "debug", debug_open, 15);
	}
	button(situation_button(), "save the situation for a report (F5)", false, 15); // (Stage 1870)
	button(lights_button(), text_of("lights %.0f%%", 100.0 * room_set), room_set < 1.0, 15); // (Stage 90; Stage 1222: where it is set)
	if (!debug_shown()) {
		return;
	}
	rect_fill(DEBUG, PANEL_FILL);
	outline(DEBUG, GLASS, 1);
	text(DEBUG.x + 20, DEBUG.y + 36, "inside the selected item", INK, 20);
	for (int k = 0; k < DEBUG_BUTTON_COUNT; ++k) {
		button(debug_rect(k), DEBUG_BUTTONS[k], (k == 5 && infrared) || (k == 6 && card_facts), 15);
	}
	const std::vector<Line> lines = debug_lines();
	float y = DEBUG.y + 116;
	for (size_t k = static_cast<size_t>(std::min<int>(debug_from, static_cast<int>(lines.size()) - 1 < 0 ? 0 : static_cast<int>(lines.size()) - 1)); k < lines.size() && y < DEBUG.y + DEBUG.h - 12; ++k) {
		text(DEBUG.x + 20 + lines[k].indent, y, lines[k].text, lines[k].colour, lines[k].size);
		y += lines[k].size + 6;
	}
}

auto Ui::Impl::screen_now() const -> TutorialScreen {
	TutorialScreen screen;
	screen.speed = speed;
	screen.broken = lab->failed();
	screen.paused = paused;
	screen.selected = selected >= 0 ? id(selected) : std::string();
	screen.predicted = predictions_made(); // (Stage 55)
	screen.lights = room_set; // (Stage 90; Stage 1222: where it is set)
	if (notebook_open && notebook_tab == 1 && calc_result().ok) {
		screen.calculated = KINDS[calc_kind]; // (Stage 58)
	}
	if (notebook_open && notebook_tab == 3 && plan_now().ok) {
		screen.calculated = "plan"; // (Stage 60)
	}
	static const char *const EDITING[] = { "", "monitor", "timer", "rig", "choose", "notice", "writer", "goal", "controller" };
	screen.edit.editing = EDITING[draft.edit];
	screen.edit.part = draft.part;
	screen.edit.quantity = draft.quantity;
	screen.edit.op = draft.op;
	screen.edit.value = draft.text[0];
	screen.edit.item = draft.item;
	screen.edit.control = draft.control;
	return screen;
}

auto Ui::Impl::follow() -> void {
	settle_fresh();
	if (tutorial) {
		tutorial->follow(view, screen_now());
		if (journal && (tutorial->view().step != left_step || static_cast<int>(tutorial->view().state) != left_state)) {
			left_step = tutorial->view().step; // (Stage 243: kept for when the level is left)
			left_state = static_cast<int>(tutorial->view().state);
			left_screen = screen_work().dump();
		}
		// (Stage 1171: a puzzle's solving is its goals', below, not its steps')
		if (tutorial->view().state == TutorialView::Complete && shown_k >= 0 && !puzzle_shown()) {
			done.insert(catalogue[static_cast<size_t>(shown_k)].id); // (Stage 55) progress
		}
	}
	// (Stage 1180, GAME_SPEC §13.7 Puzzles) a puzzle solved: every one of its bench's goals met at once; kept as progress
	if (shown_k >= 0 && shown_k < static_cast<int>(catalogue.size()) && catalogue[static_cast<size_t>(shown_k)].puzzle) {
		const std::vector<Goal> &goals = view.goals;
		const bool any = std::any_of(goals.begin(), goals.end(), [](const Goal &g) { return g.game; });
		if (any && std::all_of(goals.begin(), goals.end(), [](const Goal &g) { return !g.game || g.met; })) {
			const Experiment &e = catalogue[static_cast<size_t>(shown_k)];
			const bool first_time = done.insert(e.id).second;
			if (first_time) { // (Stage 1435; Stage 1670: order on or off, the button is shown in both) said once, as it happens: solved, and where next goes
				const int after = puzzle_beside(shown_k, 1);
				spoken += (spoken.empty() ? "" : ". ") + (after < 0 ? std::string("Solved: the last puzzle. Back to the puzzles opens the list") : "Solved. Next is open: " + catalogue[static_cast<size_t>(after)].title);
			}
			if (first_time && section_solved(e.section)) {
				summary_of = e.section; // (Stage 1171) its section finished: its summary's card
				summary_more = false;
			}
		}
	}
}

auto Ui::Impl::next_lesson() const -> int {
	for (size_t k = 0; k < catalogue.size(); ++k) {
		if (!catalogue[k].puzzle && !catalogue[k].tutorial.empty() && done.count(catalogue[k].id) == 0) { // (Stage 1171: the puzzles apart)
			return static_cast<int>(k);
		}
	}
	return -1;
}

auto Ui::Impl::play() -> void {
	paused = false;
	if (!rung.empty()) {
		act({ { "do", "ack" } }); // the alarms are answered
		rung.clear();
		chain.clear();
	}
}

auto Ui::Impl::begin(std::unique_ptr<Lab> again, const char *why) -> void {
	if (std::string_view(why) != "author") {
		author = Author{}; // (Stage 220) another lab opened: authoring ends (what was not kept, let go)
	}
	// (Stage 1338, Playtest: reset with a beaker in hand, the next click poured from it) another lab: the hand empty, what
	// was in it the last lab's
	stop_pouring(false);
	carrying = putting_down = hand_held = panel = false;
	drag = draining = -1;
	lab.place(std::move(again), why); // (Stage 186: why, for a journal)
	owed = 0.0;
	message.clear();
	if (std::string_view(why) != "author") { // (author_settle reopens the same file after each gesture: the line stands)
	held_back_shown.clear(); // (Stage 1698: another bench: the last one's notice stands for nothing here. Not on a rollback, which is the same bench)
	held_back_next.clear();
	held_back_for_s = 0.0;
	held_back_alpha = 0.0f;
	}
	// (Stage 1162) another lab: nothing the screen noted of the last one's vessels (the same ids) is this one's
	flowing.clear();
	other_face.flowing.clear();
	refresh();
	show_as_made(); // (Stage 302)
	choose_only(-1);
	draft = Draft{};
	rung.clear();
	chain.clear();
	opened.clear();
	// (Stage 290, the user's word) an experiment begins with what is placed in view: fitted, or the bench's middle at
	// 2x (a resume point's own view, where it has one, set after)
	set_view(opening_view());
	sound_opening = vw.scale; // (Stage 978) the ears at ears_m here
}

} // namespace lab
