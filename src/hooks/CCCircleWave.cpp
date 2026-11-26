#include <cocos2d.h>
#include "hook.hpp"
#include "HaxManager.hpp"
#include "CCCircleWave.hpp"

void (*CCCircleWave_draw)(CCCircleWave* self);
void CCCircleWave_draw_H(CCCircleWave* self)
{
    CCLog("CCCircleWave::draw");
    auto& hax = HaxManager::sharedState();

    if (!hax.getModuleEnabled(ModuleID::NO_DEATH_EFFECT)) CCCircleWave_draw(self);
}

void CCCircleWave_om()
{
    Omni::hook("_ZN12CCCircleWave4drawEv",
        reinterpret_cast<void*>(CCCircleWave_draw_H),
        reinterpret_cast<void**>(&CCCircleWave_draw));
}