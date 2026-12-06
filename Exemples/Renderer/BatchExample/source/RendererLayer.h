#pragma once

#include <Nebula.h>

class RendererLayer : public Nebula::Layer
{
public:
    RendererLayer();
    ~RendererLayer() override = default;

    virtual void OnAttach() override;
    virtual void OnDetach() override;

    virtual void OnUpdate(Nebula::Timestep ts) override;
    virtual void OnImGuiRender() override;
    virtual void OnEvent(Nebula::Platform::Event& event) override;

public:
    bool OnKeyPressedEvent(Nebula::Platform::KeyPressedEvent& event);

private:
    Nebula::OrthographicCameraController m_CameraController;

    Nebula::Ref<Nebula::Graphics::Device> m_Device;

    Nebula::AssetRef<Nebula::Graphics::Texture2D> m_Stone;
    Nebula::AssetRef<Nebula::Graphics::Texture2D> m_Dirt;
    Nebula::AssetRef<Nebula::Graphics::Texture2D> m_Grass;
    Nebula::AssetRef<Nebula::Graphics::Texture2D> m_Craft;
    Nebula::AssetRef<Nebula::Graphics::Texture2D> m_Deepslate;
    Nebula::AssetRef<Nebula::Graphics::Texture2D> m_Bedrock;
    Nebula::AssetRef<Nebula::Graphics::Texture2D> m_Diamond;
    Nebula::AssetRef<Nebula::Graphics::Texture2D> m_Iron;
    Nebula::AssetRef<Nebula::Graphics::Texture2D> m_Coal;
    Nebula::AssetRef<Nebula::Graphics::Texture2D> m_Rainbow;

    std::vector<Nebula::Ref<Nebula::Graphics::CommandBuffer>> m_CommandBuffers;

    std::array<std::array<Nebula::AssetRef<Nebula::Graphics::Texture2D>, 32>, 32> m_World;

    struct ProfileResult
    {
        const char* Name;
        float Time;
    };

    glm::vec4 m_SquareColor = { 0.2f, 0.3f, 0.8f, 1.0f };

    bool m_ShowImGuiMenuBar = false;
    bool m_ShowEngineSettingsWindow = false;
    bool m_ShowImGuiDebugWindow = false;
};
