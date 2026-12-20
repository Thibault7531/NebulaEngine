#pragma once

#include <glm.hpp>
#include <imgui.h>
#include <ImGuizmo.h>

#include "Nebula.h"
#include "Nebula/CoreSystems/Application/Layer.h"
#include "Nebula/Graphics/Buffers/Framebuffer.h"
#include "Nebula/Renderer/Cameras/EditorCamera.h"
#include "Panels/ContentBrowserPanel.h"
#include "Panels/SceneHierarchyPanel.h"

namespace Nebula {

    class EditorLayer : public Layer {
    public:
        EditorLayer();
        ~EditorLayer() override = default;

        virtual void OnAttach() override;
        virtual void OnDetach() override;

        virtual void OnUpdate(Timestep ts) override;
        virtual void OnEvent(Platform::Event &event) override;
        virtual void OnImGuiRender() override;

        void NewScene();
        void OpenScene();
        void OpenScene(const std::filesystem::path& path);
        void SaveSceneAs();
        void PlayScene();
        void StopScene();

    private:
        void DrawUITitleBar();

        bool OnKeyPressedEvent(const Platform::KeyPressedEvent& event);
        bool OnMouseButtonPressedEvent(const Platform::MouseButtonPressedEvent& event);

    private:
        bool m_MouseCursorChanged = false;

        bool IsViewportFocused = false;
        bool IsViewportHovered = false;
        bool DoesViewportFit = false;
        glm::vec2 m_ViewportPos = { 0.0f, 0.0f };
        glm::vec2 m_ViewportSize = { 1920.0f, 1080.0f };
        Ref<Graphics::Device> m_Device;
        std::vector<Ref<Graphics::Framebuffer>> m_Framebuffers;
        std::vector<Ref<Graphics::CommandBuffer>> m_CommandBuffers;

        EditorCamera m_Camera;

        enum class SceneState
        {
            Edit = 0,
            Play = 1
        };
        SceneState m_SceneState = SceneState::Edit;

        Ref<Scene> m_Scene;
        int m_GizmoOperation = -1;

        // Panels
        SceneHierarchyPanel m_SceneHierarchyPanel;
        ContentBrowserPanel m_ContentBrowserPanel;

        bool IsFirstRender = true;
        std::vector<glm::vec4> m_TitleBarButtons{};

        bool m_ShowEngineSettingsWindow = false;
        bool m_ShowNebulaDebugWindow = false;
        bool m_ShowImGuiDemoWindow = false;

        AssetRef<Graphics::Texture2D> m_PlayIcon;
        AssetRef<Graphics::Texture2D> m_StopIcon;
        AssetRef<Graphics::Texture2D> m_CloseIcon;
        AssetRef<Graphics::Texture2D> m_MaximizeIcon;
        AssetRef<Graphics::Texture2D> m_RestoreIcon;
        AssetRef<Graphics::Texture2D> m_MinimizeIcon;
    };

}
