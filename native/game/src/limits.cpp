#include "lab/limits.hpp"

#include <algorithm>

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

// (Stage 1402) "secret": true, or a rule (what it covers and keeps), or a list of rules
bool secret_rule(const json &v, Limits::SecretRule &r, std::string &why) {
	if (!v.is_object()) {
		why = "a file's limits: \"secret\" is true or false, a rule of \"items\" and \"hides\", or a list of rules";
		return false;
	}
	for (const auto &[key, list] : v.items()) {
		if ((key != "items" && key != "hides") || !list.is_array()) {
			why = "a file's limits: a secret rule has \"items\" and \"hides\", each a list";
			return false;
		}
		for (const json &w : list) {
			if (!w.is_string() || (key == "hides" && Limits::secret_words().count(w.get<std::string>()) == 0)) {
				why = "a file's limits: a secret rule's " + key + " names " + w.dump() + (key == "hides" ? ": not contents, mass, volume, ph, pressure or conductivity" : ": not an item's id");
				return false;
			}
			if (key == "items") {
				r.items.push_back(w.get<std::string>());
			} else {
				r.hides.insert(w.get<std::string>());
			}
		}
	}
	return true;
}

bool secret_of(const json &j, Limits &l, std::string &why) {
	if (!j.contains("secret")) {
		return true;
	}
	const json &v = j.at("secret");
	if (v.is_boolean()) {
		l.secret = v.get<bool>();
		return true;
	}
	l.secret = true;
	for (const json &one : v.is_array() ? v : json::array({ v })) {
		Limits::SecretRule r;
		if (!secret_rule(one, r, why)) {
			return false;
		}
		l.secret_rules.push_back(std::move(r));
	}
	return true;
}

} // namespace

const std::set<std::string> &Limits::secret_words() {
	static const std::set<std::string> words{ "contents", "mass", "volume", "ph", "pressure", "conductivity" };
	return words;
}

const std::set<std::string> &Limits::secret_default() {
	// (Stage 1170, 1362; Stage 1424, q1472: its weight told, R-LESSON-2, and its room kept, so density is a road, not a reading)
	static const std::set<std::string> hidden{ "contents", "volume", "ph", "pressure", "conductivity" };
	return hidden;
}

bool limits_from(const json &j, Limits &out, std::string &why) {
	Limits l;
	if (!j.is_object()) {
		why = "a file's limits are an object";
		return false;
	}
	bool report_never = false;
	if (!flag(j, "debug", l.debug, why) || !secret_of(j, l, why) || !word(j, "readings", "truth", "instruments", l.instruments, why) ||
			!flag(j, "card_values", l.card_values, why) || !word(j, "sensing", "truth", "instruments", l.sensing, why) ||
			!word(j, "report_truth", "after_check", "never", report_never, why)) {
		return false;
	}
	// (Stage 231) "seed", "course", "assignment", "student" and "group", a save's from before, are passed over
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
	if (l.secret && l.secret_rules.empty()) {
		j["secret"] = true; // (Stage 1170)
	} else if (l.secret) {
		json rules = json::array(); // (Stage 1402)
		for (const Limits::SecretRule &r : l.secret_rules) {
			json o = json::object();
			if (!r.items.empty()) {
				o["items"] = r.items;
			}
			if (!r.hides.empty()) {
				o["hides"] = r.hides;
			}
			rules.push_back(o);
		}
		j["secret"] = rules.size() == 1 ? rules[0] : rules;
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
	return j;
}

Limits strictest(const Limits &a, const Limits &b) {
	Limits l;
	l.debug = a.debug && b.debug;
	l.instruments = a.instruments || b.instruments;
	l.secret = a.secret || b.secret; // (Stage 1170)
	// (Stage 1402) the stricter: every rule of either (a secret with no rules of its own, one of all)
	for (const Limits *one : { &a, &b }) {
		if (one->secret) {
			const std::vector<Limits::SecretRule> its = one->secret_rules.empty() ? std::vector<Limits::SecretRule>{ Limits::SecretRule{} } : one->secret_rules;
			l.secret_rules.insert(l.secret_rules.end(), its.begin(), its.end());
		}
	}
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
	return bench_limited(bench_json, strictest(more, of_tutorial), why);
}

} // namespace lab
