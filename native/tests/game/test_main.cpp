#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include "lab/ui.hpp"
// (Stage 1773) the older cards' tests read a vessel's card by its name and rows: the debug "facts" on for them all; the
// tests of the layers-bar card turn it off for their own screens (set_card_facts(false))
static const bool card_facts_for_the_older_tests = (lab::Ui::set_card_facts_default(true), true);
