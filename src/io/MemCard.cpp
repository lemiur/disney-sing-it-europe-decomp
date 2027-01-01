// MemCard.cpp -- memory card initialisation and asynchronous save, load, existence, deletion and size operations

#include "game.h"
#include "zoeMath.h"

char MemCard::m_MCDir[64] = "";
char MemCard::m_ProfileName[64] = "";
void *MemCard::m_pSaveBuffer = NULL;
void (*MemCard::m_LastCallback)(void *, zoeMC::eMCError, int) = NULL;
zoeMC::eMCOp MemCard::m_LastOp = zoeMC::kMCOp_Save;
bool MemCard::m_bOpActive = false;
void *MemCard::m_SaveIcon = NULL;
unsigned int MemCard::m_SaveIconSize = 0;
void *MemCard::m_IconSys = NULL;
unsigned int MemCard::m_IconSysSize = 0;

/*
================
CharStringToUnicodeString

Copies a null-terminated narrow string into a wide-character buffer
================
*/
void CharStringToUnicodeString(wchar_t *dest, const char *source)
{
    while (*source != 0)
    {
        *dest++ = *source;
        source++;
    }
    *dest = 0;
}

/*
================
MemCard::Init

Sets the save directory and profile filename, allocates the save buffer, and loads the save icon files from disk.
Initialises the memory card library.
================
*/
void MemCard::Init()
{
    strcpy(m_MCDir, "BASLUS-21826SI");
    strcpy(m_ProfileName, m_MCDir);
    m_pSaveBuffer = new char[sizeof(Profile_Space::RawProfile)];
    ASSERT(125, m_pSaveBuffer);

    {
        zoeDisk::Loader l("test/save.ico");
        m_SaveIconSize = l.Remaining();
        m_SaveIcon = new char[m_SaveIconSize];
        ASSERT(145, m_SaveIcon);
        l.Read(m_SaveIcon, m_SaveIconSize);
    }

    {
        zoeDisk::Loader l("test/icon.sys");
        m_IconSysSize = l.Remaining();
        m_IconSys = new char[m_IconSysSize];
        ASSERT(152, m_IconSys);
        l.Read(m_IconSys, m_IconSysSize);
    }

    zoeMC::Init(NULL);
}

/*
================
MemCard::Quit

Frees the memory card save buffer
================
*/
void MemCard::Quit()
{
    delete[] (char *) m_pSaveBuffer;
}

/*
================
MemCard::Save

Prepares the current profile for saving and starts an asynchronous memory card write with the profile data and icon files.
Invokes callback with cbParam when the operation finishes.
================
*/
void MemCard::Save(void (*callback)(void *, zoeMC::eMCError, int), void *cbParam)
{
    Profile_Space::Profile *profile = Profile_Space::getProfile();
    profile->PreSave();
    memcpy(m_pSaveBuffer, profile->GetRawProfile(), sizeof(Profile_Space::RawProfile));
    m_LastCallback = callback;
    m_LastOp = zoeMC::kMCOp_Save;
    m_bOpActive = true;
    zoeMC::NewMCOp(zoeMC::kMCOp_Save, m_MCDir, Callback, cbParam);
    zoeMC::AddTextToMCOp(zoeMC::kMCText_Title, "Disney Sing It");
    zoeMC::AddFileToMCOp(m_ProfileName, zoeMC::kMCFile_Data, m_pSaveBuffer, sizeof(Profile_Space::RawProfile));
    zoeMC::AddFileToMCOp("icon.ico", zoeMC::kMCFile_Icon, m_SaveIcon, m_SaveIconSize);
    zoeMC::AddFileToMCOp("icon.sys", zoeMC::kMCFile_Icon, m_IconSys, m_IconSysSize);
    zoeMC::BeginMCOp();
}

/*
================
MemCard::Load

Starts an asynchronous memory card read of the profile file into the save buffer.
Invokes callback with cbParam when the operation finishes.
================
*/
void MemCard::Load(void (*callback)(void *, zoeMC::eMCError, int), void *cbParam)
{
    m_LastCallback = callback;
    m_LastOp = zoeMC::kMCOp_Load;
    m_bOpActive = true;
    zoeMC::NewMCOp(zoeMC::kMCOp_Load, m_MCDir, Callback, cbParam);
    zoeMC::AddFileToMCOp(m_ProfileName, zoeMC::kMCFile_Data, m_pSaveBuffer, sizeof(Profile_Space::RawProfile));
    zoeMC::BeginMCOp();
}

/*
================
MemCard::Exists

Checks asynchronously whether the game's save directory exists on the memory card.
Invokes callback with cbParam when the operation finishes.
================
*/
void MemCard::Exists(void (*callback)(void *, zoeMC::eMCError, int), void *cbParam)
{
    m_LastCallback = callback;
    m_LastOp = zoeMC::kMCOp_Exists;
    m_bOpActive = true;
    zoeMC::NewMCOp(zoeMC::kMCOp_DirExists, m_MCDir, Callback, cbParam);
    zoeMC::BeginMCOp();
}

/*
================
MemCard::Delete

Starts an asynchronous deletion of the profile file from the memory card.
Invokes callback with cbParam when the operation finishes.
================
*/
void MemCard::Delete(void (*callback)(void *, zoeMC::eMCError, int), void *cbParam)
{
    m_LastCallback = callback;
    m_LastOp = zoeMC::kMCOp_Delete;
    m_bOpActive = true;
    zoeMC::NewMCOp(zoeMC::kMCOp_Delete, m_MCDir, Callback, cbParam);
    zoeMC::AddFileToMCOp(m_ProfileName, zoeMC::kMCFile_Data, NULL, 0);
    zoeMC::BeginMCOp();
}

/*
================
MemCard::GetSize

Queries asynchronously the memory card space required for the profile and icon files.
Invokes callback with cbParam when the operation finishes.
================
*/
void MemCard::GetSize(void (*callback)(void *, zoeMC::eMCError, int), void *cbParam)
{
    m_LastCallback = callback;
    m_LastOp = zoeMC::kMCOp_GetSize;
    m_bOpActive = true;
    zoeMC::NewMCOp(zoeMC::kMCOp_GetSize, m_MCDir, Callback, cbParam);
    zoeMC::AddFileToMCOp(m_ProfileName, zoeMC::kMCFile_Data, NULL, sizeof(Profile_Space::RawProfile));
    zoeMC::AddFileToMCOp("icon.ico", zoeMC::kMCFile_Icon, m_SaveIcon, m_SaveIconSize);
    zoeMC::AddFileToMCOp("icon.sys", zoeMC::kMCFile_Icon, m_IconSys, m_IconSysSize);
    zoeMC::BeginMCOp();
}

/*
================
MemCard::CheckSpace

Checks asynchronously whether the memory card has enough free space.
Invokes callback with cbParam when the operation finishes.
================
*/
void MemCard::CheckSpace(void (*callback)(void *, zoeMC::eMCError, int), void *cbParam)
{
    m_LastCallback = callback;
    m_LastOp = zoeMC::kMCOp_CheckSpace;
    m_bOpActive = true;
    zoeMC::NewMCOp(zoeMC::kMCOp_CheckSpace, m_MCDir, Callback, cbParam);
    zoeMC::BeginMCOp();
}

/*
================
MemCard::GetSignIn

Records a sign-in operation and triggers an assertion because sign-in is not supported on this platform
================
*/
void MemCard::GetSignIn(void (*callback)(void *, zoeMC::eMCError, int), void *cbParam)
{
    m_LastCallback = callback;
    m_LastOp = zoeMC::kMCOp_GetSignIn;
    m_bOpActive = true;
    ASSERT(497, 0);
}

/*
================
MemCard::GetDevice

Records a storage-device selection operation and triggers an assertion because device selection is not supported on this platform
================
*/
void MemCard::GetDevice(void (*callback)(void *, zoeMC::eMCError, int), void *cbParam, bool bForceDeviceUi)
{
    m_LastCallback = callback;
    m_LastOp = zoeMC::kMCOp_GetDevice;
    m_bOpActive = true;
    ASSERT(523, 0);
}

/*
================
MemCard::Callback

Handles completion of an asynchronous memory card operation and forwards the result to the caller's callback.
Updates the active profile after a load or save, clears the active flag, and marks the profile virgin if loading fails.
================
*/
void MemCard::Callback(void *pParam, zoeMC::eMCError error, int data)
{
    if (error == zoeMC::kMCError_None)
    {
        if (m_LastOp == zoeMC::kMCOp_Load)
        {
            Profile_Space::Profile *p = Profile_Space::getProfile();
            memcpy(p->GetRawProfile(), m_pSaveBuffer, sizeof(Profile_Space::RawProfile));
            p->PostLoad();
        }
        else if (m_LastOp == zoeMC::kMCOp_Save)
        {
            Profile_Space::Profile *p = Profile_Space::getProfile();
            p->ClearModified();
        }
    }
    else if (m_LastOp == zoeMC::kMCOp_Load)
    {
        Profile_Space::Profile *p = Profile_Space::getProfile();
        p->SetVirgin(true);
    }

    m_bOpActive = false;
    if (m_LastCallback != NULL)
    {
        m_LastCallback(pParam, error, data);
    }
}

/*
================
MemCard::ClearCache

guess: Makes the memory card library forget what it knows about the card
================
*/
void MemCard::ClearCache()
{
    zoeMC::ClearCache();
}
