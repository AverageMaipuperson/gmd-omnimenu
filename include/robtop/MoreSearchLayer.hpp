#pragma once
#include <cocos2d.h>

class MoreSearchLayer : public cocos2d::CCLayer {
public:
    static MoreSearchLayer* create();
    void audioNext(CCObject*);
    void audioPrevious(CCObject*);
    void selectSong(int);
};
