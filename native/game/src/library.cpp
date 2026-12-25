// The replay library's reading of a journal (Stage 243, GAME_SPEC §13.14, §18 D23): its lines alone, no lab opened.
#include "lab/library.hpp"

#include "lab/limits.hpp"
#include "lab/procedure.hpp"

#include <nlohmann/json.hpp>

#include <cmath>
#include <cstdio>

namespace lab {

namespace {

using json = nlohmann::json;

std::string number(double v) {
	char b[32];
	std::snprintf(b, sizeof b, "%.0f", v);
	return b;
}

// a command's step, as procedure_steps words it ("pour jar flask"): "" where it is none (refused, not JSON)
std::string step_of(const json &cmd) {
	ProcedureEntry e;
	e.command = cmd.dump();
	e.ok = true;
	const std::vector<std::string> steps = procedure_steps({ e });
	return steps.empty() ? std::string() : steps.front();
}

} // namespace

std::string ReplayLevel::outcome() const {
	if (state.empty()) {
		return {};
	}
	const std::string at = "step " + number(step + 1) + " of " + number(steps);
	if (state == "complete") {
		return "complete";
	}
	return state == "failed" ? "failed at " + at : "to " + at;
}

bool summary_holds(std::string_view journal, const ReplaySummary &summary, const ScreenReplay::Prepare &prepare, std::string &why) {
	std::unique_ptr<ScreenReplay> replay = ScreenReplay::open(journal, why, prepare);
	if (!replay) {
		return false;
	}
	if (replay->frames() != summary.frames) {
		why = "its frames: " + number(static_cast<double>(summary.frames)) + ", the replay's " + number(static_cast<double>(replay->frames()));
		return false;
	}
	for (const ReplayLevel &l : summary.levels) {
		if (!replay->to_frame(l.end_frame)) {
			why = "the replay stopped before " + l.level.title + " was left: " + replay->difference();
			return false;
		}
		const LevelView shown = replay->ui().level();
		const json work = json::parse(replay->ui().screen_work(), nullptr, false);
		const json t = work.is_object() ? work.value("tutorial_state", json()) : json();
		const std::string state = t.is_object() && work.contains("tutorial") ? t.value("state", "") : std::string();
		const int step = t.is_object() ? t.value("step", 0) : 0;
		if (shown.id != l.level.id || shown.sha256 != l.level.sha256) {
			why = l.level.title + " as it was left: the replay shows " + (shown.id.empty() ? std::string("no level") : shown.id) + (shown.sha256 != l.level.sha256 ? " of another identity" : "");
			return false;
		}
		if (state != l.state || (!state.empty() && step != l.step)) {
			why = l.level.title + " as it was left: " + (l.outcome().empty() ? std::string("no tutorial") : l.outcome()) + ", the replay's tutorial " + (state.empty() ? std::string("none") : state + " at step " + number(step + 1));
			return false;
		}
	}
	return true;
}

std::string rules_words(std::string_view bench_json) {
	const json b = json::parse(bench_json, nullptr, false);
	if (!b.is_object()) {
		return {};
	}
	Limits l;
	std::string why;
	if (!limits_of(b, l, why)) {
		return {};
	}
	std::vector<std::string> words;
	if (l.instruments || b.value("readings", "") == "instruments") {
		words.push_back("readings by instruments");
	}
	if (l.sensing) {
		words.push_back("sensing by instruments");
	}
	if (l.secret) {
		words.push_back("secret vessels"); // (Stage 1170)
	}
	if (!l.debug) {
		words.push_back("no debug panel");
	}
	if (!l.card_values) {
		words.push_back("no live values");
	}
	if (!l.report_truth) {
		words.push_back("no report truth");
	}
	if (l.speed_most < 1e6) {
		words.push_back("at most " + number(l.speed_most) + "x");
	}
	if (!l.withheld.empty()) {
		words.push_back(number(static_cast<double>(l.withheld.size())) + " withheld");
	}
	if (l.supplies) {
		words.push_back(number(static_cast<double>(l.supplies->size())) + " supplies");
	}
	std::string out;
	for (const std::string &w : words) {
		out += (out.empty() ? "" : ", ") + w;
	}
	return out;
}

std::string length_text(double seconds) {
	const long whole = std::lround(std::max(seconds, 0.0));
	const long h = whole / 3600, m = (whole / 60) % 60, s = whole % 60;
	char b[48];
	if (h > 0) {
		std::snprintf(b, sizeof b, "%ld:%02ld:%02ld", h, m, s);
	} else {
		std::snprintf(b, sizeof b, "%ld:%02ld", m, s);
	}
	return b;
}

bool summarize_journal(std::string_view journal, ReplaySummary &out, std::string &why) {
	out = ReplaySummary{};
	bool header = true, screened = false;
	std::string last_step;
	for (size_t at = 0; at < journal.size();) {
		size_t end = journal.find('\n', at);
		end = end == std::string_view::npos ? journal.size() : end;
		const std::string_view line = journal.substr(at, end - at);
		at = end + 1;
		if (line.empty()) {
			continue;
		}
		const json r = json::parse(line, nullptr, false);
		if (header) {
			if (!r.is_object() || r.value("format", "") != "chem-journal/1") {
				why = "not a journal (chem-journal/1)";
				return false;
			}
			out.player = r.value("player", "");
			out.build = r.value("build", "");
			header = false;
			continue;
		}
		if (!r.is_object() || !r.contains("r") || !r.at("r").is_string()) {
			continue; // (a record of no kind: the replay says where)
		}
		const std::string kind = r.at("r").get<std::string>();
		if (kind == "f" && r.contains("s") && r.at("s").is_array()) {
			const json &s = r.at("s");
			for (size_t k = 0; k + 2 < s.size(); k += 3) {
				if (s[k].is_number() && s[k + 1].is_number()) {
					out.frames += s[k + 1].get<int64_t>();
					out.seconds += s[k].get<double>() * s[k + 1].get<double>();
				}
			}
		} else if (kind == "cmd") {
			++out.commands;
			const json cmd = r.value("do", json());
			if (cmd.is_object() && cmd.value("do", "") == "rules" && r.value("ok", false)) {
				out.rules_set = true;
			}
			const std::string step = r.value("ok", false) && cmd.is_object() ? step_of(cmd) : std::string();
			if (!step.empty() && step != last_step) {
				out.chapters.push_back(ReplayChapter{ out.frames, out.seconds, step, false });
			}
			last_step = step.empty() ? last_step : step;
		} else if ((kind == "screen" || kind == "checkpoint") && r.contains("screen") && r.at("screen").is_object()) {
			screened = true;
			const json &w = r.at("screen");
			const json level = w.value("level", json());
			if (!out.levels.empty() && out.levels.back().end_frame < 0) {
				out.levels.back().end_frame = out.frames; // (left here, unless it is the same level still)
				out.levels.back().end_seconds = out.seconds;
				out.levels.back().chapters_to = out.chapters.size();
			}
			if (!level.is_object() || !level.contains("id")) {
				continue; // the free lab
			}
			const std::string bench = w.value("bench", "");
			const std::string tutorial = w.value("tutorial", "");
			const std::string sha = level_sha256(bench, tutorial);
			const std::string id = level.value("id", "");
			if (!out.levels.empty() && out.levels.back().level.id == id && out.levels.back().end_frame == out.frames) {
				out.levels.back().end_frame = -1; // the same level still
			}
			if (out.levels.empty() || out.levels.back().level.id != id || out.levels.back().end_frame >= 0) {
				ReplayLevel l;
				l.level.id = id;
				l.level.title = level.value("title", id);
				l.frame = out.frames;
				l.seconds = out.seconds;
				l.end_frame = -1;
				l.chapters_from = out.chapters.size();
				out.levels.push_back(l);
				out.chapters.push_back(ReplayChapter{ out.frames, out.seconds, l.level.title, true });
				last_step.clear();
			}
			// as it stands at its last screen's work: a rule set since (an edited copy) is what the level became
			ReplayLevel &l = out.levels.back();
			l.level.sha256 = sha;
			l.level.recorded = level.value("sha256", "");
			l.level.from_id.clear();
			l.level.from_sha256.clear();
			if (level.contains("from") && level.at("from").is_object()) {
				l.level.from_id = level.at("from").value("id", "");
				l.level.from_sha256 = level.at("from").value("sha256", "");
			}
			const json t = w.value("tutorial_state", json());
			if (t.is_object() && !tutorial.empty()) {
				l.state = t.value("state", "");
				l.step = t.value("step", 0);
				l.steps = t.value("steps", 0);
			}
			l.rules = rules_words(bench);
		}
	}
	if (header) {
		why = "not a journal (chem-journal/1): empty";
		return false;
	}
	if (!out.levels.empty() && out.levels.back().end_frame < 0) {
		out.levels.back().end_frame = out.frames;
		out.levels.back().end_seconds = out.seconds;
		out.levels.back().chapters_to = out.chapters.size();
	}
	if (!screened) {
		why = "no screen recorded it: its lab replays headless alone (chem_tool replay)";
		return false;
	}
	return true;
}

} // namespace lab
