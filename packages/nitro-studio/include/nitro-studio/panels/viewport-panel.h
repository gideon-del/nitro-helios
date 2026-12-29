#pragma once
#include "nitro-studio/settings.h"
#include <imgui.h>

namespace nitro::studio
{
    class ViewportPanel
    {
    public:
        ViewportState draw(ImTextureID image);
    };
} // namespace nitro::studio
