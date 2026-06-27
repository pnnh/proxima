#include "svg_converter.h"
#include "unicode_utils.h"

#include <lunasvg.h>
#include <spdlog/spdlog.h>

#include <cstdio>
#include <fstream>

namespace vulcan {

#ifdef _WIN32
static void writePngToFile(void* closure, void* data, int size)
{
    fwrite(data, 1, static_cast<size_t>(size), static_cast<FILE*>(closure));
}
#endif

bool ConvertSvgToPng(const std::string& source_path,
                     const std::string& dest_path,
                     int                width,
                     int                height,
                     std::string&       out_error)
{
#ifdef _WIN32
    // Windows file APIs interpret std::string as the system ANSI codepage (e.g. GBK),
    // but gRPC delivers paths as UTF-8. Use wide paths to open files correctly.
    std::ifstream ifs(Utf8ToWide(source_path).c_str(),
                      std::ios::binary | std::ios::ate);
    if (!ifs.is_open()) {
        out_error = "Failed to open SVG: " + source_path;
        return false;
    }
    const auto sz = static_cast<std::size_t>(ifs.tellg());
    ifs.seekg(0, std::ios::beg);
    std::string svg_data(sz, '\0');
    if (!ifs.read(svg_data.data(), static_cast<std::streamsize>(sz))) {
        out_error = "Failed to read SVG: " + source_path;
        return false;
    }
    auto doc = lunasvg::Document::loadFromData(svg_data.c_str(), sz);
#else
    auto doc = lunasvg::Document::loadFromFile(source_path);
#endif
    if (!doc) {
        out_error = "Failed to load SVG: " + source_path;
        return false;
    }

    auto bitmap = doc->renderToBitmap(width, height);
    if (bitmap.isNull()) {
        out_error = "SVG render failed: " + source_path;
        return false;
    }

#ifdef _WIN32
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, Utf8ToWide(dest_path).c_str(), L"wb") != 0 || !fp) {
        out_error = "Cannot write dest: " + dest_path;
        return false;
    }
    const bool written = bitmap.writeToPng(writePngToFile, fp);
    fclose(fp);
    if (!written) {
        out_error = "PNG write failed: " + dest_path;
        return false;
    }
#else
    if (!bitmap.writeToPng(dest_path)) {
        out_error = "PNG write failed: " + dest_path;
        return false;
    }
#endif

    spdlog::debug("[vulcan] SVG->PNG: {} -> {}", source_path, dest_path);
    return true;
}

} // namespace vulcan
