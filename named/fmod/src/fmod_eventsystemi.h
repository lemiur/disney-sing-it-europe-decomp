// fmod_eventsystemi.h -- The object behind an EventSystem handle.
#ifndef FMOD_EVENTSYSTEMI_H
#define FMOD_EVENTSYSTEMI_H

#include "fmod_event.hpp"
#include "fmod_linkedlist.h"

namespace FMOD
{
class EventCategoryI;
class EventI;
class EventGroupI;
class EventProjectI;
class File;
class MusicSystemI;
class SoundBank;
class SoundDef;
struct SoundDefDef;

// 0xe0 bytes (EventSystem_Create asks for them)
class EventSystemI : public EventSystem, public LinkedListNode // the node stands at +0x04
{
public:
    virtual FMOD_RESULT init(int, unsigned int, void*, unsigned int);
    virtual FMOD_RESULT release();
    virtual FMOD_RESULT update();
    virtual FMOD_RESULT setMediaPath(char const*);
    virtual FMOD_RESULT setPluginPath(char const*);
    virtual FMOD_RESULT getVersion(unsigned int*);
    virtual FMOD_RESULT getInfo(FMOD_EVENT_SYSTEMINFO*);
    virtual FMOD_RESULT getSystemObject(System**);
    virtual FMOD_RESULT getMusicSystem(MusicSystem**);
    virtual FMOD_RESULT load(char const*, FMOD_EVENT_LOADINFO*, EventProject**);
    virtual FMOD_RESULT unload();
    virtual FMOD_RESULT getProject(char const*, EventProject**);
    virtual FMOD_RESULT getProjectByIndex(int, EventProject**);
    virtual FMOD_RESULT getNumProjects(int*);
    virtual FMOD_RESULT getCategory(char const*, EventCategory**);
    virtual FMOD_RESULT getCategoryByIndex(int, EventCategory**);
    virtual FMOD_RESULT getNumCategories(int*);
    virtual FMOD_RESULT getGroup(char const*, bool, EventGroup**);
    virtual FMOD_RESULT getEvent(char const*, unsigned int, Event**);
    virtual FMOD_RESULT getEventBySystemID(unsigned int, unsigned int, Event**);
    virtual FMOD_RESULT getNumEvents(int*);
    virtual FMOD_RESULT setReverbProperties(FMOD_REVERB_PROPERTIES const*);
    virtual FMOD_RESULT getReverbProperties(FMOD_REVERB_PROPERTIES*);
    virtual FMOD_RESULT getReverbPreset(char const*, FMOD_REVERB_PROPERTIES*, int*);
    virtual FMOD_RESULT getReverbPresetByIndex(int, FMOD_REVERB_PROPERTIES*, char**);
    virtual FMOD_RESULT getNumReverbPresets(int*);
    virtual FMOD_RESULT createReverb(EventReverb**);
    virtual FMOD_RESULT setReverbAmbientProperties(FMOD_REVERB_PROPERTIES*);
    virtual FMOD_RESULT getReverbAmbientProperties(FMOD_REVERB_PROPERTIES*);
    virtual FMOD_RESULT set3DNumListeners(int);
    virtual FMOD_RESULT get3DNumListeners(int*);
    virtual FMOD_RESULT set3DListenerAttributes(int, FMOD_VECTOR const*, FMOD_VECTOR const*, FMOD_VECTOR const*, FMOD_VECTOR const*);
    virtual FMOD_RESULT get3DListenerAttributes(int, FMOD_VECTOR*, FMOD_VECTOR*, FMOD_VECTOR*, FMOD_VECTOR*);
    virtual FMOD_RESULT setUserData(void*);
    virtual FMOD_RESULT getUserData(void**);
    virtual FMOD_RESULT registerMemoryFSB(char const*, void*, unsigned int, bool);
    virtual FMOD_RESULT unregisterMemoryFSB(char const*);
    virtual ~EventSystemI();
    virtual FMOD_RESULT loadPlugins();
    virtual FMOD_RESULT dereferenceSoundnames(EventGroupI*, SoundDef*, int);
    virtual FMOD_RESULT createDSPByName(char const*, DSP**);
    virtual FMOD_RESULT getSoundbank(char const*, SoundBank**);
    virtual FMOD_RESULT getSoundDef(char const*, SoundDef**);
    virtual FMOD_RESULT releaseSoundDefs(EventProjectI*);
    virtual FMOD_RESULT releaseSoundBanks(EventProjectI*);
    virtual bool getMute();
    virtual FMOD_RESULT rebuildEventTable();
    virtual FMOD_RESULT createEventTable(EventGroupI*);
    virtual FMOD_RESULT setEventTableEntry(unsigned int, EventI*);
    virtual unsigned int getEventID();
    virtual FMOD_RESULT setFlags(unsigned int);
    virtual FMOD_RESULT countEvents(EventGroupI*, int*, int*);
    virtual FMOD_RESULT readSoundDefDef(File*, unsigned int, SoundDefDef*);

    // our names
    System *mSystem; // getSystemObject; +0x10
    MusicSystemI *mMusicSystem; // +0x14
    char mUnknown18[0x1c - 0x18];
    char *mMediaPath; // +0x1c
    char *mPluginPath; // +0x20
    unsigned int mUnknown24; // a time (update); +0x24
    char **mPluginName; // loadPlugins; +0x28
    int mNumPlugins; // +0x2c
    char mUnknown30[0x3c - 0x30];
    unsigned int mNextEventID; // getEventID; +0x3c
    int mNumEvents; // +0x40
    unsigned int mEventTableSize; // +0x44
    EventI **mEventTable; // by EventI::mSystemID; +0x48
    LinkedListNode mSoundBankHead; // +0x4c
    LinkedListNode mSoundDefHead; // +0x58
    LinkedListNode mReverbDefHead; // +0x64
    LinkedListNode mReverbHead; // createReverb; +0x70
    LinkedListNode mProjectHead; // +0x7c
    LinkedListNode mInMemoryFSBHead; // +0x88
    LinkedListNode mUnknownNode94; // +0x94
    EventCategoryI *mMasterCategory; // +0xa0
    EventCategoryI *mMusicCategory; // +0xa4
    char mUnknownA8[0xac - 0xa8];
    unsigned int mFlags; // +0xac
    unsigned int mEventInitFlags; // init's last argument; +0xb0
    unsigned int mInitFlags; // +0xb4
    char mUnknownB8[0xbc - 0xb8];
    unsigned int mMemoryUsed; // +0xbc
    char mUnknownC0[0xd4 - 0xc0];
    void *mUserData; // +0xd4
    char mUnknownD8[0xe0 - 0xd8];
};

extern EventSystemI *g_eventsystemi;
}

#endif
