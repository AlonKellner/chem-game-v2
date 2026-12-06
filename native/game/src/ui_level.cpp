// A level as a challenge on the screen (Stage 236, GAME_SPEC §13.12, docs/TDD_236_LEVEL_IDENTITY.md): the level shown,
// its identity made from its files, and what it is to the screen's catalogue
#include "ui_impl.hpp"

namespace lab {

auto Ui::Impl::level_files() const -> std::string {
	const std::string &t = tutorial ? tutorial_json : std::string();
	if (bench != level_bench_seen || t != level_tutorial_seen || level_files_seen.empty()) {
		level_bench_seen = bench;
		level_tutorial_seen = t;
		level_files_seen = level_sha256(bench, t);
	}
	return level_files_seen;
}

auto Ui::Impl::level_view() const -> LevelView {
	LevelView v;
	if (author.on || shown_scene || bench.empty()) {
		return v; // the free lab: the author mode, a scene of the optics alone
	}
	const std::string files = level_files();
	const Experiment *e = shown_k >= 0 && shown_k < static_cast<int>(catalogue.size()) ? &catalogue[static_cast<size_t>(shown_k)] : nullptr;
	const bool recorded = level_record.is_object() && level_record_files == files;
	if (e != nullptr && e->scene.empty() && e->sha256 == files) {
		v.id = e->id;
		v.title = e->title;
		v.from_id = e->from_id;
		v.from_sha256 = e->from_sha256;
	} else if (recorded) {
		v.id = level_record.value("id", "");
		v.title = level_record.value("title", v.id);
		if (level_record.contains("from") && level_record.at("from").is_object()) {
			v.from_id = level_record.at("from").value("id", "");
			v.from_sha256 = level_record.at("from").value("sha256", "");
		}
	} else {
		return v; // a bench of its own
	}
	if (recorded) {
		v.recorded = level_record.value("sha256", "");
	}
	v.sha256 = files;
	return judge_level(v);
}

// (Stage 243) what a level is to this catalogue: its id, title, identity and source given
auto Ui::Impl::judge_level(LevelView v) const -> LevelView {
	const std::string files = v.sha256;
	// what it is to this catalogue: by identity first (two ids with the same files are one challenge), then its source,
	// then its id
	const auto had = [&](const std::string &sha) -> const Experiment * {
		for (const Experiment &x : catalogue) {
			if (x.scene.empty() && !sha.empty() && x.sha256 == sha) {
				return &x;
			}
		}
		return nullptr;
	};
	if (const Experiment *same = had(files)) {
		v.standing = same->yours ? LevelStanding::Yours : LevelStanding::Published;
		return v;
	}
	if (const Experiment *source = v.from_id.empty() ? nullptr : had(v.from_sha256); source != nullptr && source->id == v.from_id) {
		v.standing = LevelStanding::Copy;
		v.of = source->title;
		return v;
	}
	for (const Experiment &x : catalogue) {
		if (x.scene.empty() && (x.id == v.id || (!v.from_id.empty() && x.id == v.from_id))) {
			v.standing = LevelStanding::Version;
			v.of = x.title;
			return v;
		}
	}
	v.standing = LevelStanding::Unknown;
	return v;
}

auto Ui::Impl::author_from(const Experiment &e) const -> json {
	if (!e.yours) {
		return json{ { "id", e.id }, { "sha256", e.sha256 } };
	}
	return e.from_id.empty() ? json() : json{ { "id", e.from_id }, { "sha256", e.from_sha256 } };
}

auto Ui::Impl::author_source_title() const -> std::string {
	const std::string id = author.from.is_object() ? author.from.value("id", "") : std::string();
	for (const Experiment &x : catalogue) {
		if (x.id == id) {
			return x.title;
		}
	}
	return id;
}

LevelView Ui::level() const {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	return impl_->level_view();
}

} // namespace lab
