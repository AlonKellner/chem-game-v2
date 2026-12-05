// A zip of stored entries (Stage 205, GAME_SPEC §13.9: the submission bundle; lab/zip.hpp)
#include "lab/zip.hpp"

#include <doctest/doctest.h>

TEST_CASE("zip: CRC-32 is the zip's (its check value), and an archive reads back to its entries, the same bytes each time; a changed byte or a compressed entry is refused (Stage 205)") {
	CHECK(lab::zip::crc32("123456789") == 0xCBF43926u);
	CHECK(lab::zip::crc32("") == 0u);
	const std::vector<lab::zip::Entry> entries{ { "manifest.json", "{\"format\":\"chem-submission/1\"}" }, { "journal.jsonl", std::string(100000, 'x') + "\n" },
		{ "lab-report.md", "# A lab report — ±°C, CO₂\n" }, { "empty.txt", "" } };
	const std::string bytes = lab::zip::stored(entries);
	CHECK(bytes == lab::zip::stored(entries));
	std::vector<lab::zip::Entry> back;
	std::string why;
	REQUIRE_MESSAGE(lab::zip::read(bytes, back, why), why);
	CHECK(back == entries);
	std::string broken = bytes;
	broken[200] ^= 1; // (in the journal's data)
	CHECK_FALSE(lab::zip::read(broken, back, why));
	CHECK(why.find("journal.jsonl") != std::string::npos);
	std::string compressed = bytes;
	const size_t central = compressed.rfind(std::string("PK\x01\x02", 4));
	compressed[central + 10] = 8; // (the last entry: deflated, it says)
	CHECK_FALSE(lab::zip::read(compressed, back, why));
	CHECK_FALSE(lab::zip::read("not a zip at all, but long enough to be looked at", back, why));
}
