// (Stage 183, GAME_SPEC §13; docs/TDD_183_SCREEN_KINDS.md) The screen's side of the item kinds written as components: each
// kind once (its lab side: kinds.cpp)
#include "ui_kinds.hpp"

namespace lab {

namespace {

// ------------------------------------------------------------- an electrode (Stage 110)

// (Stage 110) an electrode's rod (0.6 by 12 cm)
constexpr float ROD_W = 7, ROD_H = 141;

void body_electrode(Ui::Impl &, const KindBody &b) {
	const auto &[thing, bar, bodies, who, v, r, ks, in_hand] = b;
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
	} else if (t.kind == "balance" && t.place == "bench") {
		ui.act({ { "do", "weigh" }, { "balance", t.id }, { "vessel", v.id }, { "onto", true } }); // (Stage 151) on its pan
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
	const auto &[thing, bar, bodies, who, v, r, ks, in_hand] = b;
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
	row(v.place != "bench" ? "off: put it on the bench to read" : v.volts ? text_of("reads %.3f V", *v.volts) : "a lead off: it reads nothing", v.volts ? INK : DIM, 18);
	if (v.amps) {
		row(text_of("on its mA input: %.2f mA", 1000.0 * *v.amps), INK, 18); // (Stage 151)
	}
	for (const char *end : { "com", "v", "a" }) {
		std::string led;
		for (const auto &[a, b] : ui.view.leads) {
			led = a == v.id + "." + end ? b : b == v.id + "." + end ? a : led;
		}
		row(std::string(end == std::string("a") ? "mA" : end) + (led.empty() ? ": click it, then an electrode or a jack, to plug a lead in" : ": led to " + led), DIM, 15);
	}
	const instruments::Multimeter m = instruments::multimeter();
	row(text_of("DC volts to %g V,", m.resolution_v) + text_of(" within %g %%", 100.0 * m.accuracy) + text_of(" + %d counts", m.counts), DIM, 14);
	row(text_of("DC mA to %g mA,", 1000.0 * m.resolution_a) + text_of(" within %g %%", 100.0 * m.accuracy_a) + text_of(" + %d counts", m.counts_a), DIM, 14);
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
	const auto &[thing, bar, bodies, who, v, r, ks, in_hand] = b;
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
	const auto &[thing, bar, bodies, who, v, r, ks, in_hand] = b;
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
	const auto &[thing, bar, bodies, who, v, r, ks, in_hand] = b;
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
	row(v.place != "bench" ? "off: put it on the bench" : text_of("reads %.2f V, ", v.volts ? *v.volts : 0.0) + text_of("%.3f A", v.amps ? *v.amps : 0.0), INK, 18);
	row(text_of("set to %.2f V, ", v.set_volts) + text_of("its current held under %.3f A", v.set_amps), DIM, 15);
	for (const char *end : { "pos", "neg" }) {
		std::string led;
		for (const auto &[a, b] : ui.view.leads) {
			led = a == v.id + "." + end ? b : b == v.id + "." + end ? a : led;
		}
		row(std::string(end == std::string("pos") ? "+" : "-") + (led.empty() ? ": click it, then an electrode or a jack, to plug a lead in" : ": led to " + led), DIM, 15);
	}
}

// the kinds' screen entries, in their lab entries' order
const UiKind KINDS[] = {
	{ .name = "electrode", .w = ROD_W, .h = ROD_H, .body = body_electrode, .readout = readout_electrode, .drop = drop_electrode },
	{ .name = "multimeter", .w = METER_W, .h = METER_H, .jacks = jacks_meter, .body = body_meter, .readout = readout_meter },
	{ .name = "supply", .w = SUPPLY_W, .h = SUPPLY_H, .jacks = jacks_supply, .body = body_supply, .readout = readout_supply },
	{ .name = "led", .w = LED_W, .h = LED_H, .jacks = jacks_led, .body = body_led, .readout = readout_led },
	{ .name = "resistor", .w = RESISTOR_W, .h = RESISTOR_H, .jacks = jacks_resistor, .body = body_resistor, .readout = readout_resistor },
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

inline namespace ui_impl {

std::vector<Jack> jacks_of(std::string_view kind, const Rect &r) {
	const UiKind *k = ui_kind(kind);
	return k != nullptr && k->jacks != nullptr ? k->jacks(r) : std::vector<Jack>{};
}

} // namespace ui_impl

} // namespace lab
