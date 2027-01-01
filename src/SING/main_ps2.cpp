// main_ps2.cpp -- PlayStation 2 entry point and hardware, file system, and IOP module startup

#include "game.h"

#include <iostream.inl>

static bool g_PS2_ATWinMon = false;
int g_TVDisplayMode = SING_DISPLAY_PAL;
static sceSifCmdData *g_cmdBuf = NULL;
static const int NUM_SMD_BUFS = 16;
static char g_PS2_ModulePath[256];
static void PS2Init();
static void DropThreadPrio();
static void InitSifNonsense();
static void InitFileSystem();
static bool shouldRebootIOP();

/*
================
main

Starts the PlayStation 2 hardware and game systems, then runs the main update and render loop forever
================
*/
int main(int argc, char **argv)
{
    PS2Init();
    printf("SingIt\n");
    SING_Init();
    while (true)
    {
        SING_Update();
        SING_Render();
    }
    return 0;
}

/*
================
PS2Init

Brings up the PlayStation 2 subsystems needed by the game: thread priority, SIF commands, file system, DMA, packets, display, and VRAM
================
*/
static void PS2Init()
{
    DropThreadPrio();
    InitSifNonsense();
    InitFileSystem();
    shellDmaInit();
    shellPacketInit();
    PS2_InitDisplay();
    PS2_InitVRAM();
}

/*
================
DropThreadPrio

Sets the calling thread to priority 32
================
*/
static void DropThreadPrio()
{
    int tid = GetThreadId();
    ChangeThreadPriority(tid, 32);
}

/*
================
InitSifNonsense

Initialises the SIF command interface and installs a 16-entry command buffer
================
*/
static void InitSifNonsense()
{
    sceSifInitCmd();
    g_cmdBuf = new sceSifCmdData[NUM_SMD_BUFS];
    sceSifCmdData *ret = NULL;
    ret = sceSifSetCmdBuffer(g_cmdBuf, NUM_SMD_BUFS);
    ASSERT(102, !ret);
}

/*
================
InitFileSystem

Initialises the disc or host file system and reboots the IOP if needed.
Takes 6 MiB of IOP memory that is neither used nor freed.
Loads the IOP driver modules for controllers, memory cards, audio, and USB microphones.
================
*/
static void InitFileSystem()
{
    EShellFileMedium medium;
    int diskType = 0;
    sceSifInitRpc(0);
    bool disk = DiskBuild();
    zoePrintf("Disk build is %s\n", disk ? "true" : "false");
    if (disk)
    {
        zoePrintf("sceCdInit...\n");
        sceCdInit(0);
        zoePrintf("sceCdInit... done\n");
        diskType = sceCdGetDiskType();
        if (diskType == 20)
        {
            sceCdMmode(2);
        }
        else
        {
            sceCdMmode(1);
        }
        sceFsReset();
        if (diskType == 18)
        {
            medium = SHELLFILE_MEDIUM_CD;
        }
        else
        {
            medium = SHELLFILE_MEDIUM_DVD;
        }
    }
    else
    {
        medium = SHELLFILE_MEDIUM_HOST0;
    }
    shellFileSetIOPImage("ioprp310.img");
    int reboot = shouldRebootIOP() ? 1 : 0;
    zoePrintf("Reboot IOP=%d\n", reboot);
    shellFileInit(medium, reboot, "modules", 0);
    sceSifInitIopHeap();
    unsigned int memAmount = 6 * 1024 * 1024;
    void *pMem = sceSifAllocIopHeap(memAmount);
    zoePrintf("Loading IOP Modules\n");
    int res = 0;
    shellFileLoadStartModule("sio2man", 0, "", NULL);
    shellFileLoadStartModule("mcman", 0, "", NULL);
    shellFileLoadStartModule("mcserv", 0, "", NULL);
    shellFileLoadStartModule("libsd", 0, "", NULL);
    shellFileLoadStartModule("sdrdrv", 0, "", NULL);
    shellFileLoadStartModule("padman", 0, "", NULL);
    shellFileLoadStartModule("usbd", 10, "conf=4096", &res);
    zoePrintf("usbd module init returns %d\n", res);
    shellFileLoadStartModule("lgaud", 0, "", &res);
    zoePrintf("LGAud module start returns %d\n", res);
    shellFileLoadStartModule("fmodexL", 0, "", NULL);
    shellFileLoadStartModule("usbmic", 0, "", &res);
    zoePrintf("usbmic module init returns %d\n", res);
}

/*
================
shouldRebootIOP

Returns whether the IOP should be rebooted during startup, which is true for disc builds
================
*/
static bool shouldRebootIOP()
{
    bool disk = DiskBuild();
    bool reboot = disk;
    return reboot;
}
