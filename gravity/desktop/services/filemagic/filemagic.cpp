#include "filemagic.h"
#include <magic.h>

std::string proxima::common::MTDetectMimeType(const std::string& filePath) {
    magic_t magic = magic_open(MAGIC_MIME_TYPE);
    if (!magic) return "";
    
    // Try system magic database first, fall back to libmagic's built-in
    const char* dbPath = "/usr/share/misc/magic";
    if (magic_load(magic, dbPath) != 0) {
        if (magic_load(magic, nullptr) != 0) {
            magic_close(magic);
            return "";
        }
    }
    
    const char* result = magic_file(magic, filePath.c_str());
    std::string mimeType = result ? result : "";
    magic_close(magic);
    return mimeType;
}
