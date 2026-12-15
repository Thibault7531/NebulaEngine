#include <Nebula.h>

#include <Nebula/CoreSystems/Core/EntryPoint.h>

#include "EditorLayer.h"
#include "Nebula/CoreSystems/Application/Application.h"
#include "Nebula/CoreSystems/Asset/VFS.h"
#include "Platform/Nebula/CoreSystems/Windows/Window.h"

namespace Nebula {

    class NebulaEditor : public Application
    {
    public:
        NebulaEditor()
            : Application({ .Title = "NebulaEditor", .Style = Platform::WindowStyle::BorderlessInteractive})
        {
            NB_INFO("Launching Nebula Editor");

            VFS::Mount("NebulaEditor://", Nebula::Platform::Files::GetResourcesPath() / "assets" / NB_PLATFORM_APP_NAME);
            m_EditorLayer = new EditorLayer();

            if (!std::filesystem::exists(Platform::Files::GetUserDataPath() / "imgui.ini"))
            {
                ImGui::LoadIniSettingsFromDisk((Platform::Files::GetResourcesPath() / "assets" / NB_PLATFORM_APP_NAME / "DefaultDocking.ini").string().c_str());
            }

            PushLayer(m_EditorLayer);
        }
        ~NebulaEditor() override
        {
            NB_INFO("Closing Nebula Editor");

            PopLayer(m_EditorLayer);
            delete m_EditorLayer;
        };

    private:
        Layer* m_EditorLayer;
    };

    Application* CreateApplication()
    {
        return new NebulaEditor();
    }

}
