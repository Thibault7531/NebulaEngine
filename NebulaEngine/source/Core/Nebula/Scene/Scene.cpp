#include "Scene.h"

#include <glm/glm.hpp>

#include "Components.h"
#include "Nebula/Renderer/Renderer2D.h"

namespace Nebula
{
    b2BodyType GetBodyType(RigidBody2DComponent::BodyType type)
    {
        switch (type)
        {
        case RigidBody2DComponent::BodyType::Static:
            return b2BodyType::b2_staticBody;
        case RigidBody2DComponent::BodyType::Dynamic:
            return b2BodyType::b2_dynamicBody;
        case RigidBody2DComponent::BodyType::Kinematic:
            return b2BodyType::b2_kinematicBody;
        }
        return b2BodyType::b2_staticBody;
    }

    Scene::~Scene()
    {
        m_Registry.clear();
    }

    void Scene::OnStart()
    {
        b2WorldDef worldDef = b2DefaultWorldDef();
        worldDef.gravity = b2Vec2(0.0f, -9.81f);
        m_PhysicsWorld = b2CreateWorld(&worldDef);

        m_Registry.view<RigidBody2DComponent>().each([=, this](auto entt, RigidBody2DComponent& rb2d)
        {
            Entity entity { entt, this };

            b2BodyDef bodyDef = b2DefaultBodyDef();
            bodyDef.type = GetBodyType(rb2d.Type);

            TransformComponent& transform = entity.GetComponent<TransformComponent>();
            bodyDef.position = b2Vec2(transform.Translation.x, transform.Translation.y);
            b2Rot rotation = b2MakeRot(transform.Rotation.z);
            bodyDef.rotation = rotation;

            if (rb2d.FixedRotation) bodyDef.fixedRotation = true;

            rb2d.Body = b2CreateBody(m_PhysicsWorld, &bodyDef);

            if (entity.HasComponent<BoxCollider2DComponent>())
            {
                BoxCollider2DComponent& bc2d = entity.GetComponent<BoxCollider2DComponent>();

                b2Polygon box = b2MakeBox(bc2d.Size.x * transform.Scale.x, bc2d.Size.y * transform.Scale.y);

                b2ShapeDef shapeDef = b2DefaultShapeDef();
                shapeDef.density = bc2d.Density;
                shapeDef.material.friction = bc2d.Friction;
                shapeDef.material.restitution = bc2d.Restitution;

                bc2d.Shape = b2CreatePolygonShape(rb2d.Body, &shapeDef, &box);
            }
        });
    }

    void Scene::OnStop()
    {
        m_Registry.view<BoxCollider2DComponent>().each([=, this](auto entity, BoxCollider2DComponent& bc2d)
        {
            b2DestroyShape(bc2d.Shape, false);
        });

        m_Registry.view<RigidBody2DComponent>().each([=, this](auto entity, RigidBody2DComponent& rb2d)
        {
            b2DestroyBody(rb2d.Body);
        });

        b2DestroyWorld(m_PhysicsWorld);
    }

    void Scene::OnUpdate(Timestep ts)
    {
        m_Registry.view<NativeScriptComponent>().each([=, this](auto entity, NativeScriptComponent& nsc)
        {
            if (!nsc.Instance)
            {
                nsc.Instance = nsc.InstanciateScript();
                nsc.Instance->m_Entity = Entity{ entity, this };
                nsc.Instance->OnCreate();
            }

            nsc.Instance->OnUpdate(ts);
        });

        b2World_Step(m_PhysicsWorld, ts, 4);

        m_Registry.view<RigidBody2DComponent>().each([=, this](auto entt, RigidBody2DComponent& rb2d)
        {
            Entity entity { entt, this };
            auto& transform = entity.GetComponent<TransformComponent>();
            b2Vec2 position = b2Body_GetPosition(rb2d.Body);
            b2Rot rotation = b2Body_GetRotation(rb2d.Body);
            transform.Translation.x = position.x;
            transform.Translation.y = position.y;
            transform.Rotation.z = b2Rot_GetAngle(rotation);
        });
    }

    void Scene::OnViewportResize(uint32_t width, uint32_t height)
    {
        m_viewportWidth = width;
        m_viewportHeight = height;

        auto view = m_Registry.view<CameraComponent>();
        for (auto entity : view)
        {
            auto& cameraComponent = view.get<CameraComponent>(entity);
            if (!cameraComponent.FixedAspectRatio)
            {
                cameraComponent.Camera.SetViewportSize(width, height);
            }
        }
    }

    Entity Scene::CreateEntity(const std::string& name)
    {
        Entity entity{m_Registry.create(), this};
        entity.AddComponent<TagComponent>(name);
        entity.AddComponent<TransformComponent>();
        return entity;
    }

    void Scene::DestroyEntity(Entity entity)
    {
        m_Registry.destroy(entity);
    }

    Entity Scene::GetPrimaryCameraEntity()
    {
        Entity result;
        auto view = m_Registry.view<TransformComponent, CameraComponent>();
        for (auto entity : view)
        {
            auto [transform, camera] = view.get<TransformComponent, CameraComponent>(entity);

            if (camera.Primary)
            {
                result = Entity{entity, this};
            }
        }
        return result;
    }

    template<typename T>
    void Scene::OnComponentAdded(Entity entity, T& component)
    {
        static_assert(false);
    }

    template<>
    void Scene::OnComponentAdded<TagComponent>(Entity entity, TagComponent& component)
    {
    }

    template<>
    void Scene::OnComponentAdded<TransformComponent>(Entity entity, TransformComponent& component)
    {
    }

    template<>
    void Scene::OnComponentAdded<SpriteRendererComponent>(Entity entity, SpriteRendererComponent& component)
    {
    }

    template<>
    void Scene::OnComponentAdded<CameraComponent>(Entity entity, CameraComponent& component)
    {
        component.Camera.SetViewportSize(m_viewportWidth, m_viewportHeight);
    }

    template<>
    void Scene::OnComponentAdded<NativeScriptComponent>(Entity entity, NativeScriptComponent& component)
    {
    }

    template<>
    void Scene::OnComponentAdded<RigidBody2DComponent>(Entity entity, RigidBody2DComponent& component)
    {
    }

    template<>
    void Scene::OnComponentAdded<BoxCollider2DComponent>(Entity entity, BoxCollider2DComponent& component)
    {
    }

}
