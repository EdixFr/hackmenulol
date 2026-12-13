#include "State.hpp"

using namespace geode::prelude;

namespace hm {
    State& state() {
        static State s;
        return s;
    }

    void load() {
        auto mod = Mod::get();
        auto& s = state();
        s.noclip = mod->getSavedValue<bool>("noclip", false);
        s.unlockAll = mod->getSavedValue<bool>("unlock-all", false);
        s.hud = mod->getSavedValue<bool>("hud", true);
        s.accuracy = mod->getSavedValue<bool>("accuracy", true);
        s.hitboxes = mod->getSavedValue<bool>("hitboxes", false);
        s.startPos = mod->getSavedValue<bool>("startpos", false);
        s.speed = std::clamp(
            static_cast<float>(mod->getSavedValue<double>("speed", 1.0)),
            kMinSpeed, kMaxSpeed
        );
    }

    void save() {
        auto mod = Mod::get();
        auto& s = state();
        mod->setSavedValue<bool>("noclip", s.noclip);
        mod->setSavedValue<bool>("unlock-all", s.unlockAll);
        mod->setSavedValue<bool>("hud", s.hud);
        mod->setSavedValue<bool>("accuracy", s.accuracy);
        mod->setSavedValue<bool>("hitboxes", s.hitboxes);
        mod->setSavedValue<bool>("startpos", s.startPos);
        mod->setSavedValue<double>("speed", static_cast<double>(s.speed));
    }

    bool cheating() {
        auto& s = state();
        return s.noclip || s.hitboxes || std::abs(s.speed - 1.f) > 0.001f;
    }

    void changed() {
        auto& s = state();
        // Safe Mode: once a cheat has been on during an attempt, that attempt is never saved,
        // even if the cheat is switched off again afterwards.
        if (cheating()) s.tainted = true;
        save();
        applySpeed();
        refreshHud();
    }

    void applySpeed() {
        auto& s = state();
        float scale = (PlayLayer::get() && !s.menuOpen) ? s.speed : 1.f;
        if (auto director = CCDirector::get()) {
            director->getScheduler()->setTimeScale(scale);
        }
    }

    void refreshHud() {
        auto pl = PlayLayer::get();
        if (!pl || !pl->m_uiLayer) return;

        auto label = typeinfo_cast<CCLabelBMFont*>(pl->m_uiLayer->getChildByID("cheat-hud"_spr));
        if (!label) return;

        auto& s = state();
        s.hudDirty = false;

        if (!s.hud || !cheating()) {
            label->setVisible(false);
            return;
        }

        std::string text = "CHEATS ON - this attempt will not be saved";
        if (s.noclip) {
            text += "\nNoclip";
            if (s.accuracy) {
                float acc = s.frames ? 100.f * (s.frames - s.hitFrames) / s.frames : 100.f;
                text += fmt::format(": {:.2f}% accuracy", acc);
            }
        }
        if (s.hitboxes) text += "\nHitboxes";
        if (std::abs(s.speed - 1.f) > 0.001f) {
            text += fmt::format("\nSpeed: {:.2f}x", s.speed);
        }
        label->setString(text.c_str());
        label->setVisible(true);
    }

    float speedFromSlider(float v) {
        float raw = kMinSpeed + std::clamp(v, 0.f, 1.f) * (kMaxSpeed - kMinSpeed);
        return std::clamp(std::round(raw * 20.f) / 20.f, kMinSpeed, kMaxSpeed); // 0.05 steps
    }

    float sliderFromSpeed(float speed) {
        return std::clamp((speed - kMinSpeed) / (kMaxSpeed - kMinSpeed), 0.f, 1.f);
    }
}
