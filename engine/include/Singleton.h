// Singleton.h -- the members of the static singleton template

#ifndef ENGINE_SINGLETON_H
#define ENGINE_SINGLETON_H

#include "types.h"

/*
================
StaticSingleton::Instance

Returns the single instance, creating it on first use
================
*/
template <class T> inline T &StaticSingleton<T>::Instance()
{
    static T t;
    return t;
}

/*
================
StaticSingleton::operator delete

Does nothing because the instance lives in static storage
================
*/
template <class T> inline void StaticSingleton<T>::operator delete(void *)
{
}

/*
================
StaticSingleton::StaticSingleton
================
*/
template <class T> inline StaticSingleton<T>::StaticSingleton()
{
}

/*
================
StaticSingleton::~StaticSingleton
================
*/
template <class T> inline StaticSingleton<T>::~StaticSingleton()
{
}

#endif
