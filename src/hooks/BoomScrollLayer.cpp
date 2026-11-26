#include "cocos2d.h"
#include "BoomScrollLayer.hpp"
#include "HaxManager.hpp"
#include "hook.hpp"
using namespace cocos2d;

bool (*BoomScrollLayer_ccTouchBegan)(BoomScrollLayer*, CCTouch*, CCEvent*);
bool BoomScrollLayer_ccTouchBegan_H(BoomScrollLayer* self, CCTouch* touch, CCEvent* event)
{
    auto& hax = HaxManager::sharedState();
    if (hax.menuOn)
        return false;

    return BoomScrollLayer_ccTouchBegan(self, touch, event);
}

bool (*ScrollLayerExt_ccTouchBegan)(CCLayer*, CCTouch*, CCEvent*);
bool ScrollLayerExt_ccTouchBegan_H(CCLayer* self, CCTouch* touch, CCEvent* event)
{
    auto& hax = HaxManager::sharedState();
    if (hax.menuOn)
        return false;

    return ScrollLayerExt_ccTouchBegan(self, touch, event);
}

void BoomScrollLayer_om() {
    Omni::hook("_ZN15BoomScrollLayer12ccTouchBeganEPN7cocos2d7CCTouchEPNS0_7CCEventE",
        reinterpret_cast<void*>(BoomScrollLayer_ccTouchBegan_H),
        reinterpret_cast<void**>(&BoomScrollLayer_ccTouchBegan));

    Omni::hook("_ZN16CCScrollLayerExt12ccTouchBeganEPN7cocos2d7CCTouchEPNS0_7CCEventE",
        reinterpret_cast<void*>(ScrollLayerExt_ccTouchBegan_H),
        reinterpret_cast<void**>(&ScrollLayerExt_ccTouchBegan));
}

