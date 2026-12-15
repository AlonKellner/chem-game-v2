#pragma once

#include "chemdata/tables.hpp"

#include <nlohmann/json.hpp>

#include <string>

// What the loader's sources share (Stage 478): a refusal, a file's text and its JSON.
namespace chemdata::detail {

using json = nlohmann::json;

[[noreturn]] void fail(const std::string &file, const std::string &message);
bool has(const Files &files, const char *name);
std::string text_of(const Files &files, const std::string &name); // refused where there is none
json load(const Files &files, const char *name, const char *format);
// a table's cell as a number, read in the classic locale whatever the program's is (a host's locale must not move a
// set read in play from the build's); refused where it is none
double number(const std::string &cell);

// the media of a set whose species are read and whose table is made (media.cpp)
chem::optics::MediaDef read_media(const Files &files, const TableSet &set);

} // namespace chemdata::detail
