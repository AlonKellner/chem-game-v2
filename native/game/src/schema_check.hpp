#pragma once

// The formats' check on a parsed document (Stage 143, GAME_SPEC §13.8): what a loader calls before it reads one
#include "lab/schema.hpp"

#include <nlohmann/json.hpp>

#include <string>

namespace lab::schema {

// `j` against `object`'s keys: false, with `why` the first key refused, `where` its place's path ("items[3]")
bool check(const nlohmann::json &j, const Object &object, std::string &why, const std::string &where = "");

// The formats' descriptions (schema_tables.cpp): by name, and the names in order
const Object *table(std::string_view name);
std::vector<std::string> table_names();

} // namespace lab::schema
