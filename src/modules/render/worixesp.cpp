#include "worixesp.hpp"
#include "modules/ModuleRegistry.hpp"
#include "sdk/world/NearbyActors.hpp"
#include <bedrocktools/events/EventBus.hpp>
#include <bedrocktools/memory/Signatures.hpp>
#include <bedrocktools/sdk/client/ClientInstance.hpp>
#include <bedrocktools/sdk/render/LevelRendererPlayer.hpp>
#include <bedrocktools/sdk/world/Actor.hpp>
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {
using ActorIsPlayerFn = bool (*)(bedrocktools::sdk::Actor*);
ActorIsPlayerFn g_isPlayerFn = nullptr;
constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;
}

WorixEspModule::WorixEspModule()
    : Module("Worix ESP", "Customizable 2D boxes, names, distance and tracers.") {}

void WorixEspModule::onInit() {
    bedrocktools::sdk::NearbyActors::initialize();
    g_isPlayerFn = reinterpret_cast<ActorIsPlayerFn>(
        bedrocktools::memory::resolve(bedrocktools::memory::SignatureId::ActorIsPlayer)
    );

    bedrocktools::events::bus().subscribe<bedrocktools::events::LocalPlayerTickEvent>(
        [this](auto& event) { onTick(event.player); }
    );
}

void WorixEspModule::onDisable() {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_targets.clear();
}

void WorixEspModule::onTick(bedrocktools::sdk::Player* localPlayer) {
    if (!enabled || !localPlayer) return;

    auto* ci  = bedrocktools::sdk::ClientInstance::current();
    auto* lr  = ci ? ci->levelRenderer() : nullptr;
    auto* lrp = lr ? lr->playerRenderer() : nullptr;

    bedrocktools::sdk::Vec3 camPos = lrp ? lrp->cameraPosition() : localPlayer->position();
    bedrocktools::sdk::Vec2 camRot = localPlayer->rotation();

    bedrocktools::sdk::NearbyActors nearby{
        static_cast<bedrocktools::sdk::Actor*>(localPlayer),
        {m_range, m_range, m_range},
        0x100
    };

    std::vector<EspTarget> nextTargets;
    for (const auto& entry : nearby.entries()) {
        auto* actor = entry.actor;
        if (!actor || actor == static_cast<bedrocktools::sdk::Actor*>(localPlayer)) continue;

        bool isPlayer = g_isPlayerFn ? g_isPlayerFn(actor) : false;
        if (m_playersOnly && !isPlayer) continue;

        EspTarget t;
        t.bounds   = actor->bounds();
        t.pos      = actor->position();
        t.distance = std::sqrt(entry.distanceSquared);
        t.isPlayer = isPlayer;
        t.isHurt   = actor->hurtTime() > 0;
        if (isPlayer) {
            t.name = static_cast<bedrocktools::sdk::Player*>(actor)->name();
        }
        nextTargets.push_back(std::move(t));
    }

    std::lock_guard<std::mutex> lock(m_mutex);
    m_camPos  = camPos;
    m_camRot  = camRot;
    m_targets = std::move(nextTargets);
}

bool WorixEspModule::worldToScreen(const bedrocktools::sdk::Vec3& worldPos,
                                   const bedrocktools::sdk::Vec3& camPos,
                                   const bedrocktools::sdk::Vec2& camRot,
                                   float& outX, float& outY) const {
    float dx = worldPos.x - camPos.x;
    float dy = worldPos.y - camPos.y;
    float dz = worldPos.z - camPos.z;

    float pitch = camRot.x * kDegToRad;
    float yaw   = camRot.y * kDegToRad;

    float sinY = std::sin(yaw),   cosY = std::cos(yaw);
    float sinP = std::sin(pitch), cosP = std::cos(pitch);

    float fwdX = -sinY * cosP, fwdY = -sinP, fwdZ = cosY * cosP;
    float rightX = -cosY,      rightY = 0.f, rightZ = -sinY;
    float upX = -sinY * sinP,  upY = cosP,   upZ = cosY * sinP;

    float depth = dx * fwdX + dy * fwdY + dz * fwdZ;
    if (depth < 0.1f) return false;

    float localX = dx * rightX + dy * rightY + dz * rightZ;
    float localY = dx * upX    + dy * upY    + dz * upZ;

    float tanHalfFov = std::tan((m_fov * 0.5f) * kDegToRad);
    float aspect = m_screenW / m_screenH;

    outX = (m_screenW * 0.5f) * (1.0f + localX / (depth * tanHalfFov * aspect));
    outY = (m_screenH * 0.5f) * (1.0f - localY / (depth * tanHalfFov));
    return true;
}

void WorixEspModule::onFrame() {
    if (!enabled) return;

    std::vector<EspTarget> targets;
    bedrocktools::sdk::Vec3 camPos;
    bedrocktools::sdk::Vec2 camRot;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_targets.empty()) return;
        targets = m_targets;
        camPos  = m_camPos;
        camRot  = m_camRot;
    }

    std::vector<std::string> labelStorage;
    labelStorage.reserve(targets.size());

    std::vector<PLModMenu_DrawCommand> cmds;
    cmds.reserve(targets.size() * 6);

    for (const auto& t : targets) {
        const auto& b = t.bounds;
        bedrocktools::sdk::Vec3 corners[8] = {
            {b.min.x, b.min.y, b.min.z}, {b.max.x, b.min.y, b.min.z},
            {b.min.x, b.max.y, b.min.z}, {b.max.x, b.max.y, b.min.z},
            {b.min.x, b.min.y, b.max.z}, {b.max.x, b.min.y, b.max.z},
            {b.min.x, b.max.y, b.max.z}, {b.max.x, b.max.y, b.max.z}
        };

        float minX = 1e9f, minY = 1e9f, maxX = -1e9f, maxY = -1e9f;
        bool visible = false;
        for (const auto& c : corners) {
            float sx, sy;
            if (worldToScreen(c, camPos, camRot, sx, sy)) {
                minX = std::min(minX, sx); minY = std::min(minY, sy);
                maxX = std::max(maxX, sx); maxY = std::max(maxY, sy);
                visible = true;
            }
        }
        if (!visible) continue;

        float w = maxX - minX;
        float h = maxY - minY;
        uint32_t color = t.isHurt ? m_hurtColor : (t.isPlayer ? m_playerColor : m_mobColor);

        if (m_boxStyle == 1) {
            PLModMenu_DrawCommand fill{};
            fill.type  = PL_DRAW_RECT_FILLED;
            fill.x = minX; fill.y = minY; fill.w = w; fill.h = h;
            fill.color = (0x35 << 24) | (color & 0x00FFFFFF);
            cmds.push_back(fill);
        }

        if (m_boxStyle == 0 || m_boxStyle == 1) {
            PLModMenu_DrawCommand box{};
            box.type = PL_DRAW_RECT;
            box.x = minX; box.y = minY; box.w = w; box.h = h;
            box.color = color;
            cmds.push_back(box);
        } else if (m_boxStyle == 2) {
            float cw = w * 0.25f;
            float ch = h * 0.25f;
            auto addLine = [&](float x1, float y1, float x2, float y2) {
                PLModMenu_DrawCommand l{};
                l.type = PL_DRAW_LINE;
                l.x = x1; l.y = y1; l.w = x2; l.h = y2; l.color = color;
                cmds.push_back(l);
            };
            addLine(minX, minY, minX + cw, minY); addLine(minX, minY, minX, minY + ch);
            addLine(maxX, minY, maxX - cw, minY); addLine(maxX, minY, maxX, minY + ch);
            addLine(minX, maxY, minX + cw, maxY); addLine(minX, maxY, minX, maxY - ch);
            addLine(maxX, maxY, maxX - cw, maxY); addLine(maxX, maxY, maxX, maxY - ch);
        }

        if (m_showName || m_showDist) {
            std::string label;
            if (m_showName && !t.name.empty()) label += t.name;
            if (m_showDist) {
                char buf[32];
                snprintf(buf, sizeof(buf), "%s[%.1fm]", label.empty() ? "" : " ", t.distance);
                label += buf;
            }
            if (!label.empty()) {
                labelStorage.push_back(std::move(label));
                PLModMenu_DrawCommand txt{};
                txt.type  = PL_DRAW_TEXT;
                txt.x     = minX;
                txt.y     = minY - 22.0f;
                txt.w     = std::max(w, 120.0f);
                txt.h     = 20.0f;
                txt.size  = 22.0f;
                txt.color = 0xFFFFFFFF;
                txt.text  = labelStorage.back().c_str();
                cmds.push_back(txt);
            }
        }

        if (m_tracers) {
            PLModMenu_DrawCommand line{};
            line.type = PL_DRAW_LINE;
            line.x = m_screenW * 0.5f; line.y = m_screenH;
            line.w = (minX + maxX) * 0.5f; line.h = maxY;
            line.color = color;
            cmds.push_back(line);
        }
    }

    if (!cmds.empty()) submitDrawCommands(moduleId, cmds);
}

void WorixEspModule::loadConfig(const nlohmann::json& j) {
    Module::loadConfig(j);
    if (j.contains("range"))       m_range       = j["range"].get<float>();
    if (j.contains("playersOnly")) m_playersOnly = j["playersOnly"].get<bool>();
    if (j.contains("showName"))    m_showName    = j["showName"].get<bool>();
    if (j.contains("showDist"))    m_showDist    = j["showDist"].get<bool>();
    if (j.contains("tracers"))     m_tracers     = j["tracers"].get<bool>();
    if (j.contains("boxStyle"))    m_boxStyle    = j["boxStyle"].get<int>();
    if (j.contains("playerColor")) m_playerColor = j["playerColor"].get<uint32_t>();
    if (j.contains("mobColor"))    m_mobColor    = j["mobColor"].get<uint32_t>();
    if (j.contains("fov"))         m_fov         = j["fov"].get<float>();
    if (j.contains("screenW"))     m_screenW     = j["screenW"].get<float>();
    if (j.contains("screenH"))     m_screenH     = j["screenH"].get<float>();
}

void WorixEspModule::saveConfig(nlohmann::json& j) {
    Module::saveConfig(j);
    j["range"]       = m_range;
    j["playersOnly"] = m_playersOnly;
    j["showName"]    = m_showName;
    j["showDist"]    = m_showDist;
    j["tracers"]     = m_tracers;
    j["boxStyle"]    = m_boxStyle;
    j["playerColor"] = m_playerColor;
    j["mobColor"]    = m_mobColor;
    j["fov"]         = m_fov;
    j["screenW"]     = m_screenW;
    j["screenH"]     = m_screenH;
}
