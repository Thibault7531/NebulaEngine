#pragma once

#include "../Core/Timestep.h"
#include "Nebula/Graphics/Enums.h"

#include "Platform/Nebula/CoreSystems/Core/PlatformUtils.h"
#include "Platform/Nebula/CoreSystems/Graphics/GraphicsAPI.h"

namespace Nebula
{
    namespace Graphics
    {
        enum class VSyncMode;
    }

    struct EngineSettings
    {
        Platform::GraphicsAPI GraphicsAPI = Platform::GraphicsAPI::Vulkan;
        Graphics::VSyncMode VSyncMode = Graphics::VSyncMode::Adaptive;
        uint8_t MaxFramesInFlight = 3;
    };

    class EngineSettingsManager
    {
    public:
        static EngineSettings& GetSettings() { return s_Settings; }
        static void ShowSettingsWindow(bool* p_open = nullptr);

        static void SerializeSettings();
        static void DeserializeSettings();

    private:
        static void LoadDefaultSettings();
        static void LoadDefaultGraphicsAPI();

    private:
        static EngineSettings s_Settings;
        static EngineSettings s_NewSettings;
        static bool s_NeedsRestart;
    };
}
