// MemCard_ps2.cpp -- the memory card operations of the PlayStation 2: a state machine over Sony's library

#include "MCCommon.h"
#include "mc_sony.h"

namespace zoeMC
{
// data1: the free clusters, then the index of the file at work. data2: a FILE_ step, or what kMC_Delay goes on to (DELAYED_).
// data3: the file handle, or the state or error delayed. data4: set for an overwrite, and while loading for a damaged file.
struct StateData
{
    float timer;
    int data1;
    int data2;
    int data3;
    int data4;
};

static const float MIN_STATE_TIME = 1.0f;
static const int FILE_OPENING = 0;
static const int FILE_WRITING = 1;
static const int FILE_WRITINGCRC = 2;
static const int FILE_READING = 3;
static const int FILE_READINGCRC = 4;
static const int FILE_CLOSING = 5;
static const int DELAYED_STATE = 1;
static const int DELAYED_ERROR = 2;
static const int PS2_MAX_NAME_LEN = 31;
static const int PS2_MAX_DIR_FILES = 18;

static sceMcTblGetDir g_FileList[PS2_MAX_DIR_FILES + 1];
static int g_nCardFiles;
static unsigned int g_CRC;
static StateData g_StateData;

/*
================
SwitchState

Enters a state of the operation: shows its message and starts the card function that Update() waits for
================
*/
static void SwitchState(eMCState state)
{
    int ret;

    g_Operation.state = state;
    g_StateData.timer = 0.0f;
    sceMcSync(0, NULL, NULL);

    switch (g_Operation.state)
    {
        case kMC_CheckCard:
            for (int i = 0; i < g_Operation.nfiles; i++)
            {
                g_Operation.filelist[i].bExists = false;
            }
            if (g_Operation.type != kMCOp_Exists && g_Operation.type != kMCOp_CheckSpace)
            {
                MsgBox(kMCMsg_PS2_Accessing, kMCMsg_None, kMCMsg_None, kMCMsg_None, 0);
            }
            ret = sceMcGetInfo(0, 0, NULL, &g_StateData.data1, NULL);
            ASSERT(75, ret == 0);
            break;
        case kMC_ChangeDir:
            {
                if (g_Operation.type != kMCOp_Exists)
                {
                    MsgBox(kMCMsg_PS2_Accessing, kMCMsg_None, kMCMsg_None, kMCMsg_None, 0);
                }
                ASSERT(82, (int)strlen( g_Operation.dir ) <= PS2_MAX_NAME_LEN);

                char path[40];
                path[0] = '/';
                strncpy(path + 1, g_Operation.dir, PS2_MAX_NAME_LEN);
                ret = sceMcChdir(0, 0, path, NULL);
                ASSERT(87, ret == 0);
            }
            break;
        case kMC_Exists:
            if (g_Operation.type != kMCOp_Exists)
            {
                MsgBox(kMCMsg_PS2_Accessing, kMCMsg_None, kMCMsg_None, kMCMsg_None, 0);
            }
            ret = sceMcGetDir(0, 0, "*", 0, PS2_MAX_DIR_FILES + 1, g_FileList);
            ASSERT(95, ret == 0);
            break;
        case kMC_NoCard:
            MsgBox(kMCMsg_PS2_NoCard, kMCMsg_Retry, kMCMsg_Cancel, kMCMsg_None, 0);
            break;
        case kMC_SaveUnformatted:
            MsgBox(kMCMsg_PS2_Unformatted, kMCMsg_No, kMCMsg_Yes, kMCMsg_None, 0);
            break;
        case kMC_SaveFormat:
            MsgBox(kMCMsg_PS2_Formatting, kMCMsg_None, kMCMsg_None, kMCMsg_None, 0);
            ret = sceMcFormat(0, 0);
            ASSERT(109, ret == 0);
            break;
        case kMC_SaveFormatSuccessful:
            MsgBox(kMCMsg_PS2_Format_Completed, kMCMsg_None, kMCMsg_None, kMCMsg_None, 0);
            break;
        case kMC_SaveFormatFailed:
            MsgBox(kMCMsg_PS2_Format_Failed, kMCMsg_Retry, kMCMsg_Cancel, kMCMsg_None, 0);
            break;
        case kMC_SaveCheckSpace:
            MsgBox(kMCMsg_PS2_Accessing, kMCMsg_None, kMCMsg_None, kMCMsg_None, 0);
            ret = sceMcGetInfo(0, 0, NULL, &g_StateData.data1, NULL);
            ASSERT(123, ret == 0);
            break;
        case kMC_SaveNoSpace:
            MsgBox(kMCMsg_PS2_NoSpace, kMCMsg_Retry, kMCMsg_Cancel, kMCMsg_None, g_StateData.data1 + 5);
            break;
        case kMC_SaveMakeDir:
            MsgBox(kMCMsg_PS2_Saving, kMCMsg_None, kMCMsg_None, kMCMsg_None, 0);
            g_StateData.data1 = 0;
            ret = sceMcMkdir(0, 0, g_Operation.dir);
            ASSERT(134, ret == 0);
            break;
        case kMC_SaveOverwrite:
            MsgBox(kMCMsg_PS2_Overwrite, kMCMsg_No, kMCMsg_Yes, kMCMsg_None, 0);
            break;
        case kMC_SaveOverwriteFiles:
            MsgBox(kMCMsg_PS2_Overwriting, kMCMsg_None, kMCMsg_None, kMCMsg_None, 0);
            g_StateData.data1 = 0;
            g_StateData.data2 = FILE_OPENING;
            g_StateData.data4 = 1;
            ret = sceMcOpen(0, 0, g_Operation.filelist[0].name, SCE_CREAT | SCE_WRONLY);
            ASSERT(147, ret == 0);
            break;
        case kMC_SaveOverwriteFailed:
            MsgBox(kMCMsg_PS2_Overwrite_Failed, kMCMsg_Retry, kMCMsg_Cancel, kMCMsg_None, 0);
            break;
        case kMC_SaveOverwriteCompleted:
            MsgBox(kMCMsg_PS2_Overwrite_Completed, kMCMsg_OK, kMCMsg_None, kMCMsg_None, 0);
            break;
        case kMC_SaveCancel:
            MsgBox(kMCMsg_PS2_Cancel, kMCMsg_No, kMCMsg_Yes, kMCMsg_None, 0);
            break;
        case kMC_SaveFiles:
            MsgBox(kMCMsg_PS2_Saving, kMCMsg_None, kMCMsg_None, kMCMsg_None, 0);
            g_StateData.data1 = 0;
            g_StateData.data2 = FILE_OPENING;
            g_StateData.data4 = 0;
            ret = sceMcOpen(0, 0, g_Operation.filelist[0].name, SCE_CREAT | SCE_WRONLY);
            ASSERT(168, ret == 0);
            break;
        case kMC_SaveFailed:
            MsgBox(kMCMsg_PS2_Save_Failed, kMCMsg_Retry, kMCMsg_Cancel, kMCMsg_None, 0);
            break;
        case kMC_SaveCompleted:
            MsgBox(kMCMsg_PS2_Save_Completed, kMCMsg_OK, kMCMsg_None, kMCMsg_None, 0);
            break;
        case kMC_LoadNoData:
            MsgBox(kMCMsg_PS2_Load_NoData, kMCMsg_Retry, kMCMsg_Cancel, kMCMsg_None, 0);
            break;
        case kMC_LoadFiles:
            MsgBox(kMCMsg_PS2_Loading, kMCMsg_None, kMCMsg_None, kMCMsg_None, 0);
            g_StateData.data1 = 0;
            g_StateData.data2 = FILE_OPENING;
            g_StateData.data4 = 0;
            ret = sceMcOpen(0, 0, g_Operation.filelist[0].name, SCE_RDONLY);
            ASSERT(189, ret == 0);
            break;
        case kMC_LoadCorrupt:
            MsgBox(kMCMsg_PS2_Load_Corrupt, kMCMsg_OK, kMCMsg_None, kMCMsg_None, 0);
            break;
        case kMC_LoadFailed:
            MsgBox(kMCMsg_PS2_Load_Failed, kMCMsg_Retry, kMCMsg_Cancel, kMCMsg_None, 0);
            break;
        case kMC_LoadCompleted:
            MsgBox(kMCMsg_PS2_Load_Completed, kMCMsg_OK, kMCMsg_None, kMCMsg_None, 0);
            break;
        case kMC_DeleteFiles:
            MsgBox(kMCMsg_PS2_Deleting, kMCMsg_None, kMCMsg_None, kMCMsg_None, 0);
            g_StateData.data1 = -1;
            for (int i = 0; i < g_Operation.nfiles; i++)
            {
                if (g_Operation.filelist[i].bExists)
                {
                    g_StateData.data1 = i;
                    break;
                }
            }
            g_StateData.data2 = 0;
            if (g_Operation.nfiles >= g_nCardFiles - 4)
            {
                int iTestFile;

                for (int iCardFile = 0; iCardFile < g_nCardFiles; iCardFile++)
                {
                    for (iTestFile = 0; iTestFile < g_Operation.nfiles; iTestFile++)
                    {
                        if (!strcmp(g_Operation.filelist[iTestFile].name, (const char *) g_FileList[iCardFile].EntryName))
                        {
                            break;
                        }
                    }
                    if (iTestFile == g_Operation.nfiles && ((const char *) g_FileList[iCardFile].EntryName)[0] != '.')
                    {
                        int fileIndex = g_Operation.nfiles;
                        strcpy(g_Operation.filelist[fileIndex].name, (const char *) g_FileList[iCardFile].EntryName);
                        g_Operation.filelist[fileIndex].pData = NULL;
                        g_Operation.filelist[fileIndex].size = 0;
                        g_Operation.filelist[fileIndex].bExists = true;
                        g_Operation.nfiles++;
                        g_StateData.data2++;
                        if (g_StateData.data1 < 0)
                        {
                            g_StateData.data1 = fileIndex;
                        }
                    }
                }
            }
            if (g_StateData.data1 < 0)
            {
                SwitchState(kMC_DeleteChangeDir);
            }
            else
            {
                ret = sceMcDelete(0, 0, g_Operation.filelist[g_StateData.data1].name);
                ASSERT(252, ret == 0);
            }
            break;
        case kMC_DeleteChangeDir:
            MsgBox(kMCMsg_PS2_Deleting, kMCMsg_None, kMCMsg_None, kMCMsg_None, 0);
            ret = sceMcChdir(0, 0, "..", NULL);
            ASSERT(260, ret == 0);
            break;
        case kMC_DeleteDir:
            MsgBox(kMCMsg_PS2_Deleting, kMCMsg_None, kMCMsg_None, kMCMsg_None, 0);
            ret = sceMcDelete(0, 0, g_Operation.dir);
            ASSERT(266, ret == 0);
            break;
        case kMC_DeleteFailed:
            MsgBox(kMCMsg_PS2_Delete_Failed, kMCMsg_Retry, kMCMsg_Cancel, kMCMsg_None, 0);
            break;
        case kMC_DeleteCompleted:
            MsgBox(kMCMsg_PS2_Delete_Completed, kMCMsg_OK, kMCMsg_None, kMCMsg_None, 0);
            break;
        default:
            ASSERT(278, false);
            break;
    }
}

/*
================
SwitchStateDelayed

Enters a state after the message has stood for MIN_STATE_TIME
================
*/
static void SwitchStateDelayed(eMCState state)
{
    g_StateData.data2 = DELAYED_STATE;
    g_StateData.data3 = state;
    g_Operation.state = kMC_Delay;
}

/*
================
EndMCOpDelayed

Ends the operation after the message has stood for MIN_STATE_TIME
================
*/
static void EndMCOpDelayed(eMCError error)
{
    g_StateData.data2 = DELAYED_ERROR;
    g_StateData.data3 = error;
    g_Operation.state = kMC_Delay;
}

/*
================
MsgResultCallback

Goes on with the operation after the player has answered a message. result is the place of the answer among the options
of the message, from 0.
================
*/
void MsgResultCallback(int result)
{
    switch (g_Operation.state)
    {
        case kMC_NoCard:
            if (result == 0)
            {
                SwitchState(kMC_CheckCard);
            }
            else
            {
                EndMCOp(kMCError_NoCard, 0);
            }
            break;
        case kMC_SaveUnformatted:
            if (result == 0)
            {
                EndMCOp(kMCError_Unformatted, 0);
            }
            else
            {
                SwitchState(kMC_SaveFormat);
            }
            break;
        case kMC_SaveNoSpace:
            if (result == 0)
            {
                SwitchState(kMC_CheckCard);
            }
            else
            {
                EndMCOp(kMCError_NoSpace, 0);
            }
            break;
        case kMC_SaveOverwrite:
            if (result == 0)
            {
                SwitchState(kMC_SaveCancel);
            }
            else
            {
                SwitchState(kMC_SaveOverwriteFiles);
            }
            break;
        case kMC_SaveCancel:
            if (result == 0)
            {
                SwitchState(kMC_CheckCard);
            }
            else
            {
                EndMCOp(kMCError_Cancelled, 0);
            }
            break;
        case kMC_SaveFormatFailed:
        case kMC_SaveOverwriteFailed:
        case kMC_SaveFailed:
        case kMC_LoadFailed:
            if (result == 0)
            {
                SwitchState(kMC_CheckCard);
            }
            else
            {
                EndMCOp(kMCError_Failed, 0);
            }
            break;
        case kMC_DeleteFailed:
            if (result == 0)
            {
                g_Operation.nfiles -= g_StateData.data2;
                SwitchState(kMC_CheckCard);
            }
            else
            {
                EndMCOp(kMCError_Failed, 0);
            }
            break;
        case kMC_SaveOverwriteCompleted:
        case kMC_SaveCompleted:
            EndMCOp(kMCError_None, 0);
            break;
        case kMC_LoadNoData:
            if (result == 0)
            {
                SwitchState(kMC_CheckCard);
            }
            else
            {
                EndMCOp(kMCError_NoData, 0);
            }
            break;
        case kMC_LoadCorrupt:
            SwitchState(kMC_LoadFailed);
            break;
        case kMC_LoadCompleted:
            EndMCOp(kMCError_None, 0);
            break;
        case kMC_DeleteCompleted:
            if (g_Operation.type == kMCOp_Delete)
            {
                EndMCOp(kMCError_None, 0);
            }
            else
            {
                EndMCOp(kMCError_Deleted, 0);
            }
            break;
        default:
            ASSERT(388, false);
            break;
    }
}

/*
================
NewMCOp

Starts the description of an operation; BeginMCOp() runs it
================
*/
void NewMCOp(eMCOp type, const char *dir, OpCallback callback, void *param)
{
    ASSERT(396, g_Operation.state == kMC_End || g_Operation.state == kMC_None);

    g_Operation.type = type;
    g_Operation.state = kMC_Create;
    g_Operation.nfiles = 0;
    strncpy(g_Operation.dir, dir, PS2_MAX_NAME_LEN);
    g_Operation.bDirExists = false;
    memset(g_Operation.filelist, 0, sizeof(g_Operation.filelist));
    g_Operation.callback = callback;
    g_Operation.cbParam = param;
}

/*
================
AddTextToMCOp

Does nothing: this memory card has no use for the texts
================
*/
void AddTextToMCOp(eMCText type, const char *text)
{
}

/*
================
AddFileToMCOp

Adds a file to the operation; its data has to stay until the operation has ended
================
*/
void AddFileToMCOp(const char *name, eMCFile type, void *pData, int size)
{
    ASSERT(418, g_Operation.state == kMC_Create);
    ASSERT(419, g_Operation.nfiles < MAX_FILES);

    int fileIndex = g_Operation.nfiles;
    strncpy(g_Operation.filelist[fileIndex].name, name, PS2_MAX_NAME_LEN);
    g_Operation.filelist[fileIndex].pData = pData;
    g_Operation.filelist[fileIndex].size = size;
    g_Operation.filelist[fileIndex].bExists = false;
    g_Operation.filelist[fileIndex].type = type;
    g_Operation.nfiles++;
}

/*
================
BeginMCOp

Runs the described operation. A size is answered at once, in clusters of the card.
================
*/
void BeginMCOp()
{
    ASSERT(433, g_Operation.state == kMC_Create);

    if (g_Operation.type == kMCOp_GetSize)
    {
        int reqClusters = (g_Operation.nfiles + 1) / 2 + 2;

        for (int i = 0; i < g_Operation.nfiles; i++)
        {
            reqClusters += (g_Operation.filelist[i].size + 1023) / 1024;
        }
        EndMCOp(kMCError_None, reqClusters);
    }
    else
    {
        SwitchState(kMC_CheckCard);
    }
}

/*
================
Update

Waits for the card function of the current state and goes on from its result. The game calls it once a frame.
================
*/
void Update(float dt)
{
    int result;

    g_StateData.timer += dt;
    switch (g_Operation.state)
    {
        case kMC_CheckCard:
            if (sceMcSync(1, NULL, &result) == sceMcExecFinish)
            {
                if (g_Operation.type == kMCOp_CheckSpace)
                {
                    switch (result)
                    {
                        case sceMcResSucceed:
                        case sceMcResChangedCard:
                            EndMCOp(kMCError_None, g_StateData.data1);
                            break;
                        case sceMcResNoFormat:
                            EndMCOp(kMCError_Unformatted, 0);
                            break;
                        default:
                            EndMCOp(kMCError_NoCard, 0);
                            break;
                    }
                }
                else
                {
                    SwitchState(kMC_ChangeDir);
                }
            }
            break;
        case kMC_ChangeDir:
            if (sceMcSync(1, NULL, &result) == sceMcExecFinish)
            {
                g_Operation.bDirExists = false;
                switch (result)
                {
                    case sceMcResSucceed:
                        if (g_Operation.type == kMCOp_DirExists)
                        {
                            EndMCOpDelayed(kMCError_None);
                        }
                        else
                        {
                            g_Operation.bDirExists = true;
                            SwitchStateDelayed(kMC_Exists);
                        }
                        break;
                    case sceMcResNoFormat:
                        switch (g_Operation.type)
                        {
                            case kMCOp_Load:
                                SwitchStateDelayed(kMC_LoadNoData);
                                break;
                            case kMCOp_Save:
                                SwitchStateDelayed(kMC_SaveUnformatted);
                                break;
                            case kMCOp_Exists:
                            case kMCOp_DirExists:
                                EndMCOpDelayed(kMCError_Unformatted);
                                break;
                            case kMCOp_Delete:
                                SwitchStateDelayed(kMC_DeleteFailed);
                                break;
                            default:
                                ASSERT(497, false);
                                break;
                        }
                        break;
                    case sceMcResNoEntry:
                    case sceMcResNotEmpty:
                        switch (g_Operation.type)
                        {
                            case kMCOp_Load:
                                SwitchStateDelayed(kMC_LoadNoData);
                                break;
                            case kMCOp_Save:
                                SwitchStateDelayed(kMC_SaveCheckSpace);
                                break;
                            case kMCOp_Exists:
                            case kMCOp_DirExists:
                                EndMCOpDelayed(kMCError_NoData);
                                break;
                            case kMCOp_Delete:
                                SwitchStateDelayed(kMC_DeleteFailed);
                                break;
                            default:
                                ASSERT(509, false);
                                break;
                        }
                        break;
                    case sceMcResDeniedPermit:
                    default:
                        switch (g_Operation.type)
                        {
                            case kMCOp_Load:
                            case kMCOp_Save:
                            case kMCOp_Delete:
                                SwitchStateDelayed(kMC_NoCard);
                                break;
                            case kMCOp_Exists:
                            case kMCOp_DirExists:
                                EndMCOpDelayed(kMCError_NoCard);
                                break;
                            default:
                                ASSERT(521, false);
                                break;
                        }
                        break;
                }
            }
            break;
        case kMC_Exists:
            if (sceMcSync(1, NULL, &result) == sceMcExecFinish)
            {
                if (result >= 0)
                {
                    g_nCardFiles = result;
                    for (int iTestFile = 0; iTestFile < g_Operation.nfiles; iTestFile++)
                    {
                        for (int iCardFile = 0; iCardFile < g_nCardFiles; iCardFile++)
                        {
                            if (!strcmp(g_Operation.filelist[iTestFile].name, (const char *) g_FileList[iCardFile].EntryName))
                            {
                                g_Operation.filelist[iTestFile].bExists = true;
                                break;
                            }
                        }
                        if (!g_Operation.filelist[iTestFile].bExists)
                        {
                            switch (g_Operation.type)
                            {
                                case kMCOp_Exists:
                                    EndMCOp(kMCError_NoData, 0);
                                    break;
                                case kMCOp_Load:
                                    SwitchState(kMC_LoadCorrupt);
                                    break;
                                default:
                                    ASSERT(557, false);
                                    break;
                                case kMCOp_Save:
                                case kMCOp_Delete:
                                    break;
                            }
                            if (g_Operation.state != kMC_Exists)
                            {
                                break;
                            }
                        }
                    }
                    if (g_Operation.state == kMC_Exists)
                    {
                        switch (g_Operation.type)
                        {
                            case kMCOp_Save:
                                SwitchState(kMC_SaveCheckSpace);
                                break;
                            case kMCOp_Exists:
                                EndMCOp(kMCError_None, 0);
                                break;
                            case kMCOp_Load:
                                {
                                    int iCardFile;

                                    for (iCardFile = 0; iCardFile < g_nCardFiles; iCardFile++)
                                    {
                                        if (!strcmp("icon.sys", (const char *) g_FileList[iCardFile].EntryName))
                                        {
                                            break;
                                        }
                                    }
                                    if (iCardFile == result)
                                    {
                                        SwitchState(kMC_LoadCorrupt);
                                    }
                                    else
                                    {
                                        SwitchState(kMC_LoadFiles);
                                    }
                                    break;
                                }
                            case kMCOp_Delete:
                                {
                                    int iTestFile;

                                    for (int iCardFile = 0; iCardFile < g_nCardFiles; iCardFile++)
                                    {
                                        for (iTestFile = 0; iTestFile < g_Operation.nfiles; iTestFile++)
                                        {
                                            if (!strcmp(g_Operation.filelist[iTestFile].name, (const char *) g_FileList[iCardFile].EntryName))
                                            {
                                                break;
                                            }
                                        }
                                        if (iTestFile == g_Operation.nfiles)
                                        {
                                            char *entryName = (char *) g_FileList[iCardFile].EntryName;
                                            if (entryName[0] != '.' && strncmp(entryName, "icon.sys", 8) != 0 &&
                                                strncmp(entryName + strlen(entryName) - 4, ".ico", 4) != 0)
                                            {
                                                g_Operation.bDirExists = false;
                                                break;
                                            }
                                        }
                                    }
                                    SwitchState(kMC_DeleteFiles);
                                    break;
                                }
                            default:
                                ASSERT(616, false);
                                break;
                        }
                    }
                }
                else
                {
                    switch (result)
                    {
                        case sceMcResNoFormat:
                            switch (g_Operation.type)
                            {
                                case kMCOp_Save:
                                    SwitchState(kMC_SaveUnformatted);
                                    break;
                                case kMCOp_Exists:
                                    EndMCOp(kMCError_Unformatted, 0);
                                    break;
                                case kMCOp_Load:
                                    SwitchState(kMC_LoadNoData);
                                    break;
                                default:
                                    ASSERT(630, false);
                                    break;
                            }
                            break;
                        case sceMcResNoEntry:
                        case sceMcResNotEmpty:
                            SwitchState(kMC_CheckCard);
                            break;
                        case sceMcResDeniedPermit:
                        default:
                            if (g_Operation.type == kMCOp_Exists)
                            {
                                EndMCOp(kMCError_NoCard, 0);
                            }
                            else
                            {
                                SwitchState(kMC_NoCard);
                            }
                            break;
                    }
                }
            }
            break;
        case kMC_Delay:
            if (g_StateData.timer >= MIN_STATE_TIME)
            {
                if (g_StateData.data2 == DELAYED_STATE)
                {
                    SwitchState((eMCState) g_StateData.data3);
                }
                else
                {
                    EndMCOp((eMCError) g_StateData.data3, 0);
                }
            }
            break;
        case kMC_SaveFormat:
            if (sceMcSync(1, NULL, &result) == sceMcExecFinish)
            {
                if (result == sceMcResSucceed)
                {
                    SwitchStateDelayed(kMC_SaveFormatSuccessful);
                }
                else
                {
                    SwitchStateDelayed(kMC_SaveFormatFailed);
                }
            }
            break;
        case kMC_SaveFormatSuccessful:
            if (g_StateData.timer >= 3.0f)
            {
                SwitchState(kMC_SaveMakeDir);
            }
            break;
        case kMC_SaveCheckSpace:
            if (sceMcSync(1, NULL, &result) == sceMcExecFinish)
            {
                if (result < 0)
                {
                    SwitchState(kMC_CheckCard);
                }
                else
                {
                    int reqClusters = 0;
                    if (!g_Operation.bDirExists)
                    {
                        reqClusters += 2;
                    }
                    int nNewFiles = 0;
                    for (int i = 0; i < g_Operation.nfiles; i++)
                    {
                        if (!g_Operation.filelist[i].bExists)
                        {
                            nNewFiles++;
                            reqClusters += (g_Operation.filelist[i].size + 1023) / 1024;
                        }
                    }
                    reqClusters += (nNewFiles + 1) / 2;
                    if (reqClusters <= g_StateData.data1)
                    {
                        if (nNewFiles < g_Operation.nfiles)
                        {
                            SwitchState(kMC_SaveOverwrite);
                        }
                        else
                        {
                            if (g_Operation.bDirExists)
                            {
                                SwitchState(kMC_SaveFiles);
                            }
                            else
                            {
                                SwitchState(kMC_SaveMakeDir);
                            }
                        }
                    }
                    else
                    {
                        g_StateData.data1 = reqClusters;
                        SwitchState(kMC_SaveNoSpace);
                    }
                }
            }
            break;
        case kMC_SaveMakeDir:
            if (sceMcSync(1, NULL, &result) == sceMcExecFinish)
            {
                if (g_StateData.data1 == 0)
                {
                    switch (result)
                    {
                        case sceMcResSucceed:
                        case sceMcResNoEntry:
                            {
                                g_StateData.data1 = 1;

                                int ret = sceMcChdir(0, 0, g_Operation.dir, NULL);
                                ASSERT(728, ret == 0);
                            }
                            break;
                        case sceMcResNoFormat:
                            SwitchState(kMC_SaveUnformatted);
                            break;
                        case sceMcResFullDevice:
                            SwitchState(kMC_SaveCheckSpace);
                            break;
                        default:
                            SwitchState(kMC_SaveFailed);
                            break;
                    }
                }
                else
                {
                    switch (result)
                    {
                        case sceMcResSucceed:
                            SwitchState(kMC_SaveFiles);
                            break;
                        case sceMcResNoFormat:
                            SwitchState(kMC_SaveUnformatted);
                            break;
                        case sceMcResNoEntry:
                        case sceMcResNotEmpty:
                            SwitchState(kMC_CheckCard);
                            break;
                        default:
                            SwitchState(kMC_SaveFailed);
                            break;
                    }
                }
            }
            break;
        case kMC_SaveUnformatted:
        case kMC_SaveOverwrite:
            {
                int ret = sceMcSync(1, NULL, &result);
                if (ret < 0)
                {
                    result = sceMcGetInfo(0, 0, NULL, NULL, NULL);
                    ASSERT(759, result == 0);
                }
                else if (ret > 0 && result < 0)
                {
                    SwitchState(kMC_ChangeDir);
                }
                break;
            }
        case kMC_SaveOverwriteFiles:
        case kMC_SaveFiles:
            if (sceMcSync(1, NULL, &result) == sceMcExecFinish)
            {
                switch (g_StateData.data2)
                {
                    case FILE_OPENING:
                        if (result >= 0)
                        {
                            g_StateData.data3 = result;
                            g_StateData.data2 = FILE_WRITING;

                            int ret = sceMcWrite(g_StateData.data3, g_Operation.filelist[g_StateData.data1].pData,
                                                 g_Operation.filelist[g_StateData.data1].size);
                            ASSERT(779, ret == 0);
                        }
                        else
                        {
                            switch (result)
                            {
                                case sceMcResNoFormat:
                                    SwitchStateDelayed(kMC_SaveUnformatted);
                                    break;
                                case sceMcResFullDevice:
                                    SwitchStateDelayed(kMC_SaveCheckSpace);
                                    break;
                                default:
                                    SwitchStateDelayed(g_StateData.data4 ? kMC_SaveOverwriteFailed : kMC_SaveFailed);
                                    break;
                            }
                        }
                        break;
                    case FILE_WRITING:
                        if (result > 0)
                        {
                            if (g_Operation.filelist[g_StateData.data1].type == kMCFile_Data)
                            {
                                g_CRC = CalcCRC32(g_Operation.filelist[g_StateData.data1].pData, g_Operation.filelist[g_StateData.data1].size);
                                g_StateData.data2 = FILE_WRITINGCRC;

                                int ret = sceMcWrite(g_StateData.data3, &g_CRC, sizeof(g_CRC));
                                ASSERT(800, ret == 0);
                            }
                            else
                            {
                                g_StateData.data2 = FILE_CLOSING;

                                int ret = sceMcClose(g_StateData.data3);
                                ASSERT(806, ret == 0);
                            }
                        }
                        else
                        {
                            switch (result)
                            {
                                case sceMcResNoFormat:
                                    SwitchStateDelayed(kMC_SaveUnformatted);
                                    break;
                                case sceMcResFullDevice:
                                    SwitchStateDelayed(kMC_SaveCheckSpace);
                                    break;
                                default:
                                    SwitchStateDelayed(g_StateData.data4 ? kMC_SaveOverwriteFailed : kMC_SaveFailed);
                                    break;
                            }
                        }
                        break;
                    case FILE_WRITINGCRC:
                        if (result > 0)
                        {
                            g_StateData.data2 = FILE_CLOSING;

                            int ret = sceMcClose(g_StateData.data3);
                            ASSERT(824, ret == 0);
                        }
                        else
                        {
                            switch (result)
                            {
                                case sceMcResNoFormat:
                                    SwitchStateDelayed(kMC_SaveUnformatted);
                                    break;
                                case sceMcResFullDevice:
                                    SwitchStateDelayed(kMC_SaveCheckSpace);
                                    break;
                                default:
                                    SwitchStateDelayed(g_StateData.data4 ? kMC_SaveOverwriteFailed : kMC_SaveFailed);
                                    break;
                            }
                        }
                        break;
                    case FILE_CLOSING:
                        switch (result)
                        {
                            case sceMcResSucceed:
                                if (++g_StateData.data1 < g_Operation.nfiles)
                                {
                                    g_StateData.data2 = FILE_OPENING;

                                    int ret = sceMcOpen(0, 0, g_Operation.filelist[g_StateData.data1].name, SCE_CREAT | SCE_WRONLY);
                                    ASSERT(844, ret == 0);
                                }
                                else
                                {
                                    SwitchStateDelayed(g_StateData.data4 ? kMC_SaveOverwriteCompleted : kMC_SaveCompleted);
                                }
                                break;
                            case sceMcResNoFormat:
                                SwitchStateDelayed(kMC_SaveUnformatted);
                                break;
                            case sceMcResFullDevice:
                            default:
                                SwitchStateDelayed(g_StateData.data4 ? kMC_SaveOverwriteFailed : kMC_SaveFailed);
                                break;
                        }
                        break;
                    default:
                        ASSERT(855, false);
                        break;
                }
            }
            break;
        case kMC_LoadFiles:
            if (sceMcSync(1, NULL, &result) == sceMcExecFinish)
            {
                switch (g_StateData.data2)
                {
                    case FILE_OPENING:
                        if (result >= 0)
                        {
                            g_StateData.data3 = result;
                            g_StateData.data2 = FILE_READING;

                            int ret = sceMcRead(g_StateData.data3, g_Operation.filelist[g_StateData.data1].pData, g_Operation.filelist[g_StateData.data1].size);
                            ASSERT(874, ret == 0);
                        }
                        else
                        {
                            switch (result)
                            {
                                case sceMcResNoEntry:
                                case sceMcResNoFormat:
                                    SwitchStateDelayed(kMC_LoadNoData);
                                    break;
                                default:
                                    SwitchStateDelayed(kMC_LoadFailed);
                                    break;
                            }
                        }
                        break;
                    case FILE_READING:
                        if (result == g_Operation.filelist[g_StateData.data1].size)
                        {
                            g_StateData.data2 = FILE_READINGCRC;

                            int ret = sceMcRead(g_StateData.data3, &g_CRC, sizeof(g_CRC));
                            ASSERT(891, ret == 0);
                        }
                        else if (result >= 0)
                        {
                            g_StateData.data4 = 1;
                        }
                        else
                        {
                            switch (result)
                            {
                                case sceMcResNoEntry:
                                case sceMcResNoFormat:
                                    SwitchStateDelayed(kMC_LoadNoData);
                                    break;
                                case sceMcResFullDevice:
                                    g_StateData.data4 = 1;
                                    break;
                                default:
                                    SwitchStateDelayed(kMC_LoadFailed);
                                    break;
                            }
                        }
                        if (g_StateData.data4 == 1)
                        {
                            g_StateData.data2 = FILE_CLOSING;

                            int ret = sceMcClose(g_StateData.data3);
                            ASSERT(911, ret == 0);
                        }
                        break;
                    case FILE_READINGCRC:
                        if (result == sizeof(g_CRC))
                        {
                            if (g_CRC != CalcCRC32(g_Operation.filelist[g_StateData.data1].pData, g_Operation.filelist[g_StateData.data1].size))
                            {
                                g_StateData.data4 = 1;
                            }
                            else
                            {
                                g_StateData.data2 = FILE_CLOSING;

                                int ret = sceMcClose(g_StateData.data3);
                                ASSERT(923, ret == 0);
                            }
                        }
                        else if (result >= 0)
                        {
                            g_StateData.data4 = 1;
                        }
                        else
                        {
                            switch (result)
                            {
                                case sceMcResNoEntry:
                                case sceMcResNoFormat:
                                    SwitchStateDelayed(kMC_LoadNoData);
                                    break;
                                case sceMcResFullDevice:
                                    g_StateData.data4 = 1;
                                    break;
                                default:
                                    SwitchStateDelayed(kMC_LoadFailed);
                                    break;
                            }
                        }
                        if (g_StateData.data4 == 1)
                        {
                            g_StateData.data2 = FILE_CLOSING;

                            int ret = sceMcClose(g_StateData.data3);
                            ASSERT(944, ret == 0);
                        }
                        break;
                    case FILE_CLOSING:
                        switch (result)
                        {
                            case sceMcResSucceed:
                                if (g_StateData.data4 > 0)
                                {
                                    SwitchStateDelayed(kMC_LoadCorrupt);
                                }
                                else if (++g_StateData.data1 < g_Operation.nfiles)
                                {
                                    g_StateData.data2 = FILE_OPENING;

                                    int ret = sceMcOpen(0, 0, g_Operation.filelist[g_StateData.data1].name, SCE_RDONLY);
                                    ASSERT(957, ret == 0);
                                }
                                else
                                {
                                    SwitchStateDelayed(kMC_LoadCompleted);
                                }
                                break;
                            case sceMcResNoFormat:
                                SwitchStateDelayed(kMC_LoadNoData);
                                break;
                            case sceMcResFullDevice:
                            default:
                                SwitchStateDelayed(g_StateData.data4 ? kMC_LoadCorrupt : kMC_LoadFailed);
                                break;
                        }
                        break;
                    default:
                        ASSERT(968, false);
                        break;
                }
            }
            break;
        case kMC_DeleteFiles:
            if (sceMcSync(1, NULL, &result) == sceMcExecFinish)
            {
                switch (result)
                {
                    case sceMcResSucceed:
                        {
                            int i;

                            for (i = g_StateData.data1 + 1; i < g_Operation.nfiles; i++)
                            {
                                if (g_Operation.filelist[i].bExists)
                                {
                                    g_StateData.data1 = i;
                                    break;
                                }
                            }
                            if (i == g_Operation.nfiles)
                            {
                                if (g_Operation.bDirExists)
                                {
                                    SwitchStateDelayed(kMC_DeleteChangeDir);
                                }
                                else
                                {
                                    SwitchStateDelayed(kMC_DeleteCompleted);
                                }
                            }
                            else
                            {
                                int ret = sceMcDelete(0, 0, g_Operation.filelist[g_StateData.data1].name);
                                ASSERT(1001, ret == 0);
                            }
                        }
                        break;
                    default:
                        SwitchState(kMC_DeleteFailed);
                        break;
                }
            }
            break;
        case kMC_DeleteChangeDir:
            if (sceMcSync(1, NULL, &result) == sceMcExecFinish)
            {
                if (result == sceMcResSucceed)
                {
                    SwitchState(kMC_DeleteDir);
                }
                else
                {
                    SwitchState(kMC_DeleteFailed);
                }
            }
            break;
        case kMC_DeleteDir:
            if (sceMcSync(1, NULL, &result) == sceMcExecFinish)
            {
                if (result == sceMcResSucceed)
                {
                    SwitchStateDelayed(kMC_DeleteCompleted);
                }
                else
                {
                    SwitchStateDelayed(kMC_DeleteFailed);
                }
            }
            break;
    }
}

/*
================
Init

Starts Sony's memory card library, whose modules have to be loaded, and asks for the card once
================
*/
void Init(void *)
{
    g_Operation.state = kMC_None;
    g_MsgCallback = NULL;

    int module = -1;
    module = sceSifSearchModuleByName("sio2man");
    ASSERT(1047, module >= 0);
    module = sceSifSearchModuleByName("mcman");
    ASSERT(1049, module >= 0);
    module = sceSifSearchModuleByName("mcserv");
    ASSERT(1051, module >= 0);

    int ret = sceMcInit();
    ASSERT(1055, ret == 0);

    sceMcGetInfo(0, 0, NULL, NULL, NULL);
    sceMcSync(0, NULL, &ret);
}

/*
================
DeInit

Stops Sony's memory card library
================
*/
void DeInit()
{
    sceMcEnd();
}

/*
================
IsExecuting

Says whether a card function is under way, which a message that only waits for the player is not
================
*/
bool IsExecuting()
{
    // BUG: kMC_SaveOverwriteFiles is missing, though files are written in it as in kMC_SaveFiles.
    if (g_Operation.state == kMC_CheckCard || g_Operation.state == kMC_ChangeDir || g_Operation.state == kMC_Exists ||
        g_Operation.state == kMC_SaveFormat || g_Operation.state == kMC_SaveCheckSpace || g_Operation.state == kMC_SaveMakeDir ||
        g_Operation.state == kMC_SaveFiles || g_Operation.state == kMC_LoadFiles || g_Operation.state == kMC_DeleteFiles ||
        g_Operation.state == kMC_DeleteChangeDir || g_Operation.state == kMC_DeleteDir)
    {
        return true;
    }
    return false;
}

/*
================
ClearCache

Does nothing: nothing about the card is kept here
================
*/
void ClearCache()
{
}
}
