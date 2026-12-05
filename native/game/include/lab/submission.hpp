#pragma once

#include "lab/screen_replay.hpp"

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// The submission bundle (Stage 205, GAME_SPEC §13.9, docs/TDD_205_LAB_REPORT.md §2.4; R-EXP-6's offline route): a zip
// (lab/zip.hpp) of a session's journal, where it stood, its lab report and its data, with a manifest of their hashes.
// Made by the screen (Ui::submission); verified by replay, which no edit of its files survives (D10).
namespace lab {

// What a bundle verified says: its experiment, and the lab's clock at its mark; (Stage 211) the build that made it, and
// its files by name (its manifest's entries, the journal among them)
struct SubmissionChecked {
	std::string experiment, title, build;
	int64_t ticks = 0;
	size_t entries = 0;
	std::vector<std::pair<std::string, std::string>> files;
};
// every entry's hash held to its manifest; its journal replayed through a screen (`prepare`: the catalogue the
// student's screen had) to its mark, every lab record reproduced (D9); and the files the replaying screen makes as
// "submit" is pressed, the bundle's own, byte for byte. False, with why (the entry, the record), where any is not
// (Stage 211) `each`: told after every record the replay plays, and `at_end` once it has verified (what the instructor
// reads of the replaying screen)
bool verify_submission(std::string_view bundle, const ScreenReplay::Prepare &prepare, SubmissionChecked &out, std::string &why,
		const std::function<void(ScreenReplay &)> &each = {}, const std::function<void(ScreenReplay &)> &at_end = {});

// (Stage 218) The same, a record at a time (what a screen does a little of each frame): `open` holds every entry to the
// manifest and opens the journal's replay; `step` replays its next record (false at its end, or where it differs);
// `finish` replays the rest, then holds the mark and the files the replaying screen made. verify_submission is these.
class SubmissionCheck {
public:
	bool open(std::string_view bundle, const ScreenReplay::Prepare &prepare, std::string &why);
	bool step();
	bool finish(SubmissionChecked &out, std::string &why);
	ScreenReplay *replay() { return replay_.get(); } // null until opened (or where the journal is not a screen's)
	const std::string &journal() const { return journal_; } // the bundle's journal ("" where it has none)

private:
	std::vector<std::pair<std::string, std::string>> entries_;
	std::string manifest_text_, journal_;
	std::unique_ptr<ScreenReplay> replay_;
	bool stepping_ = true;
};

} // namespace lab
