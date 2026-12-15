// chem_tool estimate (GAME_SPEC §4.1 "Estimators"; Stage 519): the general laws' estimators on the data's own rows.
//
//   estimate [--data DIR]                        each method's hold-out: every measured or calibrated value it can
//                                                estimate, kept from it in turn; then what the methods come to together
//                                                (a salt's solubility)
//   estimate ID... [--data DIR]                  a species' values, each method's estimates beside them
//   estimate --missing [--data DIR]              what the tables lack and a method gives, with its expected error
//   estimate --check FILE [--data DIR]           each method no worse than its record, on the rows the record holds
//   estimate --record FILE [--approved] [--data DIR]   the record written; a method gone worse only where approved
//
// 1 where a method is worse than its record.
#include "chemdata/estimate.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

using chemdata::Estimators;
using chemdata::Kept;
using chemdata::Method;
using chemdata::Quantity;
using chemdata::Score;
using nlohmann::ordered_json;

constexpr double MARGIN = 1.1; // how much worse than its record a method may be: a learned one moves as rows are added

std::string short_number(double v) {
	char text[32];
	std::snprintf(text, sizeof text, "%.4g", v);
	return text;
}
double kept_digits(double v) {
	char text[32];
	std::snprintf(text, sizeof text, "%.5g", v);
	return std::strtod(text, nullptr);
}

void print_scores(const Estimators &e) {
	std::printf("%-23s %-22s %-9s %4s | %9s %9s %6s | %9s %9s %6s  worst\n", "method", "of", "unit", "rows", "typical", "rms", "share", "typical", "rms", "share");
	std::printf("%-62s | %-26s | %s\n", "", "its value alone kept", "its whole row kept");
	for (const Method &m : e.methods()) {
		const Score &s = e.score(m);
		const auto worst = std::max_element(s.rows.begin(), s.rows.end(), [](const chemdata::HeldOut &a, const chemdata::HeldOut &b) {
			return std::abs(a.alone - a.held) < std::abs(b.alone - b.held);
		});
		const chemdata::QuantityInfo &q = chemdata::info_of(m.quantity);
		std::printf("%-23s %-22s %-9s %4zu | %9s %9s %5.1f%% | %9s %9s %5.1f%%  %s\n", m.id.c_str(), q.id, q.unit, s.rows.size(),
				short_number(s.typical).c_str(), short_number(s.rms).c_str(), s.typical_share * 100.0, short_number(s.cold_typical).c_str(),
				short_number(s.cold_rms).c_str(), s.cold_typical_share * 100.0,
				worst == s.rows.end() ? "" : (e.set().species[static_cast<size_t>(worst->species)].id + " " + short_number(worst->alone - worst->held)).c_str());
	}
}

// A salt made on demand: its enthalpy and its entropy both estimated with its whole row kept, and so its solubility
// product's error, in powers of ten at 25 C (its ions' rows are the table's).
void print_solubility(const Estimators &e) {
	constexpr double RT_LN10 = 8.314462618 * 298.15 * 2.302585092994046; // J/mol
	std::vector<double> dry, wet;
	std::printf("\na salt's solubility product, all of its own row kept: powers of ten off\n");
	for (size_t s = 0; s < e.set().species.size(); ++s) {
		const int species = static_cast<int>(s);
		const auto h = e.known(Quantity::SolidEnthalpy, species), entropy = e.known(Quantity::SolidEntropy, species);
		if (!h || !entropy || !e.constitution(species)) {
			continue;
		}
		const auto eh = e.best(Quantity::SolidEnthalpy, species, Kept::Row), es = e.best(Quantity::SolidEntropy, species, Kept::Row);
		if (!eh || !es) {
			continue;
		}
		const double off = ((eh->value - *h) * 1e3 - 298.15 * (es->value - *entropy)) / RT_LN10;
		(e.parent(species) >= 0 ? wet : dry).push_back(std::abs(off));
		std::printf("  %-30s %+6.1f\n", e.set().species[s].id.c_str(), off);
	}
	const auto say = [](const char *what, std::vector<double> v) {
		std::sort(v.begin(), v.end());
		double sum = 0.0;
		for (const double x : v) {
			sum += x * x;
		}
		if (!v.empty()) {
			std::printf("  %s: %zu, the middle one %.1f, root mean square %.1f, the worst %.1f\n", what, v.size(), v[v.size() / 2], std::sqrt(sum / static_cast<double>(v.size())), v.back());
		}
	};
	say("with no dry salt in the table", dry);
	say("a hydrate of a salt in it", wet);
}

int species_named(const Estimators &e, const std::string &id) {
	for (size_t s = 0; s < e.set().species.size(); ++s) {
		if (e.set().species[s].id == id) {
			return static_cast<int>(s);
		}
	}
	return -1;
}

bool print_species(const Estimators &e, const std::string &id) {
	const int species = species_named(e, id);
	if (species < 0) {
		std::fprintf(stderr, "chem_tool estimate: no species of the tables is %s\n", id.c_str());
		return false;
	}
	std::printf("%s, %s\n", id.c_str(), e.set().species[static_cast<size_t>(species)].formula.c_str());
	if (const auto &c = e.constitution(species)) {
		std::printf("  made of");
		for (const auto &[ion, n] : c->ions) {
			std::printf(" %d %s", n, e.set().ions[static_cast<size_t>(ion)].name.c_str());
		}
		std::printf(c->waters > 0 ? ", %d H2O\n" : "\n", c->waters);
	}
	for (const chemdata::QuantityInfo &q : chemdata::quantities()) {
		const auto given = e.given(q.quantity, species), known = e.known(q.quantity, species);
		bool said = false;
		for (const Method &m : e.methods()) {
			const auto alone = m.quantity == q.quantity ? e.by(m, species) : std::nullopt;
			if (!alone) {
				continue;
			}
			if (!said) {
				std::printf("  %-22s %-10s %s\n", q.id, given ? short_number(*given).c_str() : "none", given ? (known ? "measured or calibrated" : "itself an estimate or a choice") : "");
				said = true;
			}
			std::printf("    %-22s %-10s +- %s %s; on its formula alone %s\n", m.id.c_str(), short_number(*alone).c_str(), short_number(e.score(m).rms).c_str(), q.unit,
					short_number(e.by(m, species, Kept::Row).value_or(*alone)).c_str());
		}
	}
	return true;
}

// a hold-out's errors over the rows a record holds
Score over(const Estimators &e, const Method &m, const std::set<std::string> &rows) {
	Score s;
	for (const chemdata::HeldOut &r : e.score(m).rows) {
		if (rows.contains(e.set().species[static_cast<size_t>(r.species)].id)) {
			s.rows.push_back(r);
		}
	}
	chemdata::summarize(s);
	return s;
}

// each recorded method against the record; what is worse, or gone, or not in it yet
int check(const Estimators &e, const ordered_json &record, std::vector<std::string> &worse, std::vector<std::string> &news) {
	for (const auto &[id, r] : record.at("methods").items()) {
		const Method *m = e.method(id);
		if (m == nullptr) {
			worse.push_back(id + ": no such method now");
			continue;
		}
		const std::vector<std::string> list = r.at("rows").get<std::vector<std::string>>();
		const std::set<std::string> rows(list.begin(), list.end());
		const Score now = over(e, *m, rows);
		if (now.rows.size() < rows.size()) {
			news.push_back(id + ": " + std::to_string(rows.size() - now.rows.size()) + " of its rows are not scored now");
		}
		if (e.score(*m).rows.size() > now.rows.size()) {
			news.push_back(id + ": " + std::to_string(e.score(*m).rows.size() - now.rows.size()) + " rows more than its record's");
		}
		const auto held = [&](const char *key, double v) {
			const double was = r.at(key).get<double>();
			if (v > was * MARGIN) {
				worse.push_back(id + ": " + key + " " + short_number(v) + " " + chemdata::info_of(m->quantity).unit + ", its record " + short_number(was));
			}
		};
		held("rms", now.rms);
		held("cold_rms", now.cold_rms);
	}
	for (const Method &m : e.methods()) {
		if (!record.at("methods").contains(m.id)) {
			news.push_back(m.id + ": not in the record yet");
		}
	}
	return worse.empty() ? 0 : 1;
}

ordered_json record_of(const Estimators &e) {
	ordered_json out;
	out["format"] = "chem-estimates/1";
	out["note"] = "Each estimator's hold-out on the data's own rows (GAME_SPEC §4.1 \"Estimators\", Stage 519; chem_tool estimate): its middle and root mean square errors with the value kept from it, and (cold) with the species' whole row kept. ctest estimates_holdout holds each root mean square to a tenth over its record on these rows; make estimates-record writes it.";
	for (const Method &m : e.methods()) {
		const Score &s = e.score(m);
		ordered_json row;
		row["unit"] = chemdata::info_of(m.quantity).unit;
		row["typical"] = kept_digits(s.typical);
		row["rms"] = kept_digits(s.rms);
		row["typical_share"] = kept_digits(s.typical_share);
		row["cold_typical"] = kept_digits(s.cold_typical);
		row["cold_rms"] = kept_digits(s.cold_rms);
		row["rows"] = ordered_json::array();
		for (const chemdata::HeldOut &r : s.rows) {
			row["rows"].push_back(e.set().species[static_cast<size_t>(r.species)].id);
		}
		out["methods"][m.id] = std::move(row);
	}
	return out;
}

} // namespace

int estimate(int argc, char **argv) {
	std::string data = "data", check_file, record_file;
	bool missing = false, approved = false;
	std::vector<std::string> ids;
	for (int i = 0; i < argc; ++i) {
		const std::string a = argv[i];
		if ((a == "--data" || a == "--check" || a == "--record") && i + 1 < argc) {
			(a == "--data" ? data : a == "--check" ? check_file : record_file) = argv[++i];
		} else if (a == "--missing") {
			missing = true;
		} else if (a == "--approved") {
			approved = true;
		} else if (a[0] == '-') {
			std::fprintf(stderr, "usage: chem_tool estimate [ID...] [--missing] [--check FILE | --record FILE [--approved]] [--data DIR]\n");
			return 2;
		} else {
			ids.push_back(a);
		}
	}
	const chemdata::Files files = chemdata::directory(data);
	std::string why, text;
	const auto set = chemdata::load_tables(files, why);
	const auto sources = set && files.read("sources.json", text) ? chemdata::read_sources(text, chemdata::OFFICIAL, why) : nullptr;
	const auto made = sources ? Estimators::make(files, set, sources, why) : nullptr;
	if (!made) {
		std::fprintf(stderr, "chem_tool estimate: %s\n", why.empty() ? "sources.json cannot be read" : why.c_str());
		return 2;
	}
	const Estimators &e = *made;
	if (!ids.empty()) {
		bool all = true;
		for (const std::string &id : ids) {
			all = print_species(e, id) && all;
		}
		return all ? 0 : 1;
	}
	if (missing) {
		const auto list = e.missing();
		for (const auto &[species, quantity] : list) {
			const auto b = e.best(quantity, species);
			std::printf("%-30s %-22s %s +- %s %s (%s)\n", e.set().species[static_cast<size_t>(species)].id.c_str(), chemdata::info_of(quantity).id, short_number(b->value).c_str(),
					short_number(b->error).c_str(), chemdata::info_of(quantity).unit, b->by->id.c_str());
		}
		std::printf("%zu values the tables lack and a method gives; none is read in play\n", list.size());
		return 0;
	}
	if (check_file.empty() && record_file.empty()) {
		print_scores(e);
		print_solubility(e);
		return 0;
	}
	const std::string &file = check_file.empty() ? record_file : check_file;
	std::vector<std::string> worse, news;
	int failed = 0;
	if (std::ifstream in(file, std::ios::binary); in) {
		std::ostringstream all;
		all << in.rdbuf();
		const ordered_json record = ordered_json::parse(all.str(), nullptr, false);
		if (record.is_discarded() || record.value("format", "") != "chem-estimates/1") {
			std::fprintf(stderr, "chem_tool estimate: %s is not a chem-estimates/1 record\n", file.c_str());
			return 2;
		}
		failed = check(e, record, worse, news);
	} else if (!check_file.empty()) {
		std::fprintf(stderr, "chem_tool estimate: %s cannot be read\n", file.c_str());
		return 2;
	}
	for (const std::string &line : news) {
		std::printf("  %s\n", line.c_str());
	}
	for (const std::string &line : worse) {
		std::fprintf(stderr, "worse: %s\n", line.c_str());
	}
	if (!check_file.empty()) {
		std::printf("%s\n", failed != 0 ? "a method is worse than its record (make estimates-record APPROVED=1 where the user approves it)" : "every method as good as its record");
		return failed;
	}
	if (failed != 0 && !approved) {
		std::fprintf(stderr, "not written: a method is worse than its record (--approved writes it)\n");
		return 1;
	}
	std::ofstream out(file, std::ios::binary);
	out << record_of(e).dump(1, '\t') << "\n";
	return out ? 0 : 2;
}
