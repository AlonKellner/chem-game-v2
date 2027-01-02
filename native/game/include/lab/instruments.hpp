#pragma once

#include "lab/spectrometer.hpp"

#include <cstdint>
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// The lab's instruments (GAME_SPEC §13, Readings; §16; Stage 50), pure: what each states of itself
// (data/instruments.json), the offsets a bench's seed draws for them, a reading, and a balance's conventional
// mass (OIML D 28). A reading is the truth plus an offset within the instrument's stated error, rounded to its
// resolution; the same bench draws the same instruments on every machine.
namespace lab::instruments {

// A balance's model: what it reads to, how much it takes, and its linearity (its most error), g
struct Balance {
	std::string name;
	double readability_g = 0.01, capacity_g = 620.0, linearity_g = 0.02;
};
// A meter's resolution and stated accuracy, in its own unit
struct Meter {
	double resolution = 0.1, accuracy = 0.2;
	double time_constant_s = 0.0; // its response, first order (Stage 52: a thermometer's); 0: at once
	double least_ml = 0.0; // (Stage 256) a probe's: the least liquid it reads (mL), a drop; less, a film, reads nothing
};
// A first-order instrument's reading a step on (Stage 52): toward `truth` by 1 - e^(-dt / tau)
double lagged(double reading, double truth, double dt, double tau);

const std::vector<Balance> &balances(); // in data/instruments.json's order; the first is a bench's default
const Balance *finest_balance(double load_g); // (Stage 1766) the finest that carries the load; null: none does
const Balance *balance(std::string_view name); // null if there is none of that name
Meter thermometer(); // °C
Meter ph_meter();
// (Stage 65) a conductivity meter: its accuracy, a share of its reading, and its ranges (uS/cm), each its top and its
// resolution, by rising top
struct ConductivityMeter {
	double accuracy = 0.005;
	std::vector<std::pair<double, double>> ranges;
	double least_ml = 0.0; // (Stage 256) as a pH meter's
};
ConductivityMeter conductivity_meter();
// what it reads of a truth (uS/cm), its offset drawn as `share`: the truth times 1 + accuracy x share, to the
// resolution of the first range whose top is above it (the last range's past them all); `resolution` the one used
// (Stage 405) not rounded where `rounds` is false (I1b off: every digit)
double conductivity_reading(const ConductivityMeter &meter, double truth_us_cm, double share, double *resolution = nullptr, bool rounds = true);
Meter gauge(); // a pressure gauge, kPa (Stage 54)
// (Stage 110) a multimeter on its DC volts: its input resistance (Ohm), its range and last digit (V), its accuracy a
// share of the reading plus some counts of its last digit; and a test lead's resistance (Ohm)
struct Multimeter {
	double input_ohms = 1.0e7, range_v = 6.0, resolution_v = 0.001, accuracy = 0.005;
	int counts = 2;
	// (Stage 151) its next volts range; its mA input's two ranges, accuracy and counts, and its burden (ohms)
	double range2_v = 60.0, resolution2_v = 0.01;
	double range_a = 0.06, resolution_a = 1e-5, range2_a = 0.4, resolution2_a = 1e-4, accuracy_a = 0.01;
	int counts_a = 3;
	double burden_ohms = 2.0;
	double volts_step(double v) const { return std::abs(v) < range_v ? resolution_v : resolution2_v; } // its last digit there
	double amps_step(double a) const { return std::abs(a) < range_a ? resolution_a : resolution2_a; }
};
Multimeter multimeter();
double lead_ohms();
// what it reads of a truth (V), its offset drawn as `share`: within accuracy x |truth| + counts x resolution, to its
// last digit (Stage 151: on the range the truth is in)
double volts_reading(const Multimeter &meter, double truth_v, double share, bool rounds = true);
// (Stage 151) what its mA input reads of a truth (A), alike; nothing past its top range (over: its display's "OL")
std::optional<double> amps_reading(const Multimeter &meter, double truth_a, double share, bool rounds = true);
// (Stage 151) a bench supply: what it can be set to and in what steps; its output within accuracy x setting + offset
// of its setting (and read back alike); its output's resistance
struct Supply {
	double range_v = 30.0, range_a = 3.0, step_v = 0.01, step_a = 0.001, accuracy_v = 0.005, offset_v = 0.02, accuracy_a = 0.005, offset_a = 0.005, output_ohms = 0.001;
};
Supply supply();
// (Stage 423, GAME_SPEC §13 rack) a test-tube rack: the widest tube its holes take, its top ring's height over its foot,
// its wire, mm
struct Rack {
	double hole_mm = 30.0, height_mm = 68.0, wire_mm = 3.0;
};
Rack rack();
// (Stage 474, GAME_SPEC §13 refractometer) an Abbe refractometer (an ATAGO NAR-1T): its range, its step and accuracy, its
// prisms' temperature, its sample's drops, its lamp's line; Ciddor's standard air (15 C, 101325 Pa) its index is against
struct Refractometer {
	double low = 1.3, high = 1.7, resolution = 1e-4, accuracy = 2e-4, prism_c = 20.0, drop_ml = 0.05, line_nm = 589.3;
	int drops = 3, least_drops = 2;
	double air_k0 = 238.0185, air_k1 = 5792105.0, air_k2 = 57.362, air_k3 = 167917.0, air_k = 288.15, air_pa = 101325.0;
};
Refractometer refractometer();
// the air's index at its line, at `kelvin` and `pa`: Ciddor's standard dry air's, its refractivity as the air's density
double air_index(const Refractometer &m, double kelvin, double pa);
// (Stage 1164, GAME_SPEC §13 water tap) a bench's cold tap: open all the way its flow, its nozzle's bore and rim, how far
// past its foot its spout stands, and what its main holds
struct WaterTap {
	double full_ml_s = 100.0, bore_mm = 8.0, rim_mm = 5.0, reach_squares = 3.0, main_mol = 5.0e4;
	// (Stage 1373) its sink, under its spout: as wide along the bench (squares, about the spout), as deep front to back,
	// and its drain's bore; the film of water its floor keeps, which does not run to its drain but dries
	double sink_squares = 6.0, sink_deep_cm = 30.0, drain_mm = 38.0, sink_film_mm = 0.05;
};
WaterTap water_tap();
// (Stage 474, GAME_SPEC §13 density meter) a portable oscillating U-tube density meter (an Anton Paar DMA 35)
struct DensityMeter {
	double low = 0.0, high = 3.0, resolution = 1e-4, accuracy = 1e-3; // g/cm^3
	double low_c = 0.0, high_c = 40.0, resolution_c = 0.1, accuracy_c = 0.2;
	double sample_ml = 2.0, cell_w_k = 0.42;
};
DensityMeter density_meter();
// (Stage 140) a red LED: Shockley's junction behind its series resistance; its light's spectrum and its intensity at its
// test current
struct Led {
	double saturation_a = 1e-18, ideality = 2.0, series_ohms = 10.0, peak_nm = 630.0, fwhm_nm = 20.0, test_a = 0.02, mcd = 1000.0;
};
Led led();
// the current through it at `volts` across it (A), its junction's at the room's temperature `kelvin`
double led_amps(const Led &led, double volts, double kelvin);
// its light at `amps` (from 380 nm, a nanometre a value), as a lamp's glow is given: its spectrum (a peak of its width)
// by its intensity at that current over its test current's
std::array<double, 401> led_glow(const Led &led, double amps);
double hand(); // how far a hand misses an amount aimed at, a share (0.10)
double hand_force(); // (Stage 79) the most a hand pushes or pulls a plunger with, N (a thumb's: 79.8)
double hand_speed(); // (Stage 79) the fastest a hand moves a plunger, m/s
double reference_density(); // the reference weights', kg/m^3 (OIML D 28: 8000)
// a wall species' density, g/cm^3: the air its glass or its rubber displaces on a balance (0: none known)
double wall_density(std::string_view species);

// A share uniform in [-1, 1], drawn from the seed and a key: FNV-1a of the key, through SplitMix64 with the seed
double share(uint64_t seed, std::string_view key);
// `value` to the nearest multiple of `resolution`
double rounded(double value, double resolution);

// What a load reads on a balance calibrated with reference weights (OIML D 28): its mass less the air it
// displaces, over the reference weights' own correction. g, from g, cm^3 and kg/m^3
double conventional_g(double mass_g, double volume_cm3, double air_kg_m3);
// A balance's linearity at a gross conventional mass: an offset in proportion to the load, at most its linearity
// at its capacity; `share` is its draw
double linearity_g(const Balance &model, double gross_g, double share);
// What a balance shows: the gross less the tare, each with its linearity, to its readability
double display_g(const Balance &model, double gross_g, double tare_g, double share, bool rounds = true);
// What marks read of a volume: the volume scaled by 1 + error × share, to the nearest mark
double marks_ml(double ml, double spacing_ml, double error, double share);

// One reading held to its truth (I1): what it reads, the truth, how far its instrument may be off, and its
// resolution (the reading is a multiple of it)
struct Read {
	std::string what; // "beaker: thermometer"
	double truth = 0.0, reading = 0.0, error = 0.0, resolution = 0.0;
};
// I1 (GAME_SPEC §18): every reading within its error and half its resolution of its truth, and a multiple of its
// resolution; "" when it holds, else a message starting "I1"
std::string check_I1(const std::vector<Read> &reads);

// A balance's display (Stage 50): its text ("123.45 g", "OL", "" when it is off) as seven segments lit on a dark
// glass, right-aligned, each digit's unlit segments faint; a picture its screen shows (its hash its content's)
std::string display_text(const Balance &model, std::optional<double> display_g, bool overload);
void plot_display(const std::string &text, Picture &picture);

// (Stage 1905; the user, 2027-01-02) the same digits as outlines, for the signal parts: seven segments with pointed ends, slanted a little, a place's
// unlit ones behind its lit ones. Each a hexagon (x, y six times, in the display's units: `wide` across, SEGMENTS_HIGH tall), the unlit first
struct Segment {
	std::array<float, 12> at{};
	bool lit = false;
};
inline constexpr int SEGMENTS_HIGH = 15;
inline constexpr std::array<uint8_t, 3> SEGMENT_LIT{ 70, 235, 190 }, SEGMENT_UNLIT{ 14, 46, 37 }, SEGMENT_GLASS{ 3, 6, 5 };
std::vector<Segment> segments(const std::string &text, int wide);
// and as a picture, `fine` pixels to a unit, its edges soft; made again only where its text or its size is another's
void plot_segments(const std::string &text, Picture &picture, int wide, int fine);

} // namespace lab::instruments
