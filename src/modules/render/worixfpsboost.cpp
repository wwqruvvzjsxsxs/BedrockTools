#include "worixfpsboost.hpp"
#include <bedrocktools/events/EventBus.hpp>
#include <bedrocktools/sdk/client/ClientInstance.hpp>
#include <bedrocktools/sdk/render/LevelRendererPlayer.hpp>

WorixFpsBoostModule::WorixFpsBoostModule()
    : Module("Worix FPS Boost", "Removes world, nether and underwater fog for better visibility and FPS.") {}

void WorixFpsBoostModule::onInit() {
    bedrocktools::events::bus().subscribe<bedrocktools::events::LocalPlayerTickEvent>(
        [this](auto& event) {
            if (!enabled) return;

            auto* ci  = bedrocktools::sdk::ClientInstance::current();
            auto* lr  = ci ? ci->levelRenderer() : nullptr;
            auto* lrp = lr ? lr->playerRenderer() : nullptr;
            if (!lrp) return;

            lrp->baseFogStart() = 10000.0f;
            lrp->baseFogEnd()   = 10000.0f;
            lrp->currentFogDensityMax() = 0.0f;
        }
    );
}
