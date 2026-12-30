#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

// If a press and its release land in the same physics step, hold the release
// back until the next step, so the physics gets to see the button held.
struct SwiftState {
    bool pressed[2][4] = {};
    bool pending[2][4] = {};
};

static SwiftState s_state;

class $modify(SwiftLayer, GJBaseGameLayer) {
    static void onModify(auto& self) {
        // run before bots that inject inputs from this function
        (void)self.setHookPriorityPre("GJBaseGameLayer::processQueuedButtons", Priority::First);
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        if (button < 1 || button > 3 || !Mod::get()->getSettingValue<bool>("enabled")) {
            return GJBaseGameLayer::handleButton(down, button, isPlayer1);
        }
        int p = isPlayer1 ? 0 : 1;

        if (down) {
            if (s_state.pending[p][button]) {
                s_state.pending[p][button] = false;
                GJBaseGameLayer::handleButton(false, button, isPlayer1);
            }
            s_state.pressed[p][button] = true;
        }
        else if (s_state.pressed[p][button]) {
            s_state.pressed[p][button] = false;
            s_state.pending[p][button] = true;
            return;
        }

        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void processQueuedButtons(float dt, bool clearInputQueue) {
        for (int p = 0; p < 2; p++) {
            for (int b = 1; b <= 3; b++) {
                if (!s_state.pending[p][b]) continue;
                s_state.pending[p][b] = false;
                s_state.pressed[p][b] = false;
                this->handleButton(false, b, p == 0);
            }
        }

        GJBaseGameLayer::processQueuedButtons(dt, clearInputQueue);

        for (auto& player : s_state.pressed) {
            for (bool& value : player) value = false;
        }
    }
};

class $modify(PlayLayer) {
    void resetLevel() {
        s_state = {};
        PlayLayer::resetLevel();
        s_state = {};
    }

    void onQuit() {
        s_state = {};
        PlayLayer::onQuit();
    }
};
