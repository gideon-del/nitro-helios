#pragma once
#include "nitro-rhi/rhi-surface.h"

struct GLFWwindow;

namespace nitro::studio
{
    rhi::NativeSurfaceDesc makeSurfaceDesc(GLFWwindow *window);
    void updateSurfaceScale(GLFWwindow *window);
}