#include "worixhitbox.hpp"
#include "sdk/world/NearbyActors.hpp"
#include <bedrocktools/events/EventBus.hpp>
#include <bedrocktools/memory/Signatures.hpp>
#include <bedrocktools/sdk/world/Actor.hpp>

namespace {
using ActorIsPlayerFn = bool (*)(bedrocktools::sdk::Actor*);
ActorIsPlayerFn g_isPlayer = nullptr;
}

WorixHitboxModule::WorixHitboxModule()
    : Module("Worix Hitbox", "Expands nearby players and mobs hitboxes.") {}

void WorixHitboxModule::onInit() {
    bedrocktools::sdk::NearbyActors::initialize();
    g_isPlayer = reinterpret_cast<ActorIsPlayerFn>(
        bedrocktools::memory::resolve(bedrocktools::memory::SignatureId::ActorIsPlayer));

    bedrocktools::events::bus().subscribe<bedrocktools::events::LocalPlayerTickEvent>(
        [this](auto& event) {
            if (!enabled || !event.player) return;

            bedrocktools::sdk::NearbyActors nearby{
                static_cast<bedrocktools::sdk::Actor*>(event.player),
                {m_range, m_range, m_range},
                0x100
            };

            for (const auto& entry : nearby.entries()) {
                auto* actor = entry.actor;
                if (!actor || actor == static_cast<bedrocktools::sdk::Actor*>(event.player)) continue;
                if (m_playersOnly && g_isPlayer && !g_isPlayer(actor)) continue;

                auto pos = actor->position();
                auto box = actor->bounds();
                float halfW = 0.3f + (m_extraWidth * 0.5f);
                float height = 1.8f + m_extraHeight;

                box.min.x = pos.x - halfW;
                box.max.x = pos.x + halfW;
                box.min.z = pos.z - halfW;
                box.max.z = pos.z + halfW;
                box.max.y = box.min.y + height;
            }
        }
    );
}

void WorixHitboxModule::loadConfig(const nlohmann::json& j) {
    Module::loadConfig(j);
    if (j.contains("range"))       m_range       = j["range"].get<float>();
    if (j.contains("extraWidth"))  m_extraWidth  = j["extraWidth"].get<float>();
    if (j.contains("extraHeight")) m_extraHeight = j["extraHeight"].get<float>();
    if (j.contains("playersOnly")) m_playersOnly = j["playersOnly"].get<bool>();
}

void WorixHitboxModule::saveConfig(nlohmann::json& j) {
    Module::saveConfig(j);
    j["range"]       = m_range;
    j["extraWidth"]  = m_extraWidth;
    j["extraHeight"] = m_extraHeight;
    j["playersOnly"] = m_playersOnly;
}
