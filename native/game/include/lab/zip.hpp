#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// A zip archive of stored entries (Stage 205, GAME_SPEC §13.9: the submission bundle; PKWARE's APPNOTE 6.3.10 §4.3):
// no compression, UTF-8 names, every entry's time 1980-01-01 00:00 (the same bytes from the same entries), no Zip64.
// The reader takes what this writes, and any zip of stored entries; another method is refused.
namespace lab::zip {

struct Entry {
	std::string name, data;
	bool operator==(const Entry &) const = default;
};

uint32_t crc32(std::string_view bytes); // (ISO 3309, the zip's own)
std::string stored(const std::vector<Entry> &entries); // the archive's bytes
// its entries in order, each checked against its CRC-32; false, with why, for what is not such an archive
bool read(std::string_view bytes, std::vector<Entry> &out, std::string &why);

} // namespace lab::zip
