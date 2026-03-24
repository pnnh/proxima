#include "svgutil.h"
#include "common/services/svgutil/svgutil.h"

int kepler::SvgConverter::RenderSvgToPng(const std::string& svgFilePath,
                                         const std::string& pngFilePath) {
    return proxima::common::MTSvgToPng(svgFilePath, pngFilePath);
}
