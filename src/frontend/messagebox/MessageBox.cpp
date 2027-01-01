// MessageBox.cpp -- modal message box dialog with up to three localised option buttons

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
static bool g_drawCursor = true;
void (*MessageBox::ms_zoeMCCallback)(int) = NULL;
bool MessageBox::m_bWii_Loaded = false;
static const float f_centerX = 855.0f;
static const float f_centerY = 443.0f;
static const float f_height = 450.0f;
static const float f_width = 670.0f;
static const float f_sideBarWidth = 30.0f;
static const float f_txtBorderDist = 30.0f;
static const float f_btnHeight = 100.0f;
static const float f_btnWidth = 640.0f;
static const float f_btnDistFromBottom = 20.0f;
static const float f_btnDistFromBtn = -15.0f;
}

static char msgStr[256];

namespace Frontend
{
/*
================
MessageBox::MessageBox

Initialises the dialog state, allocates the three option slots and loads the message box textures
================
*/
MessageBox::MessageBox()
    : m_selected_time(0.0f),
      m_quickPlayPulse(0.0f),
      m_pulseDirection(0),
      m_bActive(false),
      m_bDeactivating(false),
      m_Callback(NULL),
      m_cbParam(NULL),
      m_Controller(0),
      m_bParticlesPaused(false),
      m_bDisablePointer(false),
      m_cursor(NULL),
      m_cursorTexture(0),
      m_isStickDigital(zoePad::Pad::kDirectionPad),
      m_nOptions(0),
      m_Selected(0),
      m_options(NULL),
      m_btnS(0),
      m_btnN(0),
      m_endM(0),
      m_main(0),
      m_overlay(0)
{
    memset(m_MsgText, 0, sizeof(m_MsgText));
    m_options = new TextOption[kMaxOptions];
    Load();
}

/*
================
MessageBox::~MessageBox

Unloads the dialog textures and frees the option array
================
*/
MessageBox::~MessageBox()
{
    Unload();
    if (m_options != NULL)
    {
        delete[] m_options;
        m_options = NULL;
    }
}

/*
================
MessageBox::Load

Loads the dialog box, button and overlay textures and creates the cursor
================
*/
void MessageBox::Load()
{
    m_btnN = LoadTexture("frontend/common/textures/sysbox/SysLzLN.tex");
    m_btnS = LoadTexture("frontend/common/textures/sysbox/SysLzLS1.tex");
    m_main = LoadTexture("frontend/common/textures/sysbox/SysMain2.tex");
    m_endM = LoadTexture("frontend/common/textures/sysbox/SYSMainE.tex");
    m_overlay = LoadTexture("frontend/common/textures/sysbox/overlay.tex");
    LoadCursor();
}

/*
================
MessageBox::Unload

Tears down the cursor and releases the dialog box textures
================
*/
void MessageBox::Unload()
{
    UnloadCursor();
    zoeGlDeleteTextureRef(m_btnS);
    zoeGlDeleteTextureRef(m_btnN);
    zoeGlDeleteTextureRef(m_endM);
    zoeGlDeleteTextureRef(m_main);
    zoeGlDeleteTextureRef(m_overlay);
}

/*
================
MessageBox::Activate

Shows a message box with no option buttons
================
*/
void MessageBox::Activate(const char *msg, void (*callback)(void*, int), void *cbParam)
{
    zoePrintf("Called Activate #1\n");
    Activate(msg, -1, -1, -1, callback, cbParam);
}

/*
================
MessageBox::Activate

Shows a message box with one localised option button
================
*/
void MessageBox::Activate(const char *msg, int option1, void (*callback)(void*, int), void *cbParam)
{
    zoePrintf("Called Activate #2\n");
    Activate(msg, option1, -1, -1, callback, cbParam);
}

/*
================
MessageBox::Activate

Shows a message box with two localised option buttons
================
*/
void MessageBox::Activate(const char *msg, int option1, int option2, void (*callback)(void*, int), void *cbParam)
{
    zoePrintf("Called Activate #3\n");
    Activate(msg, option1, option2, -1, callback, cbParam);
}

/*
================
MessageBox::Activate

Displays the message box with up to three localised option buttons and stores the result callback.
Any option ID of -1 is omitted, and controller 0's left stick is mapped to the D-pad while the box is open.
================
*/
void MessageBox::Activate(const char *msg, int option1, int option2, int option3, void (*callback)(void*, int), void *cbParam)
{
    strncpy(m_MsgText, msg, sizeof(m_MsgText));
    zoePad::Pad *pad = g_FE->GetController(0);
    m_isStickDigital = pad->IsStickDigital(zoePad::Pad::kLeftStick);
    pad->MapStickAsDigital(zoePad::Pad::kLeftStick, zoePad::Pad::kDirectionPad);
    m_Callback = callback;
    m_cbParam = cbParam;
    m_bActive = true;
    m_bDeactivating = false;
    SetController(0);
    m_nOptions = 0;
    if (option1 != -1)
    {
        m_options[0].SetLabel(Language::GetString(option1));
        m_nOptions = 1;
    }
    if (option2 != -1)
    {
        m_options[1].SetLabel(Language::GetString(option2));
        m_nOptions = 2;
    }
    if (option3 != -1)
    {
        m_options[2].SetLabel(Language::GetString(option3));
        m_nOptions = 3;
    }
    m_Selected = m_nOptions - 1;
    zoePrintf("MessageBox::Activate #4 called with the text:\n\t%s\n", m_MsgText);
}

/*
================
MessageBox::LoadCursor

Loads the cursor texture and configures the pointer for widescreen or standard display bounds
================
*/
void MessageBox::LoadCursor()
{
    m_cursorTexture = LoadTexture("frontend/common/textures/sysbox/cursor.tex");
    m_cursor = new Cursor(new TextureRenderer(m_cursorTexture), new TextureRenderer(m_cursorTexture), 60.0f, 67.0f);
    if (IsWidescreenDisplay())
    {
        m_cursor->SetScreenDimensions(g_kGameWidth, g_kGameHeight);
    }
    else
    {
        m_cursor->SetScreenDimensions(g_kGameWidth - g_kCutOffX * 2.0f, g_kGameHeight);
        m_cursor->SetScreenZeroOffset(g_kCutOffX);
    }
    m_cursor->SetPadNumber(0);
    m_cursor->Enable();
    m_cursor->Show();
    m_cursor->SetAutoPadMove(false);
}

/*
================
MessageBox::UnloadCursor

Deletes the cursor instance and releases its texture
================
*/
void MessageBox::UnloadCursor()
{
    if (m_cursor != NULL)
    {
        delete m_cursor;
        m_cursor = NULL;
    }
    zoeGlDeleteTextureRef(m_cursorTexture);
}

/*
================
MessageBox::UpdateCursor

Advances the message box cursor when one is loaded
================
*/
void MessageBox::UpdateCursor()
{
    if (m_cursor != NULL)
    {
        m_cursor->Update();
    }
}

/*
================
MessageBox::DrawCursor

Renders the message box cursor when cursor drawing is enabled
================
*/
void MessageBox::DrawCursor()
{
    if (!g_drawCursor)
    {
        return;
    }
    if (m_cursor != NULL)
    {
        m_cursor->Render();
    }
}

/*
================
MessageBox::Terminate

Immediately closes an active message box and notifies the callback with -1 if it had options
================
*/
void MessageBox::Terminate()
{
    if (!m_bActive)
    {
        return;
    }
    Deactivate();
    if (m_bDeactivating)
    {
        m_bDeactivating = false;
        m_bActive = false;
        if (m_Callback != NULL && m_nOptions > 0)
        {
            m_Callback(m_cbParam, -1);
        }
    }
}

/*
================
MessageBox::Deactivate

Marks the message box for deactivation and restores controller 0's left-stick mapping if it is active
================
*/
void MessageBox::Deactivate()
{
    zoePrintf("Called deactivate\n");
    if (m_bActive)
    {
        zoePad::Pad *pad = g_FE->GetController(0);
        pad->MapStickAsDigital(zoePad::Pad::kLeftStick, m_isStickDigital);
    }
    m_bDeactivating = true;
}

/*
================
MessageBox::Activate

Displays or dismisses a memory card dialog from zoeMC callback parameters.
Message and option IDs are offset by 324 into the localised string table, and any option result is routed back through ZoeMCCallbackWrapper.
================
*/
void MessageBox::Activate(zoeMC::MsgCallbackParams params) // params: our name
{
    zoePrintf("Called Activate callback with %d\n", params.msg);
    MessageBox *pBox = (MessageBox *) params.pUserParam; // our name
    pBox->m_pulseDirection = 1;
    pBox->m_quickPlayPulse = 1.0f;
    if (params.msg == zoeMC::kMCMsg_Wii_Load_Completed)
    {
        m_bWii_Loaded = true;
    }
    if (params.msg == zoeMC::kMCMsg_None)
    {
        pBox->Deactivate();
    }
    else
    {
        if (params.msgData > 0)
        {
            sprintf(msgStr, Language::GetString(params.msg + 324), params.msgData);
            pBox->Activate(
                msgStr,
                params.options[0] != zoeMC::kMCMsg_None ? params.options[0] + 324 : -1,
                params.options[1] != zoeMC::kMCMsg_None ? params.options[1] + 324 : -1,
                params.options[2] != zoeMC::kMCMsg_None ? params.options[2] + 324 : -1,
                ZoeMCCallbackWrapper,
                NULL);
        }
        else
        {
            pBox->Activate(
                Language::GetString(params.msg + 324),
                params.options[0] != zoeMC::kMCMsg_None ? params.options[0] + 324 : -1,
                params.options[1] != zoeMC::kMCMsg_None ? params.options[1] + 324 : -1,
                params.options[2] != zoeMC::kMCMsg_None ? params.options[2] + 324 : -1,
                ZoeMCCallbackWrapper,
                NULL);
        }
        ms_zoeMCCallback = params.resultCallback;
    }
}

/*
================
MessageBox::ZoeMCCallbackWrapper

Forwards a message box option selection to the stored memory card callback
================
*/
void MessageBox::ZoeMCCallbackWrapper(void *pParam, int result)
{
    ms_zoeMCCallback(result);
}

/*
================
MessageBox::UpdateInput

Handles controller navigation and confirmation for an active message box, and invokes the option callback once deactivation completes
================
*/
void MessageBox::UpdateInput()
{
    if (!m_bActive)
    {
        return;
    }
    if (m_bWii_Loaded)
    {
        m_bWii_Loaded = false;
        Deactivate();
    }
    if (m_nOptions > 0)
    {
        zoePad::Pad *pad = g_FE->GetController(0);
        if (pad != NULL)
        {
            if (pad->IsPressed(zoePad::Pad::kGo, 0))
            {
                Deactivate();
            }
            else if (pad->IsPressed(zoePad::Pad::kDown, 0))
            {
                m_quickPlayPulse = 1.0f;
                m_pulseDirection = 1;
                m_Selected--;
                if (m_Selected == -1)
                {
                    m_Selected = m_nOptions - 1;
                }
            }
            else if (pad->IsPressed(zoePad::Pad::kUp, 0))
            {
                m_quickPlayPulse = 0.75f;
                m_pulseDirection = 1;
                m_Selected++;
                if (m_Selected == m_nOptions)
                {
                    m_Selected = 0;
                }
            }
            else
            {
                UpdateCursorPointer(pad);
            }
        }
    }
    if (m_bDeactivating)
    {
        m_bDeactivating = false;
        m_bActive = false;
        if (m_Callback != NULL && m_nOptions > 0)
        {
            m_Callback(m_cbParam, m_nOptions - m_Selected - 1);
        }
    }
}

/*
================
MessageBox::GetAABBox

Computes the screen-space bounding box of option button btn_index, counting upwards from the bottom of the dialog
================
*/
void MessageBox::GetAABBox(int btn_index, zoeMath::AABBox &box) const
{
    float x = f_centerX - f_btnWidth / 2.0f;
    float y = f_centerY + f_height / 2.0f - f_btnDistFromBottom - (btn_index + 1) * f_btnHeight - btn_index * f_btnDistFromBtn;
    float z = 0.0f;
    float w = f_btnWidth;
    float h = f_btnHeight;
    box.TL = zoeMath::vector3(x, y, z);
    box.BR = zoeMath::vector3(x + w, y + h, z);
}

/*
================
MessageBox::UpdateCursorPointer

Does nothing; pointer-based option selection is unused
================
*/
void MessageBox::UpdateCursorPointer(zoePad::Pad *pad)
{
}

/*
================
GetPlatformAdjustedTextureWidth

Returns the logical width of a texture by doubling the stored PS2 width
================
*/
int GetPlatformAdjustedTextureWidth(unsigned int tex)
{
    return zoeGlGetTextureWidth(tex) * 2;
}

/*
================
GetPlatformAdjustedTextureHeight

guess: Returns the height of a texture at full size, twice the stored one
================
*/
int GetPlatformAdjustedTextureHeight(unsigned int tex)
{
    // BUG: calls zoeGlGetTextureWidth instead of zoeGlGetTextureHeight, returning twice the width rather than twice the height
    return zoeGlGetTextureWidth(tex) * 2;
}

/*
================
MessageBox::Draw

Draws the darkened screen overlay, dialog frame, message text, pulsing option buttons and cursor while active
================
*/
void MessageBox::Draw()
{
    if (!m_bActive)
    {
        return;
    }
    UpdateCursor();
    unsigned int col = zoeGlGetColor();
    int prevBlendMode = zoeGetBlendmode();
    zoeGlColor(0xFFFFFFFF);
    zoeSetBlendmode(1);
    int mode = zoeGlGetMatrixMode();
    zoeGlMatrixMode(3);
    zoeGlPushMatrix();
    zoeGlLoadIdentity();
    zoeGlUpdateMatrix();
    zoeGlSetTexture(m_overlay);
    zoeGlDrawNonRotatableSpriteTL(0.0f, 0.0f, 0.0f, g_kGameWidth, g_kGameHeight);
    zoeGlSetTexture(m_main);
    zoeGlDrawNonRotatableSpriteTL(f_centerX - f_width / 2.0f, f_centerY - f_height / 2.0f, 0.0f, f_width, f_height);
    zoeGlSetTexture(m_endM);
    zoeGlDrawNonRotatableSpriteTL(f_centerX - f_width / 2.0f - f_sideBarWidth - 5.0f, f_centerY - f_height / 2.0f, 0.0f, f_sideBarWidth, f_height);
    zoeGlDrawNonRotatableSpriteTL(f_centerX + f_width / 2.0f + f_sideBarWidth + 5.0f, f_centerY - f_height / 2.0f, 0.0f, -f_sideBarWidth, f_height);
    zoeFont::Font f;
    static float SIZE = 36.0f;
    f.SetSize(SIZE);
    zoeFont::PrintText(
        f_centerX - f_width / 2.0f + f_txtBorderDist,
        f_centerY - f_height / 2.0f + f_txtBorderDist,
        0.0f,
        f_width - f_txtBorderDist * 2.0f,
        f_height - f_txtBorderDist * 2.0f,
        m_MsgText,
        &f,
        zoeFont::CENTER_X_ALIGN);
    float f_frameTime = GetPrevFrameTime();
    if (m_pulseDirection == 0)
    {
        m_quickPlayPulse += f_frameTime;
        if (m_quickPlayPulse >= 1.0f)
        {
            m_quickPlayPulse = 1.0f;
            m_pulseDirection = 1;
        }
    }
    else
    {
        m_quickPlayPulse -= f_frameTime;
        if (m_quickPlayPulse <= 0.0f)
        {
            m_quickPlayPulse = 0.0f;
            m_pulseDirection = 0;
        }
    }
    unsigned int a = (unsigned int) (m_quickPlayPulse * 255.0f);
    unsigned int c = 0xFFFFFF00;
    c |= a;
    for (int i = 0; i < m_nOptions; i++)
    {
        zoeGlSetTexture(m_btnN);
        zoeGlDrawNonRotatableSpriteTL(
            f_centerX - f_btnWidth / 2.0f,
            f_centerY + f_height / 2.0f - f_btnDistFromBottom - (i + 1) * f_btnHeight - i * f_btnDistFromBtn,
            0.0f,
            f_btnWidth,
            f_btnHeight);
        if (i == m_Selected)
        {
            zoeGlSetTexture(m_btnS);
            zoeGlColor(c);
            zoeGlDrawNonRotatableSpriteTL(
                f_centerX - f_btnWidth / 2.0f,
                f_centerY + f_height / 2.0f - f_btnDistFromBottom - (i + 1) * f_btnHeight - i * f_btnDistFromBtn,
                0.0f,
                f_btnWidth,
                f_btnHeight);
        }
        zoeGlColor(0xFFFFFFFF);
        zoeFont::PrintText(
            f_centerX - f_btnWidth / 2.0f,
            f_centerY + f_height / 2.0f - f_btnDistFromBottom - (i + 1) * f_btnHeight - i * f_btnDistFromBtn + f_txtBorderDist,
            0.0f,
            f_btnWidth,
            f_btnHeight,
            m_options[m_nOptions - i - 1].GetLabel().c_str(),
            &f,
            zoeFont::CENTER_X_ALIGN);
    }
    DrawCursor();
    zoeGlPopMatrix();
    zoeGlMatrixMode(mode);
    zoeGlUpdateMatrix();
    zoeSetBlendmode(prevBlendMode);
    zoeGlColor(col);
}

/*
================
MessageBox::ShouldUpdateNext

Returns true when the message box is inactive so underlying screens can continue updating
================
*/
bool MessageBox::ShouldUpdateNext() const
{
    return !m_bActive;
}

/*
================
MessageBox::SetController
================
*/
void MessageBox::SetController(int controller)
{
    m_Controller = controller;
}

/*
================
MessageBox::DrawCursor

Enables or disables rendering of the message box cursor
================
*/
void MessageBox::DrawCursor(bool kValIn)
{
    g_drawCursor = kValIn;
}
}
