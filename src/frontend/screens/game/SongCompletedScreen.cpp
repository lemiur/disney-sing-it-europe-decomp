// SongCompletedScreen.cpp -- post-song menu for replaying, choosing another song, saving or returning to the main menu

#include "game.h"
#include "zoeMath.h"

static unsigned int RED = Frontend::RED_MASK | Frontend::ALPHA_MASK;

namespace Frontend
{
std::string SongCompletedScreenLuaPrefix("ENDSONG");
}

namespace Frontend
{
/*
================
SongCompletedScreen::SongCompletedScreen

Sets up the post-song screen with its scene script and four menu buttons: replay song, choose new song, save game and main menu
================
*/
SongCompletedScreen::SongCompletedScreen(const std::string &name)
    : SingItGenericMenuScreen(SongCompletedScreenLuaPrefix)
{
    m_name = name;
    m_transitionOnTime = 0.3f;
    m_transitionOffTime = 0.3f;
    m_worldHelper.m_scriptName = "scripts/endsng.lua";
    m_nextScreen = "MainMenu";
    for (int num = 0; num < 4; num++)
    {
        m_menu.AddItem(new glSceneButtonMenuItem);
    }
    m_menu.SetSelectedItemNum(0);
}

/*
================
SongCompletedScreen::~SongCompletedScreen
================
*/
SongCompletedScreen::~SongCompletedScreen()
{
}

/*
================
SongCompletedScreen::ChooseNewSong

Returns to the song-selection, gig-mode or academy screen that matches the mode just played
================
*/
void SongCompletedScreen::ChooseNewSong()
{
    std::string nxtScreen;
    GameInput *input = g_FE->GetGameInput();
    switch (input->m_gameMode)
    {
    case GameInput::kSingle:
        if (input->m_gigMode)
        {
            nxtScreen = "GigModeSingle";
        }
        else if (input->m_hideOSD)
        {
            nxtScreen = "SongSelectChallengeOnYourOwn";
        }
        else
        {
            nxtScreen = "SongSelectSolo";
        }
        break;
    case GameInput::kDuet:
        if (input->m_gigMode)
        {
            nxtScreen = "GigModeMulti";
        }
        else
        {
            nxtScreen = "SongSelectDuet";
        }
        break;
    case GameInput::kVersus:
        nxtScreen = "SongSelectVersus";
        break;
    case GameInput::kAcademy:
        nxtScreen = "AcademyMenu";
        break;
    case GameInput::kSingleMicDuet:
        nxtScreen = "SongSelectDuet";
        break;
    case GameInput::kTeamVersus:
        nxtScreen = "TeamSongSelectVersus";
        break;
    case GameInput::kTeamDuet:
        nxtScreen = "TeamSongSelectDuet";
        break;
    default:
        nxtScreen = "SongSelectSolo";
        break;
    }
    TransitionTo(nxtScreen);
}

/*
================
SongCompletedScreen::ReplaySong

Marks the song as being replayed and transitions back to the gameplay screen
================
*/
void SongCompletedScreen::ReplaySong()
{
    bRetrySong = true;
    TransitionTo("SingItGame");
}

/*
================
SongCompletedScreen::SaveGame

Requests an autosave and chooses the next screen for the current mode
================
*/
void SongCompletedScreen::SaveGame()
{
    AutoSave::Save();
    ChooseNewSong();
}

/*
================
SongCompletedScreen::UpdateInput

Runs the selected menu action (replay, choose new song, save or main menu) on Go, or transitions to the high scores screen on Back
================
*/
void SongCompletedScreen::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            int selectedButtonNum = m_menu.GetSelectedItemNum();
            switch (selectedButtonNum)
            {
            case 0:
                ReplaySong();
                break;
            case 1:
                ChooseNewSong();
                break;
            case 2:
                SaveGame();
                break;
            case 3:
                TransitionTo("MainMenu");
                break;
            }
        }
        else if (pad->IsPressed(zoePad::Pad::kBack, 0))
        {
            TransitionTo("HighScores");
        }
    }
}

/*
================
SongCompletedScreen::UpdateActive
================
*/
void SongCompletedScreen::UpdateActive(const float elapsed)
{
    SingItGenericMenuScreen::UpdateActive(elapsed);
}

/*
================
SongCompletedScreen::Draw
================
*/
void SongCompletedScreen::Draw()
{
    Screen::Draw();
}

/*
================
SongCompletedScreen::OnEnter

Enters the menu on the first button and plays the score-table expanding sound. Enables the video background and clears the replay flag.
================
*/
void SongCompletedScreen::OnEnter()
{
    SingItGenericMenuScreen::OnEnter();
    m_menu.SetWorld(m_worldHelper.m_world);
    m_menu.OnEnter(false);
    m_menu.SetSelectedItemNum(0);
    Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent(kFrontEndSoundScoreTableExpanding);
    if (pEvent != NULL)
    {
        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
    }
    g_FE->UseVideoBackground();
    g_FE->SetDrawBackground(true);
    bRetrySong = false;
}

/*
================
SongCompletedScreen::OnExit

Exits the menu, hides the frontend background when replaying the song and plays the score-table shrinking sound
================
*/
void SongCompletedScreen::OnExit()
{
    SingItGenericMenuScreen::OnExit();
    if (bRetrySong)
    {
        g_FE->SetDrawBackground(false);
    }
    Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent(kFrontEndSoundScoreTableShrinking);
    if (pEvent != NULL)
    {
        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
    }
}

/*
================
SongCompletedScreen::UnloadAssets
================
*/
void SongCompletedScreen::UnloadAssets()
{
}

/*
================
SongCompletedScreen::LoadAssets
================
*/
void SongCompletedScreen::LoadAssets()
{
}
}
