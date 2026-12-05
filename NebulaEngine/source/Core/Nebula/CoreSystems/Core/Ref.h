#pragma once

#include <atomic>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <type_traits>
#include <utility>

namespace Nebula
{
    class RefCounted
    {
    public:
        virtual ~RefCounted() = default;

        uint32_t GetRefCount() const { return m_RefCount.load(std::memory_order_relaxed); }

    protected:
        template <typename T> friend class Ref;

        void IncRef() const
        {
            m_RefCount.fetch_add(1, std::memory_order_relaxed);
        }

        void DecRef() const
        {
            if (m_RefCount.fetch_sub(1, std::memory_order_acq_rel) == 1)
            {
                delete this;
            }
        }

    private:
        mutable std::atomic<uint32_t> m_RefCount{ 0 };
    };

    template <typename T>
    class Ref
    {
    public:
        Ref() = default;
        Ref(std::nullptr_t) {}

        explicit Ref(T* ptr)
            : m_Ptr(ptr)
        {
            if (m_Ptr) m_Ptr->IncRef();
        }

        Ref(const Ref& other)
            : m_Ptr(other.m_Ptr)
        {
            if (m_Ptr) m_Ptr->IncRef();
        }

        Ref(Ref&& other) noexcept
            : m_Ptr(std::exchange(other.m_Ptr, nullptr)) {}

        template <typename U, typename = std::enable_if_t<std::is_convertible_v<U*, T*>>>
        Ref(const Ref<U>& other)
            : m_Ptr{other.get()}
        {
            if (m_Ptr) m_Ptr->IncRef();
        }

        ~Ref()
        {
            if (m_Ptr) m_Ptr->DecRef();
        }

        Ref& operator=(const Ref& other)
        {
            if (this != &other)
            {
                if (m_Ptr) m_Ptr->DecRef();
                m_Ptr = other.m_Ptr;
                if (m_Ptr) m_Ptr->IncRef();
            }
            return *this;
        }

        Ref& operator=(Ref&& other)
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
        bool operator==(const Ref& ref) const { return m_Ptr == ref.m_Ptr; }
        bool operator!=(const Ref& ref) const { return m_Ptr != ref.m_Ptr; }

        template <typename To>
        Ref<To> As() const
        {
            if (!m_Ptr) return nullptr;

            if constexpr (std::is_base_of_v<To, T>)
            {
                return Ref<To>(m_Ptr);
            }
            else
            {
                return Ref<To>(static_cast<To*>(m_Ptr));
            }
        }

        template <typename To>
        Ref<To> As()
        {
            if (!m_Ptr) return nullptr;

            if constexpr (std::is_base_of_v<To, T>)
            {
                return Ref<To>(m_Ptr);
            }
            else
            {
                return Ref<To>(static_cast<To*>(m_Ptr));
            }
        }

    private:
        T* m_Ptr = nullptr;
    };

    template<typename T, typename ... Args>
    constexpr Ref<T> CreateRef(Args&& ... args)
    {
        T* obj = new T(std::forward<Args>(args)...);
        return Ref<T>(obj);
    }
}

namespace std
{
    template <typename T>
    struct hash<Nebula::Ref<T>>
    {
        size_t operator()(const Nebula::Ref<T>& ref) const
        {
            return std::hash<T*>()(ref.get());
        }
    };
}
