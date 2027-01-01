// fmod_event.cpp -- The C interface of the events: each function checks the pointer and calls the method of the object.
// The parameter names are ours: no header of the event system was at hand.
#include "fmod_event.hpp"

using namespace FMOD;

extern "C" FMOD_RESULT FMOD_EventSystem_Create(EventSystem **eventsystem)
{
    return EventSystem_CreateInternal(eventsystem, 0);
}

extern "C" FMOD_RESULT FMOD_EventSystem_Init(EventSystem *eventsystem, int maxchannels, unsigned int flags, void *extradriverdata, unsigned int eventflags)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->init(maxchannels, flags, extradriverdata, eventflags);
}

extern "C" FMOD_RESULT FMOD_EventSystem_Release(EventSystem *eventsystem)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->release();
}

extern "C" FMOD_RESULT FMOD_EventSystem_Update(EventSystem *eventsystem)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->update();
}

extern "C" FMOD_RESULT FMOD_EventSystem_SetMediaPath(EventSystem *eventsystem, char const *name)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->setMediaPath(name);
}

extern "C" FMOD_RESULT FMOD_EventSystem_SetPluginPath(EventSystem *eventsystem, char const *name)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->setPluginPath(name);
}

extern "C" FMOD_RESULT FMOD_EventSystem_GetVersion(EventSystem *eventsystem, unsigned int *version)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->getVersion(version);
}

extern "C" FMOD_RESULT FMOD_EventSystem_GetInfo(EventSystem *eventsystem, FMOD_EVENT_SYSTEMINFO *info)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->getInfo(info);
}

extern "C" FMOD_RESULT FMOD_EventSystem_GetSystemObject(EventSystem *eventsystem, System **systemObject)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->getSystemObject(systemObject);
}

extern "C" FMOD_RESULT FMOD_EventSystem_GetMusicSystem(EventSystem *eventsystem, MusicSystem **musicSystem)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->getMusicSystem(musicSystem);
}

extern "C" FMOD_RESULT FMOD_EventSystem_Load(EventSystem *eventsystem, char const *name, FMOD_EVENT_LOADINFO *loadinfo, EventProject **project)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->load(name, loadinfo, project);
}

extern "C" FMOD_RESULT FMOD_EventSystem_Unload(EventSystem *eventsystem)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->unload();
}

extern "C" FMOD_RESULT FMOD_EventSystem_GetProject(EventSystem *eventsystem, char const *name, EventProject **project)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->getProject(name, project);
}

extern "C" FMOD_RESULT FMOD_EventSystem_GetProjectByIndex(EventSystem *eventsystem, int index, EventProject **project)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->getProjectByIndex(index, project);
}

extern "C" FMOD_RESULT FMOD_EventSystem_GetNumProjects(EventSystem *eventsystem, int *numprojects)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->getNumProjects(numprojects);
}

extern "C" FMOD_RESULT FMOD_EventSystem_GetCategory(EventSystem *eventsystem, char const *name, EventCategory **category)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->getCategory(name, category);
}

extern "C" FMOD_RESULT FMOD_EventSystem_GetCategoryByIndex(EventSystem *eventsystem, int index, EventCategory **category)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->getCategoryByIndex(index, category);
}

extern "C" FMOD_RESULT FMOD_EventSystem_GetNumCategories(EventSystem *eventsystem, int *numcategories)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->getNumCategories(numcategories);
}

extern "C" FMOD_RESULT FMOD_EventSystem_GetGroup(EventSystem *eventsystem, char const *name, FMOD_BOOL cacheevents, EventGroup **group)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->getGroup(name, cacheevents != 0, group);
}

extern "C" FMOD_RESULT FMOD_EventSystem_GetEvent(EventSystem *eventsystem, char const *name, unsigned int mode, Event **event)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->getEvent(name, mode, event);
}

extern "C" FMOD_RESULT FMOD_EventSystem_GetEventBySystemID(EventSystem *eventsystem, unsigned int systemid, unsigned int mode, Event **event)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->getEventBySystemID(systemid, mode, event);
}

extern "C" FMOD_RESULT FMOD_EventSystem_GetNumEvents(EventSystem *eventsystem, int *numevents)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->getNumEvents(numevents);
}

extern "C" FMOD_RESULT FMOD_EventSystem_SetReverbProperties(EventSystem *eventsystem, FMOD_REVERB_PROPERTIES const *reverbProperties)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->setReverbProperties(reverbProperties);
}

extern "C" FMOD_RESULT FMOD_EventSystem_GetReverbProperties(EventSystem *eventsystem, FMOD_REVERB_PROPERTIES *reverbProperties)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->getReverbProperties(reverbProperties);
}

extern "C" FMOD_RESULT FMOD_EventSystem_GetReverbPreset(EventSystem *eventsystem, char const *name, FMOD_REVERB_PROPERTIES *props, int *index)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->getReverbPreset(name, props, index);
}

extern "C" FMOD_RESULT FMOD_EventSystem_GetReverbPresetByIndex(EventSystem *eventsystem, int index, FMOD_REVERB_PROPERTIES *props, char **name)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->getReverbPresetByIndex(index, props, name);
}

extern "C" FMOD_RESULT FMOD_EventSystem_GetNumReverbPresets(EventSystem *eventsystem, int *numreverbPresets)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->getNumReverbPresets(numreverbPresets);
}

extern "C" FMOD_RESULT FMOD_EventSystem_CreateReverb(EventSystem *eventsystem, EventReverb **eventreverb)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->createReverb(eventreverb);
}

extern "C" FMOD_RESULT FMOD_EventSystem_SetReverbAmbientProperties(EventSystem *eventsystem, FMOD_REVERB_PROPERTIES *reverbAmbientProperties)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->setReverbAmbientProperties(reverbAmbientProperties);
}

extern "C" FMOD_RESULT FMOD_EventSystem_GetReverbAmbientProperties(EventSystem *eventsystem, FMOD_REVERB_PROPERTIES *reverbAmbientProperties)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->getReverbAmbientProperties(reverbAmbientProperties);
}

extern "C" FMOD_RESULT FMOD_EventSystem_Set3DNumListeners(EventSystem *eventsystem, int numlisteners)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->set3DNumListeners(numlisteners);
}

extern "C" FMOD_RESULT FMOD_EventSystem_Get3DNumListeners(EventSystem *eventsystem, int *numlisteners)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->get3DNumListeners(numlisteners);
}

extern "C" FMOD_RESULT FMOD_EventSystem_Set3DListenerAttributes(EventSystem *eventsystem, int listener, FMOD_VECTOR const *pos, FMOD_VECTOR const *vel, FMOD_VECTOR const *forward, FMOD_VECTOR const *up)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->set3DListenerAttributes(listener, pos, vel, forward, up);
}

extern "C" FMOD_RESULT FMOD_EventSystem_Get3DListenerAttributes(EventSystem *eventsystem, int listener, FMOD_VECTOR *pos, FMOD_VECTOR *vel, FMOD_VECTOR *forward, FMOD_VECTOR *up)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->get3DListenerAttributes(listener, pos, vel, forward, up);
}

extern "C" FMOD_RESULT FMOD_EventSystem_SetUserData(EventSystem *eventsystem, void *userdata)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->setUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_EventSystem_GetUserData(EventSystem *eventsystem, void **userdata)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->getUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_EventSystem_RegisterMemoryFSB(EventSystem *eventsystem, char const *name, void *fsbdata, unsigned int fsbdatalen, FMOD_BOOL loadintoram)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->registerMemoryFSB(name, fsbdata, fsbdatalen, loadintoram != 0);
}

extern "C" FMOD_RESULT FMOD_EventSystem_UnregisterMemoryFSB(EventSystem *eventsystem, char const *name)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventsystem->unregisterMemoryFSB(name);
}

extern "C" FMOD_RESULT FMOD_EventProject_Release(EventProject *eventproject)
{
    if (!eventproject)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventproject->release();
}

extern "C" FMOD_RESULT FMOD_EventProject_GetInfo(EventProject *eventproject, int *index, char **name)
{
    if (!eventproject)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventproject->getInfo(index, name);
}

extern "C" FMOD_RESULT FMOD_EventProject_GetGroup(EventProject *eventproject, char const *name, FMOD_BOOL cacheevents, EventGroup **group)
{
    if (!eventproject)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventproject->getGroup(name, cacheevents != 0, group);
}

extern "C" FMOD_RESULT FMOD_EventProject_GetGroupByIndex(EventProject *eventproject, int index, FMOD_BOOL cacheevents, EventGroup **group)
{
    if (!eventproject)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventproject->getGroupByIndex(index, cacheevents != 0, group);
}

extern "C" FMOD_RESULT FMOD_EventProject_GetNumGroups(EventProject *eventproject, int *numgroups)
{
    if (!eventproject)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventproject->getNumGroups(numgroups);
}

extern "C" FMOD_RESULT FMOD_EventProject_GetEvent(EventProject *eventproject, char const *name, unsigned int mode, Event **event)
{
    if (!eventproject)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventproject->getEvent(name, mode, event);
}

extern "C" FMOD_RESULT FMOD_EventProject_GetEventByProjectID(EventProject *eventproject, unsigned int projectid, unsigned int mode, Event **event)
{
    if (!eventproject)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventproject->getEventByProjectID(projectid, mode, event);
}

extern "C" FMOD_RESULT FMOD_EventProject_GetNumEvents(EventProject *eventproject, int *numevents)
{
    if (!eventproject)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventproject->getNumEvents(numevents);
}

extern "C" FMOD_RESULT FMOD_EventProject_SetUserData(EventProject *eventproject, void *userdata)
{
    if (!eventproject)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventproject->setUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_EventProject_GetUserData(EventProject *eventproject, void **userdata)
{
    if (!eventproject)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventproject->getUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_EventGroup_GetInfo(EventGroup *eventgroup, int *index, char **name)
{
    if (!eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventgroup->getInfo(index, name);
}

extern "C" FMOD_RESULT FMOD_EventGroup_LoadEventData(EventGroup *eventgroup, FMOD_EVENT_RESOURCE resource, unsigned int mode)
{
    if (!eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventgroup->loadEventData(resource, mode);
}

extern "C" FMOD_RESULT FMOD_EventGroup_FreeEventData(EventGroup *eventgroup, Event *event, FMOD_BOOL waituntilready)
{
    if (!eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventgroup->freeEventData(event, waituntilready != 0);
}

extern "C" FMOD_RESULT FMOD_EventGroup_GetGroup(EventGroup *eventgroup, char const *name, FMOD_BOOL cacheevents, EventGroup **group)
{
    if (!eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventgroup->getGroup(name, cacheevents != 0, group);
}

extern "C" FMOD_RESULT FMOD_EventGroup_GetGroupByIndex(EventGroup *eventgroup, int index, FMOD_BOOL cacheevents, EventGroup **group)
{
    if (!eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventgroup->getGroupByIndex(index, cacheevents != 0, group);
}

extern "C" FMOD_RESULT FMOD_EventGroup_GetParentGroup(EventGroup *eventgroup, EventGroup **parentGroup)
{
    if (!eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventgroup->getParentGroup(parentGroup);
}

extern "C" FMOD_RESULT FMOD_EventGroup_GetParentProject(EventGroup *eventgroup, EventProject **parentProject)
{
    if (!eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventgroup->getParentProject(parentProject);
}

extern "C" FMOD_RESULT FMOD_EventGroup_GetNumGroups(EventGroup *eventgroup, int *numgroups)
{
    if (!eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventgroup->getNumGroups(numgroups);
}

extern "C" FMOD_RESULT FMOD_EventGroup_GetEvent(EventGroup *eventgroup, char const *name, unsigned int mode, Event **event)
{
    if (!eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventgroup->getEvent(name, mode, event);
}

extern "C" FMOD_RESULT FMOD_EventGroup_GetEventByIndex(EventGroup *eventgroup, int index, unsigned int mode, Event **event)
{
    if (!eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventgroup->getEventByIndex(index, mode, event);
}

extern "C" FMOD_RESULT FMOD_EventGroup_GetNumEvents(EventGroup *eventgroup, int *numevents)
{
    if (!eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventgroup->getNumEvents(numevents);
}

extern "C" FMOD_RESULT FMOD_EventGroup_GetProperty(EventGroup *eventgroup, char const *name, void *value)
{
    if (!eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventgroup->getProperty(name, value);
}

extern "C" FMOD_RESULT FMOD_EventGroup_GetPropertyByIndex(EventGroup *eventgroup, int index, void *value)
{
    if (!eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventgroup->getPropertyByIndex(index, value);
}

extern "C" FMOD_RESULT FMOD_EventGroup_GetNumProperties(EventGroup *eventgroup, int *numproperties)
{
    if (!eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventgroup->getNumProperties(numproperties);
}

extern "C" FMOD_RESULT FMOD_EventGroup_GetState(EventGroup *eventgroup, unsigned int *state)
{
    if (!eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventgroup->getState(state);
}

extern "C" FMOD_RESULT FMOD_EventGroup_SetUserData(EventGroup *eventgroup, void *userdata)
{
    if (!eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventgroup->setUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_EventGroup_GetUserData(EventGroup *eventgroup, void **userdata)
{
    if (!eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventgroup->getUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_EventCategory_GetInfo(EventCategory *eventcategory, int *index, char **name)
{
    if (!eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventcategory->getInfo(index, name);
}

extern "C" FMOD_RESULT FMOD_EventCategory_GetCategory(EventCategory *eventcategory, char const *name, EventCategory **category)
{
    if (!eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventcategory->getCategory(name, category);
}

extern "C" FMOD_RESULT FMOD_EventCategory_GetCategoryByIndex(EventCategory *eventcategory, int index, EventCategory **category)
{
    if (!eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventcategory->getCategoryByIndex(index, category);
}

extern "C" FMOD_RESULT FMOD_EventCategory_GetNumCategories(EventCategory *eventcategory, int *numcategories)
{
    if (!eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventcategory->getNumCategories(numcategories);
}

extern "C" FMOD_RESULT FMOD_EventCategory_GetEventByIndex(EventCategory *eventcategory, int index, unsigned int mode, Event **event)
{
    if (!eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventcategory->getEventByIndex(index, mode, event);
}

extern "C" FMOD_RESULT FMOD_EventCategory_GetNumEvents(EventCategory *eventcategory, int *numevents)
{
    if (!eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventcategory->getNumEvents(numevents);
}

extern "C" FMOD_RESULT FMOD_EventCategory_StopAllEvents(EventCategory *eventcategory)
{
    if (!eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventcategory->stopAllEvents();
}

extern "C" FMOD_RESULT FMOD_EventCategory_SetVolume(EventCategory *eventcategory, float volume)
{
    if (!eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventcategory->setVolume(volume);
}

extern "C" FMOD_RESULT FMOD_EventCategory_GetVolume(EventCategory *eventcategory, float *volume)
{
    if (!eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventcategory->getVolume(volume);
}

extern "C" FMOD_RESULT FMOD_EventCategory_SetPitch(EventCategory *eventcategory, float pitch, FMOD_EVENT_PITCHUNITS units)
{
    if (!eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventcategory->setPitch(pitch, units);
}

extern "C" FMOD_RESULT FMOD_EventCategory_GetPitch(EventCategory *eventcategory, float *pitch, FMOD_EVENT_PITCHUNITS units)
{
    if (!eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventcategory->getPitch(pitch, units);
}

extern "C" FMOD_RESULT FMOD_EventCategory_SetPaused(EventCategory *eventcategory, FMOD_BOOL paused)
{
    if (!eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventcategory->setPaused(paused != 0);
}

extern "C" FMOD_RESULT FMOD_EventCategory_GetPaused(EventCategory *eventcategory, FMOD_BOOL *paused)
{
    bool isPaused;
    if (!eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    FMOD_RESULT result = eventcategory->getPaused(&isPaused);
    if (result == FMOD_OK)
    {
        if (paused)
        {
            *paused = isPaused != 0;
        }
    }
    return result;
}

extern "C" FMOD_RESULT FMOD_EventCategory_SetMute(EventCategory *eventcategory, FMOD_BOOL mute)
{
    if (!eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventcategory->setMute(mute != 0);
}

extern "C" FMOD_RESULT FMOD_EventCategory_GetMute(EventCategory *eventcategory, FMOD_BOOL *mute)
{
    bool isMute;
    if (!eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    FMOD_RESULT result = eventcategory->getMute(&isMute);
    if (result == FMOD_OK)
    {
        if (mute)
        {
            *mute = isMute != 0;
        }
    }
    return result;
}

extern "C" FMOD_RESULT FMOD_EventCategory_GetChannelGroup(EventCategory *eventcategory, ChannelGroup **channelGroup)
{
    if (!eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventcategory->getChannelGroup(channelGroup);
}

extern "C" FMOD_RESULT FMOD_EventCategory_SetUserData(EventCategory *eventcategory, void *userdata)
{
    if (!eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventcategory->setUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_EventCategory_GetUserData(EventCategory *eventcategory, void **userdata)
{
    if (!eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventcategory->getUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_Event_Start(Event *event)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->start();
}

extern "C" FMOD_RESULT FMOD_Event_Stop(Event *event, FMOD_BOOL immediate)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->stop(immediate != 0);
}

extern "C" FMOD_RESULT FMOD_Event_GetInfo(Event *event, int *index, char **name, FMOD_EVENT_INFO *info)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->getInfo(index, name, info);
}

extern "C" FMOD_RESULT FMOD_Event_GetState(Event *event, unsigned int *state)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->getState(state);
}

extern "C" FMOD_RESULT FMOD_Event_GetParentGroup(Event *event, EventGroup **parentGroup)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->getParentGroup(parentGroup);
}

extern "C" FMOD_RESULT FMOD_Event_GetChannelGroup(Event *event, ChannelGroup **channelGroup)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->getChannelGroup(channelGroup);
}

extern "C" FMOD_RESULT FMOD_Event_SetCallback(Event *event, FMOD_RESULT (*callback)(FMOD_EVENT*, FMOD_EVENT_CALLBACKTYPE, void*, void*, void*), void *userdata)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->setCallback(callback, userdata);
}

extern "C" FMOD_RESULT FMOD_Event_GetParameter(Event *event, char const *name, EventParameter **parameter)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->getParameter(name, parameter);
}

extern "C" FMOD_RESULT FMOD_Event_GetParameterByIndex(Event *event, int index, EventParameter **parameter)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->getParameterByIndex(index, parameter);
}

extern "C" FMOD_RESULT FMOD_Event_GetNumParameters(Event *event, int *numparameters)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->getNumParameters(numparameters);
}

extern "C" FMOD_RESULT FMOD_Event_GetProperty(Event *event, char const *name, void *value, FMOD_BOOL thisinstance)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->getProperty(name, value, thisinstance != 0);
}

extern "C" FMOD_RESULT FMOD_Event_GetPropertyByIndex(Event *event, int index, void *value, FMOD_BOOL thisinstance)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->getPropertyByIndex(index, value, thisinstance != 0);
}

extern "C" FMOD_RESULT FMOD_Event_SetProperty(Event *event, char const *name, void *value, FMOD_BOOL thisinstance)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->setProperty(name, value, thisinstance != 0);
}

extern "C" FMOD_RESULT FMOD_Event_SetPropertyByIndex(Event *event, int index, void *value, FMOD_BOOL thisinstance)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->setPropertyByIndex(index, value, thisinstance != 0);
}

extern "C" FMOD_RESULT FMOD_Event_GetNumProperties(Event *event, int *numproperties)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->getNumProperties(numproperties);
}

extern "C" FMOD_RESULT FMOD_Event_GetCategory(Event *event, EventCategory **category)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->getCategory(category);
}

extern "C" FMOD_RESULT FMOD_Event_SetVolume(Event *event, float volume)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->setVolume(volume);
}

extern "C" FMOD_RESULT FMOD_Event_GetVolume(Event *event, float *volume)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->getVolume(volume);
}

extern "C" FMOD_RESULT FMOD_Event_SetPitch(Event *event, float pitch, FMOD_EVENT_PITCHUNITS units)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->setPitch(pitch, units);
}

extern "C" FMOD_RESULT FMOD_Event_GetPitch(Event *event, float *pitch, FMOD_EVENT_PITCHUNITS units)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->getPitch(pitch, units);
}

extern "C" FMOD_RESULT FMOD_Event_SetPaused(Event *event, FMOD_BOOL paused)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->setPaused(paused != 0);
}

extern "C" FMOD_RESULT FMOD_Event_GetPaused(Event *event, FMOD_BOOL *paused)
{
    bool isPaused;
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    FMOD_RESULT result = event->getPaused(&isPaused);
    if (result == FMOD_OK)
    {
        if (paused)
        {
            *paused = isPaused != 0;
        }
    }
    return result;
}

extern "C" FMOD_RESULT FMOD_Event_SetMute(Event *event, FMOD_BOOL mute)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->setMute(mute != 0);
}

extern "C" FMOD_RESULT FMOD_Event_GetMute(Event *event, FMOD_BOOL *mute)
{
    bool isMute;
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    FMOD_RESULT result = event->getMute(&isMute);
    if (result == FMOD_OK)
    {
        if (mute)
        {
            *mute = isMute != 0;
        }
    }
    return result;
}

extern "C" FMOD_RESULT FMOD_Event_Set3DAttributes(Event *event, FMOD_VECTOR const *position, FMOD_VECTOR const *velocity, FMOD_VECTOR const *orientation)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->set3DAttributes(position, velocity, orientation);
}

extern "C" FMOD_RESULT FMOD_Event_Get3DAttributes(Event *event, FMOD_VECTOR *position, FMOD_VECTOR *velocity, FMOD_VECTOR *orientation)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->get3DAttributes(position, velocity, orientation);
}

extern "C" FMOD_RESULT FMOD_Event_Set3DOcclusion(Event *event, float directocclusion, float reverbocclusion)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->set3DOcclusion(directocclusion, reverbocclusion);
}

extern "C" FMOD_RESULT FMOD_Event_Get3DOcclusion(Event *event, float *directocclusion, float *reverbocclusion)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->get3DOcclusion(directocclusion, reverbocclusion);
}

extern "C" FMOD_RESULT FMOD_Event_SetReverbProperties(Event *event, FMOD_REVERB_CHANNELPROPERTIES const *reverbProperties)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->setReverbProperties(reverbProperties);
}

extern "C" FMOD_RESULT FMOD_Event_GetReverbProperties(Event *event, FMOD_REVERB_CHANNELPROPERTIES *reverbProperties)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->getReverbProperties(reverbProperties);
}

extern "C" FMOD_RESULT FMOD_Event_SetUserData(Event *event, void *userdata)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->setUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_Event_GetUserData(Event *event, void **userdata)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return event->getUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_EventParameter_GetInfo(EventParameter *eventparameter, int *index, char **name)
{
    if (!eventparameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventparameter->getInfo(index, name);
}

extern "C" FMOD_RESULT FMOD_EventParameter_GetRange(EventParameter *eventparameter, float *rangemin, float *rangemax)
{
    if (!eventparameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventparameter->getRange(rangemin, rangemax);
}

extern "C" FMOD_RESULT FMOD_EventParameter_SetValue(EventParameter *eventparameter, float value)
{
    if (!eventparameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventparameter->setValue(value);
}

extern "C" FMOD_RESULT FMOD_EventParameter_GetValue(EventParameter *eventparameter, float *value)
{
    if (!eventparameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventparameter->getValue(value);
}

extern "C" FMOD_RESULT FMOD_EventParameter_SetVelocity(EventParameter *eventparameter, float velocity)
{
    if (!eventparameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventparameter->setVelocity(velocity);
}

extern "C" FMOD_RESULT FMOD_EventParameter_GetVelocity(EventParameter *eventparameter, float *velocity)
{
    if (!eventparameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventparameter->getVelocity(velocity);
}

extern "C" FMOD_RESULT FMOD_EventParameter_SetSeekSpeed(EventParameter *eventparameter, float seekSpeed)
{
    if (!eventparameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventparameter->setSeekSpeed(seekSpeed);
}

extern "C" FMOD_RESULT FMOD_EventParameter_GetSeekSpeed(EventParameter *eventparameter, float *seekSpeed)
{
    if (!eventparameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventparameter->getSeekSpeed(seekSpeed);
}

extern "C" FMOD_RESULT FMOD_EventParameter_SetUserData(EventParameter *eventparameter, void *userdata)
{
    if (!eventparameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventparameter->setUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_EventParameter_GetUserData(EventParameter *eventparameter, void **userdata)
{
    if (!eventparameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventparameter->getUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_EventParameter_KeyOff(EventParameter *eventparameter)
{
    if (!eventparameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventparameter->keyOff();
}

extern "C" FMOD_RESULT FMOD_EventReverb_Release(EventReverb *eventreverb)
{
    if (!eventreverb)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventreverb->release();
}

extern "C" FMOD_RESULT FMOD_EventReverb_Set3DAttributes(EventReverb *eventreverb, FMOD_VECTOR const *position, float mindistance, float maxdistance)
{
    if (!eventreverb)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventreverb->set3DAttributes(position, mindistance, maxdistance);
}

extern "C" FMOD_RESULT FMOD_EventReverb_Get3DAttributes(EventReverb *eventreverb, FMOD_VECTOR *position, float *mindistance, float *maxdistance)
{
    if (!eventreverb)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventreverb->get3DAttributes(position, mindistance, maxdistance);
}

extern "C" FMOD_RESULT FMOD_EventReverb_SetProperties(EventReverb *eventreverb, FMOD_REVERB_PROPERTIES const *properties)
{
    if (!eventreverb)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventreverb->setProperties(properties);
}

extern "C" FMOD_RESULT FMOD_EventReverb_GetProperties(EventReverb *eventreverb, FMOD_REVERB_PROPERTIES *properties)
{
    if (!eventreverb)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventreverb->getProperties(properties);
}

extern "C" FMOD_RESULT FMOD_EventReverb_SetActive(EventReverb *eventreverb, FMOD_BOOL active)
{
    if (!eventreverb)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventreverb->setActive(active != 0);
}

extern "C" FMOD_RESULT FMOD_EventReverb_GetActive(EventReverb *eventreverb, FMOD_BOOL *active)
{
    bool isActive;
    if (!eventreverb)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    FMOD_RESULT result = eventreverb->getActive(&isActive);
    if (result == FMOD_OK)
    {
        if (active)
        {
            *active = isActive != 0;
        }
    }
    return result;
}

extern "C" FMOD_RESULT FMOD_EventReverb_SetUserData(EventReverb *eventreverb, void *userdata)
{
    if (!eventreverb)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventreverb->setUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_EventReverb_GetUserData(EventReverb *eventreverb, void **userdata)
{
    if (!eventreverb)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return eventreverb->getUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_MusicSystem_Reset(MusicSystem *musicsystem)
{
    if (!musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return musicsystem->reset();
}

extern "C" FMOD_RESULT FMOD_MusicSystem_SetVolume(MusicSystem *musicsystem, float volume)
{
    if (!musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return musicsystem->setVolume(volume);
}

extern "C" FMOD_RESULT FMOD_MusicSystem_GetVolume(MusicSystem *musicsystem, float *volume)
{
    if (!musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return musicsystem->getVolume(volume);
}

extern "C" FMOD_RESULT FMOD_MusicSystem_SetPaused(MusicSystem *musicsystem, FMOD_BOOL paused)
{
    if (!musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return musicsystem->setPaused(paused != 0);
}

extern "C" FMOD_RESULT FMOD_MusicSystem_GetPaused(MusicSystem *musicsystem, FMOD_BOOL *paused)
{
    bool isPaused;
    if (!musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    FMOD_RESULT result = musicsystem->getPaused(&isPaused);
    if (result == FMOD_OK)
    {
        if (paused)
        {
            *paused = isPaused != 0;
        }
    }
    return result;
}

extern "C" FMOD_RESULT FMOD_MusicSystem_SetMute(MusicSystem *musicsystem, FMOD_BOOL mute)
{
    if (!musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return musicsystem->setMute(mute != 0);
}

extern "C" FMOD_RESULT FMOD_MusicSystem_GetMute(MusicSystem *musicsystem, FMOD_BOOL *mute)
{
    bool isMute;
    if (!musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    FMOD_RESULT result = musicsystem->getMute(&isMute);
    if (result == FMOD_OK)
    {
        if (mute)
        {
            *mute = isMute != 0;
        }
    }
    return result;
}

extern "C" FMOD_RESULT FMOD_MusicSystem_PromptCue(MusicSystem *musicsystem, unsigned int flags)
{
    if (!musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return musicsystem->promptCue(flags);
}

extern "C" FMOD_RESULT FMOD_MusicSystem_PrepareCue(MusicSystem *musicsystem, unsigned int id, MusicPrompt **prompt)
{
    if (!musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return musicsystem->prepareCue(id, prompt);
}

extern "C" FMOD_RESULT FMOD_MusicSystem_GetParameter(MusicSystem *musicsystem, unsigned int id, float *parameter)
{
    if (!musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return musicsystem->getParameter(id, parameter);
}

extern "C" FMOD_RESULT FMOD_MusicSystem_SetParameter(MusicSystem *musicsystem, unsigned int id, float parameter)
{
    if (!musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return musicsystem->setParameter(id, parameter);
}

extern "C" FMOD_RESULT FMOD_MusicPrompt_Release(MusicPrompt *musicprompt)
{
    if (!musicprompt)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return musicprompt->release();
}

extern "C" FMOD_RESULT FMOD_MusicPrompt_Begin(MusicPrompt *musicprompt)
{
    if (!musicprompt)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return musicprompt->begin();
}

extern "C" FMOD_RESULT FMOD_MusicPrompt_End(MusicPrompt *musicprompt)
{
    if (!musicprompt)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return musicprompt->end();
}

extern "C" FMOD_RESULT FMOD_MusicPrompt_IsActive(MusicPrompt *musicprompt, FMOD_BOOL *active)
{
    bool isFlag;
    if (!musicprompt)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    FMOD_RESULT result = musicprompt->isActive(&isFlag);
    if (result == FMOD_OK)
    {
        if (active)
        {
            *active = isFlag != 0;
        }
    }
    return result;
}
