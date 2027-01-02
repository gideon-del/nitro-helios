#pragma once
#include "nitro-studio/panels/panel-context.h"
#include "nitro-renderer/render-result.h"
namespace nitro::studio
{
    class EmitterPanel
    {
    public:
        void draw(const PanelContext &ctx, float &timeScale, const renderer::SceneFrameStat &stat);

    private:
        void drawSelectedEmitter(const PanelContext &ctx);
        EmitterHandle m_selected;
    };
} // namespace nitro::studio
