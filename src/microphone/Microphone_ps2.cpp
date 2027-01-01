// Microphone_ps2.cpp -- PlayStation 2 USB microphone input, PCM conversion, and automatic volume adjustment

#include "game.h"

namespace zoeMicrophone
{
const int SAMPLING_FREQUENCY = 11025;
const int FRAME_BUF_SIZE = 65536;
static const int MAX_MICROPHONES = 2;
static const int SAMPLING_BITS = 16;
static const int SAMPLING_CHANNELS = 1;
}

static zoeMicrophone::Microphone *g_microphones[zoeMicrophone::MAX_MICROPHONES];
static unsigned char *g_pFrameBuf[zoeMicrophone::MAX_MICROPHONES];
static float *g_pFrameBufFloat[zoeMicrophone::MAX_MICROPHONES];
static int g_frameBufSize[zoeMicrophone::MAX_MICROPHONES];
static E_MicrophoneType g_microphoneType[zoeMicrophone::MAX_MICROPHONES];
static int g_usb_devices[zoeMicrophone::MAX_MICROPHONES];
static int g_quietCounter[zoeMicrophone::MAX_MICROPHONES];
static float g_floatVolumes[zoeMicrophone::MAX_MICROPHONES];
static lgAudDeviceDesc g_usb_device_desc[zoeMicrophone::MAX_MICROPHONES];

namespace zoeMicrophone
{
static void *lgAud_malloc(unsigned int size);
static void lgAud_free(void *ptr);
static void Convert_8bitPCM_to_16bitPCM(unsigned char *inBuf, int numBytes, unsigned short *outBuf, int *numShorts);
static void Convert_16bitPCM_to_32bitFloatPCM(unsigned short *inBuf, int numShorts, float *outBuf);
static void AutoVolume(Microphone *mic);
static void IncreaseIfQuiet(Microphone *mic, float *values, unsigned int numValues);
static bool IsQuiet(float *array, unsigned int num);
static void DecreaseIfLoud(Microphone *mic, float *array, unsigned int num);
static bool IsLoud(float *array, unsigned int num);

/*
================
lgAud_malloc

Allocates memory for the Logitech USB audio library and logs the returned block
================
*/
static void *lgAud_malloc(unsigned int size)
{
    char *mem = new char[size];
    zoePrintf("liblgaud.a is requesting %d bytes; returning pointer at %p\n", size, mem);
    return mem;
}

/*
================
lgAud_free

Frees memory previously allocated for the Logitech USB audio library
================
*/
static void lgAud_free(void *ptr)
{
    zoePrintf("liblgaud is freeing block at %p\n", ptr);
    char *chars = (char *) ptr;
    // BUG: lgAud_malloc allocates with new[], but this frees with non-array delete
    delete chars;
    ptr = NULL;
}

/*
================
Convert_8bitPCM_to_16bitPCM

Joins pairs of bytes, high byte first, into 16-bit samples and writes their number to numShorts
================
*/
static void Convert_8bitPCM_to_16bitPCM(unsigned char *inBuf, int numBytes, unsigned short *outBuf, int *numShorts)
{
    *numShorts = numBytes / 2;
    for (int i = 0; i < *numShorts; i++)
    {
        unsigned int charIndex = i * 2;
        unsigned short char1 = inBuf[charIndex];
        unsigned short char2 = inBuf[charIndex + 1];
        ASSERT(119, char1 <= 0xff);
        ASSERT(120, char2 <= 0xff);
        unsigned short buf = 0;
        const bool SWAP_BYTES = false;
        buf = char1;
        buf <<= 8;
        buf &= ~0xff;
        buf |= char2;
        outBuf[i] = buf;
    }
}

/*
================
Convert_16bitPCM_to_32bitFloatPCM

Converts signed 16-bit PCM samples in inBuf into normalised floating-point samples in outBuf
================
*/
static void Convert_16bitPCM_to_32bitFloatPCM(unsigned short *inBuf, int numShorts, float *outBuf)
{
    // BUG: unnamed temporary is destroyed immediately instead of profiling the whole function
    ScopedProfilerSegment(0xFF0080FF);
    float min = 0.0f;
    float max = 0.0f;
    unsigned short minShort = 0;
    unsigned short maxShort = minShort;
    const float SIGNED_SHORT_MAX = 32768.0f;
    const float ONE_OVER_SIGNED_SHORT_MAX = 1.0f / SIGNED_SHORT_MAX;
    for (int i = 0; i < numShorts; i++)
    {
        short *array = (short *) inBuf;
        short s = array[i];
        float f = (float) s;
        f *= ONE_OVER_SIGNED_SHORT_MAX;
        outBuf[i] = f;
    }
}

/*
================
Microphone::Microphone

Initialises a microphone slot and allocates its shared raw and floating-point sample buffers on first use
================
*/
Microphone::Microphone(int id, bool wireless)
    : m_id(id), m_wireless(wireless), m_connected(false), m_recordingVolume(30), m_isRecording(false)
{
    g_usb_devices[m_id] = -1;
    static bool CreatedBuffers[MAX_MICROPHONES] = { false, false };
    if (!CreatedBuffers[m_id])
    {
        zoePrintf("Size is %d\n", FRAME_BUF_SIZE);
        g_pFrameBuf[m_id] = new unsigned char[FRAME_BUF_SIZE];
        g_pFrameBufFloat[m_id] = new float[FRAME_BUF_SIZE / 2];
        CreatedBuffers[m_id] = true;
    }
    memset(g_pFrameBuf[m_id], 0, FRAME_BUF_SIZE);
    memset(g_pFrameBufFloat[m_id], 0, (FRAME_BUF_SIZE / 2) * sizeof(float));
    zoePrintf("Microphone %d: Created\n", m_id);
}

/*
================
CloseMicrophone

Closes the Logitech USB audio device for the given microphone slot if one is open
================
*/
void CloseMicrophone(int id)
{
    if (g_microphoneType[id] == E_LOGITECH)
    {
        if (g_usb_devices[id] != -1 && lgAudClose(g_usb_devices[id]) != LGAUD_SUCCESS)
        {
            ASSERT(236, 0);
        }
        zoePrintf("Logitech microphone %d: Closed\n", id);
    }
}

/*
================
Microphone::~Microphone

Stops recording, closes the USB device if connected, and frees the microphone's sample buffers
================
*/
Microphone::~Microphone()
{
    StopRecording();
    if (m_connected)
    {
        CloseMicrophone(m_id);
    }
    ASSERT(255, g_pFrameBufFloat[m_id]);
    // BUG: allocated with new[], freed with non-array delete
    delete g_pFrameBufFloat[m_id];
    g_pFrameBufFloat[m_id] = NULL;
    ASSERT(259, g_pFrameBuf[m_id]);
    // BUG: allocated with new[], freed with non-array delete
    delete g_pFrameBuf[m_id];
    g_pFrameBuf[m_id] = NULL;
}

/*
================
PrintBuffer

Prints up to eight 16-bit samples from a raw byte buffer in hexadecimal, two bytes per line
================
*/
void PrintBuffer(unsigned char *buffer, int samples)
{
    if (samples > 8)
    {
        samples = 8;
    }
    for (int i = 0; i < samples * 2; i++)
    {
        zoePrintf("[%2x], ", buffer[i]);
        if (i % 2 == 1)
        {
            zoePrintf("\n");
        }
    }
    zoePrintf("\n");
}

/*
================
Microphone::Update

Reads available 16-bit PCM samples from a connected Logitech microphone, converts them to floats, and runs automatic gain adjustment
================
*/
void Microphone::Update()
{
    if (m_connected)
    {
        if (m_isRecording)
        {
            if (g_usb_devices[m_id] != -1)
            {
                ScopedProfilerSegment sps(0xFFFFFFFF);
                unsigned char *buffer = g_pFrameBuf[m_id];
                memset(buffer, 0, FRAME_BUF_SIZE);
                int numBytes = FRAME_BUF_SIZE;
                int result;
                {
                    ScopedProfilerSegment yellow(0xFFFF00FF);
                    // guess: mode 1 is non-blocking
                    result = lgAudRead(g_usb_devices[m_id], 1, buffer, &numBytes);
                }
                int numValues = numBytes / sizeof(short);
                ASSERT(335, result == LGAUD_SUCCESS);
                ASSERT(336, numBytes < FRAME_BUF_SIZE);
                g_frameBufSize[m_id] = numValues;
                ASSERT(343, numBytes % 2 == 0);
                Convert_16bitPCM_to_32bitFloatPCM((unsigned short *) buffer, numValues, g_pFrameBufFloat[m_id]);
                AutoVolume(this);
            }
        }
    }
}

/*
================
Microphone::Enumerate

Resets the microphone's buffers, opens a connected Logitech USB microphone if one is found, and restores recording state
================
*/
void Microphone::Enumerate()
{
    g_usb_devices[m_id] = -1;
    memset(g_pFrameBuf[m_id], 0, FRAME_BUF_SIZE);
    memset(g_pFrameBufFloat[m_id], 0, (FRAME_BUF_SIZE / 2) * sizeof(float));
    if (m_connected)
    {
        CloseMicrophone(m_id);
    }
    bool microphoneConnected = false;
    if (lgAudEnumerate(m_id, &g_usb_device_desc[m_id]) == LGAUD_SUCCESS)
    {
        lgAudOpenParam openParam;
        openParam.Mode = 2; // recording mode
        openParam.RecordingFormat.Channels = SAMPLING_CHANNELS;
        openParam.RecordingFormat.BitResolution = SAMPLING_BITS;
        openParam.RecordingFormat.SamplingRate = SAMPLING_FREQUENCY;
        openParam.RecordingFormat.BufferMilliseconds = 33;
        if (lgAudOpen(m_id, &openParam, &g_usb_devices[m_id]) != LGAUD_SUCCESS)
        {
            ASSERT(400, 0 && "Can't connect logitech microphone!");
        }
        g_microphoneType[m_id] = E_LOGITECH;
        zoePrintf("Logitech microphone %d: Opened device with handle %d with format:\n\t%dHz\n\t%dbit\n\t%d channel(s)\n\t%dms buffer\n",
            m_id, g_usb_devices[m_id], openParam.RecordingFormat.SamplingRate, openParam.RecordingFormat.BitResolution,
            openParam.RecordingFormat.Channels, openParam.RecordingFormat.BufferMilliseconds);
        microphoneConnected = true;
    }
    if (microphoneConnected)
    {
        m_connected = true;
        SetRecordingVolume(m_recordingVolume);
        if (m_isRecording)
        {
            m_isRecording = false;
            StartRecording();
        }
    }
    else
    {
        zoePrintf("Microphone %d: not connected!\n", m_id);
        g_microphoneType[m_id] = E_NOTHING;
        m_connected = false;
    }
}

/*
================
Microphone::GetBufferData

Copies the latest frame of floating-point samples into buf and writes the sample count to size when connected
================
*/
void Microphone::GetBufferData(float *buf, unsigned int *size)
{
    if (m_connected)
    {
        *size = g_frameBufSize[m_id];
        memcpy(buf, g_pFrameBufFloat[m_id], *size * sizeof(float));
    }
}

/*
================
Microphone::StartRecording

Starts USB audio capture on a connected Logitech microphone if it is not already recording, and marks the microphone as recording
================
*/
void Microphone::StartRecording()
{
    if (m_connected)
    {
        if (!m_isRecording)
        {
            if (g_usb_devices[m_id] != -1)
            {
                if (lgAudStartRecording(g_usb_devices[m_id]) != LGAUD_SUCCESS)
                {
                    ASSERT(474, 0);
                }
                zoePrintf("Logitech microphone %d: Started recording\n", m_id);
            }
        }
    }
    m_isRecording = true;
}

/*
================
Microphone::StopRecording

Stops USB audio capture on a connected Logitech microphone if it is recording, and clears the recording flag
================
*/
void Microphone::StopRecording()
{
    if (m_connected)
    {
        if (m_isRecording)
        {
            if (g_usb_devices[m_id] != -1)
            {
                if (lgAudStopRecording(g_usb_devices[m_id]) != LGAUD_SUCCESS)
                {
                    ASSERT(511, 0);
                }
                zoePrintf("Logitech microphone %d: Stopped recording\n", m_id);
            }
        }
    }
    m_isRecording = false;
}

/*
================
Microphone::PauseRecording
================
*/
void Microphone::PauseRecording()
{
    m_isRecording = false;
}

/*
================
Microphone::ResumeRecording
================
*/
void Microphone::ResumeRecording()
{
    m_isRecording = true;
}

/*
================
Microphone::SetRecordingVolume

Stores the recording volume level in the range 0 to 100
================
*/
void Microphone::SetRecordingVolume(int vol)
{
    ASSERT(592, vol <= 100);
    ASSERT(593, vol >= 0);
    m_recordingVolume = vol;
}

/*
================
MicrophoneManager::Init

Initialises the Logitech USB audio library, creates the microphone slots, and performs an initial update
================
*/
void MicrophoneManager::Init()
{
    int i = 0;
    if (lgAudInit(lgAud_malloc, lgAud_free) != LGAUD_SUCCESS)
    {
        ASSERT(612, 0);
    }
    zoePrintf("Microphone manager online.\n");
    for (i = 0; i < MAX_MICROPHONES; i++)
    {
        g_microphoneType[i] = E_NOTHING;
        g_microphones[i] = new Microphone(i, false);
    }
    Update();
}

/*
================
MicrophoneManager::Destroy

Deletes all microphone instances and shuts down the Logitech USB audio library
================
*/
void MicrophoneManager::Destroy()
{
    for (int i = 0; i < MAX_MICROPHONES; i++)
    {
        delete g_microphones[i];
        g_microphones[i] = NULL;
    }
    if (lgAudDeInit() != LGAUD_SUCCESS)
    {
        ASSERT(654, 0);
    }
    zoePrintf("Microphone manager offline.\n");
}

/*
================
MicrophoneManager::Update

Re-enumerates all microphones when USB devices are added or removed, then updates every microphone slot
================
*/
void MicrophoneManager::Update()
{
    int i = 0;
    int enumNeeded;
    // bit 31 clear: success
    if ((lgAudEnumHint(&enumNeeded) & 0x80000000) == 0)
    {
        if (enumNeeded == 1)
        {
            zoePrintf("Logitech microphones removed/added?\n");
            for (i = 0; i < MAX_MICROPHONES; i++)
            {
                g_microphones[i]->Enumerate();
            }
        }
    }
    for (i = 0; i < MAX_MICROPHONES; i++)
    {
        g_microphones[i]->Update();
    }
}

/*
================
MicrophoneManager::GetMicrophone

Returns the microphone for micId, falling back to the first active microphone or slot 0 when micId is negative
================
*/
Microphone *MicrophoneManager::GetMicrophone(int micId)
{
    if (micId < 0)
    {
        micId = GetNextActiveMicrophoneId(0);
    }
    if (micId < 0)
    {
        return g_microphones[0];
    }
    return g_microphones[micId];
}

/*
================
MicrophoneManager::GetNextActiveMicrophoneId

Returns the slot index of the first connected microphone at or after startId, or -1 if none is connected
================
*/
int MicrophoneManager::GetNextActiveMicrophoneId(int startId)
{
    if (startId < 0)
    {
        startId = 0;
    }
    for (int i = startId; i < MAX_MICROPHONES; i++)
    {
        if (g_microphones[i] != NULL && g_microphones[i]->IsConnected())
        {
            return i;
        }
    }
    return -1;
}

/*
================
MicrophoneManager::GetMaxMicrophones

Returns the maximum number of microphone slots supported
================
*/
int MicrophoneManager::GetMaxMicrophones()
{
    return MAX_MICROPHONES;
}

/*
================
MicrophoneManager::GetNumMicrophones

Counts and returns the number of currently connected microphones
================
*/
unsigned int MicrophoneManager::GetNumMicrophones()
{
    int port = 0;
    unsigned int total = 0;
    while (true)
    {
        port = GetNextActiveMicrophoneId(port);
        bool finished = port < 0;
        if (finished)
        {
            break;
        }
        port++;
        total++;
    }
    return total;
}

/*
================
AutoVolume

Adjusts a microphone's recording volume up or down based on the loudness of its latest sample buffer
================
*/
static void AutoVolume(Microphone *mic)
{
    int id = mic->ID();
    float *values = g_pFrameBufFloat[id];
    unsigned int numValues = g_frameBufSize[id];
    IncreaseIfQuiet(mic, values, numValues);
    DecreaseIfLoud(mic, values, numValues);
}

/*
================
IncreaseIfQuiet

Tracks quiet frames for a microphone and steps its recording volume up toward 100 once the quiet counter reaches 60
================
*/
static void IncreaseIfQuiet(Microphone *mic, float *values, unsigned int numValues)
{
    int &counter = g_quietCounter[mic->ID()];
    int vol = mic->GetRecordingVolume();
    int maxVol = 100;
    bool canIncrease = vol < maxVol;
    if (canIncrease)
    {
        bool quiet = IsQuiet(values, numValues);
        if (quiet)
        {
            counter++;
        }
        else if (counter > 0)
        {
            counter--;
        }
        const int ages = 60;
        bool quietForAges = counter >= ages;
        if (quietForAges)
        {
            int increase = 1;
            vol += increase;
            if (vol <= maxVol)
            {
                mic->SetRecordingVolume(vol);
            }
        }
    }
    else
    {
        counter = 0;
    }
}

/*
================
IsQuiet

Returns true if the mean squared amplitude of every eighth sample in array falls below 0.1
================
*/
static bool IsQuiet(float *array, unsigned int num)
{
    float average = 0.0f;
    unsigned int stride = 8;
    unsigned int samples = 0;
    for (unsigned int i = 0; i < num; i += stride)
    {
        float f = array[i];
        f *= f;
        average += f;
        samples++;
    }
    average /= (float) samples;
    float threshold = 0.1f;
    bool quiet = average < threshold;
    return quiet;
}

/*
================
DecreaseIfLoud

Scales a microphone's recording volume down to 80 percent when its sample buffer is too loud
================
*/
static void DecreaseIfLoud(Microphone *mic, float *array, unsigned int num)
{
    bool loud = IsLoud(array, num);
    if (loud)
    {
        float vol = (float) mic->GetRecordingVolume();
        float scale = 0.8f;
        float newVol = vol * scale;
        mic->SetRecordingVolume((int) newVol);
    }
}

/*
================
IsLoud

Returns true if more than 20 percent of every eighth sample in array has a squared amplitude above 0.9
================
*/
static bool IsLoud(float *array, unsigned int num)
{
    unsigned int stride = 8;
    unsigned int total = 0;
    unsigned int baddies = 0;
    for (unsigned int i = 0; i < num; i += stride)
    {
        float f = array[i];
        total++;
        f *= f;
        float threshold = 0.9f;
        bool saturated = f > threshold;
        if (saturated)
        {
            baddies++;
        }
    }
    float fraction = (float) baddies / (float) total;
    float allowed = 0.2f;
    bool loud = fraction > allowed;
    return loud;
}
}
