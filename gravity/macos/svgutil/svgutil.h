#pragma once

#include <string>
#include "gravity/export.h"

namespace kepler {
    class MTAPI KPSvgConverter {
    public:
        /// Convert an SVG file to a 128×128 PNG thumbnail.
        /// @param svgFilePath  Absolute path to the source SVG file.
        /// @param pngFilePath  Absolute path where the PNG should be written.
        /// @return 0 on success, 1 on failure.
        static int RenderSvgToPng(const std::string &svgFilePath,
                                  const std::string &pngFilePath);
    };
}
