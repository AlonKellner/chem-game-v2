// Each experiment's time at a person's pace (Stage 229, GAME_SPEC §13.7; docs/TDD_229_GROUPS.md)
#include "lab/times.hpp"

#include "lab/names.hpp"
#include "lab/tables.hpp"

#include <algorithm>
#include <cmath>
#include <set>

#include <nlohmann/json.hpp>

namespace lab {

using json = nlohmann::json;

namespace {

size_t words(const std::string &text) {
	size_t n = 0;
	bool in = false;
	for (const char c : text) {
		const bool space = c == ' ' || c == '\n' || c == '\t';
		n += !space && !in ? 1 : 0;
		in = !space;
	}
	return n;
}

} // namespace

double reading_seconds(std::string_view tutorial_json) {
	const json t = json::parse(tutorial_json, nullptr, false);
	if (t.is_discarded() || !t.is_object()) {
		return 0.0;
	}
	size_t n = 0;
	std::set<const SubstanceName *> told; // (Stage 1254, §13.26) a lesson's names counted as the card writes them in words
	if (t.contains("steps") && t.at("steps").is_array()) {
		for (const json &s : t.at("steps")) {
			for (const char *key : { "title", "text", "why" }) {
				if (s.is_object() && s.contains(key) && s.at(key).is_string()) {
					std::string text = s.at(key).get<std::string>(), no_name;
					if (std::string kept = text; !names_written(text, builtin_table(), told, no_name)) {
						text = std::move(kept); // (one the tables have not: as it stands; the tutorial is refused for it anyway)
					}
					n += words(text);
				}
			}
		}
	}
	if (t.contains("report") && t.at("report").is_array()) {
		for (const json &r : t.at("report")) {
			if (r.is_object() && r.contains("label") && r.at("label").is_string()) {
				n += words(r.at("label").get<std::string>());
			}
		}
	}
	return static_cast<double>(n) / READING_WORDS_PER_MINUTE * 60.0;
}

int ExperimentTime::minutes() const {
	return std::max(1, static_cast<int>(std::lround((screen_s + reading_s) / 60.0)));
}

bool read_times(std::string_view text, std::map<std::string, ExperimentTime> &out, std::string &why) {
	const json j = json::parse(text, nullptr, false);
	if (j.is_discarded() || !j.is_object() || j.value("format", "") != "chem-times/1" || !j.contains("experiments") || !j.at("experiments").is_object()) {
		why = "not each experiment's time (chem-times/1)";
		return false;
	}
	out.clear();
	for (const auto &[id, t] : j.at("experiments").items()) {
		if (!t.is_object() || !t.contains("screen_s") || !t.at("screen_s").is_number() || !t.contains("reading_s") || !t.at("reading_s").is_number()) {
			why = "the time of " + id + ": its screen_s and reading_s";
			return false;
		}
		out[id] = ExperimentTime{ t.at("screen_s").get<double>(), t.at("reading_s").get<double>() };
	}
	return true;
}

std::string times_json(const std::map<std::string, ExperimentTime> &times) {
	nlohmann::ordered_json j = nlohmann::ordered_json::object();
	j["format"] = "chem-times/1";
	j["note"] = "Each experiment's time at a person's pace (Stage 229): verify's person run, the screen's seconds it passed and its cards "
				"read at 120 words a minute. Written by chem_tool verify --times (make times-record); held by verify_golden.";
	nlohmann::ordered_json all = nlohmann::ordered_json::object();
	for (const auto &[id, t] : times) {
		// (to the tenth of a second: what a person's minutes are made of, no more)
		all[id] = { { "screen_s", std::round(t.screen_s * 10.0) / 10.0 }, { "reading_s", std::round(t.reading_s * 10.0) / 10.0 }, { "minutes", t.minutes() } };
	}
	j["experiments"] = std::move(all);
	return j.dump(1, '\t') + "\n";
}

int time_compare(const ExperimentTime &kept, const ExperimentTime &now) {
	// (Stage 936) the seconds, not the minutes: Stage 679 lengthened every person run (median 11 %, manometer 12.3 to
	// 17.0 s) and the minutes alone called it "the same", so the kept file went stale unasked. Each of the screen's and
	// the reading's seconds: the same to the file's tenth of a second (0); within a tenth of what is kept (3: kept again
	// by --times); beyond it (1)
	const auto moved = [](double was, double is) {
		const double by = std::abs(is - was);
		return by < 0.05 ? 0 : by <= 0.1 * was ? 3 : 1;
	};
	const int screen = moved(kept.screen_s, now.screen_s), reading = moved(kept.reading_s, now.reading_s);
	return screen == 1 || reading == 1 ? 1 : std::max(screen, reading);
}

} // namespace lab
