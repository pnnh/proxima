#pragma once

#include "vulcan.pb.h"

#include <string>
#include <vector>

namespace vulcan {

/// Maximum number of results returned by a single Search call. Configurable
/// constant referenced by spec.md FR-008.
constexpr int kMaxSearchResults = 200;

struct SearchQuery {
    std::string location_path;
    std::string sub_dir;
    std::string keyword;
    std::string sort_by;    // "name" | "size" | "modified" | "kind"; default "name"
    bool        ascending = true;
};

struct SearchQueryResult {
    bool                          success           = false;
    ErrorCode                     error_code        = ERROR_CODE_OK;
    std::string                   message;
    std::vector<SearchResultItem> items;
    bool                          has_more          = false;
    bool                          index_in_progress = false;
};

/// Searches the sqlite index previously built by UpdateIndex(). Read-only,
/// safe to call concurrently with itself and with UpdateIndex().
SearchQueryResult Search(const SearchQuery& query);

} // namespace vulcan
