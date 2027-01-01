// binktextures.h -- Bink sample code reconstructed solely from the executable

#include "game.h"

static COLORCONVPALS *m_yuvBlitCluts;

inline void SwizzleClut(unsigned int *pClut);

/*
================
InitTim2FileHeader

Gives each video tile a TIM2 version 4 header for a single picture
================
*/
static inline void InitTim2FileHeader(TIM2_FILEHEADER *fileHdr)
{
    fileHdr->FileId[0] = 'T';
    fileHdr->FileId[1] = 'I';
    fileHdr->FileId[2] = 'M';
    fileHdr->FileId[3] = '2';
    fileHdr->FormatVersion = 4;
    fileHdr->FormatId = 0;
    fileHdr->Pictures = 1;
}

/*
================
get_next_bit_level

Returns the exponent of the next tile size.
It rounds up if the available smaller tiles would leave pixels uncovered.
================
*/
static inline unsigned int get_next_bit_level(unsigned int val, unsigned int bit_levels_left, unsigned int minimum_bit_level)
{
    unsigned int highest_bit;
    unsigned int single_bit_value;
    unsigned int multiple_bits_value;
    unsigned int temp;

    if ((1U << minimum_bit_level) >= val)
    {
        return minimum_bit_level;
    }

    // plzcw counts the zero bits in front of the highest set bit, less one. So 31 minus the count for val >> 1 is the index of the highest set bit in val.
    highest_bit = val >> 1;
    asm("plzcw %0, %1" : "=r" (highest_bit) : "r" (highest_bit));
    highest_bit = 31 - highest_bit;

    temp = highest_bit + 1;
    if (bit_levels_left > temp)
    {
        bit_levels_left = temp;
    }

    temp = highest_bit - minimum_bit_level + 1;
    if (bit_levels_left > temp)
    {
        bit_levels_left = temp;
    }

    // The mask of consecutive ones sums the sizes of successively smaller tiles.
    single_bit_value = 1U << (highest_bit + 1);
    multiple_bits_value = ((1U << bit_levels_left) - 1) << (highest_bit - bit_levels_left + 1);

    // The unsigned difference wraps if the smaller tiles fall short.
    if (single_bit_value - val <= multiple_bits_value - val)
    {
        highest_bit++;
    }
    return highest_bit;
}

/*
================
setup_texture_info

Divides the frame into at most three columns and three rows of tiles, each at least 64 by 32 pixels.
The visible widths and heights exclude padding along the right and bottom edges.
================
*/
static inline void setup_texture_info(TEXTURE_TILE_SET *textures, unsigned int width, unsigned int height)
{
    unsigned int bits;
    unsigned int remaining;
    unsigned int i;
    unsigned int ofs;

    textures->width = width;
    textures->height = height;

    // With one slot left, get_next_bit_level chooses a size that covers the remainder.
    remaining = width;
    ofs = 0;
    textures->tile_width = 0;
    for (i = 0; i < 4; )
    {
        bits = get_next_bit_level(remaining, 3 - i, 6);
        textures->col_bits[i] = bits;
        textures->x[i] = ofs;
        bits = 1U << bits;
        textures->w[i] = remaining < bits ? remaining : bits;
        textures->tile_width += bits;

        i++;
        if (remaining <= bits)
        {
            break;
        }
        remaining -= bits;
        ofs += bits;
    }
    textures->num_wide = i;

    remaining = height;
    ofs = 0;
    textures->tile_height = 0;
    for (i = 0; i < 4; )
    {
        bits = get_next_bit_level(remaining, 3 - i, 5);
        textures->row_bits[i] = bits;
        textures->y[i] = ofs;
        bits = 1U << bits;
        textures->h[i] = remaining < bits ? remaining : bits;
        textures->tile_height += bits;

        i++;
        if (remaining <= bits)
        {
            break;
        }
        remaining -= bits;
        ofs += bits;
    }
    textures->num_high = i;
}

/*
================
InitTim2PictureHeader

Describes a tile as an 8-bit indexed texture with a 256-colour palette.
The image size uses the full frame width and the tile height.
================
*/
inline void InitTim2PictureHeader(TIM2_PICTUREHEADER *picHdr, unsigned int widthPowerOf2, unsigned int heightPowerOf2, unsigned int actualWidth)
{
    unsigned int width = 1U << widthPowerOf2;
    unsigned int height = 1U << heightPowerOf2;

    picHdr->ClutSize = 256 * sizeof(unsigned int);
    picHdr->ImageSize = actualWidth * height;
    picHdr->HeaderSize = sizeof(TIM2_PICTUREHEADER);
    picHdr->TotalSize = picHdr->ClutSize + picHdr->ImageSize + picHdr->HeaderSize;

    picHdr->ClutColors = 256;
    picHdr->PictFormat = 0;
    picHdr->MipMapTextures = 1;
    picHdr->ClutType = TIM2_RGB32;
    picHdr->ImageType = TIM2_IDTEX8;
    picHdr->ImageWidth = width;
    picHdr->ImageHeight = height;
    // The field at bit 14 is the buffer width in units of 64 pixels and has six bits, so the plain width spills into the format behind it.
    // That is harmless here, because the texture library never reads GsTex0.
    picHdr->GsTex0 = ((unsigned long) width << 14) | ((unsigned long) widthPowerOf2 << 26) |
                     ((unsigned long) heightPowerOf2 << 30) | ((1UL << 34) | 0x80);
    picHdr->GsTex1 = 0;
    picHdr->GsTexaFbaPabe = 0x00FF00FF;
    picHdr->GsTexClut = 0;
}

/*
================
CreateTextureBuffer

Creates a texture reference for each tile in the Y, Cr and Cb planes and records its byte offset.
The two colour planes have half the width and height of the brightness plane.
================
*/
inline void CreateTextureBuffer(TEXTURE_TILE_SET *tiles, unsigned int width, unsigned int height)
{
    char *mem = new char[sizeof(TIM2_FILEHEADER) + sizeof(TIM2_PICTUREHEADER)];

    setup_texture_info(tiles, width, height);

    TIM2_FILEHEADER *t2fh = (TIM2_FILEHEADER *) mem;
    TIM2_PICTUREHEADER *t2ph = (TIM2_PICTUREHEADER *) (mem + sizeof(TIM2_FILEHEADER));

    for (int y = 0; y < (int) tiles->num_high; y++)
    {
        for (int x = 0; x < (int) tiles->num_wide; x++)
        {
            InitTim2FileHeader(t2fh);
            InitTim2PictureHeader(t2ph, tiles->col_bits[x], tiles->row_bits[y], tiles->width);

            tiles->zoeGlTexYPlane[x][y] = zoeGlCreateTextureRef(t2fh, 1);
            zoeGlSetWidth(tiles->zoeGlTexYPlane[x][y], tiles->width);
            tiles->offsetIntoYPlane[x][y] = tiles->x[x] + tiles->y[y] * tiles->width;

            tiles->zoeGlTexCRPlane[x][y] = zoeGlCreateTextureRef(t2fh, 1);
            zoeGlSetWidth(tiles->zoeGlTexCRPlane[x][y], tiles->width);
            tiles->offsetIntoCRPlane[x][y] = (tiles->x[x] >> 1) + (((tiles->y[y] >> 1) * tiles->width) >> 1);

            tiles->zoeGlTexCBPlane[x][y] = zoeGlCreateTextureRef(t2fh, 1);
            zoeGlSetWidth(tiles->zoeGlTexCBPlane[x][y], tiles->width);
            tiles->offsetIntoCBPlane[x][y] = (tiles->x[x] >> 1) + (((tiles->y[y] >> 1) * tiles->width) >> 1);
        }
    }
}

/*
================
RenderVideo

Draws the current Bink frame in the requested rectangle and restores the caller's blend mode.
The Cr and Cb passes add and subtract colour over each greyscale tile.
================
*/
inline void RenderVideo(BINK *bink, TEXTURE_TILE_SET *textures, float left, float top, float z, float width, float height)
{
    float l = left;
    float t = top;
    float w = 0.0f;
    float h = 0.0f;

    ASSERT(321, bink);

    bool destinatonAlpha = zoeGetBlendmode() == 5;

    unsigned int field = bink->FrameBuffers->FrameNum;
    if (field > 1)
    {
        scePrintf("Assert in \"%s\" at line %d\n(%s) == FALSE\n",
                  __FILE__, 327, "field >= 0 && field <= 1");
        scePrintf("Invalid Field");
        scePrintf("\n");
        for (;;)
        {
        }
    }

    int blendmode = zoeGetBlendmode();
    zoeGlColor(0xFFFFFFFF);

    for (int y = 0; y < (int) textures->num_high; y++)
    {
        l = left;

        for (int x = 0; x < (int) textures->num_wide; x++)
        {
            unsigned int tex;
            void *pPlane;
            void *pClut;

            w = textures->w[x] * width / textures->width;
            h = height * ((float) textures->h[y] / textures->height);

            // Keep blend mode 5 for the Y pass only if it was already selected.
            tex = textures->zoeGlTexYPlane[x][y];
            pPlane = bink->FrameBuffers->Frames[field].YPlane.Buffer;
            pPlane = (unsigned char *) pPlane + textures->offsetIntoYPlane[x][y];
            pClut = m_yuvBlitCluts->Y;

            zoeGlSetImage(tex, pPlane);
            zoeGlSetClut(tex, pClut);
            zoeGlSetTexture(tex);
            if (destinatonAlpha)
            {
                zoeGlEnable(4);
                zoeSetBlendmode(5);
            }
            else
            {
                zoeGlDisable(4);
                zoeSetBlendmode(0);
            }
            zoeGlDrawSpriteTL(l, t, z, w, h);

            // Each colour plane uses the same samples twice, once with each palette.
            zoeGlEnable(4);

            tex = textures->zoeGlTexCRPlane[x][y];
            pPlane = bink->FrameBuffers->Frames[field].cRPlane.Buffer;
            pPlane = (unsigned char *) pPlane + textures->offsetIntoCRPlane[x][y];
            pClut = m_yuvBlitCluts->cRadd;

            zoeGlSetImage(tex, pPlane);
            zoeGlSetClut(tex, pClut);
            zoeGlSetTexture(tex);
            zoeSetBlendmode(2);
            zoeGlDrawSpriteTLUV(l, t, z, w, h, 0.0f, 0.0f, 0.5f, 0.248f);

            pClut = m_yuvBlitCluts->cRsub;
            zoeGlSetClut(tex, pClut);
            zoeGlForceUploadNextTexture();
            zoeGlSetTexture(tex);
            zoeSetBlendmode(3);
            zoeGlDrawSpriteTLUV(l, t, z, w, h, 0.0f, 0.0f, 0.5f, 0.248f);

            tex = textures->zoeGlTexCBPlane[x][y];
            pPlane = bink->FrameBuffers->Frames[field].cBPlane.Buffer;
            pPlane = (unsigned char *) pPlane + textures->offsetIntoCBPlane[x][y];
            pClut = m_yuvBlitCluts->cBadd;

            zoeGlSetImage(tex, pPlane);
            zoeGlSetClut(tex, pClut);
            zoeGlSetTexture(tex);
            zoeSetBlendmode(2);
            zoeGlDrawSpriteTLUV(l, t, z, w, h, 0.0f, 0.0f, 0.5f, 0.248f);

            pClut = m_yuvBlitCluts->cBsub;
            zoeGlSetClut(tex, pClut);
            zoeGlForceUploadNextTexture();
            zoeGlSetTexture(tex);
            zoeSetBlendmode(3);
            zoeGlDrawSpriteTLUV(l, t, z, w, h, 0.0f, 0.0f, 0.5f, 0.248f);

            l += w;
        }
        t += h;
    }
    zoeSetBlendmode(blendmode);
}

/*
================
CreateConvertPalettes

Builds the greyscale palette and the four colour correction palettes for Bink video.
Separate palettes hold the amounts to add and subtract from each RGB channel.
================
*/
inline void CreateConvertPalettes()
{
    unsigned int i;
    unsigned int v;
    COLORCONVPALS *ccp;
    const unsigned int alphaSetting = 0xFF000000;

    ccp = new COLORCONVPALS;
    if (ccp == NULL)
    {
        printf("BinkYUVConvert - Out of Memory\n");
        return;
    }

    // Video black is 16 and white is 235.
    for (i = 0; i < 16; i++)
    {
        ccp->Y[i] = 0;
    }
    for (i = 0; i < 219; i++)
    {
        v = i * 255 / 219;
        v |= v << 8;
        v |= v << 8;
        ccp->Y[i + 16] = v;
    }
    for (i = 235; i < 256; i++)
    {
        ccp->Y[i] = 0xFFFFFFFF;
    }

    // Both colour planes are neutral at 128. The conversion factors have 15 fractional bits.
    // Raising Cr increases red and reduces green.
    for (i = 0; i < 128; i++)
    {
        v = ((128 - i) * 26656) >> 15;
        ccp->cRadd[i] = (v << 8) | alphaSetting;
    }
    for (i = 128; i < 256; i++)
    {
        v = ((i - 128) * 52291) >> 15;
        ccp->cRadd[i] = v | alphaSetting;
    }

    for (i = 0; i < 128; i++)
    {
        v = ((128 - i) * 52291) >> 15;
        ccp->cRsub[i] = v | alphaSetting;
    }
    for (i = 128; i < 256; i++)
    {
        v = ((i - 128) * 26656) >> 15;
        ccp->cRsub[i] = (v << 8) | alphaSetting;
    }

    // Raising Cb increases blue and reduces green. Blue can exceed 255.
    for (i = 0; i < 128; i++)
    {
        v = ((128 - i) * 12827) >> 15;
        ccp->cBadd[i] = (v << 8) | alphaSetting;
    }
    for (i = 128; i < 256; i++)
    {
        v = ((i - 128) * 66120) >> 15;
        if (v > 255)
        {
            v = 255;
        }
        ccp->cBadd[i] = (v << 16) | alphaSetting;
    }

    for (i = 0; i < 128; i++)
    {
        v = ((128 - i) * 66120) >> 15;
        if (v > 255)
        {
            v = 255;
        }
        ccp->cBsub[i] = (v << 16) | alphaSetting;
    }
    for (i = 128; i < 256; i++)
    {
        v = ((i - 128) * 12827) >> 15;
        ccp->cBsub[i] = (v << 8) | alphaSetting;
    }

    SwizzleClut(ccp->Y);
    SwizzleClut(ccp->cRadd);
    SwizzleClut(ccp->cRsub);
    SwizzleClut(ccp->cBadd);
    SwizzleClut(ccp->cBsub);

    m_yuvBlitCluts = ccp;
}

/*
================
SwizzleClut

Puts a 256-colour palette in the order the PS2 expects for an 8-bit texture.
Within each block of 32 colours it swaps entries 8 through 15 with entries 16 through 23.
================
*/
inline void SwizzleClut(unsigned int *pClut)
{
    unsigned int *pClut1 = &pClut[8];
    unsigned int *pClut2 = &pClut[16];
    unsigned int v;
    unsigned int i;
    unsigned int j;

    for (i = 0; i < 256; i += 32)
    {
        for (j = 0; j < 8; j++)
        {
            v = *pClut1;
            *pClut1 = *pClut2;
            *pClut2 = v;
            pClut1++;
            pClut2++;
        }
        pClut1 += 24;
        pClut2 += 24;
    }
}
