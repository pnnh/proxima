#pragma once

#include <string>

namespace proxima {
struct PSBookmarkModel {
  std::string URN;
  std::string Url;
  std::string Kind; // directory | file | web
  std::string CreatedAt;
};
} // namespace proxima
