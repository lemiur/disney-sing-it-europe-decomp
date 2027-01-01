// ZoeSoundErrorInterface.h -- what an FMOD result is checked with

#ifndef ZOESOUNDERRORINTERFACE_H
#define ZOESOUNDERRORINTERFACE_H

namespace ZoeSound
{

class ErrorHandler
{
public:
/*
================
ErrorHandler::~ErrorHandler
================
*/
    virtual ~ErrorHandler() {}
    virtual void ErrorCheck(int result, const char *pFile, int line) = 0;
};

}

#endif
