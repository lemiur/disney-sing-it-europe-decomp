// fmod_event.hpp -- FMOD Ex's event classes, in the order of their virtual tables.
#ifndef FMOD_EVENT_HPP
#define FMOD_EVENT_HPP

#include "fmod.hpp"

struct FMOD_EVENT;
struct FMOD_EVENT_CALLBACKTYPE;
struct FMOD_EVENT_INFO;
struct FMOD_EVENT_LOADINFO;
enum FMOD_EVENT_PITCHUNITS
{
    FMOD_EVENT_PITCHUNITS_FIRST // our name
};
enum FMOD_EVENT_RESOURCE
{
    FMOD_EVENT_RESOURCE_FIRST // our name
};
struct FMOD_EVENT_SYSTEMINFO;

namespace FMOD
{
class Event;
class EventCategory;
class EventGroup;
class EventParameter;
class EventProject;
class EventReverb;
class EventSystem;
class MusicPrompt;
class MusicSystem;
class ChannelGroup;
class System;

class Event
{
public:
    FMOD_RESULT get3DAttributes(FMOD_VECTOR*, FMOD_VECTOR*, FMOD_VECTOR*);
    FMOD_RESULT get3DOcclusion(float*, float*);
    FMOD_RESULT getCategory(EventCategory**);
    FMOD_RESULT getChannelGroup(ChannelGroup**);
    FMOD_RESULT getInfo(int*, char**, FMOD_EVENT_INFO*);
    FMOD_RESULT getMute(bool*);
    FMOD_RESULT getNumParameters(int*);
    FMOD_RESULT getNumProperties(int*);
    FMOD_RESULT getParameter(char const*, EventParameter**);
    FMOD_RESULT getParameterByIndex(int, EventParameter**);
    FMOD_RESULT getParentGroup(EventGroup**);
    FMOD_RESULT getPaused(bool*);
    FMOD_RESULT getPitch(float*, FMOD_EVENT_PITCHUNITS);
    FMOD_RESULT getProperty(char const*, void*, bool);
    FMOD_RESULT getPropertyByIndex(int, void*, bool);
    FMOD_RESULT getReverbProperties(FMOD_REVERB_CHANNELPROPERTIES*);
    FMOD_RESULT getState(unsigned int*);
    FMOD_RESULT getUserData(void**);
    FMOD_RESULT getVolume(float*);
    FMOD_RESULT set3DAttributes(FMOD_VECTOR const*, FMOD_VECTOR const*, FMOD_VECTOR const*);
    FMOD_RESULT set3DOcclusion(float, float);
    FMOD_RESULT setCallback(FMOD_RESULT (*)(FMOD_EVENT*, FMOD_EVENT_CALLBACKTYPE, void*, void*, void*), void*);
    FMOD_RESULT setMute(bool);
    FMOD_RESULT setPaused(bool);
    FMOD_RESULT setPitch(float, FMOD_EVENT_PITCHUNITS);
    FMOD_RESULT setProperty(char const*, void*, bool);
    FMOD_RESULT setPropertyByIndex(int, void*, bool);
    FMOD_RESULT setReverbProperties(FMOD_REVERB_CHANNELPROPERTIES const*);
    FMOD_RESULT setUserData(void*);
    FMOD_RESULT setVolume(float);
    FMOD_RESULT start();
    FMOD_RESULT stop(bool);
};

class EventCategory
{
public:
    virtual FMOD_RESULT getInfo(int*, char**) = 0;
    virtual FMOD_RESULT getCategory(char const*, EventCategory**) = 0;
    virtual FMOD_RESULT getCategoryByIndex(int, EventCategory**) = 0;
    virtual FMOD_RESULT getNumCategories(int*) = 0;
    virtual FMOD_RESULT getEventByIndex(int, unsigned int, Event**) = 0;
    virtual FMOD_RESULT getNumEvents(int*) = 0;
    virtual FMOD_RESULT stopAllEvents() = 0;
    virtual FMOD_RESULT setVolume(float) = 0;
    virtual FMOD_RESULT getVolume(float*) = 0;
    virtual FMOD_RESULT setPitch(float, FMOD_EVENT_PITCHUNITS) = 0;
    virtual FMOD_RESULT getPitch(float*, FMOD_EVENT_PITCHUNITS) = 0;
    virtual FMOD_RESULT setPaused(bool) = 0;
    virtual FMOD_RESULT getPaused(bool*) = 0;
    virtual FMOD_RESULT setMute(bool) = 0;
    virtual FMOD_RESULT getMute(bool*) = 0;
    virtual FMOD_RESULT getChannelGroup(ChannelGroup**) = 0;
    virtual FMOD_RESULT setUserData(void*) = 0;
    virtual FMOD_RESULT getUserData(void**) = 0;
    virtual ~EventCategory()
    {
    }
};

class EventGroup
{
public:
    virtual FMOD_RESULT getInfo(int*, char**) = 0;
    virtual FMOD_RESULT loadEventData(FMOD_EVENT_RESOURCE, unsigned int) = 0;
    virtual FMOD_RESULT freeEventData(Event*, bool) = 0;
    virtual FMOD_RESULT getGroup(char const*, bool, EventGroup**) = 0;
    virtual FMOD_RESULT getGroupByIndex(int, bool, EventGroup**) = 0;
    virtual FMOD_RESULT getParentGroup(EventGroup**) = 0;
    virtual FMOD_RESULT getParentProject(EventProject**) = 0;
    virtual FMOD_RESULT getNumGroups(int*) = 0;
    virtual FMOD_RESULT getEvent(char const*, unsigned int, Event**) = 0;
    virtual FMOD_RESULT getEventByIndex(int, unsigned int, Event**) = 0;
    virtual FMOD_RESULT getNumEvents(int*) = 0;
    virtual FMOD_RESULT getProperty(char const*, void*) = 0;
    virtual FMOD_RESULT getPropertyByIndex(int, void*) = 0;
    virtual FMOD_RESULT getNumProperties(int*) = 0;
    virtual FMOD_RESULT getState(unsigned int*) = 0;
    virtual FMOD_RESULT setUserData(void*) = 0;
    virtual FMOD_RESULT getUserData(void**) = 0;
    virtual ~EventGroup()
    {
    }
};

class EventParameter
{
public:
    FMOD_RESULT getInfo(int*, char**);
    FMOD_RESULT getRange(float*, float*);
    FMOD_RESULT getSeekSpeed(float*);
    FMOD_RESULT getUserData(void**);
    FMOD_RESULT getValue(float*);
    FMOD_RESULT getVelocity(float*);
    FMOD_RESULT keyOff();
    FMOD_RESULT setSeekSpeed(float);
    FMOD_RESULT setUserData(void*);
    FMOD_RESULT setValue(float);
    FMOD_RESULT setVelocity(float);
};

class EventProject
{
public:
    virtual FMOD_RESULT release() = 0;
    virtual FMOD_RESULT getInfo(int*, char**) = 0;
    virtual FMOD_RESULT getGroup(char const*, bool, EventGroup**) = 0;
    virtual FMOD_RESULT getGroupByIndex(int, bool, EventGroup**) = 0;
    virtual FMOD_RESULT getNumGroups(int*) = 0;
    virtual FMOD_RESULT getEvent(char const*, unsigned int, Event**) = 0;
    virtual FMOD_RESULT getEventByProjectID(unsigned int, unsigned int, Event**) = 0;
    virtual FMOD_RESULT getNumEvents(int*) = 0;
    virtual FMOD_RESULT setUserData(void*) = 0;
    virtual FMOD_RESULT getUserData(void**) = 0;
    virtual ~EventProject()
    {
    }
};

class EventReverb
{
public:
    virtual FMOD_RESULT release() = 0;
    virtual FMOD_RESULT set3DAttributes(FMOD_VECTOR const*, float, float) = 0;
    virtual FMOD_RESULT get3DAttributes(FMOD_VECTOR*, float*, float*) = 0;
    virtual FMOD_RESULT setProperties(FMOD_REVERB_PROPERTIES const*) = 0;
    virtual FMOD_RESULT getProperties(FMOD_REVERB_PROPERTIES*) = 0;
    virtual FMOD_RESULT setActive(bool) = 0;
    virtual FMOD_RESULT getActive(bool*) = 0;
    virtual FMOD_RESULT setUserData(void*) = 0;
    virtual FMOD_RESULT getUserData(void**) = 0;
    virtual ~EventReverb()
    {
    }
};

class EventSystem
{
public:
    virtual FMOD_RESULT init(int, unsigned int, void*, unsigned int) = 0;
    virtual FMOD_RESULT release() = 0;
    virtual FMOD_RESULT update() = 0;
    virtual FMOD_RESULT setMediaPath(char const*) = 0;
    virtual FMOD_RESULT setPluginPath(char const*) = 0;
    virtual FMOD_RESULT getVersion(unsigned int*) = 0;
    virtual FMOD_RESULT getInfo(FMOD_EVENT_SYSTEMINFO*) = 0;
    virtual FMOD_RESULT getSystemObject(System**) = 0;
    virtual FMOD_RESULT getMusicSystem(MusicSystem**) = 0;
    virtual FMOD_RESULT load(char const*, FMOD_EVENT_LOADINFO*, EventProject**) = 0;
    virtual FMOD_RESULT unload() = 0;
    virtual FMOD_RESULT getProject(char const*, EventProject**) = 0;
    virtual FMOD_RESULT getProjectByIndex(int, EventProject**) = 0;
    virtual FMOD_RESULT getNumProjects(int*) = 0;
    virtual FMOD_RESULT getCategory(char const*, EventCategory**) = 0;
    virtual FMOD_RESULT getCategoryByIndex(int, EventCategory**) = 0;
    virtual FMOD_RESULT getNumCategories(int*) = 0;
    virtual FMOD_RESULT getGroup(char const*, bool, EventGroup**) = 0;
    virtual FMOD_RESULT getEvent(char const*, unsigned int, Event**) = 0;
    virtual FMOD_RESULT getEventBySystemID(unsigned int, unsigned int, Event**) = 0;
    virtual FMOD_RESULT getNumEvents(int*) = 0;
    virtual FMOD_RESULT setReverbProperties(FMOD_REVERB_PROPERTIES const*) = 0;
    virtual FMOD_RESULT getReverbProperties(FMOD_REVERB_PROPERTIES*) = 0;
    virtual FMOD_RESULT getReverbPreset(char const*, FMOD_REVERB_PROPERTIES*, int*) = 0;
    virtual FMOD_RESULT getReverbPresetByIndex(int, FMOD_REVERB_PROPERTIES*, char**) = 0;
    virtual FMOD_RESULT getNumReverbPresets(int*) = 0;
    virtual FMOD_RESULT createReverb(EventReverb**) = 0;
    virtual FMOD_RESULT setReverbAmbientProperties(FMOD_REVERB_PROPERTIES*) = 0;
    virtual FMOD_RESULT getReverbAmbientProperties(FMOD_REVERB_PROPERTIES*) = 0;
    virtual FMOD_RESULT set3DNumListeners(int) = 0;
    virtual FMOD_RESULT get3DNumListeners(int*) = 0;
    virtual FMOD_RESULT set3DListenerAttributes(int, FMOD_VECTOR const*, FMOD_VECTOR const*, FMOD_VECTOR const*, FMOD_VECTOR const*) = 0;
    virtual FMOD_RESULT get3DListenerAttributes(int, FMOD_VECTOR*, FMOD_VECTOR*, FMOD_VECTOR*, FMOD_VECTOR*) = 0;
    virtual FMOD_RESULT setUserData(void*) = 0;
    virtual FMOD_RESULT getUserData(void**) = 0;
    virtual FMOD_RESULT registerMemoryFSB(char const*, void*, unsigned int, bool) = 0;
    virtual FMOD_RESULT unregisterMemoryFSB(char const*) = 0;
    virtual ~EventSystem()
    {
    }
};

class MusicPrompt
{
public:
    virtual FMOD_RESULT release() = 0;
    virtual FMOD_RESULT begin() = 0;
    virtual FMOD_RESULT end() = 0;
    virtual FMOD_RESULT isActive(bool *active) = 0;
    virtual ~MusicPrompt()
    {
    }
};

class MusicSystem
{
public:
    virtual FMOD_RESULT reset() = 0;
    virtual FMOD_RESULT setVolume(float) = 0;
    virtual FMOD_RESULT getVolume(float*) = 0;
    virtual FMOD_RESULT setPaused(bool) = 0;
    virtual FMOD_RESULT getPaused(bool*) = 0;
    virtual FMOD_RESULT setMute(bool) = 0;
    virtual FMOD_RESULT getMute(bool*) = 0;
    virtual FMOD_RESULT promptCue(unsigned int) = 0;
    virtual FMOD_RESULT prepareCue(unsigned int, MusicPrompt**) = 0;
    virtual FMOD_RESULT getParameter(unsigned int, float*) = 0;
    virtual FMOD_RESULT setParameter(unsigned int, float) = 0;
    virtual ~MusicSystem()
    {
    }
};

FMOD_RESULT EventSystem_CreateInternal(EventSystem**, System*);
}

#endif
