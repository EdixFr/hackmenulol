#include <Geode/Geode.hpp>
#include <Geode/loader/GameEvent.hpp>
#include <Geode/loader/ModEvent.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>

#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJGameLevel.hpp>
#include <Geode/modify/GameManager.hpp>

#include "HackMenu.hpp"
#include "State.hpp"

using namespace geode::prelude;

// ---------------------------------------------------------------------------------------------
// Startup: load saved toggles, register the open-menu keybind
// ---------------------------------------------------------------------------------------------

$on_mod(DataLoaded) {
    hm::load();
}

$on_game(Loaded) {
    listenForKeybindSettingPresses("open-key", [](Keybind const&, bool down, bool repeat, double) {
        if (down && !repeat) {
            HackMenu::open();
        }
    });
}

// ---------------------------------------------------------------------------------------------
// Small round "HM" button used on the main menu and the pause menu
// ---------------------------------------------------------------------------------------------

static CCMenuItemSpriteExtra* makeMenuButton(CCObject* target, SEL_MenuHandler callback) {
    auto text = CCLabelBMFont::create("HM", "bigFont.fnt");
    text->setScale(0.7f);
    auto spr = CircleButtonSprite::create(text, CircleBaseColor::Green, CircleBaseSize::Medium);
    auto btn = CCMenuItemSpriteExtra::create(spr, target, callback);
    btn->setID("hack-menu-button"_spr);
    return btn;
}

// Adds the button to an existing node-ids menu, or to a menu of our own if it isn't there
static void placeButton(CCNode* parent, char const* menuID, CCMenuItemSpriteExtra* btn, CCPoint fallbackPos) {
    if (auto menu = typeinfo_cast<CCMenu*>(parent->getChildByID(menuID))) {
        menu->addChild(btn);
        menu->updateLayout();
        return;
    }
    auto menu = CCMenu::create();
    menu->setID("hack-menu-fallback"_spr);
    menu->setPosition(fallbackPos);
    menu->addChild(btn);
    parent->addChild(menu, 100);
}

// ---------------------------------------------------------------------------------------------
// Menu buttons
// ---------------------------------------------------------------------------------------------

class $modify(HMMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        // Safety net: make sure the speedhack never leaks into the menus
        hm::applySpeed();

        placeButton(
            this, "bottom-menu",
            makeMenuButton(this, menu_selector(HMMenuLayer::onHackMenu)),
            {40.f, 40.f}
        );
        return true;
    }

    void onHackMenu(CCObject*) {
        HackMenu::open();
    }
};

class $modify(HMPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto win = CCDirector::get()->getWinSize();
        placeButton(
            this, "right-button-menu",
            makeMenuButton(this, menu_selector(HMPauseLayer::onHackMenu)),
            {win.width - 40.f, 40.f}
        );
    }

    void onHackMenu(CCObject*) {
        HackMenu::open();
    }
};

// ---------------------------------------------------------------------------------------------
// Gameplay: Noclip, Speedhack, cheat HUD and Safe Mode
// ---------------------------------------------------------------------------------------------

class $modify(HMPlayLayer, PlayLayer) {
    struct Fields {
        std::vector<StartPosObject*> startPositions;
        CCMenu* switcher = nullptr;
        CCLabelBMFont* counter = nullptr;
        bool drewHitboxes = false;
    };

    void addObject(GameObject* object) {
        PlayLayer::addObject(object);
        if (object->m_objectID == 31) {
            m_fields->startPositions.push_back(static_cast<StartPosObject*>(object));
        }
    }

    // -1 means "start of the level"
    int startPosIndex() {
        auto& list = m_fields->startPositions;
        auto it = std::find(list.begin(), list.end(), m_startPosObject);
        return it == list.end() ? -1 : static_cast<int>(it - list.begin());
    }

    void stepStartPos(int dir) {
        auto& list = m_fields->startPositions;
        if (list.empty() || !hm::state().startPos || m_isPaused) return;
        int count = static_cast<int>(list.size()) + 1;
        int next = (this->startPosIndex() + 1 + dir + count) % count - 1;
        this->switchToStartPosObject(next < 0 ? nullptr : list[next]);
    }

    void onPrevStartPos(CCObject*) { this->stepStartPos(-1); }
    void onNextStartPos(CCObject*) { this->stepStartPos(1); }

    void createSwitcher() {
        auto win = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create();
        menu->setID("startpos-switcher"_spr);
        menu->setPosition({win.width / 2.f, 24.f});

        auto add = [&](char const* text, float x, SEL_MenuHandler callback) {
            auto spr = ButtonSprite::create(text);
            spr->setScale(0.5f);
            spr->setOpacity(120);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, callback);
            btn->setPosition({x, 0.f});
            menu->addChild(btn);
        };
        add("<", -45.f, menu_selector(HMPlayLayer::onPrevStartPos));
        add(">", 45.f, menu_selector(HMPlayLayer::onNextStartPos));

        auto counter = CCLabelBMFont::create("", "bigFont.fnt");
        counter->setScale(0.4f);
        counter->setOpacity(150);
        menu->addChild(counter);

        m_uiLayer->addChild(menu, 100);
        m_fields->switcher = menu;
        m_fields->counter = counter;
    }

    void updateExtras() {
        auto& s = hm::state();
        if (auto menu = m_fields->switcher) {
            int total = static_cast<int>(m_fields->startPositions.size());
            menu->setVisible(s.startPos && total > 0);
            m_fields->counter->setString(fmt::format("{}/{}", this->startPosIndex() + 1, total).c_str());
        }
        if (!m_debugDrawNode) return;
        if (s.hitboxes) {
            m_isDebugDrawEnabled = true;
            m_debugDrawNode->setVisible(true);
            this->updateDebugDraw();
            m_fields->drewHitboxes = true;
        }
        else if (m_fields->drewHitboxes) {
            m_isDebugDrawEnabled = false;
            m_debugDrawNode->clear();
            m_debugDrawNode->setVisible(false);
            m_fields->drewHitboxes = false;
        }
    }

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();

        auto& s = hm::state();
        s.tainted = hm::cheating();
        s.frames = s.hitFrames = 0;
        s.hitNow = false;

        std::sort(m_fields->startPositions.begin(), m_fields->startPositions.end(),
            [](auto a, auto b) { return a->getPositionX() < b->getPositionX(); });
        this->createSwitcher();

        auto hud = CCLabelBMFont::create("", "bigFont.fnt");
        hud->setID("cheat-hud"_spr);
        hud->setScale(0.35f);
        hud->setOpacity(170);
        hud->setColor({255, 110, 110});
        hud->setAnchorPoint({0.f, 0.f});
        hud->setAlignment(kCCTextAlignmentLeft);
        hud->setPosition({8.f, 8.f});
        m_uiLayer->addChild(hud, 100);

        hm::applySpeed();
        hm::refreshHud();
    }

    void resetLevel() {
        PlayLayer::resetLevel();

        // New attempt: it's only "tainted" if a cheat is on right now
        auto& s = hm::state();
        s.tainted = hm::cheating();
        s.frames = s.hitFrames = 0;
        s.hitNow = false;
        s.hudDirty = true;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        auto& s = hm::state();
        if (s.noclip && !m_isPaused) {
            s.frames++;
            if (s.hitNow) s.hitFrames++;
            s.hitNow = false;
            s.hudDirty = true;
        }
        this->updateExtras();

        // Redraw the HUD at most once per frame, and only when something changed
        if (hm::state().hudDirty) {
            hm::refreshHud();
        }
    }

    // Noclip. The game's own anti-cheat spike is always forwarded to the original function.
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        auto& s = hm::state();
        if (s.noclip && object != m_anticheatSpike) {
            s.hitNow = true;
            s.tainted = true;
            s.hudDirty = true;
            return;
        }
        PlayLayer::destroyPlayer(player, object);
    }

    // Safe Mode, part 1: a cheated completion is treated as a test-mode completion,
    // which the game does not save or submit.
    void levelComplete() {
        bool wasTestMode = m_isTestMode;
        if (hm::state().tainted || hm::cheating()) {
            m_isTestMode = true;
        }
        PlayLayer::levelComplete();
        m_isTestMode = wasTestMode;
    }

    // Leaving the level: put the game speed back
    void onQuit() {
        if (auto director = CCDirector::get()) {
            director->getScheduler()->setTimeScale(1.f);
        }
        PlayLayer::onQuit();
    }

    void onExit() {
        if (auto director = CCDirector::get()) {
            director->getScheduler()->setTimeScale(1.f);
        }
        PlayLayer::onExit();
    }
};

// Safe Mode, part 2: never save best-percent / practice percent for a cheated attempt
class $modify(HMGameLevel, GJGameLevel) {
    void savePercentage(int percent, bool isPracticeMode, int clicks, int attempts, bool isChkValid) {
        if (PlayLayer::get() && (hm::state().tainted || hm::cheating())) {
            return;
        }
        GJGameLevel::savePercentage(percent, isPracticeMode, clicks, attempts, isChkValid);
    }
};

// ---------------------------------------------------------------------------------------------
// Unlock All Icons & Colors
// ---------------------------------------------------------------------------------------------

class $modify(HMGameManager, GameManager) {
    bool isIconUnlocked(int id, IconType type) {
        if (hm::state().unlockAll) return true;
        return GameManager::isIconUnlocked(id, type);
    }

    bool isColorUnlocked(int id, UnlockType type) {
        if (hm::state().unlockAll) return true;
        return GameManager::isColorUnlocked(id, type);
    }
};

// StartPos keybinds (the on-screen arrows do the same on mobile)
$on_game(Loaded) {
    auto bind = [](char const* key, int dir) {
        listenForKeybindSettingPresses(key, [dir](Keybind const&, bool down, bool repeat, double) {
            if (!down || repeat) return;
            if (auto pl = PlayLayer::get()) static_cast<HMPlayLayer*>(pl)->stepStartPos(dir);
        });
    };
    bind("prev-startpos", -1);
    bind("next-startpos", 1);
}
