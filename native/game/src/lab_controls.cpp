// caps, controllers, trials, signals, links (Stage 120: lab.cpp split by area, docs/TDD_120_LAB_SPLIT.md; GAME_SPEC §13)
#include "lab_impl.hpp"
#include "state_tables.hpp"

namespace lab {

auto Lab::Impl::screw_cap(int i) const -> bool {
	if (i < 0) {
		return false;
	}
	const Item &x = items[static_cast<size_t>(i)];
	const glass::Vessel *g = x.kind == Kind::Vessel ? glass::find(x.glassware, x.nominal_ml) : nullptr;
	if (g != nullptr && g->syringe) { // (Stage 79) a syringe's nozzle capped, while it is joined to nothing
		return !x.burst && x.pours_into < 0 && x.on < 0 && x.tube < 0 && x.place != Place::Outbox;
	}
	if (g != nullptr && g->chamber) { // (Stage 101) a bell jar's stopcock: shut ("capped") or open
		return !x.burst && x.place == Place::Bench;
	}
	return g != nullptr && g->screw_cap && !x.burst && x.pours_into < 0 && (x.holds < 0 || x.screwed) && x.place != Place::Outbox;
}

auto Lab::Impl::control_now(const std::string &item_id, const std::string &control) const -> std::optional<double> {
	const int i = find(item_id);
	if (control == "cap" && i >= 0 && items[static_cast<size_t>(i)].pours_into >= 0 && items[static_cast<size_t>(i)].inverted) {
		return items[static_cast<size_t>(i)].cap; // an upside-down vessel's cap (Stage 27)
	}
	if (control == "cap" && i >= 0 && outlet_of(items[static_cast<size_t>(i)]) != nullptr) {
		return items[static_cast<size_t>(i)].cap; // a burette's stopcock (Stage 52)
	}
	if (control == "cap" && screw_cap(i)) {
		return items[static_cast<size_t>(i)].screwed ? 0.0 : 1.0; // upright: on (0, sealed) or off (1)
	}
	if (control == "stir" && i >= 0 && holds_matter(items[static_cast<size_t>(i)]) && items[static_cast<size_t>(i)].kind != Kind::Tray) {
		return items[static_cast<size_t>(i)].stirred ? 1.0 : 0.0;
	}
	if (control == "valve" && i >= 0 && items[static_cast<size_t>(i)].kind == Kind::Burner && !items[static_cast<size_t>(i)].spirit.on) {
		return items[static_cast<size_t>(i)].valve;
	}
	if (control == "pump" && i >= 0 && chamber_of(items[static_cast<size_t>(i)]) != nullptr) { // (Stage 101)
		return items[static_cast<size_t>(i)].pumping ? 1.0 : 0.0;
	}
	return std::nullopt;
}

auto Lab::Impl::record(const std::string &item_id, const std::string &control, double value, const std::string &by) -> void {
	for (ControlSetting &c : controls) {
		if (c.item == item_id && c.control == control) {
			c = ControlSetting{ item_id, control, value, by, static_cast<int64_t>(world().step()), world().ticks() };
			return;
		}
	}
	controls.push_back(ControlSetting{ item_id, control, value, by, static_cast<int64_t>(world().step()), world().ticks() });
}

auto Lab::Impl::part_facts(const Part &p) const -> std::vector<std::string> {
	std::vector<std::string> out;
	const LabView none = named_view();
	const auto value = [&](const std::optional<double> &v) { return v ? shown(p.quantity, *v) : std::string("nothing"); };
	switch (p.kind) {
		case PartKind::Timer:
			out.push_back(text_of("%.1f s left", seconds_of_ticks(p.left)) + text_of(" of %.1f s", seconds_of_ticks(p.preset)));
			break;
		case PartKind::Monitor:
			if (!p.watching) {
				out.push_back("not set: it senses nothing");
				break;
			}
			out.push_back("senses " + label(none, p.quantity) + ", " + op_name(p.comparison.op) + " " + shown(p.quantity, p.comparison.a) +
					(p.comparison.op == Comparison::Between || p.comparison.op == Comparison::Outside ? " and " + shown(p.quantity, p.comparison.b) : std::string()));
			out.push_back("reads " + value(reading(p.quantity)) + (p.own ? ": its condition holds" : ": its condition does not hold"));
			break;
		case PartKind::Notice:
			out.push_back(std::string("hears ") + level_name(static_cast<Notice::Level>(p.notice_level)) + " and above" + (p.quantity.item.empty() ? "" : ", about " + p.quantity.item) +
					(p.contains.empty() ? "" : ", containing \"" + p.contains + "\""));
			out.push_back(text_of("signals for %.2f s after one", seconds_of_ticks(p.hold)) + (p.out ? text_of(": on, %.2f s to go", seconds_of_ticks(p.held)) : ": off"));
			break;
		case PartKind::Writer:
			out.push_back(std::string("writes a ") + level_name(static_cast<Notice::Level>(p.notice_level)) + " when its input turns " + (p.writes == 2 ? "on or off" : writes_name(p.writes)) +
					(p.quantity.item.empty() ? "" : ", about " + p.quantity.item));
			out.push_back("its words: " + (p.says.empty() ? p.id + " was signalled" : p.says));
			break;
		case PartKind::Alarm:
			out.push_back(p.ringing ? "ringing" : "quiet");
			break;
		case PartKind::Circuit:
			out.push_back("it holds parts; what is in it signals");
			break;
		case PartKind::Controller: {
			static const char *const SPEEDS[] = { "gentle", "normal", "fast" };
			if (!p.watching) {
				out.push_back("not set: it senses nothing");
				break;
			}
			const std::string u = unit(p.quantity);
			out.push_back("holds " + label(none, p.quantity) + " at " + shown(p.quantity, p.target) + ", " + SPEEDS[std::clamp(p.speed, 0, 2)]);
			if (!p.tuned) {
				out.push_back(p.trying ? "trying what it controls, to tune itself" : "not tuned: rig what it controls, and set it");
				break;
			}
			if (p.trying) {
				out.push_back("trying what it controls again: its gains held until the trial's");
			}
			out.push_back(p.tau > 0.0 ? "its trial found: " + text_of("%.4g ", p.gain) + u + " full on, " + text_of("over %.0f s", p.tau) + text_of(", after %.1f s", p.theta)
									  : "its trial found: " + text_of("%.4g ", p.gain) + u + " a second full on" + text_of(", after %.1f s", p.theta));
			out.push_back(text_of("gain %.4g", p.kc) + text_of(", integral time %.0f s", p.ti) + text_of(", PWM period %.0f s", seconds_of_ticks(p.period)));
			const std::optional<double> v = reading(p.quantity);
			out.push_back("reads " + value(v) + (v ? text_of(", error %.4g", p.target - *v) : std::string()) + text_of(", integral %.4g", p.integral) +
					text_of(", level %.3f", p.level) + text_of(" (PWM on %.4g", seconds_of_ticks(p.on_ticks)) + text_of(" of %.4g s)", seconds_of_ticks(p.period)));
			out.push_back(text_of("tuned on %.1f g", p.basis_g) + text_of(" and %.0f J/K: tunes again past a tenth of either, or a material come or gone", p.basis_cp));
			if (p.pinned > 0) {
				out.push_back(text_of("held at a limit for %.0f s", seconds_of_ticks(p.pinned)));
			}
			break;
		}
	}
	return out;
}

auto Lab::Impl::basis_of(const std::string &id, double &g, double &cp, uint64_t &has) const -> void {
	g = cp = 0.0;
	has = 0;
	const int i = find(id);
	if (i < 0 || !holds_matter(items[static_cast<size_t>(i)])) {
		return;
	}
	const CellId cell = items[static_cast<size_t>(i)].cell;
	const CellState &state = world().snapshot_cell(cell);
	for (size_t s = 0; s < state.amount.size() && s < 64; ++s) {
		const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
		const double grams_here = grams(cell, SpeciesId{ static_cast<int32_t>(s) });
		if (!def.wall && def.phase != Phase::Gas) {
			g += grams_here;
			has |= grams_here >= 0.001 ? uint64_t{ 1 } << s : 0;
		}
	}
	const Thermal t = thermal_state(table(), state, &world().meta(cell));
	cp = t.defined ? t.heat_capacity : 0.0;
}

auto Lab::Impl::watch_controllers() -> void {
	if (trial) {
		return;
	}
	for (size_t k = 0; k < parts.size(); ++k) {
		Part &p = parts[k];
		if (p.kind != PartKind::Controller || !p.tuned || !p.watching || p.trying) {
			continue;
		}
		const int sensed = find(p.quantity.item);
		bool pouring = false; // not while it is poured into or from: once it settles
		for (const Item &x : items) {
			pouring = pouring || (x.pours_into >= 0 && (x.pours_into == sensed || &x - items.data() == sensed));
		}
		if (pouring) {
			continue;
		}
		double g = 0.0, cp = 0.0;
		uint64_t has = 0;
		basis_of(p.quantity.item, g, cp, has);
		const auto off = [](double now, double was) { return std::fabs(now - was) > 0.1 * std::fabs(was) && std::fabs(now - was) > 1e-9; };
		if (off(g, p.basis_g) || off(cp, p.basis_cp) || has != p.basis_has) {
			note(Notice::Detail, p.id, p.id + " tunes again: what it controls changed");
			tune(static_cast<int>(k), true); // its gains held until the trial's
		}
	}
}

auto Lab::Impl::trial_of(const std::string &part) const -> int {
	for (size_t k = 0; k < trials.size(); ++k) {
		if (trials[k].part == part) {
			return static_cast<int>(k);
		}
	}
	return -1;
}

auto Lab::Impl::drop_trial(const std::string &part) -> void {
	std::erase_if(trials, [&](const Trial &t) { return t.part == part; });
	const int at = find_part(part);
	if (at >= 0) {
		parts[static_cast<size_t>(at)].trying = false;
	}
}

auto Lab::Impl::tune(int at, bool again) -> void {
	Part &p = parts[static_cast<size_t>(at)];
	drop_trial(p.id);
	const auto untune = [&] {
		retune(p, false);
		p.gain = p.tau = p.theta = 0.0;
	};
	if (!again) {
		untune();
	}
	std::vector<Rig> mine;
	for (const Rig &r : rigs) {
		if (r.from == p.id && r.follow) {
			mine.push_back(r);
		}
	}
	if (!p.watching || mine.empty()) {
		untune();
		return; // tuned once it is set and rigged
	}
	const std::optional<double> start = reading(p.quantity);
	std::string why;
	const std::string saved = start ? save().dump() : std::string();
	Trial tried;
	tried.part = p.id;
	tried.again = again;
	for (std::unique_ptr<Lab> &copy : tried.copies) {
		copy = saved.empty() ? nullptr : Lab::load(saved, why, tables()); // (Stage 148: a trial on the lab's own tables)
	}
	const auto untuned = [&](const std::string &reason) {
		untune();
		note(Notice::Warning, p.id, p.id + " is not tuned: " + reason);
	};
	if (!tried.copies[0] || !tried.copies[1]) {
		untuned(start ? "the lab could not be copied to try it" : "it reads nothing of " + p.quantity.item);
		return;
	}
	for (int k = 0; k < 2; ++k) {
		Lab &l = *tried.copies[k];
		l.set_checking(false);
		bool ok = l.command(json{ { "do", "scrap" }, { "part", p.id } }.dump(), why); // its rigs go with it
		l.impl_->trial = true; // a copy tries; it does not tune its own controllers again (Stage 28)
		for (const Rig &r : mine) {
			const json c = r.control == "valve" ? json{ { "do", "valve" }, { "burner", r.item }, { "to", k == 0 ? 1.0 : 0.0 } }
					: r.control == "cap"        ? json{ { "do", "cap" }, { "item", r.item }, { "to", k == 0 ? 1.0 : 0.0 } }
												: json{ { "do", "stir" }, { "vessel", r.item }, { "on", k == 0 } };
			ok = ok && l.command(c.dump(), why);
		}
		if (!ok) {
			untuned("what it controls could not be tried: " + why);
			return;
		}
	}
	tried.distance = std::fabs(p.target - *start);
	basis_of(p.quantity.item, tried.basis_g, tried.basis_cp, tried.basis_has);
	p.trying = true;
	trials.push_back(std::move(tried));
}

auto Lab::Impl::trial_second(Trial &trial, const Quantity &q) -> bool {
	const auto second = static_cast<int>(trial.t.size()) + 1;
	std::string why;
	if (second > TRIAL_SECONDS || !trial.copies[0]->advance(60, why) || !trial.copies[1]->advance(60, why)) {
		return true;
	}
	const std::optional<double> on = trial.copies[0]->impl_->reading(q), off = trial.copies[1]->impl_->reading(q);
	if (!on || !off) {
		return true;
	}
	trial.t.push_back(second);
	trial.r.push_back(*on - *off);
	const double moved = std::fabs(trial.r.back());
	// far enough to hold the target, or levelled off: a third of the trial moved it by a hundredth
	const size_t third = trial.r.size() * 2 / 3;
	return (second >= 10 && trial.distance > 0.0 && moved >= 1.5 * trial.distance) ||
			(second >= 60 && moved > 0.0 && std::fabs(trial.r.back() - trial.r[third]) < 0.01 * moved);
}

auto Lab::Impl::run_trials() -> void {
	for (size_t k = 0; k < trials.size();) {
		const int at = find_part(trials[k].part);
		if (at < 0 || !parts[static_cast<size_t>(at)].watching) {
			trials.erase(trials.begin() + static_cast<std::ptrdiff_t>(k));
			continue;
		}
		bool ended = false;
		for (int s = 0; s < TRIAL_PER_STEP && !ended; ++s) {
			ended = trial_second(trials[k], parts[static_cast<size_t>(at)].quantity);
		}
		if (!ended) {
			++k;
			continue;
		}
		const Trial ended_one = std::move(trials[k]);
		trials.erase(trials.begin() + static_cast<std::ptrdiff_t>(k));
		parts[static_cast<size_t>(at)].trying = false;
		trial_ended(at, ended_one);
	}
}

auto Lab::Impl::trial_ended(int at, const Trial &tried) -> void {
	Part &p = parts[static_cast<size_t>(at)];
	const double level = p.level;
	const bool tuned_before = p.tuned;
	ProcessModel m;
	if (!fit_process(tried.t, tried.r, m)) {
		retune(p, false);
		p.gain = p.tau = p.theta = 0.0;
		note(Notice::Warning, p.id, p.id + " is not tuned: nothing it controls moves " + label_of(p.quantity));
		return;
	}
	const double span = m.integrating ? tried.t.back() : m.tau;
	const PiGains g = simc(m, closed_loop_time(m, static_cast<Speed>(p.speed), span), 2.0 * STEP_SECONDS);
	p.gain = m.gain;
	p.tau = m.integrating ? 0.0 : m.tau;
	p.theta = m.theta;
	retune(p, true);
	p.kc = g.kc;
	p.ti = g.ti;
	p.period = std::clamp<int64_t>(std::llround(span / 10.0 / STEP_SECONDS), 600, 36000) * STEP_TICKS; // a tenth of its time: 10 s to 10 min, in whole sixtieths
	p.basis_g = tried.basis_g;
	p.basis_cp = tried.basis_cp;
	p.basis_has = tried.basis_has;
	const std::string u = unit(p.quantity);
	note(Notice::Event, p.id,
			p.id + " tuned: " + (m.integrating ? text_of("%.3g ", m.gain) + u + " a second, full on" : text_of("%.3g ", m.gain) + u + " full on, " + text_of("over %.0f s", m.tau)) +
					text_of(", after %.0f s; ", m.theta) + text_of("gain %.3g, ", g.kc) + text_of("integral time %.0f s", g.ti));
	if (tried.again && tuned_before) { // no bump: its integral set to give the level it had
		const std::optional<double> value = reading(p.quantity);
		if (value && p.kc != 0.0 && p.ti > 0.0) {
			p.integral = p.ti * (level / p.kc - (p.target - *value));
			p.level = level;
		}
	}
}

auto Lab::Impl::set_control(const std::string &item_id, const std::string &control, double value, const std::string &by) -> bool {
	if (control == "reset") {
		const int t = find_part(item_id);
		if (t < 0 || parts[static_cast<size_t>(t)].kind != PartKind::Timer) {
			return false;
		}
		reset(parts[static_cast<size_t>(t)]);
		record(item_id, control, value, by);
		return true;
	}
	const int i = find(item_id);
	if (i < 0) {
		return false;
	}
	Item &x = items[static_cast<size_t>(i)];
	if (control == "stir") {
		if (!holds_matter(x) || x.kind == Kind::Tray || x.place == Place::Cabinet || x.place == Place::Outbox || x.place == Place::Trash) {
			return false;
		}
		const bool on = value > 0.5;
		world().set_mixing(x.cell, on ? STIRRED : 1.0);
		x.stirred = on;
		record(item_id, control, on ? 1.0 : 0.0, by);
		return true;
	}
	if (control == "cap" && ((x.pours_into >= 0 && x.inverted) || outlet_of(x) != nullptr)) { // (Stage 52: an outlet's stopcock)
		x.cap = std::clamp(value, 0.0, 1.0);
		record(item_id, control, x.cap, by);
		return true;
	}
	if (control == "cap" && screw_cap(i)) { // upright: screwed on, it seals the bottle; off, open to the room
		const bool shut = value < 0.5;
		if (shut != x.screwed) {
			if (shut) {
				if (x.mouth.index < 0 || world().disconnect(x.mouth) != Refusal::None) {
					return false; // mid-step, or not at the room's pressure yet
				}
				x.mouth = EdgeId{};
			} else {
				open_mouth(x);
			}
			x.screwed = shut;
		}
		record(item_id, control, shut ? 0.0 : 1.0, by);
		return true;
	}
	if (control == "pump" && chamber_of(x) != nullptr) { // (Stage 101) a bell jar's pump, on or off
		const bool on = value > 0.5;
		if (x.place != Place::Bench || !set_pumping(x, on)) {
			return false;
		}
		record(item_id, control, on ? 1.0 : 0.0, by);
		return true;
	}
	if (control == "valve" && x.kind == Kind::Burner && !x.spirit.on) { // (Stage 124: a spirit burner has none)
		if (x.under >= 0) {
			world().set_conductance(x.heats, x.full * value);
		}
		x.valve = value;
		record(item_id, control, value, by);
		return true;
	}
	return false;
}

auto Lab::Impl::contains_text(const std::string &says, const std::string &text) -> bool {
	const auto lower = [](std::string v) {
		for (char &ch : v) {
			ch = ch >= 'A' && ch <= 'Z' ? static_cast<char>(ch - 'A' + 'a') : ch;
		}
		return v;
	};
	return lower(says).find(lower(text)) != std::string::npos;
}

auto Lab::Impl::signals_step(std::string &why) -> bool {
	rang = false;
	if (parts.empty()) {
		return true;
	}
	const std::vector<Part> before = parts;
	const size_t unread = notices_read;
	const auto noticed = [this, unread](int level, const std::string &about, const std::string &contains) {
		for (size_t k = unread; k < notices.size(); ++k) {
			if (static_cast<int>(notices[k].level) >= level && (about.empty() || notices[k].item == about) && (contains.empty() || contains_text(notices[k].says, contains))) {
				return true;
			}
		}
		return false;
	};
	const int64_t ticks = sim->step_ticks();
	const SignalStep done = evaluate(parts, wires, rigs, [this](const Quantity &q) { return reading(q); }, static_cast<int64_t>(world().step()), ticks, noticed);
	for (Part &p : parts) { // a controller held at a limit short of its target (Stage 28)
		if (p.kind != PartKind::Controller || !p.tuned || !p.watching) {
			continue;
		}
		const std::optional<double> value = reading(p.quantity);
		const double e = value ? p.target - *value : 0.0;
		const bool all_on = p.level >= 1.0 - 1e-12 && p.kc * e > 0.0, none = p.level <= 1e-12 && p.kc * e < 0.0;
		p.pinned = all_on || none ? p.pinned + ticks : 0;
		if (p.pinned == 0) {
			p.pinned_said = false;
		} else if (p.pinned >= 60 * 60 * STEP_TICKS && !p.pinned_said && !trial) {
			p.pinned_said = true;
			note(Notice::Warning, p.id, p.id + " cannot hold " + label_of(p.quantity) + text_of(" at %.4g", p.target) + ": what it controls is " + (all_on ? "full on" : "off") +
							text_of(", and it reads %.4g", value ? *value : 0.0));
		}
	}
	notices_read = notices.size();
	for (size_t k = 0; k < parts.size() && k < before.size(); ++k) {
		if (parts[k].kind == PartKind::Timer && parts[k].own && !before[k].own) {
			note(Notice::Detail, parts[k].id, parts[k].id + " reached zero");
		}
	}
	for (const std::string &alarm : done.rang) {
		note(Notice::Event, alarm, alarm + " rang");
	}
	for (const std::string &writer : done.written) { // a writer's own notice: heard from the next step
		const Part &w = parts[static_cast<size_t>(find_part(writer))];
		note(static_cast<Notice::Level>(w.notice_level), w.quantity.item.empty() ? w.id : w.quantity.item, w.says.empty() ? w.id + " was signalled" : w.says);
	}
	std::vector<std::string> failing;
	if (check) {
		failing = check_G2(parts, wires, before);
		if (failing.empty()) {
			failing = check_G3(parts, wires, before);
		}
		if (failing.empty()) {
			failing = check_G4(parts, ticks);
		}
	}
	for (const RigAction &a : done.actions) {
		const Rig &rig = rigs[a.rig];
		if (a.follow) {
			// a controller's rig: the control follows it where it differs, and nobody notes each step (Stage 26)
			const std::optional<double> now = control_now(rig.item, rig.control);
			if (now && std::fabs(*now - a.value) > 1e-12) {
				set_control(rig.item, rig.control, a.value, rig.from);
			}
			continue;
		}
		if (set_control(rig.item, rig.control, a.value, rig.from)) {
			note(Notice::Detail, rig.item,
					rig.from + (rig.control == "valve" ? text_of(" set the valve of " + rig.item + " to %.0f%%", 100.0 * a.value)
									: rig.control == "stir" ? (a.value > 0.5 ? " started stirring " : " stopped stirring ") + rig.item
															: " reset " + rig.item));
		}
	}
	rang = !done.rang.empty();
	if (check && failing.empty()) {
		failing = check_G1(controls, [this](const std::string &item_id, const std::string &control) { return control_now(item_id, control); });
	}
	if (!failing.empty()) {
		broken = true;
		why = "an invariant failed: " + failing[0];
		return false;
	}
	return true;
}

auto Lab::Impl::setting_of(const std::string &control, const json &j, std::optional<double> &out, std::string &why) -> bool {
	if (j.is_null()) {
		out.reset(); // leave it as it is
		return true;
	}
	if (control == "stir" && (j.is_boolean() || (j.is_string() && (j == "stir" || j == "stop")))) {
		out = (j.is_boolean() ? j.get<bool>() : j == "stir") ? 1.0 : 0.0;
		return true;
	}
	if ((control == "valve" || control == "cap") && j.is_number() && j.get<double>() >= 0.0 && j.get<double>() <= 1.0) {
		out = j.get<double>();
		return true;
	}
	if (control == "reset" && ((j.is_boolean() && j.get<bool>()) || j == "reset")) {
		out = 1.0;
		return true;
	}
	why = "a " + control + " is set " + (control == "stir" ? "to true (stir) or false (stop)" : control == "valve" ? "between 0 and 1" : "to true (reset)") + ", or null to leave it";
	return false;
}

auto Lab::Impl::part(const json &c, const char *key, std::optional<PartKind> kind, int &index, std::string &why) const -> bool {
	if (!c.contains(key) || !c.at(key).is_string()) {
		why = std::string("the command needs \"") + key + "\"";
		return false;
	}
	const std::string id = c.at(key).get<std::string>();
	index = find_part(id);
	if (index < 0) {
		why = "there is no part \"" + id + "\" on the bench";
		return false;
	}
	if (kind && parts[static_cast<size_t>(index)].kind != *kind) {
		why = "\"" + id + "\" is not a " + part_kind_name(*kind);
		return false;
	}
	return true;
}

namespace {

// (Stage 177) the signals as the save wrote them by hand, until their records: LAB_SAVE_COMPARE holds the records to it
json links_json_by_hand(const std::vector<Part> &parts, const std::vector<Wire> &wires, const std::vector<Rig> &rigs, bool exact) {
	static const char *const OPS[] = { "above", "below", "at_least", "at_most", "reaches", "between", "outside" };
	const auto num = [exact](double v) { return exact ? json(bits(v)) : json(v); };
	const auto maybe = [&](const std::optional<double> &v) { return v ? num(*v) : json(nullptr); };
	json out;
	json list = json::array();
	for (const Part &p : parts) {
		json j{ { "id", p.id }, { "kind", part_kind_name(p.kind) }, { "at", { p.col, p.row } }, { "in", p.in }, { "own", p.own }, { "out", p.out } };
		if (p.kind == PartKind::Circuit) {
			j["inner"] = { p.inner_w, p.inner_h };
		}
		if (p.kind == PartKind::Notice || p.kind == PartKind::Writer) {
			j["level"] = level_name(static_cast<Notice::Level>(p.notice_level));
			j["about"] = p.quantity.item;
		}
		if (p.kind == PartKind::Writer) {
			j["says"] = p.says;
			if (p.writes != 0) {
				j["writes"] = writes_name(p.writes);
			}
		}
		if (p.kind == PartKind::Notice && (!p.contains.empty() || p.hold != STEP_TICKS || p.held != 0)) { // Stage 28
			j["contains"] = p.contains;
			j["hold"] = time_json(p.hold);
			j["held"] = time_json(p.held);
		}
		if (p.kind == PartKind::Controller) {
			j["watching"] = p.watching;
			j["quantity"] = { { "item", p.quantity.item }, { "what", p.quantity.what }, { "measure", p.quantity.measure } };
			j["target"] = num(p.target);
			j["speed"] = p.speed;
			j["tuned"] = p.tuned;
			j["process"] = { num(p.gain), num(p.tau), num(p.theta) };
			j["gains"] = { num(p.kc), num(p.ti) };
			j["period"] = time_json(p.period);
			j["state"] = { num(p.integral), num(p.level), num(p.duty) };
			j["pwm"] = { time_json(p.phase), time_json(p.on_ticks) };
			j["pulse"] = p.pulse;
			if (p.tuned) { // Stage 28: what it was tuned on, and how long it has been held at a limit
				j["basis"] = { num(p.basis_g), num(p.basis_cp), p.basis_has };
				j["pinned"] = { time_json(p.pinned), p.pinned_said };
			}
		} else if (p.kind == PartKind::Monitor) {
			j["watching"] = p.watching;
			j["quantity"] = { { "item", p.quantity.item }, { "what", p.quantity.what }, { "measure", p.quantity.measure } };
			j["compare"] = OPS[static_cast<int>(p.comparison.op)];
			j["values"] = { num(p.comparison.a), num(p.comparison.b) };
			j["last"] = maybe(p.last);
		} else if (p.kind == PartKind::Timer) {
			j["preset"] = time_json(p.preset);
			j["left"] = time_json(p.left);
		} else {
			j["ringing"] = p.ringing;
			j["rang_at"] = p.rang_at;
		}
		list.push_back(j);
	}
	out["parts"] = list;
	json w = json::array();
	for (const Wire &x : wires) {
		w.push_back({ { "from", x.from }, { "to", x.to } });
	}
	out["wires"] = w;
	json r = json::array();
	for (const Rig &x : rigs) {
		r.push_back({ { "from", x.from }, { "item", x.item }, { "control", x.control }, { "change", x.change }, { "on", maybe(x.on) }, { "off", maybe(x.off) }, { "any", maybe(x.any) },
				{ "seen", x.seen } });
		if (x.follow) {
			r.back()["follow"] = true;
		}
	}
	out["rigs"] = r;
	return out;
}

// (Stage 177) and as the save read them by hand
bool links_from_by_hand(const json &j, std::vector<Part> &parts, std::vector<Wire> &wires, std::vector<Rig> &rigs, std::string &why) {
	const auto exact = [&](const json &v, double &out) { return from_bits(v, out) || (why = "the save's signals hold a number that is not one", false); };
	const auto maybe = [&](const json &v, std::optional<double> &out) {
		if (v.is_null()) {
			out.reset();
			return true;
		}
		double d = 0.0;
		if (!exact(v, d)) {
			return false;
		}
		out = d;
		return true;
	};
	for (const json &x : j.at("parts")) {
		Part p;
		p.id = x.at("id").get<std::string>();
		if (!part_kind_of(x.at("kind").get<std::string>(), p.kind)) {
			why = "the save holds a part of no kind";
			return false;
		}
		p.col = x.at("at").at(0).get<int>();
		p.row = x.at("at").at(1).get<int>();
		p.in = x.value("in", std::string());
		if (x.contains("inner")) {
			p.inner_w = x.at("inner").at(0).get<int>();
			p.inner_h = x.at("inner").at(1).get<int>();
		}
		if (p.kind == PartKind::Notice || p.kind == PartKind::Writer) {
			Notice::Level level = Notice::Warning;
			level_of(x.value("level", std::string("warning")), level);
			p.notice_level = static_cast<int>(level);
			p.quantity.item = x.value("about", std::string());
			p.says = x.value("says", std::string());
			writes_of(x.value("writes", std::string("on")), p.writes);
			p.contains = x.value("contains", std::string());
			p.hold = x.contains("hold") ? time_from(x.at("hold")) : STEP_TICKS;
			p.held = x.contains("held") ? time_from(x.at("held")) : 0;
		}
		p.own = x.at("own").get<bool>();
		p.out = x.at("out").get<bool>();
		if (p.kind == PartKind::Controller) {
			p.watching = x.at("watching").get<bool>();
			const json &q = x.at("quantity");
			p.quantity = Quantity{ q.at("item").get<std::string>(), q.at("what").get<std::string>(), q.at("measure").get<std::string>() };
			p.speed = x.at("speed").get<int>();
			p.tuned = x.at("tuned").get<bool>();
			p.period = time_from(x.at("period"));
			p.phase = time_from(x.at("pwm").at(0));
			p.on_ticks = time_from(x.at("pwm").at(1));
			p.pulse = x.at("pulse").get<bool>();
			if (x.contains("basis") && (!exact(x.at("basis").at(0), p.basis_g) || !exact(x.at("basis").at(1), p.basis_cp))) {
				why = "the save holds a controller that cannot be read";
				return false;
			}
			p.basis_has = x.contains("basis") ? x.at("basis").at(2).get<uint64_t>() : 0;
			p.pinned = x.contains("pinned") ? time_from(x.at("pinned").at(0)) : 0;
			p.pinned_said = x.contains("pinned") && x.at("pinned").at(1).get<bool>();
			if (!exact(x.at("target"), p.target) || !exact(x.at("process").at(0), p.gain) || !exact(x.at("process").at(1), p.tau) || !exact(x.at("process").at(2), p.theta) ||
					!exact(x.at("gains").at(0), p.kc) || !exact(x.at("gains").at(1), p.ti) || !exact(x.at("state").at(0), p.integral) || !exact(x.at("state").at(1), p.level) ||
					!exact(x.at("state").at(2), p.duty)) {
				why = why.empty() ? "the save holds a controller that cannot be read" : why;
				return false;
			}
		} else if (p.kind == PartKind::Monitor) {
			p.watching = x.at("watching").get<bool>();
			const json &q = x.at("quantity");
			p.quantity = Quantity{ q.at("item").get<std::string>(), q.at("what").get<std::string>(), q.at("measure").get<std::string>() };
			if (!op_of(x.at("compare").get<std::string>(), p.comparison.op) || !exact(x.at("values").at(0), p.comparison.a) || !exact(x.at("values").at(1), p.comparison.b) ||
					!maybe(x.at("last"), p.last)) {
				why = why.empty() ? "the save holds a monitor that cannot be read" : why;
				return false;
			}
		} else if (p.kind == PartKind::Timer) {
			p.preset = time_from(x.at("preset"));
			p.left = time_from(x.at("left"));
		} else {
			p.ringing = x.at("ringing").get<bool>();
			p.rang_at = x.at("rang_at").get<int64_t>();
		}
		parts.push_back(p);
	}
	for (const json &x : j.at("wires")) {
		wires.push_back(Wire{ x.at("from").get<std::string>(), x.at("to").get<std::string>() });
	}
	for (const json &x : j.at("rigs")) {
		Rig r;
		r.from = x.at("from").get<std::string>();
		r.item = x.at("item").get<std::string>();
		r.control = x.at("control").get<std::string>();
		r.change = x.at("change").get<bool>();
		r.seen = x.at("seen").get<bool>();
		r.follow = x.value("follow", false);
		if (!maybe(x.at("on"), r.on) || !maybe(x.at("off"), r.off) || !maybe(x.at("any"), r.any)) {
			return false;
		}
		rigs.push_back(r);
	}
	return true;
}

json controls_by_hand(const std::vector<ControlSetting> &controls, bool exact) {
	json k = json::array();
	for (const ControlSetting &x : controls) {
		k.push_back({ { "item", x.item }, { "control", x.control }, { "value", exact ? json(bits(x.value)) : json(x.value) }, { "by", x.by }, { "step", x.step } });
		put_ticks(k.back(), x.step, x.ticks); // (Stage 117: only where the clock is not its steps')
	}
	return k;
}

template <class T>
json records_json(const std::vector<T> &list, const state::Record<T> &record, const state::Ctx &ctx) {
	json out = json::array();
	for (const T &x : list) {
		json o = json::object();
		record.write(x, o, ctx);
		out.push_back(std::move(o));
	}
	return out;
}

template <class T>
bool records_from(const json &j, std::vector<T> &list, const state::Record<T> &record, std::string &why) {
	if (!j.is_array()) {
		why = std::string("the save's ") + record.name() + "s are not a list";
		return false;
	}
	for (const json &o : j) {
		T x;
		if (!o.is_object() || !record.read(o, x, state::Ctx{}, why)) {
			why = why.empty() ? std::string("the save holds a ") + record.name() + " that cannot be read" : why;
			return false;
		}
		list.push_back(std::move(x));
	}
	return true;
}

[[noreturn]] void differs(const char *what, const json &record, const json &hand) {
	std::fprintf(stderr, "LAB_SAVE_COMPARE: %s: the records\n%s\nthe hand\n%s\n", what, record.dump().c_str(), hand.dump().c_str());
	std::abort();
}

} // namespace

auto Lab::Impl::signals_json(bool exact) const -> json {
	json out = links_json(parts, wires, rigs, exact);
	json k = records_json(controls, state::control_record(), state::Ctx{ 1, exact });
	if (state::save_compare() && k != controls_by_hand(controls, exact)) {
		differs("controls", k, controls_by_hand(controls, exact));
	}
	out["controls"] = k;
	out["made"] = json::array();
	for (const int64_t n : made) {
		out["made"].push_back(n);
	}
	return out;
}

auto Lab::Impl::links_json(const std::vector<Part> &parts, const std::vector<Wire> &wires, const std::vector<Rig> &rigs, bool exact) -> json {
	const state::Ctx ctx{ 1, exact };
	json out;
	out["parts"] = records_json(parts, state::part_record(), ctx);
	out["wires"] = records_json(wires, state::wire_record(), ctx);
	out["rigs"] = records_json(rigs, state::rig_record(), ctx);
	if (state::save_compare() && out != links_json_by_hand(parts, wires, rigs, exact)) {
		differs("signals", out, links_json_by_hand(parts, wires, rigs, exact));
	}
	return out;
}

auto Lab::Impl::signals_from(const json &j, std::string &why) -> bool {
	if (!links_from(j, parts, wires, rigs, why)) {
		return false;
	}
	const size_t had = controls.size();
	if (!records_from(j.at("controls"), controls, state::control_record(), why)) {
		return false;
	}
	if (state::save_compare()) {
		std::vector<ControlSetting> hand;
		for (const json &x : j.at("controls")) {
			ControlSetting k;
			k.item = x.at("item").get<std::string>();
			k.control = x.at("control").get<std::string>();
			k.by = x.at("by").get<std::string>();
			k.step = x.at("step").get<int64_t>();
			k.ticks = ticks_from(x, k.step);
			from_bits(x.at("value"), k.value);
			hand.push_back(k);
		}
		if (!std::equal(hand.begin(), hand.end(), controls.begin() + static_cast<std::ptrdiff_t>(had), controls.end())) {
			differs("controls read", records_json(controls, state::control_record(), state::Ctx{}), records_json(hand, state::control_record(), state::Ctx{}));
		}
	}
	for (size_t k = 0; k < static_cast<size_t>(PART_KINDS) && k < j.at("made").size(); ++k) {
		made[k] = j.at("made").at(k).get<int64_t>();
	}
	return true;
}

auto Lab::Impl::links_from(const json &j, std::vector<Part> &parts, std::vector<Wire> &wires, std::vector<Rig> &rigs, std::string &why) -> bool {
	const size_t p0 = parts.size(), w0 = wires.size(), r0 = rigs.size();
	if (!records_from(j.at("parts"), parts, state::part_record(), why) || !records_from(j.at("wires"), wires, state::wire_record(), why) ||
			!records_from(j.at("rigs"), rigs, state::rig_record(), why)) {
		return false;
	}
	if (state::save_compare()) {
		std::vector<Part> hp;
		std::vector<Wire> hw;
		std::vector<Rig> hr;
		std::string hand_why;
		const bool read = links_from_by_hand(j, hp, hw, hr, hand_why);
		const std::vector<Part> rp(parts.begin() + static_cast<std::ptrdiff_t>(p0), parts.end());
		const std::vector<Wire> rw(wires.begin() + static_cast<std::ptrdiff_t>(w0), wires.end());
		const std::vector<Rig> rr(rigs.begin() + static_cast<std::ptrdiff_t>(r0), rigs.end());
		if (!read || hp != rp || hw != rw || hr != rr) {
			differs("signals read", links_json(rp, rw, rr, true), read ? links_json_by_hand(hp, hw, hr, true) : json(hand_why));
		}
	}
	return true;
}

} // namespace lab
