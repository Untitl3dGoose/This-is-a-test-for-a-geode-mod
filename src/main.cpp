#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/ui/TextInput.hpp>

using namespace geode::prelude;

namespace {
    bool s_enabled = false;
    float s_x = 0.f;
    float s_y = 0.f;
    float s_rotation = 0.f;

    // Keep the player at the chosen spot, with no built-up falling speed
    void holdPlayer(PlayerObject* player) {
        player->setPosition({s_x, s_y});
        player->setRotation(s_rotation);
        player->m_yVelocity = 0.0;
    }
}

class PositionPopup : public geode::Popup {
protected:
    bool init() {
        if (!Popup::init(240.f, 160.f)) return false;
        this->setTitle("Position Settings");

        // Until enabled, start from where the player is now
        auto play = PlayLayer::get();
        if (!s_enabled && play && play->m_player1) {
            auto pos = play->m_player1->getPosition();
            s_x = pos.x;
            s_y = pos.y;
            s_rotation = play->m_player1->getRotation();
        }

        this->addField("X", s_x, 30.f);
        this->addField("Y", s_y, 0.f);
        this->addField("Rotation", s_rotation, -30.f);

        auto label = CCLabelBMFont::create("Enabled", "goldFont.fnt");
        label->setScale(0.6f);
        m_mainLayer->addChildAtPosition(label, Anchor::Bottom, {-18.f, 22.f});

        auto toggle = CCMenuItemToggler::createWithStandardSprites(
            this, menu_selector(PositionPopup::onToggle), 0.7f
        );
        toggle->toggle(s_enabled);
        m_buttonMenu->addChildAtPosition(toggle, Anchor::Bottom, {32.f, 22.f});

        return true;
    }

    // `value` must outlive the popup; only the globals above are passed in
    void addField(char const* name, float& value, float offsetY) {
        auto label = CCLabelBMFont::create(name, "bigFont.fnt");
        label->setScale(0.4f);
        m_mainLayer->addChildAtPosition(label, Anchor::Center, {-65.f, offsetY});

        auto input = TextInput::create(100.f, "0", "bigFont.fnt");
        input->setFilter("0123456789.-");
        input->setString(fmt::format("{:.2f}", value));
        input->setCallback([&value](std::string const& text) {
            value = numFromString<float>(text).unwrapOr(0.f);
        });
        input->setScale(0.8f);
        m_mainLayer->addChildAtPosition(input, Anchor::Center, {25.f, offsetY});
    }

    void onToggle(CCObject*) {
        s_enabled = !s_enabled;
    }

public:
    static PositionPopup* create() {
        auto ret = new PositionPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(SetPositionPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        // Own menu in the bottom right, so it doesn't depend on any other menu
        auto sprite = ButtonSprite::create("Set Pos");
        sprite->setScale(0.6f);
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(SetPositionPauseLayer::onPositionSettings)
        );
        button->setID("ps-pausebtn"_spr);

        auto menu = CCMenu::create();
        menu->setID("ps-menu"_spr);
        menu->setPosition({CCDirector::get()->getWinSize().width - 45.f, 30.f});
        menu->addChild(button);
        this->addChild(menu, 100);

        log::info("Added Set Pos button to the pause menu");
    }

    void onPositionSettings(CCObject*) {
        if (auto popup = PositionPopup::create()) popup->show();
    }
};

class $modify(SetPositionPlayerObject, PlayerObject) {
    void update(float dt) {
        PlayerObject::update(dt);
        auto play = PlayLayer::get();
        if (s_enabled && play && play->m_player1 == this) holdPlayer(this);
    }
};

class $modify(SetPositionPlayLayer, PlayLayer) {
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        // Again after the game's own movement and rotation for this frame
        if (s_enabled && m_player1) holdPlayer(m_player1);
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        if (s_enabled && m_player1) holdPlayer(m_player1);
    }

    void onExit() {
        s_enabled = false;
        PlayLayer::onExit();
    }
};
