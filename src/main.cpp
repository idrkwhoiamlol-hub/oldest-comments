#include <Geode/Geode.hpp>
#include <Geode/modify/InfoLayer.hpp>

using namespace geode::prelude;

class $modify(OldestInfoLayer, InfoLayer) {
    struct Fields {
        bool oldest = false;
        int total = 0;
        int perPage = 0;
    };

    bool init(GJGameLevel* level, GJUserScore* score, GJLevelList* list, GJEditorSoundConfig* sound) {
        if (!InfoLayer::init(level, score, list, sound)) return false;

        // только для комментариев уровня
        if (!level || !m_timeBtn || !m_timeBtn->getParent()) return true;

        auto sprite = ButtonSprite::create("Old");
        sprite->setScale(0.5f);
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(OldestInfoLayer::onOldest)
        );
        button->setPosition(m_timeBtn->getPosition() + ccp(0.f, 36.f));
        m_timeBtn->getParent()->addChild(button);
        return true;
    }

    void onOldest(CCObject*) {
        // комментарии ещё не загрузились
        if (m_fields->total <= 0 || m_fields->perPage <= 0) return;

        int lastPage = (m_fields->total - 1) / m_fields->perPage;

        // включаем сортировку по времени, потом прыгаем на последнюю страницу
        this->toggleCommentMode(m_timeBtn);
        m_fields->oldest = true;
        this->loadPage(lastPage, false);
    }

    // любое переключение сортировки выключает режим "сначала старые"
    void toggleCommentMode(CCObject* sender) {
        m_fields->oldest = false;
        InfoLayer::toggleCommentMode(sender);
    }

    // сервер присылает "всего:смещение:на_странице"
    void setupPageInfo(gd::string info, char const* key) {
        if (this->isCorrect(key)) {
            auto parts = utils::string::split(std::string(info), ":");
            if (parts.size() >= 3) {
                m_fields->total = utils::numFromString<int>(parts[0]).unwrapOr(0);
                m_fields->perPage = utils::numFromString<int>(parts[2]).unwrapOr(0);
            }
        }
        InfoLayer::setupPageInfo(info, key);
    }

    // переворачиваем страницу: самый старый сверху
    void loadCommentsFinished(CCArray* comments, char const* key) {
        if (m_fields->oldest && comments && this->isCorrect(key)) {
            auto reversed = CCArray::create();
            reversed->addObjectsFromArray(comments);
            reversed->reverseObjects();
            InfoLayer::loadCommentsFinished(reversed, key);
            return;
        }
        InfoLayer::loadCommentsFinished(comments, key);
    }
};
