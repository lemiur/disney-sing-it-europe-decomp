// fmod_eventgroupi.h -- The object behind an EventGroup handle.
#ifndef FMOD_EVENTGROUPI_H
#define FMOD_EVENTGROUPI_H

#include "fmod_event.hpp"
#include "fmod_linkedlist.h"

namespace FMOD
{
class EventProjectI;
class UserProperty;

// 0x5c bytes each (EventGroupI::load)
class EventGroupI : public EventGroup, public LinkedListNode // the node stands at +0x04
{
public:
    virtual FMOD_RESULT getInfo(int*, char**);
    virtual FMOD_RESULT loadEventData(FMOD_EVENT_RESOURCE, unsigned int);
    virtual FMOD_RESULT freeEventData(Event*, bool);
    virtual FMOD_RESULT getGroup(char const*, bool, EventGroup**);
    virtual FMOD_RESULT getGroupByIndex(int, bool, EventGroup**);
    virtual FMOD_RESULT getParentGroup(EventGroup**);
    virtual FMOD_RESULT getParentProject(EventProject**);
    virtual FMOD_RESULT getNumGroups(int*);
    virtual FMOD_RESULT getEvent(char const*, unsigned int, Event**);
    virtual FMOD_RESULT getEventByIndex(int, unsigned int, Event**);
    virtual FMOD_RESULT getNumEvents(int*);
    virtual FMOD_RESULT getProperty(char const*, void*);
    virtual FMOD_RESULT getPropertyByIndex(int, void*);
    virtual FMOD_RESULT getNumProperties(int*);
    virtual FMOD_RESULT getState(unsigned int*);
    virtual FMOD_RESULT setUserData(void*);
    virtual FMOD_RESULT getUserData(void**);
    virtual ~EventGroupI();

    // our names
    char *mName; // getInfo; +0x10
    int mIndex; // getInfo; +0x14
    unsigned int mFlags; // +0x18
    short mNumPlaying; // EventI::stopInternal counts it down; +0x1c
    short mLoadCount; // adjustLoadCount; +0x1e
    FMOD_RESULT mLoadResult; // getState reports an error if it is not 0; +0x20
    EventGroupI *mGroupHead; // getGroupByIndex; +0x24
    EventGroupI *mParentGroup; // +0x28
    EventProjectI *mParentProject; // +0x2c
    LinkedListNode mEventHead; // +0x30
    LinkedListNode mPropertyHead; // +0x3c
    char mUnknown48[0x4c - 0x48];
    void *mUserData; // +0x4c
    char mUnknown50[0x5c - 0x50];
};
}

#endif
