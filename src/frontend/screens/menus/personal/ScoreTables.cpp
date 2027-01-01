// ScoreTables.cpp -- screen showing the first five scores in list order

#include "game.h"
#include "zoeMath.h"

static unsigned int RED = Frontend::RED_MASK | Frontend::ALPHA_MASK;

namespace Frontend
{
/*
================
ScoreTablesScreen::ScoreTablesScreen

Sets up the score tables screen, seeds five placeholder scores from the content pack, and sets BarrelSelect as the next screen
================
*/
ScoreTablesScreen::ScoreTablesScreen(const std::string &name)
{
    m_name = name;
    m_transitionOnTime = 0.3f;
    m_transitionOffTime = 0.3f;
    m_worldHelper.m_scriptName = "scripts/stables.lua";
    for (unsigned int i = 1; i < 6; i++)
    {
        Score score;
        score.SetSongId(g_contentPack->m_songs[i]->GetID());
        score.SetTotal(i * 10000);
        m_scores.push_back(score);
    }
    m_nextScreen = "BarrelSelect";
}

/*
================
ScoreTablesScreen::~ScoreTablesScreen
================
*/
ScoreTablesScreen::~ScoreTablesScreen()
{
}

/*
================
ScoreTablesScreen::UpdateInput

Moves to the next screen and turns the frontend background on when the player presses confirm
================
*/
void ScoreTablesScreen::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            TransitionTo(m_nextScreen);
            g_FE->SetDrawBackground(true);
        }
    }
}

/*
================
ScoreTablesScreen::UpdateActive
================
*/
void ScoreTablesScreen::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
}

/*
================
ScoreTablesScreen::Draw
================
*/
void ScoreTablesScreen::Draw()
{
    Screen::Draw();
}

/*
================
ScoreTablesScreen::OnEnter

Enables the frontend background and fills the five high-score text fields with each score's song name and total
================
*/
void ScoreTablesScreen::OnEnter()
{
    Screen::OnEnter();
    g_FE->SetDrawBackground(true);

    char buffer[256];
    std::list<Score>::iterator it;
    it = m_scores.begin();
    glScene::Text *score;
    Data::Song *song;

    song = g_contentPack->GetSong(it->GetSongId());
    score = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "highscores_1");
    ASSERT(89, score);
    sprintf(buffer, "1    %s\n    %d", song->GetName().c_str(), (unsigned int) it->GetTotal());
    score->m_text = std::string(buffer);

    it++;

    song = g_contentPack->GetSong(it->GetSongId());
    score = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "highscores_2");
    ASSERT(97, score);
    sprintf(buffer, "2    %s\n    %d", song->GetName().c_str(), (unsigned int) it->GetTotal());
    score->m_text = std::string(buffer);

    it++;

    song = g_contentPack->GetSong(it->GetSongId());
    score = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "highscores_3");
    ASSERT(105, score);
    sprintf(buffer, "3    %s\n    %d", song->GetName().c_str(), (unsigned int) it->GetTotal());
    score->m_text = std::string(buffer);

    it++;

    song = g_contentPack->GetSong(it->GetSongId());
    score = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "highscores_4");
    ASSERT(113, score);
    sprintf(buffer, "4    %s\n    %d", song->GetName().c_str(), (unsigned int) it->GetTotal());
    score->m_text = std::string(buffer);

    it++;

    song = g_contentPack->GetSong(it->GetSongId());
    score = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "highscores_5");
    ASSERT(121, score);
    sprintf(buffer, "5    %s\n    %d", song->GetName().c_str(), (unsigned int) it->GetTotal());
    score->m_text = std::string(buffer);
}

/*
================
ScoreTablesScreen::OnExit
================
*/
void ScoreTablesScreen::OnExit()
{
    Screen::OnExit();
}

/*
================
ScoreTablesScreen::UnloadAssets
================
*/
void ScoreTablesScreen::UnloadAssets()
{
}

/*
================
ScoreTablesScreen::LoadAssets
================
*/
void ScoreTablesScreen::LoadAssets()
{
}
}
