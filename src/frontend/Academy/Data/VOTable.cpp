// VOTable.cpp -- lookup table mapping Academy voice-over IDs to their video filenames

#include "game.h"

namespace Academy
{
/*
================
VOTable::VOTable

Registers the video filenames for the Academy's main intro and its four lessons
(pitch, accuracy, breathing, and harmony). Each lesson maps its intro, win, lose,
and outro voice-over IDs to 8.3 video filenames.
================
*/
VOTable::VOTable()
{
    AddRecord("Main_Intro", "MAIN_I~1.VID");
    AddRecord("Main_IntroA", "MAIN_I~2.VID");
    AddRecord("Main_IntroB", "MAIN_I~3.VID");

    AddRecord("Pitch_Intro", "PITCH_~1.VID");
    AddRecord("Pitch_Win", "PI7151~1.VID");
    AddRecord("Pitch_Lose", "PITCH_~2.VID");
    AddRecord("Pitch_Outro", "PITCH_~4.VID");
    AddRecord("Pitch_Outro_FirstTime", "PITCH_~3.VID");

    AddRecord("Accuracy_Intro", "ACCURA~1.VID");
    AddRecord("Accuracy_Win", "AC0C02~1.VID");
    AddRecord("Accuracy_Lose", "ACCURA~2.VID");
    AddRecord("Accuracy_Outro", "ACCURA~4.VID");
    AddRecord("Accuracy_Outro_FirstTime", "ACCURA~3.VID");

    AddRecord("Breathing_Intro", "BREATH~1.VID");
    AddRecord("Breathing_Win", "BRD4E7~1.VID");
    AddRecord("Breathing_Lose", "BREATH~2.VID");
    AddRecord("Breathing_Outro", "BREATH~4.VID");
    AddRecord("Breathing_Outro_FirstTime", "BREATH~3.VID");

    AddRecord("Harmony_Intro", "HARMON~1.VID");
    AddRecord("Harmony_Win", "HA815E~1.VID");
    AddRecord("Harmony_Lose", "HARMON~2.VID");
    AddRecord("Harmony_Outro", "HARMON~4.VID");
    AddRecord("Harmony_Outro_FirstTime", "HARMON~3.VID");
}

/*
================
VOTable::~VOTable
================
*/
VOTable::~VOTable()
{
}

/*
================
VOTable::GetInstance

Returns the single shared voice-over lookup table, creating it on the first call
================
*/
VOTable *VOTable::GetInstance()
{
    static VOTable gTable;
    return &gTable;
}

/*
================
VOTable::GetRecord

Requires a known voice-over ID. A missing ID triggers an assertion and falls back to NULL if execution continues.
================
*/
const VOTable::Record *VOTable::GetRecord(const std::string &id) const
{
    std::map<std::string, VOTable::Record>::const_iterator it = m_Records.find(id);
    ASSERT(127, it != m_Records.end());
    return it != m_Records.end() ? &it->second : NULL;
}

/*
================
VOTable::AddRecord

Registers a voice-over ID with its video filename under the Academy directory.
Duplicate IDs fail an assertion and are ignored.
================
*/
void VOTable::AddRecord(const std::string &id, const std::string &filename)
{
    std::map<std::string, VOTable::Record>::const_iterator it = m_Records.find(id);
    ASSERT(139, it == m_Records.end());

    if (it == m_Records.end())
    {
        VOTable::Record rec;
        rec.m_filename = "frontend/academy/" + filename;

        m_Records.insert(std::make_pair(id, rec));
    }
}
}
