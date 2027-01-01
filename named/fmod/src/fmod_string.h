// fmod_string.h -- FMOD's own handling of texts and memory, in place of the C library's.
#ifndef FMOD_STRING_H
#define FMOD_STRING_H

// the parameters' names are ours
extern "C" int FMOD_strlen(const char *string);
extern "C" char *FMOD_strcpy(char *destination, const char *source);
extern "C" char *FMOD_strncpy(char *destination, const char *source, int count);
extern "C" char *FMOD_strcat(char *destination, const char *source);
extern "C" char *FMOD_strncat(char *destination, const char *source, int count);
extern "C" char FMOD_tolower(char c);
extern "C" char *FMOD_strupr(char *string);
extern "C" int FMOD_strcmp(const char *string1, const char *string2);
extern "C" int FMOD_strncmp(const char *string1, const char *string2, int count);
extern "C" int FMOD_stricmp(const char *string1, const char *string2);
extern "C" int FMOD_strnicmp(const char *string1, const char *string2, int count);
extern "C" char *FMOD_strchr(char *string, int c);
extern "C" char *FMOD_strstr(char *string, const char *part);
extern "C" int FMOD_memcmp(const void *memory1, const void *memory2, int count);
extern "C" void *FMOD_memmove(void *destination, const void *source, int count);
extern "C" char *FMOD_strdup(const char *string);
extern "C" char *FMOD_eatwhite(char *string);
extern "C" int FMOD_atoi(const char *string);

// texts of 16-bit characters
extern "C" int FMOD_strlenW(const short *string);
extern "C" short *FMOD_strcpyW(short *destination, const short *source);
extern "C" short *FMOD_strncpyW(short *destination, const short *source, int count);
extern "C" short *FMOD_strcatW(short *destination, const short *source);
extern "C" short *FMOD_strncatW(short *destination, const short *source, int count);
extern "C" short FMOD_tolowerW(short c);
extern "C" short *FMOD_struprW(short *string);
extern "C" int FMOD_strcmpW(const short *string1, const short *string2);
extern "C" int FMOD_strncmpW(const short *string1, const short *string2, int count);
extern "C" int FMOD_stricmpW(const short *string1, const short *string2);
extern "C" int FMOD_strnicmpW(const short *string1, const short *string2, int count);
extern "C" short *FMOD_strdupW(const short *string);
extern "C" short *FMOD_strstrW(short *string, const short *part);
extern "C" short *FMOD_eatwhiteW(short *string);
extern "C" int FMOD_atoiW(const short *string);

#endif
