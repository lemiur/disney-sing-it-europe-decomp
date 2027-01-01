// templates.h -- the game's own class templates, put together from the records of their instances

#ifndef TEMPLATES_H
#define TEMPLATES_H

template <class T> class StaticSingleton
{
public:
    static T &Instance();
    static void *operator new(size_t size);
    static void operator delete(void *p);

protected:
    StaticSingleton();
    ~StaticSingleton();
};

namespace Audio
{
template <class T> class AudioPlaybackBuffer;                // AudioPlaybackBuffer.h
}

#endif
