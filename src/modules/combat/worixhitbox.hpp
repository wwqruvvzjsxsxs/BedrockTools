#pragma once

#include "../Module.hpp"

class WorixHitboxModule : public Module {
public:
    WorixHitboxModule();
    void onInit() override;
    void loadConfig(const nlohmann::json& j) override;
    void saveConfig(const nlohmann::json& j) override;

private:
    float m_range       = 12.0f;
    float m_extraWidth  = 0.6f;
    float m_extraHeight = 0.2f;
    bool  m_playersOnly = true;
};
