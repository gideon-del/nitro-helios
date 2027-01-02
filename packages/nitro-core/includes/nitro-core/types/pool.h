#pragma once
#include "handle.h"
#include <cstddef>
#include <deque>
#include <new>
#include <utility>

namespace nitro
{
    template <typename T, typename Tag = T>
    class ResourcePool
    {
        using PoolHandle = Handle<Tag>;

        struct Slot
        {
            alignas(T) std::byte storage[sizeof(T)];
            uint32_t generation = 0;
            bool alive = false;
        };

        std::deque<Slot> m_slots;
        std::deque<uint32_t> m_free;
        uint64_t m_aliveCount = 0;

    public:
        ResourcePool() = default;
        ResourcePool(const ResourcePool &) = delete;
        ResourcePool &operator=(const ResourcePool &) = delete;
        ResourcePool(ResourcePool &&) = default;
        ResourcePool &operator=(ResourcePool &&) = default;
        ~ResourcePool() { clear(); }

        template <class... Args>
        PoolHandle emplace(Args &&...args)
        {

            m_aliveCount++;
            if (!m_free.empty())
            {
                uint32_t idx = m_free.back();
                m_free.pop_back();
                new (&m_slots[idx].storage) T(std::forward<Args>(args)...);
                m_slots[idx].alive = true;
                return {idx, m_slots[idx].generation};
            }

            m_slots.emplace_back();
            uint32_t idx = uint32_t(m_slots.size() - 1);
            new (&m_slots[idx].storage) T(std::forward<Args>(args)...);
            m_slots[idx].alive = true;
            return {idx, m_slots[idx].generation};
        };

        void free(PoolHandle h)
        {

            if (!isAlive(h))
                return;

            get(h)->~T();

            m_slots[h.index].alive = false;
            ++m_slots[h.index].generation;
            m_free.push_back(h.index);
            m_aliveCount--;
        };
        void deactivate(PoolHandle h)
        {

            if (!isAlive(h))
                return;

            get(h)->~T();

            m_slots[h.index].alive = false;
            m_aliveCount--;
        };

        size_t deactivatedCount() const
        {
            return m_slots.size() - m_free.size() - m_aliveCount;
        }
        template <class... Args>
        bool reactivate(PoolHandle h, Args &&...args)
        {
            if (!h.isValid() || h.index >= m_slots.size())
                return false;
            Slot &s = m_slots[h.index];
            if (s.alive || h.generation != s.generation)
                return false;
            new (&s.storage) T(std::forward<Args>(args)...);
            s.alive = true;
            m_aliveCount++;
            return true;
        }

        void reclaim(PoolHandle h)
        {
            if (!h.isValid() || h.index >= m_slots.size())
                return;
            Slot &s = m_slots[h.index];
            if (s.alive || h.generation != s.generation)
                return;
            ++s.generation;
            m_free.push_back(h.index);
        }

        template <class Fn>
        void forEach(Fn &&callback) const
        {
            for (uint32_t i = 0; i < m_slots.size(); i++)
            {
                auto &slot = m_slots[i];
                if (!slot.alive)
                {
                    continue;
                }

                PoolHandle h{i, slot.generation};
                auto value = get(h);
                callback(h, *value);
            }
        }
        template <class Fn>
        void forEach(Fn &&callback)
        {
            for (uint32_t i = 0; i < m_slots.size(); i++)
            {
                auto &slot = m_slots[i];
                if (!slot.alive)
                {
                    continue;
                }

                PoolHandle h{i, slot.generation};
                auto value = get(h);
                callback(h, *value);
            }
        }

        T *get(PoolHandle h)
        {
            if (!isAlive(h))
                return nullptr;
            return std::launder(reinterpret_cast<T *>(&m_slots[h.index].storage));
        }
        const T *get(PoolHandle h) const
        {
            if (!isAlive(h))
                return nullptr;
            return std::launder(reinterpret_cast<const T *>(&m_slots[h.index].storage));
        }
        size_t capacity() const { return m_slots.size(); }
        size_t size() const { return size_t(m_aliveCount); }
        void clear()
        {
            m_free.clear();
            for (uint32_t i = uint32_t(m_slots.size()); i-- > 0;)
            {
                auto &s = m_slots[i];
                if (s.alive)
                {
                    std::launder(reinterpret_cast<T *>(&s.storage))->~T();
                    s.alive = false;
                }
                ++s.generation;
                m_free.push_back(i);
            }

            m_aliveCount = 0;
        }

        size_t inactiveCount() const { return m_slots.size() - m_free.size() - size(); }

    private:
        bool isAlive(PoolHandle h) const
        {
            if (!h.isValid() || h.index >= m_slots.size())
                return false;

            const Slot &slot = m_slots[h.index];

            return slot.alive && h.generation == slot.generation;
        }
    };
} // namespace nitro
