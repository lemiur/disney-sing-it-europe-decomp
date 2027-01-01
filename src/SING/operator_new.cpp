// operator_new.cpp -- global operator new and delete with 16-byte alignment, guard bands, and heap reporting

#include "game.h"

static bool g_useGuards = true;
static unsigned int g_serial = 0;
static unsigned int g_active = 0;
static unsigned int g_allocatedBytes = 0;
static const unsigned int GUARD_BAND_ALIGN_BYTES = 32;
static const unsigned int MAGIC = 0xCAFEBABE;
static const unsigned int FREE_WIPE_CLEAN_VALUE = 0x64656164;
static const unsigned char ALIGN_ADDRESS_BYTE = 0xBA;
static const unsigned char ALIGN_PADDING_BYTE = 0xAB;
static const unsigned int ALIGN = 16;
static void *AlignPointer(void *p);
static void *DeAlignPointer(void *p);
static void *GuardBandAlloc(unsigned int size);
static void *RegularAlloc(unsigned int size);
static unsigned int RoundUpGuardBand(unsigned int size);
static void InitGuardBand(GuardBand *gb, unsigned int size);
static void GuardBandFree(void *p);
static void RegularFree(void *p);
static void CheckGuardBand(GuardBand *gb);
static void WipeCleanForFree(GuardBand *gb);
static void GuardBandPointerAssertIntact(void *p);

/*
================
AlignedAlloc

Allocates a guard-banded block with room for alignment padding and returns a 16-byte-aligned pointer
================
*/
void *AlignedAlloc(unsigned int size)
{
    size += ALIGN;
    void *mem = GuardBandAlloc(size);
    ASSERT(99, mem);
    mem = AlignPointer(mem);
    return mem;
}

/*
================
AlignedFree

Reverses the alignment adjustment on an allocated pointer and frees its guard-banded block
================
*/
void AlignedFree(void *addr)
{
    addr = DeAlignPointer(addr);
    GuardBandFree(addr);
}

/*
================
AlignPointer

Marks the base byte, fills alignment padding bytes, and returns the next 16-byte-aligned address
================
*/
static void *AlignPointer(void *p)
{
    unsigned char *mem = (unsigned char *) p;
    *mem = ALIGN_ADDRESS_BYTE;
    void *returnAddress = NULL;
    while (true)
    {
        mem++;
        if (((unsigned int) mem & (ALIGN - 1)) == 0)
        {
            returnAddress = mem;
            break;
        }
        *mem = ALIGN_PADDING_BYTE;
    }
    ASSERT(133, returnAddress);
    return returnAddress;
}

/*
================
DeAlignPointer

Walks back across alignment padding bytes to recover the original base pointer, asserting on corruption
================
*/
static void *DeAlignPointer(void *p)
{
    unsigned char *user = (unsigned char *) p;
    void *returnAddress = NULL;
    unsigned int count = 0;
    while (true)
    {
        user--;
        count++;
        if (count > ALIGN)
        {
            zoePrintf("Headed back %d bytes from %p\n", count, p);
            zoePrintf("More than %d indicates corruption\n", ALIGN);
        }
        ASSERT(159, count <= ALIGN);
        if (*user == ALIGN_ADDRESS_BYTE)
        {
            returnAddress = user;
            break;
        }
        if (*user == ALIGN_PADDING_BYTE)
        {
            continue;
        }
        else
        {
            // BUG: prints ALIGN_PADDING_BYTE twice instead of ALIGN_ADDRESS_BYTE and ALIGN_PADDING_BYTE
            zoePrintf("Expected %x or %x at %p\n", ALIGN_PADDING_BYTE, ALIGN_PADDING_BYTE, user);
            zoePrintf("Found %x.  Corruption detected\n", *user);
            bool corruption = true;
            ASSERT(182, !corruption);
        }
    }
    ASSERT(185, returnAddress);
    return returnAddress;
}

/*
================
GuardBandAlloc

Allocates a zeroed block framed by leading and trailing guard bands and returns the usable area between them
================
*/
static void *GuardBandAlloc(unsigned int size)
{
    size = RoundUpGuardBand(size);
    size += sizeof(GuardBand) * 2;
    unsigned int num = size / sizeof(GuardBand);
    void *raw = RegularAlloc(size);
    ASSERT(207, raw);
    memset(raw, 0, size);
    GuardBand *gb = (GuardBand *) raw;
    GuardBand *first = gb;
    GuardBand *last = &gb[num - 1];
    InitGuardBand(first, size);
    InitGuardBand(last, size);
    g_allocatedBytes += size;
    g_serial++;
    void *userArea = &gb[1];
    return userArea;
}

/*
================
RegularAlloc

Initialises the heap if needed, allocates and zeroes a raw block of memory, and increments the active allocation count
================
*/
static void *RegularAlloc(unsigned int size)
{
    MemInit();
    void *mem = malloc(size);
    bool out_of_memory = mem == NULL;
    ASSERT(230, ! out_of_memory);
    memset(mem, 0, size);
    g_active++;
    return mem;
}

/*
================
RoundUpGuardBand

Rounds a byte size up to the next multiple of the guard-band alignment
================
*/
static unsigned int RoundUpGuardBand(unsigned int size)
{
    while ((size & (GUARD_BAND_ALIGN_BYTES - 1)) != 0)
    {
        size++;
    }
    return size;
}

/*
================
InitGuardBand

Writes the magic marker, total allocation size, and current serial number into a guard band
================
*/
static void InitGuardBand(GuardBand *gb, unsigned int size)
{
    ASSERT(250, gb);
    gb->m_data.m_magic = MAGIC;
    gb->m_data.m_size = size;
    gb->m_data.m_serial = g_serial;
}

/*
================
GuardBandFree

Verifies a block's guard bands, updates the allocated byte total, wipes the memory, and frees it
================
*/
static void GuardBandFree(void *p)
{
    ASSERT(259, p);
    GuardBandPointerAssertIntact(p);
    GuardBand *gb = (GuardBand *) p;
    gb--;
    unsigned int prev = g_allocatedBytes;
    g_allocatedBytes -= gb->m_data.m_size;
    ASSERT(267, g_allocatedBytes < prev);
    WipeCleanForFree(gb);
    RegularFree(gb);
}

/*
================
RegularFree

Decrements the active allocation count and releases a raw heap block
================
*/
static void RegularFree(void *p)
{
    ASSERT(276, p);
    g_active--;
    free(p);
}

/*
================
CheckGuardBand

Asserts that a guard band has not been freed and still holds its intact magic value
================
*/
static void CheckGuardBand(GuardBand *gb)
{
    unsigned int val = gb->m_data.m_magic;
    bool alreadyDeleted = val == FREE_WIPE_CLEAN_VALUE;
    ASSERT(288, !alreadyDeleted);
    bool intact = val == MAGIC;
    ASSERT(291, intact);
}

/*
================
WipeCleanForFree

Overwrites an entire guard-banded allocation with the freed-memory sentinel before releasing it
================
*/
static void WipeCleanForFree(GuardBand *gb)
{
    ASSERT(299, gb);
    unsigned int size = gb->m_data.m_size;
    unsigned int numUnsigneds = size / sizeof(unsigned int);
    unsigned int *u = (unsigned int *) gb;
    for (unsigned int i = 0; i < numUnsigneds; i++)
    {
        u[i] = FREE_WIPE_CLEAN_VALUE;
    }
}

/*
================
operator new

Allocates a 16-byte-aligned, guard-banded block of memory
================
*/
void *operator new(unsigned int size)
{
    void *mem = NULL;
    mem = AlignedAlloc(size);
    ASSERT(317, mem);
    return mem;
}

/*
================
operator new[]

Allocates a 16-byte-aligned, guard-banded block of memory for an array
================
*/
void *operator new[](unsigned int size)
{
    void *mem = operator new(size);
    return mem;
}

/*
================
operator delete

Frees a 16-byte-aligned, guard-banded block of memory if the pointer is not null
================
*/
void operator delete(void *p)
{
    if (p != NULL)
    {
        AlignedFree(p);
    }
}

/*
================
operator delete[]

Frees a 16-byte-aligned, guard-banded array allocation
================
*/
void operator delete[](void *p)
{
    ::operator delete(p);
}

/*
================
AssertIntact

Verifies that an aligned allocation's padding bytes and guard bands are uncorrupted
================
*/
void AssertIntact(void *p)
{
    ASSERT(349, p);
    p = DeAlignPointer(p);
    GuardBandPointerAssertIntact(p);
}

/*
================
GuardBandPointerAssertIntact

Verifies the leading and trailing guard bands surrounding a guard-banded allocation
================
*/
static void GuardBandPointerAssertIntact(void *p)
{
    GuardBand *gb = (GuardBand *) p;
    gb--;
    GuardBand *first = gb;
    CheckGuardBand(gb);
    unsigned int num = first->m_data.m_size / sizeof(GuardBand);
    GuardBand *last = &gb[num - 1];
    CheckGuardBand(last);
}

/*
================
AllocatedMemory

Returns the total bytes currently allocated, including guard bands and alignment padding
================
*/
unsigned int AllocatedMemory()
{
    return g_allocatedBytes;
}

/*
================
NumAllocations

Returns the number of currently active heap allocations
================
*/
unsigned int NumAllocations()
{
    return g_active;
}

/*
================
HeapReport

Prints the current heap usage and active allocation count to the debug log
================
*/
void HeapReport()
{
    unsigned int bytes = AllocatedMemory();
    unsigned int num = NumAllocations();
    zoePrintf("%d bytes over %d allocations\n", bytes, num);
}

/*
================
IOPReport

Prints the total free IOP memory and largest contiguous free block to the debug log
================
*/
void IOPReport()
{
    unsigned int max = sceSifQueryTotalFreeMemSize();
    unsigned int contig = sceSifQueryMaxFreeMemSize();
    zoePrintf("IOP:  %d bytes available, largest chunk %d\n", max, contig);
}
