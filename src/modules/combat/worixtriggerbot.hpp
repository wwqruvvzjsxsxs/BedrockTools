#pragma once

#include "../Module.hpp"

class WorixTriggerBotModule : public Module {
public:
    WorixTriggerBotModule();
    void onInit() override;
    void onEnable() override;
    void loadConfig(const nlohmann::json& j) override;
    void saveConfig(const nlohmann::json& j) override;

private:
    int m_tickCounter = 0;
    int m_delayTicks  = 4;
};
