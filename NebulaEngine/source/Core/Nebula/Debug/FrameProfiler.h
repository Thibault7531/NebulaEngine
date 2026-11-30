#pragma once
#include "Nebula/CoreSystems/Core/Timestep.h"

namespace Nebula
{
    class FrameProfiler
    {
    public:
        static constexpr uint32_t WINDOW_SIZE = 1000;
        static constexpr double MAX_VALID_DT_MS = 250.0f;

        struct Metrics
        {
            double frameTimeMS;
            double instantFPS;
            double averageFPS;
            double onePercentLowFPS;
            double pointOnePercentLowFPS;
        };

        void Tick();
        const Metrics& GetMetrics() const { return m_Metrics; }
        Timestep GetFrameTime() const { return Timestep(m_Metrics.frameTimeMS / 1000.0f); }

    private:
        void UpdateAggregateMetrics();

    private:
        std::chrono::steady_clock::time_point m_LastTime;
        bool m_Initialized;

        std::array<double, WINDOW_SIZE> m_Samples{};
        std::array<double, WINDOW_SIZE> m_Scratch{};
        uint32_t m_WriteIndex = 0;
        uint32_t m_SampleCount = 0;
        double m_RunningSumMS = 0.0f;
        double m_TimeSinceLastUpdateMS = 0.0f;

        Metrics m_Metrics{};
    };
}
