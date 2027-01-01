// MCCommon.h -- what the memory card library's files share: the operation under way, its states and the message box

#ifndef MCCOMMON_H
#define MCCOMMON_H

#include "game.h"

namespace zoeMC
{
static const int MAX_NAME_LEN = 64;
static const int MAX_FILES = 3;

typedef void (*MsgCallback)(MsgCallbackParams);
typedef void (*OpCallback)(void *, eMCError, int);

enum eMCState {
    kMC_None,
    kMC_Create,
    kMC_End,
    kMC_CheckCard,
    kMC_ChangeDir,
    kMC_Exists,
    kMC_NoCard,
    kMC_Delay,
    kMC_SaveUnformatted,
    kMC_SaveFormat,
    kMC_SaveFormatSuccessful,
    kMC_SaveFormatFailed,
    kMC_SaveCheckSpace,
    kMC_SaveNoSpace,
    kMC_SaveMakeDir,
    kMC_SaveOverwrite,
    kMC_SaveOverwriteFiles,
    kMC_SaveOverwriteFailed,
    kMC_SaveOverwriteCompleted,
    kMC_SaveCancel,
    kMC_SaveFiles,
    kMC_SaveFailed,
    kMC_SaveCompleted,
    kMC_LoadNoData,
    kMC_LoadFiles,
    kMC_LoadCorrupt,
    kMC_LoadFailed,
    kMC_LoadCompleted,
    kMC_DeleteFiles,
    kMC_DeleteChangeDir,
    kMC_DeleteDir,
    kMC_DeleteFailed,
    kMC_DeleteCompleted
};

struct MCFile
{
    char name[MAX_NAME_LEN];
    void *pData;
    int size;
    bool bExists;
    eMCFile type;
};

struct MCOp
{
    eMCOp type;
    eMCState state;
    char dir[MAX_NAME_LEN];
    bool bDirExists;
    int nfiles;
    int nIcons;
    MCFile filelist[MAX_FILES];
    OpCallback callback;
    void *cbParam;
};

extern MCOp g_Operation;
extern MsgCallback g_MsgCallback;
extern void *g_pMsgCBParam;

void MsgResultCallback(int result);
void MsgBox(eMCMsg msg, eMCMsg option1, eMCMsg option2, eMCMsg option3, int data);
void EndMCOp(eMCError error, int data);
unsigned int CalcCRC32(void *pData, int size);
}

#endif
