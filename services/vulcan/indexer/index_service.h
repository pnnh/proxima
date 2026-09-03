#pragma once

#include "vulcan.pb.h"

#include <cstdint>
#include <string>

namespace vulcan {

struct UpdateIndexResult {
    bool        success            = false;
    ErrorCode   error_code         = ERROR_CODE_OK;
    std::string message;
    int32_t     indexed_file_count = 0;
};

/// Builds or refreshes the sqlite index for `location_path` (an absolute
/// directory path). Blocks until the directory walk and database write
/// complete. Safe to call concurrently for different (or the same)
/// `location_path` — same-path calls serialize on an internal per-path lock.
UpdateIndexResult UpdateIndex(const std::string& location_path);

} // namespace vulcan
