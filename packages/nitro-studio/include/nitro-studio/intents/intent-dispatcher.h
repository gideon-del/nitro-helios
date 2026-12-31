#pragma once
#include "nitro-studio/intents/intent-queue.h"
#include "nitro-studio/history/command-history.h"
#include "nitro-studio/editor-context.h"
#include "nitro-studio/settings.h"
#include <array>

namespace nitro::studio
{
    class IntentDispatcher
    {

    public:
        IntentDispatcher(EditorContext &ctx, CommandHistory &history, IntentQueue &queue, ViewSettings &viewSettings) : m_ctx(ctx), m_history(history), m_queue(queue), m_viewSettings(viewSettings) {};
        ~IntentDispatcher() = default;

        void drain();

    private:
        void apply(const SetLight &);
        void apply(const SetTransform &);
        void apply(const SetMaterial &);
        void apply(const SetMeshInstance &);
        void apply(const SetEmitter &);
        template <SetIntentType T>
        void applySet(const T &intent);
        void apply(const CreateEntity &);
        void apply(const CreateMaterial &);
        void apply(const DeleteEntity &);
        void apply(const DeleteEmitter &);
        void apply(const Undo &);
        void apply(const Redo &);
        void apply(const SaveScene &);
        void apply(const LoadScene &);
        void apply(const ClearLight &);
        void apply(const SpawnLight &);
        void apply(const SetPipelineSettings &);
        void apply(const SetPostprocessSettings &);
        void apply(const SetViewLighting &);
        void apply(const SetEnvironment &);
        void apply(const SelectEntity &);
        void apply(const DeselectEntity &);
        void apply(const DuplicateEntity &);
        void apply(const RenameEntity &);
        void apply(const RenameMaterial &);
        void apply(const CreateMesh &);
        void apply(const CreateEmitter &);
        void apply(const FireBurst &);
        void apply(const ResetParticles &);
        void apply(const auto &);

        EditorContext &m_ctx;
        CommandHistory &m_history;
        IntentQueue &m_queue;
        ViewSettings &m_viewSettings;

        std::array<assets::MeshAssetHandle, static_cast<size_t>(MeshShape::COUNT)> m_shapes{};
    };
} // namespace nitro::studio
