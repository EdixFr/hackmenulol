#pragma once

#include <Geode/Geode.hpp>

namespace hm {
    constexpr float kMinSpeed = 0.1f;
    constexpr float kMaxSpeed = 3.0f;

    struct State {
        // Toggles (saved between sessions)
        bool noclip = false;
        bool unlockAll = false;
        bool hud = true;
        bool accuracy = true;
        bool hitboxes = false;
        bool startPos = false;
        float speed = 1.f;

        // Runtime only
        bool menuOpen = false;   // true while the Hack Menu popup is on screen
        bool tainted = false;    // this attempt was touched by a cheat -> never save it
        bool hudDirty = false;   // HUD text needs redrawing on the next frame
        int frames = 0;          // frames played this attempt
        int hitFrames = 0;       // frames noclip saved you
        bool hitNow = false;
    };

    State& state();

    // Load / save the toggles through Geode's saved values
    void load();
    void save();

    // True if any gameplay-affecting cheat is currently enabled
    bool cheating();

    // Call after the user changes any toggle
    void changed();

    // Applies the speedhack (only inside a level, and never while the menu is open)
    void applySpeed();

    // Redraws the on-screen cheat HUD
    void refreshHud();

    float speedFromSlider(float v);
    float sliderFromSpeed(float speed);
}
