// GameSkin.cpp -- singing-screen HUD skin: textures, layout and colors loaded from a Lua script

#include "game.h"

#include <iostream.inl>

/*
================
GameSkin::GameSkin

Starts the skin with default texture names for the top and bottom letterbox borders
================
*/
GameSkin::GameSkin()
    : m_letterbox_top("LetterboxTop"), m_letterbox_bottom("LetterboxBottom")
{
}

/*
================
GameSkin::PlayerComponents::PlayerComponents

Clears the lyric fill color and sets the default texture name for the lead-in indicator
================
*/
GameSkin::PlayerComponents::PlayerComponents()
    : m_lyrics_fill_color(0), m_leadin("LeadIn")
{
}

/*
================
GameSkin::TheBugComponents::TheBugComponents

Sets the default texture name for the on-screen bug overlay and zeroes its position, animation timings and text offset
================
*/
GameSkin::TheBugComponents::TheBugComponents()
    : m_theBugTex("TheBug"), m_xPos(0.0f), m_yPos(0.0f), m_inTime(0.0f), m_idleTime(0.0f), m_outTime(0.0f), m_textOffset(0.0f)
{
}

/*
================
GameSkin::LoadSkin

Loads the singing-screen HUD textures, layout and lyric fill colors from the Lua skin script at filename.
Texture paths are prefixed with the script's directory for the borders, progress bar, bug overlay and three player layouts.
================
*/
void GameSkin::LoadSkin(const std::string &filename)
{
    ASSERT(46, & filename);
    std::string directory("");
    unsigned int LastForwardSlash = std::string::npos;
    LastForwardSlash = filename.find_last_of("/");
    directory = filename.substr(0, LastForwardSlash);
    directory += "/";
    LuaWrapper lua;
    LoadLua(&lua, filename.c_str());
    if (lua.GlobalExists("Skin"))
    {
        lua.PushGlobalTable("Skin");
        if (lua.FieldExists("Borders"))
        {
            lua.PushTableField("Borders");
            m_letterbox_top = directory + lua.GetStringField("top");
            m_letterbox_bottom = directory + lua.GetStringField("bottom");
            lua.Pop();
        }
        if (lua.FieldExists("ProgressBar"))
        {
            lua.PushTableField("ProgressBar");
            m_progressbar.m_progressbackdrop = directory + lua.GetStringField("backdrop");
            m_progressbar.m_bdX = lua.GetNumberField("bd_x");
            m_progressbar.m_bdY = lua.GetNumberField("bd_y");
            m_progressbar.m_bdW = lua.GetNumberField("bd_w");
            m_progressbar.m_bdH = lua.GetNumberField("bd_h");
            m_progressbar.m_progressbar = directory + lua.GetStringField("texture");
            m_progressbar.m_pbX = lua.GetNumberField("pb_x");
            m_progressbar.m_pbY = lua.GetNumberField("pb_y");
            m_progressbar.m_pbW = lua.GetNumberField("pb_w");
            m_progressbar.m_pbH = lua.GetNumberField("pb_h");
            lua.Pop();
        }
        if (lua.FieldExists("TheBug"))
        {
            lua.PushTableField("TheBug");
            m_bugComponents.m_theBugTex = directory + lua.GetStringField("texture");
            m_bugComponents.m_xPos = lua.GetNumberField("positionX");
            m_bugComponents.m_yPos = lua.GetNumberField("positionY");
            m_bugComponents.m_inTime = lua.GetNumberField("inTime");
            m_bugComponents.m_idleTime = lua.GetNumberField("idleTime");
            m_bugComponents.m_outTime = lua.GetNumberField("outTime");
            m_bugComponents.m_textOffset = lua.GetNumberField("textOffset");
            lua.Pop();
        }
        for (unsigned int i = 0; i < 3; i++)
        {
            const char *const playerString = i == 0 ? "Player1" : (i == 1 ? "Player2" : "Player3");
            if (lua.FieldExists(playerString))
            {
                lua.PushTableField(playerString);
                if (lua.FieldExists("Score"))
                {
                    lua.PushTableField("Score");
                    m_player[i].m_score.m_backplateTex = directory + lua.GetStringField("texture");
                    m_player[i].m_score.m_plateX = lua.GetNumberField("plate_x");
                    m_player[i].m_score.m_plateY = lua.GetNumberField("plate_y");
                    m_player[i].m_score.m_plateW = lua.GetNumberField("plate_w");
                    m_player[i].m_score.m_plateH = lua.GetNumberField("plate_h");
                    m_player[i].m_score.m_textX = lua.GetNumberField("text_x");
                    m_player[i].m_score.m_textY = lua.GetNumberField("text_y");
                    m_player[i].m_score.m_textW = lua.GetNumberField("text_w");
                    m_player[i].m_score.m_textH = lua.GetNumberField("text_h");
                    lua.Pop();
                }
                if (lua.FieldExists("BonusScore"))
                {
                    lua.PushTableField("BonusScore");
                    m_player[i].m_bonus_score.m_backPlateTex11 = directory + lua.GetStringField("texture11");
                    m_player[i].m_bonus_score.m_backPlateTex12 = directory + lua.GetStringField("texture12");
                    m_player[i].m_bonus_score.m_backPlateTex13 = directory + lua.GetStringField("texture13");
                    m_player[i].m_bonus_score.m_backPlateTex21 = directory + lua.GetStringField("texture21");
                    m_player[i].m_bonus_score.m_backPlateTex22 = directory + lua.GetStringField("texture22");
                    m_player[i].m_bonus_score.m_backPlateTex23 = directory + lua.GetStringField("texture23");
                    m_player[i].m_bonus_score.m_backPlateTex31 = directory + lua.GetStringField("texture31");
                    m_player[i].m_bonus_score.m_backPlateTex32 = directory + lua.GetStringField("texture32");
                    m_player[i].m_bonus_score.m_backPlateTex33 = directory + lua.GetStringField("texture33");
                    m_player[i].m_bonus_score.m_flashBackPlate = directory + lua.GetStringField("flashTexture");
                    m_player[i].m_bonus_score.m_plateX = lua.GetNumberField("plate_x");
                    m_player[i].m_bonus_score.m_plateY = lua.GetNumberField("plate_y");
                    m_player[i].m_bonus_score.m_plateW = lua.GetNumberField("plate_w");
                    m_player[i].m_bonus_score.m_plateH = lua.GetNumberField("plate_h");
                    m_player[i].m_bonus_score.m_textX = lua.GetNumberField("text_x");
                    m_player[i].m_bonus_score.m_textY = lua.GetNumberField("text_y");
                    m_player[i].m_bonus_score.m_textW = lua.GetNumberField("text_w");
                    m_player[i].m_bonus_score.m_textH = lua.GetNumberField("text_h");
                    lua.Pop();
                }
                if (lua.FieldExists("Feedback"))
                {
                    lua.PushTableField("Feedback");
                    m_player[i].m_feedback.m_body_tex1 = directory + lua.GetStringField("body_tex1");
                    m_player[i].m_feedback.m_end_tex1 = directory + lua.GetStringField("end_tex1");
                    m_player[i].m_feedback.m_body_tex2 = directory + lua.GetStringField("body_tex2");
                    m_player[i].m_feedback.m_end_tex2 = directory + lua.GetStringField("end_tex2");
                    m_player[i].m_feedback.m_body_tex3 = directory + lua.GetStringField("body_tex3");
                    m_player[i].m_feedback.m_end_tex3 = directory + lua.GetStringField("end_tex3");
                    m_player[i].m_feedback.m_body_tex4 = directory + lua.GetStringField("body_tex4");
                    m_player[i].m_feedback.m_end_tex4 = directory + lua.GetStringField("end_tex4");
                    m_player[i].m_feedback.m_body_tex5 = directory + lua.GetStringField("body_tex5");
                    m_player[i].m_feedback.m_end_tex5 = directory + lua.GetStringField("end_tex5");
                    m_player[i].m_feedback.m_plateX = lua.GetNumberField("plate_x");
                    m_player[i].m_feedback.m_plateY = lua.GetNumberField("plate_y");
                    m_player[i].m_feedback.m_plateH = lua.GetNumberField("plate_h");
                    m_player[i].m_feedback.m_plate_endW = lua.GetNumberField("plate_end_width");
                    m_player[i].m_feedback.m_textX = lua.GetNumberField("text_x");
                    m_player[i].m_feedback.m_textY = lua.GetNumberField("text_y");
                    m_player[i].m_feedback.m_textH = lua.GetNumberField("text_h");
                    lua.Pop();
                }
                if (lua.FieldExists("BackPlate"))
                {
                    lua.PushTableField("BackPlate");
                    m_player[i].m_backplate.m_backplate = directory + lua.GetStringField("texture_body");
                    m_player[i].m_backplate.m_mainX = lua.GetNumberField("main_x");
                    m_player[i].m_backplate.m_mainY = lua.GetNumberField("main_y");
                    m_player[i].m_backplate.m_mainW = lua.GetNumberField("main_w");
                    m_player[i].m_backplate.m_mainH = lua.GetNumberField("main_h");
                    m_player[i].m_backplate.m_backplateEnd = directory + lua.GetStringField("texture_end");
                    m_player[i].m_backplate.m_gap = lua.GetNumberField("gap_size");
                    m_player[i].m_backplate.m_endW = lua.GetNumberField("end_w");
                    m_player[i].m_backplate.m_endH = lua.GetNumberField("end_h");
                    if (lua.FieldExists("texture_end_bright"))
                    {
                        m_player[i].m_backplate.m_backplateEndBright = directory + lua.GetStringField("texture_end_bright");
                    }
                    else
                    {
                        // BUG: copies m_lyricbar.m_backplateEnd (not loaded until LyricBar below) instead of m_backplate.m_backplateEnd
                        m_player[i].m_backplate.m_backplateEndBright = m_player[i].m_lyricbar.m_backplateEnd;
                    }
                    lua.Pop();
                }
                if (lua.FieldExists("Bars"))
                {
                    lua.PushTableField("Bars");
                    m_player[i].m_bar.m_body = directory + lua.GetStringField("texture_body");
                    m_player[i].m_bar.m_ends = directory + lua.GetStringField("texture_ends");
                    lua.Pop();
                }
                if (lua.FieldExists("HitBars"))
                {
                    lua.PushTableField("HitBars");
                    if (lua.FieldExists("NoMultiplier"))
                    {
                        lua.PushTableField("NoMultiplier");
                        m_player[i].m_hit_bar[0][0].m_body = directory + lua.GetStringField("texture_body");
                        m_player[i].m_hit_bar[0][0].m_ends = directory + lua.GetStringField("texture_ends");
                        lua.Pop();
                    }
                    if (lua.FieldExists("Multiplier2"))
                    {
                        lua.PushTableField("Multiplier2");
                        m_player[i].m_hit_bar[1][0].m_body = directory + lua.GetStringField("texture_body1");
                        m_player[i].m_hit_bar[1][0].m_ends = directory + lua.GetStringField("texture_ends1");
                        m_player[i].m_hit_bar[1][1].m_body = directory + lua.GetStringField("texture_body2");
                        m_player[i].m_hit_bar[1][1].m_ends = directory + lua.GetStringField("texture_ends2");
                        m_player[i].m_hit_bar[1][2].m_body = directory + lua.GetStringField("texture_body3");
                        m_player[i].m_hit_bar[1][2].m_ends = directory + lua.GetStringField("texture_ends3");
                        lua.Pop();
                    }
                    if (lua.FieldExists("Multiplier3"))
                    {
                        lua.PushTableField("Multiplier3");
                        m_player[i].m_hit_bar[2][0].m_body = directory + lua.GetStringField("texture_body1");
                        m_player[i].m_hit_bar[2][0].m_ends = directory + lua.GetStringField("texture_ends1");
                        m_player[i].m_hit_bar[2][1].m_body = directory + lua.GetStringField("texture_body2");
                        m_player[i].m_hit_bar[2][1].m_ends = directory + lua.GetStringField("texture_ends2");
                        m_player[i].m_hit_bar[2][2].m_body = directory + lua.GetStringField("texture_body3");
                        m_player[i].m_hit_bar[2][2].m_ends = directory + lua.GetStringField("texture_ends3");
                        lua.Pop();
                    }
                    if (lua.FieldExists("Multiplier4"))
                    {
                        lua.PushTableField("Multiplier4");
                        m_player[i].m_hit_bar[3][0].m_body = directory + lua.GetStringField("texture_body1");
                        m_player[i].m_hit_bar[3][0].m_ends = directory + lua.GetStringField("texture_ends1");
                        m_player[i].m_hit_bar[3][1].m_body = directory + lua.GetStringField("texture_body2");
                        m_player[i].m_hit_bar[3][1].m_ends = directory + lua.GetStringField("texture_ends2");
                        m_player[i].m_hit_bar[3][2].m_body = directory + lua.GetStringField("texture_body3");
                        m_player[i].m_hit_bar[3][2].m_ends = directory + lua.GetStringField("texture_ends3");
                        lua.Pop();
                    }
                    lua.Pop();
                }
                if (lua.FieldExists("Caret"))
                {
                    lua.PushTableField("Caret");
                    m_player[i].m_caret.m_caret = directory + lua.GetStringField("caret");
                    m_player[i].m_caret.m_sweep = directory + lua.GetStringField("sweep");
                    m_player[i].m_caret.m_sweep_width = lua.GetNumberField("sweep_width");
                    m_player[i].m_caret.m_ball = directory + lua.GetStringField("ball");
                    m_player[i].m_caret.m_ball_texture_size = lua.GetNumberField("ball_texture_size");
                    m_player[i].m_caret.m_ball_diameter = lua.GetNumberField("ball_diameter");
                    lua.Pop();
                }
                if (lua.FieldExists("LyricBar"))
                {
                    lua.PushTableField("LyricBar");
                    m_player[i].m_lyricbar.m_backplate = directory + lua.GetStringField("texture_body");
                    m_player[i].m_lyricbar.m_mainX = lua.GetNumberField("main_x");
                    m_player[i].m_lyricbar.m_mainY = lua.GetNumberField("main_y");
                    m_player[i].m_lyricbar.m_mainW = lua.GetNumberField("main_w");
                    m_player[i].m_lyricbar.m_mainH = lua.GetNumberField("main_h");
                    m_player[i].m_lyricbar.m_backplateEnd = directory + lua.GetStringField("texture_end");
                    m_player[i].m_lyricbar.m_gap = lua.GetNumberField("gap_size");
                    m_player[i].m_lyricbar.m_endW = lua.GetNumberField("end_w");
                    m_player[i].m_lyricbar.m_endH = lua.GetNumberField("end_h");
                    if (lua.FieldExists("texture_end_bright"))
                    {
                        m_player[i].m_lyricbar.m_backplateEndBright = directory + lua.GetStringField("texture_end_bright");
                    }
                    else
                    {
                        m_player[i].m_lyricbar.m_backplateEndBright = m_player[i].m_lyricbar.m_backplateEnd;
                    }
                    if (lua.FieldExists("fade_time"))
                    {
                        m_player[i].m_lyricbar.m_fade = lua.GetNumberField("fade_time");
                    }
                    else
                    {
                        m_player[i].m_lyricbar.m_fade = 0.0f;
                    }
                    m_player[i].m_lyrics_fill_color = lua.GetNumberField("text_fill_color");
                    m_player[i].m_lyrics_fill_color <<= 8;
                    lua.Pop();
                }
                if (lua.FieldExists("LeadIn"))
                {
                    lua.PushTableField("LeadIn");
                    m_player[i].m_leadin = directory + lua.GetStringField("texture");
                    lua.Pop();
                }
                if (lua.FieldExists("SingleMicDuetIndicators"))
                {
                    lua.PushTableField("SingleMicDuetIndicators");
                    m_player[i].m_single_mic_duet.m_progressBar = directory + lua.GetStringField("progressBar");
                    m_player[i].m_single_mic_duet.m_icon = directory + lua.GetStringField("icon");
                    lua.Pop();
                }
                lua.Pop();
            }
        }
        lua.Pop();
    }
}

/*
================
GameSkin::GetScore
================
*/
const GameSkin::ScoreComponents &GameSkin::GetScore(const unsigned int playerIdx) const
{
    return m_player[playerIdx].m_score;
}

/*
================
GameSkin::GetBonusScore
================
*/
const GameSkin::BonusScoreComponents &GameSkin::GetBonusScore(const unsigned int playerIdx) const
{
    return m_player[playerIdx].m_bonus_score;
}

/*
================
GameSkin::GetFeedback
================
*/
const GameSkin::FeedbackComponents &GameSkin::GetFeedback(const unsigned int playerIdx) const
{
    return m_player[playerIdx].m_feedback;
}

/*
================
GameSkin::GetBackPlate

Returns the note-track backplate for a player
================
*/
const GameSkin::BackplateComponents &GameSkin::GetBackPlate(const unsigned int playerIdx) const
{
    return m_player[playerIdx].m_backplate;
}

/*
================
GameSkin::GetBar

Returns the default note-bar textures for a player
================
*/
const GameSkin::BarComponents &GameSkin::GetBar(const unsigned int playerIdx) const
{
    return m_player[playerIdx].m_bar;
}

/*
================
GameSkin::GetHitBar

Returns the hit note-bar textures for a player, multiplier tier and frame.
Multiplier index 0 has only frame 0 loaded; indices 1 to 3 hold 2x to 4x with frames 0 to 2.
================
*/
const GameSkin::BarComponents &GameSkin::GetHitBar(const unsigned int playerIdx, const unsigned int multiplierIndex, const unsigned int frameIndex) const
{
    return m_player[playerIdx].m_hit_bar[multiplierIndex][frameIndex];
}

/*
================
GameSkin::GetCaret
================
*/
const GameSkin::CaretComponents &GameSkin::GetCaret(const unsigned int playerIdx) const
{
    return m_player[playerIdx].m_caret;
}

/*
================
GameSkin::GetLyricBar

Returns the lyric-bar backplate for a player
================
*/
const GameSkin::BackplateComponents &GameSkin::GetLyricBar(const unsigned int playerIdx) const
{
    return m_player[playerIdx].m_lyricbar;
}

/*
================
GameSkin::GetLyricFillColor

Returns the lyric fill color for a player, shifted left by 8 bits with a zero low byte
================
*/
const unsigned int GameSkin::GetLyricFillColor(const unsigned int playerIdx) const
{
    return m_player[playerIdx].m_lyrics_fill_color;
}

/*
================
GameSkin::GetLeadIn

Returns the texture path for a player's lead-in indicator
================
*/
const std::string &GameSkin::GetLeadIn(const unsigned int playerIdx) const
{
    return m_player[playerIdx].m_leadin;
}

/*
================
GameSkin::GetSingleMicDuet
================
*/
const GameSkin::SingleMicDuetComponents &GameSkin::GetSingleMicDuet(const unsigned int playerIdx) const
{
    return m_player[playerIdx].m_single_mic_duet;
}
