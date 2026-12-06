#include "Metal3Swapchain.h"

#include "Metal3Queue.h"
#include "Nebula/CoreSystems/Application/EngineSettings.h"
#include "QuartzCore/CAMetalLayer.hpp"

namespace Nebula::Graphics
{
    Metal3Swapchain::Metal3Swapchain(Device* device, Ref<Surface> surface, VSyncMode vsyncMode, const FramebufferSpecification& framebufferSpec, uint32_t swapchainTextureIndex)
        : m_Device{static_cast<Metal3Device*>(device)}, m_Surface{surface}, m_VSyncMode{vsyncMode}, m_FramebufferSpec{framebufferSpec}, m_SwapchainTextureIndex{swapchainTextureIndex}
    {
        CheckFormatCompatibility();
        
        surface->SetDevice(nullptr, m_Device->GetMetalDevice(), nullptr);
        m_MetalLayer = static_cast<CA::MetalLayer*>(surface->GetSurface());
        m_MetalLayer->setDisplaySyncEnabled(vsyncMode == VSyncMode::On || vsyncMode == VSyncMode::Adaptive);
        m_MaxFramesInFlight = EngineSettingsManager::GetSettings().MaxFramesInFlight;
        m_FramesInFlight = std::min(m_MaxFramesInFlight, static_cast<uint32_t>(m_MetalLayer->maximumDrawableCount()));
        m_MetalDrawables.resize(m_FramesInFlight);
        m_Framebuffers.resize(m_FramesInFlight);
        m_InFlightFences.resize(m_FramesInFlight);
        for (uint32_t i = 0; i < m_FramesInFlight; i++)
        {
            m_InFlightFences[i] = m_Device->GetMetalDevice()->newSharedEvent();
            m_InFlightFences[i]->setSignaledValue(1);
        }
    }

    void Metal3Swapchain::SetVSyncMode(VSyncMode mode)
    {
        m_VSyncMode = mode;
        m_EffectiveVSyncMode = (mode == VSyncMode::Inherit) ? EngineSettingsManager::GetSettings().VSyncMode : mode;
        m_MetalLayer->setDisplaySyncEnabled(m_EffectiveVSyncMode == VSyncMode::On || m_EffectiveVSyncMode == VSyncMode::Adaptive);
    }

    void Metal3Swapchain::Resize(uint32_t width, uint32_t height)
    {
        m_FramebufferSpec.width = width;
        m_FramebufferSpec.height = height;
        m_MetalLayer->setDrawableSize(CGSize{static_cast<CGFloat>(width), static_cast<CGFloat>(height)});
    }

    void Metal3Swapchain::NewFrame()
    {
        if (m_VSyncMode == VSyncMode::Inherit && m_EffectiveVSyncMode != EngineSettingsManager::GetSettings().VSyncMode)
        {
            SetVSyncMode(VSyncMode::Inherit);
        }

        m_InFlightFences[m_CurrentFrameIndex]->waitUntilSignaledValue(1, UINT64_MAX);

        m_MetalDrawables[m_CurrentFrameIndex] = m_MetalLayer->nextDrawable();
        MTL::Texture* texture = m_MetalDrawables[m_CurrentFrameIndex]->texture();
        AssetRef<Metal3Texture2D> nbTexture = CreateAssetRef<Metal3Texture2D>(m_Device->GetMetalDevice(), texture->width(), texture->height(), texture, m_FramebufferSpec.AttachmentSpec.Attachments[m_SwapchainTextureIndex]);
        m_Framebuffers[m_CurrentFrameIndex] = m_Device->CreateFramebufferForSwapchain(m_FramebufferSpec, m_SwapchainTextureIndex, nbTexture).As<Metal3Framebuffer>();

        m_InFlightFences[m_CurrentFrameIndex]->setSignaledValue(0);
    }

    void Metal3Swapchain::Present()
    {
        Ref<Metal3Queue> queue = m_Device->GetGraphicsQueue().As<Metal3Queue>();
        MTL::CommandBuffer* commandBuffer = queue->GetMetalCommandQueue()->commandBuffer();
        commandBuffer->encodeWait(queue->GetTimelineEvent(), queue->GetLastSyncPoint().Value);

        commandBuffer->presentDrawable(m_MetalDrawables[m_CurrentFrameIndex]);
        commandBuffer->encodeSignalEvent(m_InFlightFences[m_CurrentFrameIndex], 1);
        commandBuffer->commit();

        m_CurrentFrameIndex = (m_CurrentFrameIndex + 1) % m_FramesInFlight;
    }

    void Metal3Swapchain::CheckFormatCompatibility() {
        for (auto& format : m_FramebufferSpec.AttachmentSpec.Attachments) {
            if (format.InternalFormat == Texture::InternalFormat::Depth24Stencil8 && !m_Device->GetMetalDevice()->isDepth24Stencil8PixelFormatSupported())
                format.InternalFormat = Texture::InternalFormat::Depth32Stencil8;
        }
    }
}
