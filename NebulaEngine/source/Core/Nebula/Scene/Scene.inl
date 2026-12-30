#pragma once

#include "Scene.h"

namespace Nebula
{
    template <typename T>
    void Scene::OnComponentAdded(Entity entity, T& component)
    {
    }

    template<>
    inline void Scene::OnComponentAdded<CameraComponent>(Entity entity, CameraComponent& component)
    {
        component.Camera.SetViewportSize(m_viewportWidth, m_viewportHeight);
    }
}
