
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
            return static_cast<char>(std::toupper(c));
        });

    value.erase(std::remove_if(value.begin(), value.end(),
        [](unsigned char c) {
            return std::isspace(c);
        }), value.end());

    return value;
}

static std::string getKeyName(enumKeyCodes key) {
    int id = static_cast<int>(key);

    if (id >= static_cast<int>(KEY_A) &&
        id <= static_cast<int>(KEY_Z)) {
        return std::string(1, static_cast<char>(
            'A' + id - static_cast<int>(KEY_A)
        ));
    }

    switch (key) {
        case KEY_Zero: return "0";
        case KEY_One: return "1";
        case KEY_Two: return "2";
        case KEY_Three: return "3";
        case KEY_Four: return "4";
        case KEY_Five: return "5";
        case KEY_Six: return "6";
        case KEY_Seven: return "7";
        case KEY_Eight: return "8";
        case KEY_Nine: return "9";
        case KEY_F1: return "F1";
        case KEY_F2: return "F2";
        case KEY_F3: return "F3";
        case KEY_F4: return "F4";
        case KEY_F5: return "F5";
        case KEY_F6: return "F6";
        case KEY_F7: return "F7";
        case KEY_F8: return "F8";
        case KEY_F9: return "F9";
        case KEY_F10: return "F10";
        case KEY_F11: return "F11";
        case KEY_F12: return "F12";
        case KEY_Space: return "SPACE";
        case KEY_Escape: return "ESCAPE";
        case KEY_Tab: return "TAB";
        case KEY_Enter: return "ENTER";
        case KEY_Backspace: return "BACKSPACE";
        case KEY_Shift: return "SHIFT";
        case KEY_Control: return "CONTROL";
        case KEY_Alt: return "ALT";
        case KEY_CapsLock: return "CAPSLOCK";
        case KEY_Left: return "LEFT";
        case KEY_Right: return "RIGHT";
        case KEY_Up: return "UP";
        case KEY_Down: return "DOWN";
        case KEY_Delete: return "DELETE";
        case KEY_Insert: return "INSERT";
        case KEY_Home: return "HOME";
        case KEY_End: return "END";
        case KEY_PageUp: return "PAGEUP";
        case KEY_PageDown: return "PAGEDOWN";
        case KEY_NumPad0: return "NUMPAD0";
        case KEY_NumPad1: return "NUMPAD1";
        case KEY_NumPad2: return "NUMPAD2";
        case KEY_NumPad3: return "NUMPAD3";
        case KEY_NumPad4: return "NUMPAD4";
        case KEY_NumPad5: return "NUMPAD5";
        case KEY_NumPad6: return "NUMPAD6";
        case KEY_NumPad7: return "NUMPAD7";
        case KEY_NumPad8: return "NUMPAD8";
        case KEY_NumPad9: return "NUMPAD9";
        default: return std::to_string(id);
    }
}

static bool listContains(const std::string& list, enumKeyCodes key) {
    std::stringstream stream(list);
    std::string item;

    std::string name = normalize(getKeyName(key));
    std::string code = std::to_string(static_cast<int>(key));

    while (std::getline(stream, item, ',')) {
        item = normalize(item);

        if (item == name || item == code)
            return true;
    }

    return false;
}

static bool isBlacklisted(enumKeyCodes key) {
    auto blacklist =
        Mod::get()->getSettingValue<std::string>("blacklist");

    return listContains(blacklist, key);
}

static bool isAllowed(enumKeyCodes key) {
    auto preset =
        Mod::get()->getSettingValue<std::string>("preset");

    if (preset == "All Keys")
        return true;

    int id = static_cast<int>(key);

    if (preset == "Letters Only") {
        return id >= static_cast<int>(KEY_A) &&
               id <= static_cast<int>(KEY_Z);
    }

    if (preset == "Numbers Only") {
        switch (key) {
            case KEY_Zero:
            case KEY_One:
            case KEY_Two:
            case KEY_Three:
            case KEY_Four:
            case KEY_Five:
            case KEY_Six:
            case KEY_Seven:
            case KEY_Eight:
            case KEY_Nine:
                return true;
            default:
                return false;
        }
    }

    if (preset == "Function Keys Only") {
        switch (key) {
            case KEY_F1:
            case KEY_F2:
            case KEY_F3:
            case KEY_F4:
            case KEY_F5:
            case KEY_F6:
            case KEY_F7:
            case KEY_F8:
            case KEY_F9:
            case KEY_F10:
            case KEY_F11:
            case KEY_F12:
                return true;
            default:
                return false;
        }
    }

    if (preset == "Custom") {
        auto customKeys =
            Mod::get()->getSettingValue<std::string>("customKeys");

        return listContains(customKeys, key);
    }

    return false;
}

static void updateJump(bool down) {
    if (!currentLayer || jumpHeld == down)
        return;

    currentLayer->handleButton(down, 1, true);
    jumpHeld = down;
}

class $modify(EveryKeyJumpKeyboard, CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(
        enumKeyCodes key,
        bool isKeyDown,
        bool isKeyRepeat,
        double timestamp
    ) {
        bool result = CCKeyboardDispatcher::dispatchKeyboardMSG(
            key, isKeyDown, isKeyRepeat, timestamp
        );

        if (key == KEY_Unknown)
            return result;

        int id = static_cast<int>(key);

        if (isKeyDown && !isKeyRepeat) {
            if (
                Mod::get()->getSettingValue<bool>("enabled") &&
                isAllowed(key) &&
                !isBlacklisted(key)
            ) {
                if (heldKeys.insert(id).second && heldKeys.size() == 1)
                    updateJump(true);
            }
        }
        else if (!isKeyDown) {
            heldKeys.erase(id);

            if (heldKeys.empty())
                updateJump(false);
        }

        return result;
    }
};

class $modify(EveryKeyJumpPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects))
            return false;

        currentLayer = this;
        jumpHeld = false;

        return true;
    }

    void update(float dt) {
        PlayLayer::update(dt);

        currentLayer = this;

        if (!Mod::get()->getSettingValue<bool>("enabled")) {
            heldKeys.clear();
            updateJump(false);
            return;
        }

        if (!m_player1 || m_player1->m_isDead) {
            jumpHeld = false;
            return;
        }

        if (!heldKeys.empty())
            updateJump(true);
        else
            updateJump(false);
    }

    void onQuit() {
        if (currentLayer == this)
            currentLayer = nullptr;

        heldKeys.clear();
        jumpHeld = false;

        PlayLayer::onQuit();
    }
};
