#pragma once
#include "UUID.h"

namespace Nebula
{
    enum class AssetType : uint32_t
    {
        None = 0,
        Texture2D = 1,
        SVG = 2,
    };

    class Asset;

    template <typename T>
    concept AssetDerived = std::derived_from<T, Asset> && requires
    {
        { T::GetStaticType() } -> std::same_as<AssetType>;
    };

    class Asset
    {
    public:
        virtual ~Asset() = default;

        UUID GetUUID() const { return m_UUID; }
        virtual AssetType GetAssetType() const = 0;
        uint32_t GetRefCount() const { return m_RefCount.load(std::memory_order::relaxed); }

    protected:
        friend class AssetManager;
        template <AssetDerived T> friend class AssetRef;

        void IncRef()
        {
            m_RefCount.fetch_add(1, std::memory_order::relaxed);
        }

        void DecRef()
        {
            if (m_RefCount.fetch_sub(1, std::memory_order_acq_rel) == 1)
            {
                OnZeroRefCount();
            }
        }

        void OnZeroRefCount();

    private:
        UUID m_UUID = 0;
        mutable std::atomic<uint32_t> m_RefCount{ 0 };
    };

    template <AssetDerived T>
    struct AssetHandle
    {
        UUID uuid = 0;

        constexpr AssetHandle() = default;
        constexpr explicit AssetHandle(UUID uuid) : uuid(uuid) {}

        constexpr bool IsValid() const { return uuid != 0; }
        constexpr explicit operator bool() const { return IsValid(); }
        constexpr auto operator<=>(const AssetHandle& other) const = default;
    };

    template <AssetDerived T>
    class AssetRef
    {
    public:
        AssetRef() = default;
        AssetRef(std::nullptr_t) {}

        explicit AssetRef(T* ptr)
            : m_Ptr{ptr}
        {
            if (m_Ptr) m_Ptr->IncRef();
        }

        AssetRef(const AssetRef& other)
            : m_Ptr{other.m_Ptr}
        {
            if (m_Ptr) m_Ptr->IncRef();
        }

        AssetRef(AssetRef&& other)
            : m_Ptr{std::exchange(other.m_Ptr, nullptr)} {}

        template <typename U> requires std::convertible_to<U*, T*>
        AssetRef(const AssetRef<U>& other)
            : m_Ptr{other.get()}
        {
            if (m_Ptr) m_Ptr->IncRef();
        }

        ~AssetRef()
        {
            if (m_Ptr) m_Ptr->DecRef();
        }

        AssetRef& operator=(const AssetRef& other)
        {
            if (this != &other)
            {
                if (m_Ptr) m_Ptr->DecRef();
                m_Ptr = other.m_Ptr;
                if (m_Ptr) m_Ptr->IncRef();
            }
            return *this;
        }

        AssetRef& operator=(AssetRef&& other)
        {
            if (this != &other)
            {
                if (m_Ptr) m_Ptr->DecRef();
                m_Ptr = std::exchange(other.m_Ptr, nullptr);
            }
            return *this;
        }

        T* get() const { return m_Ptr; }
        void reset(T* ptr = nullptr)
        {
            if (m_Ptr) m_Ptr->DecRef();
            m_Ptr = ptr;
            if (m_Ptr) m_Ptr->IncRef();
        }
        T* operator->() const { return m_Ptr; }
        T& operator*() const { return *m_Ptr; }
        explicit operator bool() const { return m_Ptr != nullptr; }
        bool operator==(const AssetRef& other) const { return m_Ptr == other.m_Ptr; }
        bool operator!=(const AssetRef& other) const { return m_Ptr != other.m_Ptr; }

        template <typename To>
        AssetRef<To> As() const
        {
            if (!m_Ptr) return nullptr;

            if constexpr (std::derived_from<T, To>)
            {
                return AssetRef<To>(m_Ptr);
            }
            else
            {
                return AssetRef<To>(reinterpret_cast<To*>(m_Ptr));
            }
        }

        template <typename To>
        AssetRef<To> As()
        {
            if (!m_Ptr) return nullptr;

            if constexpr (std::derived_from<T, To>)
            {
                return AssetRef<To>(m_Ptr);
            }
            else
            {
                return AssetRef<To>(reinterpret_cast<To*>(m_Ptr));
            }
        }

    private:
        T* m_Ptr = nullptr;
    };

    template <AssetDerived T, typename... Args>
    AssetRef<T> CreateAssetRef(Args&&... args)
    {
        return AssetRef<T>(new T(std::forward<Args>(args)...));
    }
}
