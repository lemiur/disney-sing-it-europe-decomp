// library.h -- functions and classes of the engine and the libraries that have no debug info, by hand
//
// The names and the parameters of the C++ functions are in their mangled names. The C functions have parameters as the calls show them (register by register),
// their types and names come from the public documentation of Sony's libraries and from the use here. Return types come from the use of the result.

#ifndef LIBRARY_H
#define LIBRARY_H

#include "engine.h"

// Recorded in timestamp.cpp, outside the game source directory.
extern const char *g_singBuildTimestamp;

struct _iobuf;
enum { FFTW_ESTIMATE = 64 };
struct fftwf_plan_s;
typedef float fftwf_complex[2];

extern "C"
{
void __assert(const char *file, int line, const char *expression);
void *memcpy(void *dest, const void *src, size_t size) throw();
void *memmove(void *dest, const void *src, size_t size) throw();
void *memset(void *dest, int value, size_t size) throw();
int strcmp(const char *a, const char *b) throw();
char *strcpy(char *dest, const char *src) throw();
char *strncpy(char *dest, const char *src, size_t size) throw();
char *strcat(char *dest, const char *src) throw();
size_t strlen(const char *s) throw();
double fabs(double x) throw();
float fabsf(float x) throw();
float sqrtf(float x) throw();
int abs(int x) throw();
void *malloc(size_t size) throw();
void *memalign(size_t alignment, size_t size) throw();
void *calloc(size_t count, size_t size) throw();
void free(void *p) throw();
int atoi(const char *s);
double atof(const char *s);
int rand();
int tolower(int c);
float floorf(float x) throw();
float ceilf(float x) throw();
float sinf(float x) throw();
float cosf(float x) throw();
float powf(float x, float y) throw();
double pow(double x, double y) throw();
float log10f(float x) throw();
float fmodf(float x, float y) throw();
void srand(unsigned int seed);
char *strrchr(const char *s, int c) throw();
char *strchr(const char *s, int c) throw();
int strncmp(const char *a, const char *b, size_t size) throw();
int sprintf(char *dest, const char *format, ...);
int printf(const char *format, ...);
int vprintf(const char *format, va_list args);

// Sony's libraries
int ChangeThreadPriority(int thread, int priority);
int DIntr();
int EIntr();
void FlushCache(int operation);
int GetThreadId();
int ReferThreadStatus(int thread, struct ThreadParam *status);
int RotateThreadReadyQueue(int priority);
int sceCdGetDiskType();
int sceCdInit(int mode);
int sceCdMmode(int media);
int sceFsReset();
int scePrintf(const char *format, ...);
int sceScfGetLanguage();
int sceScfInit();
void *sceSifAllocIopHeap(unsigned int size);
int sceSifFreeIopHeap(void *p);
void sceSifInitCmd();
int sceSifInitIopHeap();
void sceSifInitRpc(unsigned int mode);
// IOPReport stores both query results as unsigned words.
unsigned int sceSifQueryMaxFreeMemSize();
unsigned int sceSifQueryTotalFreeMemSize();
// InitSifNonsense stores the previous buffer in a sceSifCmdData pointer.
sceSifCmdData *sceSifSetCmdBuffer(sceSifCmdData *buffer, int size);
void sceVu0UnitMatrix(sceVu0FMATRIX m);
void sceVu0TransMatrix(sceVu0FMATRIX out, sceVu0FMATRIX m, sceVu0FVECTOR tv);
void sceVu0MulMatrix(sceVu0FMATRIX out, sceVu0FMATRIX m0, sceVu0FMATRIX m1);
void sceVu0RotMatrixZ(sceVu0FMATRIX out, sceVu0FMATRIX m, float rz);
void sceVu0AddVector(sceVu0FVECTOR out, sceVu0FVECTOR v0, sceVu0FVECTOR v1);
void sceVu0ScaleVector(sceVu0FVECTOR out, sceVu0FVECTOR v, float s);
void sceVu0ApplyMatrix(sceVu0FVECTOR out, sceVu0FMATRIX matrix, sceVu0FVECTOR in);

// Sony's shell library
int shellDispAddVSyncCallback(void (*callback)(int), int data);
int shellDispGetFirstFreePage();
// PS2_InitDisplay passes depthPSM on the stack after eight register arguments.
int shellDispInit(int interlace, int mode, int dispW, int dispH, int dispPSM, int drawW, int drawH, int drawPSM, int depthPSM);
void shellDispSetClearType(int type);
void shellDispSetTest(int test);
void shellDmaInit();
void shellFileInit(int medium, int mode, const char *files, int priority);
int shellFileLoadStartModule(const char *name, int size, const char *arguments, int *result);
char *shellFileNativeName(const char *name, char *dest);
void shellFileSetIOPImage(const char *name);
void *shellMemoryAllocate(int alignment, int size);
unsigned int shellMemoryAvail(); // DiscoverDevkit and InitAssetMemory store unsigned words.
int shellMemoryBindHeap(int heap);
int shellMemoryCreateHeap(void *memory, int size);
void shellMemoryInit(int size);
void shellMemoryResetHeap();
void shellPacketInit();
void shellTextureConfigure(int first, int count, int size);
void shellTextureInit(int count);

// the engine's drawing library
int zoeGetBlendmode();
void zoeSetBlendmode(int mode);
void zoeGlCallList(void *list, int size);
void zoeGlClear(int buffers);
void zoeGlColor(unsigned int color);
void zoeGlColor4f(float r, float g, float b, float a);
unsigned int zoeGlCreateTextureRef(void *buf, unsigned int len);
void zoeGlDeleteTextureRef(unsigned int texture);
void zoeGlDisable(int what);
unsigned int zoeGlDisplayGetVSyncCount();
int zoeGlDisplayHeight();
void zoeGlDisplayOffset(int x, int y);
void zoeGlDisplaySwapBuffers();
void zoeGlDisplayWaitVSync();
int zoeGlDisplayWidth();
void zoeGlDrawNonRotatableSpriteC(float x, float y, float z, float width, float height);
void zoeGlDrawNonRotatableSpriteTL(float x, float y, float z, float width, float height);
void zoeGlDrawNonRotatableSpriteTLUV(float x, float y, float z, float width, float height, float u, float v, float du, float dv);
void zoeGlDrawQuadTL(float x, float y, float z, float width, float height);
void zoeGlDrawSpriteC(float x, float y, float z, float width, float height);
void zoeGlDrawSpriteTL(float x, float y, float z, float width, float height);
void zoeGlDrawSpriteTLUV(float x, float y, float z, float width, float height, float u, float v, float du, float dv);
void zoeGlEnable(int what);
unsigned int zoeGlEnd();
void zoeGlForceUploadNextTexture();
unsigned int zoeGlGetColor();
int zoeGlGetMatrixMode();
int zoeGlGetTextureHeight(unsigned int texture);
int zoeGlGetTextureWidth(unsigned int texture);
void zoeGlInit();
void zoeGlLoadIdentity();
unsigned int zoeGlLoadTexture(const void *buf, unsigned int len);
void zoeGlMatrixMode(int mode);
void zoeGlOrtho(float left, float right, float bottom, float top, float zNear, float zFar);
void zoeGlPerspective(float fov, float aspect, float zNear, float zFar);
void zoeGlPopMatrix();
void zoeGlPushMatrix();
void zoeGlRotateX(float angle);
void zoeGlRotateY(float angle);
void zoeGlRotateZ(float angle);
void zoeGlScaleXYZ(float x, float y, float z);
void zoeGlSetAssetMemoryManager(void *(*allocate)(size_t), void (*release)(void *));
void zoeGlSetClut(unsigned int texture, void *clut);
void zoeGlSetDataMemoryManager(void *(*allocate)(size_t), void (*release)(void *));
void zoeGlSetImage(unsigned int texture, void *image);
void zoeGlSetMipMapping(int on);
void zoeGlSetScissorRegion(float x, float y, float width, float height);
void zoeGlSetTexture(unsigned int texture);
void zoeGlSetViewport(int x, int y, int width, int height);
void zoeGlSetWidth(unsigned int texture, int width);
void zoeGlStart(void *list, int size);
void zoeGlSync();
void zoeGlTranslate(float x, float y, float z);
void zoeGlUpdateMatrix();

// Bink, the film player
struct BINK *BinkOpen(const char *name, unsigned int flags);
void BinkClose(struct BINK *bink);
int BinkDoFrame(struct BINK *bink);
int BinkGetTrackID(struct BINK *bink, unsigned int track);
void BinkGoto(struct BINK *bink, unsigned int frame, int flags);
void BinkNextFrame(struct BINK *bink);
int BinkPause(struct BINK *bink, int pause);
void BinkSetMemory(void *(*allocate)(unsigned int), void (*release)(void *));
// BinkOpenRAD_IOP stores its argument and returns Open. Only the address
// is passed here. The returned function's signature is unknown.
typedef void (*BinkSoundOpen)(); // our name
BinkSoundOpen BinkOpenRAD_IOP(unsigned int parameter);
int BinkSetSoundSystem(BinkSoundOpen (*open)(unsigned int), unsigned int parameter);
void BinkSetVolume(struct BINK *bink, unsigned int track, int volume);
int BinkWait(struct BINK *bink);
int RAD_IOPHardwareVolumes(int a, int b, int c, int d, int e);
unsigned int RAD_IOPMemoryAmount(unsigned int flags);
int RAD_IOPRegisterSoundCallback(void *callback);
void RAD_IOPShutDown();
int RAD_IOPStartSound(RAD_IOP_SOUND_DATA *data);
int RAD_IOPStartUp(int a, int b, void *memory, unsigned int flags);
int RAD_IOPUnregisterSoundCallback(void *callback);

// Logitech's microphone library
enum { LGAUD_SUCCESS = 0 }; // lgAud.h: named by the texts of ASSERTs, no record has it
int lgAudClose(int device);
int lgAudDeInit();
int lgAudEnumHint(int *hint);
int lgAudEnumerate(int index, struct lgAudDeviceDesc *description);
int lgAudInit(void *(*allocate)(unsigned int), void (*release)(void *));
int lgAudOpen(int mode, struct lgAudOpenParam *parameters, int *device);
int lgAudRead(int device, int mode, void *buffer, int *size);
int lgAudSetRecordingVolume(int device, unsigned char channel, unsigned int volume);
int lgAudStartRecording(int device);
int lgAudStopRecording(int device);

// FFTW
void fftwf_cleanup();
void fftwf_destroy_plan(fftwf_plan_s *plan);
void fftwf_execute(fftwf_plan_s *plan);
void fftwf_free(void *p);
void *fftwf_malloc(size_t size);
fftwf_plan_s *fftwf_plan_dft_r2c_1d(int n, float *in, fftwf_complex *out, unsigned int flags);
}

float GetPrevFrameTime();
unsigned int GetCurrentTimeMicro();
void InitTimer();
void TickTimer();

struct FrameInfo;
struct lua_State;

namespace glScene
{
Component *CmpListFindByName(std::list<Component *> &list, const std::string &name);
Command *CmdListFindByName(std::list<Command *> &list, const std::string &name);
Component *WorldListFindComponent(std::list<World *> &list, const std::string &name);
void FactoryLoadUserData(Factory &factory, UserDataResource &data);
}

namespace zoeDisk
{
std::string ReadString(Loader &loader);
void RegisterInputSourceCallback(InputSource &(*callback)(const std::string &drive, const std::string &file));
}

namespace zoeFont
{
float GetStringWidth(const Font &font, const char *text);
void PrintText(float x, float y, float z, float width, float height, const char *text, const Font &font, int flags);
const Typeface &DefaultTypeface();
void Init(const Typeface &typeface);
void SetDefaultFontColor(unsigned int color);
}

namespace zoeMC
{
void Init(void *workspace);
void NewMCOp(eMCOp op, const char *directory, void (*callback)(void *, eMCError, int), void *cbParam);
void AddTextToMCOp(eMCText text, const char *value);
void AddFileToMCOp(const char *name, eMCFile file, void *data, int size);
void BeginMCOp();
void Update(float time);
void ClearCache();
void SetMsgCallback(void (*callback)(MsgCallbackParams), void *cbParam);
}

namespace zoePad
{
class PadManager
{
public:
    static void Init();
    static void Destroy();
    static void Update(float time);
    static Pad *GetPad(int id);
    static int GetNumControllers();
    static int GetMaxControllers();
    static int GetNextActivePadId(int id);
    static void MaskAllPads(int mask);
    static void SetAutoSleepTime(unsigned char minutes);
};
}

namespace zoeMicrophone
{
class MicrophoneManager
{
public:
    static void Init();
    static void Destroy();
    static void Update();
    static Microphone *GetMicrophone(int micId);
    static unsigned int GetNumMicrophones();
    static int GetMaxMicrophones();
    static int GetNextActiveMicrophoneId(int startId);
};
}

// C++ symbols and int return types recorded in zthread_ps2.cpp.
int zthread_attr_destroy(zthread_attr *attributes);
int zthread_attr_init(zthread_attr *attributes);
int zthread_create(zthread *thread, zthread_attr *attributes, void *(*start)(void *), void *argument);
int zthread_destroy(zthread *thread);
int zthread_join(zthread *thread, void **result);
int zthread_mutex_destroy(zthread_mutex *mutex);
int zthread_mutex_init(zthread_mutex *mutex, zthread_mutex_attr *attributes);
int zthread_mutex_trylock(zthread_mutex *mutex);
int zthread_mutexattr_destroy(zthread_mutex_attr *attributes);
int zthread_mutexattr_init(zthread_mutex_attr *attributes);
int zthread_mutex_lock(zthread_mutex *mutex);
int zthread_mutex_unlock(zthread_mutex *mutex);

// io/AutoSave.h: the records don't have the class
class AutoSave
{
public:
    static void Save();
    static void MemCardCallback(void *pParam, zoeMC::eMCError error, int data);
};

// binktextures.h, a sample of Bink's makers, which isn't part of this project
void RenderVideo(BINK *bink, TEXTURE_TILE_SET *textures, float x, float y, float z, float width, float height);
void CreateConvertPalettes();
void CreateTextureBuffer(TEXTURE_TILE_SET *textures, unsigned int width, unsigned int height);

// utils/Random.h
float ranUnit();
int ranRange(int min, int max);

namespace zoeMath
{
template <class T> T Abs(T x);
template <class T> T Min(T a, T b);
template <class T> T Max(T a, T b);
template <class T> void Clamp(T &x, T low, T high);
float SinInterp(float t);
float HermitInterp(float t);
float BoingInterp(float t, float a, float b);
}

#endif
