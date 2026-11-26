#pragma once

#include <cocos2d.h>
#include "GJGameLevel.hpp"
#include "GameObject.hpp"
#include "UndoObject.hpp"

class LevelEditorLayer;
inline extern LevelEditorLayer* g_levelEditorLayer = nullptr;

struct OrderingData
{
#if GAME_VERSION < GV_1_7
    int order_of_arrival;
#else
    unsigned int order_of_arrival;
#endif
    int z_order;
};

class LevelEditorLayer : public cocos2d::CCLayer
{
public:
    static LevelEditorLayer* create(GJGameLevel* level);
    static LevelEditorLayer* get()
    {
        return g_levelEditorLayer;
    }
    bool init(GJGameLevel* level);

    void addToSection(GameObject* object);
    void addToUndoList(UndoObject*);
    void removeObject(GameObject*);
    int getSectionCount();
    GJGameLevel* getLevel() const;
    GameObject* objectAtPosition(cocos2d::CCPoint point);
#if GAME_VERSION >= GV_1_6
    void addObjectFromString(std::string);
#endif
    cocos2d::CCArray* objectsInRect(cocos2d::CCRect);
    void reorderObjectSection(GameObject* obj);
    int getPlayerState() const;
#if GAME_VERSION > GV_1_7
    cocos2d::CCRect getObjectRect(GameObject* obj, bool);
#endif
};