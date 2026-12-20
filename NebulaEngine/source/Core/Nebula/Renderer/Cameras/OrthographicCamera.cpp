#include "OrthographicCamera.h"

#include <glm/gtc/matrix_transform.hpp>

#include "Nebula.h"

namespace Nebula
{
    OrthographicCamera::OrthographicCamera(const float left, const float right, const float bottom, const float top)
    {
        NB_PROFILE_FUNCTION();

        m_ProjectionMatrix = glm::ortho(left, right, bottom, top, -1.0f, 1.0f);
        m_ViewMatrix = 1.0f;
        m_ViewProjectionMatrix = m_ProjectionMatrix * m_ViewMatrix;
    }

    void OrthographicCamera::SetProjection(float left, float right, float bottom, float top)
    {
        NB_PROFILE_FUNCTION();

        if (Graphics::RendererAPI::GetAPI() == Platform::GraphicsAPI::Vulkan)
        {
            m_ProjectionMatrix = glm::orthoRH_ZO(left, right, bottom, top, -1.0f, 1.0f);
        }
        else
        {
            m_ProjectionMatrix = glm::ortho(left, right, bottom, top, -1.0f, 1.0f);
        }
        m_ViewProjectionMatrix = m_ProjectionMatrix * m_ViewMatrix;
    }

    void OrthographicCamera::RecalculateViewMatrix()
    {
        NB_PROFILE_FUNCTION();

        const glm::mat4 transform = glm::translate(glm::mat4(1.0f), m_Position) * glm::rotate(glm::mat4(1.0f), glm::radians(m_Rotation), glm::vec3(0, 0, 1));

        m_ViewMatrix = glm::inverse(transform);
        m_ViewProjectionMatrix = m_ProjectionMatrix * m_ViewMatrix;
    }
}