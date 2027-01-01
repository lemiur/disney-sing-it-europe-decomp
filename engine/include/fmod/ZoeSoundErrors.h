// ZoeSoundErrors.h -- the error check of the FMOD calls

#ifndef ZOESOUNDERRORS_H
#define ZOESOUNDERRORS_H

#include "types.h"
#include "Singleton.h"
#include "ZoeSoundErrorInterface.h"

// our name of the macro: the FMOD result, checked with the line of the call
#define ZOE_ERRCHECK(line, result) StaticSingleton<ZoeSoundErrors>::Instance().ErrorCheck(result, __FILE__, line)

namespace ZoeSound
{

class ZoeSoundErrors : public StaticSingleton<ZoeSoundErrors>, public ErrorHandler
{
public:
    virtual void ErrorCheck(int result, const char *pFile, int line);
};

}

#endif
