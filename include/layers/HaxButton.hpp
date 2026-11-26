#pragma once
#include <cocos2d.h>
#include "CCMenuItemSpriteExtra.hpp"
using namespace cocos2d;

class HaxButton : public CCLayer {
public:
    CCMenu* m_sMenu;
    CCMenuItemSpriteExtra* m_sSprite;
    bool m_bMoved;
    bool m_movable;
    CCPoint m_start;

    static HaxButton* create();
    bool init();

    void onOpenMenu(CCObject*);
    void onSceneTransition();
    void resetVisibility();
    void fade(bool);
    void setup();
    CCPoint clamp(CCPoint);
    void update(float dt){}
    
    virtual bool ccTouchBegan(CCTouch*, CCEvent*);
    virtual void ccTouchEnded(CCTouch*, CCEvent*);
    virtual void ccTouchMoved(CCTouch*, CCEvent*);
    virtual void registerWithTouchDispatcher()
    {
        auto dispatcher = CCDirector::sharedDirector()->getTouchDispatcher();
        dispatcher->addTargetedDelegate(this, 0x80000003, true);
    }
};
#define HAX_BUTTON_TAG 83647364