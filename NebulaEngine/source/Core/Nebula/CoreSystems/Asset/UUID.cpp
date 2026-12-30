#include "UUID.h"

#include <random>

namespace Nebula
{
    UUID::UUID()
    {
        static std::random_device rd;
        static std::seed_seq seed{rd(), rd(), rd(), rd(), rd(), rd(), rd(), rd()};
        static std::mt19937_64 gen(seed);

        std::uniform_int_distribution<uint64_t> dist;
        uuid = dist(gen);
    }

    UUID::UUID(uint64_t uuid)
        : uuid(uuid)
    {
    }
}
