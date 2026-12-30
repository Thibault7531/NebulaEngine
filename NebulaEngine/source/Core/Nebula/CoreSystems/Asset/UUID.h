#pragma once

namespace Nebula
{
    class UUID
    {
    public:
        UUID();
        UUID(uint64_t uuid);

        operator uint64_t() const { return uuid; }

    public:
        uint64_t uuid;
    };

    inline std::string format_as(const UUID& uuid)
    {
        return std::to_string(uuid.uuid);
    }
}

namespace std
{

    template<>
    struct hash<Nebula::UUID>
    {
        size_t operator()(const Nebula::UUID& uuid) const
        {
            return hash<uint64_t>()(uuid.uuid);
        }
    };

}