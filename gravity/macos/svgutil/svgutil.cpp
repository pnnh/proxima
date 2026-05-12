#include "svgutil.h"
#include "gravity/desktop/services/svgutil/svgutil.h"

int kepler::KPSvgConverter::RenderSvgToPng(const std::string& svgFilePath,
                                           const std::string& pngFilePath) {
    return proxima::common::MTSvgToPng(svgFilePath, pngFilePath);
}
