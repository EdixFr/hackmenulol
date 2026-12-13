#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include "State.hpp"

class HackMenu : public geode::Popup {
public:
    // Opens the menu unless it is already open
    static void open();
    static HackMenu* create();

    ~HackMenu();

protected:
    bool init();

    void addToggle(int tab, int row, char const* text, bool hm::State::* field);
    void showTab(int tab);
    void updateSpeedLabel();

    void onTab(cocos2d::CCObject* sender);
    void onToggle(cocos2d::CCObject* sender);
    void onSpeed(cocos2d::CCObject* sender);
    void onResetSpeed(cocos2d::CCObject*);

    std::array<std::vector<cocos2d::CCNode*>, 3> m_pages;
    std::array<ButtonSprite*, 3> m_tabs{};
    std::vector<bool hm::State::*> m_fields;
    cocos2d::CCLabelBMFont* m_speedLabel = nullptr;
    Slider* m_slider = nullptr;
};
