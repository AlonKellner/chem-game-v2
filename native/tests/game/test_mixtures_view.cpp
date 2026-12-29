// Stage 1730: the compendium's Mixtures view (GAME_SPEC §13.27, §13.28, §18 CV3; docs/TDD_1730_MIXTURES_VIEW.md), at a person's pace: the list of the
// named mixtures met, a mixture's page, its card, the ways in and out; and what is not met neither drawn nor told.
#include "reference_hand.hpp"

#include "chemdata/provenance.hpp"
#include "chem/species.hpp"
#include "lab/compendium.hpp"
#include "lab/compendium_page.hpp"
#include "lab/mixtures.hpp"
#include "lab/name_cards.hpp"
#include "lab/tables.hpp"

#include <algorithm>
#include <map>
#include <set>

using namespace refbody;
using nlohmann::json;

namespace {

// a dish with 50 g of water and SALT_G of salt dissolved in it, a jar of chalk
void open_dish(Hand &hand, double salt_g, bool secret = false) {
	json b = { { "format", "chem-bench/2" }, { "grid", { 30, 16 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 }, { "humidity_pct", 0 } } } };
	if (secret) {
		b["limits"] = { { "secret", true } };
	}
	b["items"] = json::array({ { { "id", "dish" }, { "at", { 8, 7 } }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 80 },
			{ "contents", { { "water", { { "g", 50 } } }, { "sodium_chloride_aq", { { "mol", salt_g / 58.44 } } } } } } });
	std::string why;
	hand.ui = lab::Ui::open(b.dump(), why);
	REQUIRE_MESSAGE(hand.ui != nullptr, why);
	hand.pause(0.5);
}

void with_met(Hand &hand, const std::vector<std::string> &mixtures) {
	json j = json::parse(progress_of(many(), {}));
	j["met_mixtures"] = mixtures;
	hand.remember(j.dump());
	hand.pause(0.5);
}

bool chosen(Hand &hand, const std::string &button) { // (its state in the tree: on)
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (e.name == button) {
			return (e.state & lab::a11y::On) != 0;
		}
	}
	return false;
}

void open_mixtures(Hand &hand) {
	hand.press("booknote:tables");
	hand.pause(0.8);
	hand.press("tables:mixtures");
	hand.pause(0.6);
}

// the ids of the mixtures the screen draws (by name, a whole text of the panel or a card) or tells (the tree), from what is DRAWN and TOLD alone
std::set<std::string> shown_mixtures(Hand &hand) {
	std::set<std::string> out;
	const lab::DrawList &list = hand.ui->draw();
	const auto of_the_view = [&](const lab::DrawCommand &c) { // (in the panel or on a name's card: the bench's own writing says "air" of a flask's)
		return (c.x >= 1340.0f && c.x < 1892.0f && c.y > 200.0f && c.y < 1040.0f) ||
				std::any_of(hand.cards.begin(), hand.cards.end(), [&](const lab::Ui::NameCardView &n) { return Box{ n.x, n.y, n.w, n.h }.has(c.x, c.y); });
	};
	for (const lab::mixtures::Mixture &m : lab::mixtures::all()) {
		for (const lab::DrawCommand &c : list.commands) {
			if (c.type == lab::DrawCommand::Text && (c.color & 0xffu) > 0 && of_the_view(c)) {
				const std::string text = list.text.c_str() + c.first;
				if (text == m.everyday || text.find(m.scientific) != std::string::npos) {
					out.insert(m.id);
				}
			}
		}
	}
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		for (const lab::mixtures::Mixture &m : lab::mixtures::all()) {
			if (e.name == "mixtures:" + m.id || e.name == "mixture:" + m.id || e.name == "page:goto:mixture:" + m.id || e.value.find(m.scientific) != std::string::npos) {
				out.insert(m.id);
			}
		}
	}
	return out;
}

// how strongly WORD, a whole text, is written in the panel (0: not there; the bench's health has an "air" of its own)
int row_alpha(Hand &hand, const std::string &word) {
	const lab::DrawList &list = hand.ui->draw();
	for (const lab::DrawCommand &c : list.commands) {
		if (c.type == lab::DrawCommand::Text && c.x >= 1340.0f && c.x < 1892.0f && c.y > 200.0f && word == list.text.c_str() + c.first) {
			return static_cast<int>(c.color & 0xffu);
		}
	}
	return 0;
}

std::string cv3(Hand &hand, const std::set<std::string> &shown) {
	lab::compendium::Memory memory;
	for (const std::string &id : hand.ui->met_mixtures()) {
		memory.meet_mixture(id);
	}
	const std::vector<std::string> ids(shown.begin(), shown.end());
	return lab::compendium::check_CV3(memory, ids);
}

// nothing of the panel's is drawn outside it: every text that begins in it ends in it
void within_panel(Hand &hand) {
	const lab::DrawList &list = hand.ui->draw();
	for (const lab::DrawCommand &c : list.commands) {
		if (c.type != lab::DrawCommand::Text || c.x < 1340.0f || c.x >= 1892.0f || c.y < 92.0f || c.y > 1040.0f) { // (right of it the handles, under it the view's buttons)
			continue;
		}
		const std::string text = list.text.c_str() + c.first;
		const auto face = static_cast<lab::typeset::Face>(c.w >= 1.0f ? static_cast<int>(c.w) - 1 : 0);
		const float right = c.x + static_cast<float>(lab::typeset::width(text, c.h, face));
		CHECK_MESSAGE(right <= 1892.75f, text << " ends at " << right);
		CHECK_MESSAGE(c.y + 0.25f * c.h <= 1012.75f, text << " at " << c.y);
	}
}

} // namespace

TEST_CASE("mixtures view: at a person's pace, a dish of salt water handled puts brine and air in the list and nothing else; before it the list is empty; a weak solution adds no brine, a secret bench's dish nothing (CV3) (Stage 1730)") {
	struct Case {
		double salt_g;
		bool secret;
		std::set<std::string> after;
	};
	for (const Case &c : { Case{ 6.0, false, { "air", "brine" } }, Case{ 0.5, false, { "air" } }, Case{ 6.0, true, {} } }) {
		INFO("salt ", c.salt_g, " g, secret ", c.secret);
		Hand hand;
		open_dish(hand, c.salt_g, c.secret);
		open_mixtures(hand);
		CHECK(shown_mixtures(hand).empty());
		CHECK(hand.alpha_of("none met yet: handle a vessel that holds one") > 200);
		// each row that comes, comes over frames, watched from before the press (SM1)
		std::map<std::string, std::vector<int>> strength;
		float x = 0.0f, y = 0.0f;
		REQUIRE(hand.seen("item:dish", x, y)); // (the panel open beside it)
		hand.glide(x, y, 0.4);
		for (int k = 0; k < 44; ++k) {
			hand.held = k >= 1 && k < 4; // (the press and its release)
			hand.frame();
			for (const char *word : { "brine", "air" }) {
				strength[word].push_back(row_alpha(hand, word));
			}
		}
		for (const auto &[word, a] : strength) {
			for (size_t k = 1; k < a.size(); ++k) {
				CHECK_MESSAGE(std::abs(a[k] - a[k - 1]) <= 64, word << " frame " << k << ": " << a[k - 1] << " to " << a[k]);
			}
			const auto between = std::count_if(a.begin(), a.end(), [](int v) { return v > 0 && v < 255; });
			CHECK_MESSAGE(a.front() == 0, word << " stood before the press");
			CHECK_MESSAGE((between >= 4) == (c.after.count(word) != 0), word << ": " << between << " frames between none and whole");
		}
		const std::set<std::string> shown = shown_mixtures(hand);
		CHECK(shown == c.after);
		CHECK(cv3(hand, shown).empty());
		CHECK((hand.alpha_of("none met yet: handle a vessel that holds one") > 200) == c.after.empty());
		std::set<std::string> bad = shown;
		bad.insert("limewater");
		CHECK(cv3(hand, bad).rfind("CV3", 0) == 0);
	}
}

TEST_CASE("mixtures view: at a person's pace, a row opens the mixture's page, a component there its own page, and back comes to the mixture, then to the mixtures' list (Stage 1730)") {
	Hand hand;
	with_met(hand, { "brine", "air" });
	open_mixtures(hand);
	hand.press("mixtures:brine");
	hand.pause(0.6);
	CHECK(hand.ui->compendium_page() == "mixture:brine");
	CHECK(hand.alpha_of("WHAT IS IN IT") > 200);
	CHECK(hand.alpha_of("HOW MUCH") > 200);
	CHECK(hand.alpha_of("PROPERTIES") <= 0); // (one heading over its numbers, not two)
	CHECK(hand.alpha_of("Compendium: mixtures you have met (2)") > 200); // (where "back" goes)
	CHECK(hand.alpha_of("solute") > 200);
	CHECK(hand.alpha_of("solvent") > 200);
	within_panel(hand);
	CHECK(cv3(hand, shown_mixtures(hand)).empty());
	hand.press("page:goto:sodium_chloride");
	hand.pause(0.5);
	CHECK(hand.ui->compendium_page() == "sodium_chloride");
	CHECK(hand.alpha_of("Compendium: brine") > 200); // (where "back" goes, said)
	CHECK(chosen(hand, "tables:mixtures")); // (the view it was come to from)
	CHECK_FALSE(chosen(hand, "tables:compounds"));
	CHECK(hand.seen("page:goto:mixture:brine")); // (and the way back in: the mixtures it is in)
	CHECK(shown_mixtures(hand) == std::set<std::string>{ "brine" });
	hand.press("page:back");
	hand.pause(0.5);
	CHECK(hand.ui->compendium_page() == "mixture:brine");
	hand.press("page:back");
	hand.pause(0.6);
	CHECK(hand.ui->compendium_page().empty());
	CHECK(hand.seen("mixtures:brine"));
	CHECK(hand.seen("mixtures:air"));
	within_panel(hand);
	// from a component's page the view's button goes to its list, and the compounds' to theirs
	hand.press("mixtures:brine");
	hand.pause(0.5);
	hand.press("page:goto:sodium_chloride");
	hand.pause(0.5);
	hand.press("tables:mixtures");
	hand.pause(0.6);
	CHECK(hand.ui->compendium_page().empty());
	CHECK(hand.seen("mixtures:brine"));
	hand.press("mixtures:brine");
	hand.pause(0.5);
	hand.press("page:goto:sodium_chloride");
	hand.pause(0.5);
	hand.press("tables:compounds");
	hand.pause(0.6);
	CHECK(hand.ui->compendium_page().empty());
	CHECK(hand.seen("compendium:search"));
	hand.press("tables:mixtures");
	hand.pause(0.6);
	// the panel's button from a mixture's page: its list; the compounds' button: theirs
	hand.press("mixtures:air");
	hand.pause(0.5);
	within_panel(hand);
	hand.press("tables:mixtures");
	hand.pause(0.6);
	CHECK(hand.seen("mixtures:air"));
	hand.press("mixtures:air");
	hand.pause(0.5);
	hand.press("tables:compounds");
	hand.pause(0.6);
	CHECK(hand.seen("compendium:search"));
	CHECK(hand.ui->compendium_page().empty());
}

TEST_CASE("compendium page: at a person's pace, the line beside \"back\" names where back goes, and the button lit is the list behind it: an element's page from a compound's, a compound's from its list, an element's from the periodic table (Stage 1730)") {
	Hand hand;
	with_met(hand, {});
	hand.press("booknote:tables");
	hand.pause(0.8);
	hand.press("tables:compounds");
	hand.pause(0.6);
	const std::string row = hand.ui->compendium_rows().front();
	hand.press("compendium:open:" + row);
	hand.pause(0.6);
	const std::string compound = hand.ui->compendium_page();
	REQUIRE_FALSE(compound.empty());
	const auto starts_so = [&](const std::string &what) { return hand.ui->draw().text.find(what) != std::string::npos; };
	CHECK(starts_so("Compendium: compounds you have met ("));
	std::string element;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		element = element.empty() && e.name.rfind("element:", 0) == 0 && e.x >= 1340.0f && e.x + e.w < 1900.0f ? e.name : element;
	}
	REQUIRE_FALSE(element.empty());
	hand.press(element);
	hand.pause(0.6);
	REQUIRE(hand.ui->compendium_page() == element);
	lab::cards::Content content;
	REQUIRE(lab::cards::content_of("name:" + compound, lab::builtin_table(), content));
	CHECK_MESSAGE(hand.alpha_of("Compendium: " + content.label) > 200, content.label);
	CHECK_FALSE(starts_so("Compendium: elements"));
	CHECK(chosen(hand, "tables:compounds"));
	hand.press("page:back");
	hand.pause(0.6);
	CHECK(hand.ui->compendium_page() == compound);
	hand.press("tables:elements");
	hand.pause(0.8);
	std::string slot; // (an open one: its element met)
	for (const lab::Ui::PtableSlotView &v : hand.ui->periodic_table()) {
		slot = slot.empty() && v.open ? "ptable:" + std::to_string(v.z) : slot;
	}
	REQUIRE_FALSE(slot.empty());
	hand.press(slot);
	hand.pause(0.6);
	REQUIRE(hand.ui->compendium_page().rfind("element:", 0) == 0);
	CHECK(hand.alpha_of("Compendium: elements") > 200);
	CHECK(chosen(hand, "tables:elements"));
	hand.press("page:back");
	hand.pause(0.6);
	CHECK(hand.ui->compendium_page().empty());
}

TEST_CASE("mixtures view: at a person's pace, a rest on a mixture's name opens its card, a name in it its component's; a click on the name opens its page and pins nothing (Stage 1730)") {
	Hand hand;
	with_met(hand, { "brine" });
	open_mixtures(hand);
	float x = 0.0f, y = 0.0f;
	REQUIRE(hand.seen("mixture:brine", x, y));
	hand.glide(x, y, 0.5);
	hand.pause(1.0);
	const auto shown = [&](const std::string &name) {
		return std::any_of(hand.cards.begin(), hand.cards.end(), [&](const lab::Ui::NameCardView &c) { return c.open && c.name == name; });
	};
	REQUIRE(shown("mixture:brine"));
	CHECK(hand.alpha_of("a mix") > 0);
	hand.click();
	hand.pause(0.6);
	CHECK(hand.ui->compendium_page() == "mixture:brine");
	for (const lab::Ui::NameCardView &c : hand.cards) {
		CHECK_FALSE((c.open && c.pinned));
	}
}

TEST_CASE("mixtures view: at a person's pace, a component's name on a mixture's card opens that component's card, and a click on it its page (Stage 1730)") {
	Hand hand;
	with_met(hand, { "brine" });
	open_mixtures(hand);
	const auto shown = [&](const std::string &name) {
		return std::any_of(hand.cards.begin(), hand.cards.end(), [&](const lab::Ui::NameCardView &c) { return c.open && c.name == name; });
	};
	float x = 0.0f, y = 0.0f;
	REQUIRE(hand.seen("mixture:brine", x, y));
	hand.glide(x, y, 0.5);
	hand.pause(1.0);
	REQUIRE(shown("mixture:brine"));
	REQUIRE(hand.seen("name:sodium_chloride", x, y));
	hand.glide(x, y, 0.4);
	hand.pause(1.0);
	CHECK(shown("mixture:brine")); // (the card it stands on stays)
	CHECK(shown("name:sodium_chloride"));
	hand.click();
	hand.pause(0.6);
	CHECK(hand.ui->compendium_page() == "sodium_chloride");
}

TEST_CASE("mixtures view: at a person's pace, the notebook opened on its reference with the mixtures chosen in the panel shows the same list, and a row there opens its page (Stage 1730)") {
	Hand hand;
	with_met(hand, { "brine" });
	open_mixtures(hand);
	hand.press("booknote:clock"); // (the clock's menu has the notebook)
	hand.press("notebook");
	hand.pause(0.8);
	hand.press("notebook:tab:reference");
	hand.pause(0.8);
	CHECK(hand.alpha_of("Mixtures you have met (1)") > 200);
	CHECK_FALSE(hand.seen("notebook:ref:mixtures")); // (the old strip has no entry for it)
	hand.press("mixtures:brine");
	hand.pause(0.6);
	CHECK(hand.ui->compendium_page() == "mixture:brine");
	CHECK(hand.alpha_of("WHAT IS IN IT") > 200);
	CHECK(hand.alpha_of("Compendium: mixtures you have met (1)") > 200);
	hand.press("page:back"); // (where its line says)
	hand.pause(0.6);
	CHECK(hand.ui->compendium_page().empty());
	CHECK(hand.alpha_of("Mixtures you have met (1)") > 200);
	CHECK(hand.seen("mixtures:brine"));
	hand.press("mixtures:brine");
	hand.pause(0.6);
	hand.press("notebook:ref:reactions");
	hand.pause(0.6);
	hand.press("notebook:ref:compendium"); // (its strip's list: the compounds', not the mixture kept behind)
	hand.pause(0.6);
	CHECK(hand.ui->compendium_page().empty());
	CHECK(hand.seen("compendium:search"));
}

TEST_CASE("mixtures view: at a person's pace, a mixture's page left by another of the panel's buttons is shut: \"compounds\" and \"mixtures\" show their lists after it, and the calculator's \"compounds\" too (Stage 1730)") {
	for (const std::string from : { "mixtures:brine", "page:goto:sodium_chloride" }) {
		for (const std::string by : { "tables:reactions", "tables:densities" }) {
			for (const std::string to : { "tables:compounds", "tables:mixtures" }) {
				INFO(from, ", ", by, ", ", to);
				Hand hand;
				with_met(hand, { "brine" });
				open_mixtures(hand);
				hand.press("mixtures:brine");
				hand.pause(0.6);
				if (from != "mixtures:brine") {
					hand.press(from);
					hand.pause(0.6);
				}
				REQUIRE_FALSE(hand.ui->compendium_page().empty());
				hand.press(by);
				hand.pause(0.6);
				hand.press(to);
				hand.pause(0.6);
				CHECK(hand.ui->compendium_page().empty());
				CHECK(chosen(hand, to));
				CHECK(hand.seen(to == "tables:compounds" ? "compendium:search" : "mixtures:brine"));
				hand.press("tables:compounds"); // (nor is it kept for later)
				hand.pause(0.6);
				CHECK(hand.ui->compendium_page().empty());
				CHECK(hand.seen("compendium:search"));
			}
		}
	}
	Hand hand;
	with_met(hand, { "brine" });
	open_mixtures(hand);
	hand.press("mixtures:brine");
	hand.pause(0.6);
	hand.press("booknote:clock");
	hand.press("notebook");
	hand.pause(0.8);
	hand.press("notebook:tab:calculator");
	hand.pause(0.6);
	hand.press("notebook:calc:compendium");
	hand.pause(0.8);
	CHECK(hand.ui->compendium_page().empty());
	CHECK(chosen(hand, "tables:compounds"));
}

TEST_CASE("mixtures view: a mixture's page going to the mixtures' list fades as it was, and no other list shows in its place in any frame, in the panel and in the notebook (SM1) (Stage 1730)") {
	for (const bool notebook : { false, true }) {
		for (const std::string by : { "page:back", "tables:mixtures" }) {
			if (notebook && by != "page:back") {
				continue; // (the notebook's strip has no entry for it)
			}
			INFO("notebook ", notebook, ", ", by);
			Hand hand;
			with_met(hand, { "brine" });
			open_mixtures(hand);
			if (notebook) {
				hand.press("booknote:clock");
				hand.press("notebook");
				hand.pause(0.8);
				hand.press("notebook:tab:reference");
				hand.pause(0.8);
				hand.press("booknote:tables"); // (shut: the notebook alone)
				hand.pause(0.8);
			}
			hand.press("mixtures:brine");
			hand.pause(0.8);
			float x = 0.0f, y = 0.0f;
			REQUIRE(hand.seen(by, x, y));
			hand.glide(x, y, 0.4);
			int was = hand.alpha_of("WHAT IS IN IT"), between = 0;
			REQUIRE(was > 200);
			hand.held = true;
			hand.frame();
			hand.held = false;
			for (int k = 0; k < 40; ++k) {
				hand.frame();
				const int now = std::max(0, hand.alpha_of("WHAT IS IN IT"));
				CHECK_MESSAGE(std::abs(now - was) <= 64, "frame " << k << ": " << was << " to " << now);
				between += now > 0 && now < 200 ? 1 : 0;
				was = now;
				const std::string text = hand.ui->draw().text;
				for (const char *other : { "Compounds you have met", "Compendium: periodic table", "Compendium: compounds" }) {
					CHECK_MESSAGE(text.find(other) == std::string::npos, "frame " << k << ": " << other);
				}
			}
			CHECK(was == 0);
			CHECK(between >= 4);
			CHECK(hand.seen("mixtures:brine"));
		}
	}
}

TEST_CASE("mixtures view: at a person's pace, limewater's page, none of its numbers a source's, names its one source and says of none that it is missing (PG1) (Stage 1730)") {
	Hand hand;
	with_met(hand, { "limewater" });
	open_mixtures(hand);
	hand.press("mixtures:limewater");
	hand.pause(0.6);
	CHECK(hand.ui->compendium_page() == "mixture:limewater");
	const std::string text = hand.ui->draw().text;
	CHECK(hand.alpha_of("SOURCES") > 200);
	CHECK(text.find("1. National Institute of Standards and Technology (2024)") != std::string::npos);
	CHECK(text.find("sources were not given") == std::string::npos);
	CHECK(hand.alpha_of("HOW MUCH") <= 0);
	within_panel(hand);
}

TEST_CASE("mixtures view: at a person's pace, a trackpad's two fingers and the wheel over the list leave the bench behind the panel where it is (Stage 1730)") {
	Hand hand;
	open_dish(hand, 5.0);
	with_met(hand, { "brine" });
	open_mixtures(hand);
	float x = 0.0f, y = 0.0f, ax = 0.0f, ay = 0.0f;
	REQUIRE(hand.ui->locate("item:dish", x, y));
	for (const float down : { 400.0f, 700.0f }) { // (by the row, and on the empty panel)
		hand.glide(1600.0f, down, 0.4);
		for (int k = 0; k < 10; ++k) {
			hand.ui->pan(6.0f, 12.0f);
			hand.frame();
		}
		hand.ui->zoom(hand.x, hand.y, 1.1f);
		hand.pause(0.4);
		REQUIRE(hand.ui->locate("item:dish", ax, ay));
		CHECK(ax == doctest::Approx(x));
		CHECK(ay == doctest::Approx(y));
	}
	hand.glide(700.0f, 300.0f, 0.4); // (over the bench they move it: the check sees)
	hand.ui->pan(0.0f, 40.0f);
	hand.pause(0.4);
	REQUIRE(hand.ui->locate("item:dish", ax, ay));
	CHECK(std::fabs(ay - y) > 5.0f);
}

TEST_CASE("mixtures view: another progress loaded with a mixture's page open, or a component's come to from it, shuts it where the mixture is not met, and keeps it where it is (CV3) (Stage 1730)") {
	for (const bool component : { false, true }) {
		for (const bool still : { false, true }) {
			INFO("component ", component, ", still met ", still);
			Hand hand;
			with_met(hand, { "brine", "air" });
			open_mixtures(hand);
			hand.press("mixtures:brine");
			hand.pause(0.6);
			if (component) {
				hand.press("page:goto:sodium_chloride");
				hand.pause(0.6);
			}
			const std::string was = hand.ui->compendium_page();
			with_met(hand, still ? std::vector<std::string>{ "brine" } : std::vector<std::string>{ "air" });
			CHECK(hand.ui->compendium_page() == (still ? was : std::string()));
			CHECK(chosen(hand, "tables:mixtures"));
			if (!still) {
				CHECK(shown_mixtures(hand) == std::set<std::string>{ "air" });
				CHECK(hand.seen("mixtures:air"));
			}
		}
	}
}

TEST_CASE("mixtures view: Tab's way: a row is told in words, and Enter on it opens its page; an unmet one is not in the tree and opens nothing (CV3) (Stage 1730)") {
	Hand hand;
	with_met(hand, { "brine" });
	open_mixtures(hand);
	std::string said;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		said = e.name == "mixtures:brine" ? e.label + ": " + e.value : said;
		CHECK_MESSAGE(e.name.find("limewater") == std::string::npos, e.name);
	}
	CHECK(said.find("sodium chloride") != std::string::npos);
	CHECK(said.find("solution") != std::string::npos);
	hand.ui->focus("mixtures:brine");
	CHECK(hand.ui->focused() == "mixtures:brine");
	hand.ui->key(lab::Ui::KeyEnter);
	hand.pause(0.6);
	CHECK(hand.ui->compendium_page() == "mixture:brine");
	CHECK_FALSE(hand.seen("mixtures:limewater"));
}

TEST_CASE("mixtures view: the panel's change to the mixtures and from them is a fade, no frame's jump (SM1) (Stage 1730)") {
	Hand hand;
	with_met(hand, { "brine" });
	hand.press("booknote:tables");
	hand.pause(0.8);
	hand.press("tables:compounds");
	hand.pause(0.8);
	const std::string title = "Mixtures you have met (1)";
	for (const bool in : { true, false }) {
		float x = 0.0f, y = 0.0f;
		REQUIRE(hand.seen(in ? "tables:mixtures" : "tables:densities", x, y));
		hand.glide(x, y, 0.4);
		hand.held = true;
		hand.frame();
		hand.held = false;
		std::vector<int> a{ std::max(0, hand.alpha_of(title)) };
		for (int k = 0; k < 40; ++k) {
			hand.frame();
			a.push_back(std::max(0, hand.alpha_of(title)));
		}
		int between = 0;
		for (size_t k = 1; k < a.size(); ++k) {
			CHECK_MESSAGE(std::abs(a[k] - a[k - 1]) <= 64, "in " << in << " frame " << k << ": " << a[k - 1] << " to " << a[k]);
			between += a[k] > 0 && a[k] < 255 ? 1 : 0;
		}
		CHECK_MESSAGE(between >= 4, "in " << in << ": from " << a.front() << " to " << a.back());
		CHECK((a.back() == 255) == in);
	}
}

TEST_CASE("mixtures view: every row's page has each of its numbers sourced (PG1), its components are the row's own, and a limit that is the game's choice is left off; the reverse index gives a substance in any of its states (Stage 1730)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	std::string why;
	const auto sources = chemdata::read_sources(pupil::read("data/sources.json"), chemdata::OFFICIAL, why);
	REQUIRE_MESSAGE(sources != nullptr, why);
	lab::page::Works works;
	REQUIRE_MESSAGE(lab::page::read_works(pupil::read("data/references.json"), works, why), why);
	lab::compendium::Memory memory;
	for (const lab::mixtures::Mixture &m : lab::mixtures::all()) {
		INFO(m.id);
		lab::page::MixturePage p;
		REQUIRE(lab::page::mixture_page(table, sources.get(), works, m.id, p));
		CHECK(lab::page::check_PG1(p.facts, works).empty());
		CHECK(p.works.size() == m.source.size());
		memory.meet_mixture(m.id);
	}
	const auto facts = [&](const char *id) {
		lab::page::MixturePage p;
		REQUIRE(lab::page::mixture_page(table, sources.get(), works, id, p));
		return p;
	};
	const lab::page::MixturePage brine = facts("brine"), lime = facts("limewater"), air = facts("air");
	REQUIRE(brine.facts.size() == 1);
	CHECK(brine.facts[0].value == "3.5 % by mass");
	CHECK(lime.facts.empty()); // (nine tenths of the certificate's is the game's own choice: the rule says it, no number claims a source)
	CHECK(lime.left_off.size() == 1);
	REQUIRE(air.facts.size() == 5); // nitrogen, oxygen, carbon dioxide; argon; the traces' sum
	CHECK(air.facts[0].value == "78.1 % of its molecules");
	CHECK(air.facts[3].label.find("argon") != std::string::npos);
	for (const size_t k : { size_t{ 3 }, size_t{ 4 } }) { // (what is said to be left out is left out of the lab's air, not of the lab: it has helium, hydrogen and methane)
		CHECK_MESSAGE(air.facts[k].label.find("(not in the lab's air)") != std::string::npos, air.facts[k].label);
	}
	CHECK(table.has(table.find("helium")));
	CHECK(lab::mixtures::find("air")->rule.find("this lab has not") == std::string::npos);
	lab::page::MixturePage none;
	CHECK_FALSE(lab::page::mixture_page(table, sources.get(), works, "sodium_chloride", none));
	const auto in = [&](const char *species) {
		std::set<std::string> out;
		for (const lab::mixtures::Mixture *m : lab::compendium::mixtures_with(table, memory, species)) {
			out.insert(m->id);
		}
		return out;
	};
	CHECK(in("water") == std::set<std::string>{ "brine", "limewater" });
	CHECK(in("ice") == std::set<std::string>{ "brine", "limewater" });
	CHECK(in("oxygen") == std::set<std::string>{ "air" });
	CHECK(in("copper").empty());
	CHECK(lab::compendium::mixtures_with(table, lab::compendium::Memory{}, "water").empty()); // (none met, none told)
}
