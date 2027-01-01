// Video.cpp -- global video system lifecycle, base Video class, and VideoSystem playback manager

#include "game.h"

VideoSystem *g_videoSystem = NULL;

/*
================
InitVideoSystem

Creates and initialises the global video system
================
*/
void InitVideoSystem()
{
    g_videoSystem = CreateVideoSystem();
    g_videoSystem->Init();
}

/*
================
DestroyVideoSystem

Shuts down and frees the global video system if it exists
================
*/
void DestroyVideoSystem()
{
    if (g_videoSystem != NULL)
    {
        g_videoSystem->Destroy();
        delete g_videoSystem;
        g_videoSystem = NULL;
    }
}

/*
================
UpdateVideoSystem
================
*/
void UpdateVideoSystem()
{
    g_videoSystem->Update();
}

/*
================
Video::Video

Starts a video stopped and not streaming, with looping enabled by default
================
*/
Video::Video()
    : m_playing(false), m_loop(true), m_finishedPlaying(false), m_streamingVideo(false), m_streamingAudio(false)
{
}

/*
================
Video::~Video
================
*/
Video::~Video()
{
}

/*
================
VideoSystem::VideoSystem

Clears all video slots and resets the nested pause counter
================
*/
VideoSystem::VideoSystem()
    : m_pauseCounter(0)
{
    for (int i = 0; i < MAX_VIDS; i++)
    {
        m_videos[i] = NULL;
        m_pausedVideo[i] = false;
    }
}

/*
================
VideoSystem::Destroy

Removes and destroys all active videos
================
*/
void VideoSystem::Destroy()
{
    RemoveAllVideos();
}

/*
================
VideoSystem::Update

Calls Update on each occupied slot, including paused videos
================
*/
void VideoSystem::Update()
{
    for (int i = 0; i < MAX_VIDS; i++)
    {
        Video *v = m_videos[i];
        if (v != NULL)
        {
            v->Update();
        }
    }
}

/*
================
VideoSystem::RemoveVideo

Requires a non-null registered video. Unloads it, clears its slot and deletes it.
================
*/
void VideoSystem::RemoveVideo(Video *target)
{
    bool found = false;
    for (int i = 0; i < MAX_VIDS; i++)
    {
        Video *vid = m_videos[i];
        if (vid == target)
        {
            vid->UnLoad();
            m_videos[i] = NULL;
            delete vid;
            vid = NULL;
            found = true;
            break;
        }
    }
    ASSERT(128, found);
}

/*
================
VideoSystem::RemoveAllVideos

Unloads and deletes every active video and resets the nested pause counter
================
*/
void VideoSystem::RemoveAllVideos()
{
    for (int i = 0; i < MAX_VIDS; i++)
    {
        Video *v = m_videos[i];
        if (v != NULL)
        {
            RemoveVideo(v);
        }
    }
    m_pauseCounter = 0;
}

/*
================
VideoSystem::AddVideo

Registers a video in the first empty slot. Asserts if all ten slots are already full.
================
*/
void VideoSystem::AddVideo(Video *v)
{
    bool done = false;
    for (int i = 0; i < MAX_VIDS; i++)
    {
        Video *slot = m_videos[i];
        if (slot == NULL)
        {
            m_videos[i] = v;
            done = true;
            break;
        }
    }
    ASSERT(163, done);
}

/*
================
VideoSystem::IsVideoPlaying

Returns true if any tracked video is currently playing
================
*/
bool VideoSystem::IsVideoPlaying()
{
    for (int i = 0; i < MAX_VIDS; i++)
    {
        Video *v = m_videos[i];
        if (v != NULL)
        {
            if (v->IsPlaying())
            {
                return true;
            }
        }
    }
    return false;
}

/*
================
VideoSystem::PauseAllVideos

Pauses every currently playing video and records which slots were paused so ResumeAllVideos can restart only those
================
*/
void VideoSystem::PauseAllVideos()
{
    for (int i = 0; i < MAX_VIDS; i++)
    {
        Video *v = m_videos[i];
        if (v != NULL)
        {
            if (v->IsPlaying())
            {
                v->Pause();
                m_pausedVideo[i] = true;
            }
            else
            {
                m_pausedVideo[i] = false;
            }
        }
    }
}

/*
================
VideoSystem::ResumeAllVideos

Resumes the current occupant of each slot marked as paused
================
*/
void VideoSystem::ResumeAllVideos()
{
    for (int i = 0; i < MAX_VIDS; i++)
    {
        Video *v = m_videos[i];
        if (v != NULL)
        {
            if (m_pausedVideo[i])
            {
                v->Resume();
            }
        }
    }
}

/*
================
VideoSystem::NestedPauseAllVideos

Increments the nested pause depth, pausing all playing videos on the first call
================
*/
void VideoSystem::NestedPauseAllVideos()
{
    if (m_pauseCounter == 0)
    {
        PauseAllVideos();
    }
    m_pauseCounter++;
}

/*
================
VideoSystem::NestedResumeAllVideos

Decrements the nested pause depth, resuming paused videos when it reaches zero. Asserts if the pause depth drops below zero.
================
*/
void VideoSystem::NestedResumeAllVideos()
{
    m_pauseCounter--;
    if (m_pauseCounter == 0)
    {
        ResumeAllVideos();
    }
    ASSERT(254, m_pauseCounter>=0);
}
