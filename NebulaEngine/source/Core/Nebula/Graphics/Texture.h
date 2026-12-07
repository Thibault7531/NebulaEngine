#pragma once

#include <filesystem>
#include <glm.hpp>
#include <vector>

#include "Core/RendererAPI.h"
#include "Core/Nebula/CoreSystems/Core/Core.h"
#include "Nebula/CoreSystems/Asset/Asset.h"

namespace Nebula::Graphics
{
    class Texture : public Asset
    {
    public:
        enum class InternalFormat
        {
            None,
            RGB8,
            RGBA8,
            R32I,
            R32UI,
            Depth24Stencil8,
            Depth32Stencil8
        };

        enum class DataFormat
        {
            R,
            RG,
            RGB,
            BGR,
            RGBA,
            BGRA,
            Depth,
            Stencil,
            DepthStencil
        };

        enum class DataType
        {
            UnsignedByte,
            Int,
            UnsignedInt,
            UnsignedInt24_8
        };

        enum class FilterType
        {
            Nearest,
            Linear
        };

        enum class FramebufferSlotType
        {
            Color,
            Depth,
            Stencil,
            DepthStencil
        };

        struct TextureSpecification
        {
            InternalFormat InternalFormat = InternalFormat::RGBA8;
            FilterType MinFilter = FilterType::Linear;
            FilterType MagFilter = FilterType::Linear;

            TextureSpecification() = default;
            TextureSpecification(enum InternalFormat internalFormat)
                : InternalFormat(internalFormat) {}
            TextureSpecification(enum InternalFormat internalFormat, FilterType filter)
                : InternalFormat(internalFormat), MinFilter(filter), MagFilter(filter) {}
            TextureSpecification(enum InternalFormat internalFormat, FilterType minFilter, FilterType magFilter)
                : InternalFormat(internalFormat), MinFilter(minFilter), MagFilter(magFilter) {}

            bool operator==(const TextureSpecification& other) const = default;
        };

        struct TextureImportedData
        {
            std::vector<uint8_t> Data;
            uint32_t Width = 0;
            uint32_t Height = 0;
            InternalFormat InternalFormat = InternalFormat::None;
        };

    public:
        virtual ~Texture() = default;
    };

    class Texture2D : public Texture
    {
    public:
        static AssetType GetStaticType() { return AssetType::Texture2D; }
        virtual AssetType GetAssetType() const override { return GetStaticType(); }

        virtual TextureSpecification GetSpecification() = 0;

        [[nodiscard]] virtual uint32_t GetWidth() const = 0;
        [[nodiscard]] virtual uint32_t GetHeight() const = 0;

        virtual void SetData(void* data, uint32_t size, DataFormat format, DataType dataType = DataType::UnsignedByte) = 0;
        template<typename T>
        std::vector<T> GetData()
        {
            std::vector<uint8_t> rawData = GetRawData();
            std::vector<T> typedData(rawData.size() / sizeof(T));
            memcpy(typedData.data(), rawData.data(), rawData.size());
            return typedData;
        }
        virtual std::vector<uint8_t> GetRawData() = 0;

        virtual bool operator==(const Texture2D& other) const = 0;

    protected:
        static const TextureImportedData ImageTextureImporter(const std::filesystem::path& path);
        static const TextureImportedData SVGTextureImporter(const std::filesystem::path& path, uint32_t width, uint32_t height);
    };
}
