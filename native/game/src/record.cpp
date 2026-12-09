// A session's record of what was measured (lab/record.hpp).
#include "lab/record.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <sstream>

namespace lab {

using json = nlohmann::json;

ConvergeReadings record_readings(const LabView &view) {
	ConvergeReadings out = converge_readings(view);
	int warnings = 0, dangers = 0;
	for (const Notice &n : view.notices) {
		if (n.level != Notice::Warning && n.level != Notice::Danger) {
			continue;
		}
		const int place = n.level == Notice::Warning ? ++warnings : ++dangers;
		out[std::string(level_name(n.level)) + " " + std::to_string(place) + " s"] = ConvergeReading{ static_cast<double>(n.ticks) / TICKS_PER_SECOND, RECORD_NOTICE_SECONDS };
	}
	return out;
}

std::string record_readings_json(const ConvergeReadings &readings) {
	json out = json::object();
	for (const auto &[name, r] : readings) {
		out[name] = r.relative ? json::array({ r.value, r.resolution, true }) : json::array({ r.value, r.resolution });
	}
	return out.dump();
}

std::string record_line(int index, std::string_view what, std::string_view readings_json) {
	json line;
	line["i"] = index;
	line["do"] = std::string(what);
	line["readings"] = json::parse(readings_json, nullptr, false);
	return line.dump();
}

namespace {

struct Line {
	std::string what;
	ConvergeReadings readings;
};

bool lines_of(std::string_view text, std::vector<Line> &out, std::string &why) {
	std::istringstream in{ std::string(text) };
	std::string row;
	while (std::getline(in, row)) {
		if (row.empty()) {
			continue;
		}
		const json j = json::parse(row, nullptr, false);
		if (!j.is_object() || !j.contains("readings") || !j.at("readings").is_object()) {
			why = "line " + std::to_string(out.size() + 1) + " is no record's";
			return false;
		}
		Line line;
		line.what = j.value("do", "");
		for (const auto &[name, r] : j.at("readings").items()) {
			if (!r.is_array() || r.size() < 2 || !r[0].is_number() || !r[1].is_number()) {
				why = "line " + std::to_string(out.size() + 1) + ": \"" + name + "\" is no reading";
				return false;
			}
			line.readings[name] = ConvergeReading{ r[0].get<double>(), r[1].get<double>(), r.size() > 2 && r[2].is_boolean() && r[2].get<bool>() };
		}
		out.push_back(std::move(line));
	}
	return true;
}

// a difference in the recorded reading's resolutions (a relative one's, a share of the larger of the two values)
double resolutions_between(const ConvergeReading &scale, double recorded, double now) {
	const double res = scale.relative ? std::max(std::max(std::fabs(recorded), std::fabs(now)) * scale.resolution, 1e-9) : scale.resolution;
	return res > 0.0 ? std::fabs(now - recorded) / res : (now == recorded ? 0.0 : INFINITY);
}

} // namespace

RecordDifference record_compare(std::string_view recorded, std::string_view now) {
	RecordDifference out;
	std::vector<Line> a, b;
	if (!lines_of(recorded, a, out.why)) {
		out.comparable = false;
		out.why = "the record: " + out.why;
		return out;
	}
	if (!lines_of(now, b, out.why)) {
		out.comparable = false;
		out.why = "the run: " + out.why;
		return out;
	}
	if (a.size() != b.size()) {
		out.comparable = false;
		out.why = "the record has " + std::to_string(a.size()) + " commands, the run " + std::to_string(b.size());
		return out;
	}
	for (size_t k = 0; k < a.size(); ++k) {
		if (a[k].what != b[k].what) {
			out.comparable = false;
			out.why = "command " + std::to_string(k) + " is \"" + b[k].what + "\", the record's \"" + a[k].what + "\"";
			return out;
		}
		const auto moved = [&](const std::string &name, const ConvergeReading &scale, double was, double is) {
			if (was == is) {
				return;
			}
			RecordMoved m;
			m.command = static_cast<int>(k);
			m.what = a[k].what;
			m.name = name;
			m.recorded = was;
			m.now = is;
			m.resolutions = resolutions_between(scale, was, is);
			out.worst = std::max(out.worst, m.resolutions);
			out.beyond += m.resolutions > 1.0 ? 1 : 0;
			out.moved.push_back(std::move(m));
		};
		for (const auto &[name, r] : a[k].readings) {
			const auto it = b[k].readings.find(name);
			moved(name, r, r.value, it != b[k].readings.end() ? it->second.value : 0.0);
		}
		for (const auto &[name, r] : b[k].readings) {
			if (a[k].readings.find(name) == a[k].readings.end()) {
				moved(name, r, 0.0, r.value); // (only the run has it: nought in the record)
			}
		}
	}
	std::stable_sort(out.moved.begin(), out.moved.end(), [](const RecordMoved &x, const RecordMoved &y) { return x.resolutions > y.resolutions; });
	return out;
}

std::string record_table(const RecordDifference &d, size_t most) {
	most = SIZE_MAX; // SCRATCH: every moved reading
	if (!d.comparable) {
		return "not to be compared: " + d.why + "\n";
	}
	std::string out;
	char row[320];
	std::snprintf(row, sizeof row, "  %-4s %-12s %-40s %16s %16s %12s\n", "cmd", "do", "reading", "recorded", "now", "resolutions");
	out += row;
	for (size_t k = 0; k < d.moved.size() && k < most; ++k) {
		const RecordMoved &m = d.moved[k];
		std::snprintf(row, sizeof row, "  %-4d %-12.12s %-60.60s %16.9g %16.9g %12.4g\n", m.command, m.what.c_str(), m.name.c_str(), m.recorded, m.now, m.resolutions);
		out += row;
	}
	if (d.moved.size() > most) {
		std::snprintf(row, sizeof row, "  (and %zu more, each smaller)\n", d.moved.size() - most);
		out += row;
	}
	return out;
}

} // namespace lab
