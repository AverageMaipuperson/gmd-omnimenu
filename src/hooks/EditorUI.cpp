#include "hook.hpp"
#include "EditorUI.hpp"
#include "FLAlertLayer.hpp"
#include "LevelEditorLayer.hpp"
#include "CCMenuItemSpriteExtra.hpp"
#include "GameObject.hpp"
#include "DrawGridLayer.hpp"
#include "UndoObject.hpp"
#include "ButtonSprite.hpp"
#include "EditButtonBar.hpp"
#include "LevelTools.hpp"
#include <math.h>
#include "BoomScrollLayer.hpp"

CCSprite* filterSpr;
ButtonSprite* filterBtnSpr;

static bool g_playback = false;
static float g_lineX = 0.0f;
static CCNode* g_gameLayer = nullptr;
static CCMenuItemSpriteExtra* g_playBtn = nullptr;
static CCMenuItemSpriteExtra* g_stopBtn = nullptr;
static float g_speedMult = 0.9f;
static CCMenuItemSpriteExtra* g_deleteSelected = nullptr;
static CCSprite* g_dsSpr = nullptr;

#if GAME_VERSION < GV_1_8

void EditorUI::onPlay(CCObject*) {
#if GAME_VERSION > GV_1_6
    switch (getStartSpeed(getEditorSettingsObject(getUIEditorLayer(this))))
    {
        case 1: g_speedMult = 0.7; break;
        case 2: g_speedMult = 1.1; break;
        case 3: g_speedMult = 1.3; break;
    }
#endif

    auto lel = getUIEditorLayer(this);
    auto grid = getGridLayer(lel);
    g_gameLayer = MEMBER_BY_OFFSET(CCNode*, lel, LevelEditorLayer__m_gameLayer);
    g_lineX = g_gameLayer->convertToNodeSpace(CCPointZero).x;
    if (g_lineX < lel->convertToNodeSpace(CCPointZero).x) 
        g_lineX = 0.0f;
    g_playback = true;
    auto eng = CocosDenshion::SimpleAudioEngine::sharedEngine();

#if GAME_VERSION > GV_1_6
    auto maxX = 0;
        
    if (lel->getSectionCount() > 0 && getObjectCount(lel) > 0)
    {
        CCArray* lastSection;
        for (int j = lel->getSectionCount() - 1; j > 0; j--)
        {
            lastSection = static_cast<CCArray*>(getEditorSections(lel)->objectAtIndex(j));
            if (lastSection && lastSection->count() > 0) break;
        }
        if (lastSection && lastSection->count() > 0)
        {
            for (int i = 0; i < lastSection->count(); i++)
            {
                auto obj = static_cast<GameObject*>(lastSection->objectAtIndex(i));
                if (obj->getPosition().x > maxX)
                    maxX = obj->getPosition().x;
            }
        }
    }

    auto speeds = getSpeedObjects(getGridLayer(lel));
    auto speedsSorted = CCArray::create();
    speedsSorted->initWithArray(speeds);

    std::sort(speedsSorted->data->arr, speedsSorted->data->arr + speedsSorted->data->num, compareXes2);

    float mult = 0.9f;
    switch (getStartSpeed(getEditorSettingsObject(lel))) {
        case 1: mult = 0.7f; break;
        case 2: mult = 1.1f; break;
        case 3: mult = 1.3f; break;
    }

    auto time = 346.2 / (346.2 * mult); 
    auto lastX = 346.2;
    auto reachedLine = false;

    if (g_lineX <= 346.2)
    {
        time = (g_lineX < 0) ? 0 : (g_lineX / (346.2 * mult));
        reachedLine = true;
    } else
    {
        for (int i = 0; i < speedsSorted->count(); i++) {
            auto obj = static_cast<GameObject*>(speedsSorted->data->arr[i]);
            float portalX = obj->getPositionX();

            if (obj->getPositionX() < 346.2) {
                switch (getObjectKey(obj)) {
                    case 200: mult = 0.7f; break;
                    case 201: mult = 0.9f; break;
                    case 202: mult = 1.1f; break;
                    case 203: mult = 1.3f; break;
                }
                continue;
            }

            if (portalX > g_lineX)
            {
                time += (g_lineX - lastX) / (346.2f * mult);
                lastX = g_lineX;
                reachedLine = true;
                break;
            }

            time += (portalX - lastX) / (346.2f * mult);
            lastX = portalX;

            switch (getObjectKey(obj))
            {
                case 200: mult = 0.7f; break;
                case 201: mult = 0.9f; break;
                case 202: mult = 1.1f; break;
                case 203: mult = 1.3f; break;
            }
        }
    }

    if (!reachedLine) 
        time += (g_lineX - lastX) / (346.2f * mult);

#endif

    eng->playBackgroundMusic(
        LevelTools::getAudioFileName(getAudioTrack(getEditorSettingsObject(lel)))
    );

#if GAME_VERSION > GV_1_6
    eng->setBackgroundMusicTime((g_lineX < 0) ? 0 : time);
#else
    eng->setBackgroundMusicTime((g_lineX < 0) ? 0 : g_lineX / 311.58f);
#endif

    CCLog("[OMNIMENU]: supposed time: %.1f", g_lineX / 311.58f);

    g_playBtn->setVisible(false);
    g_playBtn->setEnabled(false);

    g_stopBtn->setVisible(true);
    g_stopBtn->setEnabled(true);
}

void EditorUI::stopMusic(CCObject*) {
    g_playback = false;
    CocosDenshion::SimpleAudioEngine::sharedEngine()->pauseBackgroundMusic();
    g_playBtn->setVisible(true);
    g_playBtn->setEnabled(true);

    g_stopBtn->setVisible(false);
    g_stopBtn->setEnabled(false);

#if GAME_VERSION > GV_1_6
    switch (getStartSpeed(getEditorSettingsObject(getUIEditorLayer(this))))
    {
        case 1: g_speedMult = 0.7; break;
        case 2: g_speedMult = 1.1; break;
        case 3: g_speedMult = 1.3; break;
    }
#endif
}
#endif

enum EditMenuButtons
{
    LEFT = 1,
    RIGHT = 2,
    UP = 3,
    DOWN = 4,
    SMALL_LEFT = 5,
    SMALL_RIGHT = 6,
    SMALL_UP = 7,
    SMALL_DOWN = 8,
#if GAME_VERSION < GV_1_5
    FLIP_X = 9,
    FLIP_Y = 10,
    ROTATE_90_CW = 11,
    ROTATE_90_CCW = 12,
    BIG_UP = 100001,
    BIG_DOWN = 100002,
    BIG_LEFT = 100003,
    BIG_RIGHT = 100004,
#else
    BIG_LEFT = 9,
    BIG_RIGHT = 10,
    BIG_UP = 11,
    BIG_DOWN = 12,
#if GAME_VERSION == GV_1_5
    FLIP_X = 13,
    FLIP_Y = 14,
    ROTATE_90_CW = 15,
    ROTATE_90_CCW = 16,
#else
    FLIP_X = 17,
    FLIP_Y = 18,
    ROTATE_90_CW = 19,
    ROTATE_90_CCW = 20,
#endif
#endif
    TINY_UP = 100005,
    TINY_DOWN = 100006,
    TINY_LEFT = 100007,
    TINY_RIGHT = 100008,
    HALF_UP = 100009,
    HALF_DOWN = 100010,
    HALF_LEFT = 100011,
    HALF_RIGHT = 100012,
    ROTATE_45_CCW = 100013,
    ROTATE_45_CW = 100014,
    ROTATE_22_CCW = 100015,
    ROTATE_22_CW = 100016,
    ROTATE_11_CCW = 100017,
    ROTATE_11_CW = 100018,
    ROTATE_5_CCW = 100019,
    ROTATE_5_CW = 100020,
    ROTATE_1_CCW = 100021,
    ROTATE_1_CW = 100022,
    RESET_ROTATION = 100023
};

int EditorUI::getSelectedObjectID() {
    auto selObj = getSelectedObject(this);
    auto sel = getSelectedObjects(this);
    if (selObj) {
        return getObjectKey(selObj);
    } else if (sel && sel->count() > 0) {
        int objectID = 0;
        for (int i = 0; i < sel->count(); i++) {
            auto currObj = static_cast<GameObject*>(sel->objectAtIndex(i));
            if (i == 0) objectID = getObjectKey(currObj);
            else if (getObjectKey(currObj) != objectID) { // not all objects are of the same type
                return 0;
            }
        }
    }
    return 0;
}

void updateObjectInfoLabel(EditorUI* self) {
    HaxManager& hax = HaxManager::sharedState();
    if (!hax.getModuleEnabled(ModuleID::SHOW_OBJECT_INFO)) {
        if (hax.editorObjectInfo) hax.editorObjectInfo->setString("");
        return;
    }
#if GAME_VERSION > GV_1_7
    if (filterSpr && hax.objectIDFilter == 0) {
        int objectID = self->getSelectedObjectID();
        if (objectID == 0) filterSpr->setVisible(false);
        else {
            filterSpr->setVisible(true);
            auto cache = cocos2d::CCSpriteFrameCache::sharedSpriteFrameCache();
            auto* frame = cache->spriteFrameByName(keyToFrame(objectID));
            auto scaleFactor = std::max(frame->getOriginalSize().width, frame->getOriginalSize().height);
            if (scaleFactor < 20) scaleFactor += 5;
            filterSpr->setScale(0.8 * (30 / scaleFactor));
            filterSpr->setDisplayFrame(frame);
        }
    }
#endif
    if (!hax.editorObjectInfo) {
        CCLog("bro");
        return;
    }
    if (getSelectedObjects(self) && getSelectedObjects(self)->count() > 0) {
        hax.editorObjectInfo->setString(fmt::format("Objects: {}", getSelectedObjects(self)->count()).c_str());
    } else if (getSelectedObject(self)) {
        auto obj = getSelectedObject(self);
        hax.editorObjectInfo->setString(fmt::format(
            "Position: ({}, {})\nRotation: {}\nID: {}\nSection: {}\nType: {}\nTexture: {}",
            (int)obj->getPositionX(), (int)obj->getPositionY(), (int)obj->getRotation(),
            getObjectKey(obj), getSectionIdx(obj), getObjectType(obj), obj->getFrame()
        ).c_str());
    } else {
        hax.editorObjectInfo->setString("");
    }
}

void (*TRAM_EditorUI_showMaxError)(void* self);
void EditorUI_showMaxError(void* self) {
    HaxManager& hax = HaxManager::sharedState();
    if (hax.getModuleEnabled(ModuleID::OBJECT_LIMIT_BYPASS)) {
        FLAlertLayer::create(
            nullptr,
            "Max Objects",
            CCString::createWithFormat("You cannot create more than <cy>%i</c> <cg>objects</c> in a single level.", INCREASED_OBJECT_LIMIT)->getCString(),
            "OK",
            nullptr,
            300.f
        )->show();
        return;
    }
    TRAM_EditorUI_showMaxError(self);
}
void (*TRAM_EditorUI_constrainGameLayerPosition)(void* self);
void EditorUI_constrainGameLayerPosition(void* self) {
    HaxManager& hax = HaxManager::sharedState();
    if (hax.getModuleEnabled(ModuleID::FREE_SCROLL)) return;
    TRAM_EditorUI_constrainGameLayerPosition(self);
}

#if GAME_VERSION < GV_1_5
void (*TRAM_EditorUI_zoomOut)(EditorUI* self);
void EditorUI_zoomOut(EditorUI* self) {
    HaxManager& hax = HaxManager::sharedState();
    if (hax.getModuleEnabled(ModuleID::ZOOM_BYPASS)) {
        cocos2d::CCLayer* gameLayer = getEditorGameLayer(getUIEditorLayer(self));
        if (gameLayer->getScale() > 0.11f) TRAM_EditorUI_zoomOut(self);
    } else {
        TRAM_EditorUI_zoomOut(self);
    }
}
#elif GAME_VERSION < GV_1_7
void EditorUI::zoomOutExtra() {
    HaxManager& hax = HaxManager::sharedState();
    if (hax.getModuleEnabled(ModuleID::ZOOM_BYPASS)) {
        cocos2d::CCLayer* gameLayer = getEditorGameLayer(getUIEditorLayer(this));
        if (gameLayer->getScale() > 0.11f) this->zoomOut(); // value to check against has to be bigger than 0.1 because otherwise it still lets you zoom to 0 anyways
    } else {
        this->zoomOut();
    }
}
#else
void EditorUI::zoomOutExtra(CCObject* sender) {
    HaxManager& hax = HaxManager::sharedState();
    if (hax.getModuleEnabled(ModuleID::ZOOM_BYPASS)) {
        cocos2d::CCLayer* gameLayer = getEditorGameLayer(getUIEditorLayer(this));
        if (gameLayer->getScale() > 0.11f) this->zoomOut(sender); // value to check against has to be bigger than 0.1 because otherwise it still lets you zoom to 0 anyways
    } else {
        this->zoomOut(sender);
    }
}
#endif

#if GAME_VERSION < GV_1_5
const auto cyan = ccc3(0, 255, 255);
GameObject* EditorUI::duplicateObject(GameObject* obj, void* getSaveString) {
    LevelEditorLayer* editLayer = getUIEditorLayer(this);
    DrawGridLayer* gridLayer = getGridLayer(editLayer);
    CCSpriteBatchNode* batchNode = getEditorBatchNode(editLayer);

    std::string saveString = ((std::string(*)(GameObject*))getSaveString)(obj);
    GameObject* newObj = GameObject::objectFromString(saveString);

    obj->setColor(ccWHITE);
    editLayer->addToSection(newObj);
    if (getObjectType(newObj) == 7 && getShouldSpawn(newObj)) { // trigger effect line
        gridLayer->addToEffects(newObj);
    }
    newObj->setColor(cyan);

    batchNode->addChild(newObj);
    UndoObject* undo = UndoObject::create(newObj, UndoCommand::Placement);
    editLayer->addToUndoList(undo);

    return newObj;
}
void EditorUI::onDuplicate() {
    GameObject* selObj = getSelectedObject(this);
    CCArray* selectedObjects = getSelectedObjects(this);
        
    if (selObj == nullptr && selectedObjects->count() < 0) return;

    void* getSaveString = DobbySymbolResolver(MAIN_LIBRARY, "_ZN10GameObject13getSaveStringEv");
    LevelEditorLayer* editLayer = getUIEditorLayer(this);
    getRedoArray(editLayer)->removeAllObjects();

    if (selObj != nullptr) {
        auto newObj = duplicateObject(selObj, getSaveString);
        this->selectObject(newObj);
        newObj->setColor(cyan);
    } else {
        for (int i = 0; i < selectedObjects->count(); i++) {
            auto currObj = static_cast<GameObject*>(selectedObjects->objectAtIndex(i));
            auto newObj = duplicateObject(currObj, getSaveString);
            selectedObjects->replaceObjectAtIndex(i, newObj, false);
        }
    }
}

void EditorUI::onDeleteSelected() {
    GameObject* selObj = getSelectedObject(this);
    CCArray* selectedObjects = getSelectedObjects(this);
    LevelEditorLayer* editLayer = getUIEditorLayer(this);
    if (selObj == nullptr && selectedObjects->count() < 0) return;

    if (selObj != nullptr) {
        this->deselectObject();
        editLayer->removeObject(selObj);
    } else {
        for (int i = 0; i < selectedObjects->count(); i++) {
            auto currObj = static_cast<GameObject*>(selectedObjects->objectAtIndex(i));
            editLayer->removeObject(currObj);
        }
        this->deselectAll();
    }
    updateObjectInfoLabel(this);
    if (g_deleteSelected)
    {
        g_dsSpr->setOpacity(127);
        g_deleteSelected->setEnabled(false);
    }
}
#endif // GAME_VERSION < GV_1_5

// #if GAME_VERSION < GV_1_6
// void EditorUI_keyBackClicked(EditorUI* self) {
//     CCLog("HELLO WE COME IN PEA");
//     HaxManager& hax = HaxManager::sharedState();
//     if (hax.getModuleEnabled("back_button_pause")) {
//         self->onPause();
//     }
// }
// #endif

bool (*TRAM_EditorUI_init)(EditorUI* self, LevelEditorLayer* lel);
bool EditorUI_init(EditorUI* self, LevelEditorLayer* lel) {
    if (!TRAM_EditorUI_init(self, lel)) return false;
    HaxManager& hax = HaxManager::sharedState();
    setHideGrid(hax.getModuleEnabled(ModuleID::HIDE_EDITOR_GRID));
    auto director = CCDirector::sharedDirector();
    auto winSize = director->getWinSize();
#if GAME_VERSION >= GV_1_5 && GAME_VERSION < GV_1_8
    getZoomOutButton(self)->setTarget(self, menu_selector(EditorUI::zoomOutExtra));
#endif
    hax.inEditor = true;
    if (hax.getModuleEnabled(ModuleID::RGB_COLOR_INPUTS)) {
        setDecimals('2');
    }
    if (hax.getModuleEnabled(ModuleID::DELETE_SELECTED)) {
        CCMenu* delMenu = CCMenu::create();
        self->addChild(delMenu);

        delMenu->setPosition(ccp(125, winSize.height - 20));
        CCSprite* delSelSpr = CCSprite::create("GJ_trashBtn.png");
        CCMenuItemSpriteExtra* delSelBtn = CCMenuItemSpriteExtra::create(delSelSpr, delSelSpr, self, menu_selector(EditorUI::onDeleteSelected));

        delMenu->addChild(delSelBtn);
    }
#if GAME_VERSION < GV_1_8
    if (hax.getModuleEnabled(ModuleID::AUDIO_PLAYBACK)) {
        auto spr = CCSprite::create("GJ_playMusicBtn_001.png");
        auto btn = CCMenuItemSpriteExtra::create(spr, spr, self, menu_selector(EditorUI::onPlay));
        g_playBtn = btn;
        btn->setPosition({30, winSize.height / 2});
        auto menu = CCMenu::create(btn, NULL);
        menu->setPosition(CCPointZero);
        self->addChild(menu);

        spr = CCSprite::create("GJ_stopMusicBtn_001.png");
        btn = CCMenuItemSpriteExtra::create(spr, spr, self, menu_selector(EditorUI::stopMusic));
        btn->setVisible(false);
        btn->setEnabled(false);
        g_stopBtn = btn;
        btn->setPosition({30, winSize.height / 2});
        menu = CCMenu::create(btn, NULL);
        menu->setPosition(CCPointZero);
        self->addChild(menu);
    }
#endif
#if GAME_VERSION < GV_1_5
    if (hax.getModuleEnabled(ModuleID::COPY_PASTE)) {

        CCMenu* btnMenu = CCMenu::create();
        self->addChild(btnMenu);

#if GAME_VERSION == GV_1_4
        auto y = winSize.height - 120;
#else
        auto y = winSize.height - 70;
#endif
        btnMenu->setPosition(ccp(winSize.width - 27, y));
        CCSprite* copySpr = CCSprite::create("GJ_copyBtn.png");
        CCMenuItemSpriteExtra* copyBtn = CCMenuItemSpriteExtra::create(copySpr, copySpr, self, menu_selector(EditorUI::onDuplicate));

        btnMenu->addChild(copyBtn);
    }
#endif

    if (hax.getModuleEnabled(ModuleID::SHOW_OBJECT_INFO)) {
        CCLabelBMFont* objInfo = CCLabelBMFont::create("", "chatFont.fnt");
        objInfo->setAnchorPoint({0, 1});
#if GAME_VERSION < GV_1_8
        objInfo->setPosition(ccp(15, winSize.height - 45));
#else
        objInfo->setPosition(ccp(50, winSize.height - 45));
#endif
        objInfo->setScale(0.7);
        self->addChild(objInfo);
        hax.editorObjectInfo = objInfo;
    }

// #if GAME_VERSION < GV_1_6
//     self->setKeypadEnabled(true);
//     void** vtable = *(void***)self;
//     void (EditorUI::* ptrBack)(void) = &EditorUI::keyBackClicked;
//     void* offsetBack = *(void**)&ptrBack;
//     vtable[((uintptr_t)offsetBack)/sizeof(void*)] = (void*)&EditorUI_keyBackClicked;
// #endif

    return true;
}

#if GAME_VERSION < GV_1_8
void (*TRAM_EditorUI_setupDeleteMenu)(EditorUI* self);
void EditorUI_setupDeleteMenu(EditorUI* self) {
    TRAM_EditorUI_setupDeleteMenu(self);
    HaxManager& hax = HaxManager::sharedState();
    CCMenu* menu = getEditorUIButtonMenu(self);
#if GAME_VERSION < GV_1_6

        if (!menu || menu == nullptr) { // useless failsafe but i don't like removing those
            TRAM_EditorUI_setupDeleteMenu(self);
            menu = getEditorUIButtonMenu(self);
        }

#if GAME_VERSION < GV_1_5
        if (hax.getModuleEnabled(ModuleID::DELETE_SELECTED))
        {
            auto spr = ButtonSprite::create("Delete Selected", 85, 0, 0.6, false, "bigFont.fnt", "GJ_button_04.png");
            g_dsSpr = spr;
            auto btn = CCMenuItemSpriteExtra::create(spr, spr, self, menu_selector(EditorUI::onDeleteSelected));
            g_deleteSelected = btn;

            menu->addChild(btn);
        }
#endif

        if (hax.getModuleEnabled(ModuleID::DELETE_START_POS)) {
            auto delSPSpr = ButtonSprite::create("Delete Start Pos", 85, 0, 0.6, false, "bigFont.fnt", "GJ_button_04.png");
            // delSelSpr->setScale(0.8f);

            auto delSPBtn = CCMenuItemSpriteExtra::create(delSPSpr, delSPSpr, self, menu_selector(EditorUI::onDeleteStartPos));
            menu->addChild(delSPBtn);
        }

        menu->alignItemsHorizontallyWithPadding(10);
#endif
    if (hax.getModuleEnabled(ModuleID::SELECT_FILTER)) {
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        filterSpr = CCSprite::createWithSpriteFrameName("square_01_001.png");
        filterSpr->setScale(0.7);
        filterSpr->setVisible(false);
        filterBtnSpr = ButtonSprite::create(filterSpr, 32, 32, 32, 1, true, "GJ_button_04.png");
        auto filterBtn = CCMenuItemSpriteExtra::create(filterBtnSpr, filterBtnSpr, self, menu_selector(EditorUI::onSelectFilter));
        menu->addChild(filterBtn);
        filterBtn->setPosition(winSize.width / 2 - 135, -20);
        auto mi = CCMenuItem::create(NULL, NULL);
        menu->addChild(mi);
        auto filterLabel = CCLabelBMFont::create("Filter:", "bigFont.fnt");
        filterLabel->setPosition(winSize.width / 2 - 135, 20);
        filterLabel->setScale(0.5);
        mi->addChild(filterLabel);
    }
}
void EditorUI::onSelectFilter() {
    HaxManager& hax = HaxManager::sharedState();
    int objectID = getSelectedObjectID();
    if (hax.objectIDFilter == 0 && objectID != 0) {
        filterBtnSpr->updateBGImage("GJ_button_02.png");
        hax.objectIDFilter = objectID;
    } else if (hax.objectIDFilter != 0) {
        filterBtnSpr->updateBGImage("GJ_button_04.png");
        hax.objectIDFilter = 0;
        if (getSelectedObjectID() == 0) {
            filterSpr->setVisible(false);
        }
    }
}
void (*TRAM_EditorUI_onDelete)(EditorUI* self);
void EditorUI_onDelete(EditorUI* self) {
    HaxManager& hax = HaxManager::sharedState();
    if (hax.objectIDFilter == 0) return TRAM_EditorUI_onDelete(self);
    auto lel = getUIEditorLayer(self);
    auto obj = lel->objectAtPosition(MEMBER_BY_OFFSET(CCPoint, self, EditorUI__m_touch));
    if (obj && getObjectKey(obj) == hax.objectIDFilter) {
        lel->removeObject(obj);
    }
}
#endif

#if GAME_VERSION < GV_1_6
void EditorUI::onDeleteStartPos() {
    LevelEditorLayer* editLayer = getUIEditorLayer(this);
    CCArray* sections = getEditorSections(editLayer);
    for (int i = 0; i < sections->count(); i++) {
        auto section = static_cast<CCArray*>(sections->objectAtIndex(i));
        for (int j = 0; j < section->count(); j++) {
            auto currObj = static_cast<GameObject*>(section->objectAtIndex(j));
            // CCLog("sidx: %i, idx: %i, id: %i", i, j, getObjectKey(currObj));
            if (getObjectKey(currObj) == 31) {// start position object ID
                editLayer->removeObject(currObj);
                j--;
            }
        }
    }

    HaxManager& hax = HaxManager::sharedState();
    if (!hax.getModuleEnabled(ModuleID::SHOW_OBJECT_INFO)) return;

    auto sel = getSelectedObjects(this);
    auto selObj = getSelectedObject(this);
    if (selObj && getObjectKey(selObj) == 31) {
        this->deselectObject();
    }
    if (sel && sel->count() > 0) {
        for (int i = 0; i < sel->count(); i++) {
#if GAME_vERSION >= GV_1_5
            auto currObjUncast = sel->objectAtIndex(i);
            if (!currObjUncast) {
                i--;
                continue;
            }
            auto currObj = dynamic_cast<GameObject*>(currObjUncast);
#else
            auto currObj = static_cast<GameObject*>(sel->objectAtIndex(i));
#endif
            if (currObj && getObjectKey(currObj) == 31) {
                sel->removeObject(currObj);
                currObj->setColor(ccWHITE);
                i--;
            }
        }
    }

    updateObjectInfoLabel(this);
}
#endif

#if GAME_VERSION < GV_1_7
void EditorUI::setupCreateTabs()
{
    auto& hax = HaxManager::sharedState();
    auto director = CCDirector::sharedDirector();
    auto winSize = director->getWinSize();

    for (auto i = 0 ; i <= TABS ; i++)
        hax.createTabs.push_back(nullptr);

    std::vector<std::string> vec{
        "square_01_001.png",
        #if GAME_VERSION > GV_1_2
        "plank_01_001.png",
        #endif
        "spike_01_001.png",
        "ring_01_001.png",
        "d_spikes_01_001.png",
        #if GAME_VERSION > GV_1_5
        "chain_01_001.png",
        #endif
        #if GAME_VERSION < GV_1_3
        "rod_03_001.png",
        #else
        "d_ball_01_001.png",
        #endif
        #if GAME_VERSION > GV_1_3
        "sawblade_01_001.png",
        #endif
        "edit_eTintBGBtn_001.png"
    };

    hax.categoryMenu = CCMenu::create();

    for (auto i = 1 ; i < vec.size() + 1 ; i++)
    {
        auto str = vec[i - 1];

        auto off = CCSprite::create("GJ_tabOff_001.png");
        auto spr = CCSprite::createWithSpriteFrameName(str.c_str());
        off->addChild(spr);

        auto scale = std::min(
            (off->getContentSize().width / spr->getContentSize().width) * 0.6f,
            (off->getContentSize().height / spr->getContentSize().height) * 0.6f
        );
        auto pos = ccp(off->getContentSize().width / 2, off->getContentSize().height / 2);

        spr->setPosition(pos);
        spr->setScale(scale);
        
        auto on = CCSprite::create("GJ_tabOn_001.png");
        spr = CCSprite::createWithSpriteFrameName(str.c_str());
        on->addChild(spr);
        spr->setPosition(pos);
        spr->setScale(scale);

        auto btn = CCMenuItemToggler::create(
            off,
            on,
            this,
            menu_selector(EditorUI::onCategory)
        );
        btn->setTag(i);
        hax.categoryMenu->addChild(btn);
    }

    hax.categoryMenu->setPosition(ccp(winSize.width / 2, winSize.height / 2 - 61));
    hax.categoryMenu->alignItemsHorizontallyWithPadding(5);
    this->addChild(hax.categoryMenu);

    static_cast<CCMenuItemToggler*>(hax.categoryMenu->getChildByTag(1))->toggle(true);
    
    changeObjects(1);
}

void EditorUI::onCategory(CCObject* sender)
{
    auto& hax = HaxManager::sharedState();
    auto children = hax.categoryMenu->getChildren();
    auto selected = static_cast<CCMenuItemToggler*>(sender);

    for (auto i = 0 ; i < children->count() ; i++)
    {
        auto toggler = static_cast<CCMenuItemToggler*>(children->objectAtIndex(i));
        toggler->toggle(false);
        toggler->setEnabled(true);
    }

    selected->toggle(true);
    selected->setEnabled(false);

    changeObjects(selected->getTag());
}

void EditorUI::changeObjects(int category)
{
    auto& hax = HaxManager::sharedState();
    auto winSize = CCDirector::sharedDirector()->getWinSize();

    auto bar = getCreateButtonBar(this);
    if (bar)
    {
        bar->removeFromParentAndCleanup(true);
        bar->release();
    }

    CCArray* createBtns = getCreateButtons(this);
    if (createBtns)
    {
        for (int i = 0; i < createBtns->count(); i++) {
            CCObject* btn = createBtns->objectAtIndex(i);
            if (btn)
            {
                static_cast<CCNode*>(btn)->removeFromParentAndCleanup(false);
                // btn->release();
            }
        }
    }
    
    std::vector<std::string> sprs;

    switch (category)
    {
        case 1:
            if (!hax.getModuleEnabled(ModuleID::UNLISTED_OBJECTS))
            {
                sprs = {
                    TAB_1
                };
            } else {
                sprs = {
                    TAB_1,
                    TAB_1_UNLISTED
                }; 
            }
            break;
        case 2:
            if (!hax.getModuleEnabled(ModuleID::UNLISTED_OBJECTS))
            {
                sprs = {
                    TAB_2
                };
            } else {
                sprs = {
                    TAB_2,
                    TAB_2_UNLISTED
                }; 
            }
            break;
        case 3:
            if (!hax.getModuleEnabled(ModuleID::UNLISTED_OBJECTS))
            {
                sprs = {
                    TAB_3
                };
            } else {
                sprs = {
                    TAB_3,
                    TAB_3_UNLISTED
                }; 
            }
            break;
        case 4:
            if (!hax.getModuleEnabled(ModuleID::UNLISTED_OBJECTS))
            {
                sprs = {
                    TAB_4
                };
            } else {
                sprs = {
                    TAB_4,
                    TAB_4_UNLISTED
                }; 
            }
            break;
        case 5:
            if (!hax.getModuleEnabled(ModuleID::UNLISTED_OBJECTS))
            {
                sprs = {
                    TAB_5
                };
            } else {
                sprs = {
                    TAB_5,
                    TAB_5_UNLISTED
                }; 
            }
            break;
        case 6:
            if (!hax.getModuleEnabled(ModuleID::UNLISTED_OBJECTS))
            {
                sprs = {
                    TAB_6
                };
            } else {
                sprs = {
                    TAB_6,
                    TAB_6_UNLISTED
                }; 
            }
            break;
#if TABS > 6
        case 7:
            if (!hax.getModuleEnabled(ModuleID::UNLISTED_OBJECTS))
            {
                sprs = {
                    TAB_7
                };
            } else {
                sprs = {
                    TAB_7,
                    TAB_7_UNLISTED
                }; 
            }
            break;
#endif
#if TABS > 7
        case 8:
            if (!hax.getModuleEnabled(ModuleID::UNLISTED_OBJECTS))
            {
                sprs = {
                    TAB_8
                };
            } else {
                sprs = {
                    TAB_8,
                    TAB_8_UNLISTED
                }; 
            }
            break;
#endif
#if TABS > 8
        case 9:
            if (!hax.getModuleEnabled(ModuleID::UNLISTED_OBJECTS))
            {
                sprs = {
                    TAB_9
                };
            } else {
                sprs = {
                    TAB_9,
                    TAB_9_UNLISTED
                }; 
            }
            break;
#endif
    }

    auto arr = CCArray::create();
    getCreateButtons(this)->removeAllObjects();
    for (auto str : sprs)
    {
        arr->addObject(this->getCreateBtn(str.c_str(), 4));
    }

    #if GAME_VERSION < GV_1_6
        auto tab = EditButtonBar::create(arr, ccp(winSize.width * 0.5 - 5, getScreenBottom() + getUnkFloat(this) - 6.f));
    #else
        auto tab = EditButtonBar::create(arr, ccp(winSize.width * 0.5 - 5, getScreenBottom() + getUnkFloat(this) - 6.f), true);
    #endif
    tab->retain();
    // tab->goToPage(0);
    
    setCreateButtonBar(this, tab);
    this->addChild(tab, 11);

    #if GAME_VERSION < GV_1_5
    this->updateCreateMenu();
#else
    this->updateCreateMenu(false);
#endif
}
#endif

bool isColor(char const* str)
{
    return (strncmp(str, "color", 5) == 0 || (strncmp(str, "block0", 6) == 0 && strncmp(str, "block001_01", 11) != 0 && strncmp(str, "block002_01", 11) != 0) || strncmp(str, "lightsquare", 11) == 0 || (strncmp(str, "square_j", 8) == 0 && strncmp(str, "square_j_05", 11) != 0) || strncmp(str, "plank_j", 7) == 0);
}

bool isSlopeColor(char const* str)
{
    return (strncmp(str, "light", 5) == 0 || strncmp(str, "block00", 7) == 0 || (strncmp(str, "plank_j", 7) == 0 && strncmp(str, "plank_j_slope_square_03", 23) != 0));
}

bool isGlow(char const* str)
{
    return (strncmp(str, "d_gradient", 10) == 0);
}

void (*TRAM_EditorUI_setupCreateMenu)(EditorUI* self);
void EditorUI_setupCreateMenu(EditorUI* self) {
    HaxManager& hax = HaxManager::sharedState();
    TRAM_EditorUI_setupCreateMenu(self);

#if GAME_VERSION < GV_1_7
    if (hax.getModuleEnabled(ModuleID::CATEGORIZED_OBJECTS))
    {

        CCArray* createBtns = getCreateButtons(self);
        for (int i = 0; i < createBtns->count(); i++) {
            CCObject* btn = createBtns->objectAtIndex(i);
            static_cast<CCNode*>(btn)->removeFromParentAndCleanup(false);
            // btn->release();
        }

        EditButtonBar* bar = getCreateButtonBar(self);
        bar->removeFromParentAndCleanup(false);
        bar->release();

        self->setupCreateTabs();
    }
#endif

    if (hax.getModuleEnabled(ModuleID::UNLISTED_OBJECTS) && !hax.getModuleEnabled(ModuleID::CATEGORIZED_OBJECTS)) {
        auto director = CCDirector::sharedDirector();
        auto winSize = director->getWinSize();
#if GAME_VERSION < GV_1_7

        CCArray* fuckingArray = CCArray::create();

        CCArray* createBtns = getCreateButtons(self);
        for (int i = 0; i < createBtns->count(); i++) {
            CCObject* btn = createBtns->objectAtIndex(i);
            static_cast<CCNode*>(btn)->removeFromParentAndCleanup(false);
            fuckingArray->addObject(btn);
        }
        CCNode* separator = CCNode::create();
        separator->setTag(0);

        EditButtonBar* bar = getCreateButtonBar(self);
        bar->removeFromParentAndCleanup(false);
        bar->release();

        CCNode* sep1 = CCNode::create();
        sep1->setTag(0);
#if GAME_VERSION > GV_1_2
        CCNode* sep2 = CCNode::create();
        sep2->setTag(0);
#endif
#if GAME_VERSION == GV_1_0
        fuckingArray->insertObject(sep1, 25);
#elif GAME_VERSION == GV_1_1
        fuckingArray->insertObject(sep1, 27);
#elif GAME_VERSION == GV_1_2
        fuckingArray->insertObject(sep1, 28);
#elif GAME_VERSION == GV_1_3
        fuckingArray->insertObject(sep1, 51);
        fuckingArray->insertObject(sep2, 63);
#elif GAME_VERSION == GV_1_4
        fuckingArray->insertObject(sep1, 74);
        fuckingArray->insertObject(sep2, 86);
#elif GAME_VERSION == GV_1_5
        fuckingArray->insertObject(sep1, 105);
        fuckingArray->insertObject(sep2, 117);
#elif GAME_VERSION == GV_1_6
        fuckingArray->insertObject(sep1, 163);
        fuckingArray->insertObject(sep2, 175);
#endif

        CCNode* unlistedSeparator = CCNode::create();
        unlistedSeparator->setTag(0);
        fuckingArray->addObject(unlistedSeparator);
#if GAME_VERSION < GV_1_3
        fuckingArray->addObject(self->getCreateBtn("edit_eeSDBtn_001.png", 4)); // a transition trigger that only got listed in 1.3
#endif
        fuckingArray->addObject(self->getCreateBtn("edit_eLevelEndBtn_001.png", 4)); // level end
        fuckingArray->addObject(self->getCreateBtn("edit_eBGEOn_001.png", 4)); // bg effect on
        fuckingArray->addObject(self->getCreateBtn("edit_eBGEOff_001.png", 4)); // bg effect off
#if GAME_VERSION == GV_1_0 // 1.02 ONLY!
        fuckingArray->addObject(self->getCreateBtn("portal_05_front_001.png", 4)); // orange mirror portal
        fuckingArray->addObject(self->getCreateBtn("portal_06_front_001.png", 4)); // blue mirror portal
#elif GAME_VERSION == GV_1_1 // 1.11 ONLY!
        fuckingArray->addObject(self->getCreateBtn("portal_07_front_001.png", 4)); // ball portal
#elif GAME_VERSION >= GV_1_3
        fuckingArray->addObject(self->getCreateBtn("edit_eeFABtn_001.png", 4)); // scatter transition trigger
    #if GAME_VERSION < GV_1_6 // they are removed in 1.6 and reintroduced in 1.8
        fuckingArray->addObject(self->getCreateBtn("square_b_02_001.png", 4)); // wavy slab outer corner thing
        fuckingArray->addObject(self->getCreateBtn("square_b_03_001.png", 4)); // wavy slab inner corner thing
    #endif
    #if GAME_VERSION == GV_1_3
        fuckingArray->addObject(self->getCreateBtn("square_d_01_001.png", 4)); // x blocks
        fuckingArray->addObject(self->getCreateBtn("square_d_02_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("square_d_03_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("square_d_04_001.png", 4)); // this one will crash on 1.4+
        fuckingArray->addObject(self->getCreateBtn("square_d_05_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("square_d_06_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("square_d_07_001.png", 4));
    #elif GAME_VERSION == GV_1_4
        fuckingArray->addObject(self->getCreateBtn("edit_eTintObjBtn_001.png", 4)); // obj trigger
    #endif
    #if GAME_VERSION >= GV_1_5
        fuckingArray->addObject(self->getCreateBtn("portal_10_back_001.png", 4)); // weird ufo object thing removed in 2.0
    #endif
    #if GAME_VERSION == GV_1_5
        fuckingArray->addObject(self->getCreateBtn("d_cloud_05_001.png", 4)); // small cloud
        fuckingArray->addObject(self->getCreateBtn("d_art_01_001.png", 4)); // small diamond rod
    #endif
#ifndef FORCE_AUTO_SAFE_MODE
    #if GAME_VERSION >= GV_1_6
        fuckingArray->addObject(self->getCreateBtn("secretCoin_01_001.png", 4)); // secret coin
    #endif
#endif
#endif // GAME_VERSION >= GV_1_3

#if GAME_VERSION < GV_1_6
        EditButtonBar* newBar = EditButtonBar::create(fuckingArray, ccp(winSize.width * 0.5 - 5, getScreenBottom() + getUnkFloat(self) - 6.f));
#else
        EditButtonBar* newBar = EditButtonBar::create(fuckingArray, ccp(winSize.width * 0.5 - 5, getScreenBottom() + getUnkFloat(self) - 6.f), true);
#endif
        setCreateButtonBar(self, newBar);

        self->addChild(newBar, 11);
#if GAME_VERSION < GV_1_5
        self->updateCreateMenu();
#else
        self->updateCreateMenu(false);
#endif

#elif GAME_VERSION == GV_1_7

        auto bars = getCreateButtonBars(self);
        auto fuckingArray = CCArray::create();
        auto triggerPages = getBarPages(static_cast<EditButtonBar*>(bars->lastObject()));
        auto createBtns = getCreateButtons(self);

        static_cast<CCNode*>(bars->objectAtIndex(PORTAL_INDEX))->removeFromParentAndCleanup(true);

        for (int i = 0; i < 20; i++) {
            createBtns->removeObjectAtIndex(126);
        }
        for (int i = 0; i < 19; i++) {
            createBtns->removeLastObject();
        }

        fuckingArray->addObject(self->getCreateBtn("bump_01_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("bump_03_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("gravbump_01_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("ring_01_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("ring_03_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("gravring_01_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("portal_01_front_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("portal_02_front_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("portal_03_front_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("portal_04_front_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("portal_07_front_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("portal_10_front_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("portal_05_front_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("portal_06_front_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("portal_08_front_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("portal_09_front_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("boost_01_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("boost_02_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("boost_03_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("boost_04_001.png", 4));

        auto sep = CCNode::create();
        sep->setTag(0);
        fuckingArray->addObject(sep);
        fuckingArray->addObject(self->getCreateBtn("portal_10_back_001.png", 4)); // weird ufo object thing removed in 2.0
        
        if (bars->objectAtIndex(PORTAL_INDEX)) bars->objectAtIndex(PORTAL_INDEX)->release();
        bars->removeObjectAtIndex(PORTAL_INDEX);
        auto bar = EditButtonBar::create(fuckingArray, ccp(winSize.width * 0.5 - 5, getScreenBottom() + getUnkFloat(self) - 6.f), PORTAL_INDEX, true);
        self->addChild(bar, 10);
        bars->insertObject(bar, PORTAL_INDEX);
        bar->setVisible(false);

        fuckingArray->removeAllObjects();

        static_cast<CCNode*>(bars->lastObject())->removeFromParentAndCleanup(true);
        fuckingArray->addObject(self->getCreateBtn("edit_eTintBGBtn_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("edit_eTintGBtn_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("edit_eTintLBtn_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("edit_eTintObjBtn_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("edit_eTintColObjBtn_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("edit_eStartPosBtn_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("edit_eGhostDBtn_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("edit_eGhostEBtn_001.png", 4));

        sep = CCNode::create();
        sep->setTag(0);
        fuckingArray->addObject(sep);

        fuckingArray->addObject(self->getCreateBtn("edit_eeNoneBtn_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("edit_eeFTBtn_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("edit_eeFBBtn_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("edit_eeFLBtn_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("edit_eeFRBtn_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("edit_eeSUBtn_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("edit_eeSDBtn_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("edit_eeFALBtn_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("edit_eeFARBtn_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("edit_eeFRHBtn_001.png", 4));
        fuckingArray->addObject(self->getCreateBtn("edit_eeFRHInvBtn_001.png", 4));
        
        sep = CCNode::create();
        sep->setTag(0);
        fuckingArray->addObject(sep);

        fuckingArray->addObject(self->getCreateBtn("edit_eLevelEndBtn_001.png", 4)); // level end
        fuckingArray->addObject(self->getCreateBtn("edit_eBGEOn_001.png", 4)); // bg effect on
        fuckingArray->addObject(self->getCreateBtn("edit_eBGEOff_001.png", 4)); // bg effect off
        fuckingArray->addObject(self->getCreateBtn("edit_eeFABtn_001.png", 4)); // scatter transition trigger

        if (bars->lastObject()) bars->lastObject()->release();
        bars->removeLastObject();
        bar = EditButtonBar::create(fuckingArray, ccp(winSize.width * 0.5 - 5, getScreenBottom() + getUnkFloat(self) - 6.f), 8, true);
        bar->setVisible(false);
        self->addChild(bar, 10);
        bars->addObject(bar);

        auto lvl = getLELLevel(getUIEditorLayer(self));

        for (int i = 0; i < bars->count(); i++) {
            auto bar = static_cast<EditButtonBar*>(bars->objectAtIndex(i));
            bar->goToPage(lvl->getLastBuildPageForTab(i));
        }

        self->selectBuildTab(lvl->m_nLastBuildTab);
        getCreateButtonBar(self)->goToPage(lvl->m_nLastBuildPage);
        self->updateCreateMenu(false);
#else
        auto bars = getCreateButtonBars(self);
        auto fuckingArray = CCArray::create();
        auto lvl = getLELLevel(getUIEditorLayer(self));
        auto createBtns = getCreateButtons(self);

        for (auto i = 0 ; i < 125 ; i++)
        {
            createBtns->removeObjectAtIndex(0);
        }

        for (auto i = 0 ; i < 114 ; i++)
        {
            createBtns->removeObjectAtIndex(9);
        }

        for (auto i = 0 ; i < 19 ; i++)
        {
            createBtns->removeObjectAtIndex(129);
        }

        // block page
        auto blockPages = getBarPages(static_cast<EditButtonBar*>(bars->objectAtIndex(0)));
        static_cast<CCNode*>(bars->objectAtIndex(0))->removeFromParentAndCleanup(true);
        bars->removeObjectAtIndex(0);
        auto blockArray = CCArray::create();
        blockArray->retain();

        for (auto str : {BLOCK_TAB, "sep", BLOCK_TAB_UNLISTED})
        {
            CCLog("%s", str);
            if (str == std::string("sep"))
            {
                auto sep = CCNode::create();
                sep->setTag(0);
                blockArray->addObject(sep);

                continue;
            }
            else if (isColor(str))
            {
                blockArray->addObject(self->getCreateBtn(str, 4, true));
                continue;
            }

            blockArray->addObject(self->getCreateBtn(str, 4));
        }

        auto bar = EditButtonBar::create(blockArray, ccp(winSize.width * 0.5 - 5, getScreenBottom() + getUnkFloat(self) - 6.f), 8, true);
        bar->setVisible(MEMBER_BY_OFFSET(int, lvl, 0x1a8) == 0);
        self->addChild(bar, 10);
        bars->insertObject(bar, 0);

        for (int i = 0; i < bars->count(); i++) {
            auto bar = static_cast<EditButtonBar*>(bars->objectAtIndex(i));
            bar->goToPage(lvl->getLastBuildPageForTab(i));
        }

        // slab page
        auto slabPages = getBarPages(static_cast<EditButtonBar*>(bars->objectAtIndex(1)));
        static_cast<CCNode*>(bars->objectAtIndex(1))->removeFromParentAndCleanup(true);
        bars->removeObjectAtIndex(1);
        auto slabArray = CCArray::create();
        slabArray->retain();

        for (auto str : {SLAB_TAB, "sep", SLAB_TAB_UNLISTED})
        {
            CCLog("%s", str);
            if (str == std::string("sep"))
            {
                auto sep = CCNode::create();
                sep->setTag(0);
                slabArray->addObject(sep);

                continue;
            } 
            else if (isColor(str))
            {
                slabArray->addObject(self->getCreateBtn(str, 4, true));
                continue;
            }

            slabArray->addObject(self->getCreateBtn(str, 4));
        }

        bar = EditButtonBar::create(slabArray, ccp(winSize.width * 0.5 - 5, getScreenBottom() + getUnkFloat(self) - 6.f), 8, true);
        bar->setVisible(MEMBER_BY_OFFSET(int, lvl, 0x1a8) == 1);
        self->addChild(bar, 10);
        bars->insertObject(bar, 1);

        for (int i = 0; i < bars->count(); i++) {
            auto bar = static_cast<EditButtonBar*>(bars->objectAtIndex(i));
            bar->goToPage(lvl->getLastBuildPageForTab(i));
        }

        // slope page
        auto slopePages = getBarPages(static_cast<EditButtonBar*>(bars->objectAtIndex(3)));
        static_cast<CCNode*>(bars->objectAtIndex(3))->removeFromParentAndCleanup(true);
        bars->removeObjectAtIndex(3);
        auto slopeArray = CCArray::create();
        slopeArray->retain();

        for (auto str : {SLOPE_TAB, "sep", SLOPE_TAB_UNLISTED})
        {
            CCLog("%s", str);
            if (str == std::string("sep"))
            {
                auto sep = CCNode::create();
                sep->setTag(0);
                slopeArray->addObject(sep);

                continue;
            }
            else if (isSlopeColor(str))
            {
                slopeArray->addObject(self->getCreateBtn(str, 4, true));
                continue;
            }

            slopeArray->addObject(self->getCreateBtn(str, 4));
        }

        bar = EditButtonBar::create(slopeArray, ccp(winSize.width * 0.5 - 5, getScreenBottom() + getUnkFloat(self) - 6.f), 8, true);
        bar->setVisible(MEMBER_BY_OFFSET(int, lvl, 0x1a8) == 3);
        self->addChild(bar, 10);
        bars->insertObject(bar, 3);

        for (int i = 0; i < bars->count(); i++) {
            auto bar = static_cast<EditButtonBar*>(bars->objectAtIndex(i));
            bar->goToPage(lvl->getLastBuildPageForTab(i));
        }

        // spike page
        auto spikePages = getBarPages(static_cast<EditButtonBar*>(bars->objectAtIndex(4)));
        static_cast<CCNode*>(bars->objectAtIndex(4))->removeFromParentAndCleanup(true);
        bars->removeObjectAtIndex(4);
        auto spikeArray = CCArray::create();
        spikeArray->retain();

        for (auto str : {SPIKE_TAB, "sep", SPIKE_TAB_UNLISTED})
        {
            CCLog("%s", str);
            if (str == std::string("sep"))
            {
                auto sep = CCNode::create();
                sep->setTag(0);
                spikeArray->addObject(sep);

                continue;
            }
            else if (isColor(str))
            {
                spikeArray->addObject(self->getCreateBtn(str, 4, true));
                continue;
            }

            spikeArray->addObject(self->getCreateBtn(str, 4));
        }

        bar = EditButtonBar::create(spikeArray, ccp(winSize.width * 0.5 - 5, getScreenBottom() + getUnkFloat(self) - 6.f), 8, true);
        bar->setVisible(MEMBER_BY_OFFSET(int, lvl, 0x1a8) == 4);
        self->addChild(bar, 10);
        bars->insertObject(bar, 4);

        for (int i = 0; i < bars->count(); i++) {
            auto bar = static_cast<EditButtonBar*>(bars->objectAtIndex(i));
            bar->goToPage(lvl->getLastBuildPageForTab(i));
        }

        // portal page
        auto portalPages = getBarPages(static_cast<EditButtonBar*>(bars->objectAtIndex(5)));
        static_cast<CCNode*>(bars->objectAtIndex(5))->removeFromParentAndCleanup(true);
        bars->removeObjectAtIndex(5);
        auto portalArray = CCArray::create();
        portalArray->retain();

        for (auto str : {PORTAL_TAB, "sep", PORTAL_TAB_UNLISTED})
        {
            CCLog("%s", str);
            if (str == std::string("sep"))
            {
                auto sep = CCNode::create();
                sep->setTag(0);
                portalArray->addObject(sep);

                continue;
            }

            portalArray->addObject(self->getCreateBtn(str, 4));
        }

        bar = EditButtonBar::create(portalArray, ccp(winSize.width * 0.5 - 5, getScreenBottom() + getUnkFloat(self) - 6.f), 8, true);
        bar->setVisible(MEMBER_BY_OFFSET(int, lvl, 0x1a8) == 5);
        self->addChild(bar, 10);
        bars->insertObject(bar, 5);

        for (int i = 0; i < bars->count(); i++) {
            auto bar = static_cast<EditButtonBar*>(bars->objectAtIndex(i));
            bar->goToPage(lvl->getLastBuildPageForTab(i));
        }

        // deco page
        auto decoPages = getBarPages(static_cast<EditButtonBar*>(bars->objectAtIndex(6)));
        static_cast<CCNode*>(bars->objectAtIndex(6))->removeFromParentAndCleanup(true);
        bars->removeObjectAtIndex(6);
        auto decoArray = CCArray::create();
        decoArray->retain();

        for (auto str : {GROUND_DECO_TAB, "sep", GROUND_DECO_TAB_UNLISTED})
        {
            CCLog("%s", str);
            if (str == std::string("sep"))
            {
                auto sep = CCNode::create();
                sep->setTag(0);
                decoArray->addObject(sep);

                continue;
            }
            else if (isGlow(str))
            {
                decoArray->addObject(self->getCreateBtn(str, 5));
                continue;
            }

            decoArray->addObject(self->getCreateBtn(str, 4));
        }

        bar = EditButtonBar::create(decoArray, ccp(winSize.width * 0.5 - 5, getScreenBottom() + getUnkFloat(self) - 6.f), 8, true);
        bar->setVisible(MEMBER_BY_OFFSET(int, lvl, 0x1a8) == 6);
        self->addChild(bar, 10);
        bars->insertObject(bar, 6);

        for (int i = 0; i < bars->count(); i++) {
            auto bar = static_cast<EditButtonBar*>(bars->objectAtIndex(i));
            bar->goToPage(lvl->getLastBuildPageForTab(i));
        }

        // trigger page
        static_cast<CCNode*>(bars->lastObject())->removeFromParentAndCleanup(true);
        bars->removeLastObject();
        auto triggerArray = CCArray::create();
        triggerArray->retain();

        for (auto str : {TRIGGER_TAB, "sep", TRIGGER_TAB_UNLISTED})
        {
            CCLog("%s", str);
            if (str == std::string("sep"))
            {
                auto sep = CCNode::create();
                sep->setTag(0);
                triggerArray->addObject(sep);

                continue;
            }

            triggerArray->addObject(self->getCreateBtn(str, 4));
        }

        bar = EditButtonBar::create(triggerArray, ccp(winSize.width * 0.5 - 5, getScreenBottom() + getUnkFloat(self) - 6.f), 8, true);
        bar->setVisible(MEMBER_BY_OFFSET(int, lvl, 0x1a8) == 10);
        self->addChild(bar, 10);
        bars->addObject(bar);

        for (int i = 0; i < bars->count(); i++) {
            auto bar = static_cast<EditButtonBar*>(bars->objectAtIndex(i));
            bar->goToPage(lvl->getLastBuildPageForTab(i));
        }

        self->selectBuildTab(MEMBER_BY_OFFSET(int, lvl, 0x1a8));
        getCreateButtonBar(self)->goToPage(MEMBER_BY_OFFSET(int, lvl, 0x1ac));
        self->updateCreateMenu(false);
        MEMBER_BY_OFFSET(EditButtonBar*, self, 0x154) = static_cast<EditButtonBar*>(bars->objectAtIndex(MEMBER_BY_OFFSET(int, lvl, 0x1a8)));
#endif
    }
}

        // for (int i = 0; i < triggerPages->count(); i++) {
        //     CCLog("5");
        //     CCObject* page = triggerPages->objectAtIndex(i);
        //     CCLog("6");
        //     auto menu = static_cast<CCMenu*>(static_cast<CCLayer*>(page)->getChildren()->objectAtIndex(0));
        //     auto children = menu->getChildren();
        //     for (int j = 0; j < menu->getChildrenCount(); j++) {
        //         CCLog("7");
        //         CCObject* btn = children->objectAtIndex(i);
        //         CCLog("8");
        //         static_cast<CCNode*>(btn)->removeFromParentAndCleanup(false);
        //         CCLog("9");
        //         fuckingArray->addObject(btn);
        //         CCLog("10");
        //     }
        // }
        // CCLog("9");
        // auto sep1 = CCNode::create();
        // CCLog("10");
        // sep1->setTag(0);
        // CCLog("11");
        // fuckingArray->insertObject(sep1, 8);
        // auto sep2 = CCNode::create();
        // sep2->setTag(0);
        // CCLog("10");
        // fuckingArray->addObject(sep2);
        // auto interactPages = getBarPages(static_cast<EditButtonBar*>(bars->objectAtIndex(3))); // THREEEEEE
        // CCLog("4");
        // for (int i = 0; i < interactPages->count(); i++) {
        //     CCLog("5");
        //     CCObject* page = interactPages->objectAtIndex(i);
        //     CCLog("6");
        //     auto menu = static_cast<CCMenu*>(static_cast<CCLayer*>(page)->getChildren()->objectAtIndex(0));
        //     auto children = menu->getChildren();
        //     for (int j = 0; j < menu->getChildrenCount(); j++) {
        //         CCLog("7");
        //         CCObject* btn = children->objectAtIndex(i);
        //         CCLog("8");
        //         static_cast<CCNode*>(btn)->removeFromParentAndCleanup(false);
        //         CCLog("9");
        //         fuckingArray->addObject(btn);
        //         CCLog("10");
        //     }
        // }
        // sep1 = CCNode::create();
        // sep1->setTag(0);
        // fuckingArray->addObject(sep1);
// credit to akqanile/adelfa
CCMenuItemSpriteExtra* EditorUI::getSpriteButton2(const char* name, SEL_MenuHandler callback, CCMenu* menu, float scale)
{
    auto spr = CCSprite::create(name);
    auto btnSpr = ButtonSprite::create(spr, 32, 0, 32, 1.0, true, "GJ_button_01.png");
    auto btn = CCMenuItemSpriteExtra::create(btnSpr, 0, this, callback);
    btn->setScale(scale);
    setOriginalScale(btn, scale);

    if (menu) menu->addChild(btn);

    return btn;
}
CCMenuItemSpriteExtra* EditorUI::getSpriteButton3(const char* name, SEL_MenuHandler callback, CCMenu* menu, float scale, float sprScale)
{
    auto spr = CCSprite::createWithSpriteFrameName(name);
    spr->setScale(sprScale);
    auto btnSpr = ButtonSprite::create(spr, 32, 0, 32, 1.0, true, "GJ_button_01.png");
    auto btn = CCMenuItemSpriteExtra::create(btnSpr, 0, this, callback);
    btn->setScale(scale);
    setOriginalScale(btn, scale);

    if (menu) menu->addChild(btn);

    return btn;
}
void EditorUI::moveObjectCall2(CCNode* sender) {
    if (!getSelectedObject(this) && getSelectedObjects(this)->count() <= 0) return;

    auto transform = ccp(0, 0);

    switch (sender->getTag()) {

        case 100001:
            transform.y = 150;
            break;
        case 100002:
            transform.y = -150;
            break;
        case 100003:
            transform.x = -150;
            break;
        case 100004:
            transform.x = 150;
            break;

        case 100005:
            transform.y = 1;
            break;
        case 100006:
            transform.y = -1;
            break;
        case 100007:
            transform.x = -1;
            break;
        case 100008:
            transform.x = 1;
            break;

        case 100009:
            transform.y = 15;
            break;
        case 100010:
            transform.y = -15;
            break;
        case 100011:
            transform.x = -15;
            break;
        case 100012:
            transform.x = 15;
            break;

        default:
            break;
    }
    if (getSelectedObjects(this)->count() > 0) {
        for (int i = 0; i < getSelectedObjects(this)->count(); i++) {
            this->moveObject(static_cast<GameObject*>(getSelectedObjects(this)->objectAtIndex(i)), transform);
        }
    } else {
        this->moveObject(getSelectedObject(this), transform);
    }
    updateObjectInfoLabel(this);
}

SelectionContext EditorUI::getSelectionContext() {
    float minX = FLT_MAX;
    float minY = FLT_MAX;
    float maxX = -FLT_MAX;
    float maxY = -FLT_MAX;

    auto selectedObjects = getSelectedObjects(this);
    for (int i = 0; i < selectedObjects->count(); i++) {
        GameObject* obj = static_cast<GameObject*>(selectedObjects->objectAtIndex(i));
        if (obj->getPositionX() < minX) minX = obj->getPositionX(); // std::min and std::max made this broken
        if (obj->getPositionY() < minY) minY = obj->getPositionY();
        if (obj->getPositionX() > maxX) maxX = obj->getPositionX();
        if (obj->getPositionY() > maxY) maxY = obj->getPositionY();
    }
    return {
        .centerX = (minX + maxX) / 2, 
        .centerY = (minY + maxY) / 2,
        .minX = minX,
        .minY = minY,
        .maxX = maxX,
        .maxY = maxY
    };
}

void EditorUI::rotateObjects(float rot, int tag) {
    auto selectedObjects = getSelectedObjects(this);
    if (selectedObjects->count() > 0) {
        HaxManager& hax = HaxManager::sharedState();
        if (hax.getModuleEnabled(ModuleID::RELATIVE_ROTATION)) {
            if (tag == 100023) return;
            auto ctx = getSelectionContext();
            for (int i = 0; i < selectedObjects->count(); i++) {
                GameObject* obj = static_cast<GameObject*>(selectedObjects->objectAtIndex(i));
                float rotation = fmod((obj->getRotation() + rot), 360.0f);
                float radians = -rot * (M_PI / 180.f);

                // shoutout to adelfa i cant do trig
                double x = ((obj->getPositionX() - ctx.centerX) * cos(radians) - (obj->getPositionY() - ctx.centerY) * sin(radians)) + ctx.centerX;
                double y = ((obj->getPositionY() - ctx.centerY) * cos(radians) + (obj->getPositionX() - ctx.centerX) * sin(radians)) + ctx.centerY;
            
                obj->setRotation(rotation);
                obj->setPositionX(x);
                obj->setPositionY(y);
                getUIEditorLayer(this)->reorderObjectSection(obj);
            }
        } else {
            for (int i = 0; i < selectedObjects->count(); i++) {
                GameObject* obj = static_cast<GameObject*>(selectedObjects->objectAtIndex(i));
                if (tag == 100023) obj->setRotation(0);
                else obj->setRotation(fmod((obj->getRotation() + rot), 360.0f));
            }
        }
    } else {
        auto obj = getSelectedObject(this);
        if (tag == 100023) obj->setRotation(0);
        else obj->setRotation(fmod((obj->getRotation() + rot), 360.0f));
    }
}

void EditorUI::transformObjectCall2(CCNode* sender) {
    if (!getSelectedObject(this) && getSelectedObjects(this)->count() <= 0) return;
    auto selectedObjects = getSelectedObjects(this);

    int tag = sender->getTag();
    float rot = 0;

    switch (tag) {

        case 100013:
            rot = -45;
            break;
        case 100014:
            rot = 45;
            break;
        case 100015:
            rot = -22.5;
            break;
        case 100016:
            rot = 22.5;
            break;
        case 100017:
            rot = -11.25;
            break;
        case 100018:
            rot = 11.25;
            break;
        case 100019:
            rot = -5;
            break;
        case 100020:
            rot = 5;
            break;
        case 100021:
            rot = -1;
            break;
        case 100022:
            rot = 1;
            break;

        default:
            break;
    }
    rotateObjects(rot, tag);
    updateObjectInfoLabel(this);
}

void (*TRAM_EditorUI_createMoveMenu)(EditorUI* self);
void EditorUI_createMoveMenu(EditorUI* self) {
    HaxManager& hax = HaxManager::sharedState();
    if (hax.getModuleEnabled(ModuleID::EXTRA_EDIT_BUTTONS)) {
        CCArray* buttons = CCArray::create();

        CCMenuItemSpriteExtra* btn;

        btn = self->getSpriteButton("edit_upBtn_001.png", menu_selector(EditorUI::moveObjectCall), nullptr, 0.9);
        btn->setTag(3);
        buttons->addObject(btn);
        btn = self->getSpriteButton("edit_downBtn_001.png", menu_selector(EditorUI::moveObjectCall), nullptr, 0.9);
        btn->setTag(4);
        buttons->addObject(btn);
        btn = self->getSpriteButton("edit_leftBtn_001.png", menu_selector(EditorUI::moveObjectCall), nullptr, 0.9);
        btn->setTag(1);
        buttons->addObject(btn);
        btn = self->getSpriteButton("edit_rightBtn_001.png", menu_selector(EditorUI::moveObjectCall), nullptr, 0.9);
        btn->setTag(2);
        buttons->addObject(btn);
        btn = self->getSpriteButton("edit_upBtn2_001.png", menu_selector(EditorUI::moveObjectCall), nullptr, 0.9);
        btn->setTag(7);
        buttons->addObject(btn);
        btn = self->getSpriteButton("edit_downBtn2_001.png", menu_selector(EditorUI::moveObjectCall), nullptr, 0.9);
        btn->setTag(8);
        buttons->addObject(btn);
        btn = self->getSpriteButton("edit_leftBtn2_001.png", menu_selector(EditorUI::moveObjectCall), nullptr, 0.9);
        btn->setTag(5);
        buttons->addObject(btn);
        btn = self->getSpriteButton("edit_rightBtn2_001.png", menu_selector(EditorUI::moveObjectCall), nullptr, 0.9);
        btn->setTag(6);
        buttons->addObject(btn);
        btn = self->getSpriteButton("edit_flipXBtn_001.png", menu_selector(EditorUI::transformObjectCall), nullptr, 0.9);
        btn->setTag(EditMenuButtons::FLIP_X);
        buttons->addObject(btn);
        btn = self->getSpriteButton("edit_flipYBtn_001.png", menu_selector(EditorUI::transformObjectCall), nullptr, 0.9);
        btn->setTag(EditMenuButtons::FLIP_Y);
        buttons->addObject(btn);
        btn = self->getSpriteButton("edit_cwBtn_001.png", menu_selector(EditorUI::transformObjectCall), nullptr, 0.9);
        btn->setTag(EditMenuButtons::ROTATE_90_CW);
        buttons->addObject(btn);
        btn = self->getSpriteButton("edit_ccwBtn_001.png", menu_selector(EditorUI::transformObjectCall), nullptr, 0.9);
        btn->setTag(EditMenuButtons::ROTATE_90_CCW);
        buttons->addObject(btn);



#if GAME_VERSION < GV_1_5
        btn = self->getSpriteButton2("edit_upBtn3_001.png", menu_selector(EditorUI::moveObjectCall2), nullptr, 0.9);
        btn->setTag(100001);
        buttons->addObject(btn);
        btn = self->getSpriteButton2("edit_downBtn3_001.png", menu_selector(EditorUI::moveObjectCall2), nullptr, 0.9);
        btn->setTag(100002);
        buttons->addObject(btn);
        btn = self->getSpriteButton2("edit_leftBtn3_001.png", menu_selector(EditorUI::moveObjectCall2), nullptr, 0.9);
        btn->setTag(100003);
        buttons->addObject(btn);
        btn = self->getSpriteButton2("edit_rightBtn3_001.png", menu_selector(EditorUI::moveObjectCall2), nullptr, 0.9);
        btn->setTag(100004);
        buttons->addObject(btn);
#else
        btn = self->getSpriteButton("edit_upBtn3_001.png", menu_selector(EditorUI::moveObjectCall), nullptr, 0.9);
        btn->setTag(11);
        buttons->addObject(btn);
        btn = self->getSpriteButton("edit_downBtn3_001.png", menu_selector(EditorUI::moveObjectCall), nullptr, 0.9);
        btn->setTag(12);
        buttons->addObject(btn);
        btn = self->getSpriteButton("edit_leftBtn3_001.png", menu_selector(EditorUI::moveObjectCall), nullptr, 0.9);
        btn->setTag(9);
        buttons->addObject(btn);
        btn = self->getSpriteButton("edit_rightBtn3_001.png", menu_selector(EditorUI::moveObjectCall), nullptr, 0.9);
        btn->setTag(10);
        buttons->addObject(btn);
#endif



        btn = self->getSpriteButton3("edit_upBtn_001.png", menu_selector(EditorUI::moveObjectCall2), nullptr, 0.9, 0.8);
        btn->setTag(100005);
        buttons->addObject(btn);
        btn = self->getSpriteButton3("edit_downBtn_001.png", menu_selector(EditorUI::moveObjectCall2), nullptr, 0.9, 0.8);
        btn->setTag(100006);
        buttons->addObject(btn);
        btn = self->getSpriteButton3("edit_leftBtn_001.png", menu_selector(EditorUI::moveObjectCall2), nullptr, 0.9, 0.8);
        btn->setTag(100007);
        buttons->addObject(btn);
        btn = self->getSpriteButton3("edit_rightBtn_001.png", menu_selector(EditorUI::moveObjectCall2), nullptr, 0.9, 0.8);
        btn->setTag(100008);
        buttons->addObject(btn);
        


        btn = self->getSpriteButton2("edit_upBtn5_001.png", menu_selector(EditorUI::moveObjectCall2), nullptr, 0.9);
        btn->setTag(100009);
        buttons->addObject(btn);
        btn = self->getSpriteButton2("edit_downBtn5_001.png", menu_selector(EditorUI::moveObjectCall2), nullptr, 0.9);
        btn->setTag(100010);
        buttons->addObject(btn);
        btn = self->getSpriteButton2("edit_leftBtn5_001.png", menu_selector(EditorUI::moveObjectCall2), nullptr, 0.9);
        btn->setTag(100011);
        buttons->addObject(btn);
        btn = self->getSpriteButton2("edit_rightBtn5_001.png", menu_selector(EditorUI::moveObjectCall2), nullptr, 0.9);
        btn->setTag(100012);
        buttons->addObject(btn);

        btn = self->getSpriteButton2("edit_rotate45rBtn_001.png", menu_selector(EditorUI::transformObjectCall2), nullptr, 0.9);
        btn->setTag(100014);
        buttons->addObject(btn);
        btn = self->getSpriteButton2("edit_rotate45lBtn_001.png", menu_selector(EditorUI::transformObjectCall2), nullptr, 0.9);
        btn->setTag(100013);
        buttons->addObject(btn);
#if GAME_VERSION < GV_1_8
        btn = self->getSpriteButton2("edit_rotate22rBtn_001.png", menu_selector(EditorUI::transformObjectCall2), nullptr, 0.9);
        btn->setTag(100016);
        buttons->addObject(btn);
        btn = self->getSpriteButton2("edit_rotate22lBtn_001.png", menu_selector(EditorUI::transformObjectCall2), nullptr, 0.9);
        btn->setTag(100015);
        buttons->addObject(btn);
        btn = self->getSpriteButton2("edit_rotate11rBtn_001.png", menu_selector(EditorUI::transformObjectCall2), nullptr, 0.9);
        btn->setTag(100018);
        buttons->addObject(btn);
        btn = self->getSpriteButton2("edit_rotate11lBtn_001.png", menu_selector(EditorUI::transformObjectCall2), nullptr, 0.9);
        btn->setTag(100017);
        buttons->addObject(btn);

        btn = self->getSpriteButton2("edit_rotate5rBtn_001.png", menu_selector(EditorUI::transformObjectCall2), nullptr, 0.9);
        btn->setTag(100020);
        buttons->addObject(btn);
        btn = self->getSpriteButton2("edit_rotate5lBtn_001.png", menu_selector(EditorUI::transformObjectCall2), nullptr, 0.9);
        btn->setTag(100019);
        buttons->addObject(btn);
        btn = self->getSpriteButton2("edit_rotate1rBtn_001.png", menu_selector(EditorUI::transformObjectCall2), nullptr, 0.9);
        btn->setTag(100022);
        buttons->addObject(btn);
        btn = self->getSpriteButton2("edit_rotate1lBtn_001.png", menu_selector(EditorUI::transformObjectCall2), nullptr, 0.9);
        btn->setTag(100021);
        buttons->addObject(btn);
#endif
        btn = self->getSpriteButton2("edit_rotateResetBtn_001.png", menu_selector(EditorUI::transformObjectCall2), nullptr, 0.9);
        btn->setTag(100023);
        buttons->addObject(btn);

#if GAME_VERSION < GV_1_4
        btn = self->getSpriteButton("edit_editObjBtn_001.png", menu_selector(EditorUI::editObject), nullptr, 0.9);
        btn->setTag(12);
        buttons->addObject(btn);
        setEditObjectButton(self, btn);
#endif

#if GAME_VERSION > GV_1_7
        auto dict = CCDictionary::create();
        dict->retain();

        // fix crash at toggleSpecialButtons
        btn = self->getSpriteButton("edit_freeRotateBtn_001.png", menu_selector(EditorUI::activateRotationControl), nullptr, 0.9);
        btn->setTag(21);
        dict->setObject(btn, "21");
        buttons->addObject(btn);

        btn = self->getSpriteButton("edit_rotateSnapBtn_001.png", menu_selector(EditorUI::transformObjectCall), nullptr, 0.9);
        btn->setTag(22);
        dict->setObject(btn, "22");
        buttons->addObject(btn);

        MEMBER_BY_OFFSET(CCDictionary*, self, EditorUI__m_moveDict) = dict;
#endif

        auto director = CCDirector::sharedDirector();
        auto winSize = director->getWinSize();
#if GAME_VERSION < GV_1_6
        EditButtonBar* newBar = EditButtonBar::create(buttons, ccp(winSize.width * 0.5 - 5, getScreenBottom() + getUnkFloat(self) - 6.f));
#elif GAME_VERSION == GV_1_6
        EditButtonBar* newBar = EditButtonBar::create(buttons, ccp(winSize.width * 0.5 - 5, getScreenBottom() + getUnkFloat(self) - 6.f), false);
#else
        EditButtonBar* newBar = EditButtonBar::create(buttons, ccp(winSize.width * 0.5 - 5, getScreenBottom() + getUnkFloat(self) - 6.f), 0, false);
#endif
        setEditButtonBar(self, newBar);
        self->addChild(newBar, 11);
    } else {
        TRAM_EditorUI_createMoveMenu(self);
    }
}

void (*TRAM_EditorUI_selectObject)(EditorUI* self, GameObject* obj);
void EditorUI_selectObject(EditorUI* self, GameObject* obj) {
    HaxManager& hax = HaxManager::sharedState();
    if (hax.objectIDFilter != 0 && getObjectKey(obj) != hax.objectIDFilter) return;
    TRAM_EditorUI_selectObject(self, obj);
    updateObjectInfoLabel(self);

    if (g_deleteSelected)
    {
        g_dsSpr->setOpacity(255);
        g_deleteSelected->setEnabled(true);
    }
}
void (*TRAM_EditorUI_selectObjectsInRect)(EditorUI* self, CCRect rect);
void EditorUI_selectObjectsInRect(EditorUI* self, CCRect rect) {
    HaxManager& hax = HaxManager::sharedState();
    if (hax.objectIDFilter != 0) {
        CCArray* objects = getUIEditorLayer(self)->objectsInRect(rect);
        if (objects->count() > 0) {
            if (objects->count() == 1) {
                self->selectObject(static_cast<GameObject*>(objects->objectAtIndex(0)));
            } else {
                auto sel = getSelectedObjects(self);
                for (int i = 0; i < objects->count(); i++) {
                    auto obj = static_cast<GameObject*>(objects->objectAtIndex(i));
                    if (!sel->containsObject(obj) && getObjectKey(obj) == hax.objectIDFilter) {
                        sel->addObject(obj);
                        obj->setColor(ccc3(0, 255, 0));
                    }
                }
            }
        }
    } else {
        TRAM_EditorUI_selectObjectsInRect(self, rect);
    }
    updateObjectInfoLabel(self);
    if (g_deleteSelected)
    {
        g_dsSpr->setOpacity(255);
        g_deleteSelected->setEnabled(true);
    }
}
void (*TRAM_EditorUI_deselectObject)(EditorUI* self);
void EditorUI_deselectObject(EditorUI* self) {
    TRAM_EditorUI_deselectObject(self);
    updateObjectInfoLabel(self);
    if (g_deleteSelected)
    {
        g_dsSpr->setOpacity(127);
        g_deleteSelected->setEnabled(false);
    }
}
#if GAME_VERSION < GV_1_7
void (*TRAM_EditorUI_deselectAll)(EditorUI* self);
void EditorUI_deselectAll(EditorUI* self) {
    TRAM_EditorUI_deselectAll(self);
    updateObjectInfoLabel(self);
    if (g_deleteSelected)
    {
        g_dsSpr->setOpacity(127);
        g_deleteSelected->setEnabled(false);
    }
}
#else
void (*TRAM_EditorUI_deselectAll)(EditorUI* self, CCObject* sender);
void EditorUI_deselectAll(EditorUI* self, CCObject* sender) {
    TRAM_EditorUI_deselectAll(self, sender);
    updateObjectInfoLabel(self);
}
#endif
void (*TRAM_EditorUI_moveObjectCall)(EditorUI* self, hook_1_7_compat);
void EditorUI_moveObjectCall(EditorUI* self, hook_1_7_compat) {
    TRAM_EditorUI_moveObjectCall(self, sender);
    updateObjectInfoLabel(self);
}

void flipObject(GameObject* obj, bool flipY) {
    auto rotation = fabsf(obj->getRotation());
    auto shouldFlipY = flipY;
    if (rotation == 90 || rotation == 270) shouldFlipY = !shouldFlipY;

    if (!shouldFlipY) obj->setFlipX(!obj->isFlipX());
    else obj->setFlipY(!obj->isFlipY());
    
    if (rotation != 0 && rotation != 90 && rotation != 180 && rotation != 270 && rotation != 360) {
        obj->setRotation(-obj->getRotation());
    }
}

void (*TRAM_EditorUI_transformObjectCall)(EditorUI* self, hook_1_7_compat);
void EditorUI_transformObjectCall(EditorUI* self, hook_1_7_compat) {
    HaxManager& hax = HaxManager::sharedState();
#if GAME_VERSION >= GV_1_7
    #define __sender node
    auto node = (CCNode*)sender;
#else
    #define __sender sender
#endif
    if (!hax.getModuleEnabled(ModuleID::RELATIVE_ROTATION)) {
        TRAM_EditorUI_transformObjectCall(self, __sender);
    } else {
#if GAME_VERSION < GV_1_7
        int tag = sender->getTag();
#else
        int tag = static_cast<CCNode*>(sender)->getTag();
#endif
        auto selectedObjects = getSelectedObjects(self);
        auto selectedObject = getSelectedObject(self);
        switch (tag) {
            case EditMenuButtons::ROTATE_90_CW:
                if (selectedObjects->count() > 0) self->rotateObjects(90, EditMenuButtons::ROTATE_90_CW);
                else TRAM_EditorUI_transformObjectCall(self, __sender);
                break;
            case EditMenuButtons::ROTATE_90_CCW:
                if (selectedObjects->count() > 0) self->rotateObjects(-90, EditMenuButtons::ROTATE_90_CCW);
                else TRAM_EditorUI_transformObjectCall(self, __sender);
                break;
            case EditMenuButtons::FLIP_X:
                if (selectedObjects->count() > 0) {
                    auto ctx = self->getSelectionContext();
                    for (int i = 0; i < selectedObjects->count(); i++) {
                        GameObject* obj = static_cast<GameObject*>(selectedObjects->objectAtIndex(i));
                        float centerDist = ctx.centerX - obj->getPositionX();
                        obj->setPositionX(obj->getPositionX() + centerDist * 2);
                        flipObject(obj, false);
                        getUIEditorLayer(self)->reorderObjectSection(obj);
                    }
                } else if (selectedObject) {
                    flipObject(selectedObject, false);
                    getUIEditorLayer(self)->reorderObjectSection(selectedObject);
                }
                break;
            case EditMenuButtons::FLIP_Y:
                if (selectedObjects->count() > 0) {
                    auto ctx = self->getSelectionContext();
                    for (int i = 0; i < selectedObjects->count(); i++) {
                        GameObject* obj = static_cast<GameObject*>(selectedObjects->objectAtIndex(i));
                        float centerDist = ctx.centerY - obj->getPositionY();
                        obj->setPositionY(obj->getPositionY() + centerDist * 2);
                        flipObject(obj, true);
                        getUIEditorLayer(self)->reorderObjectSection(obj);
                    }
                } else if (selectedObject) {
                    flipObject(selectedObject, true);
                    getUIEditorLayer(self)->reorderObjectSection(selectedObject);
                }
                break;
        }
    }
    updateObjectInfoLabel(self);
}

void (*TRAM_EditorUI_destructor)(EditorUI* self);
void EditorUI_destructor(EditorUI* self) {
    HaxManager& hax = HaxManager::sharedState();
    if (hax.editorObjectInfo) {
        hax.editorObjectInfo->removeFromParentAndCleanup(true);
    }
    hax.inEditor = false;
    setDecimals('1');
    hax.editorObjectInfo = nullptr;
#if GAME_VERSION < GV_1_8
    filterSpr = nullptr;
    filterBtnSpr = nullptr;
    g_deleteSelected = nullptr;
#endif
    TRAM_EditorUI_destructor(self);
}
void (*TRAM_EditorUI_destructor2)(EditorUI* self);
void EditorUI_destructor2(EditorUI* self) {
    HaxManager& hax = HaxManager::sharedState();
    if (hax.editorObjectInfo) {
        hax.editorObjectInfo->removeFromParentAndCleanup(true);
    }
    hax.inEditor = false;
    setDecimals('1');
    hax.editorObjectInfo = nullptr;
    hax.createTabs.clear();
    hax.categoryMenu = nullptr;
    TRAM_EditorUI_destructor2(self);
}

#if GAME_VERSION >= GV_1_5
void (*TRAM_EditorUI_onDeleteSelected)(EditorUI* self);
void EditorUI_onDeleteSelected(EditorUI* self) {
    TRAM_EditorUI_onDeleteSelected(self);
    updateObjectInfoLabel(self);
}
void (*TRAM_EditorUI_onDuplicate)(EditorUI* self);
void EditorUI_onDuplicate(EditorUI* self) {
    TRAM_EditorUI_onDuplicate(self);
    updateObjectInfoLabel(self);
}
#endif
#if GAME_VERSION >= GV_1_6
void (*TRAM_EditorUI_onDeleteStartPos)(EditorUI* self);
void EditorUI_onDeleteStartPos(EditorUI* self) {
    TRAM_EditorUI_onDeleteStartPos(self);
    HaxManager& hax = HaxManager::sharedState();
    if (!hax.getModuleEnabled(ModuleID::SHOW_OBJECT_INFO)) return;
    
    auto sel = getSelectedObjects(self);
    auto selObj = getSelectedObject(self);
    if (selObj && getObjectKey(selObj) == 31) {
        self->deselectObject();
    }
    if (sel && sel->count() > 0) {
        for (int i = 0; i < sel->count(); i++) {
            auto currObjUncast = sel->objectAtIndex(i);
            if (!currObjUncast) {
                i--;
                continue;
            }
            auto currObj = dynamic_cast<GameObject*>(currObjUncast);
            if (currObj && getObjectKey(currObj) == 31) {
                sel->removeObject(currObj);
                currObj->setColor(ccWHITE);
                i--;
            }
        }
    }
    updateObjectInfoLabel(self);
}
#endif

#if GAME_VERSION < GV_1_7
void (*EditorUI_toggleMode)(EditorUI*, CCNode*);
void EditorUI_toggleMode_H(EditorUI* self, CCNode* node)
{
    auto& hax = HaxManager::sharedState();
    EditorUI_toggleMode(self, node);

    if (!hax.categoryMenu) return;

    hax.categoryMenu->setVisible((getMode(self) == 2) ? true : false);
    hax.categoryMenu->setEnabled((getMode(self) == 2) ? true : false);
}
#endif

#if GAME_VERSION > GV_1_7
void (*EditorUI_angleChanged)(EditorUI*, float);
void EditorUI_angleChanged_H(EditorUI* self, float value)
{
    EditorUI_angleChanged(self, value);
    updateObjectInfoLabel(self);
}
#endif

void EditorUI_om() {
    Omni::hook("_ZN8EditorUI12showMaxErrorEv",
        reinterpret_cast<void*>(EditorUI_showMaxError),
        reinterpret_cast<void**>(&TRAM_EditorUI_showMaxError));
    Omni::hook("_ZN8EditorUI26constrainGameLayerPositionEv",
        reinterpret_cast<void*>(EditorUI_constrainGameLayerPosition),
        reinterpret_cast<void**>(&TRAM_EditorUI_constrainGameLayerPosition));
#if GAME_VERSION < GV_1_5
    Omni::hook("_ZN8EditorUI7zoomOutEv",
        reinterpret_cast<void*>(EditorUI_zoomOut),
        reinterpret_cast<void**>(&TRAM_EditorUI_zoomOut));
#else
    Omni::hook("_ZN8EditorUI16onDeleteSelectedEv",
        reinterpret_cast<void*>(EditorUI_onDeleteSelected),
        reinterpret_cast<void**>(&TRAM_EditorUI_onDeleteSelected));
    Omni::hook("_ZN8EditorUI11onDuplicateEv",
        reinterpret_cast<void*>(EditorUI_onDuplicate),
        reinterpret_cast<void**>(&TRAM_EditorUI_onDuplicate));
#endif
    Omni::hook("_ZN8EditorUI4initEP16LevelEditorLayer",
        reinterpret_cast<void*>(EditorUI_init),
        reinterpret_cast<void**>(&TRAM_EditorUI_init));
#if GAME_VERSION < GV_1_8
    Omni::hook("_ZN8EditorUI15setupDeleteMenuEv",
        reinterpret_cast<void*>(EditorUI_setupDeleteMenu),
        reinterpret_cast<void**>(&TRAM_EditorUI_setupDeleteMenu));
#else
    Omni::hook("_ZN8EditorUI16onDeleteStartPosEv",
        reinterpret_cast<void*>(EditorUI_onDeleteStartPos),
        reinterpret_cast<void**>(&TRAM_EditorUI_onDeleteStartPos));
#endif
    Omni::hook("_ZN8EditorUI15setupCreateMenuEv",
        reinterpret_cast<void*>(EditorUI_setupCreateMenu),
        reinterpret_cast<void**>(&TRAM_EditorUI_setupCreateMenu));
    Omni::hook("_ZN8EditorUI14createMoveMenuEv",
        reinterpret_cast<void*>(EditorUI_createMoveMenu),
        reinterpret_cast<void**>(&TRAM_EditorUI_createMoveMenu));
    Omni::hook("_ZN8EditorUI12selectObjectEP10GameObject",
        reinterpret_cast<void*>(EditorUI_selectObject),
        reinterpret_cast<void**>(&TRAM_EditorUI_selectObject));
    Omni::hook("_ZN8EditorUI19selectObjectsInRectEN7cocos2d6CCRectE",
        reinterpret_cast<void*>(EditorUI_selectObjectsInRect),
        reinterpret_cast<void**>(&TRAM_EditorUI_selectObjectsInRect));
    Omni::hook("_ZN8EditorUI14deselectObjectEv",
        reinterpret_cast<void*>(EditorUI_deselectObject),
        reinterpret_cast<void**>(&TRAM_EditorUI_deselectObject));
#if GAME_VERSION < GV_1_7
    Omni::hook("_ZN8EditorUI11deselectAllEv",
        reinterpret_cast<void*>(EditorUI_deselectAll),
        reinterpret_cast<void**>(&TRAM_EditorUI_deselectAll));
    Omni::hook("_ZN8EditorUI14moveObjectCallEPN7cocos2d6CCNodeE",
        reinterpret_cast<void*>(EditorUI_moveObjectCall),
        reinterpret_cast<void**>(&TRAM_EditorUI_moveObjectCall));
    Omni::hook("_ZN8EditorUI19transformObjectCallEPN7cocos2d6CCNodeE",
        reinterpret_cast<void*>(EditorUI_transformObjectCall),
        reinterpret_cast<void**>(&TRAM_EditorUI_transformObjectCall));
#else
    Omni::hook("_ZN8EditorUI11deselectAllEPN7cocos2d8CCObjectE",
        reinterpret_cast<void*>(EditorUI_deselectAll),
        reinterpret_cast<void**>(&TRAM_EditorUI_deselectAll));
    Omni::hook("_ZN8EditorUI14moveObjectCallEPN7cocos2d8CCObjectE",
        reinterpret_cast<void*>(EditorUI_moveObjectCall),
        reinterpret_cast<void**>(&TRAM_EditorUI_moveObjectCall));
    Omni::hook("_ZN8EditorUI19transformObjectCallEPN7cocos2d8CCObjectE",
        reinterpret_cast<void*>(EditorUI_transformObjectCall),
        reinterpret_cast<void**>(&TRAM_EditorUI_transformObjectCall));
#endif
        
#if GAME_VERSION < GV_1_5
    Omni::hook("_ZN8EditorUID1Ev",
        reinterpret_cast<void*>(EditorUI_destructor),
        reinterpret_cast<void**>(&TRAM_EditorUI_destructor));
#endif
    Omni::hook("_ZN8EditorUID2Ev",
        reinterpret_cast<void*>(EditorUI_destructor2),
        reinterpret_cast<void**>(&TRAM_EditorUI_destructor2));
#if GAME_VERSION < GV_1_8
    Omni::hook("_ZN8EditorUI8onDeleteEv", 
        reinterpret_cast<void*>(EditorUI_onDelete),
        reinterpret_cast<void**>(&TRAM_EditorUI_onDelete));
#endif
#if GAME_VERSION < GV_1_7
    Omni::hook("_ZN8EditorUI10toggleModeEPN7cocos2d6CCNodeE", 
        reinterpret_cast<void*>(EditorUI_toggleMode_H),
        reinterpret_cast<void**>(&EditorUI_toggleMode));
#endif
#if GAME_VERSION > GV_1_7
    Omni::hook("_ZN8EditorUI12angleChangedEf", 
        reinterpret_cast<void*>(EditorUI_angleChanged_H),
        reinterpret_cast<void**>(&EditorUI_angleChanged));
#endif
}