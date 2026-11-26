#include "fmod/fmod.h"
#include "fmod/fmod.hpp"
#include "fmod/fmod_android.h"
#include "platform/android/jni/JniHelper.h"
#include "robtop/AppDelegate.hpp"
#include "hook.hpp"

void (*stopBackgroundMusicJNI_tram)(void*, void*, void*, bool);
void stopBackgroundMusicJNI_H(void* env, void* clazz, void* methodID, bool idk)
{
    auto& hax = HaxManager::sharedState();

    if (hax.bgmChannel)
    {
        hax.bgmChannel->stop();
        hax.bgmChannel = nullptr;
    }
    if (idk && hax.bgmSound)
    {
        hax.bgmSound->release();
        hax.bgmSound = nullptr;
    }
}

void (*rewindBackgroundMusicJNI_tram)(void*, void*, void*, bool);
void rewindBackgroundMusicJNI_H(void* env, void* clazz, void* methodID, bool idk)
{
    auto& hax = HaxManager::sharedState();

    if (hax.bgmChannel) hax.bgmChannel->setPosition(0, FMOD_TIMEUNIT_MS);
}

void (*pauseBackgroundMusicJNI_tram)(JNIEnv* env, jclass clazz);
void pauseBackgroundMusicJNI_H(JNIEnv* env, jclass clazz)
{
    auto& hax = HaxManager::sharedState();

    if (hax.bgmChannel) hax.bgmChannel->setPaused(true);
    hax.fmodSystem->update();
}

void (*resumeBackgroundMusicJNI_tram)(JNIEnv* env, jclass clazz);
void resumeBackgroundMusicJNI_H(JNIEnv* env, jclass clazz)
{
    auto& hax = HaxManager::sharedState();

    if (hax.bgmChannel) hax.bgmChannel->setPaused(false);
    hax.fmodSystem->update();
}

void (*playBackgroundMusicJNI_tram)(const char *path, bool isLoop);
void playBackgroundMusicJNI_H(const char *path, bool isLoop)
{
    auto& hax = HaxManager::sharedState();

    if (hax.bgmChannel)
    {
        hax.bgmChannel->stop();
        hax.bgmChannel = nullptr;
    }

    std::string fullPath;
    if (path[0] != '/') fullPath = "file:///android_asset/" + std::string(path);
    else fullPath = std::string(path);
        
    auto mode = isLoop ? FMOD_LOOP_NORMAL : FMOD_LOOP_OFF;
    if (hax.fmodSystem)
    {
        hax.fmodSystem->createStream(fullPath.c_str(), mode, 0, &hax.bgmSound);
        hax.fmodSystem->playSound(hax.bgmSound, hax.bgmGroup, false, &hax.bgmChannel);
        hax.fmodSystem->update();
    }
}

int (*isBackgroundMusicPlayingJNI_tram)();
int isBackgroundMusicPlayingJNI_H()
{
    auto& hax = HaxManager::sharedState();

    if (hax.bgmChannel)
    {
        auto playing = false;
        if (hax.bgmChannel->isPlaying(&playing) == FMOD_OK) return playing ? 1 : 0;
    }
    return 0;
}

void (*setBackgroundMusicTimeJNI_tram)(float time);
void setBackgroundMusicTimeJNI_H(float time)
{
    auto& hax = HaxManager::sharedState();

    auto ms = (unsigned int)(time * 1000.0f);
    hax.bgmChannel->setPosition(ms, FMOD_TIMEUNIT_MS);
}

void (*setBackgroundMusicVolumeJNI_tram)(float);
void setBackgroundMusicVolumeJNI_H(float volume)
{
    auto& hax = HaxManager::sharedState();

    if (volume < 0.0f) volume = 0.0f;
    hax.bgmChannel->setVolume(volume);
}

void (*playEffectJNI_tram)(const char*, bool);
void playEffectJNI_H(const char* path, bool bLoop)
{
    auto& hax = HaxManager::sharedState();
    if (!hax.fmodSystem || !path) return;

    auto fullPath = (path[0] == '/') ? path : "file:///android_asset/" + std::string(path);
    FMOD::Sound* targetSound = nullptr;

    auto it = hax.sfxCache.find(fullPath);
    if (it != hax.sfxCache.end()) targetSound = it->second;
    else 
    {
        auto mode = (bLoop ? FMOD_LOOP_NORMAL : FMOD_LOOP_OFF) | FMOD_DEFAULT;
        if (hax.fmodSystem->createSound(fullPath.c_str(), mode, 0, &targetSound) == FMOD_OK) hax.sfxCache[fullPath] = targetSound;
    }

    if (targetSound)
    {
        FMOD::Channel* channel = nullptr;
        hax.fmodSystem->playSound(targetSound, hax.sfxGroup, false, &channel);
    }
}

void (*stopEffectJNI_tram)(unsigned int);
void stopEffectJNI_H(unsigned int)
{
    auto& hax = HaxManager::sharedState();

    if (hax.sfxChannel)
    {
        hax.sfxChannel->stop();
        hax.sfxChannel = nullptr;
    }
}

void (*CCDirector_drawScene)(CCDirector* director);
void CCDirector_drawScene_H(CCDirector* director)
{
    auto& hax = HaxManager::sharedState();

    CCDirector_drawScene(director);
    if (hax.fmodSystem) hax.fmodSystem->update();
}

int (*AppDelegate_applicationDidFinishLaunching)(AppDelegate* self);
int AppDelegate_applicationDidFinishLaunching_H(AppDelegate* self)
{
    auto& hax = HaxManager::sharedState();
    auto ret = AppDelegate_applicationDidFinishLaunching(self);
    
    auto jvm = cocos2d::JniHelper::getJavaVM();
    hax.jvm = jvm; 
    JNIEnv* env = nullptr;

    if (jvm->GetEnv((void**)&env, JNI_VERSION_1_4) == JNI_EDETACHED)
        if (jvm->AttachCurrentThread(&env, nullptr) != 0) return ret;

    auto activityThread = env->FindClass("android/app/ActivityThread");
    auto currentActivityThread = env->GetStaticMethodID(activityThread, "currentActivityThread", "()Landroid/app/ActivityThread;");
    auto activityThreadObj = env->CallStaticObjectMethod(activityThread, currentActivityThread);
    auto getApplication = env->GetMethodID(activityThread, "getApplication", "()Landroid/app/Application;");
    auto activityContext = env->CallObjectMethod(activityThreadObj, getApplication);

    if (activityContext)
    {
        FMOD_Android_JNI_Init(jvm, activityContext);
        
        FMOD::System_Create(&hax.fmodSystem);
        hax.fmodSystem->init(32, FMOD_INIT_NORMAL, nullptr);

        hax.fmodSystem->createChannelGroup("SFX", &hax.sfxGroup);
        hax.fmodSystem->createChannelGroup("BGM", &hax.bgmGroup);
        
        env->DeleteLocalRef(activityContext);
    }
    
    env->DeleteLocalRef(activityThreadObj);
    env->DeleteLocalRef(activityThread);
    return ret;
}

#define HOOK(symbol, hook_func, tram) \
Omni::hook(symbol, \
        reinterpret_cast<void*>(hook_func), \
        reinterpret_cast<void**>(&tram))

void SimpleAudioEngine_om()
{
    HOOK("_ZN11AppDelegate29applicationDidFinishLaunchingEv", AppDelegate_applicationDidFinishLaunching_H, AppDelegate_applicationDidFinishLaunching);
    HOOK("_ZN7cocos2d10CCDirector9drawSceneEv", CCDirector_drawScene_H, CCDirector_drawScene);
    HOOK("resumeBackgroundMusicJNI", resumeBackgroundMusicJNI_H, resumeBackgroundMusicJNI_tram);
    HOOK("pauseBackgroundMusicJNI", pauseBackgroundMusicJNI_H, pauseBackgroundMusicJNI_tram);
    HOOK("stopBackgroundMusicJNI", stopBackgroundMusicJNI_H, stopBackgroundMusicJNI_tram);
    HOOK("playBackgroundMusicJNI", playBackgroundMusicJNI_H, playBackgroundMusicJNI_tram);
    HOOK("isBackgroundMusicPlayingJNI", isBackgroundMusicPlayingJNI_H, isBackgroundMusicPlayingJNI_tram);
    HOOK("setBackgroundMusicTimeJNI", setBackgroundMusicTimeJNI_H, setBackgroundMusicTimeJNI_tram);
    HOOK("setBackgroundMusicVolumeJNI", setBackgroundMusicVolumeJNI_H, setBackgroundMusicVolumeJNI_tram);
    HOOK("playEffectJNI", playEffectJNI_H, playEffectJNI_tram);
    HOOK("stopEffectJNI", stopEffectJNI_H, stopEffectJNI_tram);
    HOOK("rewindBackgroundMusicJNI", rewindBackgroundMusicJNI_H, rewindBackgroundMusicJNI_tram);
}