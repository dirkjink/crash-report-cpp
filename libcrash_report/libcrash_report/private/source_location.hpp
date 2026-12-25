#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Internal to libcrash_report/posix/: from addresses to the source code. One
// implementation per operating system. Never installed.
namespace crash_report::details {
// One text for each address, in the same order: "<function> at <file>:<line>"
// for the instruction there, "<function>" without debug information, empty if
// nothing is known. The file is named without its directory. All addresses at
// once, because on macOS every call starts programs.
std::vector<std::string> find_source_locations(
    const std::vector<std::uintptr_t>& addresses);
}  // namespace crash_report::details
