#include "lab/signals.hpp"

#include "lab/conditions.hpp"

#include <algorithm>
#include <cmath>

namespace lab {

const char *part_kind_name(PartKind kind) {
	switch (kind) {
		case PartKind::Timer:
			return "timer";
		case PartKind::Monitor:
			return "monitor";
		case PartKind::Alarm:
			return "alarm";
		case PartKind::Circuit:
			return "circuit";
		case PartKind::Notice:
			return "notice";
		case PartKind::Writer:
			return "writer";
		case PartKind::Controller:
			return "controller";
	}
	return "?";
}

bool part_kind_of(std::string_view name, PartKind &kind) {
	for (int k = 0; k < PART_KINDS; ++k) {
		if (name == part_kind_name(static_cast<PartKind>(k))) {
			kind = static_cast<PartKind>(k);
			return true;
		}
	}
	return false;
}

bool senses(PartKind kind) {
	return kind == PartKind::Monitor || kind == PartKind::Controller;
}

bool sends(PartKind kind) {
	return kind != PartKind::Alarm && kind != PartKind::Writer && kind != PartKind::Circuit;
}

namespace {

const Part *part_of(const std::vector<Part> &parts, const std::string &id) {
	for (const Part &p : parts) {
		if (p.id == id) {
			return &p;
		}
	}
	return nullptr;
}

// any input on, and whether there is one
void inputs_of(const std::string &id, const std::vector<Wire> &wires, const std::vector<Part> &before, bool &any_input, bool &any_on) {
	any_input = any_on = false;
	for (const Wire &w : wires) {
		if (w.to != id) {
			continue;
		}
		any_input = true;
		const Part *from = part_of(before, w.from);
		any_on = any_on || (from != nullptr && from->out);
	}
}

} // namespace

bool enabled(const std::string &id, const std::vector<Wire> &wires, const std::vector<Part> &before) {
	bool any_input = false, any_on = false;
	inputs_of(id, wires, before, any_input, any_on);
	return !any_input || any_on;
}

void retune(Part &c, bool tuned) {
	c.tuned = tuned;
	c.integral = c.level = c.duty = 0.0;
	c.phase = c.on_ticks = 0;
	c.pulse = false;
	if (!tuned) {
		c.kc = c.ti = 0.0;
		c.period = 0;
	}
}

void reset(Part &timer) {
	timer.left = timer.preset;
	timer.own = false;
	timer.out = false;
}

const char *writes_name(int writes) {
	static const char *const NAMES[] = { "on", "off", "change" };
	return NAMES[writes >= 0 && writes <= 2 ? writes : 0];
}

bool writes_of(std::string_view name, int &writes) {
	for (int k = 0; k < 3; ++k) {
		if (name == writes_name(k)) {
			writes = k;
			return true;
		}
	}
	return false;
}

SignalStep evaluate(std::vector<Part> &parts, const std::vector<Wire> &wires, std::vector<Rig> &rigs, const QuantityReader &read, int64_t step, int64_t ticks, const NoticeReader &noticed) {
	SignalStep out;
	const std::vector<Part> before = parts;
	for (Part &p : parts) {
		bool any_input = false, any_on = false;
		inputs_of(p.id, wires, before, any_input, any_on);
		const bool on = !any_input || any_on;
		switch (p.kind) {
			case PartKind::Monitor: {
				std::optional<double> value;
				if (p.watching) {
					value = read(p.quantity);
				}
				p.own = value.has_value() && meets(p.comparison, *value, p.last);
				p.last = value;
				p.out = p.own && on;
				break;
			}
			case PartKind::Timer:
				p.left = p.left > ticks ? p.left - ticks : 0;
				p.own = p.left == 0;
				p.out = p.own && on;
				break;
			case PartKind::Alarm: {
				const bool was = p.own;
				p.own = any_on; // an alarm with no input never rings
				if (p.own && !was) {
					p.ringing = true;
					p.rang_at = step;
					out.rang.push_back(p.id);
				}
				p.out = false;
				break;
			}
			case PartKind::Circuit:
				p.own = p.out = false; // what is in it signals
				break;
			case PartKind::Notice:
				// a notice heard sets its hold going; it is on while the hold lasts (Stage 28)
				if (noticed && noticed(p.notice_level, p.quantity.item, p.contains)) {
					p.held = p.hold > 0 ? p.hold : 1;
				}
				p.own = p.held > 0;
				p.held = p.held > ticks ? p.held - ticks : 0;
				p.out = p.own && on;
				break;
			case PartKind::Writer: {
				const bool was = p.own;
				p.own = any_on; // a writer with no input never writes
				const bool rose = p.own && !was, fell = !p.own && was;
				if ((p.writes == 0 && rose) || (p.writes == 1 && fell) || (p.writes == 2 && (rose || fell))) {
					out.written.push_back(p.id);
				}
				p.out = false;
				break;
			}
			case PartKind::Controller: {
				// PI, from what it senses now (§13.3, Stage 26); nothing while it is not let, unset or untuned, and
				// it starts again from nothing
				const std::optional<double> value = p.watching && p.tuned && on ? read(p.quantity) : std::nullopt;
				if (!value || !(p.ti > 0.0)) {
					p.integral = 0.0;
					p.level = 0.0;
				} else {
					const double e = p.target - *value;
					const double wanted = p.kc * (e + p.integral / p.ti);
					// no wind-up: the integral grows only while the level is not held at a limit it would pass
					if (!((wanted >= 1.0 && p.kc * e > 0.0) || (wanted <= 0.0 && p.kc * e < 0.0))) {
						p.integral += e * seconds_of_ticks(ticks);
					}
					p.level = std::clamp(p.kc * (e + p.integral / p.ti), 0.0, 1.0);
				}
				// its PWM: each period on for its level at the period's start, a step on while its middle is within
				// it (Stage 115: in ticks; at steps of 1/60 s as it was, a step on while its place was under the
				// rounded share)
				if (p.period > 0) {
					if (p.phase <= 0 || p.phase >= p.period) {
						p.phase = 0;
						p.duty = p.level;
						p.on_ticks = std::llround(p.duty * static_cast<double>(p.period));
					}
					p.pulse = 2 * p.phase + ticks <= 2 * p.on_ticks;
					p.phase += ticks;
				} else {
					p.pulse = false;
				}
				p.own = p.level > 0.0;
				p.out = p.own && on;
				break;
			}
		}
	}
	// a rig is an input too: it reads its source's signal as it was at the end of the step before
	for (size_t r = 0; r < rigs.size(); ++r) {
		Rig &rig = rigs[r];
		const Part *source = part_of(before, rig.from);
		if (rig.follow) {
			// a controller's: its level, or its PWM, as it was at the end of the step before, every step
			if (source != nullptr && source->kind == PartKind::Controller) {
				out.actions.push_back(RigAction{ r, rig.control == "valve" || rig.control == "cap" ? source->level : source->pulse ? 1.0 : 0.0, true });
			}
			continue;
		}
		const bool now = source != nullptr && source->out;
		if (now == rig.seen) {
			continue;
		}
		rig.seen = now;
		const std::optional<double> setting = rig.change ? rig.any : now ? rig.on : rig.off;
		if (setting) {
			out.actions.push_back(RigAction{ r, *setting });
		}
	}
	return out;
}

std::vector<std::string> check_G2(const std::vector<Part> &parts, const std::vector<Wire> &wires, const std::vector<Part> &before) {
	std::vector<std::string> broken;
	for (const Part &p : parts) {
		const bool expected = sends(p.kind) && p.own && enabled(p.id, wires, before);
		if (p.out != expected) {
			broken.push_back("G2: the signal of \"" + p.id + "\" is not its own condition while its inputs let it");
		}
	}
	return broken;
}

std::vector<std::string> check_G3(const std::vector<Part> &parts, const std::vector<Wire> &wires, const std::vector<Part> &before) {
	std::vector<std::string> broken;
	for (const Part &p : parts) {
		if (p.kind != PartKind::Controller) {
			continue;
		}
		const bool may = p.watching && p.tuned && enabled(p.id, wires, before);
		if (!(p.level >= 0.0 && p.level <= 1.0) || (!may && p.level != 0.0) || p.own != (p.level > 0.0)) {
			broken.push_back("G3: the level of \"" + p.id + "\" is not within 0 and 1, or not 0 while it may not act");
		}
	}
	return broken;
}

std::vector<std::string> check_G4(const std::vector<Part> &parts, int64_t ticks) {
	std::vector<std::string> broken;
	for (const Part &p : parts) {
		if (p.kind != PartKind::Controller || p.period <= 0) {
			continue;
		}
		const int64_t was = p.phase - ticks; // the last step's place in the period
		if (p.on_ticks != std::llround(p.duty * static_cast<double>(p.period)) || p.pulse != (2 * was + ticks <= 2 * p.on_ticks) || was < 0 || was >= p.period) {
			broken.push_back("G4: the PWM of \"" + p.id + "\" is not its level at its period's start");
		}
	}
	return broken;
}

std::vector<std::string> check_G1(const std::vector<ControlSetting> &settings, const std::function<std::optional<double>(const std::string &, const std::string &)> &now) {
	std::vector<std::string> broken;
	for (const ControlSetting &s : settings) {
		if (s.control == "reset") {
			continue; // an event, not a state
		}
		const std::optional<double> v = now(s.item, s.control);
		if (v && std::fabs(*v - s.value) > 1e-12) {
			broken.push_back("G1: the " + s.control + " of \"" + s.item + "\" is not as " + s.by + " last set it");
		}
	}
	return broken;
}

} // namespace lab
