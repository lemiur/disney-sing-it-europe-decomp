// zoePrintf.cpp -- formatted printing for the engine

#include "game.h"

/*
================
zoePrintf

Prints a formatted message to standard output
================
*/
void zoePrintf(const char *message, ...)
{
    va_list args;
    va_start(args, message);
    vprintf(message, args);
    va_end(args);
}
