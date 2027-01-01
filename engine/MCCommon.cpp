// MCCommon.cpp -- the memory card library's message box and the end of an operation

#include "MCCommon.h"

namespace zoeMC
{
MCOp g_Operation;
MsgCallback g_MsgCallback;
void *g_pMsgCBParam;

/*
================
SetMsgCallback

Sets who shows the library's messages
================
*/
void SetMsgCallback(MsgCallback callback, void *param)
{
    g_MsgCallback = callback;
    g_pMsgCBParam = param;
}

/*
================
MsgBox

Asks the game to show a message with up to three answers; kMCMsg_None takes the message away
================
*/
void MsgBox(eMCMsg msg, eMCMsg option1, eMCMsg option2, eMCMsg option3, int data)
{
    ASSERT(26, g_MsgCallback);

    MsgCallbackParams params;
    params.msg = msg;
    params.msgData = data;
    params.options[0] = option1;
    params.options[1] = option2;
    params.options[2] = option3;
    params.pUserParam = g_pMsgCBParam;
    params.resultCallback = MsgResultCallback;
    g_MsgCallback(params);
}

/*
================
EndMCOp

Takes the message away, ends the operation and reports its outcome to who started it
================
*/
void EndMCOp(eMCError error, int data)
{
    MsgBox(kMCMsg_None, kMCMsg_None, kMCMsg_None, kMCMsg_None, 0);
    g_Operation.state = kMC_End;
    if (g_Operation.callback)
    {
        g_Operation.callback(g_Operation.cbParam, error, data);
    }
}
}
