// fmod_event_memory.h -- The event system's memory: FMOD's own, with a count of what is in use.
#ifndef FMOD_EVENT_MEMORY_H
#define FMOD_EVENT_MEMORY_H

void ES_Memory_Free(void *ptr, unsigned int *used, const char *file, int line); // our parameter names

// our name; the line is a number in the original's code
#define FMOD_ES_Memory_Free(line, ptr) ES_Memory_Free(ptr, &g_eventsystemi->mMemoryUsed, __FILE__, line)

#endif
