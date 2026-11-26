#include "hook.hpp"

bool (*LoadingLayer_init)(CCLayer*);
bool LoadingLayer_init_H(CCLayer* self)
{
    LoadingLayer_init(self);
    auto winSize = CCDirector::sharedDirector()->getWinSize();

    auto spr = CCSprite::create("FMODLogo_001.png");
    spr->setAnchorPoint(ccp(1, 0));
    spr->setPosition(ccp(winSize.width - 5, 5));
    spr->setScale(.5f);
    self->addChild(spr);

    return true;
}

void LoadingLayer_om() {
    Omni::hook("_ZN12LoadingLayer4initEv",
        reinterpret_cast<void*>(LoadingLayer_init_H),
        reinterpret_cast<void**>(&LoadingLayer_init));
}