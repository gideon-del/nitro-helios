#pragma once
#include <glm/glm.hpp>
#include <limits>
namespace nitro::geometry
{
    struct AABB
    {
        glm::vec3 min{std::numeric_limits<float>::max()};
        glm::vec3 max{-std::numeric_limits<float>::max()};

        bool isValid() const { return glm::all(glm::lessThanEqual(min, max)); }
        void expand(const AABB &o)
        {
            min = glm::min(min, o.min);
            max = glm::max(max, o.max);
        }
        void expand(glm::vec3 p)
        {
            min = glm::min(min, p);
            max = glm::max(max, p);
        }
        glm::vec3 center() const { return (min + max) * 0.5f; }
        glm::vec3 extent() const { return max - min; }
    };
} // namespace nitro::geometry
