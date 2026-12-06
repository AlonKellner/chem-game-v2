#include "lab/limits.hpp"

#include <algorithm>

#include "lab/sha256.hpp"

// Limits a file declares (GAME_SPEC §13.10, Stage 214)
namespace lab {

using json = nlohmann::json;

namespace {

bool word(const json &j, const char *key, const char *off, const char *on, bool &out, std::string &why) {
	if (!j.contains(key)) {
		return true;
	}
	const json &v = j.at(key);
	if (!v.is_string() || (v.get<std::string>() != off && v.get<std::string>() != on)) {
		why = std::string("a file's limits: \"") + key + "\" is \"" + off + "\" or \"" + on + "\"";
		return false;
	}
	out = v.get<std::string>() == on;
	return true;
}

bool flag(const json &j, const char *key, bool &out, std::string &why) {
	if (!j.contains(key)) {
		return true;
	}
	if (!j.at(key).is_boolean()) {
		why = std::string("a file's limits: \"") + key + "\" is true or false";
		return false;
	}
	out = j.at(key).get<bool>();
	return true;
}

bool name(const json &j, const char *key, std::string &out, std::string &why) {
	if (!j.contains(key)) {
		return true;
	}
	if (!j.at(key).is_string()) {
		why = std::string("a file's limits: \"") + key + "\" is a string";
		return false;
	}
	out = j.at(key).get<std::string>();
	return true;
}

} // namespace

bool limits_from(const json &j, Limits &out, std::string &why) {
	Limits l;
	if (!j.is_object()) {
		why = "a file's limits are an object";
		return false;
	}
	bool report_never = false;
	if (!flag(j, "debug", l.debug, why) || !word(j, "readings", "truth", "instruments", l.instruments, why) ||
			!flag(j, "card_values", l.card_values, why) || !word(j, "sensing", "truth", "instruments", l.sensing, why) ||
			!word(j, "report_truth", "after_check", "never", report_never, why) || !name(j, "course", l.course, why) ||
			!name(j, "assignment", l.assignment, why) || !name(j, "student", l.student, why) || !name(j, "group", l.group, why)) {
		return false;
	}
	if (j.contains("seed")) { // (Stage 214; Stage 229: per_group)
		const json &v = j.at("seed");
		const std::string seed = v.is_string() ? v.get<std::string>() : std::string();
		if (seed != "shared" && seed != "per_student" && seed != "per_group") {
			why = "a file's limits: \"seed\" is \"shared\", \"per_student\" or \"per_group\"";
			return false;
		}
		l.per_student = seed == "per_student";
		l.per_group = seed == "per_group";
	}
	l.report_truth = !report_never;
	if (j.contains("instruments")) {
		const json &w = j.at("instruments");
		if (!w.is_object()) {
			why = "a file's limits: \"instruments\" is an object, a quantity's name and false";
			return false;
		}
		for (const auto &[what, on] : w.items()) {
			if (!on.is_boolean()) {
				why = "a file's limits: \"instruments\"." + what + " is true or false";
				return false;
			}
			if (!on.get<bool>()) {
				l.withheld.insert(what);
			}
		}
	}
	if (j.contains("speed_most")) {
		const json &s = j.at("speed_most");
		if (!s.is_number() || !(s.get<double>() >= 1e-6 && s.get<double>() <= 1e6)) {
			why = "a file's limits: \"speed_most\" is a number from 1e-6 to 1e6";
			return false;
		}
		l.speed_most = s.get<double>();
	}
	if (j.contains("supplies")) {
		const json &s = j.at("supplies");
		if (!s.is_array()) {
			why = "a file's limits: \"supplies\" is a list of supplies' ids";
			return false;
		}
		std::vector<std::string> ids;
		for (const json &id : s) {
			if (!id.is_string()) {
				why = "a file's limits: \"supplies\" is a list of supplies' ids";
				return false;
			}
			ids.push_back(id.get<std::string>());
		}
		l.supplies = std::move(ids);
	}
	out = std::move(l);
	return true;
}

json limits_json(const Limits &l) {
	json j = json::object();
	if (!l.debug) {
		j["debug"] = false;
	}
	if (l.instruments) {
		j["readings"] = "instruments";
	}
	if (!l.withheld.empty()) {
		json w = json::object();
		for (const std::string &what : l.withheld) {
			w[what] = false;
		}
		j["instruments"] = w;
	}
	if (!l.card_values) {
		j["card_values"] = false;
	}
	if (l.sensing) {
		j["sensing"] = "instruments";
	}
	if (!l.report_truth) {
		j["report_truth"] = "never";
	}
	if (l.speed_most != Limits{}.speed_most) {
		j["speed_most"] = l.speed_most;
	}
	if (l.supplies) {
		j["supplies"] = *l.supplies;
	}
	if (l.per_student) {
		j["seed"] = "per_student";
	} else if (l.per_group) {
		j["seed"] = "per_group";
	}
	if (!l.course.empty()) {
		j["course"] = l.course;
	}
	if (!l.assignment.empty()) {
		j["assignment"] = l.assignment;
	}
	if (!l.student.empty()) {
		j["student"] = l.student;
	}
	if (!l.group.empty()) {
		j["group"] = l.group;
	}
	return j;
}

Limits strictest(const Limits &a, const Limits &b) {
	Limits l;
	l.debug = a.debug && b.debug;
	l.instruments = a.instruments || b.instruments;
	l.withheld = a.withheld;
	l.withheld.insert(b.withheld.begin(), b.withheld.end());
	l.card_values = a.card_values && b.card_values;
	l.sensing = a.sensing || b.sensing;
	l.report_truth = a.report_truth && b.report_truth;
	l.speed_most = std::min(a.speed_most, b.speed_most);
	if (a.supplies && b.supplies) {
		std::vector<std::string> both;
		for (const std::string &id : *a.supplies) {
			if (std::find(b.supplies->begin(), b.supplies->end(), id) != b.supplies->end()) {
				both.push_back(id);
			}
		}
		l.supplies = std::move(both);
	} else {
		l.supplies = a.supplies ? a.supplies : b.supplies;
	}
	l.per_student = a.per_student || b.per_student;
	l.per_group = !l.per_student && (a.per_group || b.per_group); // (Stage 229: a seed of one's own the stricter)
	l.course = a.course.empty() ? b.course : a.course;
	l.assignment = a.assignment.empty() ? b.assignment : a.assignment;
	l.student = a.student.empty() ? b.student : a.student;
	l.group = a.group.empty() ? b.group : a.group;
	return l;
}

bool limits_of(const json &file, Limits &out, std::string &why) {
	out = Limits{};
	return !file.is_object() || !file.contains("limits") || limits_from(file.at("limits"), out, why);
}

std::string bench_limited(std::string_view bench_json, const Limits &more, std::string &why) {
	if (more.none()) {
		return std::string(bench_json);
	}
	json bench = json::parse(bench_json, nullptr, false);
	Limits own;
	if (bench.is_discarded() || !limits_of(bench, own, why)) {
		why = why.empty() ? "the bench is not JSON" : why;
		return {};
	}
	const Limits joined = strictest(more, own);
	if (joined == own) {
		return std::string(bench_json);
	}
	bench["limits"] = limits_json(joined);
	return bench.dump();
}

std::string entry_bench(const json &entry, const std::string &bench_json, const std::string &tutorial_json, std::string &why) {
	Limits more, of_tutorial, own;
	if (!limits_of(entry, more, why) || (!tutorial_json.empty() && !limits_of(json::parse(tutorial_json, nullptr, false), of_tutorial, why)) ||
			!limits_of(json::parse(bench_json, nullptr, false), own, why)) {
		return {};
	}
	more = strictest(more, of_tutorial);
	const Limits joined = strictest(more, own);
	if ((joined.per_student || joined.per_group) && joined.assignment.empty() && entry.is_object() && entry.contains("id") && entry.at("id").is_string()) {
		more.assignment = entry.at("id").get<std::string>();
	}
	return bench_limited(bench_json, more, why);
}

bool asks_student(const Limits &l) {
	return (l.per_student || l.per_group) && l.student.empty();
}

bool asks_group(const Limits &l) {
	return l.per_group && l.group.empty();
}

std::string bench_as(const std::string &bench_json, const std::string &student, const std::string &group) {
	if (student.empty() && group.empty()) {
		return bench_json;
	}
	std::string why;
	Limits own;
	const json doc = json::parse(bench_json, nullptr, false);
	if (doc.is_discarded() || !limits_of(doc, own, why) || (!asks_student(own) && !asks_group(own))) {
		return bench_json;
	}
	Limits only;
	only.student = asks_student(own) ? student : std::string();
	only.group = asks_group(own) ? group : std::string();
	const std::string text = bench_limited(bench_json, only, why);
	return text.empty() ? bench_json : text;
}

namespace {

uint64_t seed_of(const std::string &tag, const std::string &course, const std::string &assignment, const std::string &who) {
	Sha256 h;
	const char zero = 0;
	for (const std::string *s : { &tag, &course, &assignment, &who }) {
		h.update(s->data(), s->size());
		h.update(&zero, 1);
	}
	const std::string hex = h.hex();
	uint64_t seed = 0;
	for (int b = 0; b < 8; ++b) {
		const uint64_t byte = std::stoull(hex.substr(static_cast<size_t>(2 * b), 2), nullptr, 16);
		seed |= byte << (8 * b);
	}
	return seed;
}

} // namespace

uint64_t student_seed(const std::string &course, const std::string &assignment, const std::string &student) {
	return seed_of("chem-student-seed/1", course, assignment, student);
}

uint64_t group_seed(const std::string &course, const std::string &assignment, const std::string &group) {
	return seed_of("chem-group-seed/1", course, assignment, group);
}

} // namespace lab
