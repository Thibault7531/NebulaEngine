#pragma once

#include <filesystem>

#include "Asset.h"

namespace Nebula
{
    class SVGAsset : public Asset
    {
    public:
        static constexpr AssetType GetStaticType() { return AssetType::SVG; }
        virtual AssetType GetAssetType() const override { return GetStaticType(); }

        SVGAsset(const std::filesystem::path& path)
            : m_Path{path} {}

        std::vector<uint8_t> RasterizeSVG(uint32_t width, uint32_t height);

    private:
        std::filesystem::path m_Path;
    };
}
