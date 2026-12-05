#include "worixtriggerbot.hpp"
#include <bedrocktools/events/EventBus.hpp>
#include <bedrocktools/memory/Signatures.hpp>
#include <bedrocktools/sdk/world/Actor.hpp>
#include <bedrocktools/sdk/world/Level.hpp>

namespace {
using LocalPlayerSwingFn = void (*)(void* localPlayer);
LocalPlayerSwingFn g_swing = nullptr;
}

WorixTriggerBotModule::WorixTriggerBotModule()
    : Module("Worix TriggerBot", "Automatically swings when crosshair points at a target.") {}

void WorixTriggerBotModule::onEnable() { m_tickCounter = 0; }

void WorixTriggerBotModule::onInit() {
    g_swing = reinterpret_cast<LocalPlayerSwingFn>(
        bedrocktools::memory::resolve(bedrocktools::memory::SignatureId::LocalPlayerSwing));

    bedrocktools::events::bus().subscribe<bedrocktools::events::LocalPlayerTickEvent>(
        [this](auto& event) {
            if (!enabled || !event.player) return;

            auto* level = event.player->level();
            if (!level || !level->storedHitResult()) return;

            m_tickCounter++;
            if (m_tickCounter < m_delayTicks) return;
            m_tickCounter = 0;

            if (g_swing) g_swing(event.player);
        }
    );
}

void WorixTriggerBotModule::loadConfig(const nlohmann::json& j) {
    Module::loadConfig(j);
    if (j.contains("delayTicks")) m_delayTicks = j["delayTicks"].get<int>();
}

void WorixTriggerBotModule::saveConfig(nlohmann::json& j) {
    Module::saveConfig(j);
    j["delayTicks"] = m_delayTicks;
}
