#pragma once
#include "nitro-core/types/pool.h"
#include "nitro-renderer/particles/particle-type.h"
#include "nitro-studio/scene/handles.h"
#include <string>
#include <string_view>
namespace nitro::studio
{

    struct EmitterEntry
    {
        std::string name;
        renderer::ParticleEmitter emitter;
    };
    class EmitterManager
    {
    public:
        EmitterHandle create(const std::string_view name, const renderer::ParticleEmitter &emitter = {});
        const EmitterEntry *get(const EmitterHandle handle) const;
        void update(const EmitterHandle handle, const EmitterEntry &entry);
        void destroy(const EmitterHandle handle);
        void fireBurst(const EmitterHandle handle);
        void resetParticles() { increaseVersion(); }
        void forEach(std::function<void(const EmitterHandle, const EmitterEntry &)>) const;
        uint64_t version() const { return m_version; }

    private:
        void increaseVersion()
        {
            m_version++;
        }
        ResourcePool<EmitterEntry, EmitterTag> m_entries;
        uint64_t m_version = 1;
    };
} // namespace nitro::studio
