#include "hook.hpp"
#include "LevelEditorLayer.hpp"
#include "GJGameLevel.hpp"
#include "LevelSettingsObject.hpp"

// TODO: make a better version for this? it breaks every object's rect in the editor. (1.8)
// original 16k fix code: https://github.com/cierra-kb/legacy-starry-sky/blob/main/src/modules/editor.cpp
void LevelEditorLayer_update(LevelEditorLayer* self, float dt) {
    auto added = false;
    CCRect visible_rect;
    
    auto vr_origin = getEditorGameLayer(self)->convertToNodeSpace(CCPoint(0,0));
    auto vr_dest = CCDirector::sharedDirector()->getWinSize();
    
    visible_rect.origin = vr_origin;
    visible_rect.size = vr_dest;
    
    // handle zooming
    visible_rect.size.width *= 1 / getEditorGameLayer(self)->getScale();
    visible_rect.size.height *= 1 / getEditorGameLayer(self)->getScale();

    // fix blocks disappearing where it shouldn't by extending the visible rect by a few blocks
    visible_rect.origin.x -= 75;
    visible_rect.origin.y -= 75;
    
    visible_rect.size.width += 150;
    visible_rect.size.height += 150;

    auto bn = getEditorBatchNode(self);

    for (uint32_t section_id = 0; section_id < getEditorSections(self)->count(); section_id++) {
        CCArray* section_objects = static_cast<CCArray*>(getEditorSections(self)->objectAtIndex(section_id));

        for (uint32_t index = 0; index < section_objects->count(); index++) {
            GameObject* object = static_cast<GameObject*>(section_objects->objectAtIndex(index));
            CCPoint object_pos = object->getPosition();

#if GAME_VERSION < GV_1_7
            if (CCRect::CCRectContainsPoint(visible_rect, object_pos)) {
#else
            if (visible_rect.containsPoint(object_pos)) {
#endif
                if (!object->getParent()) {
                    OrderingData* s = static_cast<OrderingData*>(object->getUserData());

                    int z_order = 0;
                    if (s != nullptr) {
                        z_order = s->z_order;
                    } else {
                        // Since addObjectFromString didn't create it, we create it safely right here on the heap
                        s = new OrderingData { object->getOrderOfArrival(), object->getZOrder() };
                        object->setUserData((void*)s);
                        z_order = s->z_order;
                    }


                    bn->addChild(object, s->z_order);
                    //object->setOrderOfArrival(s->order_of_arrival);

                    bn->sortAllChildren();
                }
            } else {
                if (object->getParent()) {
                    if (object->getUserData() == nullptr) {
                        OrderingData s = OrderingData {object->getOrderOfArrival(), object->getZOrder()};
                        object->setUserData((void*)&s);
                    }
                }
            }

        }
    }

    #if GAME_VERSION > GV_1_6

    static CCArray* ignore = nullptr;
    if (!ignore)
    {
        ignore = CCArray::create();
        ignore->retain();
    }

    auto sections = getEditorSections(self);
    auto gridLayer = getGridLayer(self);

    for (auto i = 0 ; i < sections->count() ; i++)
    {
        auto section = (CCArray*)sections->objectAtIndex(i);
        for (auto j = 0 ; j < section->count() ; j++)
        {
            auto obj = (GameObject*)section->objectAtIndex(j);

            auto minX = obj->getPositionX() - (obj->getObjectRect().size.width * obj->getAnchorPoint().x);
            auto maxX = obj->getPositionX() + (obj->getObjectRect().size.width * (1.0f - obj->getAnchorPoint().x));

            if (g_lineX >= minX && !ignore->containsObject(obj) && g_playback)
            {
                switch (getObjectKey(obj))
                {
                    case 200: // x0.5 speed portal
                        g_speedMult = .7;
                        break;
                    case 201: // x1.0 speed portal
                        g_speedMult = .9;
                        break;
                    case 202: // x2.0 speed portal
                        g_speedMult = 1.1;
                        break;
                    case 203: // x3.0 speed portal
                        g_speedMult = 1.3;
                        break;
                }

                ignore->addObject(obj);
            }
        }
    }

    #endif

    if (g_playback) 
        g_lineX += dt * 342.6f * g_speedMult;
#if GAME_VERSION > GV_1_6
    else
    {
        switch (getStartSpeed(getEditorSettingsObject(self)))
        {
            case 1: g_speedMult = 0.7; break;
            case 2: g_speedMult = 1.1; break;
            case 3: g_speedMult = 1.3; break;
        }
        ignore->removeAllObjects();
    }
#endif
}

bool (*TRAM_LevelEditorLayer_init)(LevelEditorLayer* self, GJGameLevel* level);
bool LevelEditorLayer_init(LevelEditorLayer* self, GJGameLevel* level) {
    HaxManager& hax = HaxManager::sharedState();
    hax.lel = self;

    if (hax.getModuleEnabled(ModuleID::OBJECT_LIMIT_BYPASS)) {
        if (hax.getModuleEnabled(ModuleID::_16K_FIX))
            setObjectLimit(2147483646);
        else
            setObjectLimit(INCREASED_OBJECT_LIMIT - 1);
    }
    else
        setObjectLimit(OBJECT_LIMIT);
    setZoomBypass(hax.getModuleEnabled(ModuleID::ZOOM_BYPASS));
    setFreeBuild(hax.getModuleEnabled(ModuleID::FREE_BUILD));

    if (!TRAM_LevelEditorLayer_init(self, level)) return false;

    if (hax.getModuleEnabled(ModuleID::HIDE_ICON_ON_EDITOR) && hax.getModuleEnabled(ModuleID::FLOATING_ICON) && hax.omniMenu) {
        hax.omniMenu->m_sMenu->setVisible(false);
        hax.omniMenu->m_sMenu->setEnabled(false);
    }

#if GAME_VERSION < GV_1_8
    if (hax.getModuleEnabled(ModuleID::_16K_FIX) || hax.getModuleEnabled(ModuleID::AUDIO_PLAYBACK)) {
        // https://gist.github.com/netguy204/6097063
#if GAME_VERSION < GV_1_7
        void** vtable = *(void***)self;
        void (LevelEditorLayer::* ptr)(float) = &LevelEditorLayer::update;
        void* offset = *(void**)&ptr;
#if GAME_VERSION < GV_1_5
        // this crashes on 1.5
        vtable[((uintptr_t)offset)/sizeof(void*)] = (void*)&LevelEditorLayer_update;
#else
        DobbyCodePatch(&vtable[((uintptr_t)offset)/sizeof(void*)], uintptrToBytes((uintptr_t)&LevelEditorLayer_update).data(), 4);
#endif
#else
        DobbyCodePatch(reinterpret_cast<void*>(get_address(__LevelEditorLayer_update_v)),
        uintptrToBytes((uintptr_t)&LevelEditorLayer_update).data(), 4);
#endif
        CCLog("update schedule");
    }
#endif

    hax.hitboxLayerEditor = HitboxLayerEditor::create(self);
    getEditorGameLayer(self)->addChild(hax.hitboxLayerEditor, 98);

#if GDPS == GDPS_NEOPOINTFOUR
    auto editorObject = getEditorSettingsObject(self);
    editorObject->setAudioTrack(level->m_nAudioTrack);
#endif

    return true;
}

// unused unless 16k fix is needed for 1.8 again
/*
#if GAME_VERSION >= GV_1_8
void (*t_LevelEditorLayer_update)(LevelEditorLayer*, float);
void LevelEditorLayer_update_H(LevelEditorLayer* self, float dt)
{
    auto& hax = HaxManager::sharedState();
    CCLog ("LevelEditorLayer::update");

    if (MEMBER_BY_OFFSET(int, self, 0x18c) == 1)
        t_LevelEditorLayer_update(self, dt);

    if (hax.getModuleEnabled(ModuleID::_16K_FIX))
        LevelEditorLayer_update(self, dt);
}
#endif
*/

void (*TRAM_LevelEditorLayer_createObjectsFromSetup)(LevelEditorLayer* self, std::string str);
void LevelEditorLayer_createObjectsFromSetup(LevelEditorLayer* self, std::string str) {
    HaxManager& hax = HaxManager::sharedState();
    CCLog("createObjectsFromSetup");
    if (!hax.getModuleEnabled(ModuleID::_16K_FIX)) return TRAM_LevelEditorLayer_createObjectsFromSetup(self, str);

    if (str.empty() || str.c_str() == " ")
        return;

    int s_globalOrderOfArrival = getGlobalOrderOfArrival();

    std::stringstream ss(
        std::string(str.c_str())
    );
    std::string split_buffer;

    if (!std::getline(ss, split_buffer, ';'))
        return; // no level settings string?

    setEditorSettingsObject(self, LevelSettingsObject::objectFromString(split_buffer));
    getEditorSettingsObject(self)->retain();

#if GAME_VERSION < GV_1_6
    while (std::getline(ss, split_buffer, ';'))
    {
        std::string objstr = CCString::createWithFormat("%s", split_buffer.c_str())->m_sString;
        GameObject* obj = GameObject::objectFromString(objstr);
        
        OrderingData s = OrderingData {s_globalOrderOfArrival++, obj->getZOrder()};
        obj->setUserData((void*)&s);
        obj->retain();

        self->addToSection(obj);
        getEditorBatchNode(self)->addChild(obj);

        if (getObjectType(obj) == 7 && getShouldSpawn(obj))
            getGridLayer(self)->addToEffects(obj);
    }
#else
    while (std::getline(ss, split_buffer, ';'))
    {
        std::string objstr = CCString::createWithFormat("%s", split_buffer.c_str())->m_sString;
        self->addObjectFromString(objstr);
    }
#endif
}


HitboxLayerEditor* HitboxLayerEditor::create(LevelEditorLayer* self) {
    auto ret = new HitboxLayerEditor;
    if (ret->init(self)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool HitboxLayerEditor::init(LevelEditorLayer* self) {
    if (!CCLayer::init()) return false;
    parent = self;
    return true;
}

#if GAME_VERSION < GV_1_7
CCRect getRectOnCamera(LevelEditorLayer* layer, CCRect otherRect) {
    return CCRect(
        (CCRect::CCRectGetMinX(otherRect)),
        (CCRect::CCRectGetMinY(otherRect)),
        (CCRect::CCRectGetMaxX(otherRect)),
        (CCRect::CCRectGetMaxY(otherRect))
    );
}
void drawRect(LevelEditorLayer* layer, CCRect rect) {
    auto cameraRect = getRectOnCamera(layer, rect);
    ccDrawRect(
        ccp(CCRect::CCRectGetMinX(cameraRect) + 0.75, CCRect::CCRectGetMinY(cameraRect) + 0.75), 
        ccp(
            CCRect::CCRectGetMaxX(cameraRect) - CCRect::CCRectGetMinX(cameraRect) - 0.75, 
            CCRect::CCRectGetMaxY(cameraRect) - CCRect::CCRectGetMinY(cameraRect) - 0.75
        )
    );
}
#else
CCRect getRectOnCamera(LevelEditorLayer* layer, CCRect otherRect) {
    auto camera = getEditorGameLayer(layer)->convertToNodeSpace(CCPoint(0,0));
    return CCRect(
        otherRect.getMinX(),
        otherRect.getMinY(),
        otherRect.size.width,
        otherRect.size.height
    );
}
void drawRect(LevelEditorLayer* layer, CCRect rect) {
    auto cameraRect = getRectOnCamera(layer, rect);
    ccDrawRect(
        ccp(cameraRect.getMinX() + 0.75, cameraRect.getMinY() + 0.75), 
        ccp(
            cameraRect.getMaxX() - 0.75, 
            cameraRect.getMaxY() - 0.75
        )
    );
}
#endif

#if GAME_VERSION >= GV_1_8
// thanks for this too because in a million years i wouldn't have known this was the solution
void drawRect(CCRect rect, CCPoint pivot, float degrees)
{
    auto angle = fmodf(degrees, 360.0f);
    if (angle < 0.0f)
        angle += 360.0f;

    CCPoint points[] = {
        ccp(rect.getMinX(), rect.getMinY()),
        ccp(rect.getMaxX(), rect.getMinY()),
        ccp(rect.getMaxX(), rect.getMaxY()),
        ccp(rect.getMinX(), rect.getMaxY()),
        ccp(rect.getMidX(), rect.getMaxY()) 
    };

    auto radians = -CC_DEGREES_TO_RADIANS(angle);
    auto c = cosf(radians);
    auto s = sinf(radians);

    for (auto& p : points)
    {
        auto dx = p.x - pivot.x;
        auto dy = p.y - pivot.y;
        p = ccp(pivot.x + dx * c - dy * s, pivot.y + dx * s + dy * c);
    }

    ccDrawPoly(points, 4, true);
}

#endif

// DANGER ZONE! DANGER ZONE! DANGER ZONE! DANGER ZONE! DANGER ZONE! DANGER ZONE! DANGER ZONE!
void HitboxLayerEditor::draw() {
    HaxManager& hax = HaxManager::sharedState();
    if (!hax.getModuleEnabled(ModuleID::SHOW_HITBOXES_EDITOR)) return;

    GLint originalSrcFunc, originalDestFunc;
    glGetIntegerv(GL_BLEND_SRC_RGB, &originalSrcFunc);
    glGetIntegerv(GL_BLEND_DST_RGB, &originalDestFunc);

    auto scale = getEditorGameLayer(parent)->getScale();

    if (scale < 0.6) {
        glLineWidth(1);
    } else if (scale < 0.8) {
        glLineWidth(2);
    } else {
        glLineWidth(3);
    }
    glBlendFunc(GL_ONE, GL_ZERO);
#if GAME_VERSION >= GV_1_7
    auto getObjectRect = (CCRect(*)(GameObject*))(DobbySymbolResolver(MAIN_LIBRARY, "_ZN10GameObject13getObjectRectEv"));
    auto getObjectRectFF = (CCRect(*)(GameObject*, float, float))(DobbySymbolResolver(MAIN_LIBRARY, "_ZN10GameObject13getObjectRectEff"));
    #define _getObjectRect(obj) getObjectRect(obj);
    #define _getObjectRectFF(obj, scaleX, scaleY) getObjectRectFF(obj, scaleX, scaleY);
#else
    #define _getObjectRect(obj) obj->getObjectRect();
    #define _getObjectRectFF(obj, scaleX, scaleY) obj->getObjectRect(scaleX, scaleY);
#endif

#if GAME_VERSION >= GV_1_8
    #define _getObjectRect(obj) hax.getModuleEnabled(ModuleID::_16K_FIX) ? parent->getObjectRect(obj, true) : getObjectRect(obj)
#endif
    auto winSize = CCDirector::sharedDirector()->getWinSize();
    auto bottomLeft = getEditorGameLayer(parent)->convertToNodeSpace(CCPoint(0,0));
    auto topRight = ccp(bottomLeft.x + winSize.width / scale, bottomLeft.y + winSize.height / scale);

    auto sections = getEditorSections(parent);

    int a1 = floorf(bottomLeft.x / 100);
    int a2 = floorf(topRight.x / 100);
    int a3 = sections->count() - 1;
    auto leftmostSection = std::max(0, a1);
    auto rightmostSection = std::min(a3, a2);
    for (int i = leftmostSection; i <= rightmostSection; i++) {
        auto section = static_cast<CCArray*>(sections->objectAtIndex(i));
        for (int j = 0; j < section->count(); j++) {
            auto object = static_cast<GameObject*>(section->objectAtIndex(j));
            auto rot = object->getRotation();
            // context: objects at 90°, 270° or their negative counterparts of rotation have broken hitboxes, this fixes that
#if GAME_VERSION >= GV_1_8
            auto angle = fmodf(rot, 360);
            if (angle < 0)
                angle += 360;

            if (angle == 90 || angle == 270)
                rot = 0;
#endif
            CCRect actualRect;
            // auto trect = getObjectRect(object);
            auto rect = _getObjectRect(object);
            CCLog("width: %.2f, height: %.2f", rect.size.width, rect.size.height);
            actualRect.size = rect.size;
#if GAME_VERSION < GV_1_8
            actualRect.origin = ccp(
                object->getPositionX() - actualRect.size.width * object->getAnchorPoint().x,
                object->getPositionY() - actualRect.size.height * object->getAnchorPoint().y
            );
#else
            actualRect.origin = rect.origin;
            auto pivot = convertToNodeSpace(getEditorGameLayer(parent)->convertToWorldSpace(object->getPosition()));
#endif
            // no touch triggered support yet
#if GAME_VERSION < GV_1_7
            if (CCRect::CCRectGetMaxY(actualRect) < bottomLeft.y) continue;
            if (CCRect::CCRectGetMinY(actualRect) > topRight.y) continue;
#else
            auto objID = getObjectKey(object);
            if (objID == 29 || objID == 30 || objID == 104 || objID == 105 || objID == 221) continue;
            if (rect.getMaxY() < bottomLeft.y) continue;
            if (rect.getMinY() > topRight.y) continue;
#endif
            switch (getObjectType(object)) {
                case 0:
                    ccDrawColor4B(0, 0, 255, 255);
                    drawRect(parent, actualRect);
                    break;
                case 2:
#if GAME_VERSION >= GV_1_8
                    if (hax.getModuleEnabled(ModuleID::_16K_FIX))
                    {
                        switch (getObjectKey(object))
                        {
                            case 8: // normal spike
                            case 216:
                            case 144:
                            case 177:
                                actualRect.size = CCSizeMake(6, 12);
                                break;
                            case 39: // flat spike
                            case 217:
                            case 205:
                            case 178:
                                actualRect.size = CCSizeMake(6, 5.6);
                                break;
                            case 103: // small spike
                            case 218:
                            case 145:
                            case 179:
                                actualRect.size = CCSizeMake(4, 7.6);
                                break;
                            case 392: // tiny spike
                            case 458:
                            case 459:
                                actualRect.size = CCSizeMake(2.6, 4.8);
                                break;
                            case 9: // spiky ground spike
                                actualRect.size = CCSizeMake(9, 10.8);
                                break;
                            case 61: // wavy ground spike
                            case 243:
                            case 446: // arc ground spike
                                actualRect.size = CCSizeMake(9, 7.2);
                                break;
                            case 244: // wavy ground spike (left corner, it has a slightly different hitbox for some reason)
                                actualRect.size = CCSizeMake(9, 6.8);
                                break;
                            case 135: // bushy ground spike
                                actualRect.size = CCSizeMake(13.8, 20);
                                break;
                            case 365: // spiky ground spike without the fade
                                actualRect.size = CCSizeMake(9, 6);
                                break;
                            case 368: // wavy ground spike without the fade
                            case 422: // unlisted spiky ground spike (corner)
                                actualRect.size = CCSizeMake(9, 4);
                                break;
                            case 447: // arc ground spike corner
                                actualRect.size = CCSizeMake(7.5, 7.2);
                                break;
                            case 421: // unlisted spiky ground spike
                                actualRect.size = CCSizeMake(9, 5.2);
                                break;
                        }

                        actualRect.origin = ccp(
                            rect.origin.x + (rect.size.width  - actualRect.size.width) * .5f,
                            rect.origin.y + (rect.size.height - actualRect.size.height) * .5f
                        );
                    }
#endif

                    ccDrawColor4B(255, 0, 0, 255);
                #if GAME_VERSION >= GV_1_4
                    if (getRadius(object) > 0) {
                        ccDrawCircle(
                            object->getPosition(),
                            getRadius(object),
                            0, 24, false
                        );
                        break;
                    } else
                #endif
#if GAME_VERSION < GV_1_8
                        drawRect(parent, actualRect);
#else
                        drawRect(actualRect, pivot, rot);
#endif
                    break;
                case GameObjectType::ReverseGravityPortal:
                case GameObjectType::NormalGravityPortal:
                case GameObjectType::IconPortal:
                case GameObjectType::ShipPortal:
                // 1.02 only
                case GameObjectType::MirrorPortal:
                case GameObjectType::UnmirrorPortal:
                // 1.11 only
            #if GAME_VERSION >= GV_1_1
                case GameObjectType::BallPortal:
            #endif
            #if GAME_VERSION >= GV_1_4
                case GameObjectType::NormalSizePortal:
                case GameObjectType::MiniSizePortal:
            #endif
            #if GAME_VERSION >= GV_1_5
                case GameObjectType::BirdPortal:
            #endif
            #if GAME_VERSION >= GV_1_7
                case GameObjectType::SpeedPortal:
            #endif
            #if GAME_VERSION >= GV_1_8
                case GameObjectType::DualPortal:
                case GameObjectType::UndualPortal:
            #endif
#if GAME_VERSION >= GV_1_8
                    if (hax.getModuleEnabled(ModuleID::_16K_FIX))
                    {
                        actualRect.size = CCSizeMake(33, 85);

                        switch (getObjectKey(object))
                        {
                            case 200: // 0.5x speed portal
                                actualRect.size = CCSizeMake(35, 44);
                                actualRect.origin.x += 3;
                                break;
                            case 201: // 1.0x speed portal
                                actualRect.size = CCSizeMake(33, 56);
                                actualRect.origin.x += 3;
                                break;
                            case 202: // 2.0x speed portal
                                actualRect.size = CCSizeMake(51, 56);
                                actualRect.origin.x += 3;
                                break;
                            case 203: // 3.0x speed portal
                                actualRect.size = CCSizeMake(65, 56);
                                actualRect.origin.x += 3;
                                break;
                            case 10: // gravity portals
                            case 11:
                                actualRect.size = CCSizeMake(22, 78);
                                actualRect.origin.x += 3;
                                break;
                        }
                        /* actualRect.origin = ccp(
                            rect.origin.x + (rect.size.width  - actualRect.size.width) * .5f,
                            rect.origin.y + (rect.size.height - actualRect.size.height) * .5f
                        ); */ 
                        actualRect.origin.x -= 3;
                        ccDrawColor4B(0, 255, 0, 255);
                        drawRect(actualRect, pivot, rot);
                    }
                    break;
#endif
            case GameObjectType::YellowPad:
            #if GAME_VERSION >= GV_1_3
            case GameObjectType::BluePad:
            #endif
            #if GAME_VERSION >= GV_1_5
            case GameObjectType::PinkPad:
            #endif
#if GAME_VERSION >= GV_1_8
            if (hax.getModuleEnabled(ModuleID::_16K_FIX))
            {
                actualRect.size.height = 4;
                actualRect.origin.y += 4;
            }
                ccDrawColor4B(0, 255, 0, 255);
                drawRect(actualRect, pivot, rot);
                break;
#endif
            case GameObjectType::YellowOrb:
            #if GAME_VERSION >= GV_1_3
                case GameObjectType::BlueOrb:
            #endif
            #if GAME_VERSION >= GV_1_5
                case GameObjectType::PinkOrb:
            #endif
            #if GAME_VERSION >= GV_1_6
                case GameObjectType::BreakableBlock:
                case GameObjectType::SecretCoin:
            #endif
                    ccDrawColor4B(0, 255, 0, 255);
#if GAME_VERSION < GV_1_8
                    drawRect(parent, actualRect);
#else
                    drawRect(actualRect, pivot, rot);
#endif
                    break;
            #if GAME_VERSION >= GV_1_8
                case GameObjectType::Slope:
                {
                    auto content = object->getContentSize();
                    auto rot = object->getRotation();
                    auto w = rect.size.width;
                    auto h = rect.size.height;

                    auto angle = fmodf(fabsf(rot), 180.f);
                    if (fabsf(angle - 90.f) < .01f)
                        std::swap(w, h);

                    CCPoint centered[] = {
                        ccp(-w * 0.5f, -h * 0.5f),
                        ccp( w * 0.5f, -h * 0.5f),
                        ccp( w * 0.5f,  h * 0.5f),
                    };

                    CCPoint points[3];
                    for (auto i = 0 ; i < 3 ; i++)
                    {
                        auto p = centered[i];

                        if (object->isFlipX()) p.x = -p.x;
                        if (object->isFlipY()) p.y = -p.y;

                        auto local = ccp(
                            content.width * 0.5f + p.x,
                            content.height * 0.5f + p.y
                        );

                        points[i] = this->convertToNodeSpace(object->convertToWorldSpace(local));
                    }

                    ccDrawColor4B(0, 0, 255, 255);
                    ccDrawPoly(points, 3, true);
                    break;
                }
            #endif
            }
#if GAME_VERSION == GV_1_8
            if (hax.getModuleEnabled(ModuleID::_16K_FIX))
            {
                object->setScaleModX(actualRect.size.width / 30);
                object->setScaleModY(actualRect.size.height / 30);
            }
#endif
        }
    }

#if GAME_VERSION >= GV_1_8
    auto player = MEMBER_BY_OFFSET(PlayerObject*, parent, 0x190);
    if (player) {
        auto playerRect = CCRect(player->getPositionX() - 15, player->getPositionY() - 15, 30, 30);
        auto playerRect2 = _getObjectRectFF(player, .3, .3);
        // CCLog("%f %f %f %f", playerRect.getMinX(), playerRect.getMinY(), playerRect.getMaxX(), playerRect.getMaxY());
        ccDrawColor4B(255, 0, 0, 255);
        drawRect(parent, playerRect);
        ccDrawColor4B(0, 0, 255, 255);
        drawRect(parent, playerRect2);
    }

    player = MEMBER_BY_OFFSET(PlayerObject*, parent, 0x194);
    if (player) {
        auto playerRect = CCRect(player->getPositionX() - 15, player->getPositionY() - 15, 30, 30);
        auto playerRect2 = _getObjectRectFF(player, .3, .3);
        // CCLog("%f %f %f %f", playerRect.getMinX(), playerRect.getMinY(), playerRect.getMaxX(), playerRect.getMaxY());
        ccDrawColor4B(255, 0, 0, 255);
        drawRect(parent, playerRect);
        ccDrawColor4B(0, 0, 255, 255);
        drawRect(parent, playerRect2);
    }
#endif
    glLineWidth(1);
    glBlendFunc(originalSrcFunc, originalDestFunc);
}

void LevelEditorLayer_om() {
    Omni::hook("_ZN16LevelEditorLayer4initEP11GJGameLevel",
        reinterpret_cast<void*>(LevelEditorLayer_init),
        reinterpret_cast<void**>(&TRAM_LevelEditorLayer_init));
    Omni::hook("_ZN16LevelEditorLayer22createObjectsFromSetupESs",
        reinterpret_cast<void*>(LevelEditorLayer_createObjectsFromSetup),
        reinterpret_cast<void**>(&TRAM_LevelEditorLayer_createObjectsFromSetup));
/*
#if GAME_VERSION > GV_1_7
    Omni::hook("_ZN16LevelEditorLayer6updateEf",
        reinterpret_cast<void*>(LevelEditorLayer_update_H),
        reinterpret_cast<void**>(&t_LevelEditorLayer_update));
#endif
*/
}