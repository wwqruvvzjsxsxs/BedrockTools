#include "worixmovement.hpp"
#include <bedrocktools/events/EventBus.hpp>
#include <bedrocktools/sdk/input/MoveInput.hpp>
#include <bedrocktools/sdk/world/Actor.hpp>
#include <cmath>

namespace {
struct StateVectorComponent {
    bedrocktools::sdk::Vec3 pos;
    bedrocktools::sdk::Vec3 prevPos;
    bedrocktools::sdk::Vec3 velocity;
};

constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;
}

WorixMovementModule::WorixMovementModule()
    : Module("Worix Movement", "Custom movement speed (ground/water/lava) and jump height.") {}

void WorixMovementModule::onInit() {
    bedrocktools::events::bus().subscribe<bedrocktools::events::LocalPlayerTickEvent>(
        [this](auto& event) {
            if (!enabled || !event.player) return;

            auto* state = static_cast<StateVectorComponent*>(event.player->stateVectorComponent());
            auto* input = bedrocktools::sdk::moveInputComponent(event.player);
            if (!state || !input) return;

            if (m_speedEnabled) {
                bool up    = input->mRawInputState.get(MoveInputState::Flag::Up);
                bool down  = input->mRawInputState.get(MoveInputState::Flag::Down);
                bool left  = input->mRawInputState.get(MoveInputState::Flag::Left);
                bool right = input->mRawInputState.get(MoveInputState::Flag::Right);

                float forward = (up ? 1.0f : 0.0f) - (down ? 1.0f : 0.0f);
                float strafe  = (left ? 1.0f : 0.0f) - (right ? 1.0f : 0.0f);

                if (forward != 0.0f || strafe != 0.0f) {
                    float yaw = event.player->rotation().y * kDegToRad;
                    float moveAngle = yaw + std::atan2(-strafe, forward);

                    state->velocity.x = -std::sin(moveAngle) * m_speed;
                    state->velocity.z =  std::cos(moveAngle) * m_speed;
                }
            }

            if (m_jumpEnabled) {
                bool jumping = input->mRawInputState.get(MoveInputState::Flag::JumpDown);
                if (jumping && state->velocity.y > 0.35f && state->velocity.y < 0.45f) {
                    state->velocity.y = m_jumpHeight;
                }
            }
        }
    );
}

void WorixMovementModule::loadConfig(const nlohmann::json& j) {
    Module::loadConfig(j);
    if (j.contains("speedEnabled")) m_speedEnabled = j["speedEnabled"].get<bool>();
    if (j.contains("speed"))        m_speed        = j["speed"].get<float>();
    if (j.contains("jumpEnabled"))  m_jumpEnabled  = j["jumpEnabled"].get<bool>();
    if (j.contains("jumpHeight"))   m_jumpHeight   = j["jumpHeight"].get<float>();
}

void WorixMovementModule::saveConfig(nlohmann::json& j) {
    Module::saveConfig(j);
    j["speedEnabled"] = m_speedEnabled;
    j["speed"]        = m_speed;
    j["jumpEnabled"]  = m_jumpEnabled;
    j["jumpHeight"]   = m_jumpHeight;
}
