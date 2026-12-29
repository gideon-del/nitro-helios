#pragma once
#include "nitro-studio/settings.h"
#include "nitro-studio/intents/intent-queue.h"
#include <filesystem>
namespace nitro::studio
{
    class SettingsPanel
    {
    public:
        SettingsPanel();
        void draw(IntentQueue &intents, const ViewSettings &current);

    private:
        void drawPipeline(renderer::PipelineSettings &pipelineSettings);
        void drawPost(renderer::PostSettings &postSettings);
        void drawLighting(renderer::ViewLighting &lighting, IntentQueue &intents, const std::filesystem::path &environmentPath);

        std::vector<std::filesystem::path> m_hdrFiles;

        renderer::PostSettings::ColorGrading m_neutral;
        renderer::PostSettings::ColorGrading m_warm;
        renderer::PostSettings::ColorGrading m_cold;
    };
} // namespace nitro::studio
