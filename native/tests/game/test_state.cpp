// (Stage 177, GAME_SPEC §13 Save and load, §18 D6; docs/TDD_177_DECLARED_STATE.md) The lab's state declared once:
// saves made before it still load, to the lab they held.
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <fstream>
#include <sstream>
#include <string>

namespace {

using json = nlohmann::json;

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

// a chem-save/1 save, as the game wrote it before Stage 177, and the digest of the lab it held
struct Old {
	const char *file;
	const char *digest;
};
const Old OLD[] = {
	{ "native/tests/data/saves/chem-save-1/demo_1.json", "d8be22cae26da01d1011902fcb2507f6cdc1c65717e54a527cbda37db991c61b" }, // the demo saved after its first command
	{ "native/tests/data/saves/chem-save-1/demo_25.json", "58c279d5baca7ffcd76c6eb0fc24cc6ad93bd0a0ecc5a54bd32baaab23cdce7f" }, // the demo near its end
	{ "bench/states/t1_expulsion_rounding.json", "84eabd85da3f173b37b9196b060c4d37230044ecb3f0454b81e205074615cac9" }, // (Stage 12) a save of fifteen species
};

} // namespace

TEST_CASE("state: a save from before Stage 177 loads to the lab it held, and saved again loads to the same (Stage 177)") {
	for (const Old &old : OLD) {
		CAPTURE(old.file);
		std::string why;
		const std::string text = read(old.file);
		auto lab = lab::Lab::load(text, why);
		REQUIRE_MESSAGE(lab != nullptr, why);
		CHECK(lab->digest() == old.digest);
		auto again = lab::Lab::load(lab->save(), why); // as it saves now
		REQUIRE_MESSAGE(again != nullptr, why);
		CHECK(again->digest() == lab->digest());
		CHECK(again->save() == lab->save());
	}
}
