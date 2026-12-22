#include "lab/sound.hpp"
// The lab's sounds (GAME_SPEC §13.22, Stage 715)
#include "chem/math.hpp"
#include "lab/sound_data.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace lab::sound {

namespace {

constexpr double PI = 3.14159265358979323846;
constexpr int BLOCK = 64; // the rates glide a block at a time, on the mixer's own count of samples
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
		o.glide_s = j.at("glide_s").get<double>();
		o.gain_glide_s = j.at("gain_glide_s").get<double>();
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
		auto it = std::find_if(tracks_.begin(), tracks_.end(), [&](const Track &t) { return t.id == s.id; });
		if (it == tracks_.end()) {
			Track t;
			t.id = s.id;
			t.now = s;
			t.now.steam_per_s = t.now.gas_per_s = 0.0; // its rates rise from nothing
			t.steam_due = exponential();
			t.gas_due = exponential();
			tracks_.push_back(t);
			it = tracks_.end() - 1;
		}
		it->to = s;
		it->gone = false;
	}
	for (Track &t : tracks_) {
		if (t.gone) {
			t.to.steam_per_s = t.to.gas_per_s = 0.0;
		}
	}
}

void Mixer::set_volume(double volume, bool mute) {
	const double v = std::clamp(volume, 0.0, 1.0);
	gain_to_ = mute ? 0.0 : v * v;
}

bool Mixer::silent() const {
	return tracks_.empty() && rings_.empty() && pulses_.empty();
}

void Mixer::spawn_ring(const Track &t, double radius, int rate, double excitation) {
	if (rings_.size() >= MOST_RINGS) {
		return;
	}
	const Data &d = data();
	const double r = radius * (1.0 + d.radius_spread * (2.0 * uniform() - 1.0));
	const Ring g = ring(r, t.now.rho, t.now.nu, t.now.pressure_pa);
	if (!(g.hz > 0.0) || g.hz >= 0.45 * rate) {
		return; // (beyond what the rate can write)
	}
	// the excitation by a power law between its ends (Moss et al.: most bubbles swing little)
	const double a = d.excitation_least, b = d.excitation_most, k = 1.0 - d.excitation_exponent;
	const double eps = k == 0.0 ? a * chem::portable::exp(uniform() * chem::portable::log(b / a))
	                            : chem::portable::pow(chem::portable::pow(a, k) + uniform() * (chem::portable::pow(b, k) - chem::portable::pow(a, k)), 1.0 / k);
	Voice v;
	v.re = ring_pa(r, g.hz, eps * excitation);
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
	const double angle = (t.now.pan + 1.0) * PI / 4.0;
	v.left = chem::portable::cos(angle);
	v.right = chem::portable::sin(angle);
	rings_.push_back(v);
	++rings_made_;
}

void Mixer::spawn_collapse(const Track &t, double radius, int rate) {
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
	const double angle = (t.now.pan + 1.0) * PI / 4.0;
	p.left = chem::portable::cos(angle);
	p.right = chem::portable::sin(angle);
	pulses_.push_back(p);
	++collapses_made_;
}

void Mixer::render(float *lr, int frames, int rate) {
	if (frames <= 0 || rate <= 0) {
		return;
	}
	const Data &d = data();
	const double dt = 1.0 / rate;
	const double glide = 1.0 - chem::portable::exp(-BLOCK * dt / d.glide_s);
	const double gain_glide = 1.0 - chem::portable::exp(-dt / d.gain_glide_s);
	const auto toward = [&](double &now, double to) {
		now += (to - now) * glide;
		if (std::abs(to - now) <= 1e-9 * std::max(1.0, std::abs(to))) {
			now = to;
		}
	};
	for (int n = 0; n < frames; ++n) {
		if (sample_ % BLOCK == 0) {
			for (Track &t : tracks_) {
				toward(t.now.steam_per_s, t.to.steam_per_s);
				toward(t.now.gas_per_s, t.to.gas_per_s);
				toward(t.now.steam_surface, t.to.steam_surface);
				toward(t.now.subcooled_pa, t.to.subcooled_pa);
				t.now.pan = t.to.pan;
				t.now.steam_radius_m = t.to.steam_radius_m;
				t.now.gas_radius_m = t.to.gas_radius_m;
				t.now.rho = t.to.rho;
				t.now.nu = t.to.nu;
				t.now.pressure_pa = t.to.pressure_pa;
				if (t.gone && t.to.steam_per_s == 0.0 && t.to.gas_per_s == 0.0 && t.now.steam_per_s < 1e-3 && t.now.gas_per_s < 1e-3) {
					t.now.steam_per_s = t.now.gas_per_s = 0.0;
				}
			}
			std::erase_if(tracks_, [](const Track &t) { return t.gone && t.now.steam_per_s == 0.0 && t.now.gas_per_s == 0.0; });
		}
		++sample_;
		// the bubbles due this sample (a Poisson process at the gliding rate: unit-rate time spent at it)
		for (Track &t : tracks_) {
			Track &m = t;
			m.steam_due -= t.now.steam_per_s * dt;
			while (m.steam_due <= 0.0) {
				m.steam_due += exponential();
				spawn_ring(t, t.now.steam_radius_m, rate, d.steam_excitation);
				if (uniform() >= t.now.steam_surface) {
					spawn_collapse(t, t.now.steam_radius_m, rate);
				}
			}
			m.gas_due -= t.now.gas_per_s * dt;
			while (m.gas_due <= 0.0) {
				m.gas_due += exponential();
				spawn_ring(t, t.now.gas_radius_m, rate);
			}
		}
		double left = 0.0, right = 0.0;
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
			left += s * v.left;
			right += s * v.right;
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
			std::erase_if(rings_, [](const Voice &v) { return v.re * v.re + v.im * v.im < QUIET_PA * QUIET_PA; });
		}
		for (Pulse &p : pulses_) {
			const double s = p.pa * p.im;
			left += s * p.left;
			right += s * p.right;
			const double pr = p.re * p.step_re - p.im * p.step_im;
			p.im = p.re * p.step_im + p.im * p.step_re;
			p.re = pr;
			p.at += 1.0;
		}
		std::erase_if(pulses_, [](const Pulse &p) { return p.at >= p.length; });
		gain_ += (gain_to_ - gain_) * gain_glide;
		if (std::abs(gain_to_ - gain_) < 1e-5) { // (100 dB down: no step heard)
			gain_ = gain_to_;
		}
		const double scale = gain_ / d.full_scale_pa;
		lr[2 * n] = gain_ == 0.0 || left == 0.0 ? 0.0f : static_cast<float>(chem::portable::tanh(left * scale));
		lr[2 * n + 1] = gain_ == 0.0 || right == 0.0 ? 0.0f : static_cast<float>(chem::portable::tanh(right * scale));
	}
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
