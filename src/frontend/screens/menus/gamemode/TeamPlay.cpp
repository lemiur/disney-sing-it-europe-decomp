// TeamPlay.cpp -- team setup screen and match controller for Team Play mode

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
enum { BUTTON_TP_SETTEAM1 = 0, BUTTON_TP_SETTEAM2 = 1 };

/*
================
TeamPlayScreen::TeamPlayScreen

Sets up the team-selection screen with its three main buttons and six-slot
scrolling picker. Both teams start with two players and distinct default team names.
================
*/
TeamPlayScreen::TeamPlayScreen(const std::string &name)
    : SingItGenericMenuScreen(name), m_scrollMenu(name), m_stage(0)
{
    m_name = name;
    m_transitionOnTime = 0.3f;
    m_transitionOffTime = 0.3f;
    m_worldHelper.m_scriptName = "scripts/teamplay.lua";
    for (int num = 0; num < 3; num++)
    {
        m_menu.AddItem(new glSceneButtonMenuItem);
    }
    m_menu.SetSelectedItemNum(0);
    for (int num = 0; num < 6; num++)
    {
        m_scrollMenu.AddItem(new glSceneButtonMenuItem);
    }
    m_scrollMenu.SetSelectedItemNum(0);
    m_scrollMenu.SetSelectionCB(TeamPlayScreen::ScrollSelectionActionStatic, this);
    m_teamType[0] = 1;
    m_teamType[1] = 0;
    m_teamPlayerNum[0] = m_teamPlayerNum[1] = 2;
    m_cancelled = false;
}

/*
================
TeamPlayScreen::~TeamPlayScreen
================
*/
TeamPlayScreen::~TeamPlayScreen()
{
}

/*
================
TeamPlayScreen::UpdateInput

Handles controller confirm and back presses while no scroll animation is playing.
Confirming a team opens the scrolling name and size picker, confirming the third
button stores the teams and advances to TeamRound, and back cancels or leaves the screen.
================
*/
void TeamPlayScreen::UpdateInput()
{
    if (m_state != 0)
    {
        return;
    }
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad == NULL)
    {
        return;
    }
    if (m_menu.IsFocused())
    {
        if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            int selectedButtonNum = m_menu.GetSelectedItemNum();
            if (selectedButtonNum == 2)
            {
                TeamPlayGameAction::GetTeamPlayAction()->SetPlayerData(m_teamType, m_teamPlayerNum);
                TransitionTo("TeamRound");
                g_FE->PlaySound(kFrontEndSoundMenuSelect);
            }
            else
            {
                ASSERT(101, (selectedButtonNum == BUTTON_TP_SETTEAM1) || (selectedButtonNum == BUTTON_TP_SETTEAM2));
                int team = selectedButtonNum != BUTTON_TP_SETTEAM1;
                m_menu.SetFocus(false);
                m_scrollMenu.SetFocus(true);
                m_scrollMenu.SetActivePlayer(team);
                StartScrollSelection(team, 0);
                g_FE->PlaySound(kFrontEndSoundScoreTableExpanding);
            }
        }
        else if (pad->IsPressed(zoePad::Pad::kBack, 0))
        {
            m_menu.SetTransitioningBack();
            TransitionBack();
        }
    }
    else
    {
        if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            m_scrollMenu.DoButtonAction();
            g_FE->PlaySound(kFrontEndSoundScoreTableExpanding);
        }
        else if (pad->IsPressed(zoePad::Pad::kBack, 0))
        {
            ScrollSelectionAction(-1);
            m_menu.SetFocus(true);
            m_scrollMenu.SetFocus(false);
            m_stage = 0;
            g_FE->PlaySound(kFrontEndSoundMenuSelect);
        }
    }
}

/*
================
TeamPlayScreen::StartScrollSelection

Opens the scrolling picker for the given team and hides the main buttons.
Stage 0 fills the picker with the ten team names (string IDs 406 to 415), and
stage 1 fills it with team sizes from 1 to 4.
================
*/
void TeamPlayScreen::StartScrollSelection(int team, int stage)
{
    m_worldHelper.RunGlSceneScript("OnScrollMenuRollout");
    m_worldHelper.RunGlSceneScript("OnHideButtons");
    m_state = 1;
    m_activeTeam = team;
    std::vector<std::string> names;
    if (stage == 0)
    {
        subtitleText->m_text = Language::GetString(Language::GetStringId("MULTIPLAYER_ChooseTeamName"));
        for (int i = 0; i < 10; i++)
        {
            names.push_back(Language::GetString(i + 406));
        }
    }
    else
    {
        subtitleText->m_text = Language::GetString(Language::GetStringId("MULTIPLAYER_ChooseTeamSize"));
        names.push_back("1");
        names.push_back("2");
        names.push_back("3");
        names.push_back("4");
    }
    m_scrollMenu.PopulateChoices(names);
    m_scrollMenu.SetFocusedEntry(stage == 0 ? m_teamType[team] : m_teamPlayerNum[team] - 1);
}

/*
================
TeamPlayScreen::ScrollSelectionAction

Records the player's choice from the scrolling picker and starts rolling the picker
back in. Passing -1 cancels editing. Choosing the other team's name keeps the picker open.
================
*/
void TeamPlayScreen::ScrollSelectionAction(int which)
{
    bool success = true;
    if (which == -1)
    {
        m_cancelled = true;
    }
    else if (m_stage == 0)
    {
        m_chosenTeam = which + m_scrollMenu.GetVirtualScroll();
        if (m_chosenTeam == m_teamType[1 - m_activeTeam])
        {
            success = false;
        }
        else
        {
            m_stage = 1;
        }
    }
    else
    {
        m_stage = 0;
        m_chosenNum = m_scrollMenu.GetVirtualScroll() + which + 1;
    }
    if (success)
    {
        m_worldHelper.RunGlSceneScript("OnScrollMenuRollin");
        m_state = 2;
        if (m_cancelled || m_stage == 0)
        {
            m_worldHelper.RunGlSceneScript("OnShowButtons");
        }
    }
}

/*
================
TeamPlayScreen::UpdateActive

Advances the menus and tracks the scroll picker's rollout and rollin animations.
After the picker closes, it opens the size list or returns focus to the main menu.
Only a completed selection changes the team and its labels.
================
*/
void TeamPlayScreen::UpdateActive(const float elapsed)
{
    SingItGenericMenuScreen::UpdateActive(elapsed);
    m_scrollMenu.Update(elapsed);
    if (m_state == 1)
    {
        if (m_worldHelper.m_world->CommandExists("OnScrollMenuRollout"))
        {
            if (m_worldHelper.m_world->IsCommandRunning("OnScrollMenuRollout"))
            {
                return;
            }
            m_state = 0;
        }
    }
    else if (m_state == 2)
    {
        if (m_worldHelper.m_world->CommandExists("OnScrollMenuRollin"))
        {
            if (m_worldHelper.m_world->IsCommandRunning("OnScrollMenuRollin"))
            {
                return;
            }
            if (m_stage == 1)
            {
                StartScrollSelection(m_activeTeam, 1);
            }
            else
            {
                subtitleText->m_text = Language::GetString(Language::GetStringId("MULTIPLAYER_TeamPlayDesc"));
                if (!m_cancelled)
                {
                    m_teamType[m_activeTeam] = m_chosenTeam;
                    m_teamPlayerNum[m_activeTeam] = m_chosenNum;
                    SetTeamTexts();
                }
                m_cancelled = false;
                m_menu.SetFocus(true);
                m_scrollMenu.SetFocus(false);
                m_state = 0;
            }
        }
    }
}

/*
================
TeamPlayScreen::SetTeamTexts

Updates both teams' heading and player-name labels from their current team types
and sizes, showing only the active player slots. Team names start at string ID 406
and the block of four names for team type t starts at 416 + 4 * t.
================
*/
void TeamPlayScreen::SetTeamTexts()
{
    char buffer[256];
    for (int tm = 0; tm < 2; tm++)
    {
        m_textTeam[tm]->m_text = Language::GetString(m_teamType[tm] + 406);
        for (int ply = 0; ply < MAX_PLAYERS; ply++)
        {
            int nid = m_teamType[tm] * MAX_PLAYERS + ply + 416;
            m_textName[tm][ply]->m_text = Language::GetString(nid);
            if (ply < m_teamPlayerNum[tm])
            {
                m_textName[tm][ply]->m_text = Language::GetString(nid);
                m_playerBtn[tm][ply]->m_visible = true;
            }
            else
            {
                m_textName[tm][ply]->m_text = "";
                m_playerBtn[tm][ply]->m_visible = false;
            }
        }
    }
}

/*
================
TeamPlayScreen::Draw

Resets the draw colour to opaque white and renders the screen
================
*/
void TeamPlayScreen::Draw()
{
    zoeGlColor(0xFFFFFFFF);
    Screen::Draw();
}

/*
================
TeamPlayScreen::OnEnter

Attaches both menus to the scene, leaves the scrolling picker unfocused, and
binds the subtitle, team-heading, and player-slot scene objects. Populates the
team and player labels from the tables starting at 406 and 416 and updates visible slots.
================
*/
void TeamPlayScreen::OnEnter()
{
    SingItGenericMenuScreen::OnEnter();
    m_menu.SetWorld(m_worldHelper.m_world);
    m_menu.OnEnter(false);
    m_scrollMenu.SetWorld(m_worldHelper.m_world);
    m_scrollMenu.OnEnter(false);
    m_scrollMenu.SetFocus(false);
    subtitleText = dynamic_cast<glScene::Text *>(glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "subtitle"));
    char buffer[256];
    for (int tm = 0; tm < 2; tm++)
    {
        sprintf(buffer, "scorebreakdown_Team_%d_txt", tm + 1);
        m_textTeam[tm] = dynamic_cast<glScene::Text *>(glScene::CmpListFindByName(m_worldHelper.m_world->m_components, buffer));
        ASSERT(347, m_textTeam[tm]);
        m_textTeam[tm]->m_text = Language::GetString(m_teamType[tm] + 406);
        for (int ply = 0; ply < MAX_PLAYERS; ply++)
        {
            int nid = m_teamType[tm] * MAX_PLAYERS + ply + 416;
            sprintf(buffer, "scorebreakdown_Name_%d_%d_txt", tm + 1, ply + 1);
            m_textName[tm][ply] = dynamic_cast<glScene::Text *>(glScene::CmpListFindByName(m_worldHelper.m_world->m_components, buffer));
            ASSERT(355, m_textName[tm][ply]);
            m_textName[tm][ply]->m_text = Language::GetString(nid);
            sprintf(buffer, "scorebreakdown_Name_%d_%d", tm + 1, ply + 1);
            m_playerBtn[tm][ply] = dynamic_cast<glScene::Node *>(glScene::CmpListFindByName(m_worldHelper.m_world->m_components, buffer));
            ASSERT(362, m_playerBtn[tm][ply]);
        }
    }
    SetTeamTexts();
}

/*
================
TeamPlayScreen::OnExit
================
*/
void TeamPlayScreen::OnExit()
{
    SingItGenericMenuScreen::OnExit();
}

/*
================
TeamPlayScreen::UnloadAssets
================
*/
void TeamPlayScreen::UnloadAssets()
{
}

/*
================
TeamPlayScreen::LoadAssets
================
*/
void TeamPlayScreen::LoadAssets()
{
}

/*
================
TeamPlayGameAction::TeamPlayGameAction
================
*/
TeamPlayGameAction::TeamPlayGameAction()
{
}

/*
================
TeamPlayGameAction::~TeamPlayGameAction
================
*/
TeamPlayGameAction::~TeamPlayGameAction()
{
}

/*
================
TeamPlayGameAction::Setup

Initialises a new Team Play match with the given sequence of round game types,
resetting the round counter to -1, both team scores, each team's play tracker,
and the opponent history. Points SingItGame at the TeamScoreBreakDown screen.
================
*/
void TeamPlayGameAction::Setup(const std::vector<int> &gameTypes)
{
    m_gameTypes = gameTypes;
    m_currentGame = -1;
    m_scores[0] = 0;
    m_scores[1] = 0;
    SingItGameScreen *gameScreen = dynamic_cast<SingItGameScreen *>(g_FE->GetScreenManager()->GetScreen("SingItGame"));
    ASSERT(426, gameScreen);
    gameScreen->SetTeamScoreScreen("TeamScoreBreakDown");
    for (int i = 0; i < 2; i++)
    {
        ClearTeam(i);
    }
    for (int i = 0; i < MAX_PLAYERS; i++)
    {
        for (int j = 0; j < MAX_PLAYERS; j++)
        {
            m_opponents[i][j] = 0;
        }
    }
}

/*
================
TeamPlayGameAction::Perform

Advances Team Play to the next round, returns to MainMenu when backed out to
TeamPlayLogic, or goes to TeamWin after the last scheduled game. Picks the next
pair of singers, trying up to 50 times to find a new opponent, writes their team and
player names (string IDs 406 and 416) into GameInput, and routes TeamName to
either duet or versus song selection.
================
*/
void TeamPlayGameAction::Perform()
{
    PerformActionScreen *pas = dynamic_cast<PerformActionScreen *>(g_FE->GetScreenManager()->GetScreen("TeamPlayLogic"));
    ASSERT(454, pas);
    Screen *selectDuet = g_FE->GetScreenManager()->GetScreen("TeamSongSelectDuet");
    ASSERT(458, selectDuet);
    Screen *selectVersus = g_FE->GetScreenManager()->GetScreen("TeamSongSelectVersus");
    ASSERT(460, selectVersus);
    FinalScoreBreakdown *scoreBreakdown = dynamic_cast<FinalScoreBreakdown *>(g_FE->GetScreenManager()->GetScreen("TeamScoreBreakDown"));
    ASSERT(463, scoreBreakdown);
    TeamNameBreakDown *nameScreen = dynamic_cast<TeamNameBreakDown *>(g_FE->GetScreenManager()->GetScreen("TeamName"));
    ASSERT(466, nameScreen);
    TeamResultBreakDown *resultScreen = dynamic_cast<TeamResultBreakDown *>(g_FE->GetScreenManager()->GetScreen("TeamRunTot"));
    ASSERT(469, resultScreen);
    Screen *mainMenuScreen = g_FE->GetScreenManager()->GetScreen("MainMenu");
    ASSERT(474, mainMenuScreen);
    scoreBreakdown->SetNextScreen("TeamRunTot");
    resultScreen->SetNextScreen("TeamPlayLogic");
    if (pas->HaveTransitionedBack())
    {
        pas->SetNextScreen("MainMenu");
        return;
    }
    m_currentGame++;
    if (m_currentGame >= (int) m_gameTypes.size())
    {
        pas->SetNextScreen("TeamWin");
        return;
    }
    pas->SetNextScreen("TeamName");
    if (m_gameTypes[m_currentGame] == SCREEN_MODE_DUET)
    {
        nameScreen->SetNextScreen("TeamSongSelectDuet");
    }
    else
    {
        nameScreen->SetNextScreen("TeamSongSelectVersus");
    }
    int opp_0 = ChooseNextPlayer(0);
    int opp_1;
    int attempt = 50;
    bool ok = false;
    while (attempt > 0 && !ok)
    {
        opp_1 = ChooseNextPlayer(1);
        if (m_opponents[opp_0][opp_1] == 0)
        {
            ok = true;
        }
        else
        {
            attempt--;
        }
    }
    m_playTracker[0][opp_0] = 1;
    m_playTracker[1][opp_1] = 1;
    m_opponents[opp_0][opp_1] = 1;
    m_nextPlayer[0] = opp_0;
    m_nextPlayer[1] = opp_1;
    GameInput *input = g_FE->GetGameInput();
    for (int tm = 0; tm < 2; tm++)
    {
        input->m_teamActivePlayerNum[tm] = m_nextPlayer[tm];
        input->m_teamTeamName[tm] = Language::GetString(m_teamType[tm] + 406);
        input->m_teamPlayerName[tm] = Language::GetString(m_teamType[tm] * MAX_PLAYERS + m_nextPlayer[tm] + 416);
        input->m_teamSize[tm] = m_teamPlayerNum[tm];
        for (int ply = 0; ply < MAX_PLAYERS; ply++)
        {
            input->m_teamAllNames[tm][ply] = Language::GetString(m_teamType[tm] * MAX_PLAYERS + ply + 416);
        }
    }
}

/*
================
TeamPlayGameAction::ScoreGame

Awards a round point to the higher-scoring team, or to both teams on a tie, and adds the result to the match totals
================
*/
void TeamPlayGameAction::ScoreGame()
{
    GameIO *g_io = g_FE->GetGameIO();
    m_lastScore[0] = g_io->m_out.m_scoreOne.GetFinalTotal() >= g_io->m_out.m_scoreTwo.GetFinalTotal();
    m_lastScore[1] = g_io->m_out.m_scoreOne.GetFinalTotal() <= g_io->m_out.m_scoreTwo.GetFinalTotal();
    m_scores[0] += m_lastScore[0];
    m_scores[1] += m_lastScore[1];
}

/*
================
TeamPlayGameAction::GetTeamPlayAction

Returns the active TeamPlayGameAction attached to the TeamPlayLogic screen
================
*/
TeamPlayGameAction *TeamPlayGameAction::GetTeamPlayAction()
{
    PerformActionScreen *pas = dynamic_cast<PerformActionScreen *>(g_FE->GetScreenManager()->GetScreen("TeamPlayLogic"));
    ASSERT(576, pas);
    TeamPlayGameAction *action = dynamic_cast<TeamPlayGameAction *>(pas->GetAction());
    ASSERT(579, action);
    return action;
}

/*
================
TeamPlayGameAction::SetPlayerData

Stores the chosen team-name indices and player counts for both teams
================
*/
void TeamPlayGameAction::SetPlayerData(const int *teamType, const int *teamPlayerNum)
{
    for (int tm = 0; tm < 2; tm++)
    {
        m_teamType[tm] = teamType[tm];
        m_teamPlayerNum[tm] = teamPlayerNum[tm];
    }
}

/*
================
TeamPlayGameAction::ChooseNextPlayer

Returns the index of a randomly chosen player on the given team who has not yet
sung in the current cycle, resetting the team's play tracker once everyone has
had a turn. For team 0, also calls ClearOpponent for each player once they have
faced every member of team 1.
================
*/
int TeamPlayGameAction::ChooseNextPlayer(int team)
{
    ASSERT(602, team==0 || team==1);
    bool allPlayed = true;
    for (int j = 0; j < m_teamPlayerNum[team]; j++)
    {
        if (m_playTracker[team][j] == 0)
        {
            allPlayed = false;
            break;
        }
    }
    if (allPlayed)
    {
        ClearTeam(team);
    }
    if (team == 0)
    {
        for (int i = 0; i < m_teamPlayerNum[0]; i++)
        {
            bool allPlayed = true;
            for (int j = 0; j < m_teamPlayerNum[1]; j++)
            {
                if (m_opponents[i][j] == 0)
                {
                    allPlayed = false;
                    break;
                }
            }
            if (allPlayed)
            {
                ClearOpponent(i);
            }
        }
    }
    bool ok = false;
    int next = -1;
    while (!ok)
    {
        next = ranRange(0, m_teamPlayerNum[team] - 1);
        ok = m_playTracker[team][next] == 0;
    }
    return next;
}

/*
================
TeamPlayGameAction::ClearTeam

Marks all players on the given team as not yet having sung in the current cycle
================
*/
void TeamPlayGameAction::ClearTeam(int i)
{
    ASSERT(657, m_teamPlayerNum[i] >=1 && m_teamPlayerNum[i] <=MAX_PLAYERS);
    for (int j = 0; j < m_teamPlayerNum[i]; j++)
    {
        m_playTracker[i][j] = 0;
    }
}

/*
================
TeamPlayGameAction::ClearOpponent

Clears entries in the opponent list for player i of team 0 using the wrong team size
================
*/
void TeamPlayGameAction::ClearOpponent(int i)
{
    // BUG: m_teamPlayerNum has only 2 entries (one per team), but i is a team-0 player index (0..3).
    // This checks and loops up to m_teamPlayerNum[i] (out of bounds for i >= 2) instead of m_teamPlayerNum[1].
    ASSERT(670, m_teamPlayerNum[i] >=1 && m_teamPlayerNum[i] <=MAX_PLAYERS);
    for (int j = 0; j < m_teamPlayerNum[i]; j++)
    {
        m_opponents[i][j] = 0;
    }
}
}
