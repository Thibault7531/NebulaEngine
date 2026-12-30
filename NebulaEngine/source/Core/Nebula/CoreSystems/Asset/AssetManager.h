#pragma once
#include <filesystem>
#include <shared_mutex>

#include "SVGAsset.h"
#include "VFS.h"
#include "Nebula/Graphics/Device.h"
#include "Nebula/Graphics/Texture.h"

namespace Nebula
{
    struct AssetMetadata
    {
        UUID UUiD = 0;
        AssetType Type = AssetType::None;
        std::string VirtualPath;
    };

    class AssetManager
    {
    public:
        AssetManager() = default;

        void SetDevice(Ref<Graphics::Device> device);

        UUID ImportAsset(std::string_view virtualPath);
        template <AssetDerived T>
        AssetRef<T> GetAsset(std::string_view virtualPath, void* spec = nullptr);
        template <AssetDerived T>
        AssetRef<T> GetAsset(AssetHandle<T> handle, void* spec = nullptr);
        AssetRef<Graphics::Texture2D> GetSVGTexture(AssetHandle<SVGAsset> handle, uint32_t width, uint32_t height, const Graphics::Texture::TextureSpecification& spec = {});

        bool IsAssetValid(UUID uuid) { return m_AssetRegistry.find(uuid) != m_AssetRegistry.end(); }

        void ProcessDeferredAssetDeletions();

    private:
        friend class Asset;

        template <AssetDerived T>
        AssetRef<T> LoadAssetFromSource(UUID uuid, AssetType type, void* spec = nullptr);
        void NotifyAssetDeletion(Asset* asset);

    private:
        static UUID ComputeSVGVariantUUID(UUID baseUUID, uint32_t width, uint32_t height);

        static AssetMetadata ReadMetadataFile(const std::filesystem::path& path);
        static void WriteMetadataFile(const std::filesystem::path& path, const AssetMetadata& metadata);

        static AssetType DeducedAssetType(const std::filesystem::path& path);

    private:
        struct PendingAssetDeletion
        {
            Asset* Asset;
            uint32_t FramesElapsed;
        };

        Ref<Graphics::Device> m_Device;

        AssetRef<Graphics::Texture2D> m_DefaultTexture;

        std::unordered_map<UUID, AssetMetadata> m_AssetRegistry;
        std::unordered_map<std::string, UUID> m_VirtualPathToUUID;

        mutable std::shared_mutex m_CacheMutex;
        std::unordered_map<UUID, Asset*> m_AssetCache;

        std::mutex m_PendingAssetDeletionsMutex;
        std::vector<PendingAssetDeletion> m_PendingAssetDeletions;

    public:
        static AssetManager& Get() { return s_AssetManager; }

        static AssetManager s_AssetManager;
    };

    template <AssetDerived T>
    AssetRef<T> AssetManager::LoadAssetFromSource(UUID uuid, AssetType type, void* spec)
    {
        auto it = m_AssetRegistry.find(uuid);
        if (it == m_AssetRegistry.end())
        {
            NB_CORE_ERROR("Failed to load asset: UUID {} not found in registry", uuid);
            return nullptr;
        }

        const AssetMetadata& metadata = it->second;
        auto physicalPathOpt = VFS::Resolve(metadata.VirtualPath);
        if (!physicalPathOpt || !std::filesystem::exists(*physicalPathOpt))
        {
            NB_CORE_ERROR("Failed to load asset: File does not exist at virtual path '{}'", metadata.VirtualPath);
            return nullptr;
        }

        const std::filesystem::path physicalPath = *physicalPathOpt;

        switch (type)
        {
        case AssetType::Texture2D:
            {
                Graphics::Texture::TextureSpecification TexSpec;
                if (spec)
                {
                    TexSpec = *static_cast<Graphics::Texture::TextureSpecification*>(spec);
                }
                AssetRef<T> texture = m_Device->CreateTexture2D(physicalPath, TexSpec).As<T>();
                texture->m_UUID = uuid;
                return texture;
            }

        case AssetType::SVG:
            {
                AssetRef<T> svg = CreateAssetRef<SVGAsset>(physicalPath).As<T>();
                svg->m_UUID = uuid;
                return svg;
            }

        default:
            NB_CORE_ERROR("Failed to load asset: Unsupported asset type for UUID {}", uuid);
            return nullptr;
        }
    }

    template <AssetDerived T>
    AssetRef<T> AssetManager::GetAsset(std::string_view virtualPath, void* spec)
    {
        UUID uuid = ImportAsset(virtualPath);
        if (uuid == 0)
        {
            AssetType deducedType = DeducedAssetType(virtualPath);
            switch (deducedType)
            {
            case AssetType::Texture2D:
                return m_DefaultTexture.As<T>();
            default:
                return nullptr;
            }
        }
        AssetHandle<T> handle = AssetHandle<T>(uuid);
        return GetAsset<T>(handle, spec);
    }

    template <AssetDerived T>
    AssetRef<T> AssetManager::GetAsset(AssetHandle<T> handle, void* spec)
    {
        if (!handle) return nullptr;

        {
            std::shared_lock readLock(m_CacheMutex);
            if (auto it = m_AssetCache.find(handle.uuid); it != m_AssetCache.end())
            {
                return AssetRef<T>(static_cast<T*>(it->second));
            }
        }

        std::unique_lock writeLock(m_CacheMutex);
        if (auto it = m_AssetCache.find(handle.uuid); it != m_AssetCache.end())
        {
            return AssetRef<T>(static_cast<T*>(it->second));
        }

        AssetRef<T> asset = LoadAssetFromSource<T>(handle.uuid, T::GetStaticType(), spec);
        if (asset)
        {
            asset->m_UUID = handle.uuid;
            m_AssetCache.emplace(handle.uuid, asset.get());
        }
        return asset;
    }
}
