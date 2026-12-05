// A zip archive of stored entries (Stage 205; lab/zip.hpp)
#include "lab/zip.hpp"

#include <array>

namespace lab::zip {

namespace {

constexpr uint32_t LOCAL = 0x04034b50u, CENTRAL = 0x02014b50u, END = 0x06054b50u;
constexpr uint16_t UTF8_NAMES = 0x0800u;
constexpr uint16_t DOS_DATE_1980 = (0u << 9) | (1u << 5) | 1u; // 1980-01-01; the time 00:00

void u16(std::string &out, uint32_t v) {
	out += static_cast<char>(v & 0xffu);
	out += static_cast<char>((v >> 8) & 0xffu);
}

void u32(std::string &out, uint32_t v) {
	u16(out, v & 0xffffu);
	u16(out, v >> 16);
}

uint32_t get16(std::string_view s, size_t at) {
	return static_cast<uint32_t>(static_cast<unsigned char>(s[at])) | static_cast<uint32_t>(static_cast<unsigned char>(s[at + 1])) << 8;
}

uint32_t get32(std::string_view s, size_t at) {
	return get16(s, at) | get16(s, at + 2) << 16;
}

} // namespace

uint32_t crc32(std::string_view bytes) {
	static const std::array<uint32_t, 256> table = [] {
		std::array<uint32_t, 256> t{};
		for (uint32_t n = 0; n < 256; ++n) {
			uint32_t c = n;
			for (int k = 0; k < 8; ++k) {
				c = (c & 1u) != 0 ? 0xedb88320u ^ (c >> 1) : c >> 1;
			}
			t[n] = c;
		}
		return t;
	}();
	uint32_t c = 0xffffffffu;
	for (const char b : bytes) {
		c = table[(c ^ static_cast<unsigned char>(b)) & 0xffu] ^ (c >> 8);
	}
	return c ^ 0xffffffffu;
}

std::string stored(const std::vector<Entry> &entries) {
	std::string out, central;
	for (const Entry &e : entries) {
		const uint32_t offset = static_cast<uint32_t>(out.size()), crc = crc32(e.data), size = static_cast<uint32_t>(e.data.size());
		const auto header = [&](std::string &to, bool is_central) {
			u32(to, is_central ? CENTRAL : LOCAL);
			if (is_central) {
				u16(to, 20); // made by: version 2.0
			}
			u16(to, 10); // needed: 1.0 (stored)
			u16(to, UTF8_NAMES);
			u16(to, 0); // stored
			u16(to, 0); // the time
			u16(to, DOS_DATE_1980);
			u32(to, crc);
			u32(to, size);
			u32(to, size);
			u16(to, static_cast<uint32_t>(e.name.size()));
			u16(to, 0); // no extra field
			if (is_central) {
				u16(to, 0); // no comment
				u16(to, 0); // its disk
				u16(to, 0); // internal attributes
				u32(to, 0); // external attributes
				u32(to, offset);
			}
			to += e.name;
		};
		header(out, false);
		out += e.data;
		header(central, true);
	}
	const uint32_t central_at = static_cast<uint32_t>(out.size());
	out += central;
	u32(out, END);
	u16(out, 0);
	u16(out, 0);
	u16(out, static_cast<uint32_t>(entries.size()));
	u16(out, static_cast<uint32_t>(entries.size()));
	u32(out, static_cast<uint32_t>(central.size()));
	u32(out, central_at);
	u16(out, 0); // no comment
	return out;
}

bool read(std::string_view s, std::vector<Entry> &out, std::string &why) {
	// the end record: the last of its signature within a comment's reach of the end
	if (s.size() < 22) {
		why = "not a zip: too short";
		return false;
	}
	size_t end = std::string_view::npos;
	for (size_t at = s.size() - 22;; --at) {
		if (get32(s, at) == END) {
			end = at;
			break;
		}
		if (at == 0 || s.size() - at > 22 + 0xffff) {
			break;
		}
	}
	if (end == std::string_view::npos) {
		why = "not a zip: no end record";
		return false;
	}
	const uint32_t count = get16(s, end + 10), central_at = get32(s, end + 16);
	std::vector<Entry> entries;
	size_t at = central_at;
	for (uint32_t i = 0; i < count; ++i) {
		if (at + 46 > s.size() || get32(s, at) != CENTRAL) {
			why = "an entry of the central directory is broken";
			return false;
		}
		const uint32_t method = get16(s, at + 10), crc = get32(s, at + 16), size = get32(s, at + 20), stored_size = get32(s, at + 24);
		const uint32_t name_size = get16(s, at + 28), extra = get16(s, at + 30), comment = get16(s, at + 32), local = get32(s, at + 42);
		if (at + 46 + name_size > s.size()) {
			why = "an entry's name runs past the end";
			return false;
		}
		Entry e;
		e.name = std::string(s.substr(at + 46, name_size));
		if (method != 0 || size != stored_size) {
			why = e.name + " is compressed (only stored entries are read)";
			return false;
		}
		if (local + 30 > s.size() || get32(s, local) != LOCAL) {
			why = e.name + ": its local header is not where the directory says";
			return false;
		}
		const size_t data = local + 30 + get16(s, local + 26) + get16(s, local + 28);
		if (data + size > s.size()) {
			why = e.name + " runs past the end";
			return false;
		}
		e.data = std::string(s.substr(data, size));
		if (crc32(e.data) != crc) {
			why = e.name + " does not hold its CRC-32";
			return false;
		}
		entries.push_back(std::move(e));
		at += 46 + name_size + extra + comment;
	}
	out = std::move(entries);
	return true;
}

} // namespace lab::zip
