#include "RendererLayer.h"

#include "gtc/type_ptr.hpp"
#include "Nebula/CoreSystems/Application/EngineSettings.h"
#include "Nebula/CoreSystems/Asset/AssetManager.h"
#include "Nebula/Debug/ImGuiDebugWindow.h"

RendererLayer::RendererLayer()
    : Layer{"Renderer2D"}, m_Device{Nebula::Application::Get().GetDevice()}, m_CameraController{16.f/9.f}, m_Position{.6f, .6f, 0.f}
{
}

void RendererLayer::OnAttach()
{
    m_VAO = Nebula::Graphics::VertexArray::Create();
    m_ColorUBO = m_Device->CreateUniformBuffer({
        { Nebula::Graphics::ShaderDataType::Float4, "u_Color" }
    });
    m_RendererUBO = m_Device->CreateUniformBuffer({
        { Nebula::Graphics::ShaderDataType::Matrix4, "u_ViewProjection" },
        { Nebula::Graphics::ShaderDataType::Matrix4, "u_Transform" }
    }, 7);

    float vertices[5 * 4] = {
        -0.5f, -0.5f, 0.0f, 0.0f, 0.0f,
        0.5f, -0.5f, 0.0f, 1.0f, 0.0f,
        0.5f, 0.5f, 0.0f, 1.0f, 1.0f,
        -0.5f, 0.5f, 0.0f, 0.0f, 1.0f
    };

    Nebula::Ref<Nebula::Graphics::VertexBuffer> vbo = m_Device->CreateVertexBuffer(vertices, sizeof(vertices));

    Nebula::Graphics::BufferLayout layout = {
        { Nebula::Graphics::ShaderDataType::Float3, "a_Position" },
        { Nebula::Graphics::ShaderDataType::Float2, "a_TextCoord" }
    };

    vbo->SetLayout(layout);

    m_VAO->AddVertexBuffer(vbo);

    uint32_t indices[2 * 3] = {
        0, 1, 2,
        2, 3, 0
    };

    Nebula::Ref<Nebula::Graphics::IndexBuffer> ibo = m_Device->CreateIndexBuffer(indices, std::size(indices));

    m_VAO->SetIndexBuffer(ibo);

    Nebula::Graphics::VertexLayout vertexLayout = {
        { Nebula::Graphics::ShaderDataType::Float3, "a_Position" },
        { Nebula::Graphics::ShaderDataType::Float2, "a_TextCoord" }
    };
    Nebula::Graphics::BlendState blendState = {};
    blendState.enabled = true;
    blendState.srcColorFactor = Nebula::Graphics::BlendFactor::SourceAlpha;
    blendState.dstColorFactor = Nebula::Graphics::BlendFactor::OneMinusSourceAlpha;
    blendState.srcAlphaFactor = Nebula::Graphics::BlendFactor::SourceAlpha;
    blendState.dstAlphaFactor = Nebula::Graphics::BlendFactor::OneMinusSourceAlpha;

    m_ShaderLibrary.Load(Nebula::Platform::Files::GetResourcesPath() / "assets/Renderer2DExample/shaders/SolidColor.slang");
    Nebula::Graphics::PipelineSpecification solidShaderSpec;
    solidShaderSpec.blendState = blendState;
    solidShaderSpec.framebufferSpec = Nebula::Application::Get().GetMainWindowSwapchain()->GetFramebufferSpecification();
    solidShaderSpec.stages = {
        { Nebula::Graphics::ShaderStage::Vertex, m_ShaderLibrary.Get("SolidColor"), "vertexMain" },
        { Nebula::Graphics::ShaderStage::Fragment, m_ShaderLibrary.Get("SolidColor"), "fragmentMain" }
    };
    m_SolidColorShader = m_Device->CreateShaderPipeline(vertexLayout, solidShaderSpec);
    m_ShaderLibrary.Load(Nebula::Platform::Files::GetResourcesPath() / "assets/Renderer2DExample/shaders/Texture.slang");
    Nebula::Graphics::PipelineSpecification textureShaderSpec;
    textureShaderSpec.blendState = blendState;
    textureShaderSpec.framebufferSpec = Nebula::Application::Get().GetMainWindowSwapchain()->GetFramebufferSpecification();
    textureShaderSpec.stages = {
        { Nebula::Graphics::ShaderStage::Vertex, m_ShaderLibrary.Get("Texture"), "vertexMain" },
        { Nebula::Graphics::ShaderStage::Fragment, m_ShaderLibrary.Get("Texture"), "fragmentMain" }
    };
    m_TextureShader = m_Device->CreateShaderPipeline(vertexLayout, textureShaderSpec);

    Nebula::Graphics::Texture::TextureSpecification textureSpec;
    textureSpec.InternalFormat = Nebula::Graphics::Texture::InternalFormat::RGBA8;
    textureSpec.MinFilter = Nebula::Graphics::Texture::FilterType::Nearest;
    textureSpec.MagFilter = Nebula::Graphics::Texture::FilterType::Nearest;
    m_Texture = Nebula::AssetManager::Get().GetAsset<Nebula::Graphics::Texture2D>("Renderer2DExample://textures/crafting_table_front.png", &textureSpec);
    m_Glass = Nebula::AssetManager::Get().GetAsset<Nebula::Graphics::Texture2D>("Renderer2DExample://textures/glass.png", &textureSpec);
    m_Error = Nebula::AssetManager::Get().GetAsset<Nebula::Graphics::Texture2D>("Renderer2DExample://textures/glas.png", &textureSpec);

    uint32_t maxFramesInFlight = Nebula::Application::Get().GetMainWindowSwapchain()->GetMaxFramesInFlight();
    for (uint32_t i = 0; i < maxFramesInFlight; i++) {
        m_CommandBuffers.push_back(m_Device->GetGraphicsQueue()->CreateCommandBuffer());
    }
}

void RendererLayer::OnDetach()
{
}

void RendererLayer::OnUpdate(Nebula::Timestep ts)
{
    Nebula::Application::Get().GetMainWindowSwapchain()->GetCurrentFrame()->SetClearColors({{.18f, .49f, .6f, 1.f}});

    m_CameraController.OnUpdate(ts);

    if (Nebula::Platform::Input::IsKeyPressed(KeyboardKey::UpArrow)) {
        m_Position += glm::vec3(0.0f, 1.0f, 0.0f) * static_cast<float>(ts);
    }
    if (Nebula::Platform::Input::IsKeyPressed(KeyboardKey::DownArrow)) {
        m_Position -= glm::vec3(0.0f, 1.0f, 0.0f) * static_cast<float>(ts);
    }
    if (Nebula::Platform::Input::IsKeyPressed(KeyboardKey::RightArrow)) {
        m_Position += glm::vec3(1.0f, 0.0f, 0.0f) * static_cast<float>(ts);
    }
    if (Nebula::Platform::Input::IsKeyPressed(KeyboardKey::LeftArrow)) {
        m_Position -= glm::vec3(1.0f, 0.0f, 0.0f) * static_cast<float>(ts);
    }

    for (uint32_t instance = 0; instance < m_RendererUBO->GetInstanceCount(); instance++) m_RendererUBO->SetData(instance, "u_ViewProjection", glm::value_ptr(m_CameraController.GetCamera().getViewProjectionMatrix()));

    const glm::mat4 scale = glm::scale(glm::mat4(1.0f), glm::vec3(0.1f));

    m_ColorUBO->SetData(0, "u_Color", glm::value_ptr(m_Color));

    Nebula::Ref<Nebula::Graphics::CommandBuffer> commandBuffer = m_CommandBuffers[Nebula::Application::Get().GetMainWindowSwapchain()->GetCurrentFrameIndex()];
    commandBuffer->Begin();
    Nebula::Ref<Nebula::Graphics::RenderPass> renderPass = commandBuffer->CreateRenderPass(Nebula::Application::Get().GetMainWindowSwapchain()->GetCurrentFrame(), true);
    renderPass->SetShaderPipeline(m_SolidColorShader);

    for (int i = 0; i < 4; i++)
    {
        glm::vec3 position = m_Position + glm::vec3(0.11f, 0.0f, 0.0f) * static_cast<float>(i);
        glm::mat4 transform = glm::translate(glm::mat4(1.0f), position) * scale;

        m_RendererUBO->SetData(i, "u_Transform", glm::value_ptr(transform));

        renderPass->SetUniformBlock("ColorUBO", m_ColorUBO, 0)
            .SetUniformBlock("RendererUBO", m_RendererUBO, i)
            .DrawArrayIndexed(m_VAO);
    }

    m_RendererUBO->SetData(4, "u_Transform", glm::value_ptr(glm::mat4(1.0f)));

    renderPass->SetShaderPipeline(m_TextureShader)
        .SetUniformBlock("RendererUBO", m_RendererUBO, 4)
        .BindTextureToSlot(m_Texture)
        .DrawArrayIndexed(m_VAO);

    m_RendererUBO->SetData(5, "u_Transform", glm::value_ptr(glm::translate(glm::mat4(1.0f), glm::vec3(-0.25f, -0.25f, 0.0f))));

    renderPass->SetShaderPipeline(m_TextureShader)
        .SetUniformBlock("RendererUBO", m_RendererUBO, 5)
        .BindTextureToSlot(m_Glass)
        .DrawArrayIndexed(m_VAO);

    m_RendererUBO->SetData(6, "u_Transform", glm::value_ptr(glm::translate(glm::mat4(1.0f), glm::vec3(-1.5f, 0.0f, 0.0f))));

    renderPass->SetShaderPipeline(m_TextureShader)
        .SetUniformBlock("RendererUBO", m_RendererUBO, 6)
        .BindTextureToSlot(m_Error)
        .DrawArrayIndexed(m_VAO);

    renderPass->EndRenderPass();
    commandBuffer->End();
    m_Device->GetGraphicsQueue()->SubmitCommandBuffer(commandBuffer);
}

void RendererLayer::OnImGuiRender()
{
    if (m_ShowImGuiMenuBar)
    {
        ImGui::BeginMainMenuBar();
        {
            ImGui::BeginMenu("Nebula Engine", false);
            if (ImGui::BeginMenu("File"))
            {
                if (ImGui::MenuItem("Settings", 0, m_ShowEngineSettingsWindow)) m_ShowEngineSettingsWindow = !m_ShowEngineSettingsWindow;
                ImGui::Separator();
                if (ImGui::MenuItem("Exit")) Nebula::Application::Get().Shutdown();
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Debug"))
            {
                if (ImGui::MenuItem("Show Debug Window", 0, m_ShowImGuiDebugWindow)) m_ShowImGuiDebugWindow = !m_ShowImGuiDebugWindow;
                ImGui::EndMenu();
            }
        }
        ImGui::EndMainMenuBar();
    }

    if (m_ShowEngineSettingsWindow) Nebula::EngineSettingsManager::ShowSettingsWindow(&m_ShowEngineSettingsWindow);
    if (m_ShowImGuiDebugWindow) Nebula::Debug::ShowDebugWindow(&m_ShowImGuiDebugWindow);

    ImGui::Begin("Settings");

    ImGui::ColorEdit4("Square color", glm::value_ptr(m_Color));

    ImGui::End();
}

void RendererLayer::OnEvent(Nebula::Platform::Event& event)
{
    m_CameraController.OnEvent(event);

    Nebula::Platform::EventDispatcher dispatcher(event);
    dispatcher.Dispatch<Nebula::Platform::KeyPressedEvent>(NB_BIND_EVENT_FN(OnKeyPressedEvent));
}

bool RendererLayer::OnKeyPressedEvent(Nebula::Platform::KeyPressedEvent& event)
{
    if (event.GetKeyCode() == KeyboardKey::LeftAlt) m_ShowImGuiMenuBar = !m_ShowImGuiMenuBar;
    return false;
}
