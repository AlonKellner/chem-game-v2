// The lab's instruments (GAME_SPEC §13, Readings; Stage 50).
#include "lab/instruments.hpp"
#include "chem/math.hpp"
#include "lab/instruments_data.hpp"
#include "lab/shock.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace lab::instruments {

// (Stage 140, design) an LED at its test current glows as a lamp at its full power, to the eye: the core's light a
// pixel of path its peak at this multiple of the room's
constexpr double LED_GLOW = 2.0;

namespace {

using json = nlohmann::json;

struct Data {
	std::vector<Balance> balances;
	Meter thermometer, ph, gauge;
	ConductivityMeter conductivity; // (Stage 65)
	Multimeter multimeter; // (Stage 110)
	Supply supply; // (Stage 151)
	Rack rack; // (Stage 423)
	Refractometer refractometer; // (Stage 474)
	WaterTap tap; // (Stage 1164)
	DensityMeter density; // (Stage 474)
	Led led; // (Stage 140)
	double lead_ohms = 0.0;
	double hand = 0.1, reference = 8000.0, hand_force = 79.8, hand_speed = 0.3;
	std::vector<std::pair<std::string, double>> walls;
};

const Data &data() {
	static const Data d = [] {
		Data o;
		const json j = json::parse(INSTRUMENTS_JSON);
		o.reference = j.at("reference_density_kg_m3").get<double>();
		for (const json &b : j.at("balances")) {
			o.balances.push_back(Balance{ b.at("name").get<std::string>(), b.at("readability_g").get<double>(), b.at("capacity_g").get<double>(), b.at("linearity_g").get<double>() });
		}
		o.thermometer = Meter{ j.at("thermometer").at("resolution_c").get<double>(), j.at("thermometer").at("accuracy_c").get<double>(), j.at("thermometer").value("time_constant_s", 0.0) };
		o.ph = Meter{ j.at("ph_meter").at("resolution").get<double>(), j.at("ph_meter").at("accuracy").get<double>() };
		o.ph.least_ml = j.at("ph_meter").at("least_ml").get<double>(); // (Stage 256)
		const json &c = j.at("conductivity_meter");
		o.conductivity.accuracy = c.at("accuracy").get<double>();
		o.conductivity.least_ml = c.at("least_ml").get<double>(); // (Stage 256)
		for (const json &r : c.at("ranges_us_cm")) {
			o.conductivity.ranges.emplace_back(r.at(0).get<double>(), r.at(1).get<double>());
		}
		o.gauge = Meter{ j.at("gauge").at("resolution_kpa").get<double>(), j.at("gauge").at("accuracy_kpa").get<double>() };
		const json &mm = j.at("multimeter"); // (Stage 110)
		o.multimeter = Multimeter{ mm.at("input_ohms").get<double>(), mm.at("range_v").get<double>(), mm.at("resolution_v").get<double>(), mm.at("accuracy").get<double>(), mm.at("counts").get<int>() };
		o.multimeter.range2_v = mm.at("range2_v").get<double>(); // (Stage 151)
		o.multimeter.resolution2_v = mm.at("resolution2_v").get<double>();
		o.multimeter.range_a = mm.at("range_a").get<double>();
		o.multimeter.resolution_a = mm.at("resolution_a").get<double>();
		o.multimeter.range2_a = mm.at("range2_a").get<double>();
		o.multimeter.resolution2_a = mm.at("resolution2_a").get<double>();
		o.multimeter.accuracy_a = mm.at("accuracy_a").get<double>();
		o.multimeter.counts_a = mm.at("counts_a").get<int>();
		o.multimeter.burden_ohms = mm.at("burden_ohms").get<double>();
		const json &ld = j.at("led"); // (Stage 140)
		o.led = Led{ ld.at("saturation_a").get<double>(), ld.at("ideality").get<double>(), ld.at("series_ohms").get<double>(), ld.at("peak_nm").get<double>(), ld.at("fwhm_nm").get<double>(),
			ld.at("test_a").get<double>(), ld.at("mcd").get<double>() };
		const json &rk = j.at("rack"); // (Stage 423)
		o.rack = Rack{ rk.at("hole_mm").get<double>(), rk.at("height_mm").get<double>(), rk.at("wire_mm").get<double>() };
		const json &rf = j.at("refractometer"); // (Stage 474)
		o.refractometer.low = rf.at("range").at(0).get<double>();
		o.refractometer.high = rf.at("range").at(1).get<double>();
		o.refractometer.resolution = rf.at("resolution").get<double>();
		o.refractometer.accuracy = rf.at("accuracy").get<double>();
		o.refractometer.prism_c = rf.at("prism_c").get<double>();
		o.refractometer.drop_ml = rf.at("drop_ml").get<double>();
		o.refractometer.drops = rf.at("drops").get<int>();
		o.refractometer.least_drops = rf.at("least_drops").get<int>();
		o.refractometer.line_nm = rf.at("line_nm").get<double>();
		o.refractometer.air_k0 = rf.at("air_k0").get<double>();
		o.refractometer.air_k1 = rf.at("air_k1").get<double>();
		o.refractometer.air_k2 = rf.at("air_k2").get<double>();
		o.refractometer.air_k3 = rf.at("air_k3").get<double>();
		o.refractometer.air_k = rf.at("air_k").get<double>();
		o.refractometer.air_pa = rf.at("air_pa").get<double>();
		const json &wt = j.at("water_tap"); // (Stage 1164)
		o.tap = WaterTap{ wt.at("full_ml_s").get<double>(), wt.at("bore_mm").get<double>(), wt.at("rim_mm").get<double>(), wt.at("reach_squares").get<double>(), wt.at("main_mol").get<double>(),
			wt.at("sink_squares").get<double>(), wt.at("sink_deep_cm").get<double>(), wt.at("drain_mm").get<double>(), wt.at("sink_film_mm").get<double>() }; // (Stage 1373: its sink)
		const json &dm = j.at("density_meter"); // (Stage 474)
		o.density.low = dm.at("range_g_cm3").at(0).get<double>();
		o.density.high = dm.at("range_g_cm3").at(1).get<double>();
		o.density.resolution = dm.at("resolution_g_cm3").get<double>();
		o.density.accuracy = dm.at("accuracy_g_cm3").get<double>();
		o.density.low_c = dm.at("range_c").at(0).get<double>();
		o.density.high_c = dm.at("range_c").at(1).get<double>();
		o.density.resolution_c = dm.at("resolution_c").get<double>();
		o.density.accuracy_c = dm.at("accuracy_c").get<double>();
		o.density.sample_ml = dm.at("sample_ml").get<double>();
		o.density.cell_w_k = dm.at("cell_w_k").get<double>();
		const json &ps = j.at("supply"); // (Stage 151)
		o.supply = Supply{ ps.at("range_v").get<double>(), ps.at("range_a").get<double>(), ps.at("step_v").get<double>(), ps.at("step_a").get<double>(), ps.at("accuracy_v").get<double>(),
			ps.at("offset_v").get<double>(), ps.at("accuracy_a").get<double>(), ps.at("offset_a").get<double>(), ps.at("output_ohms").get<double>() };
		const json &lead = j.at("lead");
		o.lead_ohms = lead.at("copper_ohm_m").get<double>() * lead.at("length_m").get<double>() / (lead.at("section_mm2").get<double>() * 1e-6);
		o.hand = j.at("hand").get<double>();
		o.hand_force = j.at("hand_force_n").get<double>(); // (Stage 79)
		o.hand_speed = j.at("hand_speed_m_s").get<double>();
		for (const auto &[name, density] : j.at("walls_g_cm3").items()) {
			o.walls.emplace_back(name, density.get<double>());
		}
		// (Stage 1452) borosilicate glass's: data/walls.json's, its one home (shock's materials); (Stage 1795) fused silica's too
		for (const shock::Material &m : shock::materials()) {
			if (m.density > 0.0) {
				o.walls.emplace_back(m.id, m.density / 1000.0);
			}
		}
		return o;
	}();
	return d;
}

} // namespace

const std::vector<Balance> &balances() {
	return data().balances;
}

const Balance *finest_balance(double load_g) {
	const Balance *best = nullptr;
	for (const Balance &b : data().balances) {
		if (load_g <= b.capacity_g && (best == nullptr || b.readability_g < best->readability_g)) {
			best = &b;
		}
	}
	return best;
}

const Balance *balance(std::string_view name) {
	for (const Balance &b : data().balances) {
		if (b.name == name) {
			return &b;
		}
	}
	return nullptr;
}

Meter thermometer() {
	return data().thermometer;
}

Meter ph_meter() {
	return data().ph;
}

ConductivityMeter conductivity_meter() {
	return data().conductivity;
}

double conductivity_reading(const ConductivityMeter &meter, double truth_us_cm, double share, double *resolution, bool rounds) {
	const double offset = truth_us_cm * (1.0 + meter.accuracy * share);
	double step = meter.ranges.empty() ? 0.01 : meter.ranges.back().second;
	for (const auto &[top, r] : meter.ranges) {
		if (std::abs(offset) < top) {
			step = r;
			break;
		}
	}
	if (resolution != nullptr) {
		*resolution = step;
	}
	return rounded(offset, rounds ? step : 0.0);
}

Meter gauge() {
	return data().gauge;
}

Multimeter multimeter() {
	return data().multimeter;
}

double lead_ohms() {
	return data().lead_ohms;
}

double volts_reading(const Multimeter &meter, double truth_v, double share, bool rounds) {
	const double step = meter.volts_step(truth_v);
	const double offset = truth_v + (meter.accuracy * std::abs(truth_v) + static_cast<double>(meter.counts) * step) * share;
	return rounded(offset, rounds ? step : 0.0);
}

std::optional<double> amps_reading(const Multimeter &meter, double truth_a, double share, bool rounds) {
	if (!(std::abs(truth_a) <= meter.range2_a)) {
		return std::nullopt;
	}
	const double step = meter.amps_step(truth_a);
	return rounded(truth_a + (meter.accuracy_a * std::abs(truth_a) + static_cast<double>(meter.counts_a) * step) * share, rounds ? step : 0.0);
}

Supply supply() {
	return data().supply;
}

Rack rack() {
	return data().rack;
}

WaterTap water_tap() {
	return data().tap;
}

Refractometer refractometer() {
	return data().refractometer;
}

double air_index(const Refractometer &m, double kelvin, double pa) {
	// (Ciddor 1996, his eq. 1: standard dry air with 450 ppm of CO2; its refractivity in proportion to its density, as an
	// ideal gas's p / T)
	const double s2 = 1.0e6 / (m.line_nm * m.line_nm); // 1/um^2
	const double standard = (m.air_k1 / (m.air_k0 - s2) + m.air_k3 / (m.air_k2 - s2)) * 1e-8;
	return kelvin > 0.0 && pa > 0.0 ? 1.0 + standard * (pa / m.air_pa) * (m.air_k / kelvin) : 1.0;
}

DensityMeter density_meter() {
	return data().density;
}

Led led() {
	return data().led;
}

std::array<double, 401> led_glow(const Led &led, double amps) {
	std::array<double, 401> out{};
	const double scale = LED_GLOW * std::max(amps, 0.0) / led.test_a, sigma = led.fwhm_nm / 2.354820045;
	for (size_t i = 0; i < out.size(); ++i) {
		const double d = (380.0 + static_cast<double>(i) - led.peak_nm) / sigma;
		out[i] = scale * chem::portable::exp(-0.5 * d * d);
	}
	return out;
}

double led_amps(const Led &led, double volts, double kelvin) {
	// V = n Vt ln(I / Is + 1) + I Rs, solved for I by bisection on its junction's drop (it rises in it)
	const double vt = led.ideality * 8.314462618 * kelvin / 96485.33212;
	double lo = std::min(0.0, volts), hi = std::max(0.0, volts);
	for (int k = 0; k < 200; ++k) {
		const double vj = 0.5 * (lo + hi);
		const double i = led.saturation_a * chem::portable::expm1(vj / vt);
		(vj + i * led.series_ohms < volts ? lo : hi) = vj;
	}
	return led.saturation_a * chem::portable::expm1(0.5 * (lo + hi) / vt);
}

double hand() {
	return data().hand;
}

double hand_force() {
	return data().hand_force;
}

double hand_speed() {
	return data().hand_speed;
}

double reference_density() {
	return data().reference;
}

double wall_density(std::string_view species) {
	for (const auto &[name, density] : data().walls) {
		if (name == species) {
			return density;
		}
	}
	return 0.0;
}

double share(uint64_t seed, std::string_view key) {
	uint64_t h = 1469598103934665603ull; // FNV-1a, 64 bits
	for (const char c : key) {
		h ^= static_cast<uint8_t>(c);
		h *= 1099511628211ull;
	}
	uint64_t z = h + seed * 0x9e3779b97f4a7c15ull + 0x9e3779b97f4a7c15ull; // SplitMix64
	z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
	z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
	z ^= z >> 31;
	return static_cast<double>(z >> 11) / static_cast<double>(1ull << 52) - 1.0; // 53 bits to [-1, 1)
}

double lagged(double reading, double truth, double dt, double tau) {
	return tau > 0.0 ? reading + (truth - reading) * (1.0 - chem::portable::exp(-dt / tau)) : truth;
}

double rounded(double value, double resolution) {
	return resolution > 0.0 ? std::round(value / resolution) * resolution : value;
}

double conventional_g(double mass_g, double volume_cm3, double air_kg_m3) {
	const double air_g_cm3 = air_kg_m3 * 1e-3;
	return (mass_g - air_g_cm3 * volume_cm3) / (1.0 - air_kg_m3 / reference_density());
}

double linearity_g(const Balance &model, double gross_g, double share) {
	return share * model.linearity_g * std::clamp(gross_g / model.capacity_g, 0.0, 1.0);
}

double display_g(const Balance &model, double gross_g, double tare_g, double share, bool rounds) {
	return rounded(gross_g + linearity_g(model, gross_g, share) - (tare_g + linearity_g(model, tare_g, share)), rounds ? model.readability_g : 0.0);
}

double marks_ml(double ml, double spacing_ml, double error, double share) {
	return rounded(ml * (1.0 + error * share), spacing_ml);
}

std::string check_I1(const std::vector<Read> &reads) {
	for (const Read &r : reads) {
		// within its error and half its resolution (and a hair of rounding), and a multiple of its resolution
		const double slack = 1e-9 * std::max(1.0, std::fabs(r.truth));
		const double off = std::fabs(r.reading - r.truth);
		const double steps = r.resolution > 0.0 ? r.reading / r.resolution : 0.0;
		char line[256];
		if (!(off <= r.error + r.resolution / 2.0 + slack)) {
			std::snprintf(line, sizeof line, "I1: %s reads %.10g, %.3g from its truth %.10g, past its error %.3g and half its resolution %.3g", r.what.c_str(), r.reading, off, r.truth, r.error,
					r.resolution / 2.0);
			return line;
		}
		if (r.resolution > 0.0 && std::fabs(steps - std::round(steps)) > 1e-6) {
			std::snprintf(line, sizeof line, "I1: %s reads %.10g, not a multiple of its resolution %.3g", r.what.c_str(), r.reading, r.resolution);
			return line;
		}
	}
	return "";
}

std::string display_text(const Balance &model, std::optional<double> display_g, bool overload) {
	if (!display_g) {
		return "";
	}
	if (overload) {
		return "OL";
	}
	const int decimals = std::max(0, static_cast<int>(std::lround(-chem::portable::log10(model.readability_g))));
	char text[64];
	// (a reading of -0 reads 0)
	std::snprintf(text, sizeof text, "%.*f g", decimals, std::fabs(*display_g) < 0.5 * model.readability_g ? 0.0 : *display_g);
	return text;
}

void plot_display(const std::string &text, Picture &p) {
	p.w = 96;
	p.h = 15;
	p.rgb.assign(static_cast<size_t>(p.w) * static_cast<size_t>(p.h) * 3, 0);
	static constexpr uint8_t LIT[3] = { 70, 235, 190 }, DIM[3] = { 5, 11, 9 };
	const auto bar = [&](int x0, int y0, int x1, int y1, const uint8_t *c) {
		for (int y = y0; y <= y1; ++y) {
			for (int x = x0; x <= x1; ++x) {
				if (x >= 0 && x < p.w && y >= 0 && y < p.h) {
					uint8_t *px = &p.rgb[(static_cast<size_t>(y) * static_cast<size_t>(p.w) + static_cast<size_t>(x)) * 3];
					px[0] = c[0];
					px[1] = c[1];
					px[2] = c[2];
				}
			}
		}
	};
	// segments a to g as bits 1 to 64
	const auto mask = [](char c) -> int {
		static constexpr int DIGITS[10] = { 63, 6, 91, 79, 102, 109, 125, 7, 127, 111 };
		return c >= '0' && c <= '9' ? DIGITS[c - '0'] : c == '-' ? 64 : c == 'O' ? 63 : c == 'L' ? 56 : c == 'g' ? 111 : 0;
	};
	const auto advance = [](char c) { return c == '.' ? 2 : c == ' ' ? 4 : c == 'g' ? 4 : 7; };
	int width = 0;
	for (const char c : text) {
		width += advance(c);
	}
	int x = p.w - 3 - width;
	const int y0 = 3;
	for (const char c : text) {
		if (c == '.') {
			bar(x - 1, y0 + 8, x - 1, y0 + 8, LIT);
		} else if (c == 'g') {
			// the unit: a small lowercase g, lower than the digits and dimmer, a legend beside them as a balance prints
			// it (in seven segments a g is a 9: "0.00 g" read as "0.009")
			// (a round bowl over a hooked tail, from the digits' middle to below their foot)
			static constexpr uint8_t ROWS[6] = { 3, 5, 5, 3, 1, 6 }, UNIT[3] = { 40, 150, 120 };
			for (int r = 0; r < 6; ++r) {
				for (int b = 0; b < 3; ++b) {
					if ((ROWS[r] >> (2 - b) & 1) != 0) {
						bar(x + b, y0 + 4 + r, x + b, y0 + 4 + r, UNIT);
					}
				}
			}
		} else if (c != ' ') {
			const int m = mask(c);
			const bool digit = true; // a digit's place shows its unlit segments faintly
			const auto seg = [&](int bit, int x0, int ya, int x1, int yb) {
				if ((m & bit) != 0) {
					bar(x0, ya, x1, yb, LIT);
				} else if (digit) {
					bar(x0, ya, x1, yb, DIM);
				}
			};
			seg(1, x + 1, y0, x + 3, y0);
			seg(2, x + 4, y0 + 1, x + 4, y0 + 3);
			seg(4, x + 4, y0 + 5, x + 4, y0 + 7);
			seg(8, x + 1, y0 + 8, x + 3, y0 + 8);
			seg(16, x, y0 + 5, x, y0 + 7);
			seg(32, x, y0 + 1, x, y0 + 3);
			seg(64, x + 1, y0 + 4, x + 3, y0 + 4);
		}
		x += advance(c);
	}
	uint64_t h = 1469598103934665603ull;
	for (const uint8_t b : p.rgb) {
		h = (h ^ b) * 1099511628211ull;
	}
	p.hash = h ^ 0x6261616c616e6365ull; // apart from a spectrum's picture of the same pixels
}

std::vector<Segment> segments(const std::string &text, int wide) {
	constexpr float THICK = 0.62f, GAP = 0.12f, SLANT = 0.09f; // half a segment's width, what parts two of them, and the lean: units
	const auto advance = [](char c) { return c == '.' || c == ':' ? 2 : 7; };
	static constexpr int DIGITS[10] = { 63, 6, 91, 79, 102, 109, 125, 7, 127, 111 }; // segments a to g as bits 1 to 64
	// a to g: each from one corner of the place to another (0 to 2 down, 0 and 1 across)
	static constexpr int ENDS[7][4] = { { 0, 0, 1, 0 }, { 1, 0, 1, 1 }, { 1, 1, 1, 2 }, { 0, 2, 1, 2 }, { 0, 1, 0, 2 }, { 0, 0, 0, 1 }, { 0, 1, 1, 1 } };
	std::vector<Segment> lit, all;
	const auto put = [&](float ax, float ay, float bx, float by, float thick, bool on) {
		const float l = std::sqrt((bx - ax) * (bx - ax) + (by - ay) * (by - ay)), ux = (bx - ax) / l, uy = (by - ay) / l;
		const auto at = [&](float u, float v) {
			const float x = ax + u * ux - v * uy, y = ay + u * uy + v * ux;
			return std::array<float, 2>{ x + SLANT * (7.5f - y), y };
		};
		Segment s;
		s.lit = on;
		const std::array<float, 2> p[6] = { at(GAP, 0.0f), at(GAP + thick, -thick), at(l - GAP - thick, -thick), at(l - GAP, 0.0f), at(l - GAP - thick, thick), at(GAP + thick, thick) };
		for (size_t k = 0; k < 6; ++k) {
			s.at[2 * k] = p[k][0];
			s.at[2 * k + 1] = p[k][1];
		}
		(on ? lit : all).push_back(s);
	};
	const auto point = [&](float x, float y) { put(x - THICK - GAP, y, x + THICK + GAP, y, 0.5f * THICK, true); };
	int width = 0;
	for (const char c : text) {
		width += advance(c);
	}
	float x = static_cast<float>(wide - 3 - width);
	for (const char c : text) {
		if (c == '.') {
			point(x - 0.5f, 11.5f);
		} else if (c == ':') {
			point(x - 0.5f, 5.5f);
			point(x - 0.5f, 9.5f);
		} else if (c != ' ') {
			const int m = c >= '0' && c <= '9' ? DIGITS[c - '0'] : c == '-' ? 64 : c == 'O' ? 63 : c == 'L' ? 56 : 0;
			for (int k = 0; k < 7; ++k) {
				put(x + 0.5f + 4.0f * static_cast<float>(ENDS[k][0]), 3.5f + 4.0f * static_cast<float>(ENDS[k][1]), x + 0.5f + 4.0f * static_cast<float>(ENDS[k][2]), 3.5f + 4.0f * static_cast<float>(ENDS[k][3]),
						THICK, (m >> k & 1) != 0);
			}
		}
		x += static_cast<float>(advance(c));
	}
	all.insert(all.end(), lit.begin(), lit.end());
	return all;
}

void plot_segments(const std::string &text, Picture &p, int wide, int fine) {
	uint64_t h = 1469598103934665603ull ^ 0x7365676d656e7473ull; // (by what it says: the picture is that and its size's alone)
	for (const char c : text + "/" + std::to_string(wide) + "/" + std::to_string(fine)) {
		h = (h ^ static_cast<uint8_t>(c)) * 1099511628211ull;
	}
	if (p.hash == h && p.w == wide * fine && p.h == SEGMENTS_HIGH * fine) {
		return;
	}
	p.w = wide * fine;
	p.h = SEGMENTS_HIGH * fine;
	p.hash = h;
	p.rgb.resize(static_cast<size_t>(p.w) * static_cast<size_t>(p.h) * 3);
	for (size_t k = 0; k < p.rgb.size(); ++k) {
		p.rgb[k] = SEGMENT_GLASS[k % 3];
	}
	const float f = static_cast<float>(fine);
	for (const Segment &s : segments(text, wide)) {
		float lo_x = 1e9f, lo_y = 1e9f, hi_x = -1e9f, hi_y = -1e9f;
		for (size_t k = 0; k < 6; ++k) {
			lo_x = std::min(lo_x, s.at[2 * k] * f);
			hi_x = std::max(hi_x, s.at[2 * k] * f);
			lo_y = std::min(lo_y, s.at[2 * k + 1] * f);
			hi_y = std::max(hi_y, s.at[2 * k + 1] * f);
		}
		const std::array<uint8_t, 3> &c = s.lit ? SEGMENT_LIT : SEGMENT_UNLIT;
		for (int y = std::max(0, static_cast<int>(lo_y) - 1); y <= std::min(p.h - 1, static_cast<int>(hi_y) + 1); ++y) {
			for (int x = std::max(0, static_cast<int>(lo_x) - 1); x <= std::min(p.w - 1, static_cast<int>(hi_x) + 1); ++x) {
				float in = 1e9f; // how far within its six sides, pixels
				for (size_t k = 0; k < 6; ++k) {
					const size_t n = (k + 1) % 6;
					const float ax = s.at[2 * k] * f, ay = s.at[2 * k + 1] * f, ex = s.at[2 * n] * f - ax, ey = s.at[2 * n + 1] * f - ay;
					in = std::min(in, (ex * (static_cast<float>(y) + 0.5f - ay) - ey * (static_cast<float>(x) + 0.5f - ax)) / std::sqrt(ex * ex + ey * ey));
				}
				const float cover = std::clamp(in + 0.5f, 0.0f, 1.0f);
				uint8_t *px = &p.rgb[(static_cast<size_t>(y) * static_cast<size_t>(p.w) + static_cast<size_t>(x)) * 3];
				for (size_t n = 0; cover > 0.0f && n < 3; ++n) {
					px[n] = static_cast<uint8_t>(std::lround(static_cast<float>(px[n]) + cover * (static_cast<float>(c[n]) - static_cast<float>(px[n]))));
				}
			}
		}
	}
}

} // namespace lab::instruments
