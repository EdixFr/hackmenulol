#include "HackMenu.hpp"
#include "State.hpp"

using namespace geode::prelude;

static HackMenu* s_instance = nullptr;

HackMenu* HackMenu::create() {
    auto ret = new HackMenu();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

void HackMenu::open() {
    if (s_instance) return;
    if (auto menu = HackMenu::create()) {
        menu->show();
    }
}

HackMenu::~HackMenu() {
    if (s_instance == this) s_instance = nullptr;
    hm::state().menuOpen = false;
    hm::applySpeed(); // put the speedhack back
}

bool HackMenu::init() {
    if (!Popup::init(320.f, 230.f, "square01_001.png")) return false;

    s_instance = this;
    this->setID("hack-menu"_spr);
    this->setTitle("Hack Menu", "bigFont.fnt", 0.6f);

    // Keep the popup's own animations at normal speed while it's open
    hm::state().menuOpen = true;
    hm::applySpeed();

    char const* names[] = {"Player", "Level", "Global"};
    for (int i = 0; i < 3; i++) {
        m_tabs[i] = ButtonSprite::create(names[i], 70, true, "bigFont.fnt", "GJ_button_04.png", 28.f, 0.6f);
        auto btn = CCMenuItemSpriteExtra::create(m_tabs[i], this, menu_selector(HackMenu::onTab));
        btn->setTag(i);
        m_buttonMenu->addChildAtPosition(btn, Anchor::Top, {-92.f + i * 92.f, -52.f});
    }

    // Player tab
    this->addToggle(0, 0, "Noclip", &hm::State::noclip);
    this->addToggle(0, 1, "Noclip Accuracy", &hm::State::accuracy);

    m_speedLabel = CCLabelBMFont::create("", "bigFont.fnt");
    m_speedLabel->setScale(0.45f);
    m_mainLayer->addChildAtPosition(m_speedLabel, Anchor::Bottom, {0.f, 72.f});

    auto resetSpr = ButtonSprite::create("Reset");
    resetSpr->setScale(0.5f);
    auto resetBtn = CCMenuItemSpriteExtra::create(resetSpr, this, menu_selector(HackMenu::onResetSpeed));
    m_buttonMenu->addChildAtPosition(resetBtn, Anchor::BottomRight, {-36.f, 46.f});

    m_slider = Slider::create(this, menu_selector(HackMenu::onSpeed), 0.7f);
    m_slider->setValue(hm::sliderFromSpeed(hm::state().speed));
    m_mainLayer->addChildAtPosition(m_slider, Anchor::Bottom, {0.f, 46.f});
    m_pages[0].insert(m_pages[0].end(), {m_speedLabel, resetBtn, m_slider});

    // Level tab
    this->addToggle(1, 0, "Show Hitboxes", &hm::State::hitboxes);
    this->addToggle(1, 1, "StartPos Switcher", &hm::State::startPos);

    // Global tab
    this->addToggle(2, 0, "Unlock All Icons & Colors", &hm::State::unlockAll);
    this->addToggle(2, 1, "Cheat HUD", &hm::State::hud);

    auto footer = CCLabelBMFont::create("Safe Mode: cheated attempts are never saved", "chatFont.fnt");
    footer->setScale(0.6f);
    footer->setOpacity(160);
    m_mainLayer->addChildAtPosition(footer, Anchor::Bottom, {0.f, 16.f});

    this->updateSpeedLabel();
    this->showTab(0);
    return true;
}

void HackMenu::addToggle(int tab, int row, char const* text, bool hm::State::* field) {
    float y = -90.f - row * 32.f;

    auto toggler = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(HackMenu::onToggle), 0.7f);
    toggler->toggle(hm::state().*field);
    toggler->setTag(static_cast<int>(m_fields.size()));
    m_fields.push_back(field);
    m_buttonMenu->addChildAtPosition(toggler, Anchor::TopLeft, {44.f, y});

    auto label = CCLabelBMFont::create(text, "bigFont.fnt");
    label->limitLabelWidth(220.f, 0.5f, 0.2f);
    label->setAnchorPoint({0.f, 0.5f});
    m_mainLayer->addChildAtPosition(label, Anchor::TopLeft, {68.f, y});

    m_pages[tab].insert(m_pages[tab].end(), {toggler, label});
}

void HackMenu::showTab(int tab) {
    for (int i = 0; i < 3; i++) {
        for (auto node : m_pages[i]) node->setVisible(i == tab);
        m_tabs[i]->setColor(i == tab ? ccColor3B{90, 255, 220} : ccColor3B{150, 150, 150});
    }
}

void HackMenu::updateSpeedLabel() {
    m_speedLabel->setString(fmt::format("Speed: {:.2f}x", hm::state().speed).c_str());
}

void HackMenu::onTab(CCObject* sender) {
    this->showTab(static_cast<CCNode*>(sender)->getTag());
}

// The toggler's visual state flips by itself; we flip the matching setting
void HackMenu::onToggle(CCObject* sender) {
    auto field = m_fields[static_cast<CCNode*>(sender)->getTag()];
    hm::state().*field = !(hm::state().*field);
    hm::changed();
}

void HackMenu::onSpeed(CCObject* sender) {
    auto thumb = static_cast<SliderThumb*>(sender);
    hm::state().speed = hm::speedFromSlider(thumb->getValue());
    this->updateSpeedLabel();
    hm::changed();
}

void HackMenu::onResetSpeed(CCObject*) {
    hm::state().speed = 1.f;
    m_slider->setValue(hm::sliderFromSpeed(1.f));
    this->updateSpeedLabel();
    hm::changed();
}
