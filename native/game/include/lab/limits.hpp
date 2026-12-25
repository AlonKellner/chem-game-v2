#pragma once

#include <algorithm>
#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json.hpp>

// Limits a file declares (GAME_SPEC §13.10, Stage 214; R-ED-7, R-ED-8): a level's rules, what a bench, a tutorial or a
// catalogue's entry holds while it is open. The game is unlimited by default; each limit here at its default is no
// limit. Limits shape the player's view, not the truth: the C API, saves and journals keep it. (Stage 231: a seed per
// student or per group, and the names they read, retired with the class layer.)
namespace lab {

struct Limits {
	bool debug = true; // false: no debug panel, no export from it
	bool instruments = false; // readings by instruments (§13, Readings), from any of the files
	std::set<std::string> withheld; // quantities (a Quantity's `what`) no readout shows and the notebook does not take
	bool card_values = true; // false: a tutorial's or a goal's card shows no live value
	bool sensing = false; // true: monitors, controllers and goals read what an instrument reads
	bool report_truth = true; // false ("never"): a checked report says right or wrong, not the truth
	double speed_most = 1e6; // the clock no faster than this
	std::optional<std::vector<std::string>> supplies; // the cabinet only these, by id
	// (Stage 1170, R-LESSON-2) true: a vessel tells its label and what an eye sees, not what it holds, until the bench's
	// goals are met
	bool secret = false;
	// (Stage 1402) a secret bench's own choice, from its data: rules, each the vessels it covers (none named: all) and what
	// they keep from their details: "contents" (what it holds, its spectrum, where its numbers come from), "mass" (its
	// contents' weight), "volume" (how much room its solids and liquids take), "ph", "pressure", "conductivity" (none named:
	// secret_default()). A vessel keeps what any rule covering it keeps; anything else is told. No rules: one of all.
	struct SecretRule {
		std::vector<std::string> items;
		std::set<std::string> hides;
		bool covers(const std::string &item) const { return items.empty() || std::find(items.begin(), items.end(), item) != items.end(); }
		bool operator==(const SecretRule &) const = default;
	};
	std::vector<SecretRule> secret_rules;
	static const std::set<std::string> &secret_words();
	static const std::set<std::string> &secret_default();
	// whether the vessel `item` keeps `what` from its details
	bool hides(const std::string &item, const std::string &what) const {
		if (!secret) {
			return false;
		}
		if (secret_rules.empty()) {
			return secret_default().count(what) > 0;
		}
		return std::any_of(secret_rules.begin(), secret_rules.end(), [&](const SecretRule &r) { return r.covers(item) && (r.hides.empty() ? secret_default() : r.hides).count(what) > 0; });
	}

	bool operator==(const Limits &) const = default;
	bool none() const { return *this == Limits{}; }
	// a quantity the file withholds
	bool withholds(const std::string &what) const { return withheld.count(what) > 0; }
};

// A file's `limits` (checked against its format before): false, with why, where a value is not one. (Stage 231) A save
// written before, whose limits still hold a seed per student or per group, or the names it read ("seed", "course",
// "assignment", "student", "group"), is read without them.
bool limits_from(const nlohmann::json &j, Limits &out, std::string &why);
// Written back: only the limits that are not their default
nlohmann::json limits_json(const Limits &l);
// The strictest of two (GAME_SPEC §13.10, the user's choice): a limit on in either is on; the least speed; the
// supplies' lists intersected
Limits strictest(const Limits &a, const Limits &b);

// A file's own limits (a bench's, a tutorial's, an entry's: its `limits`, none where it declares none)
bool limits_of(const nlohmann::json &file, Limits &out, std::string &why);
// A bench as it is opened under more limits (its own and `more`, the strictest):
// the text to open, the same text where `more` adds nothing; "" with why where its limits are not limits
std::string bench_limited(std::string_view bench_json, const Limits &more, std::string &why);

// A catalogue's entry's bench as the screen opens it: the entry's and its tutorial's limits joined into the bench's
// (the strictest); "" with why where a file's limits are not limits
std::string entry_bench(const nlohmann::json &entry, const std::string &bench_json, const std::string &tutorial_json, std::string &why);

} // namespace lab
