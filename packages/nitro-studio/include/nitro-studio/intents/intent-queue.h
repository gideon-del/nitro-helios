#pragma once
#include "nitro-studio/scene/handles.h"
#include "nitro-geometry/mesh-transformation.h"
#include "nitro-assets/material.h"
#include "nitro-renderer/render-settings.h"
#include "nitro-renderer/render-request.h"
#include "nitro-renderer/particles/particle-type.h"
#include "nitro-studio/scene/emitter-manager.h"
#include <filesystem>
#include <variant>
#include <vector>
#include <concepts>
namespace nitro::studio
{

    enum class EditPhase
    {
        Live,
        Commit
    };
    template <typename T>
    concept SetIntentType = requires(T t) {
        t.target;
        t.before;
        t.after;
        { t.phase } -> std::convertible_to<EditPhase>;
    };
    struct SetLight
    {
        EntityHandle target;
        PointLight before;
        PointLight after;
        EditPhase phase = EditPhase::Commit;
    };

    struct SetTransform
    {
        EntityHandle target;
        geometry::MeshTransformation before;
        geometry::MeshTransformation after;
        EditPhase phase = EditPhase::Commit;
    };

    enum class MeshShape
    {
        Cube,
        Sphere,
        COUNT
    };

    struct CreateEntity
    {
        std::string name;
        geometry::MeshTransformation transform;
        std::optional<MeshInstance> mesh;
        std::optional<PointLight> light;
    };

    struct CreateMaterial
    {
        std::string name;
        assets::Material material;
    };
    struct CreateMesh
    {
        MeshShape shape;
    };
    struct CreateEmitter
    {
        std::string name;
        renderer::ParticleEmitter emitter;
    };

    struct SetEmitter
    {
        EmitterHandle target;
        EmitterEntry before;
        EmitterEntry after;
        EditPhase phase = EditPhase::Commit;
    };

    struct SetMaterial
    {
        assets::MaterialAssetHandle target;
        assets::Material before, after;
        EditPhase phase = EditPhase::Commit;
    };

    struct SetMeshInstance
    {
        EntityHandle target;
        MeshInstance before, after;
        EditPhase phase = EditPhase::Commit;
    };

    struct DeleteEntity
    {
        EntityHandle entity;
    };

    struct DeleteEmitter
    {
        EmitterHandle target;
    };

    struct SpawnLight
    {
        uint64_t count = 0;
        geometry::AABB bounds;
        float radius = 10.0f;
        float intensity = 3.0f;
    };
    struct ClearLight
    {
    };

    struct SetPipelineSettings
    {

        renderer::PipelineSettings value;
    };
    struct SetPostprocessSettings
    {
        renderer::PostSettings value;
    };

    struct SetViewLighting
    {
        renderer::ViewLighting value;
    };

    struct SaveScene
    {
        std::filesystem::path path;
    };
    struct LoadScene
    {
        std::filesystem::path path;
    };

    struct LoadGLTF
    {
        std::filesystem::path path;
    };

    struct FireBurst
    {
        EmitterHandle target;
    };

    struct SelectEntity
    {
        OptionalEntityHandle entity;
    };

    struct DeselectEntity
    {
    };

    struct DuplicateEntity
    {
        EntityHandle entity;
    };
    struct RenameEntity
    {
        EntityHandle target;
        std::string before;
        std::string after;
        EditPhase phase = EditPhase::Commit;
    };

    struct Undo
    {
    };
    struct Redo
    {
    };

    struct SetEnvironment
    {
        std::filesystem::path path;
    };

    struct ResetParticles
    {
    };

    struct RenameMaterial
    {
        assets::MaterialAssetHandle target;
        std::string before;
        std::string after;
        EditPhase phase = EditPhase::Commit;
    };

    using Intent = std::variant<
        SetLight,
        SetTransform,
        CreateEntity,
        CreateEmitter,
        SetEmitter,
        SetMaterial,
        SetMeshInstance,
        DeleteEntity,
        DeleteEmitter,
        SpawnLight,
        ClearLight,
        SetPipelineSettings,
        SetPostprocessSettings,
        SetViewLighting,
        SaveScene,
        LoadScene,
        LoadGLTF,
        SelectEntity,
        DeselectEntity,
        DuplicateEntity,
        RenameEntity,
        Undo,
        Redo,
        FireBurst,
        SetEnvironment,
        ResetParticles,
        CreateMaterial,
        CreateMesh,
        RenameMaterial>;

    class IntentQueue
    {
    public:
        void post(Intent intent)
        {
            m_incoming.push_back(std::move(intent));
        };
        void drain(auto &&apply)
        {
            std::swap(m_incoming, m_processing);
            m_stop = false;

            for (const auto &intent : m_processing)
            {
                std::visit(apply, intent);
                if (m_stop)
                    break;
            }
            m_processing.clear();
        };

        void discardRest()
        {
            m_incoming.clear();
            m_stop = true;
        }

    private:
        std::vector<Intent> m_incoming;
        std::vector<Intent> m_processing;
        bool m_stop = false;
    };
} // namespace nitro::studio
