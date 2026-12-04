// compose (the room as bodies) (Stage 121: ui.cpp split by area, docs/TDD_121_UI_SPLIT.md; GAME_SPEC §13)
#include "lab/drops.hpp"
#include "ui_impl.hpp"

namespace lab {

auto Ui::Impl::compose() -> void {
	// What is in hand is a layer of its own, nearer the eye (GAME_SPEC §12.3): the item being carried, and
	// those of a selection carried with it. What stands behind it is seen through it. An item pressed and
	// not yet moved still stands.
	//
	// Everything that takes space is a body of the pass (Stage 22): a vessel and a balloon by what they hold; a
	// burner, its flame, a condenser's outlet, a signal part on the bench (its face, its lamp, its port), a
	// wire and a rig as things of the lab, each a shape of a surface and a light. A part in an open circuit
	// is the circuit panel's drawing, not the bench's.
	std::vector<OpticsBody> bodies;
	std::vector<int> vessel_body(view.items.size(), -1); // (Stage 83) each item's vessel body, where it has one
	const auto thing = [&](const std::string &who, const char *role, OpticsBody::Shape shape, Rect r, float size, const char *surface, const char *light, bool in_hand) {
		OpticsBody b;
		b.shape = shape;
		b.x = r.x;
		b.y = r.y;
		b.w = r.w;
		b.h = r.h;
		b.size = size;
		b.surface = surface;
		b.light = light;
		b.layer = in_hand ? 1 : 0;
		b.id = std::hash<std::string>{}(who + "/" + role);
		bodies.push_back(b);
		return bodies.size() - 1;
	};
	const auto bar = [&](const std::string &who, const char *role, float x0, float y0, float x1, float y1, float width, const char *surface, bool in_hand) {
		const size_t k = thing(who, role, OpticsBody::Bar, Rect{}, width, surface, nullptr, in_hand);
		bodies[k].x0 = x0;
		bodies[k].y0 = y0;
		bodies[k].x1 = x1;
		bodies[k].y1 = y1;
	};
	const auto add = [&](int i, const Rect &r, bool in_hand) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		// (Stage 134) what is drawn on it at its own scale: the bench's, and the share of its size it is drawn at (in
		// the cabinet's box, as small as fits it; 1 on the bench)
		float sized_w = 0.0f, sized_h = 0.0f;
		size_of(v, sized_w, sized_h);
		const float fit = !is_part_kind(v.kind) && sized_h > 0.0f ? r.h / sized_h : 1.0f, ks = fit * px_scale();
		const std::string who = i >= supply_base ? std::string(supply_name(v.id)) : v.id; // (Stage 61: a supply's box apart from its first copy)
		if (v.kind == "stopper") { // rubber (Stage 28), opaque, lit by the room; (Stage 111) a lid, white porcelain
			thing(who, "body", OpticsBody::Slab, r, (v.lid_mm > 0.0 ? 2.0f : 4.0f) * ks, v.lid_mm > 0.0 ? "ground_glass" : "rubber", nullptr, in_hand);
		} else if (v.kind == "vessel" || v.kind == "balloon") {
			OpticsBody body{ &v, r.x, r.y, r.w, r.h };
			body.layer = in_hand ? 1 : 0; // (Stage 83: standing in a vessel, in it: on its layer, linked below)
			vessel_body[static_cast<size_t>(i)] = static_cast<int>(bodies.size());
			body.named = i >= supply_base ? supply_name(v.id) : nullptr; // (Stage 61: a supply's box is not its first copy)
			body.flipped = v.inverted && v.pours_into >= 0; // upside down (Stage 27)
			if (turned(i, r, body.angle, body.pivot_x, body.pivot_y)) { // pouring by hand: about its lip (Stage 31)
				body.side = side_of(i);
			}
			body.vortex = static_cast<float>(v.vortex); // a stirred liquid's (Stage 32)
			if (v.plume_extinction > 0.0 && !v.plume_rod.empty()) { // (Stage 159) its plume about the rod that makes it
				const int rod = item_index(v.plume_rod);
				if (rod >= 0 && rod < supply_base) {
					body.plume_x = rect(rod).cx();
				}
			}
			bodies.push_back(body);
			const glass::Vessel *made = glass_of(v);
			if (v.screwed && made != nullptr && made->syringe) { // (Stage 79) a syringe's nozzle capped, at its foot
				thing(who, "cap", OpticsBody::Slab, Rect{ r.cx() - 6 * ks, r.y + r.h - 4 * ks, 12 * ks, 9 * ks }, 3.0f * ks, "cap_plastic", nullptr, in_hand);
			} else if (made != nullptr && made->chamber) {
				// (Stage 101) a bell jar: the rubber stopper in its neck, its glass stopcock's handle over it (along the bore,
				// open; across it, shut); at its plate, its pump's lamp, lit while it runs
				const float mouth = mouth_px(i) * fit + 4 * ks;
				thing(who, "stopper", OpticsBody::Slab, Rect{ r.cx() - mouth / 2, r.y - 6 * ks, mouth, 14 * ks }, 4.0f * ks, "rubber", nullptr, in_hand);
				thing(who, "stopcock", OpticsBody::Slab, v.screwed ? Rect{ r.cx() - 10 * ks, r.y - 13 * ks, 20 * ks, 5 * ks } : Rect{ r.cx() - 2.5f * ks, r.y - 22 * ks, 5 * ks, 16 * ks }, 3.0f * ks, "ground_glass", nullptr, in_hand);
				thing(who, "lamp", OpticsBody::Slab, Rect{ r.x + r.w - 14 * ks, r.y + r.h - 14 * ks, 8 * ks, 8 * ks }, 4.0f * ks, "lamp_glass", v.pumping ? "lamp_green" : nullptr, in_hand);
			} else if (v.screwed) { // its screw cap on (Stage 28)
				const float mouth = mouth_px(i) * fit + 8 * ks;
				thing(who, "cap", OpticsBody::Slab, Rect{ r.cx() - mouth / 2, r.y - 8 * ks, mouth, 12 * ks }, 3.0f * ks, "cap_plastic", nullptr, in_hand);
			}
			if (made != nullptr && made->syringe && !body.flipped && body.angle == 0.0f) {
				// (Stage 79) its plunger: a rod of ground glass in its bore from the gas's top up out of the barrel, its
				// handle across its top
				const float px_cm = r.h / static_cast<float>(made->height);
				const float face = plunger_face(r, *made, v.plunger_ml), bore = static_cast<float>(0.5 * made->diameter - made->wall) * 2.0f * px_cm;
				const Rect handle = handle_of(r, *made, v.plunger_ml);
				thing(who, "plunger", OpticsBody::Slab, Rect{ r.cx() - bore / 2 + 0.5f, handle.y + handle.h, bore - 1.0f, face - handle.y - handle.h }, 3.0f * ks, "ground_glass", nullptr, in_hand);
				thing(who, "handle", OpticsBody::Slab, handle, 3.0f * ks, "ground_glass", nullptr, in_hand);
			}
			if (v.condenser) {
				bar(who, "outlet", r.x + r.w, r.y + r.h - 10 * ks, r.x + r.w + 26 * ks, r.y + r.h + 14 * ks, 2.0f * ks, "outlet_glass", in_hand);
			}
			if (const glass::Vessel *g = glass_of(v); g != nullptr && (g->outlet || g->mark) && !body.flipped && body.angle == 0.0f) {
				// (Stage 52) a burette's stopcock, a key across it; a mark etched round its neck, at its true volume
				const float px_cm = r.h / static_cast<float>(g->height);
				if (v.glassware == "burette") {
					const float y = r.y + r.h - static_cast<float>(0.1 + 0.075 * g->height) * px_cm;
					thing(who, "stopcock", OpticsBody::Slab, Rect{ r.cx() - 2.5f * r.w, y - 3.0f * ks, 5.0f * r.w, 6.0f * ks }, 2.0f * ks, "cap_plastic", nullptr, in_hand);
				}
				if (g->mark && v.mark_ml) {
					const float y = r.y + r.h - static_cast<float>(g->level(*v.mark_ml)) * px_cm, half = static_cast<float>(g->radius_inside(g->level(*v.mark_ml))) * px_cm + 2.0f * ks;
					bar(who, "mark", r.cx() - half, y, r.cx() + half, y, 1.0f * ks, "lcd_black", in_hand);
				}
			}
		} else if (v.kind == "thermal") {
			// a thermal camera (Stage 48): its case and its screen, hidden from its own rays; on the bench (switched on)
			// its screen shows what its frame sees, and its frame, away from it, is four thin bars; its handle's tab
			const float s = r.w / CAMERA_W;
			const uint32_t bit = camera_bit(i);
			const bool on = v.place == "bench";
			bodies[thing(who, "case", OpticsBody::Slab, r, 6.0f * s, "viewer_case", nullptr, in_hand)].hidden = bit;
			const size_t k = thing(who, "screen", on ? OpticsBody::Sensor : OpticsBody::Slab, camera_screen(r), 1.0f * s, "lcd_black", nullptr, in_hand);
			bodies[k].hidden = bit;
			if (on) {
				camera_relay(i);
				bodies[k].relay = &cameras[v.id].relay;
				const Rect f = camera_frame(i), tab = frame_handle(i);
				const bool away = v.thermal.frame_room || framing == i;
				if (away) {
					const float x0 = f.x - 1, y0 = f.y - 1, x1 = f.x + f.w + 1, y1 = f.y + f.h + 1;
					for (const auto &[a, b, c, d] : { std::array<float, 4>{ x0, y0, x1, y0 }, { x1, y0, x1, y1 }, { x1, y1, x0, y1 }, { x0, y1, x0, y0 } }) {
						bar(who, "frame", a, b, c, d, 2.0f, "rig", framing == i);
						bodies.back().hidden = bit;
					}
				}
				bodies[thing(who, "tab", OpticsBody::Slab, tab, 2.0f, "rig", nullptr, framing == i)].hidden = bit;
			}
		} else if (v.kind == "viewer") {
			// the spectral viewer (Stage 42): its case, its screen showing its picture, its probe's holder
			const float s = r.w / VIEWER_W;
			thing(who, "case", OpticsBody::Slab, viewer_case(r), 6.0f * s, "viewer_case", nullptr, in_hand);
			ViewerState &st = viewers[v.id];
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
		} else if (v.kind == "electrode") {
			// (Stage 110) a rod of its metal, upright
			bar(who, "rod", r.cx(), r.y, r.cx(), r.y + r.h, r.w, v.material == "zinc" ? "zinc_rod" : v.material == "graphite" ? "graphite_rod" : "copper_rod", in_hand); // (Stage 151: graphite's)
		} else if (v.kind == "multimeter") {
			// (Stage 110) its case, its display showing its reading (dashes with a lead off; dark off the bench), its jacks
			thing(who, "case", OpticsBody::Slab, r, 6.0f * ks, "viewer_case", nullptr, in_hand);
			Picture &shows = meters[v.id];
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
		} else if (v.kind == "led") {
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
				std::array<double, 401> &glow = flame_glows[v.id];
				glow = instruments::led_glow(instruments::led(), *v.amps);
				bodies[k].glow_add = &glow;
			}
		} else if (v.kind == "resistor") {
			// (Stage 140) its body between its two ends
			bar(who, "body", r.x + r.h, r.cy(), r.x + r.w - r.h, r.cy(), 0.8f * r.h, "resistor_body", in_hand);
			for (const Jack &j : jacks_of(v.kind, r)) {
				thing(who, j.name, OpticsBody::Slab, j.r, 2.0f * ks, "burner_metal", nullptr, in_hand);
			}
		} else if (v.kind == "supply") {
			// (Stage 151) its case, its two displays (its voltage, its current: dark off the bench), its two terminals
			thing(who, "case", OpticsBody::Slab, r, 6.0f * ks, "viewer_case", nullptr, in_hand);
			for (const bool amps : { false, true }) {
				Picture &shows = meters[v.id + (amps ? ":a" : ":v")];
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
		} else if (v.kind == "balance") {
			// a balance (Stage 50): its case, its pan of steel, its display showing its reading (dark off the bench)
			const float s = r.w / BALANCE_W;
			thing(who, "case", OpticsBody::Slab, balance_case(r), 6.0f * s, "viewer_case", nullptr, in_hand);
			thing(who, "pan", OpticsBody::Slab, balance_pan(r), 2.0f * s, "burner_metal", nullptr, in_hand);
			const instruments::Balance *model = instruments::balance(v.model);
			Picture &shows = balances[v.id];
			const std::string says = model != nullptr ? instruments::display_text(*model, v.display_g, v.overload) : std::string();
			instruments::plot_display(says, shows);
			const size_t k = thing(who, "display", OpticsBody::Screen, balance_display(r), 1.0f * s, "lcd_black", nullptr, in_hand);
			bodies[k].image = shows.rgb.data();
			bodies[k].image_w = shows.w;
			bodies[k].image_h = shows.h;
			bodies[k].image_hash = shows.hash;
		} else if (v.kind == "spectrophotometer") {
			// a spectrophotometer (Stage 55): its case, its well, its two displays (dark off the bench)
			const float s = r.w / SPECTRO_W;
			thing(who, "case", OpticsBody::Slab, spectro_case(r), 8.0f * s, "viewer_case", nullptr, in_hand);
			thing(who, "well", OpticsBody::Slab, spectro_well(r), 3.0f * s, "lcd_black", nullptr, in_hand);
			const bool on = v.place == "bench" || v.place == "under";
			for (int d = 0; d < 2; ++d) {
				Picture &shows = spectro_shows[v.id + (d == 0 ? ":a" : ":nm")];
				instruments::plot_display(!on ? std::string() : d == 0 ? spectro::display_text(v.absorbance, v.blanked, v.overload) : spectro::wavelength_text(v.nm), shows);
				const size_t k = thing(who, d == 0 ? "display" : "nm", OpticsBody::Screen, d == 0 ? spectro_display(r) : spectro_nm_display(r), 1.0f * s, "lcd_black", nullptr, in_hand);
				bodies[k].image = shows.rgb.data();
				bodies[k].image_w = shows.w;
				bodies[k].image_h = shows.h;
				bodies[k].image_hash = shows.hash;
			}
		} else if (v.kind == "burner" && v.oven) {
			// (Stage 85) a drying oven: its box, no flame (what stands in it is drawn over it)
			thing(who, "body", OpticsBody::Slab, r, 3.0f * ks, "burner_metal", nullptr, in_hand);
		} else if (v.kind == "burner" && !v.lamp.empty()) {
			// (Stage 85) a discharge lamp: its base, and over it (as a burner's flame) its tube of glowing gas, its lines at
			// its power
			const float base = 26.0f * ks;
			thing(who, "body", OpticsBody::Slab, Rect{ r.x, r.y + r.h - base, r.w, base }, 3.0f * ks, "burner_metal", nullptr, in_hand);
			if (v.valve > 0.0) {
				const float wide = 10.0f * ks;
				const size_t k = thing(who, "tube", OpticsBody::Cone, Rect{ r.cx() - wide * 0.5f, r.y, wide, r.h - base }, 0.0f, nullptr, nullptr, in_hand);
				bodies[k].tube = true;
				bodies[k].kelvin = 0.0; // (its gas no hotter than the room's for the long-wave: a discharge, not a flame)
				std::array<double, 401> &g = flame_glows[v.id];
				g = lamps::glow(v.lamp, std::exp(std::round(std::log(v.valve) / 0.05) * 0.05));
				bodies[k].glow_add = &g;
				std::vector<std::pair<double, double>> &cut = flame_spikes[v.id];
				cut = lamps::spikes(v.lamp, 11); // (Stage 90: eleven, as near the pass's 24 cuts as a pixel through one tube allows: a dimmed room shows a neon tube's many lines the brighter)
				bodies[k].glow_spikes = &cut;
			}
		} else if (v.kind == "burner" && v.spirit) {
			// (Stage 124) a spirit burner: its glass bottle, the level of its fuel in it, its metal collar, its wick or its
			// cap; lit, its flame over the wick, blue with a little yellow at its tip, at its zone's temperature
			const float collar = 6.0f * ks, inside = r.h - collar - 4.0f * ks;
			thing(who, "body", OpticsBody::Slab, Rect{ r.x, r.y + collar, r.w, r.h - collar }, 8.0f * ks, "ground_glass", nullptr, in_hand);
			const float level = inside * static_cast<float>(std::clamp(v.liquid_ml / (flame::spirit().bottle_volume * 1e6), 0.0, 1.0));
			if (level >= 1.0f) {
				thing(who, "fuel", OpticsBody::Slab, Rect{ r.x + 3 * ks, r.y + r.h - 2 * ks - level, r.w - 6 * ks, level }, 5.0f * ks, "outlet_glass", nullptr, in_hand);
			}
			thing(who, "collar", OpticsBody::Slab, Rect{ r.cx() - 8 * ks, r.y, 16 * ks, collar + 1 * ks }, 1.0f * ks, "burner_metal", nullptr, in_hand);
			if (v.capped) {
				thing(who, "cap", OpticsBody::Slab, spirit_cap_rect(r), 3.0f * ks, "burner_metal", nullptr, in_hand);
			} else {
				bar(who, "wick", r.cx(), r.y + 1 * ks, r.cx(), r.y - 4 * ks, 3.0f * ks, "probe_head", in_hand);
			}
			if (v.lit) {
				const size_t k = thing(who, "flame", OpticsBody::Cone, spirit_flame_rect(r), 0.0f, nullptr, "flame_sooty", in_hand);
				bodies[k].light_to = "flame_blue";
				bodies[k].toward = 0.85;
				bodies[k].kelvin = v.celsius + 273.15;
			}
		} else if (v.kind == "burner") {
			thing(who, "body", OpticsBody::Slab, r, 3.0f * ks, "burner_metal", nullptr, in_hand);
			if (v.valve > 0.0) {
				// its flame: from a sooty yellow, barely open, to a blue, wide open
				const size_t k = thing(who, "flame", OpticsBody::Cone, flame_rect(r, v.valve), 0.0f, nullptr, "flame_sooty", in_hand);
				bodies[k].light_to = "flame_blue";
				bodies[k].toward = v.valve;
				bodies[k].kelvin = v.celsius + 273.15; // its flame's temperature (Stage 46)
				if (!v.flame_load.empty()) {
					// (Stage 82) the metals in it: their light, from their amounts to 5 % (a flame's pixels keep their history
					// while what fades in it moves by less)
					std::vector<std::pair<std::string, double>> load;
					for (const auto &[el, mol] : v.flame_load) {
						load.emplace_back(el, std::exp(std::round(std::log(mol) / 0.05) * 0.05));
					}
					std::array<double, 401> &g = flame_glows[v.id];
					g = flame::glow(load, v.celsius + 273.15);
					bodies[k].glow_add = &g;
					std::vector<std::pair<double, double>> &cut = flame_spikes[v.id];
					cut = flame::spikes(load, v.celsius + 273.15);
					bodies[k].glow_spikes = &cut;
				}
			}
		} else if (is_part_kind(v.kind) && (v.place == "bench" || (v.place == "trash" && i == trash_top()))) {
			const bool circuit = v.kind == "circuit";
			bool ringing = v.kind == "alarm" && v.part.ringing, lit = v.part.out;
			if (circuit) {
				lit = circuit_out(v.id);
				for (const ItemView &o : view.items) {
					ringing = ringing || (o.kind == "alarm" && o.part.ringing && holds(v.id, o.id));
				}
			}
			thing(who, "face", OpticsBody::Slab, r, 4.0f * ks, face_of(v.kind), nullptr, in_hand);
			if (v.kind == "timer") {
				// its time left: a strip of light along its foot, as long as the share of its time that is left
				const Rect strip{ r.x + 5 * ks, r.y + r.h - 9 * ks, r.w - 10 * ks, 4 * ks };
				thing(who, "strip", OpticsBody::Slab, strip, 2.0f * ks, "lamp_glass", nullptr, in_hand);
				const double left = v.part.preset > 0 ? static_cast<double>(v.part.left) / static_cast<double>(v.part.preset) : 0.0;
				if (left > 0.0) {
					thing(who, "time", OpticsBody::Slab, Rect{ strip.x, strip.y, strip.w * static_cast<float>(std::min(left, 1.0)), strip.h }, 2.0f * ks, "lamp_glass", "lamp_green", in_hand);
				}
			}
			thing(who, "lamp", OpticsBody::Slab, Rect{ r.x + r.w - 12 * ks, r.y + 4 * ks, 8 * ks, 8 * ks }, 4.0f * ks, "lamp_glass", ringing ? "lamp_amber" : lit ? "lamp_green" : nullptr, in_hand);
			Rect port;
			if (port_rect(i, port)) {
				thing(who, "port", OpticsBody::Slab, Rect{ port.cx() - 5 * ks, port.cy() - 5 * ks, 10 * ks, 10 * ks }, 5.0f * ks, "wire", nullptr, in_hand);
			}
			if (sense_rect(i, port)) {
				thing(who, "sense port", OpticsBody::Slab, Rect{ port.cx() - 4 * ks, port.cy() - 4 * ks, 8 * ks, 8 * ks }, 4.0f * ks, "sense", nullptr, in_hand);
			}
		}
	};
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		if (i != drag && !hidden(i)) {
			// (Stage 61) a supply's box: its picture, captured ahead, shown by a screen of the box's size; drawn by the
			// pass only until it has one (and while its own is being captured)
			// (Stage 61) a supply's box with its picture: painted by the screen under the pass (paint), no body of it
			if (i >= supply_base && capture_only.empty() && pictures.find(picture_key(view.items[static_cast<size_t>(i)])) != pictures.end()) {
				continue;
			}
			const size_t first = bodies.size();
			// (Stage 172: what a command holds over another vessel to pour is held as a hand's is, a layer nearer the eye)
			const ItemView &it = view.items[static_cast<size_t>(i)];
			add(i, drawn(i), it.place == "bench" && ((carrying_group() && chosen(i)) || (it.pours_into >= 0 && !it.inverted)));
			const std::string &place = view.items[static_cast<size_t>(i)].place;
			for (size_t k = first; (place == "cabinet" || place == "outbox" || place == "trash" || i >= supply_base) && k < bodies.size(); ++k) {
				bodies[k].hidden |= PANEL_BIT; // (Stage 61: the panels' own: what is in hand over them does not see them)
			}
		}
	}
	if (drag >= 0) {
		add(drag, drawn(drag), moved || carrying);
	}
	// (Stage 83) a vessel standing in another is in it: traced inside it, on its layer, at its depth (one lifted out
	// by hand stands in nothing while it is carried)
	for (size_t i = 0; i < view.items.size(); ++i) {
		const ItemView &v = view.items[i];
		const int k = vessel_body[i];
		if (k < 0 || v.place != "in" || v.stands_in.empty() || (static_cast<int>(i) == drag && (moved || carrying))) {
			continue;
		}
		for (size_t o = 0; o < view.items.size(); ++o) {
			if (view.items[o].id == v.stands_in && vessel_body[o] >= 0) {
				bodies[static_cast<size_t>(k)].within = vessel_body[o];
				break;
			}
		}
	}
	// supports that come with the glassware (§13, Stage 27): metal, bodies of the pass like everything that takes
	// space; they hold, and change nothing else
	const auto floor_of = [&](int i) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		const Rect f = v.place == "bench" ? foot(v) : rect(i);
		return f.y + f.h;
	};
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		if (v.kind != "burner" || v.under < 0 || i == drag || !on_bench(v.under)) {
			continue;
		}
		// a vessel over a burner stands on a wire gauze over a tripod; (Stage 111) a crucible in a pipeclay triangle, its
		// white clay across its sides a third of the way up, in the flame
		const Rect pot = drawn(v.under), flame = drawn(i);
		const bool crucible = view.items[static_cast<size_t>(v.under)].glassware == "crucible";
		const float gauze = crucible ? pot.y + pot.h * 0.67f : pot.y + pot.h, ground = flame.y + flame.h;
		thing(v.id, crucible ? "triangle" : "gauze", OpticsBody::Slab, Rect{ pot.x - 8, gauze, pot.w + 16, 3 }, 1.0f, crucible ? "ground_glass" : "burner_metal", nullptr, false);
		bar(v.id, "leg left", pot.x - 4, gauze + 2, pot.x - 14, ground, 3.0f, "burner_metal", false);
		bar(v.id, "leg right", pot.x + pot.w + 4, gauze + 2, pot.x + pot.w + 14, ground, 3.0f, "burner_metal", false);
	}
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		const int under = v.place == "on" ? v.on : v.inverted ? v.pours_into : -1;
		if (under < 0 || i == drag || !on_bench(under) || v.kind == "stopper") { // a stopper holds by its friction
			continue;
		}
		// held on a vessel's mouth, or upside down over it: a retort stand beside that vessel, a clamp across
		const Rect held = drawn(i), base = drawn(under);
		const float rod = base.x - 18, ground = floor_of(under), grip = held.y + held.h * (v.inverted ? 0.5f : 0.35f);
		thing(v.id, "stand base", OpticsBody::Slab, Rect{ rod - 22, ground - 6, 44, 6 }, 2.0f, "burner_metal", nullptr, false);
		bar(v.id, "stand rod", rod, ground - 6, rod, grip - 10, 3.0f, "burner_metal", false);
		bar(v.id, "clamp", rod, grip, held.cx() - held.w * 0.3f, grip, 2.5f, "burner_metal", false);
	}
	// The viewers' probes (Stage 42): each a ring about the disc it reads, a handle, and a cable sagging from the
	// handle to where it leaves its viewer; all of the pass, and none of them in the probes' own reading
	const size_t before_probes = bodies.size();
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		if (v.kind != "viewer" || hidden(i) || !visible(i)) {
			continue;
		}
		const size_t probe_first = bodies.size();
		float hx = 0, hy = 0, ox = 0, oy = 0;
		probe_point(i, hx, hy);
		viewer_port(drawn(i), ox, oy);
		int on = v.probe_on.empty() ? -1 : item_index(v.probe_on);
		const bool held = probing == i || (on >= 0 && (on == drag ? (moved || carrying) : carrying_group() && chosen(on))) || (i == drag && (moved || carrying));
		const float ring = static_cast<float>(PROBE_RADIUS_PX) + 1.5f;
		for (int k = 0; k < 6; ++k) {
			const float a0 = 6.2831853f * static_cast<float>(k) / 6.0f, a1 = 6.2831853f * static_cast<float>(k + 1) / 6.0f;
			bar(v.id, k == 0 ? "probe ring 0" : k == 1 ? "probe ring 1" : k == 2 ? "probe ring 2" : k == 3 ? "probe ring 3" : k == 4 ? "probe ring 4" : "probe ring 5", hx + ring * std::cos(a0), hy + ring * std::sin(a0),
					hx + ring * std::cos(a1), hy + ring * std::sin(a1), 1.5f, "probe_head", held);
		}
		const float ex = hx + ring + 12.0f, ey = hy - ring - 12.0f;
		bar(v.id, "probe handle", hx + ring * 0.7f, hy - ring * 0.7f, ex, ey, 4.0f, "probe_head", held);
		const float sag = 10.0f + 0.25f * std::hypot(ox - ex, oy - ey);
		static const char *const CABLE[] = { "probe cable 0", "probe cable 1", "probe cable 2", "probe cable 3", "probe cable 4", "probe cable 5" };
		for (int k = 0; k < 6; ++k) {
			const float t0 = static_cast<float>(k) / 6.0f, t1 = static_cast<float>(k + 1) / 6.0f;
			bar(v.id, CABLE[k], ex + (ox - ex) * t0, ey + (oy - ey) * t0 + sag * 4.0f * t0 * (1.0f - t0), ex + (ox - ex) * t1, ey + (oy - ey) * t1 + sag * 4.0f * t1 * (1.0f - t1), 3.0f,
					"probe_cable", held);
		}
		// (a viewer in a panel: its probe with it, the panels' own, Stage 61: what is in hand over them does not see them;
		// a reflection of what is in hand met them, Stage 109)
		if (v.place == "cabinet" || v.place == "outbox" || v.place == "trash" || i >= supply_base) {
			for (size_t k = probe_first; k < bodies.size(); ++k) {
				bodies[k].hidden |= PANEL_BIT;
			}
		}
	}
	// (Stage 110) the leads: each from an instrument's jack (Stage 151: a supply's too, or from jack to jack), sagging, to
	// the top of its electrode's rod; red where a red jack is one of its ends
	const auto lead_end = [&](const std::string &end, float &x, float &y, bool &red) {
		const size_t dot = end.rfind('.');
		if (dot != std::string::npos) {
			const int at = item_index(end.substr(0, dot));
			Jack j;
			if (at < 0 || at >= supply_base || !jack_at(view.items[static_cast<size_t>(at)].kind, drawn(at), std::string_view(end).substr(dot + 1), j)) {
				return false;
			}
			x = j.r.cx();
			y = j.r.cy();
			red = red || j.red;
			return true;
		}
		const int at = item_index(end);
		if (at < 0 || at >= supply_base) {
			return false;
		}
		const Rect e = drawn(at);
		x = e.cx();
		y = e.y + 0.02f * e.h;
		return true;
	};
	for (const auto &[a, b] : view.leads) {
		float ox = 0.0f, oy = 0.0f, ex = 0.0f, ey = 0.0f;
		bool red = false;
		if (!lead_end(a, ox, oy, red) || !lead_end(b, ex, ey, red)) {
			continue;
		}
		const float sag = (6.0f + 0.06f * std::hypot(ox - ex, oy - ey)) * px_scale();
		static const char *const LEAD[] = { "lead 0", "lead 1", "lead 2", "lead 3", "lead 4", "lead 5" };
		for (int k = 0; k < 6; ++k) {
			const float t0 = static_cast<float>(k) / 6.0f, t1 = static_cast<float>(k + 1) / 6.0f;
			bar(a + ":" + b, LEAD[k], ex + (ox - ex) * t0, ey + (oy - ey) * t0 + sag * 4.0f * t0 * (1.0f - t0), ex + (ox - ex) * t1, ey + (oy - ey) * t1 + sag * 4.0f * t1 * (1.0f - t1),
					3.0f * px_scale(), red ? "lead_red" : "lead_black", false);
		}
	}
	const size_t after_probes = bodies.size();
	// A pour's stream (Stage 27; Stage 31): a column of what pours, from the lip or the mouth it leaves straight
	// down to where it lands, thinning as it falls faster: what passes a second is the same at every height,
	// so its radius there is sqrt(Q / (pi sqrt(v0^2 + 2 g y))). In short lengths, each as wide as it is there.
	// (Stage 172, GAME_SPEC §12.3, A stream) Over a lip it leaves along the lip and turns down on its shoulder, an arc
	// (a bent column: a path's shape, with no glass); it comes down on the middle of the first surface under it (the
	// liquid there, a vortex's foot, a pool's top, a pile's, the floor). An outlet's stream falls from its tip.
	streams.clear();
	stream_tubes.clear();
	// (a body keeps the place of its item and of its path: neither list grows past what is kept for it here)
	streams.reserve(view.items.size() * static_cast<size_t>((1 + TAILS_MOST) * STREAM_LENGTHS + 2 + DROPS_MOST + BROKEN_MOST));
	stream_tubes.reserve(view.items.size() * static_cast<size_t>(2 + TAILS_MOST + DROPS_MOST + BROKEN_MOST));
	// where a stream lands in a vessel: the row of its liquid's surface on its axis (or of what lies there with none)
	const auto lands_at = [&](int target, const Rect &to_r) {
		const ItemView &t = view.items[static_cast<size_t>(target)];
		float land = to_r.y + to_r.h;
		if (const glass::Vessel *g = t.glassware.empty() ? nullptr : glass::find(t.glassware, t.nominal_ml); g != nullptr) {
			const double sediment = (1.0 - (t.liquid_ml > 0.0 ? std::min(std::max(t.suspended, 0.0), 1.0) : 0.0)) * t.solid_ml;
			const contents::Lying l = contents::lying(*g, 0.0, std::max(t.condensed_ml - sediment, 0.0) + t.displaced_ml, sediment, t.vortex, 1,
					surface::Liquid{ t.capillary_cm, t.wall_cos, t.dry_cos });
			double top = g->floor;
			if (l.liquid) {
				// (its surface on the axis: under the level by its vortex, or by what a narrow surface's cap dips)
				top = std::max(top, l.liquid_level - l.vortex.height + (l.pooled ? 0.0 : surface::over(l.edge_lo, l.edge_hi, l.foot_across, 0.0, 0.0)));
			}
			if (l.solid) {
				top = std::max(top, l.solid_level + l.pile.height);
			}
			land -= static_cast<float>(top * to_r.w / (2.0 * g->widest()));
		}
		return land;
	};
	// a stream's liquid, as its vessel's (a solution's colour is its concentration's, a suspension's haze its particles')
	const auto of_stream = [&](const ItemView &v, const std::string &id, bool powder, double cm3) {
		ItemView stream;
		stream.id = id;
		stream.kind = "vessel";
		stream.place = "bench";
		stream.celsius = v.celsius;
		stream.volume_ml = stream.condensed_ml = cm3;
		stream.liquid_ml = powder ? 0.0 : v.liquid_ml;
		// (with the liquid goes the share of the solids it holds up, a haze in it; sediment running with it too)
		const bool hazy = !powder && (v.pours_solid_ml_s > 0.0 || v.suspended > 0.0);
		stream.solid_ml = powder ? stream.volume_ml * 1000.0 : hazy ? v.solid_ml : 0.0;
		stream.suspended = hazy ? (v.pours_solid_ml_s > 0.0 ? 1.0 : v.suspended) : 0.0;
		for (const SubstanceView &c : v.contents) {
			if (!c.wall && (powder ? c.phase == 's' : c.phase == 'l' || c.phase == 'a' || (c.phase == 's' && hazy))) {
				stream.contents.push_back(c);
			}
		}
		return stream;
	};
	// a column from `top` to `land` on the axis x: in lengths, each as wide as the stream is there, `fell` cm under
	// where it left at the speed `leaves`
	const auto column = [&](const ItemView &v, const std::string &id, float x, float top, float land, double runs, double leaves, double fell, double px_per_cm, bool powder, int layer) {
		if (land <= top + 2.0f) {
			return;
		}
		const int lengths = std::max(1, std::min(STREAM_LENGTHS, static_cast<int>((land - top) / 8.0f)));
		for (int k = 0; k < lengths && streams.size() < streams.capacity(); ++k) {
			const float y0 = top + (land - top) * static_cast<float>(k) / static_cast<float>(lengths), y1 = top + (land - top) * static_cast<float>(k + 1) / static_cast<float>(lengths);
			const double fallen = fell + 0.5 * (y0 + y1 - 2.0f * top) / px_per_cm;
			const double radius = std::sqrt(runs / (STREAM_PI * std::sqrt(leaves * leaves + 2.0 * contents::GRAVITY * fallen)));
			const float width = static_cast<float>(std::max(2.0 * radius * px_per_cm, 1.0));
			// a column full of it, as thick as it is wide
			const double across = width / px_per_cm;
			streams.push_back(of_stream(v, id + (k > 0 ? std::to_string(k) : std::string()), powder, STREAM_PI * across * across / 4.0 * (y1 - y0) / px_per_cm));
			OpticsBody body{ &streams.back(), x - width / 2.0f, y0, width, y1 - y0 };
			body.layer = layer;
			bodies.push_back(body);
		}
	};
	// (Stage 174, GAME_SPEC §12.3, A drop) A drop: a ball of its liquid on the axis x, its top at the row `top`, of
	// `ml`; a path's shape as a stream's (trace::Stream's ball), alone. At its true size, and no smaller than a pixel
	// and a tenth across (a thing thinner than a pixel that moves is not seen: Stage 172).
	const auto drop = [&](const ItemView &v, const std::string &id, float x, float top, double ml, double px_per_cm, int layer) {
		if (!(ml > 0.0) || stream_tubes.size() >= stream_tubes.capacity() || streams.size() >= streams.capacity()) {
			return;
		}
		const double radius = std::max(std::cbrt(0.75 * ml / STREAM_PI), 0.55 / px_per_cm);
		const double at_x = bench_cm_x(x), top_z = bench_cm_z(top);
		const tubing::Point points[2] = { tubing::Point{ at_x, top_z }, tubing::Point{ at_x, top_z - 2.0 * radius } };
		OpticsTube tube;
		tube.path = tubing::plane_path(points, 0.0);
		tube.stream.a0 = tube.stream.b0 = radius;
		tube.stream.leaves = -1.0;
		trace::Shape tried;
		if (!tube.path.good() || !trace::stream(tube.path, tube.stream, tried)) {
			return;
		}
		tube.bore = 0.02 * tried.bore;
		OpticsTube::Slug whole;
		whole.to = tube.path.length();
		whole.liquid = true;
		tube.slugs.push_back(whole);
		stream_tubes.push_back(std::move(tube));
		streams.push_back(of_stream(v, id, false, 4.0 / 3.0 * STREAM_PI * radius * radius * radius));
		OpticsBody ball;
		ball.item = &streams.back();
		ball.tubing = &stream_tubes.back();
		ball.x = BENCH.x;
		ball.y = BENCH.y + static_cast<float>(view.rows) * square() - STAND * px_scale();
		ball.layer = layer;
		ball.apart = true;
		bodies.push_back(ball);
	};
	// (Stage 174, The air between) A length of a stream in the air, on the axis x from the row `top` to the row `foot`,
	// alone: a path's shape as its stream's was (trace::Stream), in the form it has from its top on
	const auto thread = [&](const ItemView &v, const std::string &id, float x, float top, float foot, const trace::Stream &form, int layer) {
		if (!(foot > top + 1.0f) || stream_tubes.size() >= stream_tubes.capacity() || streams.size() >= streams.capacity()) {
			return;
		}
		const double at_x = bench_cm_x(x);
		const tubing::Point points[2] = { tubing::Point{ at_x, bench_cm_z(top) }, tubing::Point{ at_x, bench_cm_z(foot) } };
		OpticsTube tube;
		tube.path = tubing::plane_path(points, 0.0);
		tube.stream = form;
		trace::Shape tried;
		if (!tube.path.good() || !trace::stream(tube.path, tube.stream, tried)) {
			return;
		}
		tube.bore = 0.02 * tried.bore;
		OpticsTube::Slug all;
		all.to = tube.path.length();
		all.liquid = true;
		tube.slugs.push_back(all);
		stream_tubes.push_back(std::move(tube));
		streams.push_back(of_stream(v, id, false, STREAM_PI * form.a0 * form.b0 * 100.0 * stream_tubes.back().path.length()));
		OpticsBody body;
		body.item = &streams.back();
		body.tubing = &stream_tubes.back();
		body.x = BENCH.x;
		body.y = BENCH.y + static_cast<float>(view.rows) * square() - STAND * px_scale();
		body.layer = layer;
		body.apart = true;
		bodies.push_back(body);
	};
	// a tip's drops, from the row `tip` on the axis x: the one that hangs, its top at the tip (a tip of glass's: a lip
	// has none, what is owed there stands out over it as its liquid's own surface); those in the air, each as far
	// under where it left as its fall has brought it (g t^2 / 2), no further than where it lands
	const auto drops_of = [&](const ItemView &v, float x, float tip, float land, double px_per_cm, int layer, bool hangs) {
		if (hangs) {
			drop(v, v.id + "~drop", x, tip, v.hangs_ml, px_per_cm, layer);
		}
		int shown = 0;
		for (const ItemView::Falling &f : v.falling) {
			if (shown >= DROPS_MOST) {
				break;
			}
			const double across = 2.0 * std::max(std::cbrt(0.75 * f.ml / STREAM_PI), 0.55 / px_per_cm) * px_per_cm;
			const double fallen = 0.5 * contents::GRAVITY * f.since_s * f.since_s * px_per_cm;
			const float top = static_cast<float>(std::min(static_cast<double>(tip) + fallen, std::max(static_cast<double>(land) - across, static_cast<double>(tip))));
			drop(v, v.id + "~drop" + std::to_string(++shown), x, top, f.ml, px_per_cm, layer);
		}
	};
	// (Stage 174, GAME_SPEC §12.3, A drop) What a stream has broken into, from the row `row` where it breaks at the
	// speed `fast` (cm/s): each drop one wavelength of the thread there (Rayleigh's: 2 pi a / 0.697 long, a drop
	// 1.89 a in radius), one leaving every wavelength's time, as far on as its speed there and its fall since have
	// brought it. The first of them left `clock mod that time` ago: a closed form of the lab's clock. Those between the
	// rows `row_lo` and `row_hi` (where its liquid is in the air); `count` the item's so far.
	const auto broken_from = [&](const ItemView &v, float x, float row, float row_lo, float row_hi, double ml_s, double fast, double px_per_cm, int layer, int &count) {
		if (!(ml_s > 0.0) || !(fast > 0.0)) {
			return;
		}
		const double thread = std::sqrt(ml_s / (STREAM_PI * fast));
		const double each = 2.0 * STREAM_PI * thread / drops::fastest_ka() / fast; // s between two drops
		const double ball_cm = drops::thread_drop_cm(thread), ball_ml = 4.0 / 3.0 * STREAM_PI * ball_cm * ball_cm * ball_cm;
		const double across = 2.0 * std::max(ball_cm, 0.55 / px_per_cm) * px_per_cm;
		double since = std::fmod(seconds_of_ticks(view.ticks), each);
		for (int k = 0; k < 4 * BROKEN_MOST && count < BROKEN_MOST; ++k, since += each) {
			const double top = static_cast<double>(row) + (fast * since + 0.5 * contents::GRAVITY * since * since) * px_per_cm;
			if (top + across > static_cast<double>(row_hi)) {
				break;
			}
			if (top < static_cast<double>(row_lo)) {
				continue;
			}
			drop(v, v.id + "~broken" + std::to_string(count++), x, static_cast<float>(top), ball_ml, px_per_cm, layer);
		}
	};
	// (Stage 174, GAME_SPEC §12.3, The air between) What is in the air of a stream that falls straight from the row
	// `row`, where it passes at `fast` cm/s: its liquid from `top` to `front` cm under there (a stream that has just
	// begun has a front; one that has ended at its tip, a top), no further than `land`: a column down to where it breaks
	// (`breaks` cm under the row; nought: it does not), its drops below
	const auto in_air = [&](const ItemView &v, const std::string &id, float x, float row, float land, double ml_s, double fast, double top, double front, double breaks, double px_per_cm,
								int layer, int &count) {
		const double lo = std::max(top, 0.0), hi = std::min(front, static_cast<double>(land - row) / px_per_cm);
		if (!(hi > lo) || !(ml_s > 0.0)) {
			return;
		}
		// (it breaks only clear of where it lands: a pixel and more over it)
		const bool broken = breaks > 0.0 && breaks * px_per_cm < static_cast<double>(land - row) - 1.0;
		const double whole = broken ? std::min(breaks, hi) : hi;
		if (whole > lo) {
			column(v, id, x, row + static_cast<float>(lo * px_per_cm), row + static_cast<float>(whole * px_per_cm), ml_s, fast, lo, px_per_cm, false, layer);
		}
		if (broken && hi > breaks) {
			broken_from(v, x, row + static_cast<float>(breaks * px_per_cm), row + static_cast<float>(std::max(lo, breaks) * px_per_cm), row + static_cast<float>(hi * px_per_cm), ml_s,
					std::sqrt(fast * fast + 2.0 * contents::GRAVITY * breaks), px_per_cm, layer, count);
		}
	};
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		const glass::Vessel *made = v.glassware.empty() ? nullptr : glass::find(v.glassware, v.nominal_ml);
		if (made == nullptr || hidden(i)) {
			continue;
		}
		// (Stage 172: a vessel a command holds over another is held as a hand's is, a layer nearer the eye, its stream with it)
		const int layer = (i == drag && (moved || carrying)) || (i != drag && v.pours_into >= 0 && !v.inverted && v.place == "bench") ? 1 : 0;
		const bool dripping = v.hangs_ml > 0.0 || !v.falling.empty();
		int beads = 0, tails = 0;
		// (the bench's own scale: a burette's rectangle is not as wide as its widest part is)
		const double bench_px_per_cm = 1.0 / (bench_cm_x(1.0f) - bench_cm_x(0.0f));
		const bool outlet = v.drains_to >= 0 && made->tip_bore > 0.0 && v.drains_to < static_cast<int>(view.items.size());
		// (Stage 174) an outlet's drops, from its tip: the one that hangs there and those in the air
		if (outlet && dripping) {
			const Rect from_r = drawn(i), to_r = drawn(v.drains_to);
			drops_of(v, from_r.cx(), from_r.y + from_r.h, lands_at(v.drains_to, to_r), bench_px_per_cm, layer, true);
		}
		// an outlet's stream (Stage 172): from its tip, the vessel's foot on its axis, at the speed its bore gives it.
		// (Stage 174) As it left: from where it began, its front falling; one that has ended, falling on from its top
		if (outlet && (v.drains_ml_s > 0.0 || !v.streamed.empty())) {
			const Rect from_r = drawn(i), to_r = drawn(v.drains_to);
			const double px_per_cm = bench_px_per_cm, area = STREAM_PI * 0.25 * made->tip_bore * made->tip_bore;
			const float tip = from_r.y + from_r.h, land = lands_at(v.drains_to, to_r);
			bool running = false;
			for (auto s = v.streamed.rbegin(); s != v.streamed.rend(); ++s) { // (the last to leave first)
				const bool still = s->ended_s < 0.0;
				const double ml_s = still ? v.drains_ml_s : s->ml_s;
				if (!(ml_s > 0.0) || (still ? running : tails >= TAILS_MOST)) {
					continue;
				}
				const double leaves = ml_s / area;
				const auto fallen = [&](double seconds) { return leaves * seconds + 0.5 * contents::GRAVITY * seconds * seconds; };
				in_air(v, still ? v.id + "~stream" : v.id + "~tail" + std::to_string(tails), from_r.cx(), tip, land, ml_s, leaves, still ? 0.0 : fallen(s->ended_s), fallen(s->began_s),
						still ? v.breaks_cm : breaks_of(v, made->tip_bore, leaves), px_per_cm, layer, beads);
				running = running || still;
				tails += still ? 0 : 1;
			}
			if (!running && v.drains_ml_s > 0.0) { // (nothing kept of when it began: as it stands)
				in_air(v, v.id + "~stream", from_r.cx(), tip, land, v.drains_ml_s, v.drains_ml_s / area, 0.0, 1.0e9, v.breaks_cm, px_per_cm, layer, beads);
			}
			continue;
		}
		const double bulk = v.pours_solid_ml_s / contents::PACKING, runs = v.pours_ml_s + bulk;
		if (v.pours_into < 0 || (!(runs > 0.0) && !dripping && v.streamed.empty())) {
			continue;
		}
		const Rect from_r = drawn(i), to_r = drawn(v.pours_into);
		const float land = lands_at(v.pours_into, to_r);
		const double px_per_cm = from_r.w / (2.0 * made->widest());
		const bool powder = runs > 0.0 && !(v.pours_ml_s > 0.0); // sediment alone: a column of it
		if (v.inverted) { // an upside-down vessel's mouth
			if (!(runs > 0.0)) {
				continue;
			}
			const double bore = 0.5 * made->cap_bore * std::sqrt(std::max(v.cap, 1e-6) * 0.61);
			column(v, v.id + "~stream", from_r.cx(), from_r.y + from_r.h, land, runs, runs / (STREAM_PI * bore * bore), 0.0, px_per_cm, powder, layer);
			continue;
		}
		// by hand: over the lip, turned with the vessel
		float lx = 0, ly = 0, tx = 0, ty = 0, angle = 0, pivot_x = 0, pivot_y = 0;
		if (!lip_in(i, side_of(i), lx, ly, tx, ty) || !turned(i, from_r, angle, pivot_x, pivot_y)) {
			continue;
		}
		const float dx = lx - tx, dy = ly - ty;
		const float lip_x = pivot_x + dx * std::cos(angle) - dy * std::sin(angle), lip_y = pivot_y + dx * std::sin(angle) + dy * std::cos(angle);
		const float axis = pivot_x + stream_reach(i);
		// (Stage 174) its lip's drops in the air: from the lip, where its stream would come down, on the middle of what
		// it pours into. None hangs: what is owed to the next stands out over the lip, below
		if (!v.falling.empty()) {
			drops_of(v, axis, lip_y, land, px_per_cm, layer, false);
		}
		// (Stage 172) its liquid's stream: one body with the vessel's liquid. From under the vessel's surface behind the
		// lip, out over the lip the way it leaves, round its shoulder and down the axis to where it lands: a path's
		// shape with no glass (trace::stream), its section the mouth's wet opening where it leaves and a thread as it
		// falls. It overlaps its vessel, so it is of its vessel's complex, where a ray in the stream is in the one
		// liquid on both sides of where they join: no surface there.
		// (Stage 174, The air between) As far along that path as it has come since it began; and, while its lip's law is
		// owed to a drop, the path's beginning alone: its liquid standing out over the lip by its own length at the most,
		// the more the nearer the drop is to whole (the surface, stretched as far as its tension holds it).
		const Poured p = poured(i);
		const double side = side_of(i), lip_cm_x = bench_cm_x(lip_x), lip_cm_z = bench_cm_z(lip_y);
		// its centre-line over the lip, its foot on it; where its way out meets the axis it falls down
		const double way_x = side * std::cos(p.dip), way_z = -std::sin(p.dip);
		const double over_x = lip_cm_x + side * p.form.b0 * std::sin(p.dip), over_z = lip_cm_z + p.form.b0 * std::cos(p.dip);
		const double axis_x = bench_cm_x(axis), turn_z = over_z - std::tan(p.dip) * std::fabs(axis_x - over_x);
		const double lands_z = bench_cm_z(land), foot_z = turn_z - p.bend;
		// how far along it from the lip what left it a time ago is: over the lip and round the shoulder at the speed it
		// left at and its fall's, then straight down from the shoulder's foot
		const double foot_s = (std::sqrt(p.lip_cm_s * p.lip_cm_s + 2.0 * contents::GRAVITY * p.foot) - p.lip_cm_s) / contents::GRAVITY;
		const auto along = [&](double seconds) {
			const double under = seconds - foot_s;
			return under <= 0.0 ? p.lip_cm_s * seconds + 0.5 * contents::GRAVITY * seconds * seconds : p.foot + p.shoulder_cm_s * under + 0.5 * contents::GRAVITY * under * under;
		};
		const ItemView::Streamed *began = !v.streamed.empty() && v.streamed.back().ended_s < 0.0 ? &v.streamed.back() : nullptr;
		const bool stands = !powder && !p.runs && v.liquid_ml > 0.0 && v.hangs_ml > 0.0 && v.drop_ml > 0.0;
		bool made_stream = false;
		if (!powder && (p.runs || stands)) {
			// down to where it lands, or to where it breaks under its shoulder if that is sooner: its drops on from there
			const double breaks_z = foot_z - p.breaks, room = p.bend + trace::STREAM_TAPER + 0.05;
			const bool breaks = p.runs && p.breaks > 0.0 && breaks_z > lands_z + 0.2;
			// (what stands out over the lip: the path's beginning, with room for its shoulder whatever is under it)
			const double land_z = stands ? std::min(lands_z, turn_z - room - 0.1) : breaks ? breaks_z : lands_z;
			const tubing::Point points[3] = { tubing::Point{ over_x - p.back * way_x, over_z - p.back * way_z }, tubing::Point{ axis_x, turn_z }, tubing::Point{ axis_x, land_z } };
			OpticsTube tube;
			if (turn_z - land_z > room) {
				tube.path = tubing::plane_path(points, p.bend);
			}
			const double whole = tube.path.good() ? 100.0 * tube.path.length() : 0.0;
			const double reaches = stands ? p.back + std::min(v.hangs_ml / v.drop_ml, 1.0) * (v.capillary_cm > 0.0 ? v.capillary_cm : 0.25) : began != nullptr ? p.back + along(began->began_s) : 1.0e9;
			const double ends = std::min(reaches, whole);
			trace::Shape tried;
			if (tube.path.good() && trace::stream(tube.path, p.form, tried, nullptr, ends / 100.0)) {
				tube.stream = p.form;
				tube.bore = 0.02 * tried.bore;
				OpticsTube::Slug all;
				all.to = tube.path.length();
				all.liquid = true;
				tube.slugs.push_back(all);
				stream_tubes.push_back(std::move(tube));
				streams.push_back(of_stream(v, v.id + "~stream", false, STREAM_PI * p.form.a0 * p.form.b0 * ends));
				OpticsBody stream;
				stream.item = &streams.back();
				stream.tubing = &stream_tubes.back();
				stream.tubing_to = ends < whole ? ends / 100.0 : -1.0;
				stream.x = BENCH.x; // (a path's body: the bench's own origin, as a tubing's)
				stream.y = BENCH.y + static_cast<float>(view.rows) * square() - STAND * px_scale();
				stream.layer = layer;
				bodies.push_back(stream);
				made_stream = true;
				if (breaks && reaches > whole) {
					const float row = lip_y + static_cast<float>((lip_cm_z - land_z) * px_per_cm);
					broken_from(v, axis, row, row, std::min(land, row + static_cast<float>(std::min(reaches - whole, 1.0e4) * px_per_cm)), v.pours_ml_s,
							std::sqrt(p.shoulder_cm_s * p.shoulder_cm_s + 2.0 * contents::GRAVITY * p.breaks), px_per_cm, layer, beads);
				}
			}
		}
		if (!made_stream && runs > 0.0) {
			// sediment alone, or a stream with no room for its shoulder: a column from the lip
			column(v, v.id + "~stream", lip_x, lip_y, land, runs, stream_speed(v.head_cm), 0.0, px_per_cm, powder, layer);
		}
		// (Stage 174, The air between) its streams that have ended at the lip: each falling on under its shoulder's foot,
		// from its top, until its last has landed; in the form it had as it ran (its rate's, at the lip as it stands)
		for (auto s = v.streamed.rbegin(); s != v.streamed.rend() && tails < TAILS_MOST; ++s) {
			if (s->ended_s < 0.0 || !(s->ml_s > 0.0)) {
				continue;
			}
			const Poured q = poured(i, s->ml_s, s->head_cm);
			const double q_foot_s = (std::sqrt(q.lip_cm_s * q.lip_cm_s + 2.0 * contents::GRAVITY * q.foot) - q.lip_cm_s) / contents::GRAVITY;
			const auto under = [&](double seconds) { // how far under the foot what left a time ago is
				const double since = seconds - q_foot_s;
				return since <= 0.0 ? 0.0 : q.shoulder_cm_s * since + 0.5 * contents::GRAVITY * since * since;
			};
			// what of it is in the air: from its top to its front, no further than where it lands; whole down to where it
			// breaks, its drops below
			// (its own centre-line over the lip, as thick as it was there)
			const double q_over_z = lip_cm_z + q.form.b0 * std::cos(q.dip), q_turn_z = q_over_z - std::tan(q.dip) * std::fabs(axis_x - (lip_cm_x + side * q.form.b0 * std::sin(q.dip)));
			const float row = lip_y + static_cast<float>((lip_cm_z - (q_turn_z - q.bend)) * px_per_cm);
			const double lo = under(s->ended_s), hi = std::min(under(s->began_s), static_cast<double>(land - row) / px_per_cm);
			if (!(hi > lo)) {
				continue;
			}
			// (it breaks where its stream did: only clear of where it lands, as that)
			const bool broken = q.breaks > 0.0 && q.breaks < static_cast<double>(land - row) / px_per_cm - 0.2;
			const double whole = broken ? std::min(q.breaks, hi) : hi;
			if (whole > lo) {
				// the form its stream had from there on: its section's area as its fall to there has left it, drawn in toward
				// a thread as far as its length to there has
				const double fallen = q_over_z - q_turn_z + q.bend + lo, past = q.foot + lo;
				const double area = q.form.a0 * q.form.b0 / std::sqrt(1.0 + fallen / q.form.head);
				trace::Stream form = q.form;
				form.head = q.form.head + fallen;
				form.a0 = std::sqrt(area) + (q.form.a0 - std::sqrt(q.form.a0 * q.form.b0)) * std::exp(-past / q.form.draws);
				form.b0 = area / form.a0;
				form.leaves = 0.0;
				thread(v, v.id + "~tail" + std::to_string(tails), axis, row + static_cast<float>(lo * px_per_cm), row + static_cast<float>(whole * px_per_cm), form, layer);
			}
			if (broken && hi > q.breaks) {
				broken_from(v, axis, row + static_cast<float>(q.breaks * px_per_cm), row + static_cast<float>(std::max(lo, q.breaks) * px_per_cm), row + static_cast<float>(hi * px_per_cm), s->ml_s,
						std::sqrt(q.shoulder_cm_s * q.shoulder_cm_s + 2.0 * contents::GRAVITY * q.breaks), px_per_cm, layer, beads);
			}
			++tails;
		}
	}
	// (Stage 79) a tube between two syringes' nozzles, hanging between them
	for (size_t i = 0; i < view.items.size(); ++i) {
		const ItemView &v = view.items[i];
		if (v.tube <= static_cast<int>(i) || v.tube >= static_cast<int>(view.items.size()) || hidden(static_cast<int>(i)) || hidden(v.tube)) {
			continue;
		}
		// (Stage 98) a real hose is among the tubings, drawn with them; this is a save's from before it
		if (std::any_of(view.tubings.begin(), view.tubings.end(), [&](const TubingView &t) { return t.flexible && (t.from == static_cast<int>(i) || t.to == static_cast<int>(i)); })) {
			continue;
		}
		const Rect a = drawn(static_cast<int>(i)), b = drawn(v.tube);
		const float x0 = a.cx(), y0 = a.y + a.h, x1 = b.cx(), y1 = b.y + b.h;
		const float sag = 18.0f + 0.1f * std::fabs(x1 - x0);
		constexpr int PIECES = 8;
		for (int k = 0; k < PIECES; ++k) {
			const auto at = [&](int n, float &x, float &y) {
				const float t = static_cast<float>(n) / PIECES;
				x = x0 + (x1 - x0) * t;
				y = y0 + (y1 - y0) * t + 4.0f * sag * t * (1.0f - t);
			};
			float xa = 0, ya = 0, xb = 0, yb = 0;
			at(k, xa, ya);
			at(k + 1, xb, yb);
			bar(v.id + "~" + view.items[static_cast<size_t>(v.tube)].id, k == 0 ? "tube" : "tube+", xa, ya, xb, yb, 4.0f, "rubber", false);
			bodies.back().id ^= static_cast<size_t>(k) * 0x9e3779b97f4a7c15ull;
		}
	}
	// (Stage 97, GAME_SPEC §13, Glass tubing; §12.3, Tubing layers) Glass tubing, each in its sections: the stretch in
	// a vessel it ends in, of that vessel's complex; with a layer of its own, a bridge from the vessel's rim toward the
	// eye and the rest in that layer, in front of what stands on the bench; else all of it in the placed layer
	tubing_glass.clear();
	tubing_tubes.clear();
	tubing_glass.reserve(view.tubings.size());
	tubing_tubes.reserve(view.tubings.size());
	for (const TubingView &t : view.tubings) {
		const double gap_px = OpticsRoom().gap_px, gap_cm = gap_px / glass_px_per_cm(); // (Stage 102: at the bench's scale)
		tubing::End a{ t.a.item, t.a.port_cm, t.a.rim_cm }, b{ t.b.item, t.b.port_cm, t.b.rim_cm };
		std::vector<tubing::Point> points;
		for (const std::array<double, 2> &p : t.path) {
			points.push_back(tubing::Point{ p[0], p[1] });
		}
		int layer = t.layer, carried = -1;
		if (t.stem && t.from >= 0 && t.from < static_cast<int>(view.items.size())) {
			// (Stage 100) a thermometer's stem is of its glass: in hand it is carried with its bulb (the lab lays it where
			// the bulb is put down), from where the bulb is drawn, in no vessel, on the hand's layer; put away, with it
			const int owner = t.from;
			const std::string &place = view.items[static_cast<size_t>(owner)].place;
			const bool held = (owner == drag && (moved || carrying)) || (carrying_group() && chosen(owner) && place == "bench");
			if (hidden(owner) || (!held && place != "bench" && place != "in")) {
				continue;
			}
			if (held) {
				const Rect r = drawn(owner);
				const double x = bench_cm_x(r.cx()), z = bench_cm_z(r.y), along = t.length_cm;
				points = { tubing::Point{ x, z }, tubing::Point{ x, z + along } };
				a = tubing::End{};
				b = tubing::End{};
				layer = 0;
				carried = vessel_body[static_cast<size_t>(owner)] >= 0 ? bodies[static_cast<size_t>(vessel_body[static_cast<size_t>(owner)])].layer : 1;
			}
		}
		const tubing::Pictured p = tubing::pictured(points, 0.1 * t.bend_mm, a, b, static_cast<double>(layer) * gap_cm, glass::glass_tubing().bridge * static_cast<double>(layer));
		if (!p.path.good()) {
			continue;
		}
		// its glass, and what lies in it: each liquid slug a layer of its own (its colour a band along the path); the
		// tube's one index its largest liquid slug's
		ItemView glass;
		glass.id = t.id;
		glass.kind = "vessel";
		glass.place = "bench";
		glass.celsius = view.room_celsius;
		SubstanceView wall;
		wall.species = "glass";
		wall.phase = 's';
		wall.wall = true;
		wall.mol = 0.1;
		wall.g = 6.0;
		glass.contents.push_back(wall);
		OpticsTube tube;
		tube.path = p.path;
		tube.bore = t.bore_mm * 1e-3;
		tube.wall = t.wall_mm * 1e-3;
		const TubingView::Slug *most = nullptr;
		for (const TubingView::Slug &s : t.slugs) {
			OpticsTube::Slug o;
			o.to = p.picture(s.to_cm * 0.01);
			o.liquid = s.liquid;
			if (s.liquid) {
				o.layer = static_cast<int>(glass.layers.size());
				glass.layers.push_back(s.holds);
				most = most == nullptr || s.holds.liquid_ml > most->holds.liquid_ml ? &s : most;
			}
			tube.slugs.push_back(o);
		}
		if (!tube.slugs.empty()) {
			tube.slugs.back().to = p.path.length();
		}
		if (most != nullptr) {
			glass.celsius = most->celsius;
			glass.liquid_ml = glass.condensed_ml = t.liquid_ml;
			glass.contents.insert(glass.contents.end(), most->holds.contents.begin(), most->holds.contents.end());
		}
		tubing_glass.push_back(std::move(glass));
		tubing_tubes.push_back(std::move(tube));
		OpticsBody section;
		section.item = &tubing_glass.back();
		section.tubing = &tubing_tubes.back();
		section.x = BENCH.x; // (where the bench's own origin stands: its left edge, its lowest row's foot)
		section.y = BENCH.y + static_cast<float>(view.rows) * square() - STAND * px_scale();
		const auto stretch = [&](double from, double to, int host) {
			if (!(to - from > 1e-6)) {
				return static_cast<OpticsBody *>(nullptr);
			}
			OpticsBody s = section;
			s.tubing_from = from;
			s.tubing_to = to;
			if (carried >= 0) {
				s.layer = carried; // (a carried thermometer's stem: with its bulb)
			}
			// in a vessel that stands on the bench: of its complex (one in hand is carried away from it)
			if (host >= 0 && host < static_cast<int>(vessel_body.size()) && vessel_body[static_cast<size_t>(host)] >= 0 && bodies[static_cast<size_t>(vessel_body[static_cast<size_t>(host)])].layer == 0) {
				s.within = vessel_body[static_cast<size_t>(host)];
			}
			bodies.push_back(s);
			return &bodies.back();
		};
		stretch(0.0, p.cuts[0], a.item);
		if (OpticsBody *bridge = stretch(p.cuts[0], p.cuts[1], -1)) {
			bridge->layer_to = layer;
		}
		if (OpticsBody *rest = stretch(p.cuts[1], p.cuts[2], -1); rest != nullptr && carried < 0) {
			rest->layer = layer;
			rest->depth = static_cast<float>(static_cast<double>(layer) * gap_px);
		}
		if (OpticsBody *bridge = stretch(p.cuts[2], p.cuts[3], -1)) {
			bridge->layer_to = layer;
		}
		stretch(p.cuts[3], p.path.length(), b.item);
	}
	// the wires and the rigs between things on the bench
	for (const Wire &w : view.wires) {
		const int a = item_index(w.from), b = shown_as(item_index(w.to));
		float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		if (a < 0 || b < 0 || shown_as(a) == b || !on_bench(shown_as(a)) || !on_bench(b) || !out_point(a, x0, y0)) {
			continue;
		}
		in_point(b, x1, y1);
		bar(w.from + ">" + w.to, "wire", x0, y0, x1, y1, 2.0f * px_scale(), "wire", false); // (Stage 134: at the bench's scale)
	}
	for (const Rig &r : view.rigs) {
		const int a = item_index(r.from);
		float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		if (a < 0 || !on_bench(shown_as(a)) || !rig_ends(r, x0, y0, x1, y1)) {
			continue;
		}
		bar(r.from + ">" + r.item + "." + r.control, "rig", x0, y0, x1, y1, 2.0f, "rig", false);
		thing(r.from + ">" + r.item + "." + r.control, "knob", OpticsBody::Slab, Rect{ x1 - 4, y1 - 4, 8, 8 }, 4.0f, "rig", nullptr, false);
	}
	// what each monitor senses (§13.3, Stage 26): a dashed line, unlike a wire or a rig
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		if (!sensing_ends(i, x0, y0, x1, y1)) {
			continue;
		}
		bar(id(i) + ">sense", "sense", x0, y0, x1, y1, 2.0f * px_scale(), "sense", false);
		bodies.back().dash = SENSE_DASH; // one body, dashed by the pass, not a body a dash
	}
	// what is drawn on the wall behind them (GAME_SPEC §12.3): the draw list's first part, as flat greys
	// (at the view: the room laid out anew, its depths with it, so the view is the same room larger: Stage 42)
	const auto room_now = [&]() {
	OpticsRoom room;
	room.table = view.table; // (Stage 148: the lab's, which its view names; the probes' room is this one: ui_readout.cpp)
	const float scale = vw.scale;
	room.x = sx(ROOM.x);
	room.y = sy(ROOM.y);
	room.w = ROOM.w * scale;
	room.h = ROOM.h * scale;
	room.wall_px *= scale;
	room.gap_px *= scale;
	room.px_per_cm = glass_px_per_cm() * scale; // (Stage 97: a tubing at the glassware's scale; Stage 102: the bench's)
	room.cube_x = sx(960.0f);
	room.cube_y = sy(540.0f);
	room.pixel = scale;
	room.pixel_x0 = sx(0.0f);
	room.pixel_y0 = sy(0.0f);
	room.bench = WALL_RADIANCE;
	room.level = room_level; // (Stage 90) the room's lights
	room.elsewhere = DARK_RADIANCE;
	room.kelvin = view.room_celsius + 273.15; // Stage 46: what the long-wave range sees the room by
	room.range = infrared ? 1 : 0;
	// The wall behind and the room in front are endless white planes ruled as the bench is (the user's word,
	// Stage 33). Beyond the screen and in front they are seen only far off or turned about, so as one
	// radiance: the wall's, less what its ruling takes (a line a pixel wide each way in every square).
	{
		const auto lin = [](double v) { return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
		const double ruled = lin(((WALL_GRID >> 24) & 0xff) / 255.0), sq = std::max(static_cast<double>(square()), 2.0); // (the layout's: its ruling is as much larger as its squares)
		const double share = 2.0 / sq - 1.0 / (sq * sq);
		room.beyond = WALL_RADIANCE - share * (WALL_RADIANCE - ruled);
		// (Stage 78) and the faces ruled so, now that a mirror shows them: a line each way every square, its mean the
		// same `beyond`
		room.face_white = WALL_RADIANCE;
		room.face_ruled = ruled;
		room.face_pitch = sq * scale;
		room.face_line = scale;
		// The room is a cube twice the screen's width on a side, each face ruled in sixteen cells across, the
		// cells along its twelve edges black (the user's word: endless white planes left a vessel all but
		// unseen; rays bent far, as at a rim, come to the black cells). What glass reflects is the room as a
		// whole: its faces' mean.
		room.cube = 3840.0 * scale;
		room.cube_cell = room.cube / 16.0;
		room.edge = 0.0;
		const double black = 1.0 - (14.0 / 16.0) * (14.0 / 16.0);
		room.front = (1.0 - black) * room.beyond + black * room.edge;
	}
	paint();
	const auto radiance = [](uint32_t c) {
		const auto lin = [](double v) { return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
		return 0.2126 * lin(((c >> 24) & 0xff) / 255.0) + 0.7152 * lin(((c >> 16) & 0xff) / 255.0) + 0.0722 * lin(((c >> 8) & 0xff) / 255.0);
	};
	// each shape on the pixels the host paints it on: those whose centres it covers (a GPU's rule, without
	// antialiasing), an outline's stroke centred on its edges; so the wall seen through a vessel is the wall
	// drawn beside it, pixel for pixel (a line one pixel wide on a whole coordinate is one row, not two halves)
	const auto shape = [&](double x0, double y0, double x1, double y1, double r) {
		const double left = std::ceil(x0 - 0.5), right = std::ceil(x1 - 0.5), top = std::ceil(y0 - 0.5), bottom = std::ceil(y1 - 0.5);
		if (right > left && bottom > top) {
			room.shapes.push_back(OpticsShape{ static_cast<float>(left), static_cast<float>(top), static_cast<float>(right - left), static_cast<float>(bottom - top), r });
		}
	};
	for (int i = 0; i < list.above; ++i) {
		const DrawCommand &c = list.commands[static_cast<size_t>(i)];
		const double r = radiance(c.color);
		const double x = c.x, y = c.y, half = c.width / 2.0;
		if (c.type == DrawCommand::Rect) {
			shape(x, y, x + c.w, y + c.h, r);
		} else if (c.type == DrawCommand::Outline) {
			const double right = x + c.w, bottom = y + c.h;
			shape(x - half, y - half, right + half, y + half, r);
			shape(x - half, bottom - half, right + half, bottom + half, r);
			shape(x - half, y - half, x + half, bottom + half, r);
			shape(right - half, y - half, right + half, bottom + half, r);
		} else if (c.type == DrawCommand::Line && c.y == c.h) { // straight across or up: a thin rectangle
			shape(std::min(x, static_cast<double>(c.w)), y - half, std::max(x, static_cast<double>(c.w)), y + half, r);
		} else if (c.type == DrawCommand::Line && c.x == c.w) {
			shape(x - half, std::min(y, static_cast<double>(c.h)), x + half, std::max(y, static_cast<double>(c.h)), r);
		}
	}
	room_drawn = room; // (Stage 61: as painted, for a supply's picture where no body is)
	{
		int k = 0;
		for (const Rect &box : { CABINET, OUTBOX }) { // (where the pass leaves the wall to the screen's drawing)
			const Rect s = on_screen(box);
			room.panels[k][0] = s.x;
			room.panels[k][1] = s.y;
			room.panels[k][2] = s.w;
			room.panels[k][3] = s.h;
			++k;
		}
	}
	// (Stage 61) behind glass the panels are the wall as the bench rules it: its grid continued over them
	{
		const double ruled_r = radiance(WALL_GRID);
		// (drawn behind glass only: bare, the panels are as the screen paints them)
		const auto glass = [&](double x0, double y0, double x1, double y1, double r) {
			const double left = std::ceil(x0 - 0.5), right = std::ceil(x1 - 0.5), top = std::ceil(y0 - 0.5), bottom = std::ceil(y1 - 0.5);
			if (right > left && bottom > top) {
				room.glass_shapes.push_back(OpticsShape{ static_cast<float>(left), static_cast<float>(top), static_cast<float>(right - left), static_cast<float>(bottom - top), r });
			}
		};
		const float sq = square();
		for (const Rect &box : { CABINET, OUTBOX }) {
			const float c0 = std::floor((box.x - BENCH.x) / sq), c1 = std::ceil((box.x + box.w - BENCH.x) / sq);
			for (float c = c0; c <= c1; c += 1.0f) {
				const float x = BENCH.x + c * sq;
				if (x >= box.x && x <= box.x + box.w) {
					glass(sx(x - 1.0f), sy(box.y), sx(x), sy(box.y + box.h), ruled_r);
				}
			}
			const float r0 = std::floor((box.y - BENCH.y) / sq), r1 = std::ceil((box.y + box.h - BENCH.y) / sq);
			for (float r = r0; r <= r1; r += 1.0f) {
				const float y = BENCH.y + r * sq;
				if (y >= box.y && y <= box.y + box.h) {
					glass(sx(box.x), sy(y - 1.0f), sx(box.x + box.w), sy(y), ruled_r);
				}
			}
		}
	}
	return room;
	};
	// The probes read the room as it is laid out, whatever the view (Stage 42); the screen shows it at the view
	OpticsRoom whole;
	if (zoomed()) {
		const View seen = vw;
		vw = view_whole(VIEW_ROOM);
		whole = room_now();
		vw = seen;
	}
	OpticsRoom room = room_now(); // (and the draw list, at the view)
	if (!zoomed()) {
		whole = room;
	}
	room_was = room; // (Stage 61: the wall a supply's picture is captured against)
	// while the view moves, the scene stands as it was made: the host carries its pixels to the view now
	if (!view_moving() || scene.table.empty()) {
		if (!zoomed()) {
			optics_compose(scene, room, bodies);
		} else {
			optics_compose(scene, room, at_view(bodies));
			clip_rectangles();
		}
		composed_at = vw;
	}
	read_probes(bodies, before_probes, after_probes, whole);
}

} // namespace lab
