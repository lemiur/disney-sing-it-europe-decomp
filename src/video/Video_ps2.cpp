// Video_ps2.cpp -- PlayStation 2 Bink video player and video system

#include "game.h"

static COLORCONVPALS *m_yuvBlitCluts = NULL;
static bool g_readError = false;
static BINK *g_bink = NULL;
static unsigned int g_video_width = 512;
static unsigned int g_video_height = 384;
void *VideoSystemPS2::m_iop_addr = NULL;
static int g_resumeFrame = -1;
static int VIDEO_FADE_IN_FRAMES = 3;
static bool ENABLED = true;
static TEXTURE_TILE_SET g_binkTextures;
static void ForceFeedMics();
static void *memmalloc(unsigned int num_bytes);
static void memfree(void *ptr);

/*
================
CreateVideoSystem

Allocates and returns the PlayStation 2 video system
================
*/
VideoSystem *CreateVideoSystem()
{
    VideoSystemPS2 *video = new VideoSystemPS2;
    return video;
}

/*
================
VideoPS2::VideoPS2

Binds a PlayStation 2 video player to its video system. Nothing ever sets m_videoLooped to true.
================
*/
VideoPS2::VideoPS2(VideoSystemPS2 &system)
    : m_system(system)
{
    m_videoLooped = false;
}

/*
================
VideoPS2::~VideoPS2
================
*/
VideoPS2::~VideoPS2()
{
}

/*
================
CheckForErrors

Records the current frame and sets the error flag the first time Bink reports a disc read error
================
*/
void CheckForErrors()
{
    // BUG: nothing clears g_readError, so only the first read error since the start of the game is noticed
    if (!g_readError && g_bink->ReadError != 0)
    {
        g_resumeFrame = g_bink->FrameNum;
        g_readError = true;
    }
}

/*
================
VideoPS2::HandleReadError
================
*/
void VideoPS2::HandleReadError()
{
}

/*
================
VideoPS2::Load

Opens a Bink video from the given path and records its playback flags. Tries again without end while the file can't be opened.
Leaves the video paused and muted, unless an earlier read error saved a frame to resume from.
================
*/
void VideoPS2::Load(const std::string &filename, int flags)
{
    if (!ENABLED)
    {
        return;
    }
    char native[2048];
    shellFileNativeName(filename.c_str(), native);
    zoePrintf("Native video filename is '%s'\n", native);
    m_currentFilename = native;
    m_currentFlags = flags;
    m_streamingVideo = (m_currentFlags & VIDEO_STREAM_FROM_DISK) != 0;
    m_streamingAudio = (m_currentFlags & VIDEO_USE_SOUND) != 0;
    m_loop = (m_currentFlags & VIDEO_LOOPING) != 0;
    do
    {
        g_bink = BinkOpen(m_currentFilename.c_str(), 0);
    }
    while (g_bink == NULL);
    if (g_bink != NULL)
    {
        BinkPause(g_bink, 1);
        if (g_resumeFrame > 0)
        {
            // BUG: the frame belongs to the video that had the read error, but it is used for the next one that is loaded, whichever that is
            BinkGoto(g_bink, g_resumeFrame, 1);
            g_resumeFrame = -1;
            BinkPause(g_bink, 0);
        }
        if (!m_videoLooped)
        {
            m_trackID = BinkGetTrackID(g_bink, 0);
            SetVolume(1.0f);
        }
        else
        {
            m_videoLooped = false;
        }
        m_unPausedFramesAgo = VIDEO_FADE_IN_FRAMES;
        SetBinkVolume(0.0f);
    }
}

/*
================
VideoPS2::UnLoad

Closes the open Bink handle if present
================
*/
void VideoPS2::UnLoad()
{
    if (g_bink != NULL)
    {
        BinkClose(g_bink);
        g_bink = NULL;
    }
    m_videoLooped = false;
}

/*
================
VideoPS2::Update

Raises the volume in steps after playback starts or resumes
================
*/
void VideoPS2::Update()
{
    // BUG: <= takes one step too many. The fade ends at 4/3 of m_volume and stays there until the next SetVolume.
    // Load, Stop and Pause set the counter to the limit, so this step also undoes their muting. < was meant.
    if (m_unPausedFramesAgo <= VIDEO_FADE_IN_FRAMES)
    {
        m_unPausedFramesAgo++;
        float fadeVolume = m_volume / VIDEO_FADE_IN_FRAMES * m_unPausedFramesAgo;
        SetBinkVolume(fadeVolume);
    }
}

/*
================
VideoPS2::Render

Updates microphones before and after drawing. Decodes only when ready, draws even while waiting and advances only if a video is playing and ready.
================
*/
void VideoPS2::Render(float x, float y, float width, float height)
{
    ScopedProfilerSegment white(0xFFFFFFFF);
    float elapsed = GetPrevFrameTime();
    Audio::GetNewMicFactory().Update(elapsed);
    Audio::UpdateMicPlayback2(elapsed);
    if (g_bink != NULL)
    {
        bool waiting = false;
        {
            ScopedProfilerSegment red(0xFF0000FF);
            waiting = BinkWait(g_bink) != 0;
        }
        if (!waiting)
        {
            ScopedProfilerSegment yellow(0xFFFF00FF);
            BinkDoFrame(g_bink);
            CheckForErrors();
        }
        {
            ScopedProfilerSegment green(0x00FF00FF);
            RenderVideo(g_bink, &g_binkTextures, x, y, 0.0f, width, height);
        }
        if (g_bink->FrameNum >= g_bink->Frames)
        {
            VideoSystemPS2 *videoSystem = (VideoSystemPS2 *) g_videoSystem;
            videoSystem->HandleVideoFinished();
        }
        if (g_videoSystem->IsVideoPlaying())
        {
            if (BinkWait(g_bink) == 0)
            {
                BinkNextFrame(g_bink);
            }
        }
    }
    Audio::GetNewMicFactory().Update(elapsed);
    Audio::UpdateMicPlayback2(elapsed);
    ForceFeedMics();
}

/*
================
ForceFeedMics

Feeds buffered values only to connected PS2 microphones, then clears each buffer even if disconnected
================
*/
static void ForceFeedMics()
{
    Audio::NewMicFactory &fac = Audio::GetNewMicFactory();
    unsigned int num = fac.GetNum();
    ASSERT(287, num == 2);
    for (unsigned int i = 0; i < num; i++)
    {
        Audio::NewMic *superclass = &fac.GetMic(i);
        ASSERT(292, superclass);
        Audio::NewMicPS2 *mic = dynamic_cast<Audio::NewMicPS2 *>(superclass);
        ASSERT(296, mic);
        Audio::HoldingBuffer &buffer = Audio::GetHoldingBuffer(i);
        unsigned int num = buffer.NumValues();
        const float *values = buffer.GetValues();
        if (mic->IsConnected())
        {
            mic->ForceFeed(values, num);
        }
        buffer.Clear();
    }
}

/*
================
VideoPS2::Play

Starts playback from silence so the audio fades in over the first few frames
================
*/
void VideoPS2::Play()
{
    m_playing = true;
    if (g_bink != NULL)
    {
        BinkPause(g_bink, 0);
    }
    m_unPausedFramesAgo = 0;
    SetBinkVolume(0.0f);
}

/*
================
VideoPS2::Stop

Stops playback, marks the video as finished, and mutes the Bink audio
================
*/
void VideoPS2::Stop()
{
    m_playing = false;
    if (g_bink != NULL)
    {
        BinkPause(g_bink, 1);
    }
    m_finishedPlaying = true;
    m_unPausedFramesAgo = VIDEO_FADE_IN_FRAMES;
    SetBinkVolume(0.0f);
}

/*
================
VideoPS2::Pause

Pauses playback and mutes the Bink audio
================
*/
void VideoPS2::Pause()
{
    m_playing = false;
    if (g_bink != NULL)
    {
        BinkPause(g_bink, 1);
    }
    m_unPausedFramesAgo = VIDEO_FADE_IN_FRAMES;
    SetBinkVolume(0.0f);
}

/*
================
VideoPS2::Resume

Resumes paused playback from silence so the audio fades back in
================
*/
void VideoPS2::Resume()
{
    m_playing = true;
    if (g_bink != NULL)
    {
        BinkPause(g_bink, 0);
    }
    m_unPausedFramesAgo = 0;
    SetBinkVolume(0.0f);
}

/*
================
VideoPS2::GetVideoTime

Returns the current playback position in seconds, shifted back by 75 ms for sync.
Returns -1 when no video is loaded and 1000000 once the final frame is reached.
================
*/
float VideoPS2::GetVideoTime() const
{
    float time = -1.0f;
    if (g_bink != NULL)
    {
        if (g_bink->FrameNum >= g_bink->Frames)
        {
            time = 1000000.0f;
        }
        else
        {
            float frameRate = (float) g_bink->FrameRate / g_bink->FrameRateDiv;
            unsigned int frameNum = g_bink->FrameNum - 1;
            time = frameNum / frameRate;
            float fudge_val = 0.075f;
            time -= fudge_val;
        }
    }
    else
    {
        time = -1.0f;
    }
    return time;
}

/*
================
VideoPS2::SetVolume

Sets the target playback volume and applies it immediately once the post-resume fade-in has finished
================
*/
void VideoPS2::SetVolume(float vol)
{
    m_volume = vol;
    if (m_unPausedFramesAgo > VIDEO_FADE_IN_FRAMES)
    {
        SetBinkVolume(m_volume);
    }
}

/*
================
VideoPS2::SetBinkVolume

Multiplies the volume by 32768 and passes the integer result to Bink without clamping
================
*/
void VideoPS2::SetBinkVolume(float vol)
{
    const int MAX_VOL = 32768;
    int volumeInt = (int) (vol * MAX_VOL);
    BinkSetVolume(g_bink, m_trackID, volumeInt);
}

/*
================
VideoSystemPS2::VideoSystemPS2
================
*/
VideoSystemPS2::VideoSystemPS2()
{
}

/*
================
memmalloc

Allocates a heap buffer of the requested size for Bink
================
*/
static void *memmalloc(unsigned int num_bytes)
{
    char *buf = new char[num_bytes];
    return buf;
}

/*
================
memfree

Frees a heap buffer previously allocated for Bink
================
*/
static void memfree(void *ptr)
{
    char *buf = (char *) ptr;
    delete buf; // BUG: delete for memory from new[]. Harmless, because the game's delete[] only calls delete. delete[] was meant.
    buf = NULL;
}

/*
================
VideoSystemPS2::Init

When enabled, starts IOP sound and installs the Bink sound and memory callbacks.
Creates the video textures and colour palettes.
================
*/
void VideoSystemPS2::Init()
{
    if (!ENABLED)
    {
        return;
    }
    unsigned int flags = 18;
    unsigned int iopMem = RAD_IOPMemoryAmount(flags);
    m_iop_addr = sceSifAllocIopHeap(iopMem);
    ASSERT(487, m_iop_addr);
    zoePrintf("iopMem %d m_iop_addr %p\n", iopMem, m_iop_addr);
    IOPReport();
    if (RAD_IOPStartUp(1, 3, m_iop_addr, flags) == 0)
    {
        sceSifFreeIopHeap(m_iop_addr);
        ASSERT(497, false);
    }
    if (RAD_IOPHardwareVolumes(1, 0x3FFF, 0x3FFF, 0x7FFF, 0x7FFF) == 0)
    {
        zoePrintf("Failed : RAD_IOPHardwareVolumes\n");
        ASSERT(505, false);
    }
    if (BinkSetSoundSystem(BinkOpenRAD_IOP, 1) == 0)
    {
        zoePrintf("Failed : BinkSoundUseRAD_IOP\n");
        ASSERT(512, false);
    }
    BinkSetMemory(memmalloc, memfree);
    CreateTextureBuffer(&g_binkTextures, g_video_width, g_video_height);
    CreateConvertPalettes();
}

/*
================
VideoSystemPS2::Destroy

Destroys all videos, shuts down the RAD IOP audio subsystem, and frees the IOP heap memory
================
*/
void VideoSystemPS2::Destroy()
{
    VideoSystem::Destroy();
    RAD_IOPShutDown();
    sceSifFreeIopHeap(m_iop_addr);
    m_iop_addr = NULL;
}

/*
================
VideoSystemPS2::CreateVideo

Creates a PlayStation 2 video player, loads the given video file with its playback flags, and registers it with the video system
================
*/
Video *VideoSystemPS2::CreateVideo(const std::string &filename, int flags)
{
    bool initted = m_iop_addr != NULL;
    if (!ENABLED)
    {
        initted = true;
    }
    if (!initted)
    {
        zoePrintf("Error.  CreateVideo called before system is initted\n");
    }
    ASSERT(556, initted);
    VideoPS2 *video = new VideoPS2(*this);
    video->Load(filename, flags);
    AddVideo(video);
    return video;
}

/*
================
VideoSystemPS2::HandleVideoFinished

Notifies the first currently playing video that playback has reached its end
================
*/
void VideoSystemPS2::HandleVideoFinished()
{
    for (int i = 0; i < MAX_VIDS; i++)
    {
        Video *v = m_videos[i];
        if (v != NULL)
        {
            if (v->IsPlaying())
            {
                VideoPS2 *ps2_video = (VideoPS2 *) v;
                ps2_video->HandleVideoFinished();
                break;
            }
        }
    }
}

/*
================
VideoPS2::HandleVideoFinished

Marks the video as finished and stops playback unless looping is enabled
================
*/
void VideoPS2::HandleVideoFinished()
{
    m_finishedPlaying = true;
    if (!m_loop)
    {
        Stop();
    }
}
