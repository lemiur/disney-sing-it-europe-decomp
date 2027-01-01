// zgl_interface.cpp -- ZoeGL initialisation, projection setup, and memory callbacks

#include "game.h"

static const unsigned int LARGEST_SENSIBLE_SIZE = 1024;
static void *zgl_data_allocator(unsigned int size);
static void zgl_data_deallocator(void *p);
static void *zgl_asset_allocator(unsigned int size);
static void zgl_asset_deallocator(void *p);

/*
================
InitGL

Registers the game's memory callbacks with ZoeGL, initialises the renderer, and configures the viewport and 2D projection.
Uses the full 16:9 coordinate space on widescreen displays and a cropped 4:3 region otherwise, with mipmapping disabled.
================
*/
void InitGL()
{
    zoeGlSetDataMemoryManager(zgl_data_allocator, zgl_data_deallocator);
    zoeGlSetAssetMemoryManager(zgl_asset_allocator, zgl_asset_deallocator);
    zoeGlInit();
    zoeGlSetViewport(0, 0, zoeGlDisplayWidth(), zoeGlDisplayHeight());
    int prev = zoeGlGetMatrixMode();
    zoeGlMatrixMode(1); // projection matrix
    zoeGlLoadIdentity();
    if (IsWidescreenDisplay())
    {
        zoeGlOrtho(0.0f, g_kGameWidth, g_kGameHeight, 0.0f, 1.0f, -1.0f);
        zoePrintf("Widescreen (16:9)\n");
    }
    else
    {
        zoeGlOrtho(g_kCutOffX, g_kGameWidth - g_kCutOffX, g_kGameHeight, 0.0f, 1.0f, -1.0f);
        zoePrintf("Letter Box (4:3)\n");
    }
    zoeGlMatrixMode(prev);
    zoeGlUpdateMatrix();
    zoeGlSetMipMapping(0);
}

/*
================
zgl_data_allocator

Allocates a block of data memory for ZoeGL from the C++ heap, warning if the requested size reaches LARGEST_SENSIBLE_SIZE
================
*/
static void *zgl_data_allocator(unsigned int size)
{
    bool sanity = size < LARGEST_SENSIBLE_SIZE;
    if (!sanity)
    {
        zoePrintf("Confusion:  ZoeGL asked for %d bytes of data memory\n", size);
    }
    void *mem = new char[size];
    return mem;
}

/*
================
zgl_data_deallocator

Frees a block of ZoeGL data memory allocated by zgl_data_allocator
================
*/
static void zgl_data_deallocator(void *p)
{
    char *c = (char *) p;
    // BUG: zgl_data_allocator allocates with new char[], so this should be delete[] c rather than scalar delete
    delete c;
}

/*
================
zgl_asset_allocator

Allocates a block of asset memory for ZoeGL from the game's asset heap
================
*/
static void *zgl_asset_allocator(unsigned int size)
{
    void *mem = AllocateAssetMemory(size);
    return mem;
}

/*
================
zgl_asset_deallocator

No-op deallocator callback for ZoeGL asset memory, which is not freed individually
================
*/
static void zgl_asset_deallocator(void *p)
{
    int x = 3;
}
