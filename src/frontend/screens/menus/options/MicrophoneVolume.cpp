// MicrophoneVolume.cpp -- options screen for adjusting microphone playback volumes

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
/*
================
MicrophoneVolumeScreen::MicrophoneVolumeScreen

Sets up the microphone volume screen with its scene script, two microphones, and zeroed volumes
================
*/
MicrophoneVolumeScreen::MicrophoneVolumeScreen(const std::string &name)
{
    m_name = name;
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.0f;
    m_worldHelper.m_scriptName = "scripts/micropho.lua";
    m_SelectedMic = 0;
    m_NumMics = 2;
    for (int i = 0; i < m_NumMics; i++)
    {
        m_Volume[i] = 0;
    }
}

/*
================
MicrophoneVolumeScreen::~MicrophoneVolumeScreen
================
*/
MicrophoneVolumeScreen::~MicrophoneVolumeScreen()
{
}

/*
================
MicrophoneVolumeScreen::UpdateInput

Back leaves without saving. Otherwise Go saves both volumes and Up or Down changes the selected microphone.
Left and Right adjust volume even on the frame a transition is requested.
================
*/
void MicrophoneVolumeScreen::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        m_DecreaseVolumeLight[0]->m_visible = false;
        m_DecreaseVolumeLight[1]->m_visible = false;
        m_IncreaseVolumeLight[0]->m_visible = false;
        m_IncreaseVolumeLight[1]->m_visible = false;
        if (pad->IsPressed(zoePad::Pad::kBack, 0))
        {
            TransitionBack();
        }
        else
        {
            bool handledInput = UpdatPointerControls(pad);
            if (!handledInput)
            {
                if (pad->IsPressed(zoePad::Pad::kGo, 0))
                {
                    Profile_Space::getProfile()->SetMicrophone01Volume(m_Volume[0]);
                    Profile_Space::getProfile()->SetMicrophone02Volume(m_Volume[1]);
                    AutoSave::Save();
                    TransitionBack();
                }
                if (!handledInput)
                {
                    if (pad->IsPressed(zoePad::Pad::kUp, 0))
                    {
                        GoToNextPlayer();
                    }
                    else if (pad->IsPressed(zoePad::Pad::kDown, 0))
                    {
                        GoToNextPlayer();
                    }
                }
            }
        }
        if (pad->IsPressed(zoePad::Pad::kLeft, 0))
        {
            DecreaseVolume(m_SelectedMic);
        }
        else if (pad->IsPressed(zoePad::Pad::kRight, 0))
        {
            IncreaseVolume(m_SelectedMic);
        }
    }
}

/*
================
MicrophoneVolumeScreen::GoToNextPlayer

Toggles the selection if microphones are configured, then updates the highlight and plays the navigation sound
================
*/
void MicrophoneVolumeScreen::GoToNextPlayer()
{
    if (m_NumMics != 0)
    {
        m_SelectedMic ^= 1;
    }
    m_background[0]->m_visible = m_SelectedMic == 0;
    m_background[1]->m_visible = m_SelectedMic == 1;
    PlaySound(kFrontEndSound_DRAW_NAVIGATE);
}

/*
================
MicrophoneVolumeScreen::UpdatPointerControls

Leaves input to the controller buttons by returning false
================
*/
bool MicrophoneVolumeScreen::UpdatPointerControls(zoePad::Pad *pad)
{
    bool handledInput = false;
    return handledInput;
}

/*
================
MicrophoneVolumeScreen::UpdateActive

Updates the base screen and refreshes the microphone loudness and connection display
================
*/
void MicrophoneVolumeScreen::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
    UpdateMicrophoneDisplay(elapsed);
}

/*
================
MicrophoneVolumeScreen::Draw
================
*/
void MicrophoneVolumeScreen::Draw()
{
    Screen::Draw();
}

/*
================
MicrophoneVolumeScreen::OnEnter

Starts microphone playback, binds the scene's button highlights and microphone sprites, loads saved volumes, and selects the first microphone
================
*/
void MicrophoneVolumeScreen::OnEnter()
{
    Screen::OnEnter();
    int i;
    Audio::InitMicPlayback2(2);
    m_IncreaseVolumeLight[0] = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "Microphone_button_Pos_S_01");
    m_IncreaseVolumeLight[1] = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "Microphone_button_Pos_S_02");
    m_IncreaseVolumeLight[0]->m_visible = false;
    m_IncreaseVolumeLight[1]->m_visible = false;
    m_DecreaseVolumeLight[0] = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "Microphone_button_Neg_S_01");
    m_DecreaseVolumeLight[1] = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "Microphone_button_Neg_S_02");
    m_DecreaseVolumeLight[0]->m_visible = false;
    m_DecreaseVolumeLight[1]->m_visible = false;
    m_background[0] = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "Microphone_grayBackground1");
    m_background[1] = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "Microphone_grayBackground2");
    Profile_Space::getProfile()->GetMicrophone01Volume(m_Volume[0]);
    Profile_Space::getProfile()->GetMicrophone02Volume(m_Volume[1]);
    SetMicVolume(0, m_Volume[0]);
    SetMicVolume(1, m_Volume[1]);
    m_Mic[0] = dynamic_cast<glScene::Sprite *>(glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "mic1_on"));
    ASSERT(396, m_Mic[0]);
    m_Mic[0]->m_visible = true;
    m_Mic[0]->m_color = 0;
    m_Mic[1] = dynamic_cast<glScene::Sprite *>(glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "mic2_on"));
    ASSERT(402, m_Mic[1]);
    m_Mic[1]->m_visible = true;
    m_Mic[1]->m_color = 0;
    m_MicConnected[0] = dynamic_cast<glScene::Sprite *>(glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "mic1_off"));
    ASSERT(409, m_MicConnected[0]);
    m_MicConnected[1] = dynamic_cast<glScene::Sprite *>(glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "mic2_off"));
    ASSERT(413, m_MicConnected[1]);
    m_SelectedMic = 0;
    m_background[0]->m_visible = true;
    m_background[1]->m_visible = false;
}

/*
================
MicrophoneVolumeScreen::OnExit

Stops microphone playback and runs base screen exit cleanup
================
*/
void MicrophoneVolumeScreen::OnExit()
{
    Audio::ShutdownMicPlayback2();
    Screen::OnExit();
}

/*
================
MicrophoneVolumeScreen::OnActive
================
*/
void MicrophoneVolumeScreen::OnActive()
{
    Screen::OnActive();
}

/*
================
MicrophoneVolumeScreen::OnDeactive
================
*/
void MicrophoneVolumeScreen::OnDeactive()
{
    Screen::OnDeactive();
}

/*
================
MicrophoneVolumeScreen::UnloadAssets
================
*/
void MicrophoneVolumeScreen::UnloadAssets()
{
}

/*
================
MicrophoneVolumeScreen::LoadAssets
================
*/
void MicrophoneVolumeScreen::LoadAssets()
{
}

/*
================
MicrophoneVolumeScreen::GetMicVolume

Returns the current playback volume of the given microphone rounded to an integer on a 0 to 10 scale
================
*/
int MicrophoneVolumeScreen::GetMicVolume(int micIndex)
{
    float f_vol = Audio::GetMicPlayback2Vol(micIndex);
    int i_vol = f_vol * 10.0f + 0.5f;
    zoePrintf("Asked for vol on mic %d:  %f (%d)\n", micIndex, f_vol, i_vol);
    return i_vol;
}

/*
================
MicrophoneVolumeScreen::SetMicVolume

Applies a 0 to 10 playback volume to the given microphone, updates its volume bar segments, and returns the volume
================
*/
int MicrophoneVolumeScreen::SetMicVolume(int micIndex, int volume)
{
    float floatVol = volume / 10.0f;
    zoePrintf("Setting mic %d to volume %f\n", micIndex, floatVol);
    Audio::SetMicPlayback2Vol(micIndex, volume / 10.0f, false);
    for (int vol_num = 0; vol_num < 10; vol_num++)
    {
        char buf[256];
        sprintf(buf, "Microphone_volBar%.2d_%s", vol_num + 1, micIndex != 0 ? "P2" : "P1");
        glScene::NodeGroup *node = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, buf);
        node->m_visible = false;
        if (vol_num < volume)
        {
            node->m_visible = true;
        }
    }
    return volume;
}

/*
================
MicrophoneVolumeScreen::DecreaseVolume

Lowers the given microphone's volume by one step down to 0, lighting the decrease button and playing a sound when it changes.
Returns the new volume.
================
*/
int MicrophoneVolumeScreen::DecreaseVolume(int micIndex)
{
    m_Volume[micIndex] = GetMicVolume(micIndex);
    m_Volume[micIndex]--;
    if (m_Volume[micIndex] < 0)
    {
        m_Volume[micIndex] = 0;
    }
    else
    {
        m_DecreaseVolumeLight[micIndex]->m_visible = true;
        PlaySound(kFrontEndSoundMenuNavigate);
    }
    return SetMicVolume(micIndex, m_Volume[micIndex]);
}

/*
================
MicrophoneVolumeScreen::IncreaseVolume

Raises the given microphone's volume by one step up to 10, lighting the increase button and playing a sound when it changes.
Returns the new volume.
================
*/
int MicrophoneVolumeScreen::IncreaseVolume(int micIndex)
{
    m_Volume[micIndex] = GetMicVolume(micIndex);
    m_Volume[micIndex]++;
    if (m_Volume[micIndex] > 10)
    {
        m_Volume[micIndex] = 10;
    }
    else
    {
        m_IncreaseVolumeLight[micIndex]->m_visible = true;
        PlaySound(kFrontEndSoundMenuNavigate);
    }
    return SetMicVolume(micIndex, m_Volume[micIndex]);
}

/*
================
MicrophoneVolumeScreen::PlaySound

Plays the given front-end sound event if it is loaded
================
*/
void MicrophoneVolumeScreen::PlaySound(int kSoundIn)
{
    Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent((FrontEndSounds) kSoundIn);
    if (pEvent != NULL)
    {
        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
    }
}

/*
================
MicrophoneVolumeScreen::UpdateMicrophoneDisplay

Sets the lit microphone sprites to white with alpha based on loudness and shows them only for connected microphones
================
*/
void MicrophoneVolumeScreen::UpdateMicrophoneDisplay(float elapsed)
{
    for (unsigned int i = 0; i < 2; i++)
    {
        float val = Audio::GetMicPlayback2Loudness(i);
        zoeMath::Clamp(val, 0.0f, 1.0f);
        val = std::sqrt(val);
        unsigned int a = val * 255.0f;
        unsigned int c = 0xFFFFFF00;
        c |= a;
        m_Mic[i]->m_color = c;
        Audio::NewMicFactory &fac = Audio::GetNewMicFactory();
        Audio::NewMic &mic = fac.GetMic(i);
        m_Mic[i]->m_visible = mic.IsConnected();
    }
}
}
