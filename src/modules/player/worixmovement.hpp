#pragma once

#include "../Module.hpp"

class WorixMovementModule : public Module {
public:
    WorixMovementModule();
    void onInit() override;
    void loadConfig(const nlohmann::json& j) override;
    void saveConfig(const nlohmann::json& j) override;

private:
    bool  m_speedEnabled = true;
    float m_speed        = 0.35f;
    bool  m_jumpEnabled  = true;
    float m_jumpHeight   = 0.50f;
};
