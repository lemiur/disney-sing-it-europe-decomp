// PitchDetection.cpp -- tracks a microphone's vocal pitch using FFT and pitch detection

#include "game.h"
#include "zoeMath.h"

const float PitchDetection::kHarmonicTolerance = 0.03f;
static const float PITCH_DETECTION_SAMPLE_RATE = 2756.25f;

/*
================
PitchDetection::PitchDetection

Tries to connect the microphone and enables playback. Builds a resampling, buffering and gain chain feeding the 256-sample pitch detector.
================
*/
PitchDetection::PitchDetection(const unsigned int micID)
    : m_source(NULL), m_microphoneId(micID)
{
    m_targetFrequency = 0.0f;
    m_pThisMic = NULL;
    m_pMicInputBuffer = new float[Audio::kTransformSize];
    ASSERT(48, m_pMicInputBuffer);
    m_pFftAmplitudeBuffer = new float[Audio::kTransformSize];
    ASSERT(50, m_pFftAmplitudeBuffer);
    {
        Audio::NewMicFactory &factory = Audio::GetNewMicFactory();
        m_newmic = &factory.GetMic(micID);
        ASSERT(76, m_newmic);
        m_newmic->TryConnect();
        unsigned int size = Audio::kTransformSize;
        m_source = new Audio::MicAdaptor(m_newmic);
        float pitchUp = m_newmic->GetSampleRate() / PITCH_DETECTION_SAMPLE_RATE;
        zoePrintf("Pitch up is %f from %d hz\n", pitchUp, m_newmic->GetSampleRate());
        m_source = new Audio::PitchUpSource(*m_source, size, pitchUp);
        m_source = new Audio::AccumulatingSource(*m_source, size);
        m_source = new Audio::AutoGainSource(*m_source, size);
        m_newmic->SetPlayback(true);
    }
    SetPDA();
}

/*
================
PitchDetection::~PitchDetection

Disables microphone playback and frees the audio filter chain, pitch detector, and FFT buffers
================
*/
PitchDetection::~PitchDetection()
{
    m_newmic->SetPlayback(false);
    delete m_source;
    zoePrintf("~PitchDetection at %x\n", this);
    ASSERT(119, this);
    zoePrintf("PDA at %x\n", m_pPDA);
    delete m_pPDA;
    m_pPDA = NULL;
    zoePrintf("amp at %x\n", m_pFftAmplitudeBuffer);
    delete[] m_pFftAmplitudeBuffer;
    m_pFftAmplitudeBuffer = NULL;
    zoePrintf("mic at %x\n", m_pMicInputBuffer);
    delete[] m_pMicInputBuffer;
    m_pMicInputBuffer = NULL;
    zoePrintf("~PitchDetection exits\n");
}

/*
================
PitchDetection::Update

Updates pitch for a target in Hz. Reads and scales the profile volume and checks the connection without applying the volume.
================
*/
void PitchDetection::Update(float targetFrequency)
{
    ASSERT(138, targetFrequency > 0.0f);
    m_targetFrequency = targetFrequency;
    bool doFft = true;
    if (doFft)
    {
        UpdateFft();
    }
    int iVolume = 0;
    switch (m_microphoneId)
    {
    case 0:
        Profile_Space::getProfile()->GetMicrophone01Volume(iVolume);
        break;
    case 1:
        Profile_Space::getProfile()->GetMicrophone02Volume(iVolume);
        break;
    default:
        ASSERT(162, 0);
    }
    float fVolume = iVolume / 10.0f;
    Audio::NewMic *mic = m_newmic;
    mic->IsConnected();
}

/*
================
PitchDetection::GetCurrentNoteInfo
================
*/
const MidiInfo::MidiNoteInfo *PitchDetection::GetCurrentNoteInfo() const
{
    return StaticSingleton<MidiInfo>::Instance().GetNoteInfo(m_fundamentalFrequency);
}

/*
================
PitchDetection::GetCurrentNoteName
================
*/
const char *PitchDetection::GetCurrentNoteName() const
{
    return StaticSingleton<MidiInfo>::Instance().GetNoteName(m_fundamentalFrequency);
}

/*
================
PitchDetection::GetCurrentMidiNote
================
*/
float PitchDetection::GetCurrentMidiNote() const
{
    return StaticSingleton<MidiInfo>::Instance().GetMidiNote(m_fundamentalFrequency);
}

/*
================
PitchDetection::IsHarmonic

Tests whether the ratio of the two frequencies in Hz lies within 0.03 of an integer, including the limits
================
*/
bool PitchDetection::IsHarmonic(float fundamentalFreq, float testFreq) const
{
    ASSERT(203, ( fundamentalFreq > 0.0f ) && ( testFreq > fundamentalFreq ));
    bool isHarmonic = false;
    float thisMultiple = testFreq / fundamentalFreq;
    int fundamentalIntegral = (int) (thisMultiple + 0.5f);
    float minRange = fundamentalIntegral - kHarmonicTolerance;
    float maxRange = fundamentalIntegral + kHarmonicTolerance;
    if (thisMultiple >= minRange && thisMultiple <= maxRange)
    {
        isHarmonic = true;
    }
    return isHarmonic;
}

/*
================
PitchDetection::SetPDA

Gives SuperSimplePDA the amplitude buffer and the duration of 256 samples at 2756.25 Hz in seconds
================
*/
void PitchDetection::SetPDA()
{
    ASSERT(224, m_pFftAmplitudeBuffer);
    float timescale = Audio::kTransformSize / PITCH_DETECTION_SAMPLE_RATE;
    m_pPDA = new Audio::SuperSimplePDA(*m_newmic, m_pFftAmplitudeBuffer, Audio::kTransformSize, timescale);
    ASSERT(248, m_pPDA);
}

/*
================
PitchDetection::UpdateFft

Pulls the latest microphone samples into the input buffer, computes the FFT amplitude spectrum, and updates the detected frequency
================
*/
void PitchDetection::UpdateFft()
{
    ScopedProfilerSegment gold(0xFFD700FF);
    unsigned int bufferSize = Audio::kTransformSize * sizeof(float);
    float *buffer = m_pMicInputBuffer;
    memset(buffer, 0, bufferSize);
    {
        ScopedProfilerSegment pink(0xFF8080FF);
        float time = GetPrevFrameTime();
        m_source->Update(time);
        unsigned int numFloats = m_source->NumValues();
        const float *values = m_source->GetValues();
        unsigned int copyFloats = numFloats > Audio::kTransformSize ? Audio::kTransformSize : numFloats;
        memcpy(buffer, values, copyFloats * sizeof(float));
    }
    StaticSingleton<Fourier>::Instance().ComputeAmplitude(m_pMicInputBuffer, m_pFftAmplitudeBuffer);
    SetCurrentFrequency();
}

/*
================
PitchDetection::SetCurrentFrequency

Feeds the target frequency to the pitch detector, runs its calculation, and stores the resulting fundamental frequency
================
*/
void PitchDetection::SetCurrentFrequency()
{
    ASSERT(286, m_pPDA);
    m_pPDA->SetTargetFrequency(m_targetFrequency);
    m_pPDA->Calculate();
    m_fundamentalFrequency = m_pPDA->GetFundamentalFrequency();
}

/*
================
PitchDetection::StartMicrophone

Acquires the legacy microphone handle for this detector's ID and starts recording if it is connected
================
*/
void PitchDetection::StartMicrophone()
{
    ASSERT(298, !m_pThisMic);
    m_pThisMic = zoeMicrophone::MicrophoneManager::GetMicrophone(m_microphoneId);
    ASSERT(300, m_pThisMic);
    if (m_pThisMic->IsConnected())
    {
        m_pThisMic->StartRecording();
    }
}

/*
================
PitchDetection::StopMicrophone

Stops recording on the legacy microphone handle if it is connected and clears the pointer
================
*/
void PitchDetection::StopMicrophone()
{
    ASSERT(307, m_pThisMic);
    if (m_pThisMic->IsConnected())
    {
        m_pThisMic->StopRecording();
    }
    m_pThisMic = NULL;
}
