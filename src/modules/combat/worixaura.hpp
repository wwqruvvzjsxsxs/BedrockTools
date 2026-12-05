#pragma once

#include "../Module.hpp"
#include <bedrocktools/sdk/world/Actor.hpp>

class WorixAuraModule : public Module {
public:
    WorixAuraModule();
    ~WorixAuraModule() override = default;

    void onInit() override;
    void onEnable() override;
    void onDisable() override;
    void loadConfig(const nlohmann::json& j) override;
    void saveConfig(const nlohmann::json& j) override;

private:
    void onTick(bedrocktools::sdk::Player* localPlayer);

    int   m_tickCounter = 0;
    float m_range       = 4.2f;
    int   m_delayTicks  = 4;
    float m_turnSpeed   = 25.0f;
    bool  m_smoothAim   = true;
    bool  m_playersOnly = true;
};
