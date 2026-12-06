#include "VulkanSwapChain.h"

#include "VulkanQueue.h"
#include "VulkanTexture.h"
#include "Nebula/CoreSystems/Application/EngineSettings.h"

namespace Nebula::Graphics
{
    VulkanSwapChain::VulkanSwapChain(Device* device, Ref<Surface> surface, VSyncMode vsyncMode, const FramebufferSpecification& framebufferSpec, uint32_t swapchainTextureIndex)
            : m_Device{dynamic_cast<VulkanDevice*>(device)}, m_Surface{surface}, m_FramebufferSpec{framebufferSpec}, m_SwapchainTextureIndex{swapchainTextureIndex}, m_VSyncMode{vsyncMode}
    {
        m_Device->SetSurfaceDevice(m_Surface);
        m_VKSurface = static_cast<VkSurfaceKHR>(m_Surface->GetSurface());
        Invalidate();
    }

    VulkanSwapChain::~VulkanSwapChain()
    {
        m_Device->GetVKLogicalDevice().waitIdle();
        m_Device->GetVKLogicalDevice().destroySwapchainKHR(m_Swapchain);
    }

    void VulkanSwapChain::SetVSyncMode(VSyncMode mode)
    {
        m_VSyncMode = mode;
        Invalidate();
    }

    void VulkanSwapChain::Resize(uint32_t width, uint32_t height)
    {
        m_FramebufferSpec.width = width;
        m_FramebufferSpec.height = height;
        Invalidate();
    }

    void VulkanSwapChain::NewFrame()
    {
        if (m_VSyncMode == VSyncMode::Inherit && m_EffectiveVSyncMode != EngineSettingsManager::GetSettings().VSyncMode)
        {
            Invalidate();
        }

        vk::Result result = m_Device->GetVKLogicalDevice().waitForFences(1, &m_FrameSlots[m_CurrentFrameSlotIndex].Fence, true, UINT64_MAX);
        if (result != vk::Result::eSuccess)
        {
            NB_CORE_ERROR("Failed to wait for fence: {}", static_cast<int>(result));
            return;
        }

        result = m_Device->GetVKLogicalDevice().acquireNextImageKHR(m_Swapchain, UINT64_MAX, m_FrameSlots[m_CurrentFrameSlotIndex].ImageAcquiredSemaphore, nullptr, &m_CurrentFrameIndex);
        if (result == vk::Result::eErrorOutOfDateKHR || result == vk::Result::eSuboptimalKHR)
        {
            Invalidate();
            NewFrame();
            return;
        }
        if (result != vk::Result::eSuccess)
        {
            NB_CORE_ERROR("Failed to acquire next image from swapchain: {}", static_cast<int>(result));
            return;
        }

        result = m_Device->GetVKLogicalDevice().resetFences(1, &m_FrameSlots[m_CurrentFrameSlotIndex].Fence);
        if (result != vk::Result::eSuccess)
        {
            NB_CORE_ERROR("Failed to reset fence: {}", static_cast<int>(result));
            return;
        }

        //Ref<VulkanQueue> graphicsQueue = std::dynamic_pointer_cast<VulkanQueue>(m_Device->GetGraphicsQueue());
        Ref<VulkanQueue> graphicsQueue = m_Device->GetGraphicsQueue().As<VulkanQueue>();
        graphicsQueue->NewFrame(m_FrameSlots[m_CurrentFrameSlotIndex].ImageAcquiredSemaphore);
    }

    Ref<Framebuffer> VulkanSwapChain::GetCurrentFrame() { return m_Frames[m_CurrentFrameIndex].Framebuffer; }

    void VulkanSwapChain::Present()
    {
        Ref<VulkanQueue> graphicsQueue = m_Device->GetGraphicsQueue().As<VulkanQueue>();
        graphicsQueue->EndFrame(m_Frames[m_CurrentFrameIndex].RenderCompleteSemaphore, m_FrameSlots[m_CurrentFrameSlotIndex].Fence);

        vk::PresentInfoKHR presentInfo;
        presentInfo.sType = vk::StructureType::ePresentInfoKHR;
        presentInfo.waitSemaphoreCount = 1;
        presentInfo.pWaitSemaphores = &m_Frames[m_CurrentFrameIndex].RenderCompleteSemaphore;
        presentInfo.swapchainCount = 1;
        presentInfo.pSwapchains = &m_Swapchain;
        presentInfo.pImageIndices = &m_CurrentFrameIndex;

        vk::Result result = graphicsQueue->GetVKQueue().presentKHR(&presentInfo);
        if (result == vk::Result::eErrorOutOfDateKHR || result == vk::Result::eSuboptimalKHR)
        {
            Invalidate();
            return;
        }
        if (result != vk::Result::eSuccess)
        {
            NB_CORE_ERROR("Failed to present swapchain image: {}", static_cast<int>(result));
            return;
        }

        m_CurrentFrameSlotIndex = (m_CurrentFrameSlotIndex + 1) % m_FramesInFlight;
    }

    void VulkanSwapChain::Invalidate()
    {
        if (m_VSyncMode == VSyncMode::Inherit)
        {
            m_EffectiveVSyncMode = EngineSettingsManager::GetSettings().VSyncMode;
        }
        else
        {
            m_EffectiveVSyncMode = m_VSyncMode;
        }
        m_MaxFramesInFlight = EngineSettingsManager::GetSettings().MaxFramesInFlight;

        if (m_Swapchain)
        {
            m_Device->GetVKLogicalDevice().waitIdle();

            for (auto& slot : m_FrameSlots)
            {
                m_Device->GetVKLogicalDevice().destroyFence(slot.Fence);
                m_Device->GetVKLogicalDevice().destroySemaphore(slot.ImageAcquiredSemaphore);
            }
            for (auto& frame : m_Frames)
            {
                frame.Framebuffer.reset();
                m_Device->GetVKLogicalDevice().destroySemaphore(frame.RenderCompleteSemaphore);
            }
        }

        vk::Extent2D swapchainExtent;
        swapchainExtent.width = m_FramebufferSpec.width;
        swapchainExtent.height = m_FramebufferSpec.height;
        vk::Format textureFormat = VulkanTexture2D::GetVulkanInternalFormat(m_FramebufferSpec.AttachmentSpec.Attachments[m_SwapchainTextureIndex].InternalFormat);

        vk::SurfaceCapabilitiesKHR surfaceCapabilities = m_Device->GetVKPhysicalDevice().getSurfaceCapabilitiesKHR(m_VKSurface);

        vk::SwapchainCreateInfoKHR swapchainCreateInfo;
        swapchainCreateInfo.sType = vk::StructureType::eSwapchainCreateInfoKHR;
        swapchainCreateInfo.surface = m_VKSurface;
        swapchainCreateInfo.minImageCount = surfaceCapabilities.minImageCount;
        swapchainCreateInfo.imageFormat = textureFormat;
        swapchainCreateInfo.imageColorSpace = vk::ColorSpaceKHR::eSrgbNonlinear;
        swapchainCreateInfo.imageExtent = swapchainExtent;
        swapchainCreateInfo.imageArrayLayers = 1;
        swapchainCreateInfo.imageUsage = vk::ImageUsageFlagBits::eColorAttachment;
        swapchainCreateInfo.preTransform = vk::SurfaceTransformFlagBitsKHR::eIdentity;
        swapchainCreateInfo.compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque;
        swapchainCreateInfo.presentMode = GetVKPresentMode(m_EffectiveVSyncMode);
        swapchainCreateInfo.oldSwapchain = m_Swapchain;
        m_Swapchain = m_Device->GetVKLogicalDevice().createSwapchainKHR(swapchainCreateInfo);

        vk::FenceCreateInfo fenceCreateInfo;
        fenceCreateInfo.sType = vk::StructureType::eFenceCreateInfo;
        fenceCreateInfo.flags = vk::FenceCreateFlagBits::eSignaled;

        vk::SemaphoreCreateInfo semaphoreCreateInfo;
        semaphoreCreateInfo.sType = vk::StructureType::eSemaphoreCreateInfo;

        std::vector<vk::Image> swapchainImages = m_Device->GetVKLogicalDevice().getSwapchainImagesKHR(m_Swapchain);
        m_FramesInFlight = std::min(static_cast<int32_t>(m_MaxFramesInFlight), static_cast<int32_t>(swapchainImages.size()));
        m_FrameSlots = std::vector<VulkanFrameSlot>(m_FramesInFlight);
        m_Frames = std::vector<VulkanFrame>(swapchainImages.size());
        for (uint32_t index = 0; index < swapchainImages.size(); index++)
        {
            AssetRef<Texture2D> texture = CreateAssetRef<VulkanTexture2D>(m_Device, swapchainExtent.width, swapchainExtent.height, swapchainImages[index], m_FramebufferSpec.AttachmentSpec.Attachments[m_SwapchainTextureIndex]);
            m_Frames[index].Framebuffer = m_Device->CreateFramebufferForSwapchain(m_FramebufferSpec, m_SwapchainTextureIndex, texture);
            m_Frames[index].RenderCompleteSemaphore = m_Device->GetVKLogicalDevice().createSemaphore(semaphoreCreateInfo);
        }
        for (uint32_t index = 0; index < m_FramesInFlight; index++)
        {
            m_FrameSlots[index].Fence = m_Device->GetVKLogicalDevice().createFence(fenceCreateInfo);
            m_FrameSlots[index].ImageAcquiredSemaphore = m_Device->GetVKLogicalDevice().createSemaphore(semaphoreCreateInfo);
        }
        m_CurrentFrameSlotIndex = 0;

        if (swapchainCreateInfo.oldSwapchain)
        {
            m_Device->GetVKLogicalDevice().destroySwapchainKHR(swapchainCreateInfo.oldSwapchain);
        }
    }

    vk::PresentModeKHR VulkanSwapChain::GetVKPresentMode(VSyncMode mode)
    {
        switch (mode)
        {
        case VSyncMode::Off: return vk::PresentModeKHR::eImmediate;
        case VSyncMode::On: return vk::PresentModeKHR::eFifo;
        case VSyncMode::Adaptive: return vk::PresentModeKHR::eFifo;
        default: return vk::PresentModeKHR::eImmediate;
        }
    }
}
