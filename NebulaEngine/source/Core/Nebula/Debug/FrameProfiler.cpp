#include "FrameProfiler.h"

namespace Nebula
{
    void FrameProfiler::Tick()
    {
        auto now = std::chrono::steady_clock::now();

        if (!m_Initialized)
        {
            m_LastTime = now;
            m_Initialized = true;
            return;
        }

        double dtMS = std::chrono::duration<double, std::milli>(now - m_LastTime).count();
        m_LastTime = now;

        if (dtMS < 0.0f || dtMS > MAX_VALID_DT_MS)
        {
            return;
        }

        m_Metrics.frameTimeMS = dtMS;
        m_Metrics.instantFPS = 1000.0f / dtMS;

        if (m_SampleCount == WINDOW_SIZE)
        {
            m_RunningSumMS -= m_Samples[m_WriteIndex];
        }
        else
        {
            m_SampleCount++;
        }

        m_Samples[m_WriteIndex] = dtMS;
        m_RunningSumMS += dtMS;
        m_WriteIndex = (m_WriteIndex + 1) % WINDOW_SIZE;

        m_TimeSinceLastUpdateMS += dtMS;
        if (m_TimeSinceLastUpdateMS >= 250.0f && m_SampleCount > 0)
        {
            UpdateAggregateMetrics();
            m_TimeSinceLastUpdateMS = 0.0f;
        }
    }

    void FrameProfiler::UpdateAggregateMetrics()
    {
        double exactSum = 0.0f;
        for (uint32_t i = 0; i < m_SampleCount; i++)
        {
            m_Scratch[i] = m_Samples[i];
            exactSum += m_Samples[i];
        }
        m_RunningSumMS = exactSum;

        double avgFrameTime = m_RunningSumMS / m_SampleCount;
        m_Metrics.averageFPS = 1000.0f / avgFrameTime;

        size_t idx99 = static_cast<size_t>(0.99f * (m_SampleCount - 1));
        size_t idx999 = static_cast<size_t>(0.999f * (m_SampleCount - 1));

        std::nth_element(m_Scratch.begin(), m_Scratch.begin() + idx99, m_Scratch.begin() + m_SampleCount);
        double p99FrameTime = 1000.0f / m_Scratch[idx99];

        std::nth_element(m_Scratch.begin(), m_Scratch.begin() + idx999, m_Scratch.begin() + m_SampleCount);
        double p999FrameTime = 1000.0f / m_Scratch[idx999];

        m_Metrics.onePercentLowFPS = 1000.0f / p99FrameTime;
        m_Metrics.pointOnePercentLowFPS = 1000.0f / p999FrameTime;
    }
}
