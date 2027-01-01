// mc_sony.h -- Sony's memory card library, as far as the memory card code uses it
//
// The names are Sony's; the declarations are those of the project's reconstruction in named/shared/sony/00/include/libmc.h, and for the result codes and
// the open modes written for this project from the calls. That header itself can't be included here: its types of the SIF are in types.h already, and it
// declares string functions without the throw() of library.h.

#ifndef MC_SONY_H
#define MC_SONY_H

typedef struct
{
    unsigned char Resv2, Sec, Min, Hour, Day, Month;
    unsigned short Year;
} sceMcStDateTime;

typedef struct
{
    sceMcStDateTime _Create, _Modify;
    unsigned int FileSizeByte;
    unsigned short AttrFile, Reserve1;
    unsigned int Reserve2, PdaAplNo;
    unsigned char EntryName[32];
} sceMcTblGetDir;

extern "C"
{
int sceMcInit();
int sceMcEnd();
int sceMcSync(int, int *, int *);
int sceMcGetInfo(int, int, int *, int *, int *);
int sceMcChdir(int, int, const char *, char *);
int sceMcGetDir(int, int, const char *, unsigned int, int, sceMcTblGetDir *);
int sceMcFormat(int, int);
int sceMcMkdir(int, int, const char *);
int sceMcOpen(int, int, const char *, int);
int sceMcClose(int);
int sceMcRead(int, void *, int);
int sceMcWrite(int, const void *, int);
int sceMcDelete(int, int, const char *);
int sceSifSearchModuleByName(const char *name);
}

// how sceMcOpen() opens a file
enum { SCE_RDONLY = 0x0001, SCE_WRONLY = 0x0002, SCE_CREAT = 0x0200 };

// what sceMcSync() returns when the function has finished
enum { sceMcExecFinish = 1 };

// the results of the card's functions
enum {
    sceMcResSucceed = 0,
    sceMcResChangedCard = -1,
    sceMcResNoFormat = -2,
    sceMcResFullDevice = -3,
    sceMcResNoEntry = -4,
    sceMcResDeniedPermit = -5,
    sceMcResNotEmpty = -6
};

#endif
