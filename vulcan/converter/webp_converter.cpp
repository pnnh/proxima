#include "webp_converter.h"
#include "unicode_utils.h"

#include <webp/decode.h>
#include <png.h>
#include <spdlog/spdlog.h>

#include <cstdio>
#include <fstream>
#include <vector>

namespace vulcan {

bool ConvertWebPToPng(const std::string& source_path,
                      const std::string& dest_path,
                      std::string&       out_error)
{
    // Read source file into memory.
    // On Windows use wide path so UTF-8 paths (e.g. Chinese filenames) open correctly.
#ifdef _WIN32
    std::ifstream ifs(Utf8ToWide(source_path).c_str(), std::ios::binary | std::ios::ate);
#else
    std::ifstream ifs(source_path, std::ios::binary | std::ios::ate);
#endif
    if (!ifs.is_open()) {
        out_error = "Cannot open source: " + source_path;
        return false;
    }
    const auto sz = static_cast<std::size_t>(ifs.tellg());
    ifs.seekg(0, std::ios::beg);
    std::vector<uint8_t> data(sz);
    if (!ifs.read(reinterpret_cast<char*>(data.data()),
                  static_cast<std::streamsize>(sz))) {
        out_error = "Failed to read: " + source_path;
        return false;
    }

    // Decode WebP → RGBA
    int width = 0, height = 0;
    uint8_t* rgba = WebPDecodeRGBA(data.data(), data.size(), &width, &height);
    if (!rgba) {
        out_error = "WebP decode failed: " + source_path;
        return false;
    }

    // Write RGBA → PNG via libpng
    FILE* fp = nullptr;
#if defined(_WIN32)
    if (_wfopen_s(&fp, Utf8ToWide(dest_path).c_str(), L"wb") != 0 || !fp) {
#else
    fp = fopen(dest_path.c_str(), "wb");
    if (!fp) {
#endif
        WebPFree(rgba);
        out_error = "Cannot write dest: " + dest_path;
        return false;
    }

    png_structp png  = png_create_write_struct(PNG_LIBPNG_VER_STRING,
                                                nullptr, nullptr, nullptr);
    png_infop   info = png ? png_create_info_struct(png) : nullptr;

    if (!png || !info) {
        if (png) png_destroy_write_struct(&png, nullptr);
        fclose(fp);
        WebPFree(rgba);
        out_error = "libpng init failed";
        return false;
    }

    if (setjmp(png_jmpbuf(png))) {
        png_destroy_write_struct(&png, &info);
        fclose(fp);
        WebPFree(rgba);
        out_error = "PNG write error (longjmp)";
        return false;
    }

    png_init_io(png, fp);
    png_set_IHDR(png, info,
                 static_cast<png_uint_32>(width),
                 static_cast<png_uint_32>(height),
                 8, PNG_COLOR_TYPE_RGBA,
                 PNG_INTERLACE_NONE,
                 PNG_COMPRESSION_TYPE_DEFAULT,
                 PNG_FILTER_TYPE_DEFAULT);
    png_write_info(png, info);

    const int stride = width * 4;
    for (int y = 0; y < height; ++y)
        png_write_row(png, rgba + y * stride);

    png_write_end(png, nullptr);
    png_destroy_write_struct(&png, &info);
    fclose(fp);
    WebPFree(rgba);

    spdlog::debug("[vulcan] WebP->PNG: {} -> {}", source_path, dest_path);
    return true;
}

} // namespace vulcan
