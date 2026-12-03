// the view's mapping, probes' readings, the readout, the editor's and the panel's paint (Stage 121: ui.cpp split by area, docs/TDD_121_UI_SPLIT.md; GAME_SPEC §13)
#include "ui_impl.hpp"

namespace lab {

auto Ui::Impl::at_view(const std::vector<OpticsBody> &bodies) const -> std::vector<OpticsBody> {
	relays_at_view.clear();
	std::vector<OpticsBody> out;
	out.reserve(bodies.size());
	const float scale = vw.scale;
	for (OpticsBody b : bodies) {
		b.x = sx(b.x);
		b.y = sy(b.y);
		b.w *= scale;
		b.h *= scale;
		b.x0 = sx(b.x0);
		b.y0 = sy(b.y0);
		b.x1 = sx(b.x1);
		b.y1 = sy(b.y1);
		b.pivot_x = sx(b.pivot_x);
		b.pivot_y = sy(b.pivot_y);
		if (b.shape != OpticsBody::Grating) {
			b.size *= scale; // (a grating's is its ruling's pitch, in nanometres)
		}
		b.dash *= scale;
		b.depth *= scale; // (Stage 83: pixels away from the eye)
		if (b.relay != nullptr) {
			// a sensor's display (Stage 48): its frame where the view puts it
			relays_at_view.push_back(*b.relay);
			relays_at_view.back().frame_x = sx(b.relay->frame_x);
			relays_at_view.back().frame_y = sy(b.relay->frame_y);
			b.relay = &relays_at_view.back();
		}
		out.push_back(b); // (Stage 46: every body, on the screen or off it: a sensor's frame may be anywhere in the room)
	}
	return out;
}

auto Ui::Impl::clip_rectangles() -> void {
	std::vector<float> kept;
	std::vector<int> bodies_kept;
	std::vector<int32_t> groups_kept;
	for (size_t k = 0; k + 3 < scene.rectangles.size(); k += 4) {
		const float l = std::max(scene.rectangles[k], std::floor(ROOM.x)), t = std::max(scene.rectangles[k + 1], std::floor(ROOM.y));
		const float r = std::min(scene.rectangles[k + 2], std::ceil(ROOM.x + ROOM.w)), b = std::min(scene.rectangles[k + 3], std::ceil(ROOM.y + ROOM.h));
		if (r > l && b > t) {
			kept.insert(kept.end(), { l, t, r, b });
			bodies_kept.push_back(scene.rectangle_bodies[k / 4]);
			groups_kept.push_back(k / 4 < scene.rectangle_groups.size() ? scene.rectangle_groups[k / 4] : 0);
		}
	}
	scene.rectangles = kept;
	scene.rectangle_bodies = bodies_kept;
	scene.rectangle_groups = groups_kept; // (Stage 114)
}

auto Ui::Impl::read_probes(const std::vector<OpticsBody> &bodies, size_t probes_from, size_t probes_to, const OpticsRoom &room) -> void {
	std::vector<int> showing, cams;
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		if (view.items[static_cast<size_t>(i)].kind == "viewer" && view.items[static_cast<size_t>(i)].place == "bench") {
			showing.push_back(i); // (switched on: on the bench)
		}
		if (view.items[static_cast<size_t>(i)].kind == "thermal" && view.items[static_cast<size_t>(i)].place == "bench") {
			cams.push_back(i); // a thermal camera (Stage 48), switched on
		}
	}
	if (showing.empty() && cams.empty()) {
		return;
	}
	const double now = clock_ms();
	bool moved_any = false;
	std::vector<std::pair<float, float>> at;
	for (const int i : showing) {
		float x = 0, y = 0;
		probe_point(i, x, y);
		at.emplace_back(x, y);
		const Spectrometer &p = viewers[id(i)].probe;
		moved_any = moved_any || x != p.x() || y != p.y();
	}
	if (moved_any || now - reading_ms >= READING_EVERY_MS || reading.table.empty()) {
		std::vector<OpticsBody> seen;
		seen.reserve(bodies.size());
		for (size_t k = 0; k < bodies.size(); ++k) {
			if (k < probes_from || k >= probes_to) {
				seen.push_back(bodies[k]);
			}
		}
		optics_compose(reading, room, seen);
		reading_ms = now;
	}
	// (the time is the rays' own, from when the scene they read is made: a sweep of every nanometre first, whatever
	// the time, so a probe carried shows the whole spectrum at every frame)
	const double start = clock_ms();
	for (size_t n = 0; n < showing.size(); ++n) {
		ViewerState &st = viewers[id(showing[n])];
		st.probe.aim(reading, at[n].first, at[n].second, PROBE_RADIUS_PX);
		const double share = start + PROBE_BUDGET_MS * static_cast<double>(n + 1) / static_cast<double>(showing.size());
		int read = st.probe.read(reading, SPECTRUM_NM);
		read += st.probe.read(reading, PROBE_RAYS_MOST / static_cast<int64_t>(showing.size()) - SPECTRUM_NM, [&] { return clock_ms() < share; });
		if (read > 0 || !st.plotted) {
			plot_spectrum(st.probe.curve(), st.probe.read_count(), st.picture);
			st.plotted = true;
		}
	}
	for (const int i : cams) {
		camera_read(i); // a step of each camera's search (Stage 48)
	}
}

auto Ui::Impl::paint_readout() -> void {
	if (report_active()) {
		paint_report(); // (Stage 54) in place of the readout, once a tutorial with a report is complete
		return;
	}
	if (predict_shown()) {
		paint_predict(); // (Stage 55) in place of the readout, until the predictions are made
		return;
	}
	float y = tutorial ? TUTOR.y + TUTOR.h + 30 : READOUT.y + 30;
	const auto row = [&](const std::string &s, uint32_t color = INK, float size = 17) {
		text(READOUT.x + 16, y, s, color, size);
		y += size + 8;
	};
	outline(READOUT, GRID, 1);
	row(view.conserved ? "every element, mass and energy: unchanged" : "THE TOTALS MOVED", view.conserved ? rgba(120, 200, 140) : rgba(240, 90, 90));
	row(text_of("world: %.3f g, %.3f kJ", view.mass_g, view.energy_j / 1000.0), DIM, 15);
	y += 10;
	const int showing = drag >= 0 ? drag : selected >= 0 ? selected : hover;
	if (showing >= 0 && is_part(showing)) {
		const ItemView &v = view.items[static_cast<size_t>(showing)];
		const Part &p = v.part;
		row(v.kind == "circuit" ? v.id + ": a circuit" : v.id + (p.out ? ": signalling" : ": quiet"), p.out ? GOOD : INK, 20);
		if (v.kind == "monitor") {
			row(p.watching ? label(view, p.quantity) + " " + op_name(p.comparison.op) + " " + shown(p.quantity, p.comparison.a) +
							(two_values(p.comparison.op) ? " and " + shown(p.quantity, p.comparison.b) : "")
						   : "watches nothing yet: edit it",
					DIM, 15);
			row(p.watching ? "now " + shown(p.quantity, now(p.quantity)) : "", DIM, 15);
		} else if (v.kind == "controller") {
			// what it holds, at what, how far it has it; and what its trial found (§13.3, Stage 26)
			row(p.watching ? label(view, p.quantity) + " held at " + shown(p.quantity, p.target) + ", " + SPEEDS_NAMED[std::clamp(p.speed, 0, 2)]
						   : "holds nothing yet: sense an item, then edit it",
					DIM, 15);
			row(!p.watching ? ""
					: p.tuned ? "now " + shown(p.quantity, now(p.quantity)) + text_of(", level %.0f%%; ", 100.0 * p.level) + text_of("gain %.3g, ", p.kc) + text_of("integral %.0f s", p.ti)
					: p.trying ? "now " + shown(p.quantity, now(p.quantity)) + "; trying what it controls, to tune itself"
							  : "now " + shown(p.quantity, now(p.quantity)) + "; untuned: rig it to a valve or stirring",
					DIM, 15);
		} else if (v.kind == "circuit") {
			int held = 0;
			for (const ItemView &o : view.items) {
				held += o.part.in == v.id ? 1 : 0;
			}
			row(text_of(held == 1 ? "holds %.0f part" : "holds %.0f parts", held) + (v.part.in.empty() ? "" : ", in " + v.part.in), DIM, 15);
			row(circuit_out(v.id) ? "something in it signals out of it" : "nothing in it signals out of it", DIM, 15);
		} else if (v.kind == "timer") {
			row(clock_text(seconds_of_ticks(p.left)) + " left of " + clock_text(seconds_of_ticks(p.preset)), DIM, 15);
			row(p.left == 0 ? "at zero: on until it is reset" : "", DIM, 15);
		} else if (v.kind == "notice" || v.kind == "writer") {
			const std::string level = level_name(static_cast<lab::Notice::Level>(p.notice_level));
			const std::string about = p.quantity.item.empty() ? (v.kind == "notice" ? "anything" : "itself") : p.quantity.item;
			const std::string a = level == "event" ? "an " : "a ";
			row(v.kind == "notice" ? "hears " + level + " notices and above, about " + about : "writes " + a + level + " notice about " + about + " when its input turns on", DIM, 15);
			row(v.kind == "writer" ? "\"" + (p.says.empty() ? v.id + " was signalled" : p.says) + "\"" : "", DIM, 15);
		} else {
			row(p.ringing ? "ringing: play on to answer it" : "rings when its input turns on", p.ringing ? WARN : DIM, 15);
			row("", DIM, 15);
		}
		const auto buttons = showing == selected ? part_buttons() : std::vector<std::pair<std::string, Rect>>{};
		for (const auto &[name, r] : buttons) {
			if (name == "part:edit" || name == "part:reset") {
				button(r, name == "part:edit" ? "edit" : "reset");
			}
		}
		y += 46;
		std::vector<std::string> inputs;
		for (const Wire &w : view.wires) {
			if (w.to == v.id) {
				inputs.push_back(w.from);
			}
		}
		std::string named = "inputs: ";
		for (size_t i = 0; i < inputs.size(); ++i) {
			named += (i > 0 ? ", " : "") + inputs[i];
		}
		if (v.kind != "circuit") {
			const bool takes = !sends(v.part.kind); // an alarm, a writer: its input turning on is what it acts on
			row(inputs.empty() ? (takes ? "no inputs: wire one in, or it never acts" : "no inputs: it signals freely")
							   : named + (takes ? " (any turning on sets it off)" : " (any on lets it signal)"),
					DIM, 15);
		}
		for (const Wire &w : view.wires) {
			if (w.from == v.id) {
				row("wired into " + w.to, INK, 15);
				y += 5;
			}
		}
		for (const Rig &r : view.rigs) {
			if (r.from == v.id) {
				const auto say = [&](const std::optional<double> &x) {
					return !x ? std::string("leave") : r.control == "valve" ? text_of("%.0f%%", 100.0 * *x) : r.control == "stir" ? (*x > 0.5 ? "stir" : "stop") : std::string("reset");
				};
				row(r.follow ? "rigged to " + r.item + "'s " + r.control + (r.control == "valve" ? ": it follows the level" : ": by PWM, on for the level's share")
							 : "rigged to " + r.item + "'s " + r.control + ": " + (r.change ? "on a change " + say(r.any) : "on " + say(r.on) + ", off " + say(r.off)),
						INK, 15);
				y += 5;
			}
		}
		for (const auto &[name, r] : buttons) {
			if (name.rfind("part:unwire:", 0) == 0 || name.rfind("part:unrig:", 0) == 0) {
				button(r, " x");
			}
		}
	} else if (showing >= 0) {
		const ItemView &v = view.items[static_cast<size_t>(showing)];
		row(v.id + " (" + v.kind + (v.condenser ? ", condenser" : "") + ", " + v.place + ")", INK, 20);
		// its controls, while it is selected (GAME_SPEC §13.1: not on the bench)
		Rect control;
		if (valve_rect(showing, control)) {
			const bool tuned = v.kind == "spectrophotometer";
			const double open = v.kind == "burner" ? v.valve : tuned ? nm_share(v.nm) : v.cap;
			text(READOUT.x + 16, control.y + 15, v.kind == "burner" ? (v.lamp.empty() ? "valve" : "power") : tuned ? "nm" : has_outlet(v) ? "tap" : "cap", INK, 16); // (Stage 85: a lamp's power)
			rect_fill(control, BUTTON);
			const float knob = control.x + control.w * static_cast<float>(open);
			rect_fill(Rect{ control.x, control.y, knob - control.x, control.h }, BUTTON_ON);
			rect_fill(Rect{ knob - 4, control.y - 4, 8, control.h + 8 }, INK);
			text(control.x + control.w + 12, control.y + 15, tuned ? text_of("%.0f nm", v.nm) : text_of("%.0f%%", 100.0 * open), DIM, 15);
			y += 42;
			for (const auto &[name, b] : spectro_buttons(showing)) {
				const bool on = v.holder_c.has_value();
				button(b, name == "blank" ? "blank" : name == "-" ? "-1" : name == "+" ? "+1" : name == "holder" ? (on ? text_of("holder %.0f C", *v.holder_c) : std::string("holder off")) : name == "h-" ? "-5" : "+5",
					name == "holder" && on, 15);
			}
			y += spectro_buttons(showing).empty() ? 0 : 52;
		} else if (stir_rect(showing, control)) {
			button(control, v.stirred ? "stirring" : "stir", v.stirred, 15);
			Rect screw;
			if (screw_rect(showing, screw)) {
				button(screw, v.screwed ? "cap on" : "cap off", v.screwed, 15);
			}
			if (Rect divider; divider_rect(showing, divider)) { // (Stage 112)
				button(divider, v.divider_mm > 0.0 ? "lift divider" : "divider", v.divider_mm > 0.0, 15);
			}
			y += 42;
		} else if (screw_rect(showing, control)) {
			button(control, v.chamber ? (v.screwed ? "stopcock shut" : "stopcock open") : v.screwed ? "cap on" : "cap off", v.screwed, 15);
			if (Rect pump; pump_rect(showing, pump)) { // (Stage 101) a bell jar's pump
				button(pump, v.pumping ? "pumping" : "pump", v.pumping, 15);
			}
			y += 42;
		}
		if (Rect lock; lock_rect(showing, lock)) { // (Stage 79) in the row of its stirring and its cap
			button(lock, v.plunger_locked ? "plunger locked" : "lock plunger", v.plunger_locked, 15);
			Rect other;
			if (!stir_rect(showing, other) && !screw_rect(showing, other)) {
				y += 42;
			}
		}
		for (const ControlSetting &c : view.controls) {
			if (c.item == v.id) {
				row(c.control + (c.control == "valve" ? text_of(" %.0f%%", 100.0 * c.value) : c.control == "cap" ? text_of(" %.0f%% open", 100.0 * c.value) : c.value > 0.5 ? " on" : " off") +
								", set by " + c.by +
								text_of(" at %.1f s", static_cast<double>(c.ticks) / TICKS_PER_SECOND),
						DIM, 14);
			}
		}
		if (v.kind == "thermal") {
			// a thermal camera (Stage 48): its controls, where its frame is, what it reads
			const std::vector<CameraButton> buttons = camera_buttons(showing);
			for (const CameraButton &b : buttons) {
				button(b.r, b.label, b.on, 14);
			}
			const ThermalSettings &t = v.thermal;
			if (!buttons.empty()) {
				const float y2 = readout_top() + 112, y3 = readout_top() + 148;
				text(READOUT.x + 16 + 40, y2 + 19, text_of("e %.2f", t.emissivity), INK, 15);
				text(READOUT.x + 16 + 230, y2 + 19, text_of("refl %.0f C", t.reflected_c.value_or(view.room_celsius)), INK, 15);
				if (t.locked) {
					text(READOUT.x + 16 + 118, y3 + 19, text_of("%.0f C", t.level_c), INK, 15);
					text(READOUT.x + 16 + 282, y3 + 19, text_of("+-%.0f", 0.5 * t.span_c), INK, 15);
				}
				y = std::max(y, y3 + 50);
			}
			row(framing == showing ? "its frame in hand: it reads where it is"
					: t.frame_room ? "its frame on the room" + text_of(", %.1f squares across, ", t.frame_x) + text_of("%.1f down", t.frame_y)
								   : "its frame over its screen: it sees what is behind it",
					DIM, 15);
			if (v.place != "bench") {
				row("off: put it on the bench to read", DIM, 15);
			} else if (const auto found = cameras.find(v.id); found != cameras.end() && found->second.last.done) {
				const CameraState &st = found->second;
				row(text_of("hottest %.1f C", st.hottest_c) + text_of(" at (%.0f, ", st.last.hottest.x) + text_of("%.0f)", st.last.hottest.y), rgba(255, 110, 90), 16);
				row(text_of("coldest %.1f C", st.coldest_c) + text_of(" at (%.0f, ", st.last.coldest.x) + text_of("%.0f)", st.last.coldest.y), rgba(110, 160, 255), 16);
				row(text_of("centre %.1f C", st.centre_c), INK, 16);
				row(text_of("shows %.1f", st.span.low_c) + text_of(" to %.1f C", st.span.high_c) + ", gain " + st.span.gain + (st.span.over ? (st.span.gain == "low" ? ", past 650 C" : ", past 150 C") : ""),
						st.span.over ? WARN : DIM, 15);
			} else {
				row("reading...", DIM, 15);
			}
		} else if (v.kind == "viewer") {
			// the spectral viewer (Stage 42): where its probe is, how much it has read, and the peak
			Rect home;
			if (probe_home_rect(showing, home)) {
				button(home, "probe home", false, 15);
				y += 42;
			}
			row(probing == showing ? "its probe in hand: reading where it is"
					: !v.probe_on.empty() ? "its probe on " + v.probe_on + text_of(", at %.2f across, ", v.probe_u) + text_of("%.2f down", v.probe_v)
					: v.probe_room		  ? "its probe on the room" + text_of(", %.2f squares across, ", v.probe_u) + text_of("%.2f down", v.probe_v)
										  : "its probe in its holder: take it up to read anything",
					DIM, 15);
			const auto found = viewers.find(v.id);
			if (found != viewers.end()) {
				const Spectrometer &p = found->second.probe;
				int least = PROBE_SAMPLES_MOST;
				for (const int c : p.counts()) {
					least = std::min(least, c);
				}
				const std::array<double, SPECTRUM_NM> c = p.curve();
				int peak = 0;
				for (int k = 1; k < SPECTRUM_NM; ++k) {
					peak = c[static_cast<size_t>(k)] > c[static_cast<size_t>(peak)] ? k : peak;
				}
				row(p.settled() ? "settled: every nanometre the mean of its rays over the disc"
								: text_of("read %.0f of 401 nm", p.read_count()) + text_of(", at least %.0f rays each", least),
						DIM, 15);
				if (p.read_count() > 0) {
					row(text_of("peak %.0f nm: ", SPECTRUM_FIRST_NM + peak) + text_of("%.3g mW/(sr m2 nm)", 1000.0 * radiance_of(c[static_cast<size_t>(peak)], peak)), DIM, 15);
					// (Stage 85) its lines: each nanometre that stands over its neighbours and three times over the light
					// three nanometres to either side, the brightest six, in order of wavelength
					std::vector<std::pair<double, int>> lines;
					for (int k = 3; k + 3 < SPECTRUM_NM; ++k) {
						const double here = c[static_cast<size_t>(k)];
						if (here >= c[static_cast<size_t>(k - 1)] && here > c[static_cast<size_t>(k + 1)] && here > 3.0 * std::max(c[static_cast<size_t>(k - 3)], c[static_cast<size_t>(k + 3)]) &&
								here > 0.01 * c[static_cast<size_t>(peak)]) {
							lines.emplace_back(here, k);
						}
					}
					std::sort(lines.rbegin(), lines.rend());
					lines.resize(std::min<size_t>(lines.size(), 6));
					std::sort(lines.begin(), lines.end(), [](const auto &a, const auto &b) { return a.second < b.second; });
					if (!lines.empty()) {
						std::string says = "lines at";
						for (size_t i = 0; i < lines.size(); ++i) {
							says += text_of(i == 0 ? " %.0f" : ", %.0f", SPECTRUM_FIRST_NM + lines[i].second);
						}
						row(says + " nm", INK, 15);
					}
				}
			}
		} else if (v.kind == "multimeter") {
			// (Stage 110) what it reads, and what its leads are clipped to
			row(v.place != "bench" ? "off: put it on the bench to read" : v.volts ? text_of("reads %.3f V", *v.volts) : "a lead off: it reads nothing", v.volts ? INK : DIM, 18);
			if (v.amps) {
				row(text_of("on its mA input: %.2f mA", 1000.0 * *v.amps), INK, 18); // (Stage 151)
			}
			for (const char *end : { "com", "v", "a" }) {
				std::string led;
				for (const auto &[a, b] : view.leads) {
					led = a == v.id + "." + end ? b : b == v.id + "." + end ? a : led;
				}
				row(std::string(end == std::string("a") ? "mA" : end) + (led.empty() ? ": click it, then an electrode or a jack, to plug a lead in" : ": led to " + led), DIM, 15);
			}
			const instruments::Multimeter m = instruments::multimeter();
			row(text_of("DC volts to %g V,", m.resolution_v) + text_of(" within %g %%", 100.0 * m.accuracy) + text_of(" + %d counts", m.counts), DIM, 14);
			row(text_of("DC mA to %g mA,", 1000.0 * m.resolution_a) + text_of(" within %g %%", 100.0 * m.accuracy_a) + text_of(" + %d counts", m.counts_a), DIM, 14);
		} else if (v.kind == "led" || v.kind == "resistor") {
			// (Stage 140) an LED, a resistor: the current through it, where its ends are led
			const bool led = v.kind == "led";
			const double ma = v.amps ? 1000.0 * *v.amps : 0.0;
			row(v.place != "bench" ? "put it on the bench to lead it" : led ? (ma > 0.001 ? text_of("lit: %.3f mA through it", ma) : std::string("dark: no current through it")) : text_of("%g ohm, ", v.ohms) + text_of("%.3f mA through it", ma), INK, 18);
			for (const Jack &j : jacks_of(v.kind, Rect{})) {
				std::string other;
				for (const auto &[a, b] : view.leads) {
					other = a == v.id + "." + j.name ? b : b == v.id + "." + j.name ? a : other;
				}
				row(std::string(j.name) + (other.empty() ? ": click it, then an electrode or a jack, to plug a lead in" : ": led to " + other), DIM, 15);
			}
			if (led) {
				const instruments::Led l = instruments::led();
				row(text_of("red, %.0f nm,", l.peak_nm) + text_of(" %.0f mcd at", l.mcd) + text_of(" %.0f mA", 1000.0 * l.test_a), DIM, 14);
			}
		} else if (v.kind == "supply") {
			// (Stage 151) a bench supply: what it is set to, what it reads back, its two buttons and what is typed
			Rect volts, amps;
			if (supply_rects(showing, volts, amps)) {
				button(volts, "set volts", false, 15);
				button(amps, "set amps", false, 15);
				y += 42;
				row(supply_text.empty() ? "type a number, then set volts or set amps" : "typed: " + supply_text, supply_text.empty() ? DIM : INK, 15);
			}
			row(v.place != "bench" ? "off: put it on the bench" : text_of("reads %.2f V, ", v.volts ? *v.volts : 0.0) + text_of("%.3f A", v.amps ? *v.amps : 0.0), INK, 18);
			row(text_of("set to %.2f V, ", v.set_volts) + text_of("its current held under %.3f A", v.set_amps), DIM, 15);
			for (const char *end : { "pos", "neg" }) {
				std::string led;
				for (const auto &[a, b] : view.leads) {
					led = a == v.id + "." + end ? b : b == v.id + "." + end ? a : led;
				}
				row(std::string(end == std::string("pos") ? "+" : "-") + (led.empty() ? ": click it, then an electrode or a jack, to plug a lead in" : ": led to " + led), DIM, 15);
			}
		} else if (v.kind == "electrode") {
			// (Stage 110) a rod of its metal, where it stands
			row(v.material + " rod" + (v.stands_in.empty() ? ": drag it into a vessel to stand it there" : " standing in " + v.stands_in), INK, 16);
		} else if (v.kind == "balance") {
			// a balance (Stage 50): its tare, what it reads, what is on it, what it states of itself
			Rect tare;
			if (tare_rect(showing, tare)) {
				button(tare, "tare", false, 15);
				y += 42;
			}
			const instruments::Balance *model = instruments::balance(v.model);
			const std::string says = model != nullptr ? instruments::display_text(*model, v.display_g, v.overload) : std::string();
			row(says.empty() ? "off: put it on the bench to weigh" : v.overload ? text_of("OL: past its %.0f g", v.capacity_g) : "reads " + says, v.overload ? WARN : INK, 18);
			row(v.under >= 0 ? "on its pan: " + view.items[static_cast<size_t>(v.under)].id : "set a vessel on its pan to weigh it", DIM, 15);
			std::string name = v.model;
			std::replace(name.begin(), name.end(), '_', '-');
			row(name + text_of(", to %g g", v.readability_g) + text_of(" up to %.0f g,", v.capacity_g) + text_of(" within %g g", v.linearity_g), DIM, 14);
		} else if (v.kind == "spectrophotometer") {
			// (Stage 55) what it reads, against what blank, what is in its well
			const bool on = v.place == "bench" || v.place == "under";
			row(!on ? "off: put it on the bench to read" : !v.blanked ? "no blank yet: a cuvette of the solvent in its well, then blank" : v.overload ? "OL: past its range of absorbance" : text_of("absorbance %.3f", *v.absorbance),
				on && v.blanked && !v.overload ? INK : DIM, 18);
			if (v.blanked && v.blank_nm != v.nm) {
				row(text_of("blanked at %.0f nm, set to ", v.blank_nm) + text_of("%.0f nm: blank again", v.nm), WARN, 15);
			}
			if (v.under >= 0) {
				// (Stage 56) and how warm it is, by its thermometer (by instruments) or as it is
				const ItemView &in = view.items[static_cast<size_t>(v.under)];
				const std::optional<double> warm = view.instruments ? in.read_c : std::optional<double>(in.celsius);
				row("in its well: " + in.id + (warm ? text_of(", %.1f C", *warm) : std::string()), DIM, 15);
			} else {
				row("carry a cuvette onto it to read", DIM, 15);
			}
			const spectro::Model &model = spectro::model();
			row(text_of("%.0f to ", model.first_nm) + text_of("%.0f nm,", model.last_nm) + text_of(" band %.0f nm,", model.band_nm) + text_of(" stray light %g%%", 100.0 * model.stray), DIM, 14);
		} else if (v.kind == "burner" && v.spirit) {
			// (Stage 124) a spirit burner: a match, its cap; its flame, what its bottle holds
			Rect light, snuff;
			if (spirit_rects(showing, light, snuff)) {
				button(light, "light", v.striking, 15);
				button(snuff, "cap", v.capped, 15);
				y += 42;
			}
			double fuel = 0.0;
			for (const SubstanceView &s : v.contents) {
				fuel += s.species == "ethanol" ? s.g : 0.0;
			}
			row(v.lit ? text_of("lit: its flame %.0f C", v.celsius) : v.capped ? std::string("capped") : std::string("out: strike a match to light it"));
			row(text_of("ethanol %.1f g in its bottle", fuel), DIM, 15);
		} else if (v.kind == "burner") {
			row(text_of("flame %.0f C, valve %.0f%%", v.celsius, 100.0 * v.valve));
		} else if (v.kind == "stopper") {
			row(v.on >= 0 ? "in the neck of " + view.items[static_cast<size_t>(v.on)].id + ": pull it out by picking it up" : "put it on a narrow neck to seal it", DIM, 15);
			row(text_of("holds %.0f N", v.hold_n), DIM, 15);
		} else if (v.kind == "vessel" && v.glassware == "thermometer") {
			// (Stage 100) a mercury thermometer: what its own thread reads on its scale
			if (!v.label.empty()) {
				row("\"" + v.label + "\"", INK, 16);
			}
			if (v.burst) {
				row("broken: its glass burst", WARN, 15);
			} else if (v.thermometer) {
				row(text_of("mercury thermometer: it reads %.1f C", v.reads_c), INK, 16);
				row(text_of("its thread %.1f mm up its stem", 10.0 * v.thread_cm), DIM, 15);
				if (!view.instruments) {
					row(text_of("its bulb %.2f C", v.celsius), DIM, 15);
				}
			} else {
				row("mercury thermometer", INK, 16);
			}
		} else {
			// by instruments (Stage 50): its label and its instruments' readings, not what it holds
			const bool measured = view.instruments && v.kind == "vessel";
			if (!v.label.empty()) {
				row("\"" + v.label + "\"", INK, 16);
			}
			if (measured) {
				row((v.read_c ? text_of("thermometer %.1f C", *v.read_c) : std::string()) + (v.read_ph ? text_of(", pH meter %.2f", *v.read_ph) : std::string()) +
						(v.read_us_cm ? ", " + shown(Quantity{ v.id, "us_cm", "g" }, *v.read_us_cm) : std::string())); // (Stage 65: its conductivity meter's)
			} else {
				row(text_of("%.2f C", v.celsius) + (v.kind == "vessel" ? text_of(", %.1f kPa", v.pressure_kpa) : std::string()) + (v.ph ? text_of(", pH %.2f", *v.ph) : std::string()) +
						(v.us_cm ? ", " + shown(Quantity{ v.id, "us_cm", "g" }, *v.us_cm) : std::string()));
			}
			if (v.layers.size() > 1 && measured) {
				row(text_of("layered: %d layers", static_cast<int>(v.layers.size())), DIM, 15);
			} else if (v.layers.size() > 1) { // its column (Stage 47)
				row(text_of("layered: %d layers, ", static_cast<int>(v.layers.size())) + text_of("%.1f C at the top, ", v.layers.front().celsius) + text_of("%.1f C at the bottom", v.layers.back().celsius), DIM, 15);
			}
			if (v.boiling) { // its bubbles (Stage 45)
				row(v.bubbles_surface ? text_of("boiling: bubbles of %.1f mm reach the surface", v.bubble_mm) : text_of("bubbles from the floor, gone %.1f mm up", v.bubbles_end_cm * 10.0), DIM, 15);
			} else if (v.gas_extinction > 0.0) {
				row("bubbles of gas rise through it", DIM, 15);
			}
			if (v.burst && v.kind == "vessel") {
				row("broken: its glass burst", WARN, 15);
			} else if (v.sealed) {
				row(text_of("sealed: it gives way past %.0f kPa", v.gives_way_kpa), v.pressure_kpa > 0.8 * v.gives_way_kpa ? WARN : DIM, 15);
			}
			if (v.syringe) { // (Stage 79) its plunger: where it stands, held or free
				const std::string at = measured && v.read_ml ? text_of("plunger at %.1f mL", *v.read_ml) : text_of("plunger at %.2f mL", v.plunger_ml);
				row(at + (v.plunger_held ? text_of(", held: the hand %.0f N", std::fabs(v.plunger_force_n)) : std::string(", free")) + (v.tube >= 0 ? ", tubed" : ""), INK, 16);
			}
			// volumetric glass (Stage 52): a burette's reading from its zero line; a mark, and how the liquid stands to it
			if (v.scale_ml) {
				row(measured && v.read_ml ? text_of("reads %.2f mL from its zero line", *v.read_ml) + text_of(" (class A, +-%.2f)", v.tolerance_ml)
										  : text_of("%.3f mL from its zero line", *v.scale_ml),
						INK, 16);
			}
			if (v.mark_ml) {
				const double off = v.condensed_ml - *v.mark_ml;
				const double near = 0.002; // (as close as an eye sets a meniscus on a mark)
				std::string says = std::fabs(off) <= near ? (measured ? text_of("at its mark: %.2f mL", v.nominal_ml) + text_of(" (class A, +-%.2f)", v.tolerance_ml) : text_of("at its mark: %.4f mL", *v.mark_ml))
						: off < 0.0 ? (measured ? std::string("under its mark") : text_of("%.3f mL under its mark", -off))
									: (measured ? std::string("over its mark") : text_of("%.3f mL over its mark", off));
				if (!(v.condensed_ml > 0.0)) {
					says = "empty";
				}
				row(says, INK, 16);
			}
			if (measured) {
				// what its marks read of its liquid; what it holds is for the student to find out
				if (v.read_ml && v.graduation_ml > 0.0 && !v.scale_ml) {
					const int places = v.graduation_ml >= 1.0 ? 1 : 2;
					row(text_of("reads %.*f mL", places, *v.read_ml) + text_of(" (divisions of %g mL)", v.graduation_ml), DIM, 15);
				} else if (v.read_ml && !v.scale_ml && !v.mark_ml) {
					row(!(v.liquid_ml > 0.0) ? "no liquid"
							: *v.read_ml > 0.0 ? text_of("liquid to about %.0f mL by its marks", *v.read_ml) + text_of(" (every %.0f mL)", v.marks_ml)
											   : text_of("liquid under its first mark (%.0f mL)", v.marks_ml),
							DIM, 15);
				}
				if (v.solid_ml > 0.0) {
					row("a solid in it", DIM, 15);
				}
			} else {
			row(v.kind == "vessel" ? text_of("%.1f mL gas, %.2f mL solids and liquids", v.gas_ml, v.condensed_ml)
								   : text_of("%.1f mL of %.0f mL", v.gas_ml + v.condensed_ml, v.capacity_ml));
			for (const SubstanceView &s : v.contents) {
				if (s.wall || (s.phase == 'a' && s.g < 0.00005)) {
					continue; // (Stage 63) a dissolved trace that reads nothing here: water's own ions, a hydrolysis's
				}
				const std::string phase = s.phase == 'a' ? "aq" : std::string(1, s.phase);
				std::string line = s.formula + "(" + phase + ")" + text_of("  %.4f g", s.g);
				if (s.particles > 0) {
					line += text_of("  %.0f particles, %.0f um", static_cast<double>(s.particles), s.size_um);
				}
				row(line, DIM, 15);
			}
			}
		}
	} else if (const std::string on = !tubing_chosen.empty() ? tubing_chosen : tubing_at(px, py); !on.empty()) {
		// (Stage 100) a laid tubing, chosen or pointed at: its bore, what lies in it, and how its liquid stands
		for (const TubingView &t : view.tubings) {
			if (t.id != on) {
				continue;
			}
			row(t.id + text_of(": glass tubing, bore %g mm", t.bore_mm), INK, 20);
			row(text_of("%.1f cm long; ", t.length_cm) + (t.column_cm > 0.0 ? text_of("%.1f mm of liquid in it", 10.0 * t.column_cm) : std::string("no liquid in it")), DIM, 15);
			if (t.dips) {
				row(t.rise_cm >= 0.0 ? text_of("its liquid stands %.1f mm over the liquid around it", 10.0 * t.rise_cm) : text_of("its liquid stands %.1f mm under the liquid around it", -10.0 * t.rise_cm), DIM, 15);
			}
		}
	} else {
		row("point at something to read it", DIM);
	}
	y += 10;
	for (const std::string &e : view.events) {
		row(e, WARN, 15);
	}
	for (const auto &[what, r] : record_buttons()) {
		button(r, record_name(what), false, 14); // (Stage 54) a reading into the notebook
	}
	if (!message.empty()) {
		// wrapped at about 52 characters
		for (size_t at = 0; at < message.size(); at += 52) {
			text(READOUT.x + 16, READOUT.y + READOUT.h - 120 + static_cast<float>(at / 52) * 24, message.substr(at, 52), WARN, 16);
		}
	}
}

auto Ui::Impl::paint_editor() -> void {
	rect_fill(EDITOR, PANEL_FILL);
	outline(EDITOR, GLASS, 1);
	button(edit_cancel(), "cancel");
	const auto field = [&](const Rect &r, const std::string &value, bool focused) {
		rect_fill(r, focused ? rgba(30, 30, 30) : rgba(24, 24, 24));
		outline(r, focused ? GUIDE : GRID, focused ? 2.0f : 1.0f);
		text(r.x + 8, r.y + r.h / 2 + 6, value + (focused && !fresh ? "_" : ""), INK, 17);
	};
	const auto nudge_label = [](double step) {
		std::string amount = text_of(step >= 1.0 ? "%.0f" : "%g", step);
		return amount.rfind("0.", 0) == 0 ? amount.substr(1) : amount; // ".01"
	};
	if (draft.edit == Draft::Choose) {
		text(EDITOR.x + 20, EDITOR.y + 40, "from " + draft.part + " to the timer " + draft.item + ":", INK, 22);
		button(choose_rect(0), "its input (a wire)");
		button(choose_rect(1), "its reset (a rig)");
		text(EDITOR.x + 20, EDITOR.y + 150, "A wire lets the timer signal only while this part does.", DIM, 15);
		text(EDITOR.x + 20, EDITOR.y + 174, "A rig resets it when this part's signal changes as you say.", DIM, 15);
		return;
	}
	button(edit_done(), draft.edit == Draft::Rig ? "rig" : "set");
	text(edit_done().x + 160, edit_done().y + 24, "click a value to type it; enter sets, escape cancels", DIM, 14);
	if (sensing_edit()) {
		// guided (§13.3, Stage 26): each step a short list of what the item has now, the next once it is chosen
		text(EDITOR.x + 20, EDITOR.y + 40, draft.part + (draft.edit == Draft::Controller ? " holds " : " watches ") + draft.quantity.item, INK, 22);
		if (quantity_chosen()) {
			text(EDITOR.x + 340, EDITOR.y + 40, "now " + shown(draft.quantity, now(draft.quantity)), DIM, 15);
		}
		const std::vector<QuantityKind> kinds = kinds_now();
		for (int k = 0; k < static_cast<int>(kinds.size()); ++k) {
			const QuantityKind kind = kinds[static_cast<size_t>(k)];
			button(kind_rect(k), kind == QuantityKind::Material ? "a material" : kind == QuantityKind::Vessel ? "the " + sensed().kind : "other", draft.kind == static_cast<int>(kind), 15);
		}
		if (draft.kind < 0) {
			text(EDITOR.x + 20, EDITOR.y + 114, "what kind of quantity should it watch?", DIM, 15);
			return;
		}
		const std::vector<std::string> choices = choices_now();
		for (int i = 0; i < static_cast<int>(choices.size()); ++i) {
			const std::string &c = choices[static_cast<size_t>(i)];
			button(choice_at(i), what_name(c), draft.quantity.what == c, 13);
		}
		const std::vector<std::string> measures = measures_now();
		for (int k = 0; k < static_cast<int>(measures.size()); ++k) {
			button(measure_at(k), measure_name(measures[static_cast<size_t>(k)]), draft.quantity.measure == measures[static_cast<size_t>(k)], 14);
		}
		if (!quantity_chosen()) {
			text(EDITOR.x + 20, lower_y() + 20, material() && !draft.quantity.what.empty() ? "measured how?" : material() ? "which material?" : "which quantity?", DIM, 15);
			return;
		}
		if (draft.edit == Draft::Controller) {
			// its speed and its target: the game tunes it, by trying what it controls (§13.3, Stage 26)
			text(EDITOR.x + 20, pace_rect(0).y + 20, "speed", DIM, 15);
			for (int k = 0; k < 3; ++k) {
				button(pace_rect(k), SPEEDS_NAMED[k], draft.speed == k);
			}
			text(edit_field(0).x + 146, edit_field(0).y + 21, "the target", DIM, 14);
		}
		for (int k = 0; draft.edit == Draft::Monitor && k < 7; ++k) {
			button(edit_compare(k), op_name(OPS[k]), draft.op == OPS[k]);
		}
		const int fields = value_fields();
		for (int f = 0; f < fields; ++f) {
			field(edit_field(f), draft.text[static_cast<size_t>(f)], focus == f);
		}
		if (fields == 2) {
			text(edit_field(0).x + 146, edit_field(0).y + 21, "and", DIM, 15);
		}
		double scale[3];
		scales(draft.quantity, scale);
		for (int k : { -3, -2, -1, 1, 2, 3 }) {
			button(edit_nudge(k), (k < 0 ? "-" : "+") + nudge_label(scale[3 - (k < 0 ? -k : k)]));
		}
	} else if (draft.edit == Draft::Goal) {
		text(EDITOR.x + 20, EDITOR.y + 40, text_of("a goal for slot %.0f", draft.slot), INK, 22);
		if (draft.existing) {
			button(goal_remove(), "take it off", false, 15);
		}
		field(goal_name_field(), draft.says.empty() && focus != 6 ? std::string("(its name: click to type)") : draft.says, focus == 6);
		for (int r = 0; r < static_cast<int>(draft.terms.size()); ++r) {
			const GoalTerm &t = draft.terms[static_cast<size_t>(r)];
			button(term_what(r), what_name(t.quantity.what) + "  v", false, 15);
			if (goal_species(r)) {
				button(term_measure(r), t.quantity.measure, false, 15);
			}
			button(term_compare(r), op_name(t.comparison.op), false, 15);
			field(term_value(r), draft.values[static_cast<size_t>(r)], focus == 10 + r);
			if (draft.terms.size() > 1) {
				button(term_remove(r), "x", false, 15);
			}
		}
		if (draft.terms.size() < 3) {
			button(term_add(), "+ term", false, 15);
		}
		text(EDITOR.x + 20, EDITOR.y + 232, "Met while what is handed in to the slot meets every term.", DIM, 14);
		if (pick_row >= 0) {
			const std::vector<std::string> all = goal_quantities(lab_table());
			for (int i = 0; i < static_cast<int>(all.size()); ++i) {
				const Rect e = goal_pick(i);
				rect_fill(e, rgba(20, 20, 20));
				outline(e, GRID, 1);
				text(e.x + 8, e.y + 17, what_name(all[static_cast<size_t>(i)]), INK, 14);
			}
		}
	} else if (draft.edit == Draft::Writer) {
		text(EDITOR.x + 20, EDITOR.y + 40, draft.part + " writes a notice about", INK, 22);
		const std::vector<std::string> items = about_list();
		button(edit_item(0), "itself", draft.quantity.item.empty(), 14);
		for (int k = 0; k < static_cast<int>(items.size()); ++k) {
			button(edit_item(k + 1), items[static_cast<size_t>(k)], items[static_cast<size_t>(k)] == draft.quantity.item, 14);
		}
		for (int k = 0; k < 4; ++k) {
			button(level_rect(k), level_name(static_cast<lab::Notice::Level>(k)), draft.level == k);
		}
		field(says_field(), draft.says.empty() && focus != 6 ? std::string("(its words: click to type)") : draft.says, focus == 6);
		static const char *const WRITES[] = { "when it turns on", "when it turns off", "on either change" };
		for (int k = 0; k < 3; ++k) {
			button(writes_rect(k), WRITES[k], draft.writes == k, 14);
		}
		text(EDITOR.x + 20, EDITOR.y + 270, "When its input changes so, it writes these words at that level; notice parts hear it.", DIM, 14);
	} else if (draft.edit == Draft::Notice) {
		text(EDITOR.x + 20, EDITOR.y + 40, draft.part + " hears notices about", INK, 22);
		const std::vector<std::string> items = about_list();
		button(edit_item(0), "any", draft.quantity.item.empty(), 14);
		for (int k = 0; k < static_cast<int>(items.size()); ++k) {
			button(edit_item(k + 1), items[static_cast<size_t>(k)], items[static_cast<size_t>(k)] == draft.quantity.item, 14);
		}
		for (int k = 0; k < 4; ++k) {
			button(level_rect(k), std::string(level_name(static_cast<lab::Notice::Level>(k))) + (k < 3 ? " up" : ""), draft.level == k);
		}
		field(says_field(), draft.says.empty() && focus != 6 ? std::string("(containing: click to type, or any words)") : draft.says, focus == 6);
		text(EDITOR.x + 20, EDITOR.y + 235, "signals for", INK, 16);
		field(hold_field(), draft.preset, focus == 2);
		text(EDITOR.x + 260, EDITOR.y + 235, "seconds", INK, 16);
		text(EDITOR.x + 20, EDITOR.y + 270, "It signals when a notice at that level or above is written, with those words in it.", DIM, 15);
		text(EDITOR.x + 20, EDITOR.y + 292, "Wire it to an alarm to stop the clock on, say, every warning.", DIM, 15);
	} else if (draft.edit == Draft::Timer) {
		text(EDITOR.x + 20, EDITOR.y + 40, draft.part + " counts down from", INK, 22);
		field(preset_field(), draft.preset, focus == 2);
		const char *labels[] = { "-1m", "-10s", "-1s", "+1s", "+10s", "+1m" };
		int i = 0;
		for (int k : { -3, -2, -1, 1, 2, 3 }) {
			button(preset_nudge(k), labels[i++]);
		}
		text(EDITOR.x + 20, EDITOR.y + 170, "At 00:00:00.000 it signals, until it is reset: by hand, or by a rig.", DIM, 15);
	} else if (draft.edit == Draft::Rig) {
		text(EDITOR.x + 20, EDITOR.y + 40, draft.part + " rigged to the " + draft.control + " of " + draft.item, INK, 22);
		button(form_button(0), "when on / when off", !draft.change);
		button(form_button(1), "on any change", draft.change);
		static const char *const SAYS[] = { "when on", "when off", "on a change" };
		const auto options = choices();
		for (const int side : sides()) {
			text(EDITOR.x + 20, side_y(side) + 21, SAYS[side], INK, 16);
			const std::optional<double> &now_set = draft.setting[static_cast<size_t>(side)];
			for (int k = 0; k < static_cast<int>(options.size()); ++k) {
				button(choice_rect(side, k), options[static_cast<size_t>(k)].first, options[static_cast<size_t>(k)].second == now_set);
			}
			if (draft.control == "valve") {
				field(percent_field(side), draft.percent[static_cast<size_t>(side)] + " %", focus == 3 + side);
				const char *labels[] = { "-10", "-1", "+1", "+10" };
				int i = 0;
				for (int k : { -2, -1, 1, 2 }) {
					button(percent_nudge(side, k), labels[i++]);
				}
			}
		}
		text(EDITOR.x + 20, EDITOR.y + 236, "The control keeps what the last event set: a rig's, or your own hand's.", DIM, 14);
	}
}

auto Ui::Impl::paint_panel() -> void {
	const ItemView &source = view.items[static_cast<size_t>(from)];
	rect_fill(PANEL, PANEL_FILL);
	outline(PANEL, GLASS, 1);
	text(PANEL.x + 30, PANEL.y + 40, source.id + " into " + id(to), INK, 22);
	// the amount typed (Stage 50): what a pour or a tip aims at; by instruments, a hand's
	const Rect field = amount_field();
	const std::optional<double> asked = typed();
	rect_fill(field, rgba(24, 24, 24));
	outline(field, amount.empty() ? GRID : GUIDE, amount.empty() ? 1.0f : 2.0f);
	text(field.x + 8, field.y + 23, amount.empty() ? (amount_in_ml() ? "type mL" : "type g") : amount + (amount_in_ml() ? " mL" : " g") + "_", amount.empty() ? DIM : INK, 16);
	if (source.liquid_ml > 0.0) {
		const Rect s = pour_slider();
		const double shown = asked ? std::min(*asked, source.liquid_ml) / source.liquid_ml : pour_fraction;
		rect_fill(s, BUTTON);
		rect_fill(Rect{ s.x, s.y, s.w * static_cast<float>(shown), s.h }, rgba(90, 140, 220));
		if (view.instruments) {
			// (by instruments the vessel's liquid is what its marks say)
			const double whole = source.read_ml.value_or(0.0);
			text(s.x, s.y - 8, asked ? text_of("about %.1f mL, by hand", *asked) : whole > 0.0 ? text_of("about %.0f mL", whole * pour_fraction) + text_of(" of about %.0f mL", whole) : text_of("%.0f%% of its liquid", 100.0 * pour_fraction), DIM, 15);
		} else {
			text(s.x, s.y - 8, asked ? text_of("%.1f mL", *asked) + text_of(" of %.1f mL", source.liquid_ml) : text_of("%.1f mL of %.1f mL", source.liquid_ml * pour_fraction, source.liquid_ml), DIM, 15);
		}
		button(pour_button(), pour_fraction >= 1.0 && !asked ? "pour it all" : "pour");
		button(gentle_button(), "pour gently");
	} else {
		text(PANEL.x + 30, PANEL.y + 100, "no liquid in it", DIM, 15);
	}
	for (const auto &[species, r] : tip_buttons()) {
		const std::optional<double> g = amount_in_ml() ? std::nullopt : typed();
		const std::string what = species == "solid" && view.instruments ? "the solid" : "the " + species;
		button(r, g ? text_of("tip %g g of ", *g) + what : "tip in " + what);
	}
	if (!guided() || asks_click("panel:invert")) {
		button(invert_button(), "upside down, with a cap");
	}
	if (has_mark(view.items[static_cast<size_t>(to)]) && !has_mark(source) && source.liquid_ml > 0.0) {
		button(mark_button(), "to the mark");
	}
	if (could_stand()) {
		button(stand_button(), "stand it in");
	}
	if (could_bridge()) {
		button(bridge_button(), "salt bridge"); // (Stage 110)
	}
	if (could_join()) {
		button(join_button(), view.items[static_cast<size_t>(to)].syringe ? "tube to it" : "on its mouth");
	}
	button(cancel_button(), "cancel");
}

} // namespace lab
