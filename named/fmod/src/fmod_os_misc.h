// fmod_os_misc.h -- What FMOD needs of the machine's operating system.
#ifndef FMOD_OS_MISC_H
#define FMOD_OS_MISC_H

#include "fmod.hpp"

struct FMOD_OS_CRITICALSECTION;
struct FMOD_OS_SEMAPHORE;

FMOD_RESULT FMOD_OS_CriticalSection_Enter(FMOD_OS_CRITICALSECTION *crit);
FMOD_RESULT FMOD_OS_CriticalSection_Leave(FMOD_OS_CRITICALSECTION *crit);
FMOD_RESULT FMOD_OS_CriticalSection_Free(FMOD_OS_CRITICALSECTION *crit);
FMOD_RESULT FMOD_OS_Semaphore_Wait(FMOD_OS_SEMAPHORE *sema);
FMOD_RESULT FMOD_OS_Semaphore_Signal(FMOD_OS_SEMAPHORE *sema, bool interrupt); // our parameter name
FMOD_RESULT FMOD_OS_Semaphore_Free(FMOD_OS_SEMAPHORE *sema);

// our parameter names
void *FMOD_OS_Memory_Alloc(int size);
void *FMOD_OS_Memory_Realloc(void *ptr, int size);
void FMOD_OS_Memory_Free(void *ptr);
FMOD_RESULT FMOD_OS_File_Open(const char *name, char *mode, int unicode, unsigned int *filesize, void **handle);
FMOD_RESULT FMOD_OS_File_Close(void *handle);
FMOD_RESULT FMOD_OS_File_Read(void *handle, void *buffer, unsigned int size, unsigned int *read);
FMOD_RESULT FMOD_OS_File_Seek(void *handle, unsigned int position);
FMOD_RESULT FMOD_OS_File_Cancel(void *handle);
FMOD_RESULT FMOD_OS_Thread_GetCurrentID(unsigned int *id);

#endif
