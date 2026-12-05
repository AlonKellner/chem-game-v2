#pragma once

#include "lab/screen_replay.hpp"

#include <string>
#include <string_view>

// The submission bundle (Stage 205, GAME_SPEC §13.9, docs/TDD_205_LAB_REPORT.md §2.4; R-EXP-6's offline route): a zip
// (lab/zip.hpp) of a session's journal, where it stood, its lab report and its data, with a manifest of their hashes.
// Made by the screen (Ui::submission); verified by replay, which no edit of its files survives (D10).
namespace lab {

// What a bundle verified says: its experiment, and the lab's clock at its mark
struct SubmissionChecked {
	std::string experiment, title;
	int64_t ticks = 0;
	size_t entries = 0;
};
// every entry's hash held to its manifest; its journal replayed through a screen (`prepare`: the catalogue the
// student's screen had) to its mark, every lab record reproduced (D9); and the files the replaying screen makes as
// "submit" is pressed, the bundle's own, byte for byte. False, with why (the entry, the record), where any is not
bool verify_submission(std::string_view bundle, const ScreenReplay::Prepare &prepare, SubmissionChecked &out, std::string &why);

} // namespace lab
