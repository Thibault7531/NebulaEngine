#include "SVGAsset.h"

#include "nanosvgrast.h"

namespace Nebula
{
    std::vector<uint8_t> SVGAsset::RasterizeSVG(uint32_t width, uint32_t height)
    {
        NSVGrasterizer* rasterizer = nsvgCreateRasterizer();
        NSVGimage* image = nsvgParseFromFile(m_Path.string().c_str(), "px", 96);

        std::vector<uint8_t> pixels(width * height * 4);

        nsvgRasterize(rasterizer, image, 0, 0, height/image->height, pixels.data(), width, height, width * 4);

        nsvgDeleteRasterizer(rasterizer);
        nsvgDelete(image);

        return pixels;
    }
}
