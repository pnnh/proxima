#pragma once

#ifdef __cplusplus

extern "C" {
#endif

typedef struct PSFileStruct {
  char *URN{};
  char *Title{};
  char *Name{};
  char *Keywords{};
  char *Description{};
  bool IsDir{};
  bool IsHidden{};
  bool IsIgnore{};
} PSFileStruct;

PSFileStruct *NewPSFileStruct();

void DeletePSFileStruct(PSFileStruct *file);

int list_file(int input);

#ifdef __cplusplus
}

#include "quark/core/types/datetime.h"
#include <chrono>
#include <string>

namespace proxima {
class PSFileModel {
public:
  explicit PSFileModel(std::string title);

  std::string URN;
  std::string Title;
  std::string Name;
  std::string Path;
  std::string Keywords;
  std::string Description;
  bool IsDir{};
  bool IsHidden{};
  bool IsIgnore{};
  quark::PSDatetime CreateTime;
  quark::PSDatetime UpdateTime;
};
} // namespace proxima

#endif
