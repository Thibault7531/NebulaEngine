#include "Texture.h"

#include "stb_image.h"

namespace Nebula::Graphics
{
    const Texture::TextureImportedData Texture2D::ImageTextureImporter(const std::filesystem::path& path)
    {
        TextureImportedData textureData;

        int width, height, channels;
        stbi_set_flip_vertically_on_load(1);
        stbi_uc* data = nullptr;
        data = stbi_load(path.string().c_str(), &width, &height, &channels, 4);
        NB_CORE_ASSERT(data, "Failed to load image!");

        textureData.Data.assign(data, data + (width * height * 4));
        textureData.Width = width;
        textureData.Height = height;
        textureData.InternalFormat = InternalFormat::RGBA8;

        stbi_image_free(data);

        return textureData;
    }

    const Texture::TextureImportedData Texture2D::SVGTextureImporter(const std::filesystem::path& path, uint32_t width,
        uint32_t height)
    {

    }
}
