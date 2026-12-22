// Convergence (Stage 116): a session played at steps of a given length, and what instruments read after each command.
#include "lab/converge.hpp"

#include <nlohmann/json.hpp>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>

namespace lab {

using json = nlohmann::json;

ConvergeReadings converge_readings(const LabView &v) {
	ConvergeReadings out;
	for (const ItemView &i : v.items) {
		if (i.kind != "vessel" || i.place == "retired" || i.place == "supplies" || i.place == "trash") {
			continue;
		}
		out[i.id + " celsius"] = ConvergeReading{ i.celsius, 0.1 };
		if (i.ph) {
			out[i.id + " pH"] = ConvergeReading{ *i.ph, 0.01 };
		}
		if (i.us_cm) {
			out[i.id + " uS/cm"] = ConvergeReading{ *i.us_cm, 0.005, true };
		}
		out[i.id + " kPa"] = ConvergeReading{ i.pressure_kpa, 0.1 };
		std::map<std::string, double> grams;
		for (const SubstanceView &s : i.contents) {
			if (!s.wall) {
				grams[s.species + " " + s.phase] += s.g;
			}
		}
		for (const auto &[k, g] : grams) {
			out[i.id + " " + k + " g"] = ConvergeReading{ g, 0.01 };
		}
	}
	return out;
}

double converge_apart(const ConvergeReadings &reference, const ConvergeReadings &read, std::string *where) {
	double worst = 0.0;
	const auto mass = [](const std::string &name) { return name.size() > 2 && name.compare(name.size() - 2, 2, " g") == 0; };
	const auto far = [&](const std::string &name, const ConvergeReading &ref, double got) {
		const double res = ref.relative ? std::max(std::fabs(ref.value) * ref.resolution, 1e-9) : ref.resolution;
		const double d = std::fabs(got - ref.value) / res;
		if (d > worst) {
			worst = d;
			if (where != nullptr) {
				char buffer[256];
				std::snprintf(buffer, sizeof buffer, "%s %.6g for %.6g", name.c_str(), got, ref.value);
				*where = buffer;
			}
		}
	};
	for (const auto &[name, ref] : reference) {
		const auto it = read.find(name);
		if (it != read.end() || mass(name)) {
			far(name, ref, it != read.end() ? it->second.value : 0.0);
		}
	}
	for (const auto &[name, r] : read) {
		if (reference.find(name) == reference.end() && mass(name)) {
			ConvergeReading none = r;
			none.value = 0.0;
			far(name, none, r.value);
		}
	}
	return worst;
}

ConvergeRun converge_play(std::string_view bench_json, std::string_view script_json, int64_t ticks, const std::function<void(Lab &)> &setup) {
	ConvergeRun run;
	std::string why;
	std::unique_ptr<Lab> l = Lab::open(bench_json, why);
	if (!l) {
		run.failed = "the bench: " + why;
		return run;
	}
	const json script = json::parse(script_json, nullptr, false);
	if (!script.is_array()) {
		run.failed = "the script is no array of commands";
		return run;
	}
	l->set_checking(false);
	if (setup) {
		setup(*l);
	}
	const auto start = std::chrono::steady_clock::now();
	for (const json &c : script) {
		bool ok = true;
		if (c.value("do", "") == "wait" && ticks <= 0) {
			// (Stage 117) the lab's own guided steps
			ok = l->run(static_cast<int64_t>(std::llround(c.value("seconds", 0.0) * TICKS_PER_SECOND)), why);
		} else if (c.value("do", "") == "wait") {
			const auto total = static_cast<int64_t>(std::llround(c.value("seconds", 0.0) * TICKS_PER_SECOND));
			l->set_step_ticks(ticks);
			ok = l->advance(total / ticks, why);
			if (ok && total % ticks != 0) {
				l->set_step_ticks(total % ticks);
				ok = l->advance(1, why);
			}
			l->set_step_ticks(ticks);
		} else {
			json bare = c;
			bare.erase("note");
			l->set_step_ticks(STEP_TICKS);
			ok = l->command(bare.dump(), why);
		}
		if (!ok) {
			run.failed = c.dump() + ": " + why;
			break;
		}
		const LabView seen = l->view();
		ConvergeReadings now = converge_readings(seen);
		for (const ItemView &i : seen.items) {
			if (i.absorbance) { // (Stage 690) an instrument's own absorbance (a spectrophotometer's, a centrifuge's cursor): the engine's evaluation reads it
				now[i.id + " A"] = ConvergeReading{ *i.absorbance, 0.001 };
			}
		}
		run.after.push_back(std::move(now));
	}
	run.ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
	run.steps = l->step();
	return run;
}

ConvergeDifference converge_compare(const ConvergeRun &reference, const ConvergeRun &run, std::string_view script_json) {
	ConvergeDifference out;
	const json script = json::parse(script_json, nullptr, false);
	for (size_t k = 0; k < run.after.size() && k < reference.after.size(); ++k) {
		for (const auto &[key, ref] : reference.after[k]) {
			const auto it = run.after[k].find(key);
			const double got = it != run.after[k].end() ? it->second.value : 0.0;
			const double res = ref.relative ? std::max(std::fabs(ref.value) * ref.resolution, 1e-9) : ref.resolution;
			const double d = std::fabs(got - ref.value) / res;
			if (d > out.worst) {
				out.worst = d;
				char buffer[256];
				const std::string what = script.is_array() && k < script.size() ? script[k].value("do", "") : "";
				std::snprintf(buffer, sizeof buffer, "command %zu (%s): %s %.6g, not %.6g", k, what.c_str(), key.c_str(), got, ref.value);
				out.where = buffer;
			}
		}
	}
	return out;
}

} // namespace lab
