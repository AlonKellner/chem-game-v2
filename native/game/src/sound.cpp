#include "lab/sound.hpp"
// The lab's sounds (GAME_SPEC §13.22, Stage 715)
#include "chem/math.hpp"
#include "chem/quantity.hpp"
#include "lab/shock.hpp"
#include "lab/sound_data.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace lab::sound {

namespace {

constexpr double PI = 3.14159265358979323846;
constexpr int BLOCK = 64; // the rates glide a block at a time, on the mixer's own count of samples
constexpr size_t LINE = 4096; // (Stage 948) a track's sound kept for its ears' delays: 85 ms at 48 kHz, 29 m
constexpr int TUNE = 32; // a ring's pitch is set again every so many samples
constexpr size_t MOST_RINGS = 4096; // more at once are not made (a cap no bench of the game's reaches)
constexpr double QUIET_PA = 1e-7; // a ring this faint is gone (140 dB under the full scale)

} // namespace

const Data &data() {
	static const Data d = [] {
		const nlohmann::json j = nlohmann::json::parse(SOUND_JSON);
		Data o;
		const auto &b = j.at("bubble");
		o.gamma = b.at("gamma").get<double>();
		o.gas_diffusivity = b.at("gas_diffusivity_m2_s").get<double>();
		o.liquid_sound = b.at("liquid_sound_m_s").get<double>();
		o.rise = b.at("rise").get<double>();
		o.radius_spread = b.at("radius_spread").get<double>();
		o.attack_cycles = b.at("attack_cycles").get<double>();
		o.excitation_least = b.at("excitation").at("least").get<double>();
		o.excitation_most = b.at("excitation").at("most").get<double>();
		o.excitation_exponent = b.at("excitation").at("exponent").get<double>();
		o.rayleigh = j.at("collapse").at("rayleigh").get<double>();
		o.cushion = j.at("collapse").at("cushion").get<double>();
		o.slowing = j.at("collapse").at("slowing").get<double>();
		o.steam_excitation = b.at("steam_excitation").get<double>();
		o.listener_m = j.at("listener_m").get<double>();
		o.full_scale_pa = j.at("full_scale_pa").get<double>();
		if (j.contains("ears")) { // (Stage 948)
			const auto &e = j.at("ears");
			o.head_m = e.at("head_m").get<double>();
			o.ears_m = e.at("ears_m").get<double>();
			o.near_m = e.value("near_m", o.near_m); // (Stage 978)
			o.far_m = e.value("far_m", o.far_m);
			o.shadow_least = e.at("shadow").at("least").get<double>();
			o.shadow_deg = e.at("shadow").at("deg").get<double>();
			o.reverb_s = e.at("reverb").at("s").get<double>();
			o.reverb_wet = e.at("reverb").at("wet").get<double>();
		}
		o.glide_s = j.at("glide_s").get<double>();
		o.events_speed_most = j.at("events_speed_most").get<double>(); // (Stage 1182)
		o.gain_glide_s = j.at("gain_glide_s").get<double>();
		if (j.contains("speed")) { // (Stage 1359)
			const auto &v = j.at("speed");
			o.speed_silent_x = v.at("silent_x").get<double>();
			o.speed_glide_s = v.at("glide_s").get<double>();
			o.cue_pa = v.at("cue").at("pa").get<double>();
			o.cue_hz = v.at("cue").at("pink_hz").get<double>();
			o.brown_hz = v.at("cue").at("brown_hz").get<double>();
			o.cue_power = v.at("cue").at("power").get<double>();
			o.cue_fall_db = v.at("cue").at("fall_db").get<double>();
		}
		const auto &c = j.at("column");
		o.air_sound = j.at("air_sound_m_s").get<double>();
		o.column_end = c.at("end").get<double>();
		o.column_gain = c.at("gain").get<double>();
		o.least_q = c.at("least_q").get<double>();
		o.most_q = c.at("most_q").get<double>();
		const auto &jet = j.at("jet");
		o.bin_k = jet.at("bin").at("k").get<double>();
		o.bin_fr = jet.at("bin").at("fr").get<double>();
		o.bin_hd = jet.at("bin").at("hd").get<double>();
		o.inception_m_s = jet.at("inception_m_s").get<double>();
		o.splash_efficiency = jet.at("splash").at("efficiency").get<double>();
		o.splash_hz = jet.at("splash").at("hz").get<double>();
		const auto &wall = j.at("wall");
		// (Stage 1452) borosilicate glass's: data/walls.json's, its one home (shock's materials)
		const shock::Material &glass = *shock::material("glass");
		o.glass_e_pa = glass.young;
		o.glass_kg_m3 = glass.density;
		o.glass_poisson = glass.poisson;
		o.mode_q_dry = wall.at("q_dry").get<double>();
		o.mode_q_wet = wall.at("q_wet").get<double>();
		o.mode_gain = wall.at("gain").get<double>();
		const auto &strike = j.at("strike");
		o.strike_pa_s = strike.at("set_down_pa_s").get<double>();
		if (strike.contains("stopper")) { // (Stage 959)
			o.stopper_grip_m = strike.at("stopper").at("grip_m").get<double>();
			o.release_share = strike.at("stopper").at("share").get<double>();
			o.cap_g = strike.at("stopper").at("cap_g").get<double>(); // (Stage 1820)
			o.pull_m_s = strike.at("stopper").value("pull_m_s", o.pull_m_s); // (Stage 1011)
		}
		if (j.contains("limit")) { // (Stage 959)
			o.limit_dbfs = j.at("limit").at("dbfs").get<double>();
			o.limit_release_s = j.at("limit").at("release_s").get<double>();
		}
		o.set_down_cm = strike.value("set_down_cm", o.set_down_cm); // (Stage 956)
		o.hand_m_s = strike.at("hand_m_s").get<double>(); // (Stage 1810)
		o.foot_m = strike.at("hertz").at("foot_mm").get<double>() * 1e-3;
		o.steel_e_pa = strike.at("hertz").at("steel").at("e_gpa").get<double>() * 1e9;
		o.steel_poisson = strike.at("hertz").at("steel").at("poisson").get<double>();
		o.contact_wood_s = strike.at("contact_s").at("wood").get<double>();
		o.contact_glass_s = strike.at("contact_s").at("glass").get<double>();
		o.contact_soft_s = strike.at("contact_s").at("soft").get<double>();
		o.burst_pa_s = strike.at("burst_pa_s").get<double>();
		if (strike.contains("crack")) { // (Stage 894)
			const nlohmann::json &k = strike.at("crack");
			o.crack_click_pa = k.at("click_pa").get<double>();
			o.crack_click_s = k.at("click_s").get<double>();
			o.crack_ticks = k.at("ticks").get<int>();
			o.crack_tick = k.at("tick").get<double>();
		}
		o.supply_pa = j.at("account").at("supply_pa").get<double>(); // (Stage 1820)
		o.match_j = j.at("account").at("match_j").get<double>();
		o.set_down_g = strike.at("set_down_g").get<double>();
		o.tilt_rad = strike.at("tilt_rad").get<double>();
		o.knock_cos = strike.value("knock_cos", o.knock_cos); // (Stage 980)
		o.modes_kind = strike.at("modes_as").at("kind").get<std::string>();
		o.modes_ml = strike.at("modes_as").at("ml").get<double>();
		o.modes_n = strike.at("modes_as").at("n").get<int>();
		const auto &flame = j.at("flame");
		o.roar_efficiency = flame.at("roar").at("efficiency").get<double>();
		o.roar_at_w = flame.at("roar").at("at_w").get<double>(); // (Stage 842)
		o.roar_premix = flame.at("roar").at("premix").get<double>();
		o.roar_air_power = flame.at("roar").at("air_power").get<double>();
		o.roar_m_s = flame.at("roar").at("m_s").get<double>();
		o.roar_q = flame.at("roar").at("q").get<double>();
		o.roar_below = flame.at("roar").at("below").get<double>();
		o.flicker_depth = flame.at("flicker_depth").get<double>();
		o.hiss_pa = flame.at("hiss").at("pa").get<double>();
		o.hiss_at_mol_s = flame.at("hiss").at("at_mol_s").get<double>();
		o.hiss_hz = flame.at("hiss").at("hz").get<double>();
		o.hiss_q = flame.at("hiss").at("q").get<double>();
		o.barrel_q = flame.at("barrel_q").get<double>();
		const auto &pop = flame.at("pop");
		o.pop_pa = pop.at("pa").get<double>();
		o.pop_hz = pop.at("hz").get<double>();
		o.pop_s = pop.at("s").get<double>();
		o.crack_s = pop.at("crack_s").get<double>();
		o.strike_back = pop.at("strike_back").get<double>();
		o.blow_out = pop.at("blow_out").get<double>();
		o.match_pa = pop.at("match_pa").get<double>();
		o.match_s = pop.at("match_s").get<double>();
		const auto &surface = j.at("surface");
		o.merge = surface.at("merge").get<double>();
		o.burst_cycles = surface.at("cycles").get<double>();
		o.rising_excitation = surface.at("rising_excitation").get<double>();
		o.burst_depth = surface.at("depth").get<double>();
		o.steam_spread = j.at("boil").at("spread").get<double>();
		o.burst_least = surface.at("grown").at("least").get<double>();
		o.burst_most = surface.at("grown").at("most").get<double>();
		o.burst_exponent = surface.at("grown").at("exponent").get<double>();
		o.burst_excitation = surface.at("burst_excitation").get<double>();
		o.click_s = surface.at("click_s").get<double>();
		o.click_pa = surface.at("click_pa").get<double>();
		const auto &boil = j.at("boil");
		o.collapse_subcooling_k = boil.at("collapse_subcooling_k").get<double>();
		o.burble_efficiency = boil.at("burble").at("efficiency").get<double>();
		o.burble_hz = boil.at("burble").at("hz").get<double>();
		o.cloud_q = boil.at("cloud").at("q").get<double>();
		o.cloud_gain = boil.at("cloud").at("gain").get<double>();
		o.air_kg_m3 = j.at("air_kg_m3").get<double>();
		o.jet_least_m = jet.at("bubble").at("least_m").get<double>();
		o.jet_most_m = jet.at("bubble").at("most_m").get<double>();
		o.jet_exponent = jet.at("bubble").at("exponent").get<double>();
		o.drop_bubble = j.at("drop").at("bubble").get<double>();
		o.drop_swing = j.at("drop").at("swing").get<double>(); // (Stage 1796)
		o.drop_at_m_s = j.at("drop").at("at_m_s").get<double>();
		return o;
	}();
	return d;
}

// Minnaert's pitch, f = sqrt(3 gamma p / rho) / (2 pi r); its damping (Leighton 1994 §3.4): thermal by Devin's
// formula in the gas's Peclet number X = r sqrt(2 omega / D), radiation omega r / c, viscous 4 mu / (rho omega r^2);
// the decay pi f delta
Ring ring(double r, double rho, double nu, double p) {
	const Data &d = data();
	Ring o;
	if (!(r > 0.0) || !(rho > 0.0) || !(p > 0.0)) {
		return o;
	}
	o.hz = std::sqrt(3.0 * d.gamma * p / rho) / (2.0 * PI * r);
	const double w = 2.0 * PI * o.hz;
	const double x = r * std::sqrt(2.0 * w / d.gas_diffusivity);
	// Devin's ratio, its sinh and cosh divided through by e^X / 2 (a large X would overflow them)
	const double e = chem::portable::exp(-x), sx = chem::portable::sin(x), cx = chem::portable::cos(x), g1 = d.gamma - 1.0;
	const double num = x * (1.0 - e * e + 2.0 * e * sx) - 2.0 * (1.0 + e * e - 2.0 * e * cx);
	const double den = x * x * (1.0 + e * e - 2.0 * e * cx) + 3.0 * g1 * x * (1.0 - e * e - 2.0 * e * sx);
	o.thermal = den > 0.0 ? 3.0 * g1 * num / den : 0.0;
	o.radiation = w * r / d.liquid_sound;
	o.viscous = 4.0 * nu / (w * r * r);
	o.decay = PI * o.hz * (o.thermal + o.radiation + o.viscous);
	return o;
}

double ring_pa(double r, double hz, double excitation) {
	return 4.0 * PI * PI * excitation * r * r * r * hz * hz / data().listener_m;
}

// Rayleigh's collapse of an empty cavity: t = 0.915 r sqrt(rho / dp); its pulse at the listener, a monopole's
// rho V'' / (4 pi l), of the order rho V / (4 pi l t^2), the cushion's share of it (a steam bubble condenses as it
// collapses, slower than an empty cavity)
Collapse collapse(double r, double rho, double dp) {
	const Data &d = data();
	Collapse o;
	if (!(r > 0.0) || !(rho > 0.0) || !(dp > 0.0)) {
		return o;
	}
	o.seconds = d.rayleigh * r * std::sqrt(rho / dp) * d.slowing;
	const double v = 4.0 / 3.0 * PI * r * r * r;
	o.pa = d.cushion * rho * v / (4.0 * PI * d.listener_m * o.seconds * o.seconds);
	return o;
}

namespace {

// (Stage 725) a power law's radius p(r) ~ r^-b on [lo, hi], by its inverse
double power_radius(double u, double lo, double hi, double b) {
	const double k = 1.0 - b;
	return k == 0.0 ? lo * chem::portable::exp(u * chem::portable::log(hi / lo)) : chem::portable::pow(chem::portable::pow(lo, k) + u * (chem::portable::pow(hi, k) - chem::portable::pow(lo, k)), 1.0 / k);
}

} // namespace

// its mean volume: 4 pi / 3 times r^3's mean, the integral of r^(3 - b) over that of r^-b
double jet_bubble_m3() {
	const Data &d = data();
	const double lo = d.jet_least_m, hi = d.jet_most_m, b = d.jet_exponent;
	const auto integral = [&](double e) { // of r^e over [lo, hi]
		return e == -1.0 ? chem::portable::log(hi / lo) : (chem::portable::pow(hi, e + 1.0) - chem::portable::pow(lo, e + 1.0)) / (e + 1.0);
	};
	return 4.0 / 3.0 * PI * integral(3.0 - b) / integral(-b);
}

// Bin 1993 (Chem. Eng. Sci. 48, 3585, eq. 22): the air a plunging jet takes down, Qa / Qw = 0.04 Fr^0.28 (h / d)^0.4,
// Fr = v^2 / (g d), d the jet's diameter (its flow over its speed); the bubbles a second that air makes
double jet_bubbles_per_s(double ml_s, double m_s, double fall_m) {
	const Data &d = data();
	if (!(ml_s > 0.0) || !(m_s > 0.0) || !(fall_m > 0.0)) {
		return 0.0;
	}
	const double q = ml_s * 1e-6, dia = 2.0 * std::sqrt(q / (PI * m_s)), fr = m_s * m_s / (chem::STANDARD_GRAVITY * dia);
	// under the speed a smooth jet first takes air down at, none; rising from it without a step (SM1)
	const double over = 1.0 - (d.inception_m_s / m_s) * (d.inception_m_s / m_s);
	if (!(over > 0.0)) {
		return 0.0;
	}
	const double air = over * d.bin_k * chem::portable::pow(fr, d.bin_fr) * chem::portable::pow(fall_m / dia, d.bin_hd) * q;
	return air / jet_bubble_m3();
}

double released_m3(double gas_m3, double p_pa, double room_pa) {
	const Data &d = data();
	if (!(gas_m3 > 0.0) || !(p_pa > room_pa) || !(room_pa > 0.0)) {
		return 0.0;
	}
	return gas_m3 * (chem::portable::pow(p_pa / room_pa, 1.0 / d.gamma) - 1.0);
}

double stopper_out_s(double stopper_kg, double over_pa, double mouth_m) {
	const Data &d = data();
	const double force = over_pa * PI * mouth_m * mouth_m;
	if (!(stopper_kg > 0.0) || !(force > 0.0)) {
		return 0.0;
	}
	return std::sqrt(2.0 * d.stopper_grip_m * stopper_kg / force);
}

double pulled_s(double m3, double over_pa, double mouth_m) {
	const Data &d = data();
	const double dp = std::abs(over_pa);
	if (!(m3 > 0.0) || !(dp > 0.0) || !(mouth_m > 0.0) || !(d.pull_m_s > 0.0)) {
		return 0.0;
	}
	return std::sqrt(m3 / (PI * mouth_m * d.pull_m_s * std::sqrt(2.0 * dp / d.air_kg_m3)));
}

double release_pa(double m3, double seconds) {
	const Data &d = data();
	if (!(m3 > 0.0) || !(seconds > 0.0)) {
		return 0.0;
	}
	return d.release_share * d.air_kg_m3 * m3 / (2.0 * d.listener_m * seconds * seconds);
}

double grain_pa_s(double grain_g, double m_s) {
	const Data &d = data();
	const double set_m_s = std::sqrt(2.0 * chem::STANDARD_GRAVITY * d.set_down_cm * 1e-2);
	if (!(grain_g > 0.0) || !(m_s > 0.0) || !(d.set_down_g > 0.0) || !(set_m_s > 0.0)) {
		return 0.0;
	}
	return d.strike_pa_s * (grain_g * m_s) / (d.set_down_g * set_m_s);
}

double tick_pa_s(double grain_g, double m_s, double glass_mm) {
	const Data &d = data();
	const double surface_kg_m2 = d.glass_kg_m3 * glass_mm * 1e-3;
	if (!(grain_g > 0.0) || !(m_s > 0.0) || !(surface_kg_m2 > 0.0)) {
		return 0.0;
	}
	return d.air_kg_m3 * grain_g * 1e-3 * m_s / (2.0 * PI * d.listener_m * surface_kg_m2);
}

double touch_s(double kg, double m_s, Ground on) {
	const Data &d = data();
	if (!(kg > 0.0) || !(m_s > 0.0)) {
		return d.contact_glass_s;
	}
	if (on == Ground::wood) {
		const double by = kg * 1e3 / d.set_down_g;
		return d.contact_wood_s * chem::portable::pow(by * by * d.hand_m_s / m_s, 0.2);
	}
	const double glass = (1.0 - d.glass_poisson * d.glass_poisson) / d.glass_e_pa;
	const double other = on == Ground::steel ? (1.0 - d.steel_poisson * d.steel_poisson) / d.steel_e_pa : glass;
	const double e = 1.0 / (glass + other);
	return 2.8683 * chem::portable::pow(kg * kg / (d.foot_m * e * e * m_s), 0.2);
}

double knock_pa(double volume_m3, double m_s, double contact_s, double *knock_s) {
	const Data &d = data();
	if (knock_s != nullptr) {
		*knock_s = 0.0;
	}
	if (!(volume_m3 > 0.0) || !(m_s > 0.0) || !(contact_s > 0.0)) {
		return 0.0;
	}
	const double a = chem::portable::cbrt(3.0 * volume_m3 / (4.0 * PI));
	const double tau = std::max(contact_s, 2.0 * a / d.air_sound);
	if (knock_s != nullptr) {
		*knock_s = tau;
	}
	return d.air_kg_m3 * a * a * a * d.knock_cos * (PI * PI * m_s / (2.0 * tau * tau)) / (2.0 * d.listener_m * d.air_sound);
}

double splash_pa(double ml_s, double m_s, double rho) {
	const Data &d = data();
	if (!(ml_s > 0.0) || !(m_s > 0.0)) {
		return 0.0;
	}
	const double power = d.splash_efficiency * 0.5 * rho * ml_s * 1e-6 * m_s * m_s;
	return std::sqrt(power * d.air_kg_m3 * d.air_sound / (2.0 * PI * d.listener_m * d.listener_m));
}

double roar_pa(double w, double air) {
	const Data &d = data();
	if (!(w > 0.0)) {
		return 0.0;
	}
	const double premixed = d.roar_premix + (1.0 - d.roar_premix) * chem::portable::pow(std::clamp(air, 0.0, 1.0), d.roar_air_power);
	const double power = d.roar_efficiency * w * premixed;
	return std::sqrt(power * d.air_kg_m3 * d.air_sound / (4.0 * PI * d.listener_m * d.listener_m)); // (radiated all round)
}

double jet_power(const Jet &j) {
	if (j.ports <= 0 || !(j.area_m2 > 0.0) || !(j.mix_mol_s > 0.0)) {
		return 0.0;
	}
	const double u = j.mix_mol_s / (j.ports * j.area_m2);
	return j.ports * u * u * j.port_m * j.port_m * j.burning_m_s * j.burning_m_s;
}

double roar_hz(double flame_m) {
	return flame_m > 0.0 ? data().roar_m_s / flame_m : 0.0;
}

double barrel_hz(double length_m, double kelvin) {
	const Data &d = data();
	return length_m > 0.0 && kelvin > 0.0 ? d.air_sound * std::sqrt(kelvin / 293.15) / (4.0 * length_m) : 0.0;
}

double wood_m_s(double void_share, double rho, double liquid_m_s, double pressure_pa) {
	const double a = std::clamp(void_share, 0.0, 0.5);
	const double compliance = a / pressure_pa + (1.0 - a) / (rho * liquid_m_s * liquid_m_s);
	return 1.0 / std::sqrt((1.0 - a) * rho * compliance);
}

double cloud_hz(double void_share, double depth_m, double rho, double pressure_pa) {
	if (!(void_share > 0.0) || !(depth_m > 0.0)) {
		return 0.0;
	}
	return wood_m_s(void_share, rho, data().liquid_sound, pressure_pa) / (4.0 * depth_m);
}

double collapse_radius(double departure_m, double subcooled_k) {
	const double k = data().collapse_subcooling_k;
	return subcooled_k > k ? departure_m * k / subcooled_k : departure_m;
}

double burble_pa(double per_s, double radius_m, double rise_m, double rho) {
	const Data &d = data();
	if (!(per_s > 0.0) || !(radius_m > 0.0) || !(rise_m > 0.0)) {
		return 0.0;
	}
	const double power = d.burble_efficiency * rho * chem::STANDARD_GRAVITY * per_s * 4.0 / 3.0 * PI * radius_m * radius_m * radius_m * rise_m;
	return std::sqrt(power * d.air_kg_m3 * d.air_sound / (2.0 * PI * d.listener_m * d.listener_m));
}

// a quarter-wave column: f = c / 4 (L + 0.6133 a) (Levine and Schwinger's end of an unflanged pipe); its Q by what the
// mouth radiates, a wave's energy back from it |R|^2 = 1 - (k a)^2 a round trip: Q = pi / (k a)^2
Column column(double length_m, double mouth_m) {
	const Data &d = data();
	Column o;
	if (!(length_m > 0.0) || !(mouth_m > 0.0)) {
		return o;
	}
	o.hz = d.air_sound / (4.0 * (length_m + d.column_end * mouth_m));
	const double ka = 2.0 * PI * o.hz / d.air_sound * mouth_m;
	o.q = std::clamp(PI / (ka * ka), d.least_q, d.most_q);
	return o;
}

Mixer::Mixer(uint64_t seed) : state_(seed) {}

double Mixer::uniform() { // splitmix64, its top 53 bits
	uint64_t z = (state_ += 0x9e3779b97f4a7c15ULL);
	z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
	z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
	z ^= z >> 31;
	return static_cast<double>(z >> 11) * (1.0 / 9007199254740992.0);
}

double Mixer::exponential() {
	return -chem::portable::log(1.0 - uniform());
}

void Mixer::set_scene(const Scene &scene) {
	for (Track &t : tracks_) {
		t.gone = true;
	}
	for (const Source &s : scene.sources) {
		auto it = std::find_if(tracks_.begin(), tracks_.end(), [&](const Track &t) { return t.used && t.id == s.id; });
		if (it == tracks_.end()) {
			Track t;
			t.id = s.id;
			t.now = s;
			t.now.steam_per_s = t.now.gas_per_s = t.now.jet_ml_s = 0.0; // its rates rise from nothing
			t.now.flame_w = t.now.gas_mol_s = 0.0;
			t.steam_due = exponential();
			t.gas_due = exponential();
			t.jet_due = exponential();
			it = std::find_if(tracks_.begin(), tracks_.end(), [](const Track &u) { return !u.used; });
			if (it == tracks_.end()) {
				tracks_.push_back(t);
				it = tracks_.end() - 1;
			} else {
				*it = t;
			}
		}
		it->to = s;
		it->gone = false;
	}
	for (Track &t : tracks_) {
		if (t.gone) {
			t.to.steam_per_s = t.to.gas_per_s = t.to.jet_ml_s = 0.0;
			t.to.grains_per_s = t.to.grains_ml_s = 0.0; // (Stage 956)
			t.to.flame_w = t.to.gas_mol_s = 0.0; // (Stage 769) a burner gone: its flame glides out
		}
	}
	strikes_due_.insert(strikes_due_.end(), scene.strikes.begin(), scene.strikes.end());
	pops_due_.insert(pops_due_.end(), scene.pops.begin(), scene.pops.end());
	releases_due_.insert(releases_due_.end(), scene.releases.begin(), scene.releases.end());
	drops_due_.insert(drops_due_.end(), scene.drops.begin(), scene.drops.end());
	if (auditing_) {
		spent_due_.insert(spent_due_.end(), scene.spent.begin(), scene.spent.end());
	}
}

void Mixer::set_volume(double volume, bool mute) {
	const double v = std::clamp(volume, 0.0, 1.0);
	gain_to_ = mute ? 0.0 : v * v;
}

void Mixer::set_ears(const Ears &ears) {
	ears_ = ears;
}

void Mixer::set_speed(double speed) {
	speed_to_ = speed > 0.0 && std::isfinite(speed) ? speed : 1.0;
}

bool Mixer::silent() const {
	return speed_log_ == 0.0 && speed_mid_ == 0.0 && speed_to_ == 1.0 && releases_due_.empty() && drops_due_.empty() && falling_.empty() && reverb_peak_ == 0.0 && rings_.empty() && pulses_.empty() && blows_.empty() && knocks_.empty() && clicks_.empty() && strikes_due_.empty() && bursts_.empty() && pops_due_.empty() && std::none_of(tracks_.begin(), tracks_.end(), [](const Track &t) { return t.used; });
}

void Mixer::Resonator::tune(double hz, double q, double gain_at, int rate) {
	if (!(hz > 0.0) || hz >= 0.45 * rate || !(q > 0.0)) {
		gain = 0.0;
		return;
	}
	const double w = 2.0 * PI * hz / rate, alpha = chem::portable::sin(w) / (2.0 * q), a0 = 1.0 + alpha;
	b0 = alpha / a0;
	a1 = -2.0 * chem::portable::cos(w) / a0;
	a2 = (1.0 - alpha) / a0;
	gain = gain_at;
}

double Mixer::Resonator::run(double x) {
	if (!rung()) {
		return 0.0;
	}
	const double r = b0 * x + z1;
	z1 = -a1 * r + z2;
	z2 = -b0 * x - a2 * r;
	if (x == 0.0 && std::abs(z1) < 1e-12 && std::abs(z2) < 1e-12) {
		z1 = z2 = 0.0; // (rung out: exact silence again, AU1)
	}
	return gain * r;
}

// its resonators at what it has now: its open column (none shut or full) and its bubbly liquid (none without steam)
void Mixer::tune(Track &t, int rate) const {
	const Data &d = data();
	const Column c = column(t.now.column_m, t.now.mouth_m);
	t.column.tune(c.hz, c.q, d.column_gain, rate);
	t.cloud.tune(cloud_hz(t.now.steam_void, t.now.depth_m, t.now.rho, t.now.pressure_pa), d.cloud_q, d.cloud_gain, rate);
	// (Stage 769) its flame's: the roar and the octave under it, the gas's hiss, the barrel struck back
	const bool flame = t.now.flame_w > 0.0 || t.now.gas_mol_s > 0.0;
	t.roar.tune(flame && t.now.barrel_hz <= 0.0 ? t.now.roar_hz : 0.0, d.roar_q, 1.0, rate);
	t.roar_low.tune(flame && t.now.barrel_hz <= 0.0 ? t.now.roar_hz * 0.5 : 0.0, d.roar_q, d.roar_below, rate);
	t.hiss.tune(t.now.gas_mol_s > 0.0 ? d.hiss_hz : 0.0, d.hiss_q, 1.0, rate);
	t.barrel.tune(flame ? t.now.barrel_hz : 0.0, d.barrel_q, 1.0, rate);
	for (size_t i = 0; i < t.modes.size(); ++i) {
		const double q = d.mode_q_dry + (d.mode_q_wet - d.mode_q_dry) * std::clamp(t.now.wall_fill, 0.0, 1.0);
		t.modes[i].tune(t.now.wall_hz[i], q, d.mode_gain, rate);
	}
}

void Mixer::spawn_ring(size_t slot, double radius, int rate, Cause cause, double excitation, double cycles) {
	if (rings_.size() >= MOST_RINGS) {
		return;
	}
	const Data &d = data();
	const Track &t = tracks_[slot];
	const double r = radius * (1.0 + d.radius_spread * (2.0 * uniform() - 1.0));
	Ring g = ring(r, t.now.rho, t.now.nu, t.now.pressure_pa);
	if (!(g.hz > 0.0) || g.hz >= 0.45 * rate) {
		return; // (beyond what the rate can write)
	}
	if (cycles > 0.0) { // (an open cavity: rung out within so many periods)
		g.decay = std::max(g.decay, g.hz / cycles);
	}
	// the excitation by a power law between its ends (Moss et al.: most bubbles swing little)
	const double eps = power_radius(uniform(), d.excitation_least, d.excitation_most, d.excitation_exponent);
	start_ring(slot, r, g, eps * excitation, rate, cause);
}

void Mixer::start_ring(size_t slot, double r, const Ring &g, double swing, int rate, Cause cause) {
	const Data &d = data();
	Voice v;
	v.re = ring_pa(r, g.hz, swing);
	// its pitch f0 (1 + rise beta t): a sample's turn at f0, turned again by a fixed angle every TUNE samples (linear
	// in time: no sine or exponential a sample)
	const double fall = chem::portable::exp(-g.decay / rate), w = 2.0 * PI * g.hz / rate;
	v.step_re = fall * chem::portable::cos(w);
	v.step_im = fall * chem::portable::sin(w);
	const double dw = w * d.rise * g.decay * TUNE / rate;
	v.chirp_re = chem::portable::cos(dw);
	v.chirp_im = chem::portable::sin(dw);
	v.until_tune = TUNE;
	v.attack = std::max(1, static_cast<int>(std::lround(d.attack_cycles * rate / g.hz)));
	v.swell_step_re = chem::portable::cos(PI / v.attack);
	v.swell_step_im = chem::portable::sin(PI / v.attack);
	v.slot = slot;
	v.part = part_of(slot, "", cause);
	rings_.push_back(v);
	++tracks_[slot].voices;
	++rings_made_;
}

void Mixer::spawn_collapse(size_t slot, double radius, int rate) {
	const Track &t = tracks_[slot];
	const double r = radius * (1.0 + data().radius_spread * (2.0 * uniform() - 1.0));
	const Collapse c = collapse(r, t.now.rho, t.now.subcooled_pa);
	if (!(c.pa > 0.0)) {
		return;
	}
	Pulse p;
	p.pa = c.pa;
	p.length = std::max(2.0, c.seconds * rate);
	p.step_re = chem::portable::cos(2.0 * PI / p.length);
	p.step_im = chem::portable::sin(2.0 * PI / p.length);
	p.slot = slot;
	p.part = part_of(slot, "", Cause::Steam);
	pulses_.push_back(p);
	++tracks_[slot].voices;
	++collapses_made_;
}

// (Stage 1359, GAME_SPEC §13.22 "At the clock's speed"; the user, 2026-12-25: "play sounds at 1x, then make it higher
// pitch and faster as we increase the play speed, but also lower the volume, until it's fully muted at 10x, and the same
// thing for slower speeds"; "the pitch to rise with the speed exactly"; when they mute, "some soft pink noise which gets
// more extremely soft and high as we go up the scale, and a deep brown noise which gets more extremely deep and low as we
// go down") the lab's sound as a tape played at the clock's speed, fading out by its distance from 1x on a log scale, and
// the speed's own cue fading in as it does
void Mixer::render(float *lr, int frames, int rate) {
	if (frames <= 0 || rate <= 0) {
		return;
	}
	const Data &d = data();
	const double to = chem::portable::log(speed_to_);
	if (speed_log_ == 0.0 && speed_mid_ == 0.0 && to == 0.0 && tape_.empty()) {
		events_scale_ = 1.0;
		render_lab(lr, frames, rate); // (at 1x: as it was, sample for sample)
		return;
	}
	constexpr int CHUNK = 64;
	const double glide = 1.0 - chem::portable::exp(-2.0 * CHUNK / static_cast<double>(rate) / std::max(d.speed_glide_s, 1e-3));
	const double top = chem::portable::log(std::max(d.speed_silent_x, 1.0 + 1e-9));
	const double gain_glide = 1.0 - chem::portable::exp(-CHUNK / static_cast<double>(rate) / d.gain_glide_s);
	std::vector<float> made;
	for (int n0 = 0; n0 < frames; n0 += CHUNK) {
		const int count = std::min(CHUNK, frames - n0);
		float *out = lr + 2 * static_cast<size_t>(n0);
		// (two glides, one after the other: the speed leaves where it was as gently as it comes to where it goes)
		speed_mid_ += (to - speed_mid_) * glide;
		speed_log_ += (speed_mid_ - speed_log_) * glide;
		if (std::abs(to - speed_log_) < 1e-3 && std::abs(to - speed_mid_) < 1e-3) { // (a tenth of a percent of the speed: there)
			speed_log_ = speed_mid_ = to;
		}
		if (speed_log_ == 0.0 && speed_mid_ == 0.0) { // at 1x again: what the tape holds, then the lab's sound as it is made
			int k = 0;
			for (auto i = static_cast<size_t>(tape_at_); k < count && 2 * i + 1 < tape_.size(); ++k, ++i) {
				out[2 * k] = tape_[2 * i];
				out[2 * k + 1] = tape_[2 * i + 1];
			}
			tape_.clear();
			tape_at_ = 0.0;
			fold_.fill(0.0);
			events_scale_ = 1.0;
			if (k < count) {
				render_lab(out + 2 * static_cast<size_t>(k), count - k, rate);
			}
			continue;
		}
		const double r = chem::portable::exp(speed_log_), ungated = std::clamp(1.0 - std::abs(speed_log_) / top, 0.0, 1.0);
		const double g = ungated < 1e-9 ? 0.0 : ungated; // (0.1x's logarithm a rounding short of 10x's)
		// (its events as often a second of tape as the lab makes them a second of its own: the scene's events_x the
		// clock's, at once; the tape, read at the speed as it glides, has them heard as often as it is read fast)
		events_scale_ = 1.0 / speed_to_;
		if (g > 0.0) {
			if (tape_.empty()) {
				tape_.assign(2, 0.0f);
				tape_at_ = 1.0;
			}
			const auto need = static_cast<size_t>(std::ceil(tape_at_ + count * r)) + 3;
			if (need > tape_.size() / 2) {
				const size_t more = need - tape_.size() / 2;
				made.assign(2 * more, 0.0f);
				render_lab(made.data(), static_cast<int>(more), rate);
				if (r > 1.0) { // (what it holds over the speed's Nyquist, held under it before it is read faster)
					const double half = PI * std::min(0.45 / r, 0.45), w = chem::portable::sin(half) / chem::portable::cos(half);
					static constexpr std::array<double, 2> Q{ 0.54119610, 1.30656296 };
					for (size_t sec = 0; sec < 2; ++sec) {
						const double k1 = w * w, k2 = w / Q[sec], a0 = 1.0 + k2 + k1;
						const double b0 = k1 / a0, b1 = 2.0 * k1 / a0, a1 = 2.0 * (k1 - 1.0) / a0, a2 = (1.0 - k2 + k1) / a0;
						for (size_t ch = 0; ch < 2; ++ch) {
							double *z = &fold_[sec * 8 + ch * 4];
							for (size_t i = ch; i < made.size(); i += 2) {
								const double x = made[i], y = b0 * x + b1 * z[0] + b0 * z[1] - a1 * z[2] - a2 * z[3];
								z[1] = z[0];
								z[0] = x;
								z[3] = z[2];
								z[2] = y;
								made[i] = static_cast<float>(y);
							}
						}
					}
				}
				tape_.insert(tape_.end(), made.begin(), made.end());
			}
			for (int k = 0; k < count; ++k) {
				const auto i = static_cast<size_t>(tape_at_);
				const double f = tape_at_ - static_cast<double>(i);
				for (size_t ch = 0; ch < 2; ++ch) {
					const double p0 = tape_[2 * (i - 1) + ch], p1 = tape_[2 * i + ch], p2 = tape_[2 * (i + 1) + ch], p3 = tape_[2 * (i + 2) + ch];
					const double y = p1 + 0.5 * f * (p2 - p0 + f * (2.0 * p0 - 5.0 * p1 + 4.0 * p2 - p3 + f * (3.0 * (p1 - p2) + p3 - p0)));
					out[2 * static_cast<size_t>(k) + ch] = static_cast<float>(g * y);
				}
				tape_at_ += r;
			}
			const auto used = static_cast<size_t>(tape_at_);
			if (used > 1) {
				tape_.erase(tape_.begin(), tape_.begin() + 2 * static_cast<std::ptrdiff_t>(used - 1));
				tape_at_ -= static_cast<double>(used - 1);
			}
		} else { // (silent: the lab's sound waits, as it was, for the speed to come back toward 1x)
			std::fill(out, out + 2 * count, 0.0f);
			tape_.clear();
			tape_at_ = 0.0;
			fold_.fill(0.0);
			// (Stage 1796) what befell in the silence is not heard after it: a drip at 100x would burst out at once at 1x
			strikes_due_.clear();
			pops_due_.clear();
			releases_due_.clear();
			drops_due_.clear();
			spent_due_.clear();
			gain_ += (gain_to_ - gain_) * gain_glide;
		}
		// the speed's cue: pink noise in a band above 1x (Kellet's three poles; a band of constant Q holds its power as it
		// moves), brown below (white noise summed, leaking, under a corner)
		const double decades = std::abs(speed_log_) / chem::portable::log(10.0), past = std::max(0.0, std::abs(speed_log_) - top) / chem::portable::log(10.0);
		const double level = d.cue_pa * (1.0 - g) * chem::portable::pow(10.0, -d.cue_fall_db * past / 20.0);
		if (level > 0.0 && gain_ > 0.0) {
			const double scale = level * gain_ / d.full_scale_pa;
			const double hz = (speed_log_ > 0.0 ? d.cue_hz : d.brown_hz) * chem::portable::pow(10.0, (speed_log_ > 0.0 ? 1.0 : -1.0) * d.cue_power * decades);
			const double w = 2.0 * PI * std::min(hz, 0.45 * rate) / rate;
			const double alpha = chem::portable::sin(w) / (2.0 * 0.7), a0 = 1.0 + alpha;
			const double b0 = alpha / a0, a1 = -2.0 * chem::portable::cos(w) / a0, a2 = (1.0 - alpha) / a0;
			const double lp = 1.0 - chem::portable::exp(-w);
			for (int k = 0; k < count; ++k) {
				cue_noise_ ^= cue_noise_ << 13;
				cue_noise_ ^= cue_noise_ >> 7;
				cue_noise_ ^= cue_noise_ << 17;
				const double white = static_cast<double>(cue_noise_ >> 11) * (2.0 / 9007199254740992.0) - 1.0;
				double y = 0.0;
				if (speed_log_ > 0.0) {
					pink_[0] = 0.99765 * pink_[0] + white * 0.0990460;
					pink_[1] = 0.96300 * pink_[1] + white * 0.2965164;
					pink_[2] = 0.57000 * pink_[2] + white * 1.0526913;
					const double pink = pink_[0] + pink_[1] + pink_[2] + white * 0.1848;
					y = b0 * pink - b0 * cue_bp_[1] - a1 * cue_bp_[2] - a2 * cue_bp_[3];
					cue_bp_[1] = cue_bp_[0];
					cue_bp_[0] = pink;
					cue_bp_[3] = cue_bp_[2];
					cue_bp_[2] = y;
					y *= 0.6; // (its band's rms near one)
				} else {
					brown_ = (brown_ + 0.02 * white) / 1.02;
					brown_lp_ += (brown_ - brown_lp_) * lp;
					y = brown_lp_ * 11.0; // (its rms as the pink band's at the same distance from 1x)
				}
				for (size_t ch = 0; ch < 2; ++ch) {
					out[2 * static_cast<size_t>(k) + ch] = static_cast<float>(std::clamp(static_cast<double>(out[2 * static_cast<size_t>(k) + ch]) + y * scale, -0.999, 0.999));
				}
			}
		}
	}
}

void Mixer::render_lab(float *lr, int frames, int rate) {
	if (frames <= 0 || rate <= 0) {
		return;
	}
	// (Stage 1359) its events a second of its own: on tape, the scene's (the clock's, at once) over the speed's (the tape
	// glides them in); at 1x the scene's, gliding (Stage 1182)
	const auto events_of = [&](const auto &t) { return events_scale_ != 1.0 ? t.to.events_x * events_scale_ : t.now.events_x; };
	const Data &d = data();
	const double dt = 1.0 / rate;
	const double glide = 1.0 - chem::portable::exp(-BLOCK * dt / d.glide_s);
	const double gain_glide = 1.0 - chem::portable::exp(-dt / d.gain_glide_s);
	const double splash_lp = 1.0 - chem::portable::exp(-2.0 * PI * d.splash_hz * dt);
	// (Stage 959) the limiter's ceiling as the soft clip's input, and its release a sample
	const double limit_out = std::min(chem::portable::pow(10.0, d.limit_dbfs / 20.0), 0.999);
	const double limit_in = 0.5 * chem::portable::log((1.0 + limit_out) / (1.0 - limit_out));
	const double limit_up = 1.0 - chem::portable::exp(-dt / std::max(d.limit_release_s, 1e-4));
	const double ear_glide = 1.0 - chem::portable::exp(-dt / d.glide_s); // (Stage 948) the ears' gains, delays and shadows
	const double reverb_fall = chem::portable::pow(10.0, -3.0 * dt / std::max(d.reverb_s, 1e-3));
	const double burble_lp = 1.0 - chem::portable::exp(-2.0 * PI * d.burble_hz * dt);
	const auto toward = [&](double &now, double to) {
		now += (to - now) * glide;
		if (std::abs(to - now) <= 1e-9 * std::max(1.0, std::abs(to))) {
			now = to;
		}
	};
	for (const Spent &s : spent_due_) { // (Stage 1820)
		Tally &a = tallies_[{ s.id, static_cast<int>(s.cause) }];
		a.has += s.joules;
		a.share.spent_j += s.joules;
	}
	spent_due_.clear();
	// (Stage 745) the scene's blows, each on its vessel's modes, tuned to it now
	for (const Strike &k : strikes_due_) {
		for (size_t slot = 0; slot < tracks_.size(); ++slot) {
			Track &t = tracks_[slot];
			if (!t.used || t.id != k.id || !(k.pa_s > 0.0)) {
				continue;
			}
			tune(t, rate);
			Blow b;
			b.length = std::max(2.0, k.contact_s * rate);
			// a half sine of the impulse's area; into a band-pass of 0 dB at its peak, a ring of a swing as its bandwidth: as
			// much more as its Q is over the dry glass's (a liquid's damping shortens the ring, not its start)
			const double q = d.mode_q_dry + (d.mode_q_wet - d.mode_q_dry) * std::clamp(t.now.wall_fill, 0.0, 1.0);
			b.pa = k.pa_s * rate * PI / (2.0 * b.length) * q / d.mode_q_dry;
			b.weight = k.weight;
			b.slot = slot;
			b.part = part_of(slot, k.by, k.cause);
			blows_.push_back(b);
			++t.voices;
			if (k.knock_pa > 0.0 && k.knock_s > 0.0) { // (Stage 980) its own stop, straight to the ears
				knocks_.push_back(Knock{ slot, k.knock_pa, 0.0, std::max(2.0, k.knock_s * rate), part_of(slot, "", Cause::Motion) });
				++t.voices;
			}
			break;
		}
	}
	strikes_due_.clear();
	// (Stage 769) the frame's pops, each on its burner
	for (const Pop &p : pops_due_) {
		for (size_t slot = 0; slot < tracks_.size(); ++slot) {
			if (tracks_[slot].used && tracks_[slot].id == p.id && p.pa > 0.0) {
				Burst b;
				b.pa = p.pa;
				b.noise_s = p.noise_s;
				b.slot = slot;
				b.part = part_of(slot, "", p.cause);
				bursts_.push_back(b);
				++tracks_[slot].voices;
				break;
			}
		}
	}
	pops_due_.clear();
	// (Stage 959) a vessel's gas let out: one cycle of a sine into its sound
	for (const Release &e : releases_due_) {
		for (size_t slot = 0; slot < tracks_.size(); ++slot) {
			if (!tracks_[slot].used || tracks_[slot].id != e.id || !(e.pa > 0.0) || !(e.seconds > 0.0)) {
				continue;
			}
			Pulse p;
			p.pa = e.pa;
			p.length = std::max(2.0, e.seconds * rate);
			p.step_re = chem::portable::cos(2.0 * PI / p.length);
			p.step_im = chem::portable::sin(2.0 * PI / p.length);
			p.slot = slot;
			p.part = part_of(slot, "", Cause::Release);
			pulses_.push_back(p);
			++tracks_[slot].voices;
			break;
		}
	}
	// (Stage 1796) the frame's drops, each held till it lands (its vessel's slot kept for it, as a voice's)
	for (const Drop &p : drops_due_) {
		for (size_t slot = 0; slot < tracks_.size(); ++slot) {
			if (tracks_[slot].used && tracks_[slot].id == p.id && p.radius_m > 0.0 && p.m_s > 0.0) {
				falling_.push_back(Falling{ slot, p.radius_m, p.m_s, p.in_s * rate });
				++tracks_[slot].voices;
				break;
			}
		}
	}
	drops_due_.clear();
	releases_due_.clear();
	const auto quiet = [](const Source &s) {
		return s.steam_per_s == 0.0 && s.gas_per_s == 0.0 && s.jet_ml_s == 0.0 && s.flame_w == 0.0 && s.gas_mol_s == 0.0 && s.grains_per_s == 0.0 && s.grains_ml_s == 0.0;
	};
	for (int n = 0; n < frames; ++n) {
		if (sample_ % BLOCK == 0) {
			if (auditing_) {
				settle(BLOCK * dt);
			}
			for (Track &t : tracks_) {
				if (!t.used) {
					continue;
				}
				toward(t.now.steam_per_s, t.to.steam_per_s);
				toward(t.now.gas_per_s, t.to.gas_per_s);
				toward(t.now.steam_surface, t.to.steam_surface);
				toward(t.now.subcooled_pa, t.to.subcooled_pa);
				toward(t.now.jet_ml_s, t.to.jet_ml_s);
				toward(t.now.grains_per_s, t.to.grains_per_s); // (Stage 956)
				toward(t.now.grains_ml_s, t.to.grains_ml_s);
				t.now.grain_pa_s = t.to.grain_pa_s;
				t.now.grain_tick_pa_s = t.to.grain_tick_pa_s; // (Stage 965)
				t.now.grain_weight = t.to.grain_weight;
				t.now.grains_m_s = t.to.grains_m_s;
				t.now.grains_kg_m3 = t.to.grains_kg_m3;
				toward(t.now.subcooled_k, t.to.subcooled_k);
				toward(t.now.events_x, t.to.events_x); // (Stage 1182: a new speed glides in, SM1)
				toward(t.now.steam_void, t.to.steam_void);
				toward(t.now.steam_rise_m, t.to.steam_rise_m);
				toward(t.now.flame_w, t.to.flame_w);
				toward(t.now.gas_mol_s, t.to.gas_mol_s);
				toward(t.now.flame_air, t.to.flame_air);
				t.now.roar_hz = t.to.roar_hz > 0.0 ? t.to.roar_hz : t.now.roar_hz;
				t.now.flicker_hz = t.to.flicker_hz;
				t.now.barrel_hz = t.to.barrel_hz;
				t.now.depth_m = t.to.depth_m;
				t.now.wall_hz = t.to.wall_hz;
				t.now.wall_fill = t.to.wall_fill;
				if (!t.gone) { // (a vessel gone keeps its column while it rings out)
					toward(t.now.column_m, t.to.column_m);
					t.now.mouth_m = t.to.mouth_m;
				}
				t.now.pan = t.to.pan;
				t.now.steam_radius_m = t.to.steam_radius_m;
				t.now.gas_radius_m = t.to.gas_radius_m;
				t.now.rho = t.to.rho;
				t.now.nu = t.to.nu;
				t.now.pressure_pa = t.to.pressure_pa;
				t.now.jet_m_s = t.to.jet_m_s;
				t.now.jet_fall_m = t.to.jet_fall_m;
				if (t.gone && quiet(t.to) && t.now.steam_per_s < 1e-3 && t.now.gas_per_s < 1e-3 && t.now.jet_ml_s < 1e-6) {
					t.now.steam_per_s = t.now.gas_per_s = t.now.jet_ml_s = 0.0;
				}
				// (Stage 956) its grains stopped: to nothing once a thousandth of a grain a second, a microlitre's
				if (t.to.grains_per_s == 0.0 && t.now.grains_per_s < 1e-3) {
					t.now.grains_per_s = 0.0;
				}
				if (t.to.grains_ml_s == 0.0 && t.now.grains_ml_s < 1e-6) {
					t.now.grains_ml_s = 0.0;
				}
				if (t.to.flame_w == 0.0 && t.now.flame_w < 1e-3) { // (Stage 769) out: its roar to nothing at once, 1 mW being 60 dB under it
					t.now.flame_w = 0.0;
				}
				if (t.to.gas_mol_s == 0.0 && t.now.gas_mol_s < 1e-9) {
					t.now.gas_mol_s = 0.0;
				}
				const double angle = (t.now.pan + 1.0) * PI / 4.0;
				t.left = chem::portable::cos(angle);
				t.right = chem::portable::sin(angle);
				// (Stage 948) each ear: its distance's level and delay, and its shadow by the source's direction from
				// its own axis (outward, across the head): Brown and Duda's alpha(theta). (Stage 1102) A head between
				// them: a sphere whose middle is the ears' and whose radius is half the span between them. Its angle theta
				// at the head's middle, from the ear's axis to the source (Brown and Duda's); the sound comes to an ear
				// the source sees straight, and to one behind the head along its tangent and round it (Woodworth's path,
				// for a source at any distance)
				t.now.at = t.to.at;
				if (ears_.on) {
					const std::array<double, 3> mid{ 0.5 * (ears_.left[0] + ears_.right[0]), 0.5 * (ears_.left[1] + ears_.right[1]), 0.5 * (ears_.left[2] + ears_.right[2]) };
					for (size_t e = 0; e < 2; ++e) {
						const std::array<double, 3> &ear = e == 0 ? ears_.left : ears_.right;
						const double ux = ear[0] - mid[0], uy = ear[1] - mid[1], uz = ear[2] - mid[2];
						const double a = std::sqrt(ux * ux + uy * uy + uz * uz);
						const double sx = t.now.at[0] - mid[0], sy = t.now.at[1] - mid[1], sz = t.now.at[2] - mid[2];
						const double far = std::max(std::sqrt(sx * sx + sy * sy + sz * sz), 1.0001 * a);
						const double cos_t = a > 0.0 ? (sx * ux + sy * uy + sz * uz) / (far * a) : 1.0;
						const double phi = chem::portable::acos(std::clamp(cos_t, -1.0, 1.0));
						const double seen = a > 0.0 ? chem::portable::acos(a / far) : 0.5 * PI; // (the widest angle the ear sees the source straight at)
						const double dx = t.now.at[0] - ear[0], dy = t.now.at[1] - ear[1], dz = t.now.at[2] - ear[2];
						const double path = std::max(phi <= seen ? std::sqrt(dx * dx + dy * dy + dz * dz) : std::sqrt(far * far - a * a) + a * (phi - seen), a);
						t.gain_to[e] = d.listener_m / path;
						t.delay_to[e] = path / d.air_sound * rate;
						t.shade_to[e] = (1.0 + 0.5 * d.shadow_least) + (1.0 - 0.5 * d.shadow_least) * chem::portable::cos(std::min(phi * 180.0 / PI / d.shadow_deg, 1.0) * PI);
					}
					if (!t.placed) { // (a source first heard: where it is, at once)
						t.gain = t.gain_to;
						t.delay = t.delay_to;
						t.shade = t.shade_to;
						t.placed = true;
					}
				}
				tune(t, rate);
				if (t.gone && quiet(t.now) && t.voices == 0 && (!ears_.on || t.quiet_for > static_cast<int>(LINE)) && !t.column.ringing() && !t.cloud.ringing() && !t.roar.ringing() && !t.roar_low.ringing() && !t.hiss.ringing() &&
				    !t.barrel.ringing() && std::none_of(t.modes.begin(), t.modes.end(), [](const Resonator &m) { return m.ringing(); })) {
					t.used = false; // (its slot free for the next vessel)
				}
			}
		}
		++sample_;
		// (Stage 1796) each drop as it lands: one bubble, by its own size and its own speed
		if (!falling_.empty()) {
			std::erase_if(falling_, [&](Falling &f) {
				f.samples -= 1.0;
				if (f.samples > 0.0) {
					return false;
				}
				const Track &t = tracks_[f.slot];
				--tracks_[f.slot].voices;
				++drops_made_;
				const double r = d.drop_bubble * f.radius_m;
				const Ring g = ring(r, t.now.rho, t.now.nu, t.now.pressure_pa);
				if (g.hz > 0.0 && g.hz < 0.45 * rate) {
					start_ring(f.slot, r, g, std::min(d.drop_swing * f.m_s / d.drop_at_m_s, d.excitation_most), rate, Cause::Landing);
				}
				return true;
			});
		}
		// the bubbles due this sample (a Poisson process at the gliding rate: unit-rate time spent at it)
		for (size_t k = 0; k < tracks_.size(); ++k) {
			Track &t = tracks_[k];
			if (!t.used) {
				continue;
			}
			t.steam_due -= t.now.steam_per_s * events_of(t) * dt;
			while (t.steam_due <= 0.0) {
				t.steam_due += exponential();
				// (Stage 733) one crushed under the boiling point grows only so large before it collapses
				const bool crushed = uniform() >= t.now.steam_surface;
				const double departed = t.now.steam_radius_m * chem::portable::exp((2.0 * uniform() - 1.0) * chem::portable::log(d.steam_spread));
				const double r = crushed ? collapse_radius(departed, t.now.subcooled_k) : departed;
				spawn_ring(k, r, rate, Cause::Steam, crushed ? d.steam_excitation : d.rising_excitation);
				if (crushed) {
					spawn_collapse(k, r, rate);
				} else if (uniform() * d.merge < 1.0) {
					// (an open boil) merged at the surface, it bursts: its cavity rings, its film clicks
					const double widest = t.now.depth_m > 0.0 ? d.burst_depth * t.now.depth_m : r * d.burst_most;
					const double merged = std::min(r * power_radius(uniform(), d.burst_least, d.burst_most, d.burst_exponent), std::max(widest, r));
					spawn_ring(k, merged, rate, Cause::Steam, d.burst_excitation, d.burst_cycles);
					if (clicks_.size() < MOST_RINGS) {
						Click c;
						c.pa = d.click_pa * (merged / 1e-3) * (merged / 1e-3);
						c.left = std::max(1, static_cast<int>(d.click_s * rate * 4.0));
						c.fall = chem::portable::exp(-1.0 / (d.click_s * rate));
						c.slot = k;
						c.part = part_of(k, "", Cause::Steam);
						clicks_.push_back(c);
						++tracks_[k].voices;
					}
				}
			}
			t.gas_due -= t.now.gas_per_s * events_of(t) * dt;
			while (t.gas_due <= 0.0) {
				t.gas_due += exponential();
				spawn_ring(k, t.now.gas_radius_m, rate, Cause::Gas);
			}
			// (Stage 725) a stream's air, its bubbles' sizes by their own law
			const double jet = jet_bubbles_per_s(t.now.jet_ml_s, t.now.jet_m_s, t.now.jet_fall_m);
			t.jet_due -= jet * events_of(t) * dt;
			while (t.jet_due <= 0.0) {
				t.jet_due += exponential();
				spawn_ring(k, power_radius(uniform(), d.jet_least_m, d.jet_most_m, d.jet_exponent), rate, Cause::Landing);
			}
			t.sum = 0.0;
			// its splash: noise of the stream's power (a uniform draw of unit variance), low-passed
			if (t.now.jet_ml_s > 0.0 || t.now.grains_ml_s > 0.0) {
				// (Stage 956) and a solid's grains into its liquid: their splash's power added to the stream's
				const double jet_pa = splash_pa(t.now.jet_ml_s, t.now.jet_m_s, t.now.rho), grains_pa = splash_pa(t.now.grains_ml_s, t.now.grains_m_s, t.now.grains_kg_m3);
				const double noise = std::sqrt(jet_pa * jet_pa + grains_pa * grains_pa) * (uniform() - 0.5) * 3.4641016151377544;
				t.splash += (noise - t.splash) * splash_lp;
				t.sum = t.splash;
				if (const int p = part_of(k, "", Cause::Landing); p >= 0) {
					t.parts[static_cast<size_t>(p)].sum += t.splash;
				}
			} else {
				t.splash = 0.0;
			}
			// (Stage 769) its flame: the roar's noise, swung by a yellow flame's flicker; the gas's hiss
			t.flame_in = 0.0;
			t.hiss_in = 0.0;
			if (t.now.flame_w > 0.0) {
				t.flicker += t.now.flicker_hz * dt;
				t.flicker -= std::floor(t.flicker);
				const double swing = 1.0 + d.flicker_depth * (1.0 - std::clamp(t.now.flame_air, 0.0, 1.0)) * chem::portable::sin(2.0 * PI * t.flicker);
				// (a band-pass's noise keeps (pi / 2) f / Q of its unit-density input's: given back, its rms is the roar's)
				const double band = t.now.roar_hz > 0.0 ? std::sqrt(rate * d.roar_q / (PI * t.now.roar_hz)) : 0.0;
				t.flame_in = roar_pa(t.now.flame_w, t.now.flame_air) * swing * band * (uniform() - 0.5) * 3.4641016151377544;
			}
			if (auditing_ && (t.now.flame_w > 0.0 || t.now.gas_mol_s > 0.0)) { // (Stage 1820: their shares' places)
				part_of(k, "", Cause::Flame);
				part_of(k, "", Cause::Flow);
			}
			if (t.now.gas_mol_s > 0.0) {
				const double share = t.now.gas_mol_s / d.hiss_at_mol_s;
				t.hiss_in = d.hiss_pa * share * share * std::sqrt(rate * d.hiss_q / (PI * d.hiss_hz)) * (uniform() - 0.5) * 3.4641016151377544;
			}
			// (Stage 733) its boil's burble: the steam's buoyant power as it rises, noise under burble_hz
			if (t.now.steam_per_s > 0.0 && t.now.steam_rise_m > 0.0) {
				const double noise = burble_pa(t.now.steam_per_s, t.now.steam_radius_m, t.now.steam_rise_m, t.now.rho) * (uniform() - 0.5) * 3.4641016151377544;
				t.burble += (noise - t.burble) * burble_lp;
				t.sum += t.burble;
				if (const int p = part_of(k, "", Cause::Steam); p >= 0) {
					t.parts[static_cast<size_t>(p)].sum += t.burble;
				}
			} else {
				t.burble = 0.0;
			}
		}
		for (Voice &v : rings_) {
			// its swell over its first periods, a raised cosine
			double s = v.im;
			if (v.n < v.attack) {
				s *= 0.5 * (1.0 - v.swell_re);
				const double sr = v.swell_re * v.swell_step_re - v.swell_im * v.swell_step_im;
				v.swell_im = v.swell_re * v.swell_step_im + v.swell_im * v.swell_step_re;
				v.swell_re = sr;
			}
			++v.n;
			tracks_[v.slot].sum += s;
			if (v.part >= 0) {
				tracks_[v.slot].parts[static_cast<size_t>(v.part)].sum += s;
			}
			const double re = v.re * v.step_re - v.im * v.step_im;
			v.im = v.re * v.step_im + v.im * v.step_re;
			v.re = re;
			if (--v.until_tune == 0) {
				const double sr = v.step_re * v.chirp_re - v.step_im * v.chirp_im;
				v.step_im = v.step_re * v.chirp_im + v.step_im * v.chirp_re;
				v.step_re = sr;
				v.until_tune = TUNE;
			}
		}
		if (sample_ % TUNE == 0) { // (the faint ones let go a tune's samples at a time)
			std::erase_if(rings_, [&](const Voice &v) {
				const bool faint = v.re * v.re + v.im * v.im < QUIET_PA * QUIET_PA;
				tracks_[v.slot].voices -= faint ? 1 : 0;
				return faint;
			});
		}
		for (Blow &b : blows_) {
			const double v = b.pa * chem::portable::sin(PI * b.at / b.length);
			for (size_t i = 0; i < b.weight.size(); ++i) {
				tracks_[b.slot].struck[i] += v * b.weight[i];
				if (b.part >= 0) {
					tracks_[b.slot].parts[static_cast<size_t>(b.part)].struck[i] += v * b.weight[i];
				}
			}
			b.at += 1.0;
		}
		// (Stage 956) a solid's grains landing on glass: each a blow far shorter than a sample (its impulse in one), their
		// count this sample a Poisson draw at their rate (past 30 a sample, its normal approximation)
		for (Track &t : tracks_) {
			if (!t.used || !(t.now.grains_per_s > 0.0) || !(t.now.grain_pa_s > 0.0)) {
				continue;
			}
			const double mean = t.now.grains_per_s * events_of(t) * dt;
			double count = 0.0;
			if (mean < 30.0) {
				t.grain_due -= mean;
				while (t.grain_due <= 0.0) {
					t.grain_due += exponential();
					count += 1.0;
				}
			} else {
				double z = -6.0;
				for (int u = 0; u < 12; ++u) {
					z += uniform();
				}
				count = std::max(mean + std::sqrt(mean) * z, 0.0);
			}
			// (Stage 965) and each its own tick, straight to the ears (not through its column): an impulse a sample, less
			// their mean (a steady push on the glass is not heard: its pressure as the force's, but its steady part none)
			t.pops += (count - mean) * t.now.grain_tick_pa_s * rate;
			const int grains = part_of(static_cast<size_t>(&t - tracks_.data()), "", Cause::Landing);
			if (grains >= 0) {
				t.parts[static_cast<size_t>(grains)].pops += (count - mean) * t.now.grain_tick_pa_s * rate;
			}
			if (count > 0.0) {
				const double q = d.mode_q_dry + (d.mode_q_wet - d.mode_q_dry) * std::clamp(t.now.wall_fill, 0.0, 1.0);
				const double pa = count * t.now.grain_pa_s * rate * q / d.mode_q_dry;
				for (size_t i = 0; i < t.now.grain_weight.size(); ++i) {
					t.struck[i] += pa * t.now.grain_weight[i];
					if (grains >= 0) {
						t.parts[static_cast<size_t>(grains)].struck[i] += pa * t.now.grain_weight[i];
					}
				}
			}
		}
		std::erase_if(blows_, [&](const Blow &b) {
			const bool done = b.at >= b.length;
			tracks_[b.slot].voices -= done ? 1 : 0;
			return done;
		});
		for (Pulse &p : pulses_) {
			tracks_[p.slot].sum += p.pa * p.im;
			if (p.part >= 0) {
				tracks_[p.slot].parts[static_cast<size_t>(p.part)].sum += p.pa * p.im;
			}
			const double pr = p.re * p.step_re - p.im * p.step_im;
			p.im = p.re * p.step_im + p.im * p.step_re;
			p.re = pr;
			p.at += 1.0;
		}
		for (Burst &b : bursts_) { // (Stage 769) a pop: a thump and a crack; a match's strike: noise alone
			const double s = b.at / rate;
			Track &t = tracks_[b.slot];
			const double before = t.pops;
			if (b.noise_s > 0.0) {
				t.pops += b.pa * chem::portable::exp(-s / b.noise_s) * (uniform() - 0.5) * 3.4641016151377544;
			} else {
				t.pops += b.pa * (chem::portable::exp(-s / d.pop_s) * chem::portable::sin(2.0 * PI * d.pop_hz * s) + 0.4 * chem::portable::exp(-s / d.crack_s) * (uniform() - 0.5) * 3.4641016151377544);
			}
			if (b.part >= 0) {
				t.parts[static_cast<size_t>(b.part)].pops += t.pops - before;
			}
			b.at += 1.0;
		}
		std::erase_if(bursts_, [&](const Burst &b) {
			const bool done = b.at >= rate * 12.0 * std::max({ d.pop_s, d.crack_s, b.noise_s }); // (e^-12: 104 dB down)
			tracks_[b.slot].voices -= done ? 1 : 0;
			return done;
		});
		for (Knock &k : knocks_) { // (Stage 980)
			const double y = k.pa * chem::portable::cos(PI * (k.at + 0.5) / k.length);
			tracks_[k.slot].pops += y;
			if (k.part >= 0) {
				tracks_[k.slot].parts[static_cast<size_t>(k.part)].pops += y;
			}
			k.at += 1.0;
		}
		std::erase_if(knocks_, [&](const Knock &k) {
			const bool done = k.at >= k.length;
			tracks_[k.slot].voices -= done ? 1 : 0;
			return done;
		});
		for (Click &c : clicks_) {
			const double y = c.pa * (uniform() - 0.5) * 3.4641016151377544;
			tracks_[c.slot].sum += y;
			if (c.part >= 0) {
				tracks_[c.slot].parts[static_cast<size_t>(c.part)].sum += y;
			}
			c.pa *= c.fall;
			--c.left;
		}
		std::erase_if(clicks_, [&](const Click &c) {
			const bool done = c.left <= 0;
			tracks_[c.slot].voices -= done ? 1 : 0;
			return done;
		});
		std::erase_if(pulses_, [&](const Pulse &p) {
			const bool done = p.at >= p.length;
			tracks_[p.slot].voices -= done ? 1 : 0;
			return done;
		});
		// each vessel's sum, rung by its column, panned
		double left = 0.0, right = 0.0;
		for (Track &t : tracks_) {
			if (!t.used) {
				continue;
			}
			if (auditing_) {
				hear_parts(t); // (before the track's own filters move on)
			}
			double y = t.sum;
			y += t.column.run(t.sum) + t.cloud.run(t.sum);
			// (Stage 769) its flame: the roar's bands (or struck back its barrel's), the hiss, its pops
			y += t.roar.run(t.flame_in) + t.roar_low.run(t.flame_in) + t.barrel.run(t.flame_in) + t.hiss.run(t.hiss_in) + t.pops;
			t.pops = 0.0;
			for (size_t i = 0; i < t.modes.size(); ++i) {
				y += t.modes[i].run(t.sum + t.struck[i]);
				t.struck[i] = 0.0;
			}
			if (!ears_.on) {
				left += y * t.left;
				right += y * t.right;
				continue;
			}
			// (Stage 948) its two ears: each its delay (read between samples), its level, its head's shadow
			if (t.line.size() != LINE) {
				t.line.assign(LINE, 0.0f);
				t.line_at = 0;
			}
			t.line[t.line_at] = static_cast<float>(y);
			t.quiet_for = y == 0.0 ? t.quiet_for + 1 : 0;
			const bool heard = t.quiet_for <= static_cast<int>(LINE);
			for (size_t e = 0; e < 2; ++e) {
				t.gain[e] += (t.gain_to[e] - t.gain[e]) * ear_glide;
				t.delay[e] += (t.delay_to[e] - t.delay[e]) * ear_glide;
				t.shade[e] += (t.shade_to[e] - t.shade[e]) * ear_glide;
				if (!heard) {
					t.last_in[e] = t.last_out[e] = 0.0;
					continue;
				}
				const double back = std::clamp(t.delay[e], 0.0, static_cast<double>(LINE - 2));
				const double from = static_cast<double>(t.line_at) + static_cast<double>(LINE) - back;
				const size_t i0 = static_cast<size_t>(from) % LINE, i1 = (i0 + 1) % LINE;
				const double f = from - std::floor(from);
				const double x = t.line[i0] * (1.0 - f) + t.line[i1] * f;
				// Brown and Duda's shelf, (1 + alpha tau s) / (1 + tau s), tau the head's radius over twice the speed of
				// sound, by the bilinear transform
				const double tk = 0.5 * d.head_m / (2.0 * d.air_sound) * 2.0 * rate;
				const double out = ((1.0 + t.shade[e] * tk) * x + (1.0 - t.shade[e] * tk) * t.last_in[e] - (1.0 - tk) * t.last_out[e]) / (1.0 + tk);
				t.last_in[e] = x;
				t.last_out[e] = out;
				(e == 0 ? left : right) += out * t.gain[e];
			}
			t.line_at = (t.line_at + 1) % LINE;
		}
		// (Stage 948) the room's reverberation: Schroeder's four combs, each falling 60 dB in reverb_s, then two all-passes,
		// a channel each, the second's combs a millisecond longer; set to exact zero once it has died away
		if (ears_.on && d.reverb_wet > 0.0 && d.reverb_s > 0.0) {
			if (reverb_rate_ != rate) {
				static constexpr std::array<double, 4> COMB_MS{ 29.7, 37.1, 41.1, 43.7 }, PASS_MS{ 5.0, 1.7, 5.3, 1.9 };
				for (size_t k = 0; k < 8; ++k) {
					const size_t len = static_cast<size_t>((COMB_MS[k % 4] + (k >= 4 ? 1.0 : 0.0)) * 1e-3 * rate);
					combs_[k].assign(std::max<size_t>(len, 1), 0.0f);
					comb_at_[k] = 0;
					comb_g_[k] = chem::portable::pow(10.0, -3.0 * static_cast<double>(len) / rate / d.reverb_s);
				}
				for (size_t k = 0; k < 4; ++k) {
					passes_[k].assign(std::max<size_t>(static_cast<size_t>(PASS_MS[k] * 1e-3 * rate), 1), 0.0f);
					pass_at_[k] = 0;
				}
				reverb_rate_ = rate;
				reverb_peak_ = 0.0;
			}
			const double in = 0.5 * (left + right) * d.reverb_wet;
			if (in != 0.0 || reverb_peak_ != 0.0) {
				double loudest = std::abs(in);
				for (size_t ch = 0; ch < 2; ++ch) {
					double acc = 0.0;
					for (size_t k = ch * 4; k < ch * 4 + 4; ++k) {
						const double o = combs_[k][comb_at_[k]];
						combs_[k][comb_at_[k]] = static_cast<float>(in + o * comb_g_[k]);
						comb_at_[k] = (comb_at_[k] + 1) % combs_[k].size();
						acc += 0.25 * o;
					}
					for (size_t k = ch * 2; k < ch * 2 + 2; ++k) {
						const double o = passes_[k][pass_at_[k]];
						const double w = acc + 0.7 * o;
						passes_[k][pass_at_[k]] = static_cast<float>(w);
						pass_at_[k] = (pass_at_[k] + 1) % passes_[k].size();
						acc = o - 0.7 * w;
					}
					(ch == 0 ? left : right) += acc;
					loudest = std::max(loudest, std::abs(acc));
				}
				// its loudest falling no faster than its combs (60 dB in reverb_s); under 1e-9 Pa (160 dB under full
				// scale) with nothing coming in: died away, every buffer to exact zero
				reverb_peak_ = std::max(loudest, reverb_peak_ * reverb_fall);
				if (in == 0.0 && reverb_peak_ < 1e-9) {
					for (std::vector<float> &b : combs_) {
						std::fill(b.begin(), b.end(), 0.0f);
					}
					for (std::vector<float> &b : passes_) {
						std::fill(b.begin(), b.end(), 0.0f);
					}
					reverb_peak_ = 0.0;
				}
			}
		}
		gain_ += (gain_to_ - gain_) * gain_glide;
		if (std::abs(gain_to_ - gain_) < 1e-5) { // (100 dB down: no step heard)
			gain_ = gain_to_;
		}
		double scale = gain_ / d.full_scale_pa;
		// (Stage 959) the limiter: what would come out past limit_dbfs brought down to it at once (the soft clip's own
		// input for it, atanh), its gain back up over limit_release_s: the release first, the ceiling last (a sample is
		// never past it)
		const double most = std::max(std::abs(left), std::abs(right)) * scale;
		if (limit_ < 1.0) {
			limit_ = std::min(1.0, limit_ + (1.0 - limit_) * limit_up);
		}
		if (most * limit_ > limit_in) {
			limit_ = limit_in / most;
		}
		scale *= limit_;
		lr[2 * n] = gain_ == 0.0 || left == 0.0 ? 0.0f : static_cast<float>(chem::portable::tanh(left * scale));
		lr[2 * n + 1] = gain_ == 0.0 || right == 0.0 ? 0.0f : static_cast<float>(chem::portable::tanh(right * scale));
	}
}

const char *name(Cause c) {
	static constexpr std::array<const char *, CAUSES> NAMES{ "landing", "motion", "push", "steam", "gas", "flame", "flow", "release", "break" };
	return NAMES[static_cast<size_t>(c)];
}

int Mixer::part_of(size_t slot, const std::string &by, Cause cause) {
	if (!auditing_) {
		return -1;
	}
	Track &t = tracks_[slot];
	const std::string &who = by.empty() ? t.id : by;
	for (size_t i = 0; i < t.parts.size(); ++i) {
		if (t.parts[i].cause == cause && t.parts[i].by == who) {
			return static_cast<int>(i);
		}
	}
	Part p;
	p.by = who;
	p.cause = cause;
	t.parts.push_back(std::move(p));
	return static_cast<int>(t.parts.size()) - 1;
}

// each cause's share of this sample, through filters as the track's are tuned now, from states of its own
void Mixer::hear_parts(Track &t) const {
	const auto through = [](Resonator r, std::array<double, 2> &z, double x) {
		r.z1 = z[0];
		r.z2 = z[1];
		const double y = r.run(x);
		z = { r.z1, r.z2 };
		return y;
	};
	for (Part &p : t.parts) {
		double y = p.sum + through(t.column, p.rung[0], p.sum) + through(t.cloud, p.rung[1], p.sum) + p.pops;
		for (size_t i = 0; i < t.modes.size(); ++i) {
			y += through(t.modes[i], p.rung[2 + i], p.sum + p.struck[i]);
		}
		if (p.cause == Cause::Flame) { // (its bands are its own alone: as the track's)
			Resonator roar = t.roar, low = t.roar_low, barrel = t.barrel;
			y += roar.run(t.flame_in) + low.run(t.flame_in) + barrel.run(t.flame_in);
		} else if (p.cause == Cause::Flow) {
			Resonator hiss = t.hiss;
			y += hiss.run(t.hiss_in);
		}
		p.squares += y * y;
		p.sum = p.pops = 0.0;
		p.struck.fill(0.0);
	}
}

void Mixer::settle(double seconds) {
	const Data &d = data();
	const double samples_j = 4.0 * PI * d.listener_m * d.listener_m / (d.air_kg_m3 * d.air_sound) * seconds / BLOCK;
	const double kept = chem::portable::exp(-seconds / ACCOUNT_S);
	audited_s_ += seconds;
	for (Track &t : tracks_) {
		for (Part &p : t.parts) {
			if (!(p.squares > 0.0)) {
				continue;
			}
			Tally &a = tallies_[{ p.by, static_cast<int>(p.cause) }];
			a.has -= p.squares * samples_j;
			a.share.heard_j += p.squares * samples_j;
			p.squares = 0.0;
		}
	}
	for (auto &[key, a] : tallies_) {
		if (a.has < 0.0) {
			a.share.over_at_s = a.share.over_j > 0.0 ? a.share.over_at_s : audited_s_;
			a.share.over_j -= a.has;
			a.has = 0.0;
		}
		a.has *= kept;
	}
}

std::vector<Share> Mixer::account() const {
	std::vector<Share> out;
	for (const auto &[key, a] : tallies_) {
		out.push_back(a.share);
		out.back().id = key.first;
		out.back().cause = static_cast<Cause>(key.second);
	}
	return out;
}

std::string check_AU2(const std::vector<Share> &account) {
	for (const Share &s : account) {
		if (s.over_j > 0.0 || !std::isfinite(s.heard_j) || !std::isfinite(s.spent_j)) {
			char why[224];
			std::snprintf(why, sizeof why, "AU2: %s is heard by its %s with %.3g J it had not lost, first at %.3g s (heard %.3g J in all, lost %.3g J)", s.id.c_str(), name(s.cause), s.over_j, s.over_at_s, s.heard_j, s.spent_j);
			return why;
		}
	}
	return "";
}

std::string check_AU1(const float *lr, int frames, int silent_from) {
	for (int n = 0; n < frames; ++n) {
		for (int c = 0; c < 2; ++c) {
			const float s = lr[2 * n + c];
			if (!std::isfinite(s) || s < -1.0f || s > 1.0f) {
				char why[96];
				std::snprintf(why, sizeof why, "AU1: frame %d's sample %g is past [-1, 1]", n, static_cast<double>(s));
				return why;
			}
			if (n >= silent_from && s != 0.0f) {
				char why[96];
				std::snprintf(why, sizeof why, "AU1: frame %d sounds (%g) on a silent bench", n, static_cast<double>(s));
				return why;
			}
		}
	}
	return "";
}

} // namespace lab::sound
