// SongLoader.cpp -- loads a song's pages, notes and lyrics from XML

#include "game.h"

#include <iostream.inl>

namespace SongData
{
/*
================
SongLoader::Load

Loads a song's pages, notes and lyrics from an XML file into song.
A note of MIDI number 36 gets an empty syllable, and lasts 0.017 seconds up to its start time.
================
*/
void SongLoader::Load(const std::string &filename, Song *song)
{
    ASSERT(25, song);
    TiXmlDocument doc;
    LoadXML(filename, &doc);
    Song song_data;
    TiXmlElement *root = doc.RootElement();
    ASSERT(35, root);
    TiXmlElement *pages = (TiXmlElement *) root->FirstChild("Pages");
    ASSERT(37, pages);
    TiXmlElement *page = NULL;
    for (TiXmlNode *node_page = pages->IterateChildren(NULL); node_page != NULL; node_page = pages->IterateChildren(node_page))
    {
        TiXmlElement *page = node_page->ToElement();
        if (page == NULL)
        {
            continue;
        }
        unsigned int id = atoi(page->Attribute("id"));
        bool spoken = atoi(page->Attribute("spoken")) != 0;
        char *pmicrophone = (char *) page->Attribute("microphone");
        Player::PlayerMicHolder microphone = Player::PlayerMicHolder_NOP;
        if (pmicrophone != NULL)
        {
            if (strcmp(pmicrophone, "player1") == 0)
            {
                microphone = Player::PlayerMicHolder_Player1;
            }
            if (strcmp(pmicrophone, "player2") == 0)
            {
                microphone = Player::PlayerMicHolder_Player2;
            }
            if (strcmp(pmicrophone, "both") == 0)
            {
                microphone = Player::PlayerMicHolder_Together;
            }
        }
        Page page_data(id, spoken, microphone);
        TiXmlElement *notes = (TiXmlElement *) page->FirstChild("Notes");
        ASSERT(66, notes);
        unsigned int count = 0;
        const unsigned int MAX_SENSIBLE_NOTES = 5000;
        for (TiXmlNode *node = notes->IterateChildren(NULL); node != NULL; node = notes->IterateChildren(node))
        {
            TiXmlElement *note = node->ToElement();
            if (note == NULL)
            {
                continue;
            }
            ASSERT(79, count < MAX_SENSIBLE_NOTES);
            count++;
            char midi_note = atoi(note->Attribute("midi_note"));
            bool special_note = atoi(note->Attribute("special")) != 0;
            float start_time = atof(note->Attribute("start"));
            float end_time = atof(note->Attribute("end"));
            if (midi_note == 36)
            {
                end_time = start_time;
                start_time -= 0.017f;
            }
            Note note_data(midi_note, special_note, start_time, end_time);
            page_data.m_notes.push_back(note_data);
            const char *noteText = note->GetText();
            if (noteText == NULL)
            {
                zoePrintf("\n\n Error\n Found note with no text\n");
            }
            ASSERT(103, noteText);
            Syllable text(midi_note != 36 ? note->GetText() : "");
            page_data.m_syllables.push_back(text);
        }
        page_data.CalculateNoteRange();
        song_data.m_pages.push_back(page_data);
    }
    *song = song_data;
}
}
