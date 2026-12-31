// chem_tool sound (GAME_SPEC §13.22, Stage 715): the lab's sound written as a WAV, from scenes given as key frames,
// through the game's own mixer: what a player hears of them, for a maker's ear (the samples asked of the user).
//
//   sound SCENES.json OUT.wav [--rate HZ]
//
// SCENES.json: {"seconds": S, "volume": 0..1, "keys": [{"t": SECONDS, "sources": [lab::sound::Source's fields]}]};
// between two keys each source's numbers are drawn straight from one to the next (a source in one key alone is in
// that key's span alone), a scene a 1/60 s frame, as the screen gives them; (Stage 745) "strikes": blows on glass, each
// in the frame of its "t" (lab::sound::Strike's fields), on a source of that frame; (Stage 948) "ears": the cursor's
// sweep, each source heard at its "at" by two ears; (Stage 1359) "speeds": the clock's speed from each "t" on ("x"), as
// a key sets it: heard at it, its events as often as the clock's (to 60x, as the screen gives them).
#include "lab/sound.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {

using json = nlohmann::json;

lab::sound::Source source_of(const json &j) {
	lab::sound::Source s;
	s.id = j.value("id", "vessel");
	s.pan = j.value("pan", 0.0);
	s.steam_per_s = j.value("steam_per_s", 0.0);
	s.steam_radius_m = j.value("steam_radius_m", 0.0);
	s.steam_surface = j.value("steam_surface", 0.0);
	s.subcooled_pa = j.value("subcooled_pa", 0.0);
	s.gas_per_s = j.value("gas_per_s", 0.0);
	s.gas_radius_m = j.value("gas_radius_m", 0.0);
	s.rho = j.value("rho", 998.2);
	s.nu = j.value("nu", 1.0e-6);
	s.pressure_pa = j.value("pressure_pa", 101325.0);
	s.column_m = j.value("column_m", 0.0);
	s.mouth_m = j.value("mouth_m", 0.0);
	s.jet_ml_s = j.value("jet_ml_s", 0.0);
	s.jet_m_s = j.value("jet_m_s", 0.0);
	s.jet_fall_m = j.value("jet_fall_m", 0.0);
	s.subcooled_k = j.value("subcooled_k", 0.0);
	s.steam_rise_m = j.value("steam_rise_m", 0.0);
	s.steam_void = j.value("steam_void", 0.0);
	s.depth_m = j.value("depth_m", 0.0);
	if (j.contains("wall_hz")) {
		for (size_t i = 0; i < s.wall_hz.size() && i < j.at("wall_hz").size(); ++i) {
			s.wall_hz[i] = j.at("wall_hz")[i].get<double>();
		}
	}
	s.wall_fill = j.value("wall_fill", 0.0);
	if (j.contains("at")) { // (Stage 948) where it sounds, m
		for (size_t i = 0; i < 3 && i < j.at("at").size(); ++i) {
			s.at[i] = j.at("at")[i].get<double>();
		}
	}
	s.grains_per_s = j.value("grains_per_s", 0.0); // (Stage 956)
	s.grain_pa_s = j.value("grain_pa_s", 0.0);
	s.grain_tick_pa_s = j.value("grain_tick_pa_s", 0.0); // (Stage 965)
	if (j.contains("grain_weight")) {
		for (size_t i = 0; i < s.grain_weight.size() && i < j.at("grain_weight").size(); ++i) {
			s.grain_weight[i] = j.at("grain_weight")[i].get<double>();
		}
	}
	s.grains_ml_s = j.value("grains_ml_s", 0.0);
	s.grains_m_s = j.value("grains_m_s", 0.0);
	s.grains_kg_m3 = j.value("grains_kg_m3", 0.0);
	s.flame_w = j.value("flame_w", 0.0); // (Stage 769)
	s.flame_air = j.value("flame_air", 0.0);
	s.roar_hz = j.value("roar_hz", 0.0);
	s.flicker_hz = j.value("flicker_hz", 0.0);
	s.gas_mol_s = j.value("gas_mol_s", 0.0);
	s.barrel_hz = j.value("barrel_hz", 0.0);
	return s;
}

lab::sound::Source between(const lab::sound::Source &a, const lab::sound::Source &b, double u) {
	const auto mix = [u](double x, double y) { return x + (y - x) * u; };
	lab::sound::Source s = a;
	s.pan = mix(a.pan, b.pan);
	s.steam_per_s = mix(a.steam_per_s, b.steam_per_s);
	s.steam_radius_m = mix(a.steam_radius_m, b.steam_radius_m);
	s.steam_surface = mix(a.steam_surface, b.steam_surface);
	s.subcooled_pa = mix(a.subcooled_pa, b.subcooled_pa);
	s.gas_per_s = mix(a.gas_per_s, b.gas_per_s);
	s.gas_radius_m = mix(a.gas_radius_m, b.gas_radius_m);
	s.rho = mix(a.rho, b.rho);
	s.nu = mix(a.nu, b.nu);
	s.pressure_pa = mix(a.pressure_pa, b.pressure_pa);
	s.column_m = mix(a.column_m, b.column_m);
	s.mouth_m = mix(a.mouth_m, b.mouth_m);
	s.jet_ml_s = mix(a.jet_ml_s, b.jet_ml_s);
	s.jet_m_s = mix(a.jet_m_s, b.jet_m_s);
	s.jet_fall_m = mix(a.jet_fall_m, b.jet_fall_m);
	s.subcooled_k = mix(a.subcooled_k, b.subcooled_k);
	s.steam_rise_m = mix(a.steam_rise_m, b.steam_rise_m);
	s.steam_void = mix(a.steam_void, b.steam_void);
	s.depth_m = mix(a.depth_m, b.depth_m);
	for (size_t i = 0; i < s.wall_hz.size(); ++i) {
		s.wall_hz[i] = mix(a.wall_hz[i], b.wall_hz[i]);
	}
	s.wall_fill = mix(a.wall_fill, b.wall_fill);
	for (size_t i = 0; i < 3; ++i) {
		s.at[i] = mix(a.at[i], b.at[i]);
	}
	s.grains_per_s = mix(a.grains_per_s, b.grains_per_s); // (Stage 956)
	s.grains_ml_s = mix(a.grains_ml_s, b.grains_ml_s);
	s.flame_w = mix(a.flame_w, b.flame_w);
	s.flame_air = mix(a.flame_air, b.flame_air);
	s.roar_hz = mix(a.roar_hz, b.roar_hz);
	s.gas_mol_s = mix(a.gas_mol_s, b.gas_mol_s);
	return s;
}

void put(std::ofstream &out, uint32_t v, int bytes) {
	for (int k = 0; k < bytes; ++k) {
		out.put(static_cast<char>((v >> (8 * k)) & 0xff));
	}
}

} // namespace

int sound(int argc, char **argv) {
	int rate = 48000;
	std::vector<std::string> paths;
	for (int i = 0; i < argc; ++i) {
		if (std::strcmp(argv[i], "--rate") == 0 && i + 1 < argc) {
			rate = std::atoi(argv[++i]);
		} else {
			paths.emplace_back(argv[i]);
		}
	}
	if (paths.size() != 2 || rate <= 0) {
		std::fprintf(stderr, "usage: chem_tool sound SCENES.json OUT.wav [--rate HZ]\n");
		return 2;
	}
	std::ifstream in(paths[0]);
	std::stringstream text;
	text << in.rdbuf();
	const json scenes = json::parse(text.str(), nullptr, false);
	if (!in || scenes.is_discarded() || !scenes.contains("keys")) {
		std::fprintf(stderr, "chem_tool sound: %s is not a scenes file\n", paths[0].c_str());
		return 1;
	}
	const double seconds = scenes.value("seconds", 5.0);
	const json &keys = scenes.at("keys");
	lab::sound::Mixer mixer;
	mixer.set_volume(scenes.value("volume", 1.0), false);
	const int per_frame = rate / 60;
	const int frames = static_cast<int>(seconds * 60.0);
	std::vector<float> all;
	std::vector<float> chunk(2 * static_cast<size_t>(per_frame));
	for (int f = 0; f < frames; ++f) {
		const double t = f / 60.0;
		lab::sound::Scene scene;
		for (size_t k = 0; k + 1 < keys.size() || (k + 1 == keys.size() && keys.size() == 1); ++k) {
			const double t0 = keys[k].value("t", 0.0), t1 = k + 1 < keys.size() ? keys[k + 1].value("t", seconds) : seconds;
			if (t < t0 || t >= t1) {
				continue;
			}
			const double u = t1 > t0 ? (t - t0) / (t1 - t0) : 0.0;
			for (const json &a : keys[k].value("sources", json::array())) {
				const lab::sound::Source from = source_of(a);
				lab::sound::Source to = from;
				if (k + 1 < keys.size()) {
					for (const json &b : keys[k + 1].value("sources", json::array())) {
						if (b.value("id", "vessel") == from.id) {
							to = source_of(b);
						}
					}
				}
				scene.sources.push_back(between(from, to, u));
			}
		}
		// (Stage 745) the blows on glass in this frame: {"t", "id", "pa", "contact_s", "weight": [4]}
		for (const json &k : scenes.value("strikes", json::array())) {
			const double at = k.value("t", 0.0);
			if (at >= t && at < t + 1.0 / 60.0) {
				lab::sound::Strike s;
				s.id = k.value("id", "vessel");
				s.pa_s = k.value("pa_s", 0.0);
				s.contact_s = k.value("contact_s", 5e-4);
				s.knock_pa = k.value("knock_pa", 0.0); // (Stage 980)
				s.knock_s = k.value("knock_s", 0.0);
				for (size_t i = 0; i < s.weight.size() && i < k.value("weight", json::array()).size(); ++i) {
					s.weight[i] = k.at("weight")[i].get<double>();
				}
				scene.strikes.push_back(s);
			}
		}
		// (Stage 769) a burner's pops in this frame: {"t", "id", "pa", "noise_s"}
		for (const json &k : scenes.value("pops", json::array())) {
			const double at = k.value("t", 0.0);
			if (at >= t && at < t + 1.0 / 60.0) {
				scene.pops.push_back(lab::sound::Pop{ k.value("id", "burner"), k.value("pa", 0.0), k.value("noise_s", 0.0) });
			}
		}
		// (Stage 959) a vessel's gas let out in this frame: {"t", "id", "pa", "seconds"}
		for (const json &k : scenes.value("releases", json::array())) {
			const double at = k.value("t", 0.0);
			if (at >= t && at < t + 1.0 / 60.0) {
				scene.releases.push_back(lab::sound::Release{ k.value("id", "vessel"), k.value("pa", 0.0), k.value("seconds", 0.0) });
			}
		}
		// (Stage 1796) the drops landing in this frame: {"t", "id", "radius_m", "m_s"}
		for (const json &k : scenes.value("drops", json::array())) {
			const double at = k.value("t", 0.0);
			if (at >= t && at < t + 1.0 / 60.0) {
				scene.drops.push_back(lab::sound::Drop{ k.value("id", "vessel"), k.value("radius_m", 0.0), k.value("m_s", 0.0), at - t });
			}
		}
		// (Stage 1359) the clock's speed in this frame: the last "speeds" key at or before it
		double speed = 1.0;
		for (const json &k : scenes.value("speeds", json::array())) {
			if (k.value("t", 0.0) <= t) {
				speed = k.value("x", 1.0);
			}
		}
		for (lab::sound::Source &s : scene.sources) {
			s.events_x = std::min(speed, lab::sound::data().events_speed_most);
		}
		mixer.set_scene(scene);
		mixer.set_speed(speed);
		// (Stage 948) "ears": {"from": [x, y], "to": [x, y]}: the cursor drawn straight across the scenes, the ears a head
		// apart about it, ears_m in front of the bench (m)
		if (scenes.contains("ears")) {
			const json &e = scenes.at("ears");
			const double u = seconds > 0.0 ? t / seconds : 0.0;
			const double x = e.at("from")[0].get<double>() * (1.0 - u) + e.at("to")[0].get<double>() * u;
			const double y = e.at("from")[1].get<double>() * (1.0 - u) + e.at("to")[1].get<double>() * u;
			const lab::sound::Data &d = lab::sound::data();
			const double z = e.value("ears_m", d.ears_m);
			lab::sound::Ears ears;
			ears.on = true;
			ears.left = { x - 0.5 * d.head_m, y, z };
			ears.right = { x + 0.5 * d.head_m, y, z };
			mixer.set_ears(ears);
		}
		mixer.render(chunk.data(), per_frame, rate);
		all.insert(all.end(), chunk.begin(), chunk.end());
	}
	std::ofstream out(paths[1], std::ios::binary);
	const uint32_t bytes = static_cast<uint32_t>(all.size() * 2);
	out.write("RIFF", 4);
	put(out, 36 + bytes, 4);
	out.write("WAVEfmt ", 8);
	put(out, 16, 4);
	put(out, 1, 2); // PCM
	put(out, 2, 2);
	put(out, static_cast<uint32_t>(rate), 4);
	put(out, static_cast<uint32_t>(rate) * 4, 4);
	put(out, 4, 2);
	put(out, 16, 2);
	out.write("data", 4);
	put(out, bytes, 4);
	for (const float v : all) {
		put(out, static_cast<uint32_t>(static_cast<int16_t>(std::clamp(v, -1.0f, 1.0f) * 32767.0f)) & 0xffff, 2);
	}
	std::printf("%s: %.1f s at %d Hz, %llu bubbles, %llu collapses\n", paths[1].c_str(), seconds, rate,
	            static_cast<unsigned long long>(mixer.rings_made()), static_cast<unsigned long long>(mixer.collapses_made()));
	return out ? 0 : 1;
}
