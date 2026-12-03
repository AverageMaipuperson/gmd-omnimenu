#pragma once
#include <cocos2d.h>
#include "LevelSettingsObject.hpp"

class LevelSettingsLayer : public cocos2d::CCLayer {
public:
    static LevelSettingsLayer* create(LevelSettingsObject*);
    void audioNext(CCObject*);
    void audioPrevious(CCObject*);
    void selectSong(int);
};
