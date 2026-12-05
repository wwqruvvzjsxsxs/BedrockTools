#pragma once

#include "../Module.hpp"
#include <bedrocktools/sdk/Types.hpp>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

struct EspTarget {
    bedrocktools::sdk::AABB bounds;
    bedrocktools::sdk::Vec3 pos;
    std::string name;
    float distance = 0.f;
    bool isPlayer = false;
    bool isHurt = false;
};

class WorixEspModule : public Module {
public:
    WorixEspModule();
    ~WorixEspModule() override = default;

    void onInit() override;
    void onDisable() override;
    void onFrame() override;
    void loadConfig(const nlohmann::json& j) override;
    void saveConfig(const nlohmann::json& j) override;

private:
    void onTick(bedrocktools::sdk::Player* localPlayer);
    bool worldToScreen(const bedrocktools::sdk::Vec3& worldPos,
                       const bedrocktools::sdk::Vec3& camPos,
                       const bedrocktools::sdk::Vec2& camRot,
                       float& outX, float& outY) const;

    std::mutex m_mutex;
    std::vector<EspTarget> m_targets;
    bedrocktools::sdk::Vec3 m_camPos{0.f, 0.f, 0.f};
    bedrocktools::sdk::Vec2 m_camRot{0.f, 0.f};

    float m_range = 32.0f;
    bool  m_playersOnly = false;
    bool  m_showName = true;
    bool  m_showDist = true;
    bool  m_tracers = true;

    // Стиль рамок: 0 = Контур, 1 = Контур + заливка, 2 = Только углы
    int m_boxStyle = 1;

    // Цвета ARGB (0xAARRGGBB)
    uint32_t m_playerColor = 0xFF00E5FF; // Голубой
    uint32_t m_mobColor    = 0xFFFF9100; // Оранжевый
    uint32_t m_hurtColor   = 0xFFFF3B30; // Красный при получении урона

    float m_fov = 70.0f;
    float m_screenW = 2400.0f;
    float m_screenH = 1080.0f;
};
