#include "../layers/CustomScrollLayer.hpp"
#include "VersionUtils.hpp"
#include "constants.hpp"

using namespace cocos2d;

CustomScrollLayer* CustomScrollLayer::create() {
    auto ret = new CustomScrollLayer;
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}
bool CustomScrollLayer::init() {
    m_height = 0;
    m_init = getPosition();

    auto director = CCDirector::sharedDirector();
    auto dispatcher = director->getTouchDispatcher();
    
    dispatcher->setForcePrio(true);
    dispatcher->setTargetPrio(0x80000002);

    this->setTouchEnabled(true);

    CCLog("scroll init");
    return true;
}

void CustomScrollLayer::calculateHeight(int children) {

}

bool CustomScrollLayer::ccTouchBegan(CCTouch* pTouch, CCEvent* pEvent) {
    CCLog("scroll ccTouchBegan");
    auto winSize = CCDirector::sharedDirector()->getWinSize();
    CCLog("winSize.height: %.2f, m_height: %.2f", winSize.height, m_height);
    if (m_height < winSize.height || getTouchLocation(pTouch).x < (winSize.width / 3) * 2) return false;
    m_point = getTouchLocation(pTouch);
    return true;
}
void CustomScrollLayer::ccTouchMoved(CCTouch* pTouch, CCEvent* pEvent) {
    CCLog("scroll ccTouchMoved");
    auto winSize = CCDirector::sharedDirector()->getWinSize();

    if (getPositionY() > winSize.height - 30)
    {
        setPositionY(winSize.height - 31);
        return;
    }
    else if (getPositionY() <= 30)
    {
        setPositionY(31);
        return;
    }
    // if (m_height < winSize.height) return;
/*
    auto pos = getPositionY() + getTouchLocation(pTouch).y - getTouchLocation(m_touch).y;
    CCLog("pos: %.2f, getPositionY: %.2f, getTouchLocation(pTouch).y: %.2f, getTouchLocation(m_touch).y: %.2f", pos, getPositionY(), getTouchLocation(pTouch).y, getTouchLocation(m_touch).y);
*/
    setPositionY(getPositionY() + getTouchLocation(pTouch).y - m_point.y);
    
    m_point = getTouchLocation(pTouch);
    CCLog("touch cycle done");
}