// PitchHistory.cpp -- records sung pitch samples and hit target notes over a song

#include "game.h"
#include "zoeMath.h"

static unsigned int MAX_FRAMES_PER_SONG = 32400;

/*
================
PitchHistory::PitchHistory

Reserves history buffers for a full song and allocates the last-target note record
================
*/
PitchHistory::PitchHistory()
    : m_lastTarget(NULL)
{
    m_samples.reserve(MAX_FRAMES_PER_SONG);
    m_targetsHit.reserve(MAX_FRAMES_PER_SONG);
    m_correctNotes.reserve(MAX_FRAMES_PER_SONG / 2);
    m_lastTarget = new SongData::Note;
}

/*
================
PitchHistory::~PitchHistory

Frees the last-target note record
================
*/
PitchHistory::~PitchHistory()
{
    delete m_lastTarget;
}

/*
================
PitchHistory::Clear

Clears all recorded pitch samples, target hits, and matched notes
================
*/
void PitchHistory::Clear()
{
    m_samples.clear();
    m_targetsHit.clear();
    m_correctNotes.clear();
}

/*
================
PitchHistory::InputSample

Appends a detected pitch sample for the current frame
================
*/
void PitchHistory::InputSample(const float sample)
{
    ASSERT(41, m_samples.capacity() > m_samples.size() + 1 && "Vector being resized in-game - reserve more space in ctor!");
    m_samples.push_back(sample);
}

/*
================
PitchHistory::InputTarget

Records whether the player hit the current target note and adds or extends the
matched note bar. Snaps note start and end times to the target boundaries when
close enough.
================
*/
void PitchHistory::InputTarget(const float time, const bool hit, const SongData::Note *const target, const SongRenderer::Bar *const targetBar)
{
    ASSERT(52, m_correctNotes.capacity() > m_correctNotes.size() + 1 && "Vector being resized in-game - reserve more space in ctor!");
    ASSERT(54, m_targetsHit.capacity() > m_targetsHit.size() + 1 && "Vector being resized in-game - reserve more space in ctor!");
    const unsigned int targetNote = target != NULL ? target->GetNote() : 0;
    bool newNote = true;
    if (m_targetsHit.size() != 0 && m_correctNotes.size() != 0 && target != NULL)
    {
        if (targetNote == m_targetsHit.back() && targetNote == m_correctNotes.back().GetNote() && time <= m_lastTarget->GetEndTime())
        {
            newNote = false;
        }
    }
    if (targetNote >= 37 && hit)
    {
        float snapTime = 0.0f;
        static const float snapDistance = 28.0f;
        static const float minSnapTime = 0.05f;
        float barWidth = targetBar->GetWidth();
        float noteLength = target->GetLength();
        if (barWidth <= 44.0f)
        {
            snapTime = noteLength;
        }
        else
        {
            const float conversionFactor = noteLength / barWidth;
            snapTime = conversionFactor * snapDistance;
        }
        if (snapTime < minSnapTime)
        {
            snapTime = minSnapTime;
        }
        if (newNote)
        {
            bool closeToStart = false;
            bool closeToEnd = false;
            float startTime = time;
            float endTime = time;
            if (time - target->GetStartTime() < snapTime)
            {
                startTime = target->GetStartTime();
                closeToStart = true;
            }
            if (target->GetEndTime() - time < snapTime)
            {
                endTime = target->GetEndTime();
                closeToEnd = true;
            }
            SongData::Note note(targetNote, false, startTime, endTime);
            note.CloseToTargetStart(closeToStart);
            note.CloseToTargetEnd(closeToEnd);
            m_correctNotes.push_back(note);
        }
        else
        {
            float endTime = time;
            if (target->GetEndTime() - time < snapTime)
            {
                endTime = target->GetEndTime();
                m_correctNotes.back().CloseToTargetEnd(true);
            }
            m_correctNotes.back().SetEndTime(endTime);
        }
    }
    m_targetsHit.push_back(hit ? targetNote : 0);
    if (target != NULL)
    {
        *m_lastTarget = *target;
    }
}

/*
================
PitchHistory::FillVectorWithNotes

Appends all recorded hit notes that fall completely within the given time range to out
================
*/
void PitchHistory::FillVectorWithNotes(std::vector<SongData::Note> &out, const float startTime, const float endTime)
{
    if (!m_correctNotes.empty())
    {
        std::vector<SongData::Note>::iterator i;
        for (i = m_correctNotes.begin(); i != m_correctNotes.end(); ++i)
        {
            if (startTime <= i->GetStartTime() && i->GetEndTime() <= endTime)
            {
                out.push_back(*i);
            }
        }
    }
}

/*
================
PitchHistory::GetLastestTargetHit

Returns the most recently recorded target note hit, or 0 if the last frame was a miss
================
*/
unsigned int PitchHistory::GetLastestTargetHit()
{
    const unsigned int lastestTargetHit = m_targetsHit.back();
    return lastestTargetHit;
}

/*
================
PitchHistory::CalculateLengthOfHitNotes

Returns the total duration of hit notes whose start times fall within the given page
================
*/
float PitchHistory::CalculateLengthOfHitNotes(SongData::Page *currentPage)
{
    float timePageHit = 0.0f;
    bool breakLoop = false;
    float vectorSize = m_correctNotes.size();
    if (!m_correctNotes.empty())
    {
        std::vector<SongData::Note>::iterator i = m_correctNotes.end();
        do
        {
            --i;
            if (i->GetStartTime() >= currentPage->GetStartTime() && i->GetStartTime() <= currentPage->GetEndTime())
            {
                timePageHit += (i->GetEndTime() - i->GetStartTime());
            }
        } while (i != m_correctNotes.begin());
        // This loop has no effect on the result
        std::vector<SongData::Note>::iterator j;
        for (i = m_correctNotes.begin(), j = currentPage->m_notes.begin(); i != m_correctNotes.end() && j != currentPage->m_notes.end(); ++i, ++j)
        {
            int k = 0;
        }
    }
    return timePageHit;
}

/*
================
PitchHistory::FindPageBoundaries

begin points to the earliest hit note that starts at or after the page's start, or the last note if none does.
end points to the latest hit note that ends by the page's end, or the first note if none does.
================
*/
void PitchHistory::FindPageBoundaries(const SongData::Page &page, std::vector<SongData::Note>::iterator &begin, std::vector<SongData::Note>::iterator &end)
{
    float pageStart = page.GetStartTime();
    float pageEnd = page.GetEndTime();
    std::vector<SongData::Note>::iterator i;
    begin = m_correctNotes.end() - 1;
    end = m_correctNotes.begin();
    for (i = m_correctNotes.begin(); i != m_correctNotes.end(); ++i)
    {
        if (pageStart <= i->GetStartTime())
        {
            if (i->GetStartTime() < begin->GetStartTime())
            {
                begin = i;
            }
        }
        if (i->GetEndTime() <= pageEnd)
        {
            if (i->GetEndTime() > end->GetEndTime())
            {
                end = i;
            }
        }
    }
}
