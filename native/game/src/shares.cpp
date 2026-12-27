// Each reason's share (Stage 332, GAME_SPEC §13.7 Each reason's share, §18 D34; docs/TDD_332_SHARES.md)
#include "lab/shares.hpp"

#include <algorithm>
#include <atomic>
#include <bit>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <set>
#include <thread>

#include <nlohmann/json.hpp>

#include "lab/knobs.hpp"
#include "lab/verify.hpp"
#include "lab/work.hpp"

namespace lab::shares {

using json = nlohmann::json;
using ojson = nlohmann::ordered_json;
// a set of an experiment's reasons, bit i its i-th: every knob of the catalogue fits (Stage 428: 32 bits did not)
using Mask = uint64_t;
static_assert(knobs::KNOBS <= 64, "a reasons' mask holds every knob");

namespace {

double magnitude(double x) {
	return x < 0.0 ? -x : x;
}

ojson strings(const std::vector<std::string> &v) {
	ojson a = ojson::array();
	for (const std::string &s : v) {
		a.push_back(s);
	}
	return a;
}

bool read_strings(const json &j, const char *key, std::vector<std::string> &out) {
	out.clear();
	if (!j.contains(key)) {
		return true;
	}
	if (!j.at(key).is_array()) {
		return false;
	}
	for (const json &s : j.at(key)) {
		if (!s.is_string()) {
			return false;
		}
		out.push_back(s.get<std::string>());
	}
	return true;
}

// an item of a tutorial's report measured: a number (a unit, no choices) of the real lab alone (no `ideal.`)
struct Asked {
	std::string label, unit;
	bool error = false, relative = false;
	double tolerance = 0.0;
};

bool names_ideal(const json &item, const char *key) {
	return item.contains(key) && item.at(key).is_string() && item.at(key).get<std::string>().find("ideal.") != std::string::npos;
}

std::vector<Asked> asked_of(const json &tutorial) {
	std::vector<Asked> out;
	if (!tutorial.is_object() || !tutorial.contains("report") || !tutorial.at("report").is_array()) {
		return out;
	}
	for (const json &item : tutorial.at("report")) {
		if (!item.is_object() || item.value("single", false) || item.contains("choices") || item.value("unit", std::string()).empty() || !item.contains("truth")) {
			continue;
		}
		if (names_ideal(item, "truth") || names_ideal(item, "answer")) {
			continue; // (the ideal lab's: no knob of the real lab moves it)
		}
		Asked a;
		a.label = item.value("label", std::string());
		a.unit = item.value("unit", std::string());
		a.error = item.contains("answer") && item.at("answer").is_string();
		a.relative = item.value("relative", false);
		a.tolerance = item.contains("tolerance") && item.at("tolerance").is_number() ? item.at("tolerance").get<double>() : 0.0;
		out.push_back(std::move(a));
	}
	return out;
}

// one strict run's values: an item's f (the answer less the truth, or the truth), in the items' order
struct Ran {
	bool ok = false;
	std::string why;
	std::vector<double> f, truth;
	double cpu_s = 0.0;
	double lab_s = 0.0; // of the lab's time the run took
};

} // namespace

bool read(std::string_view text, Shares &out, std::string &why) {
	const json j = json::parse(text, nullptr, false);
	if (j.is_discarded() || !j.is_object() || j.value("format", "") != "chem-shares/1" || !j.contains("experiments") || !j.at("experiments").is_object()) {
		why = "not each reason's share (chem-shares/1)";
		return false;
	}
	out.clear();
	for (const auto &[id, e] : j.at("experiments").items()) {
		Experiment x;
		const auto bad = [&](const std::string &what) {
			why = "the shares of " + id + ": " + what;
			return false;
		};
		if (!e.is_object()) {
			return bad("not an object");
		}
		x.against = e.value("against", std::string());
		x.unmeasured = e.value("unmeasured", std::string());
		x.runs = e.value("runs", 0);
		if (!read_strings(e, "reasons", x.reasons) || !read_strings(e, "subjects", x.subjects) || !read_strings(e, "untouched", x.untouched)) {
			return bad("its reasons, subjects and untouched, lists of knobs' ids");
		}
		if (e.contains("players")) {
			for (const json &p : e.at("players")) {
				Player pl;
				pl.id = p.value("id", std::string());
				if (!read_strings(p, "knobs", pl.knobs)) {
					return bad("a player's knobs");
				}
				x.players.push_back(std::move(pl));
			}
		}
		if (e.contains("items")) {
			for (const json &i : e.at("items")) {
				Item it;
				it.label = i.value("label", std::string());
				it.unit = i.value("unit", std::string());
				it.error = i.value("error", true);
				it.relative = i.value("relative", false);
				it.truth = i.value("truth", 0.0);
				it.tolerance = i.value("tolerance", 0.0);
				it.real = i.value("real", 0.0);
				it.ideal = i.value("ideal", 0.0);
				if (i.contains("shares")) {
					for (const json &s : i.at("shares")) {
						if (!s.is_number()) {
							return bad("an item's shares, numbers");
						}
						it.shares.push_back(s.get<double>());
					}
				}
				x.items.push_back(std::move(it));
			}
		}
		out[id] = std::move(x);
	}
	return true;
}

std::string to_json(const Shares &shares) {
	ojson j = ojson::object();
	j["format"] = "chem-shares/1";
	j["note"] = "Each reason's share (Stage 332, GAME_SPEC 13.7): each experiment's report items played with its reasons (the textbook preset's "
				"knobs, or its pair's) off in every combination, each reason's share its Shapley value; real = ideal + the shares (D34). "
				"Written by chem_tool shares --record (make shares-record); held by ctest shares_drift.";
	ojson all = ojson::object();
	for (const auto &[id, e] : shares) {
		ojson x = ojson::object();
		if (!e.against.empty()) { // (none where it was not played)
			x["against"] = e.against;
		}
		if (!e.unmeasured.empty()) {
			x["unmeasured"] = e.unmeasured;
		}
		x["reasons"] = strings(e.reasons);
		x["subjects"] = strings(e.subjects);
		x["untouched"] = strings(e.untouched);
		ojson players = ojson::array();
		for (const Player &p : e.players) {
			players.push_back(ojson{ { "id", p.id }, { "knobs", strings(p.knobs) } });
		}
		x["players"] = players;
		x["runs"] = e.runs;
		ojson items = ojson::array();
		for (const Item &i : e.items) {
			ojson it = ojson::object();
			it["label"] = i.label;
			it["unit"] = i.unit;
			it["error"] = i.error;
			it["relative"] = i.relative;
			it["truth"] = i.truth;
			it["tolerance"] = i.tolerance;
			it["real"] = i.real;
			it["ideal"] = i.ideal;
			ojson s = ojson::array();
			for (const double v : i.shares) {
				s.push_back(v);
			}
			it["shares"] = s;
			items.push_back(it);
		}
		x["items"] = items;
		all[id] = x;
	}
	j["experiments"] = all;
	return j.dump(1) + "\n";
}

size_t first_that_plays(size_t n, int jobs, const std::function<bool(size_t)> &plays) {
	std::atomic<size_t> next{ 0 }, first{ n };
	const auto work = [&] {
		for (size_t i = next++; i < first.load(); i = next++) {
			if (plays(i)) {
				size_t was = first.load();
				while (i < was && !first.compare_exchange_weak(was, i)) {
				}
			}
		}
	};
	std::vector<std::thread> threads;
	for (int t = 1; t < std::min(jobs, static_cast<int>(n)); ++t) {
		threads.emplace_back(work);
	}
	work();
	for (std::thread &t : threads) {
		t.join();
	}
	return first.load();
}

std::vector<double> shapley(int n, const std::vector<double> &f) {
	std::vector<double> phi(static_cast<size_t>(n), 0.0);
	if (n <= 0 || f.size() != (size_t{ 1 } << n)) {
		return phi;
	}
	// w(s) = s! (n - s - 1)! / n!, built without factorials' overflow: w(0) = 1/n, w(s + 1) = w(s) (s + 1) / (n - s - 1)
	std::vector<double> w(static_cast<size_t>(n), 0.0);
	w[0] = 1.0 / n;
	for (int s = 0; s + 1 < n; ++s) {
		w[static_cast<size_t>(s + 1)] = w[static_cast<size_t>(s)] * (s + 1) / (n - s - 1);
	}
	for (uint32_t set = 0; set < (uint32_t{ 1 } << n); ++set) {
		const int size = std::popcount(set);
		for (int i = 0; i < n; ++i) {
			if ((set & (uint32_t{ 1 } << i)) == 0) {
				phi[static_cast<size_t>(i)] += w[static_cast<size_t>(size)] * (f[set | (uint32_t{ 1 } << i)] - f[set]);
			}
		}
	}
	return phi;
}

std::string check_D34(const Experiment &e) {
	std::map<std::string, int> named;
	for (const Player &p : e.players) {
		if (p.knobs.empty()) {
			return "the player " + p.id + " has no knob";
		}
		for (const std::string &k : p.knobs) {
			++named[k];
		}
	}
	for (const std::vector<std::string> *list : { &e.subjects, &e.untouched }) {
		for (const std::string &k : *list) {
			++named[k];
		}
	}
	const std::set<std::string> reasons(e.reasons.begin(), e.reasons.end());
	for (const std::string &k : e.reasons) {
		if (knobs::find(k) == nullptr) {
			return "the reason " + k + " is no knob of the catalogue";
		}
		if (e.unmeasured.empty() && named[k] != 1) {
			return "the reason " + k + " is named " + std::to_string(named[k]) + " times";
		}
	}
	for (const auto &[k, n] : named) {
		if (reasons.count(k) == 0) {
			return "the knob " + k + " is named and is not a reason";
		}
	}
	for (const Item &i : e.items) {
		if (i.shares.size() != e.players.size()) {
			return i.label + ": " + std::to_string(i.shares.size()) + " shares for " + std::to_string(e.players.size()) + " players";
		}
		double sum = i.ideal, largest = std::max(magnitude(i.ideal), magnitude(i.real));
		for (const double s : i.shares) {
			sum += s;
			largest = std::max(largest, magnitude(s));
		}
		if (magnitude(sum - i.real) > 1e-6 * largest) {
			return i.label + ": the method's own and the shares add to " + std::to_string(sum) + ", not its real value " + std::to_string(i.real);
		}
	}
	return "";
}

std::map<std::string, Reported> reported(std::string_view report_line) {
	std::map<std::string, Reported> out;
	const json j = json::parse(report_line, nullptr, false);
	if (j.is_discarded() || !j.is_object() || !j.contains("readings") || !j.at("readings").is_object()) {
		return out;
	}
	static const std::string head = "report: ";
	for (const auto &[name, r] : j.at("readings").items()) {
		if (name.rfind(head, 0) != 0 || !r.is_array() || r.empty() || !r.at(0).is_number()) {
			continue;
		}
		const bool is_answer = name.size() > 7 && name.compare(name.size() - 7, 7, " answer") == 0;
		const bool is_truth = name.size() > 6 && name.compare(name.size() - 6, 6, " truth") == 0;
		if (!is_answer && !is_truth) {
			continue;
		}
		const std::string label = name.substr(head.size(), name.size() - head.size() - (is_answer ? 7 : 6));
		Reported &x = out[label];
		(is_answer ? x.answer : x.truth) = r.at(0).get<double>();
		x.resolution = r.size() > 1 && r.at(1).is_number() ? r.at(1).get<double>() : 0.0;
		x.relative = r.size() > 2 && r.at(2).is_boolean() && r.at(2).get<bool>();
	}
	return out;
}

bool measure(std::string_view catalogue_json, const std::function<std::optional<std::string>(const std::string &path)> &read, const std::string &id,
		const Options &options, Experiment &out, std::string &why) {
	out = Experiment{};
	const json catalogue = json::parse(catalogue_json, nullptr, false);
	if (catalogue.is_discarded() || !catalogue.is_object() || !catalogue.contains("experiments")) {
		why = "not a catalogue of experiments";
		return false;
	}
	const json *entry = nullptr;
	for (const json &e : catalogue.at("experiments")) {
		if (e.value("id", std::string()) == id) {
			entry = &e;
		}
	}
	if (entry == nullptr) {
		why = "no experiment " + id;
		return false;
	}
	const auto path_of = [&](const char *key) { // (a catalogue's null: none)
		return entry->contains(key) && entry->at(key).is_string() ? entry->at(key).get<std::string>() : std::string();
	};
	const std::string bench_path = path_of("bench"), tutorial_path = path_of("tutorial");
	const std::optional<std::string> bench_text = bench_path.empty() ? std::nullopt : read(bench_path);
	const std::optional<std::string> tutorial_text = tutorial_path.empty() ? std::nullopt : read(tutorial_path);
	if (!bench_text || !tutorial_text) {
		out.unmeasured = !tutorial_text ? "it has no tutorial to play" : "it has no bench";
		return true;
	}
	const json bench = json::parse(*bench_text, nullptr, false);
	const json tutorial = json::parse(*tutorial_text, nullptr, false);
	if (bench.is_discarded() || !bench.is_object() || tutorial.is_discarded()) {
		why = id + ": its bench or tutorial is not JSON";
		return false;
	}
	const std::vector<Asked> asked = asked_of(tutorial);
	if (asked.empty()) {
		out.unmeasured = "no item of its report is a number of the real lab";
		return true;
	}

	// its reasons: a pair's own knobs, or the textbook's, less those the bench has off already
	std::set<std::string> off;
	const json shadow = bench.contains("shadow") ? bench.at("shadow") : json();
	out.against = shadow.is_object() ? "pair" : "textbook";
	const std::string preset = shadow.is_object() ? shadow.value("preset", std::string()) : std::string("textbook");
	if (!preset.empty()) {
		if (const knobs::Preset *p = knobs::find_preset(preset)) {
			off.insert(p->off.begin(), p->off.end());
		}
	}
	if (shadow.is_object() && shadow.contains("knobs") && shadow.at("knobs").is_object()) {
		for (const auto &[k, on] : shadow.at("knobs").items()) {
			if (on.is_boolean() && !on.get<bool>()) {
				off.insert(k);
			}
		}
	}
	const json bench_knobs = bench.contains("knobs") && bench.at("knobs").is_object() ? bench.at("knobs") : json::object();
	for (const knobs::Def &d : knobs::catalogue()) { // (the catalogue's order)
		const bool bench_off = bench_knobs.contains(d.id) && bench_knobs.at(d.id).is_boolean() && !bench_knobs.at(d.id).get<bool>();
		if (off.count(d.id) != 0 && !bench_off) {
			out.reasons.push_back(d.id);
		}
	}
	if (out.reasons.empty()) {
		out.unmeasured = "it has no reason: every knob of its ideal is off in the lab already";
		return true;
	}
	const size_t n_reasons = out.reasons.size();

	// one strict run with the reasons of `mask` off (bit i: reasons[i])
	std::mutex lock;
	std::map<Mask, Ran> ran;
	const auto play = [&](Mask mask) {
		json b = bench;
		json k = bench_knobs;
		for (size_t i = 0; i < n_reasons; ++i) {
			if ((mask & (Mask{ 1 } << i)) != 0) {
				k[out.reasons[i]] = false;
			}
		}
		if (!k.empty()) {
			b["knobs"] = k;
		}
		const std::string text = b.dump();
		VerifyOptions vo;
		vo.modes = { VerifyMode::Strict };
		vo.record = true;
		std::vector<Verified> verified;
		std::string no;
		const double start = thread_cpu_ns();
		Ran r;
		const bool opened = verify(catalogue_json, [&](const std::string &path) -> std::optional<std::string> { return path == bench_path ? std::optional<std::string>(text) : read(path); },
				{ id }, vo, verified, no);
		r.cpu_s = (thread_cpu_ns() - start) * 1e-9;
		const VerifyRun *run = nullptr;
		if (opened && verified.size() == 1) {
			for (const VerifyRun &x : verified[0].runs) {
				if (x.mode == VerifyMode::Strict && x.point.empty()) {
					run = &x;
				}
			}
		}
		if (run != nullptr) {
			r.lab_s = run->seconds;
		}
		if (run == nullptr || !run->ok || run->readings.empty()) {
			r.why = !opened ? no : run == nullptr ? std::string("no strict run") : run->why.empty() ? std::string("no report") : run->why;
		} else {
			const std::map<std::string, Reported> rep = reported(run->readings.back());
			r.ok = true;
			for (const Asked &a : asked) {
				const auto it = rep.find(a.label);
				if (it == rep.end() || !it->second.truth || (a.error && !it->second.answer)) {
					r.ok = false;
					r.why = "the report's \"" + a.label + "\" has no value";
					break;
				}
				r.truth.push_back(*it->second.truth);
				r.f.push_back(a.error ? *it->second.answer - *it->second.truth : *it->second.truth);
			}
		}
		const std::lock_guard<std::mutex> hold(lock);
		ran[mask] = std::move(r);
		if (options.progress) {
			const Ran &d = ran[mask];
			std::string off;
			for (size_t i = 0; i < n_reasons; ++i) {
				off += (mask & (Mask{ 1 } << i)) != 0 ? "1" : "0";
			}
			char took[96];
			std::snprintf(took, sizeof(took), ", %.0f s of CPU, %.0f s of the lab's", d.cpu_s, d.lab_s);
			options.progress(id + ": run " + std::to_string(ran.size()) + " " + off + took + (d.ok ? "" : " (not played: " + d.why + ")"));
		}
	};
	const auto play_all = [&](const std::vector<Mask> &masks) {
		std::vector<Mask> todo;
		for (const Mask m : masks) {
			if (ran.count(m) == 0 && std::find(todo.begin(), todo.end(), m) == todo.end()) {
				todo.push_back(m);
			}
		}
		std::atomic<size_t> next{ 0 };
		const auto work = [&] {
			for (size_t i = next++; i < todo.size(); i = next++) {
				play(todo[i]);
			}
		};
		const int jobs = std::max(1, std::min(options.jobs, static_cast<int>(todo.size())));
		std::vector<std::thread> threads;
		for (int t = 1; t < jobs; ++t) {
			threads.emplace_back(work);
		}
		work();
		for (std::thread &t : threads) {
			t.join();
		}
	};
	const auto bit = [](size_t i) { return Mask{ 1 } << i; };
	// (Stage 428: 32 reasons in the textbook's, with V5: a 32-bit mask's every-bit shift was undefined, and gave none)
	const Mask every = n_reasons >= 64 ? ~Mask{ 0 } : (Mask{ 1 } << n_reasons) - 1;

	play_all({ 0, every });
	if (!ran[0].ok) {
		out.unmeasured = "its strict run does not play: " + ran[0].why;
		out.runs = static_cast<int>(ran.size());
		return true;
	}
	const double run_s = std::max(ran[0].cpu_s, 1e-3);
	// the subjects: where it does not play with every reason off, each reason off alone that stops it
	Mask reasons_mask = every;
	bool solos = false;
	size_t passed_over = 0; // (Stage 1660) the runs the search below spared: counted for the players' budget as before, so they stay who they were
	if (!ran[every].ok) {
		if (double(n_reasons) * run_s > 4.0 * options.budget.cpu_s) {
			out.unmeasured = "with every reason off it does not play (" + ran[every].why + "), and finding which reason it needs is beyond its budget";
			out.runs = static_cast<int>(ran.size());
			return true;
		}
		// a reason off alone that stops it is a subject
		std::vector<Mask> each;
		for (size_t i = 0; i < n_reasons; ++i) {
			each.push_back(bit(i));
		}
		play_all(each);
		solos = true;
		for (size_t i = 0; i < n_reasons; ++i) {
			if (!ran[bit(i)].ok) {
				out.subjects.push_back(out.reasons[i]);
				reasons_mask &= ~bit(i);
			}
		}
		play_all({ reasons_mask });
		// two reasons off together that stop it (the room's losses and the wall's capacity: nothing takes a syringe's heat
		// back to the room's temperature): the first, in the catalogue's order, whose being on lets it play is a subject;
		// at most three rounds
		for (int round = 0; round < 3 && !ran[reasons_mask].ok; ++round) {
			std::vector<Mask> on_alone;
			for (size_t i = 0; i < n_reasons; ++i) {
				if ((reasons_mask & bit(i)) != 0) {
					on_alone.push_back(reasons_mask & ~bit(i));
				}
			}
			// (Stage 1660) the first alone is asked for, so none after it is played: copper_cycle's was the second of 34, each of
			// four minutes of CPU, and its measuring never came to its end on a runner
			std::vector<char> had(on_alone.size(), 0); // (played above already: a reason off alone, where two are left)
			for (size_t k = 0; k < on_alone.size(); ++k) {
				had[k] = ran.count(on_alone[k]) != 0 ? 1 : 0;
			}
			const size_t first = first_that_plays(on_alone.size(), options.jobs, [&](size_t k) {
				if (!had[k]) {
					play(on_alone[k]);
				}
				const std::lock_guard<std::mutex> hold(lock);
				return ran[on_alone[k]].ok;
			});
			if (first == on_alone.size()) {
				break; // (no one reason on lets it play)
			}
			for (size_t k = first + 1; k < on_alone.size(); ++k) { // (begun beside it or not, by the threads: none counts)
				if (!had[k]) {
					ran.erase(on_alone[k]);
					++passed_over;
				}
			}
			const size_t i = static_cast<size_t>(std::countr_zero(reasons_mask & ~on_alone[first]));
			out.subjects.push_back(out.reasons[i]);
			reasons_mask = on_alone[first];
		}
		if (!ran[reasons_mask].ok) {
			out.unmeasured = "with every reason off but its subjects, it does not play: " + ran[reasons_mask].why;
			out.runs = static_cast<int>(ran.size());
			return true;
		}
		std::sort(out.subjects.begin(), out.subjects.end(), [&](const std::string &a, const std::string &b) {
			return std::find(out.reasons.begin(), out.reasons.end(), a) < std::find(out.reasons.begin(), out.reasons.end(), b);
		});
	}
	std::vector<size_t> left; // the reasons that are not subjects
	for (size_t i = 0; i < n_reasons; ++i) {
		if ((reasons_mask & bit(i)) != 0) {
			left.push_back(i);
		}
	}
	const auto index_of = [&](const std::string &k) {
		return static_cast<size_t>(std::find(out.reasons.begin(), out.reasons.end(), k) - out.reasons.begin());
	};
	// the players: as kept, where the reasons and subjects are the same; else by each reason's effect alone, where the
	// budget plays each alone; else by the catalogue's groups
	const double budget_runs = options.budget.cpu_s / run_s;
	const auto most_players = [&](double runs_left) {
		int p = 1;
		while (p < options.budget.most_players && double(uint32_t{ 1 } << (p + 1)) <= runs_left) {
			++p;
		}
		return p;
	};
	const Experiment *kept = options.kept;
	if (kept != nullptr && kept->unmeasured.empty() && kept->reasons == out.reasons && kept->subjects == out.subjects && !kept->players.empty()) {
		out.players = kept->players;
		out.untouched = kept->untouched;
	} else {
		if (!solos && double(left.size() + 2) <= budget_runs / 2.0) {
			std::vector<Mask> each;
			for (const size_t i : left) {
				each.push_back(bit(i));
			}
			play_all(each);
			solos = true;
		}
		if (solos) {
			// a reason's effect alone: its largest move of an item, of that item's gap (or its tolerance, the larger)
			std::vector<std::pair<double, size_t>> effect;
			const Ran &real = ran[0], &ideal = ran[reasons_mask];
			for (const size_t i : left) {
				const Ran &alone = ran[bit(i)];
				if (!alone.ok) { // (Stage 405) a reason off alone that stops it, though all off play: unmeasured, as a player's run that does not play (its values none)
					out.unmeasured = "with " + out.reasons[i] + " off, it does not play: " + alone.why;
					out.players.clear();
					out.runs = static_cast<int>(ran.size());
					return true;
				}
				double e = 0.0;
				bool moved = false;
				for (size_t q = 0; q < asked.size(); ++q) {
					const double tolerance = asked[q].tolerance * (asked[q].relative ? magnitude(real.truth[q]) : 1.0);
					moved = moved || magnitude(alone.f[q] - real.f[q]) > 0.01 * tolerance; // (a hundredth of its tolerance: as an item is shown)
					const double scale = std::max(magnitude(real.f[q] - ideal.f[q]), 1e-12 + tolerance);
					e = std::max(e, magnitude(alone.f[q] - real.f[q]) / scale);
				}
				if (!moved) {
					out.untouched.push_back(out.reasons[i]);
				} else {
					effect.emplace_back(e, i);
				}
			}
			std::stable_sort(effect.begin(), effect.end(), [](const auto &a, const auto &b) { return a.first > b.first; });
			// (at least two players where two reasons move it: four runs more, whatever the subjects' search spent)
			const int p = most_players(std::max(budget_runs - static_cast<double>(ran.size() + passed_over), 4.0));
			for (size_t j = 0; j < effect.size(); ++j) {
				const std::string &k = out.reasons[effect[j].second];
				if (effect.size() <= static_cast<size_t>(p) || j + 1 < static_cast<size_t>(p)) {
					out.players.push_back({ k, { k } });
				} else {
					if (out.players.size() < static_cast<size_t>(p)) {
						out.players.push_back({ "the rest", {} });
					}
					out.players.back().knobs.push_back(k);
				}
			}
			for (Player &pl : out.players) { // (a group's knobs in the reasons' order)
				std::sort(pl.knobs.begin(), pl.knobs.end(), [&](const std::string &a, const std::string &b) { return index_of(a) < index_of(b); });
			}
		} else {
			std::vector<Player> groups;
			for (const size_t i : left) {
				const knobs::Def *d = knobs::find(out.reasons[i]);
				const std::string g = d != nullptr ? knobs::group_of(*d) : std::string("the rest");
				auto it = std::find_if(groups.begin(), groups.end(), [&](const Player &x) { return x.id == g; });
				if (it == groups.end()) {
					groups.push_back({ g, {} });
					it = groups.end() - 1;
				}
				it->knobs.push_back(out.reasons[i]);
			}
			const int p = most_players(std::max(budget_runs - static_cast<double>(ran.size() + passed_over), 4.0));
			while (groups.size() > static_cast<size_t>(p)) { // the two smallest made one
				std::stable_sort(groups.begin(), groups.end(), [](const Player &a, const Player &b) { return a.knobs.size() > b.knobs.size(); });
				Player last = groups.back();
				groups.pop_back();
				groups.back().id = "the rest";
				groups.back().knobs.insert(groups.back().knobs.end(), last.knobs.begin(), last.knobs.end());
				std::sort(groups.back().knobs.begin(), groups.back().knobs.end(), [&](const std::string &a, const std::string &b) { return index_of(a) < index_of(b); });
			}
			out.players = std::move(groups);
		}
	}
	if (out.players.empty()) { // (every reason untouched: nothing moves its items; an error is the method's own)
		out.runs = static_cast<int>(ran.size());
		for (size_t q = 0; q < asked.size(); ++q) {
			const double tolerance = asked[q].tolerance * (asked[q].relative ? magnitude(ran[0].truth[q]) : 1.0);
			if (asked[q].error && magnitude(ran[0].f[q]) > 0.01 * tolerance) {
				out.items.push_back({ asked[q].label, asked[q].unit, true, asked[q].relative, ran[0].truth[q], tolerance, ran[0].f[q], ran[0].f[q], {} });
			}
		}
		if (out.items.empty()) {
			out.unmeasured = "no item of its report moves with its reasons";
			out.untouched.clear();
		}
		return true;
	}

	// every set of the players, each a mask of the reasons
	const int n = static_cast<int>(out.players.size());
	std::vector<Mask> masks(size_t{ 1 } << n, 0);
	for (uint32_t set = 0; set < masks.size(); ++set) {
		for (int pl = 0; pl < n; ++pl) {
			if ((set & (uint32_t{ 1 } << pl)) != 0) {
				for (const std::string &k : out.players[static_cast<size_t>(pl)].knobs) {
					masks[set] |= bit(index_of(k));
				}
			}
		}
	}
	play_all(masks);
	out.runs = static_cast<int>(ran.size());
	for (const Mask m : masks) {
		if (!ran[m].ok) {
			std::string with;
			for (size_t i = 0; i < n_reasons; ++i) {
				if ((m & bit(i)) != 0) {
					with += (with.empty() ? "" : ", ") + out.reasons[i];
				}
			}
			out.unmeasured = "with " + with + " off, it does not play: " + ran[m].why;
			out.players.clear();
			return true;
		}
	}
	const Mask all_players = masks.back();
	for (size_t q = 0; q < asked.size(); ++q) {
		std::vector<double> f(masks.size());
		for (size_t s = 0; s < masks.size(); ++s) {
			f[s] = ran[masks[s]].f[q];
		}
		const std::vector<double> phi = shapley(n, f);
		Item it{ asked[q].label, asked[q].unit, asked[q].error, asked[q].relative, ran[0].truth[q],
			asked[q].tolerance * (asked[q].relative ? magnitude(ran[0].truth[q]) : 1.0), ran[0].f[q], ran[all_players].f[q], {} };
		for (const double v : phi) {
			it.shares.push_back(-v); // (a reason's share: what it adds to the real value, with it on)
		}
		// shown where it says something: a value a reason moves by a hundredth of its tolerance or more, or an error that
		// large (a truth no knob moves is the report's own number; an answer by difference is the truth to the last digits)
		const double small = 0.01 * it.tolerance;
		double moves = 0.0;
		for (size_t s = 0; s < masks.size(); ++s) {
			moves = std::max(moves, magnitude(f[s] - f[0]));
		}
		if (moves > small || (it.error && magnitude(it.real) > small)) {
			out.items.push_back(std::move(it));
		}
	}
	if (out.items.empty()) {
		out.unmeasured = "no item of its report moves with its reasons";
		out.players.clear();
		out.untouched.clear();
	}
	return true;
}

std::set<std::string> pending_ids(std::string_view text) {
	std::set<std::string> out;
	std::size_t at = 0;
	while (at < text.size()) {
		std::size_t end = text.find('\n', at);
		if (end == std::string_view::npos) {
			end = text.size();
		}
		std::string_view line = text.substr(at, end - at);
		at = end + 1;
		if (const std::size_t hash = line.find('#'); hash != std::string_view::npos) {
			line = line.substr(0, hash);
		}
		const std::size_t first = line.find_first_not_of(" \t\r");
		if (first == std::string_view::npos) {
			continue;
		}
		line = line.substr(first);
		out.emplace(line.substr(0, line.find_first_of(" \t\r")));
	}
	return out;
}

std::string drift(const Experiment &kept, std::string_view report_line) {
	if (!kept.unmeasured.empty()) {
		return "";
	}
	const std::map<std::string, Reported> rep = reported(report_line);
	std::string out;
	for (const Item &i : kept.items) {
		const auto it = rep.find(i.label);
		if (it == rep.end() || !it->second.truth || (i.error && !it->second.answer)) {
			out += (out.empty() ? "" : "; ") + ("\"" + i.label + "\" is not in its report");
			continue;
		}
		const double now = i.error ? *it->second.answer - *it->second.truth : *it->second.truth;
		const double within = std::max(0.1 * magnitude(i.real - i.ideal), 0.01 * i.tolerance);
		if (magnitude(now - i.real) > within) {
			out += (out.empty() ? "" : "; ") + ("\"" + i.label + "\" is " + std::to_string(now) + ", kept " + std::to_string(i.real) + " (within " + std::to_string(within) + ")");
		}
	}
	return out;
}

std::string reason_of(const Player &p) {
	const auto label = [](const std::string &k) {
		const knobs::Def *d = knobs::find(k);
		return d != nullptr ? d->label : k;
	};
	if (p.knobs.size() == 1 && p.knobs[0] == p.id) {
		return label(p.id);
	}
	std::string list;
	for (size_t i = 0; i < p.knobs.size(); ++i) {
		list += (i == 0 ? "" : i + 1 == p.knobs.size() ? " and " : ", ") + label(p.knobs[i]);
	}
	return p.id + ": " + list;
}

std::vector<Row> rows(const Experiment &e, const Item &item) {
	std::vector<Row> out;
	const double whole = item.error ? item.real : item.real - item.ideal;
	const auto of = [&](double v) { return whole != 0.0 ? v / whole : 0.0; };
	for (size_t p = 0; p < e.players.size() && p < item.shares.size(); ++p) {
		out.push_back({ reason_of(e.players[p]), item.shares[p], of(item.shares[p]), false });
	}
	std::stable_sort(out.begin(), out.end(), [](const Row &a, const Row &b) { return magnitude(a.value) > magnitude(b.value); });
	out.push_back({ "the method's own", item.ideal, item.error ? of(item.ideal) : 0.0, true });
	return out;
}

namespace {

std::string number(double v, bool sign) {
	char b[64];
	const double m = v < 0.0 ? -v : v;
	if (m >= 1e3 && m < 1e9) { // (whole: -1148, not -1.15e+03)
		std::snprintf(b, sizeof b, sign ? "%+.0f" : "%.0f", v);
	} else {
		std::snprintf(b, sizeof b, sign ? "%+.3g" : "%.3g", v);
	}
	return b;
}

std::string percent(double fraction) {
	char b[64];
	std::snprintf(b, sizeof b, "%.0f %%", 100.0 * fraction);
	return b;
}

} // namespace

void blocks(const Experiment *shares, std::vector<doc::Block> &out) {
	using namespace doc;
	if (shares == nullptr) {
		out.push_back(Paragraph{ { emph("Each reason's share"), text(": not measured for it (data/shares.json).") } });
		return;
	}
	if (!shares->unmeasured.empty()) {
		out.push_back(Paragraph{ { emph("Each reason's share"), text(": not measured: " + shares->unmeasured + ".") } });
		return;
	}
	std::string against = shares->against == "pair" ? "its ideal lab's knobs" : "the textbook preset's knobs";
	Runs intro{ emph("Each reason's share"),
		text(", measured by playing its strict run with " + against +
				" off in every combination (" + std::to_string(shares->runs) +
				" runs, data/shares.json): each reason's share is what it adds on average over every order they are turned off in, so the shares and "
				"what is left with them all off, the method's own, add up to the value as it is.") };
	if (!shares->subjects.empty()) {
		std::string list;
		for (const std::string &k : shares->subjects) {
			const knobs::Def *d = knobs::find(k);
			list += (list.empty() ? "" : ", ") + (d != nullptr ? d->label : k);
		}
		intro.push_back(text(" Left on, being what it shows (with it off the tutorial does not play): " + list + "."));
	}
	out.push_back(Paragraph{ intro });
	for (const Item &i : shares->items) {
		Table t;
		const std::string unit = i.unit.empty() ? "" : " " + i.unit;
		if (i.error) {
			t.caption = i.label + ": the answer is off by " + number(i.real, true) + unit + (i.truth != 0.0 ? " (" + number(100.0 * i.real / i.truth, true) + " % of the truth)" : "");
		} else {
			t.caption = i.label + ": " + number(i.real, false) + unit + " as it is, " + number(i.ideal, false) + unit + " with every reason off";
		}
		t.header = { "reason", "its share (" + (i.unit.empty() ? std::string("value") : i.unit) + ")", i.error ? "of the error" : "of the difference" };
		t.align = "lrr";
		for (const Row &r : rows(*shares, i)) {
			if (r.own && !i.error) {
				continue; // (a truth's: the ideal lab's value is in the caption)
			}
			t.rows.push_back({ { r.own ? emph(r.reason) : text(r.reason) }, { text(number(r.value, !r.own)) }, { text(percent(r.of_whole)) } });
		}
		out.push_back(t);
	}
}

} // namespace lab::shares

