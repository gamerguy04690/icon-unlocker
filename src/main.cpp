#include <Geode/Geode.hpp>
#include <Geode/modify/ItemInfoPopup.hpp>

using namespace geode::prelude;

// Offset of the Unlock button from the screen center. Tweak if it overlaps the popup.
static constexpr float BUTTON_OFFSET_Y = -118.f;

static bool isColorType(int t) {
    return t == 2 || t == 3;
}

static bool toIconType(int t, IconType& out) {
    switch (t) {
        case 1:  out = IconType::Cube; return true;
        case 4:  out = IconType::Ship; return true;
        case 5:  out = IconType::Ball; return true;
        case 6:  out = IconType::Ufo; return true;
        case 7:  out = IconType::Wave; return true;
        case 8:  out = IconType::Robot; return true;
        case 9:  out = IconType::Spider; return true;
        case 10: out = IconType::Special; return true;
        case 11: out = IconType::DeathEffect; return true;
        case 13: out = IconType::Swing; return true;
        case 14: out = IconType::Jetpack; return true;
        default: return false;
    }
}

static bool isUnlocked(int id, int t) {
    auto gm = GameManager::get();
    if (isColorType(t)) {
        return gm->isColorUnlocked(id, static_cast<UnlockType>(t));
    }
    IconType icon;
    if (!toIconType(t, icon)) return true;
    return gm->isIconUnlocked(id, icon);
}

static void unlockItem(int id, int t) {
    auto gm = GameManager::get();
    if (isColorType(t)) {
        gm->unlockColor(id, static_cast<UnlockType>(t));
    } else {
        IconType icon;
        if (toIconType(t, icon)) gm->unlockIcon(id, icon);
    }
}

// Replaces the locked-looking icon button in the icon kit with a fresh unlocked one.
static void refreshIconButtons(CCNode* node, int id, int unlockType) {
    if (!node) return;
    auto children = node->getChildren();
    if (!children) return;
    for (auto child : CCArrayExt<CCNode*>(children)) {
        if (auto btn = typeinfo_cast<CCMenuItemSpriteExtra*>(child)) {
            if (btn->getTag() == id) {
                if (auto old = typeinfo_cast<GJItemIcon*>(btn->getNormalImage())) {
                    auto fresh = GJItemIcon::createBrowserItem(static_cast<UnlockType>(unlockType), id);
                    if (fresh) {
                        fresh->setScale(old->getScale());
                        btn->setNormalImage(fresh);
                        fresh->setAnchorPoint({0.5f, 0.5f});
                        auto size = btn->getContentSize();
                        fresh->setPosition({size.width / 2.f, size.height / 2.f});
                    }
                    continue;
                }
            }
        }
        refreshIconButtons(child, id, unlockType);
    }
}

class $modify(UnlockerItemInfoPopup, ItemInfoPopup) {
    struct Fields {
        int m_id = 0;
        int m_type = 0;
    };

    bool init(int itemID, UnlockType type) {
        if (!ItemInfoPopup::init(itemID, type)) return false;

        int t = static_cast<int>(type);
        m_fields->m_id = itemID;
        m_fields->m_type = t;

        IconType dummy;
        if (!isColorType(t) && !toIconType(t, dummy)) return true;
        if (isUnlocked(itemID, t)) return true;

        auto spr = ButtonSprite::create("Unlock icon");
        spr->setScale(0.8f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(UnlockerItemInfoPopup::onUnlockIcon));
        btn->setID("unlock-icon-button"_spr);

        auto winSize = CCDirector::get()->getWinSize();
        btn->setPosition({winSize.width / 2.f, winSize.height / 2.f + BUTTON_OFFSET_Y});

        auto menu = CCMenu::create();
        menu->setID("unlock-icon-menu"_spr);
        menu->setPosition({0.f, 0.f});
        menu->setTouchPriority(m_buttonMenu->getTouchPriority());
        menu->addChild(btn);
        m_mainLayer->addChild(menu, 100);
        return true;
    }

    void onUnlockIcon(CCObject*) {
        if (Mod::get()->getSettingValue<bool>("confirm")) {
            createQuickPopup(
                "Unlock icon",
                "Unlock this icon?",
                "Cancel", "Unlock",
                [this](auto, bool yes) {
                    if (yes) this->finishUnlock();
                }
            );
        } else {
            this->finishUnlock();
        }
    }

    void finishUnlock() {
        unlockItem(m_fields->m_id, m_fields->m_type);
        GameManager::get()->save(false);
        if (!isColorType(m_fields->m_type)) {
            refreshIconButtons(CCDirector::get()->getRunningScene(), m_fields->m_id, m_fields->m_type);
        }
        if (Mod::get()->getSettingValue<bool>("sound")) {
            std::string name = Mod::get()->getSettingValue<std::string>("sound-file");
            if (name == "unlock.wav") name = "unlock.wav"_spr;
            FMODAudioEngine::sharedEngine()->playEffect(name, 1.f, 0.f, 1.f);
        }
        Notification::create("Icon unlocked", NotificationIcon::Success)->show();
        this->onClose(nullptr);
    }
};
