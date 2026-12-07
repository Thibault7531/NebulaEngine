#include "AssetManager.h"

#include <random>
#include <yaml-cpp/yaml.h>

#include "VFS.h"
#include "magic_enum/magic_enum.hpp"
#include "Nebula/CoreSystems/Application/EngineSettings.h"
#include "Nebula/Graphics/Device.h"

namespace Nebula
{
    AssetManager AssetManager::s_AssetManager;

    void AssetManager::SetDevice(Ref<Graphics::Device> device)
    {
        m_Device = device;
        Graphics::Texture::TextureSpecification spec;
        spec.InternalFormat = Graphics::Texture::InternalFormat::RGBA8;
        spec.MinFilter = Graphics::Texture::FilterType::Nearest;
        spec.MagFilter = Graphics::Texture::FilterType::Nearest;
        m_DefaultTexture = m_Device->CreateTexture2D(2, 2, spec);
        std::vector<uint32_t> colors = {
            0xFF000000,
            0xFFFF00FF,
            0xFFFF00FF,
            0xFF000000
        };
        m_DefaultTexture->SetData(colors.data(), sizeof(glm::vec4) * colors.size(), Graphics::Texture::DataFormat::RGBA);
    }

    uint64_t AssetManager::ImportAsset(std::string_view virtualPath)
    {
        std::string pathKey(virtualPath);

        if (auto it = m_VirtualPathToUUID.find(pathKey); it != m_VirtualPathToUUID.end())
        {
            return it->second;
        }

        auto physicalPathOpt = VFS::Resolve(pathKey);
        if (!physicalPathOpt || !std::filesystem::exists(*physicalPathOpt))
        {
            NB_CORE_ERROR("Failed to import asset: File does not exist at virtual path '{}'", virtualPath);
            return 0;
        }

        const std::filesystem::path physicalPath = *physicalPathOpt;
        std::filesystem::path metaPath = physicalPath;
        metaPath += ".meta";

        AssetMetadata metadata;
        if (std::filesystem::exists(metaPath))
        {
            metadata = ReadMetadataFile(metaPath);
            metadata.VirtualPath = pathKey;
        }
        else
        {
            AssetType deducedType = DeducedAssetType(physicalPath);
            if (deducedType == AssetType::None) return 0;

            metadata.UUiD = GenerateUUID();
            metadata.Type = deducedType;
            metadata.VirtualPath = pathKey;
            WriteMetadataFile(metaPath, metadata);
        }

        m_AssetRegistry[metadata.UUiD] = metadata;
        m_VirtualPathToUUID[pathKey] = metadata.UUiD;
        return metadata.UUiD;
    }

    AssetRef<Graphics::Texture2D> AssetManager::GetSVGTexture(AssetHandle<SVGAsset> handle, uint32_t width,
        uint32_t height, const Graphics::Texture::TextureSpecification& spec)
    {
        if (!handle || width == 0 || height == 0) return m_DefaultTexture;

        const uint64_t uuid = ComputeSVGVariantUUID(handle.UUID, width, height);

        {
            std::shared_lock readLock(m_CacheMutex);
            if (auto it = m_AssetCache.find(uuid); it != m_AssetCache.end())
            {
                return AssetRef(dynamic_cast<Graphics::Texture2D*>(it->second));
            }
        }

        AssetRef<SVGAsset> svgAsset = GetAsset<SVGAsset>(handle);
        if (!svgAsset) return m_DefaultTexture;

        std::unique_lock writeLock(m_CacheMutex);
        if (auto it = m_AssetCache.find(uuid); it != m_AssetCache.end())
        {
            return AssetRef(dynamic_cast<Graphics::Texture2D*>(it->second));
        }

        std::vector<uint8_t> rasterizedData = svgAsset->RasterizeSVG(width, height);
        Graphics::Texture::TextureSpecification texSpec = spec;
        texSpec.InternalFormat = Graphics::Texture::InternalFormat::RGBA8;
        AssetRef<Graphics::Texture2D> texture = m_Device->CreateTexture2D(width, height, texSpec);
        texture->SetData(rasterizedData.data(), rasterizedData.size(), Graphics::Texture::DataFormat::RGBA);
        texture->m_UUID = uuid;
        m_AssetCache[uuid] = texture.get();
        return texture;
    }

    void AssetManager::ProcessDeferredAssetDeletions()
    {
        std::scoped_lock lock(m_PendingAssetDeletionsMutex);
        for (auto it = m_PendingAssetDeletions.begin(); it != m_PendingAssetDeletions.end();)
        {
            it->FramesElapsed++;
            if (it->FramesElapsed >= EngineSettingsManager::GetSettings().MaxFramesInFlight)
            {
                delete it->Asset;
                it = m_PendingAssetDeletions.erase(it);
            }
            else
            {
                ++it;
            }
        }
    }

    void AssetManager::NotifyAssetDeletion(Asset* asset)
    {
        {
            std::unique_lock writeLock(m_PendingAssetDeletionsMutex);
            if (asset->GetRefCount() != 0) return;

            if (auto it = m_AssetCache.find(asset->GetUUID()); it != m_AssetCache.end() && it->second == asset)
            {
                m_AssetCache.erase(it);
            }
        }

        std::scoped_lock delLock(m_PendingAssetDeletionsMutex);
        m_PendingAssetDeletions.push_back({ asset, 0 });
    }

    uint64_t AssetManager::GenerateUUID()
    {
        static std::mt19937_64 rng(std::random_device{}());
        uint64_t uuid = 0;
        while (uuid == 0) {
            uuid = rng();
        }
        return uuid;
    }

    uint64_t AssetManager::ComputeSVGVariantUUID(uint64_t baseUUID, uint32_t width, uint32_t height)
    {
        uint64_t variantUUID = baseUUID ^ (static_cast<uint64_t>(width) << 32 | height);
        return variantUUID | (1ULL << 63);
    }

    AssetMetadata AssetManager::ReadMetadataFile(const std::filesystem::path& path)
    {
        std::ifstream stream(path);
        std::stringstream strStream;
        strStream << stream.rdbuf();

        YAML::Node data = YAML::Load(strStream.str());
        AssetMetadata metadata;
        metadata.UUiD = data["UUID"].as<uint64_t>();
        metadata.Type = magic_enum::enum_cast<AssetType>(data["Type"].as<std::string>()).value_or(AssetType::None);

        return metadata;
    }

    void AssetManager::WriteMetadataFile(const std::filesystem::path& path, const AssetMetadata& metadata)
    {
        YAML::Emitter out;
        out << YAML::BeginMap;
        out << YAML::Key << "UUID" << YAML::Value << metadata.UUiD;
        out << YAML::Key << "Type" << YAML::Value << magic_enum::enum_name(metadata.Type);
        out << YAML::EndMap;

        std::ofstream fout(path);
        NB_CORE_ASSERT(fout.is_open(), "Failed to open metadata file for writing!");
        fout << out.c_str();
    }

    AssetType AssetManager::DeducedAssetType(const std::filesystem::path& path)
    {
        std::string extension = path.extension().string();
        if (extension == ".png" || extension == ".jpg" || extension == ".jpeg" || extension == ".bmp" || extension == ".tga")
        {
            return AssetType::Texture2D;
        }
        else if (extension == ".svg")
        {
            return AssetType::SVG;
        }
        else
        {
            NB_CORE_WARN("Could not deduce asset type for file: {}", path.string());
            return AssetType::None;
        }
    }
}
