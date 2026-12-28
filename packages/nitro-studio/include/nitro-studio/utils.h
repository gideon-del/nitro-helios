#pragma once
#include <glm/glm.hpp>
namespace nitro::studio
{
    inline glm::vec3 hsvToRgb(float h, float s, float v)
    {
        glm::vec3 k = glm::vec3(0.0f, 4.0f, 2.0f);
        glm::vec3 p = glm::abs(glm::mod(h * 6.0f + k, 6.0f) - 3.0f);
        glm::vec3 rgb = glm::clamp(p - 1.0f, 0.0f, 1.0f);
        return v * glm::mix(glm::vec3(1.0f), rgb, s);
    }
} // namespace nitro::studio
