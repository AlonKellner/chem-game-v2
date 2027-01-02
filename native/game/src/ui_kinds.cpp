// (Stage 183, GAME_SPEC §13; docs/TDD_183_SCREEN_KINDS.md) The screen's side of the item kinds written as components: each
// kind once (its lab side: kinds.cpp); (Stage 185) the instruments' too
#include "ui_kinds.hpp"
#include "lab/conditions.hpp"

namespace lab {

namespace {

// ------------------------------------------------------------- an electrode (Stage 110)

// (Stage 110) an electrode's rod (0.6 by 12 cm)
constexpr float ROD_W = 7, ROD_H = 141;

void body_electrode(Ui::Impl &, const KindBody &b) {
	const auto &[thing, bar, bodies, who, v, r, ks, in_hand, index] = b;
	// (Stage 110) a rod of its metal, upright
	bar(who, "rod", r.cx(), r.y, r.cx(), r.y + r.h, r.w, v.material == "zinc" ? "zinc_rod" : v.material == "graphite" ? "graphite_rod" : "copper_rod", in_hand); // (Stage 151: graphite's)
}

void readout_electrode(Ui::Impl &, const KindReadout &o) {
	const auto &[row, y, v, showing] = o;
	// (Stage 110) a rod of its metal, where it stands
	row(v.material + " rod" + (v.stands_in.empty() ? ": drag it into a vessel to stand it there" : " standing in " + v.stands_in), INK, 16);
}

void drop_electrode(Ui::Impl &ui, const ItemView &v, const ItemView &t) {
	// (Stage 110) a rod into a vessel: stood in it
	if (t.kind == "vessel") {
		ui.act({ { "do", "stand" }, { "item", v.id }, { "in", t.id } });
	} else if (const UiKind *on = stand_kind(t.kind); on != nullptr && on->stand->any && takes_on(t)) {
		ui.act({ { "do", on->stand->on }, { on->name, t.id }, { on->stand->held, v.id }, { "onto", true } }); // (Stage 151) on its pan (Stage 185: a stand's)
	} else {
		ui.message = "\"" + t.id + "\" takes no electrode";
	}
}

// ------------------------------------------------------------- a multimeter (Stage 110, 151)

// (Stage 110) a multimeter (8 by 15 cm): its display over its two jacks, its com (black) on the left and its v (red) on
// the right
constexpr float METER_W = 94, METER_H = 176;
Rect meter_display(const Rect &r) { return Rect{ r.x + 0.1f * r.w, r.y + 0.08f * r.h, 0.8f * r.w, 0.24f * r.h }; }
Rect meter_jack(const Rect &r, bool v) { return Rect{ r.x + (v ? 0.62f : 0.22f) * r.w, r.y + 0.78f * r.h, 0.16f * r.w, 0.16f * r.w }; }

std::vector<Jack> jacks_meter(const Rect &r) {
	// its com, its mA input and its v
	return { { "com", meter_jack(r, false), false }, { "a", Rect{ r.x + 0.42f * r.w, r.y + 0.78f * r.h, 0.16f * r.w, 0.16f * r.w }, true }, { "v", meter_jack(r, true), true } };
}

void body_meter(Ui::Impl &ui, const KindBody &b) {
	const auto &[thing, bar, bodies, who, v, r, ks, in_hand, index] = b;
	// (Stage 110) its case, its display showing its reading (dashes with a lead off; dark off the bench), its jacks
	thing(who, "case", OpticsBody::Slab, r, 6.0f * ks, "viewer_case", nullptr, in_hand);
	Picture &shows = ui.meters[v.id];
	char says[32] = "";
	if (v.place == "bench") {
		if (v.volts) {
			std::snprintf(says, sizeof says, "%.3f", *v.volts);
		} else {
			std::snprintf(says, sizeof says, "-.---");
		}
	}
	instruments::plot_display(says, shows);
	const size_t k = thing(who, "display", OpticsBody::Screen, meter_display(r), 1.0f * ks, "lcd_black", nullptr, in_hand);
	bodies[k].image = shows.rgb.data();
	bodies[k].image_w = shows.w;
	bodies[k].image_h = shows.h;
	bodies[k].image_hash = shows.hash;
	for (const Jack &j : jacks_of(v.kind, r)) { // (Stage 151: its mA input too)
		thing(who, j.name, OpticsBody::Slab, j.r, 2.0f * ks, j.red ? "lead_red" : "lead_black", nullptr, in_hand);
	}
}

void readout_meter(Ui::Impl &ui, const KindReadout &o) {
	const auto &[row, y, v, showing] = o;
	// (Stage 110) what it reads, and what its leads are clipped to
	// (Stage 405, I1b off: two places more)
	// (Stage 1120, Playtest e3: "a lead off" said above the mA it reads) read on its mA input, it says that alone
	if (v.place != "bench" || v.volts || !v.amps) {
		row(v.place != "bench" ? "off: put it on the bench to read" : v.volts ? text_of(v.read_exact ? "reads %.5f V" : "reads %.3f V", *v.volts) : "a lead off: it reads nothing", v.volts ? INK : DIM, 18);
	}
	if (v.amps) {
		row(text_of(v.read_exact ? "on its mA input: %.4f mA" : "on its mA input: %.2f mA", 1000.0 * *v.amps), INK, 18); // (Stage 151)
	}
	for (const char *end : { "com", "v", "a" }) {
		std::string led;
		for (const auto &[a, b] : ui.view.leads) {
			led = a == v.id + "." + end ? b : b == v.id + "." + end ? a : led;
		}
		row(std::string(end == std::string("a") ? "mA" : end) + (led.empty() ? ": click it, then an electrode or a jack, to plug a lead in" : ": led to " + led), DIM, 15);
	}
	const instruments::Multimeter m = instruments::multimeter();
	row(text_of("DC volts to %g V,", m.resolution_v) + text_of(" within %g %%", 100.0 * m.accuracy) + text_of(" + %.0f counts", static_cast<double>(m.counts)), DIM, 14);
	row(text_of("DC mA to %g mA,", 1000.0 * m.resolution_a) + text_of(" within %g %%", 100.0 * m.accuracy_a) + text_of(" + %.0f counts", static_cast<double>(m.counts_a)), DIM, 14);
}

// ------------------------------------------------------------- an LED and a resistor (Stage 140)

// (Stage 140) a 5 mm LED on its legs (drawn at 3 by 7 cm: a thing to see on the bench) and a resistor
constexpr float LED_W = 28, LED_H = 66, RESISTOR_W = 70, RESISTOR_H = 18;
Rect led_lens(const Rect &r) { return Rect{ r.x + 0.12f * r.w, r.y, 0.76f * r.w, 0.55f * r.h }; }

std::vector<Jack> jacks_led(const Rect &r) {
	// (Stage 140) its anode's leg (the longer, red) and its cathode's
	const float d = 0.36f * r.w;
	return { { "anode", Rect{ r.x + 0.02f * r.w, r.y + r.h - d, d, d }, true }, { "cathode", Rect{ r.x + 0.62f * r.w, r.y + r.h - d, d, d }, false } };
}

std::vector<Jack> jacks_resistor(const Rect &r) {
	// (Stage 140) its two ends
	const float d = r.h;
	return { { "a", Rect{ r.x, r.y, d, d }, false }, { "b", Rect{ r.x + r.w - d, r.y, d, d }, false } };
}

void body_led(Ui::Impl &ui, const KindBody &b) {
	const auto &[thing, bar, bodies, who, v, r, ks, in_hand, index] = b;
	// (Stage 140) its two legs, its red lens over them, and lit, its glowing core: its measured spectrum by its
	// current, as a lamp's tube glows
	const Rect lens = led_lens(r);
	for (const Jack &j : jacks_of(v.kind, r)) {
		bar(who, j.name, j.r.cx(), lens.y + lens.h, j.r.cx(), j.r.y + j.r.h, 2.0f * ks, j.red ? "lead_red" : "burner_metal", in_hand);
	}
	thing(who, "lens", OpticsBody::Slab, lens, 6.0f * ks, "led_epoxy", nullptr, in_hand);
	if (v.amps && *v.amps > 1e-6 && v.place == "bench") {
		const float wide = 0.45f * lens.w;
		const size_t k = thing(who, "core", OpticsBody::Cone, Rect{ lens.cx() - wide * 0.5f, lens.y + 0.15f * lens.h, wide, 0.7f * lens.h }, 0.0f, nullptr, nullptr, in_hand);
		bodies[k].tube = true;
		bodies[k].kelvin = 0.0;
		std::array<double, 401> &glow = ui.flame_glows[v.id];
		glow = instruments::led_glow(instruments::led(), *v.amps);
		bodies[k].glow_add = &glow;
	}
}

void body_resistor(Ui::Impl &, const KindBody &b) {
	const auto &[thing, bar, bodies, who, v, r, ks, in_hand, index] = b;
	// (Stage 140) its body between its two ends
	bar(who, "body", r.x + r.h, r.cy(), r.x + r.w - r.h, r.cy(), 0.8f * r.h, "resistor_body", in_hand);
	for (const Jack &j : jacks_of(v.kind, r)) {
		thing(who, j.name, OpticsBody::Slab, j.r, 2.0f * ks, "burner_metal", nullptr, in_hand);
	}
}

void readout_element(Ui::Impl &ui, const KindReadout &o, const bool led) {
	const auto &[row, y, v, showing] = o;
	// (Stage 140) an LED, a resistor: the current through it, where its ends are led
	const double ma = v.amps ? 1000.0 * *v.amps : 0.0;
	row(v.place != "bench" ? "put it on the bench to lead it" : led ? (ma > 0.001 ? text_of("lit: %.3f mA through it", ma) : std::string("dark: no current through it")) : text_of("%g ohm, ", v.ohms) + text_of("%.3f mA through it", ma), INK, 18);
	for (const Jack &j : jacks_of(v.kind, Rect{})) {
		std::string other;
		for (const auto &[a, b] : ui.view.leads) {
			other = a == v.id + "." + j.name ? b : b == v.id + "." + j.name ? a : other;
		}
		row(std::string(j.name) + (other.empty() ? ": click it, then an electrode or a jack, to plug a lead in" : ": led to " + other), DIM, 15);
	}
	if (led) {
		const instruments::Led l = instruments::led();
		row(text_of("red, %.0f nm,", l.peak_nm) + text_of(" %.0f mcd at", l.mcd) + text_of(" %.0f mA", 1000.0 * l.test_a), DIM, 14);
	}
}

void readout_led(Ui::Impl &ui, const KindReadout &o) {
	readout_element(ui, o, true);
}

void readout_resistor(Ui::Impl &ui, const KindReadout &o) {
	readout_element(ui, o, false);
}

// ------------------------------------------------------------- a bench supply (Stage 151)

// (Stage 151) a bench supply (20 by 15 cm): its volts' display and its amps' over its two terminals, its positive (red)
// and its negative (black)
constexpr float SUPPLY_W = 188, SUPPLY_H = 141;
Rect supply_display(const Rect &r, bool amps) { return Rect{ r.x + (amps ? 0.52f : 0.08f) * r.w, r.y + 0.12f * r.h, 0.40f * r.w, 0.30f * r.h }; }

std::vector<Jack> jacks_supply(const Rect &r) {
	// its pos and its neg
	const float d = 0.10f * r.w;
	return { { "pos", Rect{ r.x + 0.60f * r.w, r.y + 0.66f * r.h, d, d }, true }, { "neg", Rect{ r.x + 0.78f * r.w, r.y + 0.66f * r.h, d, d }, false } };
}

void body_supply(Ui::Impl &ui, const KindBody &b) {
	const auto &[thing, bar, bodies, who, v, r, ks, in_hand, index] = b;
	// (Stage 151) its case, its two displays (its voltage, its current: dark off the bench), its two terminals
	thing(who, "case", OpticsBody::Slab, r, 6.0f * ks, "viewer_case", nullptr, in_hand);
	for (const bool amps : { false, true }) {
		Picture &shows = ui.meters[v.id + (amps ? ":a" : ":v")];
		char says[32] = "";
		if (v.place == "bench") {
			const std::optional<double> x = amps ? v.amps : v.volts;
			std::snprintf(says, sizeof says, amps ? "%.3f" : "%.2f", x ? *x : 0.0);
		}
		instruments::plot_display(says, shows);
		const size_t k = thing(who, amps ? "amps" : "volts", OpticsBody::Screen, supply_display(r, amps), 1.0f * ks, "lcd_black", nullptr, in_hand);
		bodies[k].image = shows.rgb.data();
		bodies[k].image_w = shows.w;
		bodies[k].image_h = shows.h;
		bodies[k].image_hash = shows.hash;
	}
	for (const Jack &j : jacks_of(v.kind, r)) {
		thing(who, j.name, OpticsBody::Slab, j.r, 2.0f * ks, j.red ? "lead_red" : "lead_black", nullptr, in_hand);
	}
}

void readout_supply(Ui::Impl &ui, const KindReadout &o) {
	const auto &[row, y, v, showing] = o;
	// (Stage 151) a bench supply: what it is set to, what it reads back, its two buttons and what is typed
	Rect volts, amps;
	if (ui.supply_rects(showing, volts, amps)) {
		ui.button(volts, "set volts", false, 15);
		ui.button(amps, "set amps", false, 15);
		y += 42;
		row(ui.supply_text.empty() ? "type a number, then set volts or set amps" : "typed: " + ui.supply_text, ui.supply_text.empty() ? DIM : INK, 15);
	}
	row(v.place != "bench" ? "off: put it on the bench" : text_of(v.read_exact ? "reads %.4f V, " : "reads %.2f V, ", v.volts ? *v.volts : 0.0) + text_of(v.read_exact ? "%.5f A" : "%.3f A", v.amps ? *v.amps : 0.0), INK, 18);
	row(text_of("set to %.2f V, ", v.set_volts) + text_of("its current held under %.3f A", v.set_amps), DIM, 15);
	for (const char *end : { "pos", "neg" }) {
		std::string led;
		for (const auto &[a, b] : ui.view.leads) {
			led = a == v.id + "." + end ? b : b == v.id + "." + end ? a : led;
		}
		row(std::string(end == std::string("pos") ? "+" : "-") + (led.empty() ? ": click it, then an electrode or a jack, to plug a lead in" : ": led to " + led), DIM, 15);
	}
}

// ------------------------------------------------------------- the spectral viewer (Stage 42; Stage 185 its entry)

// (Stage 42) its case and the probe's holder beside it (its screen, where its cable leaves it and where its probe rests:
// ui_kinds.hpp)
Rect viewer_case(const Rect &r) {
	const float s = r.w / VIEWER_W;
	return Rect{ r.x, r.y, 232 * s, r.h };
}
Rect viewer_holder(const Rect &r) {
	const float s = r.w / VIEWER_W;
	return Rect{ r.x + 240 * s, r.y + 26 * s, 26 * s, 96 * s };
}

void body_viewer(Ui::Impl &ui, const KindBody &b) {
	const auto &[thing, bar, bodies, who, v, r, ks, in_hand, index] = b;
	// the spectral viewer (Stage 42): its case, its screen showing its picture, its probe's holder
	const float s = r.w / VIEWER_W;
	thing(who, "case", OpticsBody::Slab, viewer_case(r), 6.0f * s, "viewer_case", nullptr, in_hand);
	Ui::Impl::ViewerState &st = ui.viewers[v.id];
	if (!st.plotted) {
		plot_spectrum({}, 0, st.picture);
		st.plotted = true;
	}
	// (off the bench it is switched off: its screen dark, its probe reading nothing)
	static const Picture OFF{};
	const Picture &shows = v.place == "bench" ? st.picture : OFF;
	const size_t k = thing(who, "screen", OpticsBody::Screen, viewer_screen(r), 1.0f * s, "lcd_black", nullptr, in_hand);
	bodies[k].image = shows.rgb.data();
	bodies[k].image_w = shows.w;
	bodies[k].image_h = shows.h;
	bodies[k].image_hash = shows.hash;
	thing(who, "holder", OpticsBody::Slab, viewer_holder(r), 4.0f * s, "burner_metal", nullptr, in_hand);
}

void readout_viewer(Ui::Impl &ui, const KindReadout &o) {
	const auto &[row, y, v, showing] = o;
	// the spectral viewer (Stage 42): where its probe is, how much it has read, and the peak
	Rect home;
	if (ui.probe_home_rect(showing, home)) {
		ui.button(home, "probe home", false, 15);
		y += 42;
	}
	row(ui.probing == showing ? "its probe in hand: reading where it is"
			: !v.probe_on.empty() ? "its probe on " + v.probe_on + text_of(", at %.2f across, ", v.probe_u) + text_of("%.2f down", v.probe_v)
			: v.probe_room		  ? "its probe on the room" + text_of(", %.2f squares across, ", v.probe_u) + text_of("%.2f down", v.probe_v)
								  : "its probe in its holder: take it up to read anything",
			DIM, 15);
	const auto found = ui.viewers.find(v.id);
	if (found != ui.viewers.end()) {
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
}

// ------------------------------------------------------------- a thermal camera (Stage 48; Stage 185 its entry)

void body_thermal(Ui::Impl &ui, const KindBody &b) {
	const auto &[thing, bar, bodies, who, v, r, ks, in_hand, i] = b;
	// a thermal camera (Stage 48): its case and its screen, hidden from its own rays; on the bench (switched on)
	// its screen shows what its frame sees, and its frame, away from it, is four thin bars; its handle's tab
	const float s = r.w / CAMERA_W;
	const uint32_t bit = ui.camera_bit(i);
	const bool on = v.place == "bench";
	bodies[thing(who, "case", OpticsBody::Slab, r, 6.0f * s, "viewer_case", nullptr, in_hand)].hidden = bit;
	const size_t k = thing(who, "screen", on ? OpticsBody::Sensor : OpticsBody::Slab, camera_screen(r), 1.0f * s, "lcd_black", nullptr, in_hand);
	bodies[k].hidden = bit;
	if (on) {
		ui.camera_relay(i);
		bodies[k].relay = &ui.cameras[v.id].relay;
		const Rect f = ui.camera_frame(i), tab = ui.frame_handle(i);
		const bool away = v.thermal.frame_room || ui.framing == i;
		if (away) {
			const float x0 = f.x - 1, y0 = f.y - 1, x1 = f.x + f.w + 1, y1 = f.y + f.h + 1;
			for (const auto &[a, b_, c, d] : { std::array<float, 4>{ x0, y0, x1, y0 }, { x1, y0, x1, y1 }, { x1, y1, x0, y1 }, { x0, y1, x0, y0 } }) {
				bar(who, "frame", a, b_, c, d, 2.0f, "rig", ui.framing == i);
				bodies.back().hidden = bit;
			}
		}
		bodies[thing(who, "tab", OpticsBody::Slab, tab, 2.0f, "rig", nullptr, ui.framing == i)].hidden = bit;
	}
}

void readout_thermal(Ui::Impl &ui, const KindReadout &o) {
	const auto &[row, y, v, showing] = o;
	// a thermal camera (Stage 48): its controls, where its frame is, what it reads
	const std::vector<Ui::Impl::CameraButton> buttons = ui.camera_buttons(showing);
	for (const Ui::Impl::CameraButton &b : buttons) {
		ui.button(b.r, b.label, b.on, 14);
	}
	const ThermalSettings &t = v.thermal;
	if (!buttons.empty()) {
		const float y2 = ui.readout_top() + 112, y3 = ui.readout_top() + 148;
		ui.text(READOUT.x + 16 + 40, y2 + 19, text_of("e %.2f", t.emissivity), INK, 15);
		ui.text(READOUT.x + 16 + 230, y2 + 19, text_of("refl %.0f C", t.reflected_c.value_or(ui.view.room_celsius)), INK, 15);
		if (t.locked) {
			ui.text(READOUT.x + 16 + 118, y3 + 19, text_of("%.0f C", t.level_c), INK, 15);
			ui.text(READOUT.x + 16 + 282, y3 + 19, text_of("+-%.0f", 0.5 * t.span_c), INK, 15);
		}
		y = std::max(y, y3 + 50);
	}
	row(ui.framing == showing ? "its frame in hand: it reads where it is"
			: t.frame_room ? "its frame on the room" + text_of(", %.1f squares across, ", t.frame_x) + text_of("%.1f down", t.frame_y)
						   : "its frame over its screen: it sees what is behind it",
			DIM, 15);
	if (v.place != "bench") {
		row("off: put it on the bench to read", DIM, 15);
	} else if (const auto found = ui.cameras.find(v.id); found != ui.cameras.end() && found->second.last.done) {
		const Ui::Impl::CameraState &st = found->second;
		row(text_of("hottest %.1f C", st.hottest_c) + text_of(" at (%.0f, ", st.last.hottest.x) + text_of("%.0f)", st.last.hottest.y), rgba(255, 110, 90), 16);
		row(text_of("coldest %.1f C", st.coldest_c) + text_of(" at (%.0f, ", st.last.coldest.x) + text_of("%.0f)", st.last.coldest.y), rgba(110, 160, 255), 16);
		row(text_of("centre %.1f C", st.centre_c), INK, 16);
		row(text_of("shows %.1f", st.span.low_c) + text_of(" to %.1f C", st.span.high_c) + ", gain " + st.span.gain + (st.span.over ? (st.span.gain == "low" ? ", past 650 C" : ", past 150 C") : ""),
				st.span.over ? WARN : DIM, 15);
	} else {
		row("reading...", DIM, 15);
	}
}

// ------------------------------------------------------------- what stands on an instrument (Stage 50, 55; Stage 185)

// (Stage 50, 55) it dragged under a vessel, where the vessel stands (a balance's pan, a spectrophotometer's well)
void drop_stand(Ui::Impl &ui, const ItemView &v, const ItemView &t) {
	const UiKind &k = *ui_kind(v.kind);
	if (t.kind == "vessel") {
		ui.act({ { "do", k.stand->on }, { k.name, v.id }, { k.stand->held, t.id } });
	}
}

// ------------------------------------------------------------- a balance (Stage 50; Stage 185 its entry)

// (Stage 50) its case, the pan on it, and its display in the case's front; a vessel on it stands on the pan (Stage 134:
// its parts as shares of its drawn width, so at the bench's scale)
constexpr float BALANCE_W = 150, BALANCE_H = 44, BALANCE_PAN = 8;
Rect balance_case(const Rect &r) { const float pan = BALANCE_PAN * r.w / BALANCE_W; return Rect{ r.x, r.y + pan, r.w, r.h - pan }; }
Rect balance_pan(const Rect &r) { return Rect{ r.x + r.w * 0.12f, r.y, r.w * 0.76f, BALANCE_PAN * r.w / BALANCE_W }; }
Rect balance_display(const Rect &r) {
	const float k = r.w / BALANCE_W;
	return Rect{ r.x + r.w * 0.42f, r.y + (BALANCE_PAN + 8) * k, r.w * 0.52f, (r.h - BALANCE_PAN * k) * 0.5f };
}

// (Stage 50) set on its pan: weighed; (Stage 124, 151) a spirit burner and a rod stand on it too
constexpr KindStand BALANCE_STAND{ .on = "weigh", .off = "unweigh", .held = "vessel", .any = true };

void body_balance(Ui::Impl &ui, const KindBody &b) {
	const auto &[thing, bar, bodies, who, v, r, ks, in_hand, index] = b;
	// a balance (Stage 50): its case, its pan of steel, its display showing its reading (dark off the bench)
	const float s = r.w / BALANCE_W;
	thing(who, "case", OpticsBody::Slab, balance_case(r), 6.0f * s, "viewer_case", nullptr, in_hand);
	thing(who, "pan", OpticsBody::Slab, balance_pan(r), 2.0f * s, "burner_metal", nullptr, in_hand);
	const instruments::Balance *model = instruments::balance(v.model);
	Picture &shows = ui.balances[v.id];
	const std::string says = model != nullptr ? instruments::display_text(*model, v.display_g, v.overload) : std::string();
	instruments::plot_display(says, shows);
	const size_t k = thing(who, "display", OpticsBody::Screen, balance_display(r), 1.0f * s, "lcd_black", nullptr, in_hand);
	bodies[k].image = shows.rgb.data();
	bodies[k].image_w = shows.w;
	bodies[k].image_h = shows.h;
	bodies[k].image_hash = shows.hash;
}

// (Stage 1460, the density jar) how far the level of the vessel on its pan has risen by its marks since the tare, beside
// its grams: ", +10 mL" (nothing where it was tared with none, another stands there, or its bench keeps its volume)
std::string rise_text(const Ui::Impl &ui, const ItemView &v) {
	if (!v.tare_ml || v.under < 0 || static_cast<size_t>(v.under) >= ui.view.items.size()) {
		return "";
	}
	const ItemView &on = ui.view.items[static_cast<size_t>(v.under)];
	if (!on.read_ml || (ui.view.secret && ui.view.limits.hides(on.id, "volume"))) {
		return "";
	}
	const double rise = *on.read_ml - *v.tare_ml;
	const double step = on.marks_ml > 0.0 ? on.marks_ml : 1.0;
	const int decimals = std::clamp(static_cast<int>(std::lround(-chem::portable::log10(step) + 0.49)), 0, 3);
	char text[32];
	std::snprintf(text, sizeof text, ", %+.*f mL", decimals, std::fabs(rise) < 0.5 * step ? 0.0 : rise);
	return text;
}

void readout_balance(Ui::Impl &ui, const KindReadout &o) {
	const auto &[row, y, v, showing] = o;
	// a balance (Stage 50): its tare, what it reads, what is on it, what it states of itself
	Rect tare;
	if (ui.tare_rect(showing, tare)) {
		ui.button(tare, "tare", false, 15);
		y += 42;
	}
	const instruments::Balance *model = instruments::balance(v.model);
	instruments::Balance finer = model != nullptr ? *model : instruments::Balance{};
	finer.readability_g *= v.read_exact ? 0.01 : 1.0; // (Stage 405, I1b off: two places more than its display's)
	const std::string says = model != nullptr ? instruments::display_text(finer, v.display_g, v.overload) : std::string();
	row(says.empty() ? "off: put it on the bench to weigh" : v.overload ? text_of("OL: past its %.0f g", v.capacity_g) : "reads " + says + rise_text(ui, v), v.overload ? WARN : INK, 18);
	row(v.under >= 0 ? "on its pan: " + ui.view.items[static_cast<size_t>(v.under)].id : "set a vessel on its pan to weigh it", DIM, 15);
	std::string name = v.model;
	std::replace(name.begin(), name.end(), '_', '-');
	row(name + text_of(", to %g g", v.readability_g) + text_of(" up to %.0f g,", v.capacity_g) + text_of(" within %g g", v.linearity_g), DIM, 14);
}

// ------------------------------------------------------------- a spectrophotometer (Stage 55, 56; Stage 185 its entry)

// (Stage 55) its case, the well its cuvette stands in, its absorbance's display and its wavelength's on either side of
// the well
constexpr float SPECTRO_W = 190, SPECTRO_H = 64, SPECTRO_WELL = 10;
Rect spectro_case(const Rect &r) { const float well = SPECTRO_WELL * r.w / SPECTRO_W; return Rect{ r.x, r.y + well, r.w, r.h - well }; }
Rect spectro_well(const Rect &r) { return Rect{ r.cx() - 0.09f * r.w, r.y, 0.18f * r.w, SPECTRO_WELL * r.w / SPECTRO_W }; }
Rect spectro_display(const Rect &r) { return Rect{ r.x + 0.06f * r.w, r.y + 0.36f * r.h, 0.34f * r.w, 0.34f * r.h }; }
Rect spectro_nm_display(const Rect &r) { return Rect{ r.x + 0.64f * r.w, r.y + 0.36f * r.h, 0.28f * r.w, 0.34f * r.h }; }

// (Stage 55) a cuvette into its well: inserted
constexpr KindStand SPECTRO_STAND{ .on = "insert", .off = "remove", .held = "cuvette" };

void turn_spectro(Ui::Impl &ui, int index, double open) {
	ui.act({ { "do", "tune" }, { "spectrophotometer", ui.id(index) }, { "nm", Ui::Impl::nm_at(open) } }); // (Stage 55)
}

// (Stage 55) its wavelength, on a slider
constexpr KindSlider SPECTRO_SLIDER{ .click = "nm:", .turn = turn_spectro };

void body_spectro(Ui::Impl &ui, const KindBody &b) {
	const auto &[thing, bar, bodies, who, v, r, ks, in_hand, index] = b;
	// a spectrophotometer (Stage 55): its case, its well, its two displays (dark off the bench)
	const float s = r.w / SPECTRO_W;
	thing(who, "case", OpticsBody::Slab, spectro_case(r), 8.0f * s, "viewer_case", nullptr, in_hand);
	thing(who, "well", OpticsBody::Slab, spectro_well(r), 3.0f * s, "lcd_black", nullptr, in_hand);
	const bool on = v.place == "bench" || v.place == "under";
	for (int d = 0; d < 2; ++d) {
		Picture &shows = ui.spectro_shows[v.id + (d == 0 ? ":a" : ":nm")];
		instruments::plot_display(!on ? std::string() : d == 0 ? spectro::display_text(v.absorbance, v.blanked, v.overload) : spectro::wavelength_text(v.nm), shows);
		const size_t k = thing(who, d == 0 ? "display" : "nm", OpticsBody::Screen, d == 0 ? spectro_display(r) : spectro_nm_display(r), 1.0f * s, "lcd_black", nullptr, in_hand);
		bodies[k].image = shows.rgb.data();
		bodies[k].image_w = shows.w;
		bodies[k].image_h = shows.h;
		bodies[k].image_hash = shows.hash;
	}
}

void readout_spectro(Ui::Impl &ui, const KindReadout &o) {
	const auto &[row, y, v, showing] = o;
	// (Stage 55) what it reads, against what blank, what is in its well
	const bool on = v.place == "bench" || v.place == "under";
	row(!on ? "off: put it on the bench to read" : !v.blanked ? "no blank yet: a cuvette of the solvent in its well, then blank" : v.overload ? "OL: past its range of absorbance" : text_of(v.read_exact ? "absorbance %.5f" : "absorbance %.3f", *v.absorbance),
		on && v.blanked && !v.overload ? INK : DIM, 18);
	if (v.blanked && v.blank_nm != v.nm) {
		row(text_of("blanked at %.0f nm, set to ", v.blank_nm) + text_of("%.0f nm: blank again", v.nm), WARN, 15);
	}
	if (v.under >= 0) {
		// (Stage 56) and how warm it is, by its thermometer (by instruments) or as it is
		const ItemView &in = ui.view.items[static_cast<size_t>(v.under)];
		const std::optional<double> warm = ui.view.instruments ? in.read_c : std::optional<double>(in.celsius);
		row("in its well: " + in.id + (warm ? text_of(", %.1f C", *warm) : std::string()), DIM, 15);
	} else {
		row("carry a cuvette onto it to read", DIM, 15);
	}
	const spectro::Model &model = spectro::model();
	row(text_of("%.0f to ", model.first_nm) + text_of("%.0f nm,", model.last_nm) + text_of(" band %.0f nm,", model.band_nm) + text_of(" stray light %g%%", 100.0 * model.stray), DIM, 14);
}

// ------------------------------------------------------------- a rack (Stage 423)

// (Stage 423, GAME_SPEC §13 rack) a test-tube rack of steel wire, 20.4 by 6.8 cm (six places a square each, two squares
// tall): its two ends, a rail along its top ring and one halfway, in front of what stands in it, its foot's rail; at
// 11.75 pixels a centimetre, as every instrument's
constexpr float RACK_W = 240, RACK_H = 80;

void body_rack(Ui::Impl &, const KindBody &b) {
	const auto &[thing, bar, bodies, who, v, r, ks, in_hand, index] = b;
	const instruments::Rack rack = instruments::rack();
	const float s = r.w / RACK_W, wire = static_cast<float>(rack.wire_mm) * 1.175f * s;
	const float front = -0.5f * static_cast<float>(rack.hole_mm) * 1.175f * s - wire; // (pixels nearer the eye: before its tubes' axes)
	for (const float x : { r.x + 0.5f * wire, r.x + r.w - 0.5f * wire }) {
		bar(who, x < r.cx() ? "left" : "right", x, r.y, x, r.y + r.h, wire, "burner_metal", in_hand);
	}
	bar(who, "foot", r.x, r.y + r.h - 0.5f * wire, r.x + r.w, r.y + r.h - 0.5f * wire, wire, "burner_metal", in_hand);
	for (const auto &[role, y] : { std::pair<const char *, float>{ "top", r.y + 0.5f * wire }, std::pair<const char *, float>{ "middle", r.y + 0.45f * r.h } }) {
		bar(who, role, r.x, y, r.x + r.w, y, wire, "burner_metal", in_hand);
		bodies.back().depth = front;
	}
}

void readout_rack(Ui::Impl &ui, const KindReadout &o) {
	const auto &[row, y, v, showing] = o;
	// (Stage 423) each place and what stands in it
	bool any = false;
	for (size_t p = 0; p < v.places.size(); ++p) {
		const int held = v.places[p];
		any = any || held >= 0;
		row(text_of("place %.0f: ", static_cast<double>(p + 1)) + (held >= 0 ? ui.view.items[static_cast<size_t>(held)].id : std::string("free")), held >= 0 ? INK : DIM, 15);
	}
	row(any ? "carry a tube off it to take it out; carry the rack and they go with it" : "carry a tube onto it to stand it in the place under it", DIM, 14);
}

// ------------------------------------------------------------- a black card (Stage 945)

// (Stage 945, GAME_SPEC §13 black card) a black matte card on a foot, 20.4 by 17 cm (the rack's six places, five squares
// tall, a test tube's height): the card behind what stands in its places (a positive depth), its foot's rail under them
constexpr float CARD_W = 240, CARD_H = 200;

void body_black_card(Ui::Impl &, const KindBody &b) {
	const auto &[thing, bar, bodies, who, v, r, ks, in_hand, index] = b;
	const instruments::Rack rack = instruments::rack();
	const float s = r.w / CARD_W, wire = static_cast<float>(rack.wire_mm) * 1.175f * s;
	thing(who, "card", OpticsBody::Slab, r, 3.0f * s, "black_card", nullptr, in_hand);
	// (pixels farther from the eye: behind its tubes' axes, by their half width and a wire)
	bodies.back().depth = 0.5f * static_cast<float>(rack.hole_mm) * 1.175f * s + wire;
	bar(who, "foot", r.x, r.y + r.h - 0.5f * wire, r.x + r.w, r.y + r.h - 0.5f * wire, wire, "burner_metal", in_hand);
}

void readout_black_card(Ui::Impl &ui, const KindReadout &o) {
	const auto &[row, y, v, showing] = o;
	bool any = false;
	for (size_t p = 0; p < v.places.size(); ++p) {
		const int held = v.places[p];
		any = any || held >= 0;
		row(text_of("place %.0f: ", static_cast<double>(p + 1)) + (held >= 0 ? ui.view.items[static_cast<size_t>(held)].id : std::string("free")), held >= 0 ? INK : DIM, 15);
	}
	row(any ? "carry a tube off it to take it away; carry the card and they go with it" : "carry a tube onto it to stand it before the card", DIM, 14);
}

// ------------------------------------------------------------- a centrifuge (Stage 468)

// (Stage 468, GAME_SPEC §13 centrifuge) a bench centrifuge, 366 mm wide and 257 mm tall (data/centrifuges.json) at 11.75
// pixels a centimetre: its housing and its lid of powder-coated metal, its panel in front and the display in it (its
// speed, or its force); shaking while out of balance, a closed form of the clock (5 Hz, 2 mm)
constexpr float CENTRIFUGE_W = 430, CENTRIFUGE_H = 302;
// (Stage 508) an ultracentrifuge, 739 mm wide and 345 mm tall, the same body at its own size
constexpr float ULTRA_W = 868, ULTRA_H = 405;
Rect centrifuge_housing(const Rect &r) { return Ui::Impl::housing_of(r); }
Rect centrifuge_panel(const Rect &r) { return Rect{ r.x + 0.1f * r.w, r.y + 0.58f * r.h, 0.8f * r.w, 0.3f * r.h }; }
Rect centrifuge_display(const Rect &r) { return Rect{ r.x + 0.16f * r.w, r.y + 0.63f * r.h, 0.42f * r.w, 0.18f * r.h }; }

void body_centrifuge(Ui::Impl &ui, const KindBody &b) {
	const auto &[thing, bar, bodies, who, v, at, ks, in_hand, index] = b;
	Rect r = at;
	const float s = r.w / (v.kind == "centrifuge" ? CENTRIFUGE_W : ULTRA_W);
	if (v.spin.shaking) {
		const double t = static_cast<double>(ui.view.ticks) / chem::TICKS_PER_SECOND;
		r.x += 2.35f * s * static_cast<float>(chem::portable::sin(2.0 * 3.14159265358979323846 * 5.0 * t));
	}
	// its lid: shut, a low slab over the housing; open, raised on its hinge at the back, standing up behind it; between the
	// two (Stage 558) as it is raised or let down. (Stage 644) While a tube goes through its mouth, the lid is given first
	// (lid_only), before that tube, and the rest after it
	const auto lid_body = [&] {
		const auto lid = ui.lids.find(v.id);
		const float up = lid != ui.lids.end() ? static_cast<float>(lid->second.share(ui.clock)) : v.spin.lid_open ? 1.0f : 0.0f;
		const float side = 0.04f + 0.04f * up, tall = 0.08f + 0.14f * up;
		thing(who, "lid", OpticsBody::Slab, Rect{ r.x + side * r.w, r.y + (0.22f - tall) * r.h, (1.0f - 2.0f * side) * r.w, tall * r.h }, (6.0f - 2.0f * up) * s, "powder_dark", nullptr, in_hand);
	};
	if (ui.lid_only) {
		lid_body();
		return;
	}
	thing(who, "housing", OpticsBody::Slab, centrifuge_housing(r), 10.0f * s, "powder_grey", nullptr, in_hand);
	if (ui.lids_given.count(v.id) == 0) {
		lid_body();
	}
	thing(who, "panel", OpticsBody::Slab, centrifuge_panel(r), 2.0f * s, "viewer_case", nullptr, in_hand);
	Picture &shows = ui.spectro_shows[v.id + ":rpm"]; // (a display's picture, by its item's id, as a spectrophotometer's)
	const bool on = v.place == "bench";
	instruments::plot_display(on ? text_of("%.0f", 100.0 * std::round(v.spin.rpm / 100.0)) : std::string(), shows);
	const size_t k = thing(who, "display", OpticsBody::Screen, centrifuge_display(r), 1.0f * s, "lcd_black", nullptr, in_hand);
	bodies[k].image = shows.rgb.data();
	bodies[k].image_w = shows.w;
	bodies[k].image_h = shows.h;
	bodies[k].image_hash = shows.hash;
}

void readout_centrifuge(Ui::Impl &ui, const KindReadout &o) {
	const auto &[row, y, v, showing] = o;
	const ItemView::Spin &s = v.spin;
	// (Stage 468) its controls: its lid, start or stop, a tube out; its speed and timer to start at
	if (Ui::Impl::SpinControls c; ui.spin_rects(showing, c)) {
		const auto [rpm, seconds] = ui.spin_chosen(v.id);
		ui.button(c.lid, s.lid_open ? "shut lid" : "open lid", false, 15);
		ui.button(c.start, s.turning ? "stop" : "start", s.turning, 15);
		ui.button(c.unload, "take a tube out", false, 15);
		ui.button(c.slower, "-", false, 15);
		ui.text(c.slower.x + 40, c.slower.y + 20, text_of("%.0f rpm", rpm), INK, 15);
		ui.button(c.faster, "+", false, 15);
		ui.button(c.shorter, "-", false, 15);
		ui.text(c.shorter.x + 40, c.shorter.y + 20, seconds >= 7200.0 ? text_of("%.0f h", seconds / 3600.0) : seconds > 0.0 ? text_of("%.0f min", seconds / 60.0) : std::string("continuous"), INK, 15);
		ui.button(c.longer, "+", false, 15);
		y += 92;
	}
	// its speed and force, its time left, its lid, its balance, each place and what it holds
	row(s.turning ? text_of("%.0f rpm, ", s.rpm) + text_of("%.0f x g", s.rcf) : std::string("still"), s.turning ? INK : DIM, 18);
	if (s.turning) {
		row(s.left_s ? text_of("set to %.0f rpm, ", s.set_rpm) + (*s.left_s >= 7200.0 ? text_of("%.1f h left", *s.left_s / 3600.0) : text_of("%.0f s left", *s.left_s)) : text_of("set to %.0f rpm, continuous", s.set_rpm), DIM, 15);
	}
	if (s.tripped) {
		row(std::string("its drive cut out") + (v.kind == "centrifuge" ? " (error -3-)" : "") + ": out of balance; it coasts to rest", WARN, 15);
	} else if (s.shaking) {
		row(text_of("shaking: out of balance by %.1f g", s.imbalance_g), WARN, 15);
	}
	if (s.chamber_c) { // (Stage 508)
		row(text_of("its chamber in vacuum at %.0f C", *s.chamber_c), DIM, 15);
	}
	row(s.lid_open ? "lid open" : s.turning ? "lid shut, locked while it turns" : "lid shut", DIM, 15);
	// each place and what it holds, two a row
	for (size_t p = 0; p < v.places.size(); p += 2) {
		std::string said;
		bool any = false;
		for (size_t q = p; q < std::min(p + 2, v.places.size()); ++q) {
			const int held = v.places[q];
			any = any || held >= 0;
			said += (q > p ? ",   " : "") + text_of("place %.0f: ", static_cast<double>(q + 1)) + (held >= 0 ? ui.view.items[static_cast<size_t>(held)].id : std::string("free"));
		}
		row(said, any ? INK : DIM, 15);
	}

}

// ------------------------------------------------------------- a refractometer, a density meter (Stage 474)

// (Stage 474, GAME_SPEC §13 refractometer) an Abbe refractometer, some 13 cm wide and 25 cm tall at 11.75 pixels a
// centimetre (design, of an ATAGO NAR-1T's shape): its base and pillar of painted metal, its prism box (dark) on the
// pillar's front, its telescope rising from it to the eyepiece; no display (it is read through its eyepiece: its
// readout says what it reads)
constexpr float REFRACTOMETER_W = 153, REFRACTOMETER_H = 294;

void body_refractometer(Ui::Impl &, const KindBody &b) {
	const auto &[thing, bar, bodies, who, v, at, ks, in_hand, index] = b;
	const Rect &r = at;
	const float s = r.w / REFRACTOMETER_W;
	thing(who, "base", OpticsBody::Slab, Rect{ r.x, r.y + 0.86f * r.h, r.w, 0.14f * r.h }, 8.0f * s, "powder_grey", nullptr, in_hand);
	thing(who, "pillar", OpticsBody::Slab, Rect{ r.x + 0.55f * r.w, r.y + 0.30f * r.h, 0.30f * r.w, 0.56f * r.h }, 6.0f * s, "powder_grey", nullptr, in_hand);
	thing(who, "prisms", OpticsBody::Slab, Rect{ r.x + 0.10f * r.w, r.y + 0.48f * r.h, 0.50f * r.w, 0.18f * r.h }, 6.0f * s, "powder_dark", nullptr, in_hand);
	thing(who, "telescope", OpticsBody::Slab, Rect{ r.x + 0.62f * r.w, r.y + 0.06f * r.h, 0.16f * r.w, 0.26f * r.h }, 4.0f * s, "powder_dark", nullptr, in_hand);
	thing(who, "eyepiece", OpticsBody::Slab, Rect{ r.x + 0.58f * r.w, r.y, 0.24f * r.w, 0.07f * r.h }, 4.0f * s, "lcd_black", nullptr, in_hand);
}

void readout_refractometer(Ui::Impl &ui, const KindReadout &o) {
	const auto &[row, y, v, showing] = o;
	if (Rect r; ui.wipe_rect(showing, r)) {
		ui.button(r, "wipe prism", false, 15);
		y += 42;
	}
	const instruments::Refractometer m = instruments::refractometer();
	if (v.sample.nd) {
		row(text_of("nD %.4f", *v.sample.nd) + text_of(" at %.0f C", m.prism_c), INK, 18);
	} else if (v.sample.ml > 0.0) {
		row(v.sample.ml < m.least_drops * m.drop_ml ? std::string("too little on its prism: two drops at least") : std::string("out of its range, 1.3000 to 1.7000"), WARN, 15);
	} else {
		row("carry a pipette or a vessel onto it: three drops on its prism", DIM, 15);
	}
	row(text_of("on its prism: %.2f mL", v.sample.ml), DIM, 15);
}

// (Stage 474, GAME_SPEC §13 density meter) a portable density meter, 7 cm wide and 16 cm tall with its filling tube at
// 11.75 pixels a centimetre (design, of an Anton Paar DMA 35's shape): its case, its display (g/cm3), its filling tube
// below it
constexpr float DENSITY_W = 82, DENSITY_H = 194;

void body_density_meter(Ui::Impl &ui, const KindBody &b) {
	const auto &[thing, bar, bodies, who, v, at, ks, in_hand, index] = b;
	const Rect &r = at;
	const float s = r.w / DENSITY_W;
	thing(who, "case", OpticsBody::Slab, Rect{ r.x, r.y, r.w, 0.72f * r.h }, 30.0f * s, "powder_grey", nullptr, in_hand);
	thing(who, "tube", OpticsBody::Slab, Rect{ r.x + 0.44f * r.w, r.y + 0.72f * r.h, 0.12f * r.w, 0.28f * r.h }, 4.0f * s, "powder_dark", nullptr, in_hand);
	Picture &shows = ui.spectro_shows[v.id + ":g_cm3"];
	instruments::plot_display(v.place == "bench" && v.sample.g_cm3 ? text_of("%.4f", *v.sample.g_cm3) : std::string(), shows);
	const size_t k = thing(who, "display", OpticsBody::Screen, Rect{ r.x + 0.12f * r.w, r.y + 0.10f * r.h, 0.76f * r.w, 0.14f * r.h }, 1.0f * s, "lcd_black", nullptr, in_hand);
	bodies[k].image = shows.rgb.data();
	bodies[k].image_w = shows.w;
	bodies[k].image_h = shows.h;
	bodies[k].image_hash = shows.hash;
}

void readout_density_meter(Ui::Impl &ui, const KindReadout &o) {
	const auto &[row, y, v, showing] = o;
	if (Rect r; ui.wipe_rect(showing, r)) {
		ui.button(r, "push it out", false, 15);
		y += 42;
	}
	const instruments::DensityMeter m = instruments::density_meter();
	if (v.sample.g_cm3) {
		row(text_of("%.4f g/cm3", *v.sample.g_cm3) + (v.sample.celsius ? text_of(" at %.1f C", *v.sample.celsius) : std::string()), INK, 18);
	} else if (v.sample.ml > 0.0) {
		row(v.sample.ml < m.sample_ml * (1.0 - 1e-6) ? text_of("its U-tube is not full: %.0f mL wanted", m.sample_ml) : std::string("out of its range"), WARN, 15);
	} else {
		row("carry it onto a vessel: its pump draws 2 mL", DIM, 15);
	}
}

// (Stage 1164, GAME_SPEC §13 water tap) a cold tap on its swan neck, 41 cm tall at 11.75 pixels a centimetre (design, a
// laboratory bench outlet's shape). (Stage 1386, the user's: "the tap drawn facing the player, spout from the back toward
// the viewer") Seen from the front: its footprint what hangs over its sink, 4 squares by 2, its nozzle at its middle; its
// pillar and its foot at the sink's back, behind what stands in it (a positive depth, as the black card's), down to the
// bench's top, where glass stands (Stage 1940: to the grid's last line before, a square under it); its swan neck coming toward the eye, seen end on; its lever on
// the pillar's side, out level shut, turned up as it opens
// (Stage 1940) a sink's walls and its lips over the bench's top: a design, as its round foot is (its maker's table gives
// its inside's length, width and depth; its side view, no scale, draws it with a lip and round at the foot)
constexpr float SINK_WALL_MM = 10, SINK_LIP_MM = 22;
constexpr float TAP_W = 160, TAP_H = 80, TAP_STANDS_SQUARES = 11, TAP_BEHIND_MM = 150;

// (Stage 1901) its pillar and its foot: of flat things on one layer the later given is in front, whatever its depth, and the
// pillar was over the salt in a cup before it
void behind_water_tap(Ui::Impl &, const KindBody &b) {
	const auto &[thing, bar, bodies, who, v, r, ks, in_hand, index] = b;
	const float s = r.w / TAP_W, square = 40.0f * s;
	const float behind = TAP_BEHIND_MM * 1.175f * s;
	if (!in_hand) { // (carried, it is what hangs alone: its pillar and foot stay with it only on the bench)
		// (Stage 1940) its sink, cut open at its front: its far wall behind what stands in it, before the pillar, which ends
		// behind it; its two walls leaning out to their lips, round at the foot. A pixel looks through four
		// bodies (optics_pixel.glsl MAX_LAYERS), and what lies and stands in it is to be among them: its pieces lie beside
		// one another, over by a pixel, none behind another
		const Rect in = tap_basin(r);
		const float mm = square / static_cast<float>(10.0 * glass::square_cm()), wall = SINK_WALL_MM * mm, lip = SINK_LIP_MM * mm, round = SINK_ROUND_MM * mm;
		const float lean = SINK_LEAN_MM * mm, foot = in.y + in.h;
		// (its far wall behind all its water: nearer than the water's back, the water showed the room's wall in its place)
		const float far = (5.0f * static_cast<float>(instruments::water_tap().sink_deep_cm) + SINK_WALL_MM) * mm;
		Rect stands = tap_pillar(r);
		stands.h = in.y + 6.0f * s + 1.0f - stands.y;
		thing(who, "pillar", OpticsBody::Slab, stands, 6.0f * s, "powder_grey", nullptr, in_hand);
		bodies.back().depth = behind;
		const auto slab = [&](const char *part, const Rect &at, float corner, const char *of) {
			thing(who, part, OpticsBody::Slab, at, corner, of, nullptr, in_hand);
			bodies.back().depth = far;
		};
		// (each round edge of its foot: a round shape of resin, over it the inside's; its far wall over the rest of both)
		const float turn = foot - round, left = in.x + lean + round, right = in.x + in.w - lean - round, outer = round + wall;
		slab("sink left foot", Rect{ left - outer, turn - outer, 2.0f * outer, 2.0f * outer }, outer, "sink_resin");
		slab("sink right foot", Rect{ right - outer, turn - outer, 2.0f * outer, 2.0f * outer }, outer, "sink_resin");
		slab("sink left round", Rect{ left - round, turn - round, 2.0f * round, 2.0f * round }, round, "sink_inside");
		slab("sink right round", Rect{ right - round, turn - round, 2.0f * round, 2.0f * round }, round, "sink_inside");
		slab("sink back", Rect{ in.x, in.y, in.w, in.h - round }, 0.0f, "sink_inside");
		slab("sink back low", Rect{ left, turn - 1.0f, right - left, round + 1.0f }, 0.0f, "sink_inside");
		// (its bottom and its outlet: tap_bottom, given after the bench's top, which they are cut into)
		for (const float side : { -1.0f, 1.0f }) {
			const float top = (side < 0.0f ? in.x : in.x + in.w) + 0.5f * side * wall;
			bar(who, side < 0.0f ? "sink left" : "sink right", top, in.y + 0.5f * wall, (side < 0.0f ? left : right) + side * (round + 0.5f * wall), turn, wall, "sink_resin", in_hand);
			bodies.back().depth = far;
		}
		slab("sink left lip", Rect{ in.x - lip, in.y, lip, wall }, 0.3f * wall, "sink_resin");
		slab("sink right lip", Rect{ in.x + in.w, in.y, lip, wall }, 0.3f * wall, "sink_resin");
	}
}

void body_water_tap(Ui::Impl &, const KindBody &b) {
	const auto &[thing, bar, bodies, who, v, at, ks, in_hand, index] = b;
	const Rect &r = at;
	const float s = r.w / TAP_W, x = r.x + 0.5f * r.w, behind = TAP_BEHIND_MM * 1.175f * s;
	float mx = 0, my = 0;
	tap_mouth(r, mx, my);
	// its neck, end on: the bend over the top of its pillar, nearer the eye than the pillar, behind its nozzle
	thing(who, "arm", OpticsBody::Slab, Rect{ x - 16 * s, r.y + 2 * s, 32 * s, 24 * s }, 12.0f * s, "powder_grey", nullptr, in_hand);
	bodies.back().depth = 0.5f * behind;
	thing(who, "nozzle", OpticsBody::Slab, Rect{ mx - 7 * s, r.y + 18 * s, 14 * s, my - (r.y + 18 * s) }, 3.0f * s, "powder_grey", nullptr, in_hand);
	// its lever, from the pillar's side: level shut, up as it opens (a quarter turn at full)
	const float turn = static_cast<float>(std::clamp(v.cap, 0.0, 1.0)) * 1.5707963f, length = 40 * s;
	const float px = x + 12 * s, py = r.y + 0.62f * r.h;
	bar(who, "handle", px, py, px + length * static_cast<float>(chem::portable::cos(turn)), py - length * static_cast<float>(chem::portable::sin(turn)), 8.0f * s, "powder_dark", in_hand);
	bodies.back().depth = 0.5f * behind;
}

void readout_water_tap(Ui::Impl &, const KindReadout &o) {
	const auto &[row, y, v, showing] = o;
	const double ml_s = v.cap * instruments::water_tap().full_ml_s;
	row(v.cap > 0.0 ? text_of("open: %.0f mL a second", ml_s) : std::string("shut"), INK, 18);
	row(v.runs_into.empty() ? std::string(v.cap > 0.0 ? "nothing open stands under its spout: its water runs into its sink" : "nothing open stands under its spout: its water would run into its sink") : "over " + v.runs_into, DIM, 15);
	row(text_of("its sink: %.0f mL in it, %.1f L down its drain", v.sink_ml, 0.001 * v.drained_ml), DIM, 15); // (Stage 1373)
	row(v.liquid_ml > 0.0 ? text_of("the water main: pure water, %.1f L of it left", 0.001 * v.liquid_ml) : std::string("the water main is empty"), v.liquid_ml > 0.0 ? DIM : WARN, 15); // (Stage 1234)
}

// (Stage 1559, GAME_SPEC §13.24 "A marked place on the bench") a mark: a square of yellow tape 1 cm wide, laid 2 mm in
// from its square's edges, behind what stands on it (seen through a beaker's glass, hidden by what is opaque); its letter
// is the HUD's (its label), never drawn in the picture
constexpr float MARK_W = static_cast<float>(glass::SQUARE_PX), MARK_H = MARK_W;

void body_mark(Ui::Impl &, const KindBody &b) {
	const auto &[thing, bar, bodies, who, v, r, ks, in_hand, index] = b;
	if (v.w > 1 || v.h > 1) { // (Stage 1799) a rectangle of a mark: its dashed outline is the screen's (paint_marks), no tape
		return;
	}
	const float cm = r.w / static_cast<float>(glass::square_cm()), in = 0.2f * cm, band = std::min(1.0f * cm, 0.25f * r.w);
	const Rect o{ r.x + in, r.y + in, r.w - 2.0f * in, r.h - 2.0f * in };
	const Rect sides[] = { { o.x, o.y, o.w, band }, { o.x, o.y + o.h - band, o.w, band }, { o.x, o.y + band, band, o.h - 2.0f * band }, { o.x + o.w - band, o.y + band, band, o.h - 2.0f * band } };
	const char *names[] = { "tape top", "tape foot", "tape left", "tape right" };
	for (size_t k = 0; k < 4; ++k) {
		thing(who, names[k], OpticsBody::Slab, sides[k], 0.02f * cm, "tape_yellow", nullptr, in_hand);
		bodies.back().depth = 0.5f * r.w; // (farther from the eye than what stands on it)
	}
}

void readout_mark(Ui::Impl &ui, const KindReadout &o) {
	const auto &[row, y, v, showing] = o;
	std::string on;
	for (const ItemView &x : ui.view.items) {
		if (x.kind != "mark" && x.place == "bench" && !x.in_hand && x.col >= 0 && (v.w > 1 || v.h > 1 ? x.col >= v.col && x.row >= v.row && x.col + x.w <= v.col + v.w && x.row + x.h <= v.row + v.h : stands_on_square(x.col, x.row, x.w, x.h, v.col, v.row)) /* (Stage 1799) a rectangle holds it whole */) {
			on = x.id;
		}
	}
	row(on.empty() ? std::string("nothing stands on it") : "on it: " + on, on.empty() ? DIM : INK, 15);
}

void drop_density_meter(Ui::Impl &ui, const ItemView &v, const ItemView &t) {
	// (Stage 474) carried onto a vessel: its pump draws a sample from it
	if (t.kind == "vessel") {
		ui.act({ { "do", "sample" }, { "density_meter", v.id }, { "from", t.id } });
	} else {
		ui.message = "a density meter draws its sample from a vessel: carry it onto one";
	}
}

// the kinds' screen entries, in their lab entries' order
const UiKind KINDS[] = {
	{ .name = "viewer", .w = VIEWER_W, .h = VIEWER_H, .body = body_viewer, .readout = readout_viewer, .screen = viewer_screen, .bare = true },
	{ .name = "thermal", .w = CAMERA_W, .h = CAMERA_H, .body = body_thermal, .readout = readout_thermal, .screen = camera_screen, .bare = true },
	{ .name = "balance", .w = BALANCE_W, .h = BALANCE_H, .body = body_balance, .readout = readout_balance, .drop = drop_stand, .stand = &BALANCE_STAND },
	{ .name = "spectrophotometer", .w = SPECTRO_W, .h = SPECTRO_H, .body = body_spectro, .readout = readout_spectro, .drop = drop_stand, .stand = &SPECTRO_STAND, .slider = &SPECTRO_SLIDER,
		.record = "absorbance" },
	{ .name = "electrode", .w = ROD_W, .h = ROD_H, .body = body_electrode, .readout = readout_electrode, .drop = drop_electrode },
	{ .name = "multimeter", .w = METER_W, .h = METER_H, .jacks = jacks_meter, .body = body_meter, .readout = readout_meter },
	{ .name = "supply", .w = SUPPLY_W, .h = SUPPLY_H, .jacks = jacks_supply, .body = body_supply, .readout = readout_supply },
	{ .name = "led", .w = LED_W, .h = LED_H, .jacks = jacks_led, .body = body_led, .readout = readout_led },
	{ .name = "resistor", .w = RESISTOR_W, .h = RESISTOR_H, .jacks = jacks_resistor, .body = body_resistor, .readout = readout_resistor },
	{ .name = "rack", .w = RACK_W, .h = RACK_H, .body = body_rack, .readout = readout_rack }, // (Stage 423)
	{ .name = "black_card", .w = CARD_W, .h = CARD_H, .body = body_black_card, .readout = readout_black_card }, // (Stage 945)
	{ .name = "centrifuge", .w = CENTRIFUGE_W, .h = CENTRIFUGE_H, .body = body_centrifuge, .readout = readout_centrifuge, .record = "rpm" }, // (Stage 468)
	{ .name = "ultracentrifuge", .w = ULTRA_W, .h = ULTRA_H, .body = body_centrifuge, .readout = readout_centrifuge, .record = "rpm" }, // (Stage 508)
	{ .name = "analytical_ultracentrifuge", .w = ULTRA_W, .h = ULTRA_H, .body = body_centrifuge, .readout = readout_centrifuge }, // (Stage 546: each of its readings recorded)
	{ .name = "refractometer", .w = REFRACTOMETER_W, .h = REFRACTOMETER_H, .body = body_refractometer, .readout = readout_refractometer, .record = "nd" }, // (Stage 474)
	{ .name = "density_meter", .w = DENSITY_W, .h = DENSITY_H, .body = body_density_meter, .readout = readout_density_meter, .drop = drop_density_meter, .record = "g_cm3" },
	{ .name = "water_tap", .w = TAP_W, .h = TAP_H, .body = body_water_tap, .behind = behind_water_tap, .readout = readout_water_tap }, // (Stage 1164)
	{ .name = "mark", .w = MARK_W, .h = MARK_H, .body = body_mark, .readout = readout_mark, .bare = true }, // (Stage 1559)
};

} // namespace

const UiKind *ui_kind(std::string_view kind) {
	for (const UiKind &k : KINDS) {
		if (kind == k.name) {
			return &k;
		}
	}
	return nullptr;
}

std::span<const UiKind> ui_kinds() {
	return KINDS;
}

Rect tap_pillar(const Rect &r) {
	const float s = r.w / TAP_W, x = r.x + 0.5f * r.w;
	return Rect{ x - 11 * s, r.y + 14 * s, 22 * s, TAP_STANDS_SQUARES * 40.0f * s - 14 * s };
}

Rect tap_sink(const Rect &r) {
	const float s = r.w / TAP_W, half = 0.5f * static_cast<float>(instruments::water_tap().sink_squares) * 40.0f * s, bench_y = r.y + TAP_STANDS_SQUARES * 40.0f * s;
	float mx = 0, my = 0;
	tap_mouth(r, mx, my);
	return Rect{ mx - half, bench_y - 3 * s, 2 * half, 6 * s };
}

// (Stage 1940) the sink's inside, from its floor on the bench's line up to its rim
Rect tap_basin(const Rect &r) {
	const Rect floor = tap_sink(r);
	const float square = r.w / 4.0f, deep = square * static_cast<float>(instruments::water_tap().sink_high_cm / glass::square_cm());
	const float bench_y = r.y + TAP_STANDS_SQUARES * square;
	return Rect{ floor.x, bench_y - deep, floor.w, deep };
}

// (Stage 1940) its bottom, as thick as its walls, in the bench's top (what stands in it stands on the bench's line, its
// floor), and its outlet, a hole through it: left, right, outlet
std::array<Rect, 3> tap_bottom(const Rect &r) {
	const Rect in = tap_basin(r);
	const float mm = r.w / 4.0f / static_cast<float>(10.0 * glass::square_cm()), wall = SINK_WALL_MM * mm, bore = static_cast<float>(instruments::water_tap().drain_mm) * mm;
	const float foot = in.y + in.h, x = in.x + 0.5f * in.w, left = in.x + (SINK_LEAN_MM + SINK_ROUND_MM) * mm, right = in.x + in.w - (SINK_LEAN_MM + SINK_ROUND_MM) * mm;
	return { Rect{ left, foot, x - 0.5f * bore - left, wall }, Rect{ x + 0.5f * bore, foot, right - (x + 0.5f * bore), wall }, Rect{ x - 0.5f * bore, foot, bore, wall } };
}

void tap_mouth(const Rect &r, float &x, float &y) {
	const float square = r.w / 4.0f; // (Stage 1386: what hangs over its sink is 4 squares, its nozzle at its middle: kinds.cpp)
	x = r.x + 0.5f * r.w;
	y = r.y + 1.6f * square;
}

inline namespace ui_impl {

std::vector<Jack> jacks_of(std::string_view kind, const Rect &r) {
	const UiKind *k = ui_kind(kind);
	return k != nullptr && k->jacks != nullptr ? k->jacks(r) : std::vector<Jack>{};
}

} // namespace ui_impl

} // namespace lab
