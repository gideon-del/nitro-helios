#pragma once
#include "nitro-core/types/pool.h"
#include "nitro-rhi/rhi-deffered-deletion-queue.h"
#include <memory>

namespace nitro::rhi
{

    template <typename T, typename Tag>
    class ResourceStore
    {

    public:
        using ItemHandle = Handle<Tag>;

        ~ResourceStore()
        {
            clear();
        }
        ItemHandle add(std::unique_ptr<T> obj) { return m_pool.emplace(std::move(obj)); }
        T *get(ItemHandle h)
        {
            auto item = m_pool.get(h);

            if (!item)
            {
                return nullptr;
            }
            return item->get();
        }

        void retire(ItemHandle h, uint64_t retireAt)
        {

            auto item = m_pool.get(h);

            if (!item)
                return;

            m_graveyard.push(std::move(*item), retireAt);
            m_pool.free(h);
        }

        void collect(uint64_t completedFrame) { m_graveyard.collect(completedFrame); }
        void clear()
        {
            m_pool.clear();
            m_graveyard.collectAll();
        }

    private:
        ResourcePool<std::unique_ptr<T>, Tag> m_pool;
        DeferredDeletionQueue<std::unique_ptr<T>> m_graveyard;
    };
} // namespace nitro::rhi
