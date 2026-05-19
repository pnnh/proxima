#include "filemagic.h"
#include "gravity/desktop/services/filemagic/filemagic.h"

std::string kepler::KPFileMagic::DetectMimeType(const std::string& filePath) {
    return proxima::common::MTDetectMimeType(filePath);
}
