#include "EngineSettings.h"

#include <yaml-cpp/yaml.h>
#include <magic_enum/magic_enum.hpp>

#include "Application.h"
#include "imgui.h"

namespace Nebula
{
    void EngineSettingsManager::ShowSettingsWindow(bool* p_open)
    {
        ImGui::Begin("Engine Settings", p_open);
        {
            FrameProfiler& profiler = Application::Get().GetFrameProfiler();

            ImGui::Text("Frame Time: %.2f ms", profiler.GetMetrics().frameTimeMS);
            ImGui::Text("FPS: %.2f", profiler.GetMetrics().averageFPS);
            ImGui::Separator();
            if (s_NeedsRestart)
            {
                ImGui::TextColored(ImVec4(1.f, 0.f, 0.f, 1.f), "Settings changed! Restart the engine to apply changes.");
                ImGui::Separator();
            }
            if (ImGui::BeginCombo("Graphics API", magic_enum::enum_name(s_NewSettings.GraphicsAPI).data()))
            {
                for (auto api : magic_enum::enum_values<Platform::GraphicsAPI>())
                {
                    if (!Platform::Graphics::isGraphicsAPISupported(api)) continue;

                    bool isSelected = (s_Settings.GraphicsAPI == api);
                    if (ImGui::Selectable(magic_enum::enum_name(api).data(), isSelected))
                    {
                        s_NewSettings.GraphicsAPI = api;
                        s_NeedsRestart = true;
                    }
                    if (isSelected) ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }
            if (ImGui::BeginCombo("VSync Mode", magic_enum::enum_name(s_Settings.VSyncMode).data()))
            {
                for (auto mode : magic_enum::enum_values<Graphics::VSyncMode>())
                {
                    if (mode == Graphics::VSyncMode::Inherit) continue;
                    bool isSelected = (s_Settings.VSyncMode == mode);
                    if (ImGui::Selectable(magic_enum::enum_name(mode).data(), isSelected))
                    {
                        s_Settings.VSyncMode = mode;
                        s_NewSettings.VSyncMode = mode;
                    }
                    if (isSelected) ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }
            if (ImGui::SliderInt("Max Frames in Flight", reinterpret_cast<int*>(&s_NewSettings.MaxFramesInFlight), 1, 3))
            {
                s_NeedsRestart = true;
            }
        }
        ImGui::End();
    }

    void EngineSettingsManager::SerializeSettings()
    {
        static const std::filesystem::path settingsPath = Platform::Files::GetUserDataPath() / "EngineSettings.yaml";

        YAML::Emitter out;
        out << YAML::BeginMap;
        {
            out << YAML::Key << "GraphicsAPI" << YAML::Value << magic_enum::enum_name(s_NewSettings.GraphicsAPI).data();
            out << YAML::Key << "EnableVSync" << YAML::Value << magic_enum::enum_name(s_NewSettings.VSyncMode).data();
            out << YAML::Key << "MaxFramesInFlight" << YAML::Value << s_NewSettings.MaxFramesInFlight;
        }
        out << YAML::EndMap;

        std::ofstream fout(settingsPath);
        NB_CORE_ASSERT(fout.is_open(), "Failed to open engine settings file!");
        fout << out.c_str();
    }

    void EngineSettingsManager::DeserializeSettings()
    {
        static const std::filesystem::path settingsPath = Platform::Files::GetUserDataPath() / "EngineSettings.yaml";

        if (!std::filesystem::exists(settingsPath))
        {
            LoadDefaultSettings();
            SerializeSettings();
            return;
        }

        std::ifstream stream(settingsPath);
        std::stringstream strStream;
        strStream << stream.rdbuf();

        YAML::Node data = YAML::Load(strStream.str());

        NB_CORE_INFO("Engine settings loaded from file: {0}", settingsPath.string());

        if (data["GraphicsAPI"])
        {
            s_Settings.GraphicsAPI = magic_enum::enum_cast<Platform::GraphicsAPI>(data["GraphicsAPI"].as<std::string>()).value_or(Platform::GraphicsAPI::Vulkan);

            if (!Platform::Graphics::isGraphicsAPISupported(s_Settings.GraphicsAPI))
                LoadDefaultGraphicsAPI();
        }
        else
            LoadDefaultGraphicsAPI();
        NB_CORE_INFO("\tGraphics API: {0}", magic_enum::enum_name(s_Settings.GraphicsAPI).data());

        if (data["EnableVSync"])
            s_Settings.VSyncMode = magic_enum::enum_cast<Graphics::VSyncMode>(data["EnableVSync"].as<std::string>()).value_or(Graphics::VSyncMode::Adaptive);
        NB_CORE_INFO("\tVSync Mode: {0}", magic_enum::enum_name(s_Settings.VSyncMode).data());

        if (data["MaxFramesInFlight"])
            s_Settings.MaxFramesInFlight = data["MaxFramesInFlight"].as<uint8_t>();
        NB_CORE_INFO("\tMax Frames in Flight: {0}", s_Settings.MaxFramesInFlight);

        memcpy(&s_NewSettings, &s_Settings, sizeof(EngineSettings));
    }

    void EngineSettingsManager::LoadDefaultSettings()
    {
        LoadDefaultGraphicsAPI();

        s_Settings.VSyncMode = Graphics::VSyncMode::Adaptive;
        s_Settings.MaxFramesInFlight = 3;
    }

    void EngineSettingsManager::LoadDefaultGraphicsAPI()
    {
#ifdef NB_PLATFORM_MACOS
        s_Settings.GraphicsAPI = Platform::GraphicsAPI::Metal3;
#else
        s_Settings.GraphicsAPI = Platform::GraphicsAPI::Vulkan;
#endif
    }

    EngineSettings EngineSettingsManager::s_Settings;
    EngineSettings EngineSettingsManager::s_NewSettings;
    bool EngineSettingsManager::s_NeedsRestart = false;
}
