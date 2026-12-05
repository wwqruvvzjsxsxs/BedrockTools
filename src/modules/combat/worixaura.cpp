#include "worixaura.hpp"
#include "sdk/world/NearbyActors.hpp"
#include <bedrocktools/events/EventBus.hpp>
#include <bedrocktools/memory/Signatures.hpp>
#include <algorithm>
#include <cmath>

namespace {
using ActorIsPlayerFn    = bool (*)(bedrocktools::sdk::Actor*);
using ActorIsInvisibleFn = bool (*)(bedrocktools::sdk::Actor*);
using LocalPlayerSwingFn = void (*)(void* localPlayer);
using ApplyTurnDeltaFn   = void (*)(void* localPlayer, const bedrocktools::sdk::Vec2& delta);

ActorIsPlayerFn    g_isPlayer    = nullptr;
ActorIsInvisibleFn g_isInvisible = nullptr;
LocalPlayerSwingFn g_swing       = nullptr;
ApplyTurnDeltaFn   g_turnDelta   = nullptr;

constexpr float kRadToDeg = 180.0f / 3.14159265358979323846f;

float wrapDegrees(float deg) {
    deg = std::fmod(deg + 180.0f, 360.0f);
    if (deg < 0.0f) deg += 360.0f;
    return deg - 180.0f;
}
}

WorixAuraModule::WorixAuraModule()
    : Module("Worix Aura", "Smooth KillAura with configurable range, delay and turn speed.") {}

void WorixAuraModule::onInit() {
    bedrocktools::sdk::NearbyActors::initialize();

    g_isPlayer = reinterpret_cast<ActorIsPlayerFn>(
        bedrocktools::memory::resolve(bedrocktools::memory::SignatureId::ActorIsPlayer));
    g_isInvisible = reinterpret_cast<ActorIsInvisibleFn>(
        bedrocktools::memory::resolve(bedrocktools::memory::SignatureId::ActorIsInvisible));
    g_swing = reinterpret_cast<LocalPlayerSwingFn>(
        bedrocktools::memory::resolve(bedrocktools::memory::SignatureId::LocalPlayerSwing));
    g_turnDelta = reinterpret_cast<ApplyTurnDeltaFn>(
        bedrocktools::memory::resolve(bedrocktools::memory::SignatureId::LocalPlayerApplyTurnDelta));

    bedrocktools::events::bus().subscribe<bedrocktools::events::LocalPlayerTickEvent>(
        [this](auto& event) { onTick(event.player); }
    );
}

void WorixAuraModule::onEnable()  { m_tickCounter = 0; }
void WorixAuraModule::onDisable() { m_tickCounter = 0; }

void WorixAuraModule::onTick(bedrocktools::sdk::Player* localPlayer) {
    if (!enabled || !localPlayer) return;

    bedrocktools::sdk::NearbyActors nearby{
        static_cast<bedrocktools::sdk::Actor*>(localPlayer),
        {m_range, m_range, m_range},
        0x100
    };

    bedrocktools::sdk::Actor* bestTarget = nullptr;
    float bestDistSq = m_range * m_range;

    for (const auto& entry : nearby.entries()) {
        auto* actor = entry.actor;
        if (!actor || actor == static_cast<bedrocktools::sdk::Actor*>(localPlayer)) continue;
        if (entry.distanceSquared > bestDistSq) continue;
        if (m_playersOnly && g_isPlayer && !g_isPlayer(actor)) continue;
        if (g_isInvisible && g_isInvisible(actor)) continue;

        bestDistSq = entry.distanceSquared;
        bestTarget = actor;
    }

    if (!bestTarget) return;

    bedrocktools::sdk::Vec3 myPos = localPlayer->position();
    bedrocktools::sdk::Vec3 tPos  = bestTarget->position();

    float dx = tPos.x - myPos.x;
    float dy = (tPos.y - 0.3f) - myPos.y;
    float dz = tPos.z - myPos.z;
    float horiz = std::sqrt(dx * dx + dz * dz);

    float targetYaw   = std::atan2(dz, dx) * kRadToDeg - 90.0f;
    float targetPitch = -std::atan2(dy, horiz) * kRadToDeg;

    bedrocktools::sdk::Vec2 curRot = localPlayer->rotation();
    float yawDiff   = wrapDegrees(targetYaw - curRot.y);
    float pitchDiff = targetPitch - curRot.x;

    if (g_turnDelta) {
        float stepY = m_smoothAim ? std::clamp(yawDiff, -m_turnSpeed, m_turnSpeed) : yawDiff;
        float stepP = m_smoothAim ? std::clamp(pitchDiff, -m_turnSpeed, m_turnSpeed) : pitchDiff;
        g_turnDelta(localPlayer, {stepP, stepY});
    }

    m_tickCounter++;
    if (m_tickCounter < m_delayTicks) return;
    if (m_smoothAim && (std::abs(yawDiff) > 20.0f || std::abs(pitchDiff) > 20.0f)) return;

    m_tickCounter = 0;

    if (g_swing) {
        g_swing(localPlayer);
    }
}

void WorixAuraModule::loadConfig(const nlohmann::json& j) {
    Module::loadConfig(j);
    if (j.contains("range"))       m_range       = j["range"].get<float>();
    if (j.contains("delayTicks"))  m_delayTicks  = j["delayTicks"].get<int>();
    if (j.contains("turnSpeed"))   m_turnSpeed   = j["turnSpeed"].get<float>();
    if (j.contains("smoothAim"))   m_smoothAim   = j["smoothAim"].get<bool>();
    if (j.contains("playersOnly")) m_playersOnly = j["playersOnly"].get<bool>();
}

void WorixAuraModule::saveConfig(nlohmann::json& j) {
    Module::saveConfig(j);
    j["range"]       = m_range;
    j["delayTicks"]  = m_delayTicks;
    j["turnSpeed"]   = m_turnSpeed;
    j["smoothAim"]   = m_smoothAim;
    j["playersOnly"] = m_playersOnly;
}
