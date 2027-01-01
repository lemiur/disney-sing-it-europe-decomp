// ps2_vram.cpp -- PlayStation 2 display setup, VSync counting, and VRAM texture allocation

#include "game.h"

static int MAX_TEXTURES_PER_FRAME = 160;
static unsigned int g_vsyncCount = 0;
static int g_unmanagedStartBlock = 0;
static int g_unmanagedEndBlock = 0;
static const unsigned int BLOCK_SIZE = 256;
static const unsigned int PAGE_SIZE = 8192;
static const unsigned int BLOCKS_PER_PAGE = 32;
static const unsigned int VRAM_BYTES = 4194304;
static void vsync_callback(int data);

/*
================
PS2_InitDisplay

Sets a 640 by 448 drawing area and selects a 512-line display for PAL or 448 lines for NTSC.
Registers the vertical blank counter after configuring the display.
================
*/
void PS2_InitDisplay()
{
    EShellDispInterlaceMode interlace = SHELLDISP_INTERLACE_FIELD_AA;
    EShellDispTVmode mode = SHELLDISP_NTSC;
    short drawW = 640;
    short drawH = 448;
    short drawPSM = 0;
    short dispW = 640;
    short dispH = 448;
    short dispPSM = 0;
    if (GetTVDisplayType() == SING_DISPLAY_PAL)
    {
        mode = SHELLDISP_PAL;
        dispW = 640;
        dispH = 512;
        zoePrintf("TV Display Type = PAL\n");
    }
    else
    {
        zoePrintf("TV Display Type = NTSC\n");
    }
    short depthPSM = 50;
    shellDispInit(interlace, mode, dispW, dispH, dispPSM, drawW, drawH, drawPSM, depthPSM);
    shellDispSetClearType(SHELLDISP_CLEAR_FRAME);
    shellDispSetTest(0x2B00D);
    int callback_data = 0;
    shellDispAddVSyncCallback(vsync_callback, callback_data);
}

/*
================
vsync_callback

Increments the VSync counter on each vertical blank
================
*/
static void vsync_callback(int data)
{
    g_vsyncCount++;
}

/*
================
PS2_InitVRAM

Initializes the shell texture manager and assigns all page-aligned VRAM blocks after the display buffers to it.
Records an empty unmanaged VRAM range at the end of VRAM.
================
*/
void PS2_InitVRAM()
{
    shellTextureInit(MAX_TEXTURES_PER_FRAME);
    int startBlock = shellDispGetFirstFreePage() * BLOCKS_PER_PAGE;
    int endBlock = VRAM_BYTES / BLOCK_SIZE;
    int blocksTotal = endBlock - startBlock;
    const int NUM_BUFFERS = 1;
    int shellBlocks = blocksTotal / NUM_BUFFERS;
    shellBlocks -= shellBlocks % BLOCKS_PER_PAGE;
    shellTextureConfigure(startBlock, shellBlocks, NUM_BUFFERS);
    g_unmanagedStartBlock = endBlock;
    g_unmanagedEndBlock = endBlock;
}

/*
================
PS2_GetUnmanagedVRAMStartBlock
================
*/
int PS2_GetUnmanagedVRAMStartBlock()
{
    return g_unmanagedStartBlock;
}

/*
================
PS2_GetUnmanagedVRAMEndBlock
================
*/
int PS2_GetUnmanagedVRAMEndBlock()
{
    return g_unmanagedEndBlock;
}
