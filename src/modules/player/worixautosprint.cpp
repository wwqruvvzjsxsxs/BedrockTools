#include "worixautosprint.hpp"
#include <bedrocktools/events/EventBus.hpp>
#include <bedrocktools/sdk/input/MoveInput.hpp>

WorixAutoSprintModule::WorixAutoSprintModule()
    : Module("Worix AutoSprint", "Automatically sprints on land and fast-swims in water.") {}

void WorixAutoSprintModule::onInit() {
    bedrocktools::events::bus().subscribe<bedrocktools::events::LocalPlayerPreTickEvent>(
        [this](auto& event) {
            if (!enabled || !event.player) return;

            auto* input = bedrocktools::sdk::moveInputComponent(event.player);
            if (!input) return;

            if (input->mRawInputState.get(MoveInputState::Flag::Up)) {
                input->mRawInputState.set(MoveInputState::Flag::SprintDown, true);
            }
        },
        bedrocktools::events::EventPriority::First
    );
}
