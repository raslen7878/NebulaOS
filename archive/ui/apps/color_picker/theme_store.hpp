#pragma once

#include <string>

#include "nebula/sys/common.hpp"
#include "nebula/ui.hpp"

namespace nebula {
namespace theme_store {

// Default location of the persisted theme. Change this single constant if the
// system uses a different config root.
extern const char* const kDefaultPath;

// Writes the theme as a small key=value text file. Creates the parent
// directory if it is missing.
sys::Status save(const Theme& theme, const std::string& path = kDefaultPath);

// Reads the theme file. Unknown keys are ignored and missing keys keep the
// value already present in `theme`, so a partial or older file stays usable.
sys::Status load(Theme& theme, const std::string& path = kDefaultPath);

// True when the file exists and is readable.
bool exists(const std::string& path = kDefaultPath);

} // namespace theme_store
} // namespace nebula
