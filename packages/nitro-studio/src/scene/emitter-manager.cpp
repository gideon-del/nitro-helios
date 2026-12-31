#include "nitro-studio/scene/emitter-manager.h"

namespace nitro::studio
{
    EmitterHandle EmitterManager::create(const std::string_view name, const renderer::ParticleEmitter &emitter)
    {
        EmitterEntry entry{
            .name = std::string(name),
            .emitter = emitter};

        auto handle = m_entries.emplace(std::move(entry));

        increaseVersion();

        return handle;
    }

    const EmitterEntry *EmitterManager::get(const EmitterHandle handle) const
    {
        return m_entries.get(handle);
    }
    void EmitterManager::update(const EmitterHandle handle, const EmitterEntry &edited)
    {
        auto *entry = m_entries.get(handle);
        if (!entry)
            return;

        *entry = edited;
    }
    void EmitterManager::destroy(const EmitterHandle handle)
    {
        auto *entry = m_entries.get(handle);

        if (!entry)
            return;

        m_entries.free(handle);

        increaseVersion();
    }
    void EmitterManager::fireBurst(const EmitterHandle handle)
    {
        auto *entry = m_entries.get(handle);

        if (!entry)
            return;

        entry->emitter.burstTrigger++;
    }
    void EmitterManager::forEach(std::function<void(const EmitterHandle, const EmitterEntry &)> callback) const
    {

        m_entries.forEach([&](const EmitterHandle handle, const EmitterEntry &entry)
                          { callback(handle, entry); });
    }
} // namespace nitro::studio
