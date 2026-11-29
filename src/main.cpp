
#include <Geode/Geode.hpp>
#include <Geode/modify/CCKeyboardDispatcher.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <unordered_set>
#include <string>
#include <sstream>
#include <algorithm>
#include <cctype>

using namespace geode::prelude;

static std::unordered_set<int> heldKeys;
static PlayLayer* currentLayer = nullptr;
static bool jumpHeld = false;

static std::string normalize(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });

    value.erase(std::remove_if(value.begin(), value.end(),
        [](unsigned char c) {
            return std::isspace(c);
        }), value.end());

    return value;
}

static bool containsKey(const std::string& list, const std::string& key) {
    std::stringstream stream(list);
    std::string item;

    while (std::getline(stream, item, ',')) {
        if (normalize(item) == normalize(key))
            return true;
    }

    return false;
}

static bool isBlacklisted(int key) {
    auto blacklist =
        Mod::get()->getSettingValue<std::string>("blacklist");

    return containsKey(blacklist, std::to_string(key));
}

static bool isAllowed(enumKeyCodes key) {
    int id = static_cast<int>(key);

    auto preset =
        Mod::get()->getSettingValue<std::string>("preset");

    if (preset == "All Keys")
        return true;

    if (preset == "Letters Only")
        return id >= static_cast<int>(KEY_A) &&
               id <= static_cast<int>(KEY_Z);

    if (preset == "Numbers Only")
        return id >= static_cast<int>(KEY_0) &&
               id <= static_cast<int>(KEY_9);

    if (preset == "Function Keys Only")
        return id >= static_cast<int>(KEY_F1) &&
               id <= static_cast<int>(KEY_F12);

    if (preset == "Custom") {
        auto custom =
            Mod::get()->getSettingValue<std::string>("customKeys");

        return containsKey(custom, std::to_string(id));
    }

    return false;
}

class $modify(EveryKeyJumpKeyboard, CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(
        enumKeyCodes key,
        bool isKeyDown,
        bool isKeyRepeat,
        double timestamp
    ) {
        if (key != KEY_Unknown) {
            int id = static_cast<int>(key);

            if (isKeyDown && !isKeyRepeat) {
                if (
                    Mod::get()->getSettingValue<bool>("enabled") &&
                    isAllowed(key) &&
                    !isBlacklisted(id)
                ) {
                    heldKeys.insert(id);
                }
            }
            else if (!isKeyDown) {
                heldKeys.erase(id);
            }
        }

        return CCKeyboardDispatcher::dispatchKeyboardMSG(
            key, isKeyDown, isKeyRepeat, timestamp
        );
    }
};

class $modify(EveryKeyJumpPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects))
            return false;

        currentLayer = this;
        jumpHeld = false;

        return true;
    }

    void update(float dt) {
        PlayLayer::update(dt);

        if (currentLayer != this)
            return;

        bool enabled =
            Mod::get()->getSettingValue<bool>("enabled");

        if (!enabled) {
            heldKeys.clear();

            if (jumpHeld) {
                handleButton(false, 1, true);
                jumpHeld = false;
            }

            return;
        }

        if (!m_player1 || m_player1->m_isDead) {
            jumpHeld = false;
            return;
        }

        bool shouldHold = !heldKeys.empty();

        if (shouldHold != jumpHeld) {
            handleButton(shouldHold, 1, true);
            jumpHeld = shouldHold;
        }
    }

    void onQuit() {
        if (currentLayer == this)
            currentLayer = nullptr;

        heldKeys.clear();
        jumpHeld = false;

        PlayLayer::onQuit();
    }
};
