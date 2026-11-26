#pragma once

#include <cocos2d.h>
#if GAME_VERSION >= GV_1_7
#include "cocos2d-2.2.3/cocos2dx/layers_scenes_transitions_nodes/CCLayer.h"
#endif

using namespace cocos2d;

// #if GAME_VERSION < GV_1_7
// #else
// class HaxMenu : public CCLayer
// #endif
class CustomScrollLayer : public CCLayer
{
public:
    float m_height;
    CCPoint m_point;
    CCPoint m_init;
    float m_minY;

    static CustomScrollLayer* create();
    virtual bool init();
    virtual bool ccTouchBegan(CCTouch* pTouch, CCEvent* pEvent);
    virtual void ccTouchMoved(CCTouch* pTouch, CCEvent* pEvent);
    virtual void draw(){CCLayer::draw();};

    virtual void registerWithTouchDispatcher()
    {
        auto dispatcher = CCDirector::sharedDirector()->getTouchDispatcher();
        dispatcher->addTargetedDelegate(this, 0x80000003, true);
    }

    void calculateHeight(int);
};