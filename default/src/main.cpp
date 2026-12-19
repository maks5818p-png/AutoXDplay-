#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/utils/web.hpp>

using namespace geode::prelude;

class $modify(AutoPlayLayer, PlayLayer) {
    struct Fields {
        bool m_autoPlay = false;
        ButtonSprite* m_btnSprite = nullptr;
        TaskHolder<web::WebResponse> m_webListener;
        std::string m_remoteData = "";
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) {
            return false;
        }

        // Create the "Auto play" button in the bottom-left corner
        m_fields->m_btnSprite = ButtonSprite::create(
            "Auto play",
            "goldFont.fnt",
            "GJ_button_04.png",
            0.6f
        );
        m_fields->m_btnSprite->setScale(0.65f);

        auto btn = CCMenuItemSpriteExtra::create(
            m_fields->m_btnSprite,
            this,
            menu_selector(AutoPlayLayer::onToggleAutoPlay)
        );

        auto menu = CCMenu::create();
        menu->setID("auto-play-menu"_spr);
        menu->setPosition({ 55.f, 25.f });
        menu->addChild(btn);

        if (m_uiLayer) {
            m_uiLayer->addChild(menu, 100);
        } else {
            this->addChild(menu, 100);
        }

        return true;
    }

    void fetchFromHttps(std::string const& url) {
        auto req = web::WebRequest();
        req.userAgent("GeodeAutoPlayMod/1.0");

        m_fields->m_webListener.spawn(
            req.get(url),
            [this](web::WebResponse res) {
                if (res.ok()) {
                    m_fields->m_remoteData = res.string().unwrapOr("");
                    log::info("Loaded HTTPS data: {}", m_fields->m_remoteData);
                } else {
                    log::warn("HTTPS request failed with code: {}", res.code());
                }
            }
        );
    }

    void onToggleAutoPlay(CCObject*) {
        m_fields->m_autoPlay = !m_fields->m_autoPlay;

        if (m_fields->m_autoPlay) {
            m_fields->m_btnSprite->setColor({ 100, 255, 100 }); // Green when ON

            std::string myUrl = "https://github.io";
            this->fetchFromHttps(myUrl);
        } else {
            m_fields->m_btnSprite->setColor({ 255, 255, 255 }); // White when OFF
            this->releaseButton(PlayerButton::Jump);
        }
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        if (!m_fields->m_autoPlay || !m_player1 || m_player1->m_isDead) {
            return;
        }

        // Basic Cube hazard lookahead auto-play
        bool hazardAhead = false;
        CCPoint playerPos = m_player1->getPosition();

        for (auto* obj : CCArrayExt<GameObject*>(m_objects)) {
            if (!obj) continue;

            if (obj->m_objectType == GameObjectType::Hazard) {
                float dx = obj->getPositionX() - playerPos.x;
                float dy = std::abs(obj->getPositionY() - playerPos.y);

                if (dx > 30.f && dx < 95.f && dy < 35.f) {
                    hazardAhead = true;
                    break;
                }
            }
        }

        if (hazardAhead && m_player1->m_isOnGround) {
            this->pushButton(PlayerButton::Jump);
        } else if (!hazardAhead) {
            this->releaseButton(PlayerButton::Jump);
        }
    }
};
