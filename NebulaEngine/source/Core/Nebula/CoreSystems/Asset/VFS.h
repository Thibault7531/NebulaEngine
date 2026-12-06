#pragma once

#include <filesystem>
#include <unordered_map>

namespace Nebula
{
    class VFS
    {
    public:
        static void Mount(std::string_view prefix, const std::filesystem::path& path)
        {
            std::string key(prefix);
            if (!key.ends_with("://")) key += "://";
            s_Mounts[std::move(key)] = std::filesystem::weakly_canonical(path);
        }

        static std::optional<std::filesystem::path> Resolve(std::string_view virtualPath)
        {
            size_t separator = virtualPath.find("://");
            if (separator == std::string_view::npos) return std::nullopt;

            std::string_view prefix = virtualPath.substr(0, separator + 3);
            std::string_view relativePath = virtualPath.substr(separator + 3);

            if (auto it = s_Mounts.find(std::string(prefix)); it != s_Mounts.end())
            {
                return (it->second / std::filesystem::path(relativePath)).lexically_normal();
            }
            return std::nullopt;
        }

        static std::optional<std::string> ToVirtualPath(const std::filesystem::path& path)
        {
            auto canonical = std::filesystem::weakly_canonical(path);
            for (const auto& [prefix, root] : s_Mounts)
            {
                auto rel = canonical.lexically_relative(root);
                if (!rel.empty() && !rel.native().starts_with(".."))
                {
                    return prefix + rel.generic_string();
                }
            }
            return std::nullopt;
        }
    private:
        static inline std::unordered_map<std::string, std::filesystem::path> s_Mounts;
    };
}
