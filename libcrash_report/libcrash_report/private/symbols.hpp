#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

// Internal: turns the output of addr2line and atos into the text of a stack
// frame. Never installed.
namespace crash_report::details {
// The first name mangled by the Itanium C++ ABI ("_Z...") in the text, up to
// the next character no such name contains; empty if there is none.
std::string_view find_mangled_name(std::string_view text);

// The text with its first mangled name replaced by the readable one;
// unchanged if there is none or it is malformed.
std::string demangle(std::string_view text);

// What the tool found out, without the "??" it prints for what it does not
// know: "name at file:line", "name", or empty.
std::string_view clean_location(std::string_view tool_output);

// The readable locations in the output of a tool that prints one line for each
// of count addresses. Empty if it printed another number of lines: which line
// belongs to which address is then unknown.
std::vector<std::string> read_locations(std::string_view tool_output,
                                        std::size_t count);
}  // namespace crash_report::details
