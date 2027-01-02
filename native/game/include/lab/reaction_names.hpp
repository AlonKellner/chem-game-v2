#pragma once

#include <string>
#include <string_view>
#include <vector>

// A reaction's simple name (Stage 1867, GAME_SPEC §13.24 "Its name"; data/reaction_names.json), as a substance has its everyday
// one (lab/names.hpp): "Chalk and acid", "Rusting", "Table salt dissolving". Each of data/reactions.json's has one for each way
// it can run, at most NAME_CHARS long and none twice, and beside it the textbook's word for what it is ("precipitation").
namespace lab {

struct ReactionSign;

inline constexpr size_t REACTION_NAME_CHARS = 28;

// one way of a reaction, or of a kind of them
struct ReactionWay {
	std::string name; // empty: it does not run so
	std::string term; // the textbook's word
	bool step = false; // a mere step (an acid giving up its hydrogen, a gas dissolving): names a sign only where all in it are
};
struct ReactionName {
	std::string reaction; // data/reactions.json's id
	ReactionWay forward, back;
	std::string why_back; // (Stage 1990) why it runs backward: its own, or its kind's; why forward, data/reactions.json's "explain"
	ReactionWay kind_forward, kind_back; // what sort it is, no substance named: what a bench that hides its products may say
	const ReactionWay &way(bool backward) const { return backward ? back : forward; }
	const ReactionWay &kind(bool backward) const { return backward ? kind_back : kind_forward; }
};
const std::vector<ReactionName> &reaction_names();
// REACTION's, by its id; null where data/reaction_names.json has none (a table loaded in play may hold others)
const ReactionName *reaction_name_of(std::string_view reaction);

// a sign's (a net of reactions): of the reaction that names it (ReactionSign::main), the way it runs; where the bench hides its
// products its kind's alone. Empty where that reaction has none
ReactionWay name_of(const ReactionSign &sign, bool products_hidden);

} // namespace lab
