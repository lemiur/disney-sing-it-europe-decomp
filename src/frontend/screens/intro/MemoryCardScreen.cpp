// MemoryCardScreen.cpp -- startup screen that checks the memory card and loads or creates the player profile

#include "game.h"
#include "zoeMath.h"

static unsigned int RED = Frontend::RED_MASK | Frontend::ALPHA_MASK;

namespace Frontend
{
/*
================
MemoryCardScreen::MemoryCardScreen

Sets up the startup memory card screen to transition to microphone detection once finished
================
*/
MemoryCardScreen::MemoryCardScreen(const std::string &name)
{
    m_name = name;
    m_transitionOnTime = 1.0f;
    m_transitionOffTime = 1.0f;
    m_bDrawSaveIcon = false;
    m_SaveIconTex = 0;
    m_nextScreen = "MicrophoneDetection";
    m_State = kMCStartup_Begin;
}

/*
================
MemoryCardScreen::~MemoryCardScreen
================
*/
MemoryCardScreen::~MemoryCardScreen()
{
}

/*
================
MemoryCardScreen::SwitchState

Enters a memory card startup state, launching the matching card operation or showing its prompt to the player
================
*/
void MemoryCardScreen::SwitchState(eMCStartup state)
{
    m_State = state;
    switch (m_State)
    {
    case kMCStartup_NoController:
        Activate(Language::GetStringPlatform("FRONTEND_PadLost"), 325, MsgBoxCallback, this);
        break;
    case kMCStartup_Check:
        Activate(Language::GetString(347), MsgBoxCallback, this);
        MemCard::Exists(MCCallback, this);
        break;
    case kMCStartup_GetSize:
    case kMCStartup_GetSizeNoCard:
        MemCard::GetSize(MCCallback, this);
        break;
    case kMCStartup_CheckSpace:
        MemCard::CheckSpace(MCCallback, this);
        break;
    case kMCStartup_QueryCreate:
        Activate(Language::GetString(390), 327, 328, MsgBoxCallback, this);
        break;
    case kMCStartup_Create:
        MemCard::Save(MCCallback, this);
        break;
    case kMCStartup_NoSave:
        Profile_Space::getProfile()->SetSaving(false);
        Activate(Language::GetString(391), 329, 392, MsgBoxCallback, this);
        break;
    case kMCStartup_NoCard:
    {
        char msg[256];
        sprintf(msg, Language::GetStringPlatform("MEMCARD_No_Card_Startup"), m_SaveSize + 5);
        Activate(msg, 328, 327, MsgBoxCallback, this);
        break;
    }
    case kMCStartup_NoSpace:
    {
        char msg[256];
        sprintf(msg, Language::GetStringPlatform("MEMCARD_No_Space_Startup"), m_SaveSize + 5);
        Activate(msg, 328, 327, MsgBoxCallback, this);
        break;
    }
    case kMCStartup_Corrupted_Data:
        SwitchState(kMCStartup_Finished);
        break;
    case kMCStartup_Load:
        m_bActive = false;
        MemCard::Load(MCCallback, this);
        break;
    case kMCStartup_AutosaveWarning:
        SwitchState(kMCStartup_Finished);
        break;
    case kMCStartup_Begin_AutosaveWarning:
        Activate(Language::GetString(371), 392, MsgBoxCallback, this);
        break;
    case kMCStartup_Delete:
        ASSERT(170, 0);
        SwitchState(kMCStartup_Finished);
        break;
    case kMCStartup_Finished:
        break;
    default:
        ASSERT(179, false);
        break;
    }
}

/*
================
MemoryCardScreen::MsgBoxCallback

Advances the memory card startup state machine according to the button the player chose in the message box
================
*/
void MemoryCardScreen::MsgBoxCallback(void *pParam, int result)
{
    MemoryCardScreen *pMC = static_cast<MemoryCardScreen *>(pParam);
    switch (pMC->m_State)
    {
    case kMCStartup_NoController:
        pMC->SwitchState(kMCStartup_Check);
        break;
    case kMCStartup_QueryCreate:
        if (result == 0)
        {
            pMC->SwitchState(kMCStartup_Create);
        }
        else
        {
            pMC->SwitchState(kMCStartup_NoSave);
        }
        break;
    case kMCStartup_NoSave:
        if (result == 0)
        {
            pMC->SwitchState(kMCStartup_Check);
        }
        else
        {
            pMC->SwitchState(kMCStartup_Finished);
        }
        break;
    case kMCStartup_NoCard:
    case kMCStartup_NoSpace:
        if (result == 0)
        {
            pMC->SwitchState(kMCStartup_Check);
        }
        else
        {
            pMC->SwitchState(kMCStartup_NoSave);
        }
        break;
    case kMCStartup_AutosaveWarning:
        pMC->SwitchState(kMCStartup_Finished);
        break;
    case kMCStartup_Begin_AutosaveWarning:
        pMC->SwitchState(kMCStartup_Check);
        break;
    default:
        ASSERT(241, false);
        break;
    }
}

/*
================
MemoryCardScreen::MCCallback

Handles the completion of asynchronous memory card operations and transitions to the next startup state
================
*/
void MemoryCardScreen::MCCallback(void *pParam, zoeMC::eMCError error, int data)
{
    MemoryCardScreen *pMC = static_cast<MemoryCardScreen *>(pParam);
    switch (pMC->m_State)
    {
    case kMCStartup_Check:
        switch (error)
        {
        case zoeMC::kMCError_None:
            pMC->SwitchState(kMCStartup_Load);
            break;
        case zoeMC::kMCError_Unformatted:
            pMC->SwitchState(kMCStartup_QueryCreate);
            break;
        case zoeMC::kMCError_NoData:
            pMC->SwitchState(kMCStartup_GetSize);
            break;
        case zoeMC::kMCError_NoCard:
            pMC->SwitchState(kMCStartup_GetSizeNoCard);
            break;
        case zoeMC::kMCError_SystemCorrupt:
            break;
        default:
            ASSERT(277, false);
            break;
        }
        break;
    case kMCStartup_GetSize:
        pMC->m_SaveSize = data;
        pMC->SwitchState(kMCStartup_CheckSpace);
        break;
    case kMCStartup_GetSizeNoCard:
        pMC->m_SaveSize = data;
        pMC->SwitchState(kMCStartup_NoCard);
        break;
    case kMCStartup_CheckSpace:
        switch (error)
        {
        case zoeMC::kMCError_None:
            if (data < pMC->m_SaveSize)
            {
                pMC->SwitchState(kMCStartup_NoSpace);
            }
            else
            {
                pMC->SwitchState(kMCStartup_QueryCreate);
            }
            break;
        case zoeMC::kMCError_Unformatted:
            pMC->SwitchState(kMCStartup_QueryCreate);
            break;
        case zoeMC::kMCError_NoCard:
            pMC->SwitchState(kMCStartup_NoCard);
            break;
        default:
            ASSERT(315, false);
            break;
        }
        break;
    case kMCStartup_Load:
        Profile_Space::getProfile()->SetSaving(true);
        switch (error)
        {
        case zoeMC::kMCError_None:
            Profile_Space::getProfile()->SetVirgin(false);
            pMC->m_bWasProfileLoaded = true;
            pMC->SwitchState(kMCStartup_Finished);
            break;
        case zoeMC::kMCError_Deleted:
            pMC->SwitchState(kMCStartup_QueryCreate);
            break;
        case zoeMC::kMCError_Corrupt:
            pMC->SwitchState(kMCStartup_Corrupted_Data);
            break;
        case zoeMC::kMCError_SystemCorrupt:
            break;
        default:
            pMC->SwitchState(kMCStartup_Finished);
            break;
        }
        break;
    case kMCStartup_Create:
        switch (error)
        {
        case zoeMC::kMCError_None:
            Profile_Space::getProfile()->SetSaving(true);
            Profile_Space::getProfile()->SetVirgin(true);
            pMC->SwitchState(kMCStartup_Finished);
            break;
        case zoeMC::kMCError_ExitApp:
            SING_Reset(SING_RESET_MENU);
            break;
        case zoeMC::kMCError_NoSpace:
            pMC->SwitchState(kMCStartup_NoSave);
            break;
        case zoeMC::kMCError_SystemCorrupt:
            break;
        default:
            pMC->SwitchState(kMCStartup_NoSave);
            break;
        }
        break;
    case kMCStartup_Delete:
        ASSERT(384, 0);
        pMC->SwitchState(kMCStartup_Finished);
        break;
    default:
        ASSERT(390, false);
        break;
    }
}

/*
================
MemoryCardScreen::UpdateInput

Updates the message box input, starts the memory card check on entry, and transitions to the next screen once finished
================
*/
void MemoryCardScreen::UpdateInput()
{
    MessageBox::UpdateInput();
    switch (m_State)
    {
    case kMCStartup_Begin:
        SwitchState(kMCStartup_Check);
        break;
    case kMCStartup_Finished:
        m_State = kMCStartup_Exit;
        TransitionTo(m_nextScreen);
        break;
    }
}

/*
================
MemoryCardScreen::UpdateActive
================
*/
void MemoryCardScreen::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
}

/*
================
MemoryCardScreen::Update

Updates the autosave icon flag and drives screen transitions or active input updates
================
*/
void MemoryCardScreen::Update(const float elapsed)
{
    m_bDrawSaveIcon = m_State == kMCStartup_Begin_AutosaveWarning;
    if (m_screenState == Screen_TransitionOff)
    {
        if (!UpdateTransition(elapsed, m_transitionOffTime, TRANSITION_OFF))
        {
            TransitionOffFinished();
        }
    }
    else if (m_screenState == Screen_TransitionOn)
    {
        if (!UpdateTransition(elapsed, m_transitionOnTime, TRANSITION_ON))
        {
            TransitionOnFinished();
        }
    }
    else if (m_screenState == Screen_Active)
    {
        UpdateActive(elapsed);
        UpdateInput();
    }
}

/*
================
MemoryCardScreen::Draw

Draws the message box and, if the texture is available and the icon flag is set, the save icon. Fades during transitions.
================
*/
void MemoryCardScreen::Draw()
{
    MessageBox::Draw();
    if (m_bDrawSaveIcon && m_SaveIconTex != 0)
    {
        unsigned int col = zoeGlGetColor();
        int prevBlendMode = zoeGetBlendmode();
        zoeGlColor(0xFFFFFFFF);
        zoeSetBlendmode(1);
        int mode = zoeGlGetMatrixMode();
        zoeGlMatrixMode(3);
        zoeGlPushMatrix();
        zoeGlLoadIdentity();
        zoeGlUpdateMatrix();
        static const float f_X = 855.0f;
        static const float f_Y = 150.0f;
        static const float f_height = 100.0f;
        static const float f_width = 100.0f;
        zoeGlSetTexture(m_SaveIconTex);
        zoeGlDrawNonRotatableSpriteTL(f_X - (f_width * 0.5f), f_Y - (f_height * 0.5f), 0.0f, f_width, f_height);
        zoeGlPopMatrix();
        zoeGlMatrixMode(mode);
        zoeGlUpdateMatrix();
        zoeSetBlendmode(prevBlendMode);
        zoeGlColor(col);
    }
    if (m_screenState == Screen_TransitionOff || m_screenState == Screen_TransitionOn)
    {
        unsigned int alpha = GetTransitionAlpha();
        g_FE->GetScreenManager()->FadeBackBufferToColour(alpha, BLACK);
    }
}

/*
================
MemoryCardScreen::OnEnter

Routes memory card message callbacks to this screen and resets the display timer and profile-loaded flag
================
*/
void MemoryCardScreen::OnEnter()
{
    zoePrintf("Entering %s\n", m_name.c_str());
    zoeMC::SetMsgCallback(MessageBox::Activate, this);
    m_ScreenDisplayForTime = 0.0f;
    m_bWasProfileLoaded = false;
}

/*
================
MemoryCardScreen::OnExit

Creates a fresh profile if none was loaded and restores memory card message callbacks to the shared message box
================
*/
void MemoryCardScreen::OnExit()
{
    zoePrintf("Exiting %s\n", m_name.c_str());
    if (!m_bWasProfileLoaded)
    {
        Profile_Space::getProfile()->NewProfile();
    }
    zoeMC::SetMsgCallback(MessageBox::Activate, g_FE->GetMessageBox());
}

/*
================
MemoryCardScreen::OnActive
================
*/
void MemoryCardScreen::OnActive()
{
}

/*
================
MemoryCardScreen::OnDeactive
================
*/
void MemoryCardScreen::OnDeactive()
{
}

/*
================
MemoryCardScreen::UnloadAssets
================
*/
void MemoryCardScreen::UnloadAssets()
{
    Screen::UnloadAssets();
}

/*
================
MemoryCardScreen::LoadAssets
================
*/
void MemoryCardScreen::LoadAssets()
{
    Screen::LoadAssets();
}
}
